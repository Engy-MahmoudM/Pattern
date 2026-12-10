"""Savr desktop GUI (Python + Tkinter) for the SecondServing core.

Usage:  python gui/main.py [path-to-server]
The GUI only draws screens and sends commands; every rule lives in the C++ core.
"""
import os
import sys
import tkinter as tk
from tkinter import messagebox, ttk

from backend_client import BackendClient
from tabs.board_tab import BoardTab
from tabs.donor_tab import DonorTab
from tabs.receiver_tab import ReceiverTab
from tabs.time_tab import TimeTab
from tabs.users_tab import UsersTab
from tabs.form_helpers import APP_NAME

# The one place where the default server path is written.
if os.name == "nt":
    DEFAULT_SERVER_PATH = os.path.join("build", "Debug", "server.exe")   # Visual Studio build
else:
    DEFAULT_SERVER_PATH = os.path.join("build", "server")


class App:
    """Main window: one ttk.Notebook with one tab object per screen."""

    def __init__(self, root, server_path):
        self.root = root
        self.client = BackendClient(server_path)
        root.title(APP_NAME)
        root.geometry("980x620")
        notebook = ttk.Notebook(root)
        notebook.pack(fill="both", expand=True)
        self.tabs = []
        self.add_tab(notebook, UsersTab(notebook, self), "Users")
        self.add_tab(notebook, DonorTab(notebook, self), "Donor")
        self.add_tab(notebook, ReceiverTab(notebook, self), "Receiver")
        self.add_tab(notebook, BoardTab(notebook, self), "Board")
        self.add_tab(notebook, TimeTab(notebook, self), "Time and rules")
        root.protocol("WM_DELETE_WINDOW", self.close)
        self.refresh_all()

    def add_tab(self, notebook, tab, title):
        notebook.add(tab.frame, text=title)
        self.tabs.append(tab)

    def send(self, command_line):
        """Sends a read-only command. Returns (ok, message, data_lines)."""
        return self.client.send(command_line)

    def run_action(self, command_line):
        """Sends a command that changes data. Shows the backend's error, or refreshes every tab.

        Returns (ok, message) so the caller can show the new id or winner.
        """
        ok, message, data_lines = self.client.send(command_line)
        if not ok:
            messagebox.showerror(APP_NAME, message)
            return False, message
        self.refresh_all()
        return True, message

    def refresh_all(self):
        """Reloads every tab after each successful action."""
        for tab in self.tabs:
            tab.refresh()

    def close(self):
        """Stops the server process before the window goes away."""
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
