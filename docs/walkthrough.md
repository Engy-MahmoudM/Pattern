# SecondServing build walkthrough

One section per build step (spec section 14). Written for the team to reuse in the report.
Build environment used: Windows 11, MSVC 19.40 (Visual Studio 2022), CMake bundled with Visual Studio,
Debug configuration, warning level `/W4` (MSVC's equivalent of `-Wall -Wextra`).

### Step 1: Skeleton, CMake, common utilities
- **What was built:**
  - `CMakeLists.txt`: C++17, warnings on (`-Wall -Wextra` or `/W4` on MSVC), one static library `secondserving_core`, a test loop.
  - `core/common/errors.h`: `ValidationError`, `InvalidActionError`, `NotFoundError` (all derive from `std::runtime_error`).
  - `core/common/clock.h/.cpp`: simulated clock in whole minutes (`now()`, `advance()`).
  - `core/common/event_type.h/.cpp`: `enum class EventType` and `eventName()`.
  - `tests/test_helper.h`: `check(condition, message)` prints PASS/FAIL and counts failures.
  - `.gitignore`, `README.md` stub, empty folder skeleton.
- **Pattern roles:** none yet (infrastructure step).

  | Role | Class | File |
  |---|---|---|
  | (shared utility) | `Clock` | `core/common/clock.h` |
  | (shared utility) | `ValidationError`, `InvalidActionError`, `NotFoundError` | `core/common/errors.h` |
- **Design problem it solves:** the messy baseline mixes error printing and time handling into every method. Here errors become one family of exceptions and time becomes one small object, so later classes can share them.
- **How it works:** `Clock` is just an integer that only moves forward. It is owned by the Facade (not a Singleton) so each test can make a fresh clock.
  ```cpp
  void Clock::advance(int minutes) {
      if (minutes < 0) { throw ValidationError("Cannot move the clock backwards"); }
      nowMinutes_ = nowMinutes_ + minutes;
  }
  ```
- **Low coupling / high cohesion:** `common/` depends on nothing else in the project; everything may include it, but it includes nothing back.
- **Open-closed proof:** n/a (no pattern yet). Adding a new test only needs a new `tests/test_x.cpp` plus one word in `TEST_NAMES`.
- **Test result:** `cmake --build build --config Debug` succeeded with 0 warnings; `ctest -C Debug` reported "No tests were found" (expected, 0 tests).
- **Likely discussion question:** *Why is the clock not a Singleton?* Because tests need independent clocks they can fast-forward; the Facade owns one clock and passes the time to whoever needs it.

### Step 2: Baseline "before" version
- **What was built:**
  - `baseline_before/messy_version.cpp`: one-file, working, deliberately messy version (222 lines).
  - `CMakeLists.txt`: new `messy_version` target (does not link the core library).
- **Pattern roles:** none; this file is the "before" picture. Each pain point is labelled with the pattern that later fixes it.

  | Pain point in the baseline | Where | Fixed by |
  |---|---|---|
  | `postType` string checked with if/else in 6 places | `maxShelfMinutes`, `defaultUnit`, `describe`, `validate` (x2), `makePost` | Factory |
  | `status` string checked at the top of every action | `publish`, `claim`, `resolve`, `cancel`, `pickup` | State |
  | one long nested `validate()` | `FoodPost::validate` | Chain of Responsibility |
  | `std::cout << "SMS sent to ..."` inside `claim` | `claim`, `resolve`, `cancel` | Observer (+ Adapter) |
  | first-come rule hard-coded | `resolve` uses `requests[0]` | Strategy |
  | create/validate/publish repeated in `main` | `main` | Facade |
- **Design problem it solves:** it shows the problem. Adding a "produce" type means editing six places; adding WhatsApp alerts means editing three action methods; every status rule is spread across five methods.
- **How it works:** a single `FoodPost` struct-like class with public fields. For example, the claim method mixes rule checking, storage and notification:
  ```cpp
  void claim(const MessyReceiver& receiver) {
      if (status == "Live") {
          requests.push_back(receiver);
          std::cout << "SMS sent to " << receiver.phone << ": you requested " << title << "\n";
      } else if (status == "Expired") { ... }
  }
  ```
- **Low coupling / high cohesion:** the counter-example: `FoodPost` stores data, validates, notifies and picks winners, i.e. four jobs in one class (low cohesion), and `main` depends on every detail (high coupling).
- **Open-closed proof:** fails here on purpose: no change can be made by only adding files.
- **Test result:** build exit 0, 0 warnings. `messy_version.exe` printed a post, a rejection (missing allergens), claim + "SMS sent" lines, the winner (Sara), cancel back to Live, claim again, pickup (`PickedUp`), and the refused late claim.
- **Likely discussion question:** *State: why not just a status string?* Because then every action starts with the same if/else on the string, and a new status (like "On Hold") means editing every action; with State each status is one class that knows its own allowed actions.

### Step 3: Domain models and PostRepository
- **What was built:**
  - `core/models/users.h/.cpp`: `User` (id, name, area, x, y, inbox), `Donor` (business name, verified), `Receiver` (type, wanted areas/types).
  - `core/models/food_post.h/.cpp`: abstract `FoodPost` plus the four food types `CookedMeal`, `BakeryItem`, `PackagedFood`, `Produce`.
  - `core/models/post_data.h`: plain input struct for the Factory. `core/models/claim_request.h`: one claim request.
  - `core/repository/post_repository.h/.cpp`: stores and finds posts.
  - `tests/test_models.cpp`: 10 checks.
- **Pattern roles:** the Factory's products are created here (the Factory itself comes in step 4).

  | Role | Class | File |
  |---|---|---|
  | Product (abstract) | `FoodPost` | `core/models/food_post.h` |
  | Concrete Products | `CookedMeal`, `BakeryItem`, `PackagedFood`, `Produce` | `core/models/food_post.h/.cpp` |
  | Repository (no pattern) | `PostRepository` | `core/repository/post_repository.h` |
- **Design problem it solves:** in the baseline, shelf life, default unit, display text and the allergen rule were each an if/else on a `postType` string. Here each food type is a class that answers those questions itself (`maxShelfMinutes()`, `defaultUnit()`, `describe()`, `needsAllergenList()`).
- **How it works:** `FoodPost` holds the shared data; the subclasses only answer type-specific questions. Example:
  ```cpp
  int Produce::maxShelfMinutes() const { return 2880; }
  bool Produce::needsAllergenList() const { return false; }   // the only type without an allergen list
  ```
- **Low coupling / high cohesion:** `PostRepository` has exactly one job (store/find). `food_post.h` only *forward-declares* `Donor` and `Receiver`; `food_post.cpp` includes the real `users.h`.
- **Assumptions:** the inbox lives in `User` (both donors and receivers get messages). An empty wanted-areas/types list means "anything". `User` inherits `Observer` only from step 7, when the Observer interface exists.
- **Open-closed proof:** see step 4 (adding a type = one new class + one line in the factory).
- **Test result:** `test_models`: 10 PASS, 0 FAIL. `ctest`: 1/1 passed. 0 warnings.
- **Incident:** the first build of this step crashed the MSVC linker (`LNK1000`). The real cause was that drive C: was full (about 2 MB free). The project was cloned to `D:\savr` with full history and all work continues there; compiler temp files also go to D:. No code change was needed.
- **Likely discussion question:** *Factory: where is the only if/else on type?* After step 4 it is only inside `PostFactory::createPost`; every other "it depends on the type" question is answered by the post subclass through a virtual method.

### Step 4: Factory
- **What was built:**
  - `core/patterns/factory/post_factory.h/.cpp`: `PostFactory::createPost(id, donor, data, now)`.
  - `tests/test_factory.cpp`: 15 checks (4 types x 3 checks, produce allergen rule, describe, unknown type).
- **Pattern roles:**

  | Role | Class | File |
  |---|---|---|
  | Creator | `PostFactory` | `core/patterns/factory/post_factory.h` |
  | Product (abstract) | `FoodPost` | `core/models/food_post.h` |
  | Concrete Products | `CookedMeal`, `BakeryItem`, `PackagedFood`, `Produce` | `core/models/food_post.h/.cpp` |
- **Design problem it solves:** the baseline checked the `postType` string in six places. Adding "produce" meant finding and editing all six. Now the string is looked at exactly once, when the object is created.
- **How it works:** the caller passes a `PostData` with `postType = "bakery"`; the factory turns the string into the right class, and from then on nobody needs the string again:
  ```cpp
  if (data.postType == "bakery") {
      return std::make_shared<BakeryItem>(id, donor, data, now);
  }
  ...
  throw ValidationError("Unknown post type: " + data.postType);
  ```
- **Low coupling / high cohesion:** `post_factory.h` only forward-declares `FoodPost`, `Donor` and `PostData`; callers get back a `shared_ptr<FoodPost>` (the abstract type), never a concrete class.
- **Open-closed proof:** to add a "frozen" type: one new subclass `FrozenFood` (new code) + one `if (data.postType == "frozen")` branch in `createPost`. No other file changes: the validators, the facade and the GUI keep working because they only call virtual methods.
- **Test result:** `test_factory`: 15 PASS, 0 FAIL. `ctest`: 2/2 passed. 0 warnings.
- **Likely discussion question:** *Where is the only if/else on type?* In `PostFactory::createPost`. Everything else (shelf life, unit, allergen rule, text) is a virtual method answered by the product subclass.

### Step 5: State
- **What was built:**
  - `core/patterns/state/post_state.h`: abstract `PostState` (default: every action is refused).
  - `core/patterns/state/states.h/.cpp`: `DraftState`, `LiveState`, `ReservedState`, `PickedUpState`, `ExpiredState`.
  - `core/models/food_post.h/.cpp`: `FoodPost` now holds `state_` and forwards `publish`, `requestClaim`, `resolveClaims`, `cancelClaim`, `confirmPickup`, `expire`.
  - `core/patterns/strategy/pickup_strategy.h`: the abstract `PickupStrategy`, needed now because `resolveClaims` takes one (concrete strategies come in step 8).
  - `tests/test_state.cpp`: 19 checks.
- **Pattern roles:**

  | Role | Class | File |
  |---|---|---|
  | Context | `FoodPost` | `core/models/food_post.h` |
  | State (abstract) | `PostState` | `core/patterns/state/post_state.h` |
  | Concrete States | `DraftState`, `LiveState`, `ReservedState`, `PickedUpState`, `ExpiredState` | `core/patterns/state/states.h/.cpp` |
- **Design problem it solves:** in the baseline, `status` was a string and `publish`, `claim`, `resolve`, `cancel`, `pickup` each began with if/else on it. Nothing stopped a new method from forgetting a check (e.g. claiming an expired post). Now each state class lists exactly the actions it allows; everything else is refused in one place.
- **How it works:** the base `PostState` refuses everything (`"Cannot claim: post is Expired"`). A concrete state overrides only its legal actions and moves the post on with `setState`. `FoodPost` copies the pointer before calling, because the state replaces itself mid-call:
  ```cpp
  void FoodPost::publish() {
      std::shared_ptr<PostState> current = state_;   // keeps the old state alive while it runs
      current->publish(*this);
  }
  void DraftState::publish(FoodPost& post) {
      post.setState(std::make_shared<LiveState>());
      post.addHistory("Published");                  // uses post only, never this
  }
  ```
- **Low coupling / high cohesion:** `post_state.h` only forward-declares `FoodPost` and `PickupStrategy`; `states.cpp` includes the real headers. States never print and never raise events; that is the Facade's job (step 9). The Facade will ask `isOpen()` / `acceptsClaims()` instead of comparing state names.
- **Assumptions:** resolving with no requests and a second request by the same receiver both throw `InvalidActionError`.
- **Open-closed proof:** CR5 "On Hold": add `OnHoldState` (new class) and one override in the state that leads to it (e.g. a `hold()` action in `LiveState`). No if/else elsewhere changes, because other states already refuse unknown actions by default.
- **Test result:** `test_state`: 19 PASS, 0 FAIL (all 8 table rows + 9 illegal-action/edge checks + history). `ctest`: 3/3 passed. 0 warnings.
- **Likely discussion question:** *What happens if you cancel an expired post?* `ExpiredState` does not override `cancelClaim`, so the base class throws `InvalidActionError("Cannot cancel claim: post is Expired")`; the protocol turns it into `ERROR|Cannot cancel claim: post is Expired`.

### Step 6: Chain of Responsibility
- **What was built:**
  - `core/patterns/chain/validator.h`: `ValidationResult {ok, reason}` and the abstract `Validator` (`setNext`, `addToEnd`, `check`, protected `checkOwnRule`).
  - `core/patterns/chain/validators.h/.cpp`: five handlers + `buildDefaultChain()`.
  - `tests/test_chain.cpp`: 12 checks.
- **Pattern roles:**

  | Role | Class | File |
  |---|---|---|
  | Handler (abstract) | `Validator` | `core/patterns/chain/validator.h` |
  | Concrete Handlers | `DonorVerifiedCheck`, `QuantityCheck`, `ExpiryTimeCheck`, `ShelfLifeCheck`, `AllergenCheck` | `core/patterns/chain/validators.h/.cpp` |
  | Client | `SurplusService` (step 9) calls `chain->check(post, now)` | `core/patterns/facade/surplus_service.cpp` |
- **Design problem it solves:** the baseline had one ~40-line `validate()` with nested if/else. Adding a rule meant editing it and risking the other rules. Now each rule is a small class, and the chain is assembled in one function.
- **How it works:** `check()` runs this handler's own rule; on failure it stops and returns the reason, otherwise it passes the post to `next_`:
  ```cpp
  ValidationResult mine = checkOwnRule(post, now);
  if (!mine.ok) { return mine; }                 // first failure wins
  if (next_) { return next_->check(post, now); }
  return ValidationResult{true, ""};
  ```
  `ShelfLifeCheck` and `AllergenCheck` ask the post (`maxShelfMinutes()`, `needsAllergenList()`), so no handler branches on the food type.
- **Low coupling / high cohesion:** each handler knows one rule and nothing about the other handlers; it only knows "there may be a next one". `addToEnd` walks the chain with a non-owning raw pointer (ownership stays with `shared_ptr`).
- **Open-closed proof:** CR3 "new safety rule": the test defines `PhotoCheck` and calls `extended->addToEnd(std::make_shared<PhotoCheck>())`; no existing validator changed. In production code the same is one new class + one `addToEnd` line in `buildDefaultChain()`.
- **Test result:** `test_chain`: 12 PASS, 0 FAIL (valid post, one failure per handler incl. both quantity limits and both expiry cases, produce without allergens, first-failure-wins, PhotoCheck). `ctest`: 4/4 passed. 0 warnings.
- **Likely discussion question:** *What if two handlers could reject the same post?* The first one in the chain wins, because `check()` returns as soon as a rule fails (tested: unverified donor + quantity 0 gives "Donor is not verified").

### Step 7: Observer
- **What was built:**
  - `core/patterns/observer/observer.h`: abstract `Observer` with `wants(event, post)` and `update(event, post)`.
  - `core/patterns/observer/post_board.h/.cpp`: `PostBoard` with `subscribe`, `unsubscribe`, `publishEvent`.
  - `core/models/users.h/.cpp`: `User` now inherits `Observer`; `Donor` and `Receiver` implement `wants`/`update` (messages go to the inbox).
  - `tests/test_observer.cpp`: 12 checks.
- **Pattern roles:**

  | Role | Class | File |
  |---|---|---|
  | Subject | `PostBoard` | `core/patterns/observer/post_board.h` |
  | Observer (abstract) | `Observer` | `core/patterns/observer/observer.h` |
  | Concrete Observers | `Receiver`, `Donor` (via abstract `User`) | `core/models/users.h/.cpp` |
- **Design problem it solves:** the baseline printed `"SMS sent to ..."` inside `claim`, `resolve` and `cancel`. Every new listener (a donor alert, a log, WhatsApp) meant editing those methods. Now the actions just raise an event; whoever is interested decides for itself.
- **How it works:** the board loops over its observers and asks each one whether it wants the event; the filter lives in the observer:
  ```cpp
  for (const std::shared_ptr<Observer>& observer : observers_) {
      if (observer->wants(event, post)) { observer->update(event, post); }
  }
  ```
  Receiver filters: `PostLive`/`ClaimCancelled` need matching area AND type; `PostUrgent` needs only the type; `PostReserved` only for the winner. Donor filter: only its own posts, and only Reserved / PickedUp / Expired.
- **Low coupling / high cohesion:** `PostBoard` includes only `observer.h`; it has never heard of `Receiver` or `Donor`. `observer.h` forward-declares `FoodPost`, so models -> observer is an abstract-only dependency (allowed by section 8).
- **Open-closed proof:** the test's `CountingObserver` subscribes and receives events with zero changes to `PostBoard`. A real new listener (e.g. an audit log) is one new class + one `subscribe(...)` line where the Facade wires things up.
- **Test result:** `test_observer`: 12 PASS, 0 FAIL. `ctest`: 5/5 passed. 0 warnings.
- **Likely discussion question:** *Who is the Subject and who are the Observers? How would you add a listener?* `PostBoard` is the Subject; `Receiver` and `Donor` are Observers. To add a listener, write a class that implements `wants` and `update` and subscribe it; the board does not change.

### Step 8: Strategy
- **What was built:**
  - `core/patterns/strategy/strategies.h/.cpp`: `FirstComeFirstServed`, `CharityFirst`, `ClosestFirst`.
  - `core/patterns/strategy/pickup_strategy.h`: unchanged (the abstract `PickupStrategy` already existed since step 5).
  - `tests/test_strategy.cpp`: 11 checks.
  - `CMakeLists.txt`: `strategy` added to `TEST_NAMES`.
- **Pattern roles:**

  | Role | Class | File |
  |---|---|---|
  | Strategy (abstract) | `PickupStrategy` | `core/patterns/strategy/pickup_strategy.h` |
  | Concrete Strategies | `FirstComeFirstServed`, `CharityFirst`, `ClosestFirst` | `core/patterns/strategy/strategies.h/.cpp` |
  | Context | `FoodPost::resolveClaims` (via `LiveState::resolveClaims`) | `core/models/food_post.h`, `core/patterns/state/states.cpp` |
  | Client that picks the strategy | `SurplusService::setStrategy` (step 9) | `core/patterns/facade/surplus_service.cpp` |
- **Design problem it solves:** the baseline's `resolve` always took `requests[0]`, so "first come" was hard-coded. A charity-first or closest-first rule meant rewriting `resolve` and adding if/else for which rule is active. Now each rule is its own class, and the resolving code just calls `choose()`.
- **How it works:** every strategy answers one question: "given these requests and this post, which index wins?" (or -1 if there are none). `LiveState::resolveClaims` calls `strategy.choose(...)` on the abstract type and never knows which rule it got. `ClosestFirst` compares squared distances, so no square root is needed:
  ```cpp
  int distance = squaredDistance(requests[i], post);
  bool closer = (best == -1 || distance < bestDistance);
  bool tieButEarlier = (best != -1 && distance == bestDistance &&
                        isEarlier(requests[i], requests[best]));
  if (closer || tieButEarlier) { best = i; bestDistance = distance; }
  ```
  `CharityFirst` looks only at charities first; if none asked, it reuses `FirstComeFirstServed` instead of copying its loop.
- **Low coupling / high cohesion:** `pickup_strategy.h` only forward-declares `FoodPost`; `states.cpp` includes only that abstract header, never `strategies.h`. So the State code cannot even see the concrete rules; only the Facade (step 9) will create them.
- **Assumptions:** ties use the rules in spec 10.4: equal `requestedAt` keeps the earlier list position; equal distance goes to the smaller `requestedAt`. Choosing a strategy by name (`FIRST_COME` etc.) happens in the Facade's `setStrategy` in step 9, not here.
- **Open-closed proof:** a "LargestGroupFirst" rule = one new class implementing `choose` and `name` (new code) + one `if (name == "LARGEST_GROUP")` line in `SurplusService::setStrategy`. `FoodPost`, the states and the other strategies do not change.
- **Test result:** `test_strategy`: 11 PASS, 0 FAIL (same 4 requests give Omar / Hope / Sara for the three strategies, -1 on empty x3, charity fallback, both tie rules, names, and a real `FoodPost` resolved through a `shared_ptr<PickupStrategy>` gives Hope). `ctest`: 6/6 passed. 0 warnings.
- **Likely discussion question:** *Strategy: how is it different from State?* A Strategy is chosen from outside (the admin picks the pickup rule) to swap one algorithm, and it never changes by itself. A State changes by itself as the post moves through its life (Live to Reserved to PickedUp).
