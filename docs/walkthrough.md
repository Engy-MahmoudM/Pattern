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
