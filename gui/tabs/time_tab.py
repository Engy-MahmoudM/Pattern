from tkinter import messagebox, ttk


class TimeTab(ttk.Frame):
    """Tab for simulated clock controls, pickup strategy selection, and impact summary."""

    def __init__(self, parent, client, refresh_callback):
        super().__init__(parent, padding=10)
        self.client = client
        self.refresh_all = refresh_callback
        self._build_clock_controls()
        self._build_strategy_controls()
        self._build_summary_table()

    def _build_clock_controls(self):
        box = ttk.LabelFrame(self, text="Simulated Clock", padding=8)
        box.pack(fill="x", pady=5)
        self.clock_label = ttk.Label(box, text="Clock: 0 min", font=("TkDefaultFont", 11, "bold"))
        self.clock_label.pack(side="left", padx=8)
        ttk.Button(box, text="+30 min", command=self._advance_30).pack(side="left", padx=4)
        ttk.Button(box, text="+2 hours", command=self._advance_120).pack(side="left", padx=4)
        ttk.Button(box, text="+6 hours", command=self._advance_360).pack(side="left", padx=4)

    def _build_strategy_controls(self):
        box = ttk.LabelFrame(self, text="Pickup Rule (Strategy)", padding=8)
        box.pack(fill="x", pady=5)
        ttk.Label(box, text="Active pickup rule:").pack(side="left", padx=6)
        self.strategy_combo = ttk.Combobox(
            box,
            values=["FIRST_COME", "CHARITY_FIRST", "CLOSEST_FIRST"],
            state="readonly",
            width=20,
        )
        self.strategy_combo.set("FIRST_COME")
        self.strategy_combo.bind("<<ComboboxSelected>>", self._on_strategy_selected)
        self.strategy_combo.pack(side="left", padx=6)

    def _build_summary_table(self):
        box = ttk.LabelFrame(self, text="Impact Summary", padding=8)
        box.pack(fill="both", expand=True, pady=5)
        cols = ("metric", "value")
        self.summary_tree = ttk.Treeview(box, columns=cols, show="headings", height=8)
        self.summary_tree.heading("metric", text="Metric")
        self.summary_tree.heading("value", text="Value")
        self.summary_tree.column("metric", width=240)
        self.summary_tree.column("value", width=160)
        self.summary_tree.pack(fill="both", expand=True)

    def _advance(self, minutes):
        ok, msg, _ = self.client.send(f"ADVANCE_TIME|{minutes}")
        if not ok:
            messagebox.showerror("Clock error", msg)
            return
        self.refresh_all()

    def _advance_30(self):
        self._advance(30)

    def _advance_120(self):
        self._advance(120)

    def _advance_360(self):
        self._advance(360)

    def _on_strategy_selected(self, _event):
        choice = self.strategy_combo.get()
        ok, msg, _ = self.client.send(f"SET_STRATEGY|{choice}")
        if not ok:
            messagebox.showerror("Strategy error", msg)
            return
        self.refresh_all()

    def refresh(self):
        ok_c, msg_c, _ = self.client.send("GET_CLOCK")
        if not ok_c:
            messagebox.showerror("Clock error", msg_c)
            return
        self.clock_label.config(text=f"Clock: {msg_c} min")

        for item in self.summary_tree.get_children():
            self.summary_tree.delete(item)
        ok_s, msg_s, lines = self.client.send("GET_SUMMARY")
        if not ok_s:
            messagebox.showerror("Summary error", msg_s)
            return
        for line in lines:
            parts = line.split("|")
            if parts[0] == "STAT" and len(parts) == 3:
                self.summary_tree.insert("", "end", values=(parts[1], parts[2]))
