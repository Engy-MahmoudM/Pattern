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
