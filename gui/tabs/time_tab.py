import tkinter as tk
from tkinter import ttk

from backend_client import split_fields
from tabs.form_helpers import clear_table, format_clock, make_card, make_page, make_table
from theme import ACCENT, CARD, FONT, INK, MUTED

PICKUP_RULES = [("FIRST_COME", "First come"), ("CHARITY_FIRST", "Charity first"), ("CLOSEST_FIRST", "Closest first")]
TILES = [("mealsSaved", "Meals saved"), ("posts", "Posts"), ("live", "Live"), ("reserved", "Reserved"),
         ("pickedUp", "Picked up"), ("expired", "Expired")]


class TimeTab:
    def __init__(self, parent, app):
        self.app = app
        self.frame, header = make_page(parent, "Time and rules",
                                       "Move the clock forward, choose who wins a claim, and see the impact.")
        top = ttk.Frame(self.frame)
        top.grid(row=1, column=0, sticky="we")
        top.columnconfigure(0, weight=1, uniform="top")
        top.columnconfigure(1, weight=1, uniform="top")
        self.build_clock(top)
        self.build_rule(top)
        self.build_tiles()
        card, body = make_card(self.frame, "Details")
        card.grid(row=3, column=0, sticky="nsew", pady=(18, 0))
        self.summary = make_table(body, ("Name", "Value"), (320, 100), height=3)
        self.summary.pack(fill="both", expand=True)
        self.frame.rowconfigure(3, weight=1)

    def build_clock(self, top):
        card, box = make_card(top, "Clock")
        card.grid(row=0, column=0, sticky="nsew", padx=(0, 9))
        self.clock_text = tk.StringVar(value="00:00")
        tk.Label(box, textvariable=self.clock_text, bg=CARD, fg=INK, font=FONT["big"]).pack(anchor="w")
        self.minutes_text = tk.StringVar(value="0 minutes since start")
        ttk.Label(box, textvariable=self.minutes_text, style="CardMuted.TLabel").pack(anchor="w")
        buttons = ttk.Frame(box, style="Card.TFrame")
        buttons.pack(anchor="w", pady=(16, 0))
        ttk.Button(buttons, text="+30 min", command=self.advance_30_minutes).pack(side="left")
        ttk.Button(buttons, text="+2 hours", command=self.advance_2_hours).pack(side="left", padx=(8, 0))
        ttk.Button(buttons, text="+6 hours", command=self.advance_6_hours).pack(side="left", padx=(8, 0))

    def build_rule(self, top):
        card, box = make_card(top, "Pickup rule")
        card.grid(row=0, column=1, sticky="nsew", padx=(9, 0))
        ttk.Label(box, text="Decides which receiver wins when several claim the same post.",
                  style="CardMuted.TLabel", wraplength=360, justify="left").pack(anchor="w")
        segments = ttk.Frame(box, style="Card.TFrame")
        segments.pack(anchor="w", pady=(16, 0))
        self.rule = tk.StringVar(value="FIRST_COME")
        for name, text in PICKUP_RULES:
            ttk.Radiobutton(segments, text=text, value=name, variable=self.rule,
                            style="Segment.Toolbutton").pack(side="left")
        ttk.Button(box, text="Use this rule", style="Accent.TButton", command=self.set_rule).pack(
            anchor="w", pady=(16, 0))

    def build_tiles(self):
        card, box = make_card(self.frame)
        card.grid(row=2, column=0, sticky="we", pady=(18, 0))
        self.tile_values = {}
        for index in range(len(TILES)):
            name, text = TILES[index]
            box.columnconfigure(index, weight=1, uniform="tile")
            value = tk.StringVar(value="0")
            colour = ACCENT if name == "mealsSaved" else INK
            tk.Label(box, textvariable=value, bg=CARD, fg=colour, font=FONT["stat"]).grid(
                row=0, column=index, sticky="w")
            tk.Label(box, text=text.upper(), bg=CARD, fg=MUTED, font=FONT["label"]).grid(
                row=1, column=index, sticky="w")
            self.tile_values[name] = value

    def advance_30_minutes(self):
        self.advance(30)

    def advance_2_hours(self):
        self.advance(120)

    def advance_6_hours(self):
        self.advance(360)

    def advance(self, minutes):
        ok, now = self.app.run_action("ADVANCE_TIME|" + str(minutes))
        if ok:
            self.app.notify("Clock moved forward to " + format_clock(now))

    def set_rule(self):
        ok, message = self.app.run_action("SET_STRATEGY|" + self.rule.get())
        if ok:
            self.app.notify("Pickup rule is now " + self.rule.get())

    def refresh(self):
        ok, minutes, data_lines = self.app.send("GET_CLOCK")
        self.clock_text.set(format_clock(minutes))
        self.minutes_text.set(minutes + " minutes since start")
        clear_table(self.summary)
        ok, message, data_lines = self.app.send("GET_SUMMARY")
        for line in data_lines:
            fields = split_fields(line)
            if fields[1] in self.tile_values:
                self.tile_values[fields[1]].set(fields[2])
            else:
                self.summary.insert("", "end", values=(fields[1], fields[2]))
