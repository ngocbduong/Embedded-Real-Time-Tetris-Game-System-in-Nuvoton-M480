#ifndef TETRIS_GAME_H
#define TETRIS_GAME_H

#include <stdint.h>
#include "tetris_display.h"

// Constants reused from Sample/KEIL/gameLogic.h
#define BOARD_WIDTH_2D 14
#define BOARD_HEIGHT_2D 32 // exclude 2 unit for top and down border
#define SPAWN_X 60  // unit(10x10 for each unit)
#define SPAWN_Y 10  // unit(10x10 for each unit)
#define POINTS_PER_LEVEL 5
#define MAX_LEVEL 10
#define MAX_HIGH_SCORES 5
#define BACKGROUND_COLOR 0x18e5  // Match welcome screen background

// Shape counts
#define STANDARD_SHAPES 7
#define SPECIAL_SHAPES 5  // dot, V, backslash 2x2, slash 2x2, shortened L
#define TOTAL_SHAPES (STANDARD_SHAPES + SPECIAL_SHAPES)

// Structs reused from Sample/KEIL/gameLogic.h
typedef struct {
    int x, y;
} Block;

typedef struct {
    Block blocks[4];   // A tetromino has up to 4 blocks
    uint16_t color;    // 16-bit RGB565 color
    uint8_t block_count; // Number of active blocks (1-4)
} Tetromino;

// Game state variables (from Sample/KEIL/gameLogic.c)
extern int board[BOARD_HEIGHT_2D][BOARD_WIDTH_2D]; // 0 = empty, 1 = filled
extern uint32_t score;  // Current score
extern uint8_t level;   // Current level
extern uint32_t highScores[MAX_HIGH_SCORES];
extern Tetromino currentTetromino;
extern Tetromino nextTetromino;
extern int currentX, currentY;
extern int currentShapeIndex, nextShapeIndex;
extern int needsRedraw;

// Level timing (from Sample/KEIL/gameLogic.c)
extern const uint32_t level_cmp[11];

// All 7 Standard Tetromino Shapes + 5 Special Shapes (from Sample/KEIL/gameLogic.c)
extern Tetromino shapes[TOTAL_SHAPES];

// Core game functions (reused from Sample/KEIL/gameLogic.c)
void tetris_game_init(void);
Tetromino tetris_game_create_tetromino(int shapeIndex, uint16_t pixelX, uint16_t pixelY, uint16_t color);
uint16_t tetris_game_get_shape_color(int shapeIndex);
void tetris_game_prepare_next_shape(void);
void tetris_game_promote_next_shape(void);
void tetris_game_spawn_new_tetromino(void);

// Movement and collision (reused from Sample/KEIL/gameLogic.c)
int tetris_game_check_collision(Tetromino *t);
void tetris_game_move_down(void);
void tetris_game_move_left(void);
void tetris_game_move_right(void);
void tetris_game_hard_drop(void);
void tetris_game_rotate_clockwise(Tetromino* shape);

// Board management (reused from Sample/KEIL/gameLogic.c)
void tetris_game_lock_tetromino_to_board(Tetromino* t);
int tetris_game_check_and_clear_lines(void);
void tetris_game_draw_board(void);

// Scoring and level (reused from Sample/KEIL/gameLogic.c)
void tetris_game_update_score(uint32_t points);
void tetris_game_timer1_set_interval_by_level(uint8_t level);

// High scores (reused from Sample/KEIL/gameLogic.c)
void tetris_game_save_high_score(uint32_t newScore);
void tetris_game_display_high_scores(void);

// Drawing helpers that bridge to display module
void tetris_game_draw_current_shape(int x, int y, uint16_t borderColor, Tetromino* currentTetromino);
void tetris_game_erase_current_shape(int x, int y, uint16_t borderColor, Tetromino* currentTetromino);
void tetris_game_draw_current_shape_rotate(int x, int y, uint16_t borderColor, Tetromino* currentTetromino);
void tetris_game_erase_current_shape_rotate(int x, int y, uint16_t borderColor, Tetromino* currentTetromino);
void tetris_game_draw_next_shape(int x, int y, uint16_t borderColor, Tetromino* nextTetromino);
void tetris_game_erase_next_shape(int x, int y, uint16_t borderColor, Tetromino* nextTetromino);
void tetris_game_draw_tetromino(Tetromino shape, uint16_t borderColor);

// Ghost mode functions
int tetris_game_calculate_ghost_position(void);
void tetris_game_draw_ghost_piece(void);
void tetris_game_erase_ghost_piece(void);

#endif