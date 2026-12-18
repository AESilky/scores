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

#include <stdbool.h>
#include <stdint.h>

typedef enum App_ID_E_ {
    APP_NONE = 0,
    APP_SCORES = 1,
    APP_SETUP = 2,
} app_id_t;

/**
 * @brief Global Error Number value.
 * @ingroup app
 */
extern int ERRORNO;

#ifdef __cplusplus
    }
#endif
#endif // APP_T_H_
