#!/usr/bin/env python3
"""Install the Apple Silicon runtime alongside content from a local Portal 2 Steam install."""
import argparse
import ctypes
import errno
import hashlib
import os
from pathlib import Path
import platform
import plistlib
import shutil
import subprocess
import tempfile
import urllib.request
import zipfile

VERSION = "v0.1.0-alpha.1"
ASSET = "portal2-macos-arm64.zip"
URL = f"https://github.com/sambam60/portal2-macos/releases/download/{VERSION}/{ASSET}"
SHA256 = "7ed3bf05e8aa302cb4fee11f14683dccc3b393b59f5e1fc77579d70563679d4b"
STEAM = Path.home() / "Library/Application Support/Steam/steamapps/common/Portal 2"
DEFAULT_ROOT = Path.home() / "Library/Application Support/Portal 2 ARM64"
GROUPS = ("portal2", "portal2_dlc1", "portal2_dlc2", "platform", "update")
SKIP_DIRS = {"bin", "save", "screenshots", "demos", "download", "downloads", "workshop", "puzzles", "custom"}
SKIP_FILES = {"config.cfg", "video.txt", "videodefaults.txt", "autoexec.cfg", "userconfig.cfg",
              "splitscreen_config.txt", "voice_ban.dt", "stats.txt"}
ENGINE = ("datacache engine filesystem_stdio inputsystem launcher libtier0 libtogl libvstdlib localize "
          "materialsystem scenefilecache shaderapidx9 soundemittersystem stdshader_dx9 studiorender "
          "valve_avi vaudio_mpg123 vgui2 vguimatsurface vphysics vscript").split()
MODULES = [f"bin/{n}.dylib" for n in ENGINE] + [
    f"portal2/bin/{n}.dylib" for n in ("client", "matchmaking", "server")]


def install_runtime(archive, game, entry):
    if hashlib.sha256(archive.read_bytes()).hexdigest() != SHA256:
        raise ValueError(f"The runtime checksum differs from release {VERSION}.")
    names = MODULES + ["portal2_osx", "app-entry"]
    with zipfile.ZipFile(archive) as z:
        if sorted(z.namelist()) != sorted(names):
            raise ValueError("Unexpected files in runtime archive.")
        for name in names:
            dest = entry if name == "app-entry" else game / name
            dest.parent.mkdir(parents=True, exist_ok=True)
            with z.open(name) as source, dest.open("xb") as output:
                shutil.copyfileobj(source, output)
            dest.chmod(0o755)
    required = set()
    listing = subprocess.check_output(["otool", "-L", *[str(game / n) for n in MODULES]], text=True)
    for line in listing.splitlines():
        dep = line.strip().split(" (compatibility version", 1)[0]
        if dep.startswith("/opt/homebrew/") and not Path(dep).is_file():
            required.add(dep)
    if required:
        raise ValueError("Missing Homebrew libraries:\n" + "\n".join(sorted(required)))


def copy_content(steam, game):
    clone = ctypes.CDLL(None, use_errno=True).clonefile
    clone.argtypes = [ctypes.c_char_p, ctypes.c_char_p, ctypes.c_int]
    for group in GROUPS:
        for root, dirs, files in os.walk(steam / group):
            parent = Path(root)
            dirs[:] = [d for d in dirs if not d.startswith(".") and d.lower() not in SKIP_DIRS
                       and not (parent / d).is_symlink()]
            dest = game / parent.relative_to(steam)
            dest.mkdir(parents=True, exist_ok=True)
            for name in files:
                src = parent / name
                if (name.startswith(".") or name.lower() in SKIP_FILES or src.is_symlink()
                        or src.suffix.lower() in {".so", ".dylib", ".exe", ".dll", ".sav", ".dem", ".log", ".tmp"}):
                    continue
                if clone(os.fsencode(src), os.fsencode(dest / name), 0) != 0:
                    code = ctypes.get_errno()
                    if code not in (errno.EXDEV, errno.ENOTSUP, errno.ENOSYS):
                        raise OSError(code, os.strerror(code), str(src))
                    shutil.copyfile(src, dest / name)


def install(steam, destination, archive):
    if platform.system() != "Darwin" or platform.machine() != "arm64":
        raise ValueError("Run native arm64 Python on an Apple Silicon Mac.")
    if destination.exists() or destination.is_relative_to(steam) or steam.is_relative_to(destination):
        raise ValueError("Choose a new destination outside the Steam installation.")
    steam_api = steam / "bin/osx32/libsteam_api.dylib"
    icon = steam / "portal2/resource/game.icns"
    for asset in (steam_api, icon, steam / "portal2/gameinfo.txt", steam / "platform/shaders/fxc",
                  *(steam / g / "pak01_dir.vpk" for g in GROUPS[:3])):
        if not asset.exists():
            raise ValueError(f"Required file missing from the Mac Steam installation: {asset}")
    subprocess.run(["lipo", "-verify_arch", "arm64", steam_api], check=True)
    destination.parent.mkdir(parents=True, exist_ok=True)
    # Publish the completed app and its matching game directory together.
    with tempfile.TemporaryDirectory(dir=destination.parent) as temp:
        scratch = Path(temp)
        stage = scratch / "installation"
        game = stage / "game"
        app = stage / "Portal 2 ARM64.app"
        contents = app / "Contents"
        if archive is None:
            archive = scratch / ASSET
            print(f"Downloading {VERSION}…", flush=True)
            with urllib.request.urlopen(URL, timeout=90) as source, archive.open("xb") as output:
                shutil.copyfileobj(source, output)
        install_runtime(archive, game, contents / "MacOS/Portal2")
        print("Preparing your Steam content…", flush=True)
        copy_content(steam, game)
        shutil.copyfile(steam_api, game / "bin/libsteam_api.dylib")
        for lib in ("libsteam_api", "libtier0", "libvstdlib"):
            (game / f"portal2/bin/{lib}.dylib").symlink_to(f"../../bin/{lib}.dylib")
        (game / "steam_appid.txt").write_text("620\n")
        (contents / "Resources").mkdir()
        shutil.copyfile(icon, contents / "Resources/Portal2.icns")
        with (contents / "Info.plist").open("wb") as f:
            plistlib.dump(dict(CFBundleExecutable="Portal2", CFBundleIconFile="Portal2.icns",
                CFBundleIdentifier="io.github.sambam60.portal2-macos", CFBundleName="Portal 2 ARM64",
                CFBundlePackageType="APPL", CFBundleShortVersionString="0.1.0", CFBundleVersion="1",
                NSHighResolutionCapable=True, LSApplicationCategoryType="public.app-category.games",
                Portal2GameRoot=str(destination / "game")), f)
        subprocess.run(["codesign", "--force", "--sign", "-", app], check=True)
        subprocess.run(["codesign", "--verify", "--strict", app], check=True)
        stage.rename(destination)
    print(f"Installed. Open {destination / app.name} in Finder.")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--steam-game", type=Path, default=STEAM, help="Portal 2 folder in your Steam library")
    parser.add_argument("--destination", type=Path, default=DEFAULT_ROOT, help="new installation directory")
    parser.add_argument("--archive", type=Path, help="use an already downloaded release ZIP")
    args = parser.parse_args()
    try:
        install(args.steam_game.expanduser().resolve(), args.destination.expanduser().resolve(), args.archive)
    except (ValueError, OSError, zipfile.BadZipFile, subprocess.CalledProcessError) as error:
        parser.exit(1, f"Installation failed: {error}\n")


if __name__ == "__main__":
    main()
