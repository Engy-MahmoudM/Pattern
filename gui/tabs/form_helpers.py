import tkinter as tk
from tkinter import messagebox, ttk

from theme import CARD, FONT, INK, LINE, MUTED, SOFT

APP_NAME = "Savr"


def make_page(parent, title, subtitle):
    page = ttk.Frame(parent, padding=(40, 30, 40, 28))
    page.columnconfigure(0, weight=1)
    header = ttk.Frame(page)
    header.grid(row=0, column=0, sticky="we", pady=(0, 20))
    header.columnconfigure(0, weight=1)
    ttk.Label(header, text=title, style="Title.TLabel").grid(row=0, column=0, sticky="w")
    ttk.Label(header, text=subtitle, style="Muted.TLabel").grid(row=1, column=0, sticky="w", pady=(2, 0))
    return page, header


def make_card(parent, title=""):
    card = tk.Frame(parent, bg=CARD, highlightthickness=1, highlightbackground=LINE, highlightcolor=LINE)
    top_padding = 18
    if title != "":
        tk.Label(card, text=title, bg=CARD, fg=INK, font=FONT["heading"], anchor="w").pack(
            fill="x", padx=22, pady=(16, 0))
        top_padding = 6
    body = ttk.Frame(card, style="Card.TFrame", padding=(22, top_padding, 22, 20))
    body.pack(fill="both", expand=True)
    return card, body


def add_label(parent, label_text, row, column=0, span=1):
    ttk.Label(parent, text=label_text, style="Field.TLabel").grid(
        row=row * 2, column=column, columnspan=span, sticky="w", padx=(0, 14), pady=(10, 4))


def add_entry(parent, label_text, row, default="", column=0, span=1):
    add_label(parent, label_text, row, column, span)
    variable = tk.StringVar(value=default)
    ttk.Entry(parent, textvariable=variable, width=12).grid(
        row=row * 2 + 1, column=column, columnspan=span, sticky="we", padx=(0, 14))
    return variable


def add_combo(parent, label_text, row, values, default="", column=0, span=1):
    add_label(parent, label_text, row, column, span)
    variable = tk.StringVar(value=default)
    combo = ttk.Combobox(parent, textvariable=variable, values=values, state="readonly", width=12)
    combo.grid(row=row * 2 + 1, column=column, columnspan=span, sticky="we", padx=(0, 14))
    return variable, combo


def required_text(variable, field_name):
    text = variable.get().strip()
    if text == "":
        messagebox.showerror(APP_NAME, field_name + " is empty")
        return None
    return text


def required_number(variable, field_name):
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
    if ":" not in choice:
        return ""
    return choice.split(":")[0]


def format_clock(minutes_text):
    if not minutes_text.isdigit():
        return "--:--"
    minutes = int(minutes_text)
    return "%02d:%02d" % (minutes // 60, minutes % 60)


def make_table(parent, columns, widths, height=10):
    table = ttk.Treeview(parent, columns=columns, show="headings", height=height)
    for index in range(len(columns)):
        table.heading(columns[index], text=columns[index].upper(), anchor="w")
        table.column(columns[index], width=widths[index], minwidth=40, anchor="w")
    return table


def make_list(parent, height):
    return tk.Listbox(parent, height=height, bg=CARD, fg=INK, font=FONT["body"], borderwidth=0,
                      highlightthickness=0, selectbackground=SOFT, selectforeground=INK,
                      activestyle="none", disabledforeground=MUTED)


def clear_table(table):
    for row_id in table.get_children():
        table.delete(row_id)
