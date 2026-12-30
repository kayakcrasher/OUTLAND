# Controls, settings and the pause menu

OUTLAND plays like other shooters: on a PC with the keyboard and mouse, and on phones and tablets
with on-screen buttons and swipe-to-look. Both can be changed from the pause menu.

## A clear screen

The play screen keeps to what you need, and the rest shows only when it matters:
- **USE** appears on touch screens only with something in reach: a car, a pickup, a counter, a
  mannequin, a door to join at, the Chief.
- **NADE** appears only with a grenade to throw, and **HEAL** only when you are hurt and carry
  something to mend with, eat or drink.
- Always on a touch screen: the movement stick, swipe-to-look on the right, both FIRE buttons, AIM,
  JUMP, LOAD, CROUCH, SPRINT, GUN and BAG.
- **MORE** (where VIEW was) folds away the rarely used ones: tap it and VIEW, the sight (IRON / DOT
  / 2X / 4X) and the fire mode (AUTO / SINGLE) appear for a few seconds.
- On a touch screen the gun and its ammo are one short line under the health, not a panel under the stick.
- The money shows as a short "250 kr". There is no mode or camera label, and no standing list of
  keys (they are below and in SETTINGS). The FPS counter is in development builds only.
- The driving keys show for the first few seconds at the wheel.
- A gang's banner shows for a few seconds as you walk onto its turf, and again at its door.
- Name tags show over people within about 13 m.

**Doors:** a house's front door opens by itself as you walk up to it and swings shut behind you.
Shut, it is solid: no walking through it. Residents open the doors as they reach them too.

## PC: keyboard and mouse

The mouse looks around. The game captures the pointer while you play and lets it go in menus.
In a browser the first click captures it ("CLICK TO PLAY"). The browser's own ESC frees the
pointer, and that opens the pause menu.

**Prompts name your button.** Every on-screen prompt that says USE shows the button you actually press: `[E]` on keyboard (or whatever you rebound Interact to), `[Y]` once a gamepad is in use, and USE on touch screens. So "USE by the bed: SLEEP" reads "[E] by the bed: SLEEP" on a PC (`input::prompts`, set each frame in `Renderer.cpp`). Shop doors show a boxed prompt, "[E] - Shop: Armilejo", under the resident caption.

| Action | Keys (default) |
|---|---|
| Move | W A S D (or the arrow keys) |
| Look | mouse |
| Fire | left mouse button |
| Aim down sights | right mouse button (hold, or toggle in SETTINGS) |
| Reload | R |
| Use / enter or leave a vehicle | E or F |
| Jump (handbrake when driving; see the Space bar setting) | SPACE |
| Sprint (boost when driving) | LEFT SHIFT |
| Crouch | C or LEFT CTRL |
| Switch weapon | Q or the mouse wheel: through the guns you carry, then to empty hands (UNARMED), then back to the first gun |
| Throw a grenade | G |
| Fire mode (auto / single) | B |
| Change sight | X |
| Bag / inventory | TAB or I (on foot or at the wheel; touch: BAG, in the car too) |
| Camera view (first / third person; at the wheel: the cab view / chase camera) | V |
| Map | M |
| Build (Explore) | K. While building: left click places, right click removes, the wheel picks the piece |
| Pause menu | ESC |
| Spray a gang tag (Explore, gang members) | T |
| Emergency lights (police car) | L |
| Car radio: next station, then off | O (touch: RADIO, left of HAND at the wheel). See [radio](radio.md) |
| Radio for backup (Explore, police officers) | Z (touch: BACKUP, where TAG goes) |
| Arrest a Krimulo (Explore, police officers) | E / USE beside him |
| Recruit a gang member / ask for a partner (Explore) | E / USE beside one of your gang's Krimuloj / at a station's desk. See [careers](careers.md#your-crew) |
| Sit in a ballpark's stands / get up (Explore) | E / USE at either stand. See [baseball](baseball.md) |
| Ride La Levita (3 kr) / get off | E / USE on a station's platform when a train stands there; USE at a station to get off. See [La Levita](norda-kvartalo.md#riding-la-levita) |
| Ride as a passenger (your crew drives) | E / USE at a car's passenger (right) door with your crew near; USE again to get out |
| Drop / hitch the trailer (a stopped rig) | J (touch: HITCH) |
| Show / hide the campaign chapter's goals | P |
| Creative builder (DEV) on a PC | RIGHT CLICK place, LEFT CLICK remove, MIDDLE pick, E assets, T terrain and roads: see [creative-builder.md](creative-builder.md) |
| Fire the roof gun (a rig or truck with one fitted) | left mouse button at the wheel |
| Mute | N |
| Fullscreen / windowed (PC) | F11 |

Every action except ESC, N and F11 can be rebound on the **CONTROLS** page. Each action has two slots:

- Click a slot, then press the new key or mouse button. A key moves to its new action; it is never bound twice.
- ESC cancels and BACKSPACE clears the slot.
- **RESET KEYS** brings back the defaults.

The bottom-left hints (`LMB FIRE  RMB AIM  R RELOAD  Q SWAP`) follow the bindings.

## Controller (PC)

Plug in an Xbox, PlayStation or other pad and play with it straight away. The keyboard and mouse
keep working beside it. Whichever you touched last is in charge, and aim assist helps the sticks as
it helps thumbs on a phone.

| Action | Controller |
|---|---|
| Move (at the wheel: steer) | left stick |
| Look | right stick: gentle near the middle, fast at the rim. Speed: SETTINGS > Controller look |
| Aim down sights (at the wheel: brake / reverse) | LT |
| Fire (at the wheel: gas) | RT |
| Jump (at the wheel: handbrake) | A / ✕ |
| Crouch (hold) | B / ○ |
| Reload | X / □ |
| Use / get in / get out | Y / △ |
| Heal | LB |
| Throw a grenade (at the wheel with a gun: fire) | RB |
| Sprint (at the wheel: boost) | L3: click, and you sprint until you stop |
| Camera view | R3 |
| Next weapon (at the wheel: police lights) | D-pad up |
| Bag (at the wheel: radio) | D-pad down |
| Sight (at the wheel: drop / hitch the trailer) | D-pad left |
| Fire mode; a gang member sprays the tag, an officer calls backup | D-pad right (at the wheel: the bag) |
| Map | VIEW / BACK |
| Pause | MENU / START. In the pause menu, the map, the bag and the shops, B or START backs out |

**Menus with a controller:** on the home screen, the campaign's save slots, the pause menu and
SETTINGS, the D-pad or a flick of the left stick moves a highlight and A presses it. On a setting,
left and right are its - and +. B goes back. (Rebinding keys on the CONTROLS page is still done with
the keyboard and mouse.)

**Shops with a controller:** the D-pad or the left stick chooses a row and A takes it, in every list: the pumps,
workshops, car lots, boatyards, desks and garages (`AutoMenu`). In a shop, left and right are how many, A buys, X sells
and RB is the next shelf. In the clothes store, left and right are the clothes, up and down the hats, A buys the clothes, X the
hat and Y wears none. In the bag the left stick chooses, A uses and X drops one. B leaves
(`outland_menus_by_pad_tests`). The code is in `input::gamepad`
(`include/outland/input/Gamepad.hpp`), merged into `InputSystem` beside the keys
(`outland_combat_input_tests` plays a virtual pad).

## Phones and tablets

- **Move:** the left thumb works the stick. Put it down anywhere in the lower left, off the buttons, and the stick appears under it.
- **Look:** swipe anywhere on the empty right side of the screen, as in PUBG Mobile. There is no look stick. The view turns by how far the finger slides: half the screen's height is 90° at sensitivity 1.0. A still finger doesn't turn. The same works while building. At the wheel, swiping above the pedals looks around the car. Only the developer Creator keeps a look stick.
- **Fire:** hold FIRE. Sliding the thumb on FIRE also steers the sights, so you can aim while you shoot.
- **Aim down sights:** tap AIM to toggle it, or hold it.
- The other buttons are unchanged.
- **MENU** (top right, where AUDIO was) opens the pause menu.

The on-screen controls appear when the game runs on a phone or tablet: Android, or a browser whose main pointer is a finger. They also appear as soon as a touch screen is used. SETTINGS can turn them on or off for good.

**Touchscreen PCs (Windows).** raylib's desktop window sees a finger only as a mouse, one at a
time. On Windows the game registers its window for touch (`input::install_native_touch`,
`src/input/NativeTouch.cpp`: `RegisterTouchWindow` and `WM_TOUCH`), so every finger is its own
touch point, as on a phone: the stick and look at once, FIRE while steering. The first touch brings
up the on-screen controls (AUTO); pressing W, A, S, D or an arrow key puts them away again, so a
laptop with a touch screen switches back and forth as you go. Elsewhere `input::touch_count`,
`touch_id` and `touch_position` are raylib's own.

## Aiming down sights
Aim (right mouse, or the touch AIM button) brings the gun up to your eye in either camera, as in
PUBG: you look through its sights - iron sights, a red dot or a scope. On iron sights the
crosshair gives way to the sights and the edges of the view darken a little. The iron sights are
built on each gun's sight line, so the picture lines up with where the shot goes: the rifle and SMG
have a front post in protective ears with a tritium dot, seen through a rear peep ring; the pistol
has three-dot sights (a notch and a post); the shotgun a brass bead on a raised rib with a mid bead.

## The Battle Royale drop
Aboard a helicopter: **SPACE** / the touch **JUMP** button (or USE) jumps; for the first 30 s **R** / **LOAD** moves you to the next of the four helicopters (each flies its own route). In freefall the move
stick glides (forward), dives (forward while looking down) or holds back; **SPACE / JUMP opens the
parachute** (it opens by itself at 150 m). Under the canopy it steers where you look, forward
speeds up, back brakes. Shooting waits for the ground. Details: `docs/battle-royale-drop.md`.

## Home screen

**SETTINGS** (top right) opens the same settings page as the pause menu, so the look, the screen
and the sound can be set before a game starts. BACK or ESC returns to the menu.

## Pause menu

ESC, the **MENU** button, or losing the mouse pointer opens it, and the world stops while it is open.

- **RESUME** continues. The click doesn't fire: a mouse button still held from a menu does nothing until it is let go.
- **SETTINGS** holds the rows below.
- **CONTROLS** is the key bindings, as above.
- **SAVE GAME** saves now ("GAME SAVED"): the bag, money, weapons, vehicles, your builds and, in the campaign, where you are in the story and on the island. The campaign also saves itself (see [campaign.md](campaign.md)).
- **RESTART** saves, then starts the mode you are in again from the beginning: a new match, or the campaign from your last save. Tap it twice ("TAP AGAIN TO RESTART") so a stray tap never throws a match away. Not in a LAN match.
- **QUIT TO MENU** saves and goes back to the home screen.
- **QUIT GAME** saves and closes the game. It is on PCs only; a browser tab or a phone app is closed its own way.

ESC goes back a page, and from the first page resumes.

| Setting | Values | Default |
|---|---|---|
| Touch layout | EDIT: drag each on-screen button where your thumbs want it, and make it bigger or smaller (- / +, 50–200%). There is one set for on foot and one for at the wheel. RESET puts back one button, RESET ALL every one; DONE keeps the layout (saved with the settings), CANCEL leaves it. RESET CONTROLS also resets the layout | the default layout |
| Mouse sensitivity | 0.1–4.0: radians per pixel = 0.0008 × setting (about 0.046° per pixel at 1.0). The pointer moves at the operating system's pointer speed (no raw mouse input), so it turns the view as fast as it moves the cursor | 1.0 |
| Touch look sensitivity | 0.2–3.0 (half the screen's height = 90° × setting) | 1.0 |
| Aiming sensitivity | 0.30–1.50, on top of the zoom's own slow-down while aiming | 0.80 |
| Invert look up/down | on / off | off |
| Aim (right mouse) | HOLD / TOGGLE | HOLD |
| Space bar | JUMP / FIRE. FIRE: on foot Space shoots too (for laptops and touchpads, where a held left button is awkward), and jump moves to Left Alt (or any other key bound to Jump). At the wheel Space is still the handbrake | JUMP |
| Aim assist | on / off: near an enemy the look slows, and while aiming or firing it drifts onto them (touch and controller only; never the mouse) | on |
| On-screen controls | AUTO / ON / OFF | AUTO |
| Touch button size | 70–140% | 100% |
| Vibration | on / off (phones) | on |
| Footsteps | on / off: the sound of your own feet (soft, short footfalls) | on |
| Volume, Sound | 10% steps; on / off | 80%, on |
| Car radio | the radio's volume (on top of Volume), 10% steps | 70% |
| Graphics | AUTO / FAST / SHARP | AUTO |
| Controller look | 0.3–3.0: the right stick at its rim turns 3.4 radians a second × setting | 1.0 |
| Field of view | 60–100° (5° steps): how wide you see on foot. Aiming still zooms to each sight's own view, and the car's chase camera starts here and widens with speed | 70 |
| Frame rate | PC: 30 / 60 / 75 / 120 / 144 / 165 / 240 / UNLIMITED (browsers and phones pace themselves) | 60 |
| Display | PC: WINDOWED / FULLSCREEN (borderless, on the window's monitor). **F11** switches too | WINDOWED |
| FPS counter | on / off: frames a second, top right (always on in development builds) | off |

- The settings page has two columns: controls on the left, sound and the screen on the right.
- **RESET CONTROLS** restores the defaults for everything except the sound, graphics, frame rate, display and FPS counter.
- Settings save to `profiles/settings.cfg` with the key bindings (`bind fire -1 0`; mouse buttons are negative and the wheel is -20).
- The old look stick's `look_sensitivity` line is ignored, because swipes and the mouse are measured differently.

## Feel: vibration and sound

On phones, vibration runs in the Android app and in Android browsers. iPhones' Safari can't vibrate from a web page. One buzz runs at a time; the strongest request wins, and a weaker one never cuts a stronger one short.

| What happens | Vibration | Sound |
|---|---|---|
| Your gun fires | a kick per shot: SMG lightest, shotgun and sniper heaviest | the report, a low punch under it, the report rolling back off the hills, the case |
| You are hit | a jolt, longer for bigger hits | the hit (and the armour plate) |
| Your round hits someone | — | the hit tick and a body thwack (sharper for a headshot) |
| A kill | a pulse | the kill chime |
| Your car crashes | in proportion to the impact | a light knock, or a heavy crunch with breaking glass |
| A grenade goes off | the closer, the longer and harder (within 40 m) | the blast; within 14 m the ears ring |
| A hard landing | a thud (from a fall, not an ordinary jump) | a landing thud |

The code is in `game::feel::Haptics` (`outland_haptics_tests`), `platform::vibrate` (JNI to `GameActivity.vibrate` on Android, which needs the `VIBRATE` permission, or `navigator.vibrate` in browsers) and `GunAudio`. The new sounds come from `tools/generate_weapon_audio.py`.

## Gunplay

**Reloading:** an empty gun reloads by itself as you pull the trigger (or as the last round goes, if
you hold it), as in other shooters; R / LOAD still reloads any time. With no rounds left to load, the
trigger only clicks and the HUD says OUT OF AMMO.

The view takes 65% of each shot's kick, so a spray is easier to hold on target. The rest of the kick still shows in the crosshair's spread.

## Code

- `input::Bindings` (`include/outland/input/Bindings.hpp`): the actions, the defaults, their names, and rebinding.
- `input::InputSystem`: touch roles, swipe and fire-drag look, the floating stick, mouse look, and the bindings. `PlayerInput::look_dx/look_dy` are this frame's turn in radians; `look_x/look_y` remain for the Creator's look stick and the driving camera pan.
- `input::PointerEvents`:
  - capturing the mouse (desktop: a disabled cursor; browsers: pointer lock, with motion summed between frames and the jumps at the start of a lock dropped);
  - telling a touch screen apart;
  - buffering clicks.
- `game::GameSettings` (`include/outland/game/Settings.hpp`) and `game::PauseMenu`.
- Tests:
  - `outland_combat_input_tests`: swipe, fire-drag, floating stick, mouse look, held buttons after a menu, aim toggle, rebinding.
  - `outland_pause_menu_tests`: the layout at PC and phone sizes, and default keys with no key bound twice.
  - `outland_zones_map_tests`: settings and key bindings survive a save; bad values are clamped.

## Jumps
Take a crest fast enough (over about 40 km/h) and your car leaves the ground. It carries the
speed it was climbing at, and if the land falls away quicker than gravity can bring it down, it
flies until it meets the ground again (`VehicleSystem`: `climb`, `airborne`; `jump_gravity` 14 m/s²).
A landing over 13 m/s jars the car (and, harder, the driver). Rigs and buses keep to the road, and
so does the island's traffic. Checked by `outland_vehicle_jump_tests`.
