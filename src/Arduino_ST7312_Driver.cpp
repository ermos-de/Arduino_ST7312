/*
  Copyright (C) Arduino s.r.l. and/or its affiliated companies
  This Source Code Form is subject to the terms of the Mozilla
  Public License (MPL), v 2.0. You can obtain a copy of the MPL
  at http://mozilla.org/MPL/2.0/
*/
#include <algorithm>
#include <Arduino.h>
#include "Arduino_ST7312_Driver.h"

// Determine Wire library max buffer size
#if defined(I2C_BUFFER_LENGTH)      // e.g., Renesas Wire Lib
    #define WIRE_MAX_BUF_LEN std::min<size_t>(255, I2C_BUFFER_LENGTH)
#elif defined(BUFFER_LENGTH)        // e.g., AVR Wire Lib
    #define WIRE_MAX_BUF_LEN std::min<size_t>(255, BUFFER_LENGTH)
#elif defined(SERIAL_BUFFER_SIZE)   // e.g., SAMD Wire Lib uses RingBuffer
    #define WIRE_MAX_BUF_LEN std::min<size_t>(255, SERIAL_BUFFER_SIZE - 1)
#else
    #define WIRE_MAX_BUF_LEN 32     // Conservative default (e.g. ESP32/standard Wire)
#endif

// I2C control byte. Selects whether following bytes are instructions or display data.
#define ST7312_CONTROL_BYTE_COMMAND          0x00 // A0 = 0
#define ST7312_CONTROL_BYTE_DATA             0x40 // A0 = 1

// Addressing
#define ST7312_COMMAND_DATA_ADDRESS_MODE     0x20 // + DA[1:0]
#define ST7312_DATA_ADDRESS_MODE_HORIZONTAL  0x00
#define ST7312_DATA_ADDRESS_MODE_VERTICAL    0x01
#define ST7312_DATA_ADDRESS_MODE_PAGE        0x02
#define ST7312_COMMAND_COLUMN_ADDRESS_2      0x21 // + CS[6:0], CE[6:0]
#define ST7312_COMMAND_PAGE_ADDRESS_2        0x22 // + PS[2:0], PE[2:0]
#define ST7312_COMMAND_PAGE_ADDRESS_1        0xB0 // | Y[2:0],  page mode only
#define ST7312_COMMAND_COLUMN_ADDRESS_1_LOW  0x00 // | X[3:0],  page mode only
#define ST7312_COMMAND_COLUMN_ADDRESS_1_HIGH 0x10 // | X[6:4],  page mode only
#define ST7312_COMMAND_START_LINE            0x40 // | SL[5:0]

// Panel geometry and orientation
#define ST7312_COMMAND_SEGMENT_DIRECTION     0xA0 // | MX
#define ST7312_SEGMENT_DIRECTION_REVERSE     0x01 // MX = 1
#define ST7312_COMMAND_DUTY                  0xA8 // + DT[5:0]
#define ST7312_COMMAND_COM_DIRECTION         0xC0 // | MY << 3
#define ST7312_COM_DIRECTION_REVERSE         0x08 // MY = 1
#define ST7312_COMMAND_COM0                  0xD3 // + C[5:0]
#define ST7312_COMMAND_COM_PIN_CONFIGURATION 0xDA // + VDIR | ALT | base
#define ST7312_COM_PIN_BASE                  0x02 // fixed bits of the argument
#define ST7312_COM_PIN_INTERLACE             0x10 // ALT  = 1
#define ST7312_COM_PIN_VERTICAL_REVERSE      0x20 // VDIR = 1

// Appearance
#define ST7312_COMMAND_CONTRAST              0x81 // + EV[7:0]
#define ST7312_COMMAND_ALL_PIXEL_ON          0xA4 // | AP
#define ST7312_ALL_PIXEL_ON_ENABLE           0x01 // AP  = 1
#define ST7312_COMMAND_INVERSE_DISPLAY       0xA6 // | INV
#define ST7312_INVERSE_DISPLAY_ENABLE        0x01 // INV = 1

// Power and timing
#define ST7312_COMMAND_INTERNAL_IREF         0xAD // + Iref | EXT
#define ST7312_COMMAND_DISPLAY_ON_OFF        0xAE // | DSP
#define ST7312_DISPLAY_ON                    0x01 // DSP = 1
#define ST7312_COMMAND_FRAME_RATE            0xD5 // + FR[3:0] << 4 | DK[3:0]
#define ST7312_COMMAND_PRE_CHARGE_PERIOD     0xD9 // + P2[3:0] << 4 | P1[3:0]
#define ST7312_COMMAND_VCOMH                 0xDB // + VC[1:0] << 4
#define ST7312_COMMAND_POWER_CONTROL         0x8D // + CP1 | base | VB | CP0
#define ST7312_POWER_CONTROL_BASE            0x10 // fixed bits of the argument
#define ST7312_POWER_CONTROL_BOOSTER_ON      0x04 // VB = 1: internal VOLED
#define ST7312_POWER_CONTROL_CP0             0x01
#define ST7312_POWER_CONTROL_CP1             0x80

// Multi-byte DDRAM clear sequence
static const uint8_t ST7312_SEQUENCE_CLEAN_DDRAM[] = {
    0x94, 0x5A, 0x80, 0x94, 0xA5
};

// Scrolling and idle
#define ST7312_COMMAND_SCROLL_STOP           0x2E
#define ST7312_COMMAND_SCROLL_START          0x2F
#define ST7312_COMMAND_NO_OPERATION          0xE3

static uint8_t powerControlArgument(Arduino_ST7312_OLEDVoltage voltage, bool internalBooster)
{
    const uint8_t cp = (uint8_t)voltage;

    uint8_t argument = ST7312_POWER_CONTROL_BASE;

    if (cp & 0x02) {
        argument |= ST7312_POWER_CONTROL_CP1;
    }
    if (cp & 0x01) {
        argument |= ST7312_POWER_CONTROL_CP0;
    }
    if (internalBooster) {
        argument |= ST7312_POWER_CONTROL_BOOSTER_ON;
    }

    return argument;
}

Arduino_ST7312_Driver::Arduino_ST7312_Driver(int width, int height, TwoWire *wire, uint8_t address,
                                             const Arduino_ST7312_PanelConfiguration &panel, int yOffset)
    : _width(width)
    , _height(height)
    , _ramHeight((yOffset > 0 && height <= 48) ? 64 : height)
    , _yOffset((yOffset >= 0) ? yOffset : 0)
    , _wire(wire)
    , _address(address)
    , _buffer(nullptr)
    , _panel(panel)
{
}

Arduino_ST7312_Driver::~Arduino_ST7312_Driver()
{
    end();

    free(_buffer);
    _buffer = nullptr;
}

int Arduino_ST7312_Driver::begin()
{
    const size_t bufferSize = (size_t)_width * (size_t)(_ramHeight / 8);

    free(_buffer);

    _buffer = (uint8_t *)malloc(bufferSize);
    if (!_buffer) {
        return 0;
    }
    clear();

    // Note: Call Wire.begin(sda, scl) before Display.begin() on boards with custom I2C pins.
    const uint8_t initCmds[] = {
        ST7312_COMMAND_DISPLAY_ON_OFF,
        ST7312_COMMAND_SCROLL_STOP,

        ST7312_COMMAND_DATA_ADDRESS_MODE, ST7312_DATA_ADDRESS_MODE_HORIZONTAL,
        ST7312_COMMAND_START_LINE | 0x00,

        // Duty matches _ramHeight (63 for 64 rows) so the 48px visible window is not clipped at the bottom.
        ST7312_COMMAND_DUTY, (uint8_t)((_ramHeight - 1) & 0x3F),
        ST7312_COMMAND_COM0, 0x00,
        ST7312_COMMAND_COM_PIN_CONFIGURATION,
            ST7312_COM_PIN_BASE | ST7312_COM_PIN_INTERLACE,
        (uint8_t)(ST7312_COMMAND_SEGMENT_DIRECTION |
            (_panel.segmentReverse ? ST7312_SEGMENT_DIRECTION_REVERSE : 0)),
        (uint8_t)(ST7312_COMMAND_COM_DIRECTION |
            (_panel.comReverse ? ST7312_COM_DIRECTION_REVERSE : 0)),

        ST7312_COMMAND_CONTRAST, _panel.contrast,
        ST7312_COMMAND_ALL_PIXEL_ON,
        ST7312_COMMAND_INVERSE_DISPLAY,

        ST7312_COMMAND_FRAME_RATE, 0x80,
        ST7312_COMMAND_PRE_CHARGE_PERIOD, _panel.preChargePeriod,
        ST7312_COMMAND_VCOMH, 0x20,
        ST7312_COMMAND_POWER_CONTROL,
            powerControlArgument(_panel.oledVoltage, _panel.internalBooster)
    };
    commandList(initCmds, sizeof(initCmds));

    commandList(ST7312_SEQUENCE_CLEAN_DDRAM, sizeof(ST7312_SEQUENCE_CLEAN_DDRAM));
    command(ST7312_COMMAND_DISPLAY_ON_OFF | ST7312_DISPLAY_ON);

    return 1;
}

void Arduino_ST7312_Driver::end()
{
    command(ST7312_COMMAND_DISPLAY_ON_OFF);
}

void Arduino_ST7312_Driver::set(int x, int y, bool on)
{
    if (!_buffer) {
        return;
    }

    const int mappedY = y + _yOffset;
    if (x < 0 || mappedY < 0 || x >= _width || mappedY >= _ramHeight) {
        return;
    }

    const uint16_t index = (uint16_t)x + (uint16_t)(mappedY / 8) * (uint16_t)_width;
    const uint8_t  bit   = (uint8_t)(1U << (mappedY & 7));

    if (on) {
        _buffer[index] |= bit;
    } else {
        _buffer[index] &= (uint8_t)~bit;
    }
}

void Arduino_ST7312_Driver::clear()
{
    if (_buffer) {
        memset(_buffer, 0, (size_t)_width * (size_t)(_ramHeight / 8));
    }
}

void Arduino_ST7312_Driver::update()
{
    if (!_buffer) {
        return;
    }

    const uint8_t colOffset = 0;
    const uint8_t cmdList[] = {
        ST7312_COMMAND_COLUMN_ADDRESS_2,
        colOffset,
        (uint8_t)(colOffset + _width - 1),
        ST7312_COMMAND_PAGE_ADDRESS_2,
        0,
        (uint8_t)((_ramHeight / 8) - 1)
    };
    commandList(cmdList, sizeof(cmdList));

    const size_t bufferSize = (size_t)_width * (size_t)(_ramHeight / 8);
    const uint8_t *ptr      = _buffer;
    size_t remaining        = bufferSize;

    const size_t maxPayload = WIRE_MAX_BUF_LEN - 1;

    while (remaining > 0) {
        const size_t chunkSize = std::min(remaining, maxPayload);

        _wire->beginTransmission(_address);
        _wire->write(ST7312_CONTROL_BYTE_DATA);
        _wire->write(ptr, chunkSize);
        _wire->endTransmission();

        ptr       += chunkSize;
        remaining -= chunkSize;
    }
}

void Arduino_ST7312_Driver::command(uint8_t c)
{
    _wire->beginTransmission(_address);
    _wire->write(ST7312_CONTROL_BYTE_COMMAND);
    _wire->write(c);
    _wire->endTransmission();
}

void Arduino_ST7312_Driver::commandList(const uint8_t *cmds, uint8_t n)
{
    const size_t maxPayload = WIRE_MAX_BUF_LEN - 1;
    size_t remaining = n;

    while (remaining > 0) {
        const size_t chunkSize = std::min(remaining, maxPayload);

        _wire->beginTransmission(_address);
        _wire->write(ST7312_CONTROL_BYTE_COMMAND);
        _wire->write(cmds, chunkSize);
        _wire->endTransmission();

        cmds      += chunkSize;
        remaining -= chunkSize;
    }
}
