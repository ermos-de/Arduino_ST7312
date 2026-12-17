/*
  Copyright (C) Arduino s.r.l. and/or its affiliated companies
  This Source Code Form is subject to the terms of the Mozilla
  Public License (MPL), v 2.0. You can obtain a copy of the MPL
  at http://mozilla.org/MPL/2.0/
*/

#ifndef _ARDUINO_ST7312_H
#define _ARDUINO_ST7312_H

#include <ArduinoGraphics.h>
#include "Arduino_ST7312_Driver.h"

// @class Arduino_ST7312
// @inherits ArduinoGraphics
// @brief Graphics abstraction for ST7312 displays (default 88x48) using ArduinoGraphics.

class Arduino_ST7312 : public ArduinoGraphics
{
public:
    Arduino_ST7312(
        int width = 88,
        int height = 48,
        TwoWire *wire = &Wire,
        uint8_t address = 0x3C,
        const Arduino_ST7312_PanelConfiguration &panel = Arduino_ST7312_PanelConfiguration(),
        int yOffset = 8
    );

    ~Arduino_ST7312() override {}

    int begin() override;
    void end() override;

    void beginDraw() override {}
    void endDraw() override;

    void set(int x, int y, uint8_t r, uint8_t g, uint8_t b) override;

protected:
    Arduino_ST7312_Driver _driver;
};

#endif // _ARDUINO_ST7312_H
