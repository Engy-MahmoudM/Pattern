"""Board tab: every post in a coloured table, with filters, actions and the post's history."""
import tkinter as tk
from tkinter import messagebox, ttk

from backend_client import split_fields
from tabs.form_helpers import add_combo, add_entry, clear_table, make_table

STATES = ["", "Live", "Reserved", "PickedUp", "Expired"]
FOOD_TYPES = ["", "cooked", "bakery", "packaged", "produce"]
# Treeview tag colours per post state (spec section 12).
STATE_COLOURS = {"Live": "#c8f0c8", "Reserved": "#ffd9a0", "PickedUp": "#c0d8ff", "Expired": "#d0d0d0"}


class BoardTab:
    def __init__(self, notebook, app):
        self.app = app
        self.selected_post_id = ""
        self.frame = ttk.Frame(notebook, padding=8)
        self.build_filters()
        columns = ("Id", "Title", "Type", "State", "Donor", "Area", "Minutes left", "Winner", "Urgent")
        self.table = make_table(self.frame, columns, (40, 170, 80, 80, 120, 90, 90, 120, 60), height=12)
        self.table.grid(row=1, column=0, sticky="nsew")
        for state_name in STATE_COLOURS:
            self.table.tag_configure(state_name, background=STATE_COLOURS[state_name])
        self.table.bind("<<TreeviewSelect>>", self.on_select)
        self.build_buttons()
        ttk.Label(self.frame, text="History of the selected post").grid(row=3, column=0, sticky="w")
        self.history = tk.Listbox(self.frame, height=7)
        self.history.grid(row=4, column=0, sticky="nsew")
        self.frame.rowconfigure(1, weight=1)
        self.frame.columnconfigure(0, weight=1)

    def build_filters(self):
        box = ttk.LabelFrame(self.frame, text="Filters (empty = any)", padding=4)
        box.grid(row=0, column=0, sticky="we", pady=(0, 6))
        self.state_filter = add_combo(box, "State", 0, STATES)
        self.area_filter = add_entry(box, "Area", 1)
        self.type_filter = add_combo(box, "Type", 2, FOOD_TYPES)
        ttk.Button(box, text="Apply filters", command=self.refresh).grid(row=0, column=2, padx=8)

    def build_buttons(self):
        row = ttk.Frame(self.frame)
        row.grid(row=2, column=0, sticky="w", pady=6)
        ttk.Button(row, text="Resolve claims", command=self.resolve_claims).pack(side="left", padx=2)
        ttk.Button(row, text="Cancel claim", command=self.cancel_claim).pack(side="left", padx=2)
        ttk.Button(row, text="Confirm pickup", command=self.confirm_pickup).pack(side="left", padx=2)
        ttk.Button(row, text="Undo", command=self.undo).pack(side="left", padx=2)   # Tier 2 (Command)
        # Tier 2 (Decorator): tick options, then wrap the selected post's pickup with them.
        self.delivery = tk.BooleanVar(value=False)
        self.refrigerated = tk.BooleanVar(value=False)
        ttk.Checkbutton(row, text="Delivery", variable=self.delivery).pack(side="left", padx=(16, 2))
        ttk.Checkbutton(row, text="Refrigerated", variable=self.refrigerated).pack(side="left", padx=2)
        ttk.Button(row, text="Add options", command=self.add_options).pack(side="left", padx=2)

    def selected_id(self):
        """The id of the selected post, or "" (after a message) when nothing is selected."""
        if self.selected_post_id == "":
            messagebox.showerror("SecondServing", "Select a post first")
        return self.selected_post_id

    def resolve_claims(self):
        post_id = self.selected_id()
        if post_id == "":
            return
        ok, winner_id = self.app.run_action("RESOLVE_CLAIMS|" + post_id)
        if ok:
            messagebox.showinfo("SecondServing", "Post #" + post_id + " reserved for receiver #" + winner_id)

    def cancel_claim(self):
        post_id = self.selected_id()
        if post_id != "":
            self.app.run_action("CANCEL_CLAIM|" + post_id)

    def confirm_pickup(self):
        post_id = self.selected_id()
        if post_id != "":
            self.app.run_action("CONFIRM_PICKUP|" + post_id)

    def undo(self):
        """Undoes the newest resolve or cancel (any post); the backend refuses if it is too late."""
        self.app.run_action("UNDO")

    def add_options(self):
        post_id = self.selected_id()
        if post_id == "":
            return
        if not self.delivery.get() and not self.refrigerated.get():
            messagebox.showerror("SecondServing", "Tick Delivery and/or Refrigerated first")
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
            return
        ok, message, data_lines = self.app.send("GET_HISTORY|" + self.selected_post_id)
        for line in data_lines:
            self.history.insert("end", line[len("LINE|"):])

    def refresh(self):
        clear_table(self.table)
        command_line = "|".join(["LIST_POSTS", self.state_filter.get(), self.area_filter.get().strip(),
                                 self.type_filter.get()])
        ok, message, data_lines = self.app.send(command_line)
        if not ok:
            messagebox.showerror("SecondServing", message)
            return
        for line in data_lines:
            fields = split_fields(line)
            urgent = "yes" if fields[9] == "1" else ""
            row_id = self.table.insert("", "end", values=(fields[1], fields[2], fields[3], fields[4], fields[5],
                                                          fields[6], fields[7], fields[8], urgent),
                                       tags=(fields[4],))
            if fields[1] == self.selected_post_id:
                self.table.selection_set(row_id)   # keep the user's selection after a refresh
        self.show_history()
