
/*
 * ============================================================
 * ESP32-S3 N16R8
 * ST7789 2.8" 240x320 Display
 * XPT2046 Resistive Touch
 *
 * Launcher Custom Board Interface
 * ============================================================
 *
 * Hardware pin mapping:
 *
 * TFT:
 *   SCK  = GPIO12
 *   MOSI = GPIO11
 *   MISO = GPIO13
 *   CS   = GPIO14
 *   DC   = GPIO8
 *   RST  = GPIO6
 *   BL   = GPIO15
 *
 * Touch:
 *   CS   = GPIO10
 *   IRQ  = GPIO5
 *
 * SD Card:
 *   CS   = GPIO9
 *
 * Shared SPI:
 *   SCK  = GPIO12
 *   MOSI = GPIO11
 *   MISO = GPIO13
 *
 * ============================================================
 */

// ============================================================
// INCLUDES
// ============================================================

#include <Arduino.h>
#include <interface.h>

#include "idf/launcher_platform.h"

#include "hal/bright/bright.h"
#include "hal/device.h"
#include "hal/inputs/touch.h"


// ============================================================
// TOUCH CONFIGURATION
// ============================================================

/*
 * Touch coordinate transformation.
 *
 * Arrays are indexed by display rotation:
 * 0, 1, 2, 3
 *
 * These values preserve the mapping from your previous
 * configuration and the Launcher phantom implementation.
 *
 * Final calibration must be checked on the physical display.
 */

static DeviceTouch touchCfg() {

    DeviceTouch cfg;

    const bool swapXY[4] = {
        true,
        false,
        true,
        false
    };

    const bool mirrorX[4] = {
        true,
        false,
        false,
        true
    };

    const bool mirrorY[4] = {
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
// GPIO SETUP
// ============================================================

void _setup_gpio() {

    /*
     * Initialize shared SPI device chip-select pins.
     *
     * Keep all devices deselected before their drivers
     * initialize the shared SPI bus.
     */

    // XPT2046 Touch CS
    pinMode(CYD28_TouchR_CS, OUTPUT);
    digitalWrite(CYD28_TouchR_CS, HIGH);


    // ST7789 TFT CS
    pinMode(TFT_CS, OUTPUT);
    digitalWrite(TFT_CS, HIGH);


    // SD Card CS
    pinMode(SDCARD_CS, OUTPUT);
    digitalWrite(SDCARD_CS, HIGH);

}


// ============================================================
// POST GPIO SETUP
// ============================================================

void _post_setup_gpio() {

    /*
     * This function runs after display initialization
     * and before SD card initialization.
     *
     * Therefore, initialize the touch controller here.
     *
     * XPT2046 uses the shared SPI bus.
     */

    const bool touchStarted =
        hal_touch_init(touchCfg(), 0, true);


    if (touchStarted) {

        launcherConsolePrintf(
            "XPT2046 Touch IC started successfully\n"
        );

    } else {

        launcherConsolePrintf(
            "ERROR: XPT2046 Touch IC initialization failed\n"
        );

    }


    // --------------------------------------------------------
    // TFT BACKLIGHT INITIALIZATION
    // --------------------------------------------------------

    /*
     * Attach PWM brightness control to GPIO15.
     */

    hal_bright_attach(TFT_BL);


    // Apply Launcher brightness setting.
    hal_bright_set(TFT_BL, bright);

}


// ============================================================
// BRIGHTNESS CONTROL
// ============================================================

void _setBrightness(uint8_t brightval) {

    /*
     * Update TFT backlight brightness.
     *
     * 0   = OFF
     * 255 = Maximum brightness
     */

    hal_bright_set(TFT_BL, brightval);

}


// ============================================================
// TOUCH INPUT HANDLER
// ============================================================

void InputHandler(void) {

    /*
     * Launcher calls this function repeatedly.
     *
     * Do not block or delay here.
     * Do not clear global key flags here.
     * Do not call checkPowerSaveTime() here.
     *
     * Touch events are published through hal_touch_apply().
     */

    static unsigned long lastTouchRead = 0;


    const unsigned long now = launcherMillis();


    /*
     * Poll touchscreen approximately every 20 milliseconds.
     *
     * LongPress allows more frequent polling when required.
     */

    if ((now - lastTouchRead >= 20) || LongPress) {

        // Update polling timestamp on every poll.
        lastTouchRead = now;


        // Current Launcher HAL touch point structure.
        LTouchPoint t;


        /*
         * Read XPT2046 touch controller.
         */

        if (hal_touch_read(touchCfg(), t)) {

            /*
             * Publish touch coordinates to Launcher.
             *
             * This also handles display wake-up.
             *
             * If false is returned, immediately leave
             * InputHandler as required by the HAL.
             */

            if (!hal_touch_apply(t)) {

                return;

            }

        } else {

            /*
             * Finger released.
             *
             * Clear the previous pressed state so that
             * stale touch events are not retained.
             */

            touchPoint.pressed = false;

        }

    }

}


// ============================================================
// END OF INTERFACE
// ============================================================
