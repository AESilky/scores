/**
 * @brief Application functionality.
 * @ingroup app
 *
 * Higher level application functions.
 *
 * Copyright 2023-26 AESilky
 *
 * SPDX-License-Identifier: MIT
 */

#include "app.h"
#include "appops.h"

#include "board.h"
#include "debug_support.h"
#include "util.h"

#ifdef SHELL_ENABLE
    #include "shell.h"
    #include "debugging/cmd/cmds.h"
    #include "picohlp/cmd/cmds.h"
    #include "rc/cmd/cmds.h"
#endif
#include "hwrt_t.h"
#include "msgpost.h"
#include "picoutil.h"
#include "cmt.h"
#include "dskops.h"

#include <locale.h>
#include <stdio.h>

// ############################################################################
// Constants Definitions
// ############################################################################
//


// ############################################################################
// Datatypes
// ############################################################################
//


// ############################################################################
// Function Declarations
// ############################################################################
//
static void _show_psa(proc_status_accum_t* psa, int corenum);

// Message handler functions...
static void _handle_housekeeping(cmt_msg_t* msg);
//


// ############################################################################
// Data
// ############################################################################
//
int ERRORNO;    // Primarily used by the Shell and Shell Commands. Globally available error number.

static app_definition_t* _app_current;  // The active application
static app_definition_t* _app_hold;     // Application interrupted by Setup

// ====================================================================
// Interrupt (irq) handler functions
// ====================================================================


// ############################################################################
// 'Run After' Methods
// ############################################################################
//

static void _display_proc_status(void* data) {
    // Output the current state
    if (debug_level()) {
        cmt_sm_counts_t smwc = scheduled_msgs_waiting();
        for (int i = 0; i < 2; i++) {
            proc_status_accum_t psa;
            cmt_proc_status_sec(&psa, i);
            // Display the proc status...
            _show_psa(&psa, i);
        }
        debug_printf(4, "Scheduled messages: %d\n", smwc.total);
    }
    // Do 'other' status
    // Output status every 16 seconds
    cmt_run_after_ms(Seconds_ms(16), _display_proc_status, NULL);
}


// ############################################################################
// Message Handlers
// ############################################################################
//
static void _handle_housekeeping(__unused cmt_msg_t* msg) {
}

#ifdef SHELL_ENABLE
// Handle `MSG1_TERM_CHAR_RCVD` Let the Shell know that there are characters ready.
static void _handle_term_char_rdy(__unused cmt_msg_t* msg) {
    shell_do_input_char_ready();
}
#endif


// ############################################################################
// Internal Functions
// ############################################################################
//
static void _show_psa(proc_status_accum_t* psa, int corenum) {
    long active = psa->t_active;
    float busy = (active < 1000000l ? (float)active / 10000.0f : 100.0f); // Divide by 10,000 rather than 1,000,000 for percent
    char* ts = "us";
    if (active >= 10000l) {
        active /= 1000; // Adjust to milliseconds
        ts = "ms";
    }
    int retrieved = psa->retrieved;
    int msg_id = psa->msg_longest;
    long msg_t = psa->t_msg_longest;
    int interrupt_status = psa->interrupt_status;
    debug_printf(4, "Core %d: Active:% 3.2f%% (%ld%s)\t Msgs:%d\t LongMsgID:%02X (%ldus)\t IntFlags:%08x\n",
        corenum, busy, active, ts, retrieved, msg_id, msg_t, interrupt_status);
}


// ############################################################################
// Public Functions
// ############################################################################
//
app_definition_t* app_current() {
    return _app_current;
}

void app_run_setup(cmt_msg_t* msg) {
    if (_app_current && _app_current->id != APP_SETUP) {
        cmt_msg_t msg_pause;
        msg_pause.data.bv = true;
        _app_current->pause(&msg_pause);
    }
    else {
        _app_hold = _app_current;
        _app_current = setup_app_get();
        if (_app_current) {
            _app_current->start(msg);
        }
    }
}

void app_set_current(app_definition_t* app) {
    if (_app_current && app != _app_current) {
        cmt_msg_t msg;
        cmt_exec1_init(&msg, _app_current->shutdown);
        post_core1(&msg);
    }
    _app_current = app;
    if (app) {
        cmt_msg_t msg;
        cmt_exec1_init(&msg, app->start);
        post_core1(&msg);
    }
}



// ############################################################################
// Initialization and Maintainence Functions
// ############################################################################
//
static void _modinit(void) {
    static bool _modinit_called = false;

    if (_modinit_called) {
        board_panic("!!! APP _module_init already called. !!!");
    }
    _modinit_called = true;

    setlocale(LC_NUMERIC, "en_US.UTF-8"); // Set the locale

    // Add our message handlers
    cmt_msg_hdlr_add(MSG_PERIODIC_RT, _handle_housekeeping);
#ifdef SHELL_ENABLE
    cmt_msg_hdlr_add(MSG1_TERM_CHAR_RCVD, _handle_term_char_rdy);
#endif
    // Initialize the App Modules
    appops_modinit();
}

void start_app(void) {
    // Initialize modules used by the APP
    _modinit();

    //
    // Output status every 7 seconds
    cmt_run_after_ms(7000, _display_proc_status, NULL);

    //
    appops_start();
    
    //
    // Done with Apps Startup - Let the Runtime know.
    cmt_msg_t msg;
    cmt_msg_init(&msg, MSG_APPS_STARTED);
    post_core0(&msg);

}
