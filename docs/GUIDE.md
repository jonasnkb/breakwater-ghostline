# Breakwater Ghostline 1.2

## Install on TrimUI Brick

1. Turn off your Brick and open the microSD card on your computer. The game expects the stock TrimUI setup with `RetroArch/ra64.trimui` and OpenGL ES 2.
2. If you already play Ghostline, back up `Ports/Ghostline` first. Keep `ghostline-loadouts.bin` to preserve your five slots.
3. Unzip the Brick download and copy **just the Ghostline folder** from the extracted `Ports` folder into `Ports` at the root of your card. Merge the files when updating. Check that you have `Ports/Ghostline/launch.sh` without any extra folder in between.
4. Eject the card, insert it into the Brick, power on and open **Ports → Ghostline**.

## Install on Mac

Unzip the Mac download and open **Ghostline.app** on an Apple silicon Mac running macOS 26 or later. This build is ad hoc signed and has not been notarized by Apple. macOS may block it. A [local build](https://github.com/jonasnkb/breakwater-ghostline/blob/v1.2.0/BUILD.md) is also available.

## First match

Select **Deploy** for a quick match, or open **Match Setup** and set the rules. Press **Start** to deploy directly from setup, map selection, operator selection or the Armory. Press B from the main menu to exit.

## Set up a match

- **Deathmatch** pits you against 1–7 bots. The top individual score wins.
- **Team DM** lets you play 1v1, 2v2, 3v3 or 4v4. You play for Alpha. Names above players identify allies.
- **Lockdown** awards one team point per uncontested second inside the marked zone. Check the Z marker and the ring on the minimap. The zone moves every 30 seconds. The scoreboard lists individual eliminations separately from the team score.
- **Recovery** is a team game. Walk over an enemy tag to score a point. Pick up a friendly tag to deny the other team a point. Bots collect tags too. Unclaimed tags expire after 17.5 seconds.
- **Recruit, Normal and Veteran** change reaction delay, accuracy, movement speed and recovery between attacks. Set the score limit from 10 to 50 points and the match clock to 3, 5, 10 or 15 minutes. If the scores are level when time runs out, the match ends in a draw.
- **Controls** lets you toggle aim assist with A and set turn speed using left and right. Match choices last until the app closes.

## Custom loadouts

Open **Loadouts** and highlight one of five slots. Press **X** to edit it. Use up and down to select the field and left and right to change the value. Pick a primary, a backup, an optic, an operator, a perk and a finish. Choosing the other slot’s weapon swaps the two. Press **A** to save and equip, or **B** to discard changes.

Press **X** again while editing to rename the slot. Use the D-pad and **A** to type, **X** to delete and **Start** to finish the name. Save the edited loadout with **A**. Names can contain up to ten letters, numbers, spaces or hyphens.

- **Optic** changes the primary weapon’s view when aiming. Standard uses its default sight. Ember has a red dot and 1.3× zoom, Halo a ring and 1.7× zoom, and Eclipse a fine crosshair and 2.5× zoom. Stronger magnification slows the turn rate while aiming.
- **Perk** offers Second Wind (+20 HP per elimination), Fast Hands (30% less reload time), Quickstep (25% less slide cooldown) or Relay (25% less pulse cooldown).
- **Finish** selects Field, Arctic, Copper or Graphite. This choice is cosmetic.

In a match use **Start → Loadouts → A** to choose a class for your next spawn, then resume. The current life keeps its gear. The game stores your five loadouts in `Ports/Ghostline/ghostline-loadouts.bin` on Brick or in the app’s user folder on Mac. A save warning means your changes are available only in the current session. Quick changes from the home screen, Armory or Operator last for this session. Edit and save a loadout to keep them.

## Armory and pickups

Wave is the all-round option, Riptide is fast, Havoc fires in bursts of three and Lynx has the strongest default zoom.

Tap **B** without pressing up or down to switch slots. Look for cases or gear dropped by bots. When the prompt appears, hold **X** for 0.3 seconds to pick it up. A quick tap reloads. Cases refill after 20 seconds. On respawn you get your original loadout back.

Press **A** to skip the replay. Your team or individual score decides the match. Bonuses add to the XP shown for that round.

## Controls

| Action | Brick | Mac |
|---|---|---|
| Move | D-pad up / down | W / S or up / down |
| Turn | D-pad left / right | Left / right arrows |
| Strafe | Y / A | A / D |
| Sprint | Up + B | W + Shift |
| Quick turn | Down + B | S + Shift |
| Slide | L2 + direction | Q + direction |
| Radar pulse | R2 | E |
| Aim / fire | L1 / R1 | Z / Space |
| Switch slot | Tap B without up or down | B |
| Reload / pick up | Tap X / hold X near gear | Tap R / hold R near gear |
| Skip replay | A | Return |
| Show standings | Hold Select | Hold Tab |
| Pause / deploy | Start | P |
| Confirm / back | A / B | Return / Esc |
| Controls from main menu | X | X |

Storm moves faster and slides more often. Ghost charges its radar pulse in 9 seconds. Anchor trades speed for damage resistance. Health recovers after 3 seconds without damage. Consecutive eliminations unlock Radar at 3, Overdrive at 5, and Ghostline at 7 for a full recovery and both boosts.

## The maps

- **Pier 17** is a compact container yard. The four central stacks form a crossroads, with narrow lanes around the perimeter.
- **Night Watch** takes place on a moving freighter in a North Sea squall, with rain sweeping across the deck and thunder rolling overhead.
- **Sønderby** features a village church, timber-framed houses and a cobbled square.
- **Al Mina** winds through a dusty market with sun shades, courtyards and palm trees.

The original menu theme *Low Water* was composed for Ghostline. The stereo mix includes directional cues and separate ambient sound for each location. The game uses a fixed 60 Hz simulation, adjustable rendering resolution from 512 × 384 to 1024 × 768 and reduced rendering frequency under sustained load.

## Credits and licensing

The [project page](https://github.com/jonasnkb/breakwater-ghostline) has source code, updates and issue reporting. The original source code is MIT licensed. Rights to the artwork, logo and soundtrack are reserved. See `LICENSE`, `ASSETS.md` and `THIRD_PARTY.md` in the download.
