# UMoria 5.6 for the Sinclair QL

The QL build uses the UMoria 5.6 C release at [upstream revision 0db3be8](https://github.com/HunterZ/umoria/tree/0db3be894ce564ab7649b5615dd5daf2f0b9d9df). It runs as a 68000 QDOS job and draws the game through QDOS console calls.

## Play

Unzip the release on the host and mount the folder containing `moria_exe` as a writable drive. A local build puts those files in `play`. Use your own emulator and ROM or SMSQ/E installation. The lowest verified QDOS configuration is 640 KiB of guest RAM.

For the standard 512 × 256 QL display, select `MODE 4`. With Toolkit II or SMSQ/E, use the command for your drive.

| Emulator | Drive | SuperBASIC command |
| --- | --- | --- |
| QPC2 | `DOS1_` | `EW dos1_moria_exe;'-pdos1_'` |
| Q-emuLator | `WIN1_` | `EW win1_moria_exe;'-pwin1_'` |

Leave the job and its companion files together. The `-p` option specifies the QL device or directory prefix for game data, `moria_save` and `moria_scores`. You can omit it when the data files are on the first matching drive among `WIN1_`, `DOS1_`, `FLP1_` and `MDV1_`.

Use digits `1`–`9` to move or wait, `>` to descend a staircase, `?` for command help, and `Ctrl+X` to save and exit. Launch the same command again to resume. `Ctrl`+`Left` is backspace when entering text. The upstream `-r` option selects roguelike movement keys.

At character creation, type the letters listed for race, sex and class. Press Escape to accept the rolled stats and Return after typing your name.

The executable uses a QDOS host-file header to carry its executable type and data-space allocation. Mount the folder directly in the emulators or use a QL-aware transfer utility that preserves that metadata when copying onto native media.

UMoria sizes its console at launch. A 512 × 256 display uses the original 80 × 24 text layout and 66 × 22 dungeon view. A larger SMSQ/E guest display gives the dungeon more rows and columns at the same character size. Set the guest resolution before launching the game. In Q-emuLator, the larger display uses SMSQ/E with Q60 video emulation. Dungeon generation, lighting and spell effects use the original gameplay panel.

In QPC2, select the guest resolution in the display settings. In Q-emuLator, enable Q60 video emulation and load the [Q-emuLator build of SMSQ/E](https://terdina.net/ql/software.html). In SMSQ/E, run `DISP_COLOUR 3,1024,768` before starting UMoria for the larger view.

## Build on Windows

Install Python 3 and extract [QDOS-GCC 2.95.3 for Windows](https://github.com/xXorAa/qdos-gcc-2.95.3/releases/tag/qdos-gcc-mingw32-v1.0). Pass the extracted directory that contains `bin`, `include` and `lib`.

```powershell
python -B build_ql.py --toolchain C:\path\to\qdos-gcc
```

The build places the job and required data in `play`. Existing saves and score files in that directory are kept. On the development PC, the default toolchain is in `C:\Source\codex-workspace\.scratch\qlmoria\qdos-gcc`.

The QL port uses QDOS job switching in place of the Unix shell command. UMoria's license is in [LICENSE](LICENSE).

After building, use this command to create the emulator archive and its SHA-256 checksum.

```powershell
python -B package_ql.py QLMoria-0.1.0-emulator.zip
```

## Emulator verification

The same executable was tested on QPC2 with SMSQ/E and 4 MB of RAM, and Q-emuLator with the JS QDOS ROM, Toolkit II and 640 KB of RAM. Both tests created a character, moved through the town, descended to 50 feet, saved, resumed on that level, and saved again. The score file was updated in both sessions.

Both emulators also passed a Mage playthrough that learned and cast Magic Missile, bought and sold an item, exchanged melee blows, and died from an enemy attack. Each run exported the character record, recorded the killer in the high-score table, and offered new-character creation on restart. The QPC2 character died to a Kobold at 50 feet. The Q-emuLator character died to a Mean-Looking Mercenary in town.

The console update shares one QDOS console for input and display on a normal launch. It retries timed-out reads and resumes pending redraws after an interrupted write. The updated executable passed movement, inventory, and a save-and-resume at 50 feet in both emulators. Q-emuLator also accepted Windows keystrokes after a deliberate QDOS console freeze and thaw.

The automatic layout passed movement, inventory, and a save-and-resume at 512 × 256 and 1024 × 768 in both emulators, and at 800 × 600 in QPC2. At both larger resolutions the dungeon drew tiles beyond the original view in both directions.

Physical QL hardware has yet to be tested.
