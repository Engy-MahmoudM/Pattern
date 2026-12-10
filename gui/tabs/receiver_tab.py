"""Receiver tab: choose a receiver, read the inbox, see Live posts and request a claim."""
import tkinter as tk
from tkinter import messagebox, ttk

from backend_client import split_fields
from tabs.form_helpers import clear_table, id_from_choice, make_table


class ReceiverTab:
    def __init__(self, notebook, app):
        self.app = app
        self.frame = ttk.Frame(notebook, padding=8)
        top = ttk.Frame(self.frame)
        top.grid(row=0, column=0, sticky="w")
        ttk.Label(top, text="Receiver").pack(side="left")
        self.receiver_choice = tk.StringVar()
        self.receiver_combo = ttk.Combobox(top, textvariable=self.receiver_choice, state="readonly", width=26)
        self.receiver_combo.pack(side="left", padx=6)
        self.receiver_combo.bind("<<ComboboxSelected>>", self.on_receiver_changed)
        # Tier 2 (Adapter): send this receiver's alerts through SMS, WhatsApp or e-mail too.
        ttk.Label(top, text="Alert channel").pack(side="left", padx=(16, 0))
        self.channel = tk.StringVar(value="SMS")
        ttk.Combobox(top, textvariable=self.channel, values=["SMS", "WHATSAPP", "EMAIL"], state="readonly",
                     width=10).pack(side="left", padx=6)
        ttk.Button(top, text="Set channel", command=self.set_channel).pack(side="left")

        ttk.Label(self.frame, text="Live posts").grid(row=1, column=0, sticky="w", pady=(8, 0))
        columns = ("Id", "Title", "Type", "Donor", "Area", "Minutes left", "Urgent")
        self.posts = make_table(self.frame, columns, (40, 180, 80, 130, 100, 90, 60), height=8)
        self.posts.grid(row=2, column=0, sticky="nsew")
        ttk.Button(self.frame, text="Request claim", command=self.request_claim).grid(
            row=3, column=0, sticky="w", pady=6)
        ttk.Label(self.frame, text="Inbox").grid(row=4, column=0, sticky="w")
        self.inbox = tk.Listbox(self.frame, height=9)
        self.inbox.grid(row=5, column=0, sticky="nsew")
        self.frame.rowconfigure(2, weight=1)
        self.frame.rowconfigure(5, weight=1)
        self.frame.columnconfigure(0, weight=1)

    def request_claim(self):
        receiver_id = id_from_choice(self.receiver_choice.get())
        selection = self.posts.selection()
        if receiver_id == "" or len(selection) == 0:
            messagebox.showerror("SecondServing", "Choose a receiver and select a Live post first")
            return
        post_id = self.posts.item(selection[0], "values")[0]
        ok, message = self.app.run_action("REQUEST_CLAIM|" + post_id + "|" + receiver_id)
        if ok:
            messagebox.showinfo("SecondServing", "Claim requested for post #" + post_id)

    def set_channel(self):
        receiver_id = id_from_choice(self.receiver_choice.get())
        if receiver_id == "":
            messagebox.showerror("SecondServing", "Choose a receiver first")
            return
        ok, message = self.app.run_action("SET_CHANNEL|" + receiver_id + "|" + self.channel.get())
        if ok:
            messagebox.showinfo("SecondServing", "Alerts now also go by " + self.channel.get())

    def on_receiver_changed(self, event):
        self.show_inbox()

    def show_inbox(self):
        self.inbox.delete(0, "end")
        receiver_id = id_from_choice(self.receiver_choice.get())
        if receiver_id == "":
            return
        ok, message, data_lines = self.app.send("GET_INBOX|" + receiver_id)
        for line in data_lines:
            self.inbox.insert("end", line[len("MSG|"):])

    def refresh_receivers(self):
        ok, message, data_lines = self.app.send("LIST_USERS")
        choices = []
        for line in data_lines:
            fields = split_fields(line)
            if fields[0] == "RECEIVER":
                choices.append(fields[1] + ": " + fields[2] + " (" + fields[3] + ")")
        self.receiver_combo["values"] = choices
        if self.receiver_choice.get() not in choices:
            if len(choices) > 0:
                self.receiver_choice.set(choices[0])
            else:
                self.receiver_choice.set("")

    def refresh_posts(self):
        clear_table(self.posts)
        ok, message, data_lines = self.app.send("LIST_POSTS|Live||")
        for line in data_lines:
            fields = split_fields(line)
            urgent = "yes" if fields[9] == "1" else ""
            self.posts.insert("", "end", values=(fields[1], fields[2], fields[3], fields[5], fields[6],
                                                 fields[7], urgent))

    def refresh(self):
        self.refresh_receivers()
        self.refresh_posts()
        self.show_inbox()
