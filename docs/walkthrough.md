# SecondServing — Implementation Walkthrough

### Step 1: Skeleton, CMakeLists, and common utilities
- **What was built:**
  - `.gitignore` — ignores `build/`, compiled binaries, and Python cache files.
  - `CMakeLists.txt` — configures C++17, `/W4` (MSVC) / `-Wall -Wextra` (GCC/Clang), `secondserving_core` library, and `ctest`.
  - `README.md` — initial project placeholder (completed in Step 17).
  - `core/common/errors.h` — defines `ValidationError`, `InvalidActionError`, and `NotFoundError` derived from `std::runtime_error`.
  - `core/common/event_type.h` — defines `enum class EventType` (`PostLive`, `PostUrgent`, `PostReserved`, `ClaimCancelled`, `PostPickedUp`, `PostExpired`).
  - `core/common/clock.h`, `core/common/clock.cpp` — defines `Clock` tracking simulated whole minutes with `now()` and `advance(int minutes)`.
  - `tests/test_helper.h` — defines `TestRunner` with `check(bool condition, const std::string& message)` and `failures()`.
- **Pattern roles:**
  | Role | Class / Enum | File |
  | --- | --- | --- |
  | Exception hierarchy | `ValidationError`, `InvalidActionError`, `NotFoundError` | `core/common/errors.h` |
  | Domain events | `EventType` | `core/common/event_type.h` |
  | Simulated time utility | `Clock` | `core/common/clock.h`, `core/common/clock.cpp` |
  | Test assertion helper | `TestRunner` | `tests/test_helper.h` |
- **Design problem it solves:** Centralizes shared exceptions, event names, and a simulated clock in `core/common/` without global variables or singletons. Every later layer can depend on `common/` without pulling in concrete pattern classes.
- **How it works:** `Clock` stores an `int nowMinutes_` initialized to `0` and rejects negative advances using `InvalidActionError`. `TestRunner` stores a `failures_` counter on a local object inside each test's `main()` rather than using a global variable, and prints `PASS` or `FAIL` for each assertion:
  ```cpp
  void Clock::advance(int minutes) {
      if (minutes < 0) {
          throw InvalidActionError("Cannot advance clock by negative minutes");
      }
      nowMinutes_ = nowMinutes_ + minutes;
  }
  ```
- **Low coupling / high cohesion:** `core/common/` has zero dependencies on `models/`, `patterns/`, `protocol/`, or `apps/`, so any module can include `common/` headers without creating circular includes.
- **Open-closed proof:** Not applicable to Step 1 (infrastructure/common utilities; pattern proofs start in Step 4).
- **Test result:** Built `secondserving_core` with MSVC 19.40 (`/W4`), 0 compiler warnings; `ctest --test-dir build --output-on-failure` ran with 0 tests (expected at Step 1).
- **Likely discussion question:** *Why is `Clock` owned by the Facade instead of being a Singleton?* Keeping `Clock` as a regular class owned by `SurplusService` avoids global state, makes unit tests isolated from one another, and follows the low-coupling rule against hidden global dependencies.

### Step 2: Baseline "before" version (`messy_version.cpp`)
- **What was built:**
  - `baseline_before/messy_version.cpp` — single-file intentionally coupled baseline (~175 lines) demonstrating all pain points before applying patterns.
  - `CMakeLists.txt` — added `/EHsc` for MSVC alongside `/W4` so exception unwinding compiles with zero warnings.
- **Pattern roles:** None yet (this is the pattern-free baseline used for before/after comparison).
- **Design problem it solves:** Shows five concrete problems in one working program: `postType` checked in four separate `if/else` chains, `status` checked at the top of `publish`/`claim`/`cancel`/`pickup`, a 40-line nested `validate()`, hard-coded `std::cout << "SMS sent to ..."` inside `claim`, and a hard-coded first-come-first-served pickup rule.
- **How it works:** `MessyFoodPost` stores `postType` and `status` as plain `std::string` fields. `main()` publishes an invalid post (rejected), then publishes a valid bakery post, claims it for `"Hope Charity"`, cancels it, re-claims it for `"Nile Shelter"`, and confirms pickup:
  ```cpp
  if (status == "Live") {
      claimQueue.push_back(receiverName);
      claimedBy = claimQueue[0]; // hard-coded first-come-first-served
      status = "Reserved";
      std::cout << "SMS sent to " << donorName << ": reserved by " << claimedBy << "\n";
  }
  ```
- **Low coupling / high cohesion:** Intentionally violated here — one class handles data, validation, state transitions, notifications, and pickup selection, illustrating why the refactored architecture is needed.
- **Open-closed proof:** Not applicable (this baseline fails the open-closed test; CR1–CR5 in `docs/change_requests.md` will measure its modification cost).
- **Test result:** Built `messy_version.exe` and `secondserving_core.lib` with 0 warnings; `ctest` ran 0 tests; `build\messy_version.exe` printed rejection, publish, claim, cancel, re-claim, and pickup.
- **Likely discussion question:** *Why build `messy_version.cpp` first?* Having a working messy version makes the benefit of every design pattern concrete and measurable when filling out the CR1–CR5 change-request table.

### Step 3: Domain models and `PostRepository`
- **What was built:**
  - `core/models/users.h`, `core/models/users.cpp` — `User`, `Donor`, `Receiver`, and `ReceiverType` (`CHARITY`, `INDIVIDUAL`).
  - `core/models/post_data.h` — `PostData` input struct for creating posts.
  - `core/models/claim_request.h` — `ClaimRequest` struct holding a receiver pointer and timestamp.
  - `core/models/food_post.h`, `core/models/food_post.cpp` — abstract `FoodPost` plus `CookedMeal`, `BakeryItem`, `PackagedFood`, and `Produce` subclasses.
  - `core/repository/post_repository.h`, `core/repository/post_repository.cpp` — `PostRepository` storing posts in memory and supporting filtered queries.
  - `tests/test_models.cpp`, `CMakeLists.txt` — unit tests for models and repository (`models` test).
- **Pattern roles:**
  | Role | Class / Struct | File |
  | --- | --- | --- |
  | Abstract Product / Context | `FoodPost` | `core/models/food_post.h`, `core/models/food_post.cpp` |
  | Concrete Products | `CookedMeal`, `BakeryItem`, `PackagedFood`, `Produce` | `core/models/food_post.h`, `core/models/food_post.cpp` |
  | Repository | `PostRepository` | `core/repository/post_repository.h`, `core/repository/post_repository.cpp` |
  | Domain Entities & DTO | `User`, `Donor`, `Receiver`, `PostData`, `ClaimRequest` | `core/models/users.h`, `core/models/post_data.h`, `core/models/claim_request.h` |
- **Design problem it solves:** Replaces the monolithic `MessyFoodPost` data bag and string `postType` checks with dedicated domain types and a separate storage class (`PostRepository`) that only stores and finds posts.
- **How it works:** `FoodPost` holds shared fields (`title`, `quantity`, `expiresAt`, `allergens`, `requests`, `claimedBy`, `history`) and declares pure virtual `postType()`, `maxShelfMinutes()`, and `describe()`. `PostRepository` stores `std::shared_ptr<FoodPost>` values and filters them by state, area, and type:
  ```cpp
  if (!stateFilter.empty() && post->stateName() != stateFilter) {
      continue;
  }
  ```
- **Low coupling / high cohesion:** `PostRepository` only stores and searches posts; it never validates, sends alerts, or picks claim winners. `food_post.h` forward-declares `Donor`, `Receiver`, and `PostState` instead of including their headers.
- **Open-closed proof:** Not applicable to Step 3 (patterns start in Step 4).
- **Test result:** Built with 0 warnings; `ctest` passed 1/1 (`models` with 7 checks).
- **Likely discussion question:** *What is `FoodPost`'s single responsibility?* `FoodPost` only holds post data and delegates lifecycle behavior to its `PostState`; it never validates, alerts observers, or chooses claim winners.

### Step 4: Factory pattern (`PostFactory`)
- **What was built:**
  - `core/patterns/factory/post_factory.h`, `core/patterns/factory/post_factory.cpp` — `PostFactory::createPost(...)` creating the four concrete `FoodPost` products.
  - `tests/test_factory.cpp`, `CMakeLists.txt` — tests all four post types and `ValidationError` on unknown types (`factory` test).
- **Pattern roles:**
  | Role | Class | File |
  | --- | --- | --- |
  | Creator | `PostFactory` | `core/patterns/factory/post_factory.h`, `core/patterns/factory/post_factory.cpp` |
  | Product (abstract) | `FoodPost` | `core/models/food_post.h`, `core/models/food_post.cpp` |
  | Concrete Products | `CookedMeal`, `BakeryItem`, `PackagedFood`, `Produce` | `core/models/food_post.h`, `core/models/food_post.cpp` |
- **Design problem it solves:** In `messy_version.cpp`, `postType` was checked with `if/else` in four places (`maxShelfMinutes`, `storageRule`, `label`, `validate`). Adding a new food type meant hunting down and editing every `if/else`.
- **How it works:** `PostFactory::createPost` is the single place that inspects `data.postType` and constructs the matching `std::shared_ptr<FoodPost>` subclass (or throws `ValidationError`). Rest of the system calls polymorphic `maxShelfMinutes()` and `describe()` without checking type strings:
  ```cpp
  if (data.postType == "cooked") {
      return std::make_shared<CookedMeal>(id, donor, data, now);
  }
  ```
- **Low coupling / high cohesion:** Callers receive a `std::shared_ptr<FoodPost>` and depend only on the abstract `FoodPost` interface; `post_factory.h` forward-declares `Donor`, `FoodPost`, and `PostData`.
- **Open-closed proof:** Adding a new food type (e.g., `"dairy"`) requires adding a new `DairyProduct : public FoodPost` class plus one `if` return block inside `PostFactory::createPost` — zero edits to the repository, states, or tests.
- **Test result:** Built with 0 warnings; `ctest` passed 2/2 (`models` and `factory`, 5 checks in `test_factory`).
- **Likely discussion question:** *Where is the only `if/else` on food post type?* Inside `PostFactory::createPost()` in `core/patterns/factory/post_factory.cpp`; every other component uses virtual methods on `FoodPost`.

### Step 5: State pattern (`PostState` and concrete states)
- **What was built:**
  - `core/patterns/strategy/pickup_strategy.h` — abstract `PickupStrategy` interface forward-declared by `PostState` (concrete strategies come in Step 8).
  - `core/patterns/state/post_state.h` — abstract `PostState` base class plus `createInitialState()`.
  - `core/patterns/state/states.h`, `core/patterns/state/states.cpp` — `DraftState`, `LiveState`, `ReservedState`, `PickedUpState`, `ExpiredState`.
  - `core/models/food_post.h`, `core/models/food_post.cpp` — updated `FoodPost` to start in `DraftState` and forward lifecycle calls to `state_` after copying the `std::shared_ptr`.
  - `tests/test_state.cpp`, `CMakeLists.txt` — tests every transition row plus illegal actions (`state` test).
- **Pattern roles:**
  | Role | Class | File |
  | --- | --- | --- |
  | Context | `FoodPost` | `core/models/food_post.h`, `core/models/food_post.cpp` |
  | State (abstract) | `PostState` | `core/patterns/state/post_state.h` |
  | Concrete States | `DraftState`, `LiveState`, `ReservedState`, `PickedUpState`, `ExpiredState` | `core/patterns/state/states.h`, `core/patterns/state/states.cpp` |
- **Design problem it solves:** In `messy_version.cpp`, every lifecycle method (`publish`, `claim`, `cancel`, `pickup`) began with a brittle `if/else` chain on a string `status`, scattering transition rules across the whole class.
- **How it works:** `FoodPost` delegates each action to `state_`, copying the `std::shared_ptr<PostState>` into a local `current` first so the running state object is not destroyed mid-method when it replaces `post.state_`. Invalid transitions fall through to `PostState`'s base methods, which throw `InvalidActionError`:
  ```cpp
  void FoodPost::publish() {
      std::shared_ptr<PostState> current = state_;
      current->publish(*this);
  }
  ```
- **Low coupling / high cohesion:** `food_post.cpp` includes only the abstract `post_state.h` (via `createInitialState()`), never concrete `states.h`, and `post_state.h` only forward-declares `FoodPost`, `Receiver`, and `PickupStrategy`.
- **Open-closed proof:** Adding an `OnHoldState` (CR5) requires creating the new `PostState` subclass and pointing one transition at it (`post.setState(std::make_shared<OnHoldState>())`) without touching `PickedUpState`, `ExpiredState`, or `FoodPost`'s public API.
- **Test result:** Built with 0 warnings; `ctest` passed 3/3 (`models`, `factory`, `state` with 11 checks).
- **Likely discussion question:** *Why does `FoodPost` copy `state_` into a local `current` before calling it?* Because a state like `DraftState::publish` calls `post.setState(std::make_shared<LiveState>())`, which overwrites `post.state_`; without the local copy, `DraftState` could be destroyed while its own method is still running.

### Step 6: Chain of Responsibility pattern (`Validator` chain)
- **What was built:**
  - `core/patterns/chain/validator.h` — `ValidationResult`, abstract `Validator` (`setNext`, `addToEnd`, `check`, `checkOwnRule`), and `buildDefaultChain()`.
  - `core/patterns/chain/validators.h`, `core/patterns/chain/validators.cpp` — `DonorVerifiedCheck`, `QuantityCheck`, `ExpiryTimeCheck`, `ShelfLifeCheck`, and `AllergenCheck`.
  - `tests/test_chain.cpp`, `CMakeLists.txt` — tests all 5 failing rules, a valid post, and adding a test-only `PhotoCheck` with `addToEnd` (`chain` test).
- **Pattern roles:**
  | Role | Class / Struct | File |
  | --- | --- | --- |
  | Handler (abstract) | `Validator` | `core/patterns/chain/validator.h`, `core/patterns/chain/validators.cpp` |
  | Concrete Handlers | `DonorVerifiedCheck`, `QuantityCheck`, `ExpiryTimeCheck`, `ShelfLifeCheck`, `AllergenCheck` | `core/patterns/chain/validators.h`, `core/patterns/chain/validators.cpp` |
  | Result DTO | `ValidationResult` | `core/patterns/chain/validator.h` |
- **Design problem it solves:** In `messy_version.cpp`, one 40-line `validate()` mixed five unrelated checks inside deeply nested `if/else` blocks, so adding or reordering a rule meant risking all other checks.
- **How it works:** Each handler checks exactly one rule in `checkOwnRule(post, now)`. `Validator::check` runs `checkOwnRule`; if it fails, it immediately returns `ValidationResult{false, reason}`; otherwise it forwards to `next_`. `addToEnd` walks the chain with a `while` loop to attach a new handler:
  ```cpp
  ValidationResult mine = checkOwnRule(post, now);
  if (!mine.ok) {
      return mine;
  }
  if (next_) {
      return next_->check(post, now);
  }
  return ValidationResult{true, ""};
  ```
- **Low coupling / high cohesion:** Each concrete handler knows only its single rule; `validator.h` forward-declares `FoodPost`, and `buildDefaultChain()` lets the Facade run the whole chain through `Validator::check` without coupling to concrete handlers.
- **Open-closed proof:** Adding a new safety rule (CR3, e.g. `PhotoCheck`) needs only a new `Validator` subclass and one `addToEnd(...)` call in `buildDefaultChain()` (or on an existing chain) without editing any existing validator.
- **Test result:** Built with 0 warnings; `ctest` passed 4/4 (`models`, `factory`, `state`, `chain` with 7 checks).
- **Likely discussion question:** *What if two handlers could reject the same post?* The first handler in the chain wins and stops forwarding, returning its clear rejection reason right away.

### Step 7: Observer pattern (`PostBoard` and `Observer`)
- **What was built:**
  - `core/patterns/observer/observer.h` — abstract `Observer` with `wants(EventType, const FoodPost&)` and `update(EventType, const FoodPost&)`.
  - `core/patterns/observer/post_board.h`, `core/patterns/observer/post_board.cpp` — `PostBoard` subject managing subscriptions and publishing events.
  - `core/models/users.h`, `core/models/users.cpp` — `User` inherits `Observer`; `Donor` and `Receiver` implement `wants` and `update`.
  - `tests/test_observer.cpp`, `CMakeLists.txt` — tests area/type filtering, `PostUrgent` area bypass, donor alerts, unsubscribe, and a test-only `CountingObserver` (`observer` test).
- **Pattern roles:**
  | Role | Class | File |
  | --- | --- | --- |
  | Subject | `PostBoard` | `core/patterns/observer/post_board.h`, `core/patterns/observer/post_board.cpp` |
  | Observer (abstract) | `Observer` | `core/patterns/observer/observer.h` |
  | Concrete Observers | `Receiver`, `Donor` | `core/models/users.h`, `core/models/users.cpp` |
- **Design problem it solves:** In `messy_version.cpp`, `publish`, `claim`, and `cancel` had hard-coded `std::cout << "SMS sent to ..."` lines. Adding a new listener meant modifying the core lifecycle code.
- **How it works:** `PostBoard` stores a list of `std::shared_ptr<Observer>` and loops over them on `publishEvent`, calling `update` only when `wants` returns `true`. Filtering lives inside each observer's `wants`:
  ```cpp
  for (std::size_t i = 0; i < observers_.size(); ++i) {
      if (observers_[i]->wants(event, post)) {
          observers_[i]->update(event, post);
      }
  }
  ```
- **Low coupling / high cohesion:** `PostBoard` never includes `users.h` or inspects `Receiver`/`Donor` fields; `users.h` only includes the abstract `observer.h`, and nothing in `core/patterns/observer/` prints.
- **Open-closed proof:** Adding a new listener (e.g., an analytics logger or `CountingObserver`) requires only a new `Observer` subclass and one `board.subscribe(...)` call with zero edits to `PostBoard`.
- **Test result:** Built with 0 warnings; `ctest` passed 5/5 (`models`, `factory`, `state`, `chain`, `observer` with 5 checks).
- **Likely discussion question:** *Who is the Subject and who are the Observers?* `PostBoard` is the Subject (`subscribe`, `unsubscribe`, `publishEvent`), and `Receiver` and `Donor` (via `User : public Observer`) are the Concrete Observers.

### Step 8: Strategy pattern (`PickupStrategy`)
- **What was built:**
  - `core/patterns/strategy/pickup_strategy.h` — abstract `PickupStrategy` (`choose`, `name`).
  - `core/patterns/strategy/strategies.h`, `core/patterns/strategy/strategies.cpp` — `FirstComeFirstServed`, `CharityFirst`, and `ClosestFirst`.
  - `tests/test_strategy.cpp`, `CMakeLists.txt` — tests one fixed request set where all 3 strategies pick different winners, plus empty-list and no-charity fallback checks (`strategy` test).
- **Pattern roles:**
  | Role | Class | File |
  | --- | --- | --- |
  | Strategy (abstract) | `PickupStrategy` | `core/patterns/strategy/pickup_strategy.h` |
  | Concrete Strategies | `FirstComeFirstServed`, `CharityFirst`, `ClosestFirst` | `core/patterns/strategy/strategies.h`, `core/patterns/strategy/strategies.cpp` |
  | Context | `LiveState` / `SurplusService` | `core/patterns/state/states.cpp` |
- **Design problem it solves:** In `messy_version.cpp`, `claim()` hard-coded `claimQueue[0]` (first-come-first-served). Supporting `CharityFirst` or `ClosestFirst` required editing the claim method itself.
- **How it works:** `LiveState::resolveClaims` calls `strategy.choose(post.requests, post)` on the abstract `PickupStrategy` interface without knowing which concrete algorithm is active. `ClosestFirst` compares squared Euclidean distance `dx*dx + dy*dy` to avoid floating-point `sqrt`:
  ```cpp
  int dx = receiver.x - post.x;
  int dy = receiver.y - post.y;
  return dx * dx + dy * dy;
  ```
- **Low coupling / high cohesion:** Each strategy implements one pickup rule, and `states.cpp` includes only the abstract `pickup_strategy.h` header, never `strategies.h`.
- **Open-closed proof:** Adding a new rule (e.g., `"MOST_URGENT"` or `"LARGEST_CHARITY"`, CR4) needs only a new `PickupStrategy` subclass and one registration line in the Facade's strategy map.
- **Test result:** Built with 0 warnings; `ctest` passed 6/6 (`models`, `factory`, `state`, `chain`, `observer`, `strategy` with 5 checks).
- **Likely discussion question:** *How is Strategy different from State here?* Strategy is chosen from outside (by the user or urgency rule) to swap how a claim winner is picked, whereas State changes internally as the post moves through its lifecycle (`Draft -> Live -> Reserved -> PickedUp/Expired`).

### Step 9: Facade pattern (`SurplusService`) and console demo (`demo_main.cpp`)
- **What was built:**
  - `core/patterns/facade/surplus_service.h`, `core/patterns/facade/surplus_service.cpp` — `SurplusService` Facade owning `Clock`, `PostFactory`, `Validator` chain, `PostRepository`, `PostBoard`, and `PickupStrategy` registry.
  - `core/apps/demo_main.cpp` — scripted console demo walking through steps 1–8 and 10 of Section 16.
  - `tests/test_facade.cpp`, `CMakeLists.txt` — tests full end-to-end flow through `SurplusService` only (`facade` test).
- **Pattern roles:**
  | Role | Class | File |
  | --- | --- | --- |
  | Facade | `SurplusService` | `core/patterns/facade/surplus_service.h`, `core/patterns/facade/surplus_service.cpp` |
  | Subsystems | `PostFactory`, `Validator`, `PostRepository`, `PostBoard`, `PickupStrategy`, `Clock` | `core/patterns/*`, `core/repository/`, `core/common/` |
  | Client App | `demo` (`main`) | `core/apps/demo_main.cpp` |
- **Design problem it solves:** Without a Facade, callers (`demo_main.cpp` and later `command_router.cpp`) would have to coordinate six subsystems (`PostFactory`, validation chain, `PostState`, `PostRepository`, `PostBoard`, `Clock`) manually and repeat the same steps everywhere.
- **How it works:** `SurplusService::postFood` creates the post via `PostFactory`, runs the `Validator` chain (returning `PostResult{false, 0, reason}` on rejection without throwing), transitions the post to `Live`, stores it in `PostRepository`, and fires `PostLive` on `PostBoard`:
  ```cpp
  ValidationResult check = chain_->check(*post, now);
  if (!check.ok) {
      return PostResult{false, 0, check.reason};
  }
  post->publish();
  repository_->add(post);
  board_->publishEvent(EventType::PostLive, *post);
  ```
- **Low coupling / high cohesion:** `surplus_service.h` forward-declares all subsystem classes (`PostFactory`, `Validator`, `PostRepository`, `PostBoard`, `PickupStrategy`), so neither `demo_main.cpp` nor `test_facade.cpp` ever includes `factory/`, `chain/`, `state/`, `observer/`, or `strategy/` headers.
- **Open-closed proof:** Strategies are stored in `strategies_` (`std::map<std::string, std::shared_ptr<PickupStrategy>>`), so registering a new strategy needs only one new line in `SurplusService::SurplusService()`.
- **Test result:** Built with 0 warnings; `ctest` passed 7/7 (`models`, `factory`, `state`, `chain`, `observer`, `strategy`, `facade` with 8 checks), and `build\demo.exe` ran the full flow cleanly.
- **Likely discussion question:** *What does `demo_main.cpp` (and the protocol layer) know about?* Only `SurplusService` (the Facade) and plain data types (`PostData`, `PostFilter`, `PostResult`, `ReceiverType`); it never touches `PostFactory`, `Validator`, `PostState`, or `PostBoard`.

### Step 10: Protocol router (`CommandRouter`) and `server_main.cpp`
- **What was built:**
  - `core/protocol/command_router.h`, `core/protocol/command_router.cpp` — `CommandRouter` parsing `|`-delimited commands, calling `SurplusService`, and returning `OK`/`ERROR`/`END` response lines without doing I/O itself.
  - `core/apps/server_main.cpp` — line loop reading stdin, calling `router.handleLine(line)`, printing lines, and calling `std::cout.flush()` after `END`.
  - `tests/test_protocol.cpp`, `CMakeLists.txt` — tests `REGISTER_DONOR`, `REGISTER_RECEIVER`, `POST_FOOD`, `LIST_POSTS|||`, `CANCEL_CLAIM` errors, unknown commands, wrong argument counts, extra pipes, and `QUIT` (`protocol` test).
- **Pattern roles:**
  | Role | Class / App | File |
  | --- | --- | --- |
  | Protocol Adapter / Router | `CommandRouter` | `core/protocol/command_router.h`, `core/protocol/command_router.cpp` |
  | Backend Server | `server` (`main`) | `core/apps/server_main.cpp` |
- **Design problem it solves:** Keeps the Python GUI completely decoupled from C++ headers and memory; `server` talks over plain stdin/stdout text lines and `CommandRouter` stays testable without a terminal.
- **How it works:** `handleLine` splits on `|` while preserving empty fields (so `LIST_POSTS|||` yields 3 empty filter strings), validates argument counts and numeric/boolean fields, calls `SurplusService`, catches any `std::exception` into `ERROR|<message>`, and appends `END`:
  ```cpp
  for (std::size_t i = 0; i < response.size(); ++i) {
      std::cout << response[i] << "\n";
  }
  std::cout.flush();
  ```
- **Low coupling / high cohesion:** `core/protocol/` includes only `facade/surplus_service.h`, `models/food_post.h`, and `common/errors.h` — zero headers from `factory/`, `chain/`, `state/`, `observer/`, or `strategy/`.
- **Open-closed proof:** The GUI can be replaced with any other language or UI toolkit without touching a single line of C++, because the protocol contract stays unchanged.
- **Test result:** Built with 0 warnings; `ctest` passed 8/8 (`protocol` with 9 checks), and piping commands into `build\server.exe` produced the exact expected `OK`/`ERROR`/`END` responses.
- **Likely discussion question:** *Why does the server flush `stdout` after every `END`?* When `stdout` is connected to a pipe (not a terminal), C++ block-buffers output; without `std::cout.flush()`, the Python GUI reading `stdout` line-by-line would hang forever waiting for `END`.

### Step 11: Tier 1 checkpoint and initial UML class diagrams
- **What was built:**
  - `docs/uml/factory.mmd`, `docs/uml/state.mmd`, `docs/uml/chain.mmd`, `docs/uml/observer.mmd`, `docs/uml/strategy.mmd`, `docs/uml/facade.mmd`, `docs/uml/overall.mmd` — Mermaid class diagrams for every Tier 1 pattern plus the overall system diagram (showing the GUI as a single external box).
- **Pattern roles:** Consolidates all six Tier 1 patterns (`PostFactory`, `PostState`, `Validator`, `PostBoard`/`Observer`, `PickupStrategy`, `SurplusService`).
- **Design problem it solves:** Confirms that all six Tier 1 patterns compile cleanly, satisfy every unit and integration test, and obey the include-direction rules before building the GUI.
- **How it works:** `demo.exe` runs the full end-to-end flow through `SurplusService` while `server.exe` exposes the same Facade over stdin/stdout text lines.
- **Low coupling / high cohesion:** Verified that neither `core/protocol/` nor `core/apps/` includes any header from `factory/`, `chain/`, `state/`, `observer/`, or `strategy/`.
- **Open-closed proof:** All six Tier 1 patterns are independently extensible and documented in `docs/uml/`.
- **Test result:** Built with 0 warnings; `ctest` passed 8/8 (`models`, `factory`, `state`, `chain`, `observer`, `strategy`, `facade`, `protocol`), and `build\demo.exe` completed steps 1–8 and 10 cleanly.
- **Likely discussion question:** *Why do we verify Tier 1 and `demo.exe` before starting the GUI?* Because the graded design patterns live entirely in the C++ core; proving them green first guarantees the architecture works even before any UI code exists.

### Step 12: GUI Part 1 (`backend_client.py`, `main.py`, `Users` and `Board` tabs)
- **What was built:**
  - `gui/backend_client.py` — `BackendClient` starting `server` via `subprocess.Popen` and reading lines until `END`.
  - `gui/main.py` — `SecondServingApp` window with `ttk.Notebook`, `refresh_all()`, and clean `on_close()` sending `QUIT`.
  - `gui/tabs/__init__.py`, `gui/tabs/users_tab.py` — `UsersTab` with Donor/Receiver forms, **Load demo data**, and `LIST_USERS` table.
  - `gui/tabs/board_tab.py` — `BoardTab` with state/area/type filters, color-tagged posts `Treeview` (`Live` green, `Reserved` orange, `PickedUp` blue, `Expired` gray), Resolve/Cancel/Pickup buttons, and post history box.
- **Pattern roles:** External presentation client (`PythonTkinterGUI`) talking exclusively to `CommandRouter` (`server.exe`) over stdin/stdout text lines.
- **Design problem it solves:** Gives users a desktop UI without embedding any business logic, state rules, or C++ classes in Python.
- **How it works:** Every action sends one `|`-delimited line via `BackendClient.send`, displays any `ERROR|` with `messagebox.showerror`, and otherwise calls `refresh_all()` so every tab stays synchronized with the C++ backend.
- **Low coupling / high cohesion:** Python checks only empty fields and integer parsing (`"must be a number"`). All validation, state transitions, and alerts happen inside the C++ core.
- **Open-closed proof:** The GUI can be replaced or extended tab-by-tab without editing `core/` because it depends only on the text protocol.
- **Test result:** C++ build has 0 warnings, `ctest` passed 8/8; Python Tkinter launch check opened `SecondServingApp`, started `build/server.exe`, ran **Load demo data** (`Users rows: 6`), and exited cleanly (`GUI part 1 OK`).
- **Likely discussion question:** *Why does the GUI contain no business rules or threads?* Putting business rules only in C++ keeps the GUI decoupled and testable, and avoiding threads works because every C++ command responds in milliseconds over a synchronous pipe.

### Step 13: GUI Part 2 (`DonorTab` and `ReceiverTab`)
- **What was built:**
  - `gui/tabs/donor_tab.py` — `DonorTab` with donor selector, food type dropdown, post inputs, **Post food** button, and safety-chain rejection popup.
  - `gui/tabs/receiver_tab.py` — `ReceiverTab` with receiver selector, alert inbox list, Live posts table, and **Request claim** button.
  - `gui/main.py` — registered `DonorTab` and `ReceiverTab` in the notebook and `refresh_all()`.
- **Pattern roles:** GUI tabs remain pure presentation views over the C++ Facade protocol (`POST_FOOD`, `LIST_USERS`, `LIST_POSTS`, `GET_INBOX`, `REQUEST_CLAIM`).
- **Design problem it solves:** Allows donors to submit surplus posts (seeing validation reasons from `Validator`) and receivers to see filtered alerts from `PostBoard` and submit `ClaimRequest`s.
- **How it works:** After `DonorTab._submit_post()` or `ReceiverTab._request_claim()` succeeds, `refresh_all()` reloads every tab (`Users`, `Donor`, `Receiver`, `Board`) from the backend.
- **Low coupling / high cohesion:** Each tab handles only its own widgets and delegates all rules to `BackendClient.send(...)`.
- **Open-closed proof:** Adding these two tabs required zero changes to the C++ backend or existing tabs beyond registering them in `gui/main.py`.
- **Test result:** C++ build has 0 warnings, `ctest` passed 8/8; GUI simulation passed manual checks 3, 4, and 5 (`Check3 rejected: True`, `Check4 board rows: 1`, `Check5 state: Reserved`).
- **Likely discussion question:** *Where do the safety rejection messages shown in the Donor tab come from?* They come directly from the C++ Chain of Responsibility (`Validator::check`) via `ERROR|<reason>` returned by `CommandRouter`; the GUI never validates shelf life or allergens.

### Step 14: GUI Part 3 (`TimeTab` and full manual checklist)
- **What was built:**
  - `gui/tabs/time_tab.py` — `TimeTab` showing the simulated clock (`GET_CLOCK`), `+30 min` / `+2 hours` / `+6 hours` buttons (`ADVANCE_TIME`), pickup rule dropdown (`SET_STRATEGY`), and impact summary table (`GET_SUMMARY`).
  - `gui/main.py` — registered `TimeTab` in the notebook and `refresh_all()`.
- **Pattern roles:** Presentation screen driving `Clock`, `PickupStrategy`, and `SurplusService::getSummary()` solely through the text protocol.
- **Design problem it solves:** Lets users fast-forward simulated time to trigger urgency/expiry, switch pickup strategies at runtime, and monitor impact metrics without touching C++ code.
- **How it works:** Clicking `+2 hours` sends `ADVANCE_TIME|120`, then calls `refresh_all()`, which reloads the clock label, impact summary table, and colored post states on the Board tab.
- **Low coupling / high cohesion:** `TimeTab` stores zero local clock or strategy state; it always reads the authoritative clock and summary from `BackendClient.send(...)`.
- **Open-closed proof:** Switching pickup strategies in `TimeTab` sends the strategy name to `SurplusService::setStrategy`, which resolves it via the Facade's strategy registry.
- **Test result:** C++ build has 0 warnings, `ctest` passed 8/8; GUI simulation passed manual checks 1–8 (`Resolved winner: Maadi Shelter`, `Check6 state after cancel: Live`, `Check7 state+tag: Expired ['Expired']`, `Check8 server stopped: True`).
- **Likely discussion question:** *What happens in the GUI when the user closes the window?* `SecondServingApp.on_close()` calls `BackendClient.close()`, which sends `QUIT` over `stdin` and waits for `server.exe` to exit cleanly before destroying the Tkinter window.

### Step 15: Urgency mode (F13) and Impact Summary (F17)
- **What was built:**
  - `core/patterns/facade/surplus_service.cpp` — enhanced `getSummary()` to include per-donor `meals_saved` and `expired` counts alongside global totals (F17), working with `advanceTime()` urgency mode (F13).
  - `tests/test_features.cpp`, `CMakeLists.txt` — tests F13 urgency flag, area-bypassing `PostUrgent` alert, automatic switch to `CLOSEST_FIRST`, and F17 global + per-donor stats (`features` test).
- **Pattern roles:** Combines State (`LiveState` / `FoodPost::urgent`), Observer (`PostUrgent` ignoring `Receiver` area filter), Strategy (auto-switching to `ClosestFirst`), and Facade (`SurplusService::advanceTime` and `getSummary`).
- **Design problem it solves:** Food about to expire within 30 minutes needs wider visibility and faster pickup than normal posts, and teams/donors need aggregate + per-donor waste-reduction metrics.
- **How it works:** When `advanceTime()` sees a `Live` post with `<= 30` minutes remaining, it marks `post->urgent = true`, switches `currentStrategy_` to `CLOSEST_FIRST`, and publishes `EventType::PostUrgent`, which `Receiver::wants()` accepts for matching food types regardless of area. Optional F18 (save/load) was skipped per priority order so Tier 2 can be implemented cleanly.
- **Low coupling / high cohesion:** Urgency coordinates existing abstractions (`Observer::wants`, `PickupStrategy`, `PostRepository`) without adding special-case branches inside `PostBoard` or `PostRepository`.
- **Open-closed proof:** Uses the already-registered `CLOSEST_FIRST` strategy and existing `EventType::PostUrgent` hook.
- **Test result:** Built with 0 warnings; `ctest` passed 9/9 (`features` with 6 checks).
- **Likely discussion question:** *How does `PostUrgent` reach receivers outside the post's original area?* `Receiver::wants(EventType::PostUrgent, post)` checks `wantedTypes` only and skips the `wantedAreas` check, while `PostBoard` remains unchanged.

### Step 16: Tier 2 patterns (Decorator, Command, Adapter), GUI controls, and UML
- **What was built:**
  - `core/patterns/decorator/pickup_service.h`, `pickup_options.h`, `pickup_options.cpp` — `PickupService`, `BasicPickup`, `PickupOption`, `DeliveryOption`, `RefrigeratedOption`.
  - `core/patterns/command/command.h`, `commands.h`, `commands.cpp` — `Command`, `CommandHistory`, `ResolveClaimsCommand`, `CancelClaimCommand`.
  - `core/patterns/adapter/fake_services.h`, `notification_channel.h`, `channels.h`, `channels.cpp` — `NotificationChannel`, `FakeSmsApi`/`FakeWhatsAppApi`/`FakeEmailApi`, and `SmsChannel`/`WhatsAppChannel`/`EmailChannel`.
  - `core/models/food_post.*`, `core/models/users.*`, `core/patterns/state/*`, `core/patterns/facade/surplus_service.*`, `core/protocol/command_router.cpp`, `core/apps/demo_main.cpp` — integrated `ADD_OPTION`, `UNDO`, `SET_CHANNEL`, and demo step 9.
  - `gui/tabs/board_tab.py`, `gui/tabs/receiver_tab.py` — added **Undo**, **Delivery**/**Refrigerated** checkboxes + **Apply options**, and **Channel** dropdown (`SMS`, `WHATSAPP`, `EMAIL`).
  - `tests/test_decorator.cpp`, `tests/test_command.cpp`, `tests/test_adapter.cpp`, `CMakeLists.txt` — dedicated unit/integration tests for each Tier 2 pattern.
  - `docs/uml/decorator.mmd`, `docs/uml/command.mmd`, `docs/uml/adapter.mmd`, `docs/uml/overall.mmd` — Mermaid UML diagrams updated with Tier 2.
- **Pattern roles:**
  | Pattern | Role | Class | File |
  | --- | --- | --- | --- |
  | Decorator | Component / Concrete / Decorator | `PickupService`, `BasicPickup`, `PickupOption`, `DeliveryOption`, `RefrigeratedOption` | `core/patterns/decorator/*` |
  | Command | Command / Concrete / Invoker / Receiver | `Command`, `ResolveClaimsCommand`, `CancelClaimCommand`, `CommandHistory`, `SurplusService` | `core/patterns/command/*` |
  | Adapter | Target / Adapters / Adaptees | `NotificationChannel`, `SmsChannel`, `WhatsAppChannel`, `EmailChannel`, `Fake*Api` | `core/patterns/adapter/*` |
- **Design problem it solves:**
  - Decorator avoids subclass explosion for combinations like delivery + refrigerated handling.
  - Command turns `resolveClaims` and `cancelClaim` into undoable objects with saved state.
  - Adapter hides incompatible third-party SMS/WhatsApp/Email method signatures behind one `NotificationChannel::send` interface.
- **How it works:** `FoodPost` holds a `PickupService` wrapped dynamically by `DeliveryOption`/`RefrigeratedOption`; `SurplusService` runs `ResolveClaimsCommand`/`CancelClaimCommand` through `CommandHistory`; `Receiver::update` writes to `inbox` and sends via `NotificationChannel`:
  ```cpp
  if (channel_ && !inbox.empty()) {
      channel_->send(name, inbox.back());
  }
  ```
- **Low coupling / high cohesion:** `FoodPost` only depends on abstract `PickupService`, `Receiver` only depends on abstract `NotificationChannel`, and `CommandHistory` only depends on abstract `Command`.
- **Open-closed proof:** Adding a new pickup option, a new undoable command, or a new notification channel (e.g., Push notification) only adds a new subclass and one registration line in `SurplusService`.
- **Test result:** Built with 0 warnings; `ctest` passed 12/12 (`models`, `factory`, `state`, `chain`, `observer`, `strategy`, `facade`, `protocol`, `features`, `decorator`, `command`, `adapter`); `build\demo.exe` completed steps 1–10; GUI Tier 2 controls passed.
- **Likely discussion question:** *Why does `CancelClaimCommand::undo()` refuse to undo if the post already expired or got a new winner?* Because restoring the old winner after expiry or after someone else already claimed the post would break the post's State invariants.

### Step 17: Clean-up, README, report support material, and fresh-clone check
- **What was built:**
  - `README.md` — full project overview, folder tour, Windows/Linux build & run commands, and the 8-item GUI manual checklist.
  - `docs/change_requests.md` — CR1–CR5 cost comparison table filled from `baseline_before/messy_version.cpp` and the final pattern code.
  - `docs/report_draft.md` — complete 10-section report draft matching Section 17, including one post's lifecycle walkthrough and a Mermaid sequence diagram.
  - `docs/contribution_notes.md` — 5–8 sentence template per team member (A, B, C) for the humans to fill in.
  - `core/patterns/facade/surplus_service.h`, `surplus_service.cpp` — extracted `buildDonorStat` helper so `getSummary` stays concise.
- **Pattern roles:** All Tier 1 (6 patterns) and Tier 2 (3 patterns) are finalized, documented, and mapped in `docs/report_draft.md` and `docs/uml/*.mmd`.
- **Design problem it solves:** Completes all graded documentation, change-request proofs, UML diagrams, and clean-clone verification required by Section 20.
- **How it works:** Audited all headers and source files for zero forbidden constructs (`new`/`delete`, `dynamic_cast`, `auto`, `std::function`, printing inside `core/patterns/`, forbidden includes in `core/protocol/` or `core/apps/`), rebuilt from a fresh `git clone`, and ran all 12 tests plus `demo.exe` and the GUI checks.
- **Low coupling / high cohesion:** Confirmed zero includes from `core/protocol/` or `core/apps/` into `factory/`, `chain/`, `state/`, `observer/`, `strategy/`, `decorator/`, `command/`, or `adapter/`.
- **Open-closed proof:** Documented for all patterns in `docs/change_requests.md` and `docs/report_draft.md` Section 9.
- **Test result:** Built with 0 warnings; `ctest` passed 12/12 on both the working repo and a fresh `git clone`; `demo.exe` and `messy_version.exe` ran cleanly.
- **Likely discussion question:** *Show low coupling and high cohesion in your code.* High cohesion: `FoodPost` only holds post data and state delegation, `PostRepository` only stores/filters posts, and each `Validator` checks one rule; low coupling: `CommandRouter` and `demo_main.cpp` talk only to `SurplusService`, and the Python GUI talks only over stdin/stdout text lines.
