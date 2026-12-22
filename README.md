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

## Build something (in Claude Code)

1. `/begin blink an LED` researches the idea and writes a plan for you to approve.
2. `/next` builds one step with you and explains it. Repeat until the steps are done.
3. `/signoff` quizzes you on what you built, then offers to commit.

Each experiment lives in `experiments/<name>/`. The workflow is three Markdown files in `.claude/commands/`, so edit them as you go. Its shape is inspired by [forge-workflow](https://github.com/HansonWK/forge-workflow).
