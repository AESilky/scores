/**
 * @brief Application Setup functionality.
 * @ingroup setup
 *
 * This provides application level setup via the remote control and/or the switch panels.
 * It uses the oled display panel to interact with the user.
 *
 * Copyright 2024 AESilky
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef _SETUP_H_
#define _SETUP_H_
#ifdef __cplusplus
extern "C" {
#endif

#include "app_t.h"

extern app_definition_t* setup_app_get();

extern void setup_module_init(void);

#ifdef __cplusplus
    }
#endif
#endif // _SETUP_H_
