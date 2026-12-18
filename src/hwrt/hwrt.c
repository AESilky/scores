/**
 * Scores Hardware Runtime - Base.
 *
 * Setup for the message loop and idle processing.
 *
 * Copyright 2023-26 AESilky
 * SPDX-License-Identifier: MIT License
 *
*/
#include "hwrt.h"

#include "board.h"
#include "debug_support.h"

#include "app.h"
#include "cmt.h"
#include "config.h"
#include "curswitch.h"
#include "net.h"
#include "panel.h"
#include "picoutil.h"
#include "rc.h"
#include "term.h"
#include "util.h"

#include "hardware/rtc.h"

#include <stdlib.h>

const config_sys_t* system_cfg;

static volatile bool _apps_started;
static cursw_id_t _bank1_sw_pressed = CURSW_NONE;
static cursw_id_t _bank2_sw_pressed = CURSW_NONE;
static bool _input_sw_pressed;
static config_t* _last_cfg;
static bool _ui_initialized = false;
static uint32_t _last_rtc_update_ts; // ms timestamp of the last time we updated the RTC

// Message handler functions...
static void _handle_apps_started(cmt_msg_t* msg);
static void _handle_config_changed(cmt_msg_t* msg);
static void _handle_housekeeping(cmt_msg_t* msg);
static void _handle_hwrt_test(cmt_msg_t* msg);
static void _handle_input_sw_debounce(cmt_msg_t* msg);
static void _handle_panel_repeat_21ms(cmt_msg_t* msg);
static void _handle_switch_action(cmt_msg_t* msg);
static void _handle_switch_longpress_delay(cmt_msg_t* msg);
static void _handle_ui_initialized(cmt_msg_t* msg);

// Hardware functions...
static void _input_sw_irq_handler(uint32_t events);


// ====================================================================
// Message handler functions
// ====================================================================

static void _handle_apps_started(cmt_msg_t* msg) {
    // The Apps (on core1) has reported that it is initialized.
    // Since we are responding to a message, it means we
    // are also initialized, so -
    //
    // Start things running.
    _apps_started = true;

    // Initialize other modules that the RT oversees.
    //
    // Switch debug to the USB
    debug_init(DIM_STDIO_TO_USB);
}

/**
 * @brief Handle HW Runtime Housekeeping tasks. This is triggered every ~16ms.
 *
 * For reference, 625 times is 10 seconds.
 *
 * @param msg Nothing important in the message.
 */
static void _handle_housekeeping(cmt_msg_t* msg) {
    static uint cnt = 0;

    cnt++;
}

static void _handle_hwrt_test(cmt_msg_t* msg) {
    // Test `scheduled_msg_ms` error
    static int times = 1;
    static cmt_msg_t msg_time = { MSG0_TEST };

    uint64_t period = 60;

    if (debug_mode_enabled()) {
        uint64_t now = now_us();

        uint64_t last_time = msg->data.ts_us;
        int64_t error = ((now - last_time) - (period * 1000 * 1000));
        float error_per_ms = ((error * 1.0) / (period * 1000.0));
        info_printf(true, "\n%5.5d - Scheduled msg delay error us/ms:%5.2f\n", times, error_per_ms);
    }
    msg_time.data.ts_us = now_us(); // Get the 'next' -> 'last_time' fresh
    schedule_msg_in_ms((period * 1000), &msg_time);
    times++;
}

static void _handle_config_changed(cmt_msg_t* msg) {
    // Update things that depend on the current configuration.
    const config_t* cfg = config_current();
    // See if things we care about have changed...

    // Hold on to the new config
    _last_cfg = config_copy(_last_cfg, cfg);
}

static void _handle_input_sw_debounce(cmt_msg_t* msg) {
    _input_sw_pressed = user_switch_pressed(); // See if it's still pressed
    if (_input_sw_pressed) {
        cmt_msg_t msg = { MSG1_INPUT_SW_PRESS };
        post_core1(&msg);
    }
}

static void _handle_panel_repeat_21ms(cmt_msg_t* msg) {
    // The panel repeat-21ms is a repetitive message that occurs every 21ms.
    // We use it to poll the switch banks if they are enabled.
    if (_ui_initialized) {
        curswitch_trigger_read();
    }
}

static void _handle_switch_action(cmt_msg_t* msg) {
    // Handle switch actions so we can detect a long press
    // and post a message for it.
    //
    // We keep track of one switch in each bank. We assume
    // that only one switch (per bank) can be pressed at
    // a time, so we only keep track of the last one pressed.
    //
    cursw_bank_t bank = msg->data.cursw_action.bank;
    cursw_id_t sw_id = msg->data.cursw_action.id;
    bool pressed = msg->data.cursw_action.pressed;
    switch (bank) {
        case CURSW_BANK1:
            if (!pressed) {
                // Clear any long press in progress
                scheduled_msg_cancel(MSG0_B1SW_LONGPRESS_DELAY);
                _bank1_sw_pressed = CURSW_NONE;
            }
            else {
                // Start a delay timer
                cmt_msg_t dmsg;
                cursw_action_data_t *sad = &dmsg.data.cursw_action;
                _bank1_sw_pressed = sw_id;
                sad->bank = bank;
                sad->id = sw_id;
                sad->pressed = true;
                sad->repeat = false;
                cmt_msg_init(&dmsg, MSG0_B1SW_LONGPRESS_DELAY);
                schedule_msg_in_ms(config_current()->long_press, &dmsg);
            }
            break;
        case CURSW_BANK2:
            if (!pressed) {
                // Clear any long press in progress
                scheduled_msg_cancel(MSG0_B2SW_LONGPRESS_DELAY);
                _bank2_sw_pressed = CURSW_NONE;
            }
            else {
                // Start a delay timer
                cmt_msg_t dmsg;
                cursw_action_data_t *sad = &dmsg.data.cursw_action;
                _bank2_sw_pressed = sw_id;
                sad->bank = bank;
                sad->id = sw_id;
                sad->pressed = true;
                sad->repeat = false;
                cmt_msg_init(&dmsg, MSG0_B2SW_LONGPRESS_DELAY);
                schedule_msg_in_ms(config_current()->long_press, &dmsg);
            }
            break;
    }
}

static void _handle_switch_longpress_delay(cmt_msg_t* msg) {
    // Handle the long press delay message to see if the switch is still pressed.
    cursw_bank_t bank = msg->data.cursw_action.bank;
    cursw_id_t sw_id = msg->data.cursw_action.id;
    bool repeat = msg->data.cursw_action.repeat;
    cmt_msg_t slpmsg;
    switch (bank) {
        case CURSW_BANK1:
            if (sw_id == _bank1_sw_pressed) {
                // Prepare to post another delay msg.
                cmt_msg_init(&slpmsg, MSG0_B1SW_LONGPRESS_DELAY);
            }
            else {
                sw_id = CURSW_NONE;
            }
            break;
        case CURSW_BANK2:
            if (sw_id == _bank2_sw_pressed) {
                // Prepare to post another delay msg.
                cmt_msg_init(&slpmsg, MSG0_B2SW_LONGPRESS_DELAY);
            }
            else {
                sw_id = CURSW_NONE;
            }
            break;
        default:
            sw_id = CURSW_NONE;
            break;
    }
    if (sw_id != CURSW_NONE) {
        // Yes, the same switch is still pressed
        cmt_msg_t msg = { MSG_SWITCH_LONGPRESS };
        msg.data.cursw_action.bank = bank;
        msg.data.cursw_action.id = sw_id;
        msg.data.cursw_action.pressed = true;
        msg.data.cursw_action.repeat = repeat;
        post_core0(&msg);
        post_core1(&msg);
        // Schedule another delay
        cursw_action_data_t* sad = &slpmsg.data.cursw_action;
        sad->bank = bank;
        sad->id = sw_id;
        sad->pressed = true;
        sad->repeat = true;
        uint16_t delay = (repeat ? SWITCH_REPEAT_MS : config_current()->long_press);
        schedule_msg_in_ms(delay, &slpmsg);
    }
}

static void _handle_ui_initialized(cmt_msg_t* msg) {
    // The UI has reported that it is initialized.
    // Since we are responding to a message, it means we
    // are also initialized, so -
    //
    // Start things running.
    _ui_initialized = true;
}


// ====================================================================
// Hardware operational functions
// ====================================================================


void _gpio_irq_handler(uint gpio, uint32_t events) {
    switch (gpio) {
    case USER_INPUT_SW:
        _input_sw_irq_handler(events);
        break;
    }
}

static void _input_sw_irq_handler(uint32_t events) {
    // The user input switch and the infrared receiver B share the same GPIO.
    // The GPIO needs to be low for at least 80ms to be considered a button press.
    // Anything shorter is probably the IR, which is handled by PIO.
    if (events & GPIO_IRQ_EDGE_FALL) {
        // Delay to see if it is user input or an IR received.
        // Check to see if we have already scheduled a debounce message.
        if (!scheduled_msg_exists(MSG0_INPUT_SW_DEBOUNCE)) {
            cmt_msg_t msg;
            cmt_msg_init(&msg, MSG0_INPUT_SW_DEBOUNCE);
            schedule_msg_in_ms(80, &msg);
        }
    }
    if (events & GPIO_IRQ_EDGE_RISE) {
        // If we haven't recorded the input switch as pressed, this is probably the IR-B
        if (scheduled_msg_exists(MSG0_INPUT_SW_DEBOUNCE)) {
            scheduled_msg_cancel(MSG0_INPUT_SW_DEBOUNCE);
        }
        if (_input_sw_pressed) {
            _input_sw_pressed = false;
            cmt_msg_t msg;
            cmt_msg_init(&msg, MSG1_INPUT_SW_RELEASE);
            post_core1(&msg);
        }
    }
}




// ====================================================================
// CORE-1 root methods
// ====================================================================

/**
 * @brief Will be called by the CMT from the Core-1 message loop processor
 * when the message loop is running.
 *
 * @param msg Nothing important in the message
 */
static void _core1_started(cmt_msg_t* msg) {
    static bool _core1_started = false;
    // Make sure we aren't already started and that we are being called from core-1.
    if (_core1_started || 1 != get_core_num()) {
        board_panic("!!! `_core1_started` called more than once or on the wrong core. Core s/b 1 is: %d !!!", get_core_num());
    }
    _core1_started = true;
    debug_tprintf("\nCORE-%d - *** Started ***\n", get_core_num());

    // Launch the Application functionality
    //  The APP starts other 'core-1' functionality.
    start_app();
}

/**
 * @brief The `core1_main` kicks off the CORE-1 message loop. When it is started, `_core1_started` is called.
 *
 */
void core1_main() {
    static bool _core1_main_called;
    // Make sure we aren't already called and that we are being called from core-1.
    if (_core1_main_called || 1 != get_core_num()) {
        board_panic("!!! `core1_main` called more than once or on the wrong core. Core s/b 1 is: %d !!!", get_core_num());
    }
    _core1_main_called = true;
    debug_tprintf("\nCORE-%d - *** Starting ***\n", get_core_num());
    multicore_fifo_drain();
    // Enter into the (endless) Message Dispatching Loop
    message_loop(_core1_started);
}




// ====================================================================
// Initialization functions
// ====================================================================

/**
 * @brief Will be called by the CMT from the Core-0 message loop processor
 * when the message loop is running.
 *
 * @param msg Nothing important in the message
 */
static void _hwrt_started(cmt_msg_t* msg) {
    cmt_msg_hdlr_add(MSG_APPS_STARTED, _handle_apps_started);
    cmt_msg_hdlr_add(MSG_PERIODIC_RT, _handle_housekeeping);
    cmt_msg_hdlr_add(MSG0_TEST, _handle_hwrt_test);
    cmt_msg_hdlr_add(MSG_CONFIG_CHANGED, _handle_config_changed);
    cmt_msg_hdlr_add(MSG0_INPUT_SW_DEBOUNCE, _handle_input_sw_debounce);
    cmt_msg_hdlr_add(MSG0_PANEL_REPEAT_21MS, _handle_panel_repeat_21ms);
    cmt_msg_hdlr_add(MSG0_SWITCH_ACTION, _handle_switch_action);
    cmt_msg_hdlr_add(MSG0_B1SW_LONGPRESS_DELAY, _handle_switch_longpress_delay);
    cmt_msg_hdlr_add(MSG0_B2SW_LONGPRESS_DELAY, _handle_switch_longpress_delay);
    cmt_msg_hdlr_add(MSG0_UI_INITIALIZED, _handle_ui_initialized);

    // Initialize the Cursor Switches module based on the system config.
    curswitch_module_init(!system_cfg->ir1_is_rc, !system_cfg->ir2_is_rc);
    // Initialize the Remote Control (IR) module based on the system config.
    rc_module_init(system_cfg->ir1_is_rc, system_cfg->ir2_is_rc);
    // Enable the IR receivers
    rc_enable_ir(system_cfg->ir1_is_rc, system_cfg->ir2_is_rc);
    // Enable the LED Panel (the large LEDs, not the small display)
    panel_type_t panel_type = config_sys()->panel_type;
    panel_module_init(panel_type);

    // Starting Core-1 will run the `core1_main`.
    start_core1();

    //
    // Done with the Hardware Runtime Startup - Let the APPs know.
    cmt_msg_t msg2;
    cmt_msg_init(&msg2, MSG_HWRT_STARTED);
    post_core1(&msg2);

    // Post a TEST to ourself in case we have any tests set up.
    cmt_msg_t msg3;
    cmt_msg_init(&msg3, MSG0_TEST);
    post_core0_nowait(&msg3);
}

void start_hwrt() {
    static bool _started = false;
    // Make sure we aren't already started and that we are being called from core-0.
    if (_started || 0 != get_core_num()) {
        board_panic("!!! `start_hwrt` called more than once or on the wrong core. Core is: %hhd !!!", get_core_num());
    }
    _started = true;

    // Enter into the message loop.
    message_loop(_hwrt_started);
}

void hwrt_module_init() {
    system_cfg = config_sys();

    _input_sw_pressed = false;
    gpio_set_irq_enabled_with_callback(IRQ_INPUT_SW, GPIO_IRQ_EDGE_RISE | GPIO_IRQ_EDGE_FALL, true, &_gpio_irq_handler);
    _last_rtc_update_ts = 0;
    const config_t* cfg = config_current();
    _last_cfg = config_new(cfg);
}
