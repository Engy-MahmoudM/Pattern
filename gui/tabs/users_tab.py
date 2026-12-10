import tkinter as tk
from tkinter import messagebox, ttk


class UsersTab(ttk.Frame):
    """Tab for registering donors and receivers, loading demo data, and listing users."""

    def __init__(self, parent, client, refresh_callback):
        super().__init__(parent, padding=10)
        self.client = client
        self.refresh_all = refresh_callback
        self._build_donor_form()
        self._build_receiver_form()
        self._build_user_table()

    def _build_donor_form(self):
        box = ttk.LabelFrame(self, text="Register Donor", padding=8)
        box.pack(fill="x", pady=4)
        self.d_name = self._add_field(box, "Name:", 0, 0)
        self.d_biz = self._add_field(box, "Business:", 0, 2)
        self.d_area = self._add_field(box, "Area:", 0, 4)
        self.d_x = self._add_field(box, "X:", 1, 0, width=8)
        self.d_y = self._add_field(box, "Y:", 1, 2, width=8)
        self.d_verified = tk.BooleanVar(value=True)
        ttk.Checkbutton(box, text="Verified", variable=self.d_verified).grid(
            row=1, column=4, sticky="w", padx=4
        )
        ttk.Button(box, text="Add Donor", command=self._submit_donor).grid(
            row=1, column=5, padx=6
        )

    def _build_receiver_form(self):
        box = ttk.LabelFrame(self, text="Register Receiver", padding=8)
        box.pack(fill="x", pady=4)
        self.r_name = self._add_field(box, "Name:", 0, 0)
        ttk.Label(box, text="Type:").grid(row=0, column=2, sticky="e", padx=4)
        self.r_type = ttk.Combobox(
            box, values=["CHARITY", "INDIVIDUAL"], state="readonly", width=12
        )
        self.r_type.set("CHARITY")
        self.r_type.grid(row=0, column=3, sticky="w", padx=4)
        self.r_area = self._add_field(box, "Area:", 0, 4)
        self.r_x = self._add_field(box, "X:", 1, 0, width=8)
        self.r_y = self._add_field(box, "Y:", 1, 2, width=8)
        self.r_areas = self._add_field(box, "Wanted areas:", 2, 0)
        self.r_types = self._add_field(box, "Wanted types:", 2, 2)
        ttk.Button(box, text="Add Receiver", command=self._submit_receiver).grid(
            row=2, column=5, padx=6
        )

    def _build_user_table(self):
        bar = ttk.Frame(self)
        bar.pack(fill="x", pady=6)
        ttk.Button(bar, text="Load demo data", command=self._load_demo_data).pack(
            side="left"
        )
        cols = ("kind", "id", "name", "detail", "area", "extra")
        self.tree = ttk.Treeview(self, columns=cols, show="headings", height=10)
        for col, label in zip(
            cols, ["Role", "ID", "Name", "Business / Type", "Area", "Verified"]
        ):
            self.tree.heading(col, text=label)
            self.tree.column(col, width=110)
        self.tree.pack(fill="both", expand=True)

    def _add_field(self, parent, label, row, col, width=16):
        ttk.Label(parent, text=label).grid(row=row, column=col, sticky="e", padx=4, pady=2)
        entry = ttk.Entry(parent, width=width)
        entry.grid(row=row, column=col + 1, sticky="w", padx=4, pady=2)
        return entry

    def _require_text(self, value, label):
        if value.strip() == "":
            messagebox.showerror("Input error", f"{label} cannot be empty.")
            return None
        return value.strip()

    def _require_int(self, value, label):
        try:
            return int(value.strip())
        except ValueError:
            messagebox.showerror("Input error", f"{label} must be a number.")
            return None

    def _submit_donor(self):
        name = self._require_text(self.d_name.get(), "Donor name")
        biz = self._require_text(self.d_biz.get(), "Business")
        area = self._require_text(self.d_area.get(), "Area")
        x = self._require_int(self.d_x.get(), "X")
        y = self._require_int(self.d_y.get(), "Y")
        if None in (name, biz, area, x, y):
            return
        ver = "1" if self.d_verified.get() else "0"
        ok, msg, _ = self.client.send(f"REGISTER_DONOR|{name}|{biz}|{area}|{x}|{y}|{ver}")
        if not ok:
            messagebox.showerror("Backend error", msg)
            return
        self.refresh_all()

    def _submit_receiver(self):
        name = self._require_text(self.r_name.get(), "Receiver name")
        area = self._require_text(self.r_area.get(), "Area")
        x = self._require_int(self.r_x.get(), "X")
        y = self._require_int(self.r_y.get(), "Y")
        if None in (name, area, x, y):
            return
        areas = self.r_areas.get().strip()
        types = self.r_types.get().strip()
        rtype = self.r_type.get()
        cmd = f"REGISTER_RECEIVER|{name}|{rtype}|{area}|{x}|{y}|{areas}|{types}"
        ok, msg, _ = self.client.send(cmd)
        if not ok:
            messagebox.showerror("Backend error", msg)
            return
        self.refresh_all()

    def _load_demo_data(self):
        commands = [
            "REGISTER_DONOR|Cairo Bakery|Cairo Bakery Ltd|Maadi|0|0|1",
            "REGISTER_DONOR|Nile Hotel|Nile Hotel Cairo|Zamalek|10|10|1",
            "REGISTER_RECEIVER|Hope Charity|CHARITY|Maadi|12|12|Maadi|cooked,bakery",
            "REGISTER_RECEIVER|Maadi Shelter|CHARITY|Maadi|2|1|Maadi|cooked,bakery",
            "REGISTER_RECEIVER|Omar|INDIVIDUAL|Maadi|5|5|Maadi|cooked",
            "REGISTER_RECEIVER|Nadia|INDIVIDUAL|Zamalek|11|11|Zamalek|bakery,produce",
        ]
        for cmd in commands:
            ok, msg, _ = self.client.send(cmd)
            if not ok:
                messagebox.showerror("Demo data error", msg)
                return
        self.refresh_all()

    def refresh(self):
        for item in self.tree.get_children():
            self.tree.delete(item)
        ok, msg, lines = self.client.send("LIST_USERS")
        if not ok:
            messagebox.showerror("Error", msg)
            return
        for line in lines:
            parts = line.split("|")
            if parts[0] == "DONOR" and len(parts) == 6:
                ver = "Yes" if parts[5] == "1" else "No"
                self.tree.insert("", "end", values=("Donor", parts[1], parts[2], parts[3], parts[4], ver))
            elif parts[0] == "RECEIVER" and len(parts) == 5:
                self.tree.insert("", "end", values=("Receiver", parts[1], parts[2], parts[3], parts[4], "-"))
