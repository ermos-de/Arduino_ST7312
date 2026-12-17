#include <Wire.h>
#include "Arduino_ST7312.h"

#define SCREEN_WIDTH    88
#define SCREEN_HEIGHT   48
#define SCREEN_ADDRESS  0x3C

#define I2C_SDA_PIN     5
#define I2C_SCL_PIN     6

Arduino_ST7312 Display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, SCREEN_ADDRESS);

void setup() {
    Serial.begin(115200);
    delay(300);

    Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);

    if (!Display.begin()) {
        Serial.println("ST7312: could not allocate the framebuffer");
        while (1) {
            delay(100);
        }
    }

    Display.beginDraw();
    Display.background(0, 0, 0);
    Display.stroke(255, 255, 255);

    Display.rect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT);
    Display.line(0, 0, SCREEN_WIDTH - 1, SCREEN_HEIGHT - 1);
    Display.line(SCREEN_WIDTH - 1, 0, 0, SCREEN_HEIGHT - 1);
    Display.circle(SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2, 16);

    Display.textFont(Font_5x7);
    Display.text("88x48", 6, 4);

    Display.endDraw();
}

void loop() {
}
