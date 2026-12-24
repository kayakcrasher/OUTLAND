#include "outland/input/NativeTouch.hpp"
#include "outland/game/PlayUI.hpp"
#include "outland/input/PointerEvents.hpp"
#include "outland/game/combat/WeaponDefinition.hpp"
#include <algorithm>
#include <cmath>
#include <string>
#include <sstream>
#include "outland/ui/HudText.hpp"   // (last: HUD text in the X-system where the font lacks ĉ ĝ ĥ ĵ ŝ ŭ)
namespace outland::game {
namespace {
float scale(int w,int h) { return std::max(.1F,std::min(w/900.0F,h/720.0F)); }
Rectangle box(float x,float y,float w,float h,int width,int height) {
    const float s=scale(width,height);
    return {(width-900*s)/2+x*s,(height-720*s)/2+y*s,w*s,h*s};
}
void label(Rectangle r,const char* text,int size,Color color) {
    const float s=r.height/46;
    DrawRectangleRec(r,Color{40,65,44,255});DrawRectangleLinesEx(r,1,LIGHTGRAY);
    DrawText(text,static_cast<int>(r.x+8*s),static_cast<int>(r.y+12*s),std::max(10,static_cast<int>(size*s)),color);
}
}
Rectangle PlayUI::result_button(int i,int w,int h) { return box(i==0 ? 200 : 460,440,240,46,w,h); }
#ifndef OUTLAND_SHOPPING
// The shop (900 x 720 logical, centred): the list on the left, the chosen item on the right.
Rectangle PlayUI::shop_row(int i,int w,int h) { return box(30,146+i*58,520,52,w,h); }
Rectangle PlayUI::shop_button(int i,int w,int h) {
    switch(i) {
    case 1: return box(570,500,145,56,w,h);   // BUY
    case 2: return box(725,500,145,56,w,h);   // SELL
    case 4: return box(30,500,110,44,w,h);    // PREV
    case 5: return box(440,500,110,44,w,h);   // NEXT
    default: return box(770,80,100,44,w,h);   // CLOSE (3: the old LEAVE, the same)
    }
}
#endif
std::vector<Vector2> PlayUI::clicks(bool focused) {
    std::vector<Vector2> out; std::unordered_set<int> current;
    const auto buffered=input::PointerEvents::presses();
    if(focused && !warm_) for(const auto& p:buffered) out.push_back(p);
    const int count=std::max(0,outland::input::touch_count());
    for(int i=0;i<count;++i) {
        const int id=outland::input::touch_id(i);
        if(id<0 || !current.insert(id).second) continue;
        if(focused && !warm_ && buffered.empty() && !previous_.contains(id)) out.push_back(outland::input::touch_position(i));
    }
    if(focused && !warm_ && buffered.empty() && count==0 && previous_.empty() && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) out.push_back(GetMousePosition());
    previous_=std::move(current);return out;
}
ResultAction PlayUI::result_input(int w,int h,bool focused) {
    ResultAction result=ResultAction::None;
    for(const auto& p:clicks(focused)) {
        if(CheckCollisionPointRec(p,result_button(0,w,h))) result=ResultAction::Restart;
        if(CheckCollisionPointRec(p,result_button(1,w,h))) result=ResultAction::Home;
    }
    if(focused && !warm_) {
        if(IsKeyPressed(KEY_ENTER)) result=ResultAction::Restart;
        if(IsKeyPressed(KEY_H)) result=ResultAction::Home;
    }
    warm_=false;return result;
}
#ifndef OUTLAND_SHOPPING
ShopAction PlayUI::shop_input(const economy::Economy& economy,const economy::Shop& shop,int w,int h,bool focused) {
    std::vector<std::size_t> choices;
    for(std::size_t i=0;i<economy.offers().size();++i) if(economy.offers()[i].kind==shop.kind) choices.push_back(i);
    ShopAction action;
    if(choices.empty()) {action.close=true;return action;}
    selected_=std::min(selected_,choices.size()-1);page_=std::min(page_,(choices.size()-1)/6);
    for(const auto& p:clicks(focused)) {
        for(int row=0;row<6;++row) if(page_*6+row<choices.size() && CheckCollisionPointRec(p,shop_row(row,w,h))) selected_=page_*6+row;
        for(int i=0;i<6;++i) if(CheckCollisionPointRec(p,shop_button(i,w,h))) {
            if(i==0) action.close=true;
            if(i==1) action.buy=true;
            if(i==2) action.sell=true;
            if(i==3) action.close=true;
            if(i==4 && page_>0) {--page_;selected_=page_*6;}
            if(i==5 && page_<(choices.size()-1)/6) {++page_;selected_=page_*6;}
        }
    }
    if(focused && !warm_) {
        action.close|=IsKeyPressed(KEY_I);action.buy|=IsKeyPressed(KEY_ENTER);action.sell|=IsKeyPressed(KEY_DELETE);
        if(IsKeyPressed(KEY_DOWN)) selected_=std::min(selected_+1,choices.size()-1);
        if(IsKeyPressed(KEY_UP) && selected_>0) --selected_;
        page_=selected_/6;
    }
    action.offer=choices[selected_];warm_=false;return action;
}
#endif
int PlayUI::draw_objective(const ModeSession& session,int width) {
    constexpr int font=16,top=108,line_height=20;
    // The play modes need no standing banner (it only cluttered the screen - "be the last
    // survivor" goes without saying); the space it took closes up.
    if(session.mode()==GameMode::Explore || session.mode()==GameMode::BattleRoyale) return top-8;
    std::istringstream words(session.objective());std::string word,line;std::vector<std::string> lines;
    while(words>>word) {
        const auto candidate=line.empty() ? word : line+" "+word;
        if(!line.empty() && MeasureText(candidate.c_str(),font)>width-32) {lines.push_back(line);line=word;}
        else line=candidate;
    }
    if(!line.empty()) lines.push_back(line);
    const int bottom=top+static_cast<int>(lines.size())*line_height+8;
    DrawRectangle(8,top-4,std::max(1,width-16),bottom-top+4,Fade(BLACK,.65F));
    for(std::size_t i=0;i<lines.size();++i) DrawText(lines[i].c_str(),width/2-MeasureText(lines[i].c_str(),font)/2,
        top+static_cast<int>(i)*line_height,font,GOLD);
    return bottom;
}
void PlayUI::draw_result(const ModeSession& session,int w,int h) const {
    DrawRectangle(0,0,w,h,Fade(BLACK,.87F));
    const char* title=session.phase()==SessionPhase::Won ? (session.squad_won() ? "YOUR SIDE WINS" : "YOU WIN - LAST SURVIVOR") : "YOU DIED";
    const int font=std::max(14,static_cast<int>(30*scale(w,h)));
    DrawText(title,w/2-MeasureText(title,font)/2,h/2-80,font,session.phase()==SessionPhase::Won ? GOLD : RED);
    if(session.mode()==GameMode::BattleRoyale) {
        const auto& result=session.result();
        const char* text=TextFormat("PLACEMENT #%d / %d   KILLS %d   %s",result.placement,result.participants,result.kills,ai::bot_level_name(result.difficulty));
        DrawText(text,w/2-MeasureText(text,font/2)/2,h/2-30,font/2,RAYWHITE);
    } else DrawText("Your inventory and kronoj are kept. Respawn to continue exploring.",w/2-std::min(w/2-10,260),h/2-25,std::max(10,font/2),RAYWHITE);
    label(result_button(0,w,h),session.mode()==GameMode::BattleRoyale ? "RESTART / ENTER" : "RESPAWN / ENTER",18,WHITE);
    label(result_button(1,w,h),"HOME / H",18,WHITE);
}
#ifndef OUTLAND_SHOPPING
namespace {
Color category_colour(inventory::ItemCategory c) {
    switch(c) {
    case inventory::ItemCategory::Weapon: return {96,128,72,255};
    case inventory::ItemCategory::Ammo: return {176,140,60,255};
    case inventory::ItemCategory::Medical: return {176,56,56,255};
    case inventory::ItemCategory::Food: return {196,120,52,255};
    case inventory::ItemCategory::Water: return {60,120,180,255};
    case inventory::ItemCategory::Container: return {128,92,60,255};
    case inventory::ItemCategory::Furniture: return {160,136,100,255};
    default: return {110,116,124,255};
    }
}
const char* category_badge(inventory::ItemCategory c) {
    switch(c) {
    case inventory::ItemCategory::Weapon: return "GUN";
    case inventory::ItemCategory::Ammo: return "AMMO";
    case inventory::ItemCategory::Medical: return "MED";
    case inventory::ItemCategory::Food: return "FOOD";
    case inventory::ItemCategory::Water: return "H2O";
    case inventory::ItemCategory::Container: return "BAG";
    case inventory::ItemCategory::Furniture: return "HOME";
    default: return "KIT";
    }
}
// Each kind of shop's colour and its line under the name.
Color shop_colour(const std::string& kind) {
    if(kind=="guns") return {120,190,96,255};
    if(kind=="medical") return {236,110,110,255};
    if(kind=="fishing" || kind=="fishmarket") return {110,180,226,255};
    if(kind=="grocery") return {150,210,110,255};
    if(kind=="pub") return {226,170,90,255};
    return GOLD;
}
const char* shop_line(const std::string& kind) {
    if(kind=="guns") return "Por Dio, Patrujo kaj Kalibro!   Guns and rounds, cash on the counter.";
    if(kind=="medical") return "Bandages, kits and medicine.";
    if(kind=="fishing") return "Rods, bait and tackle for Verda's waters.";
    if(kind=="fishmarket") return "Today's catch, bought and sold by the kilo.";
    if(kind=="grocery") return "Fresh food and water.";
    if(kind=="pub") return "Food and drink.";
    if(kind=="hardware") return "Tools and supplies.";
    return "Supplies for the road. Sell what you find.";
}
std::string thousands(long long n) {
    std::string digits=std::to_string(n<0 ? -n : n),out;
    for(std::size_t i=0;i<digits.size();++i) {if(i && (digits.size()-i)%3==0) out+=' ';out+=digits[i];}
    return (n<0 ? "-" : "")+out;
}
}
void PlayUI::draw_shop(const economy::Economy& economy,const economy::Shop& shop,const economy::EconomyState& state,
                      const inventory::ItemRegistry& items,const inventory::Inventory& bag,const std::string& status,int w,int h) const {
    DrawRectangle(0,0,w,h,Fade(BLACK,.92F));
    const float s=scale(w,h);
    const auto size=[&](float n) {return std::max(10,static_cast<int>(n*s));};
    const auto text=[&](const std::string& t,float x,float y,float n,Color c) {
        const auto r=box(x,y,0,0,w,h);DrawText(t.c_str(),static_cast<int>(r.x),static_cast<int>(r.y),size(n),c);};
    const auto text_right=[&](const std::string& t,float right,float y,float n,Color c) {
        const auto r=box(right,y,0,0,w,h);DrawText(t.c_str(),static_cast<int>(r.x)-MeasureText(t.c_str(),size(n)),static_cast<int>(r.y),size(n),c);};
    const auto button=[&](Rectangle r,const std::string& caption,Color fill,Color ink,float n) {
        DrawRectangleRec(r,fill);DrawRectangleLinesEx(r,std::max(1.0F,s),Fade(WHITE,.25F));
        const int fs=size(n);
        DrawText(caption.c_str(),static_cast<int>(r.x+r.width/2-static_cast<float>(MeasureText(caption.c_str(),fs))/2),static_cast<int>(r.y+r.height/2-static_cast<float>(fs)/2),fs,ink);
    };
    // The header: the shop, its line; your money and bag.
    const Color tint=shop_colour(shop.kind);
    const auto head=box(20,66,860,70,w,h);
    DrawRectangleRec(head,Color{18,24,20,255});
    DrawRectangleRec({head.x,head.y+head.height-3*s,head.width,3*s},tint);
    text(shop.name,32,74,30,tint);
    text(shop_line(shop.kind),32,108,13,Color{170,176,168,255});
    text_right(thousands(state.money)+" kr",755,74,24,GOLD);
    text_right(TextFormat("BAG %d / %d",static_cast<int>(bag.state().stacks.size()),bag.capacity(items)),755,104,14,Color{170,176,168,255});
    button(shop_button(0,w,h),"CLOSE",Color{60,40,40,255},RAYWHITE,16);
    std::vector<const economy::Offer*> choices;
    for(const auto& o:economy.offers()) if(o.kind==shop.kind) choices.push_back(&o);
    if(choices.empty()) return;
    const std::size_t pages=(choices.size()+5)/6;
    // The list.
    for(int row=0;row<6;++row) {
        const auto i=page_*6+static_cast<std::size_t>(row);if(i>=choices.size()) break;
        const auto& o=*choices[i];const auto r=shop_row(row,w,h);
        const auto* item=items.find(o.item);
        const bool chosen=i==selected_;
        const int stock=economy.stock(state,shop,o),have=bag.count(o.item);
        DrawRectangleRec(r,chosen ? Color{44,66,46,255} : Color{30,36,32,255});
        if(chosen) {DrawRectangleRec({r.x,r.y,5*s,r.height},tint);DrawRectangleLinesEx(r,std::max(1.0F,s),Fade(tint,.6F));}
        const float y=146+static_cast<float>(row)*58;
        const auto icon=box(40,y+6,40,40,w,h);
        const auto cat=item ? item->category : inventory::ItemCategory::Utility;
        DrawRectangleRec(icon,category_colour(cat));
        const char* badge=category_badge(cat);
        DrawText(badge,static_cast<int>(icon.x+icon.width/2-static_cast<float>(MeasureText(badge,size(11)))/2),static_cast<int>(icon.y+icon.height/2-static_cast<float>(size(11))/2),size(11),RAYWHITE);
        text(item ? item->name : o.item,92,y+8,19,chosen ? WHITE : Color{226,226,218,255});
        text(std::string(item ? inventory::category_name(cat) : "")+(have>0 ? TextFormat("   ·   %d in your bag",have) : ""),92,y+31,12,Color{150,156,150,255});
        text_right(thousands(o.buy)+" kr",540,y+8,19,GOLD);
        if(stock<=0) text_right("SOLD OUT",540,y+31,12,Color{230,96,90,255});
        else text_right(TextFormat("%d in stock",stock),540,y+31,12,Color{150,156,150,255});
    }
    // Pages.
    button(shop_button(4,w,h),"< PREV",page_>0 ? Color{40,52,44,255} : Color{28,30,30,255},page_>0 ? RAYWHITE : GRAY,15);
    button(shop_button(5,w,h),"NEXT >",page_+1<pages ? Color{40,52,44,255} : Color{28,30,30,255},page_+1<pages ? RAYWHITE : GRAY,15);
    {
        const std::string pg=TextFormat("Page %d / %d",static_cast<int>(page_)+1,static_cast<int>(pages));
        const auto r=box(290,513,0,0,w,h);
        DrawText(pg.c_str(),static_cast<int>(r.x)-MeasureText(pg.c_str(),size(15))/2,static_cast<int>(r.y),size(15),Color{150,156,150,255});
    }
    // The chosen item.
    const auto& o=*choices[std::min(selected_,choices.size()-1)];
    const auto* item=items.find(o.item);
    const int stock=economy.stock(state,shop,o),have=bag.count(o.item);
    const auto panel=box(570,146,300,342,w,h);
    DrawRectangleRec(panel,Color{24,30,26,255});DrawRectangleLinesEx(panel,std::max(1.0F,s),Fade(tint,.35F));
    float y=158;
    const auto cat=item ? item->category : inventory::ItemCategory::Utility;
    text(item ? item->name : o.item,584,y,22,WHITE);y+=30;
    {
        const auto tag=box(584,y,0,0,w,h);const char* name=inventory::category_name(cat);
        const int fs=size(12),tw=MeasureText(name,fs);
        DrawRectangle(static_cast<int>(tag.x),static_cast<int>(tag.y),tw+static_cast<int>(12*s),fs+static_cast<int>(8*s),category_colour(cat));
        DrawText(name,static_cast<int>(tag.x+6*s),static_cast<int>(tag.y+4*s),fs,RAYWHITE);
        y+=32;
    }
    const auto row=[&](const std::string& what,const std::string& value,Color c) {
        text(what,584,y,14,Color{150,156,150,255});text_right(value,856,y,15,c);y+=22;};
    if(item && item->weapon) {
        const auto& gun=combat::definition(*item->weapon);
        row("Damage",gun.pellets>1 ? TextFormat("%d x %d",static_cast<int>(std::lround(gun.damage)),gun.pellets) : TextFormat("%d",static_cast<int>(std::lround(gun.damage))),RAYWHITE);
        row("Magazine",TextFormat("%d rounds",gun.magazine),RAYWHITE);
        row("Fire rate",TextFormat("%d / min",static_cast<int>(std::lround(60.0F/std::max(.01F,gun.interval)))),RAYWHITE);
        row("Mode",gun.launcher ? "Launcher" : gun.burst>0 ? TextFormat("Burst of %d",gun.burst) : gun.automatic ? "Automatic" : "Semi-auto",RAYWHITE);
        row("Reload",TextFormat("%.1f s",gun.reload_seconds),RAYWHITE);
        y+=6;
    } else if(item && item->stack_size>1) {
        row("Stacks to",TextFormat("%d",item->stack_size),RAYWHITE);
        y+=6;
    }
    row("In stock",stock>0 ? TextFormat("%d",stock) : "Sold out",stock>0 ? RAYWHITE : Color{230,96,90,255});
    row("In your bag",TextFormat("%d",have),RAYWHITE);
    row("Sells back for",thousands(o.sell)+" kr",Color{200,200,150,255});
    // BUY and SELL, with what each costs or pays; greyed when it can't be done.
    const bool can_buy=stock>0 && state.money>=o.buy, can_sell=have>0;
    button(shop_button(1,w,h),"BUY  "+thousands(o.buy)+" kr",can_buy ? Color{52,120,64,255} : Color{40,44,42,255},can_buy ? WHITE : GRAY,16);
    button(shop_button(2,w,h),"SELL  "+thousands(o.sell)+" kr",can_sell ? Color{120,92,40,255} : Color{40,44,42,255},can_sell ? WHITE : GRAY,16);
    if(!can_buy) text(stock<=0 ? "Sold out here" : "Not enough kronoj",574,560,12,Color{230,140,90,255});
    // What just happened, and the keys.
    if(!status.empty()) {
        const bool good=status.rfind("Bought",0)==0 || status.rfind("Sold",0)==0;
        text(status,30,580,17,good ? Color{140,220,140,255} : Color{240,180,100,255});
    }
    text("Tap an item, then BUY or SELL.   Keys: Up/Down choose, Enter buy, Delete sell, I close.",30,612,13,Color{120,126,120,255});
}
#endif
}
