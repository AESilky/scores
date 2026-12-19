/**
 * @brief Application Setup functionality.
 * @ingroup setup
 *
 * This provides application level setup via the remote control and/or switch banks and the
 * oled screen display.
 *
 * Copyright 2024 AESilky
 *
 * SPDX-License-Identifier: MIT
 */
#include "setup.h"

#include "app_t.h"
#include "board.h"
#include "config.h"
#include "debug_support.h"
#include "display/oled1106_spi/display_oled1106.h"
#include "rc.h"
#include "util.h"

#include <stdio.h>


static const char* _items[] = {
    "Line 1",
    "Line 2"
};

void _su_exit() {
}

void _su_show() {
    disp_clear(true);
    disp_string(0, 0, "    SETUP     ", true, true);
    for (int i = 0; i < ARRAY_ELEMENT_COUNT(_items); i++) {
        disp_string(i+1, 0, _items[i], false, true);
    }
}


void setup_app_rc_action(rc_action_data_t action, bool longpress) {
    // If the RC is collecting a value, then wait for the value...
    if (!rc_is_collecting_value() && !action.repeat) {
        rc_vcode_t code = action.code;
        switch (code) {
            case RC_CURSOR_UP:
                break;
            case RC_CURSOR_DOWN:
                break;
            case RC_CURSOR_LEFT:
                break;
            case RC_CURSOR_RIGHT:
                break;
            case RC_OK:
                break;
            case RC_EXIT:
                _su_exit();
                return;
            default:
                beep();
                break;
        }
    }
}

void setup_app_rc_entry(rc_value_entry_t entry) {
    // A number was entered, adjust the score based on the entry code (the ending button)
    rc_vcode_t code = entry.code;
    //int value = entry.value;
    //int divisor = entry.divisor;
    //float fv = value / divisor;
    switch (code) {
        case RC_EXIT:
            _su_exit();
            break;
        default:
            beep_long();
            break;
    }
    rc_value_collecting_reset();
}

void setup_app_switch_action(cursw_bank_t bank, cursw_id_t sw_id, bool pressed, bool long_press, bool repeat) {
    if (!pressed) {
        // We don't do anything with RELEASE
        return;
    }
    // Handle the switches for navigating the setup menu and making selections.

    // If this is a repeat long_press of SW_ENTER, exit Setup.
    if (sw_id == CURSW_ENTER && long_press && repeat) {
        _su_exit();
        return;
    }

    //
    switch (sw_id) {
        case CURSW_LEFT:
            break;
        case CURSW_HOME:
            break;
        case CURSW_RIGHT:
            break;
        case CURSW_ENTER:
            break;
        case CURSW_UP:
            break;
        case CURSW_DOWN:
            break;
        default:
            break;
    }
}

static void _app_pause(cmt_msg_t* msg) {
    debug_printf(2, "Setup - Pause\n");
}
static void _app_shutdown(cmt_msg_t* msg) {
    debug_printf(2, "Setup - Shutdown\n");
}
static void _app_start(cmt_msg_t* msg) {
    debug_printf(2, "Setup - Start\n");
    _su_show();
}
static app_definition_t _app_def = {
    APP_SETUP,
    NULL, // on_rc_action
    NULL, // on_rc_longpress
    NULL, // on_rc_value
    NULL, // on_sw_action
    NULL, // on_sw_longpress
    _app_pause,
    _app_shutdown,
    _app_start
};
app_definition_t* setup_app_get() {
    return &_app_def;
}

void setup_module_init(void) {
}
