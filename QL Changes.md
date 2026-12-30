# QL changes in QLMoria v0.1.0

QLMoria v0.1.0 ports the C version of UMoria 5.6 to QDOS and SMSQ/E on the Sinclair QL. The port is based on [upstream revision `0db3be8`](https://github.com/HunterZ/umoria/tree/0db3be894ce564ab7649b5615dd5daf2f0b9d9df). It retains UMoria's dungeon generation, combat, spells and shop rules.

## What changed on the QL

- **Executable and files.** QDOS-GCC builds one 68000 job, `moria_exe`, for both QPC2 and Q-emuLator. The game locates its data, `moria_save` and `moria_scores` through a QL device or directory prefix. Use `-p` to supply the prefix, or let the game look for its data on `WIN1_`, `DOS1_`, `FLP1_` and `MDV1_` in that order. The mounted game drive needs to be writable for saves and scores.
- **Console and keyboard.** A small adapter implements the curses calls UMoria uses through native QDOS console operations. It translates QL arrow keys, Return and backspace into the codes UMoria expects. A normal launch shares one console for input and display. The adapter retries timed-out reads and resumes interrupted redraws, addressing the input freeze seen in Q-emuLator.
- **Automatic screen sizing.** The game sizes its console at launch. At 512 × 256 it uses the classic 80 × 24 text grid and 66 × 22 dungeon view. Larger SMSQ/E guest displays show more dungeon tiles at the same character size. The original gameplay panel still governs lighting and spell effects.
- **Build and packaging.** [build_ql.py](build_ql.py) cross-builds the job on Windows and adds a QDOS host-file header that carries its executable type and data-space allocation. [package_ql.py](package_ql.py) validates that header and builds the emulator ZIP and its SHA-256 checksum. The [QL quick start](README-QL.md) has the launch commands and display setup. [QLMoria v0.1.0 release](https://github.com/HCumper/QLMoria/releases/tag/v0.1.0)

## The 11 modified upstream source files

| File | Change |
| --- | --- |
| [`source/config.h`](source/config.h) | Adds the `UMORIA_QL` build configuration, selects compatible headers and routes save, score, news, help and other data filenames through the QL path helper. |
| [`source/death.c`](source/death.c) | Uses the QL library declarations for file operations and opens scores in binary mode for display, lookup and updates. Closes the file after those operations and uses the existing platform path that avoids Unix `flock` calls. |
| [`source/dungeon.c`](source/dungeon.c) | Refreshes the additional visible map tiles before the next interactive command when the expanded view is active. |
| [`source/files.c`](source/files.c) | Checks the high-score file at startup with a binary read/write open, then closes it so later score operations can reopen it as needed. |
| [`source/io.c`](source/io.c) | Connects UMoria's screen setup, teardown, saved screen and bell to the QDOS console adapter. Maps dungeon drawing and cursor positions into the expanded view. The shell command directs players to the emulator or QL job controls for task switching. |
| [`source/main.c`](source/main.c) | Processes the QL `-p` option before opening game files and skips Unix user-ID setup. Accepts an explicit save filename or the QL default and checks its length before copying it. |
| [`source/misc1.c`](source/misc1.c) | Routes full dungeon redraws through the QL renderer when the display has room for an expanded map. |
| [`source/misc3.c`](source/misc3.c) | Places depth, hunger, speed, study and other status fields on the bottom row of the current QL console so they stay below the expanded map. |
| [`source/save.c`](source/save.c) | Opens save files in binary mode for writing and restoring so the QL C library preserves the serialized bytes. |
| [`source/store2.c`](source/store2.c) | Excludes the legacy `atol` declaration from the QL build so shop code uses the QDOS-GCC library declaration. |
| [`source/wizard.c`](source/wizard.c) | Excludes the same legacy `atol` declaration from the wizard command code in the QL build. |

## New QL source files

- [`ql_screen.c`](ql/ql_screen.c) and [`ql_screen.h`](ql/ql_screen.h) implement the QDOS console adapter, keyboard input, screen buffering and display sizing.
- [`ql_dungeon.c`](ql/ql_dungeon.c) and [`ql_dungeon.h`](ql/ql_dungeon.h) draw the expanded dungeon view and convert map coordinates to screen positions.
- [`ql_port.c`](ql/ql_port.c) and [`ql_port.h`](ql/ql_port.h) handle QL paths, provide a default player name and supply the signal-handler stubs used in the QL build.

## Verification

Tests in QPC2 and Q-emuLator covered character creation, movement, inventory, melee combat, buying and selling, learning and casting Magic Missile, death, character record export, high scores and saving and resuming at 50 feet. The automatic layout was tested at 512 × 256 and 1024 × 768 in both emulators, and at 800 × 600 in QPC2. The release ZIP was also tested after fresh extraction in QPC2 at 512 × 256 and Q-emuLator at 1024 × 768.

The lowest verified standard-display configuration used 640 KiB of guest RAM in Q-emuLator with the JS QDOS ROM and Toolkit II. The 1024 × 768 Q-emuLator setup used SMSQ/E with Q60 video emulation. Testing on physical QL hardware is pending.
