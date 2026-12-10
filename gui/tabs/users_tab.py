"""Users tab: register donors and receivers, list everyone, load the demo data."""
import tkinter as tk
from tkinter import ttk

from backend_client import split_fields
from tabs.form_helpers import add_combo, add_entry, clear_table, make_table, required_number, required_text

# Same sample data as core/apps/demo_main.cpp (spec section 9).
DEMO_DATA_COMMANDS = [
    "REGISTER_DONOR|Cairo Bakery|Cairo Bakery Ltd|Maadi|2|3|1",
    "REGISTER_DONOR|Nile Hotel|Nile Hotel Group|Zamalek|10|10|1",
    "REGISTER_RECEIVER|Hope Kitchen|CHARITY|Zamalek|9|9|Zamalek,Maadi|cooked,bakery",
    "REGISTER_RECEIVER|Maadi Food Bank|CHARITY|Maadi|3|3|Maadi|bakery,packaged",
    "REGISTER_RECEIVER|Sara|INDIVIDUAL|Zamalek|11|10|Zamalek|cooked",
    "REGISTER_RECEIVER|Omar|INDIVIDUAL|Dokki|6|6|Dokki|cooked,bakery",
]


class UsersTab:
    def __init__(self, notebook, app):
        self.app = app
        self.frame = ttk.Frame(notebook, padding=8)
        self.build_donor_form()
        self.build_receiver_form()
        ttk.Button(self.frame, text="Load demo data", command=self.load_demo_data).grid(
            row=1, column=0, sticky="w", pady=6)
        columns = ("Role", "Id", "Name", "Business / type", "Area", "Verified")
        self.table = make_table(self.frame, columns, (90, 40, 160, 170, 100, 70), height=12)
        self.table.grid(row=2, column=0, columnspan=2, sticky="nsew")
        self.frame.rowconfigure(2, weight=1)
        self.frame.columnconfigure(1, weight=1)

    def build_donor_form(self):
        box = ttk.LabelFrame(self.frame, text="Register donor", padding=6)
        box.grid(row=0, column=0, sticky="nw", padx=(0, 8))
        self.donor_name = add_entry(box, "Name", 0)
        self.donor_business = add_entry(box, "Business name", 1)
        self.donor_area = add_entry(box, "Area", 2)
        self.donor_x = add_entry(box, "x", 3, "0")
        self.donor_y = add_entry(box, "y", 4, "0")
        self.donor_verified = tk.BooleanVar(value=True)
        ttk.Checkbutton(box, text="Verified", variable=self.donor_verified).grid(row=5, column=1, sticky="w")
        ttk.Button(box, text="Register donor", command=self.register_donor).grid(row=6, column=1, sticky="e")

    def build_receiver_form(self):
        box = ttk.LabelFrame(self.frame, text="Register receiver", padding=6)
        box.grid(row=0, column=1, sticky="nw")
        self.receiver_name = add_entry(box, "Name", 0)
        self.receiver_type = add_combo(box, "Type", 1, ["CHARITY", "INDIVIDUAL"], "INDIVIDUAL")
        self.receiver_area = add_entry(box, "Area", 2)
        self.receiver_x = add_entry(box, "x", 3, "0")
        self.receiver_y = add_entry(box, "y", 4, "0")
        self.receiver_areas = add_entry(box, "Wanted areas (a,b)", 5)
        self.receiver_types = add_entry(box, "Wanted food types (a,b)", 6)
        ttk.Button(box, text="Register receiver", command=self.register_receiver).grid(row=7, column=1, sticky="e")

    def register_donor(self):
        name = required_text(self.donor_name, "Name")
        business = required_text(self.donor_business, "Business name")
        area = required_text(self.donor_area, "Area")
        x = required_number(self.donor_x, "x")
        y = required_number(self.donor_y, "y")
        if None in (name, business, area, x, y):
            return
        verified = "1" if self.donor_verified.get() else "0"
        self.app.run_action("|".join(["REGISTER_DONOR", name, business, area, x, y, verified]))

    def register_receiver(self):
        name = required_text(self.receiver_name, "Name")
        area = required_text(self.receiver_area, "Area")
        x = required_number(self.receiver_x, "x")
        y = required_number(self.receiver_y, "y")
        if None in (name, area, x, y):
            return
        # Empty wish lists are allowed: they mean "anything".
        areas = self.receiver_areas.get().replace(" ", "")
        food_types = self.receiver_types.get().replace(" ", "")
        self.app.run_action("|".join(["REGISTER_RECEIVER", name, self.receiver_type.get(), area, x, y,
                                      areas, food_types]))

    def load_demo_data(self):
        for command_line in DEMO_DATA_COMMANDS:
            ok, message = self.app.run_action(command_line)
            if not ok:
                return

    def refresh(self):
        clear_table(self.table)
        ok, message, data_lines = self.app.send("LIST_USERS")
        for line in data_lines:
            fields = split_fields(line)
            if fields[0] == "DONOR":
                verified = "yes" if fields[5] == "1" else "no"
                self.table.insert("", "end", values=(fields[0], fields[1], fields[2], fields[3], fields[4], verified))
            else:
                self.table.insert("", "end", values=(fields[0], fields[1], fields[2], fields[3], fields[4], ""))
