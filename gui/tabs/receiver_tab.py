from tkinter import messagebox, ttk

from backend_client import split_fields
from theme import MUTED
from tabs.form_helpers import (APP_NAME, add_combo, clear_table, id_from_choice, make_card, make_list,
                               make_page, make_table)


class ReceiverTab:
    def __init__(self, parent, app):
        self.app = app
        self.frame, header = make_page(parent, "Receiver", "Find food nearby, claim it, and follow your alerts.")
        self.build_toolbar()

        card, body = make_card(self.frame, "Live posts")
        card.grid(row=2, column=0, sticky="nsew", pady=(18, 0))
        columns = ("Id", "Title", "Type", "Donor", "Area", "Minutes left", "Urgent")
        self.posts = make_table(body, columns, (45, 200, 90, 150, 110, 105, 75), height=5)
        self.posts.pack(fill="both", expand=True)
        ttk.Button(body, text="Request claim", style="Accent.TButton", command=self.request_claim).pack(
            anchor="e", pady=(14, 0))

        card, body = make_card(self.frame, "Inbox")
        card.grid(row=3, column=0, sticky="nsew", pady=(18, 0))
        self.inbox = make_list(body, 4)
        self.inbox.pack(fill="both", expand=True)
        self.frame.rowconfigure(2, weight=1, uniform="half")
        self.frame.rowconfigure(3, weight=1, uniform="half")

    def build_toolbar(self):
        card, box = make_card(self.frame)
        card.grid(row=1, column=0, sticky="we")
        box.columnconfigure(0, weight=2)
        self.receiver_choice, self.receiver_combo = add_combo(box, "Receiver", 0, [])
        self.receiver_combo.bind("<<ComboboxSelected>>", self.on_receiver_changed)
        self.channel, combo = add_combo(box, "Alert channel", 0, ["SMS", "WHATSAPP", "EMAIL"], "SMS", column=1)
        ttk.Button(box, text="Set channel", command=self.set_channel).grid(row=1, column=2, sticky="w")

    def request_claim(self):
        receiver_id = id_from_choice(self.receiver_choice.get())
        selection = self.posts.selection()
        if receiver_id == "" or len(selection) == 0:
            messagebox.showerror(APP_NAME, "Choose a receiver and select a Live post first")
            return
        post_id = self.posts.item(selection[0], "values")[0]
        ok, message = self.app.run_action("REQUEST_CLAIM|" + post_id + "|" + receiver_id)
        if ok:
            self.app.notify("Claim requested for post #" + post_id)

    def set_channel(self):
        receiver_id = id_from_choice(self.receiver_choice.get())
        if receiver_id == "":
            messagebox.showerror(APP_NAME, "Choose a receiver first")
            return
        ok, message = self.app.run_action("SET_CHANNEL|" + receiver_id + "|" + self.channel.get())
        if ok:
            self.app.notify("Alerts now also go by " + self.channel.get())

    def on_receiver_changed(self, event):
        self.show_inbox()

    def show_inbox(self):
        self.inbox.delete(0, "end")
        receiver_id = id_from_choice(self.receiver_choice.get())
        if receiver_id == "":
            return
        ok, message, data_lines = self.app.send("GET_INBOX|" + receiver_id)
        for line in data_lines:
            self.inbox.insert("end", "  " + line[len("MSG|"):])
        if len(data_lines) == 0:
            self.inbox.insert("end", "  Nothing yet. Alerts about matching food will appear here.")
            self.inbox.itemconfigure(0, foreground=MUTED)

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
            urgent = "urgent" if fields[9] == "1" else ""
            self.posts.insert("", "end", values=(fields[1], fields[2], fields[3], fields[5], fields[6],
                                                 fields[7], urgent))

    def refresh(self):
        self.refresh_receivers()
        self.refresh_posts()
        self.show_inbox()
