import os
import sys
import tkinter as tk
from tkinter import messagebox, ttk

from backend_client import BackendClient
from sidebar import Sidebar
from tabs.board_tab import BoardTab
from tabs.donor_tab import DonorTab
from tabs.receiver_tab import ReceiverTab
from tabs.time_tab import TimeTab
from tabs.users_tab import UsersTab
from tabs.form_helpers import APP_NAME
from theme import CARD, FONT, INK, apply_theme

if os.name == "nt":
    DEFAULT_SERVER_PATH = os.path.join("build", "Debug", "server.exe")
else:
    DEFAULT_SERVER_PATH = os.path.join("build", "server")


TOAST_MILLISECONDS = 2800


class App:
    def __init__(self, root, server_path):
        self.root = root
        self.client = BackendClient(server_path)
        root.title(APP_NAME)
        root.geometry("1200x740")
        root.minsize(1060, 660)
        apply_theme(root)
        self.sidebar = Sidebar(root, self)
        self.content = ttk.Frame(root)
        self.content.pack(side="left", fill="both", expand=True)
        self.content.rowconfigure(0, weight=1)
        self.content.columnconfigure(0, weight=1)
        self.tabs = []
        self.add_tab(UsersTab(self.content, self), "Users")
        self.add_tab(DonorTab(self.content, self), "Donor")
        self.add_tab(ReceiverTab(self.content, self), "Receiver")
        self.add_tab(BoardTab(self.content, self), "Board")
        self.add_tab(TimeTab(self.content, self), "Time and rules")
        self.toast = tk.Label(self.content, bg=INK, fg=CARD, font=FONT["body"], padx=18, pady=10)
        self.toast_job = None
        root.protocol("WM_DELETE_WINDOW", self.close)
        self.show_page(0)
        self.refresh_all()

    def add_tab(self, tab, title):
        tab.frame.grid(row=0, column=0, sticky="nsew")
        self.tabs.append(tab)
        self.sidebar.add_item(title)

    def show_page(self, index):
        self.tabs[index].frame.tkraise()
        self.sidebar.set_active(index)

    def notify(self, text):
        self.toast.configure(text=text)
        self.toast.place(relx=1.0, rely=1.0, x=-32, y=-28, anchor="se")
        self.toast.lift()
        if self.toast_job is not None:
            self.root.after_cancel(self.toast_job)
        self.toast_job = self.root.after(TOAST_MILLISECONDS, self.hide_toast)

    def hide_toast(self):
        self.toast.place_forget()
        self.toast_job = None

    def send(self, command_line):
        return self.client.send(command_line)

    def run_action(self, command_line):
        ok, message, data_lines = self.client.send(command_line)
        if not ok:
            messagebox.showerror(APP_NAME, message)
            return False, message
        self.refresh_all()
        return True, message

    def refresh_all(self):
        self.sidebar.refresh()
        for tab in self.tabs:
            tab.refresh()

    def close(self):
        self.client.close()
        self.root.destroy()


def main():
    server_path = DEFAULT_SERVER_PATH
    if len(sys.argv) > 1:
        server_path = sys.argv[1]
    if not os.path.exists(server_path):
        print("Server program not found: " + server_path)
        print("Build it first (see README.md), or pass its path: python gui/main.py <path-to-server>")
        sys.exit(1)
    root = tk.Tk()
    App(root, server_path)
    root.mainloop()


if __name__ == "__main__":
    main()
