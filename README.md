# SecondServing — Surplus Food Rescue Platform

SecondServing is a C++17 desktop application with a Python (Tkinter) GUI that connects food donors (restaurants, bakeries, hotels) with nearby charities and individuals before surplus food expires. All design patterns live in the C++ core; the GUI is a decoupled client communicating over a line-based `stdin`/`stdout` text protocol.

## Folder Tour

- `baseline_before/` — Intentionally coupled single-file baseline (`messy_version.cpp`) used for before/after comparison.
- `core/common/` — Simulated minute `Clock`, exception hierarchy (`ValidationError`, `InvalidActionError`, `NotFoundError`), and `EventType`.
- `core/models/` — Domain entities (`User`, `Donor`, `Receiver`, `FoodPost`, `CookedMeal`, `BakeryItem`, `PackagedFood`, `Produce`, `PostData`, `ClaimRequest`).
- `core/repository/` — In-memory `PostRepository` for storing and filtering posts.
- `core/patterns/` — Implemented design patterns:
  - **Tier 1:** `factory/`, `state/`, `observer/`, `strategy/`, `chain/`, `facade/`
  - **Tier 2:** `decorator/`, `command/`, `adapter/`
- `core/protocol/` — `CommandRouter` parsing `|`-delimited commands and formatting `OK`/`ERROR`/`END` responses.
- `core/apps/` — `demo_main.cpp` (scripted console demo) and `server_main.cpp` (backend process launched by the GUI).
- `gui/` — Python 3.10+ Tkinter desktop client (`main.py`, `backend_client.py`, `tabs/`).
- `tests/` — 12 standalone CTest executables (`test_models`, `test_factory`, `test_state`, `test_chain`, `test_observer`, `test_strategy`, `test_facade`, `test_protocol`, `test_features`, `test_decorator`, `test_command`, `test_adapter`).
- `docs/` — `walkthrough.md`, `change_requests.md`, `report_draft.md`, `contribution_notes.md`, and `uml/*.mmd`.

## Build, Test, and Run

### Linux / macOS (GCC or Clang)
```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
./build/demo
./build/messy_version
python3 gui/main.py build/server
```

### Windows (Visual Studio 2022 Developer Command Prompt / PowerShell)
Using Ninja (places binaries directly at `build/server.exe`):
```bat
"C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat"
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
build\demo.exe
python gui/main.py build/server.exe
```

Using Visual Studio multi-config generator (`build/Debug/server.exe`):
```powershell
cmake -S . -B build
cmake --build build
ctest --test-dir build -C Debug --output-on-failure
python gui/main.py build/Debug/server.exe
```

> Note: `gui/main.py` automatically checks `build/server.exe`, `build/Debug/server.exe`, and `build/server` if no argument is passed, so `python gui/main.py` also works when built in `build/`.

## GUI Manual Test Checklist (Section 12)

1. Run `python gui/main.py build/server` (or `build/server.exe`) — the window opens and the backend starts.
2. On the **Users** tab, click **Load demo data** — 2 donors and 4 receivers appear in the table.
3. On the **Donor** tab, post food with a negative/past expiry — the safety chain's rejection reason appears in an error popup.
4. Post valid food (e.g., `bakery`, `20 croissants`, `20`, `pieces`, `600`, `gluten,dairy`) — it appears on the **Board** tab in green (`Live`).
5. On the **Receiver** tab, have two receivers click **Request claim**; on the **Board** tab click **Resolve claims** — the winner is selected according to the rule on **Time and rules**.
6. On the **Board** tab, click **Cancel claim** — the post returns to `Live` (green). *(Tier 2: click **Undo** to reverse resolve/cancel, or select **Delivery**/**Refrigerated** and click **Apply options**.)*
7. On the **Time and rules** tab, advance the clock past the post's expiry — the post turns gray (`Expired`) on the **Board** tab.
8. Close the window — the `server` subprocess exits cleanly via `QUIT`.
