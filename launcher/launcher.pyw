"""Rogue Strike, the Rebel Strike launcher: play the disc or the build made here. Open it with play.bat."""
import ctypes
import json
import random
import re
import subprocess
import threading
import tkinter as tk
import webbrowser
from pathlib import Path
from tkinter import filedialog, messagebox

import dolphin

SPACE, PANEL, HOVER, LINE = "#080b14", "#121829", "#1c2540", "#2a3454"
TEXT, DIM, YELLOW, RED, GREEN = "#eef1f8", "#8d98b3", "#ffd23f", "#ff6b5e", "#4fc36a"
FONT = "Segoe UI"
WIDTH, HEIGHT = 720, 516
HEADER = 176                                 # height of the starry part with the logo


def read_progress():
    """(percent text, fraction) from the progress map, or None."""
    try:
        page = (dolphin.ROOT / "docs/progress.html").read_text(encoding="utf-8")
        text = json.loads(re.search(r'"pct":("[^"]+")', page)[1])
        return text, float(text.rstrip("%")) / 100
    except (OSError, TypeError, ValueError):
        return None


class Launcher:
    def __init__(self, root):
        self.root, self.settings = root, dolphin.load_settings()
        self.game = self.building = None
        self.build_result = []
        self.scale = root.winfo_fpixels("1i") / 96
        root.title("Rogue Strike")
        root.resizable(False, False)
        self.canvas = tk.Canvas(root, width=self.px(WIDTH), height=self.px(HEIGHT), bg=SPACE, highlightthickness=0)
        self.canvas.pack()
        self.draw_stars()
        self.draw_logo()

        self.play_disc = self.button("Play the disc", lambda: self.play(False), 32, 186, 320, 54, big=True)
        self.play_built = self.button("Play the decomp build", lambda: self.play(True), 368, 186, 320, 54, big=True)
        self.disc_note = self.text(32, 254, "", 9, DIM)
        self.built_note = self.text(368, 254, "", 9, DIM)

        self.fullscreen = tk.BooleanVar(value=self.settings["fullscreen"])
        self.check = tk.Checkbutton(root, variable=self.fullscreen, command=self.options_changed, indicatoron=False,
                                    bg=SPACE, fg=TEXT, selectcolor=SPACE, activebackground=SPACE, relief="flat",
                                    activeforeground=YELLOW, offrelief="flat", overrelief="flat", font=(FONT, 11),
                                    bd=0, highlightthickness=1, highlightbackground=SPACE, highlightcolor=YELLOW)
        self.canvas.create_window(self.px(30), self.px(302), window=self.check, anchor="w")
        self.text(368, 302, "Resolution", 10, TEXT)
        self.resolution = tk.StringVar(value=dolphin.RESOLUTIONS[self.settings["resolution"]])
        menu = tk.OptionMenu(root, self.resolution, *dolphin.RESOLUTIONS, command=lambda _: self.options_changed())
        menu.config(bg=PANEL, fg=TEXT, activebackground=HOVER, activeforeground=TEXT, font=(FONT, 10), bd=0,
                    highlightthickness=1, highlightbackground=LINE, highlightcolor=YELLOW, anchor="w")
        menu["menu"].config(bg=PANEL, fg=TEXT, activebackground=HOVER, activeforeground=YELLOW, font=(FONT, 10), bd=0)
        self.place(menu, 460, 286, 228, 32)

        self.paths = {}
        for y, key, label, choose in ((344, "disc", "Disc", self.choose_disc),
                                      (380, "dolphin", "Dolphin", self.choose_dolphin)):
            self.text(32, y + 14, label, 10, TEXT)
            self.paths[key] = self.text(104, y + 14, "", 9, DIM)
            self.button("Change", choose, 598, y, 90, 28)

        self.canvas.create_line(self.px(32), self.px(428), self.px(688), self.px(428), fill=LINE)
        self.progress_text = self.text(32, 450, "", 10, TEXT)
        self.box(32, 466, 328, 6, LINE)
        self.progress_bar = self.box(32, 466, 0, 6, GREEN)
        self.button("Progress map", self.open_map, 440, 444, 120, 32)
        self.rebuild = self.button("Rebuild", self.start_build, 568, 444, 120, 32)
        self.status = self.text(32, 494, "", 9, DIM)

        self.refresh()
        root.bind("<FocusIn>", lambda e: e.widget is root and self.refresh())

    # Drawing. Sizes are for a 100% display and scaled from there.
    def px(self, n):
        return round(n * self.scale)

    def text(self, x, y, text, size, color, weight="normal"):
        return self.canvas.create_text(self.px(x), self.px(y), text=text, anchor="w", fill=color,
                                       font=(FONT, size, weight))

    def box(self, x, y, w, h, color):
        return self.canvas.create_rectangle(*map(self.px, (x, y, x + w, y + h)), fill=color, width=0)

    def place(self, widget, x, y, w, h):
        self.canvas.create_window(self.px(x), self.px(y), window=widget, anchor="nw", width=self.px(w),
                                  height=self.px(h))

    def button(self, label, action, x, y, w, h, big=False):
        b = tk.Button(self.root, text=label, command=action, bg=PANEL, fg=YELLOW if big else TEXT, relief="flat",
                      activebackground=HOVER, activeforeground=YELLOW, disabledforeground="#59637d", bd=0,
                      font=(FONT, 14, "bold") if big else (FONT, 10), highlightthickness=1,
                      highlightbackground=LINE, highlightcolor=YELLOW)
        b.bind("<Enter>", lambda _: b["state"] == "normal" and b.config(bg=HOVER))
        b.bind("<Leave>", lambda _: b.config(bg=PANEL))
        b.bind("<Return>", lambda _: b.invoke())
        self.place(b, x, y, w, h)
        return b

    def draw_stars(self):
        rng = random.Random(3)
        for _ in range(60):
            x, y = rng.uniform(0, WIDTH), rng.uniform(0, HEADER)     # clear of the labels below
            self.box(x, y, *[rng.choice((1, 1, 1, 2))] * 2, rng.choice(("#27304a", "#3b4666", "#6f7b9c")))

    def draw_logo(self):
        """The newest .png in this folder, or the name in plain text. Pillow, if installed, makes it smoother."""
        x, y, width, height = self.px(WIDTH / 2), self.px(HEADER / 2), self.px(WIDTH - 64), self.px(HEADER - 24)
        try:
            path = max(Path(__file__).parent.glob("*.png"), key=lambda p: p.stat().st_mtime)
            try:
                from PIL import Image, ImageTk
                with Image.open(path) as f:
                    logo = f.convert("RGBA")
                logo = logo.crop(logo.getchannel("A").getbbox())
                fit = min(width / logo.width, height / logo.height)
                size = max(1, round(logo.width * fit)), max(1, round(logo.height * fit))
                self.logo = ImageTk.PhotoImage(logo.resize(size, Image.Resampling.LANCZOS))
            except ImportError:
                logo = tk.PhotoImage(file=path)
                self.logo = logo.subsample(max(1, -(-logo.width() // width), -(-logo.height() // height)))
            self.canvas.create_image(x, y, image=self.logo)
        except (OSError, ValueError, tk.TclError):       # no logo, or one that can't be read
            self.canvas.create_text(x, y, text="ROGUE STRIKE", fill=YELLOW, font=(FONT, 34, "bold"))

    # State
    def set(self, item, text, color=DIM):
        self.canvas.itemconfig(item, text=text, fill=color)

    def refresh(self):
        self.check.config(text=("\u2611" if self.fullscreen.get() else "\u2610") + "  Fullscreen")
        disc, exe = self.settings["disc"], self.settings["dolphin"]
        disc_error = dolphin.check_disc(disc)
        exe_error = None if Path(exe).is_file() else "Choose Dolphin.exe"
        for key, error in (("disc", disc_error), ("dolphin", exe_error)):
            path = self.settings[key]
            shown = path if len(path) <= 74 else f"{path[:28]}...{path[-43:]}"
            self.set(self.paths[key], error or shown, RED if error else DIM)
        dol, matches = dolphin.built_dol()
        self.set(self.disc_note, "The original game, straight from your disc")
        if not dol:
            self.set(self.built_note, "Not built yet. Press Rebuild")
        elif matches:
            self.set(self.built_note, "Your build. Identical to the original")
        else:
            self.set(self.built_note, "Your build. Differs from the original", YELLOW)
        ready = not (disc_error or exe_error or self.game)
        self.play_disc.config(state="normal" if ready else "disabled")
        self.play_built.config(state="normal" if ready and dol and not self.building else "disabled")
        self.rebuild.config(state="disabled" if self.building else "normal")
        progress = read_progress()
        self.set(self.progress_text, f"{progress[0]} of the game code decompiled" if progress else
                 "No progress map yet", TEXT)
        self.canvas.coords(self.progress_bar, *map(self.px, (32, 466, 32 + 328 * (progress[1] if progress else 0), 472)))

    def save(self):
        try:
            dolphin.save_settings(self.settings)
        except OSError as e:
            self.set(self.status, f"Settings not saved: {e}", RED)

    def options_changed(self):
        self.settings["fullscreen"] = self.fullscreen.get()
        self.settings["resolution"] = dolphin.RESOLUTIONS.index(self.resolution.get())
        self.save()
        self.refresh()

    def choose(self, key, title, kinds):
        old = Path(self.settings[key]).parent if self.settings[key] else Path.home()
        path = filedialog.askopenfilename(title=title, filetypes=kinds, initialdir=old)
        if path:
            self.settings[key] = str(Path(path))
            self.save()
            self.refresh()

    def choose_disc(self):
        self.choose("disc", "Your Rebel Strike disc image", [("GameCube disc", "*.iso *.gcm")])

    def choose_dolphin(self):
        self.choose("dolphin", "Dolphin.exe", [("Dolphin", "Dolphin.exe")])

    # Actions
    def play(self, built):
        dol = dolphin.built_dol()[0] if built else None
        if built and not dol:
            return self.refresh()
        try:
            self.game = dolphin.play(self.settings, dol)
        except (OSError, ValueError) as e:
            messagebox.showerror("Rogue Strike", f"The game did not start.\n\n{e}")
            return
        self.set(self.status, f"Playing {'the decomp build' if built else 'the disc'}. Close Dolphin to come back.")
        self.refresh()
        self.root.iconify()
        self.root.after(500, self.watch_game)

    def watch_game(self):
        code = self.game.poll()
        if code is None:
            self.root.after(500, self.watch_game)
            return
        self.game = None
        self.set(self.status, "" if code == 0 else f"Dolphin stopped with code {code}", DIM if code == 0 else RED)
        self.root.deiconify()
        self.refresh()

    def start_build(self):
        ninja = dolphin.ROOT / "tools/vendor/ninja/ninja.exe"
        if not ninja.is_file() or not (dolphin.ROOT / "build.ninja").is_file():
            self.set(self.status, "Can't build yet: follow Setup in README.md first", RED)
            return
        self.build_result = []
        self.building = threading.Thread(target=self.run_build, args=(ninja,), daemon=True)
        self.building.start()
        self.set(self.status, "Building...")
        self.refresh()
        self.root.after(200, self.watch_build)

    def run_build(self, ninja):
        try:
            done = subprocess.run([str(ninja)], cwd=dolphin.ROOT, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                                  creationflags=subprocess.CREATE_NO_WINDOW)
            self.build_result = [done.returncode, done.stdout.decode(errors="replace")]
        except OSError as e:
            self.build_result = [1, str(e)]

    def watch_build(self):
        if self.building.is_alive():
            self.root.after(200, self.watch_build)
            return
        self.building = None
        code, output = self.build_result or [1, "the build did not finish"]
        if code == 0:
            self.set(self.status, "Built: identical to the original", GREEN)
        elif "DIFFERS from retail" in output:
            self.set(self.status, "Built, but it differs from the original. You can still play it", YELLOW)
        else:
            log = dolphin.WORK / "build.log"
            log.parent.mkdir(parents=True, exist_ok=True)
            log.write_text(output, encoding="utf-8")
            self.set(self.status, "The build failed. Details are in build/launcher/build.log", RED)
        self.refresh()

    def open_map(self):
        webbrowser.open((dolphin.ROOT / "docs/progress.html").as_uri())


def main():
    try:
        ctypes.windll.shcore.SetProcessDpiAwareness(1)
    except (AttributeError, OSError):
        pass
    root = tk.Tk()
    Launcher(root)
    root.mainloop()


if __name__ == "__main__":
    main()
