/**************************************************************************/ /**
 * @file     tetris_states.h
 * @brief    Tetris Game State Management System Interface Definition
 * @version  2.0.0
 * @date     2024
 * @author   Enhanced from Original Implementation
 *
 * @details  This header file defines the complete public interface for the
 *           Tetris game state management system. It provides a comprehensive
 *           finite state machine implementation for managing all aspects of
 *           the game lifecycle, from initialization through gameplay to
 *           score display and game mode selection.
 *
 * @par System Architecture:
 * - Six-state finite state machine with deterministic transitions
 * - Hardware timer integration for real-time gameplay management
 * - Modular design with clear separation of concerns
 * - External dependency management through well-defined interfaces
 *
 * @par State Machine Overview:
 * - WELCOME: Initial splash screen and system initialization
 * - READY: Game mode selection and pre-game configuration
 * - PLAYING: Active gameplay with real-time tetromino management
 * - PAUSE: Game suspension with state preservation
 * - GGWP: Game over processing and score finalization
 * - SCOREBOARD: High score display and navigation
 *
 * @par Hardware Integration:
 * - Timer0: 1-second precision time tracking system
 * - Timer1: Variable-rate tetromino auto-drop control
 * - Interrupt-driven input processing for responsive controls
 * - LCD display management with optimized rendering
 *
 * @par Module Dependencies:
 * - game_state.h: Core state enumeration definitions
 * - tetris_game.h: Game logic and mechanics implementation
 * - tetris_display.h: Display rendering and UI management
 * - tetris_input.h: Input processing and action mapping
 * - tetris_images.h: Graphical assets and sprite definitions
 *
 * @copyright Enhanced implementation for embedded Tetris game system
 ******************************************************************************/

#ifndef TETRIS_STATES_H
#define TETRIS_STATES_H

#include <stdint.h>
#include "game_state.h"
#include "tetris_game.h"
#include "tetris_display.h"
#include "tetris_input.h"
#include "tetris_images.h"

/*==============================================================================
 * EXTERNAL HARDWARE ABSTRACTION LAYER INTERFACES
 *
 * @note These external variables provide the interface to hardware interrupt
 *       service routines and timing systems implemented in main.c. The state
 *       management system relies on these hardware abstractions for real-time
 *       operation and precise timing control.
 *============================================================================*/
extern volatile uint8_t Timer0_flag;
extern volatile uint8_t Timer0_cnt;
extern volatile uint8_t Timer1_flag;
extern volatile uint32_t millis;
extern volatile Game_State current_state;

/*==============================================================================
 * GAME SESSION TIME TRACKING SYSTEM
 *
 * @note Time tracking variables used by the Sample project implementation
 *       for session time display and game statistics. Provides accurate
 *       time measurement for gameplay sessions and performance tracking.
 *============================================================================*/
extern uint8_t seconds;
extern uint8_t minutes;
extern volatile uint8_t timer_running;

/*==============================================================================
 * CORE STATE MANAGEMENT INTERFACE
 *
 * @note Primary functions for state machine initialization, update processing,
 *       and lifecycle management. These functions provide the main interface
 *       for integrating the state management system with the game loop.
 *============================================================================*/
void tetris_states_init(void);

void tetris_states_update(void);

/*==============================================================================
 * INDIVIDUAL STATE HANDLER FUNCTIONS
 *
 * @note State-specific processing functions that implement the behavior
 *       for each game state. These functions follow the reused logic
 *       patterns from the Sample project for consistency and reliability.
 *============================================================================*/
void tetris_states_handle_welcome(void);

void tetris_states_handle_ready(void);

void tetris_states_handle_playing(void);

void tetris_states_handle_pause(void);

void tetris_states_handle_ggwp(void);

void tetris_states_handle_scoreboard(void);


/*==============================================================================
 * TIMER AND GAME LOOP SUPPORT FUNCTIONS
 *
 * @note Support functions for timer management and game loop operations,
 *       reused from Sample project implementation for consistency and
 *       proven reliability in embedded gaming applications.
 *============================================================================*/
void tetris_states_display_time(void);

void tetris_states_game_loop(void);

/*==============================================================================
 * GAME MODE SELECTION SUPPORT FUNCTIONS
 *
 * @note Helper functions for game mode selection interface management,
 *       providing visual feedback and navigation support for player
 *       choice between different gameplay modes and configurations.
 *============================================================================*/
void tetris_states_draw_game_mode_menu(void);

/*==============================================================================
 * GAME CONFIGURATION ACCESS INTERFACE
 *
 * @note Public interface functions for accessing game mode configuration
 *       settings from other modules. Provides read-only access to player
 *       selections for appropriate gameplay behavior modification.
 *============================================================================*/
uint8_t tetris_states_get_easy_mode_enabled(void);

#endif
