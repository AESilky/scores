/**
 * Scores Board Initialization and General Functions.
 *
 * Copyright 2023-26 AESilky
 * SPDX-License-Identifier: MIT License
 *
 * This sets up the Pico-W for use for scores.
 * It:
 * 1 Configures the GPIO Pins for the proper IN/OUT
 *
 * It provides some utility methods to:
 * 1. Turn the On-Board LED ON/OFF
 * 2. Flash the On-Board LED a number of times
 * 3. Turn the buzzer ON/OFF
 * 4. Beep the buzzer a number of times
 * 5. Read the state of the input switch
 *
*/
#ifndef _ScoreBOARD_H_
#define _ScoreBOARD_H_
#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>
#include <stdint.h>


#define SHARED_PRINT_BUF_SIZE 1024
extern char shared_print_buf[SHARED_PRINT_BUF_SIZE];

/**
 * @brief Initialize the board
 * @ingroup board
 *
 * This sets up the GPIO for the proper direction (IN/OUT), pull-ups, etc.
 * This calls the init for each of the devices/subsystems.
 * If all is okay, it returns true, else false.
*/
extern int board_init(void);

/**
 * @brief Beep for a 'normal' duration
 * @ingroup board
 */
extern void beep();

/**
 * @brief Beep for an 'extended' duration
 * @ingroup board
 */
extern void beep_long();

/**
 * @brief Beep the Buzzer on/off
 * @ingroup board
 *
 * @param ms Milliseconds to turn the buzzer on.
*/
extern void tone_sound_duration(int ms);

/**
 * @brief Turn the buzzer on/off
 * @ingroup board
 *
 * @param on True to turn buzzer on, False to turn it off.
*/
extern void tone_on(bool on);

/**
 * @brief Beep the buzzer on/off/on/off...
 * @ingroup board
 *
 * This beeps the buzzer for times specified by the `pattern` in milliseconds.
 *
 * @param pattern Array of millisend values to beep the buzzer on, off, on, etc.
 *      The last element of the array must be 0.
*/
extern void tone_on_off(const int32_t* pattern);

/**
 * @brief The current state of the User Input Switch
 * @ingroup board
 *
 * @return true The switch is pressed
 * @return false The switch isn't pressed
 */
extern bool user_switch_pressed();

/** @brief Printf like function that includes the datetime and type prefix */
extern void error_printf(bool inc_dts, const char* format, ...) __attribute__((format(_printf_, 1, 2)));
/** @brief Printf like function that includes the datetime and type prefix */
extern void info_printf(bool inc_dts, const char* format, ...) __attribute__((format(_printf_, 1, 2)));
/** @brief Printf like function that includes the datetime and type prefix */
extern void warn_printf(bool inc_dts, const char* format, ...) __attribute__((format(_printf_, 1, 2)));

/**
 * @brief Board level (common) PANIC.
 * @ingroup board
 *
 * This should be used in preference to directly using the Pico `panic` to make
 * it better for debugging and common fatal error handling.
 *
 * This attempts to turn the Pico LED on and Error-Print the message before
 * performing the `panic`.
 *
 * @param fmt format string (printf-like)
 * @param ...  printf-like arguments
 */
extern void board_panic(const char* fmt, ...);

#ifdef __cplusplus
}
#endif
#endif // _ScoreBOARD_H_
