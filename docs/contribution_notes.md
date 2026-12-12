# Contribution notes

Each member writes **5 to 8 sentences** about their own work, in their own words (spec section 18).
Do not copy from here; the slots are intentionally empty. Suggested points: what you owned, one
design decision you made or can defend, one bug or problem you solved, and what you reviewed.

Spec section 18 ownership. Each member is the main author of one of the five core patterns
(Factory, State, Observer, Strategy, Decorator), plus one more pattern or part of similar size.
This matches section 11 of `Savr_Report.docx`.

| Member | Owns (main author) | GUI part | Also reviews |
|---|---|---|---|
| Mary Nabil | State, Command | Board tab, Time tab | Observer |
| Engy Mahmoud | Observer, Adapter, protocol router | Receiver tab | Strategy |
| Maria Malak | Strategy (and urgency mode), Chain of Responsibility | Donor tab, `form_helpers.py`, `sidebar.py` | Factory |
| Lilian Ehab | Decorator, Facade | `backend_client.py`, `main.py` | State |
| Lougin Hisham | Factory, models (`FoodPost`, users), `PostRepository` | Users tab, `theme.py` | Decorator |

Why these pairs: undo (Command) works through the states' `undoResolve`/`undoCancel`; Observer
decides who is told and Adapter decides how; Chain and Strategy are the two rule sets in the claim
flow; the Factory builds the model classes; the Facade wires every pattern together. Reviews go
round in a ring, so every core pattern is understood by two people.

## Mary Nabil

_(5-8 sentences)_

## Engy Mahmoud

_(5-8 sentences)_

## Maria Malak

_(5-8 sentences)_

## Lilian Ehab

_(5-8 sentences)_

## Lougin Hisham

_(5-8 sentences)_

---
Note for the team: the commit history currently shows one author for every step. The spec asks
that "each member commits their own work under their own name"; agree as a team how you will
present and explain this honestly on discussion day.
