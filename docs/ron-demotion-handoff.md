# Handoff: Ron is no longer a main NPC

## Why

Ron is no longer the player's uncle, and he plays no part in the player's story. It makes no sense for him to be this present in the game when he is no longer a main NPC. The wiki keeps a mention of him. In the game he stays as an ordinary resident of Okcidenta Verda, living his own life, with nothing to say to the player and nothing for the player to do with him.

Dario is unchanged. He stays the head of La Verda Mano and the Green Hand's bar, with his phone calls, recruitment and chapter role. Only Ron's player-facing role changes.

## What Ron becomes

- **In the world:** a resident on his front path in Okcidenta Verda, with his truck on the drive, like any other townsperson. He is not a special case in the renderer. He has no name-over-head treatment that marks him as a story character, no USE prompt, and no talk box.
- **No dialogue.** The player cannot talk to him, and he doesn't comment on anything the player does.
- **No phone.** Ron never rings the player.
- **No prison gate.** He doesn't wait at the gate, and there is no pickup or drive home.
- **No ultimatum.** The gang-leave ultimatum is removed.
- **No room.** The spare room offer is removed, and the room flag in the save data is no longer set by it.
- **His house is an ordinary home.** It is either a normal home for sale in Okcidenta Verda or part of the normal housing stock. It is not reserved for him and is not excluded from sale.
- **Wiki mention only.** The wiki keeps a short entry about him. He is a background figure of Okcidenta Verda, and his brother Dario is the one in the story.

## What to change

Each item below comes from a grep for Ron in the source, docs and tests. Check each one before editing, because the grep was a broad match on the name.

### Story and dialogue
- `src/game/campaign/Campaign.cpp`
  - Remove the skipper's line that points the player to Ron in Okcidenta Verda.
  - Remove Ron's welcome lines on the quay (the `ron` speaker entries), including "Come in, come in, there's soup."
  - Remove the spare-room offer and the comment about the room.
  - Remove the drive home from the prison gate.
  - Keep the skipper's storyline intact.
- Check the `Who::Ron` branches (around lines 361 and 384). Make the stage-free branch use the skipper or nobody, whichever fits the code.

### Phone calls
- `src/game/campaign/Phone.cpp`
  - Remove Ron's calls: what people say, the feast tomorrow, Sunday church, the race invitation, and soup.
  - Keep Dario's calls as they are.
- Renderer phone handling near lines 5568 and 1544: the call scheduler should only ring Dario. Check the code that sets the first-call timing so it still works without Ron.

### Renderer
- `src/engine/render/Renderer.cpp`
  - Line ~1399: remove the comment and the Ron-specific campaign state that describes him as the story's own figure.
  - Line ~1408 onward: remove "what Ron has to say next time" and his reaction to the road the player takes.
  - Line ~1423: remove `ron_talk_range` and the "E - Talk to Ron" prompt (line ~5766).
  - Line ~2330 onward: remove the scene setup for Ron at home with the player facing him. He becomes an ordinary resident placed like any other.
  - Line ~2445 and ~2520: Ron's truck and his front-path placement become ordinary placement, not story placement.
  - Line ~9800 onward: the prison gate. Remove the "Ron is waiting at the gate" branch and the ultimatum. Gang members still go to the gate for Dario, and the gate scene still works for gang-free players, but without Ron.
  - Line ~10483 onward: remove the story steps that involve Ron's phone responses to the road taken, the ultimatum, the room, and the drive home.
  - Line ~10661 onward: remove Ron's life-ledger comments. Life can still show its own news.
  - Line ~14241: remove the Ron nameplate and story-goal reference.
  - Line ~4351 and ~4353: Ron's house is no longer marked as his. Remove the special handling so it is an ordinary home.
  - Line ~8211 and ~2057: remove the "Ron's house is his" and "Ron lives in his" handling.
  - Line ~2009 and ~2632: remove the "not for sale" exceptions for Ron's house. Keep the Dario flat and the stash exceptions as they are.
  - Line ~4301: the "room at Ron's taken" skip logic goes.

### Homes
- `src/game/economy/Homes.cpp`: remove any Ron-specific exclusion from the homes-for-sale list.

### Chapters and life
- `src/game/campaign/Chapters.cpp` line ~57: the chapter sign-off no longer uses Ron. Sign-offs come from Dario, a gang's own crew, or the skipper for the lodger. For anybody who has not met anyone, the sign-off is Nobody.
- `src/game/campaign/Life.cpp`: remove Ron's word on the life ledger.

### Save data
- `.campaign` files: the `room=` field has three digits for Ron's room taken, Ron met, and the skipper's house taken. Keep the field so old saves load. Ignore the Ron bits and document that they are unused.
- Remove the ultimatum and prison-pickup state from the save. Old saves with that state should load and simply do nothing.

### Tests
- `tests/unit/campaign/test_campaign.cpp`, `test_chapters.cpp`, `test_life.cpp`, `test_phone.cpp`
- `tests/integration/world/test_north_quarter.cpp`, `test_harbour.cpp`, `test_garage_ramps.cpp`
- `tests/integration/interiors/test_homes_for_sale.cpp`
- `tests/integration/transit/test_levita.cpp`
- `tests/unit/input/test_prompts.cpp`

Update or remove the tests that cover Ron's dialogue, calls, room, the ultimatum, or his house. Keep the tests that cover Dario, the skipper, and the homes generally.

### Docs
- `README.md`: the line "Meet Uncle Ron at Porto Luma" goes. Replace it with the skipper and the quay at Fora Haveno, or whichever fits the current opening.
- `docs/campaign.md`: remove "Ron and Dario" as a section about the player's family. Keep Dario's section. Remove Ron's sections for the room, the road the player takes, the prison gate, the ultimatum, and his calls.
- `docs/callouts-and-prison.md`: remove the Ron gate section.
- `docs/life.md`, `docs/careers.md`, `docs/fora-haveno.md`, `docs/garage.md`, `docs/clothing-and-furniture.md`, `docs/trucking.md`, `docs/cities.md`, `docs/altverdo-backroads.md`, `docs/storage.md`, `docs/BUGS.md`, `docs/casebook-handoff.md`: check each and remove Ron-specific story lines. Leave neutral references to Okcidenta Verda or to a resident.
- `docs/continuity/TEAM-BOARD.md`: update any open Ron tasks.

### Wiki
- `wiki/Uncle-Dario.md` and `wiki/Okcidenta-Verda.md`: keep Ron as a brief background mention: Dario's brother, a working-class Esperantist of Okcidenta Verda, not related to the player and not in the story.
- `wiki/Campaign.md`, `wiki/Campaign-Architecture.md`, `wiki/Fora-Haveno.md`, `wiki/Verda-City.md`, `wiki/Urbocentro.md`, `wiki/La-Levita.md`, `wiki/Industria-Kvartalo.md`, `wiki/La-Plumbaj-Jaroj.md`, `wiki/La-Verda-Mano.md`, `wiki/Marko-Forta.md`, `wiki/Sovagejo.md`, `wiki/_Sidebar.md`: remove Ron from the story lines. Keep neutral setting references.
- `wiki/Canon-Register.md`: keep the Dario/Marko reconciliation as the only Dario-linked outcome. Ron is not a canon story point.

## Order of work

1. Confirm the grep list is complete with a fresh search for `\bRon\b`, `uncle`, `Uncle`, and `Okcidenta` in `src`, `include`, `tests` and `docs`.
2. Remove the story and dialogue branches first, in `Campaign.cpp`, so the flow stays clean.
3. Remove the phone calls in `Phone.cpp` and the renderer's phone scheduling.
4. Remove the renderer's Ron placement, prompt, gate and ultimatum. Keep the gate for Dario.
5. Make Ron's house an ordinary home in `Homes.cpp` and the renderer.
6. Update the tests, then run the test suite and fix the failures.
7. Update the docs and the wiki.
8. Make sure old save files still load.

## Checks

- A new campaign runs from the quay to the first chapter without a single Ron line.
- Dario's calls, recruitment, the gang's gate and chapter sign-offs still work.
- Ron still exists in Okcidenta Verda as a resident with his truck, with no prompt when the player walks up to him.
- Ron's house appears in the homes-for-sale list like any other home.
- Old saves with the room, ultimatum or prison-pickup state load without errors.
- A grep for `\bRon\b` in `src` and `docs` only finds the resident's name in placement and the wiki mention.

## Open questions for James

- Whether Ron's house should appear for sale or simply stay a home in the world with no sale.
- Whether the save fields for the room and the ultimatum should be removed outright or just ignored.
