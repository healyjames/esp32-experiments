# ESP32 experiments

A learning repo. The user is new to ESP32 boards and is learning electronics. Their understanding matters more than speed: a finished build they cannot explain is a failure.

## Board

- Classic ESP32 dev board (4 MB flash), USB serial through a CP210x chip. The exact module name is unconfirmed: it is printed on the metal can.
- Auto-reset into download mode has failed on this board. If an upload sticks on "Connecting...", the user holds the BOOT button until "Writing" appears.

## Commands (PowerShell, from the repo root)

- Build: .venv\Scripts\pio run -e NAME
- Flash and watch: .venv\Scripts\pio run -e NAME -t upload -t monitor (Ctrl+C stops the monitor)
- List serial ports: .venv\Scripts\pio device list

## Layout

- experiments/NAME/main.cpp is the code (Arduino C++), experiments/NAME/plan.md is the plan, progress and quiz result.
- Each experiment has an [env:NAME] section in platformio.ini. Library dependencies go in that section, pinned to a version.

## Workflow

/begin IDEA researches and plans. /next builds one step at a time. /signoff quizzes the user.

## Teaching

- Explain in plain English, and define each new term the first time it appears.
- Explain why, not only what: why this pin, why this resistor value (show the Ohm's law sum), why this function.
- Point to the real file and line when explaining code.
- Say when something is a guess, and check pinouts and limits against a datasheet rather than memory.

## Electronics safety

- Unplug USB before the user changes any wiring. They check it against the wiring table before plugging back in.
- GPIO pins are 3.3 V only. Never connect a 5 V signal directly to one.
- Every LED needs a series resistor. Aim for 12 mA or less per pin. Motors, relays, and LED strips need a driver and a suitable supply, never a GPIO pin.
- Pins to avoid: GPIO 6-11 (used by flash), and GPIO 0, 2, 5, 12, 15 (sampled at boot) unless the plan explains why it is safe.
- GPIO 34-39 are input only, with no internal pull-up or pull-down. ADC2 pins cannot do analogRead while Wi-Fi is on.
- No mains voltage projects. For bare lithium cells, stop and discuss protection and charging first.
