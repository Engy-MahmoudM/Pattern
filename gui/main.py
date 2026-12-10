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


def resolve_server_path(argv):
    """Resolve the C++ server executable path from argv or default build locations."""
    if len(argv) > 1:
        return argv[1]
    for candidate in ("build/server.exe", "build/Debug/server.exe", "build/server"):
        if os.path.exists(candidate):
            return candidate
    return "build/server"


class SecondServingApp:
    """Main Tkinter window holding the BackendClient and notebook tabs."""

    def __init__(self, root, server_path):
        self.root = root
        self.root.title("SecondServing — Surplus Food Rescue")
        self.root.geometry("920x620")
        try:
            self.client = BackendClient(server_path)
        except OSError as exc:
            messagebox.showerror("Startup error", f"Could not start server '{server_path}': {exc}")
            raise

        self.notebook = ttk.Notebook(root)
        self.notebook.pack(fill="both", expand=True, padx=8, pady=8)

        self.users_tab = UsersTab(self.notebook, self.client, self.refresh_all)
        self.donor_tab = DonorTab(self.notebook, self.client, self.refresh_all)
        self.receiver_tab = ReceiverTab(self.notebook, self.client, self.refresh_all)
        self.board_tab = BoardTab(self.notebook, self.client, self.refresh_all)
        self.time_tab = TimeTab(self.notebook, self.client, self.refresh_all)
        self.notebook.add(self.users_tab, text="Users")
        self.notebook.add(self.donor_tab, text="Donor")
        self.notebook.add(self.receiver_tab, text="Receiver")
        self.notebook.add(self.board_tab, text="Board")
        self.notebook.add(self.time_tab, text="Time and rules")

        self.root.protocol("WM_DELETE_WINDOW", self.on_close)
        self.refresh_all()

    def refresh_all(self):
        self.users_tab.refresh()
        self.donor_tab.refresh()
        self.receiver_tab.refresh()
        self.board_tab.refresh()
        self.time_tab.refresh()

    def on_close(self):
        self.client.close()
        self.root.destroy()


def main():
    server_path = resolve_server_path(sys.argv)
    root = tk.Tk()
    try:
        SecondServingApp(root, server_path)
    except OSError:
        root.destroy()
        return
    root.mainloop()


if __name__ == "__main__":
    main()
