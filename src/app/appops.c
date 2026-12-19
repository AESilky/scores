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
#include "app.h"

#include "board.h"
#include "cmt.h"
#include "debug_support.h"

#include "curswitch.h"
#include "rc_t.h"

#include "darts_inf.h"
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


// ====================================================================
// Declarations
// ====================================================================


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
        debug_printf(1, "Remote: %d\n", code);
        app_definition_t* app = app_current();
        if(app && app->on_rc_action) {
            // we are already handling this in a message handler context,
            // so just call into the app handler
            app->on_rc_action(msg);
        }
        else {
            debug_printf(3, "No application to handle `rc_action`\n");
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
    debug_printf(1, "Remote: %d Long Press%s\n", code, repeatstr);
    app_definition_t* app = app_current();
    if (code == RC_MENU) {
        // If this is a LONG-PRESS of MENU run SETUP
        if (!(app && app->id == APP_SETUP)) {
            app_run_setup(msg);
        }
    }
    else if (app && app->on_rc_longpress) {
        app->on_rc_longpress(msg);
    }
    else {
        debug_printf(3, "No application function to handle `rc_longpress`\n");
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
    debug_printf(2, "Remote value entered: %d  Divisor: %d  Terminator: %d\n", value, divisor, code);
    app_definition_t* app = app_current();
    if (app && app->on_rc_value) {
        app->on_rc_value(msg);
    }
    else {
        debug_printf(3, "No application function to handle `rc_value`\n");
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
    debug_printf(1, "Bank%d %s %s\n", bank, swname, state);
    app_definition_t* app = app_current();
    if (app && app->on_sw_action) {
        app->on_sw_action(msg);
    }
    else {
        debug_printf(3, "No application function to handle `sw_action`\n");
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
    debug_printf(1, "Bank%d %s Long Press%s\n", bank, swname, repeatstr);
    app_definition_t* app = app_current();
    if (app && app->on_sw_longpress) {
        app->on_sw_longpress(msg);
    }
    else {
        debug_printf(3, "No application function to handle `sw_longpress`\n");
    }
}


// ====================================================================
// Internal Methods
// ====================================================================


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
    app_set_current(darts_app_get());
}


void appops_modinit() {
    if (_modinit_called) {
        board_panic("!!! appops_modinit: Called more than once !!!");
    }
    _modinit_called = true;

    cmt_msg_hdlr_add(MSG_RC_ACTION, _handle_rc_action);

    // Initialize the Setup functionality
    setup_module_init();
    // Initialize the Darts app
    darts_modinit();
    // Initialize the Score Keeper app
    sk_app_module_init();
}

