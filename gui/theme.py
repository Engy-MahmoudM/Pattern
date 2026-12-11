import tkinter as tk
import tkinter.font as tkfont
from tkinter import ttk

PAPER = "#F6F3EC"
CARD = "#FFFFFF"
FIELD = "#FAF8F3"
LINE = "#E6E0D4"
SOFT = "#F1ECE2"
INK = "#1F2421"
MUTED = "#8A857C"
ACCENT = "#E0673A"
ACCENT_DARK = "#C4532A"
SIDEBAR = "#1D2B24"
SIDEBAR_HOVER = "#26372E"
SIDEBAR_LINE = "#2F4037"
SIDEBAR_TEXT = "#EDE8DC"
SIDEBAR_MUTED = "#7F9086"

STATE_COLOURS = {"Live": "#E4F0E5", "Reserved": "#FCEAD5", "PickedUp": "#E1EAF5", "Expired": "#ECE9E3"}
STATE_DOTS = {"Live": "#4F9D69", "Reserved": "#E39B3B", "PickedUp": "#4C7CC2", "Expired": "#A8A398"}

FONT = {}
CHECK_IMAGES = []


def first_font(families, candidates, fallback):
    for name in candidates:
        if name in families:
            return name
    return fallback


def build_fonts():
    families = tkfont.families()
    sans = first_font(families, ["Segoe UI", "Helvetica Neue", "Helvetica", "DejaVu Sans"], "TkDefaultFont")
    serif = first_font(families, ["Georgia", "Cambria", "Times New Roman", "DejaVu Serif"], sans)
    light = first_font(families, ["Segoe UI Light", "Helvetica Neue"], sans)
    semibold = first_font(families, ["Segoe UI Semibold"], "")
    bold = (semibold, 10) if semibold else (sans, 10, "bold")
    FONT["body"] = (sans, 10)
    FONT["small"] = (sans, 9)
    FONT["label"] = (semibold, 9) if semibold else (sans, 9, "bold")
    FONT["button"] = bold
    FONT["heading"] = (serif, 13)
    FONT["title"] = (serif, 24)
    FONT["wordmark"] = (serif, 28, "bold")
    FONT["tagline"] = (serif, 10, "italic")
    FONT["nav"] = (sans, 11)
    FONT["big"] = (light, 46)
    FONT["stat"] = (light, 26)


def apply_theme(root):
    build_fonts()
    root.configure(bg=PAPER)
    style = ttk.Style(root)
    style.theme_use("clam")
    style.configure(".", background=PAPER, foreground=INK, font=FONT["body"], bordercolor=LINE,
                    focuscolor=PAPER, troughcolor=PAPER)
    style.configure("TFrame", background=PAPER)
    style.configure("Card.TFrame", background=CARD)
    style.configure("TLabel", background=PAPER, foreground=INK)
    style.configure("Muted.TLabel", background=PAPER, foreground=MUTED)
    style.configure("Title.TLabel", background=PAPER, foreground=INK, font=FONT["title"])
    style.configure("Card.TLabel", background=CARD, foreground=INK)
    style.configure("CardMuted.TLabel", background=CARD, foreground=MUTED)
    style.configure("Field.TLabel", background=CARD, foreground=MUTED, font=FONT["label"])
    style_inputs(root, style)
    style_buttons(style)
    style_tables(style)


def style_inputs(root, style):
    style.configure("TEntry", fieldbackground=FIELD, foreground=INK, bordercolor=LINE, lightcolor=FIELD,
                    darkcolor=FIELD, insertcolor=INK, padding=(10, 7))
    style.map("TEntry", bordercolor=[("focus", ACCENT)], lightcolor=[("focus", ACCENT)])
    style.configure("TCombobox", fieldbackground=FIELD, background=FIELD, foreground=INK, bordercolor=LINE,
                    lightcolor=FIELD, darkcolor=FIELD, arrowcolor=MUTED, arrowsize=13, padding=(10, 6))
    style.map("TCombobox", fieldbackground=[("readonly", FIELD)], background=[("active", FIELD)],
              selectbackground=[("readonly", FIELD)], selectforeground=[("readonly", INK)],
              bordercolor=[("focus", ACCENT)], lightcolor=[("focus", ACCENT)], arrowcolor=[("active", ACCENT)])
    root.option_add("*TCombobox*Listbox.background", CARD)
    root.option_add("*TCombobox*Listbox.foreground", INK)
    root.option_add("*TCombobox*Listbox.selectBackground", ACCENT)
    root.option_add("*TCombobox*Listbox.selectForeground", "#FFFFFF")
    root.option_add("*TCombobox*Listbox.font", FONT["body"])
    style_checkbox(root, style)
    style.configure("Segment.Toolbutton", background=FIELD, foreground=INK, bordercolor=LINE,
                    lightcolor=FIELD, darkcolor=FIELD, padding=(14, 8), font=FONT["body"], focuscolor=FIELD)
    style.map("Segment.Toolbutton", background=[("selected", SIDEBAR), ("active", SOFT)],
              foreground=[("selected", "#FFFFFF")], lightcolor=[("selected", SIDEBAR)],
              darkcolor=[("selected", SIDEBAR)], bordercolor=[("selected", SIDEBAR)])


def draw_box(root, fill, border, tick):
    image = tk.PhotoImage(master=root, width=24, height=16)
    image.put(border, to=(0, 0, 16, 16))
    image.put(fill, to=(1, 1, 15, 15))
    if tick:
        for step in range(3):
            image.put("#FFFFFF", to=(4 + step, 8 + step, 6 + step, 10 + step))
        for step in range(6):
            image.put("#FFFFFF", to=(7 + step, 10 - step, 9 + step, 12 - step))
    CHECK_IMAGES.append(image)
    return image


def style_checkbox(root, style):
    empty = draw_box(root, FIELD, "#CFC7B8", False)
    hover = draw_box(root, SOFT, ACCENT, False)
    ticked = draw_box(root, ACCENT, ACCENT, True)
    style.element_create("Savr.Checkbutton.indicator", "image", empty,
                         ("selected", ticked), ("active", hover))
    style.layout("TCheckbutton", [("Checkbutton.padding", {"sticky": "nswe", "children": [
        ("Savr.Checkbutton.indicator", {"side": "left", "sticky": ""}),
        ("Checkbutton.label", {"side": "left", "sticky": "w"})]})])
    style.configure("TCheckbutton", background=CARD, foreground=INK, padding=(0, 4))
    style.map("TCheckbutton", background=[("active", CARD)])


def style_buttons(style):
    style.configure("TButton", background=CARD, foreground=INK, bordercolor=LINE, lightcolor=CARD,
                    darkcolor=CARD, padding=(16, 8), font=FONT["button"], focuscolor=CARD)
    style.map("TButton", background=[("pressed", SOFT), ("active", SOFT)],
              lightcolor=[("active", SOFT)], darkcolor=[("active", SOFT)], focuscolor=[("active", SOFT)])
    style.configure("Accent.TButton", background=ACCENT, foreground="#FFFFFF", bordercolor=ACCENT,
                    lightcolor=ACCENT, darkcolor=ACCENT, focuscolor=ACCENT)
    style.map("Accent.TButton", background=[("pressed", ACCENT_DARK), ("active", ACCENT_DARK)],
              bordercolor=[("active", ACCENT_DARK)], lightcolor=[("active", ACCENT_DARK)],
              darkcolor=[("active", ACCENT_DARK)], focuscolor=[("active", ACCENT_DARK)])


def style_tables(style):
    style.layout("Treeview", [("Treeview.treearea", {"sticky": "nswe"})])
    style.configure("Treeview", background=CARD, fieldbackground=CARD, foreground=INK, rowheight=32,
                    font=FONT["body"], borderwidth=0)
    style.map("Treeview", background=[("selected", SIDEBAR)], foreground=[("selected", "#FFFFFF")])
    style.configure("Treeview.Heading", background=CARD, foreground=MUTED, font=FONT["label"],
                    bordercolor=CARD, lightcolor=CARD, darkcolor=CARD, relief="flat", padding=(4, 4, 4, 10))
    style.map("Treeview.Heading", background=[("active", CARD)])
