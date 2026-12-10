import tkinter as tk
from tkinter import messagebox, ttk


class DonorTab(ttk.Frame):
    """Tab for donors to submit new surplus food posts."""

    def __init__(self, parent, client, refresh_callback):
        super().__init__(parent, padding=10)
        self.client = client
        self.refresh_all = refresh_callback
        self.donor_ids = {}
        self._build_form()

    def _build_form(self):
        box = ttk.LabelFrame(self, text="Create Surplus Food Post", padding=10)
        box.pack(fill="x", pady=6)

        ttk.Label(box, text="Donor:").grid(row=0, column=0, sticky="e", padx=6, pady=4)
        self.donor_combo = ttk.Combobox(box, state="readonly", width=28)
        self.donor_combo.grid(row=0, column=1, sticky="w", padx=6, pady=4)

        ttk.Label(box, text="Food type:").grid(row=1, column=0, sticky="e", padx=6, pady=4)
        self.type_combo = ttk.Combobox(
            box, values=["cooked", "bakery", "packaged", "produce"], state="readonly", width=28
        )
        self.type_combo.set("bakery")
        self.type_combo.grid(row=1, column=1, sticky="w", padx=6, pady=4)

        self.title_entry = self._add_row(box, "Title:", 2)
        self.qty_entry = self._add_row(box, "Quantity:", 3)
        self.unit_entry = self._add_row(box, "Unit:", 4)
        self.expiry_entry = self._add_row(box, "Minutes until expiry:", 5)
        self.allergens_entry = self._add_row(box, "Allergens (comma-separated):", 6)

        self.fridge_var = tk.BooleanVar(value=False)
        ttk.Checkbutton(box, text="Requires fridge", variable=self.fridge_var).grid(
            row=7, column=1, sticky="w", padx=6, pady=4
        )
        ttk.Button(box, text="Post food", command=self._submit_post).grid(
            row=8, column=1, sticky="w", padx=6, pady=8
        )
        self.status_label = ttk.Label(self, text="")
        self.status_label.pack(anchor="w", padx=6, pady=4)

    def _add_row(self, parent, label, row):
        ttk.Label(parent, text=label).grid(row=row, column=0, sticky="e", padx=6, pady=4)
        entry = ttk.Entry(parent, width=31)
        entry.grid(row=row, column=1, sticky="w", padx=6, pady=4)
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

    def _submit_post(self):
        selected = self.donor_combo.get()
        if selected not in self.donor_ids:
            messagebox.showerror("Input error", "Please select a donor.")
            return
        donor_id = self.donor_ids[selected]
        title = self._require_text(self.title_entry.get(), "Title")
        qty = self._require_int(self.qty_entry.get(), "Quantity")
        unit = self._require_text(self.unit_entry.get(), "Unit")
        mins = self._require_int(self.expiry_entry.get(), "Minutes until expiry")
        if None in (title, qty, unit, mins):
            return
        allergens = self.allergens_entry.get().strip()
        fridge = "1" if self.fridge_var.get() else "0"
        ftype = self.type_combo.get()
        cmd = f"POST_FOOD|{donor_id}|{ftype}|{title}|{qty}|{unit}|{mins}|{allergens}|{fridge}"
        ok, msg, _ = self.client.send(cmd)
        if not ok:
            messagebox.showerror("Safety rejection", msg)
            return
        self.status_label.config(text=f"Created post #{msg} (Live).")
        self.refresh_all()

    def refresh(self):
        ok, msg, lines = self.client.send("LIST_USERS")
        if not ok:
            messagebox.showerror("Donor refresh error", msg)
            return
        previous = self.donor_combo.get()
        self.donor_ids = {}
        labels = []
        for line in lines:
            parts = line.split("|")
            if parts[0] == "DONOR" and len(parts) == 6:
                label = f"{parts[1]}: {parts[2]} ({parts[4]})"
                self.donor_ids[label] = parts[1]
                labels.append(label)
        self.donor_combo["values"] = labels
        if previous in labels:
            self.donor_combo.set(previous)
        elif labels:
            self.donor_combo.set(labels[0])
        else:
            self.donor_combo.set("")
