/**
 * @brief Shared data types for Cursor Switches functionality.
 * @ingroup curswitch
 *
 * Copyright 2024 AESilky
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef CURSWITCH_T_H_
#define CURSWITCH_T_H_
#ifdef __cplusplus
extern "C" {
#endif

#include "system_defs.h"

#include <stdbool.h>

/**
 * @brief Switch Bank numbers
 */
typedef enum CURSW_BANK_ {
    CURSW_BANK1 = 1,
    CURSW_BANK2 = 2
} cursw_bank_t;
#define CURSW_BANK_COUNT   2
#define CURSW_BANK_INDEX_OFFSET (-1) // The Banks are 1-based, so this adjusts to array indexes

/**
 * @brief Switch IDs
 */
typedef enum CURSW_ID_ {
    /** VALUE to indicate no switch pressed */
    CURSW_NONE     = 0,
    CURSW_LEFT = 1,
    CURSW_RIGHT = 2,
    CURSW_UP = 3,
    CURSW_DOWN = 4,
    CURSW_HOME = 5,
    CURSW_ENTER = 6,
} cursw_id_t;
//
#define CURSW_COUNT        6
#define CURSW_INDEX_OFFSET (-1) // The Banks are 1-based, so this adjusts to array indexes (don't use for NONE)

/** 
 * @brief The state of a switch
 * @ingroup curswitch
 */
typedef struct CURSW_STATE_ {
    /** True if switch is pressed */
    bool pressed;
    /** Millisecond timestamp of last change */ 
    uint32_t ts_ms;
} cursw_state_t;

/**
 * @brief Information for a switch action.
 * @ingroup curswitch
 */
typedef struct cursw_action_data_ {
    /** Bank for switch */
    cursw_bank_t bank;
    /** Switch ID */
    cursw_id_t id;
    /** Switch pressed. Otherwise, released. */
    bool pressed;
    /** Action is a 'repeat' */
    bool repeat;
} cursw_action_data_t;


#ifdef __cplusplus
}
#endif
#endif // CURSWITCH_H_