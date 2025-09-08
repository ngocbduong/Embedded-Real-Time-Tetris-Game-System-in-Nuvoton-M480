#ifndef TETRIS_INPUT_H
#define TETRIS_INPUT_H

#include <stdint.h>
#include "NuMicro.h"

// Debounce delay in milliseconds
#define DEBOUNCE_DELAY_MS 200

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

// Function prototypes
void tetris_input_init(void);
Input_Action tetris_input_get_action(void);
uint8_t tetris_input_is_pressed_up(void);
uint8_t tetris_input_is_pressed_down(void);
uint8_t tetris_input_is_pressed_left(void);
uint8_t tetris_input_is_pressed_right(void);
uint8_t tetris_input_is_sw1_pressed(void);

#endif