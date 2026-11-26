
import json
import os
import sys
import subprocess
import tkinter as tk
import tkinter.font as tkfont
from tkinter import filedialog, messagebox

import customtkinter as ctk


APP = "OpenIDE"

CFG_PATH = os.path.join(
    os.environ.get("XDG_CONFIG_HOME", os.path.expanduser("~/.config")),
    "openide",
    "config.json",
)

THEME = {
    "bg": "#225588",
    "bar": "#1a466f",
    "line": "#3a6a9a",
    "fg": "#f2f5f8",
    "dim": "#9fc0e0",
    "sel": "#4f8fcf",
    "cl": "#2b5f96",
}

TEMPLATE = """background(0.1, 0.1, 0.15);
camera(0, 2, 8);

cube box;
box.position(0, 0, -5);
box.color(1, 0, 0);
"""


def load_cfg():
    try:
        with open(CFG_PATH, "r", encoding="utf-8") as f:
            data = json.load(f)
            return data if isinstance(data, dict) else {}
    except (OSError, ValueError):
        return {}


class BlitzIDE(ctk.CTk):

    def __init__(self, path=None):
        super().__init__()

        self.cfg = load_cfg()

        self.geometry(self.cfg.get("geometry", "800x600"))
        self.minsize(760, 520)

        self.path = None
        self.dirty = False

        self._build_ui()
        self._bind_keys()
        self._refresh_recent()

        self.protocol("WM_DELETE_WINDOW", self.on_close)

        self._update_title()

        if path and os.path.isfile(path):
            self.open_file(path)

    # ---------------------------------------------------------
    # INTERFAZ
    # ---------------------------------------------------------

    def _build_ui(self):
        T = THEME

        self.configure(fg_color=T["bg"])

        families = tkfont.families()

        family = (
            "DejaVu Sans Mono"
            if "DejaVu Sans Mono" in families
            else "monospace"
        )

        self.font = tkfont.Font(
            family=family,
            size=int(self.cfg.get("font_size", 12)),
        )

        top = ctk.CTkFrame(
            self,
            fg_color=T["bar"],
            corner_radius=0,
            height=34,
        )
        top.pack(fill="x")

        self._menu(
            top,
            "File",
            [
                ("New", "Ctrl+N", self.new_file),
                ("Open...", "Ctrl+O", self.open_dialog),
                ("@recent",),
                None,
                ("Save", "Ctrl+S", self.save),
                ("Save as...", "Ctrl+Shift+S", self.save_as),
                None,
                ("Exit", "", self.on_close),
            ],
        )

        self._menu(
            top,
            "View",
            [
                ("Zoom in", "Ctrl++", lambda: self.zoom(1)),
                ("Zoom out", "Ctrl+-", lambda: self.zoom(-1)),
                ("Normal size", "Ctrl+0", lambda: self.zoom(0)),
            ],
        )

        self._menu(
            top,
            "Run",
            [
                ("Run game", "F5", self.run_game),
            ],
        )

        self.status = ctk.CTkLabel(
            self,
            text="",
            anchor="w",
            text_color=T["dim"],
            font=("sans", 11),
            height=22,
        )
        self.status.pack(
            fill="x",
            side="bottom",
            padx=10,
        )

        editor_frame = ctk.CTkFrame(
            self,
            fg_color=T["bg"],
            corner_radius=0,
        )
        editor_frame.pack(
            fill="both",
            expand=True,
        )

        self.xbar = ctk.CTkScrollbar(
            editor_frame,
            orientation="horizontal",
            height=10,
        )
        self.xbar.pack(
            side="bottom",
            fill="x",
        )

        self.gutter = tk.Canvas(
            editor_frame,
            width=44,
            bg=T["bg"],
            highlightthickness=0,
        )
        self.gutter.pack(
            side="left",
            fill="y",
        )

        self.vbar = ctk.CTkScrollbar(
            editor_frame,
            command=self._yview,
            orientation="vertical",
            width=10,
        )
        self.vbar.pack(
            side="right",
            fill="y",
        )

        self.text = tk.Text(
            editor_frame,
            wrap="none",
            undo=True,
            maxundo=-1,
            font=self.font,
            bg=T["bg"],
            fg=T["fg"],
            insertbackground=T["fg"],
            selectbackground=T["sel"],
            relief="flat",
            padx=6,
            pady=4,
            highlightthickness=0,
            yscrollcommand=self._on_scroll,
            xscrollcommand=self.xbar.set,
        )

        self.xbar.configure(command=self.text.xview)

        self.text.pack(
            side="left",
            fill="both",
            expand=True,
        )

        self.text.tag_configure(
            "curline",
            background=T["cl"],
        )

        self.text.tag_raise("sel")

        self._apply_font()

    # ---------------------------------------------------------
    # MENUS
    # ---------------------------------------------------------

    def _menu(self, bar, name, items):

        T = THEME

        style = dict(
            tearoff=0,
            bg=T["bar"],
            fg=T["fg"],
            activebackground=T["sel"],
            activeforeground="#ffffff",
            bd=0,
            relief="flat",
            font=("sans", 10),
        )

        menu = tk.Menu(self, **style)

        for item in items:

            if item is None:
                menu.add_separator()

            elif item[0] == "@recent":

                self.recent_menu = tk.Menu(menu, **style)

                menu.add_cascade(
                    label="Latest",
                    menu=self.recent_menu,
                )

            else:

                menu.add_command(
                    label=item[0],
                    accelerator=item[1],
                    command=item[2],
                )

        button = ctk.CTkButton(
            bar,
            text=name,
            width=60,
            height=26,
            corner_radius=4,
            font=("sans", 12),
            fg_color="transparent",
            hover_color=T["line"],
            text_color=T["fg"],
            command=lambda: self._popup(menu, button),
        )

        button.pack(
            side="left",
            padx=2,
            pady=4,
        )

    @staticmethod
    def _popup(menu, button):

        try:
            menu.tk_popup(
                button.winfo_rootx(),
                button.winfo_rooty() + button.winfo_height(),
            )
        finally:
            menu.grab_release()

    # ---------------------------------------------------------
    # FUENTE Y ZOOM
    # ---------------------------------------------------------

    def _apply_font(self):

        self.text.configure(
            tabs=(self.font.measure(" ") * 2,)
        )

        self._draw_gutter()

    def zoom(self, delta):

        if delta == 0:
            size = 12
        else:
            size = self.font.cget("size") + delta

        self.font.configure(
            size=max(8, min(32, size))
        )

        self.cfg["font_size"] = self.font.cget("size")

        self._apply_font()

    # ---------------------------------------------------------
    # TECLADO
    # ---------------------------------------------------------

    def _bind_keys(self):

        keys = {
            "<Control-s>": self.save,
            "<Control-S>": self.save_as,
            "<Control-o>": self.open_dialog,
            "<Control-n>": self.new_file,
            "<Control-plus>": lambda: self.zoom(1),
            "<Control-equal>": lambda: self.zoom(1),
            "<Control-minus>": lambda: self.zoom(-1),
            "<Control-0>": lambda: self.zoom(0),
            "<F5>": self.run_game,
        }

        for sequence, function in keys.items():

            def handler(event, fn=function):
                fn()
                return "break"

            self.bind(sequence, handler)
            self.text.bind(sequence, handler)

        self.text.bind(
            "<<Modified>>",
            self._on_modified,
        )

        self.text.bind(
            "<KeyRelease>",
            self._on_cursor,
        )

        self.text.bind(
            "<ButtonRelease-1>",
            self._on_cursor,
        )

        self.text.bind(
            "<Configure>",
            lambda event: self._draw_gutter(),
        )

        self.text.bind(
            "<Control-MouseWheel>",
            lambda event: (
                self.zoom(1 if event.delta > 0 else -1),
                "break",
            )[1],
        )

        self.text.bind(
            "<Control-Button-4>",
            lambda event: (self.zoom(1), "break")[1],
        )

        self.text.bind(
            "<Control-Button-5>",
            lambda event: (self.zoom(-1), "break")[1],
        )

        for event in (
            "<MouseWheel>",
            "<Button-4>",
            "<Button-5>",
        ):
            self.text.bind(
                event,
                lambda e: self.after_idle(self._draw_gutter),
                add="+",
            )

    # ---------------------------------------------------------
    # SCROLL Y NUMEROS DE LINEA
    # ---------------------------------------------------------

    def _yview(self, *args):

        self.text.yview(*args)
        self._draw_gutter()

    def _on_scroll(self, first, last):

        self.vbar.set(first, last)
        self._draw_gutter()

    def _draw_gutter(self):

        if not hasattr(self, "text"):
            return

        gutter = self.gutter
        text = self.text

        total = int(
            text.index("end-1c").split(".")[0]
        )

        gutter.configure(
            width=self.font.measure("0") *
            max(3, len(str(total))) + 16
        )

        gutter.delete("all")

        width = int(gutter.cget("width"))

        current_line = int(
            text.index("insert").split(".")[0]
        )

        index = text.index("@0,0")

        while True:

            info = text.dlineinfo(index)

            if info is None:
                break

            line = int(index.split(".")[0])

            gutter.create_text(
                width - 8,
                info[1] + info[3] // 2,
                anchor="e",
                text=str(line),
                font=self.font,
                fill=(
                    THEME["fg"]
                    if line == current_line
                    else THEME["dim"]
                ),
            )

            next_index = text.index(
                "%s +1line" % index
            )

            if int(next_index.split(".")[0]) == line:
                break

            index = next_index

    def _on_cursor(self, _event=None):

        text = self.text

        text.tag_remove(
            "curline",
            "1.0",
            "end",
        )

        text.tag_add(
            "curline",
            "insert linestart",
            "insert lineend+1c",
        )

        text.tag_lower("curline")

        line, column = text.index("insert").split(".")

        self.status.configure(
            text="Linea %s, Col %d" % (
                line,
                int(column) + 1,
            )
        )

        self._draw_gutter()

    # ---------------------------------------------------------
    # CAMBIOS
    # ---------------------------------------------------------

    def _on_modified(self, _event=None):

        if self.text.edit_modified():

            self.text.edit_modified(False)

            self.dirty = True

            self._update_title()

            self.after_idle(
                self._draw_gutter
            )

    def _set_text(self, data):

        self.text.delete("1.0", "end")
        self.text.insert("1.0", data)

        self.text.edit_modified(False)
        self.text.edit_reset()

        self.text.mark_set(
            "insert",
            "1.0",
        )

        self.dirty = False

        self._on_cursor()
        self._update_title()

    # ---------------------------------------------------------
    # ARCHIVOS
    # ---------------------------------------------------------

    def _update_title(self):

        name = (
            os.path.basename(self.path)
            if self.path
            else "sin_titulo.o3d"
        )

        self.title(
            "%s%s - %s" % (
                "*" if self.dirty else "",
                name,
                APP,
            )
        )

    def _confirm_discard(self):

        if not self.dirty:
            return True

        result = messagebox.askyesnocancel(
            APP,
            "Unsaved changes. Save now?",
            parent=self,
        )

        if result is None:
            return False

        if result:
            return self.save()

        return True

    def new_file(self):

        if not self._confirm_discard():
            return

        self.path = None

        self._set_text(TEMPLATE)

    def open_dialog(self):

        if not self._confirm_discard():
            return

        path = filedialog.askopenfilename(
            parent=self,
            filetypes=[
                ("Open3D", "*.o3d"),
                ("All", "*"),
            ],
        )

        if path:
            self.open_file(path)

    def open_file(self, path):

        try:

            with open(
                path,
                "r",
                encoding="utf-8",
                errors="replace",
                newline="",
            ) as file:

                data = file.read()

        except OSError as error:

            messagebox.showerror(
                APP,
                str(error),
                parent=self,
            )

            self._add_recent(path, remove=True)

            return False

        self.path = os.path.abspath(path)

        self._set_text(
            data.replace("\r\n", "\n")
        )

        self._add_recent(self.path)

        return True

    def save(self):

        if not self.path:
            return self.save_as()

        try:

            with open(
                self.path,
                "w",
                encoding="utf-8",
                newline="\n",
            ) as file:

                file.write(
                    self.text.get("1.0", "end-1c")
                )

        except OSError as error:

            messagebox.showerror(
                APP,
                str(error),
                parent=self,
            )

            return False

        self.dirty = False

        self._update_title()

        self._add_recent(self.path)

        return True

    def save_as(self):

        path = filedialog.asksaveasfilename(
            parent=self,
            defaultextension=".o3d",
            filetypes=[
                ("Open3D", "*.o3d"),
                ("All", "*"),
            ],
        )

        if not path:
            return False

        old_path = self.path

        self.path = os.path.abspath(path)

        if not self.save():

            self.path = old_path
            self._update_title()

            return False

        return True

    # ---------------------------------------------------------
    # EJECUTAR MOTOR
    # ---------------------------------------------------------

    def run_game(self):

        # Guardar antes de ejecutar.
        ok = (
            self.save()
            if self.path
            else self.save_as()
        )

        if not ok:
            return

        folder = os.path.dirname(
            os.path.abspath(__file__)
        )

        engine = os.path.join(
            folder,
            "motor",
        )

        if not os.path.isfile(engine):

            messagebox.showerror(
                APP,
                "No encuentro el motor:\n" + engine,
                parent=self,
            )

            return

        try:

            subprocess.Popen(
                [engine, self.path],
                cwd=os.path.dirname(self.path),
            )

        except OSError as error:

            messagebox.showerror(
                APP,
                "Error al ejecutar el motor:\n" + str(error),
                parent=self,
            )

    # ---------------------------------------------------------
    # ARCHIVOS RECIENTES
    # ---------------------------------------------------------

    def _add_recent(self, path, remove=False):

        recent = [
            item
            for item in self.cfg.get("recent", [])
            if item != path
        ]

        if not remove:
            recent.insert(0, path)

        self.cfg["recent"] = recent[:8]

        self._refresh_recent()

    def _refresh_recent(self):

        if not hasattr(self, "recent_menu"):
            return

        menu = self.recent_menu

        menu.delete(0, "end")

        recent = self.cfg.get("recent", [])

        if not recent:

            menu.add_command(
                label="(empty)",
                state="disabled",
            )

            return

        for path in recent:

            menu.add_command(
                label=os.path.basename(path),
                command=lambda p=path: self._open_recent(p),
            )

    def _open_recent(self, path):

        if self._confirm_discard():
            self.open_file(path)

    # ---------------------------------------------------------
    # CONFIGURACION
    # ---------------------------------------------------------

    def _save_cfg(self):

        self.cfg["geometry"] = self.geometry()

        self.cfg["font_size"] = self.font.cget("size")

        try:

            os.makedirs(
                os.path.dirname(CFG_PATH),
                exist_ok=True,
            )

            with open(
                CFG_PATH,
                "w",
                encoding="utf-8",
            ) as file:

                json.dump(
                    self.cfg,
                    file,
                    indent=1,
                )

        except OSError:
            pass

    # ---------------------------------------------------------
    # CERRAR
    # ---------------------------------------------------------

    def on_close(self):

        if not self._confirm_discard():
            return

        self._save_cfg()

        self.destroy()


# -------------------------------------------------------------
# MAIN
# -------------------------------------------------------------

def main():

    ctk.set_appearance_mode("dark")
    ctk.set_default_color_theme("blue")

    path = (
        sys.argv[1]
        if len(sys.argv) > 1
        else None
    )

    BlitzIDE(path).mainloop()


if __name__ == "__main__":
    main()
