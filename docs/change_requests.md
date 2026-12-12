# Change requests: before vs. after (spec section 13)

"Before" counts come from `baseline_before/messy_version.cpp` (the deliberately messy one-file version).
"After" lists the exact files that would be touched in the real code. **New** means a new file or class
is added; **edit** means an existing file changes.

| Change request | Files or places edited (before) | Files edited (after) | Pattern |
|---|---|---|---|
| **CR1: add a "produce" food type** | 1 file, **6 places**, all if/else on `postType`: `maxShelfMinutes()` (l. 26), `defaultUnit()` (l. 37), `describe()` (l. 47), `validate()` shelf-life branch (l. 73-79) and allergen branch (l. 80), `makePost()` (l. 147-156). Missing one place gives a silent bug (e.g. shelf life 0). | **New:** class `Produce` in `core/models/food_post.hpp/.cpp` (answers `maxShelfMinutes`, `defaultUnit`, `describe`, `needsAllergenList`). **Edit:** one `if (data.postType == "produce")` line in `core/patterns/factory/post_factory.cpp`. Validators, Facade, protocol unchanged. (Optional GUI: one word in the `FOOD_TYPES` list.) | Factory |
| **CR2: add a WhatsApp alert** | 1 file, **3 methods**: every `std::cout << "SMS sent to ..."` in `claim()` (l. 102), `resolve()` (l. 114), `cancel()` (l. 125) must be changed or duplicated, plus a new contact field in `MessyReceiver`. | **New:** `WhatsAppChannel` adapter in `core/patterns/adapter/channels.hpp/.cpp` (the fake service `FakeWhatsAppApi` stands for the external library). **Edit:** one `else if (channelName == "WHATSAPP")` in `SurplusService::setChannel` (`surplus_service_tier2.cpp`). `Receiver`, `PostBoard` and all actions unchanged. | Observer (+ Adapter) |
| **CR3: add a new safety rule** | 1 file: the ~40-line nested `validate()` (l. 61-88) must be edited in the middle, risking the other rules. | **New:** one `Validator` subclass (e.g. `PhotoCheck`, shown in `tests/test_chain.cpp`). **Edit:** one `addToEnd(...)` line in `buildDefaultChain()` (`core/patterns/chain/validators.cpp`). No other validator changes. | Chain of Responsibility |
| **CR4: add a "closest first" pickup rule** | 1 file: rewrite `resolve()` (l. 110-118), which hard-codes `requests[0]`, and add a flag + if/else to choose between rules. | **New:** `ClosestFirst` in `core/patterns/strategy/strategies.hpp/.cpp`. **Edit:** one `else if (name == "CLOSEST_FIRST")` in `SurplusService::setStrategy` (`surplus_service.cpp`). `FoodPost` and the states unchanged. (Optional GUI: one word in `PICKUP_RULES`.) | Strategy |
| **CR5: add an "On Hold" post state** | 1 file, **5 methods**: every action (`publish` l. 91, `claim` l. 99, `resolve` l. 110, `cancel` l. 120, `pickup` l. 131) starts with if/else on `status` and must learn about "OnHold". | **New:** `OnHoldState` in `core/patterns/state/states.hpp/.cpp`. **Edit:** the state that leads to it gets one new override (e.g. `LiveState::hold`), plus the action in `PostState`/`FoodPost`/Facade if "hold" is a new user action. All other states already refuse unknown actions by default. | State |

## Open-closed proofs (spec section 7)

| Change | New files/classes | Registration line (the only edit) |
|---|---|---|
| New post type (Factory) | 1 subclass of `FoodPost` | `PostFactory::createPost` if/else |
| New safety rule (Chain) | 1 subclass of `Validator` | `buildDefaultChain()` `addToEnd` |
| New pickup rule (Strategy) | 1 subclass of `PickupStrategy` | `SurplusService::setStrategy` if/else |
| New observer (Observer) | 1 class with `wants` + `update` | one `board_->subscribe(...)` |
| New GUI language | a new client program | none: the text protocol stays the same |
| New pickup option (Decorator, Tier 2) | 1 subclass of `PickupOption` | `SurplusService::addOption` if/else |
| New alert service (Adapter, Tier 2) | 1 subclass of `NotificationChannel` | `SurplusService::setChannel` if/else |
