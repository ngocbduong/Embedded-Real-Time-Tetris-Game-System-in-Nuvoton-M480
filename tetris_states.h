#ifndef TETRIS_STATES_H
#define TETRIS_STATES_H

#include <stdint.h>
#include "game_state.h"
#include "tetris_game.h"
#include "tetris_display.h"
#include "tetris_input.h"
#include "tetris_images.h"

// External variables from main.c (timers and time tracking)
extern volatile uint8_t Timer0_flag;
extern volatile uint8_t Timer0_cnt;
extern volatile uint8_t Timer1_flag;
extern volatile uint32_t millis;
extern volatile Game_State current_state;

// Time tracking variables (used by Sample project)
extern uint8_t seconds;
extern uint8_t minutes;
extern volatile uint8_t timer_running;

// Main state management functions
void tetris_states_init(void);
void tetris_states_update(void);

// Individual state handlers (reused logic from Sample project)
void tetris_states_handle_welcome(void);
void tetris_states_handle_ready(void);
void tetris_states_handle_playing(void);
void tetris_states_handle_pause(void);
void tetris_states_handle_ggwp(void);
void tetris_states_handle_scoreboard(void);
void tetris_states_handle_easter_egg_menu(void);

// Easter egg menu helper functions
void tetris_states_draw_easter_egg_menu(void);

// Getter functions for easter egg settings
uint8_t tetris_states_get_special_pieces_enabled(void);
uint8_t tetris_states_get_continuous_movement_enabled(void);
uint8_t tetris_states_get_ghost_mode_enabled(void);

// Timer and game loop functions (reused from Sample project)
void tetris_states_display_time(void);
void tetris_states_game_loop(void);

#endif