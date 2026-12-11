import tkinter as tk

from tabs.form_helpers import format_clock
from theme import ACCENT, FONT, SIDEBAR, SIDEBAR_HOVER, SIDEBAR_LINE, SIDEBAR_MUTED, SIDEBAR_TEXT

SIDEBAR_WIDTH = 230


class NavItem:
    def __init__(self, sidebar, parent, index, title):
        self.sidebar = sidebar
        self.index = index
        self.active = False
        self.row = tk.Frame(parent, bg=SIDEBAR, cursor="hand2")
        self.row.pack(fill="x")
        self.marker = tk.Frame(self.row, bg=SIDEBAR, width=3)
        self.marker.pack(side="left", fill="y")
        self.number = tk.Label(self.row, text="%02d" % (index + 1), bg=SIDEBAR, fg=SIDEBAR_MUTED,
                               font=FONT["small"], padx=0)
        self.number.pack(side="left", padx=(25, 12))
        self.label = tk.Label(self.row, text=title, bg=SIDEBAR, fg=SIDEBAR_MUTED, font=FONT["nav"],
                              anchor="w", pady=9)
        self.label.pack(side="left", fill="x", expand=True)
        for widget in (self.row, self.number, self.label):
            widget.bind("<Button-1>", self.on_click)
            widget.bind("<Enter>", self.on_enter)
            widget.bind("<Leave>", self.on_leave)

    def on_click(self, event):
        self.sidebar.app.show_page(self.index)

    def on_enter(self, event):
        if not self.active:
            self.paint(SIDEBAR_HOVER)

    def on_leave(self, event):
        if not self.active:
            self.paint(SIDEBAR)

    def paint(self, background):
        for widget in (self.row, self.number, self.label):
            widget.configure(bg=background)

    def set_active(self, active):
        self.active = active
        if active:
            self.paint(SIDEBAR_HOVER)
            self.marker.configure(bg=ACCENT)
            self.number.configure(fg=ACCENT)
            self.label.configure(fg=SIDEBAR_TEXT)
        else:
            self.paint(SIDEBAR)
            self.marker.configure(bg=SIDEBAR)
            self.number.configure(fg=SIDEBAR_MUTED)
            self.label.configure(fg=SIDEBAR_MUTED)


class Sidebar:
    def __init__(self, root, app):
        self.app = app
        self.items = []
        self.frame = tk.Frame(root, bg=SIDEBAR, width=SIDEBAR_WIDTH)
        self.frame.pack(side="left", fill="y")
        self.frame.pack_propagate(False)
        self.build_wordmark()
        self.menu = tk.Frame(self.frame, bg=SIDEBAR)
        self.menu.pack(fill="x", pady=(34, 0))
        self.build_clock()

    def build_wordmark(self):
        mark = tk.Frame(self.frame, bg=SIDEBAR)
        mark.pack(fill="x", padx=28, pady=(34, 0))
        tk.Label(mark, text="savr", bg=SIDEBAR, fg=SIDEBAR_TEXT, font=FONT["wordmark"], padx=0, bd=0).pack(
            side="left")
        tk.Label(mark, text=".", bg=SIDEBAR, fg=ACCENT, font=FONT["wordmark"], padx=0, bd=0).pack(side="left")
        tk.Label(self.frame, text="surplus food,\nsecond servings.", bg=SIDEBAR, fg=SIDEBAR_MUTED,
                 font=FONT["tagline"], anchor="w", justify="left").pack(fill="x", padx=29, pady=(4, 0))

    def build_clock(self):
        box = tk.Frame(self.frame, bg=SIDEBAR)
        box.pack(side="bottom", fill="x", padx=28, pady=(0, 30))
        tk.Frame(box, bg=SIDEBAR_LINE, height=1).pack(fill="x", pady=(0, 18))
        tk.Label(box, text="SIMULATED CLOCK", bg=SIDEBAR, fg=SIDEBAR_MUTED, font=FONT["label"],
                 anchor="w").pack(fill="x")
        self.clock_text = tk.StringVar(value="00:00")
        tk.Label(box, textvariable=self.clock_text, bg=SIDEBAR, fg=SIDEBAR_TEXT, font=FONT["stat"],
                 anchor="w").pack(fill="x")
        self.minutes_text = tk.StringVar(value="0 minutes since start")
        tk.Label(box, textvariable=self.minutes_text, bg=SIDEBAR, fg=SIDEBAR_MUTED, font=FONT["small"],
                 anchor="w").pack(fill="x")

    def add_item(self, title):
        self.items.append(NavItem(self, self.menu, len(self.items), title))

    def set_active(self, index):
        for item in self.items:
            item.set_active(item.index == index)

    def refresh(self):
        ok, minutes, data_lines = self.app.send("GET_CLOCK")
        if ok:
            self.clock_text.set(format_clock(minutes))
            self.minutes_text.set(minutes + " minutes since start")
