import tkinter as tk
from tkinter import ttk

from backend_client import split_fields
from tabs.form_helpers import (add_combo, add_entry, clear_table, make_card, make_page, make_table,
                               required_number, required_text)

DEMO_DATA_COMMANDS = [
    "REGISTER_DONOR|Cairo Bakery|Cairo Bakery Ltd|Maadi|2|3|1",
    "REGISTER_DONOR|Nile Hotel|Nile Hotel Group|Zamalek|10|10|1",
    "REGISTER_RECEIVER|Hope Kitchen|CHARITY|Zamalek|9|9|Zamalek,Maadi|cooked,bakery",
    "REGISTER_RECEIVER|Maadi Food Bank|CHARITY|Maadi|3|3|Maadi|bakery,packaged",
    "REGISTER_RECEIVER|Sara|INDIVIDUAL|Zamalek|11|10|Zamalek|cooked",
    "REGISTER_RECEIVER|Omar|INDIVIDUAL|Dokki|6|6|Dokki|cooked,bakery",
]


def three_columns(body):
    for column in range(3):
        body.columnconfigure(column, weight=1, uniform="field")


class UsersTab:
    def __init__(self, parent, app):
        self.app = app
        self.frame, header = make_page(parent, "Users",
                                       "The people who give food, and the people who collect it.")
        ttk.Button(header, text="Load demo data", command=self.load_demo_data).grid(
            row=0, column=1, rowspan=2, sticky="e")
        forms = ttk.Frame(self.frame)
        forms.grid(row=1, column=0, sticky="we")
        forms.columnconfigure(0, weight=1, uniform="form")
        forms.columnconfigure(1, weight=1, uniform="form")
        self.build_donor_form(forms)
        self.build_receiver_form(forms)
        card, body = make_card(self.frame, "Everyone")
        card.grid(row=2, column=0, sticky="nsew", pady=(18, 0))
        columns = ("Role", "Id", "Name", "Business / type", "Area", "Verified")
        self.table = make_table(body, columns, (110, 50, 200, 200, 130, 80), height=5)
        self.table.pack(fill="both", expand=True)
        self.frame.rowconfigure(2, weight=1)

    def build_donor_form(self, forms):
        card, box = make_card(forms, "Register donor")
        card.grid(row=0, column=0, sticky="nsew", padx=(0, 9))
        three_columns(box)
        self.donor_name = add_entry(box, "Name", 0)
        self.donor_business = add_entry(box, "Business name", 0, column=1)
        self.donor_area = add_entry(box, "Area", 0, column=2)
        self.donor_x = add_entry(box, "x", 1, "0")
        self.donor_y = add_entry(box, "y", 1, "0", column=1)
        self.donor_verified = tk.BooleanVar(value=True)
        ttk.Checkbutton(box, text="Verified", variable=self.donor_verified).grid(row=3, column=2, sticky="w")
        box.rowconfigure(6, weight=1)
        ttk.Button(box, text="Register donor", style="Accent.TButton", command=self.register_donor).grid(
            row=6, column=0, columnspan=3, sticky="se", padx=(0, 14), pady=(18, 0))

    def build_receiver_form(self, forms):
        card, box = make_card(forms, "Register receiver")
        card.grid(row=0, column=1, sticky="nsew", padx=(9, 0))
        three_columns(box)
        self.receiver_name = add_entry(box, "Name", 0)
        self.receiver_type, combo = add_combo(box, "Type", 0, ["CHARITY", "INDIVIDUAL"], "INDIVIDUAL", column=1)
        self.receiver_area = add_entry(box, "Area", 0, column=2)
        self.receiver_x = add_entry(box, "x", 1, "0")
        self.receiver_y = add_entry(box, "y", 1, "0", column=1)
        self.receiver_areas = add_entry(box, "Wanted areas (a,b)", 1, column=2)
        self.receiver_types = add_entry(box, "Wanted food types (a,b)", 2, span=2)
        box.rowconfigure(6, weight=1)
        ttk.Button(box, text="Register receiver", style="Accent.TButton", command=self.register_receiver).grid(
            row=6, column=0, columnspan=3, sticky="se", padx=(0, 14), pady=(18, 0))

    def register_donor(self):
        name = required_text(self.donor_name, "Name")
        business = required_text(self.donor_business, "Business name")
        area = required_text(self.donor_area, "Area")
        x = required_number(self.donor_x, "x")
        y = required_number(self.donor_y, "y")
        if None in (name, business, area, x, y):
            return
        verified = "1" if self.donor_verified.get() else "0"
        ok, user_id = self.app.run_action("|".join(["REGISTER_DONOR", name, business, area, x, y, verified]))
        if ok:
            self.app.notify(name + " registered as donor #" + user_id)

    def register_receiver(self):
        name = required_text(self.receiver_name, "Name")
        area = required_text(self.receiver_area, "Area")
        x = required_number(self.receiver_x, "x")
        y = required_number(self.receiver_y, "y")
        if None in (name, area, x, y):
            return
        areas = self.receiver_areas.get().replace(" ", "")
        food_types = self.receiver_types.get().replace(" ", "")
        ok, user_id = self.app.run_action("|".join(["REGISTER_RECEIVER", name, self.receiver_type.get(), area,
                                                    x, y, areas, food_types]))
        if ok:
            self.app.notify(name + " registered as receiver #" + user_id)

    def load_demo_data(self):
        for command_line in DEMO_DATA_COMMANDS:
            ok, message = self.app.run_action(command_line)
            if not ok:
                return
        self.app.notify("Demo data loaded: 2 donors, 4 receivers")

    def refresh(self):
        clear_table(self.table)
        ok, message, data_lines = self.app.send("LIST_USERS")
        for line in data_lines:
            fields = split_fields(line)
            role = fields[0].capitalize()
            if fields[0] == "DONOR":
                verified = "yes" if fields[5] == "1" else "no"
                self.table.insert("", "end", values=(role, fields[1], fields[2], fields[3], fields[4], verified))
            else:
                self.table.insert("", "end", values=(role, fields[1], fields[2], fields[3].capitalize(),
                                                     fields[4], ""))
