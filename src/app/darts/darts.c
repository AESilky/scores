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
#include "darts.h"

#include "app_t.h"
#include "rc_t.h"

#include "board.h" // For `board_panic`
#include "panel.h"
#include "panel/segments7/segments7.h"
#include "display/oled1106_spi/display_oled1106.h"

#include "debug_support.h"

#include <string.h>
#include <stdio.h>

#define DARTS_CHECKMARK_CHAR '\x09' // ACK glyph (check-mark) in OLED font

static volatile bool _modinit_called;

// Static game state instance owned by the Darts app module
static darts_game_t _game;
static bool _app_initialized = false;

// Standard Double-Out checkout routes for scores 2..170 (index = score - 2).
// NULL entries represent impossible bogey numbers (159, 162, 163, 165, 166, 168, 169).
// Max string length is 10 chars ("T20,T20,50"), fitting within 14 cols with '\x09' prefix.
static const char* const _double_out_table[169] = {
    /*   2 */ "D1",
    /*   3 */ "1,D1",
    /*   4 */ "D2",
    /*   5 */ "1,D2",
    /*   6 */ "D3",
    /*   7 */ "3,D2",
    /*   8 */ "D4",
    /*   9 */ "1,D4",
    /*  10 */ "D5",
    /*  11 */ "3,D4",
    /*  12 */ "D6",
    /*  13 */ "5,D4",
    /*  14 */ "D7",
    /*  15 */ "7,D4",
    /*  16 */ "D8",
    /*  17 */ "1,D8",
    /*  18 */ "D9",
    /*  19 */ "3,D8",
    /*  20 */ "D10",
    /*  21 */ "5,D8",
    /*  22 */ "D11",
    /*  23 */ "7,D8",
    /*  24 */ "D12",
    /*  25 */ "9,D8",
    /*  26 */ "D13",
    /*  27 */ "11,D8",
    /*  28 */ "D14",
    /*  29 */ "13,D8",
    /*  30 */ "D15",
    /*  31 */ "15,D8",
    /*  32 */ "D16",
    /*  33 */ "1,D16",
    /*  34 */ "D17",
    /*  35 */ "3,D16",
    /*  36 */ "D18",
    /*  37 */ "5,D16",
    /*  38 */ "D19",
    /*  39 */ "7,D16",
    /*  40 */ "D20",
    /*  41 */ "9,D16",
    /*  42 */ "10,D16",
    /*  43 */ "11,D16",
    /*  44 */ "12,D16",
    /*  45 */ "13,D16",
    /*  46 */ "6,D20",
    /*  47 */ "7,D20",
    /*  48 */ "16,D16",
    /*  49 */ "9,D20",
    /*  50 */ "50",
    /*  51 */ "11,D20",
    /*  52 */ "12,D20",
    /*  53 */ "13,D20",
    /*  54 */ "14,D20",
    /*  55 */ "15,D20",
    /*  56 */ "16,D20",
    /*  57 */ "17,D20",
    /*  58 */ "18,D20",
    /*  59 */ "19,D20",
    /*  60 */ "20,D20",
    /*  61 */ "25,D18",
    /*  62 */ "T10,D16",
    /*  63 */ "T13,D12",
    /*  64 */ "T16,D8",
    /*  65 */ "25,D20",
    /*  66 */ "T10,D18",
    /*  67 */ "T17,D8",
    /*  68 */ "T20,D4",
    /*  69 */ "T19,D6",
    /*  70 */ "T18,D8",
    /*  71 */ "T13,D16",
    /*  72 */ "T16,D12",
    /*  73 */ "T19,D8",
    /*  74 */ "T14,D16",
    /*  75 */ "T17,D12",
    /*  76 */ "T20,D8",
    /*  77 */ "T19,D10",
    /*  78 */ "T18,D12",
    /*  79 */ "T13,D20",
    /*  80 */ "T20,D10",
    /*  81 */ "T19,D12",
    /*  82 */ "50,D16",
    /*  83 */ "T17,D16",
    /*  84 */ "T20,D12",
    /*  85 */ "T15,D20",
    /*  86 */ "T18,D16",
    /*  87 */ "T17,D18",
    /*  88 */ "T16,D20",
    /*  89 */ "T19,D16",
    /*  90 */ "T18,D18",
    /*  91 */ "T17,D20",
    /*  92 */ "T20,D16",
    /*  93 */ "T19,D18",
    /*  94 */ "T18,D20",
    /*  95 */ "T19,D19",
    /*  96 */ "T20,D18",
    /*  97 */ "T19,D20",
    /*  98 */ "T20,D19",
    /*  99 */ "T19,10,D16",
    /* 100 */ "T20,D20",
    /* 101 */ "T20,9,D16",
    /* 102 */ "T20,10,D16",
    /* 103 */ "T20,3,D20",
    /* 104 */ "T18,50",
    /* 105 */ "T19,16,D16",
    /* 106 */ "T20,14,D16",
    /* 107 */ "T19,50",
    /* 108 */ "T20,16,D16",
    /* 109 */ "T20,9,D20",
    /* 110 */ "T20,50",
    /* 111 */ "T20,19,D16",
    /* 112 */ "T20,12,D20",
    /* 113 */ "T20,13,D20",
    /* 114 */ "T20,14,D20",
    /* 115 */ "T20,15,D20",
    /* 116 */ "T20,16,D20",
    /* 117 */ "T20,17,D20",
    /* 118 */ "T20,18,D20",
    /* 119 */ "T19,T12,D13",
    /* 120 */ "T20,20,D20",
    /* 121 */ "T20,T11,D14",
    /* 122 */ "T18,T18,D7",
    /* 123 */ "T19,T16,D9",
    /* 124 */ "T20,T16,D8",
    /* 125 */ "25,T20,D20",
    /* 126 */ "T19,T19,D6",
    /* 127 */ "T20,T17,D8",
    /* 128 */ "T18,T14,D16",
    /* 129 */ "T19,T16,D12",
    /* 130 */ "T20,T20,D5",
    /* 131 */ "T20,T13,D16",
    /* 132 */ "T20,T16,D12",
    /* 133 */ "T20,T19,D8",
    /* 134 */ "T20,T14,D16",
    /* 135 */ "T20,T17,D12",
    /* 136 */ "T20,T20,D8",
    /* 137 */ "T20,T19,D10",
    /* 138 */ "T20,T18,D12",
    /* 139 */ "T19,T14,D20",
    /* 140 */ "T20,T20,D10",
    /* 141 */ "T20,T19,D12",
    /* 142 */ "T20,T14,50",
    /* 143 */ "T20,T17,D16",
    /* 144 */ "T20,T20,D12",
    /* 145 */ "T20,T15,D20",
    /* 146 */ "T20,T18,D16",
    /* 147 */ "T20,T17,D18",
    /* 148 */ "T20,T16,D20",
    /* 149 */ "T20,T19,D16",
    /* 150 */ "T20,T18,D18",
    /* 151 */ "T20,T17,D20",
    /* 152 */ "T20,T20,D16",
    /* 153 */ "T20,T19,D18",
    /* 154 */ "T20,T18,D20",
    /* 155 */ "T20,T19,D19",
    /* 156 */ "T20,T20,D18",
    /* 157 */ "T20,T19,D20",
    /* 158 */ "T20,T20,D19",
    /* 159 */ NULL,
    /* 160 */ "T20,T20,D20",
    /* 161 */ "T20,T17,50",
    /* 162 */ NULL,
    /* 163 */ NULL,
    /* 164 */ "T20,T18,50",
    /* 165 */ NULL,
    /* 166 */ NULL,
    /* 167 */ "T20,T19,50",
    /* 168 */ NULL,
    /* 169 */ NULL,
    /* 170 */ "T20,T20,50"
};

static void _darts_render_all(const darts_game_t* g);
static panel_indicator_enable_t _hundreds_to_ind(uint16_t score);
static void _render_player_panel(uint8_t player_idx, uint16_t score);


static const char* _darts_get_checkout(const darts_game_t* g) {
    if (!g->double_out) {
        return NULL;
    }
    if (g->ui_state != DARTS_STATE_IDLE &&
        g->ui_state != DARTS_STATE_ENTERING &&
        g->ui_state != DARTS_STATE_NEXT_DART &&
        g->ui_state != DARTS_STATE_ERROR) {
        return NULL;
    }

    const darts_player_t* p = &g->players[g->cur_player];
    if (!p->opened || p->score < 2 || p->score > 170) {
        return NULL;
    }

    const char* route = _double_out_table[p->score - 2];
    if (route == NULL) {
        return NULL;
    }

    // Count darts required by counting commas + 1
    uint8_t darts_needed = 1;
    for (const char* c = route; *c != '\0'; c++) {
        if (*c == ',') {
            darts_needed++;
        }
    }

    uint8_t darts_left = DARTS_PER_TURN - g->dart_idx;
    if (darts_needed > darts_left) {
        return NULL;
    }

    return route;
}

static void _darts_clear_entry(darts_game_t* g) {
    g->entry_digits = 0;
    g->entry_digit_cnt = 0;
}

static void _darts_record_turn(darts_game_t* g, const dart_throw_t* darts, uint8_t count, bool busted) {
    darts_turn_log_t entry = {
        .player_idx = g->cur_player,
        .count = count,
        .busted = busted,
    };
    for (uint8_t i = 0; i < count; i++) {
        entry.darts[i] = darts[i];
    }

    if (g->hist_count < DARTS_HISTORY_LINES) {
        g->history[g->hist_count++] = entry;
    }
    else {
        for (uint8_t i = 1; i < DARTS_HISTORY_LINES; i++) {
            g->history[i - 1] = g->history[i];
        }
        g->history[DARTS_HISTORY_LINES - 1] = entry;
    }
}

static void _darts_advance_player(darts_game_t* g) {
    g->cur_player ^= 1; // Toggle 0 <-> 1
    g->dart_idx = 0;
    g->players[g->cur_player].turn_start_score = g->players[g->cur_player].score;
    g->players[g->cur_player].turn_start_opened = g->players[g->cur_player].opened;
    _darts_clear_entry(g);
    g->ui_state = DARTS_STATE_IDLE;
}

// Temporary holding buffer for the active turn's darts
static dart_throw_t _cur_turn_darts[DARTS_PER_TURN];

static void _darts_commit_dart(darts_game_t* g, uint8_t mult, bool end_turn_early) {
    uint8_t base = (g->entry_digit_cnt == 0) ? 0 : g->entry_digits;

    // Validate combination
    if (g->entry_digit_cnt == 0 && mult > 1) {
        g->ui_state = DARTS_STATE_ERROR; // Pressed 2x/3x before typing a number
        return;
    }
    if ((base > 20 && base != 25) || (base == 0 && mult > 1) || (base == 25 && mult == 3)) {
        g->ui_state = DARTS_STATE_ERROR;
        _darts_clear_entry(g);
        return;
    }

    dart_throw_t dt = {
        .base_val = base,
        .mult = mult,
        .total = base * mult,
        .is_double = (mult == 2)
    };

    darts_player_t* p = &g->players[g->cur_player];
    _cur_turn_darts[g->dart_idx] = dt;

    // Double-In check
    uint8_t effective_pts = dt.total;
    if (g->double_in && !p->opened) {
        if (dt.is_double) {
            p->opened = true;
        }
        else {
            effective_pts = 0;
        }
    }

    int32_t new_score = (int32_t)p->score - (int32_t)effective_pts;
    bool is_bust = false;

    if (new_score < 0) {
        is_bust = true;
    }
    else if (g->double_out && new_score == 1) {
        is_bust = true;
    }
    else if (new_score == 0 && g->double_out && !dt.is_double) {
        is_bust = true;
    }

    if (is_bust) {
        p->score = p->turn_start_score;
        _darts_record_turn(g, _cur_turn_darts, g->dart_idx + 1, true);
        _darts_clear_entry(g);
        g->ui_state = DARTS_STATE_BUST;
        return;
    }

    p->score = (uint16_t)new_score;
    g->dart_idx++;
    _darts_clear_entry(g);

    if (p->score == 0) {
        _darts_record_turn(g, _cur_turn_darts, g->dart_idx, false);
        g->ui_state = DARTS_STATE_WIN;
        return;
    }

    if (end_turn_early || g->dart_idx >= DARTS_PER_TURN) {
        _darts_record_turn(g, _cur_turn_darts, g->dart_idx, false);
        _darts_advance_player(g);
    }
    else {
        g->ui_state = DARTS_STATE_NEXT_DART; // Shows "d2" or "d3"
    }
}


/*
3. Modal Handlers: INPUT (Manual Score) & HAMBURGER (Setup)


A. Manual Score Override (INPUT -> 1|2 -> score -> ENTER)
• INPUT: Enters DARTS_STATE_SET_SCORE (center display shows P- waiting for 1 or 2).
• 1 or 2: Selects Player 1 or Player 2 (center display shows S1 or S2).
• 0..9: Accumulates up to a 3-digit score (center display shows last two digits as typed, full score on OLED).
• ENTER: Writes the new score to the selected player, updates turn_start_score, and returns to IDLE. (EXIT cancels without changes.)

B. Game Configuration (HAMBURGER -> 5|4|3|2|1 -> 2|1 -> 2|1)
• HAMBURGER: Enters DARTS_STATE_SETUP at step 0 (center display shows H- for Hundreds).
• Step 0 (1..5): Sets starting score to 101, 201, 301, 401, or 501 (center display shows I- for Double-In).
• Step 1 (1 or 2): 2 = Double-In ON, 1 = Straight-In (center display shows O- for Double-Out).
• Step 2 (1 or 2): 2 = Double-Out ON, 1 = Straight-Out. Immediately resets both players to the new starting score and clears turn logs.
*/
static void _darts_reset_game(darts_game_t* g, uint16_t start_score, bool di, bool dout, uint8_t first_player) {
    g->start_score = start_score;
    g->double_in = di;
    g->double_out = dout;
    g->first_player = first_player & 1u;
    g->cur_player = g->first_player;
    g->dart_idx = 0;
    g->hist_count = 0;
    _darts_clear_entry(g);

    for (uint8_t i = 0; i < DARTS_NUM_PLAYERS; i++) {
        g->players[i].score = start_score;
        g->players[i].turn_start_score = start_score;
        g->players[i].opened = !di;
        g->players[i].turn_start_opened = !di;
    }
    g->ui_state = DARTS_STATE_IDLE;
}

static void _darts_handle_set_score(darts_game_t* g, rc_vcode_t vcode) {
    if (vcode == RC_EXIT || vcode == RC_MINUS) {
        g->ui_state = DARTS_STATE_IDLE;
        return;
    }

    // Single-digit backspace (or step back to player selection if 0 digits entered)
    if (vcode == RC_BACK) {
        if (g->set_score_digits > 0) {
            g->set_score_val /= 10;
            g->set_score_digits--;
        }
        else if (g->set_target_player != 0xFF) {
            g->set_target_player = 0xFF;
        }
        else {
            g->ui_state = DARTS_STATE_IDLE;
        }
        return;
    }

    if (vcode >= RC_NUM_0 && vcode <= RC_NUM_9) {
        uint8_t d = (uint8_t)(vcode - RC_NUM_0);
        if (g->set_target_player == 0xFF) {
            if (d == 1 || d == 2) {
                g->set_target_player = d - 1;
                g->set_score_val = 0;
                g->set_score_digits = 0;
            }
        }
        else if (g->set_score_digits < 3) {
            g->set_score_val = (g->set_score_val * 10) + d;
            g->set_score_digits++;
        }
        return;
    }

    if (vcode == RC_ENTER && g->set_target_player != 0xFF && g->set_score_digits > 0) {
        darts_player_t* p = &g->players[g->set_target_player];
        p->score = g->set_score_val;
        p->turn_start_score = g->set_score_val;
        if (p->score < g->start_score) {
            p->opened = true;
        }
        p->turn_start_opened = p->opened;
        g->dart_idx = 0;
        _darts_clear_entry(g);
        g->ui_state = DARTS_STATE_IDLE;
    }
}

static void _darts_handle_setup(darts_game_t* g, rc_vcode_t vcode) {
    if (vcode == RC_EXIT || vcode == RC_MINUS) {
        g->ui_state = DARTS_STATE_IDLE;
        return;
    }
    if (vcode < RC_NUM_1 || vcode > RC_NUM_5) return;
    uint8_t d = (uint8_t)(vcode - RC_NUM_0);

    if (g->setup_step == 0) {
        // 1..5 -> 101..501
        g->setup_hundreds = d;
        g->setup_step = 1;
    }
    else if (g->setup_step == 1 && (d == 1 || d == 2)) {
        // 2 = Double-In, 1 = Straight-In
        g->setup_di = (d == 2);
        g->setup_step = 2;
    }
    else if (g->setup_step == 2 && (d == 1 || d == 2)) {
        // 2 = Double-Out, 1 = Straight-Out
        bool setup_do = (d == 2);
        uint16_t start_pts = (g->setup_hundreds * 100) + 1;
        _darts_reset_game(g, start_pts, g->setup_di, setup_do, 0);
    }
}

static void _darts_undo_last(darts_game_t* g) {
    darts_player_t* p = &g->players[g->cur_player];

    // 1. If currently typing digits for an uncommitted dart, just clear those digits
    if (g->entry_digit_cnt > 0) {
        _darts_clear_entry(g);
        g->ui_state = (g->dart_idx == 0) ? DARTS_STATE_IDLE : DARTS_STATE_NEXT_DART;
        return;
    }

    // 2. If a bust just occurred (before advancing player), undo the bust & remove BUST log
    if (g->ui_state == DARTS_STATE_BUST) {
        p->score = p->turn_start_score;
        p->opened = p->turn_start_opened;
        if (g->hist_count > 0 && g->history[g->hist_count - 1].busted) {
            g->hist_count--;
        }
        g->dart_idx = 0;
        _darts_clear_entry(g);
        g->ui_state = DARTS_STATE_IDLE;
        return;
    }

    // 3. If a win just occurred, pop the winning turn log entry and fall through to roll back the final dart
    if (g->ui_state == DARTS_STATE_WIN) {
        if (g->hist_count > 0 && g->history[g->hist_count - 1].player_idx == g->cur_player) {
            g->hist_count--;
        }
    }

    // 4. Roll back the last committed dart in the active turn (dart_idx 1, 2, or 3)
    if (g->dart_idx > 0) {
        g->dart_idx--;

        // Recalculate score & opened state cleanly from turn_start_score + remaining darts
        uint16_t recalc_score = p->turn_start_score;
        bool recalc_opened = p->turn_start_opened;

        for (uint8_t i = 0; i < g->dart_idx; i++) {
            const dart_throw_t* d = &_cur_turn_darts[i];
            uint8_t pts = d->total;
            if (g->double_in && !recalc_opened) {
                if (d->is_double) {
                    recalc_opened = true;
                }
                else {
                    pts = 0;
                }
            }
            recalc_score -= pts;
        }

        p->score = recalc_score;
        p->opened = recalc_opened;
        _darts_clear_entry(g);
        g->ui_state = (g->dart_idx == 0) ? DARTS_STATE_IDLE : DARTS_STATE_NEXT_DART;
    }
}

static void _darts_on_rc_action(darts_game_t* g, rc_vcode_t vcode, bool repeat) {
    if (repeat) return;

    // Route modal states first
    if (g->ui_state == DARTS_STATE_SET_SCORE) {
        _darts_handle_set_score(g, vcode);
        _darts_render_all(g);
        return;
    }
    if (g->ui_state == DARTS_STATE_SETUP) {
        _darts_handle_setup(g, vcode);
        _darts_render_all(g);
        return;
    }

    // Handle Undo (RC_BACK) before BUST/WIN so user can undo a bust or accidental win
    if (vcode == RC_BACK) {
        _darts_undo_last(g);
        _darts_render_all(g);
        return;
    }

    // Handle WIN state: rematch with same rules, or allow setup/score override
    if (g->ui_state == DARTS_STATE_WIN) {
        switch (vcode) {
        case RC_ENTER:
        case RC_OK:
            // Start rematch keeping exact settings and alternating who throws first
            _darts_reset_game(g, g->start_score, g->double_in, g->double_out, g->first_player ^ 1u);
            break;

        case RC_A:
        case RC_B:
            // Start rematch with P1 (A) or P2 (B) throwing first
            _darts_reset_game(g, g->start_score, g->double_in, g->double_out, (vcode == RC_A) ? 0 : 1);
            break;

        case RC_INPUT:
            g->set_target_player = 0xFF;
            g->set_score_val = 0;
            g->set_score_digits = 0;
            g->ui_state = DARTS_STATE_SET_SCORE;
            break;

        case RC_MENU_3BAR:
            g->setup_step = 0;
            g->ui_state = DARTS_STATE_SETUP;
            break;

        default:
            break;
        }
        _darts_render_all(g);
        return;
    }

    // Clear BUST banner on any other button press and advance player
    if (g->ui_state == DARTS_STATE_BUST) {
        _darts_advance_player(g);
        _darts_render_all(g);
        return;
    }
    if (g->ui_state == DARTS_STATE_ERROR) {
        g->ui_state = (g->dart_idx == 0) ? DARTS_STATE_IDLE : DARTS_STATE_NEXT_DART;
    }

    // Digit keys 0..9
    if (vcode >= RC_NUM_0 && vcode <= RC_NUM_9) {
        uint8_t d = (uint8_t)(vcode - RC_NUM_0);
        if (g->entry_digit_cnt == 0) {
            g->entry_digits = d;
            g->entry_digit_cnt = 1;
        }
        else if (g->entry_digit_cnt == 1) {
            g->entry_digits = (g->entry_digits * 10) + d;
            g->entry_digit_cnt = 2;
        }
        else {
            g->entry_digits = d;
            g->entry_digit_cnt = 1;
        }
        g->ui_state = DARTS_STATE_ENTERING;
        _darts_render_all(g);
        return;
    }

    switch (vcode) {
    case RC_ENTER:          // Commit single (1x)
        _darts_commit_dart(g, 1, false);
        break;

    case RC_VOL_UP:         // Commit triple (3x) immediately
        _darts_commit_dart(g, 3, false);
        break;

    case RC_VOL_DOWN:       // Commit double (2x) immediately
        _darts_commit_dart(g, 2, false);
        break;

    case RC_CH_UP:          // Direct Double Bull (50) commit
        g->entry_digits = 25;
        g->entry_digit_cnt = 2;
        _darts_commit_dart(g, 2, false);
        break;

    case RC_CH_DOWN:        // Direct Single Bull (25) commit
        g->entry_digits = 25;
        g->entry_digit_cnt = 2;
        _darts_commit_dart(g, 1, false);
        break;

    case RC_OK:             // Commit current dart (if any) & end turn early
        _darts_commit_dart(g, 1, true);
        break;

    case RC_MINUS:          // Clear current un-entered dart
        _darts_clear_entry(g);
        g->ui_state = (g->dart_idx == 0) ? DARTS_STATE_IDLE : DARTS_STATE_NEXT_DART;
        break;

    case RC_A:              // YELLOW/A -> Select P1
    case RC_B: {            // BLUE/B   -> Select P2
        uint8_t target = (vcode == RC_A) ? 0 : 1;
        g->cur_player = target;
        g->dart_idx = 0;
        g->players[target].turn_start_score = g->players[target].score;
        g->players[target].turn_start_opened = g->players[target].opened;
        _darts_clear_entry(g);
        g->ui_state = DARTS_STATE_IDLE;
        break;
    }

    case RC_INPUT:          // Enter manual score override
        g->set_target_player = 0xFF;
        g->set_score_val = 0;
        g->set_score_digits = 0;
        g->ui_state = DARTS_STATE_SET_SCORE;
        break;

    case RC_MENU_3BAR:      // HAMBURGER -> Enter game setup (Hundreds -> DI -> DO)
        g->setup_step = 0;
        g->ui_state = DARTS_STATE_SETUP;
        break;

    default:
        break;
    }

    _darts_render_all(g);
}

/*
5. Rear OLED Running Turn Formatter ("T20,D10,5")

Formats each logged turn string ("T20,D10,5", "25,50,1", or "BUST") so your OLED renderer
 can draw Player 1 left-justified (x = 0)
 and Player 2 right-justified (x = OLED_WIDTH - text_px_width):
*/
static void _darts_format_turn_str(const darts_turn_log_t* turn, char* buf, size_t buf_len) {
    if (turn->busted) {
        snprintf(buf, buf_len, "BUST");
        return;
    }

    size_t pos = 0;
    for (uint8_t i = 0; i < turn->count && pos < buf_len; i++) {
        if (i > 0 && pos < buf_len - 1) {
            buf[pos++] = ',';
        }
        const dart_throw_t* d = &turn->darts[i];
        char prefix = (d->mult == 3) ? 'T' : (d->mult == 2) ? 'D' : '\0';

        if (prefix != '\0') {
            pos += snprintf(buf + pos, buf_len - pos, "%c%u", prefix, d->base_val);
        }
        else {
            pos += snprintf(buf + pos, buf_len - pos, "%u", d->base_val);
        }
    }
    if (pos < buf_len) buf[pos] = '\0';
}

static panel_indicator_enable_t _hundreds_to_ind(uint16_t score) {
    uint8_t h = (uint8_t)(score / 100u);
    switch (h) {
    case 0:  return PANEL_IND_NONE;
    case 1:  return PANEL_IND_1;
    case 2:  return PANEL_IND_12;
    case 3:  return PANEL_IND_123;
    case 4:  return PANEL_IND_1234;
    default: return (panel_indicator_enable_t)(PANEL_IND_1 | PANEL_IND_4); // 500-501
    }
}

static void _render_player_panel(uint8_t player_idx, uint16_t score) {
    digsegs_t buf[2];
    uint8_t rem = (uint8_t)(score % 100u);

    if (score >= 100u) {
        dig2_int(buf, rem);     // Zero-padded tens/ones (e.g., 105 -> 1 LED + "05")
    }
    else {
        dig2_int_b(buf, rem);   // Blank leading zero below 100 (e.g., 5 -> 0 LEDs + " 5")
    }

    if (player_idx == 0) {
        panel_A_set(buf);
        panel_INDA_set(_hundreds_to_ind(score));
    }
    else {
        panel_B_set(buf);
        panel_INDB_set(_hundreds_to_ind(score));
    }
}

static void _render_oled(const darts_game_t* g, const char* center_txt) {
    char line[DISP_CHAR_COLS + 1];
    char turn_buf[DISP_CHAR_COLS + 1];

    disp_clear(false);

    // Row 0 (0-based): Status header (inverted)
    if (g->ui_state == DARTS_STATE_SET_SCORE) {
        if (g->set_target_player == 0xFF) {
            snprintf(line, sizeof(line), "SET PLAYER 1/2");
        }
        else {
            snprintf(line, sizeof(line), "SET P%u: %u", g->set_target_player + 1, g->set_score_val);
        }
    }
    else if (g->ui_state == DARTS_STATE_SETUP) {
        if (g->setup_step == 0) {
            snprintf(line, sizeof(line), "GAME: 101-501?");
        }
        else if (g->setup_step == 1) {
            snprintf(line, sizeof(line), "%u01 DBL-IN?", g->setup_hundreds);
        }
        else {
            snprintf(line, sizeof(line), "%u01 DBL-OUT?", g->setup_hundreds);
        }
    }
    else {
        // Normal play: P1 score (left), 2-char center status/digits (middle), P2 score (right)
        char left[8], right[8];
        snprintf(left, sizeof(left), "%s%u", (g->cur_player == 0) ? "*" : "", g->players[0].score);
        snprintf(right, sizeof(right), "%s%u", (g->cur_player == 1) ? "*" : "", g->players[1].score);

        // Start with spaces, place left at col 0, center_txt at col 6, right flush at col 13
        memset(line, ' ', DISP_CHAR_COLS);
        line[DISP_CHAR_COLS] = '\0';

        size_t llen = strlen(left);
        size_t rlen = strlen(right);
        if (llen > 5) llen = 5;
        if (rlen > 5) rlen = 5;

        memcpy(line, left, llen);
        memcpy(line + 6, center_txt, 2);
        memcpy(line + (DISP_CHAR_COLS - rlen), right, rlen);
    }
    disp_string(0, 0, line, true, false);

    // Determine optional Row 5 footer (Win rematch prompt or Double-Out checkout hint)
    char row5_buf[DISP_CHAR_COLS + 1];
    bool has_row5 = false;

    if (g->ui_state == DARTS_STATE_WIN) {
        snprintf(row5_buf, sizeof(row5_buf), "WIN! OK=AGAIN");
        has_row5 = true;
    }
    else {
        const char* checkout = _darts_get_checkout(g);
        if (checkout != NULL) {
            snprintf(row5_buf, sizeof(row5_buf), "%c%s", DARTS_CHECKMARK_CHAR, checkout);
            has_row5 = true;
        }
    }

    // Rows 1..5 (or 1..4 when Row 5 holds checkout/win hint): Shared chronological turn log
    const uint8_t max_rows = (DISP_CHAR_LINES - 1) - (has_row5 ? 1 : 0);
    bool has_live_turn = (g->dart_idx > 0 &&
        g->ui_state != DARTS_STATE_BUST &&
        g->ui_state != DARTS_STATE_WIN);

    darts_turn_log_t live_turn = {
        .player_idx = g->cur_player,
        .count = g->dart_idx,
        .busted = false,
    };
    if (has_live_turn) {
        for (uint8_t d = 0; d < g->dart_idx; d++) {
            live_turn.darts[d] = _cur_turn_darts[d];
        }
    }

    uint8_t total_items = g->hist_count + (has_live_turn ? 1 : 0);
    uint8_t start_idx = (total_items > max_rows) ? (total_items - max_rows) : 0;

    for (uint8_t idx = start_idx; idx < total_items; idx++) {
        uint16_t row = 1 + (idx - start_idx); // Rows 1..5 (or 1..4)
        const darts_turn_log_t* entry = (idx < g->hist_count) ? &g->history[idx] : &live_turn;

        _darts_format_turn_str(entry, turn_buf, sizeof(turn_buf));

        uint16_t col = 0; // Player 1 left-justified at col 0
        if (entry->player_idx == 1) {
            size_t len = strlen(turn_buf);
            col = (len < DISP_CHAR_COLS) ? (uint16_t)(DISP_CHAR_COLS - len) : 0;
        }
        disp_string(row, col, turn_buf, false, false);
    }

    if (has_row5) {
        uint16_t col = 0;
        if (g->cur_player == 1) {
            size_t len = strlen(row5_buf);
            col = (len < DISP_CHAR_COLS) ? (uint16_t)(DISP_CHAR_COLS - len) : 0;
        }
        disp_string(DISP_CHAR_LINES - 1, col, row5_buf, false, false);
    }

    disp_paint();
}

static void _darts_render_all(const darts_game_t* g) {
    char center_txt[3] = { ' ', ' ', '\0' };

    switch (g->ui_state) {
    case DARTS_STATE_IDLE:
        center_txt[0] = 'P';
        center_txt[1] = '1' + g->cur_player;
        break;

    case DARTS_STATE_ENTERING:
        snprintf(center_txt, sizeof(center_txt), "%2u", g->entry_digits);
        break;

    case DARTS_STATE_NEXT_DART:
        center_txt[0] = 'd';
        center_txt[1] = '1' + g->dart_idx;
        break;

    case DARTS_STATE_ERROR:
        center_txt[0] = 'E';
        center_txt[1] = 'r';
        break;

    case DARTS_STATE_BUST:
        center_txt[0] = 'b';
        center_txt[1] = 'U';
        break;

    case DARTS_STATE_WIN:
        center_txt[0] = 'W';
        center_txt[1] = 'n';
        break;

    case DARTS_STATE_SET_SCORE:
        if (g->set_target_player == 0xFF) {
            center_txt[0] = 'P';
            center_txt[1] = '-';
        }
        else if (g->set_score_digits == 0) {
            center_txt[0] = 'S';
            center_txt[1] = '1' + g->set_target_player;
        }
        else {
            snprintf(center_txt, sizeof(center_txt), "%02u", (unsigned)(g->set_score_val % 100u));
        }
        break;

    case DARTS_STATE_SETUP:
        if (g->setup_step == 0) {
            center_txt[0] = 'H';
            center_txt[1] = '-';
        }
        else if (g->setup_step == 1) {
            center_txt[0] = 'I';
            center_txt[1] = '-';
        }
        else {
            center_txt[0] = 'O';
            center_txt[1] = '-';
        }
        break;
    }

    // Update Front Panel (7-segments + hundreds LEDs)
    _render_player_panel(0, g->players[0].score);
    _render_player_panel(1, g->players[1].score);

    digsegs_t cbuf[2];
    dig2_str(cbuf, center_txt);
    panel_C_set(cbuf);

    // Update Rear OLED Screen
    _render_oled(g, center_txt);
}

static void _on_rc_action(cmt_msg_t* msg) {
    rc_vcode_t vcode = msg->data.rc_action.code;
    bool repeat = msg->data.rc_action.repeat;
    _darts_on_rc_action(&_game, vcode, repeat);
}

static void _app_pause(cmt_msg_t* msg) {
    (void)msg;
    debug_printf(2, "Darts - Pause\n");
}

static void _app_shutdown(cmt_msg_t* msg) {
    (void)msg;
    debug_printf(2, "Darts - Shutdown\n");
    _app_initialized = false;
}

static void _app_start(cmt_msg_t* msg) {
    (void)msg;
    debug_printf(2, "Darts - Start\n");
    if (!_app_initialized) {
        // Default: 301, Straight-In (false), Double-Out (true), P1 starts (0)
        _darts_reset_game(&_game, 301, false, true, 0);
        _app_initialized = true;
    }
    _darts_render_all(&_game);
}

static app_definition_t _app_def = {
    APP_DARTS,          // Add APP_DARTS to app_id_t in your app header
    _on_rc_action,      // on_rc_action
    NULL,               // on_rc_longpress
    NULL,               // on_rc_value
    NULL,               // on_sw_action (can route cursor/switches here if needed)
    NULL,               // on_sw_longpress
    _app_pause,
    _app_shutdown,
    _app_start
};

app_definition_t* darts_app_get(void) {
    return &_app_def;
}

void darts_modinit() {
    if (_modinit_called) {
        board_panic("!!! darts_modinit: Called more than once !!!");
    }
    _modinit_called = true;
}
