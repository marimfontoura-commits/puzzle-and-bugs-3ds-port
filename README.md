# Puzzle and Bugs for Nintendo 3DS

<img src="images/banner.png" alt="Puzzle and Bugs" width="384">

**A game by Myriall (Mari Fontoura)**

A puzzle game about helping ladybugs cross the garden. Drag leaves on the touch screen to build a path of the same color or the same shape, then let each ladybug walk to the top. There is no timer.

The ladybugs you set free move into the garden on the top screen, which gets new decorations as more of them arrive.

<p>
<img src="images/screenshot-1-home.png" alt="Home screen with the garden on top" width="270">
<img src="images/screenshot-2-playing.png" alt="A ladybug about to follow a path of purple leaves" width="270">
<img src="images/screenshot-4-daily.png" alt="The daily challenge and the stars of the week" width="270">
</p>

## Features

- 12 levels, then an endless mode
- A daily challenge, the same for everyone on the same date, with no internet needed
- A playable tutorial and animated demos of the rules
- Stylus or buttons
- Stereoscopic 3D in the garden
- English, Portuguese and Spanish

## Install

You need a 3DS that can run homebrew. Download the files from the [latest release](../../releases/latest).

- **`puzzle-and-bugs.cia`** installs the game on the HOME Menu. Open it with FBI.
- **`puzzle-and-bugs.3dsx`** runs from the Homebrew Launcher. Copy it to the `/3ds/` folder of the SD card.

For sound, the SD card needs the file `/3ds/dspfirm.cdc`, which the DSP1 homebrew creates. Without it the game runs silently and tells you so on the home screen.

Both files share the same save, in `/3ds/puzzle-and-bugs/save.dat`.

## Buttons

| Button | Action |
| --- | --- |
| D-Pad or Circle Pad | Move the cursor |
| A | Pick up or drop a leaf, or drop the selected ladybug |
| Y | Select the next ladybug |
| X | Call the ladybugs waiting in line |
| B | Cancel or go back |
| START | Pause |
| SELECT | Quit, from the home screen |

## Source code

Feel free to download and modify the game. Everything we made for it is open source:

- **Code:** [MIT License](LICENSE).
- **Artwork by Myriall (Mari Fontoura), garden decorations, music and sound effects:** [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). You can use and change them, as long as you give credit.
- **Fonts, instrument samples and libraries:** each keeps its own license, listed in [CREDITS.md](CREDITS.md).

**What is not included:** the interface art from, or modeled on, [Cozy Desk UI](https://werter08.itch.io/cozy-desk-ui) by Werter. Its license does not allow sharing the files, so this repository has plain placeholder shapes instead. The game builds and plays with them, but it looks simpler than the screenshots. The screenshots and the ready-to-play files show the original art, which the licenses above do not cover.

[BUILDING.md](BUILDING.md) explains how to build the game and replace the placeholders.

## Credits

Puzzle and Bugs is a game by **Myriall (Mari Fontoura)**, who created the concept and the rules, drew the art and designed the interface. Full credits, licenses and the AI disclaimer are in [CREDITS.md](CREDITS.md).

You can also [play in the browser](https://myriall.itch.io/puzzle-and-bugs).
