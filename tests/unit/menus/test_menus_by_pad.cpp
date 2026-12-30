// A controller at the counters (BUG-086): the garages', desks' and boatyards' list, the shop, the clothes
// store and the bag, each worked with a virtual pad.
#include "outland/game/PlayUI.hpp"
#include "outland/game/autos/AutoMenu.hpp"
#include "outland/characters/CharacterRegistry.hpp"
#include "outland/game/inventory/LootUI.hpp"
#include "outland/game/wardrobe/StoreUI.hpp"
#include <cassert>
#include <iostream>

using namespace outland::game;

namespace {
int button = -1;
float stick = 0;
}
extern "C" {
bool __wrap_IsGamepadAvailable(int) { return true; }
bool __wrap_IsGamepadButtonPressed(int, int b) { return b == button; }
float __wrap_GetGamepadAxisMovement(int, int axis) { return axis == GAMEPAD_AXIS_LEFT_Y ? stick : 0; }
bool __wrap_IsKeyPressed(int) { return false; }
bool __wrap_IsMouseButtonPressed(int) { return false; }
int __wrap_GetTouchPointCount() { return 0; }
}

int main() {
    // The list: a press as it opens is not a choice; down, down past the end, a row that's greyed out.
    autos::AutoMenu menu;
    menu.open("BOATEJO", "", {{"Buy a boat", "", "", true}, {"Store", "", "Free", false}, {"Sell your catch", "", "509 kr", true}});
    const auto list = [&](int b) { button = b; const auto a = menu.input(1280, 720, true); button = -1; return a; };
    assert(list(GAMEPAD_BUTTON_RIGHT_FACE_DOWN).chosen == -1);
    assert(list(GAMEPAD_BUTTON_RIGHT_FACE_DOWN).chosen == 0);
    list(GAMEPAD_BUTTON_LEFT_FACE_DOWN);
    assert(menu.selected() == 1 && list(GAMEPAD_BUTTON_RIGHT_FACE_DOWN).chosen == -1);
    list(GAMEPAD_BUTTON_LEFT_FACE_DOWN);
    assert(list(GAMEPAD_BUTTON_RIGHT_FACE_DOWN).chosen == 2);
    list(GAMEPAD_BUTTON_LEFT_FACE_DOWN);
    assert(menu.selected() == 0);
    list(GAMEPAD_BUTTON_LEFT_FACE_UP);
    assert(menu.selected() == 2);
    assert(list(GAMEPAD_BUTTON_RIGHT_FACE_RIGHT).back && list(GAMEPAD_BUTTON_MIDDLE_RIGHT).back && !list(-1).back);

    // The shop.
    inventory::ItemRegistry items;
    economy::Economy market;
    std::string error;
    const std::string root = OUTLAND_SOURCE_DIR;
    assert(items.load(root + "/assets/verda/survival/gameplay/items.tsv", root + "/assets/verda/survival/gameplay/loot_tables.tsv", error));
    assert(market.load(items, root + "/assets/verda/economy/offers.tsv", error));
    life::Place place{"test_shop", "test_shop", life::PlaceKind::Shop};
    place.model_id = "gun_shop";
    market.build({place});
    PlayUI ui;
    ui.opened();
    const auto shop = [&](int b) { button = b; const auto a = ui.shop_input(market, market.shops().front(), 1280, 720, true, &items); button = -1; return a; };
    const auto first = shop(-1).offer;
    assert(shop(GAMEPAD_BUTTON_LEFT_FACE_DOWN).offer != first);
    assert(shop(GAMEPAD_BUTTON_LEFT_FACE_UP).offer == first);
    assert(shop(GAMEPAD_BUTTON_LEFT_FACE_LEFT).quantity == 1);
    assert(shop(GAMEPAD_BUTTON_RIGHT_FACE_DOWN).buy && shop(GAMEPAD_BUTTON_RIGHT_FACE_LEFT).sell);
    assert(shop(GAMEPAD_BUTTON_RIGHT_TRIGGER_1).changed);

    // The clothes store.
    outland::characters::CharacterRegistry people;
    assert(people.load(root + "/assets/verda/characters/character_manifest.tsv", error));
    wardrobe::Catalogue clothes;
    clothes.build(people);
    wardrobe::StoreUI store;
    store.open(0, -1);
    const auto wear = [&](int b) { button = b; const auto a = store.input(clothes, 1280, 720, true); button = -1; return a; };
    wear(-1);
    wear(GAMEPAD_BUTTON_LEFT_FACE_RIGHT);
    assert(store.look() == 1 && wear(GAMEPAD_BUTTON_RIGHT_FACE_DOWN).buy_look);
    assert(!wear(GAMEPAD_BUTTON_RIGHT_FACE_LEFT).buy_hat);   // (no hat chosen yet)
    wear(GAMEPAD_BUTTON_LEFT_FACE_DOWN);
    assert(store.hat() == 0 && wear(GAMEPAD_BUTTON_RIGHT_FACE_LEFT).buy_hat);
    assert(wear(GAMEPAD_BUTTON_RIGHT_FACE_UP).no_hat && store.hat() == -1);

    // The bag: the stick chooses, one flick a row.
    inventory::Inventory bag;
    assert(bag.add(items, "water", 1) == 1 && bag.add(items, "canned_food", 1) == 1);
    inventory::LootUI loot(root);
    const auto look = [&](int b) { button = b; const auto a = loot.update(bag, 1280, 720, true); button = -1; return a; };
    look(-1);
    stick = 1;
    assert(look(-1).selected == 1 && look(-1).selected == 1);
    stick = 0;
    assert(look(GAMEPAD_BUTTON_RIGHT_FACE_DOWN).use && look(GAMEPAD_BUTTON_RIGHT_FACE_LEFT).drop_one);
    stick = -1;
    assert(look(-1).selected == 0);
    std::cout << "menus by pad ok\n";
    return 0;
}
