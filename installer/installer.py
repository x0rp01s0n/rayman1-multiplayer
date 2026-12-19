#!/usr/bin/env python3
"""Rayman 1 Co-op setup: copies the game files from your Rayman Forever folder (or unpacks them
from the GOG installer) next to the co-op build, creates a shortcut and starts the game.
Run without arguments for the window, or `installer.py --game PATH` to install from a terminal."""
import argparse
import base64
import contextlib
import os
from pathlib import Path
import plistlib
import queue
import secrets
import shutil
import stat
import subprocess
import sys
import tempfile
import threading
import webbrowser

import icon

NAME = "Rayman 1 Co-op"
APP_VERSION = "v1.0.4"
GOG_URL = "https://www.gog.com/en/game/rayman_forever"
ROOT_FILES = ("VIGNET.DAT", "RAY.LNG", "SNDH8B.DAT", "SNDD8B.DAT", "SNDVIG.DAT")
PCMAP_FILES = ("ALLFIX.DAT", "BRAY.DAT")
BINARY = "rayman1-coop.exe" if sys.platform == "win32" else "rayman1-coop"
OLD_BINARY = "rayverse.exe" if sys.platform == "win32" else "rayverse"   # name used up to 1.0.2
NOTICES = ("LICENSE", "THIRD_PARTY.txt")
INNOEXTRACT = "innoextract.exe" if sys.platform == "win32" else "innoextract"
NO_WINDOW = getattr(subprocess, "CREATE_NO_WINDOW", 0)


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
    """/Applications when we may write there (admin accounts can), else ~/Applications."""
    import pwd
    system = Path("/Applications")
    # with HOME pointing elsewhere (a test run) the app stays inside that home
    if os.access(system, os.W_OK) and home() == Path(pwd.getpwuid(os.getuid()).pw_dir):
        return system / f"{NAME}.app"
    return home() / "Applications" / f"{NAME}.app"


def child(directory, name):
    try:
        return next((p for p in directory.iterdir() if p.name.casefold() == name.casefold()), None)
    except OSError:
        return None


def is_installer(path):
    return Path(path).is_file() and Path(path).suffix.lower() == ".exe"


def unpack_installer(installer, destination):
    """Unpack a GOG Rayman Forever installer without running it."""
    tool = payload_dir() / INNOEXTRACT
    if not tool.is_file():
        tool = shutil.which("innoextract")
        if tool is None:
            raise ValueError("Can't unpack installers with this setup. Install the game and choose its folder instead.")
    result = subprocess.run([str(tool), "--extract", "--silent", "--output-dir", str(destination), str(installer)],
                            stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL, stderr=subprocess.PIPE,
                            text=True, creationflags=NO_WINDOW)
    if result.returncode != 0:
        detail = result.stderr.strip().splitlines()
        raise ValueError("Couldn't unpack that installer" + (f": {detail[-1]}" if detail else "."))


@contextlib.contextmanager
def game_source(source, status=lambda text: None):
    """Yields the game folder for `source`, unpacking it first if it's an installer."""
    if not is_installer(source):
        yield find_game(source)
        return
    with tempfile.TemporaryDirectory(prefix="rayman1-coop-") as temp:
        status("Unpacking the installer...")
        unpack_installer(source, temp)
        yield find_game(temp)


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


def new_version():
    """Return the version bundled with this setup, falling back to APP_VERSION."""
    try:
        text = (payload_dir() / "version.txt").read_text().strip()
        if text:
            return text
    except OSError:
        pass
    return APP_VERSION


def installed_version(target):
    """Return the version installed in `target`, or a best-effort label for older installs."""
    try:
        text = (target / "version.txt").read_text().strip()
        if text:
            return text
    except OSError:
        pass
    if (target / OLD_BINARY).is_file():
        return "v1.0.2 or earlier"
    if (target / BINARY).is_file():
        return "an earlier version"
    return None


def short_path(path):
    """Format `path` concisely using %LOCALAPPDATA% (Windows) or ~ (Linux/macOS)."""
    p = Path(path)
    if sys.platform == "win32":
        local = os.environ.get("LOCALAPPDATA")
        if local:
            try:
                rel = p.relative_to(Path(local))
                return f"%LOCALAPPDATA%\\{rel}"
            except ValueError:
                pass
    try:
        rel = p.relative_to(home())
        return "~" if str(rel) == "." else f"~/{rel}"
    except ValueError:
        return str(p)


def existing_install():
    """Return data_dir() if it already holds valid Rayman Forever game files, else None."""
    target = data_dir()
    if not target.is_dir():
        return None
    try:
        found = find_game(target)
        return target if found.resolve() == target.resolve() else None
    except (OSError, ValueError):
        return None


def install(game=None, progress=lambda done, total: None, shortcuts=True):
    """Copy the game files (unless updating in place) and the co-op build, then add a shortcut."""
    target = data_dir()
    binary = payload_dir() / BINARY
    if not binary.is_file():
        raise ValueError(f"The co-op build is missing from this setup ({binary}).")
    copy_game = game is not None and Path(game).resolve() != target.resolve()
    files = list(game_files(game)) if copy_game else []
    target.mkdir(parents=True, exist_ok=True)
    for done, (source, relative) in enumerate(files):
        destination = target / relative
        destination.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(source, destination)
        progress(done + 1, len(files) + 1)
    account = account_id(target)
    args = ["--coop-menu", str(account)]
    try:
        icons = icon.write_icons(target, target)
    except OSError:
        icons = {}

    if sys.platform == "darwin":
        app = mac_app()
        for old in {app, home() / "Applications" / f"{NAME}.app"}:
            shutil.rmtree(old, ignore_errors=True)
        (app / "Contents" / "MacOS").mkdir(parents=True)
        (app / "Contents" / "Resources").mkdir()
        if "icns" in icons:
            shutil.copyfile(icons["icns"], app / "Contents" / "Resources" / "AppIcon.icns")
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
                "CFBundleIconFile": "AppIcon",
                "CFBundlePackageType": "APPL",
                "CFBundleVersion": "1",
                "LSMinimumSystemVersion": "11.0",
                "NSHighResolutionCapable": True,
            }, plist)
        command = ["open", str(app)]
    else:
        installed = target / BINARY
        command = [str(installed), *args]
        with contextlib.suppress(OSError):
            (target / OLD_BINARY).unlink()

    try:
        shutil.copyfile(binary, installed)
    except PermissionError as error:
        raise ValueError("Could not replace the game binary — please close Rayman 1 Co-op first and try again.") from error
    if sys.platform == "win32" and icons.get("ico"):
        try:
            embed_windows_icon(installed, icons["ico"])
        except OSError:
            pass                                       # only cosmetic
    for notice in NOTICES:
        if (payload_dir() / notice).is_file():
            shutil.copyfile(payload_dir() / notice, target / notice)
    (target / "version.txt").write_text(f"{new_version()}\n")
    installed.chmod(installed.stat().st_mode | stat.S_IXUSR | stat.S_IXGRP | stat.S_IXOTH)
    if shortcuts:
        if sys.platform == "win32":
            windows_shortcuts(installed, args, target, icons.get("ico"))
        elif sys.platform != "darwin":
            linux_shortcut(installed, args, target, icons.get("png"))
    progress(len(files) + 1, len(files) + 1)
    return command, target


def embed_windows_icon(exe, ico_file):
    """Puts the icon into the exe's resources, which Explorer and the taskbar show for it."""
    import ctypes
    from ctypes import wintypes
    import struct
    data = Path(ico_file).read_bytes()
    _, _, count = struct.unpack_from("<HHH", data)
    group = struct.pack("<HHH", 0, 1, count)
    images = []
    for index in range(count):
        width, height, colors, _, planes, bits, size, offset = struct.unpack_from("<BBBBHHII", data, 6 + 16 * index)
        group += struct.pack("<BBBBHHIH", width, height, colors, 0, planes, bits, size, index + 1)
        images.append(data[offset:offset + size])
    kernel32 = ctypes.WinDLL("kernel32", use_last_error=True)
    kernel32.BeginUpdateResourceW.restype = wintypes.HANDLE
    kernel32.UpdateResourceW.argtypes = (wintypes.HANDLE, ctypes.c_void_p, ctypes.c_void_p, wintypes.WORD,
                                         ctypes.c_char_p, wintypes.DWORD)
    kernel32.EndUpdateResourceW.argtypes = (wintypes.HANDLE, wintypes.BOOL)
    handle = kernel32.BeginUpdateResourceW(str(exe), False)
    if not handle:
        raise ctypes.WinError(ctypes.get_last_error())
    ok = all(kernel32.UpdateResourceW(handle, 3, index + 1, 0, image, len(image))        # RT_ICON
             for index, image in enumerate(images))
    ok = ok and kernel32.UpdateResourceW(handle, 14, 1, 0, group, len(group))            # RT_GROUP_ICON
    if not kernel32.EndUpdateResourceW(handle, not ok) or not ok:
        raise ctypes.WinError(ctypes.get_last_error())


def windows_shortcuts(binary, args, target, icon_file=None):
    script = (
        "$shell = New-Object -ComObject WScript.Shell;"
        "foreach ($dir in @([Environment]::GetFolderPath('Programs'), [Environment]::GetFolderPath('Desktop'))) {"
        "  $link = $shell.CreateShortcut((Join-Path $dir ($env:RC_NAME + '.lnk')));"
        "  $link.TargetPath = $env:RC_BINARY; $link.Arguments = $env:RC_ARGS;"
        "  $link.WorkingDirectory = $env:RC_DIR;"
        "  if ($env:RC_ICON) { $link.IconLocation = $env:RC_ICON + ',0' }; $link.Save() }"
    )
    env = dict(os.environ, RC_NAME=NAME, RC_BINARY=str(binary), RC_ARGS=" ".join(args), RC_DIR=str(target),
               RC_ICON=str(icon_file or ""))
    subprocess.run(["powershell", "-NoProfile", "-NonInteractive", "-Command", script], env=env, check=True,
                   creationflags=NO_WINDOW)


def linux_shortcut(binary, args, target, icon_file=None):
    applications = Path(os.environ.get("XDG_DATA_HOME") or home() / ".local" / "share") / "applications"
    applications.mkdir(parents=True, exist_ok=True)
    (applications / "rayman1-coop.desktop").write_text(
        "[Desktop Entry]\n"
        "Type=Application\n"
        f"Name={NAME}\n"
        "Comment=Rayman 1 with online co-op\n"
        f'Exec="{binary}" {" ".join(args)}\n'
        f"Path={target}\n"
        + (f"Icon={icon_file}\n" if icon_file else "")
        + f"StartupWMClass={Path(binary).name}\n"
        + "Terminal=false\n"
        "Categories=Game;\n"
    )
    # most launchers notice the new entry on their own, this nudges the ones that keep a cache
    if shutil.which("update-desktop-database"):
        subprocess.run(["update-desktop-database", str(applications)],
                       stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)


def play(command, target):
    kwargs = {"cwd": target, "start_new_session": True}
    if sys.platform == "win32":
        kwargs = {"cwd": target, "creationflags": subprocess.DETACHED_PROCESS}
    subprocess.Popen(command, stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, **kwargs)


def where_to_find_it():
    if sys.platform == "win32":
        return "Start it any time from the Start menu or your desktop."
    if sys.platform == "darwin":
        return "Start it any time from Launchpad or your Applications folder."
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
    window.iconphoto(True, tk.PhotoImage(data=base64.b64encode(icon.png(icon.draw(setup=True), 2))))
    window.geometry("540x430")
    window.resizable(False, False)
    events = queue.Queue()
    state = {"source": None, "command": None, "busy": False, "is_update": False}

    frame = ttk.Frame(window, padding=20)
    frame.pack(fill="both", expand=True)
    title_font = font.nametofont("TkDefaultFont").copy()
    title_font.configure(size=16, weight="bold")
    ttk.Label(frame, text=NAME, font=title_font).pack(anchor="w")

    install_intro = ttk.Frame(frame)
    install_intro.pack(fill="x", pady=(4, 10))
    ttk.Label(
        install_intro,
        text="You need your own copy of Rayman Forever to install this (no game files are included).",
        wraplength=500,
        justify="left",
    ).pack(anchor="w")
    link_font = font.nametofont("TkDefaultFont").copy()
    link_font.configure(underline=True)
    gog_link = tk.Label(
        install_intro,
        text="Get Rayman Forever on GOG (use Offline backup game installers)",
        font=link_font,
        fg="#1a5fb4",
        cursor="hand2",
    )
    gog_link.pack(anchor="w", pady=(3, 6))
    gog_link.bind("<Button-1>", lambda _event: webbrowser.open(GOG_URL))
    ttk.Label(
        install_intro,
        text="1. Drag & drop the GOG installer (e.g. setup_rayman_forever_1.21_(28045).exe) below — don't run it.\n"
             "2. Or choose an already-installed Rayman Forever folder instead.",
        wraplength=500,
        justify="left",
    ).pack(anchor="w")

    hint = ("Drag & drop setup_rayman_forever_1.21_(28045).exe here\n(or an installed Rayman Forever folder)"
            if DND_FILES
            else "Choose setup_rayman_forever_1.21_(28045).exe or your Rayman Forever folder below")
    drop = tk.Label(frame, text=hint, relief="groove", borderwidth=2, height=4, wraplength=480)
    drop.pack(fill="x")
    choosers = ttk.Frame(frame)
    choosers.pack(fill="x", pady=(8, 0))
    installer_button = ttk.Button(choosers, text="Choose GOG installer...")
    installer_button.pack(side="left")
    folder_button = ttk.Button(choosers, text="Choose game folder...")
    folder_button.pack(side="left", padx=(8, 0))
    status = ttk.Label(frame, text="", wraplength=500)
    status.pack(anchor="w", pady=(10, 6))
    bar = ttk.Progressbar(frame, mode="determinate")
    buttons = ttk.Frame(frame)
    buttons.pack(side="bottom", fill="x")
    install_button = ttk.Button(buttons, text="Install", state="disabled")
    install_button.pack(side="right")
    reinstall_instead_button = ttk.Button(buttons, text="Reinstall instead")
    update_yes_button = ttk.Button(buttons, text="Yes, update")
    update_no_button = ttk.Button(buttons, text="No")
    play_button = ttk.Button(buttons, text="Play")
    update_box = ttk.Frame(frame)
    update_label = ttk.Label(update_box, text="", wraplength=500, justify="left")
    update_label.pack(anchor="w", pady=(8, 4))

    def show_fresh_picker():
        update_box.pack_forget()
        reinstall_instead_button.pack_forget()
        update_yes_button.pack_forget()
        update_no_button.pack_forget()
        state["source"] = None
        state["is_update"] = False
        install_intro.pack(fill="x", pady=(4, 10), before=status)
        drop.pack(fill="x", before=status)
        choosers.pack(fill="x", pady=(8, 0), before=status)
        status.config(text="", foreground="")
        install_button.config(text="Install", state="disabled")
        install_button.pack(side="right")

    def choose(path):
        if state["busy"]:
            return
        try:
            if is_installer(path):
                state["source"] = Path(path)
                message = "Got the GOG installer. Its game files get unpacked when you install."
            else:
                state["source"] = find_game(path)
                message = "Found your game files. Ready to install."
        except (OSError, ValueError) as error:
            state["source"] = None
            state["is_update"] = False
            status.config(text=str(error), foreground="#b00020")
            install_button.config(text="Install", state="disabled")
            return
        state["is_update"] = False
        drop.config(text=str(state["source"]))
        status.config(text=message, foreground="")
        install_button.config(text="Install", state="normal")

    def browse_folder():
        path = filedialog.askdirectory(title="Choose your Rayman Forever folder", mustexist=True)
        if path:
            choose(path)

    def browse_installer():
        path = filedialog.askopenfilename(title="Choose the Rayman Forever GOG installer",
                                          filetypes=[("GOG installer", "*.exe"), ("All files", "*")])
        if path:
            choose(path)

    def set_busy(busy):
        state["busy"] = busy
        for button in (install_button, reinstall_instead_button, update_yes_button,
                       update_no_button, folder_button, installer_button):
            button.config(state="disabled" if busy else "normal")

    def worker(source, is_update):
        try:
            if is_update:
                events.put(("status", "Updating..."))
                command, target = install(None, progress=lambda done, total: events.put(("progress", done, total)))
            else:
                with game_source(source, status=lambda text: events.put(("status", text))) as game:
                    events.put(("status", "Installing..."))
                    command, target = install(game, progress=lambda done, total: events.put(("progress", done, total)))
            events.put(("done", command, target))
        except Exception as error:
            events.put(("error", str(error)))

    def start_install():
        set_busy(True)
        bar.pack(fill="x")
        status.config(text="Updating..." if state["is_update"] else "Installing...", foreground="")
        threading.Thread(target=worker, args=(state["source"], state["is_update"]), daemon=True).start()

    def poll():
        while not events.empty():
            event = events.get()
            if event[0] == "status":
                status.config(text=event[1])
            elif event[0] == "progress":
                bar.config(maximum=event[2], value=event[1])
            elif event[0] == "done":
                state["command"] = event[1:]
                prefix = "Updated. " if state["is_update"] else "Done. "
                status.config(text=prefix + where_to_find_it())
                install_button.pack_forget()
                reinstall_instead_button.pack_forget()
                update_yes_button.pack_forget()
                update_no_button.pack_forget()
                choosers.pack_forget()
                play_button.pack(side="right")
            else:
                verb = "Update failed: " if state["is_update"] else "Install failed: "
                status.config(text=verb + event[1], foreground="#b00020")
                set_busy(False)
        window.after(100, poll)

    def start_game():
        play(*state["command"])
        window.destroy()

    folder_button.config(command=browse_folder)
    installer_button.config(command=browse_installer)
    install_button.config(command=start_install)
    reinstall_instead_button.config(command=show_fresh_picker)
    update_yes_button.config(command=start_install)
    update_no_button.config(command=window.destroy)
    play_button.config(command=start_game)
    if DND_FILES:
        drop.drop_target_register(DND_FILES)
        drop.dnd_bind("<<Drop>>", lambda event: choose(window.tk.splitlist(event.data)[0]))
    existing = existing_install()
    if existing is not None:
        state["source"] = existing
        state["is_update"] = True
        old_ver = installed_version(existing)
        new_ver = new_version()
        where = short_path(existing)
        if old_ver:
            found_line = f"Found Rayman 1 Co-op ({old_ver}) in {where}."
        else:
            found_line = f"Found an existing Rayman 1 Co-op installation in {where}."
        if old_ver == new_ver:
            ask_line = f"Reinstall {new_ver}? Your saves and settings will be kept."
            yes_text = "Yes, reinstall"
        else:
            ask_line = f"Update to {new_ver}? Your saves and settings will be kept."
            yes_text = "Yes, update"
        install_intro.pack_forget()
        drop.pack_forget()
        choosers.pack_forget()
        install_button.pack_forget()
        update_label.config(text=f"{found_line}\n\n{ask_line}")
        update_box.pack(fill="x", before=status)
        reinstall_instead_button.pack(side="left")
        update_yes_button.config(text=yes_text)
        update_no_button.pack(side="right")
        update_yes_button.pack(side="right", padx=(0, 8))
    poll()
    window.mainloop()


def main():
    parser = argparse.ArgumentParser(description=f"Install {NAME} from your Rayman Forever folder or GOG installer.")
    parser.add_argument("--game", help="Rayman Forever folder or GOG installer; without it the setup window opens")
    parser.add_argument("--update", action="store_true", help="update an existing installation without recopying game files")
    parser.add_argument("--no-shortcuts", action="store_true", help="don't add menu or desktop shortcuts")
    parser.add_argument("--play", action="store_true", help="start the game after installing")
    args = parser.parse_args()
    if args.update:
        if existing_install() is None:
            parser.exit(1, "setup: no existing installation found to update.\n")
        try:
            command, target = install(None, shortcuts=not args.no_shortcuts)
        except (OSError, ValueError) as error:
            parser.exit(1, f"setup: {error}\n")
        print(f"updated {target}")
        if args.play:
            play(command, target)
        return
    if not args.game:
        gui()
        return
    try:
        with game_source(args.game, status=print) as game:
            command, target = install(game, shortcuts=not args.no_shortcuts)
    except (OSError, ValueError) as error:
        parser.exit(1, f"setup: {error}\n")
    print(f"installed to {target}")
    if args.play:
        play(command, target)


if __name__ == "__main__":
    main()
