#include "tetris_game.h"
#include "game_state.h"
#include "NuMicro.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>

// External game state variable (from main.c)
extern volatile Game_State current_state;

// ============================================================================
// GLOBAL VARIABLES (Reused from Sample/KEIL/gameLogic.c)
// ============================================================================

uint32_t highScores[MAX_HIGH_SCORES] = {0};
uint32_t score = 0;
uint8_t level = 1;
int board[BOARD_HEIGHT_2D][BOARD_WIDTH_2D] = {0};
Tetromino currentTetromino;
Tetromino nextTetromino;
int nextShapeIndex = -1;
int currentShapeIndex = -1;
int currentX, currentY;
int needsRedraw = 1;

// Level timing - REUSED from Sample/KEIL/gameLogic.c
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
    599999   // Level 10: 0.05s
};

// All shapes in default orientation - REUSED from Sample/KEIL/gameLogic.c
Tetromino shapes[7] = {
    {{{0,0}, {1,0}, {2,0}, {3,0}}, COLOR_CYAN},     // I
    {{{0,0}, {0,1}, {1,1}, {2,1}}, COLOR_BLUE},     // J
    {{{0,1}, {1,1}, {2,1}, {2,0}}, COLOR_ORANGE},   // L
    {{{0,0}, {1,0}, {0,1}, {1,1}}, COLOR_YELLOW},   // O (no rotation)
    {{{1,0}, {2,0}, {0,1}, {1,1}}, COLOR_GREEN},    // S
    {{{0,0}, {1,0}, {2,0}, {1,1}}, COLOR_PURPLE},   // T
    {{{0,0}, {1,0}, {1,1}, {2,1}}, COLOR_RED}       // Z
};

// ============================================================================
// INITIALIZATION FUNCTIONS
// ============================================================================

void tetris_game_init(void)
{
    // Initialize game state
    score = 0;
    level = 1;
    needsRedraw = 1;
    currentShapeIndex = -1;
    nextShapeIndex = -1;
    
    // Clear board
    memset(board, 0, sizeof(board));
    
    // Initialize random seed (you may want to use a better seed)
    // srand(time(NULL)); // If you have time.h available
    
    // Prepare first shapes
    tetris_game_prepare_next_shape();
    tetris_game_spawn_new_tetromino();
}

// ============================================================================
// SHAPE CREATION AND MANAGEMENT (Reused from Sample/KEIL/gameLogic.c)
// ============================================================================

// Create tetromino - REUSED from Sample/KEIL/gameLogic.c
Tetromino tetris_game_create_tetromino(int shapeIndex, uint16_t pixelX, uint16_t pixelY, uint16_t color) 
{
    Tetromino t;
    t.color = color;
    
    switch (shapeIndex) {
        case 0: // I-shape (horizontal)
            t.blocks[0].x = pixelX + 0*SQUARE_SIZE; t.blocks[0].y = pixelY;
            t.blocks[1].x = pixelX + 1*SQUARE_SIZE; t.blocks[1].y = pixelY;
            t.blocks[2].x = pixelX + 2*SQUARE_SIZE; t.blocks[2].y = pixelY;
            t.blocks[3].x = pixelX + 3*SQUARE_SIZE; t.blocks[3].y = pixelY;
            break;
            
        case 1: // J-shape
            t.blocks[0].x = pixelX + 0*SQUARE_SIZE; t.blocks[0].y = pixelY;
            t.blocks[1].x = pixelX + 0*SQUARE_SIZE; t.blocks[1].y = pixelY + SQUARE_SIZE;
            t.blocks[2].x = pixelX + 1*SQUARE_SIZE; t.blocks[2].y = pixelY + SQUARE_SIZE;
            t.blocks[3].x = pixelX + 2*SQUARE_SIZE; t.blocks[3].y = pixelY + SQUARE_SIZE;
            break;
            
        case 2: // L-shape
            t.blocks[0].x = pixelX + 2*SQUARE_SIZE; t.blocks[0].y = pixelY;
            t.blocks[1].x = pixelX + 0*SQUARE_SIZE; t.blocks[1].y = pixelY + SQUARE_SIZE;
            t.blocks[2].x = pixelX + 1*SQUARE_SIZE; t.blocks[2].y = pixelY + SQUARE_SIZE;
            t.blocks[3].x = pixelX + 2*SQUARE_SIZE; t.blocks[3].y = pixelY + SQUARE_SIZE;
            break;
            
        case 3: // O-shape
            t.blocks[0].x = pixelX + 0*SQUARE_SIZE; t.blocks[0].y = pixelY;
            t.blocks[1].x = pixelX + 1*SQUARE_SIZE; t.blocks[1].y = pixelY;
            t.blocks[2].x = pixelX + 0*SQUARE_SIZE; t.blocks[2].y = pixelY + SQUARE_SIZE;
            t.blocks[3].x = pixelX + 1*SQUARE_SIZE; t.blocks[3].y = pixelY + SQUARE_SIZE;
            break;
            
        case 4: // S-shape
            t.blocks[0].x = pixelX + 1*SQUARE_SIZE; t.blocks[0].y = pixelY;
            t.blocks[1].x = pixelX + 2*SQUARE_SIZE; t.blocks[1].y = pixelY;
            t.blocks[2].x = pixelX + 0*SQUARE_SIZE; t.blocks[2].y = pixelY + SQUARE_SIZE;
            t.blocks[3].x = pixelX + 1*SQUARE_SIZE; t.blocks[3].y = pixelY + SQUARE_SIZE;
            break;
            
        case 5: // T-shape
            t.blocks[0].x = pixelX + 0*SQUARE_SIZE; t.blocks[0].y = pixelY;
            t.blocks[1].x = pixelX + 1*SQUARE_SIZE; t.blocks[1].y = pixelY;
            t.blocks[2].x = pixelX + 2*SQUARE_SIZE; t.blocks[2].y = pixelY;
            t.blocks[3].x = pixelX + 1*SQUARE_SIZE; t.blocks[3].y = pixelY + SQUARE_SIZE;
            break;
            
        case 6: // Z-shape
            t.blocks[0].x = pixelX + 0*SQUARE_SIZE; t.blocks[0].y = pixelY;
            t.blocks[1].x = pixelX + 1*SQUARE_SIZE; t.blocks[1].y = pixelY;
            t.blocks[2].x = pixelX + 1*SQUARE_SIZE; t.blocks[2].y = pixelY + SQUARE_SIZE;
            t.blocks[3].x = pixelX + 2*SQUARE_SIZE; t.blocks[3].y = pixelY + SQUARE_SIZE;
            break;
    }
    
    return t;
}

// Get shape color - REUSED from Sample/KEIL/gameLogic.c
uint16_t tetris_game_get_shape_color(int shapeIndex) 
{
    switch(shapeIndex) {
        case 0: return COLOR_CYAN;
        case 1: return COLOR_BLUE;
        case 2: return COLOR_ORANGE;
        case 3: return COLOR_YELLOW;
        case 4: return COLOR_GREEN;
        case 5: return COLOR_PURPLE;
        case 6: return COLOR_RED;
        case 7: return BACKGROUND_COLOR;
        default: return COLOR_WHITE; // default color
    }
}

// Prepare next shape - REUSED from Sample/KEIL/gameLogic.c
void tetris_game_prepare_next_shape() 
{
    nextShapeIndex = rand() % 7;
}

// Promote next shape - REUSED from Sample/KEIL/gameLogic.c
void tetris_game_promote_next_shape() 
{
    currentShapeIndex = nextShapeIndex;
    tetris_game_prepare_next_shape(); // Generate new next shape
}

// Spawn new tetromino - REUSED from Sample/KEIL/gameLogic.c
void tetris_game_spawn_new_tetromino() 
{
    // Promote the next shape to current
    currentShapeIndex = nextShapeIndex;
    
    // Create new shape at top center
    currentTetromino = tetris_game_create_tetromino(currentShapeIndex, 
                                                   SPAWN_X,  // Center horizontally
                                                   SPAWN_Y,  // Top of grid
                                                   tetris_game_get_shape_color(currentShapeIndex));
    
    // Generate new next shape
    tetris_game_prepare_next_shape();
}

// ============================================================================
// COLLISION DETECTION AND MOVEMENT (Reused from Sample/KEIL/gameLogic.c)
// ============================================================================

// Check collision - REUSED from Sample/KEIL/gameLogic.c
int tetris_game_check_collision(Tetromino *t) 
{
    int i;
    for (i = 0; i < 4; i++) {
        int gridX = t->blocks[i].x / SQUARE_SIZE;
        int gridY = t->blocks[i].y / SQUARE_SIZE;

        // Check boundaries (updated conditions)
        if (gridX <= 0 || gridX >= BOARD_WIDTH_2D+1|| gridY + 1 >= BOARD_HEIGHT_2D)
            return 1;
        // Check if cell is occupied (only if within vertical bounds)
        if (gridY >= 0 && board[gridY][gridX] != 0)
            return 1;
    }
    return 0;
}

// Rotate clockwise - REUSED from Sample/KEIL/gameLogic.c
void tetris_game_rotate_clockwise(Tetromino* shape) 
{
    Tetromino original = *shape;
    int i;
    for (i = 0; i < 4; i++) {
        int x = shape->blocks[i].x - original.blocks[1].x; // Pivot around second block
        int y = shape->blocks[i].y - original.blocks[1].y;
        shape->blocks[i].x = original.blocks[1].x - y;
        shape->blocks[i].y = original.blocks[1].y + x;
    }
    if (tetris_game_check_collision(shape)) {
        *shape = original; // Revert if collision
    }
}

// Move tetromino down - REUSED from Sample/KEIL/gameLogic.c
void tetris_game_move_down() 
{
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
        int row, col;
        for (row = 0; row <= BOARD_HEIGHT_2D; row++) {
            for (col = 0; col <= BOARD_WIDTH_2D; col++) {
                if (board[1][col] != 0 && board[4][col] != 0) {
                    gameOver = 1;
                    break;
                }
                else{
                    continue;
                }
            }
            if (gameOver) break;
        }
        if (gameOver) {
            // Transition to game-over state
            current_state = GGWP;
            TIMER0->CTL &= ~(1 << 30); // Stop timers
            TIMER1->CTL &= ~(1 << 30);
        } else {
            // Normal shape promotion
            tetris_game_erase_next_shape(175, 45, COLOR_BACKGROUND, &nextTetromino);
            tetris_game_promote_next_shape();
            tetris_game_draw_next_shape(175, 45, COLOR_BACKGROUND, &nextTetromino); // Immediately draw new next shape with unified border
            currentX = SPAWN_X;
            currentY = SPAWN_Y;
            currentTetromino = tetris_game_create_tetromino(currentShapeIndex, currentX, currentY, 
                                                          tetris_game_get_shape_color(currentShapeIndex));
            needsRedraw = 1; // Ensure UI updates including next shape
        }
    }
}

// Move tetromino left - REUSED from Sample/KEIL/gameLogic.c
void tetris_game_move_left() 
{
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

// Move tetromino right - REUSED from Sample/KEIL/gameLogic.c
void tetris_game_move_right() 
{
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

// Hard drop - REUSED from Sample/KEIL/gameLogic.c
void tetris_game_hard_drop() 
{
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
    tetris_game_lock_tetromino_to_board(&currentTetromino);
    
    // Add line clearing logic that was missing from Sample project
    int linesCleared = tetris_game_check_and_clear_lines();
    tetris_game_update_score(linesCleared);
    
    tetris_game_erase_next_shape(175, 45, COLOR_BACKGROUND, &nextTetromino);
    tetris_game_promote_next_shape();
    tetris_game_draw_next_shape(175, 45, COLOR_BACKGROUND, &nextTetromino); // Immediately draw new next shape with unified border
    currentX = SPAWN_X;
    currentY = SPAWN_Y;
    currentTetromino = tetris_game_create_tetromino(currentShapeIndex, currentX, currentY, 
                                                   tetris_game_get_shape_color(currentShapeIndex));
    needsRedraw = 1;
}

// ============================================================================
// BOARD MANAGEMENT (Reused from Sample/KEIL/gameLogic.c)
// ============================================================================

// Lock tetromino to board - REUSED from Sample/KEIL/gameLogic.c
void tetris_game_lock_tetromino_to_board(Tetromino* t) 
{
    int i;
    for (i = 0; i < 4; i++) {
        int gridX = t->blocks[i].x / SQUARE_SIZE;
        int gridY = t->blocks[i].y / SQUARE_SIZE;
        // Use the same bounds as drawing: columns 1 to BOARD_WIDTH_2D, rows 1 to BOARD_HEIGHT_2D-1
        if (gridY >= 1 && gridY < BOARD_HEIGHT_2D && gridX >= 1 && gridX < BOARD_WIDTH_2D + 1) {
            board[gridY][gridX] = t->color;
        }
    }
}

// Check and clear lines - REUSED from Sample/KEIL/gameLogic.c
int tetris_game_check_and_clear_lines() 
{
    int row;
    int col;
    int r;
    int linesCleared = 0;
    // Check from bottom to top, matching the drawing coordinate system
    for (row = BOARD_HEIGHT_2D - 1; row >= 1; row--) {
        int isFull = 1;
        // Check columns 1 to BOARD_WIDTH_2D (matching the drawing loop exactly)
        for (col = 1; col < BOARD_WIDTH_2D + 1; col++) {
            if (board[row][col] == 0) {
                isFull = 0;
                break;
            }
        }
        if (isFull) {
            // Visual effect: Flash the line before clearing
            for (col = 1; col < BOARD_WIDTH_2D + 1; col++) {
                uint16_t x = col * SQUARE_SIZE;
                uint16_t y = row * SQUARE_SIZE;
                tetris_display_filled_square(x, y, COLOR_WHITE, COLOR_BACKGROUND); // White flash with unified background border
            }
            // Brief delay for visual effect
            for (int i = 0; i < 100000; i++);
            
            // Shift rows above down by 1
            for (r = row; r > 0; r--) {
                memcpy(board[r], board[r - 1], sizeof(board[r]));
            }
            // Clear the top row
            memset(board[0], 0, sizeof(board[0]));
            linesCleared++;
            ++row; // Re-check the same row index after shift
            
            // Redraw the board after clearing
            tetris_game_draw_board();
        }
    }
    return linesCleared;
}

// Draw board - REUSED from Sample/KEIL/gameLogic.c
void tetris_game_draw_board() 
{
    int row;
    int col;
    // EXACTLY match Sample/KEIL/gameLogic.c DrawBoard function
    LCD_BlankArea(
        SQUARE_SIZE, SQUARE_SIZE, 
        BOARD_WIDTH_2D * SQUARE_SIZE, 
        (BOARD_HEIGHT_2D * SQUARE_SIZE) - 20 , 
        COLOR_BACKGROUND
    );
    for (row = 1; row < BOARD_HEIGHT_2D; row++) {
        for (col = 1; col < BOARD_WIDTH_2D+1; col++) {
            if (board[row][col] != 0) {
                uint16_t x = col * SQUARE_SIZE;
                uint16_t y = row * SQUARE_SIZE;
                tetris_display_filled_square(x, y, board[row][col], COLOR_BACKGROUND); // Piece color with unified background border
            }
        }
    }
}

// ============================================================================
// SCORING AND LEVEL (Reused from Sample/KEIL/gameLogic.c)
// ============================================================================

// Update score - REUSED from Sample/KEIL/gameLogic.c
void tetris_game_update_score(uint32_t points) 
{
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

// Set timer interval by level - REUSED from Sample/KEIL/gameLogic.c
void tetris_game_timer1_set_interval_by_level(uint8_t level)
{
    if (level < 1) level = 1;
    if (level > 10) level = 10;

    TIMER1->CMP = level_cmp[level];
}

// ============================================================================
// HIGH SCORES (Reused from Sample/KEIL/gameLogic.c)
// ============================================================================

// Save high score - REUSED from Sample/KEIL/gameLogic.c
void tetris_game_save_high_score(uint32_t newScore) 
{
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

// Display high scores - REUSED from Sample/KEIL/gameLogic.c
void tetris_game_display_high_scores(void) 
{
    LCD_BlankArea(0, 0, LCD_W, LCD_H, COLOR_BACKGROUND);
    LCD_PutString(50, 50, (uint8_t *)"HIGH SCORES", COLOR_WHITE, COLOR_BACKGROUND);
    char buffer[32];
    int y = 80;
    int i;
    for (i = 0; i < MAX_HIGH_SCORES; i++) {
        sprintf(buffer, "%d. %u", i + 1, highScores[i]);
        LCD_PutString(50, y, (uint8_t *)buffer, COLOR_WHITE, COLOR_BACKGROUND);
        y += 20;
    }
}

// ============================================================================
// DRAWING HELPER FUNCTIONS (Bridge to display module)
// ============================================================================

// Draw tetromino - REUSED from Sample/KEIL/gameLogic.c
void tetris_game_draw_tetromino(Tetromino shape, uint16_t borderColor) 
{
    int i;
    for (i = 0; i < 4; i++) {
        tetris_display_filled_square(shape.blocks[i].x, shape.blocks[i].y, shape.color, borderColor);
    }
}

// Draw current shape - REUSED from Sample/KEIL/gameLogic.c
void tetris_game_draw_current_shape(int x, int y, uint16_t borderColor, Tetromino* currentTetromino) 
{
    *currentTetromino = tetris_game_create_tetromino(currentShapeIndex, x, y, tetris_game_get_shape_color(currentShapeIndex));
    tetris_game_draw_tetromino(*currentTetromino, borderColor);
}

// Erase current shape - REUSED from Sample/KEIL/gameLogic.c
void tetris_game_erase_current_shape(int x, int y, uint16_t borderColor, Tetromino* currentTetromino) 
{
    *currentTetromino = tetris_game_create_tetromino(currentShapeIndex, x, y, BACKGROUND_COLOR);
    tetris_game_draw_tetromino(*currentTetromino, BACKGROUND_COLOR);
}

// Draw current shape rotate - REUSED from Sample/KEIL/gameLogic.c
void tetris_game_draw_current_shape_rotate(int x, int y, uint16_t borderColor, Tetromino* currentTetromino) 
{
    tetris_game_draw_tetromino(*currentTetromino, borderColor);
}

// Erase current shape rotate - REUSED from Sample/KEIL/gameLogic.c
void tetris_game_erase_current_shape_rotate(int x, int y, uint16_t borderColor, Tetromino* currentTetromino) 
{
    uint16_t originalColor = currentTetromino->color;
    currentTetromino->color = BACKGROUND_COLOR;
    tetris_game_draw_tetromino(*currentTetromino, BACKGROUND_COLOR);
    currentTetromino->color = originalColor;
}

// Draw next shape - REUSED from Sample/KEIL/gameLogic.c
void tetris_game_draw_next_shape(int x, int y, uint16_t borderColor, Tetromino* nextTetromino) 
{
    *nextTetromino = tetris_game_create_tetromino(nextShapeIndex, x, y, tetris_game_get_shape_color(nextShapeIndex));
    tetris_game_draw_tetromino(*nextTetromino, borderColor);
}

// Erase next shape - REUSED from Sample/KEIL/gameLogic.c
void tetris_game_erase_next_shape(int x, int y, uint16_t borderColor, Tetromino* nextTetromino) 
{
    *nextTetromino = tetris_game_create_tetromino(nextShapeIndex, x, y, COLOR_BACKGROUND);
    tetris_game_draw_tetromino(*nextTetromino, COLOR_BACKGROUND);
}
