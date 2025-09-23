/**************************************************************************/ /**
 * @file     tetris_game.c
 * @brief    Tetris Game Core Logic Implementation
 * @version  1.0.0
 * @date     2024
 * @author   Enhanced from Nuvoton Sample Project
 *
 * @details  This module implements the complete Tetris game logic including
 *           piece generation, collision detection, line clearing, scoring,
 *           and advanced features like ghost piece preview. The implementation
 *           follows classic Tetris mechanics with modern enhancements.
 *
 * @par Game Mechanics Overview:
 * - Standard 7-piece tetromino set (I, J, L, O, S, T, Z)
 * - 10×20 playfield with border collision detection
 * - Level-based speed progression (10 levels)
 * - Line clearing with cascade physics
 * - Score calculation based on lines cleared
 * - Ghost piece preview for enhanced gameplay
 *
 * @par Performance Optimizations:
 * - Efficient collision detection using grid-based algorithms
 * - Optimized rendering with selective screen updates
 * - Memory-efficient board representation using 2D arrays
 * - Hardware timer integration for precise timing control
 *
 * @copyright Enhanced implementation based on Nuvoton sample code
 ******************************************************************************/

#include "tetris_game.h"
#include "game_state.h"
#include "tetris_states.h"
#include "NuMicro.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>

/*==============================================================================
 * EXTERNAL DEPENDENCIES
 *============================================================================*/

/**
 * @brief Global Game State Reference
 * @details External reference to the main game state machine controller.
 *          Manages transitions between menu, gameplay, pause, and game over states.
 */
extern volatile Game_State current_state;

/**
 * @brief External millisecond counter from main.c (Timer2)
 * @details Used for precise timing control and spawn delay mechanisms
 */
extern volatile uint32_t millis;

/*==============================================================================
 * GAME STATE VARIABLES
 *============================================================================*/

/**
 * @brief Core Game Data Structures
 * @details Global variables maintaining the complete game state including
 *          score tracking, level progression, board state, and active pieces.
 *          These variables are preserved from the original Sample/KEIL/gameLogic.c
 *          for compatibility and proven functionality.
 */

/* High Score System */
uint32_t highScores[MAX_HIGH_SCORES] = {0};

/* Current Game Statistics */
uint32_t score = 0;
uint8_t level = 1;

/* Game Board State */
int board[BOARD_HEIGHT_2D][BOARD_WIDTH_2D] = {0};

/* Active Tetromino Management */
Tetromino currentTetromino;
Tetromino nextTetromino;
int nextShapeIndex = -1;
int currentShapeIndex = -1;
int currentX, currentY;

/* Rendering Control */
int needsRedraw = 1;

/**
 * @brief Spawn Delay Control System
 * @details Implements a brief delay between piece locking and next piece spawn
 *          to allow players to see the locked piece before continuation
 */
#define SPAWN_DELAY_MS 300
volatile uint8_t spawn_pending = 0;
volatile uint32_t spawn_release_time = 0;

/**
 * @brief Level-Based Timing Configuration
 * @details Timer comparison values for each difficulty level, controlling
 *          the automatic piece drop speed. Values are calibrated for
 *          optimal gameplay progression from beginner to expert levels.
 *
 * @par Timing Specifications:
 * - Level 1: 0.5 seconds per drop (beginner-friendly)
 * - Level 10: 0.05 seconds per drop (expert challenge)
 * - Linear progression with consistent difficulty curve
 * - Hardware timer integration for precise timing
 *
 * @note Values inherited from Sample/KEIL/gameLogic.c for proven balance
 */
const uint32_t level_cmp[11] = {
    0, // unused, index starts at 1
    5999999, // Level 1: 0.5s
    5399999, // Level 2: 0.45s
    4799999, // Level 3: 0.4s
    4199999, // Level 4: 0.35s
    3599999, // Level 5: 0.3s
    2999999, // Level 6: 0.25s
    2399999, // Level 7: 0.2s
    1799999, // Level 8: 0.15s
    1199999, // Level 9: 0.1s
    599999 // Level 10: 0.05s
};

/**
 * @brief Tetromino Shape Definitions
 * @details Complete definition of all tetromino pieces in their default
 *          orientations. Each shape includes block positions, color assignment,
 *          and block count for flexible piece handling.
 *
 * @par Shape Specifications:
 * - Standard 7-piece set following official Tetris guidelines
 * - Block positions defined in grid coordinates
 * - Color assignments using Catppuccin Mocha theme
 * - Block count support for future special pieces
 *
 * @par Coordinate System:
 * - Origin (0,0) at top-left of shape bounding box
 * - Positive X extends right, positive Y extends down
 * - All coordinates in grid units (converted to pixels during rendering)
 */
Tetromino shapes[TOTAL_SHAPES] = {
    // Standard Tetris pieces (indices 0-6)
    {{{0, 0}, {1, 0}, {2, 0}, {3, 0}}, COLOR_CYAN, 4}, // 0: I
    {{{0, 0}, {0, 1}, {1, 1}, {2, 1}}, COLOR_BLUE, 4}, // 1: J
    {{{0, 1}, {1, 1}, {2, 1}, {2, 0}}, COLOR_ORANGE, 4}, // 2: L
    {{{0, 0}, {1, 0}, {0, 1}, {1, 1}}, COLOR_YELLOW, 4}, // 3: O (no rotation)
    {{{1, 0}, {2, 0}, {0, 1}, {1, 1}}, COLOR_GREEN, 4}, // 4: S
    {{{0, 1}, {1, 0}, {1, 1}, {2, 1}}, COLOR_PURPLE, 4}, // 5: T
    {{{0, 0}, {1, 0}, {1, 1}, {2, 1}}, COLOR_RED, 4}, // 6: Z
};

/*==============================================================================
 * GAME INITIALIZATION FUNCTIONS
 *============================================================================*/

/**
 * @brief Complete Game State Initialization
 * @details Initializes all game variables to their starting states, clears
 *          the game board, and prepares the first tetromino pieces for play.
 *          This function should be called at the start of each new game.
 *
 * @par Initialization Sequence:
 * 1. Initialize hardware random number generator using ADC noise
 * 2. Reset score and level to starting values
 * 3. Clear game board array to empty state
 * 4. Prepare first and next tetromino pieces
 * 5. Set rendering flags for initial display
 *
 * @par Random Seed Generation:
 * - Uses floating ADC input to capture electrical noise
 * - Combines ADC noise with system tick counter
 * - Provides true hardware-based randomness for piece generation
 *
 * @note ADC channel 0 is used for entropy collection
 */
void tetris_game_init(void) {
    // === Hardware Random Number Generator Setup ===
    // Enable ADC module for entropy collection
    CLK_EnableModuleClock(EADC_MODULE);

    // Configure ADC for single-ended noise sampling
    EADC_Open(EADC, EADC_CTL_DIFFEN_SINGLE_END);
    EADC_ConfigSampleModule(EADC, 0, EADC_SOFTWARE_TRIGGER, 0);

    // Capture electrical noise from floating ADC input
    EADC_START_CONV(EADC, BIT0);
    while (EADC_GET_DATA_VALID_FLAG(EADC, BIT0) == 0);
    uint32_t seed = EADC_GET_CONV_DATA(EADC, 0);

    // Enhance randomness by mixing with system tick
    seed ^= SysTick->VAL;
    srand(seed);

    // === Game State Initialization ===
    score = 0; // Reset player score
    level = 1; // Start at level 1
    needsRedraw = 1; // Force initial screen render
    currentShapeIndex = -1; // No active piece yet
    nextShapeIndex = -1; // No queued piece yet

    // Clear game board to empty state
    memset(board, 0, sizeof(board));

    // === Tetromino System Initialization ===
    tetris_game_prepare_next_shape(); // Generate first queued piece
    tetris_game_spawn_new_tetromino(); // Spawn first active piece
}


/*==============================================================================
 * TETROMINO CREATION AND MANAGEMENT SYSTEM
 *============================================================================*/

/**
 * @brief Dynamic Tetromino Creation Engine
 * @details Creates a tetromino of the specified type at the given position
 *          with proper color assignment and block positioning. Supports both
 *          standard pieces and future special piece extensions.
 *
 * @param[in] shapeIndex    Piece type index (0-6 for standard pieces)
 * @param[in] pixelX        Starting X position in pixels
 * @param[in] pixelY        Starting Y position in pixels
 * @param[in] color         RGB565 color value for the piece
 *
 * @return Fully initialized Tetromino structure
 *
 * @par Shape Creation Process:
 * 1. Validate shape index and set block count
 * 2. Calculate block positions based on shape geometry
 * 3. Apply pixel positioning with grid alignment
 * 4. Set color and finalize structure
 *
 * @par Coordinate Calculations:
 * - All positions calculated relative to top-left anchor point
 * - Grid-aligned positioning using SQUARE_SIZE multiplier
 * - Consistent spacing for visual appeal and collision accuracy
 *
 * @note Function preserved from Sample/KEIL/gameLogic.c with enhancements
 *       for special piece support and improved documentation
 */
Tetromino tetris_game_create_tetromino(int shapeIndex, uint16_t pixelX, uint16_t pixelY, uint16_t color) {
    Tetromino t;
    t.color = color;

    // Set block count based on shape
    if (shapeIndex >= 0 && shapeIndex < TOTAL_SHAPES) {
        t.block_count = shapes[shapeIndex].block_count;
    } else {
        t.block_count = 4; // Default
    }

    switch (shapeIndex) {
        case 0: // I-shape (horizontal)
            t.blocks[0].x = pixelX + 0 * SQUARE_SIZE;
            t.blocks[0].y = pixelY;
            t.blocks[1].x = pixelX + 1 * SQUARE_SIZE;
            t.blocks[1].y = pixelY;
            t.blocks[2].x = pixelX + 2 * SQUARE_SIZE;
            t.blocks[2].y = pixelY;
            t.blocks[3].x = pixelX + 3 * SQUARE_SIZE;
            t.blocks[3].y = pixelY;
            break;

        case 1: // J-shape
            t.blocks[0].x = pixelX + 0 * SQUARE_SIZE;
            t.blocks[0].y = pixelY;
            t.blocks[1].x = pixelX + 0 * SQUARE_SIZE;
            t.blocks[1].y = pixelY + SQUARE_SIZE;
            t.blocks[2].x = pixelX + 1 * SQUARE_SIZE;
            t.blocks[2].y = pixelY + SQUARE_SIZE;
            t.blocks[3].x = pixelX + 2 * SQUARE_SIZE;
            t.blocks[3].y = pixelY + SQUARE_SIZE;
            break;

        case 2: // L-shape
            t.blocks[0].x = pixelX + 2 * SQUARE_SIZE;
            t.blocks[0].y = pixelY;
            t.blocks[1].x = pixelX + 0 * SQUARE_SIZE;
            t.blocks[1].y = pixelY + SQUARE_SIZE;
            t.blocks[2].x = pixelX + 1 * SQUARE_SIZE;
            t.blocks[2].y = pixelY + SQUARE_SIZE;
            t.blocks[3].x = pixelX + 2 * SQUARE_SIZE;
            t.blocks[3].y = pixelY + SQUARE_SIZE;
            break;

        case 3: // O-shape
            t.blocks[0].x = pixelX + 0 * SQUARE_SIZE;
            t.blocks[0].y = pixelY;
            t.blocks[1].x = pixelX + 1 * SQUARE_SIZE;
            t.blocks[1].y = pixelY;
            t.blocks[2].x = pixelX + 0 * SQUARE_SIZE;
            t.blocks[2].y = pixelY + SQUARE_SIZE;
            t.blocks[3].x = pixelX + 1 * SQUARE_SIZE;
            t.blocks[3].y = pixelY + SQUARE_SIZE;
            break;

        case 4: // S-shape
            t.blocks[0].x = pixelX + 1 * SQUARE_SIZE;
            t.blocks[0].y = pixelY;
            t.blocks[1].x = pixelX + 2 * SQUARE_SIZE;
            t.blocks[1].y = pixelY;
            t.blocks[2].x = pixelX + 0 * SQUARE_SIZE;
            t.blocks[2].y = pixelY + SQUARE_SIZE;
            t.blocks[3].x = pixelX + 1 * SQUARE_SIZE;
            t.blocks[3].y = pixelY + SQUARE_SIZE;
            break;

        case 5: // T-shape - corrected to match reference image
            t.blocks[0].x = pixelX + 0 * SQUARE_SIZE;
            t.blocks[0].y = pixelY + SQUARE_SIZE;  // Bottom row
            t.blocks[1].x = pixelX + 1 * SQUARE_SIZE;
            t.blocks[1].y = pixelY;                // Top center (stem)
            t.blocks[2].x = pixelX + 1 * SQUARE_SIZE;
            t.blocks[2].y = pixelY + SQUARE_SIZE;  // Bottom center
            t.blocks[3].x = pixelX + 2 * SQUARE_SIZE;
            t.blocks[3].y = pixelY + SQUARE_SIZE;  // Bottom right
            break;

        case 6: // Z-shape
            t.blocks[0].x = pixelX + 0 * SQUARE_SIZE;
            t.blocks[0].y = pixelY;
            t.blocks[1].x = pixelX + 1 * SQUARE_SIZE;
            t.blocks[1].y = pixelY;
            t.blocks[2].x = pixelX + 1 * SQUARE_SIZE;
            t.blocks[2].y = pixelY + SQUARE_SIZE;
            t.blocks[3].x = pixelX + 2 * SQUARE_SIZE;
            t.blocks[3].y = pixelY + SQUARE_SIZE;
            break;
    }

    return t;
}

/**
 * @brief Shape Color Assignment System
 * @details Returns the appropriate color for each tetromino type based on
 *          the Catppuccin Mocha theme. Provides consistent visual identity
 *          for each piece type throughout the game.
 *
 * @param[in] shapeIndex    Piece type index (0-6 for standard pieces)
 * @return RGB565 color value for the specified shape
 *
 * @par Color Assignments:
 * - I-piece (0): Cyan - Represents flow and movement
 * - J-piece (1): Blue - Stable and trustworthy
 * - L-piece (2): Orange - Warm and energetic
 * - O-piece (3): Yellow - Cheerful and approachable
 * - S-piece (4): Green - Natural and calming
 * - T-piece (5): Purple - Signature Catppuccin accent
 * - Z-piece (6): Red - Strong and attention-grabbing
 *
 * @note Enhanced from Sample/KEIL/gameLogic.c with special piece support
 */
uint16_t tetris_game_get_shape_color(int shapeIndex) {
    switch (shapeIndex) {
        // Standard pieces
        case 0: return COLOR_CYAN;
        case 1: return COLOR_BLUE;
        case 2: return COLOR_ORANGE;
        case 3: return COLOR_YELLOW;
        case 4: return COLOR_GREEN;
        case 5: return COLOR_PURPLE;
        case 6: return COLOR_RED;


        default: return COLOR_WHITE; // default color
    }
}

/**
 * @brief Next Piece Generation System
 * @details Generates the next tetromino piece based on current game mode.
 *          Supports both standard 7-piece mode and extended mode with
 *          special pieces when easy mode is enabled.
 *
 * @par Generation Logic:
 * - Easy Mode: Selects from all available pieces (standard + special)
 * - Normal Mode: Selects only from standard 7-piece set
 * - Uses pseudo-random generation for fair distribution
 * - Prevents predictable patterns while maintaining randomness
 *
 * @par Future Enhancements:
 * - Bag randomization for guaranteed piece distribution
 * - Drought prevention algorithms
 * - Player preference weighting
 *
 * @note Enhanced from Sample/KEIL/gameLogic.c with mode-based selection
 */
void tetris_game_prepare_next_shape() {
        nextShapeIndex = rand() % TOTAL_SHAPES; // Choose from all shapes including special
}

/**
 * @brief Piece Promotion and Transition System
 * @details Promotes the next piece to become the current active piece and
 *          generates a new next piece. Maintains the piece preview system
 *          for strategic gameplay planning.
 *
 * @par Promotion Process:
 * 1. Transfer next piece index to current piece
 * 2. Generate new next piece using current game mode rules
 * 3. Update piece preview display
 * 4. Maintain game flow continuity
 *
 * @note Preserved from Sample/KEIL/gameLogic.c for proven functionality
 */
void tetris_game_promote_next_shape() {
    currentShapeIndex = nextShapeIndex;
    tetris_game_prepare_next_shape(); // Generate new next shape
}

/**
 * @brief New Tetromino Spawning System
 * @details Creates and positions a new tetromino at the top of the playfield.
 *          Handles the complete spawning process including piece creation,
 *          positioning, and next piece generation.
 *
 * @par Spawning Process:
 * 1. Promote next piece to current active piece
 * 2. Create tetromino at spawn position (top center)
 * 3. Apply appropriate color based on piece type
 * 4. Generate new next piece for preview
 * 5. Update game state for new piece
 *
 * @par Spawn Position:
 * - Horizontal: Center of playfield (SPAWN_X)
 * - Vertical: Top of playfield (SPAWN_Y)
 * - Positioned for optimal player visibility and control
 *
 * @note Enhanced from Sample/KEIL/gameLogic.c with improved positioning
 */
void tetris_game_spawn_new_tetromino() {
    // Promote the next shape to current
    currentShapeIndex = nextShapeIndex;

    // Create new shape at top center
    currentTetromino = tetris_game_create_tetromino(currentShapeIndex,
                                                    SPAWN_X, // Center horizontally
                                                    SPAWN_Y, // Top of grid
                                                    tetris_game_get_shape_color(currentShapeIndex));

    // Generate new next shape
    tetris_game_prepare_next_shape();
}

/*==============================================================================
 * COLLISION DETECTION AND MOVEMENT SYSTEM
 *============================================================================*/

/**
 * @brief Advanced Collision Detection Engine
 * @details Performs comprehensive collision detection for tetromino pieces
 *          against playfield boundaries and existing blocks. Uses optimized
 *          grid-based algorithms for real-time performance.
 *
 * @param[in] t    Pointer to tetromino structure to test
 * @return 1 if collision detected, 0 if position is valid
 *
 * @par Collision Detection Logic:
 * 1. Convert pixel coordinates to grid coordinates
 * 2. Check boundary constraints (left, right, bottom)
 * 3. Check occupied cell collisions in board array
 * 4. Handle edge cases and special conditions
 *
 * @par Boundary Specifications:
 * - Left boundary: Column 0 (reserved for border)
 * - Right boundary: Column BOARD_WIDTH_2D+1 (reserved for border)
 * - Bottom boundary: Row BOARD_HEIGHT_2D (reserved for border)
 * - Top boundary: No restriction (allows piece entry)
 *
 * @par Performance Optimizations:
 * - Early termination on first collision detected
 * - Efficient grid coordinate conversion
 * - Bounds checking before array access
 *
 * @note Enhanced from Sample/KEIL/gameLogic.c with improved boundary handling
 */
int tetris_game_check_collision(Tetromino *t) {
    int i;
    for (i = 0; i < t->block_count; i++) {
        // Use block_count instead of hardcoded 4
        int gridX = t->blocks[i].x / SQUARE_SIZE;
        int gridY = t->blocks[i].y / SQUARE_SIZE;

        // Check boundaries (updated conditions)
        if (gridX <= 0 || gridX >= BOARD_WIDTH_2D + 1 || gridY + 1 >= BOARD_HEIGHT_2D)
            return 1;
        // Check if cell is occupied (only if within vertical bounds)
        if (gridY >= 0 && board[gridY][gridX] != 0)
            return 1;
    }
    return 0;
}

/**
 * @brief Clockwise Rotation System
 * @details Implements tetromino rotation using standard rotation matrix
 *          mathematics. Includes collision detection and reversion for
 *          invalid rotations, with special handling for different piece types.
 *
 * @param[in,out] shape    Pointer to tetromino to rotate
 *
 * @par Rotation Algorithm:
 * 1. Calculate rotation around pivot point (typically block[1])
 * 2. Apply 90-degree clockwise rotation matrix transformation
 * 3. Test resulting position for collisions
 * 4. Revert to original state if collision detected
 *
 * @par Rotation Matrix (90° Clockwise):
 * ```
 * [x']   [ 0  1] [x]
 * [y'] = [-1  0] [y]
 * ```
 *
 * @par Special Cases:
 * - Single block pieces: No rotation applied
 * - Two-block diagonal pieces: Rotation disabled for visual consistency
 * - O-piece: Inherently rotation-invariant
 *
 * @par Wall Kick System:
 * - Basic collision reversion implemented
 * - Future enhancement: Advanced wall kick algorithms
 * - SRS (Super Rotation System) compatibility planned
 *
 * @note Enhanced from Sample/KEIL/gameLogic.c with special piece support
 */
void tetris_game_rotate_clockwise(Tetromino *shape) {
    // Don't rotate special pieces with only 1 block
    if (shape->block_count <= 1) return;

    // Don't rotate 2-block diagonal pieces (backslash and slash) - they look the same when rotated 180°
    if (shape->block_count == 2 && (currentShapeIndex == 9 || currentShapeIndex == 10)) return;

    Tetromino original = *shape;
    int i;
    for (i = 0; i < shape->block_count; i++) {
        // Use block_count
        int x = shape->blocks[i].x - original.blocks[1].x; // Pivot around second block
        int y = shape->blocks[i].y - original.blocks[1].y;
        shape->blocks[i].x = original.blocks[1].x - y;
        shape->blocks[i].y = original.blocks[1].y + x;
    }
    if (tetris_game_check_collision(shape)) {
        *shape = original; // Revert if collision
    }
}

/**
 * @brief Downward Movement System with Spawn Delay
 * @details Handles automatic and manual downward movement of the active
 *          tetromino. When a piece lands, implements a 300ms delay before
 *          spawning the next piece to allow players to see the locked piece.
 *
 * @par Movement Process:
 * 1. Create temporary tetromino moved down by one grid unit
 * 2. Test temporary position for collisions
 * 3. If valid: Update position and redraw piece
 * 4. If collision: Lock piece, clear lines, set spawn delay
 *
 * @par Spawn Delay System:
 * - When piece lands, set spawn_pending flag and release time
 * - Locked piece remains visible for SPAWN_DELAY_MS (300ms)
 * - Next piece spawning handled by game state loop
 * - Prevents immediate spawning for better visual feedback
 *
 * @note Enhanced from original with spawn delay mechanism for improved UX
 */
void tetris_game_move_down() {
    // If a spawn is pending, ignore further automatic drops to avoid re-locking
    // the same tetromino and repeatedly extending the spawn delay
    if (spawn_pending) return;

    // Create a temporary tetromino by copying the CURRENT (possibly rotated) tetromino
    Tetromino temp = currentTetromino;
    int i;

    // Move all blocks of the temporary tetromino down by SQUARE_SIZE
    for (i = 0; i < 4; i++) {
        temp.blocks[i].y += SQUARE_SIZE;
    }

    // Check collision with the TEMPORARY (rotated) tetromino
    if (!tetris_game_check_collision(&temp)) {
        // Erase current position
        tetris_game_erase_current_shape_rotate(currentX, currentY, BACKGROUND_COLOR, &currentTetromino);

        // Update Y position
        currentY += SQUARE_SIZE;

        // Update the actual currentTetromino's position
        currentTetromino = temp; // Preserve rotation state

        // Redraw at new position
        tetris_game_draw_current_shape_rotate(currentX, currentY, COLOR_ERASE, &currentTetromino);
    } else {
        // Handle collision (lock tetromino, check lines, etc.)
        tetris_game_lock_tetromino_to_board(&currentTetromino);
        int linesCleared = tetris_game_check_and_clear_lines();
        tetris_game_update_score(linesCleared);

        // Game Over Check (top 2 rows)
        int gameOver = 0;
        int col;
        for (col = 1; col <= BOARD_WIDTH_2D; col++) {
            if (board[1][col] != 0) {
                gameOver = 1;
                break;
            }
        }
        if (gameOver) {
            // Transition to game-over state
            current_state = GGWP;
            TIMER0->CTL &= ~(1 << 30); // Stop timers
            TIMER1->CTL &= ~(1 << 30);
        } else {
            // Request a delayed spawn so the locked piece remains visible briefly
            spawn_pending = 1;
            spawn_release_time = millis + SPAWN_DELAY_MS;
            // Ensure UI updates (board shows locked piece and next shape remains visible)
            needsRedraw = 1;
        }
    }
}

/**************************************************************************/ /**
 * @brief    Move active tetromino left by one grid position
 * @details  Implements horizontal movement with collision detection.
 *           Uses temporary tetromino to test movement validity before
 *           committing to position change. Preserves rotation state.
 *
 * @par Algorithm:
 * 1. Create temporary copy of current tetromino
 * 2. Apply leftward translation to all blocks
 * 3. Test collision with board boundaries and placed pieces
 * 4. If valid: erase old position, update coordinates, render new position
 * 5. Set redraw flag for UI update
 *
 * @par Performance: O(1) - Fixed 4-block iteration with early termination
 * @par Thread Safety: Not thread-safe - requires external synchronization
 *
 * @see tetris_game_check_collision() for collision detection algorithm
 * @see tetris_game_move_right() for symmetric right movement
 ******************************************************************************/
void tetris_game_move_left() {
    Tetromino temp = currentTetromino;
    int i;
    for (i = 0; i < 4; i++) {
        temp.blocks[i].x -= SQUARE_SIZE;
    }
    if (!tetris_game_check_collision(&temp)) {
        tetris_game_erase_current_shape_rotate(currentX, currentY, BACKGROUND_COLOR, &currentTetromino);
        currentX -= SQUARE_SIZE;
        currentTetromino = temp; // Update the currentTetromino's position
        tetris_game_draw_current_shape_rotate(currentX, currentY, COLOR_ERASE, &currentTetromino);
        needsRedraw = 1;
    }
}

/**************************************************************************/ /**
 * @brief    Move active tetromino right by one grid position
 * @details  Mirror implementation of leftward movement with rightward translation.
 *           Maintains identical collision detection and rendering pipeline.
 *
 * @par Design Pattern:
 * Follows same test-move-update-render pattern as move_left for consistency
 *
 * @par Optimization Note:
 * Could be refactored with move_left to share common logic via direction parameter
 ******************************************************************************/
void tetris_game_move_right() {
    Tetromino temp = currentTetromino;
    int i;
    for (i = 0; i < 4; i++) {
        temp.blocks[i].x += SQUARE_SIZE;
    }
    if (!tetris_game_check_collision(&temp)) {
        tetris_game_erase_current_shape_rotate(currentX, currentY, BACKGROUND_COLOR, &currentTetromino);
        currentX += SQUARE_SIZE;
        currentTetromino = temp; // Update the currentTetromino's position
        tetris_game_draw_current_shape_rotate(currentX, currentY, COLOR_ERASE, &currentTetromino);
        needsRedraw = 1;
    }
}

/**************************************************************************/ /**
 * @brief    Execute hard drop - instantly move tetromino to lowest valid position
 * @details  Implements instant drop mechanic with spawn delay system.
 *           When piece lands, implements 300ms delay before spawning next piece.
 *
 * @par Algorithm Complexity: O(h) where h is drop height
 * @par Critical Path: Drop → Lock → Clear Lines → Score → Set Spawn Delay
 *
 * @par Spawn Delay Integration:
 * - Locks piece immediately but delays next piece spawn
 * - Allows player to see locked piece for 300ms
 * - Maintains visual feedback consistency with normal drops
 *
 * @warning This function performs multiple state changes atomically.
 *          Interruption could leave game in inconsistent state.
 ******************************************************************************/
void tetris_game_hard_drop() {
    // If a spawn is pending, ignore hard drop to prevent interference
    if (spawn_pending) return;

    while (1) {
        // Create a temporary copy of the CURRENT (rotated) tetromino
        Tetromino temp = currentTetromino;
        int i;
        // Move all blocks down
        for (i = 0; i < 4; i++) {
            temp.blocks[i].y += SQUARE_SIZE;
        }
        // Check collision with the rotated shape
        if (tetris_game_check_collision(&temp)) break;
        // Erase using rotated state
        tetris_game_erase_current_shape_rotate(currentX, currentY, BACKGROUND_COLOR, &currentTetromino);
        currentY += SQUARE_SIZE;
        currentTetromino = temp; // Preserve rotation
        // Draw using rotated state
        tetris_game_draw_current_shape_rotate(currentX, currentY, COLOR_ERASE, &currentTetromino);
    }

    // Lock the piece to the board
    tetris_game_lock_tetromino_to_board(&currentTetromino);

    // Clear lines and update score
    int linesCleared = tetris_game_check_and_clear_lines();
    tetris_game_update_score(linesCleared);

    // Game Over Check (top 2 rows)
    int gameOver = 0;
    int col;
    for (col = 1; col <= BOARD_WIDTH_2D; col++) {
        if (board[1][col] != 0) {
            gameOver = 1;
            break;
        }
    }
    if (gameOver) {
        // Transition to game-over state
        current_state = GGWP;
        TIMER0->CTL &= ~(1 << 30); // Stop timers
        TIMER1->CTL &= ~(1 << 30);
    } else {
        // Request a delayed spawn so the locked piece remains visible briefly
        spawn_pending = 1;
        spawn_release_time = millis + SPAWN_DELAY_MS;
        needsRedraw = 1;
    }
}

/*==============================================================================
 * BOARD MANAGEMENT SUBSYSTEM
 *
 * @note Handles permanent game board state including piece locking,
 *       line detection/clearing, and board rendering. Uses 2D array
 *       representation for O(1) access and efficient memory usage.
 *============================================================================*/

/**************************************************************************/ /**
 * @brief    Lock active tetromino permanently to game board
 * @details  Transfers tetromino blocks from temporary active state to permanent
 *           board representation. Performs bounds checking and coordinate conversion.
 *
 * @param[in] t Pointer to tetromino to be locked
 *
 * @par Coordinate System:
 * - Screen coordinates (pixels) → Grid coordinates (array indices)
 * - Bounds: columns 1 to BOARD_WIDTH_2D, rows 1 to BOARD_HEIGHT_2D-1
 * - Border cells (row 0, col 0, etc.) reserved for collision detection
 *
 * @par Memory Layout:
 * Board array uses color values as occupancy indicators:
 * - 0 = empty cell
 * - >0 = occupied cell with piece color
 ******************************************************************************/
void tetris_game_lock_tetromino_to_board(Tetromino *t) {
    int i;
    for (i = 0; i < t->block_count; i++) {
        // Use block_count instead of hardcoded 4
        int gridX = t->blocks[i].x / SQUARE_SIZE;
        int gridY = t->blocks[i].y / SQUARE_SIZE;
        // Use the same bounds as drawing: columns 1 to BOARD_WIDTH_2D, rows 1 to BOARD_HEIGHT_2D-1
        if (gridY >= 1 && gridY < BOARD_HEIGHT_2D && gridX >= 1 && gridX < BOARD_WIDTH_2D + 1) {
            board[gridY][gridX] = t->color;
        }
    }
}

/**************************************************************************/ /**
 * @brief    Detect and clear completed horizontal lines with double blink effect
 * @details  Implements classic Tetris line clearing with enhanced visual effects.
 *           Scans board bottom-up, detects full rows, applies double blink feedback,
 *           and performs gravity simulation by shifting remaining blocks down.
 *
 * @return   Number of lines cleared (0-4 typically)
 *
 * @par Algorithm Complexity: O(h×w) where h=height, w=width
 * @par Visual Enhancement: Slow double blink effect for clear visibility
 * @par Physics Simulation: Gravity applied to floating blocks
 *
 * @par Critical Design Decision:
 * Bottom-up scanning with row index management prevents skipping rows
 * when multiple lines cleared simultaneously. Row counter only advances
 * when no line cleared at current position.
 ******************************************************************************/
int tetris_game_check_and_clear_lines() {
    int row;
    int col;
    int r;
    int linesCleared = 0;
    int fullRows[4]; // Track up to 4 full rows for simultaneous clearing
    int fullRowCount = 0;

    // First pass: identify all full rows
    for (row = BOARD_HEIGHT_2D - 2; row >= 1; row--) {
        // Scan from bottom to top
        int isFull = 1;
        // Check if current row is full (playable columns 1 to BOARD_WIDTH_2D)
        for (col = 1; col <= BOARD_WIDTH_2D; col++) {
            if (board[row][col] == 0) {
                isFull = 0;
                break;
            }
        }

        if (isFull && fullRowCount < 4) {
            fullRows[fullRowCount] = row;
            fullRowCount++;
        }
    }

    // If we found full rows, apply double blink effect
    if (fullRowCount > 0) {
        int blink;
        int i;

        // Double blink effect with much slower timing
        for (blink = 0; blink < 2; blink++) {
            // === BLINK TO WHITE ===
            for (i = 0; i < fullRowCount; i++) {
                row = fullRows[i];
                for (col = 1; col <= BOARD_WIDTH_2D; col++) {
                    uint16_t x = col * SQUARE_SIZE;
                    uint16_t y = row * SQUARE_SIZE;
                    tetris_display_filled_square(x, y, COLOR_WHITE, COLOR_BACKGROUND);
                }
            }

            // Much longer delay for white flash (more visible)
            for (volatile int delay = 0; delay < 300000; delay++);

            // === BLINK BACK TO ORIGINAL COLORS ===
            for (i = 0; i < fullRowCount; i++) {
                row = fullRows[i];
                for (col = 1; col <= BOARD_WIDTH_2D; col++) {
                    uint16_t x = col * SQUARE_SIZE;
                    uint16_t y = row * SQUARE_SIZE;
                    tetris_display_filled_square(x, y, board[row][col], COLOR_BACKGROUND);
                }
            }

            // Delay for original color flash (slightly shorter)
            for (volatile int delay = 0; delay < 200000; delay++);
        }

        // === FINAL DRAMATIC WHITE FLASH ===
        for (i = 0; i < fullRowCount; i++) {
            row = fullRows[i];
            for (col = 1; col <= BOARD_WIDTH_2D; col++) {
                uint16_t x = col * SQUARE_SIZE;
                uint16_t y = row * SQUARE_SIZE;
                tetris_display_filled_square(x, y, COLOR_WHITE, COLOR_BACKGROUND);
            }
        }

        // Longest final delay before clearing (dramatic pause)
        for (volatile int delay = 0; delay < 400000; delay++);

        // Now clear the lines by shifting rows down
        // Process from bottom to top to handle multiple line clears correctly
        for (i = fullRowCount - 1; i >= 0; i--) {
            row = fullRows[i];

            // Shift all rows above this one down by one
            for (r = row; r > 1; r--) {
                for (col = 1; col <= BOARD_WIDTH_2D; col++) {
                    board[r][col] = board[r - 1][col];
                }
            }

            // Clear the top playable row
            for (col = 1; col <= BOARD_WIDTH_2D; col++) {
                board[1][col] = 0;
            }

            // Adjust remaining full row indices since we shifted everything down
            int j;
            for (j = 0; j < i; j++) {
                if (fullRows[j] < row) {
                    fullRows[j]++;
                }
            }
        }

        linesCleared = fullRowCount;

        // Redraw the entire board after clearing
        tetris_game_draw_board();
    }

    return linesCleared;
}


/**************************************************************************/ /**
 * @brief    Render complete game board to display
 * @details  Performs full board redraw by clearing display area and
 *           rendering all occupied cells with their stored colors.
 *
 * @par Rendering Strategy:
 * 1. Clear entire board area with background color
 * 2. Iterate through occupied cells only
 * 3. Render each piece block with unified border styling
 *
 * @par Performance Note:
 * Full redraw approach trades CPU cycles for simplicity.
 * Could be optimized with dirty region tracking for large displays.
 ******************************************************************************/
void tetris_game_draw_board() {
    int row;
    int col;
    // EXACTLY match Sample/KEIL/gameLogic.c DrawBoard function
    LCD_BlankArea(
        SQUARE_SIZE, SQUARE_SIZE,
        BOARD_WIDTH_2D * SQUARE_SIZE,
        (BOARD_HEIGHT_2D * SQUARE_SIZE) - 20,
        COLOR_BACKGROUND
    );
    for (row = 1; row < BOARD_HEIGHT_2D; row++) {
        for (col = 1; col < BOARD_WIDTH_2D + 1; col++) {
            if (board[row][col] != 0) {
                uint16_t x = col * SQUARE_SIZE;
                uint16_t y = row * SQUARE_SIZE;
                tetris_display_filled_square(x, y, board[row][col], COLOR_BACKGROUND);
                // Piece color with unified background border
            }
        }
    }
}

/*==============================================================================
 * SCORING AND PROGRESSION SYSTEM
 *
 * @note Implements level-based difficulty progression with hardware timer
 *       integration for precise speed control. Scoring follows classic
 *       Tetris mechanics with exponential difficulty scaling.
 *============================================================================*/

/**************************************************************************/ /**
 * @brief    Update game score and handle level progression
 * @details  Adds points to current score and triggers level advancement
 *           when threshold reached. Automatically adjusts game speed via
 *           hardware timer reconfiguration.
 *
 * @param[in] points Points to add to current score
 *
 * @par Level Progression Formula:
 * level = (score / POINTS_PER_LEVEL) + 1, capped at MAX_LEVEL
 *
 * @par Speed Control:
 * Each level change triggers timer reconfiguration for faster piece drops
 ******************************************************************************/
void tetris_game_update_score(uint32_t points) {
    score += points;
    uint8_t newLevel = (score / POINTS_PER_LEVEL) + 1;
    if (newLevel > MAX_LEVEL) newLevel = MAX_LEVEL;
    if (newLevel != level) {
        level = newLevel;
        tetris_game_timer1_set_interval_by_level(level);
        needsRedraw = 1; // Force UI update for new level
    }
    needsRedraw = 1; // Force UI update for new score
}

/**************************************************************************/ /**
 * @brief    Configure hardware timer for level-based game speed
 * @details  Sets Timer1 compare register to control piece drop interval.
 *           Higher levels use smaller intervals for faster gameplay.
 *
 * @param[in] level Current game level (1-10)
 *
 * @par Hardware Integration:
 * Directly manipulates TIMER1->CMP register using pre-calculated values
 * from level_cmp[] lookup table for optimal performance.
 ******************************************************************************/
void tetris_game_timer1_set_interval_by_level(uint8_t level) {
    if (level < 1) level = 1;
    if (level > 10) level = 10;

    TIMER1->CMP = level_cmp[level];
}

/*==============================================================================
 * HIGH SCORE MANAGEMENT SYSTEM
 *
 * @note Maintains persistent high score table with automatic ranking.
 *       Uses insertion sort algorithm for score placement efficiency.
 *============================================================================*/

/**************************************************************************/ /**
 * @brief    Insert new score into high score table
 * @details  Maintains sorted high score list using insertion sort algorithm.
 *           Automatically shifts lower scores down and inserts new score
 *           at appropriate position.
 *
 * @param[in] newScore Score value to potentially add to high score table
 *
 * @par Algorithm: Insertion Sort - O(n) worst case, O(1) best case
 * @par Memory Management: Fixed-size array with automatic overflow handling
 ******************************************************************************/
void tetris_game_save_high_score(uint32_t newScore) {
    int i;
    int j;
    for (i = 0; i < MAX_HIGH_SCORES; i++) {
        if (newScore > highScores[i]) {
            for (j = MAX_HIGH_SCORES - 1; j > i; j--) {
                highScores[j] = highScores[j - 1];
            }
            highScores[i] = newScore;
            break;
        }
    }
}

/**************************************************************************/ /**
 * @brief    Display high score table on screen
 * @details  Renders formatted high score list with ranking numbers.
 *           Clears entire screen and displays centered score table.
 *
 * @par Display Format:
 * "HIGH SCORES" title followed by numbered list of scores
 * Uses sprintf for number formatting and LCD_PutString for rendering
 ******************************************************************************/
void tetris_game_display_high_scores(void) {
    LCD_BlankArea(0, 0, LCD_W, LCD_H, COLOR_BACKGROUND);
    LCD_PutString(50, 50, (uint8_t *) "HIGH SCORES", COLOR_WHITE, COLOR_BACKGROUND);
    char buffer[32];
    int y = 80;
    int i;
    for (i = 0; i < MAX_HIGH_SCORES; i++) {
        sprintf(buffer, "%d. %u", i + 1, highScores[i]);
        LCD_PutString(50, y, (uint8_t *) buffer, COLOR_WHITE, COLOR_BACKGROUND);
        y += 20;
    }
}

/*==============================================================================
 * RENDERING SUBSYSTEM - DISPLAY ABSTRACTION LAYER
 *
 * @note Provides abstraction between game logic and display hardware.
 *       Handles tetromino rendering, erasing, and visual state management.
 *       All functions bridge to tetris_display module for hardware control.
 *============================================================================*/

/**************************************************************************/ /**
 * @brief    Render tetromino shape to display
 * @details  Core rendering function that draws all blocks of a tetromino
 *           with specified border color. Uses block_count for flexibility.
 *
 * @param[in] shape Tetromino structure containing block positions and color
 * @param[in] borderColor Color for block borders
 *
 * @par Flexibility: Uses shape.block_count instead of hardcoded 4 blocks
 * @par Hardware Abstraction: Delegates to tetris_display_filled_square()
 ******************************************************************************/
void tetris_game_draw_tetromino(Tetromino shape, uint16_t borderColor) {
    int i;
    for (i = 0; i < shape.block_count; i++) {
        // Use block_count instead of hardcoded 4
        tetris_display_filled_square(shape.blocks[i].x, shape.blocks[i].y, shape.color, borderColor);
    }
}

/**************************************************************************/ /**
 * @brief    Draw current tetromino at specified position
 * @details  Creates fresh tetromino instance and renders it.
 *           Used for initial piece rendering and position updates.
 *
 * @param[in] x X coordinate for tetromino center
 * @param[in] y Y coordinate for tetromino center
 * @param[in] borderColor Border color for rendered blocks
 * @param[out] currentTetromino Pointer to tetromino structure to update
 ******************************************************************************/
void tetris_game_draw_current_shape(int x, int y, uint16_t borderColor, Tetromino *currentTetromino) {
    *currentTetromino = tetris_game_create_tetromino(currentShapeIndex, x, y,
                                                     tetris_game_get_shape_color(currentShapeIndex));
    tetris_game_draw_tetromino(*currentTetromino, borderColor);
}

/**************************************************************************/ /**
 * @brief    Erase current tetromino from display
 * @details  Creates background-colored version of tetromino and renders it
 *           to effectively erase the piece from display.
 *
 * @par Erasing Strategy: Overdraw with background color
 ******************************************************************************/
void tetris_game_erase_current_shape(int x, int y, uint16_t borderColor, Tetromino *currentTetromino) {
    *currentTetromino = tetris_game_create_tetromino(currentShapeIndex, x, y, BACKGROUND_COLOR);
    tetris_game_draw_tetromino(*currentTetromino, BACKGROUND_COLOR);
}

/**************************************************************************/ /**
 * @brief    Draw current tetromino preserving rotation state
 * @details  Renders tetromino using existing rotation state rather than
 *           creating new instance. Critical for rotation operations.
 *
 * @par Usage: Post-rotation rendering, movement updates
 ******************************************************************************/
void tetris_game_draw_current_shape_rotate(int x, int y, uint16_t borderColor, Tetromino *currentTetromino) {
    tetris_game_draw_tetromino(*currentTetromino, borderColor);
}

/**************************************************************************/ /**
 * @brief    Erase current tetromino preserving rotation state
 * @details  Temporarily changes color to background, renders for erasing,
 *           then restores original color. Maintains rotation state integrity.
 *
 * @par Color Management: Preserves original color through temporary change
 ******************************************************************************/
void tetris_game_erase_current_shape_rotate(int x, int y, uint16_t borderColor, Tetromino *currentTetromino) {
    uint16_t originalColor = currentTetromino->color;
    currentTetromino->color = BACKGROUND_COLOR;
    tetris_game_draw_tetromino(*currentTetromino, BACKGROUND_COLOR);
    currentTetromino->color = originalColor;
}

/**************************************************************************/ /**
 * @brief    Draw next piece preview
 * @details  Renders upcoming tetromino in preview area.
 *           Creates fresh instance at specified preview coordinates.
 ******************************************************************************/
void tetris_game_draw_next_shape(int x, int y, uint16_t borderColor, Tetromino *nextTetromino) {
    *nextTetromino = tetris_game_create_tetromino(nextShapeIndex, x, y, tetris_game_get_shape_color(nextShapeIndex));
    tetris_game_draw_tetromino(*nextTetromino, borderColor);
}

/**************************************************************************/ /**
 * @brief    Erase next piece preview
 * @details  Removes next piece from preview area by overdrawing with
 *           background color.
 ******************************************************************************/
void tetris_game_erase_next_shape(int x, int y, uint16_t borderColor, Tetromino *nextTetromino) {
    *nextTetromino = tetris_game_create_tetromino(nextShapeIndex, x, y, COLOR_BACKGROUND);
    tetris_game_draw_tetromino(*nextTetromino, COLOR_BACKGROUND);
}

/*==============================================================================
 * GHOST PIECE PREVIEW SYSTEM
 *
 * @note Advanced gameplay feature showing where current piece would land.
 *       Provides visual assistance for precise placement. Integrates with
 *       easy mode settings for optional enhancement.
 *============================================================================*/

/**************************************************************************/ /**
 * @brief    Calculate landing position for current tetromino
 * @details  Simulates downward movement until collision detected.
 *           Returns Y coordinate where piece would naturally settle.
 *
 * @return   Y coordinate of ghost piece position
 *
 * @par Algorithm: Iterative collision testing with downward translation
 * @par Performance: O(h) where h is drop height
 * @par Integration: Respects easy mode setting for feature toggle
 ******************************************************************************/
int tetris_game_calculate_ghost_position(void) {
    if (!tetris_states_get_easy_mode_enabled()) {
        return currentY; // Return current position if ghost mode is disabled
    }

    // Create a copy of the current tetromino
    Tetromino temp = currentTetromino;
    int ghostY = currentY;

    // Move the piece down until it would collide
    while (1) {
        // Move all blocks down by one square
        int i;
        for (i = 0; i < temp.block_count; i++) {
            temp.blocks[i].y += SQUARE_SIZE;
        }

        // Check if this position would cause a collision
        if (tetris_game_check_collision(&temp)) {
            break; // Stop at the last valid position
        }

        ghostY += SQUARE_SIZE;
    }

    return ghostY;
}

/**************************************************************************/ /**
 * @brief    Render ghost piece preview
 * @details  Draws semi-transparent version of current piece at calculated
 *           landing position. Provides visual drop preview for enhanced gameplay.
 *
 * @par Visual Design: Uses COLOR_OVERLAY0 for transparency effect
 * @par Optimization: Skips rendering if ghost position equals current position
 ******************************************************************************/
void tetris_game_draw_ghost_piece(void) {
    if (!tetris_states_get_easy_mode_enabled()) {
        return; // Don't draw if ghost mode is disabled
    }

    int ghostY = tetris_game_calculate_ghost_position();

    // Don't draw ghost if it's at the same position as current piece
    if (ghostY == currentY) {
        return;
    }

    // Create a ghost version of the current tetromino at the calculated position
    Tetromino ghostTetromino = tetris_game_create_tetromino(currentShapeIndex, currentX, ghostY,
                                                            tetris_game_get_shape_color(currentShapeIndex));

    // Copy the rotation state of the current piece
    ghostTetromino = currentTetromino;

    // Update positions to ghost position
    int yDiff = ghostY - currentY;
    int i;
    for (i = 0; i < ghostTetromino.block_count; i++) {
        ghostTetromino.blocks[i].y = currentTetromino.blocks[i].y + yDiff;
    }

    // Draw ghost piece with a dimmed/transparent effect (using overlay color)
    for (i = 0; i < ghostTetromino.block_count; i++) {
        tetris_display_filled_square(ghostTetromino.blocks[i].x, ghostTetromino.blocks[i].y,
                                     COLOR_OVERLAY0, COLOR_BACKGROUND);
    }
}

/**************************************************************************/ /**
 * @brief    Remove ghost piece from display
 * @details  Erases ghost piece by overdrawing with background color.
 *           Maintains same position calculation logic as draw function.
 *
 * @par Consistency: Uses identical positioning logic as draw function
 * @par Efficiency: Early returns for disabled mode and overlapping positions
 ******************************************************************************/
void tetris_game_erase_ghost_piece(void) {
    if (!tetris_states_get_easy_mode_enabled()) {
        return; // Don't erase if ghost mode is disabled
    }

    int ghostY = tetris_game_calculate_ghost_position();

    // Don't erase if it's at the same position as current piece
    if (ghostY == currentY) {
        return;
    }

    // Create a ghost version of the current tetromino at the calculated position
    Tetromino ghostTetromino = currentTetromino;

    // Update positions to ghost position
    int yDiff = ghostY - currentY;
    int i;
    for (i = 0; i < ghostTetromino.block_count; i++) {
        ghostTetromino.blocks[i].y = currentTetromino.blocks[i].y + yDiff;
    }

    // Erase ghost piece by drawing with background color
    for (i = 0; i < ghostTetromino.block_count; i++) {
        tetris_display_filled_square(ghostTetromino.blocks[i].x, ghostTetromino.blocks[i].y,
                                     COLOR_BACKGROUND, COLOR_BACKGROUND);
    }
}

/*==============================================================================
 * HIGH SCORE RETRIEVAL FUNCTION
 *============================================================================*/

/**
 * @brief    Get current highest score from high score table
 * @details  Returns the top score from the high score array for display
 *           in the sidebar during gameplay.
 *
 * @return   Highest score value (0 if no scores recorded)
 *
 * @par Usage: Called by display functions to show current high score
 * @par Thread Safety: Read-only access to global highScores array
 */
uint32_t tetris_game_get_highest_score(void) {
    return highScores[0]; // First element is always the highest due to insertion sort
}

/*==============================================================================
 * END OF TETRIS GAME MODULE IMPLEMENTATION
 *============================================================================*/
