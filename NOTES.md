# Notes

Useful things learned along the way, newest at the bottom.

## Where a C++ program starts

- **Added:** 2026-12-29, while starting button-light-press
- **Why:** I had a blank main.cpp, knew Java's `main()`, and wanted to know the C++ equivalent.

Regular C++, running on an operating system, starts at a function called `main()`, much like Java. It does not need to be inside a class.

A microcontroller has no such operating system, so the platform picks the starting point:

- **Arduino framework** (what this repo uses): you write `setup()`, which runs once after each power-up or reset, and `loop()`, which then runs over and over. This is an Arduino convention, used on other Arduino boards too, not only the ESP32.
- **ESP-IDF** (Espressif's own software, underneath Arduino here): the starting point you write is `app_main()`. Arduino's startup code already contains it, and that code calls `setup()` and `loop()`.

Sources: [cppreference: main function](https://en.cppreference.com/w/cpp/language/main_function.html), [Arduino setup()](https://raw.githubusercontent.com/arduino/reference-en/master/Language/Structure/Sketch/setup.adoc), [Arduino loop()](https://raw.githubusercontent.com/arduino/reference-en/master/Language/Structure/Sketch/loop.adoc), [ESP-IDF startup](https://docs.espressif.com/projects/esp-idf/en/v6.1.1/esp32/api-guides/startup.html), and `cores/esp32/main.cpp:52-128` in the installed framework (Arduino-ESP32 4.0.0).

## What the EN and BOOT buttons do

- **Added:** 2026-12-30, while working on button-light-press
- **Why:** I had planned to use EN as the button that turns on a light, and did not realise it resets the board.

**EN** (short for "enable") is the reset button. It is wired to the chip's on/off pin, `CHIP_PU`. Holding it down switches the chip off, and letting go starts the program again from `setup()`. Code can never read this button, because nothing is running while it is pressed.

**BOOT** is wired to GPIO 0, and what it does depends on when it is pressed:

- **While the board resets:** the chip goes into download mode and waits for a new program over USB, instead of running the one it has. This is why holding BOOT helps when an upload sticks on "Connecting...".
- **While a program is running:** it is an ordinary button that code can read. It reads `LOW` when pressed and `HIGH` when not.

To enter download mode by hand: hold BOOT, press and release EN, then let go of BOOT.

Sources: [ESP32-DevKitC user guide](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32/esp32-devkitc/user_guide.html), [ESP32 datasheet](https://www.espressif.com/sites/default/files/documentation/esp32_datasheet_en.pdf) (`CHIP_PU` pin), [esptool: boot mode selection](https://docs.espressif.com/projects/esptool/en/latest/esp32/advanced-topics/boot-mode-selection.html).
