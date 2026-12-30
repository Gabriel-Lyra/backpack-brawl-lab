# bbsim: Backpack Brawl 8.1.2 lab

Four modules, one C++ engine, each with its own tests.

| Module | Code | Tests |
|---|---|---|
| 1. Battle sandbox | `src/engine.hpp`, `src/board.hpp` | `tests/test_engine.cpp` |
| 2. Placement optimizer | `src/place.hpp`, `src/eval.hpp` | `tests/test_place.cpp`, `tests/exam_place.cpp` |
| 3. Itemization optimizer | `src/items.hpp`, `src/econ.hpp` | `tests/test_items.cpp` |
| 4. Economy and progression | `src/run.hpp`, `src/league.hpp` | `tests/test_run.cpp`, `tests/test_league.cpp` |

`make test` builds and runs everything. `make fields` evolves opponents (about 30 minutes on 2 cores). `make plans` searches plans for Morrow (6), Chana (2) and Nymphedora (1). 

## Sandbox page

`make serve` serves the page at http://localhost:8123 (`make serve PORT=9000` for another port). It needs only Python: the built page is in the repo. Opening `index.html` directly does not work, because the page loads its data over HTTP.

After changing the engine or the item data, run `make web` and reload. It compiles the engine to WebAssembly (needs `pip install ziglang`) and rebuilds everything in `page/` that is generated: `engine.js`, `data.json`, `items1.txt`, `items2.txt`.

Boards are text: `<hero id> item@row,col,degrees ...`, rotation clockwise. Hero ids: 1 Nymphedora, 2 Chana, 3 Mycella, 4 Pepper, 5 Ronan, 6 Morrow, 7 Sage, 8 Harkon.

## Assumptions (not published anywhere I found)
- Fatigue size: `Par.fatA`, `fatG`, `fatPct` in `engine.hpp`. Changing them a lot barely changed the ranking of the ten player boards.
- Luck/Blind curve: starts at 2% a stack and levels off at 50% (`luckK`, `luckCap`).
- Shop picks uniformly within a rarity; every item is unlocked.
- An item counts as inside a bag when any of its cells is.
- Fishing nets keep 2, 3 or 4 empty slots; catches are uniform within a depth.
- Boons (rounds 3, 7, 11) are not modelled. Sage and Harkon items are only partly modelled.
