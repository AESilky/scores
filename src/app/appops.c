/**
 * @brief Application Operations (user facing)
 * @file appops.h
 * @ingroup app
 *
 * Initializes application modules and dispatches UI inputs to the
 * active application.
 * 
 * Copyright 2025 AESilky
 * SPDX-License-Identifier: MIT License
 */
#include "appops.h"
#include "app_t.h"

#include "board.h"
#include "cmt.h"
#include "debug_support.h"

#include "curswitch.h"
#include "rc_t.h"
#include "setup.h"
#include "sk_app.h"

#ifdef SHELL_ENABLE
    #include "shell.h"
    #include "config/cmd/cmds.h"
    #include "debugging/cmd/cmds.h"
    #include "dskops/cmd/cmds.h"
    #include "picohlp/cmd/cmds.h"
    #include "rc/cmd/cmds.h"
#endif

// ====================================================================
// Data Section
// ====================================================================

static volatile bool _modinit_called;

static app_id_t _app_active;


// ====================================================================
// Declarations
// ====================================================================

void _app_done_setup(void);

// ====================================================================
// Interrupt (irq) handler functions
// ====================================================================

/**
 * @brief Handle character ready notification from the shell.
 * @ingroup dc_shell
 *
 * In a full SD-Multicore-CMT implementation, this would post a message that
 * a message handler would be registered for that would then call the shell
 * `shell_do_input_char_ready` to have the shell then pull the character and
 * process it (and any additional characters that are ready).
 *
 * The full implementation uses the message posting and handling because the
 * shell method that invokes this is part of an interrupt handler.
 *
 */
static void _do_on_char_rdy_irq() {
    // Post MSG1_TERM_CHAR_RCVD to have our app thread handle.
    cmt_msg_t msg;
    cmt_msg_init(&msg, MSG1_TERM_CHAR_RCVD);
    post_core1(&msg);
}



// ====================================================================
// Run-After/Delay/Sleep Methods
// ====================================================================

/**
 * @brief Called after delay after start up to clear off the welcome screen.
 *
 * After this, enable user input.
 *
 * @param data Nothing important
 */
static void _enable_ui(void* data) {
#ifdef SHELL_ENABLE
    // Initialize the shell
    shell_modinit("Scores", _do_on_char_rdy_irq);
    // Initialize modules that provide shell commands
    cfgcmd_modinit();
    dbcmd_modinit();
    diskcmd_modinit();
    picocmd_modinit();
    rccmd_modinit();
    // Start the shell
    shell_start();
#endif
}


// ====================================================================
// Message Handler Methods
// ====================================================================

/**
 * @brief Message handler for MSG_RC_ACTION
 * @ingroup ui
 *
 * The Remote Control processing determined that a key was pressed
 *
 * @param msg Contains a rc_action_data_t structure with information
 *              about the action.
 */
static void _handle_rc_action(cmt_msg_t* msg) {
    rc_action_data_t action = msg->data.rc_action;
    rc_vcode_t code = action.code;
    bool repeat = msg->data.rc_action.repeat;
    // Don't do anything if it is a repeat. We use the LONGPRESS message for that.
    if (!repeat) {
        info_printf(false, "Remote: %d\n", code);
        switch (_app_active) {
        case APP_SCORES:
            sk_app_rc_action(action, false);
            break;
        case APP_SETUP:
            setup_app_rc_action(action, false);
            break;
        case APP_NONE:
            // No application active. Nothing to do.
            break;
        }
    }
}

/**
 * @brief Message handler for MSG_RC_LONGPRESS
 * @ingroup ui
 *
 * A Remote Control button was long-pressed.
 *
 * @param msg Contains a rc_action_data_t structure with information
 *              about the action.
 */
static void _handle_rc_longpress(cmt_msg_t* msg) {
    rc_action_data_t action = msg->data.rc_action;
    rc_vcode_t code = action.code;
    bool repeat = msg->data.rc_action.repeat;
    const char* repeatstr = (repeat ? " repeat" : "");
    info_printf(false, "Remote: %d Long Press%s\n", code, repeatstr);
    switch (_app_active) {
    case APP_SCORES:
        // If this is a LONG-PRESS+REPEAT of the MENU button, enter the Setup App.
        if (repeat && code == RC_MENU) {
            if (setup_app_run(_app_done_setup)) {
                _app_active = APP_SETUP;
                return;
            }
        }
        sk_app_rc_action(action, true);
        break;
    case APP_SETUP:
        setup_app_rc_action(action, true);
        break;
    case APP_NONE:
        // No application active. Nothing to do.
        break;
    }
}

/**
 * @brief Message handler for MSG_RC_VALUE_ENTERED
 * @ingroup ui
 *
 * The Remote Control processing determined that a numeric was entered
 *
 * @param msg Contains a rc_entry_data_t structure with information
 *              about the action.
 */
static void _handle_rc_value_entered(cmt_msg_t* msg) {
    rc_vcode_t code = msg->data.rc_entry.code;
    int value = msg->data.rc_entry.value;
    int divisor = msg->data.rc_entry.divisor;
    info_printf(false, "Remote value entered: %d  Divisor: %d  Terminator: %d\n", value, divisor, code);
    switch (_app_active) {
    case APP_SCORES:
        sk_app_rc_entry(msg->data.rc_entry);
        break;
    case APP_SETUP:
        setup_app_rc_entry(msg->data.rc_entry);
        break;
    case APP_NONE:
        // No application active. Nothing to do.
        break;
    }
}

/**
 * @brief Message handler for MSG_SW_ACTION
 * @ingroup ui
 *
 * The Cursor Switch processing determined that a switch was pushed
 * or released.
 *
 * @param msg Contains a cursw_action_data_t structure with information
 *              about the action.
 */
static void _handle_switch_action(cmt_msg_t* msg) {
    cursw_bank_t bank = msg->data.cursw_action.bank;
    cursw_id_t sw_id = msg->data.cursw_action.id;
    bool pressed = msg->data.cursw_action.pressed;
    char* state;
    const char* swname = curswitch_shortname_for_swid(sw_id);
    state = (pressed ? "Pressed" : "Released");
    info_printf(false, "Bank%d %s %s\n", bank, swname, state);
    switch (_app_active) {
    case APP_SCORES:
        sk_app_switch_action(bank, sw_id, pressed, false, false);
        break;
    case APP_SETUP:
        setup_app_switch_action(bank, sw_id, pressed, false, false);
        break;
    case APP_NONE:
        // No application active. Nothing to do.
        break;
    }
}

/**
 * @brief Message handler for MSG_SWITCH_LONGPRESS
 * @ingroup ui
 *
 * A Cursor Switch was long-pressed.
 *
 * @param msg Contains a cursw_action_data_t structure with information
 *              about the action.
 */
static void _handle_switch_longpress(cmt_msg_t* msg) {
    cursw_bank_t bank = msg->data.cursw_action.bank;
    cursw_id_t sw_id = msg->data.cursw_action.id;
    bool repeat = msg->data.cursw_action.repeat;
    const char* swname = curswitch_shortname_for_swid(sw_id);
    const char* repeatstr = (repeat ? " repeat" : "");
    debug_printf("Bank%d %s Long Press%s\n", bank, swname, repeatstr);
    switch (_app_active) {
    case APP_SCORES:
        sk_app_switch_action(bank, sw_id, true, true, repeat);
        break;
    case APP_SETUP:
        setup_app_switch_action(bank, sw_id, true, true, repeat);
        break;
    case APP_NONE:
        // No application active. Nothing to do.
        break;
    }
}


// ====================================================================
// Internal Methods
// ====================================================================


/**
 * @brief Callback for the Setup app when done.
 * @ingroup ui
 */
void _app_done_setup(void) {
    _app_active = APP_SCORES;
    sk_app_refresh();
}



// ====================================================================
// Public Methods
// ====================================================================


// ====================================================================
// Initialization Methods
// ====================================================================

void appops_start() {
    //
    // Clear the display and enable user input after 0.8 seconds.
    cmt_run_after_ms(800, _enable_ui, NULL);
}


void appops_modinit() {
    if (_modinit_called) {
        board_panic("!!! appops_modinit: Called more than once !!!");
    }
    _modinit_called = true;

    cmt_msg_hdlr_add(MSG_RC_ACTION, _handle_rc_action);

    // Initialize other Application Operation modules.
    _app_active = APP_NONE;
    // Initialize the Setup functionality
    setup_module_init();
    // Initialize the Score Keeper app
    sk_app_module_init();
    // Start out in the Scorekeeper functionality (switches to Setup at times)
    _app_active = APP_SCORES;
}

