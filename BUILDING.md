# Building Puzzle and Bugs for Nintendo 3DS

## What you need

[devkitPro](https://devkitpro.org/wiki/Getting_Started) with the `3ds-dev` group and the `3ds-libvorbisidec` package. The Docker image `devkitpro/devkitarm` already has everything.

    export DEVKITPRO=/opt/devkitpro DEVKITARM=/opt/devkitpro/devkitARM
    make

This creates `puzzle-and-bugs.3dsx`, for the Homebrew Launcher or an emulator such as [Azahar](https://azahar-emu.org).

To build the installable `puzzle-and-bugs.cia`, put [makerom](https://github.com/3DSGuy/Project_CTR) and [bannertool](https://github.com/carstene1ns/3ds-bannertool) in your `PATH` and run `make cia`. If you share your own version, change `UniqueId` in `cia.rsf` first. Otherwise it replaces the original game on the console.

## Placeholder images

The original interface uses art from, or modeled on, [Cozy Desk UI](https://werter08.itch.io/cozy-desk-ui) by Werter. Its license allows using the art in a game but not sharing it as files, so this repository has plain placeholder shapes instead. The game builds and plays normally with them.

To change the look, replace the files below with PNGs of the same name and size, with transparency, and run `make` again. You can draw your own, or get the pack from Werter's page and scale its images to these sizes. If you use the pack, do not commit those images to a public repository.

Names ending in `_0`, `_1` and `_2` are three frames of the same drawing. The game cycles through them to make the outline wiggle. Three equal copies work too, without the wiggle.

| Files | Size | What it is |
| --- | --- | --- |
| `gfx/boards/009-TRAY_0` to `011-TRAY_2` | 90x236 | Ladybug tray |
| `gfx/bugs/155-CHECK` | 62x62 | Check mark |
| `gfx/bugs/156-FAIL` | 62x62 | Error mark |
| `gfx/bugs/158-HAND_OPEN`, `159-HAND_CLOSED` | 42x42 | Tutorial hand |
| `gfx/bugs/160-LOCK` | 20x20 | Locked level |
| `gfx/papers/000-PAPER_B_0` to `002-PAPER_B_2` | 312x232 | Large paper, bottom screen |
| `gfx/papers/003-PAPER_T_0` to `005-PAPER_T_2` | 336x178 | Large paper, top screen |
| `gfx/papers2/000-COACH_0` to `002-COACH_2` | 380x104 | Tutorial paper |
| `gfx/papers2/003-CARD_0` to `005-CARD_2` | 264x104 | Small paper |
| `gfx/ui/000-GOLD_L_0` to `002-GOLD_L_2` | 200x42 | Main button |
| `gfx/ui/003-CREAM_L_0` to `005-CREAM_L_2` | 200x42 | Button |
| `gfx/ui/006-GOLD_M_0` to `008-GOLD_M_2` | 134x38 | Main button, narrow |
| `gfx/ui/009-CREAM_M_0` to `011-CREAM_M_2` | 134x38 | Button, narrow |
| `gfx/ui/012-NODE_GOLD_0` to `014-NODE_GOLD_2` | 42x47 | Current level |
| `gfx/ui/015-NODE_CREAM_0` to `017-NODE_CREAM_2` | 42x47 | Open level |
| `gfx/ui/018-NODE_OFF_0` to `020-NODE_OFF_2` | 42x47 | Locked level |
| `gfx/ui/021-COIN_BACK_0` to `023-COIN_BACK_2` | 42x49 | Back button |
| `gfx/ui/024-COIN_MENU_0` to `026-COIN_MENU_2` | 42x49 | Menu button |
| `gfx/ui/027-NEXT_0` to `029-NEXT_2` | 32x28 | Arrow, pointing right |
| `gfx/ui/030-HEART_0` to `032-HEART_2` | 28x26 | Heart |
| `gfx/ui/033-HEART_EMPTY_0` to `035-HEART_EMPTY_2` | 28x26 | Lost heart |
| `gfx/ui/036-STAR_0` to `038-STAR_2` | 22x22 | Star |
| `gfx/ui/039-STAR_L_0` to `041-STAR_L_2` | 54x54 | Star, large |
| `gfx/ui/042-STAR_CYAN_0` to `044-STAR_CYAN_2` | 22x22 | Cyan star |
| `gfx/ui/045-STAR_CYAN_L_0` to `047-STAR_CYAN_L_2` | 54x54 | Cyan star, large |
| `gfx/ui/048-STAR_EMPTY_0` to `050-STAR_EMPTY_2` | 22x22 | Empty star |
| `gfx/ui/051-STAR_EMPTY_L_0` to `053-STAR_EMPTY_L_2` | 54x54 | Empty star, large |
| `gfx/ui/054-PLATE_0` to `056-PLATE_2` | 128x40 | Level name and moves |
| `gfx/ui/057-SIGN_0` to `059-SIGN_2` | 150x32 | "Endless mode" sign |

All of them are `.png` files.

## Folders

| Folder | What it has |
| --- | --- |
| `source/` | The game, in C++. The rules are in `logic.cpp`. The `gen_*.h` files were generated from the web version |
| `gfx/` | Images. Each `.t3s` file lists the images of one texture, and the order must match `source/gen_art.h` |
| `romfs/sound/` | Music and sound effects |
| `banner/`, `icon.png` | What the HOME Menu shows |
| `fonts/` | Fonts, under the SIL Open Font License. `fonts.txt` lists the characters included in the game |
| `enviar/` | Optional: sends the `.cia` from a computer to a 3DS with a QR code. Copy the `.cia` into this folder first |

Comments in the code are in Portuguese.
