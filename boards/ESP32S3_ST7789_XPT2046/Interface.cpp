
/*
 * ============================================================
 * ESP32-S3 N16R8
 * ST7789 2.8" TFT + XPT2046 Resistive Touch
 * BMorcelli Launcher - Custom Board Interface
 * ============================================================
 *
 * MCU:
 *   ESP32-S3
 *   16MB Flash
 *   8MB PSRAM
 *
 * DISPLAY:
 *   Controller : ST7789
 *   Resolution : 240 x 320
 *   SPI        : Shared SPI
 *
 * TOUCH:
 *   Controller : XPT2046
 *   Interface  : SPI
 *
 * SPI BUS:
 *   SCK  = GPIO12
 *   MOSI = GPIO11
 *   MISO = GPIO13
 *
 * TFT:
 *   CS   = GPIO14
 *   DC   = GPIO8
 *   RST  = GPIO6
 *   BL   = GPIO15
 *
 * TOUCH:
 *   CS   = GPIO10
 *   IRQ  = GPIO5
 *
 * SD CARD:
 *   CS   = GPIO9
 *
 * ============================================================
 */

#include <Arduino.h>
#include <SPI.h>

#include "hal/bright/bright.h"
#include "hal/device.h"
#include "hal/inputs/touch.h"

#include "idf/launcher_platform.h"
#include "powerSave.h"

#include <interface.h>


// ============================================================
// HARDWARE PIN DEFINITIONS
// ============================================================

#ifndef TFT_BL
#define TFT_BL 15
#endif

#ifndef CYD28_TouchR_CS
#define CYD28_TouchR_CS 10
#endif

#ifndef CYD28_TouchR_IRQ
#define CYD28_TouchR_IRQ 5
#endif

#ifndef TFT_SCLK
#define TFT_SCLK 12
#endif

#ifndef TFT_MOSI
#define TFT_MOSI 11
#endif

#ifndef TFT_MISO
#define TFT_MISO 13
#endif

#ifndef SDCARD_CS
#define SDCARD_CS 9
#endif


// ============================================================
// DISPLAY CONFIGURATION
// ============================================================

#define DISPLAY_WIDTH  240
#define DISPLAY_HEIGHT 320

#define BACKLIGHT_PIN TFT_BL


// ============================================================
// TOUCH CONFIGURATION
// ============================================================

static DeviceTouch touchCfg() {

    DeviceTouch cfg;

    /*
     * Rotation mapping:
     *
     *             0     1     2     3
     *
     * SwapXY:    true  false true  false
     * MirrorX:   true  false false true
     * MirrorY:   false false true  true
     *
     * These are initial orientation values.
     * Touch calibration may be needed.
     */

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
// GPIO SETUP
// ============================================================

void _setup_gpio() {

    // Touch CS: inactive HIGH

    launcherGpioOutput(CYD28_TouchR_CS);

    launcherGpioWrite(
        CYD28_TouchR_CS,
        HIGH
    );

    // SD CS: inactive HIGH

    launcherGpioOutput(SDCARD_CS);

    launcherGpioWrite(
        SDCARD_CS,
        HIGH
    );

    // Display backlight

    launcherGpioOutput(BACKLIGHT_PIN);

    // Display backlight initially ON

    launcherGpioWrite(
        BACKLIGHT_PIN,
        HIGH
    );

    // Default display rotation

    rotation = 1;

}


// ============================================================
// POST SETUP GPIO
// ============================================================

void _post_setup_gpio() {

    /*
     * Initialize shared SPI bus.
     *
     * SPI.begin(SCK, MISO, MOSI)
     *
     * TFT and XPT2046 share:
     *   SCK  = 12
     *   MISO = 13
     *   MOSI = 11
     *
     * Separate CS pins are used.
     */

    SPI.begin(
        TFT_SCLK,
        TFT_MISO,
        TFT_MOSI
    );


    // Initialize XPT2046 Touch

    if (!hal_touch_init(touchCfg())) {

        launcherConsolePrintf(
            "%s\n",
            String("XPT2046 Touch initialization failed!").c_str()
        );

        log_i("XPT2046 Touch initialization failed!");

    } else {

        launcherConsolePrintf(
            "%s\n",
            String("XPT2046 Touch initialized successfully!").c_str()
        );

        log_i("XPT2046 Touch initialized successfully!");

    }


    // Initialize TFT Backlight PWM

    hal_bright_attach(BACKLIGHT_PIN);

    hal_bright_set(
        BACKLIGHT_PIN,
        bright
    );

}


// ============================================================
// BRIGHTNESS CONTROL
// ============================================================

void _setBrightness(uint8_t brightval) {

    hal_bright_set(
        BACKLIGHT_PIN,
        brightval
    );

}


// ============================================================
// INPUT HANDLER
// ============================================================

void InputHandler(void) {

    static unsigned long lastTouchRead = 0;

    unsigned long currentTime = launcherMillis();

    /*
     * Read touch every 200 milliseconds.
     * LongPress allows an additional read.
     */

    if (
        currentTime - lastTouchRead > 200 ||
        LongPress
    ) {

        LTouchPoint t;

        if (hal_touch_read(touchCfg(), t)) {

            lastTouchRead = currentTime;

            /*
             * Apply touch position and update
             * Launcher input state.
             */

            if (!hal_touch_apply(t)) {

                return;

            }

        } else {

            touchPoint.pressed = false;

        }

    }

}


// ============================================================
// REBOOT HANDLER
// ============================================================

void checkReboot() {

    // No dedicated reboot button configured.

}


// ============================================================
// POWER OFF
// ============================================================

// No dedicated power management IC.
// Keep this function controlled by the
// Launcher power management implementation.



