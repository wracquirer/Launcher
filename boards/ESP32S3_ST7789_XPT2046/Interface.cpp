
#include "hal/bright/bright.h"
#include "hal/device.h"
#include "hal/inputs/touch.h"

#include "idf/launcher_platform.h"
#include "powerSave.h"

#include <Arduino.h>
#include <interface.h>

// ============================================================
// ESP32-S3 N16R8
// ST7789 240x320
// XPT2046 Resistive Touch
// ============================================================

// Touch configuration
static DeviceTouch touchCfg() {

    DeviceTouch cfg;

    // Rotation: 0, 1, 2, 3
    bool swapXY[4] = {
        true,
        false,
        true,
        false
    };

    bool mirrorX[4] = {
        true,
        false,
        false,
        true
    };

    bool mirrorY[4] = {
        false,
        false,
        true,
        true
    };

    for (int i = 0; i < 4; i++) {
        cfg.SwapXY[i] = swapXY[i];
        cfg.MirrorX[i] = mirrorX[i];
        cfg.MirrorY[i] = mirrorY[i];
    }

    return cfg;
}

// ============================================================
// GPIO INITIALIZATION
// ============================================================

void _setup_gpio() {

    // Display CS
    launcherGpioOutput(TFT_CS);
    launcherGpioWrite(TFT_CS, HIGH);

    // Touch CS
    launcherGpioOutput(TOUCH_CS);
    launcherGpioWrite(TOUCH_CS, HIGH);

    // SD Card CS
    launcherGpioOutput(SDCARD_CS);
    launcherGpioWrite(SDCARD_CS, HIGH);
}

// ============================================================
// POST GPIO INITIALIZATION
// ============================================================

void _post_setup_gpio() {

    // Initialize XPT2046
    if (!hal_touch_init(touchCfg())) {

        launcherConsolePrintln(
            "XPT2046 Touch initialization failed!"
        );

    } else {

        launcherConsolePrintln(
            "XPT2046 Touch initialized successfully."
        );
    }

    // Initialize TFT backlight
    hal_bright_attach(TFT_BL);

    // Set current brightness
    hal_bright_set(TFT_BL, bright);
}

// ============================================================
// BRIGHTNESS CONTROL
// ============================================================

void _setBrightness(uint8_t brightval) {

    hal_bright_set(TFT_BL, brightval);
}

// ============================================================
// TOUCH INPUT HANDLER
// ============================================================

void InputHandler(void) {

    static unsigned long tm = 0;

    if (launcherMillis() - tm > 200 || LongPress) {

        LTouchPoint t;

        checkPowerSaveTime();

        if (hal_touch_read(touchCfg(), t)) {

            tm = launcherMillis();

            if (!hal_touch_apply(t)) {
                return;
            }

        } else {

            touchPoint.pressed = false;
        }
    }
}
