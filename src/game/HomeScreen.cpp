#include "outland/input/NativeTouch.hpp"
#include "outland/game/HomeScreen.hpp"
#include "outland/input/Gamepad.hpp"
#include "outland/input/PointerEvents.hpp"
#include "outland/net/LanSession.hpp"
#include "outland/platform/Runtime.hpp"
#include <algorithm>
#include <array>
#include "outland/ui/HudText.hpp"   // (last: HUD text in the X-system where the font lacks ĉ ĝ ĥ ĵ ŝ ŭ)
namespace outland::game {
namespace {
#ifdef OUTLAND_DEV_TOOLS
constexpr std::array<GameMode,3> modes{GameMode::BattleRoyale,GameMode::Explore,GameMode::DevLab};
constexpr const char* labels[]{"BATTLE ROYALE","CAMPAIGN","CREATIVE BUILDER (DEV)"};
#else
constexpr std::array<GameMode,2> modes{GameMode::BattleRoyale,GameMode::Explore};
constexpr const char* labels[]{"BATTLE ROYALE","CAMPAIGN"};
#endif
void draw_text(const char* text,int x,int y,int size,Color color) { DrawText(text,x,y,size,color); }
int measure(const char* text,int size) { return MeasureText(text,size); }
float scale(int w,int h) { return std::max(.1F,std::min(w/900.0F,h/720.0F)); }
Rectangle box(float x,float y,float w,float h,int width,int height) {
    const float s=scale(width,height);return {(width-900*s)/2+x*s,(height-720*s)/2+y*s,w*s,h*s};
}
void button(Rectangle r,const char* text,float s) {
    const bool hovered=CheckCollisionPointRec(GetMousePosition(),r);
    DrawRectangleRounded(r,.15F,8,hovered ? Color{80,100,72,240} : Color{38,45,38,230});
    DrawRectangleRoundedLines(r,.15F,8,WHITE);
    const int font=std::max(10,static_cast<int>(22*s));
    draw_text(text,static_cast<int>(r.x+r.width/2-measure(text,font)/2),static_cast<int>(r.y+(r.height-font)/2),font,RAYWHITE);
}
}
#ifdef OUTLAND_TITLE
// Down the left side on a wide screen, the island to the right of it; in the middle on a tall one.
namespace {
bool wide(int w,int h) { return w*4>=h*5; }
float edge(int w,int h) { const float s=scale(w,h);return wide(w,h) ? 64*s : (w-560*s)/2; }
Rectangle row(float x,float y,float width,float height,int w,int h) {
    const float s=scale(w,h);return {edge(w,h)+x*s,(h-720*s)/2+y*s,width*s,height*s};
}
}
Rectangle HomeScreen::mode_button(int index,int w,int h) { return row(0,272+index*72.0F,396,62,w,h); }
Rectangle HomeScreen::difficulty_button(int w,int h) { return row(408,272,152,62,w,h); }
Rectangle HomeScreen::lan_button(int w,int h) { return mode_button(static_cast<int>(modes.size()),w,h); }
Rectangle HomeScreen::slot_button(int index,int w,int h) { return row(0,272+index*92.0F,456,80,w,h); }
Rectangle HomeScreen::erase_button(int index,int w,int h) { return row(468,272+index*92.0F+18,92,44,w,h); }
Rectangle HomeScreen::back_button(int w,int h) { return row(0,560,200,52,w,h); }
Rectangle HomeScreen::settings_button(int w,int h) {
    const float s=scale(w,h);return {w-(150+(wide(w,h) ? 24.0F : 16.0F))*s,24*s,150*s,44*s};
}
#else
Rectangle HomeScreen::mode_button(int index,int w,int h) { return box(240,290+index*72,420,58,w,h); }
Rectangle HomeScreen::difficulty_button(int w,int h) { return box(300,225,300,46,w,h); }
// LAN play (friends on the same Wi-Fi), under the modes; not in the browser (no LAN sockets there).
Rectangle HomeScreen::lan_button(int w,int h) { return mode_button(static_cast<int>(modes.size()),w,h); }
Rectangle HomeScreen::slot_button(int index,int w,int h) { return box(150,250+index*96,520,80,w,h); }
Rectangle HomeScreen::erase_button(int index,int w,int h) { return box(684,250+index*96+18,96,44,w,h); }
Rectangle HomeScreen::back_button(int w,int h) { return box(330,560,240,52,w,h); }
Rectangle HomeScreen::settings_button(int w,int h) { return box(730,24,150,44,w,h); }
#endif
std::vector<Rectangle> HomeScreen::focusable(int w,int h) const {
    std::vector<Rectangle> out;
    if(slots_open_) {
        for(int i=0;i<slot_count;++i) out.push_back(slot_button(i,w,h));
        out.push_back(back_button(w,h));
        return out;
    }
    out.push_back(difficulty_button(w,h));
    for(int i=0;i<static_cast<int>(modes.size());++i) out.push_back(mode_button(i,w,h));
    if(net::LanSession::supported()) out.push_back(lan_button(w,h));
    out.push_back(settings_button(w,h));
    return out;
}
GameMode HomeScreen::update(int w,int h) {
    std::vector<Vector2> points;
    const auto buffered=input::PointerEvents::presses();
    points.assign(buffered.begin(),buffered.end());std::unordered_set<int> current;
    const int count=std::max(0,outland::input::touch_count());
    for(int i=0;i<count;++i) {
        const int id=outland::input::touch_id(i);
        if(id>=0 && current.insert(id).second && buffered.empty() && !previous_.contains(id)) points.push_back(outland::input::touch_position(i));
    }
    if(buffered.empty() && count==0 && previous_.empty() && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) points.push_back(GetMousePosition());
    previous_=std::move(current);
    // A controller: the D-pad or stick moves the highlight, A presses it (as a click on it would).
    {
        const auto items=focusable(w,h);
        if(focus_>=static_cast<int>(items.size())) focus_=-1;
        if(const int step=input::gamepad::menu_vertical();step!=0) focus_=input::gamepad::move_focus(focus_,step,static_cast<int>(items.size()));
        if(input::gamepad::menu_accept()) {
            if(focus_<0) focus_=0;
            else {const auto r=items[static_cast<std::size_t>(focus_)];points.push_back({r.x+r.width/2,r.y+r.height/2});}
        }
    }
    if(slots_open_) {
        // The campaign's save slots.
        for(const auto p:points) {
            if(CheckCollisionPointRec(p,back_button(w,h))) {slots_open_=false;erase_armed_=0;focus_=-1;return GameMode::Home;}
            for(int i=0;i<slot_count;++i) {
                if(slots_[static_cast<std::size_t>(i)].used && CheckCollisionPointRec(p,erase_button(i,w,h))) {
                    if(erase_armed_==i+1 && GetTime()<erase_until_) {erase_=i+1;erase_armed_=0;}
                    else {erase_armed_=i+1;erase_until_=GetTime()+4;}
                    return GameMode::Home;
                }
                if(CheckCollisionPointRec(p,slot_button(i,w,h))) {
                    slot_=i+1;erase_armed_=0;
                    // (The slots stay open behind: BACK from the character screen returns to them.)
                    if(!slots_[static_cast<std::size_t>(i)].used) {new_=i+1;return GameMode::Home;}
                    slots_open_=false;focus_=-1;return GameMode::Explore;
                }
            }
        }
        if(IsKeyPressed(KEY_ESCAPE) || input::gamepad::back_pressed()) {slots_open_=false;focus_=-1;}
        return GameMode::Home;
    }
    for(const auto p:points) {
        if(CheckCollisionPointRec(p,difficulty_button(w,h))) {
            bot_level_=bot_level_==ai::BotLevel::Easy ? ai::BotLevel::Medium : bot_level_==ai::BotLevel::Medium ? ai::BotLevel::Hard : ai::BotLevel::Easy;
            return GameMode::Home;
        }
        for(int i=0;i<static_cast<int>(modes.size());++i) if(CheckCollisionPointRec(p,mode_button(i,w,h))) {
            if(modes[i]==GameMode::Explore) {
                if(auto_slot_>0) {slot_=auto_slot_;return GameMode::Explore;}
                slots_open_=true;erase_armed_=0;if(focus_>=0) focus_=0;return GameMode::Home;
            }
            selected_=modes[i];return selected_;
        }
        if(net::LanSession::supported() && CheckCollisionPointRec(p,lan_button(w,h))) {lan_=true;return GameMode::Home;}
        if(CheckCollisionPointRec(p,settings_button(w,h))) {settings_=true;return GameMode::Home;}
    }
    return GameMode::Home;
}
#ifdef OUTLAND_TITLE
void HomeScreen::draw(int w,int h) const {
    const float s=scale(w,h);
    const Font plain=GetFontDefault();
    const Font& text=text_font_ && text_font_->texture.id ? *text_font_ : plain;
    const Font& big=title_font_ && title_font_->texture.id ? *title_font_ : text;
    const auto write=[](const Font& font,const char* what,float x,float y,float size,Color ink,float spacing=0){DrawTextEx(font,what,{x,y},size,spacing,ink);};
    const auto width_of=[](const Font& font,const char* what,float size,float spacing=0){return MeasureTextEx(font,what,size,spacing).x;};
    constexpr Color ink{246,244,234,255},soft{190,202,192,255},gold{236,184,84,255};
    if(!over_scene_) {ClearBackground(Color{16,26,24,255});DrawRectangleGradientV(0,0,w,h,Color{38,62,66,255},Color{14,20,18,255});}
    // The page's own shade: dark under the words, clear over the island.
    if(wide(w,h)) DrawRectangleGradientH(0,0,static_cast<int>(w*.66F),h,Color{8,14,14,226},Color{8,14,14,0});
    else DrawRectangle(0,0,w,h,Color{8,14,14,150});

    const float left=edge(w,h),top=(h-720*s)/2;
    const float letters=92*s;
    write(big,"OUTLAND",left-3*s,top+76*s,letters,ink,letters*.04F);
    DrawRectangleRec({left,top+178*s,64*s,std::max(2.0F,4*s)},gold);
    write(text,"BONVENON AL VERDA",left+78*s,top+170*s,20*s,soft,2.4F*s);
    const char* version=platform::version_label();
    const float tiny=std::max(9.0F,13*s);
    write(text,version,w-width_of(text,version,tiny)-14*s,h-tiny-10*s,tiny,Color{200,208,200,150});

    // One row: a dark glass plate, gold at its edge while pointed at.
    const auto items=focusable(w,h);
    const auto plate=[&](Rectangle r,bool dim=false) {
        bool lit=CheckCollisionPointRec(GetMousePosition(),r);
        if(focus_>=0 && focus_<static_cast<int>(items.size())) {const auto f=items[static_cast<std::size_t>(focus_)];lit=lit || (f.x==r.x && f.y==r.y);}
        DrawRectangleRounded(r,.12F,6,lit ? Color{44,72,58,238} : dim ? Color{14,22,20,150} : Color{14,22,20,196});
        DrawRectangleRoundedLinesEx(r,.12F,6,1,lit ? gold : Color{255,255,255,38});
        if(lit) DrawRectangleRec({r.x,r.y+r.height*.2F,std::max(3.0F,4*s),r.height*.6F},gold);
        return lit;
    };
    const auto centred=[&](Rectangle r,const char* what,float size,Color c){write(text,what,r.x+(r.width-width_of(text,what,size))/2,r.y+(r.height-size)/2,size,c);};
    // (A name or a line too long for its row is drawn smaller.)
    const auto fitted=[&](const char* what,float x,float y,float size,float room,Color c){
        const float is=width_of(text,what,size);if(is>room) size*=room/is;
        write(text,what,x,y,size,c);
    };
    if(slots_open_) {
        write(text,"CAMPAIGN",left,top+216*s,24*s,ink,1*s);
        write(text,"Choose a save slot",left+width_of(text,"CAMPAIGN",24*s,1*s)+16*s,top+222*s,16*s,soft);
        for(int i=0;i<slot_count;++i) {
            const auto& slot=slots_[static_cast<std::size_t>(i)];
            const auto r=slot_button(i,w,h);
            plate(r,!slot.used);
            const char* action=slot.used ? "CONTINUE" : "NEW GAME";
            const float small=14*s,side=width_of(text,action,small)+36*s;
            fitted(slot.title.empty() ? TextFormat("SLOT %d",i+1) : slot.title.c_str(),r.x+20*s,r.y+15*s,22*s,r.width-side-24*s,ink);
            fitted(slot.detail.c_str(),r.x+20*s,r.y+47*s,14.5F*s,r.width-40*s,soft);
            write(text,action,r.x+r.width-side+18*s,r.y+19*s,small,gold);
            if(slot.used) {
                const auto e=erase_button(i,w,h);
                const bool armed=erase_armed_==i+1 && GetTime()<erase_until_;
                DrawRectangleRounded(e,.2F,6,armed ? Color{170,40,36,255} : Color{52,24,22,190});
                centred(e,armed ? "SURE?" : "ERASE",small,ink);
            }
        }
        const auto back=back_button(w,h);
        plate(back);centred(back,"BACK",18*s,ink);
        write(text,"The game saves itself as you play. SAVE GAME in the menu saves now.",left,top+636*s,14*s,soft);
        return;
    }
    const auto entry=[&](Rectangle r,const char* name,const char* about) {
        const bool lit=plate(r);
        write(text,name,r.x+20*s,r.y+10*s,23*s,ink,.6F*s);
        fitted(about,r.x+20*s,r.y+37*s,14*s,r.width-60*s,soft);
        const float x=r.x+r.width-24*s,y=r.y+r.height/2,a=6*s;   // an arrow
        DrawLineEx({x-a/2,y-a},{x+a/2,y},2*s,lit ? gold : Color{255,255,255,120});
        DrawLineEx({x+a/2,y},{x-a/2,y+a},2*s,lit ? gold : Color{255,255,255,120});
    };
    constexpr const char* abouts[]{"100 drop in. The last one standing wins.","Come home to Verda. Three save slots.","Build on the island"};
    for(int i=0;i<static_cast<int>(modes.size());++i) entry(mode_button(i,w,h),modes[static_cast<std::size_t>(i)]==GameMode::DevLab ? "CREATIVE BUILDER" : labels[i],abouts[i]);
    if(net::LanSession::supported()) entry(lan_button(w,h),"LAN PLAY","Everyone on the same Wi-Fi, one island");
    const auto level=difficulty_button(w,h);
    plate(level);
    write(text,"BOTS",level.x+16*s,level.y+12*s,13*s,soft,1*s);
    write(text,ai::bot_level_name(bot_level_),level.x+16*s,level.y+31*s,19*s,gold);
    const auto settings=settings_button(w,h);
    plate(settings);centred(settings,"SETTINGS",16*s,ink);
    if(input::gamepad::available()) write(text,"D-pad or stick to choose, A to play",left,top+672*s,14*s,soft);
}
#else
void HomeScreen::draw(int w,int h) const {
    ClearBackground(Color{24,31,25,255});DrawRectangleGradientV(0,0,w,h,Color{52,73,56,255},Color{17,20,17,255});
    const float s=scale(w,h);const auto title=box(0,70,900,80,w,h);
    const int size=std::max(16,static_cast<int>(72*s));
    draw_text("OUTLAND",w/2-measure("OUTLAND",size)/2,static_cast<int>(title.y),size,RAYWHITE);
    const auto subtitle=box(0,165,900,40,w,h);const int small=std::max(10,static_cast<int>(22*s));
    draw_text("BONVENON AL VERDA",w/2-measure("BONVENON AL VERDA",small)/2,static_cast<int>(subtitle.y),small,LIGHTGRAY);
    // The build, bottom right: playtest notes say which one they are about.
    const int tiny=std::max(9,static_cast<int>(14*s));
    const char* version=platform::version_label();
    draw_text(version,w-measure(version,tiny)-static_cast<int>(10*s),h-tiny-static_cast<int>(8*s),tiny,Color{130,140,128,255});
    if(slots_open_) {
        // CAMPAIGN: the three save slots.
        const auto heading=box(0,200,900,30,w,h);const int head=std::max(12,static_cast<int>(26*s));
        const char* heading_text="CAMPAIGN - CHOOSE A SAVE SLOT";
        draw_text(heading_text,w/2-measure(heading_text,head)/2,static_cast<int>(heading.y),head,Color{185,202,139,255});
        for(int i=0;i<slot_count;++i) {
            const auto& slot=slots_[static_cast<std::size_t>(i)];
            const auto r=slot_button(i,w,h);
            const bool hovered=CheckCollisionPointRec(GetMousePosition(),r);
            DrawRectangleRounded(r,.12F,8,hovered ? Color{80,100,72,240} : Color{38,45,38,230});
            DrawRectangleRoundedLines(r,.12F,8,slot.used ? WHITE : Color{150,160,140,255});
            const int big=std::max(10,static_cast<int>(22*s)),small=std::max(9,static_cast<int>(15*s));
            const char* title=slot.title.empty() ? TextFormat("SLOT %d",i+1) : slot.title.c_str();
            draw_text(title,static_cast<int>(r.x+18*s),static_cast<int>(r.y+14*s),big,RAYWHITE);
            draw_text(slot.detail.c_str(),static_cast<int>(r.x+18*s),static_cast<int>(r.y+46*s),small,slot.used ? LIGHTGRAY : Color{185,202,139,255});
            const char* action=slot.used ? "CONTINUE" : "NEW GAME";
            draw_text(action,static_cast<int>(r.x+r.width-measure(action,small)-16*s),static_cast<int>(r.y+16*s),small,Color{230,170,60,255});
            if(slot.used) {
                const auto e=erase_button(i,w,h);
                const bool armed=erase_armed_==i+1 && GetTime()<erase_until_;
                DrawRectangleRounded(e,.2F,6,armed ? Color{170,40,36,255} : Color{60,36,34,230});
                const char* label=armed ? "SURE?" : "ERASE";
                draw_text(label,static_cast<int>(e.x+e.width/2-measure(label,small)/2),static_cast<int>(e.y+(e.height-small)/2),small,RAYWHITE);
            }
        }
        button(back_button(w,h),"BACK",s);
        const auto footer=box(30,670,840,35,w,h);
        draw_text("The game saves itself as you play; SAVE GAME in the menu saves now.",static_cast<int>(footer.x),static_cast<int>(footer.y),std::max(10,static_cast<int>(16*s)),GRAY);
        if(const auto items=focusable(w,h);focus_>=0 && focus_<static_cast<int>(items.size()))
            DrawRectangleRoundedLinesEx(items[static_cast<std::size_t>(focus_)],.15F,8,3,Color{230,170,60,255});
        return;
    }
    button(difficulty_button(w,h),TextFormat("BR BOTS: %s",ai::bot_level_name(bot_level_)),s);
    for(int i=0;i<static_cast<int>(modes.size());++i) button(mode_button(i,w,h),labels[i],s);
    if(net::LanSession::supported()) button(lan_button(w,h),"LAN PLAY - SAME WI-FI",s);
    button(settings_button(w,h),"SETTINGS",s*.8F);
    if(const auto items=focusable(w,h);focus_>=0 && focus_<static_cast<int>(items.size()))
        DrawRectangleRoundedLinesEx(items[static_cast<std::size_t>(focus_)],.15F,8,3,Color{230,170,60,255});
    const auto footer=box(30,670,840,35,w,h);
    draw_text(input::gamepad::available() ? "BR: last survivor | Campaign: come home to Verda | Controller: D-pad / stick to choose, A to play"
                                          : "BR: last survivor | Campaign: come home to Verda - three save slots",
              static_cast<int>(footer.x),static_cast<int>(footer.y),std::max(10,static_cast<int>(16*s)),GRAY);
}
#endif
}
