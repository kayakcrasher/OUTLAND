#include "outland/game/banka/Bank.hpp"
#include "outland/world/VerdaRegion.hpp"
#include <algorithm>
#include <cmath>

namespace outland::game::banka {
namespace {
constexpr const char* names[]{"Vault","Banking hall","Directors' office","Roof"};
constexpr const char* orders[]{"","Find the red file in the directors' office","Open case 17 in the vault",
                               "Return the payroll ledger to the teller","Take the bonds to the directors' office",
                               "Deliver the stamped notes to the roof beacon"};
constexpr float duration=1.65F;
}

int clear_front(world::VerdaRegion& region) {
    Bank there;
    there.locate(region);
    if(!there.found()) return 0;
    const Vector3 door=there.world_point({0,0,-12}),out=there.world_point({0,0,-13});
    const float dx=out.x-door.x,dz=out.z-door.z;
    int cleared=0;
    for(auto& town:region.runtime_settlements())
        cleared+=static_cast<int>(std::erase_if(town.assets,[&](const world::WorldAsset& a) {
            if(!a.id.starts_with("creator_kit_tree_")) return false;
            const float x=a.position.x-door.x,z=a.position.z-door.z;
            const float ahead=x*dx+z*dz,aside=std::abs(x*dz-z*dx);
            return ahead>0 && ahead<13 && aside<8;
        }));
    return cleared;
}

const char* office_model(std::string_view id) {
    constexpr const char* skins[]{"assets/banka/oficejo_briko.glb","assets/banka/oficejo_bluo.glb",
                                 "assets/banka/oficejo_arko.glb","assets/banka/oficejo_kupro.glb"};
    constexpr std::string_view prefix="creator_city_concrete_office_kit";
    if(!id.starts_with(prefix) || id.size()!=prefix.size()+1 || id.back()<'1' || id.back()>'8') return nullptr;
    return skins[(id.back()-'1')%4];
}

const char* model(float d2) {
    return d2>155*155 ? distant : d2>48*48 ? street : full;
}

void Bank::locate(const world::VerdaRegion& region) {
    *this={};
    site={};
    for(const auto& town:region.settlements()) for(const auto& a:town.assets)
        if(a.model_path==bank) {
            center_=a.position;
            angle_=a.rotation_y*DEG2RAD;
            found_=true;
            site={true,center_};
            return;
        }
}

Vector3 Bank::world_point(Vector3 p) const {
    const float c=std::cos(angle_),s=std::sin(angle_);
    return {center_.x+c*p.x+s*p.z,center_.y+p.y,center_.z-s*p.x+c*p.z};
}

Bank::Contact Bank::contact(Vector3 feet) const {
    float dx=feet.x-center_.x,dz=feet.z-center_.z;
    if(!found_ || riding() || std::abs(dx)>17 || std::abs(dz)>17) return {};
    const float c=std::cos(angle_),s=std::sin(angle_);
    float x=c*dx-s*dz,z=s*dx+c*dz;
    for(int i=0;i<4;++i) {
        if(std::abs(feet.y-center_.y-floors[i])>.7F) continue;
        // Three signed doors, one per other stop in ascending order.
        if(z>=3 && z<5.78F) for(int k=0;k<3;++k)
            if(std::abs(x-(k-1)*3.9F)<1.65F) return {Place::Door,k>=i ? k+1 : k};
        if(i==0 && std::abs(x)<2 && z<-5.3F && z>-7.8F) return {Place::Box};
        if(i==1 && x>3 && x<9.4F && z>-2.7F && z<-.25F) return {Place::Counter};
        if(i==2 && std::abs(x)<2.5F && z<-1 && z>-3.4F) return {Place::File};
        if(i==3 && std::hypot(x,z+5)<2) return {Place::Drop};
    }
    return {};
}

std::string Bank::prompt(Vector3 feet,Role role) const {
    auto hit=contact(feet);
    if(hit.place==Place::None) return {};
    if(hit.place==Place::Door) return std::string("Lift - ")+names[hit.destination];
    if(stage_ && role==side_) {
        if(hit.place==Place::Box && stage_==2) return "Open case 17";
        if(hit.place==Place::File && (stage_==1 || stage_==4)) return "Read the red file";
        if(hit.place==Place::Drop && stage_==5) return "Hand over the notes";
        if(hit.place!=Place::Counter) return {};
        return stage_==3 ? "Return the ledger" : "Ask the teller";
    }
    if(hit.place!=Place::Counter) return {};
    if(paid_ || role==Role::Visitor) return "Speak to the teller";
    return role==Role::Police ? "Investigate the missing payroll" : "Take the bearer bonds job";
}

Action Bank::use(Vector3 feet,Role role) {
    auto hit=contact(feet);
    if(hit.place==Place::Door) {
        target_=hit.destination;
        elapsed_=0;
        transferred_=false;
        return {};
    }
    if(hit.place==Place::None) return {};
    if(role!=side_) stage_=0;
    if(!stage_) {
        if(hit.place!=Place::Counter) return {};
        if(paid_) return {"Case 17 is closed for this shift."};
        if(role==Role::Visitor) return {"Banko de Verda - public lifts at the back of the hall."};
        side_=role;
        if(role==Role::Police) {
            stage_=1;
            return {"Two pay slips, one signature. Find the red file upstairs."};
        }
        stage_=2;
        return {"The courier left bearer bonds in the vault. Take case 17."};
    }
    if(stage_==1 && hit.place==Place::File) {
        stage_=2;
        return {"The duplicate payroll is in deposit case 17. Take the vault lift."};
    }
    if(stage_==2 && hit.place==Place::Box) {
        stage_=side_==Role::Police ? 3 : 4;
        return {orders[stage_]};
    }
    if(stage_==4 && hit.place==Place::File) {
        stage_=5;
        return {"Bonds exchanged for stamped notes. Meet the courier at the roof beacon."};
    }
    if((stage_==3 && hit.place==Place::Counter) || (stage_==5 && hit.place==Place::Drop)) {
        stage_=0;
        paid_=true;
        return side_==Role::Police ? Action{"Payroll recovered. The clerk clears the wages.",150}
                                   : Action{"The courier pays your cut.",180};
    }
    return {orders[stage_]};
}

void Bank::interrupt() {
    target_=-1;
    stage_=0;
}

bool Bank::tick(float dt,Vector3& arrival) {
    if(!riding()) return false;
    elapsed_+=std::clamp(dt,0.F,.1F);
    if(!transferred_ && elapsed_>=duration*.5F) {
        transferred_=true;
        arrival=world_point({0,floors[target_],2.15F});
        return true;
    }
    if(elapsed_>=duration) target_=-1;
    return false;
}

void Bank::draw(int w,int h) const {
    constexpr Color brass{255,210,137,255};
    if(!riding()) {
        if(stage_) {
            const auto* line=orders[stage_];
            int size=std::clamp(w/62,12,22);
            size=std::max(9,std::min(size,int(size*.87F*w/MeasureText(line,size))));
            int width=MeasureText(line,size);
            DrawRectangle((w-width)/2-9,h/4-4,width+18,size+8,Fade(BLACK,.8F));
            DrawText(line,(w-width)/2,h/4,size,brass);
        }
        return;
    }
    float cover=std::min({1.F,elapsed_/.34F,(duration-elapsed_)/.34F});
    int width=int(std::ceil(w*.5F*cover));
    for(int x:{0,w-width}) {
        DrawRectangle(x,0,width,h,{11,48,43,255});
        DrawRectangle(x+width/5,0,3,h,brass);
        DrawRectangle(x+width*4/5,0,3,h,brass);
    }
    if(cover>=1) {
        const char* line=names[target_];
        int size=std::clamp(w/32,12,38);
        DrawRectangle(w/5,h/2-2*size,3*w/5,4*size,{15,35,36,255});
        DrawRectangleLines(w/5,h/2-2*size,3*w/5,4*size,brass);
        DrawText("BANKO DE VERDA",(w-MeasureText("BANKO DE VERDA",size*2/3))/2,h/2-size,size*2/3,brass);
        DrawText(line,(w-MeasureText(line,size))/2,h/2,size,WHITE);
    }
}

float Bank::lit(Vector3 eye) const {
    const float dx=eye.x-center_.x,dz=eye.z-center_.z,y=eye.y-center_.y;
    if(!found_ || std::abs(dx)>17 || std::abs(dz)>17) return 0;
    const float c=std::cos(angle_),s=std::sin(angle_);
    const float x=c*dx-s*dz,z=s*dx+c*dz;
    if(std::abs(x)>11.5F || std::abs(z)>11.5F) return 0;
    if(y<-.1F || (y>floors[2]-.2F && y<floors[3]-.3F)) return .9F;
    return y<5.7F ? .6F*std::clamp((z+11)/4,0.F,1.F) : 0;
}

void Bank::light_sign(Vector3 eye,float lamps) const {
    if(!found_ || lamps<.05F || std::hypot(eye.x-center_.x,eye.z-center_.z)>150) return;
    Color light=Fade({255,208,121,255},lamps);
    for(float y:{4.12F,5.5F})
        DrawLine3D(world_point({-6.15F,y,-12.05F}),world_point({6.15F,y,-12.05F}),light);
    for(int i=0;i<10;++i) {
        auto tip=[&](int k) {
            float r=(k%2 ? .71F : 1.6F);
            return world_point({r*std::sin(k*PI/5),48.46F+r*std::cos(k*PI/5),-11.86F});
        };
        DrawTriangle3D(world_point({0,48.46F,-11.86F}),tip(i),tip(i+1),light);
    }
}
}
