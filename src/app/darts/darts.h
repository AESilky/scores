/**
 * @brief Darts Scoring Application module.
 * @ingroup rc
 *
 * Application to score 'countdown' 501,401,301... darts.
 *
 * Copyright 2026 AESilky
 * AI assisted by Google
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef DARTS_H_
#define DARTS_H_

#include "darts_inf.h"

#include <stdint.h>
#include <stdbool.h>

#define DARTS_NUM_PLAYERS   2
#define DARTS_PER_TURN      3
#define DARTS_HISTORY_LINES 5   // Rows 1..5 below Row 0 status header

typedef enum {
    DARTS_STATE_IDLE = 0,       // Waiting for dart entry (shows P1 / P2)
    DARTS_STATE_ENTERING,       // Accumulating digits for current dart
    DARTS_STATE_NEXT_DART,      // Prompting d2 or d3
    DARTS_STATE_ERROR,          // Invalid dart combo (shows Er)
    DARTS_STATE_BUST,           // Bust occurred (shows bU)
    DARTS_STATE_WIN,            // Leg won (shows Wn)
    DARTS_STATE_SET_SCORE,      // INPUT mode: [1|2] -> [score] -> ENTER
    DARTS_STATE_SETUP           // HAMBURGER mode: [1..5] -> [1|2] -> [1|2]
} darts_ui_state_t;

typedef struct {
    uint8_t base_val;           // 0..20, or 25
    uint8_t mult;               // 1, 2, or 3
    uint8_t total;              // 0..60
    bool    is_double;          // True if 2x or Bullseye (50)
} dart_throw_t;

typedef struct {
    uint8_t      player_idx;    // 0 (P1, left-justified) or 1 (P2, right-justified)
    dart_throw_t darts[DARTS_PER_TURN];
    uint8_t      count;         // 1..3 darts thrown in this turn
    bool         busted;        // True if turn resulted in a bust
} darts_turn_log_t;

typedef struct {
    bool     opened;            // Cleared Double-In requirement
    bool     turn_start_opened; // Snapshot of 'opened' at start of turn
    uint16_t score;             // Current remaining score
    uint16_t turn_start_score;  // Snapshot for bust recovery
} darts_player_t;

typedef struct {
    // Game configuration (default: 301, Straight-In, Double-Out)
    uint16_t         start_score;       // 101, 201, 301, 401, or 501
    bool             double_in;
    bool             double_out;
    darts_ui_state_t ui_state;

    darts_player_t   players[DARTS_NUM_PLAYERS];
    uint8_t          first_player;      // 0 (P1) or 1 (P2) who threw first this leg
    uint8_t          cur_player;        // 0 (P1) or 1 (P2)
    uint8_t          dart_idx;          // 0, 1, or 2

    // Shared chronological turn history (Rows 1..5 on OLED)
    darts_turn_log_t history[DARTS_HISTORY_LINES];
    uint8_t          hist_count;

    // Current uncommitted dart digits
    uint8_t          entry_digits;      // 0..25
    uint8_t          entry_digit_cnt;   // 0, 1, or 2

    // INPUT (manual score override) sub-state
    uint8_t          set_target_player; // 0 or 1 (0xFF = waiting for 1|2)
    uint16_t         set_score_val;     // 0..999 accumulator
    uint8_t          set_score_digits;  // Count of score digits entered

    // HAMBURGER (game setup) sub-state
    uint8_t          setup_step;        // 0=hundreds(1..5), 1=DI(1|2), 2=DO(1|2)
    uint8_t          setup_hundreds;    // 1..5 -> 101..501
    bool             setup_di;
} darts_game_t;


#endif // DARTS_H_
