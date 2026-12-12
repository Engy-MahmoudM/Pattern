# Savr: Design Patterns Project Report (DRAFT)

> Draft for the team to edit into the final `docs/report.pdf`. Every class and file name below is real.
> Replace the bracketed `[...]` parts (team names, conclusion). Per-step details are in
> `docs/walkthrough.md`; the change-request table is in `docs/change_requests.md`.

## 1. Problem Description

Restaurants, bakeries and hotels throw away good food at closing time, while charities and people
nearby need it. The hard part is **timing**: cooked food is safe for only a few hours, so a donor needs
a quick and safe way to reach the right people, and the system must decide fairly who gets the food
when several people ask.

Timing shapes the whole design. Every post has an expiry time on a simulated clock. Posts move
through a life cycle (Draft, Live, Reserved, PickedUp, Expired). In the last 30 minutes a post becomes
urgent: everyone who wants that type of food is alerted, and the nearest receiver wins.

## 2. Application Overview

**Users:** donors (restaurant, bakery, hotel, shop) post surplus food and confirm pickup. Receivers
(a charity or an individual) subscribe to areas and food types, get alerts and request claims. A
simulated clock expires posts and triggers urgency.

**Features built:**
- F1-F12 (all "must have").
- F13 urgency and F17 impact summary.
- Tier 2: F14 pickup options, F15 undo, F16 alert channels.

F18 (save and load) was not built; it is optional.

**Three parts:**

```
+-------------------+   one text line per command   +------------------+     +------------------------+
| Python/Tkinter GUI| ----------------------------> | server (C++)     | --> | CommandRouter          |
| gui/ (5 tabs)     | <---------------------------- | server_main.cpp  |     | -> SurplusService      |
+-------------------+   OK|... / ERROR|... / END     +------------------+     |    (Facade) -> patterns|
                                                                           +------------------------+
```

**Demo flow** (`build/Debug/demo.exe`, spec section 16):
1. Register 2 donors and 4 receivers.
2. A post that is already expired is rejected.
3. A valid post alerts only the matching receivers.
4. FIRST_COME gives post 1 to Omar.
5. CLOSEST_FIRST gives post 2 to Sara.
6. Sara cancels, and the post is Live again.
7. The clock expires post 2, and a late claim is refused.
8. Post 1 is picked up, and its history is printed.
9. Delivery is added to a third post, its winner cancels, and Undo gives it back.
10. The impact summary is printed.

**Screenshots:** `docs/screenshots/gui_board.png` (Board: posts coloured by state, with history and
options) and `docs/screenshots/gui_receiver.png` (Receiver: Live posts and the inbox with
PostLive and PostUrgent alerts). `gui_time.png` shows the clock, the pickup rule and the summary.

## 3. Selected Design Patterns

| Tier | Pattern | Used for |
|---|---|---|
| 1 | Factory | creating the right post type |
| 1 | State | the post life cycle |
| 1 | Observer | alerts to receivers and donors |
| 1 | Strategy | who wins a post |
| 1 | Chain of Responsibility | safety checks before a post goes live |
| 1 | Facade | one entry point (`SurplusService`) |
| 2 | Decorator | pickup options (delivery, keep cold) |
| 2 | Command | undo for resolve and cancel |
| 2 | Adapter | SMS / WhatsApp / e-mail channels |

Tier 3 was skipped, as the spec instructs.

## 4. Design Problem (before / after)

The "before" picture is `baseline_before/messy_version.cpp`: one file and one `FoodPost` class with
`postType` and `status` as strings.

| Pattern | Before (baseline) | After |
|---|---|---|
| Factory | if/else on `postType` in 6 places | one if/else in `PostFactory::createPost`; each subclass answers for itself |
| State | every action starts with if/else on `status` | one class per state; illegal actions refused by default in `PostState` |
| Chain | one ~40-line nested `validate()` | 5 small handlers, one rule each |
| Observer | `std::cout << "SMS sent to ..."` inside `claim`, `resolve`, `cancel` | actions raise an event; `PostBoard` asks each observer `wants()` |
| Strategy | `resolve()` always takes `requests[0]` | `PickupStrategy::choose()`, swapped at run time |
| Facade | `main` repeats create, validate, publish, store, notify | `SurplusService::postFood` does all five |
| Decorator | (no options) a subclass per combination would be needed | options wrap each other |
| Command | no history, no undo | commands remember what they need to undo |
| Adapter | SMS print hard-coded | one `send()`; one adapter per service |

The cost of five change requests (CR1-CR5) before and after is in `docs/change_requests.md`.

## 5. Pattern Components and Roles

| Pattern | Role | Class | File |
|---|---|---|---|
| Factory | Creator | `PostFactory` | `core/patterns/factory/post_factory.hpp` |
| | Product / Concrete Products | `FoodPost` / `CookedMeal`, `BakeryItem`, `PackagedFood`, `Produce` | `core/models/food_post.hpp` |
| State | Context | `FoodPost` | `core/models/food_post.hpp` |
| | State / Concrete States | `PostState` / `DraftState`, `LiveState`, `ReservedState`, `PickedUpState`, `ExpiredState` | `core/patterns/state/` |
| Observer | Subject | `PostBoard` | `core/patterns/observer/post_board.hpp` |
| | Observer / Concrete Observers | `Observer` / `Donor`, `Receiver` (via `User`) | `observer.hpp`, `core/models/users.hpp` |
| Strategy | Strategy / Concrete Strategies | `PickupStrategy` / `FirstComeFirstServed`, `CharityFirst`, `ClosestFirst` | `core/patterns/strategy/` |
| | Context | `LiveState::resolveClaims` (strategy chosen by the Facade) | `core/patterns/state/states.cpp` |
| Chain | Handler / Concrete Handlers | `Validator` / `DonorVerifiedCheck`, `QuantityCheck`, `ExpiryTimeCheck`, `ShelfLifeCheck`, `AllergenCheck` | `core/patterns/chain/` |
| | Client | `SurplusService` | `core/patterns/facade/surplus_service.cpp` |
| Facade | Facade | `SurplusService` | `core/patterns/facade/surplus_service.hpp` |
| | Subsystems | `PostFactory`, chain, `PostRepository`, `PostBoard`, `PickupStrategy`, `Clock` | various |
| Decorator | Component / Concrete Component | `PickupService` / `BasicPickup` | `core/patterns/decorator/pickup_service.hpp` |
| | Decorator / Concrete Decorators | `PickupOption` / `DeliveryOption`, `RefrigeratedOption` | `core/patterns/decorator/` |
| Command | Command / Concrete Commands | `Command` / `ResolveClaimsCommand`, `CancelClaimCommand` | `core/patterns/command/` |
| | Invoker / Receiver | `CommandHistory` / `FoodPost` + `PostBoard` | `command_history.hpp`, `food_post.hpp` |
| Adapter | Target / Adapters | `NotificationChannel` / `SmsChannel`, `WhatsAppChannel`, `EmailChannel` | `core/patterns/adapter/` |
| | Adaptees | `FakeSmsApi`, `FakeWhatsAppApi`, `FakeEmailApi` | `core/patterns/adapter/fake_services.hpp` |

## 6. UML Class Diagrams

There is one Mermaid file per pattern in `docs/uml/`: `factory.mmd`, `state.mmd`, `observer.mmd`,
`strategy.mmd`, `chain.mmd`, `facade.mmd`, `decorator.mmd`, `command.mmd`, `adapter.mmd`, plus
`overall.mmd` (the GUI is one box). To put them in the PDF, render each one, for example with
mermaid.live or the VS Code Mermaid preview, and paste the images here. *(These have not been
rendered yet; check each one once.)*

## 7. Implementation (GitHub Link)

Repository: **https://github.com/Engy-MahmoudM/Pattern**. Folder tour and exact build commands: `README.md`.

- **C++17 core:** standard library only, CMake, `/W4` on MSVC (`-Wall -Wextra` elsewhere), 0 warnings.
- **Tests:** 12 test programs, one per pattern plus models, protocol, urgency and the three Tier 2 patterns. All pass under `ctest`.
- **GUI:** Python 3 + Tkinter only.

## 8. Component Interaction: one post's life

1. The donor presses **Post food** in the Donor tab. The GUI sends
   `POST_FOOD|2|cooked|Rice and chicken|20|portions|300|none|0` to the server.
2. `CommandRouter::postFood` parses the fields and calls `SurplusService::postFood`.
3. `PostFactory::createPost` builds a `CookedMeal` (Factory).
4. The chain checks the post (`DonorVerifiedCheck` -> ... -> `AllergenCheck`). If a handler rejects
   it, the reason goes back as `ERROR|<reason>`, and nothing is stored.
5. `post->publish()` moves Draft to Live (State), and `PostRepository::add` stores the post.
6. `PostBoard::publishEvent(PostLive)` alerts every receiver whose `wants()` matches the area and type
   (Observer). With a channel set, the alert also goes through an adapter (Adapter).
7. Receivers send `REQUEST_CLAIM`. `RESOLVE_CLAIMS` runs a `ResolveClaimsCommand` (Command), which
   asks the current `PickupStrategy` (Strategy, or `ClosestFirst` if urgent) to choose. The post becomes
   Reserved, and the winner and the donor are alerted.
8. `CONFIRM_PICKUP` makes it PickedUp. If the winner cancels, it returns to Live and receivers are
   alerted again (this can be undone). If the clock passes the expiry first, it becomes Expired.

## 9. Benefits of Using the Patterns

- **Open-closed:** each extension is new classes plus at most one registration line. See the second
  table in `docs/change_requests.md`. For example, CR4 "closest first" is one class plus one line in
  `setStrategy`, against rewriting `resolve()` in the baseline.
- **Low coupling:**
  - The GUI only knows the text protocol.
  - `CommandRouter` only includes the Facade header.
  - `PostBoard` only knows the abstract `Observer`.
  - `LiveState` only knows the abstract `PickupStrategy`.
  - `Receiver` only knows the abstract `NotificationChannel`.
- **High cohesion:** `PostRepository` only stores and finds posts. Each validator checks one rule, and
  each strategy is one rule. States never print or send alerts.
- **Testability:** every pattern has its own test program, and `test_protocol` tests the server without
  a terminal, because `handleLine` returns lines instead of printing.

## 10. Conclusion

[What the team learned, in your own words.] Possible additions (Tier 3 ideas, spec 10.10):
- Builder for posts with many optional fields.
- Proxy (`SafePostPublisher`) that runs the chain before publishing.
- Composite for donation batches.
- Memento to restore a post exactly after a cancelled claim.
- Mediator for driver chat.
- Template Method for the pickup and delivery flows.
- Visitor for the impact report.
- Save and load (F18).
