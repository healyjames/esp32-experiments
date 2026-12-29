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
