# ESP32 experiments

Learning electronics and ESP32 boards, one small build at a time.

## Setup (once per machine)

Needs Python 3.12 and, on Windows, the CP210x USB driver. In PowerShell:

    py -3.12 -m venv .venv
    .venv\Scripts\pip install -r requirements.txt

The first build also downloads the ESP32 compilers, which takes several GB of disk and a while.

## Check the board

    .venv\Scripts\pio run -e board-info -t upload -t monitor

If it sticks on "Connecting...", hold the board's BOOT button until "Writing" appears. Every 5 seconds the board then prints its chip, CPU, flash and memory details. Press Ctrl+C to stop.

This replaces whatever program is on the board.

## Build something

You write the code. Claude Code looks things up.

1. Create `experiments/<name>/brief.md` and say in a few lines what you want to build.
2. Copy the `[env:board-info]` section in `platformio.ini` and change both names to `<name>`.
3. Write `main.cpp`, starting from pseudocode in comments if that helps.
4. When you get stuck, ask Claude Code in plain words, such as "how do I read a button without it triggering twice?" You get the answer, then how the sources back it up, with links.
5. Build and flash it with the command above, using `<name>` in place of `board-info`.

There are no commands to run. The rules Claude follows are in `CLAUDE.md`, so edit them as you go.
