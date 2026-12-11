import tkinter as tk
from tkinter import messagebox, ttk

from backend_client import split_fields
from tabs.form_helpers import (APP_NAME, add_combo, add_entry, clear_table, make_card, make_list, make_page,
                               make_table)
from theme import FONT, MUTED, PAPER, STATE_COLOURS, STATE_DOTS

STATES = ["", "Live", "Reserved", "PickedUp", "Expired"]
FOOD_TYPES = ["", "cooked", "bakery", "packaged", "produce"]


class BoardTab:
    def __init__(self, parent, app):
        self.app = app
        self.selected_post_id = ""
        self.frame, header = make_page(parent, "Board", "Every post, and where it stands right now.")
        self.build_legend(header)
        self.build_filters()

        card, body = make_card(self.frame)
        card.grid(row=2, column=0, sticky="nsew", pady=(18, 0))
        columns = ("Id", "Title", "Type", "State", "Donor", "Area", "Minutes left", "Winner", "Urgent")
        self.table = make_table(body, columns, (40, 150, 75, 85, 110, 80, 95, 115, 65), height=6)
        self.table.pack(fill="both", expand=True)
        for state_name in STATE_COLOURS:
            self.table.tag_configure(state_name, background=STATE_COLOURS[state_name])
        self.table.tag_configure("Expired", foreground=MUTED)
        self.table.bind("<<TreeviewSelect>>", self.on_select)
        self.build_buttons(body)

        card, body = make_card(self.frame, "History of the selected post")
        card.grid(row=3, column=0, sticky="nsew", pady=(18, 0))
        self.history = make_list(body, 3)
        self.history.pack(fill="both", expand=True)
        self.frame.rowconfigure(2, weight=3)
        self.frame.rowconfigure(3, weight=1)

    def build_legend(self, header):
        legend = ttk.Frame(header)
        legend.grid(row=0, column=1, rowspan=2, sticky="e")
        for state_name in STATE_DOTS:
            tk.Label(legend, text="●", bg=PAPER, fg=STATE_DOTS[state_name], font=FONT["body"]).pack(
                side="left", padx=(14, 4))
            ttk.Label(legend, text=state_name, style="Muted.TLabel").pack(side="left")

    def build_filters(self):
        card, box = make_card(self.frame)
        card.grid(row=1, column=0, sticky="we")
        for column in range(3):
            box.columnconfigure(column, weight=1, uniform="filter")
        self.state_filter, combo = add_combo(box, "State (empty = any)", 0, STATES)
        self.area_filter = add_entry(box, "Area (empty = any)", 0, column=1)
        self.type_filter, combo = add_combo(box, "Type (empty = any)", 0, FOOD_TYPES, column=2)
        ttk.Button(box, text="Apply filters", command=self.refresh).grid(row=1, column=3, sticky="e")

    def build_buttons(self, body):
        row = ttk.Frame(body, style="Card.TFrame")
        row.pack(fill="x", pady=(14, 0))
        ttk.Button(row, text="Resolve claims", style="Accent.TButton", command=self.resolve_claims).pack(
            side="left")
        ttk.Button(row, text="Cancel claim", command=self.cancel_claim).pack(side="left", padx=(8, 0))
        ttk.Button(row, text="Confirm pickup", command=self.confirm_pickup).pack(side="left", padx=(8, 0))
        ttk.Button(row, text="Undo", command=self.undo).pack(side="left", padx=(8, 0))
        self.delivery = tk.BooleanVar(value=False)
        self.refrigerated = tk.BooleanVar(value=False)
        ttk.Button(row, text="Add options", command=self.add_options).pack(side="right")
        ttk.Checkbutton(row, text="Refrigerated", variable=self.refrigerated).pack(side="right", padx=(0, 14))
        ttk.Checkbutton(row, text="Delivery", variable=self.delivery).pack(side="right", padx=(0, 14))

    def selected_id(self):
        if self.selected_post_id == "":
            messagebox.showerror(APP_NAME, "Select a post first")
        return self.selected_post_id

    def resolve_claims(self):
        post_id = self.selected_id()
        if post_id == "":
            return
        ok, winner_id = self.app.run_action("RESOLVE_CLAIMS|" + post_id)
        if ok:
            self.app.notify("Post #" + post_id + " reserved for receiver #" + winner_id)

    def cancel_claim(self):
        post_id = self.selected_id()
        if post_id != "":
            self.app.run_action("CANCEL_CLAIM|" + post_id)

    def confirm_pickup(self):
        post_id = self.selected_id()
        if post_id != "":
            self.app.run_action("CONFIRM_PICKUP|" + post_id)

    def undo(self):
        self.app.run_action("UNDO")

    def add_options(self):
        post_id = self.selected_id()
        if post_id == "":
            return
        if not self.delivery.get() and not self.refrigerated.get():
            messagebox.showerror(APP_NAME, "Tick Delivery and/or Refrigerated first")
            return
        if self.delivery.get():
            ok, message = self.app.run_action("ADD_OPTION|" + post_id + "|DELIVERY")
            if not ok:
                return
        if self.refrigerated.get():
            self.app.run_action("ADD_OPTION|" + post_id + "|REFRIGERATED")
        self.delivery.set(False)
        self.refrigerated.set(False)

    def on_select(self, event):
        selection = self.table.selection()
        if len(selection) == 0:
            return
        self.selected_post_id = self.table.item(selection[0], "values")[0]
        self.show_history()

    def show_history(self):
        self.history.delete(0, "end")
        if self.selected_post_id == "":
            self.history.insert("end", "  Select a post to see everything that happened to it.")
            self.history.itemconfigure(0, foreground=MUTED)
            return
        ok, message, data_lines = self.app.send("GET_HISTORY|" + self.selected_post_id)
        for line in data_lines:
            self.history.insert("end", "  " + line[len("LINE|"):])

    def refresh(self):
        clear_table(self.table)
        command_line = "|".join(["LIST_POSTS", self.state_filter.get(), self.area_filter.get().strip(),
                                 self.type_filter.get()])
        ok, message, data_lines = self.app.send(command_line)
        if not ok:
            messagebox.showerror(APP_NAME, message)
            return
        for line in data_lines:
            fields = split_fields(line)
            urgent = "urgent" if fields[9] == "1" else ""
            row_id = self.table.insert("", "end", values=(fields[1], fields[2], fields[3], fields[4], fields[5],
                                                          fields[6], fields[7], fields[8], urgent),
                                       tags=(fields[4],))
            if fields[1] == self.selected_post_id:
                self.table.selection_set(row_id)
        self.show_history()
