# Savr

Repository: https://github.com/Engy-MahmoudM/Pattern

Surplus food sharing system for the Software Design Patterns course.
Donors post surplus food, a safety chain checks each post, matching receivers are alerted, a fair
pickup rule picks who gets the food, and every post is tracked until it is picked up or expires.

- **C++17 core** (`core/`): every design pattern lives here. Standard library only.
- **Python/Tkinter GUI** (`gui/`): only draws screens and sends one-line text commands to the C++
  `server` program over stdin/stdout. It contains no business rules.

Patterns: **Tier 1:** Factory, State, Observer, Strategy, Chain of Responsibility, Facade.
**Tier 2:** Decorator, Command, Adapter.

## Folder tour

| Path | What is there |
|---|---|
| `baseline_before/messy_version.cpp` | the deliberately messy "before" version (one file, no patterns) |
| `core/common/` | `Clock` (simulated minutes), the error types, `EventType` |
| `core/models/` | `User`, `Donor`, `Receiver`; `FoodPost` and its 4 food types; `PostData`, `ClaimRequest` |
| `core/repository/` | `PostRepository`: stores and finds posts |
| `core/patterns/factory/` | `PostFactory` |
| `core/patterns/state/` | `PostState` and the 5 states |
| `core/patterns/chain/` | `Validator` and the 5 safety checks |
| `core/patterns/observer/` | `Observer`, `PostBoard` |
| `core/patterns/strategy/` | `PickupStrategy` and the 3 pickup rules |
| `core/patterns/facade/` | `SurplusService`, the only entry point for the protocol and the demo |
| `core/patterns/decorator/`, `command/`, `adapter/` | Tier 2 patterns |
| `core/protocol/` | `CommandRouter`: one text line in, response lines out |
| `core/apps/` | `server_main.cpp` (used by the GUI), `demo_main.cpp` (console demo) |
| `tests/` | one test program per pattern, plus models, protocol and urgency |
| `gui/` | `main.py`, `backend_client.py`, `theme.py` (colours, fonts, styles), `sidebar.py`, `tabs/` (Users, Donor, Receiver, Board, Time and rules) |
| `docs/` | `walkthrough.md` (one section per build step), `change_requests.md`, `report_draft.md`, `uml/` (Mermaid), `screenshots/`, `contribution_notes.md` |

Suggested reading order: `baseline_before/messy_version.cpp`, then `core/models/food_post.hpp`, then
the patterns in build order (factory, state, chain, observer, strategy), then
`core/patterns/facade/surplus_service.cpp`, then `core/protocol/command_router.cpp`, then `gui/main.py`.

## Build and test

Requirements: CMake 3.16+, a C++17 compiler (g++, clang or MSVC), Python 3.10+ (Tkinter is included).

**Linux / macOS**
```
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
./build/demo
python3 gui/main.py build/server
```

**Windows (Visual Studio 2022)**: run these from a *Developer PowerShell for VS 2022*, which puts
CMake on the PATH, in the project folder:
```
cmake -S . -B build
cmake --build build --config Debug
ctest --test-dir build -C Debug --output-on-failure
build\Debug\demo.exe
python gui\main.py build\Debug\server.exe
```
The GUI's default server path is `build\Debug\server.exe` on Windows and `build/server` elsewhere,
so `python gui/main.py` alone also works after a default build.

Expected result: 0 compiler warnings and `100% tests passed, 0 tests failed out of 12`.

## Talking to the server by hand

Start `build/server` (or `build\Debug\server.exe`) and type one command per line. Every answer ends with `END`:
```
REGISTER_DONOR|Cairo Bakery|Cairo Bakery Ltd|Maadi|2|3|1
POST_FOOD|1|bakery|20 croissants|20|pieces|600|gluten,dairy|0
LIST_POSTS|||
QUIT
```
The full command list is in spec section 11 and in `core/protocol/command_router.cpp`.

## GUI manual checklist (spec section 12)

1. The window opens and the backend starts.
2. **Users** tab, **Load demo data**: 6 users appear.
3. **Donor** tab: choose *Nile Hotel* and post cooked food with minutes until expiry `-10`. A message box shows "Expiry time is already past".
4. Post again with `120`. The **Board** shows the post as Live (green).
5. **Receiver** tab: choose two receivers in turn, select the post and press **Request claim**. On the **Board**, select the post and press **Resolve claims**: the winner follows the rule chosen on **Time and rules**.
6. **Cancel claim**: the post is Live again.
7. **Time and rules**, **+6 hours**: the post turns gray (Expired).
8. Close the window: the `server` process stops.

Tier 2 controls: **Undo** and the **Delivery** / **Refrigerated** options are on the Board tab, and the alert
channel dropdown is on the Receiver tab.
