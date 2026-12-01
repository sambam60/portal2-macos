#!/usr/bin/env python3
"""Package the native launcher for an existing staged Portal 2 installation."""

import argparse
import plistlib
import shutil
import subprocess
import tempfile
from pathlib import Path


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("game_root", type=Path)
    parser.add_argument("bundle", type=Path)
    parser.add_argument("--metal", action="store_true", help="select the ARM64 Metal shader API")
    args = parser.parse_args()
    root = args.game_root.resolve(strict=True)
    icon = root / "portal2/resource/game.icns"
    required = [icon, root / "bin/launcher.dylib", root / "portal2/gameinfo.txt"]
    if args.metal:
        required.extend(root / "bin" / name for name in ("shaderapimetal.dylib", "libd3d9metal.dylib"))
    for asset in required:
        if not asset.is_file():
            parser.error(f"Missing game file: {asset}")
    bundle = args.bundle.absolute()
    if bundle.suffix != ".app" or bundle.exists():
        parser.error("Choose a new .app path")
    bundle.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=bundle.parent) as temp:
        app = Path(temp) / bundle.name
        contents = app / "Contents"
        binary = contents / "MacOS/Portal2"
        binary.parent.mkdir(parents=True)
        (contents / "Resources").mkdir()
        shutil.copyfile(icon, contents / "Resources/Portal2.icns")
        with (contents / "Info.plist").open("wb") as info:
            plistlib.dump({
                "CFBundleDisplayName": "Portal 2 Metal" if args.metal else "Portal 2",
                "CFBundleExecutable": binary.name,
                "CFBundleIconFile": "Portal2.icns",
                "CFBundleIdentifier": "local.portal2.arm64.metal" if args.metal else "local.portal2.arm64",
                "CFBundleInfoDictionaryVersion": "6.0",
                "CFBundleName": "Portal 2 Metal" if args.metal else "Portal 2",
                "CFBundlePackageType": "APPL",
                "CFBundleShortVersionString": "1.0",
                "CFBundleVersion": "1",
                "LSApplicationCategoryType": "public.app-category.games",
                "NSHighResolutionCapable": True,
                "Portal2GameRoot": str(root),
                **({"Portal2ShaderAPI": "shaderapimetal.dylib"} if args.metal else {}),
            }, info)
        source = Path(__file__).with_name("portal2_main.m")
        subprocess.run(["xcrun", "clang", "-arch", "arm64", "-Wall", "-Wextra",
                        "-framework", "AppKit", str(source), "-o", str(binary)], check=True)
        subprocess.run(["codesign", "--sign", "-", str(app)], check=True)
        subprocess.run(["codesign", "--verify", "--strict", str(app)], check=True)
        app.rename(bundle)


if __name__ == "__main__":
    main()
