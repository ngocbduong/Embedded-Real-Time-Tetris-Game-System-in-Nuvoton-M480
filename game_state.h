/**************************************************************************/ /**
 * @file     game_state.h
 * @brief    Game State Management System Interface
 * @version  1.0.0
 * @date     2024
 *
 * @details  This header file defines the core game state enumeration and
 *           global state variable for the game state machine implementation.
 *           The state machine controls the main application flow and screen
 *           transitions throughout the game lifecycle.
 *
 * @note     This module implements a finite state machine (FSM) pattern for
 *           clean separation of game logic and user interface states.
 *
 * @copyright All rights reserved.
 ******************************************************************************/

#ifndef GAME_STATE_H
#define GAME_STATE_H

/*==============================================================================
 * TYPE DEFINITIONS
 *============================================================================*/

/**
 * @brief Game State Machine Enumeration
 * @details Defines all possible states in the game's finite state machine.
 *          Each state represents a distinct screen or mode of operation with
 *          specific user interactions and display requirements.
 *
 * @note State transitions should be managed through dedicated state management
 *       functions to ensure proper cleanup and initialization between states.
 */
typedef enum {
    WELCOME,
    READY,
    PLAYING,
    PAUSE,
    GGWP,
    SCOREBOARD,
    EASTER_EGG_MENU
} Game_State;

/*==============================================================================
 * GLOBAL VARIABLES
 *============================================================================*/

/**
 * @brief Current Active Game State
 * @details Global variable that holds the current state of the game state machine.
 *          This variable is declared as volatile to ensure thread-safe access
 *          in interrupt-driven or multi-threaded environments.
 *
 * @warning This variable should only be modified through proper state transition
 *          functions to maintain state machine integrity and ensure proper
 *          cleanup/initialization sequences.
 *
 * @note The volatile qualifier ensures that the compiler will not optimize
 *       access to this variable, which is critical for interrupt service
 *       routines and real-time state changes.
 */
extern volatile Game_State current_state;

#endif
