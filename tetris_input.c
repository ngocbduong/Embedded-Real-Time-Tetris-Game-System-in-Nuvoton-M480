#include "tetris_input.h"

// External millis counter from main.c (Timer2 interrupt)
extern volatile uint32_t millis;

// External SW1 flag from main.c (PA.0 interrupt)
extern volatile uint8_t switchPressed;

// ============================================================================
// PRIVATE VARIABLES FOR DEBOUNCING
// ============================================================================

static uint32_t last_input_time[4] = {0}; // For UP, DOWN, LEFT, RIGHT
static uint8_t last_button_state[4] = {0, 0, 0, 0}; // Start with "not pressed" state

// Button indices for debouncing array
#define BTN_UP    0
#define BTN_DOWN  1
#define BTN_LEFT  2
#define BTN_RIGHT 3

// ============================================================================
// INITIALIZATION (Uses existing Joystick_Init from main.c)
// ============================================================================

void tetris_input_init(void)
{
    // Joystick pins are already initialized in main.c Joystick_Init()
    // Just reset our debouncing state
    int i;
    for (i = 0; i < 4; i++) {
        last_input_time[i] = 0;
        last_button_state[i] = 0; // Start with "not pressed"
    }
}

// ============================================================================
// RAW PIN READING FUNCTIONS (Based on your main.c pin configuration)
// ============================================================================

// Read UP button - PG.2 (based on your main.c Joystick_Init)
uint8_t tetris_input_is_pressed_up(void)
{
    return !(PG->PIN & (1 << 2)); // Active low (pull-up)
}

// Read DOWN button - PC.10 (based on your main.c Joystick_Init)
uint8_t tetris_input_is_pressed_down(void)
{
    return !(PC->PIN & (1 << 10)); // Active low (pull-up)
}

// Read LEFT button - PC.9 (based on your main.c Joystick_Init)
uint8_t tetris_input_is_pressed_left(void)
{
    return !(PC->PIN & (1 << 9)); // Active low (pull-up)
}

// Read RIGHT button - PG.4 (based on your main.c Joystick_Init)
uint8_t tetris_input_is_pressed_right(void)
{
    return !(PG->PIN & (1 << 4)); // Active low (pull-up)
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

// ============================================================================
// DEBOUNCED INPUT PROCESSING
// ============================================================================

static uint8_t is_button_pressed_debounced(uint8_t button_index, uint8_t current_state)
{
    // Check if enough time has passed since last input
    if ((millis - last_input_time[button_index]) < DEBOUNCE_DELAY_MS) {
        return 0; // Still in debounce period
    }
    
    // Check for falling edge (button press): was not pressed (0) and now pressed (1)
    if (last_button_state[button_index] == 0 && current_state == 1) {
        last_button_state[button_index] = current_state;
        last_input_time[button_index] = millis;
        return 1; // Valid button press
    }
    
    // Update state
    last_button_state[button_index] = current_state;
    return 0;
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
    
    // Check for debounced button presses (priority order)
    
    // UP = ROTATE (highest priority for gameplay)
    if (is_button_pressed_debounced(BTN_UP, up_pressed)) {
        return INPUT_ROTATE;
    }
    
    // LEFT movement
    if (is_button_pressed_debounced(BTN_LEFT, left_pressed)) {
        return INPUT_LEFT;
    }
    
    // RIGHT movement
    if (is_button_pressed_debounced(BTN_RIGHT, right_pressed)) {
        return INPUT_RIGHT;
    }
    
    // DOWN = soft drop (lower priority)
    if (is_button_pressed_debounced(BTN_DOWN, down_pressed)) {
        return INPUT_DOWN;
    }
    
    // No valid input detected
    return INPUT_NONE;
}