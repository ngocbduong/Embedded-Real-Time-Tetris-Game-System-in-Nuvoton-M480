#include "tetris_input.h"

// External millis counter from main.c (Timer2 interrupt)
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

// ============================================================================
// PRIVATE VARIABLES FOR DEBOUNCING (NO LONGER NEEDED - ALL BUTTONS USE INTERRUPTS)
// ============================================================================

// All buttons now use interrupt-based input with hardware debouncing
// Software debouncing arrays removed

// ============================================================================
// KONAMI CODE DETECTION VARIABLES
// ============================================================================

static Konami_State konami_state = KONAMI_EXPECTING_UP;
static uint32_t konami_last_input_time = 0;
static uint8_t konami_completed = 0;

#define KONAMI_TIMEOUT_MS 10000  // 10 seconds timeout for entire sequence

// ============================================================================
// INITIALIZATION (Uses existing Joystick_Init from main.c)
// ============================================================================

void tetris_input_init(void)
{
    // All joystick pins are now configured as interrupts in main.c
    // No debouncing arrays needed - all buttons use interrupt-based input
    // Reset Konami code detection
    tetris_input_konami_reset();
}

// ============================================================================
// RAW PIN READING FUNCTIONS (Based on your main.c pin configuration)
// ============================================================================

// Read UP button - PG.2 (interrupt-driven, flag-based)
uint8_t tetris_input_is_pressed_up(void)
{
    if (upPressed) {
        upPressed = 0; // Clear the flag
        return 1;
    }
    return 0;
}

// Read DOWN button - PC.10 (interrupt-driven, flag-based)
uint8_t tetris_input_is_pressed_down(void)
{
    if (downPressed) {
        downPressed = 0; // Clear the flag
        return 1;
    }
    return 0;
}

// Read LEFT button - PC.9 (interrupt-driven, flag-based)
uint8_t tetris_input_is_pressed_left(void)
{
    if (leftPressed) {
        leftPressed = 0; // Clear the flag
        return 1;
    }
    return 0;
}

// Read RIGHT button - PG.4 (interrupt-driven, flag-based)
uint8_t tetris_input_is_pressed_right(void)
{
    if (rightPressed) {
        rightPressed = 0; // Clear the flag
        return 1;
    }
    return 0;
}

// Read SW1 button - PA.0 (interrupt-driven, flag-based)
uint8_t tetris_input_is_sw1_pressed(void)
{
    if (switchPressed) {
        switchPressed = 0; // Clear the flag
        return 1;
    }
    return 0;
}

// Read SW3 button - PF.11 (interrupt-driven, flag-based)
uint8_t tetris_input_is_sw3_pressed(void)
{
    if (switch3Pressed) {
        switch3Pressed = 0; // Clear the flag
        return 1;
    }
    return 0;
}

// ============================================================================
// DEBOUNCED INPUT PROCESSING (NO LONGER NEEDED - ALL BUTTONS USE INTERRUPTS)
// ============================================================================

// All buttons now use interrupt-based input with hardware debouncing
// Software debouncing function removed

// ============================================================================
// KONAMI CODE DETECTION FUNCTIONS
// ============================================================================

void tetris_input_konami_reset(void)
{
    konami_state = KONAMI_EXPECTING_UP;
    konami_last_input_time = millis;
    konami_completed = 0;
}

uint8_t tetris_input_konami_complete(void)
{
    return konami_completed;
}

uint8_t tetris_input_konami_get_progress(void)
{
    // Return current progress (0-5): 0=waiting for UP, 1=got UP, 2=got DOWN, 3=got LEFT, 4=got RIGHT, 5=complete
    switch (konami_state) {
        case KONAMI_EXPECTING_UP:    return 0;
        case KONAMI_EXPECTING_DOWN:  return 1;
        case KONAMI_EXPECTING_LEFT:  return 2;
        case KONAMI_EXPECTING_RIGHT: return 3;
        case KONAMI_EXPECTING_SW3:   return 4;
        case KONAMI_COMPLETE:        return 5;
        default:                     return 0;
    }
}

void tetris_input_konami_update(void)
{
    // If already completed, don't process more inputs
    if (konami_completed) {
        return;
    }
    
    // Check for timeout
    if ((millis - konami_last_input_time) > KONAMI_TIMEOUT_MS) {
        tetris_input_konami_reset();
        return;
    }
    
    // Sequential Konami sequence: UP -> DOWN -> LEFT -> RIGHT -> SW3
    uint8_t input_detected = 0;
    
    switch (konami_state) {
        case KONAMI_EXPECTING_UP:
            if (upPressed) {
                upPressed = 0; // Clear the flag
                konami_state = KONAMI_EXPECTING_DOWN;
                input_detected = 1;
            }
            break;
            
        case KONAMI_EXPECTING_DOWN:
            if (downPressed) {
                downPressed = 0; // Clear the flag
                konami_state = KONAMI_EXPECTING_LEFT;
                input_detected = 1;
            }
            break;
            
        case KONAMI_EXPECTING_LEFT:
            if (leftPressed) {
                leftPressed = 0; // Clear the flag
                konami_state = KONAMI_EXPECTING_RIGHT;
                input_detected = 1;
            }
            break;
            
        case KONAMI_EXPECTING_RIGHT:
            if (rightPressed) {
                rightPressed = 0; // Clear the flag
                konami_state = KONAMI_EXPECTING_SW3;
                input_detected = 1;
            }
            break;
            
        case KONAMI_EXPECTING_SW3:
            if (switch3Pressed) {
                switch3Pressed = 0; // Clear the flag
                konami_state = KONAMI_COMPLETE;
                konami_completed = 1;
                input_detected = 1;
            }
            break;
            
        default:
            tetris_input_konami_reset();
            break;
    }
    
    // Update timestamp if we detected valid input
    if (input_detected) {
        konami_last_input_time = millis;
    }
    
    // Reset if wrong button pressed (check for any other button press)
    if (!input_detected) {
        // Check if any button was pressed that's not expected
        if (upPressed || downPressed || leftPressed || rightPressed || switch3Pressed) {
            tetris_input_konami_reset();
        }
    }
}

// ============================================================================
// MAIN INPUT FUNCTION (Public API)
// ============================================================================

Input_Action tetris_input_get_action(void)
{
    // Check SW1 first (highest priority for menu navigation)
    if (tetris_input_is_sw1_pressed()) {
        return INPUT_SELECT;
    }
    
    // Read current button states
    uint8_t up_pressed = tetris_input_is_pressed_up();
    uint8_t down_pressed = tetris_input_is_pressed_down();
    uint8_t left_pressed = tetris_input_is_pressed_left();
    uint8_t right_pressed = tetris_input_is_pressed_right();
    
    // Check for button presses (priority order) - all now interrupt-based
    
    // UP = ROTATE (highest priority for gameplay) - interrupt-based
    if (up_pressed) {
        return INPUT_ROTATE;
    }
    
    // LEFT movement - interrupt-based
    if (left_pressed) {
        return INPUT_LEFT;
    }
    
    // RIGHT movement - interrupt-based
    if (right_pressed) {
        return INPUT_RIGHT;
    }
    
    // DOWN = soft drop - interrupt-based
    if (down_pressed) {
        return INPUT_DOWN;
    }
    
    // No valid input detected
    return INPUT_NONE;
}

Input_Action tetris_input_get_action_with_mode(uint8_t continuous_mode_enabled)
{
    // Continuous mode is no longer supported with interrupt-based input
    // Parameter kept for compatibility, but always uses single-press mode
    return tetris_input_get_action();
}