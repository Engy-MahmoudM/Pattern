"""Donor tab: choose a donor and post surplus food. Safety rejections come from the C++ chain."""
import tkinter as tk
from tkinter import messagebox, ttk

from backend_client import split_fields
from tabs.form_helpers import add_combo, add_entry, id_from_choice, required_number, required_text

FOOD_TYPES = ["cooked", "bakery", "packaged", "produce"]


class DonorTab:
    def __init__(self, notebook, app):
        self.app = app
        self.frame = ttk.Frame(notebook, padding=8)
        box = ttk.LabelFrame(self.frame, text="Post surplus food", padding=6)
        box.grid(row=0, column=0, sticky="nw")
        ttk.Label(box, text="Donor").grid(row=0, column=0, sticky="w", padx=4, pady=2)
        self.donor_choice = tk.StringVar()
        self.donor_combo = ttk.Combobox(box, textvariable=self.donor_choice, state="readonly", width=22)
        self.donor_combo.grid(row=0, column=1, sticky="we", padx=4, pady=2)
        self.food_type = add_combo(box, "Type", 1, FOOD_TYPES, "cooked")
        self.title = add_entry(box, "Title", 2)
        self.quantity = add_entry(box, "Quantity", 3, "10")
        self.unit = add_entry(box, "Unit (empty = default)", 4)
        self.minutes = add_entry(box, "Minutes until expiry", 5, "120")
        self.allergens = add_entry(box, "Allergens (a,b or none)", 6, "none")
        self.needs_fridge = tk.BooleanVar(value=False)
        ttk.Checkbutton(box, text="Needs fridge", variable=self.needs_fridge).grid(row=7, column=1, sticky="w")
        ttk.Button(box, text="Post food", command=self.post_food).grid(row=8, column=1, sticky="e", pady=4)
        ttk.Label(self.frame, text="The safety checks run in the C++ core; a rejection shows its reason.",
                  foreground="#555555").grid(row=1, column=0, sticky="w", pady=6)

    def post_food(self):
        donor_id = id_from_choice(self.donor_choice.get())
        if donor_id == "":
            messagebox.showerror("SecondServing", "Choose a donor first")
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
            messagebox.showinfo("SecondServing", "Food posted as post #" + post_id)

    def refresh(self):
        """Reloads the donor dropdown, keeping the current choice if it still exists."""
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
