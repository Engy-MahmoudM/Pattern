import tkinter as tk
from tkinter import messagebox, ttk


class ReceiverTab(ttk.Frame):
    """Tab for receivers to view their alert inbox and request claims on Live posts."""

    def __init__(self, parent, client, refresh_callback):
        super().__init__(parent, padding=10)
        self.client = client
        self.refresh_all = refresh_callback
        self.receiver_ids = {}
        self._build_selector()
        self._build_inbox()
        self._build_live_posts()

    def _build_selector(self):
        bar = ttk.Frame(self)
        bar.pack(fill="x", pady=4)
        ttk.Label(bar, text="Receiver:").pack(side="left", padx=4)
        self.receiver_combo = ttk.Combobox(bar, state="readonly", width=30)
        self.receiver_combo.bind("<<ComboboxSelected>>", self._on_receiver_changed)
        self.receiver_combo.pack(side="left", padx=4)

        ttk.Label(bar, text="Channel:").pack(side="left", padx=8)
        self.channel_combo = ttk.Combobox(
            bar, values=["SMS", "WHATSAPP", "EMAIL"], state="readonly", width=12
        )
        self.channel_combo.set("SMS")
        self.channel_combo.bind("<<ComboboxSelected>>", self._on_channel_changed)
        self.channel_combo.pack(side="left", padx=4)

    def _build_inbox(self):
        box = ttk.LabelFrame(self, text="Receiver Inbox", padding=6)
        box.pack(fill="x", pady=4)
        self.inbox_list = tk.Listbox(box, height=6)
        self.inbox_list.pack(fill="x")

    def _build_live_posts(self):
        box = ttk.LabelFrame(self, text="Live Surplus Posts", padding=6)
        box.pack(fill="both", expand=True, pady=4)
        cols = ("id", "title", "type", "donor", "area", "left", "urgent")
        self.tree = ttk.Treeview(box, columns=cols, show="headings", height=8)
        for col, head, w in zip(
            cols,
            ["ID", "Title", "Type", "Donor", "Area", "Min Left", "Urgent"],
            [45, 180, 80, 130, 100, 75, 65],
        ):
            self.tree.heading(col, text=head)
            self.tree.column(col, width=w)
        self.tree.pack(fill="both", expand=True)
        ttk.Button(box, text="Request claim", command=self._request_claim).pack(
            anchor="w", pady=6
        )

    def _on_receiver_changed(self, _event):
        self._refresh_inbox()

    def _on_channel_changed(self, _event):
        selected = self.receiver_combo.get()
        if selected not in self.receiver_ids:
            return
        receiver_id = self.receiver_ids[selected]
        channel = self.channel_combo.get()
        ok, msg, _ = self.client.send(f"SET_CHANNEL|{receiver_id}|{channel}")
        if not ok:
            messagebox.showerror("Channel error", msg)
            return
        self.refresh_all()

    def _request_claim(self):
        selected_receiver = self.receiver_combo.get()
        if selected_receiver not in self.receiver_ids:
            messagebox.showerror("Selection error", "Please select a receiver.")
            return
        selected_post = self.tree.selection()
        if not selected_post:
            messagebox.showerror("Selection error", "Please select a Live post.")
            return
        post_id = self.tree.item(selected_post[0], "values")[0]
        receiver_id = self.receiver_ids[selected_receiver]
        ok, msg, _ = self.client.send(f"REQUEST_CLAIM|{post_id}|{receiver_id}")
        if not ok:
            messagebox.showerror("Claim error", msg)
            return
        self.refresh_all()

    def _refresh_inbox(self):
        self.inbox_list.delete(0, tk.END)
        selected = self.receiver_combo.get()
        if selected not in self.receiver_ids:
            return
        receiver_id = self.receiver_ids[selected]
        ok, msg, lines = self.client.send(f"GET_INBOX|{receiver_id}")
        if not ok:
            messagebox.showerror("Inbox error", msg)
            return
        for line in lines:
            if line.startswith("MSG|"):
                self.inbox_list.insert(tk.END, line[4:])

    def refresh(self):
        ok, msg, user_lines = self.client.send("LIST_USERS")
        if not ok:
            messagebox.showerror("Receiver refresh error", msg)
            return
        previous = self.receiver_combo.get()
        self.receiver_ids = {}
        labels = []
        for line in user_lines:
            parts = line.split("|")
            if parts[0] == "RECEIVER" and len(parts) == 5:
                label = f"{parts[1]}: {parts[2]} ({parts[3]}, {parts[4]})"
                self.receiver_ids[label] = parts[1]
                labels.append(label)
        self.receiver_combo["values"] = labels
        if previous in labels:
            self.receiver_combo.set(previous)
        elif labels:
            self.receiver_combo.set(labels[0])
        else:
            self.receiver_combo.set("")

        self._refresh_inbox()

        for item in self.tree.get_children():
            self.tree.delete(item)
        ok_p, msg_p, post_lines = self.client.send("LIST_POSTS|Live||")
        if not ok_p:
            messagebox.showerror("Live posts error", msg_p)
            return
        for line in post_lines:
            parts = line.split("|")
            if parts[0] == "POST" and len(parts) == 10:
                urgent = "Yes" if parts[9] == "1" else "No"
                self.tree.insert(
                    "",
                    "end",
                    values=(parts[1], parts[2], parts[3], parts[5], parts[6], parts[7], urgent),
                )
