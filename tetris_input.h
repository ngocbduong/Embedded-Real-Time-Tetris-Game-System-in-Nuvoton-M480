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
    INPUT_SELECT    // SW1 button (PA.0)
} Input_Action;

// External millis counter from main.c (Timer2)
extern volatile uint32_t millis;

// External SW1 flag from main.c (PA.0 interrupt)
extern volatile uint8_t switchPressed;

// External SW3 flag from main.c (PF.11 interrupt)
extern volatile uint8_t switch3Pressed;

// External joystick flags from main.c (interrupts)
extern volatile uint8_t rightPressed;  // PG.4 interrupt
extern volatile uint8_t upPressed;     // PG.2 interrupt
extern volatile uint8_t leftPressed;   // PC.9 interrupt
extern volatile uint8_t downPressed;   // PC.10 interrupt

// Function prototypes
void tetris_input_init(void);
Input_Action tetris_input_get_action(void);
uint8_t tetris_input_is_pressed_up(void);
uint8_t tetris_input_is_pressed_down(void);
uint8_t tetris_input_is_pressed_left(void);
uint8_t tetris_input_is_pressed_right(void);
uint8_t tetris_input_is_sw1_pressed(void);
uint8_t tetris_input_is_sw3_pressed(void);

// Konami code detection (sequential: UP -> DOWN -> LEFT -> RIGHT -> SW3)
typedef enum {
    KONAMI_EXPECTING_UP,
    KONAMI_EXPECTING_DOWN,
    KONAMI_EXPECTING_LEFT,
    KONAMI_EXPECTING_RIGHT,
    KONAMI_EXPECTING_SW3,
    KONAMI_COMPLETE
} Konami_State;

void tetris_input_konami_reset(void);
void tetris_input_konami_update(void);
uint8_t tetris_input_konami_complete(void);
uint8_t tetris_input_konami_get_progress(void); // Get current progress (0-5: UP->DOWN->LEFT->RIGHT->SW3)

// Simplified input function (continuous mode removed)
Input_Action tetris_input_get_action_with_mode(uint8_t continuous_mode_enabled);

#endif