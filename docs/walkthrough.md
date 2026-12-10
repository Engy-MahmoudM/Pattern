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
