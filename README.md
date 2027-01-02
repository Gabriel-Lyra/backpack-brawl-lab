# bbsim: Backpack Brawl 8.1.2 lab

Four modules, one C++ engine, each with its own tests.

| Module | Code | Tests |
|---|---|---|
| 1. Battle sandbox | `src/engine.hpp`, `src/board.hpp` | `tests/test_engine.cpp`, `tests/test_fight.cpp` |
| 2. Placement optimizer | `src/place.hpp`, `src/eval.hpp` | `tests/test_place.cpp`, `tests/exam_place.cpp` |
| 3. Itemization optimizer | `src/items.hpp`, `src/econ.hpp` | `tests/test_items.cpp` |
| 4. Economy and progression | `src/run.hpp`, `src/league.hpp` | `tests/test_run.cpp`, `tests/test_league.cpp` |

`make test` builds and runs everything. `make fields` evolves opponents (about 30 minutes on 2 cores). `make plans` searches plans for Morrow (6), Chana (2) and Nymphedora (1). 

## Sandbox page

`make serve` serves the page at http://localhost:8123 (`make serve PORT=9000` for another port). It needs only Python: the built page is in the repo. Opening `index.html` directly does not work, because the page loads its data over HTTP.

After changing the engine or the item data, run `make web` and reload. It compiles the engine to WebAssembly (needs `pip install ziglang`) and rebuilds everything in `page/` that is generated: `engine.js`, `data.json`, `items1.txt`, `items2.txt`.

Boards are text: `<hero id> item@row,col,degrees ...`, rotation clockwise. Optional extras: `skewer+coconut+spice@...` lists what an item absorbed, `level:8` sets the board's item level (1 to 20, `mid`, `max`), `level:8/3` gives Legendary and rarer cards their own, `hero-level:13` adds the hero's level bonuses, `health:1534` overrides the round's health, and `boon:folded-steel=246` adds a boon with the number shown on it. Hero ids: 1 Nymphedora, 2 Chana, 3 Mycella, 4 Pepper, 5 Ronan, 6 Morrow, 7 Sage, 8 Harkon.

## Real fights

`data/fights.txt` holds fights read from in-game screenshots, and `tests/test_fight.cpp` compares the simulator with the statistics the game showed. To add one: both boards, the stats page of both players, item levels and the round.

Three fights are in there: Crow (Morrow) against OldenGloss96 (Pepper), G.A.D (Nymphedora) and maks1828 (Nymphedora, round 11, decided by 38 health). 97 of 108 checks pass; the other 11 are printed as `GAP` and listed in the test. Fatigue was sized on these fights, and the level of Legendary and rarer cards was fitted to the first two, so a match on those proves less.

`make fill F=examples/storage.txt S=300 HP=983` picks which items from a storage list to use and where, with every bag slot filled. The file holds a line of bags and a line of items; an optional third line is a layout to polish, and `MUST=admiralty-anchor` forces an item in.

## Improve a board from a screenshot

`make serve`, then "Improve my board": add a shop screenshot, tap **Find the best swaps** (single changes, about 20s) or **Rebuild the board** (about a minute). It all runs in the browser.

- `src/read.hpp` reads the screenshot. On the player's own shop screens: 25 of 26 board items, 16 of 16 bags, 36 of 38 and 10 of 12 storage items. Glow effects in replays hide items; levels and boons are not read.
- `src/fill.hpp` searches: `oneStep` tries every single change, `improve` reworks bigger pieces, `solve` runs both in parallel. From storage alone it matches the old 27-minute search in 45s.
- `src/coach.hpp` explains the difference between two boards.
- `data/icons.bin` holds 12-pixel fingerprints of the item art (`tools/icons.py`, then `tools/learn_bags.cpp` for how bags look in the game).
- Tests: `SHOTS=<folder> make test` adds the private screenshots; `tests/test_page_coach.py` drives the whole page.

`make exam` compares the placement search with ten human layouts. It currently matches or beats all ten (within its margin).

Plans in `data/plans_*.txt` are the winners of a final (`tools/final.cpp`) between the first search, a new search under the current rules (`make fields plans`), and real players' boards, scored on fresh opponents.

Shop rules added from play and the wiki: 15% of items are on sale at half price, which is what they sell for; the plan player parks leftover gold in them; items that pay gold are bought early; Sticky Fingers (`Run::sticky`) is available but off by default and adds roughly 12 to 17 gold of board by round 11. Not modelled: what treasure is worth, presents, and other shop boons.

The game's "Items value" is every item and bag at full price, plus what items absorbed, plus 5 per boon.

## Strengths and weak spots
- `src/profile.hpp` compares builds in general, not one fight at a time. Traits: what a build does, measured in fights. Edge: how much extra health the other side needs for a coin flip. Kinds: opponents grouped by measured traits; all kinds are fitted at once and pulled towards zero, so overlapping ones do not share credit. Probes: the same even fights again with one thing added.
- `make pool` rebuilds `data/pool_9.txt` and `data/pool_15.txt` (all six heroes: real boards, evolved boards, best plans). `tools/validate_pool.cpp` learns the labels on half the pool and checks them on the other half: 82% point the right way at round 15, 84% at round 9.
- In a run, a Spore takes one shop to become a mushroom, and items that absorb take one spare ingredient a shop. ASSUMED: what a part absorbed carries over when it is upgraded.
- Mycella's items were checked against one real fight (rekatha, `data/fights.txt`): 84 of 90 numbers were in range before any change.

## Learnt from the fight against rekatha
- Stolen health is not lowered by percentage damage reduction (Platemail blocked 486; the simulator now gives 485). Invulnerability does stop it.
- The game's Health statistic counts healing plus maximum health gained.
- Open: rekatha's armor (206, simulated 180) and regeneration run a little high; the level of the bags is not visible, and two of the boons were not identified.

## Trigger loops
Taught by the user with Gaebel's Dorf board (`data/fights.txt`, fight7: 8163 armor left after 49.8 s). An effect set off by something else is itself an activation and sets off whatever stars that item (patch v0.6.0 on Iron Bar). Before this, the simulator gave that board about 1,700 armor and no wins; now 7,400 armor, 50 s and 94%.
- ASSUMED: one link takes 0.1 s, and an item passes on at most one activation a step.
- OPEN: does the Fortress Ring's "5% less damage for 3 seconds" add up? Both fit. The real board ended on full health, the simulated one on 30 to 60%, so it is still underrated.
- Plans and evolved opponents were searched before this rule existed.

## Learnt from the fight against I Am Your Father (Tink)
Round 20, 24.5 s, Crow's Mycella lost (`data/fights.txt`, fight8). Tink's 43 items were added from the official item pages.
- A random debuff or buff (cleanse, steal, transfer, remove) is a random STACK, not a random type. This also closed three gaps in the rekatha fight. Three other numbers moved just outside their range and are listed as known gaps.
- Veiled Sporecap Cape grows by 16 max health per starred Fungus per shop, not 16 in total: 4 starred after 11 shops gives exactly the 2278 on screen. Board text: `veiled-sporecap-cape*11`. Without a number it counts as 6 shops.
- Round 20 base health is 1417.5, as interpolated. All six boons were identified from the official art.
- Open: Tink's haste (46, simulated 23). ASSUMED: gears and Clockwork do not speed up bombs that say "after 12 seconds"; a Rustjaw Shredder has eaten 6 parts.

## Learnt from the fight against Papujin (Mycella)
Round 21, 24.1 s, Crow's Mycella lost (fight9). Item cards showed what Crow's items had absorbed; the user says every item of Papujin's was full of Mindcaps.
- Called before any change: insanity 202 (real 197), poison 87 (90), length 23.5 s (24.1), the winner wins 98%. 45 of 46 numbers are in range.
- The statistics page counts poison, burn and bleed as dealt, so insanity raises them (937 real, 952 simulated). The simulator's own count left insanity out; outcomes were never affected.
- The Cape after 12 shops gave 888 health, exactly 4 x (30 + 12 x 16). Round 21 base health is 1530.

## Learnt from the fight against Mozzi (Zahir)
Round 22, 38.5 s, Crow's Mycella lost (fight10). Zahir's 49 items were added from the official item pages.
- The clock of the day can move (`phT`): Instant Eternity, Aeonglass and Stolen Moment shorten dawn and day or stretch day, for both players. Effects that say "during day" or "during dusk and night" follow it (`op 65`).
- Not visible: what the Hag's Cauldron and the Apophian Saif had absorbed. With Melanges he wins nearly always, with Silver Sand about 3 in 10, so the 61% is a guess, not a finding.
- ASSUMED: Melange brings your own fatigue forward by 1 second in total, not at every activation. Bargains use the middle of their printed range.
- The reader now also takes the match-history screen, where the two boards stand closer together.

## Assumptions (not published anywhere I found)
- Fatigue: 2 damage at 30s, growing 27% a tick, fits three real fights up to 36.7s. Growth after that, and the share of max health it uses for very large health pools, are guesses (`Par.fatG`, `Par.fatPct`).
- Luck/Blind curve: starts at 2% a stack and levels off at 50% (`luckK`, `luckCap`).
- Shop picks uniformly within a rarity; every item is unlocked.
- An item counts as inside a bag when any of its cells is.
- Fishing nets keep 2, 3 or 4 empty slots; catches are uniform within a depth.
- Ten combat boons are modelled, but the run simulator never picks any. Shop boons do nothing.
- Base health is the 8.0.0 table times 1.5 (`HPX`), which six starting healths from real fights fit exactly. Rounds 10, 12, 13, 15, 16, 18, 19 and 20 are interpolated. Sage and Harkon items are only partly modelled.
