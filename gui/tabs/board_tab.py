import tkinter as tk
from tkinter import messagebox, ttk


class BoardTab(ttk.Frame):
    """Tab showing all posts, filters, claim/pickup actions, and post history."""

    def __init__(self, parent, client, refresh_callback):
        super().__init__(parent, padding=10)
        self.client = client
        self.refresh_all = refresh_callback
        self._build_filters()
        self._build_table()
        self._build_actions()
        self._build_history()

    def _build_filters(self):
        bar = ttk.Frame(self)
        bar.pack(fill="x", pady=4)
        ttk.Label(bar, text="State:").pack(side="left", padx=4)
        self.state_filter = ttk.Combobox(
            bar, values=["", "Live", "Reserved", "PickedUp", "Expired"], width=12, state="readonly"
        )
        self.state_filter.set("")
        self.state_filter.pack(side="left", padx=4)

        ttk.Label(bar, text="Area:").pack(side="left", padx=4)
        self.area_filter = ttk.Entry(bar, width=14)
        self.area_filter.pack(side="left", padx=4)

        ttk.Label(bar, text="Type:").pack(side="left", padx=4)
        self.type_filter = ttk.Combobox(
            bar, values=["", "cooked", "bakery", "packaged", "produce"], width=12, state="readonly"
        )
        self.type_filter.set("")
        self.type_filter.pack(side="left", padx=4)

        ttk.Button(bar, text="Apply Filter", command=self.refresh).pack(side="left", padx=6)

    def _build_table(self):
        cols = ("id", "title", "type", "state", "donor", "area", "left", "winner", "urgent")
        self.tree = ttk.Treeview(self, columns=cols, show="headings", height=9)
        headers = ["ID", "Title", "Type", "State", "Donor", "Area", "Min Left", "Winner", "Urgent"]
        widths = [45, 150, 80, 85, 115, 90, 70, 115, 60]
        for col, head, w in zip(cols, headers, widths):
            self.tree.heading(col, text=head)
            self.tree.column(col, width=w)
        self.tree.tag_configure("Live", foreground="green")
        self.tree.tag_configure("Reserved", foreground="darkorange")
        self.tree.tag_configure("PickedUp", foreground="blue")
        self.tree.tag_configure("Expired", foreground="gray")
        self.tree.bind("<<TreeviewSelect>>", self._on_select)
        self.tree.pack(fill="both", expand=True, pady=4)

    def _build_actions(self):
        bar = ttk.Frame(self)
        bar.pack(fill="x", pady=4)
        ttk.Button(bar, text="Resolve claims", command=self._resolve).pack(side="left", padx=4)
        ttk.Button(bar, text="Cancel claim", command=self._cancel).pack(side="left", padx=4)
        ttk.Button(bar, text="Confirm pickup", command=self._pickup).pack(side="left", padx=4)
        ttk.Button(bar, text="Undo", command=self._undo).pack(side="left", padx=4)
        self.delivery_var = tk.BooleanVar(value=False)
        self.fridge_var = tk.BooleanVar(value=False)
        ttk.Checkbutton(bar, text="Delivery", variable=self.delivery_var).pack(side="left", padx=4)
        ttk.Checkbutton(bar, text="Refrigerated", variable=self.fridge_var).pack(side="left", padx=4)
        ttk.Button(bar, text="Apply options", command=self._apply_options).pack(side="left", padx=4)

    def _build_history(self):
        box = ttk.LabelFrame(self, text="Selected Post History", padding=6)
        box.pack(fill="x", pady=4)
        self.history_list = tk.Listbox(box, height=5)
        self.history_list.pack(fill="x")

    def _selected_post_id(self):
        selected = self.tree.selection()
        if not selected:
            messagebox.showerror("Selection error", "Please select a post first.")
            return None
        values = self.tree.item(selected[0], "values")
        return values[0]

    def _run_post_action(self, command_prefix):
        post_id = self._selected_post_id()
        if post_id is None:
            return
        ok, msg, _ = self.client.send(f"{command_prefix}|{post_id}")
        if not ok:
            messagebox.showerror("Action failed", msg)
            return
        self.refresh_all()

    def _resolve(self):
        self._run_post_action("RESOLVE_CLAIMS")

    def _cancel(self):
        self._run_post_action("CANCEL_CLAIM")

    def _pickup(self):
        self._run_post_action("CONFIRM_PICKUP")

    def _undo(self):
        ok, msg, _ = self.client.send("UNDO")
        if not ok:
            messagebox.showerror("Undo failed", msg)
            return
        self.refresh_all()

    def _apply_options(self):
        post_id = self._selected_post_id()
        if post_id is None:
            return
        if not self.delivery_var.get() and not self.fridge_var.get():
            messagebox.showerror("Option error", "Select Delivery or Refrigerated first.")
            return
        if self.delivery_var.get():
            ok, msg, _ = self.client.send(f"ADD_OPTION|{post_id}|DELIVERY")
            if not ok:
                messagebox.showerror("Option failed", msg)
                return
        if self.fridge_var.get():
            ok, msg, _ = self.client.send(f"ADD_OPTION|{post_id}|REFRIGERATED")
            if not ok:
                messagebox.showerror("Option failed", msg)
                return
        self.refresh_all()

    def _on_select(self, _event):
        self._load_selected_history()

    def _load_selected_history(self):
        self.history_list.delete(0, tk.END)
        selected = self.tree.selection()
        if not selected:
            return
        post_id = self.tree.item(selected[0], "values")[0]
        ok, msg, lines = self.client.send(f"GET_HISTORY|{post_id}")
        if not ok:
            messagebox.showerror("History error", msg)
            return
        for line in lines:
            if line.startswith("LINE|"):
                self.history_list.insert(tk.END, line[5:])

    def refresh(self):
        prev_id = None
        selected = self.tree.selection()
        if selected:
            prev_id = self.tree.item(selected[0], "values")[0]
        for item in self.tree.get_children():
            self.tree.delete(item)
        state_f = self.state_filter.get().strip()
        area_f = self.area_filter.get().strip()
        type_f = self.type_filter.get().strip()
        ok, msg, lines = self.client.send(f"LIST_POSTS|{state_f}|{area_f}|{type_f}")
        if not ok:
            messagebox.showerror("Board error", msg)
            return
        for line in lines:
            parts = line.split("|")
            if parts[0] == "POST" and len(parts) == 10:
                urgent = "Yes" if parts[9] == "1" else "No"
                state_name = parts[4]
                vals = (
                    parts[1], parts[2], parts[3], state_name, parts[5],
                    parts[6], parts[7], parts[8], urgent,
                )
                row_id = self.tree.insert("", "end", values=vals, tags=(state_name,))
                if prev_id is not None and parts[1] == prev_id:
                    self.tree.selection_set(row_id)
        self._load_selected_history()
