#include "tetris_states.h"
#include "NuMicro.h"
#include <stdio.h>

// ============================================================================
// EXTERNAL VARIABLES FROM MAIN.C
// ============================================================================

// Timer flags and counters (from main.c)
extern volatile uint8_t Timer0_flag;
extern volatile uint8_t Timer0_cnt;
extern volatile uint8_t Timer1_flag;
extern volatile uint32_t millis;
extern volatile Game_State current_state;

// ============================================================================
// TIME TRACKING VARIABLES (Reused from Sample project)
// ============================================================================

uint8_t seconds = 0;
uint8_t minutes = 0;
volatile uint8_t timer_running = 0;

// ============================================================================
// PRIVATE STATE VARIABLES
// ============================================================================

static uint8_t initialized_states[7] = {0}; // For each state initialization (including EASTER_EGG_MENU)
static uint32_t last_auto_drop_time = 0;   // For tetromino auto-drop timing

// Easter egg menu variables
static uint8_t easter_egg_menu_option = 0;  // Current menu option (0-2)
static uint8_t special_pieces_enabled = 0;  // Toggle for special pieces
static uint8_t ghost_mode_enabled = 0; // Toggle for ghost mode

// ============================================================================
// INITIALIZATION (Sets up all modules)
// ============================================================================

void tetris_states_init(void)
{
    // Initialize all modules
    tetris_game_init();
    tetris_input_init();
    
    // Initialize time tracking
    seconds = 0;
    minutes = 0;
    timer_running = 0;
    
    // Reset state initializations
    int i;
    for (i = 0; i < 7; i++) {
        initialized_states[i] = 0;
    }
    
    // Set initial state
    current_state = WELCOME;
    
    // Ensure timers are stopped initially
    TIMER0->CTL &= ~(1 << 30);
    TIMER1->CTL &= ~(1 << 30);
}

// ============================================================================
// TIMER AND TIME FUNCTIONS (Reused from Sample project)
// ============================================================================

// Display time - REUSED from Sample/KEIL/gameLogic.c displayTime()
void tetris_states_display_time(void)
{
    if (Timer0_flag == 1)
    {
        Timer0_flag = 0;

        if (timer_running)
        {
            seconds++;
            if (seconds >= 60)
            {
                seconds = 0;
                minutes++;
            }
        }
        
        // Always display the current time, whether running or paused
        tetris_display_time(minutes, seconds);
    }
}

// ============================================================================
// GAME LOOP FUNCTION (Reused from Sample/KEIL/gameLoop.c)
// ============================================================================

void tetris_states_game_loop(void) 
{
    tetris_states_display_time();

    if (current_state == PLAYING) { 
        if (needsRedraw) {
            needsRedraw = 0;
            tetris_game_draw_board();
            
            // Redraw border elements that may have been erased by board drawing
            tetris_display_square_border(0, 0, 32, 24, COLOR_PURPLE, COLOR_BACKGROUND);  // Main border - mauve fill, unified background outline
            tetris_display_square_column(15 * SQUARE_SIZE, 0, 31, COLOR_PURPLE, COLOR_BACKGROUND);  // Vertical separator - mauve fill, unified background outline
            
            tetris_display_score_level(score, level);
            tetris_game_draw_ghost_piece(); // Draw ghost piece before current piece
            tetris_game_draw_tetromino(currentTetromino, COLOR_BACKGROUND);
            tetris_game_draw_next_shape(175, 45, COLOR_BACKGROUND, &nextTetromino);
        }
    } else {
        initialized_states[PLAYING] = 0; // Reset UI when leaving PLAYING state
    }
}

// ============================================================================
// MAIN UPDATE FUNCTION (State Machine Dispatcher)
// ============================================================================

void tetris_states_update(void)
{
    switch(current_state) {
        case WELCOME:
            tetris_states_handle_welcome();
            break;
        case READY:
            tetris_states_handle_ready();
            break;
        case PLAYING:
            tetris_states_handle_playing();
            break;
        case PAUSE:
            tetris_states_handle_pause();
            break;
        case GGWP:
            tetris_states_handle_ggwp();
            break;
        case SCOREBOARD:
            tetris_states_handle_scoreboard();
            break;
        case EASTER_EGG_MENU:
            tetris_states_handle_easter_egg_menu();
            break;
        default:
            current_state = WELCOME; // Fallback to welcome
            break;
    }
}

// ============================================================================
// INDIVIDUAL STATE HANDLERS
// ============================================================================

void tetris_states_handle_welcome(void)
{
    if (!initialized_states[WELCOME]) {
        // Display welcome screen
        tetris_display_picture(0, 0, LCD_W, LCD_H, WelcomeScreen);
        initialized_states[WELCOME] = 1;
        
        // Stop any running timers
        TIMER0->CTL &= ~(1 << 30);
        TIMER1->CTL &= ~(1 << 30);
        timer_running = 0;
    }
    
    // Check for SW1 input to start game
    Input_Action action = tetris_input_get_action();
    if (action == INPUT_SELECT) {
        current_state = READY;
        initialized_states[WELCOME] = 0; // Reset for next time
    }
}

void tetris_states_handle_ready(void)
{
    if (!initialized_states[READY]) {
        // Clear entire screen before drawing
        LCD_BlankArea(0, 0, LCD_W, LCD_H, COLOR_BACKGROUND); // Full background screen
        LCD_PutString(50, 100, (uint8_t *)"Press SW1 to Start", COLOR_WHITE, COLOR_BACKGROUND);
        
        // Reset Konami code detection when entering READY state
        tetris_input_konami_reset();
        
        initialized_states[READY] = 1;
    }
    
    // Update Konami code detection
    // Sequence: UP -> DOWN -> LEFT -> RIGHT -> SW3 (sequential)
    tetris_input_konami_update();
    
    // Debug: Show Konami progress on screen
    uint8_t progress = tetris_input_konami_get_progress();
    if (progress > 0) {
        // Clear progress area and show current progress
        LCD_BlankArea(50, 140, 200, 20, COLOR_BACKGROUND);
        
        // switch(progress) {
        //     case 1: LCD_PutString(50, 140, (uint8_t *)"Konami: UP OK", COLOR_GREEN, COLOR_BACKGROUND); break;
        //     case 2: LCD_PutString(50, 140, (uint8_t *)"Konami: UP DOWN OK", COLOR_GREEN, COLOR_BACKGROUND); break;
        //     case 3: LCD_PutString(50, 140, (uint8_t *)"Konami: UP DOWN LEFT OK", COLOR_GREEN, COLOR_BACKGROUND); break;
        //     case 4: LCD_PutString(50, 140, (uint8_t *)"Konami: UP DOWN LEFT RIGHT OK", COLOR_GREEN, COLOR_BACKGROUND); break;
        //     case 5: LCD_PutString(50, 140, (uint8_t *)"Konami: COMPLETE!", COLOR_YELLOW, COLOR_BACKGROUND); break;
        // }
    } else {
        // Clear progress area when no progress
        LCD_BlankArea(50, 140, 200, 20, COLOR_BACKGROUND);
    }
    
    // Check if Konami code is complete
    if (tetris_input_konami_complete()) {
        // Reset the Konami code immediately so it can be used again later
        tetris_input_konami_reset();
        
        current_state = EASTER_EGG_MENU;
        initialized_states[READY] = 0;
        return;
    }
    
    // Check for SW1 to start the game (only check SW1, don't process other inputs)
    if (tetris_input_is_sw1_pressed()) {
        // Initialize game for new session
        tetris_game_init();
        
        // Reset time
        seconds = 0;
        minutes = 0;
        
        // Transition to PLAYING
        current_state = PLAYING;
        initialized_states[READY] = 0;
    }
}

void tetris_states_handle_playing(void)
{
    if (!initialized_states[PLAYING]) {
        // Start game timers
        TIMER0->CTL |= (1 << 30);  // Start Timer0 (1 second counter)
        TIMER1->CTL |= (1 << 30);  // Start Timer1 (auto-drop timer)
        timer_running = 1;
        
        // Set initial auto-drop speed
        tetris_game_timer1_set_interval_by_level(level);
        
        // Draw the game border immediately when entering PLAYING state
        tetris_display_border(); // Draw game UI once
        
        // Show "PLAY" status
        tetris_display_game_status(1); // 1 = playing
        
        // Ensure time is displayed immediately when starting
        tetris_display_time(minutes, seconds);
        
        // Force an immediate redraw to ensure all game elements are visible
        needsRedraw = 1;
        
        initialized_states[PLAYING] = 1;
    }
    
    // Run the main game loop (drawing, updates)
    tetris_states_game_loop();
    
    // Handle Timer1 auto-drop (reused from Sample project TMR1_IRQHandler logic)
    if (Timer1_flag) {
        Timer1_flag = 0;
        tetris_game_erase_ghost_piece(); // Erase ghost before auto-drop
        tetris_game_move_down();
        tetris_game_draw_ghost_piece(); // Draw new ghost position
        needsRedraw = 1;
    }
    
    // Process user input (single press only)
    Input_Action action = tetris_input_get_action();
    switch(action) {
        case INPUT_LEFT:
            tetris_game_erase_ghost_piece(); // Erase old ghost position
            tetris_game_move_left();
            tetris_game_draw_ghost_piece(); // Draw new ghost position
            break;
        case INPUT_RIGHT:
            tetris_game_erase_ghost_piece(); // Erase old ghost position
            tetris_game_move_right();
            tetris_game_draw_ghost_piece(); // Draw new ghost position
            break;
        case INPUT_DOWN:
            tetris_game_erase_ghost_piece(); // Erase ghost before hard drop
            tetris_game_hard_drop(); // Hard drop like in Sample project
            break;
        case INPUT_ROTATE:
            tetris_game_erase_ghost_piece(); // Erase old ghost position
            tetris_game_rotate_clockwise(&currentTetromino);
            tetris_game_draw_ghost_piece(); // Draw new ghost position
            needsRedraw = 1;
            break;
        case INPUT_PAUSE:
            current_state = PAUSE;
            initialized_states[PLAYING] = 0;
            break;
        case INPUT_RESTART:
            current_state = READY; // Restart game
            initialized_states[PLAYING] = 0;
            break;
        case INPUT_SELECT:
            // SW1 acts as pause/resume in PLAYING state
            current_state = PAUSE;
            initialized_states[PLAYING] = 0;
            break;
        default:
            break;
    }
    
    // Check for game over (this would be set by tetris_game_move_down)
    // The game over logic is handled within tetris_game module
    // but we need to detect when it transitions to GGWP state
    if (current_state != PLAYING) { // If game changed state due to game over
        initialized_states[PLAYING] = 0;
    }
}

void tetris_states_handle_pause(void)
{
    if (!initialized_states[PAUSE]) {
        // Stop timers
        TIMER0->CTL &= ~(1 << 30);
        TIMER1->CTL &= ~(1 << 30);
        timer_running = 0;
        
        // Show "PAUSE" status
        tetris_display_game_status(0); // 0 = paused
        
        // Ensure time remains visible during pause
        tetris_display_time(minutes, seconds);
        
        // Display pause message (centered on LCD - 240x320 screen)
        // Create a prominent message box in the center (wider for better fit)
        LCD_BlankArea(30, 135, 180, 70, COLOR_BACKGROUND); // Background box (180px wide)
        LCD_BlankArea(32, 137, 176, 66, COLOR_OVERLAY0); // Border effect (inner)
        LCD_BlankArea(34, 139, 172, 62, COLOR_BACKGROUND); // Main background (172px wide)
        
        // Center the pause messages more precisely
        // "PAUSED" = 6 chars * 8px = 48px, center in 172px = (172-48)/2 + 34 = 96px
        LCD_PutString(96, 155, (uint8_t *)"PAUSED", COLOR_WHITE, COLOR_BACKGROUND);
        // "SW1 to resume" = 13 chars * 8px = 104px, center = (172-104)/2 + 34 = 68px
        LCD_PutString(68, 175, (uint8_t *)"SW1 to resume", COLOR_WHITE, COLOR_BACKGROUND);
        
        initialized_states[PAUSE] = 1;
    }
    
    // Check for SW1 input to resume
    Input_Action action = tetris_input_get_action();
    if (action == INPUT_SELECT) {
        // Clear the pause message by redrawing the game area
        tetris_display_border(); // Redraw the entire game UI
        needsRedraw = 1;         // Force redraw of game elements
        
        // Show "PLAY" status when resuming
        tetris_display_game_status(1); // 1 = playing
        
        // Redraw the current time to ensure it's visible after border redraw
        tetris_display_time(minutes, seconds);
        
        // Resume timers
        TIMER0->CTL |= (1 << 30);
        TIMER1->CTL |= (1 << 30);
        timer_running = 1;
        
        current_state = PLAYING;
        initialized_states[PAUSE] = 0;
        // Don't reset PLAYING initialization - we want to keep the game state
    }
}

void tetris_states_handle_ggwp(void)
{
    if (!initialized_states[GGWP]) {
        // Stop all timers
        TIMER0->CTL &= ~(1 << 30);
        TIMER1->CTL &= ~(1 << 30);
        timer_running = 0;
        
        // Display game over screen (like Sample project)
        LCD_BlankArea(0, 0, LCD_W, LCD_H, COLOR_BACKGROUND);
        LCD_PutString(50, 100, (uint8_t *)"GAME OVER - Press SW1", COLOR_WHITE, COLOR_BACKGROUND);
        
        initialized_states[GGWP] = 1;
    }
    
    // Check for SW1 input to transition to high scores
    Input_Action action = tetris_input_get_action();
    if (action == INPUT_SELECT) {
        // Save high score first
        tetris_game_save_high_score(score);
        
        // Transition to SCOREBOARD to show top 5 scores
        current_state = SCOREBOARD;
        initialized_states[GGWP] = 0;
    }
}

void tetris_states_handle_scoreboard(void)
{
    if (!initialized_states[SCOREBOARD]) {
        // Clear screen fully before showing high scores (like Sample project)
        LCD_BlankArea(0, 0, LCD_W, LCD_H, COLOR_BACKGROUND);
        tetris_game_display_high_scores(); // Show top 5 scores
        LCD_PutString(30, 200, (uint8_t *)"Press SW1 to return", COLOR_WHITE, COLOR_BACKGROUND);
        
        initialized_states[SCOREBOARD] = 1;
    }
    
    // Check for SW1 input to return to welcome (like Sample project)
    Input_Action action = tetris_input_get_action();
    if (action == INPUT_SELECT) {
        // Clear screen again before returning to READY_SCREEN (like Sample project)
        LCD_BlankArea(0, 0, LCD_W, LCD_H, C_BLACK);
        current_state = READY; // Go to READY like Sample project (READY_SCREEN)
        initialized_states[SCOREBOARD] = 0;
    }
}

void tetris_states_handle_easter_egg_menu(void)
{
    if (!initialized_states[EASTER_EGG_MENU]) {
        // Clear screen and display menu
        LCD_BlankArea(0, 0, LCD_W, LCD_H, COLOR_BACKGROUND);
        
        // Display menu title
        LCD_PutString(60, 40, (uint8_t *)"EASTER EGG MENU", COLOR_YELLOW, COLOR_BACKGROUND);
        
        // Reset menu option and force a redraw
        easter_egg_menu_option = 0;
        tetris_states_draw_easter_egg_menu();
        
        initialized_states[EASTER_EGG_MENU] = 1;
    }
    
    // Handle menu navigation
    Input_Action action = tetris_input_get_action();
    switch(action) {
        case INPUT_ROTATE: // UP button - move up in menu
            if (easter_egg_menu_option > 0) {
                easter_egg_menu_option--;
                tetris_states_draw_easter_egg_menu();
            }
            break;
            
        case INPUT_DOWN: // DOWN button - move down in menu
            if (easter_egg_menu_option < 2) {
                easter_egg_menu_option++;
                tetris_states_draw_easter_egg_menu();
            }
            break;
            
        case INPUT_LEFT: // LEFT button - toggle option off
        case INPUT_RIGHT: // RIGHT button - toggle option on
            if (easter_egg_menu_option == 0) {
                // Toggle special pieces
                special_pieces_enabled = (action == INPUT_RIGHT) ? 1 : 0;
                tetris_states_draw_easter_egg_menu();
            } else if (easter_egg_menu_option == 1) {
                // Toggle ghost mode
                ghost_mode_enabled = (action == INPUT_RIGHT) ? 1 : 0;
                tetris_states_draw_easter_egg_menu();
            }
            break;
            
        case INPUT_SELECT: // SW1 - confirm and exit
            if (easter_egg_menu_option == 2) {
                // Reset Konami code so it can be used again
                tetris_input_konami_reset();
                
                // Exit back to READY
                current_state = READY;
                initialized_states[EASTER_EGG_MENU] = 0;
            }
            break;
            
        default:
            break;
    }
}

// Helper function to draw the easter egg menu
void tetris_states_draw_easter_egg_menu(void)
{
    // Clear menu area (reduced for 3 options)
    LCD_BlankArea(20, 80, 200, 160, COLOR_BACKGROUND);
    
    // Menu option 0: Special Pieces
    if (easter_egg_menu_option == 0) {
        LCD_PutString(25, 90, (uint8_t *)">", COLOR_WHITE, COLOR_BACKGROUND);
    }
    LCD_PutString(40, 90, (uint8_t *)"Special Pieces:", COLOR_WHITE, COLOR_BACKGROUND);
    if (special_pieces_enabled) {
        LCD_PutString(180, 90, (uint8_t *)"ON", COLOR_GREEN, COLOR_BACKGROUND);
    } else {
        LCD_PutString(180, 90, (uint8_t *)"OFF", COLOR_RED, COLOR_BACKGROUND);
    }
    
    // Menu option 1: Ghost Mode (moved up from option 2)
    if (easter_egg_menu_option == 1) {
        LCD_PutString(25, 110, (uint8_t *)">", COLOR_WHITE, COLOR_BACKGROUND);
    }
    LCD_PutString(40, 110, (uint8_t *)"Ghost Mode:", COLOR_WHITE, COLOR_BACKGROUND);
    if (ghost_mode_enabled) {
        LCD_PutString(180, 110, (uint8_t *)"ON", COLOR_GREEN, COLOR_BACKGROUND);
    } else {
        LCD_PutString(180, 110, (uint8_t *)"OFF", COLOR_RED, COLOR_BACKGROUND);
    }
    
    // Menu option 2: Confirm and Exit (moved up from option 3)
    if (easter_egg_menu_option == 2) {
        LCD_PutString(25, 130, (uint8_t *)">", COLOR_WHITE, COLOR_BACKGROUND);
    }
    LCD_PutString(40, 130, (uint8_t *)"Confirm & Exit", COLOR_WHITE, COLOR_BACKGROUND);
    
    // Instructions (moved up to accommodate removed option)
    LCD_PutString(30, 160, (uint8_t *)"Up/Down: Navigate", COLOR_CYAN, COLOR_BACKGROUND);
    LCD_PutString(30, 180, (uint8_t *)"Left/Right: Toggle", COLOR_CYAN, COLOR_BACKGROUND);
    LCD_PutString(30, 200, (uint8_t *)"SW1: Select", COLOR_CYAN, COLOR_BACKGROUND);
}

// ============================================================================
// EASTER EGG SETTINGS GETTER FUNCTIONS
// ============================================================================

uint8_t tetris_states_get_special_pieces_enabled(void)
{
    return special_pieces_enabled;
}

uint8_t tetris_states_get_ghost_mode_enabled(void)
{
    return ghost_mode_enabled;
}
