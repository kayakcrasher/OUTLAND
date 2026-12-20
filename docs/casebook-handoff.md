# The Missing Payroll

Twelve drivers signed for their wages. Nobody got paid. One set of books moves through Verda Transporto, the port and the brotherhoods. A police officer wants evidence. A gang boss wants the names.

## How to play

Enable OUTLAND_CASEBOOK in CMake and start Explore. Finish any current assignment. Officers must have passed training and collected their badge. Novice gang members get orders automatically. From Soldato onward, visit your own boss and select **Ask for work**. The story uses the normal job tracker and compass. Set news to Auto for campaign phone calls once Uncle Ron's introduction is complete.

Each episode has three steps and a 20-minute limit. Get out for searches. Stay within nine metres of the marker for four seconds. Park inside the twenty-metre watch area for eight seconds without moving more than two metres. Officers must use a police vehicle for driving and surveillance.

| Episode | Police | Gang |
|---|---|---|
| I | Check the time cards and watch the empty bags at Porto Luma. | Trace a shipping seal along the Anchor and Frogs' shared route. |
| II | Identify a second shift and decide who gets the witness list. | Check the union book in Roka and decide whether to hand it over. |
| III | Follow a locker key or a leaked list to the forged payroll. | Follow a driver's tip or the boss's deal to recover the envelopes. |
| IV | Bring Forta the evidence behind the Green Hand mark. | Settle the debt with the Iron Dogs or face the crew with a broken seal. |

In episode II stand on foot at the marked HQ or hideout to hand over the names, or follow the second compass marker **PROTECT NAMES** to the depot. Finish one ordinary job between II and III. A failed episode also leaves room for one ordinary job before retrying. The fourth gang job pays 300 kr less before rank scaling if the crew must cover a shortage.

## Implementation and limits

The incident is original mission fiction. It draws on the wiki pages Marko-Forta, Five-Brotherhoods, Feraj-Hundoj, Montaj-Lupoj, La-Ora-Ankro, Marcaj-Ranoj and Campaign. No changes to canon, wiki files, existing endings or maps. Inspections and surveillance use timed objectives at existing locations. There are no new animated cutscenes, voiced lines or physical inventory items.

- CMakeLists.txt adds the default-off switch, sources and tests. Career.hpp and Career.cpp handle dispatch, completion and a tagged extension to the career 12 save. Older saves load with empty files. A completed episode is the checkpoint. Reloading mid-job restarts it when next assigned. Older builds may discard the extension on save.
- Phone.hpp and Phone.cpp handle a one-time call for the latest episode through existing campaign call history. The Renderer.cpp hooks reserve the radio slot, pass the story context, show step progress and add the alternate compass target.
- include/outland/game/casebook/Payroll.hpp and src/game/casebook/Payroll.cpp define the route logic. Calls.hpp provides the dialogue. tests/unit/casebook/test_payroll.cpp covers routes, conditions, failure and persistence.
- Both careers track progress independently. Gang progress follows the player across gangs. Normal career restrictions still apply. Missing locations defer the story. A cleared hideout can redirect the route to another crew of the same gang.

## Verification

Build from the project root with the normal desktop toolchain.

```sh
cmake -S . -B build -DOUTLAND_CASEBOOK=ON -DOUTLAND_BUILD_TESTS=ON
cmake --build build --target outland_render outland_casebook_tests outland_career_tests outland_phone_tests outland_campaign_tests outland_chapters_tests outland_life_ledger_tests
ctest --test-dir build -R '^outland_(casebook|career|campaign|phone|chapters|life_ledger)_tests$' --output-on-failure
```

The enabled renderer built. The six test executables were copied from the no-exec build filesystem to an executable directory for CTest. All 12 simulated paths passed, including 48 episode completions and phone calls.

```text
Test project /tmp/cbctest
    Start  1: outland_casebook_tests
1/6 Test  #1: outland_casebook_tests ...........   Passed    0.01 sec
    Start 36: outland_phone_tests
2/6 Test #36: outland_phone_tests ..............   Passed    0.01 sec
    Start 76: outland_campaign_tests
3/6 Test #76: outland_campaign_tests ...........   Passed    0.00 sec
    Start 78: outland_chapters_tests
4/6 Test #78: outland_chapters_tests ...........   Passed    0.00 sec
    Start 79: outland_life_ledger_tests
5/6 Test #79: outland_life_ledger_tests ........   Passed    0.00 sec
    Start 84: outland_career_tests
6/6 Test #84: outland_career_tests .............   Passed    0.01 sec

100% tests passed out of 6

Total Test time (real) =   0.05 sec
```

With the option off the career, campaign and chapter tests passed. Phone.cpp compiled and Renderer.cpp passed syntax checking. Full platform builds and in-game playtesting remain outstanding. Check marker access in traffic, phone text on small screens, and pacing on a real save. The current main and funny-allen tips matched. Older nice-ritchie and nifty-bell tips differ in CMake and Renderer, with no common base available in this shallow checkout. Codex assisted with mission design, implementation and tests.
