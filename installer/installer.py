#!/usr/bin/env python3
"""Rayman 1 Co-op setup: copies the game files from your Rayman Forever folder next to the
co-op build, creates a shortcut and starts the game. Run without arguments for the window,
or `installer.py --game PATH` to install from a terminal."""
import argparse
import os
from pathlib import Path
import plistlib
import queue
import secrets
import shutil
import stat
import subprocess
import sys
import threading

NAME = "Rayman 1 Co-op"
ROOT_FILES = ("VIGNET.DAT", "RAY.LNG", "SNDH8B.DAT", "SNDD8B.DAT", "SNDVIG.DAT")
PCMAP_FILES = ("ALLFIX.DAT", "BRAY.DAT")
BINARY = "rayverse.exe" if sys.platform == "win32" else "rayverse"


def payload_dir():
    if getattr(sys, "frozen", False):
        return Path(sys._MEIPASS) / "payload"
    return Path(__file__).resolve().parent.parent / ".build" / "bin"


def home():
    return Path.home()


def data_dir():
    if sys.platform == "win32":
        return Path(os.environ.get("LOCALAPPDATA", home() / "AppData" / "Local")) / "Programs" / NAME
    if sys.platform == "darwin":
        return home() / "Library" / "Application Support" / NAME
    return Path(os.environ.get("XDG_DATA_HOME") or home() / ".local" / "share") / "rayman1-coop"


def mac_app():
    return home() / "Applications" / f"{NAME}.app"


def child(directory, name):
    try:
        return next((p for p in directory.iterdir() if p.name.casefold() == name.casefold()), None)
    except OSError:
        return None


def find_game(source):
    """Find the folder holding PCMAP and VIGNET.DAT anywhere a few levels below `source`."""
    source = Path(source).expanduser()
    if source.is_file():
        source = source.parent
    if not source.is_dir():
        raise ValueError("That isn't a folder.")
    for directory, folders, _ in os.walk(source):
        here = Path(directory)
        pcmap = child(here, "PCMAP")
        if pcmap and pcmap.is_dir() and child(here, "VIGNET.DAT"):
            missing = [f"PCMAP/{n}" for n in PCMAP_FILES if not child(pcmap, n)]
            missing += [n for n in ROOT_FILES if not child(here, n)]
            if missing:
                raise ValueError("Some game files are missing: " + ", ".join(missing))
            return here
        if len(here.relative_to(source).parts) >= 6:
            folders[:] = []
    raise ValueError("No Rayman Forever game files found there (looking for PCMAP and VIGNET.DAT).")


def game_files(game):
    """(source, relative target) for every file the game reads."""
    pcmap = child(game, "PCMAP")
    for path in sorted(pcmap.rglob("*")):
        if path.is_file() and path.suffix.upper() in (".DAT", ".LEV", ".WLD"):
            yield path, Path("PCMAP", *(part.upper() for part in path.relative_to(pcmap).parts))
    for name in ROOT_FILES:
        yield child(game, name), Path(name)
    music = child(game, "Music") or child(game.parent, "Music")
    if music and music.is_dir():
        for path in sorted(music.iterdir()):
            if path.is_file() and path.suffix.lower() == ".ogg":
                yield path, Path("Music", path.name.lower())


def account_id(target):
    path = target / "account.txt"
    try:
        value = int(path.read_text().strip())
        if 0 < value < 2**31:
            return value
    except (OSError, ValueError):
        pass
    value = secrets.randbelow(2**31 - 2) + 1
    path.write_text(f"{value}\n")
    return value


def install(game, progress=lambda done, total: None, shortcuts=True):
    """Copy the game files and the co-op build, then add a shortcut. Returns the launch command."""
    target = data_dir()
    files = list(game_files(game))
    binary = payload_dir() / BINARY
    if not binary.is_file():
        raise ValueError(f"The co-op build is missing from this setup ({binary}).")
    target.mkdir(parents=True, exist_ok=True)
    for done, (source, relative) in enumerate(files):
        destination = target / relative
        destination.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(source, destination)
        progress(done + 1, len(files) + 1)
    account = account_id(target)
    args = ["--coop-menu", str(account)]

    if sys.platform == "darwin":
        app = mac_app()
        shutil.rmtree(app, ignore_errors=True)
        (app / "Contents" / "MacOS").mkdir(parents=True)
        (app / "Contents" / "Resources").mkdir()
        installed = app / "Contents" / "Resources" / BINARY
        launcher = app / "Contents" / "MacOS" / "rayman1-coop"
        launcher.write_text(
            "#!/bin/sh\n"
            f'cd "$HOME/Library/Application Support/{NAME}" || exit 1\n'
            f'exec "$(dirname "$0")/../Resources/{BINARY}" {" ".join(args)}\n'
        )
        launcher.chmod(0o755)
        with open(app / "Contents" / "Info.plist", "wb") as plist:
            plistlib.dump({
                "CFBundleName": NAME,
                "CFBundleDisplayName": NAME,
                "CFBundleIdentifier": "io.github.rayman1-coop",
                "CFBundleExecutable": "rayman1-coop",
                "CFBundlePackageType": "APPL",
                "CFBundleVersion": "1",
                "LSMinimumSystemVersion": "11.0",
                "NSHighResolutionCapable": True,
            }, plist)
        command = ["open", str(app)]
    else:
        installed = target / BINARY
        command = [str(installed), *args]

    shutil.copyfile(binary, installed)
    installed.chmod(installed.stat().st_mode | stat.S_IXUSR | stat.S_IXGRP | stat.S_IXOTH)
    if shortcuts:
        if sys.platform == "win32":
            windows_shortcuts(installed, args, target)
        elif sys.platform != "darwin":
            linux_shortcut(installed, args, target)
    progress(len(files) + 1, len(files) + 1)
    return command, target


def windows_shortcuts(binary, args, target):
    script = (
        "$shell = New-Object -ComObject WScript.Shell;"
        "foreach ($dir in @([Environment]::GetFolderPath('Programs'), [Environment]::GetFolderPath('Desktop'))) {"
        "  $link = $shell.CreateShortcut((Join-Path $dir ($env:RC_NAME + '.lnk')));"
        "  $link.TargetPath = $env:RC_BINARY; $link.Arguments = $env:RC_ARGS;"
        "  $link.WorkingDirectory = $env:RC_DIR; $link.Save() }"
    )
    env = dict(os.environ, RC_NAME=NAME, RC_BINARY=str(binary), RC_ARGS=" ".join(args), RC_DIR=str(target))
    subprocess.run(["powershell", "-NoProfile", "-NonInteractive", "-Command", script], env=env, check=True,
                   creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0))


def linux_shortcut(binary, args, target):
    applications = Path(os.environ.get("XDG_DATA_HOME") or home() / ".local" / "share") / "applications"
    applications.mkdir(parents=True, exist_ok=True)
    (applications / "rayman1-coop.desktop").write_text(
        "[Desktop Entry]\n"
        "Type=Application\n"
        f"Name={NAME}\n"
        "Comment=Rayman 1 with online co-op\n"
        f'Exec="{binary}" {" ".join(args)}\n'
        f"Path={target}\n"
        "Terminal=false\n"
        "Categories=Game;\n"
    )


def play(command, target):
    kwargs = {"cwd": target, "start_new_session": True}
    if sys.platform == "win32":
        kwargs = {"cwd": target, "creationflags": subprocess.DETACHED_PROCESS}
    subprocess.Popen(command, stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, **kwargs)


def where_to_find_it():
    if sys.platform == "win32":
        return "Start it any time from the Start menu or your desktop."
    if sys.platform == "darwin":
        return "Start it any time from Launchpad or ~/Applications."
    return "Start it any time from your app launcher."


def gui():
    import tkinter as tk
    from tkinter import filedialog, font, ttk
    try:
        from tkinterdnd2 import DND_FILES, TkinterDnD
        window = TkinterDnD.Tk()
    except Exception:
        DND_FILES = None
        window = tk.Tk()

    window.title(f"{NAME} Setup")
    window.geometry("520x330")
    window.resizable(False, False)
    events = queue.Queue()
    state = {"game": None, "command": None}

    frame = ttk.Frame(window, padding=20)
    frame.pack(fill="both", expand=True)
    title_font = font.nametofont("TkDefaultFont").copy()
    title_font.configure(size=16, weight="bold")
    ttk.Label(frame, text=NAME, font=title_font).pack(anchor="w")
    ttk.Label(frame, text="Bring your own Rayman Forever. This copies its game files, nothing is uploaded.",
              wraplength=480).pack(anchor="w", pady=(4, 12))

    hint = "Drop your Rayman Forever folder here\nor click to choose it" if DND_FILES else "Click to choose your Rayman Forever folder"
    drop = tk.Label(frame, text=hint, relief="groove", borderwidth=2, height=5, cursor="hand2")
    drop.pack(fill="x")
    status = ttk.Label(frame, text="", wraplength=480)
    status.pack(anchor="w", pady=(10, 6))
    bar = ttk.Progressbar(frame, mode="determinate")
    buttons = ttk.Frame(frame)
    buttons.pack(side="bottom", fill="x")
    install_button = ttk.Button(buttons, text="Install", state="disabled")
    install_button.pack(side="right")
    play_button = ttk.Button(buttons, text="Play")

    def choose(path):
        try:
            state["game"] = find_game(path)
        except (OSError, ValueError) as error:
            state["game"] = None
            status.config(text=str(error), foreground="#b00020")
            install_button.config(state="disabled")
            return
        drop.config(text=str(state["game"]))
        status.config(text="Found your game files. Ready to install.", foreground="")
        install_button.config(state="normal")

    def browse(_event=None):
        path = filedialog.askdirectory(title="Choose your Rayman Forever folder", mustexist=True)
        if path:
            choose(path)

    def worker(game):
        try:
            command, target = install(game, progress=lambda done, total: events.put(("progress", done, total)))
            events.put(("done", command, target))
        except Exception as error:
            events.put(("error", str(error)))

    def start_install():
        install_button.config(state="disabled")
        drop.unbind("<Button-1>")
        bar.pack(fill="x")
        status.config(text="Installing...", foreground="")
        threading.Thread(target=worker, args=(state["game"],), daemon=True).start()

    def poll():
        while not events.empty():
            event = events.get()
            if event[0] == "progress":
                bar.config(maximum=event[2], value=event[1])
            elif event[0] == "done":
                state["command"] = event[1:]
                status.config(text="Done. " + where_to_find_it())
                install_button.pack_forget()
                play_button.pack(side="right")
            else:
                status.config(text="Install failed: " + event[1], foreground="#b00020")
                install_button.config(state="normal")
                drop.bind("<Button-1>", browse)
        window.after(100, poll)

    def start_game():
        play(*state["command"])
        window.destroy()

    drop.bind("<Button-1>", browse)
    install_button.config(command=start_install)
    play_button.config(command=start_game)
    if DND_FILES:
        drop.drop_target_register(DND_FILES)
        drop.dnd_bind("<<Drop>>", lambda event: choose(window.tk.splitlist(event.data)[0]))
    poll()
    window.mainloop()


def main():
    parser = argparse.ArgumentParser(description=f"Install {NAME} from your Rayman Forever folder.")
    parser.add_argument("--game", help="Rayman Forever folder; without it the setup window opens")
    parser.add_argument("--no-shortcuts", action="store_true", help="don't add menu or desktop shortcuts")
    parser.add_argument("--play", action="store_true", help="start the game after installing")
    args = parser.parse_args()
    if not args.game:
        gui()
        return
    try:
        game = find_game(args.game)
        command, target = install(game, shortcuts=not args.no_shortcuts)
    except (OSError, ValueError) as error:
        parser.exit(1, f"setup: {error}\n")
    print(f"installed to {target}")
    if args.play:
        play(command, target)


if __name__ == "__main__":
    main()
