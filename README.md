# Portal 2 for Apple Silicon

An unofficial experimental macOS runtime for the Steam edition of Portal 2. Choose Metal or OpenGL. Both run natively on Apple Silicon and have been tested on an Apple M2 in single-player.

## Install

1. Install Portal 2 through Steam on your Mac and sign in to Steam. The installer reads the game's content, icon and Steam library from your local Mac installation.
2. Install the native Apple Silicon Homebrew dependencies and Apple's Command Line Tools. The binary expects Homebrew under `/opt/homebrew`.

   ```sh
   brew install python sdl2-compat ffmpeg freetype fontconfig libpng mpg123
   ```

3. Download [the installer](https://raw.githubusercontent.com/sambam60/portal2-macos/v0.1.0-alpha.2/install.py). For Metal, run it with Python 3.9 or newer.

   ```sh
   python3 ~/Downloads/install.py --metal
   ```

   For OpenGL, omit `--metal`. The two editions use separate installation directories. For an external Steam library, pass the game folder explicitly.

   ```sh
   python3 ~/Downloads/install.py --metal --steam-game "/Volumes/Games/SteamLibrary/steamapps/common/Portal 2"
   ```

4. Open the installed app. You can drag it to your Dock for future launches.

   ```sh
   open "$HOME/Library/Application Support/Portal 2 Metal/Portal 2 Metal.app"
   ```

The OpenGL app lives at `~/Library/Application Support/Portal 2 ARM64/Portal 2 ARM64.app`.

The installer downloads the selected [Metal](https://github.com/sambam60/portal2-macos/releases/tag/v0.1.0-alpha.2) or [OpenGL](https://github.com/sambam60/portal2-macos/releases/tag/v0.1.0-alpha.1) runtime, verifies its SHA-256 digest and assembles the app locally. It stages the Steam content in a separate directory, using copy-on-write clones where the filesystem supports them. Across volumes it copies the files in full. New saves and settings live in the separate installation. Keep its game directory at the path chosen during installation.

On a fresh install, the installer copies saves, Puzzle Maker chambers and downloaded Workshop maps from your local Portal 2 game folders. This is a one-time copy. Subsequent changes in each installation stay separate. Loading saves made by the 32-bit retail game is still unverified.

To use an already downloaded runtime, pass `--metal --archive /path/to/portal2-macos-metal-arm64.zip` for Metal or `--archive /path/to/portal2-macos-arm64.zip` for OpenGL. To choose another install location, pass `--destination /path/to/new-directory`. The installer requires an unused destination and reports any missing Homebrew library paths. This build links to FFmpeg libraries avcodec 63, avformat 63, avutil 61 and swresample 7. Other ABI versions need a matching runtime build.

## Status

Metal testing covers the animated chamber door, indicator lights, linked portals and Chell in `sp_a2_sphere_peek`. OpenGL testing covers a fresh install with retail assets and loading `sp_a4_finale1`. Full campaign completion, co-op and compatibility across macOS releases are unverified. This is an ad-hoc signed community build.

For a crash report, include the map, what you did just before the crash, the macOS version and the top frames of the crashed thread. A useful report can be made without uploading a save or crash dump.

## Source

The [source tree](src/) contains the engine, client, server, tools, and Apple Silicon port changes. The Mac packaging and Metal build scripts are in [devtools/macos](src/devtools/macos/). To play, use the installer above with your Steam copy of Portal 2.

## Credits

Portal 2 is a Valve game. This project is independent of Valve. The Mac port uses work from [P2ACE](https://github.com/P2ACE/src) and [Kisak-Strike](https://github.com/SwagSoftware/Kisak-Strike). The Metal renderer uses [mtld3d](https://github.com/kanapitsas/mtld3d) from the [source-recomp ARM64 host package](https://github.com/kanapitsas/source-recomp/releases/tag/host-deps-1). Its license is included in the Metal archive. Game content comes from each player's Steam installation.
