# SecondServing — Software Design Patterns Project Report (Draft)

> **Human action reminders:** Fill in the GitHub repository URL in Section 7, insert two GUI screenshots in Section 2, add individual contribution notes from `docs/contribution_notes.md`, and export this report as `docs/report.pdf`.

---

## 1. Problem Description

Restaurants, bakeries, hotels, and supermarkets regularly throw away safe, unsold surplus food at closing time while nearby charities and individuals need meals.

The hardest part of surplus rescue is **timing**: cooked meals are only safe for a few hours (360 minutes), bakery items for 24 hours (1440 minutes), fresh produce for 48 hours (2880 minutes), and packaged food for 72 hours (4320 minutes). Donors have no fast, safe way to verify food rules (allergens, quantity, verified donor status, remaining shelf life), alert only matching nearby receivers, resolve competing claims fairly, and handle urgency or cancellation before the food spoils.

---

## 2. Application Overview

### Users and Roles
- **Donor** (`Donor` in `core/models/users.h`): a restaurant, bakery, hotel, or supermarket that posts surplus food and receives alerts when its post is reserved, picked up, or expired.
- **Receiver** (`Receiver` in `core/models/users.h`): a `CHARITY` or `INDIVIDUAL` subscribing to target areas and food types, receiving alerts, requesting claims, and picking up food.
- **System Clock** (`Clock` in `core/common/clock.h`): a simulated whole-minute clock owned by `SurplusService` to trigger urgency mode (F13) and post expiration (F9).

### Implemented Features
- **Must-Have (M):** F1 (register donors/receivers), F2 (4 typed food posts via Factory), F3 (5-rule safety Chain), F4 (State lifecycle), F5 (area/type Observer alerts), F6 (Strategy claim resolution), F7 (cancel returns to Live + re-alert), F8 (confirm pickup), F9 (auto-expiry via clock), F10 (Facade `SurplusService`), F11 (filtered post list), F12 (scripted console demo `demo_main.cpp`).
- **Should-Have (S):** F13 (urgency mode in final 30 minutes: marks urgent, bypasses area filter, switches to `CLOSEST_FIRST`), F14 (Decorator pickup options: `DeliveryOption`, `RefrigeratedOption`), F15 (Command undo for resolve/cancel), F16 (Adapter channels: `SmsChannel`, `WhatsAppChannel`, `EmailChannel`), F17 (Impact summary with global and per-donor metrics). *(Optional F18 file persistence was omitted.)*

### Three-Part Architecture
```
[ Python Tkinter GUI (gui/) ]  <-- stdin/stdout pipe (| delimited, END) -->  [ CommandRouter (core/protocol/) ]  -->  [ SurplusService Facade + C++17 Patterns (core/) ]
```

### Demo Flow (`core/apps/demo_main.cpp`)
1. Registers 2 donors (`Cairo Bakery` in Maadi, `Nile Hotel` in Zamalek) and 4 receivers (2 charities, 2 individuals).
2. Rejects an expired cooked post via the safety chain without storing it.
3. Publishes a valid cooked post and shows only matching Maadi/cooked subscribers are alerted.
4. Resolves 3 claims with `FIRST_COME` (`Hope Charity`, ID 3).
5. Resolves 3 claims on a second post with `CLOSEST_FIRST` (`Maadi Shelter`, ID 4 — different winner).
6. Cancels the reservation, returning the post to `Live` and re-alerting receivers.
7. Advances the clock past expiry, verifying `Expired` state and refusal of late claims.
8. Confirms pickup on a bakery post and prints its full history.
9. (Tier 2) Adds `DELIVERY` option (`effort=4`), cancels a claim, and undoes the cancel back to `Reserved`.
10. Prints global and per-donor impact statistics.

*[Insert Screenshot 1: Users / Donor tab showing demo data and safety rejection dialog]*
*[Insert Screenshot 2: Board / Time & Rules tab showing color-coded states, history, and impact summary]*

---

## 3. Selected Design Pattern(s)

| Tier | Patterns Implemented | Status |
| --- | --- | --- |
| **Tier 1 (Required)** | Factory, State, Observer, Strategy, Chain of Responsibility, Facade | Complete, tested, in demo and GUI |
| **Tier 2 (Added)** | Decorator, Command, Adapter | Complete, tested, in demo and GUI |
| **Tier 3 (Stretch)** | Builder, Proxy, Composite, Memento, Mediator, Template Method, Visitor | Skipped (documented as future work) |

---

## 4. Design Problem (Before vs. After)

The baseline `baseline_before/messy_version.cpp` puts all behavior in a single `MessyFoodPost` class (~175 lines):
- **Factory:** `messy_version.cpp` repeats `if/else` on string `postType` in 4 places (`maxShelfMinutes`, `storageRule`, `label`, `validate`). After refactoring, `PostFactory::createPost` is the sole type switch.
- **State:** `messy_version.cpp` starts `publish`, `claim`, `cancel`, and `pickup` with `if/else` on string `status`. After refactoring, each state is a `PostState` subclass (`DraftState`, `LiveState`, `ReservedState`, `PickedUpState`, `ExpiredState`).
- **Observer:** `messy_version.cpp` hard-codes `std::cout << "SMS sent to ..."` inside `publish`, `claim`, and `cancel`. After refactoring, `PostBoard` notifies abstract `Observer` objects (`Donor`, `Receiver`) based on `wants()`.
- **Strategy:** `messy_version.cpp` hard-codes `claimQueue[0]`. After refactoring, `PickupStrategy` swaps `FirstComeFirstServed`, `CharityFirst`, and `ClosestFirst` dynamically.
- **Chain of Responsibility:** `messy_version.cpp` uses a 40-line nested `validate()`. After refactoring, five single-purpose `Validator` handlers run sequentially.
- **Facade:** `SurplusService` hides all subsystems behind one clean API used by `CommandRouter` and `demo_main.cpp`.
- **Tier 2 (Decorator, Command, Adapter):** Avoids subclass explosion for pickup add-ons (`PickupOption`), enables undoable claim actions (`CommandHistory`), and unifies incompatible messaging APIs (`NotificationChannel`).

---

## 5. Pattern Components and Roles

| Pattern | Role | Class / Enum | File |
| --- | --- | --- | --- |
| **Factory** | Creator | `PostFactory` | `core/patterns/factory/post_factory.h`, `.cpp` |
| **Factory** | Abstract Product | `FoodPost` | `core/models/food_post.h`, `.cpp` |
| **Factory** | Concrete Products | `CookedMeal`, `BakeryItem`, `PackagedFood`, `Produce` | `core/models/food_post.h`, `.cpp` |
| **State** | Context | `FoodPost` | `core/models/food_post.h`, `.cpp` |
| **State** | Abstract State | `PostState` | `core/patterns/state/post_state.h` |
| **State** | Concrete States | `DraftState`, `LiveState`, `ReservedState`, `PickedUpState`, `ExpiredState` | `core/patterns/state/states.h`, `.cpp` |
| **Observer** | Subject | `PostBoard` | `core/patterns/observer/post_board.h`, `.cpp` |
| **Observer** | Abstract Observer | `Observer` | `core/patterns/observer/observer.h` |
| **Observer** | Concrete Observers | `Donor`, `Receiver` | `core/models/users.h`, `.cpp` |
| **Strategy** | Abstract Strategy | `PickupStrategy` | `core/patterns/strategy/pickup_strategy.h` |
| **Strategy** | Concrete Strategies | `FirstComeFirstServed`, `CharityFirst`, `ClosestFirst` | `core/patterns/strategy/strategies.h`, `.cpp` |
| **Chain** | Abstract Handler | `Validator` | `core/patterns/chain/validator.h`, `validators.cpp` |
| **Chain** | Concrete Handlers | `DonorVerifiedCheck`, `QuantityCheck`, `ExpiryTimeCheck`, `ShelfLifeCheck`, `AllergenCheck` | `core/patterns/chain/validators.h`, `.cpp` |
| **Facade** | Facade | `SurplusService` | `core/patterns/facade/surplus_service.h`, `.cpp` |
| **Decorator** | Component / Concrete | `PickupService`, `BasicPickup` | `core/patterns/decorator/pickup_service.h`, `pickup_options.h` |
| **Decorator** | Decorator / Concrete | `PickupOption`, `DeliveryOption`, `RefrigeratedOption` | `core/patterns/decorator/pickup_options.h`, `.cpp` |
| **Command** | Command / Invoker | `Command`, `CommandHistory` | `core/patterns/command/command.h` |
| **Command** | Concrete Commands / Receiver | `ResolveClaimsCommand`, `CancelClaimCommand`, `SurplusService` | `core/patterns/command/commands.h`, `.cpp` |
| **Adapter** | Target / Adapters | `NotificationChannel`, `SmsChannel`, `WhatsAppChannel`, `EmailChannel` | `core/patterns/adapter/notification_channel.h`, `channels.h`, `.cpp` |
| **Adapter** | Adaptees | `FakeSmsApi`, `FakeWhatsAppApi`, `FakeEmailApi` | `core/patterns/adapter/fake_services.h` |

---

## 6. UML Class Diagram

All class diagrams are stored as editable Mermaid `.mmd` files in `docs/uml/`:
- `docs/uml/overall.mmd` (entire C++ core + single `PythonTkinterGUI` external box)
- `docs/uml/factory.mmd`, `docs/uml/state.mmd`, `docs/uml/observer.mmd`, `docs/uml/strategy.mmd`, `docs/uml/chain.mmd`, `docs/uml/facade.mmd`
- `docs/uml/decorator.mmd`, `docs/uml/command.mmd`, `docs/uml/adapter.mmd`

---

## 7. Implementation (GitHub Link)

- **GitHub Repository:** `<INSERT GITHUB REPO URL HERE>`
- **Folder Tour:**
  - `baseline_before/` — intentionally coupled `messy_version.cpp`
  - `core/common/` — `Clock`, `errors.h`, `EventType`
  - `core/models/` — `User`, `Donor`, `Receiver`, `FoodPost` + 4 post types, `PostData`, `ClaimRequest`
  - `core/repository/` — `PostRepository`
  - `core/patterns/` — `factory/`, `state/`, `observer/`, `strategy/`, `chain/`, `facade/`, `decorator/`, `command/`, `adapter/`
  - `core/protocol/` — `CommandRouter`
  - `core/apps/` — `demo_main.cpp`, `server_main.cpp`
  - `gui/` — Python Tkinter desktop client (`main.py`, `backend_client.py`, `tabs/`)
  - `tests/` — 12 standalone CTest suites
- **Build and Run Commands:** See `README.md`.

---

## 8. Component Interaction (One Post's Life)

1. The donor presses **Post food** in `gui/tabs/donor_tab.py`, sending `POST_FOOD|...` over stdin via `BackendClient`.
2. `CommandRouter::handleLine` parses the line and calls `SurplusService::postFood`.
3. `PostFactory::createPost` builds the concrete `FoodPost` subclass (`CookedMeal`, `BakeryItem`, `PackagedFood`, or `Produce`) in `DraftState`.
4. `Validator::check` runs the 5-handler Chain (`DonorVerifiedCheck -> QuantityCheck -> ExpiryTimeCheck -> ShelfLifeCheck -> AllergenCheck`). If any handler rejects, `SurplusService` returns `PostResult{false, 0, reason}` without storing the post, and `CommandRouter` returns `ERROR|<reason>`.
5. If valid, `post->publish()` transitions `DraftState -> LiveState`, and `PostRepository::add` stores the post.
6. `PostBoard::publishEvent(EventType::PostLive, *post)` notifies matching `Receiver` observers, appending to their `inbox` and sending via their `NotificationChannel` adapter.
7. Receivers submit `REQUEST_CLAIM`; `SurplusService::resolveClaims` creates a `ResolveClaimsCommand` on `CommandHistory`, delegates to `LiveState::resolveClaims` -> `PickupStrategy::choose`, transitions to `ReservedState`, and raises `PostReserved`.
8. Either the donor confirms pickup (`ReservedState -> PickedUpState`), the winner cancels (`ReservedState -> LiveState` + `ClaimCancelled`), or `Clock` passes `expiresAt` (`LiveState`/`ReservedState -> ExpiredState` + `PostExpired`).

```mermaid
sequenceDiagram
    participant GUI as PythonTkinterGUI
    participant Router as CommandRouter
    participant Facade as SurplusService
    participant Factory as PostFactory
    participant Chain as Validator
    participant Post as FoodPost
    participant Board as PostBoard
    GUI->>Router: POST_FOOD|...
    Router->>Facade: postFood(donorId, data)
    Facade->>Factory: createPost(...)
    Factory-->>Facade: FoodPost (Draft)
    Facade->>Chain: check(post, now)
    Chain-->>Facade: ValidationResult(ok=true)
    Facade->>Post: publish()
    Post-->>Facade: state = Live
    Facade->>Board: publishEvent(PostLive, post)
    Router-->>GUI: OK|postId + END
```

---

## 9. Benefits of Using the Pattern

See `docs/change_requests.md` for the complete CR1–CR5 table.

### Open-Closed Proofs (New Files + At Most 1 Registration Line)
1. **Factory:** Add `DairyProduct : public FoodPost` + 1 `if` return in `PostFactory::createPost`.
2. **Chain of Responsibility:** Add `PhotoCheck : public Validator` + 1 `head->addToEnd(...)` call in `buildDefaultChain()`.
3. **Strategy:** Add `PriorityScore : public PickupStrategy` + 1 map entry in `SurplusService::SurplusService()`.
4. **Observer:** Add `AnalyticsObserver : public Observer` + 1 `board_->subscribe(...)` call.
5. **GUI Protocol:** Replace `gui/` with any language/framework while keeping `core/` untouched.

---

## 10. Conclusion

Separating domain logic into focused C++17 classes communicating through `SurplusService` and a line-based protocol achieved both **high cohesion** (each class has one clear job) and **low coupling** (subsystems depend only on abstract interfaces and forward declarations; the GUI contains zero business rules).

Future Tier 3 extensions (`Builder`, `Proxy`, `Composite`, `Memento`, `Mediator`, `Template Method`, `Visitor`) can be added cleanly on top of the existing Facade and abstractions without rewriting Tier 1 or Tier 2 code.
