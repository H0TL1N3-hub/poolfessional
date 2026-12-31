# POOLFESSIONAL

**Pool in GTA VI, the way it should be: bigger bets, a scoreboard that stays on the screen, and a clear view of the shot.**

[Leia em português](README.pt-BR.md) · [Changelog](CHANGELOG.md)

By **Hotline**. A plugin for [VISE](https://github.com/letilav0/VISE). Open source, MIT licence.

## What it does

- **Bigger bets.** Before the first shot, a card lets you play for 2, 5, 10, 25 or 100 times the table's stake. Nothing counts until you press **A**.
- **Scoreboard.** During the whole match: what you are playing for, the balls each player has left, solids or stripes, and whose turn it is. No button to hold.
- **Result card.** How much you won or lost, at the end.
- **Object ball line.** Shows where the ball you are about to hit will go, and roughly where it goes after the cushion.
- **Two extra cameras.** One a little higher and one right above the table.

Everything can be adjusted or turned off. No game file is touched.

## Requirements

- GTA VI for PC, build **1.0.2.1**
- **VISE 0.9.8** (tested version)
- An Xbox-style controller, to confirm the bet and use the cameras
- Offline single player only

## Install

1. Install [VISE](https://github.com/letilav0/VISE) and start the game once, to be sure it works.
2. Copy `Poolfessional.asi` and `Poolfessional.ini` to the `plugins` folder, next to the program you use to run the game.
3. Start the game and open **Start > MODS**.

## Controls

| When | Button | What it does |
|---|---|---|
| Bet card on the screen | D-pad left / right | Changes the bet |
| Bet card on the screen | **A** | Confirms the bet. After that it cannot be changed |
| Aiming, with **LT** held | **B** | Higher camera. Again: back to the game's |
| Aiming, with **LT** held | **X** | Camera above the table. Again: back to the game's |

Letting go of LT or taking the shot also goes back to the game's camera.

## How the bet works

The table charges and shows its own stake, as always. The mod only adds the difference, to your wallet or out of it, when the match ends.

- **Without pressing A,** the first shot starts a normal match, for the table's stake only.
- **If the opponent breaks,** the card comes at your first turn, and you can confirm until your first shot.
- You never bet more than you have in your wallet.
- The result comes a moment after the match ends. If the prize or the stake comes in late, after the game says you lost, what the mod took goes back.
- If the match is abandoned, or the game gives the stake back, the mod changes nothing.

## Settings

Everything is in **Start > MODS**, and changes are saved at once.

| Setting | Default | What it changes |
|---|---|---|
| **Bigger bet** | On | The bet card. Off: only the table's stake |
| **Bet** | 10x | 2x, 5x, 10x, 25x or 100x the table's stake |
| **Change the bet with the D-pad** | On | Off: the bet is changed only in the menu |
| **Scoreboard** | On | The scoreboard during the match |
| **Result card** | On | What you won or lost, at the end of the match. Shown only with Bigger bet on |
| **Object ball line** | On | The path of the ball you are about to hit |
| **Go on after the cushion** | On | A fainter stripe with the rough path after the cushion |
| **Line length (cm)** | 260 | 20 to 260. At 260 it always reaches the cushion. Shorter, it fades out if it hits nothing; if it hits something, it stays firm up to there |
| **Line after the cushion (cm)** | 60 | 20 to 200 |
| **Line width (%)** | 100 | 30 to 200 |
| **Line transparency (%)** | 76 | 0 to 94. Less is stronger |
| **Extra cameras** | On | The B and X cameras |
| **Extra height (cm)** | 40 | Higher camera: 10 to 150 |
| **Extra distance (cm)** | 0 | Higher camera: -50 to 100 |
| **Camera tilt (degrees)** | 0 | Higher camera: -10 to 10 |
| **Camera zoom (%)** | 100 | Both cameras: 80 to 200 |

`Poolfessional.ini` holds the same settings, plus the name of the page in the Start menu. It is read when the game starts.

## Known limits

- **8-ball only.** Other kinds of match are not supported.
- **The path after the cushion is approximate.** Spin and speed change the real one.
- **The bet needs a controller.** On keyboard you can still play, but there is no key to confirm a bigger bet.
- **If you join a match halfway,** the scoreboard may take a few seconds to know who has solids and who has stripes. Until then it shows only the balls left.
- **On 16:9 and 16:10 screens** the scoreboard covers a small part of the left edge of the table.
- **Designed on a 3440x1440 screen.** Other resolutions, from 1280x720 to 7680x4320, were checked with images only. Reports are welcome.

## Compatibility

| | |
|---|---|
| **Game build** | Made for 1.0.2.1. On any other build the plugin stays off |
| **Mod loader** | Tested with VISE 0.9.8. Other loaders are not supported |
| **NO RUBBERBANDING** | Works together. From its version 1.0.3 on, both share one MODS page, with a tab for each |
| **Other pool mods** | Not tested together, Pool+ included. Two mods that change the camera or the bet can get in each other's way |

## Languages

The mod always follows the language of the game: English, Português (Brasil), Español (España), Español (Latinoamérica), Français, Italiano, Deutsch, Polski, Русский, 日本語, 한국어, 简体中文 and 繁體中文. In any other language it shows English. Where the pool words come from is in [docs/translations.md](docs/translations.md). Corrections from native speakers are very welcome.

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

**Bet.** The plugin sees the stake leave the wallet, hears the end of the match through the statistic the game records, and only then adds or takes the difference.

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
| `src/table.h` | Reads the table and draws the line |
| `src/match.h` | The match: groups, turn, buttons and which card is shown |
| `src/bet.h` | The bigger bet |
| `src/camera.h` | The extra cameras |
| `src/card.h`, `src/ink.h` | The cards, and how they are drawn |
| `src/languages.h` | The texts, one block per language |
| `src/settings.h`, `src/page.h` | The settings, and their tab on the MODS page |
| `src/shared_menu.h` | The MODS page, shared with other mods |
| `src/game_addresses.h` | Everything that depends on the game build |
| `src/name.h` | Name and version of the mod |
| `src/core.h`, `src/plugin.cpp`, `src/plugin.rc` | Log, settings file, native calls and start-up |
| `assets/` | The font of the cards |
| `sdk/vise.h` | The plugin header of VISE 0.9.8, unchanged |

## Licence

[MIT](LICENSE). Edit it, translate it, port it or build your own mod on it, free or paid. The licence asks you to keep the copyright notice. Please also credit **Hotline** on your mod's page.

## Credits

- **Hotline**: author of POOLFESSIONAL.
- **PoolOverhead contributors**: **Pool+**. The layout of the game's pool script objects, the rules followed when they are not found and the numbers of the camera above the table come from it.
- **letilav0** and contributors: [VISE](https://github.com/letilav0/VISE) and its SDK.
- **The Barlow Project Authors**: the Barlow Condensed font.

Third-party notices are in [THIRD_PARTY.md](THIRD_PARTY.md).

This is a fan-made mod, not affiliated with or endorsed by Rockstar Games or Take-Two Interactive. No game file is distributed here.
