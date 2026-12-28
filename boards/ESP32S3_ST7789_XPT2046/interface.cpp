
/*
 * ============================================================
 * ESP32-S3 N16R8
 * ST7789 2.8" 240x320 TFT
 * XPT2046 Resistive Touch
 * Launcher Board Interface
 * ============================================================
 *
 * HARDWARE PIN CONFIGURATION
 *
 * Shared SPI:
 *   SCK  = GPIO12
 *   MOSI = GPIO11
 *   MISO = GPIO13
 *
 * ST7789 TFT:
 *   CS   = GPIO14
 *   DC   = GPIO8
 *   RST  = GPIO6
 *   BL   = GPIO15
 *
 * XPT2046 Touch:
 *   CS   = GPIO10
 *   IRQ  = GPIO5
 *
 * SD Card:
 *   CS   = GPIO9
 *
 * ============================================================
 */

#include <Arduino.h>
#include <interface.h>

#include "idf/launcher_platform.h"

#include "hal/device.h"
#include "hal/bright/bright.h"
#include "hal/inputs/touch.h"


// ============================================================
// TOUCH CONFIGURATION
// ============================================================

/*
 * Touch transformation for display rotation 0, 1, 2, 3.
 *
 * These values are based on the existing Launcher
 * phantom board implementation.
 *
 * Physical calibration may still be required.
 */

static DeviceTouch touchCfg() {

    DeviceTouch cfg;

    const bool swapXY[4] = {
        true, false, true, false
    };

    const bool mirrorX[4] = {
        true, false, false, true
    };

    const bool mirrorY[4] = {
        false, false, true, true
    };

    for (uint8_t i = 0; i < 4; i++) {

        cfg.SwapXY[i] = swapXY[i];
        cfg.MirrorX[i] = mirrorX[i];
        cfg.MirrorY[i] = mirrorY[i];

    }

    // XPT2046 interrupt pin
    cfg.pin_irq = CYD28_TouchR_IRQ;

    return cfg;
}


// ============================================================
// INITIAL GPIO SETUP
// ============================================================

void _setup_gpio() {

    /*
     * Keep all SPI devices deselected
     * before initializing their drivers.
     */

    // Touch CS
    pinMode(CYD28_TouchR_CS, OUTPUT);
    digitalWrite(CYD28_TouchR_CS, HIGH);

    // TFT CS
    pinMode(TFT_CS, OUTPUT);
    digitalWrite(TFT_CS, HIGH);

    // SD Card CS
    pinMode(SDCARD_CS, OUTPUT);
    digitalWrite(SDCARD_CS, HIGH);

}


// ============================================================
// POST DISPLAY GPIO SETUP
// ============================================================

void _post_setup_gpio() {

    /*
     * Called after TFT initialization
     * and before SD Card initialization.
     *
     * Initialize XPT2046 using the shared SPI bus.
     */

    if (hal_touch_init(touchCfg())) {

        launcherConsolePrintf(
            "XPT2046 Touch initialized successfully\n"
        );

    } else {

        launcherConsolePrintf(
            "ERROR: XPT2046 Touch initialization failed\n"
        );

    }


    // Initialize TFT backlight PWM
    hal_bright_attach(TFT_BL);

    // Apply saved Launcher brightness
    hal_bright_set(TFT_BL, bright);

}


// ============================================================
// BRIGHTNESS CONTROL
// ============================================================

void _setBrightness(uint8_t brightval) {

    /*
     * 0   = Minimum / OFF
     * 100 = Maximum Launcher brightness
     *
     * hal_bright_set() accepts percentage values.
     */

    hal_bright_set(TFT_BL, brightval);

}


// ============================================================
// TOUCH INPUT HANDLER
// ============================================================

void InputHandler(void) {

    /*
     * Launcher calls this function from its
     * dedicated input task approximately every 10ms.
     *
     * Do not:
     * - Add delay()
     * - Call checkPowerSaveTime()
     * - Reset global input flags
     * - Create another input task
     *
     * The main Launcher input task already handles these.
     */

    static unsigned long lastTouchRead = 0;

    const unsigned long now = launcherMillis();


    /*
     * Normal touch polling: every 20ms.
     *
     * During LongPress, poll on every input-task cycle
     * to detect touch release correctly.
     */

    if ((now - lastTouchRead >= 20) || LongPress) {

        lastTouchRead = now;

        LTouchPoint t;


        // Read XPT2046 touchscreen
        if (hal_touch_read(touchCfg(), t)) {

            /*
             * Apply coordinates and publish touch event.
             *
             * This also handles screen wake-up.
             *
             * If false is returned, immediately exit
             * InputHandler as required by the HAL.
             */

            if (!hal_touch_apply(t)) {
                return;
            }

        } else {

            /*
             * No touch detected.
             * Clear the previous pressed state.
             */

            touchPoint.pressed = false;

        }

    }

}


// ============================================================
// END OF BOARD INTERFACE
// ============================================================
