# POOLFESSIONAL

**Pool in GTA VI, the way it should be: a table stake you choose, a scoreboard that stays on the screen, and a clear view of the shot.**

[Leia em português](README.pt-BR.md) · [Changelog](CHANGELOG.md)

By **Hotline**. A plugin for [VISE](https://github.com/letilav0/VISE). Open source, MIT licence.

## What it does

- **Table stake.** Choose what every match is worth: $50, $100, $250, $500 or $1000. It counts from the start, no matter who breaks. It comes turned off.
- **Scoreboard.** During the whole match: what you are playing for, the balls each player has left, solids or stripes, and whose turn it is. No button to hold.
- **Result card.** How much you won or lost, at the end.
- **Object ball line.** Lies on the cloth and shows where the ball you are about to hit will go, and roughly where it goes after the cushion.
- **Two extra cameras.** One a little higher and one right above the table.

Everything can be adjusted or turned off. No game file is touched.

## Requirements

- GTA VI for PC, build **1.0.2.1**
- **VISE 0.9.8** (tested version)
- An Xbox-style controller, to use the extra cameras
- Offline single player only

## Install

1. Install [VISE](https://github.com/letilav0/VISE) and start the game once, to be sure it works.
2. Copy `Poolfessional.asi` and `Poolfessional.ini` to the `plugins` folder, next to the program you use to run the game.
3. Start the game and open **Start > MODS**.

## Controls

| When | Button | What it does |
|---|---|---|
| Aiming, with **LT** held | **B** | Higher camera. Again: back to the game's |
| Aiming, with **LT** held | **X** | Camera above the table. Again: back to the game's |
| Aiming | **,** (comma) | Higher camera, from the keyboard. Again: back to the game's |
| Aiming | **.** (period) | Camera above the table, from the keyboard. Again: back to the game's |

**Camera buttons**, in the settings, changes X to **LB** and B to **RB**. You can change the two keys in `Poolfessional.ini` (`high_key` and `top_key`).

Letting go of LT or taking the shot also goes back to the game's camera.

## How the table stake works

The table charges and shows its own stake, as always. The value you choose is the **total**: with $500, you win $500 or lose $500, the table's stake included. The mod only settles the difference, once, when the match ends.

- **It counts from the start.** Nothing to confirm, and it does not matter who breaks. If the opponent sinks the 8 ball on the break, it counts too.
- **It is locked during the match.** A change in the menu counts from the next one.
- **Not enough money?** The match is worth the highest option your wallet covers. If it covers none, it is worth the table's own stake. Your wallet never goes below zero.
- **Free matches stay free,** and a table that already costs as much as your choice, or more, keeps its own stake.
- The result comes a moment after the match ends. If the prize or the stake comes in late, after the game says you lost, what the mod took goes back.
- If you leave the match or close the game, the mod changes nothing: you lose only what the table had charged. The menu is free again about three minutes after a match is left.

## Settings

Everything is in **Start > MODS**, and changes are saved at once. **Page Down** opens the same page at any time, even when MODS is not in the Start menu. While you play, the game keeps running behind the page.

| Setting | Default | What it changes |
|---|---|---|
| **Table stake** | Off | $50, $100, $250, $500 or $1000 for every match. Off: the table's own stake. Locked during a match |
| **Scoreboard** | On | The scoreboard during the match |
| **Result card** | On | What you won or lost, at the end of the match |
| **Object ball line** | On | The path of the ball you are about to hit |
| **Go on after the cushion** | On | A fainter stripe with the rough path after the cushion |
| **Line length (cm)** | 260 | 20 to 260. At 260 it always reaches the cushion. Shorter, it fades out if it hits nothing; if it hits something, it stays firm up to there |
| **Line after the cushion (cm)** | 60 | 20 to 200 |
| **Line width (%)** | 100 | 30 to 200 |
| **Line transparency (%)** | 76 | 0 to 94. Less is stronger |
| **Extra cameras** | On | The B and X cameras |
| **Camera buttons** | X / B | LB / RB if B or X does something else in your game |
| **Extra height (cm)** | 40 | Higher camera: 10 to 150 |
| **Extra distance (cm)** | 0 | Higher camera: -50 to 100 |
| **Camera tilt (degrees)** | 0 | Higher camera: -10 to 10 |
| **Camera zoom (%)** | 100 | Both cameras: 80 to 200 |

`Poolfessional.ini` holds the same settings, plus the name of the page in the Start menu. It is read when the game starts.

## Known limits

- **8-ball only.** Other kinds of match are not supported.
- **The path after the cushion is approximate.** Spin and speed change the real one.
- **Other purchases next to a table.** The game does not say what a payment was for. If you buy something for $5 to $1000 right beside a table and start a free match there within two minutes, the mod may take it for a paid one.
- **Very short lines, straight ahead, in the game's own camera** can be hidden behind the ball itself, because that camera is almost at table height.
- **If you join a match halfway,** the scoreboard may take a few seconds to know who has solids and who has stripes. Until then it shows only the balls left.
- **On 16:9 and 16:10 screens** the scoreboard covers a small part of the left edge of the table.
- **Designed on a 3440x1440 screen.** Other resolutions, from 1280x720 to 7680x4320, were checked with images only. Reports are welcome.

## Compatibility

| | |
|---|---|
| **Game build** | Made for 1.0.2.1. On any other build the plugin stays off |
| **Mod loader** | Tested with VISE 0.9.8 on Larp More Better and with VISE 1.2.2 on Vodka Continued 1.1.5 (Legacy renderer). The Native renderer is not tested: the mod may not work there, and there is no date for support. Other loaders are not supported |
| **Other pool mods** | Not tested together, Pool+ included. Two mods that change the camera or the bet can get in each other's way |

## Languages

The mod always follows the language of the game: English, Português (Brasil), Español (España), Español (Latinoamérica), Français, Italiano, Deutsch, Polski, Русский, 日本語, 한국어, 简体中文 and 繁體中文. In any other language it shows English. Where the pool words come from is in [docs/translations.md](docs/translations.md). The mod was made in Portuguese and translated into the other languages with AI, so there may be mistakes. Corrections from native speakers are very welcome.

Russian, Japanese, Korean and Chinese use the fonts of Windows, and may look different if those fonts are not installed.

<details>
<summary><b>See the cards in all 13 languages</b></summary>

![The cards in the 13 languages of the game](docs/languages.png)

</details>

## Uninstall

Delete `Poolfessional.asi`, `Poolfessional.ini` and `Poolfessional.log` from the `plugins` folder. Money already won or lost stays as it is.

## Help

If something does not show up, open `plugins\Poolfessional.log`: it says what happened. Attach that file when you report a problem.

---

# For developers

## How it works

**Table.** The positions of the balls and the cue are read from the game's own pool simulation. The line is worked out from them, with the same numbers.

**Match.** Groups and turn are read from the objects of the game's pool script, and never written. If they are not found, the plugin works them out from what happens on the table.

**Table stake.** The plugin sees the stake leave the wallet next to a table and fixes the value of the match at that moment. It hears the end of the match through the statistic the game records, and only then adds or takes the difference.

**Safety.** The plugin checks the game build and the first bytes of the only function it hooks. If anything is different, it leaves it alone.

## Build and tests

You need Windows and Visual Studio 2022, or its free Build Tools, with the C++ tools.

```bat
build.bat
```

This makes `Poolfessional.asi` and runs the tests, which load the real plugin with a fake VISE and a fake pool table. `build.bat mod` makes only the plugin. To also test it with NO RUBBERBANDING, put `NoRubberbanding.asi` in `obj\test\plugins` (and version 1.0.2 in `obj\test\plugins\old`). They cannot replace a real match: please also try your change in the game.

## Structure

| Path | Content |
|---|---|
| `src/table.h` | Reads the table and works out the line |
| `src/stripe.h` | Draws the line lying on the cloth |
| `src/match.h` | The match: groups, turn and which card is shown |
| `src/bet.h` | The table stake |
| `src/camera.h` | The extra cameras |
| `src/card.h`, `src/ink.h` | The cards, and how they are drawn |
| `src/languages.h` | The texts, one block per language |
| `src/settings.h`, `src/page.h` | The settings, and their tab on the MODS page |
| `src/shared_menu.h`, `.rc`, `_title.ttf`, `_text.ttf` | The MODS page, shared with other mods, and its fonts |
| `src/game_addresses.h` | Everything that depends on the game build |
| `src/name.h` | Name and version of the mod |
| `src/core.h`, `src/plugin.cpp`, `src/plugin.rc` | Log, settings file, native calls and start-up |
| `assets/` | The font of the cards |
| `licenses/` | The licences of the fonts |
| `tools/make_fonts.py` | Makes the two fonts of the MODS page |
| `sdk/vise.h` | The plugin header of VISE 0.9.8, unchanged |

## Licence

[MIT](LICENSE). Edit it, translate it, port it or build your own mod on it, free or paid. The licence asks you to keep the copyright notice. Please also credit **Hotline** on your mod's page.

## Credits

- **Hotline**: author of POOLFESSIONAL.
- **PoolOverhead contributors**: **Pool+**. The layout of the game's pool script objects, the rules followed when they are not found and the numbers of the camera above the table come from it.
- **letilav0** and contributors: [VISE](https://github.com/letilav0/VISE) and its SDK.
- **The Barlow Project Authors** and **The Figtree Project Authors**: the fonts.

Third-party notices are in [THIRD_PARTY.md](THIRD_PARTY.md).

This is a fan-made mod, not affiliated with or endorsed by Rockstar Games or Take-Two Interactive. No game file is distributed here.
