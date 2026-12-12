# Savr build walkthrough

One section per build step (spec section 14). Written for the team to reuse in the report.
Build environment used: Windows 11, MSVC 19.40 (Visual Studio 2022), CMake bundled with Visual Studio,
Debug configuration, warning level `/W4` (MSVC's equivalent of `-Wall -Wextra`).

### Step 1: Skeleton, CMake, common utilities
- **What was built:**
  - `CMakeLists.txt`: C++17, warnings on (`-Wall -Wextra` or `/W4` on MSVC), one static library `savr_core`, a test loop.
  - `core/common/errors.hpp`: `ValidationError`, `InvalidActionError`, `NotFoundError` (all derive from `std::runtime_error`).
  - `core/common/clock.hpp/.cpp`: simulated clock in whole minutes (`now()`, `advance()`).
  - `core/common/event_type.hpp/.cpp`: `enum class EventType` and `eventName()`.
  - `tests/test_helper.hpp`: `check(condition, message)` prints PASS/FAIL and counts failures.
  - `.gitignore`, `README.md` stub, empty folder skeleton.
- **Pattern roles:** none yet (infrastructure step).

  | Role | Class | File |
  |---|---|---|
  | (shared utility) | `Clock` | `core/common/clock.hpp` |
  | (shared utility) | `ValidationError`, `InvalidActionError`, `NotFoundError` | `core/common/errors.hpp` |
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
  - `core/models/users.hpp/.cpp`: `User` (id, name, area, x, y, inbox), `Donor` (business name, verified), `Receiver` (type, wanted areas/types).
  - `core/models/food_post.hpp/.cpp`: abstract `FoodPost` plus the four food types `CookedMeal`, `BakeryItem`, `PackagedFood`, `Produce`.
  - `core/models/post_data.hpp`: plain input struct for the Factory. `core/models/claim_request.hpp`: one claim request.
  - `core/repository/post_repository.hpp/.cpp`: stores and finds posts.
  - `tests/test_models.cpp`: 10 checks.
- **Pattern roles:** the Factory's products are created here (the Factory itself comes in step 4).

  | Role | Class | File |
  |---|---|---|
  | Product (abstract) | `FoodPost` | `core/models/food_post.hpp` |
  | Concrete Products | `CookedMeal`, `BakeryItem`, `PackagedFood`, `Produce` | `core/models/food_post.hpp/.cpp` |
  | Repository (no pattern) | `PostRepository` | `core/repository/post_repository.hpp` |
- **Design problem it solves:** in the baseline, shelf life, default unit, display text and the allergen rule were each an if/else on a `postType` string. Here each food type is a class that answers those questions itself (`maxShelfMinutes()`, `defaultUnit()`, `describe()`, `needsAllergenList()`).
- **How it works:** `FoodPost` holds the shared data; the subclasses only answer type-specific questions. Example:
  ```cpp
  int Produce::maxShelfMinutes() const { return 2880; }
  bool Produce::needsAllergenList() const { return false; }   // the only type without an allergen list
  ```
- **Low coupling / high cohesion:** `PostRepository` has exactly one job (store/find). `food_post.hpp` only *forward-declares* `Donor` and `Receiver`; `food_post.cpp` includes the real `users.hpp`.
- **Assumptions:** the inbox lives in `User` (both donors and receivers get messages). An empty wanted-areas/types list means "anything". `User` inherits `Observer` only from step 7, when the Observer interface exists.
- **Open-closed proof:** see step 4 (adding a type = one new class + one line in the factory).
- **Test result:** `test_models`: 10 PASS, 0 FAIL. `ctest`: 1/1 passed. 0 warnings.
- **Incident:** the first build of this step crashed the MSVC linker (`LNK1000`). The real cause was that drive C: was full (about 2 MB free). The project was cloned to `D:\savr` with full history and all work continues there; compiler temp files also go to D:. No code change was needed.
- **Likely discussion question:** *Factory: where is the only if/else on type?* After step 4 it is only inside `PostFactory::createPost`; every other "it depends on the type" question is answered by the post subclass through a virtual method.

### Step 4: Factory
- **What was built:**
  - `core/patterns/factory/post_factory.hpp/.cpp`: `PostFactory::createPost(id, donor, data, now)`.
  - `tests/test_factory.cpp`: 15 checks (4 types x 3 checks, produce allergen rule, describe, unknown type).
- **Pattern roles:**

  | Role | Class | File |
  |---|---|---|
  | Creator | `PostFactory` | `core/patterns/factory/post_factory.hpp` |
  | Product (abstract) | `FoodPost` | `core/models/food_post.hpp` |
  | Concrete Products | `CookedMeal`, `BakeryItem`, `PackagedFood`, `Produce` | `core/models/food_post.hpp/.cpp` |
- **Design problem it solves:** the baseline checked the `postType` string in six places. Adding "produce" meant finding and editing all six. Now the string is looked at exactly once, when the object is created.
- **How it works:** the caller passes a `PostData` with `postType = "bakery"`; the factory turns the string into the right class, and from then on nobody needs the string again:
  ```cpp
  if (data.postType == "bakery") {
      return std::make_shared<BakeryItem>(id, donor, data, now);
  }
  ...
  throw ValidationError("Unknown post type: " + data.postType);
  ```
- **Low coupling / high cohesion:** `post_factory.hpp` only forward-declares `FoodPost`, `Donor` and `PostData`; callers get back a `shared_ptr<FoodPost>` (the abstract type), never a concrete class.
- **Open-closed proof:** to add a "frozen" type: one new subclass `FrozenFood` (new code) + one `if (data.postType == "frozen")` branch in `createPost`. No other file changes: the validators, the facade and the GUI keep working because they only call virtual methods.
- **Test result:** `test_factory`: 15 PASS, 0 FAIL. `ctest`: 2/2 passed. 0 warnings.
- **Likely discussion question:** *Where is the only if/else on type?* In `PostFactory::createPost`. Everything else (shelf life, unit, allergen rule, text) is a virtual method answered by the product subclass.

### Step 5: State
- **What was built:**
  - `core/patterns/state/post_state.hpp`: abstract `PostState` (default: every action is refused).
  - `core/patterns/state/states.hpp/.cpp`: `DraftState`, `LiveState`, `ReservedState`, `PickedUpState`, `ExpiredState`.
  - `core/models/food_post.hpp/.cpp`: `FoodPost` now holds `state_` and forwards `publish`, `requestClaim`, `resolveClaims`, `cancelClaim`, `confirmPickup`, `expire`.
  - `core/patterns/strategy/pickup_strategy.hpp`: the abstract `PickupStrategy`, needed now because `resolveClaims` takes one (concrete strategies come in step 8).
  - `tests/test_state.cpp`: 19 checks.
- **Pattern roles:**

  | Role | Class | File |
  |---|---|---|
  | Context | `FoodPost` | `core/models/food_post.hpp` |
  | State (abstract) | `PostState` | `core/patterns/state/post_state.hpp` |
  | Concrete States | `DraftState`, `LiveState`, `ReservedState`, `PickedUpState`, `ExpiredState` | `core/patterns/state/states.hpp/.cpp` |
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
- **Low coupling / high cohesion:** `post_state.hpp` only forward-declares `FoodPost` and `PickupStrategy`; `states.cpp` includes the real headers. States never print and never raise events; that is the Facade's job (step 9). The Facade will ask `isOpen()` / `acceptsClaims()` instead of comparing state names.
- **Assumptions:** resolving with no requests and a second request by the same receiver both throw `InvalidActionError`.
- **Open-closed proof:** CR5 "On Hold": add `OnHoldState` (new class) and one override in the state that leads to it (e.g. a `hold()` action in `LiveState`). No if/else elsewhere changes, because other states already refuse unknown actions by default.
- **Test result:** `test_state`: 19 PASS, 0 FAIL (all 8 table rows + 9 illegal-action/edge checks + history). `ctest`: 3/3 passed. 0 warnings.
- **Likely discussion question:** *What happens if you cancel an expired post?* `ExpiredState` does not override `cancelClaim`, so the base class throws `InvalidActionError("Cannot cancel claim: post is Expired")`; the protocol turns it into `ERROR|Cannot cancel claim: post is Expired`.

### Step 6: Chain of Responsibility
- **What was built:**
  - `core/patterns/chain/validator.hpp`: `ValidationResult {ok, reason}` and the abstract `Validator` (`setNext`, `addToEnd`, `check`, protected `checkOwnRule`).
  - `core/patterns/chain/validators.hpp/.cpp`: five handlers + `buildDefaultChain()`.
  - `tests/test_chain.cpp`: 12 checks.
- **Pattern roles:**

  | Role | Class | File |
  |---|---|---|
  | Handler (abstract) | `Validator` | `core/patterns/chain/validator.hpp` |
  | Concrete Handlers | `DonorVerifiedCheck`, `QuantityCheck`, `ExpiryTimeCheck`, `ShelfLifeCheck`, `AllergenCheck` | `core/patterns/chain/validators.hpp/.cpp` |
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
  - `core/patterns/observer/observer.hpp`: abstract `Observer` with `wants(event, post)` and `update(event, post)`.
  - `core/patterns/observer/post_board.hpp/.cpp`: `PostBoard` with `subscribe`, `unsubscribe`, `publishEvent`.
  - `core/models/users.hpp/.cpp`: `User` now inherits `Observer`; `Donor` and `Receiver` implement `wants`/`update` (messages go to the inbox).
  - `tests/test_observer.cpp`: 12 checks.
- **Pattern roles:**

  | Role | Class | File |
  |---|---|---|
  | Subject | `PostBoard` | `core/patterns/observer/post_board.hpp` |
  | Observer (abstract) | `Observer` | `core/patterns/observer/observer.hpp` |
  | Concrete Observers | `Receiver`, `Donor` (via abstract `User`) | `core/models/users.hpp/.cpp` |
- **Design problem it solves:** the baseline printed `"SMS sent to ..."` inside `claim`, `resolve` and `cancel`. Every new listener (a donor alert, a log, WhatsApp) meant editing those methods. Now the actions just raise an event; whoever is interested decides for itself.
- **How it works:** the board loops over its observers and asks each one whether it wants the event; the filter lives in the observer:
  ```cpp
  for (const std::shared_ptr<Observer>& observer : observers_) {
      if (observer->wants(event, post)) { observer->update(event, post); }
  }
  ```
  Receiver filters: `PostLive`/`ClaimCancelled` need matching area AND type; `PostUrgent` needs only the type; `PostReserved` only for the winner. Donor filter: only its own posts, and only Reserved / PickedUp / Expired.
- **Low coupling / high cohesion:** `PostBoard` includes only `observer.hpp`; it has never heard of `Receiver` or `Donor`. `observer.hpp` forward-declares `FoodPost`, so models -> observer is an abstract-only dependency (allowed by section 8).
- **Open-closed proof:** the test's `CountingObserver` subscribes and receives events with zero changes to `PostBoard`. A real new listener (e.g. an audit log) is one new class + one `subscribe(...)` line where the Facade wires things up.
- **Test result:** `test_observer`: 12 PASS, 0 FAIL. `ctest`: 5/5 passed. 0 warnings.
- **Likely discussion question:** *Who is the Subject and who are the Observers? How would you add a listener?* `PostBoard` is the Subject; `Receiver` and `Donor` are Observers. To add a listener, write a class that implements `wants` and `update` and subscribe it; the board does not change.

### Step 8: Strategy
- **What was built:**
  - `core/patterns/strategy/strategies.hpp/.cpp`: `FirstComeFirstServed`, `CharityFirst`, `ClosestFirst`.
  - `core/patterns/strategy/pickup_strategy.hpp`: unchanged (the abstract `PickupStrategy` already existed since step 5).
  - `tests/test_strategy.cpp`: 11 checks.
  - `CMakeLists.txt`: `strategy` added to `TEST_NAMES`.
- **Pattern roles:**

  | Role | Class | File |
  |---|---|---|
  | Strategy (abstract) | `PickupStrategy` | `core/patterns/strategy/pickup_strategy.hpp` |
  | Concrete Strategies | `FirstComeFirstServed`, `CharityFirst`, `ClosestFirst` | `core/patterns/strategy/strategies.hpp/.cpp` |
  | Context | `FoodPost::resolveClaims` (via `LiveState::resolveClaims`) | `core/models/food_post.hpp`, `core/patterns/state/states.cpp` |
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
- **Low coupling / high cohesion:** `pickup_strategy.hpp` only forward-declares `FoodPost`; `states.cpp` includes only that abstract header, never `strategies.hpp`. So the State code cannot even see the concrete rules; only the Facade (step 9) will create them.
- **Assumptions:** ties use the rules in spec 10.4: equal `requestedAt` keeps the earlier list position; equal distance goes to the smaller `requestedAt`. Choosing a strategy by name (`FIRST_COME` etc.) happens in the Facade's `setStrategy` in step 9, not here.
- **Open-closed proof:** a "LargestGroupFirst" rule = one new class implementing `choose` and `name` (new code) + one `if (name == "LARGEST_GROUP")` line in `SurplusService::setStrategy`. `FoodPost`, the states and the other strategies do not change.
- **Test result:** `test_strategy`: 11 PASS, 0 FAIL (same 4 requests give Omar / Hope / Sara for the three strategies, -1 on empty x3, charity fallback, both tie rules, names, and a real `FoodPost` resolved through a `shared_ptr<PickupStrategy>` gives Hope). `ctest`: 6/6 passed. 0 warnings.
- **Likely discussion question:** *Strategy: how is it different from State?* A Strategy is chosen from outside (the admin picks the pickup rule) to swap one algorithm, and it never changes by itself. A State changes by itself as the post moves through its life (Live to Reserved to PickedUp).

### Step 9: Facade and console demo
- **What was built:**
  - `core/patterns/facade/surplus_service.hpp`: `SurplusService` plus the plain data types it hands out (`PostResult`, `PostFilter`, `PostSummary`, `UserSummary`, `SummaryStat`).
  - `core/patterns/facade/surplus_service.cpp`: registration, `postFood`, claim actions, `advanceTime`, `setStrategy`.
  - `core/patterns/facade/surplus_service_queries.cpp`: lookups and read-only getters (split off so each file stays near 150 lines).
  - `core/apps/demo_main.cpp`: the scripted demo (spec section 16, steps 1-8 and 10).
  - `tests/test_facade.cpp`: 21 checks.
  - `CMakeLists.txt`: new `demo` target; `facade` added to `TEST_NAMES`.
- **Pattern roles:**

  | Role | Class | File |
  |---|---|---|
  | Facade | `SurplusService` | `core/patterns/facade/surplus_service.hpp` |
  | Subsystems | `PostFactory`, validator chain (`buildDefaultChain`), `PostRepository`, `PostBoard`, current `PickupStrategy`, `Clock` | their own folders |
  | Clients | `demo_main.cpp` (now), `CommandRouter` (step 10) | `core/apps/`, `core/protocol/` |
- **Design problem it solves:** in the baseline, `main` called create, validate, publish, store and notify by hand, and repeated those steps for every post. Every caller had to know every subsystem. Now a caller makes one call, `postFood(donorId, data)`, and the Facade runs the five steps in the right order.
- **How it works:** the Facade owns one of each subsystem. Each public method finds the objects by id, asks the post's State to do the action (which throws `InvalidActionError` if the action is illegal) and, only if that worked, raises the event on the board:
  ```cpp
  std::shared_ptr<FoodPost> post = factory_->createPost(nextPostId_, donor, located, clock_.now());  // 1. create
  ValidationResult safety = safetyChain_->check(*post, clock_.now());                                // 2. validate
  if (!safety.ok) {
      return PostResult{false, 0, safety.reason};   // a rejection is a normal result, not an exception
  }
  post->publish();                                   // 3. publish
  repository_->add(post);                            // 4. store
  board_->publishEvent(EventType::PostLive, *post);  // 5. alert
  ```
  `advanceTime` moves the clock, then expires every open post whose `expiresAt` has passed and raises `PostExpired`.
- **Low coupling / high cohesion:** `surplus_service.hpp` only *forward-declares* `PostFactory`, `Validator`, `PostRepository`, `PostBoard` and `PickupStrategy`. The getters return plain copies (`PostSummary`, `UserSummary`), never `FoodPost` objects. So the demo and the test include only the Facade header and cannot call `post->publish()` directly. Checked with `grep`: `core/apps/` and `tests/test_facade.cpp` include no factory, chain, state, observer or strategy header.
- **Assumptions:**
  - Registering a user also subscribes it to the board (demo step 1 "subscribe the receivers").
  - A post takes its area and x/y from its donor.
  - A rejected post is not stored and does not use up an id.
  - A post expires when `now >= expiresAt`.
  - `getInbox` accepts any user id, because donors have inboxes too.
  - `getSummary` currently counts posts per state and `mealsSaved` (the quantity of picked-up posts). Per-donor numbers (F17) and urgency (F13: `PostUrgent`, closest-first when urgent) come in step 15.
  - Demo step 9 (Tier 2: delivery and undo) is skipped until step 16.
- **Open-closed proof:** a new pickup rule needs one new strategy class plus one `else if (name == "...")` line in `SurplusService::setStrategy`, the strategy list. A new safety rule needs one validator class plus one `addToEnd` line in `buildDefaultChain()`. In both cases the Facade's actions, the demo and the tests do not change.
- **Test result:** `test_facade` passed 21 checks with 0 failures. It covers rejections, alerts, both strategies, cancel, illegal actions, unknown ids, expiry with a late claim, pickup history, the summary and the clock. `ctest` passed 7 of 7 tests, with 0 warnings. `build/Debug/demo.exe` printed the full flow:
  - The unsafe post was rejected with "Expiry time is already past".
  - Only Hope Kitchen and Sara were alerted.
  - FIRST_COME gave post #1 to Omar, and CLOSEST_FIRST gave post #2 to Sara.
  - After Sara cancelled, post #2 was Live again with a `[ClaimCancelled]` alert.
  - Post #2 expired at minute 154, and the late claim was refused.
  - Post #1 was picked up and its history printed.
  - The summary showed `mealsSaved: 20`.
- **Likely discussion question:** *What does the protocol layer know about?* Only the Facade (`SurplusService`) and plain data types such as `PostData` and `PostSummary`. It never sees the factory, the chain, the states or the board, so any of them can change without touching the protocol or the GUI.

### Step 10: Protocol router and server
- **What was built:**
  - `core/protocol/command_router.hpp/.cpp`: `CommandRouter::handleLine`, which splits a line and sends it to one of three small dispatchers (setup, claim, query commands).
  - `core/protocol/command_router_handlers.cpp`: the commands that parse or format many fields (`REGISTER_*`, `POST_FOOD`, `LIST_POSTS`, `LIST_USERS`).
  - `core/protocol/protocol_text.hpp/.cpp`: plain helpers `splitFields` (keeps empty fields), `parseList`, `parseNumber`, `parseFlag`, `expectArgs`, `flagText`.
  - `core/apps/server_main.cpp`: the read, answer, print, flush loop.
  - `tests/test_protocol.cpp`: 26 checks.
  - `CMakeLists.txt`: new `server` target; `protocol` added to `TEST_NAMES`.
- **Pattern roles:**

  | Role | Class | File |
  |---|---|---|
  | Client of the Facade | `CommandRouter` | `core/protocol/command_router.hpp` |
  | Facade | `SurplusService` | `core/patterns/facade/surplus_service.hpp` |
  | (program entry, no pattern) | `server_main.cpp` | `core/apps/server_main.cpp` |
- **Design problem it solves:** the GUI must not know any C++ class. If it called the core directly, every change in the core would break the GUI, and the GUI could only be written in C++. A text protocol means the GUI only knows command names such as `POST_FOOD|...`.
- **How it works:** `handleLine` removes a trailing `\r`, splits on `|`, and lets each dispatcher check whether the command belongs to it. Every exception from the Facade becomes one `ERROR|message` line, and every answer ends with `END`:
  ```cpp
  try {
      bool known = runSetupCommand(fields, out) || runClaimCommand(fields, out) || runQueryCommand(fields, out);
      if (!known) { out.push_back("ERROR|Unknown command: " + fields[0]); }
  } catch (const std::runtime_error& error) {
      out.clear();
      out.push_back(std::string("ERROR|") + error.what());
  }
  out.push_back("END");
  ```
  `server_main.cpp` prints the lines and calls `std::cout.flush()` after each answer; without it the GUI would wait forever for `END`.
- **Low coupling / high cohesion:** the router includes only the Facade header, `common/errors.hpp` and its own text helpers (checked with grep: no factory, chain, state, observer or strategy header in `core/protocol/` or `core/apps/`). The router does no input or output, so it is tested without a terminal; the server does no parsing.
- **Assumptions:**
  - A text field with a `|` in it cannot be told apart from an extra field, so it is rejected as "Wrong number of arguments for X".
  - Numbers are checked by hand, because `std::stoi` accepts `12abc` and throws a non-project exception.
  - A safety rejection from `POST_FOOD` is sent as `ERROR|<reason>`, as the spec's command table says.
  - `GET_INBOX` works for donor ids too.
  - Files: the spec lists only `command_router.hpp/.cpp`. The handlers and text helpers are in two extra files so each stays near 150 lines.
- **Open-closed proof:** replacing the GUI with another language needs no change in the C++ core, because the protocol stays the same. A new command needs one `else if` in a dispatcher, plus a Facade method if it is a new feature.
- **Test result:** `test_protocol`: 26 PASS, 0 FAIL. It covers the full example session from section 11, receivers with comma lists and empty lists, claims, CHARITY_FIRST, pickup, history, the clock, users and the summary. It also covers the error rules: unknown command, wrong argument count, a pipe in text, a bad number, an unknown id, a safety rejection, a trailing `\r`, and QUIT. `ctest`: 8/8 passed, 0 warnings. Piping the example session into `build/Debug/server.exe` printed exactly the spec's answers, and the server stopped after `QUIT`.
- **Likely discussion question:** *Why does the GUI not call the C++ classes directly?* Low coupling: the GUI only knows the text protocol, so it could be rewritten in C#, Java or a web page without touching the core. The core can also change inside, as long as the commands answer the same way.

### Step 11: Tier 1 checkpoint
- **What was built:**
  - `docs/uml/factory.mmd`, `state.mmd`, `observer.mmd`, `strategy.mmd`, `chain.mmd`, `facade.mmd`: one Mermaid class diagram per Tier 1 pattern, each box labelled with its role.
  - `docs/uml/overall.mmd`: the whole system. The Python GUI is one box, talking to `server_main` over the text protocol.
- **Pattern roles:** all six Tier 1 patterns are now in real code:

  | Pattern | Main roles | Folder |
  |---|---|---|
  | Factory | `PostFactory` -> `FoodPost` + 4 products | `patterns/factory`, `models` |
  | State | `FoodPost` (Context), `PostState` + 5 states | `patterns/state` |
  | Chain of Responsibility | `Validator` + 5 handlers | `patterns/chain` |
  | Observer | `PostBoard` (Subject), `Observer`, `Donor`, `Receiver` | `patterns/observer`, `models` |
  | Strategy | `PickupStrategy` + 3 strategies | `patterns/strategy` |
  | Facade | `SurplusService` | `patterns/facade` |
- **Design problem it solves:** the checkpoint makes sure the graded part (the C++ patterns) works before any time goes into the GUI.
- **How it works:** the diagrams are plain text, so they can be edited and versioned like code. Paste a `.mmd` file into any Mermaid viewer (for example GitHub's Markdown preview inside a ```` ```mermaid ```` block) to draw it.
- **Low coupling / high cohesion:** visible in `overall.mmd`. The GUI box has one arrow (to the server); the router has one arrow (to the Facade); only the Facade points at the subsystems.
- **Open-closed proof:** see steps 4-10; each pattern has its own proof.
- **Test result:** `ctest`: 8/8 passed (models, factory, state, chain, observer, strategy, facade, protocol). 0 warnings. `build/Debug/demo.exe` exits with 0 and prints the full flow. The diagrams were written by hand and have not been rendered by a tool yet. Preview them once before putting them in the report.
- **Likely discussion question:** *Show low coupling and high cohesion in your code.* Coupling: `CommandRouter` includes only `surplus_service.hpp`, and `PostBoard` includes only the abstract `observer.hpp`. Cohesion: `PostRepository` only stores posts, and each validator checks exactly one rule.

### Step 12: GUI part 1 (backend client, main window, Users tab, Board tab)
- **What was built:**
  - `gui/backend_client.py`: `BackendClient` starts the server, `send()` writes one line and reads until `END`, and `close()` sends `QUIT`.
  - `gui/main.py`: `App` with one `ttk.Notebook` (replaced by a sidebar in the GUI redesign at the end of this file), `run_action()` (shows the backend's error, or calls `refresh_all()`), and the default server path written once.
  - `gui/tabs/form_helpers.py`: labelled inputs, the "is empty" and "must be a number" checks, and table helpers.
  - `gui/tabs/users_tab.py`: donor and receiver forms, the user list, and **Load demo data** (the same six users as `demo_main.cpp`).
  - `gui/tabs/board_tab.py`: the post table with filters and state colours, **Resolve claims**, **Cancel claim**, **Confirm pickup**, and a history box.
- **Pattern roles:** none. The GUI is outside the core and appears as one box in `docs/uml/overall.mmd`.
- **Design problem it solves:** users need screens, but the graded rules must stay in C++. The GUI therefore only draws and sends commands.
- **How it works:** every button builds one protocol line and calls `app.run_action(...)`. On `ERROR` the backend's own message is shown with `messagebox.showerror`; on `OK` every tab reloads:
  ```python
  ok, message, data_lines = self.client.send(command_line)
  if not ok:
      messagebox.showerror(APP_NAME, message)
      return False, message
  self.refresh_all()
  ```
  Board rows are tagged with their state name, and each tag has a colour: Live green, Reserved orange, PickedUp blue, Expired gray.
- **Low coupling / high cohesion:** only `backend_client.py` knows the wire format (`OK|`, `ERROR|`, `END`). The tabs never import each other; they only talk to `App`.
- **Assumptions:** the default server path is `build\Debug\server.exe` on Windows and `build/server` elsewhere. An empty filter field means "any". Selecting a row loads its history.
- **Open-closed proof:** a new screen is one new tab file plus one `add_tab(...)` line in `main.py`.
- **Test result:** the window opened, the server started, Load demo data filled the Users table with 6 rows, and posts appeared on the Board. This was checked by a script that drives the real Tk window and the real server (results under step 14).
- **Likely discussion question:** *Why does the GUI not call the C++ classes directly?* Because it only speaks the text protocol, it could be swapped for another language without changing the core. That is low coupling across the whole system.

### Step 13: GUI part 2 (Donor and Receiver tabs)
- **What was built:**
  - `gui/tabs/donor_tab.py`: donor dropdown and the post form (type, title, quantity, unit, minutes until expiry, allergens, needs fridge), plus **Post food**.
  - `gui/tabs/receiver_tab.py`: receiver dropdown, Live posts table, **Request claim**, and the inbox.
  - `gui/main.py`: the two tabs added with two `add_tab` lines.
- **Pattern roles:** none in the GUI. The rejection message shown here comes from the Chain of Responsibility, and the inbox lines come from the Observer, both in C++.
- **Design problem it solves:** donors and receivers can now use the system without typing protocol lines.
- **How it works:** **Post food** checks only "is empty" and "must be a number", builds `POST_FOOD|donorId|type|title|...`, and sends it. If the chain rejects the post, the reason (for example "Expiry time is already past") is shown in a message box, word for word from C++:
  ```python
  command_line = "|".join(["POST_FOOD", donor_id, self.food_type.get(), title, quantity,
                           self.unit.get().strip(), minutes, allergens, fridge])
  ok, post_id = self.app.run_action(command_line)
  ```
- **Low coupling / high cohesion:** the Donor tab does not know the shelf-life or allergen rules. Changing a rule in C++ changes the message the GUI shows, with no Python change.
- **Assumptions:** dropdown entries look like `3: Sara (INDIVIDUAL)`, and the id is the part before the colon. An empty unit lets the food type choose its default unit.
- **Open-closed proof:** a new food type needs one new word in the `FOOD_TYPES` list of this tab, besides the C++ Factory change.
- **Test result:** manual checks 3, 4 and 5 were driven by the GUI script (see step 14): the rejection reason was shown, the valid post appeared as Live, two receivers requested a claim, and Resolve picked the rule's winner.
- **Likely discussion question:** *Where are the safety rules: in the GUI or in C++?* Only in C++ (the validator chain). The GUI's only checks are "field is empty" and "must be a number", as the spec requires.

### Step 14: GUI part 3 (Time and rules tab)
- **What was built:**
  - `gui/tabs/time_tab.py`: clock display, **+30 min**, **+2 hours**, **+6 hours**, the pickup rule choice with **Use this rule**, and the impact summary table.
  - `gui/main.py`: the tab added with one `add_tab` line.
- **Pattern roles:** none in the GUI. The dropdown chooses the C++ Strategy through `SET_STRATEGY`, and advancing the clock makes the C++ State objects expire posts.
- **Design problem it solves:** the demo needs to show expiry and the pickup rules without waiting real hours.
- **How it works:** each time button has its own small method (no lambdas), and each one calls `advance(minutes)`:
  ```python
  def advance_2_hours(self):
      self.advance(120)

  def advance(self, minutes):
      self.app.run_action("ADVANCE_TIME|" + str(minutes))
  ```
  After the action, `refresh_all()` reloads the Board, so expired posts turn gray.
- **Low coupling / high cohesion:** the tab does not decide which posts expire. It only moves the clock, and the core does the rest.
- **Open-closed proof:** a new pickup rule needs its name added to `PICKUP_RULES` here, plus one strategy class and one `setStrategy` line in C++.
- **Test result:** a script drove the real Tk window and the real `build/Debug/server.exe` through all 8 manual checks in spec section 12, plus a "must be a number" check, with message boxes recorded instead of shown. Result: 14 PASS, 0 FAIL.
  1. The window opened and the server started.
  2. Load demo data showed 6 users.
  3. A post with expiry -10 showed "Expiry time is already past".
  4. The valid post appeared on the Board as Live, with the green tag.
  5. Sara and Hope Kitchen requested a claim, and CHARITY_FIRST resolved it for receiver #3 (Hope Kitchen).
  6. Cancel claim returned the post to Live.
  7. +6 hours made it Expired, with the gray tag.
  8. Closing the window stopped the server process.

  A person should still click through the list once, because the script cannot judge colours and layout by eye.
- **Likely discussion question:** *How is Strategy different from State?* The rule choice on this tab is the Strategy: chosen from outside, it swaps the algorithm. The clock buttons trigger State changes: the post moves to Expired by itself when its time runs out.

### Step 15: Urgency (F13) and impact summary (F17)
- **What was built:**
  - `core/patterns/facade/surplus_service.hpp/.cpp`:
    - `advanceTime` now also marks Live posts with 30 minutes or fewer left as urgent, writes a history line and raises `PostUrgent` once.
    - `resolveClaims` uses a fixed `ClosestFirst` (`urgentStrategy_`) for urgent posts.
  - `core/patterns/facade/surplus_service_queries.cpp`: `getSummary` adds two lines per donor (`mealsSaved: <donor>`, `postsExpired: <donor>`).
  - `tests/test_urgency.cpp`: 14 checks. `tests/test_facade.cpp`: the summary check now looks up `mealsSaved` by position instead of as the last line.
  - `CMakeLists.txt`: `urgency` added to `TEST_NAMES`.
- **Pattern roles:** F13 uses three existing patterns together, and no new classes:

  | Pattern | Role in urgency mode | Where |
  |---|---|---|
  | State | only a post that `acceptsClaims()` (Live) can become urgent | `SurplusService::advanceTime` |
  | Observer | `PostUrgent` goes to every receiver who wants the food type, whatever the area (filter already in `Receiver::wants` since step 7) | `core/models/users.cpp` |
  | Strategy | the urgent post is resolved with `ClosestFirst`, whatever rule is chosen | `SurplusService::resolveClaims` |
- **Design problem it solves:** food that is about to spoil should go to someone who can collect it fast. In the baseline this would mean another `if` inside `resolve` and another hard-coded print.
- **How it works:** swapping the strategy is just choosing a different object; `FoodPost` and the states do not change:
  ```cpp
  std::shared_ptr<PickupStrategy> rule = strategy_;
  if (post->isUrgent()) {
      rule = urgentStrategy_;   // always ClosestFirst
  }
  post->resolveClaims(*rule);
  ```
- **Low coupling / high cohesion:** urgency needed no change in `PostBoard`, `Receiver`, the states or the strategies. Only the Facade, which already coordinates them, changed.
- **Assumptions:**
  - "Last 30 minutes" means 30 or fewer minutes left.
  - Urgency is checked when the clock moves.
  - Reserved posts are not marked urgent, because nobody else can claim them.
  - A post keeps its urgent flag if a claim is cancelled.
  - The summary's "meals saved" is the quantity of picked-up posts.
  - **F18 (save and load) was skipped:** it is optional ("only if time allows"), and Tier 2 and the report material came first.
- **Open-closed proof:** using a different rule for urgent posts means changing one line (the `urgentStrategy_` initialiser). No strategy class changes.
- **Test result:** `test_urgency` passed 14 checks with 0 failures:
  - A post with 31 minutes left is not urgent; one with 30 minutes left is.
  - The urgent alert reaches a receiver in another area, but not the donor. It is sent only once and written in the history.
  - Under FIRST_COME, the urgent post went to Sara (closest), while a normal post went to Omar (first). The history names CLOSEST_FIRST.
  - A Reserved post is not marked urgent.
  - The per-donor numbers are correct, and the overall numbers still add up.

  `ctest`: 9/9 passed, 0 warnings. The demo's summary now ends with the per-donor lines.
- **Likely discussion question:** *How would you add a new listener?* Urgency shows it: `PostUrgent` reaches receivers through the same board, and `PostBoard` did not change. A new kind of listener is one class with `wants` and `update`, plus one `subscribe` call.

### Step 16a: Decorator (Tier 2)
- **What was built:**
  - `core/patterns/decorator/pickup_service.hpp`: `PickupService` (abstract), `BasicPickup`, `PickupOption` (abstract decorator holding `inner_`).
  - `core/patterns/decorator/pickup_options.hpp/.cpp`: `DeliveryOption` (+3), `RefrigeratedOption` (+2), and the bodies of `BasicPickup`/`PickupOption`.
  - `core/models/food_post.hpp`: holds `pickupService_` with a getter and a setter, forward-declared only.
  - `core/patterns/facade/surplus_service.hpp/.cpp`: every new post gets a `BasicPickup`. `addOption(postId, name)` wraps it and writes the result in the history.
  - `core/protocol/command_router.hpp/.cpp`: new `runTier2Command` group with `ADD_OPTION|postId|DELIVERY or REFRIGERATED`.
  - `gui/tabs/board_tab.py`: **Delivery** and **Refrigerated** checkboxes and an **Add options** button.
  - `tests/test_decorator.cpp`: 9 checks.
- **Pattern roles:**

  | Role | Class | File |
  |---|---|---|
  | Component (abstract) | `PickupService` | `core/patterns/decorator/pickup_service.hpp` |
  | Concrete Component | `BasicPickup` | `core/patterns/decorator/pickup_service.hpp` |
  | Decorator (abstract) | `PickupOption` (holds `inner_`) | `core/patterns/decorator/pickup_service.hpp` |
  | Concrete Decorators | `DeliveryOption`, `RefrigeratedOption` | `core/patterns/decorator/pickup_options.hpp` |
  | Client | `SurplusService::addOption` | `core/patterns/facade/surplus_service.cpp` |
- **Design problem it solves:** delivery and cold handling can be combined in any way. With subclasses you would need `DeliveryPickup`, `ColdPickup`, `DeliveryColdPickup`, and so on, doubling with every new option. With decorators, each option is one class and they stack.
- **How it works:** a decorator *is* a `PickupService` and *has* a `PickupService`. It asks the wrapped one first, then adds its own part:
  ```cpp
  std::string DeliveryOption::describe() const {
      return inner_->describe() + " + Driver delivers";
  }
  int DeliveryOption::effortPoints() const {
      return inner_->effortPoints() + 3;
  }
  ```
- **Low coupling / high cohesion:** `food_post.hpp` only forward-declares `PickupService`, so the models do not include the decorator folder. Only the Facade knows the concrete options.
- **Assumptions:**
  - Options can be added only while the post is open (Live or Reserved); otherwise `Cannot add option: post is <state>`.
  - The protocol's `POST` line has a fixed format, so the decorated description is shown in the post's history (Board tab) instead of a new column.
  - The same option may be added twice; the spec does not forbid stacking.
- **Open-closed proof:** an "Urgent tag" option needs one new `PickupOption` subclass plus one `else if` in `SurplusService::addOption`. `FoodPost`, `BasicPickup` and the other options do not change.
- **Test result:** `test_decorator` passed 9 checks with 0 failures:
  - The basic pickup gives 1 point.
  - Delivery and Refrigerated together give "Receiver collects from donor + Driver delivers + Keep cold" and 6 points.
  - The other wrapping order also gives 6 points.
  - Through the protocol: `ADD_OPTION` writes "(4 effort points)" in the history, then "(6 effort points)"; an unknown option and an Expired post are refused.

  `ctest`: 10/10 passed, 0 warnings. A GUI smoke run that ticked both boxes and pressed Add options showed the 6-point line in the history box.
- **Likely discussion question:** *Why not just subclasses for each combination?* Two options already need four classes, and three options need eight. With decorators, each option is one class and any combination is built at run time by wrapping.

### Step 16b: Command (Tier 2)
- **What was built:**
  - `core/patterns/command/command.hpp`: `Command` (abstract) with `execute()` and `undo()`.
  - `core/patterns/command/claim_commands.hpp/.cpp`: `ResolveClaimsCommand`, `CancelClaimCommand`.
  - `core/patterns/command/command_history.hpp/.cpp`: `CommandHistory` (`run`, `undoLast`; a `std::vector` used as a stack).
  - `core/patterns/state/post_state.hpp`, `states.hpp/.cpp`: two new state actions. `undoResolve` is allowed only in `ReservedState`, and `undoCancel` only in `LiveState`; every other state refuses them by default.
  - `core/models/food_post.hpp/.cpp`: forwards `undoResolve()` and `undoCancel(...)` to the state, copying the pointer first like every other action.
  - `core/patterns/facade/surplus_service.hpp/.cpp`: `resolveClaims` and `cancelClaim` now run through commands; new `undo()`.
  - `core/protocol/command_router.cpp`: `UNDO`.
  - `gui/tabs/board_tab.py`: **Undo** button.
  - `tests/test_command.cpp`: 10 checks.
- **Pattern roles:**

  | Role | Class | File |
  |---|---|---|
  | Command (abstract) | `Command` | `core/patterns/command/command.hpp` |
  | Concrete Commands | `ResolveClaimsCommand`, `CancelClaimCommand` | `core/patterns/command/claim_commands.hpp` |
  | Invoker | `CommandHistory` | `core/patterns/command/command_history.hpp` |
  | Receiver | `FoodPost` (its State checks each step) and `PostBoard` (alerts) | `core/models/food_post.hpp`, `core/patterns/observer/post_board.hpp` |
  | Client | `SurplusService` (creates the commands) | `core/patterns/facade/surplus_service.cpp` |
- **Design problem it solves:** resolve and cancel were plain method calls, so nothing remembered what happened and nothing could be reversed. A command object stores what it needs to undo itself; for a cancel, that is the previous winner and the requests.
- **How it works:** the Facade builds a command and gives it to the history. `execute` does the work and raises the alert, and `undo` reverses it silently:
  ```cpp
  void CancelClaimCommand::execute() {
      previousWinner_ = post_->claimedBy();     // remember before the state clears it
      previousRequests_ = post_->requests();
      post_->cancelClaim();
      board_->publishEvent(EventType::ClaimCancelled, *post_);
  }
  void CancelClaimCommand::undo() {
      post_->undoCancel(previousWinner_, previousRequests_);   // refused unless still Live
  }
  ```
  The "only while still Live" rule is enforced by the State pattern itself: only `LiveState` overrides `undoCancel`, and every other state throws `Cannot undo cancel: post is <state>`.
- **Low coupling / high cohesion:** the commands know only `FoodPost`, `PostBoard` and the abstract `PickupStrategy`. They never touch the concrete states or the protocol. `CommandHistory` knows only the abstract `Command`.
- **Assumptions:**
  - The spec names the Facade's internal methods as the Receiver. Here the commands call the post and the board directly, which are the objects those internal methods used. This avoids giving commands access to the Facade's private parts.
  - `UNDO` undoes the newest command for any post.
  - A refused undo removes that command from the stack. It refers to a post that is PickedUp or Expired, which can never become undoable again, and keeping it would block every older undo.
  - Undoing a cancel restores the requests saved at cancel time.
  - `REQUEST_CLAIM` is not a command; spec 10.8 lists only resolve and cancel.
- **Open-closed proof:** an undoable "confirm pickup" needs one new `Command` subclass plus one line in `SurplusService::confirmPickup` to run it through `history_`. `CommandHistory` does not change.
- **Test result:** `test_command` passed 10 checks with 0 failures:
  - Undo with an empty history is refused.
  - Resolve and its undo work; the undo sends no alert, and the post can be resolved again.
  - Cancel and its undo give the post back to the same winner, and the undo is written in the history.
  - Undo after pickup is refused with "Cannot undo resolve: post is PickedUp".
  - `UNDO` over the protocol with an empty stack is refused.

  The first run had 1 FAIL: my test expected an older resolve on the stack, but it had already been undone and removed earlier in the test. I fixed the test's expectation; the code was right. `ctest`: 11/11 passed, 0 warnings. A GUI smoke run did resolve, then cancel, then Undo, and the Board showed Reserved again.
- **Likely discussion question:** *What happens if you press Undo after the post was picked up?* The newest command is the resolve, and its `undo()` calls `post.undoResolve()`. `PickedUpState` does not override that action, so the base `PostState` throws `InvalidActionError("Cannot undo resolve: post is PickedUp")`, which the GUI shows in a message box (tested in `test_command`).

### Step 16c: Adapter (Tier 2), demo step 9 and Tier 2 UML
- **What was built:**
  - `core/patterns/adapter/fake_services.hpp/.cpp`: `FakeSmsApi::sendSms`, `FakeWhatsAppApi::postMessage`, `FakeEmailApi::deliver`. They only store messages in a vector, with no printing or network.
  - `core/patterns/adapter/notification_channel.hpp`: `NotificationChannel` (abstract) with `send(contact, message)`.
  - `core/patterns/adapter/channels.hpp/.cpp`: `SmsChannel`, `WhatsAppChannel`, `EmailChannel`.
  - `core/models/users.hpp/.cpp`: `Receiver` holds an optional `channel_`. `update` writes to the inbox, then calls `channel_->send(...)`.
  - `core/patterns/facade/surplus_service.*`: owns the three fake services, adds `setChannel(receiverId, name)`, and the summary counts `sentBySms`, `sentByWhatsApp` and `sentByEmail`.
  - `core/protocol/command_router.cpp`: `SET_CHANNEL|receiverId|SMS or WHATSAPP or EMAIL`.
  - `gui/tabs/receiver_tab.py`: an **Alert channel** dropdown and a **Set channel** button.
  - `core/apps/demo_main.cpp`: demo step 9. The bakery posts, the food bank wins, delivery is added, the food bank cancels, and Undo gives the post back.
  - `docs/uml/decorator.mmd`, `command.mmd`, `adapter.mmd`.
  - `tests/test_adapter.cpp`: 9 checks.
- **Pattern roles:**

  | Role | Class | File |
  |---|---|---|
  | Target (abstract) | `NotificationChannel` | `core/patterns/adapter/notification_channel.hpp` |
  | Adapters | `SmsChannel`, `WhatsAppChannel`, `EmailChannel` | `core/patterns/adapter/channels.hpp` |
  | Adaptees | `FakeSmsApi`, `FakeWhatsAppApi`, `FakeEmailApi` | `core/patterns/adapter/fake_services.hpp` |
  | Client | `Receiver::update` | `core/models/users.cpp` |
- **Design problem it solves:** the baseline wrote `std::cout << "SMS sent to ..."` inside `claim`, so adding WhatsApp meant editing every action (CR2). Now `Receiver` calls one method, `send(contact, message)`, and the adapter translates it for whichever service is behind it, each with its own method name and arguments.
- **How it works:**
  ```cpp
  void EmailChannel::send(const std::string& contact, const std::string& message) {
      // E-mail needs a subject, which the other services do not; the adapter supplies it.
      api_->deliver(contact, "Savr alert", message);
  }
  ```
- **Low coupling / high cohesion:** `users.hpp` only forward-declares `NotificationChannel`, and `users.cpp` includes only the abstract `notification_channel.hpp`, never a concrete adapter or service. This is the same "abstract classes only" rule that section 8 gives for models -> observer. `PostBoard` did not change at all.
- **Assumptions:**
  - The contact passed to `send` is the receiver's name, because the project stores no phone numbers or e-mail addresses (no personal data).
  - Without a channel, alerts go to the inbox only.
  - The channel is shown to the user through the summary counters, because the protocol's line formats are fixed.
- **Open-closed proof:** CR2 "add a WhatsApp alert" was exactly this: one adapter class plus one `else if` in `SurplusService::setChannel`. `Receiver` and `PostBoard` did not change. The test proves it: switching Sara from SMS to WhatsApp needed only `setChannel`.
- **Test result:** `test_adapter` passed 9 checks with 0 failures:
  - The e-mail adapter adds the subject.
  - With no channel, alerts go to the inbox only.
  - The SMS adapter forwards the alert to the receiver, and the inbox still gets it.
  - After switching to WhatsApp, alerts go to WhatsApp only.
  - Through the protocol: `SET_CHANNEL` works, the summary counts the e-mail, and an unknown channel or a donor id is refused.

  `ctest`: 12/12 passed, 0 warnings. The GUI checklist script still passes 14/14. A GUI smoke run that set Sara to WHATSAPP and posted matching food showed `sentByWhatsApp = 1`. `demo.exe` step 9 printed the history, ending in "Undo: cancel reversed, reserved for Maadi Food Bank again".
- **Known deviation:** `demo_main.cpp` is now 188 lines, above the "about 150" guideline, because it follows all 10 demo steps of section 16. Each function is still under about 25 lines.
- **Likely discussion question:** *How would you add WhatsApp alerts (CR2)?* Write one adapter that turns `send(contact, message)` into the WhatsApp service's own call, and add one line where channels are chosen. `Receiver`, `PostBoard` and every action stay the same, because they only know `NotificationChannel`.

### Step 17: Clean-up, README, report material, fresh-clone build
- **What was built:**
  - `core/patterns/facade/surplus_service_tier2.cpp`: the Tier 2 Facade methods (`addOption`, `undo`, `setChannel`, channel counters), moved out so each Facade file is near 150 lines.
  - `README.md`: what the project is, a folder tour, a reading order, exact build, test and run commands (Linux/macOS and Windows/Visual Studio), talking to the server by hand, and the GUI manual checklist.
  - `docs/change_requests.md`: the CR1-CR5 table. The "before" column has baseline line numbers; the "after" column lists exact files. It also has the open-closed proof table.
  - `docs/report_draft.md`: a draft of all 10 required report sections, with real class and file names and one post's life.
  - `docs/contribution_notes.md`: an empty 5-8 sentence slot per member (A, B, C) for the humans to fill.
  - `docs/screenshots/gui_board.png`, `gui_receiver.png`, `gui_time.png`: real screenshots of the running GUI.
- **Pattern roles:** no change; see the full table in `docs/report_draft.md` section 5.
- **Design problem it solves:** the team must be able to build, run and explain the project without help, on another machine.
- **How it works:** a style audit was run over all C++ code.
  - No `auto`, lambdas, `new`/`delete`, `dynamic_cast`, templates, macros or `std::function`.
  - No `?:` in C++.
  - Every class has a role comment.
  - Files over 150 lines were checked, and functions over about 25 lines.
- **Low coupling / high cohesion:** include check, repeated. `core/protocol/` and `core/apps/` include no factory, chain, state, observer, strategy or Tier 2 header.
- **Known deviations:**
  - `demo_main.cpp` is 188 lines and `surplus_service_queries.cpp` is 154 lines, a little over "about 150".
  - Test `main()` functions are longer than 25 lines because they are lists of checks.
  - `food_post.cpp` includes the concrete `states.hpp`; it needs `DraftState` to start every post. This has been the case since step 5.
  - The Facade and the router are split over more files than spec section 8 lists.
- **Open-closed proof:** collected in `docs/change_requests.md`.
- **Test result:** a fresh `git clone` of the repo into an empty folder, then `cmake -S . -B build` and `cmake --build build --config Debug`, gave 0 warnings. `ctest` passed 12/12, `demo.exe` ran the full flow, and the GUI checklist script passed 14/14 against that clone's own server. This was on the same machine; a check on a second machine is still needed for the Definition of Done.
- **Likely discussion question:** *Why `std::shared_ptr` and not raw pointers?* Posts, users and strategies are shared by several owners (the repository, the board, claim requests, commands). `shared_ptr` deletes each object exactly once, when the last owner lets go, so there are no leaks and no double deletes, and nobody has to write `delete`.

### GUI redesign (after step 17)
- **Files:**
  - `gui/theme.py` (new): every colour, font and ttk style in one place. The design uses a warm paper background, a deep green sidebar, white cards with a hairline border, serif titles and one persimmon accent for the main button of each screen. The post state colours stay Live green, Reserved orange, PickedUp blue and Expired gray, as softer row tints, with a legend on the Board.
  - `gui/sidebar.py` (new): the left sidebar that replaces the `ttk.Notebook` tabs. It holds the wordmark, one numbered line per screen, and the simulated clock, which is always visible.
  - `gui/main.py`: the pages are stacked in one grid cell and `show_page()` raises one of them. `notify()` shows a short success message in the corner for 2.8 seconds.
  - `gui/tabs/form_helpers.py`: `make_page`, `make_card`, `make_list` and `format_clock` added. Field labels now sit above their inputs.
  - `gui/tabs/*_tab.py`: same commands and checks, laid out in cards. The Time tab shows the summary's main numbers as large tiles, and the remaining lines in a table. The pickup rule is a row of toggle buttons instead of a dropdown.
- **Pattern roles:** none. Only the look changed; every screen sends the same protocol lines as before.
- **Behaviour changes:** success messages ("Food posted as post #3", "Post #1 reserved for receiver #3") now appear as a toast instead of a message box. Errors, including the safety chain's rejection reasons, are still shown in a message box. Registering a user, loading demo data, moving the clock and choosing a rule now also confirm with a toast.
- **Test result:** a script started the real GUI against `build/Debug/server.exe`, loaded the demo data, posted, claimed, resolved and advanced the clock, then took screenshots of every screen. The screenshots in `docs/screenshots/` were replaced with these.
