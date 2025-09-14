#include "tetris_input.h"

// External millis counter from main.c (Timer2 interrupt)
extern volatile uint32_t millis;

// External SW1 flag from main.c (PA.0 interrupt)
extern volatile uint8_t switchPressed;

// ============================================================================
// PRIVATE VARIABLES FOR DEBOUNCING
// ============================================================================

static uint32_t last_input_time[6] = {0}; // For UP, DOWN, LEFT, RIGHT, SW2, SW3
static uint8_t last_button_state[6] = {0, 0, 0, 0, 0, 0}; // Start with "not pressed" state

// Button indices for debouncing array
#define BTN_UP     0
#define BTN_DOWN   1
#define BTN_LEFT   2
#define BTN_RIGHT  3
#define BTN_SW2    4
#define BTN_SW3    5

// ============================================================================
// KONAMI CODE DETECTION VARIABLES
// ============================================================================

static Konami_State konami_state = KONAMI_EXPECTING_UP1;
static uint32_t konami_last_input_time = 0;
static uint8_t konami_completed = 0;

#define KONAMI_TIMEOUT_MS 5000  // 5 seconds timeout for sequence

// ============================================================================
// CONTINUOUS MOVEMENT DETECTION VARIABLES
// ============================================================================

static uint32_t continuous_start_time[3] = {0}; // For LEFT, RIGHT, DOWN
static uint8_t continuous_active[3] = {0};       // Track if continuous movement is active

#define CONTINUOUS_LEFT  0
#define CONTINUOUS_RIGHT 1
#define CONTINUOUS_DOWN  2

#define CONTINUOUS_INITIAL_DELAY_MS 300  // Initial delay before continuous movement starts
#define CONTINUOUS_REPEAT_DELAY_MS 100   // Delay between continuous movements

// ============================================================================
// INITIALIZATION (Uses existing Joystick_Init from main.c)
// ============================================================================

void tetris_input_init(void)
{
    // Joystick pins are already initialized in main.c Joystick_Init()
    // Just reset our debouncing state
    int i;
    for (i = 0; i < 6; i++) {
        last_input_time[i] = 0;
        last_button_state[i] = 0; // Start with "not pressed"
    }
    
    // Reset Konami code detection
    tetris_input_konami_reset();
    
    // Reset continuous movement
    for (i = 0; i < 3; i++) {
        continuous_start_time[i] = 0;
        continuous_active[i] = 0;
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

// Read SW2 button - PG.15 (active low with pull-up)
uint8_t tetris_input_is_sw2_pressed(void)
{
    return !(PG->PIN & (1 << 15)); // Active low (pull-up)
}

// Read SW3 button - PF.11 (active low with pull-up)
uint8_t tetris_input_is_sw3_pressed(void)
{
    return !(PF->PIN & (1 << 11)); // Active low (pull-up)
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
// KONAMI CODE DETECTION FUNCTIONS
// ============================================================================

void tetris_input_konami_reset(void)
{
    konami_state = KONAMI_EXPECTING_UP1;
    konami_last_input_time = millis;
    konami_completed = 0;
}

uint8_t tetris_input_konami_complete(void)
{
    return konami_completed;
}

void tetris_input_konami_update(void)
{
    // Check for timeout - extend timeout for easier testing
    if ((millis - konami_last_input_time) > 10000) { // 10 seconds instead of 5
        tetris_input_konami_reset();
        return;
    }
    
    // Read current button states
    uint8_t up_pressed = tetris_input_is_pressed_up();
    uint8_t down_pressed = tetris_input_is_pressed_down();
    uint8_t left_pressed = tetris_input_is_pressed_left();
    uint8_t right_pressed = tetris_input_is_pressed_right();
    uint8_t sw2_pressed = tetris_input_is_sw2_pressed();
    
    // Simplified: just detect SW2 press to trigger easter egg for now
    if (is_button_pressed_debounced(BTN_SW2, sw2_pressed)) {
        konami_state = KONAMI_COMPLETE;
        konami_completed = 1;
        konami_last_input_time = millis;
        return;
    }
    
    // Check for sequence progression (original logic commented out for now)
    /*
    switch(konami_state) {
        case KONAMI_EXPECTING_UP1:
            if (is_button_pressed_debounced(BTN_UP, up_pressed)) {
                konami_state = KONAMI_EXPECTING_UP2;
                konami_last_input_time = millis;
            } else if (is_button_pressed_debounced(BTN_DOWN, down_pressed) || 
                      is_button_pressed_debounced(BTN_LEFT, left_pressed) || 
                      is_button_pressed_debounced(BTN_RIGHT, right_pressed) ||
                      is_button_pressed_debounced(BTN_SW2, sw2_pressed)) {
                tetris_input_konami_reset(); // Wrong input, reset
            }
            break;
            
        // ... rest of states
    }
    */
}

// ============================================================================
// CONTINUOUS MOVEMENT DETECTION FUNCTIONS
// ============================================================================

uint8_t tetris_input_is_held_left(void)
{
    return tetris_input_is_pressed_left();
}

uint8_t tetris_input_is_held_right(void)
{
    return tetris_input_is_pressed_right();
}

uint8_t tetris_input_is_held_down(void)
{
    return tetris_input_is_pressed_down();
}

// Helper function to handle continuous movement timing
static uint8_t check_continuous_movement(uint8_t direction, uint8_t is_pressed)
{
    if (is_pressed) {
        if (!continuous_active[direction]) {
            // Start continuous movement
            continuous_start_time[direction] = millis;
            continuous_active[direction] = 1;
            return 1; // First press
        } else {
            // Check if enough time has passed for repeat
            uint32_t elapsed = millis - continuous_start_time[direction];
            if (elapsed >= CONTINUOUS_INITIAL_DELAY_MS) {
                // Reset timer for next repeat
                continuous_start_time[direction] = millis - CONTINUOUS_INITIAL_DELAY_MS + CONTINUOUS_REPEAT_DELAY_MS;
                return 1; // Continuous movement
            }
        }
    } else {
        // Button released, stop continuous movement
        continuous_active[direction] = 0;
    }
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

Input_Action tetris_input_get_action_with_mode(uint8_t continuous_mode_enabled)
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
    
    // UP = ROTATE (always single press, no continuous mode)
    if (is_button_pressed_debounced(BTN_UP, up_pressed)) {
        return INPUT_ROTATE;
    }
    
    if (continuous_mode_enabled) {
        // Continuous movement mode for LEFT and RIGHT only
        if (check_continuous_movement(CONTINUOUS_LEFT, left_pressed)) {
            return INPUT_LEFT_CONTINUOUS;
        }
        
        if (check_continuous_movement(CONTINUOUS_RIGHT, right_pressed)) {
            return INPUT_RIGHT_CONTINUOUS;
        }
        
        // DOWN always uses single press mode (no continuous)
        if (is_button_pressed_debounced(BTN_DOWN, down_pressed)) {
            return INPUT_DOWN;
        }
    } else {
        // Single press mode (original behavior)
        if (is_button_pressed_debounced(BTN_LEFT, left_pressed)) {
            return INPUT_LEFT;
        }
        
        if (is_button_pressed_debounced(BTN_RIGHT, right_pressed)) {
            return INPUT_RIGHT;
        }
        
        if (is_button_pressed_debounced(BTN_DOWN, down_pressed)) {
            return INPUT_DOWN;
        }
    }
    
    // No valid input detected
    return INPUT_NONE;
}