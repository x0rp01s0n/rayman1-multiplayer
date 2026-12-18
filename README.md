# Rayman 1 Co-op

Online co-op for Rayman 1, up to 8 players. Each player has their own camera, health and fist, and the host keeps the world in sync.

It's built on [Rayverse](https://github.com/Falcury/rayverse), Falcury's PC reimplementation of the game, pinned to commit `cd0f786`. No game files are included, so you need your own copy of Rayman Forever (PC 1.21, e.g. the GOG version).

## Install

Download the setup for your OS from Releases, run it and drop your Rayman Forever folder onto the window. If you only have the GOG installer (`setup_rayman_forever_1.21_(28045).exe`), drop that instead, it gets unpacked without running it. The setup copies the game files it needs and adds a shortcut.

Need the official Rayman Forever installer? [Get Rayman Forever here (GOG release)](https://www.gog.com/en/game/rayman_forever)

- **Windows:** the exe isn't signed, so SmartScreen will warn you. Click "More info", then "Run anyway".
- **macOS:** Apple Silicon only for now. If macOS blocks the app, go to System Settings > Privacy & Security and click "Open Anyway".
- **Linux:** extract the archive and run `Rayman1CoopSetup`.

## Playing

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
