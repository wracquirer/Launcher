
#include "core/powerSave.h"
#include <interface.h>

#include "hal/bright/bright.h"
#include "hal/device.h"
#include "hal/inputs/touch.h"

#include "idf/launcher_platform.h"

#include <Arduino.h>

// ============================================================
// ESP32-S3 N16R8
// ST7789 240x320
// XPT2046 Resistive Touch
// ============================================================

// XPT2046 pins are configured through platformio.ini:
// CYD28_TouchR_CLK
// CYD28_TouchR_MOSI
// CYD28_TouchR_MISO
// CYD28_TouchR_CS
// CYD28_TouchR_IRQ

// ============================================================
// TOUCH CONFIGURATION
// ============================================================

static DeviceTouch touchCfg() {

    DeviceTouch cfg;

    // Rotation: 0, 1, 2, 3
    const bool swapXY[4] = {
        true, false, true, false
    };

    const bool mirrorX[4] = {
        true, false, false, true
    };

    const bool mirrorY[4] = {
        false, false, true, true
    };

    for (int i = 0; i < 4; i++) {
        cfg.SwapXY[i] = swapXY[i];
        cfg.MirrorX[i] = mirrorX[i];
        cfg.MirrorY[i] = mirrorY[i];
    }

    return cfg;
}

// ============================================================
// GPIO SETUP
// ============================================================

void _setup_gpio() {

    // XPT2046 Chip Select
    pinMode(CYD28_TouchR_CS, OUTPUT);
    digitalWrite(CYD28_TouchR_CS, HIGH);

    // Display Chip Select
    pinMode(TFT_CS, OUTPUT);
    digitalWrite(TFT_CS, HIGH);

    // SD Card Chip Select
    pinMode(SDCARD_CS, OUTPUT);
    digitalWrite(SDCARD_CS, HIGH);
}

// ============================================================
// POST GPIO SETUP
// ============================================================

void _post_setup_gpio() {

    // Initialize XPT2046.
    // true = Touch uses the display's shared SPI bus.

    if (!hal_touch_init(touchCfg(), 0, true)) {

        launcherConsolePrintf(
            "XPT2046 Touch IC not started\n"
        );

    } else {

        launcherConsolePrintf(
            "XPT2046 Touch IC started\n"
        );
    }

    // Initialize display backlight.
    // Called after TFT initialization.

    hal_bright_attach(TFT_BL);
    hal_bright_set(TFT_BL, bright);
}

// ============================================================
// LATE GPIO SETUP
// ============================================================

void _late_setup_gpio() {
}

// ============================================================
// BRIGHTNESS
// ============================================================

void _setBrightness(uint8_t brightval) {

    hal_bright_set(TFT_BL, brightval);
}

// ============================================================
// INPUT HANDLER
// REQUIRED BY LAUNCHER
// ============================================================

void InputHandler(void) {

    static unsigned long lastTouchRead = 0;

    // Touch SPI reading is relatively slow.
    // Normal polling: 200ms.
    // LongPress: allow continuous touch reading.

    if (millis() - lastTouchRead > 200 || LongPress) {

        BruceTouchPoint t;

        if (hal_touch_read(touchCfg(), t)) {

            lastTouchRead = millis();

            // Publish touch point to Launcher.
            // This also handles screen wake-up.

            hal_touch_apply(t);
        }
    }
}

// ============================================================
// POWER OFF
// ============================================================

void powerOff() {

    hal_bright_set(TFT_BL, 0);

    esp_deep_sleep_start();
}

// ============================================================
// REBOOT
// ============================================================

void checkReboot() {
}
