<img width="1800" height="450" alt="rayman1-multiplayer-banner" src="https://github.com/user-attachments/assets/e428c71d-feca-445d-80bf-22959bd36ac1" />

# Rayman 1 Co-op

Online co-op for Rayman 1, up to 8 players. Each player has their own camera, health and fist, and the host keeps the world in sync.

It's built on [Rayverse](https://github.com/Falcury/rayverse), Falcury's PC reimplementation of the game, pinned to commit `cd0f786`. No game files are included, so you need your own copy of Rayman Forever (PC 1.21, e.g. the GOG version).

## Install

You need two things: **the Rayman 1 Co-op setup** (download below) and **your own copy of Rayman Forever** ([Get it here](https://www.gog.com/en/game/rayman_forever)). The setup contains no game files, it takes them from your copy.

<p align="center">
  <b>1. The Rayman 1 Co-op setup (required)</b><br>
  <a href="https://github.com/x0rp01s0n/rayman1-multiplayer/releases/latest/download/rayman1-coop-windows-x86_64.exe"><img src="https://img.shields.io/badge/Download-Windows-0078D6?style=for-the-badge" alt="Download for Windows"></a>
  <a href="https://github.com/x0rp01s0n/rayman1-multiplayer/releases/latest/download/rayman1-coop-macos-arm64.zip"><img src="https://img.shields.io/badge/Download-macOS%20(Apple%20Silicon)-555555?style=for-the-badge" alt="Download for macOS (Apple Silicon)"></a>
  <a href="https://github.com/x0rp01s0n/rayman1-multiplayer/releases/latest/download/rayman1-coop-linux-x86_64.tar.gz"><img src="https://img.shields.io/badge/Download-Linux-E95420?style=for-the-badge" alt="Download for Linux"></a>
</p>
<p align="center">
  <b>2. Your own copy of Rayman Forever (required)</b><br>
  <a href="https://www.gog.com/en/game/rayman_forever"><img src="https://img.shields.io/badge/Get%20the%20game-Rayman%20Forever%20on%20GOG-86328A?style=for-the-badge" alt="Get Rayman Forever on GOG"></a><br>
  <sub>Ignore GOG's "Windows only" label. You can buy it and play co-op on Windows, macOS (Apple Silicon), or Linux.
Just download <code>setup_rayman_forever_1.21_(28045).exe</code> under "Offline backup game installers" in your GOG library. the co-op setup only needs that file and works on any OS.</sub>
</p>

- **Step 1:** Download the co-op setup for your OS and start it.
- **Step 2:** Drag the Rayman Forever installer from GOG (`setup_rayman_forever_1.21_(28045).exe`) onto the setup window's drag and drop section. It only gets unpacked, do not run the setup from GOG. If Rayman Forever is already installed, you can drop its folder instead.
- **Step 3:** The setup copies the game files it needs and adds a "Rayman 1 Co-op" shortcut. Start the game from there.

The buttons always get the latest version, older ones are on the [Releases](https://github.com/x0rp01s0n/rayman1-multiplayer/releases) page.

- **Windows:** the exe isn't signed, so SmartScreen will warn you. Click "More info", then "Run anyway".
- **macOS:** Apple Silicon only for now. If macOS blocks the app, go to System Settings > Privacy & Security and click "Open Anyway".
- **Linux:** extract the archive and run `Rayman1CoopSetup`.

## Playing

<p align="center"><img src="docs/showcase/main-menu.webp" width="60%" alt="The co-op main menu with Host Game, Join Game, Settings and Exit"></p>

One player picks Host Game, everyone else picks Join Game and enters the host's IP. Games on your LAN show up in the list automatically. The default port is 27888 (UDP), and everyone has to be on the same release.

There's no matchmaking, so to play over the internet the host needs to forward the port. A VPN like Radmin, Tailscale or ZeroTier works too.

## Building from source

You need Git, CMake and a C compiler. On Linux you also need SDL2 and GLEW, on macOS SDL2. Windows needs nothing else.

```sh
./build.sh      # Linux / macOS
.\build.ps1     # Windows
```

This fetches Rayverse at the commit in `upstream.env`, applies `patches/coop.patch`, copies in `overlay/` and builds `.build/bin/rayman1-coop`. To install your own build, run `python3 installer/installer.py` (needs Tk). For the GOG installer support, build innoextract with `installer/build-innoextract.sh` (needs Boost and liblzma) and put it next to the game binary.

## Screenshots

<table>
  <tr>
    <td width="33%"><img src="docs/showcase/revive.gif" alt="A player punches a teammate's bubble open"><br><sub>Fallen players float in a bubble until a teammate punches it open</sub></td>
    <td width="33%"><img src="docs/showcase/mr-sax.gif" alt="Eight players fighting Mr Sax"><br><sub>Eight players against Mr Sax</sub></td>
    <td width="33%"><img src="docs/showcase/cloud.gif" alt="Player 2 riding a cloud in the Blue Mountains"><br><sub>Riding the clouds in the Blue Mountains</sub></td>
  </tr>
  <tr>
    <td colspan="3"><img src="docs/showcase/plum.gif" width="100%" alt="Riding a plum, both players' screens side by side"><br><sub>Riding a plum, seen from both players' screens. Everyone has their own camera</sub></td>
  </tr>
  <tr>
    <td><img src="docs/showcase/bubble.webp" alt="A player floating in the revive bubble next to a teammate"><br><sub>The revive bubble</sub></td>
    <td><img src="docs/showcase/caves-of-skops.webp" alt="Players in the Caves of Skops"><br><sub>Caves of Skops</sub></td>
    <td><img src="docs/showcase/the-hard-rocks.webp" alt="Players in The Hard Rocks"><br><sub>The Hard Rocks</sub></td>
  </tr>
  <tr>
    <td><img src="docs/showcase/twilight-gulch.webp" alt="Two players in Twilight Gulch"><br><sub>Twilight Gulch</sub></td>
    <td><img src="docs/showcase/picture-city.webp" alt="Players in Picture City"><br><sub>Picture City</sub></td>
    <td><img src="docs/showcase/band-land.webp" alt="Players in Band Land"><br><sub>Band Land</sub></td>
  </tr>
</table>

## License

Co-op mod made by null234. GPLv3, see [LICENSE](LICENSE). The setup bundles innoextract and its libraries, their licenses are in [installer/THIRD_PARTY.txt](installer/THIRD_PARTY.txt). Rayverse is by Falcury and contributors, released under CC0. Rayman belongs to Ubisoft. This is an unofficial fan project.
