/**
 * Scores Back-End - Base.
 *
 * Setup for the message loop and idle processing.
 *
 * Copyright 2023-26 AESilky
 * SPDX-License-Identifier: MIT License
 *
*/
#ifndef HWRT_H_
#define HWRT_H_
#ifdef __cplusplus
extern "C" {
#endif

#include "config.h"
#include "cmt.h"


#define HWRT_CORE_NUM 0

/**
 * @brief The System Level Configuration
 * @ingroup hw_runtime
 */
extern const config_sys_t* system_cfg;

/**
 * @brief The Hardware Runtime defines a `core1_main` which is run
 * by the `start_core1` function. This is the handoff between the
 * Hardware Runtime and the Applications.
 */
extern void core1_main(void);

/**
 * @brief Start the Hardware Runtime (core 0 (endless) message-loop).
 * @ingroup hw_runtime
 */
extern void start_hwrt(void);


/**
 * @brief Initialize the hardware runtime
 * @ingroup hw_runtime
 */
extern void hwrt_module_init(void);

#ifdef __cplusplus
}
#endif
#endif // HWRT_H_
