/**************************************************************************/ /**
 * @file     tetris_states.c
 * @brief    Tetris Game State Management System Implementation
 * @version  2.0.0
 * @date     2024
 * @author   Enhanced from Original Implementation
 *
 * @details  This module implements a comprehensive finite state machine for
 *           managing all aspects of the Tetris game lifecycle, from initial
 *           welcome screen through gameplay to score display. The system
 *           provides deterministic state transitions, robust input handling,
 *           and seamless integration with hardware timers for real-time
 *           gameplay management.
 *
 * @par State Machine Architecture:
 * - Six distinct game states with well-defined transitions
 * - Initialization-on-demand pattern for optimal memory usage
 * - Hardware timer integration for precise timing control
 * - Input-driven state transitions with validation
 *
 * @par Performance Characteristics:
 * - O(1) state transition processing with direct dispatch
 * - Minimal memory footprint with static state management
 * - Real-time responsiveness via interrupt-driven timers
 * - Deterministic behavior for competitive gameplay
 *
 * @par Hardware Integration:
 * - Timer0: 1-second precision for game time tracking
 * - Timer1: Variable interval for tetromino auto-drop timing
 * - Interrupt-driven input processing for immediate response
 * - LCD display management with optimized redraw strategies
 *
 * @copyright Enhanced implementation for embedded Tetris game
 ******************************************************************************/

#include "tetris_states.h"
#include "NuMicro.h"
#include <stdio.h>

/*==============================================================================
 * EXTERNAL HARDWARE ABSTRACTION LAYER INTERFACES
 *
 * @note These external variables provide the interface to hardware interrupt
 *       service routines and timing systems implemented in main.c. The
 *       state management system relies on these hardware abstractions for
 *       real-time operation and precise timing control.
 *============================================================================*/

// Timer flags and counters (from main.c)
extern volatile uint8_t Timer0_flag;
extern volatile uint8_t Timer0_cnt;
extern volatile uint8_t Timer1_flag;
extern volatile uint32_t millis;
extern volatile Game_State current_state;

// External spawn delay variables from tetris_game.c
extern volatile uint8_t spawn_pending;
extern volatile uint32_t spawn_release_time;

// External game functions from tetris_game.c
extern void tetris_game_promote_next_shape(void);
extern void tetris_game_erase_next_shape(int x, int y, uint16_t borderColor, Tetromino* nextTetromino);
extern void tetris_game_draw_next_shape(int x, int y, uint16_t borderColor, Tetromino* nextTetromino);
extern Tetromino tetris_game_create_tetromino(int shapeIndex, uint16_t pixelX, uint16_t pixelY, uint16_t color);
extern uint16_t tetris_game_get_shape_color(int shapeIndex);
extern int tetris_game_check_collision(Tetromino *t);

// External game state variables from tetris_game.c
extern Tetromino nextTetromino;
extern Tetromino currentTetromino;
extern int currentShapeIndex;
extern int currentX, currentY;

/*==============================================================================
 * GAME MODE CONFIGURATION VARIABLES
 *
 * @note Static variables managing game mode selection and configuration.
 *       These variables control gameplay behavior and difficulty settings
 *       selected by the player during the ready state.
 *============================================================================*/
static uint8_t game_mode_option = 0; // Current menu option (0=Normal, 1=Easy)
static uint8_t easy_mode_enabled = 0; // Toggle for easy mode


/*==============================================================================
 * TIME TRACKING SYSTEM VARIABLES
 *
 * @note Time management variables reused from sample project implementation
 *       for consistency and proven reliability. Provides comprehensive time
 *       tracking for gameplay sessions and performance measurement.
 *============================================================================*/
uint8_t seconds = 0;
uint8_t minutes = 0;
volatile uint8_t timer_running = 0;

/*==============================================================================
 * PRIVATE STATE MANAGEMENT VARIABLES
 *
 * @note Internal state tracking variables for initialization management
 *       and timing control. These variables ensure proper state initialization
 *       and prevent redundant operations during state transitions.
 *============================================================================*/

static uint8_t initialized_states[6] = {0}; // For each state initialization
static uint32_t last_auto_drop_time = 0; // For tetromino auto-drop timing

/*==============================================================================
 * SYSTEM INITIALIZATION AND SETUP
 *
 * @note Master initialization function that coordinates setup of all
 *       subsystems required for state management operation. Ensures
 *       proper initialization order and system readiness.
 *============================================================================*/

/**************************************************************************/ /**
 * @brief    Initialize complete Tetris state management system
 * @details  Performs comprehensive initialization of all subsystems required
 *           for state management operation. Coordinates initialization order
 *           to ensure proper dependencies and system readiness for operation.
 *
 * @par Initialization Sequence:
 * 1. Initialize core game logic subsystem
 * 2. Initialize input management subsystem
 * 3. Reset time tracking variables to initial state
 * 4. Clear all state initialization flags
 * 5. Set initial system state to WELCOME
 * 6. Ensure hardware timers are in known stopped state
 *
 * @par Subsystem Dependencies:
 * - tetris_game_init(): Core game logic and data structures
 * - tetris_input_init(): Input management and interrupt setup
 * - Hardware timer configuration must be completed in main.c
 * - LCD display system must be initialized before calling
 *
 * @par Post-Initialization State:
 * - System ready for state machine operation
 * - All timers stopped and ready for controlled startup
 * - Input system active and responsive
 * - Display system ready for state-specific rendering
 ******************************************************************************/
void tetris_states_init(void) {
    // Initialize all modules
    tetris_game_init();
    tetris_input_init();

    // Initialize time tracking
    seconds = 0;
    minutes = 0;
    timer_running = 0;

    // Reset state initializations
    int i;
    for (i = 0; i < 6; i++) {
        initialized_states[i] = 0;
    }

    // Set initial state
    current_state = WELCOME;

    // Ensure timers are stopped initially
    TIMER0->CTL &= ~(1 << 30);
    TIMER1->CTL &= ~(1 << 30);
}

/*==============================================================================
 * TIME TRACKING AND DISPLAY MANAGEMENT
 *
 * @note Time management functions reused from sample project for proven
 *       reliability and consistency. Provides real-time game session
 *       timing with pause/resume capability and display integration.
 *============================================================================*/


/**************************************************************************/ /**
 * @brief    Process timer interrupts and update game time display
 * @details  Processes Timer0 interrupt flags and updates game session timing
 *           when timer is active. Provides real-time time tracking with
 *           automatic display updates and proper minute/second rollover.
 *
 * @par Processing Sequence:
 * 1. Check Timer0 interrupt flag status
 * 2. Clear flag to acknowledge interrupt processing
 * 3. Update time counters if timer is running
 * 4. Handle minute rollover when seconds reach 60
 * 5. Update display with current time regardless of running state
 *
 * @par Timing Behavior:
 * - Updates every second when timer_running flag is set
 * - Maintains display accuracy during pause operations
 * - Automatic rollover from 59 seconds to next minute
 * - Continuous display updates for visual consistency
 *
 * @par Display Integration:
 * - Always updates display to show current time
 * - Maintains visual consistency during pause states
 * - Integrates with tetris_display_time() for formatted output
 *
 * @note Function reused from Sample/KEIL/gameLogic.c displayTime()
 *       for proven reliability and consistent behavior.
 ******************************************************************************/
void tetris_states_display_time(void) {
    if (Timer0_flag == 1) {
        Timer0_flag = 0;

        if (timer_running) {
            seconds++;
            if (seconds >= 60) {
                seconds = 0;
                minutes++;
            }
        }

        // Always display the current time, whether running or paused
        tetris_display_time(minutes, seconds);
    }
}

/*==============================================================================
 * MAIN GAME LOOP PROCESSING
 *
 * @note Core game loop function reused from sample project implementation
 *       for consistent behavior and proven reliability. Handles continuous
 *       game state updates and display management during active gameplay.
 *============================================================================*/

/**************************************************************************/ /**
 * @brief    Execute main game loop processing and display updates
 * @details  Implements the core game loop processing including time display
 *           updates and game board rendering during active gameplay. Provides
 *           optimized redraw logic to minimize display updates while
 *           maintaining visual accuracy and responsiveness.
 *
 * @par Processing Sequence:
 * 1. Update time display via timer interrupt processing
 * 2. Check if currently in PLAYING state
 * 3. Process redraw requests with full game board update
 * 4. Restore UI elements that may be overwritten by board drawing
 * 5. Update score, level, and next piece displays
 * 6. Render ghost piece and current tetromino
 * 7. Reset PLAYING state initialization when leaving state
 *
 * @par Redraw Optimization:
 * - Only processes redraws when needsRedraw flag is set
 * - Clears flag after processing to prevent redundant updates
 * - Restores border elements after board drawing operations
 * - Maintains visual consistency across all display elements
 *
 * @par Display Layer Management:
 * - Game board rendered first as background layer
 * - UI borders and separators restored after board updates
 * - Score and level information updated for current values
 * - Ghost piece rendered before current piece for proper layering
 * - Next piece preview updated with current next tetromino
 *
 * @note Function reused from Sample/KEIL/gameLoop.c for proven
 *       reliability and consistent visual behavior.
 ******************************************************************************/
void tetris_states_game_loop(void) {
    tetris_states_display_time();

    if (current_state == PLAYING) {
        if (needsRedraw) {
            needsRedraw = 0;
            tetris_game_draw_board();

            // Redraw border elements that may have been erased by board drawing
            tetris_display_square_border(0, 0, 32, 24, COLOR_PURPLE, COLOR_BACKGROUND);
            // Main border - mauve fill, unified background outline
            tetris_display_square_column(15 * SQUARE_SIZE, 0, 31, COLOR_PURPLE, COLOR_BACKGROUND);
            // Vertical separator - mauve fill, unified background outline

            tetris_display_score_level(score, level);

            // Update high score display during gameplay
            uint32_t currentHighScore = tetris_game_get_highest_score();
            if (score > currentHighScore) {
                // Current score is higher - show it as the new high score
                tetris_display_high_score(score);
            } else {
                // Show the stored high score
                tetris_display_high_score(currentHighScore);
            }
            if (!spawn_pending){
                tetris_game_draw_ghost_piece(); // Draw ghost piece before current piece
                tetris_game_draw_tetromino(currentTetromino, COLOR_BACKGROUND);
                tetris_game_draw_next_shape(175, 45, COLOR_BACKGROUND, &nextTetromino);
            }

        }
    } else {
        initialized_states[PLAYING] = 0; // Reset UI when leaving PLAYING state
    }
}

/*==============================================================================
 * STATE MACHINE DISPATCHER
 *
 * @note Central state machine dispatcher that routes processing to
 *       appropriate state handlers based on current system state.
 *       Provides centralized state management with fallback handling.
 *============================================================================*/

/**************************************************************************/ /**
  * @brief    Main state machine dispatcher and update coordinator
  * @details  Central dispatcher function that routes processing to the
  *           appropriate state handler based on the current system state.
  *           Implements a clean switch-based dispatch pattern with fallback
  *           handling for robust state management.
  *
  * @par Dispatch Pattern:
  * - Direct switch-based routing for O(1) dispatch performance
  * - Individual handler functions for clean code organization
  * - Fallback to WELCOME state for error recovery
  * - No dynamic memory allocation or complex routing logic
  *
  * @par State Handler Responsibilities:
  * - Each handler manages its specific state behavior
  * - Initialization-on-demand pattern for resource efficiency
  * - Input processing and state transition logic
  * - Display management and user feedback
  *
  * @par Error Handling:
  * - Default case provides fallback to WELCOME state
  * - Ensures system remains in valid state under all conditions
  * - Prevents system lockup from invalid state values
  * - Provides graceful recovery from unexpected conditions
  ******************************************************************************/
void tetris_states_update(void) {
    switch (current_state) {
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
        default:
            current_state = WELCOME; // Fallback to welcome
            break;
    }
}

/*==============================================================================
 * INDIVIDUAL STATE HANDLER IMPLEMENTATIONS
 *
 * @note Comprehensive state handler implementations providing complete
 *       functionality for each game state. Each handler implements the
 *       initialization-on-demand pattern with proper input processing
 *       and state transition logic.
 *============================================================================*/

/**************************************************************************/ /**
 * @brief    Handle WELCOME state processing and user interaction
 * @details  Manages the initial welcome screen display and waits for user
 *           input to begin game session. Implements initialization-on-demand
 *           pattern and ensures proper timer state management.
 *
 * @par State Responsibilities:
 * - Display welcome screen graphics on first entry
 * - Stop all hardware timers for clean initial state
 * - Monitor for SW1 input to transition to READY state
 * - Reset initialization flag on state exit
 *
 * @par Initialization Behavior:
 * - Displays full-screen welcome graphics on first entry
 * - Sets initialization flag to prevent redundant display updates
 * - Ensures timers are stopped for clean system state
 * - Resets timer_running flag for proper timing control
 *
 * @par Input Processing:
 * - Monitors for INPUT_SELECT action (SW1 button)
 * - Transitions to READY state on user confirmation
 * - Clears initialization flag for proper state cleanup
 * - No other inputs processed in this state
 ******************************************************************************/

void tetris_states_handle_welcome(void) {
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

/**************************************************************************/ /**
 * @brief    Handle READY state processing for game mode selection
 * @details  Manages game mode selection menu with navigation and confirmation.
 *           Provides user interface for selecting between normal and easy
 *           game modes with visual feedback and input validation.
 *
 * @par State Responsibilities:
 * - Display game mode selection menu on first entry
 * - Handle menu navigation via UP/DOWN inputs
 * - Process game mode confirmation and game initialization
 * - Transition to PLAYING state with selected configuration
 *
 * @par Menu Navigation:
 * - Two options: Normal Game (0) and Easy Mode (1)
 * - UP/DOWN inputs toggle between options
 * - Visual highlighting shows current selection
 * - SELECT input confirms choice and starts game
 *
 * @par Game Initialization:
 * - Sets easy_mode_enabled flag based on selection
 * - Initializes fresh game session via tetris_game_init()
 * - Resets time tracking for new session
 * - Transitions to PLAYING state for active gameplay
 ******************************************************************************/
void tetris_states_handle_ready(void) {
    if (!initialized_states[READY]) {
        // Clear entire screen before drawing
        LCD_BlankArea(0, 0, LCD_W, LCD_H, COLOR_BACKGROUND); // Full background screen

        // Display title
        LCD_PutString(30, 60, (uint8_t *) "SELECT GAME MODE", COLOR_WHITE, COLOR_BACKGROUND);

        // Reset menu option
        game_mode_option = 0;
        tetris_states_draw_game_mode_menu();

        initialized_states[READY] = 1;
    }

    // Handle menu navigation
    Input_Action action = tetris_input_get_action();
    switch (action) {
        case INPUT_ROTATE:
        case INPUT_DOWN:
            // Toggle between Normal (0) and Easy (1)
            game_mode_option = (game_mode_option == 0) ? 1 : 0;
            tetris_states_draw_game_mode_menu();
            break;

        case INPUT_SELECT: // SW1 - confirm selection and start game
            // Set easy mode based on selection
            easy_mode_enabled = (game_mode_option == 1) ? 1 : 0;

            // Initialize game for new session
            tetris_game_init();

            // Reset time
            seconds = 0;
            minutes = 0;

            // Transition to PLAYING
            current_state = PLAYING;
            initialized_states[READY] = 0;
            break;

        default:
            break;
    }
}

/**************************************************************************/ /**
 * @brief    Handle PLAYING state processing for active gameplay
 * @details  Manages all aspects of active gameplay including timer control,
 *           input processing, auto-drop mechanics, and state transitions.
 *           Provides the core gameplay experience with real-time responsiveness
 *           and comprehensive input handling.
 *
 * @par State Responsibilities:
 * - Initialize gameplay timers and display on first entry
 * - Process continuous game loop updates and rendering
 * - Handle Timer1 auto-drop mechanics with ghost piece updates
 * - Process all gameplay input with immediate response
 * - Manage state transitions for pause, restart, and game over
 *
 * @par Timer Management:
 * - Timer0: 1-second intervals for time display updates
 * - Timer1: Variable intervals for level-based auto-drop timing
 * - timer_running flag controls time tracking behavior
 * - Level-based auto-drop speed adjustment for progressive difficulty
 *
 * @par Input Processing Priority:
 * - Movement inputs (LEFT/RIGHT) with ghost piece updates
 * - Rotation input (ROTATE) with collision detection
 * - Drop input (DOWN) for hard drop functionality
 * - System inputs (SELECT/PAUSE/RESTART) for state control
 *
 * @par Visual Feedback:
 * - Immediate ghost piece updates for movement preview
 * - Real-time tetromino rendering with collision feedback
 * - Continuous score and level display updates
 * - Forced redraw triggers for visual consistency
 ******************************************************************************/
void tetris_states_handle_playing(void) {
    if (!initialized_states[PLAYING]) {
        // Start game timers
        TIMER0->CTL |= (1 << 30); // Start Timer0 (1 second counter)
        TIMER1->CTL |= (1 << 30); // Start Timer1 (auto-drop timer)
        timer_running = 1;

        // Set initial auto-drop speed
        tetris_game_timer1_set_interval_by_level(level);

        // Draw the game border immediately when entering PLAYING state
        tetris_display_border(); // Draw game UI once

        // Show "PLAY" status
        tetris_display_game_status(1); // 1 = playing

        // Display initial high score in sidebar
        uint32_t currentHighScore = tetris_game_get_highest_score();
        if (score > currentHighScore) {
            // Update high score display to show current score as new high score
            tetris_display_high_score(score);
        }

        // Ensure time is displayed immediately when starting
        tetris_display_time(minutes, seconds);

        // Force an immediate redraw to ensure all game elements are visible
        needsRedraw = 1;

        initialized_states[PLAYING] = 1;
    }

    // Run the main game loop (drawing, updates)
    tetris_states_game_loop();

    // === SPAWN DELAY SYSTEM ===
    // Handle spawn delay mechanism - check if delayed spawn should be released
    if (spawn_pending) {
        // Use signed subtraction to handle uint32_t wraparound safely
        if ((int32_t)(millis - spawn_release_time) >= 0) {
            // Time to spawn the next piece - perform promotion and spawn
            tetris_game_erase_next_shape(175, 45, COLOR_BACKGROUND, &nextTetromino);
            tetris_game_promote_next_shape();
            tetris_game_draw_next_shape(175, 45, COLOR_BACKGROUND, &nextTetromino);
            
            // Set new piece position
            currentX = SPAWN_X;
            currentY = SPAWN_Y;
            currentTetromino = tetris_game_create_tetromino(currentShapeIndex, currentX, currentY,
                                                           tetris_game_get_shape_color(currentShapeIndex));

            // Check spawn collision immediately after spawning (game over detection)
            if (tetris_game_check_collision(&currentTetromino)) {
                // The new piece immediately collides, so game is over
                current_state = GGWP;
                TIMER0->CTL &= ~(1 << 30); // Stop timers
                TIMER1->CTL &= ~(1 << 30);
            }
            
            // Clear spawn pending flag and force redraw
            spawn_pending = 0;
            needsRedraw = 1;
        }
    }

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
    switch (action) {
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
    if (current_state != PLAYING) {
        // If game changed state due to game over
        initialized_states[PLAYING] = 0;
    }
}

/**************************************************************************/ /**
 * @brief    Handle PAUSE state processing and resume functionality
 * @details  Manages game pause state with timer suspension, visual feedback,
 *           and seamless resume capability. Provides player control over
 *           game flow while maintaining session state and timing accuracy.
 *
 * @par State Responsibilities:
 * - Suspend all hardware timers to freeze game progression
 * - Display prominent pause notification with resume instructions
 * - Maintain game state preservation during pause period
 * - Process resume input with complete state restoration
 *
 ******************************************************************************/
void tetris_states_handle_pause(void) {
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
        LCD_BlankArea(20, 135, 200, 70, COLOR_BACKGROUND); // Background box (200px wide)
        LCD_BlankArea(22, 137, 196, 66, COLOR_OVERLAY0); // Border effect (inner)
        LCD_BlankArea(24, 139, 192, 62, COLOR_BACKGROUND); // Main background (192px wide)

        // Center the pause messages more precisely
        // "GAME PAUSED" = 11 chars * 8px = 88px, center in 192px = (192-88)/2 + 24 = 76px
        LCD_PutString(76, 155, (uint8_t *) "GAME PAUSED", COLOR_WHITE, COLOR_BACKGROUND);
        // "Press SW1 to Resume" = 19 chars * 8px = 152px, center = (192-152)/2 + 24 = 44px
        LCD_PutString(44, 175, (uint8_t *) "Press SW1 to Resume", COLOR_WHITE, COLOR_BACKGROUND);

        initialized_states[PAUSE] = 1;
    }

    // Check for SW1 input to resume
    Input_Action action = tetris_input_get_action();
    if (action == INPUT_SELECT) {
        // Clear the pause message by redrawing the game area
        tetris_display_border(); // Redraw the entire game UI
        needsRedraw = 1; // Force redraw of game elements

        // Show "PLAY" status when resuming
        tetris_display_game_status(1); // 1 = playing

        // Redraw the current time to ensure it's visible after border redraw
        tetris_display_time(minutes, seconds);

        // Redraw high score after resuming
        uint32_t currentHighScore = tetris_game_get_highest_score();
        tetris_display_high_score(currentHighScore);

        // Resume timers
        TIMER0->CTL |= (1 << 30);
        TIMER1->CTL |= (1 << 30);
        timer_running = 1;

        current_state = PLAYING;
        initialized_states[PAUSE] = 0;
        // Don't reset PLAYING initialization - we want to keep the game state
    }
}

/**************************************************************************/ /**
 * @brief    Handle GGWP (Game Over) state processing and transition
 * @details  Manages game over state with timer cleanup, game over display,
 *           and transition to high score processing. Provides clear end-game
 *           feedback and seamless flow to score display functionality.
 *
 * @par State Responsibilities:
 * - Stop all hardware timers to end game progression
 * - Display clear game over notification with continuation instructions
 * - Process continuation input for high score display
 * - Trigger high score save operation before transition
 *
 * @par Timer Cleanup:
 * - Stops Timer0 (time tracking) and Timer1 (auto-drop) immediately
 * - Clears timer_running flag for clean system state
 * - Prevents further game progression during game over display
 * - Ensures clean state for next game session
 *
 * @par Display Design:
 * - Full-screen clear for prominent game over display
 * - Clear game over message with continuation instructions
 * - Consistent styling with sample project implementation
 * - Immediate visual feedback for game end condition
 *
 * @par High Score Integration:
 * - Triggers high score save operation on continuation
 * - Seamless transition to scoreboard display
 * - Preserves final score for leaderboard processing
 * - Follows sample project score management pattern
 ******************************************************************************/
void tetris_states_handle_ggwp(void) {
    if (!initialized_states[GGWP]) {
        // Stop all timers
        TIMER0->CTL &= ~(1 << 30);
        TIMER1->CTL &= ~(1 << 30);
        timer_running = 0;

        // Display game over screen (like Sample project)
        LCD_BlankArea(0, 0, LCD_W, LCD_H, COLOR_BACKGROUND);
        LCD_PutString(36, 100, (uint8_t *) "GAME OVER - Press SW1", C_WHITE, C_BLACK);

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

/**************************************************************************/ /**
 * @brief    Handle SCOREBOARD state processing and navigation
 * @details  Manages high score display with leaderboard presentation and
 *           navigation back to game mode selection. Provides comprehensive
 *           score viewing functionality with consistent navigation patterns.
 *
 * @par State Responsibilities:
 * - Display top 5 high scores in formatted leaderboard
 * - Provide clear navigation instructions for return flow
 * - Process return input for game mode selection transition
 * - Maintain consistent styling with sample project implementation
 *
 * @par Display Features:
 * - Full-screen clear for dedicated score display
 * - Formatted high score leaderboard via game module
 * - Clear return navigation instructions
 * - Consistent color scheme and positioning
 *
 * @par Navigation Flow:
 * - SELECT input returns to READY state for new game
 * - Follows sample project navigation pattern
 * - Clean screen transitions for visual consistency
 * - Proper state initialization reset for next entry
 *
 * @par Integration Design:
 * - Leverages tetris_game_display_high_scores() for formatting
 * - Consistent with sample project READY_SCREEN transition
 * - Maintains state machine integrity with proper cleanup
 * - Provides complete score viewing and navigation cycle
 ******************************************************************************/
void tetris_states_handle_scoreboard(void) {
    if (!initialized_states[SCOREBOARD]) {
        // Clear screen fully before showing high scores (like Sample project)
        LCD_BlankArea(0, 0, LCD_W, LCD_H, COLOR_BACKGROUND);
        tetris_game_display_high_scores(); // Show top 5 scores
        LCD_PutString(50, 200, (uint8_t *) "Press SW1 to Return", COLOR_WHITE, COLOR_BACKGROUND);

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

/**************************************************************************/ /**
 * @brief    Draw game mode selection menu with navigation highlighting
 * @details  Helper function that renders the game mode selection interface
 *           with visual highlighting for current selection and comprehensive
 *           navigation instructions. Provides clear visual feedback for
 *           menu navigation and game mode selection.
 *
 * @par Menu Design:
 * - Two game mode options: Normal Game and Easy Mode
 * - Visual highlighting with ">" indicator for current selection
 * - Color-coded text for selection emphasis (yellow for selected)
 * - Clear option descriptions for informed player choice
 *
 * @par Visual Layout:
 * - Centered menu area with consistent spacing
 * - Highlighted current selection with directional indicator
 * - Descriptive text for Easy Mode functionality
 * - Comprehensive navigation instructions
 *
 * @par Color Scheme:
 * - Yellow highlighting for currently selected option
 * - White text for non-selected options
 * - Cyan text for navigation instructions
 * - Consistent background color throughout
 *
 * @par Navigation Instructions:
 * - Up/Down navigation for option selection
 * - SW1 (SELECT) for confirmation and game start
 * - Clear instruction positioning for easy reference
 * - Consistent with overall game UI design
 ******************************************************************************/
void tetris_states_draw_game_mode_menu(void) {
    // Clear menu area
    LCD_BlankArea(20, 100, 200, 120, COLOR_BACKGROUND);

    // Menu option 0: Normal Game
    if (game_mode_option == 0) {
        LCD_PutString(25, 110, (uint8_t *) ">", COLOR_WHITE, COLOR_BACKGROUND);
        LCD_PutString(40, 110, (uint8_t *) "Normal Game", COLOR_YELLOW, COLOR_BACKGROUND);
    } else {
        LCD_PutString(40, 110, (uint8_t *) "Normal Game", COLOR_WHITE, COLOR_BACKGROUND);
    }

    // Menu option 1: Easy Mode
    if (game_mode_option == 1) {
        LCD_PutString(25, 130, (uint8_t *) ">", COLOR_WHITE, COLOR_BACKGROUND);
        LCD_PutString(40, 130, (uint8_t *) "Easy Mode (Ghost Piece)", COLOR_YELLOW, COLOR_BACKGROUND);
    } else {
        LCD_PutString(40, 130, (uint8_t *) "Easy Mode (Ghost Piece)", COLOR_WHITE, COLOR_BACKGROUND);
    }

    // Instructions
    LCD_PutString(30, 160, (uint8_t *) "Up/Down: Navigate", COLOR_CYAN, COLOR_BACKGROUND);
    LCD_PutString(30, 180, (uint8_t *) "SW1: Select & Start", COLOR_CYAN, COLOR_BACKGROUND);
}

/*==============================================================================
 * GAME MODE CONFIGURATION ACCESS
 *
 * @note Public interface function for accessing game mode configuration
 *       from other modules. Provides read-only access to easy mode setting
 *       for gameplay behavior modification.
 *============================================================================*/

/**************************************************************************/ /**
 * @brief    Get current easy mode enablement status
 * @details  Public accessor function that returns the current easy mode
 *           configuration setting. Allows other game modules to query
 *           the selected game mode for appropriate behavior modification.
 *
 * @return   uint8_t Easy mode status flag
 * @retval   1 Easy mode enabled (ghost piece functionality active)
 * @retval   0 Normal mode (standard Tetris gameplay)
 *
 * @par Usage Applications:
 * - Ghost piece rendering control in game logic module
 * - Difficulty-based feature enablement
 * - Game behavior modification based on player selection
 * - Integration with scoring and statistics systems
 *
 * @par Thread Safety:
 * - Read-only access to static configuration variable
 * - No modification of internal state
 * - Safe for concurrent access from multiple contexts
 * - Atomic read operation on embedded systems
 ******************************************************************************/

uint8_t tetris_states_get_easy_mode_enabled(void) {
    return easy_mode_enabled;
}
