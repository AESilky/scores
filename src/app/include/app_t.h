/**
 * @brief Application data and structures.
 * @ingroup app
 *
 * Copyright 2023-26 AESilky
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef APP_T_H_
#define APP_T_H_
#ifdef __cplusplus
extern "C" {
#endif

#include "cmt_t.h"

#include <stdbool.h>
#include <stdint.h>

typedef enum App_ID_E_ {
    APP_NONE = 0,
    APP_SETUP = 1,
    APP_DARTS,
    APP_END,
} app_id_t;

/**
 * @brief Structure containing the handlers for user device entry
 * @ingroup app
 * 
 * An application supplies this structure for operating.
 * The `on_` entries may be NULL.
 * @param pause Must be implemented. Called when the app is being paused (usually for Setup to run)
 * @param shutdown Must be implemented. Called when the app is being stopped
 * @param start Must be implemented. Called when the app is started
 */
typedef struct App_Definition_S_ {
    app_id_t id;
    msg_handler_fn on_rc_action;
    msg_handler_fn on_rc_longpress;
    msg_handler_fn on_rc_value;
    msg_handler_fn on_sw_action;
    msg_handler_fn on_sw_longpress;
    msg_handler_fn pause;           // Implementation required
    msg_handler_fn shutdown;        // Implementation required
    msg_handler_fn start;           // Implementation required
} app_definition_t;

/**
 * @brief Global Error Number value.
 * @ingroup app
 */
extern int ERRORNO;

#ifdef __cplusplus
    }
#endif
#endif // APP_T_H_
