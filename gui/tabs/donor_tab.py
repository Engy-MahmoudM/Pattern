import tkinter as tk
from tkinter import messagebox, ttk

from backend_client import split_fields
from theme import FONT
from tabs.form_helpers import (APP_NAME, add_combo, add_entry, id_from_choice, make_card, make_page,
                               required_number, required_text)

FOOD_TYPES = ["cooked", "bakery", "packaged", "produce"]

NOTES = [
    ("Checked in the core",
     "Every post runs through the same safety checks in the C++ core. The GUI only checks that "
     "fields are filled in and that numbers are numbers."),
    ("Rejected? Read why",
     "If a check fails, its reason is shown and nothing is stored, so you can fix the post and try again."),
    ("Defaults",
     "Leave the unit empty to use the food type's own unit. Write allergens as a,b or none."),
]


class DonorTab:
    def __init__(self, parent, app):
        self.app = app
        self.frame, header = make_page(parent, "Donor", "Share what is left over before it goes to waste.")
        self.frame.columnconfigure(0, weight=3, uniform="split")
        self.frame.columnconfigure(1, weight=2, uniform="split")
        self.build_form()
        self.build_notes()

    def build_form(self):
        card, box = make_card(self.frame, "Post surplus food")
        card.grid(row=1, column=0, sticky="nwe", padx=(0, 18))
        box.columnconfigure(0, weight=1, uniform="field")
        box.columnconfigure(1, weight=1, uniform="field")
        self.donor_choice, self.donor_combo = add_combo(box, "Donor", 0, [], span=2)
        self.food_type, combo = add_combo(box, "Type", 1, FOOD_TYPES, "cooked")
        self.title = add_entry(box, "Title", 1, column=1)
        self.quantity = add_entry(box, "Quantity", 2, "10")
        self.unit = add_entry(box, "Unit (empty = default)", 2, column=1)
        self.minutes = add_entry(box, "Minutes until expiry", 3, "120")
        self.allergens = add_entry(box, "Allergens (a,b or none)", 3, "none", column=1)
        self.needs_fridge = tk.BooleanVar(value=False)
        ttk.Checkbutton(box, text="Needs fridge", variable=self.needs_fridge).grid(
            row=8, column=0, sticky="w", pady=(20, 0))
        ttk.Button(box, text="Post food", style="Accent.TButton", command=self.post_food).grid(
            row=8, column=1, sticky="e", padx=(0, 14), pady=(20, 0))

    def build_notes(self):
        notes = ttk.Frame(self.frame)
        notes.grid(row=1, column=1, sticky="nwe", pady=(8, 0))
        for index in range(len(NOTES)):
            heading, text = NOTES[index]
            ttk.Label(notes, text=heading, font=FONT["heading"]).grid(row=index * 2, column=0, sticky="w")
            ttk.Label(notes, text=text, style="Muted.TLabel", wraplength=300, justify="left").grid(
                row=index * 2 + 1, column=0, sticky="w", pady=(2, 18))

    def post_food(self):
        donor_id = id_from_choice(self.donor_choice.get())
        if donor_id == "":
            messagebox.showerror(APP_NAME, "Choose a donor first")
            return
        title = required_text(self.title, "Title")
        quantity = required_number(self.quantity, "Quantity")
        minutes = required_number(self.minutes, "Minutes until expiry")
        if None in (title, quantity, minutes):
            return
        allergens = self.allergens.get().replace(" ", "")
        fridge = "1" if self.needs_fridge.get() else "0"
        command_line = "|".join(["POST_FOOD", donor_id, self.food_type.get(), title, quantity,
                                 self.unit.get().strip(), minutes, allergens, fridge])
        ok, post_id = self.app.run_action(command_line)
        if ok:
            self.app.notify("Food posted as post #" + post_id)

    def refresh(self):
        ok, message, data_lines = self.app.send("LIST_USERS")
        choices = []
        for line in data_lines:
            fields = split_fields(line)
            if fields[0] == "DONOR":
                choices.append(fields[1] + ": " + fields[2])
        self.donor_combo["values"] = choices
        if self.donor_choice.get() not in choices:
            if len(choices) > 0:
                self.donor_choice.set(choices[0])
            else:
                self.donor_choice.set("")
