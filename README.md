# Breakwater Ghostline

An offline first-person shooter built for the **TrimUI Brick**. Play a three-minute match in a Danish village or spend a stormy night on a North Sea freighter. Pick your team, tune the bots and take five custom loadouts with you.

**[Download for TrimUI Brick](https://github.com/jonasnkb/breakwater-ghostline/releases/download/v1.2.0/Breakwater-Ghostline-Brick.zip)** · [Apple silicon Mac](https://github.com/jonasnkb/breakwater-ghostline/releases/download/v1.2.0/Breakwater-Ghostline-Mac.zip) · [Gameplay clip](https://github.com/jonasnkb/breakwater-ghostline/releases/download/v1.2.0/Ghostline-1.2.mp4) · [Release notes and checksums](https://github.com/jonasnkb/breakwater-ghostline/releases/tag/v1.2.0)

<p>
  <img src="docs/images/menu.jpg" width="49%" alt="Ghostline main menu with Deploy selected">
  <img src="docs/images/night-watch.png" width="49%" alt="Night Watch on the TrimUI Brick, looking down the rain-soaked deck">
</p>

## Play on the Brick

1. Download the **Brick ZIP** above and unzip it. GitHub’s **Code → Download ZIP** contains the source files.
2. Power down your Brick and open the microSD card on your computer. Back up any existing `Ports/Ghostline` folder, including `ghostline-loadouts.bin`.
3. Copy the extracted `Ports/Ghostline` folder into the card’s existing `Ports` folder. Check that the path is `Ports/Ghostline/launch.sh`. When updating, merge the files so your saved loadouts stay in place.
4. Eject the card, put it back in the Brick and power on. Open **Ports → Ghostline → Deploy**. Press **B** on the home screen to quit.

This build uses the stock TrimUI Brick setup with `RetroArch/ra64.trimui` and OpenGL ES 2. Everything runs locally. No account or internet connection is required to play.

**On Mac**, unzip the Mac download and open **Ghostline.app**. The prebuilt app requires Apple silicon and macOS 26 or later. It is ad hoc signed and has not been notarized by Apple, so macOS may block it. You can also [build it locally](BUILD.md).

## Set up a match

Open **Match Setup** and choose from **Recruit**, **Normal** and **Veteran**. Play solo against up to seven bots, or set teams from 1v1 to 4v4. Set a score target and a time limit, then press **Start** to deploy.

| Mode | How to score |
| --- | --- |
| Deathmatch | Finish with the most eliminations. |
| Team DM | Your team shares a score. Look for names above allies. |
| Lockdown | Control the marked zone. It moves every 30 seconds. |
| Recovery | Collect enemy tags and recover friendly tags to deny points. |

In **Loadouts**, press **X** to edit a slot. Choose your gear, optic, operator, perk and finish. Press **A** to save. You can switch loadouts in the pause menu for your next spawn.

[Full controls and player guide](docs/GUIDE.md) · [Report a problem](https://github.com/jonasnkb/breakwater-ghostline/issues)

## In the game

| Pier 17 · Container yard | Sønderby · Village square |
| --- | --- |
| ![Pier 17](docs/images/pier-17.jpg) | ![Sønderby](docs/images/sonderby.jpg) |
| **Al Mina · Market** | **Loadout editor** |
| ![Al Mina](docs/images/al-mina.jpg) | ![Custom loadout](docs/images/loadouts.jpg) |

## Build and license

The [build guide](BUILD.md) covers the Brick core, Mac executable and tests. The build reuses the verified game data from the official Brick download.

The original game code is [MIT licensed](LICENSE). The graphics, logo, music and other [game assets](ASSETS.md) are reserved for use with Ghostline. [Third-party notices](THIRD_PARTY.md) apply to the bundled headers and libraries.
