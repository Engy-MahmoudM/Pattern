"""Time and rules tab: the simulated clock, the pickup rule and the impact summary."""
import tkinter as tk
from tkinter import ttk

from backend_client import split_fields
from tabs.form_helpers import clear_table, make_table

PICKUP_RULES = ["FIRST_COME", "CHARITY_FIRST", "CLOSEST_FIRST"]


class TimeTab:
    def __init__(self, notebook, app):
        self.app = app
        self.frame = ttk.Frame(notebook, padding=8)
        self.clock_text = tk.StringVar(value="Clock: 0 minutes")
        ttk.Label(self.frame, textvariable=self.clock_text, font=("Segoe UI", 14)).grid(
            row=0, column=0, sticky="w", pady=(0, 6))

        buttons = ttk.Frame(self.frame)
        buttons.grid(row=1, column=0, sticky="w")
        ttk.Button(buttons, text="+30 min", command=self.advance_30_minutes).pack(side="left", padx=2)
        ttk.Button(buttons, text="+2 hours", command=self.advance_2_hours).pack(side="left", padx=2)
        ttk.Button(buttons, text="+6 hours", command=self.advance_6_hours).pack(side="left", padx=2)

        rule_box = ttk.LabelFrame(self.frame, text="Pickup rule", padding=6)
        rule_box.grid(row=2, column=0, sticky="w", pady=10)
        self.rule = tk.StringVar(value="FIRST_COME")
        ttk.Combobox(rule_box, textvariable=self.rule, values=PICKUP_RULES, state="readonly",
                     width=18).pack(side="left")
        ttk.Button(rule_box, text="Use this rule", command=self.set_rule).pack(side="left", padx=6)

        ttk.Label(self.frame, text="Impact summary").grid(row=3, column=0, sticky="w")
        self.summary = make_table(self.frame, ("Name", "Value"), (260, 80), height=12)
        self.summary.grid(row=4, column=0, sticky="nsw")
        self.frame.rowconfigure(4, weight=1)

    # One small method per button keeps the code free of lambdas.
    def advance_30_minutes(self):
        self.advance(30)

    def advance_2_hours(self):
        self.advance(120)

    def advance_6_hours(self):
        self.advance(360)

    def advance(self, minutes):
        self.app.run_action("ADVANCE_TIME|" + str(minutes))

    def set_rule(self):
        self.app.run_action("SET_STRATEGY|" + self.rule.get())

    def refresh(self):
        ok, minutes, data_lines = self.app.send("GET_CLOCK")
        self.clock_text.set("Clock: " + minutes + " minutes")
        clear_table(self.summary)
        ok, message, data_lines = self.app.send("GET_SUMMARY")
        for line in data_lines:
            fields = split_fields(line)
            self.summary.insert("", "end", values=(fields[1], fields[2]))
