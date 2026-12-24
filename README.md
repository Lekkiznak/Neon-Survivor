# Neon Survivor — Flipper Zero

NEON SURVIVOR

A futuristic arcade game developed for Flipper Zero.

Avoid obstacles, survive as long as possible, collect points and try to beat your high score.

Features

- Simple button-based controls
- Falling obstacles
- 3-life system
- Score tracking
- Increasing difficulty
- Main menu
- Game Over screen
- Designed for Flipper Zero's 128×64 display

Controls

Button| Action
LEFT| Move left
RIGHT| Move right
OK| Start / Restart
BACK| Exit

Installation

You can get NEON SURVIVOR in two ways:

Option 1 – Download a published release

1. Open the "Releases" (../../releases) page.
2. Download the latest published ".fap" file.
3. Copy it to your Flipper Zero microSD card.
4. Place it in the "apps/Games" directory.
5. Launch it from Apps → Games → Neon Survivor.

Option 2 – Build it yourself

1. Clone or download this repository.
2. Install uFBT.
3. Run the following commands:

python -m pip install ufbt
ufbt update --channel=release
ufbt

The compiled ".fap" file will be available in the "dist" directory.

Technologies

- C
- Flipper Zero SDK
- uFBT
- GitHub Actions

Project Status

Actively developed.

Author

lekiiznak

NEON SURVIVOR is an independent arcade game created and developed by lekiiznak for Flipper Zero.
