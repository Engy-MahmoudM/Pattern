# Contribution notes

Each member writes **5 to 8 sentences** about their own work, in their own words (spec section 18).
Do not copy from here; the slots are intentionally empty. Suggested points: what you owned, one
design decision you made or can defend, one bug or problem you solved, and what you reviewed.

Spec section 18 ownership (adjust to what really happened):

| Member | Owns (main author) | GUI part | Also reviews |
|---|---|---|---|
| A | State, Strategy (and Command) | Board tab | Chain |
| B | Factory, Observer (and Adapter) | Receiver and Users tabs | State |
| C | Chain of Responsibility, Facade, protocol router (and Decorator) | Donor tab, Time tab, `backend_client.py` | Observer |

## Member A: _name_

_(5-8 sentences)_

## Member B: _name_

_(5-8 sentences)_

## Member C: _name_

_(5-8 sentences)_

---
Note for the team: the commit history currently shows one author for every step. The spec asks
that "each member commits their own work under their own name"; agree as a team how you will
present and explain this honestly on discussion day.
