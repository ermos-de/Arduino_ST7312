/*
  Copyright (C) Arduino s.r.l. and/or its affiliated companies
  This Source Code Form is subject to the terms of the Mozilla
  Public License (MPL), v 2.0. You can obtain a copy of the MPL
  at http://mozilla.org/MPL/2.0/
*/

#ifndef _ARDUINO_ST7312_DRIVER_H
#define _ARDUINO_ST7312_DRIVER_H

#include <Wire.h>

// @enum Arduino_ST7312_OLEDVoltage
// @brief Driving voltage produced by the display controller's built-in booster.
// These are the CP[1:0] settings of the Power Control instruction.

enum class Arduino_ST7312_OLEDVoltage : uint8_t
{
    Volts7_5 = 0,
    Volts6_0 = 1,
    Volts8_5 = 2,
    Volts9_0 = 3
};

// @struct Arduino_ST7312_PanelConfiguration
// @brief Settings that belong to the display module rather than to the
// controller. Defaults are tuned for the 88x48 ST7312 I2C module.

struct Arduino_ST7312_PanelConfiguration
{
    // Mirror the horizontal axis (MX) and the vertical axis (MY).
    bool segmentReverse = true;
    bool comReverse     = false;

    // Contrast, EV[7:0].
    uint8_t contrast = 0x7F;

    // Pre-charge period, P2[3:0] in the high nibble and P1[3:0] in the low
    // nibble. Neither nibble may be zero.
    uint8_t preChargePeriod = 0x22;

    // Built-in booster on for internal VOLED, off to supply VOLED externally,
    // and the voltage the booster produces.
    bool internalBooster = true;
    Arduino_ST7312_OLEDVoltage oledVoltage = Arduino_ST7312_OLEDVoltage::Volts7_5;
};

// @class Arduino_ST7312_Driver
// @brief Low-level driver for ST7312 OLED displays (default 88x48).

class Arduino_ST7312_Driver
{
public:
    Arduino_ST7312_Driver(
        int width = 88,
        int height = 48,
        TwoWire *wire = &Wire,
        uint8_t address = 0x3C,
        const Arduino_ST7312_PanelConfiguration &panel = Arduino_ST7312_PanelConfiguration(),
        int yOffset = 8
    );

    ~Arduino_ST7312_Driver();

    int begin();
    void end();

    void set(int x, int y, bool on);
    void clear();
    void update();

    int yOffset() const { return _yOffset; }

private:
    void command(uint8_t c);
    void commandList(const uint8_t *cmds, uint8_t n);

private:
    int         _width;
    int         _height;
    int         _ramHeight;
    int         _yOffset;
    TwoWire     *_wire;
    uint8_t     _address;
    uint8_t     *_buffer;

    Arduino_ST7312_PanelConfiguration _panel;
};

#endif // _ARDUINO_ST7312_DRIVER_H
