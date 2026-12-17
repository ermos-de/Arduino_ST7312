# 🖥️ Arduino ST7312 Library

This library allows you to control ST7312-based OLED displays (default **88×48**, I²C address `0x3C`) using an Arduino-compatible board such as the ESP32-C3. It is adapted from `Arduino_ST7315` and handles the 88×48 vertical RAM offset (`yOffset = 8` in a 64-row layout) automatically so sketches can use native `0..87` and `0..47` coordinates.

The ST7312 is a monochrome dot-matrix display driver/controller communicating over the `Wire` (I²C) interface with integrated display RAM and voltage generation circuitry, suited for compact information displays and embedded interfaces.

## 🖌️ Graphics API
The `Arduino_ST7312` library is built on top of the Arduino Graphics library and uses its APIs to draw content on the screen.

🔗 Arduino Graphics library:
https://github.com/arduino-libraries/ArduinoGraphics

## ⚙️ Low-level Driver API
This library also provides a low-level driver class (`Arduino_ST7312_Driver`) that can be used independently of the graphics abstraction layer.

You can use this driver:
- As a backend for your own graphics library
- Directly to control the display hardware without graphics abstraction
- To implement custom display control logic

## 📄 License & Attribution
- Original `Arduino_ST7315` codebase: Copyright (C) Arduino s.r.l. and/or its affiliated companies, licensed under the **Mozilla Public License, v. 2.0 (MPL-2.0)** (see `LICENSE.txt`).
- `Arduino_ST7312` adaptation (88×48 support and defaults): **Mehmet Ersöz**, created with assistance from **Gemini**.
