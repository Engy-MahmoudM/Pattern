"""Small helpers shared by the tabs: labelled inputs and the only two checks the GUI
is allowed to make ("field is empty" and "must be a number")."""
import tkinter as tk
from tkinter import messagebox, ttk

# The name shown in the window title and on every message box. Change it here only.
APP_NAME = "Savr"


def add_entry(parent, label_text, row, default=""):
    """Adds a label and a text box on one grid row. Returns the StringVar behind the box."""
    ttk.Label(parent, text=label_text).grid(row=row, column=0, sticky="w", padx=4, pady=2)
    variable = tk.StringVar(value=default)
    ttk.Entry(parent, textvariable=variable, width=24).grid(row=row, column=1, sticky="we", padx=4, pady=2)
    return variable


def add_combo(parent, label_text, row, values, default=""):
    """Adds a label and a read-only dropdown on one grid row. Returns its StringVar."""
    ttk.Label(parent, text=label_text).grid(row=row, column=0, sticky="w", padx=4, pady=2)
    variable = tk.StringVar(value=default)
    combo = ttk.Combobox(parent, textvariable=variable, values=values, state="readonly", width=22)
    combo.grid(row=row, column=1, sticky="we", padx=4, pady=2)
    return variable


def required_text(variable, field_name):
    """Returns the trimmed text, or None (after showing an error) when it is empty."""
    text = variable.get().strip()
    if text == "":
        messagebox.showerror(APP_NAME, field_name + " is empty")
        return None
    return text


def required_number(variable, field_name):
    """Returns the text if it is a whole number, or None (after showing an error)."""
    text = required_text(variable, field_name)
    if text is None:
        return None
    digits = text
    if digits.startswith("-"):
        digits = digits[1:]
    if not digits.isdigit():
        messagebox.showerror(APP_NAME, field_name + " must be a number")
        return None
    return text


def id_from_choice(choice):
    """Dropdown entries look like "3: Sara". Returns "3", or "" when nothing is chosen."""
    if ":" not in choice:
        return ""
    return choice.split(":")[0]


def make_table(parent, columns, widths, height=10):
    """Creates a ttk.Treeview table with the given column titles and widths."""
    table = ttk.Treeview(parent, columns=columns, show="headings", height=height)
    for index in range(len(columns)):
        table.heading(columns[index], text=columns[index])
        table.column(columns[index], width=widths[index], anchor="w")
    return table


def clear_table(table):
    for row_id in table.get_children():
        table.delete(row_id)
