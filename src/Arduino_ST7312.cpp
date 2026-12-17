/*
  Copyright (C) Arduino s.r.l. and/or its affiliated companies
  This Source Code Form is subject to the terms of the Mozilla
  Public License (MPL), v 2.0. You can obtain a copy of the MPL
  at http://mozilla.org/MPL/2.0/
*/

#include "Arduino_ST7312.h"

Arduino_ST7312::Arduino_ST7312(int width, int height, TwoWire *wire, uint8_t address,
                               const Arduino_ST7312_PanelConfiguration &panel, int yOffset)
    : ArduinoGraphics(width, height),
      _driver(width, height, wire, address, panel, yOffset)
{
}

int Arduino_ST7312::begin()
{
    return _driver.begin();
}

void Arduino_ST7312::end()
{
    _driver.end();
}

void Arduino_ST7312::endDraw()
{
    _driver.update();
}

void Arduino_ST7312::set(int x, int y, uint8_t r, uint8_t g, uint8_t b)
{
    const bool on = (r | g | b) > 127;
    _driver.set(x, y, on);
}
