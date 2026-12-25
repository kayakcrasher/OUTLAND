#pragma once
#include <raylib.h>
#include <cstdint>
#include <string>
#include <vector>

// The campaign (Explore): the player's story on Verda, and each save slot's place in it.
//
// The player is a Verdan coming home after years abroad - and never quite arrives. Their ship is
// wrecked off the far north-west, the towboat of Fora Haveno pulls them out, and they wake on the quay
// with no idea who they are. So who they are is theirs to say: a name and a face (ArrivalUI). The
// towboat's skipper offers them an empty room up the hill and a pickup to borrow. Take them, or walk
// away: either way the game is the player's from there, and nobody has plans for them.
//
// Ron and Dario are brothers with lives of their own on the far side of the island, and nobody's
// uncles. Ron - a working-class Esperantist, no friend of the gangs, sad that Dario leads the Green
// Hand - is at his house in Okcidenta Verda for whoever knocks. He has a spare room as well. What the
// player is to either of them comes of what the player does.
//
// The dialogue is in English; the island itself (its signs and places) is in Esperanto.
// This is the story's rules and the slot file; the game places the skipper, Ron, their trucks and the
// player, shows the lines, fades the screen and saves.
namespace outland::game::campaign {

enum class Stage : std::uint8_t {
    Arrival,    // ashore on Fora Haveno's quay, just out of the sea: the skipper is there
    Waking,     // the skipper talks: the wreck, the name, the room, the pickup
    Free,       // the game is the player's
};
// Who the player is talking to.
enum class Who : std::uint8_t { Skipper, Ron, Shopkeeper };

// The road the player takes, as Ron sees it.
enum class Path : std::uint8_t { None, Trucker, Cop, Gang };

// What a slot holds besides the inventory, career and the rest (beside its profile: ".campaign").
struct CampaignState {
    Stage stage{Stage::Arrival};
    bool has_position{false};
    Vector3 position{};               // where the player was when it was saved (feet)
    float yaw{0};                     // degrees
    double played{0};                 // seconds in this campaign
    std::int64_t saved_at{0};         // unix time
    std::string place;                // the nearest town when saved
    std::string ron_truck;            // Ron's pickup (vehicle id)
    // Who the player is (ArrivalUI). No name: a slot from before there was a choice.
    std::string name;
    std::string look;                 // how they look, in the clothes they came in (game::wardrobe id; "": the game's own)
    bool lodging{false};              // the room in Fora Haveno is theirs
    std::string loan_car;             // the skipper's pickup, on loan (vehicle id)
    // Where it was left, and how it was: it is spawned, so the next run has to put it back.
    bool loan_left{false};
    Vector3 loan_at{};
    float loan_yaw{0}, loan_health{100}, loan_engine{100}, loan_fuel{1};
    // Ron and the player's choices.
    bool met_ron{false};              // they have talked
    bool room{false};                 // the player took his spare room
    bool heard_trucker{false}, heard_cop{false}, heard_gang{false};   // he has had his say about each
    bool picked_up{false};            // he has come for the player at the prison gate (he comes every time)
    bool dario_picked_up{false};      // Dario has, for La Verda Mano's own
    bool ultimatum{false};            // "leave the gang, or leave my house"
    float ultimatum_left{0};          // seconds of play before he means it
    bool kicked_out{false};           // he meant it: the house is no longer the player's
    std::vector<std::string> calls;   // what Ron and Dario have rung about (game::campaign::Phone)
    int races{0}, race_wins{0};       // street races on the ring (game::racing)
    std::vector<std::string> goals;   // the chapters' goals met, and the chapters closed (game::campaign::Chapters)
    int street{0};                    // street events seen through (game::street::StreetEvents)
    int road{0}, road_boxes{6};       // the first mission: its step, and the boxes left (game::campaign::LongRoad)
};
std::string serialise(const CampaignState& state);
bool parse(const std::string& text, CampaignState& state);

// A slot on the campaign screen.
struct SlotInfo {
    bool used{false};
    std::string title;                // "SLOT 1 · Verda City"
    std::string detail;               // "2 h 05 min played · saved 21 Oct 19:40" / "New game"
};
// From the slot's campaign file (empty if none) and whether it has any save at all (an older
// save without a campaign file is a game well under way).
SlotInfo describe(int slot, const std::string& campaign_text, bool any_save);

struct Line { const char* speaker; std::string text; };

// {name} in a line, for the player ("friend" for a slot with no name).
std::string address(std::string text, const std::string& name);

class Story {
public:
    // How long the ultimatum gives the player to leave the gang (seconds of play).
    static constexpr float ultimatum_seconds = 1200;
    static constexpr const char* ron = "Ron";
    static constexpr const char* skipper = "Ŝipestro";   // the towboat's skipper; no name given
    static constexpr float dark = 3.5F, waking = 6;      // coming round: seconds black, and until it is all light
    static constexpr float fade_in = 1.2F, hold = .6F, fade_out = 1.2F;

    void start(Stage stage);
    void set_player(std::string name) { name_ = std::move(name); }
    [[nodiscard]] Stage stage() const { return stage_; }
    [[nodiscard]] bool intro() const { return stage_ != Stage::Free; }

    // USE beside somebody: starts their talk, or the next line. On the quay that is the skipper; in free
    // play, a word from either - or their spare room, while the player hasn't taken it. Returns true
    // when it did something.
    bool talk(Who who = Who::Ron);
    // The player walked away mid-word: what was being said is left unsaid (Free only).
    void hush();
    // The player left the quay without a word: the game is theirs, with no room and nothing owed.
    bool walk_away();
    // The rooms they have (or not: each is offered).
    void set_guest(bool of_ron, bool of_skipper) { guest_ = of_ron; lodger_ = of_skipper; }
    // An offer is on, at its last line: the next USE takes the room.
    [[nodiscard]] bool room_offered() const {
        return (stage_ == Stage::Waking && line_ + 1 == lines()) || (offering_ && special_ + 1 == static_cast<int>(lines_.size()));
    }
    [[nodiscard]] Who speaking() const { return who_; }
    void update(float dt);

    // The line on screen ("" when none), whose it is, and where in the talk it is.
    [[nodiscard]] bool talking() const { return line_ >= 0 || special_ >= 0; }
    [[nodiscard]] const Line* line() const;
    [[nodiscard]] int line_number() const { return line_ + 1; }
    [[nodiscard]] int lines() const;
    // The goal shown on screen ("" when none).
    [[nodiscard]] std::string objective() const;
    // Coming round, or the drive home: how dark the screen is (0..1), and what it says.
    [[nodiscard]] float fade() const;
    [[nodiscard]] const char* caption() const;

    // Once each: the screen is black (move the player, Ron and the truck to his house); Ron's room was
    // taken; the skipper's was, with the pickup; the stage moved on (save the game).
    bool take_teleport() { const bool t = teleport_; teleport_ = false; return t; }
    bool take_home_given() { const bool h = home_given_; home_given_ = false; return h; }
    bool take_lodging() { const bool l = lodging_given_; lodging_given_ = false; return l; }
    bool take_changed() { const bool c = changed_; changed_ = false; return c; }

    // The skipper: at the quayside; the room again, to somebody who walked off without it; a word.
    static const std::vector<Line>& waking_lines();
    static const std::vector<Line>& lodging_lines();
    static const std::vector<Line>& skipper_lines();
    static const std::vector<Line>& idle_lines();
    // A word in free play, as the player's road stands (and whether he showed them the door).
    static const std::vector<Line>& idle_lines(Path path, bool kicked_out);
    // His say on a road the player has just taken (once each).
    static const std::vector<Line>& reaction_lines(Path path);
    // Ron at his door, to somebody who hasn't taken his room.
    static const std::vector<Line>& offer_lines();
    // At the prison gate: Ron comes for the player every time (the first time, or again).
    static const std::vector<Line>& pickup_lines(bool again);
    // Ron, the next time he sees a lodger a gang collected from prison: the ultimatum.
    static const std::vector<Line>& ultimatum_lines();
    // Dario at the gate (La Verda Mano's own); a crew's driver for any other gang (`crew`:
    // whose, as the speaker).
    static constexpr const char* brother_name = "Dario";
    static const std::vector<Line>& dario_pickup_lines(bool again);
    static std::vector<Line> crew_pickup_lines(const char* crew);
    // The ultimatum ran out; and the player who left the gang after all.
    static const std::vector<Line>& kicked_out_lines();
    static const std::vector<Line>& welcome_back_lines();

    // A talk out of turn (in free play): the lines play one by one with USE. Returns false while
    // the story's own talk is on.
    bool say(const std::vector<Line>& lines, bool then_drive_home = false);
    [[nodiscard]] bool saying() const { return special_ >= 0; }
    // The same from somebody else, heard to its end (take_told: once), or with a favour `asked` at its
    // last line, where USE is a yes and walking off a no.
    bool tell(const std::vector<Line>& lines, Who who, bool asks = false);
    [[nodiscard]] bool asked() const { return asks_ && special_ >= 0 && special_ + 1 == static_cast<int>(lines_.size()); }
    bool take_told() { const bool t = told_; told_ = false; return t; }
    // Ron drives the player home (a fade): from the prison gate.
    void drive_home();
    [[nodiscard]] bool driving_home() const { return homeward_; }
    // The road the player is on and whether he showed them the door: his words in free play.
    void set_mood(Path path, bool kicked_out) { path_ = path; kicked_out_ = kicked_out; }

private:
    void set(Stage stage) { stage_ = stage; changed_ = true; }
    Stage stage_{Stage::Arrival};
    int line_{-1};
    std::vector<Line> lines_;          // the talk out of turn
    int special_{-1};
    bool telling_{false}, asks_{false}, told_{false};
    bool then_home_{false}, homeward_{false};
    bool guest_{false}, lodger_{false}, offering_{false}, lodging_given_{false};
    Who who_{Who::Skipper};
    float round_{waking};              // seconds since coming round
    std::string name_;
    mutable Line spoken_{"", ""};      // the line on screen, addressed to the player
    Path path_{Path::None};
    bool kicked_out_{false};
    int idle_{0};
    float ride_{0};
    bool teleport_{false}, home_given_{false}, changed_{false};
};

} // namespace outland::game::campaign
