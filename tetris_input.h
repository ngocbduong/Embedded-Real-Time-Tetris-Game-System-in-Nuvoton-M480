#ifndef TETRIS_INPUT_H
#define TETRIS_INPUT_H

#include <stdint.h>
#include "NuMicro.h"

// Debounce delay in milliseconds
#define DEBOUNCE_DELAY_MS 300  // Aggressive debouncing to prevent double signals from noisy joystick

// Input action enumeration
typedef enum {
    INPUT_NONE,
    INPUT_LEFT,
    INPUT_RIGHT,
    INPUT_DOWN,
    INPUT_ROTATE,   // UP button
    INPUT_PAUSE,    // Can be mapped to a specific button
    INPUT_RESTART,  // Can be mapped to a specific button
    INPUT_SELECT,   // SW1 button (PA.0)
    INPUT_LEFT_CONTINUOUS,   // For continuous movement mode
    INPUT_RIGHT_CONTINUOUS,  // For continuous movement mode
    INPUT_DOWN_CONTINUOUS    // For continuous movement mode
} Input_Action;

// External millis counter from main.c (Timer2)
extern volatile uint32_t millis;

// External SW1 flag from main.c (PA.0 interrupt)
extern volatile uint8_t switchPressed;

// Function prototypes
void tetris_input_init(void);
Input_Action tetris_input_get_action(void);
uint8_t tetris_input_is_pressed_up(void);
uint8_t tetris_input_is_pressed_down(void);
uint8_t tetris_input_is_pressed_left(void);
uint8_t tetris_input_is_pressed_right(void);
uint8_t tetris_input_is_sw1_pressed(void);
uint8_t tetris_input_is_sw2_pressed(void);
uint8_t tetris_input_is_sw3_pressed(void);

// Konami code detection
typedef enum {
    KONAMI_EXPECTING_UP1,
    KONAMI_EXPECTING_UP2,
    KONAMI_EXPECTING_DOWN1,
    KONAMI_EXPECTING_DOWN2,
    KONAMI_EXPECTING_LEFT1,
    KONAMI_EXPECTING_RIGHT1,
    KONAMI_EXPECTING_LEFT2,
    KONAMI_EXPECTING_RIGHT2,
    KONAMI_EXPECTING_SW2,
    KONAMI_COMPLETE,
    KONAMI_RESET
} Konami_State;

void tetris_input_konami_reset(void);
void tetris_input_konami_update(void);
uint8_t tetris_input_konami_complete(void);

// Continuous movement support
uint8_t tetris_input_is_held_left(void);
uint8_t tetris_input_is_held_right(void);
uint8_t tetris_input_is_held_down(void);
Input_Action tetris_input_get_action_with_mode(uint8_t continuous_mode_enabled);

#endif