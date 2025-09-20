/**************************************************************************/ /**
 * @file     tetris_game.h
 * @brief    Tetris Game Core Logic Header - Enhanced Documentation
 * @version  2.0.0
 * @date     2024
 * @author   Enhanced from Nuvoton Sample Project
 *
 * @details  This header defines the complete Tetris game engine interface
 *           including data structures, constants, and function prototypes.
 *           The implementation maintains full compatibility with the original
 *           Sample/KEIL/gameLogic.h while adding enhanced documentation
 *           and modern software engineering practices.
 *
 * @par Architecture Overview:
 * - Modular design with clear separation of concerns
 * - Hardware abstraction layer for display operations
 * - Extensible tetromino system supporting custom pieces
 * - Memory-efficient board representation using 2D arrays
 * - Real-time collision detection with optimized algorithms
 *
 * @par Performance Characteristics:
 * - O(1) collision detection for most operations
 * - O(h×w) line clearing with visual effects
 * - Fixed memory footprint with no dynamic allocation
 * - Hardware timer integration for precise timing control
 *
 * @copyright Enhanced implementation based on Nuvoton sample code
 ******************************************************************************/

#ifndef TETRIS_GAME_H
#define TETRIS_GAME_H

#include <stdint.h>
#include "tetris_display.h"

/*==============================================================================
 * GAME BOARD CONFIGURATION
 *
 * @note These constants define the logical game board dimensions and
 *       coordinate system. Values are inherited from Sample/KEIL/gameLogic.h
 *       for compatibility with existing game assets and display layouts.
 *============================================================================*/

#define BOARD_WIDTH_2D 14
#define BOARD_HEIGHT_2D 32 // exclude 2 unit for top and down border
#define SPAWN_X 60  // unit(10x10 for each unit)
#define SPAWN_Y 10  // unit(10x10 for each unit)

/*==============================================================================
 * GAME PROGRESSION SYSTEM
 *
 * @note Level progression and scoring constants that control game difficulty
 *       and player advancement through the game stages.
 *============================================================================*/
#define POINTS_PER_LEVEL 5
#define MAX_LEVEL 10
#define MAX_HIGH_SCORES 5

/*==============================================================================
 * COLOR SYSTEM - STANDARD TETRIS PALETTE
 *
 * @note RGB565 color definitions following classic Tetris color conventions.
 *       Each piece type has a distinctive color for visual identification.
 *       Colors optimized for LCD display characteristics.
 *============================================================================*/
#define BACKGROUND_COLOR 0x18e5  // Match welcome screen background

// Standard Tetris Colors (RGB565 format)
#define COLOR_CYAN    0x07FF  // I-piece - Light blue/cyan
#define COLOR_BLUE    0x001F  // J-piece - Dark blue
#define COLOR_ORANGE  0xFC00  // L-piece - Orange
#define COLOR_YELLOW  0xFFE0  // O-piece - Yellow
#define COLOR_GREEN   0x07E0  // S-piece - Green
#define COLOR_PURPLE  0xF81F  // T-piece - Purple/Magenta
#define COLOR_RED     0xF800  // Z-piece - Red


/*==============================================================================
 * TETROMINO SYSTEM CONFIGURATION
 *
 * @note Defines the scope of available tetromino shapes including both
 *       standard pieces and potential extensions for enhanced gameplay.
 *============================================================================*/
#define TOTAL_SHAPES 7
#define STANDARD_SHAPES 7

/*==============================================================================
 * CORE DATA STRUCTURES
 *
 * @note Fundamental data types that represent game entities and state.
 *       Structures are designed for memory efficiency and cache performance.
 *============================================================================*/
typedef struct {
    int x, y;
} Block;

/**************************************************************************/ /**
 * @brief    Complete tetromino piece representation
 * @details  Encapsulates all data required to represent and manipulate
 *           a tetromino piece including position, color, and block count.
 *
 * @par Memory Layout: 38 bytes total
 * - blocks[4]: 32 bytes (4×8 bytes per Block)
 * - color: 2 bytes (RGB565 format)
 * - block_count: 1 byte (1-4 active blocks)
 * - padding: 3 bytes (structure alignment)
 *
 * @par Design Rationale:
 * - Fixed 4-block array supports all standard tetromino shapes
 * - block_count enables flexible shapes (1-4 blocks)
 * - RGB565 color format matches display hardware
 * - Compact structure for efficient memory usage
 ******************************************************************************/
typedef struct {
    Block blocks[4]; // A tetromino has up to 4 blocks
    uint16_t color; // 16-bit RGB565 color
    uint8_t block_count; // Number of active blocks (1-4)
} Tetromino;

/*==============================================================================
 * GLOBAL GAME STATE VARIABLES
 *
 * @note External declarations for global game state maintained in
 *       tetris_game.c. These variables represent the complete game state
 *       and are accessed across multiple modules.
 *============================================================================*/

extern int board[BOARD_HEIGHT_2D][BOARD_WIDTH_2D]; // 0 = empty, 1 = filled
extern uint32_t score; // Current score
extern uint8_t level; // Current level
extern uint32_t highScores[MAX_HIGH_SCORES];
extern Tetromino currentTetromino;
extern Tetromino nextTetromino;
extern int currentX, currentY;
extern int currentShapeIndex, nextShapeIndex;
extern int needsRedraw;

/*==============================================================================
 * HARDWARE TIMING CONFIGURATION
 *
 * @note Timer configuration data for level-based speed control.
 *       Values are calibrated for smooth gameplay progression.
 *============================================================================*/
extern const uint32_t level_cmp[11];

/*==============================================================================
 * TETROMINO SHAPE DEFINITIONS
 *
 * @note Master array containing all available tetromino shapes.
 *       Includes standard pieces and potential extensions.
 *============================================================================*/
extern Tetromino shapes[TOTAL_SHAPES];

/*==============================================================================
 * CORE GAME ENGINE FUNCTIONS
 *
 * @note Primary game logic functions that implement the complete Tetris
 *       experience. Functions are organized by functional area for clarity.
 *============================================================================*/
/**************************************************************************/ /**
  * @brief    Initialize complete game system
  * @details  Performs comprehensive game state initialization including
  *           board setup, shape generation, timer configuration, and
  *           display preparation.
  *
  * @par Initialization Sequence:
  * 1. Clear game board array
  * 2. Reset score and level
  * 3. Generate initial tetromino pieces
  * 4. Configure hardware timers
  * 5. Initialize display system
  *
  * @par Thread Safety: Not thread-safe - call before starting game loops
  * @par Dependencies: Requires display and timer subsystems to be available
  ******************************************************************************/
void tetris_game_init(void);

/*----- Tetromino Generation and Management -----*/
Tetromino tetris_game_create_tetromino(int shapeIndex, uint16_t pixelX, uint16_t pixelY, uint16_t color);

uint16_t tetris_game_get_shape_color(int shapeIndex);

void tetris_game_prepare_next_shape(void);

void tetris_game_promote_next_shape(void);

void tetris_game_spawn_new_tetromino(void);

/*==============================================================================
 * COLLISION DETECTION AND MOVEMENT SYSTEM
 *
 * @note Core physics engine for tetromino movement and collision detection.
 *       Implements efficient algorithms for real-time gameplay.
 *============================================================================*/
int tetris_game_check_collision(Tetromino *t);

void tetris_game_move_down(void);

void tetris_game_move_left(void);

void tetris_game_move_right(void);

void tetris_game_hard_drop(void);

void tetris_game_rotate_clockwise(Tetromino *shape);

/*==============================================================================
 * BOARD MANAGEMENT SUBSYSTEM
 *
 * @note Functions for managing the persistent game board state including
 *       piece locking, line detection, and board rendering.
 *============================================================================*/
void tetris_game_lock_tetromino_to_board(Tetromino *t);

int tetris_game_check_and_clear_lines(void);

void tetris_game_draw_board(void);

/*==============================================================================
 * SCORING AND PROGRESSION SYSTEM
 *
 * @note Game progression mechanics including scoring, level advancement,
 *       and difficulty scaling through timer control.
 *============================================================================*/
void tetris_game_update_score(uint32_t points);

void tetris_game_timer1_set_interval_by_level(uint8_t level);

/*==============================================================================
 * HIGH SCORE MANAGEMENT SYSTEM
 *
 * @note Persistent high score tracking with automatic ranking and display.
 *============================================================================*/
void tetris_game_save_high_score(uint32_t newScore);

void tetris_game_display_high_scores(void);

/*==============================================================================
 * RENDERING SUBSYSTEM - DISPLAY ABSTRACTION LAYER
 *
 * @note Bridge functions between game logic and display hardware.
 *       Provides abstraction for tetromino rendering and visual effects.
 *============================================================================*/
void tetris_game_draw_current_shape(int x, int y, uint16_t borderColor, Tetromino *currentTetromino);

void tetris_game_erase_current_shape(int x, int y, uint16_t borderColor, Tetromino *currentTetromino);

void tetris_game_draw_current_shape_rotate(int x, int y, uint16_t borderColor, Tetromino *currentTetromino);

void tetris_game_erase_current_shape_rotate(int x, int y, uint16_t borderColor, Tetromino *currentTetromino);

void tetris_game_draw_next_shape(int x, int y, uint16_t borderColor, Tetromino *nextTetromino);

void tetris_game_erase_next_shape(int x, int y, uint16_t borderColor, Tetromino *nextTetromino);

void tetris_game_draw_tetromino(Tetromino shape, uint16_t borderColor);

/*==============================================================================
 * GHOST PIECE PREVIEW SYSTEM
 *
 * @note Advanced gameplay feature showing landing position preview.
 *       Integrates with easy mode settings for optional enhancement.
 *============================================================================*/
int tetris_game_calculate_ghost_position(void);

void tetris_game_draw_ghost_piece(void);

void tetris_game_erase_ghost_piece(void);

/**
 * @brief Get current highest score
 * @return Highest score value
 */
uint32_t tetris_game_get_highest_score(void);


#endif

/*==============================================================================
 * END OF TETRIS GAME HEADER DEFINITION
 *============================================================================*/
