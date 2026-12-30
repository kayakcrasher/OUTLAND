#include "outland/game/PlayUI.hpp"
#include "outland/input/Gamepad.hpp"
#include "outland/game/shopping/Reserve.hpp"
#include "outland/game/combat/WeaponDefinition.hpp"
#include <algorithm>
#include <cmath>
#include "outland/ui/HudText.hpp"

namespace outland::game {
namespace {
using Category=inventory::ItemCategory;
constexpr Color ink{13,26,34,255}, panel{25,43,53,255}, muted{164,190,198,255};
constexpr Color mint{104,231,189,255}, amber{255,196,107,255}, coral{255,134,126,255};

// Rows, hit testing and rendering share a single layout. Narrow screens
// stack the checkout below the list instead of shrinking both columns.
struct Layout {
    bool narrow;
    float s,x,y,width,height,list,detail,top,dw;
    Layout(int w,int h) {
        narrow=w<h*1.16F;
        height=narrow ? 900 : 720;
        s=std::min(h/height,w/(narrow ? 440.F : 960.F));
        width=std::min(w/s,narrow ? 740.F : 1340.F);
        x=(w-width*s)/2; y=(h-height*s)/2;
        list=narrow ? width-40 : width*.55F-30;
        detail=narrow ? 20 : list+40;
        dw=width-detail-20;
        top=narrow ? 536 : 166;
    }
    Rectangle box(float a,float b,float c,float d) const {return {x+s*a,y+s*b,s*c,s*d};}
    Rectangle row(int i) const {return box(20,(narrow?142:166)+i*(narrow?54:68),list,narrow?50:62);}
    Rectangle button(int i) const {
        const float half=(dw-10)/2;
        if(i==16 || i==17) return box(detail+dw-134+(i-16)*64,height-302,56,56);
        if(i>=10) return box(20+(i-10)*(width-34)/6,narrow?84:94,(width-70)/6,narrow?52:58);
        switch(i) {
        case 1: case 2: return box(detail+(i-1)*(half+10),height-140,half,72);
        case 4: case 5: return box(20+(i-4)*(list-112),narrow?470:582,112,narrow?54:70);
        case 6: case 7: case 8: case 9: return box(detail+(i-6)*(dw+8)/4,height-218,(dw-24)/4,64);
        default: return box(width-110,16,90,60);
        }
    }
};

int amount(int i,int limit) {
    switch(i) {
    case 6: return 1;
    case 7: return std::min(limit,5);
    case 8: return std::min(limit,10);
    default: return limit;
    }
}
bool visible(int i,int limit) {
    return i==6 || (i==7 && limit>5) || (i==8 && limit>10) || (i==9 && limit>1);
}
int group(Category c) {
    switch(c) {
    case Category::Food: case Category::Water: case Category::Medical: return 1;
    case Category::Ammo: return 2;
    case Category::Weapon: return 3;
    case Category::Furniture: return 5;
    default: return 4;
    }
}
struct Catalogue {
    const economy::Economy& e;
    const economy::Shop& shop;
    const inventory::ItemRegistry* items;
    std::size_t counts[6]{};
    // Economy::load accepts at most 1024 records. Cache the group once per
    // offer so drawing a late page doesn't look up each item six times.
    unsigned char groups[1024]{};
    int filter;
    Catalogue(const economy::Economy& market,const economy::Shop& store,const inventory::ItemRegistry* registry,int tab)
        : e(market),shop(store),items(registry),filter(tab) {
        for(std::size_t i=0;i<e.offers().size();++i) {
            const auto& o=e.offers()[i];
            if(o.kind!=shop.kind) continue;
            ++counts[0];
            if(items) if(const auto* item=items->find(o.item)) {
                groups[i]=static_cast<unsigned char>(group(item->category));
                ++counts[groups[i]];
            }
        }
        if(!counts[filter]) filter=0;
    }
    std::size_t index(std::size_t n) const {
        for(std::size_t i=0;i<e.offers().size();++i) {
            const auto& o=e.offers()[i];
            if(o.kind!=shop.kind) continue;
            if(filter && groups[i]!=filter) continue;
            if(!n) return i;
            --n;
        }
        return e.offers().size();
    }
};
}

Rectangle PlayUI::shop_row(int i,int w,int h) {return Layout(w,h).row(i);}
Rectangle PlayUI::shop_button(int i,int w,int h) {return Layout(w,h).button(i);}
ShopAction PlayUI::shop_input(const economy::Economy& e,const economy::Shop& shop,int w,int h,bool focused,
                              const inventory::ItemRegistry* items) {
    const Layout l(w,h);
    ShopAction a;
    Catalogue catalog(e,shop,items,filter_);
    filter_=catalog.filter;
    const auto count=catalog.counts[filter_];
    if(!count) {a.close=true;return a;}
    const auto select=[&](std::size_t i) {
        if(i!=selected_) {quantity_=1;a.changed=true;}
        selected_=i;page_=i/6;
    };
    select(std::min(selected_,count-1));
    const auto* item=items ? items->find(e.offers()[catalog.index(selected_)].item) : nullptr;
    const int limit=item ? item->stack_size : 1;
    const auto taps=clicks(focused);
    // A second finger must never confirm a selection in the same frame.
    if(!taps.empty()) {
        const auto tap=taps.front();
        for(int i=0;i<6;++i) if(CheckCollisionPointRec(tap,l.button(10+i)) && catalog.counts[i]) {
            catalog.filter=filter_=i;
            select(0);quantity_=1;a.changed=true;
        }
        for(int i=0;i<6;++i)
            if(page_*6+i<count && CheckCollisionPointRec(tap,l.row(i))) select(page_*6+i);
        if(CheckCollisionPointRec(tap,l.button(16)) && quantity_>1) {--quantity_;a.changed=true;}
        if(CheckCollisionPointRec(tap,l.button(17)) && quantity_<limit) {++quantity_;a.changed=true;}
        for(int i=0;i<10;++i) if(CheckCollisionPointRec(tap,l.button(i))) {
            if(i==0) a.close=true;
            if(i==1) a.buy=true;
            if(i==2) a.sell=true;
            if(i==4 && page_) select((page_-1)*6);
            if(i==5 && (page_+1)*6<count) select((page_+1)*6);
            if(i>=6 && visible(i,limit)) {quantity_=amount(i,limit);a.changed=true;}
        }
    } else if(focused && !warm_) {
        if(IsKeyPressed(KEY_I)) a.close=true;
        else if(IsKeyPressed(KEY_TAB)) {
            do {filter_=(filter_+1)%6;} while(!catalog.counts[filter_]);
            catalog.filter=filter_;select(0);quantity_=1;a.changed=true;
        }
        else if(IsKeyPressed(KEY_DOWN)) select(std::min(selected_+1,count-1));
        else if(IsKeyPressed(KEY_UP) && selected_) select(selected_-1);
        else if(IsKeyPressed(KEY_RIGHT) && quantity_<limit) {++quantity_;a.changed=true;}
        else if(IsKeyPressed(KEY_LEFT) && quantity_>1) {--quantity_;a.changed=true;}
        else if(IsKeyPressed(KEY_ENTER)) a.buy=true;
        else if(IsKeyPressed(KEY_DELETE)) a.sell=true;
        // A controller: up / down to choose, left / right how many, A buys, X sells, RB the next shelf (B leaves).
        else if(const int by=input::gamepad::menu_vertical();by) {
            if(by>0) select(std::min(selected_+1,count-1)); else if(selected_) select(selected_-1);
        }
        else if(const int more=input::gamepad::menu_horizontal();more && quantity_+more>=1 && quantity_+more<=limit) {quantity_+=more;a.changed=true;}
        else if(input::gamepad::menu_accept()) a.buy=true;
        else if(input::gamepad::pressed(GAMEPAD_BUTTON_RIGHT_FACE_LEFT)) a.sell=true;
        else if(input::gamepad::pressed(GAMEPAD_BUTTON_RIGHT_TRIGGER_1)) {
            do {filter_=(filter_+1)%6;} while(!catalog.counts[filter_]);
            catalog.filter=filter_;select(0);quantity_=1;a.changed=true;
        }
    }
    a.quantity=quantity_;a.offer=catalog.index(selected_);warm_=false;
    return a;
}

namespace {
void tile(Rectangle r,Color color) {DrawRectangleRounded(r,.18F,6,color);}
void label(Rectangle r,const char* value,float size,Color color,float align=0) {
    int font=std::max(8,static_cast<int>(size));
    while(font>6 && MeasureText(value,font)>r.width) --font;
    DrawText(value,static_cast<int>(r.x+(r.width-MeasureText(value,font))*align),
             static_cast<int>(r.y+(r.height-font)*.5F),font,color);
}
void icon(Rectangle r,Category cat) {
    const Color c=cat==Category::Medical ? coral : cat==Category::Ammo || cat==Category::Food ? amber :
                  cat==Category::Water ? SKYBLUE : mint;
    tile(r,Fade(c,.14F));
    const auto bar=[&](float x,float y,float w,float h,Color color) {
        DrawRectangleRec({r.x+r.width*x/32,r.y+r.height*y/32,r.width*w/32,r.height*h/32},color);
    };
    switch(cat) {
    case Category::Ammo:
        for(float x:{7.F,14.F,21.F}) {
            bar(x+1,7,2,4,c);bar(x,11,4,11,c);bar(x,23,4,2,c);
        } break;
    case Category::Weapon:
        bar(5,9,22,6,c);bar(6,14,6,10,c);bar(12,18,5,2,c);bar(16,14,2,5,c);break;
    case Category::Medical:
        bar(13,6,6,20,c);bar(6,13,20,6,c);break;
    case Category::Water:
        bar(13,5,6,3,c);bar(14,8,4,3,c);bar(10,11,12,16,c);bar(10,16,12,6,ink);break;
    case Category::Food:
        bar(8,7,16,2,c);bar(9,10,14,12,c);bar(8,23,16,2,c);bar(12,12,2,8,ink);break;
    case Category::Furniture:
        bar(7,6,3,20,c);bar(9,15,16,4,c);bar(22,18,3,8,c);break;
    case Category::Container:
        bar(12,5,8,4,c);bar(7,10,18,16,c);bar(10,17,12,2,ink);break;
    default:
        bar(12,7,8,4,c);bar(5,12,22,13,c);bar(5,17,22,2,ink);bar(14,16,4,4,c);
    }
}
}

void PlayUI::draw_shop(const economy::Economy& e,const economy::Shop& shop,const economy::EconomyState& state,
                       const inventory::ItemRegistry& items,const inventory::Inventory& bag,
                       const std::string& status,int w,int h) const {
    const Layout l(w,h);
    const auto text=[&](float x,float y,float width,float height,const char* value,float size,Color c,float align=0) {
        label(l.box(x,y,width,height),value,size*l.s,c,align);
    };
    const auto button=[&](int i,const char* value,Color bg,Color fg) {
        auto r=l.button(i);tile(r,bg);
        r.x+=6*l.s;r.width-=12*l.s;
        label(r,value,(i==1 || i==2 ? 23 : 20)*l.s,fg,.5F);
    };
    DrawRectangle(0,0,w,h,Fade(ink,.97F));
    DrawRectangleRec(l.box(0,0,l.width,l.height),ink);
    DrawRectangleRec(l.box(20,20,5,52),mint);
    text(38,14,l.width-330,56,shop.name.c_str(),32,WHITE);
    text(l.width-292,12,162,32,TextFormat("%lld kr",static_cast<long long>(state.money)),26,amber,1);
    text(l.width-292,46,162,26,TextFormat("Bag %d / %d",shopping::used(bag,items),bag.capacity(items)),19,muted,1);
    button(0,"Close",panel,WHITE);
    const Catalogue catalog(e,shop,&items,filter_);
    const auto count=catalog.counts[catalog.filter];
    const char* tabs[]={"All","Supplies","Ammo","Guns","Gear","Home"};
    for(int i=0;i<6;++i) {
        const bool active=catalog.filter==i;
        button(10+i,tabs[i],active ? mint : panel,active ? ink : catalog.counts[i] ? WHITE : GRAY);
    }
    if(!count) return;
    const auto pages=(count+5)/6;
    const auto page=std::min(page_,pages-1);
    for(int row=0;row<6;++row) {
        const auto i=page*6+row;
        if(i>=count) break;
        const auto& offer=e.offers()[catalog.index(i)];
        const auto* item=items.find(offer.item);
        if(!item) continue;
        const auto r=l.row(row);
        const bool active=i==selected_;
        tile(r,active ? Color{30,76,77,255} : panel);
        if(active) DrawRectangleRoundedLinesEx(r,.18F,6,std::max(1.F,l.s*2),mint);
        const float y=(r.y-l.y)/l.s, rh=r.height/l.s;
        const int left=e.stock(state,shop,offer);
        icon(l.box(32,y+(rh-46)/2,46,46),item->category);
        text(90,y+3,l.list-213,rh*.52F,item->name.c_str(),23,active ? mint : WHITE);
        text(90,y+rh*.52F,l.list-213,rh*.43F,TextFormat("%s   /   %d owned",inventory::category_name(item->category),bag.count(offer.item)),17,muted);
        text(l.list-128,y+3,132,rh*.52F,TextFormat("%d kr",offer.buy),22,WHITE,1);
        text(l.list-128,y+rh*.52F,132,rh*.43F,left ? TextFormat("%d left",left) : "Sold out",17,left ? muted : coral,1);
    }
    button(4,"< Prev",panel,page ? WHITE : GRAY);
    button(5,"Next >",panel,page+1<pages ? WHITE : GRAY);
    text(132,l.narrow?470:582,l.list-224,l.narrow?54:70,TextFormat("%d / %d",int(page+1),int(pages)),21,muted,.5F);

    const auto& o=e.offers()[catalog.index(std::min(selected_,count-1))];
    const auto* item=items.find(o.item);
    if(!item) return;
    const int have=bag.count(o.item),stock=e.stock(state,shop,o);
    const int qty=std::clamp(quantity_,1,item->stack_size);
    const long long cost=1LL*qty*o.buy,payout=1LL*qty*o.sell;
    const float x=l.detail,y=l.top,d=l.dw;
    tile(l.box(x,y,d,l.height-y-234),panel);
    if(!l.narrow) icon(l.box(x+18,y+18,72,72),item->category);
    const float inset=l.narrow?14:104;
    text(x+inset,y+8,d-inset-12,36,item->name.c_str(),27,WHITE);
    const bool ammo=item->category==Category::Ammo;
    text(x+inset,y+44,d-inset-12,30,ammo ? "Ammo reserve  /  0 bag slots" :
        TextFormat("%s   /   Stack of %d",inventory::category_name(item->category),item->stack_size),18,ammo ? amber : mint);
    if(!l.narrow) {
        DrawRectangleRec(l.box(x+18,y+96,d-36,2),Fade(muted,.25F));
        float line=y+100;
        const auto info=[&](const char* name,const char* value) {
            text(x+18,line,d*.45F,30,name,18,muted);
            text(x+d*.48F,line,d*.52F-18,30,value,18,WHITE,1);
            line+=29;
        };
        if(item->weapon && item->category==Category::Weapon) {
            const auto& gun=combat::definition(*item->weapon);
            info("Damage",TextFormat("%.0f x %d",gun.damage,gun.pellets));
            info("Magazine",TextFormat("%d rounds",gun.magazine));
            info("Fire rate",TextFormat("%.0f / min",60.F/std::max(.01F,gun.interval)));
            info("Reload",TextFormat("%.1f s",gun.reload_seconds));
            info("Mode",gun.launcher ? "Launcher" : gun.burst ? "Burst" : gun.automatic ? "Automatic" : "Semi-auto");
        } else {
            info("In stock",TextFormat("%d",stock));
            info("You own",TextFormat("%d",have));
            info("Unit price",TextFormat("%d kr",o.buy));
            info("Sell each",o.sell ? TextFormat("%d kr",o.sell) : "Unavailable");
            if(item->capacity_bonus) info("Bag upgrade",TextFormat("+%d slots",item->capacity_bonus));
        }
    }
    if(item->stack_size>1) {
        button(16,"-",ink,qty>1 ? WHITE : GRAY);
        button(17,"+",ink,qty<item->stack_size ? WHITE : GRAY);
    }
    text(x+14,l.height-298,d-156,27,TextFormat("Quantity   %d",qty),20,WHITE);
    text(x+14,l.height-272,d-156,30,cost>state.money ? TextFormat("Short by %lld kr",cost-state.money) :
         TextFormat("After purchase   %lld kr",state.money-cost),18,cost>state.money ? coral : mint);
    if(item->stack_size==1) {
        text(x,l.height-218,d,64,"Sold individually",19,muted,.5F);
    } else for(int i=6;i<=9;++i) if(visible(i,item->stack_size)) {
        const int n=amount(i,item->stack_size);
        button(i,TextFormat("x%d",n),qty==n ? mint : panel,qty==n ? ink : WHITE);
    }
    const int used=shopping::used(bag,items);
    int room=(ammo ? shopping::reserve_limit-(static_cast<int>(bag.state().stacks.size())-used)
                   : bag.capacity(items)-used)*item->stack_size;
    for(const auto& stack:bag.state().stacks)
        if(stack.item==o.item) room+=item->stack_size-stack.quantity;
    const bool owned=item->category==Category::Weapon && have;
    const bool buy=stock>=qty && cost<=state.money && room>=qty && !owned;
    const bool sell=have>=qty && o.sell>0;
    button(1,stock<qty ? (stock ? "Low stock" : "Sold out") : owned ? "Owned" :
           room<qty ? (ammo ? "Reserve full" : "Bag full") : TextFormat("Buy  %lld kr",cost),buy ? mint : panel,buy ? ink : muted);
    button(2,o.sell ? TextFormat("Sell  %lld kr",payout) : "No resale",sell ? amber : panel,sell ? ink : muted);
    const bool good=status.starts_with("Bought ") || status.starts_with("Sold ");
    text(20,l.height-57,l.width-40,45,status.empty() ?
         (l.narrow ? "Select an item and quantity" : "Tab   Category     Up / Down   Select     Left / Right   Quantity     Enter   Buy     Delete   Sell     I   Close") :
         status.c_str(),19,status.empty() ? muted : good && status.find("FAILED")==std::string::npos ? mint : coral,.5F);
}
}
