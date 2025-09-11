#include "tetris_display.h"

// ============================================================================
// BASIC DRAWING FUNCTIONS (Reused from Sample/KEIL/gameLoop.c)
// ============================================================================

// Draw a Picture - REUSED from Sample/KEIL/gameLoop.c
void tetris_display_picture(uint16_t x, uint16_t y, uint16_t width, uint16_t height, const uint16_t *img)
{
    uint32_t i;
    LCD_SetWindow(x, x + width - 1, y, y + height - 1);
    for (i = 0; i < width * height; i++) {
        LCD_WR_DATA(img[i]);
    }
}

// Draw filled square - REUSED from Sample/KEIL/gameLoop.c
void tetris_display_filled_square(uint16_t x, uint16_t y, uint16_t fillColor, uint16_t borderColor) 
{
    uint16_t i;
    // Draw full 10x10 square in border color
    LCD_SetWindow(x, x + SQUARE_SIZE - 1, y, y + SQUARE_SIZE - 1);
    for (i = 0; i < SQUARE_SIZE * SQUARE_SIZE; i++) {
        LCD_WR_DATA(borderColor);
    }

    // Draw smaller 8x8 filled square inside (1-pixel margin)
    LCD_SetWindow(x + 1, x + SQUARE_SIZE - 2, y + 1, y + SQUARE_SIZE - 2);
    for (i = 0; i < 8 * 8; i++) {
        LCD_WR_DATA(fillColor);
    }
}

// Draw square border - REUSED from Sample/KEIL/gameLoop.c
void tetris_display_square_border(uint16_t x, uint16_t y, uint16_t rows, uint16_t cols, uint16_t fillColor, uint16_t borderColor) 
{
    uint16_t i;

    // Top row
    for (i = 0; i < cols; i++) {
        tetris_display_filled_square(x + i * SQUARE_SIZE, y, fillColor, borderColor);
    }

    // Bottom row
    for (i = 0; i < cols; i++) {
        tetris_display_filled_square(x + i * SQUARE_SIZE, y + (rows - 1) * SQUARE_SIZE, fillColor, borderColor);
    }

    // Left column (excluding corners)
    for (i = 1; i < rows - 1; i++) {
        tetris_display_filled_square(x, y + i * SQUARE_SIZE, fillColor, borderColor);
    }

    // Right column (excluding corners)
    for (i = 1; i < rows - 1; i++) {
        tetris_display_filled_square(x + (cols - 1) * SQUARE_SIZE, y + i * SQUARE_SIZE, fillColor, borderColor);
    }
}

// Draw square row - REUSED from Sample/KEIL/gameLoop.c
void tetris_display_square_row(uint16_t x, uint16_t y, uint16_t cols, uint16_t fillColor, uint16_t borderColor) 
{
    uint16_t i;
    for (i = 0; i < cols; i++) {
        tetris_display_filled_square(x + i * SQUARE_SIZE, y, fillColor, borderColor);
    }
}

// Draw square column - REUSED from Sample/KEIL/gameLoop.c
void tetris_display_square_column(uint16_t x, uint16_t y, uint16_t rows, uint16_t fillColor, uint16_t borderColor) 
{
    uint16_t i;
    for (i = 0; i < rows; i++) {
        tetris_display_filled_square(x, y + i * SQUARE_SIZE, fillColor, borderColor);
    }
}

// ============================================================================
// SHAPE DRAWING FUNCTIONS (Reused from Sample/KEIL/gameLoop.c)
// ============================================================================

// Draw I-shape - REUSED from Sample/KEIL/gameLoop.c
void tetris_display_i_shape(uint16_t x, uint16_t y, uint16_t borderColor) 
{
    int i;
    for (i = 0; i < 4; i++) {
        tetris_display_filled_square(x + i * SQUARE_SIZE, y, COLOR_CYAN, borderColor);
    }
}

// Draw J-shape - REUSED from Sample/KEIL/gameLoop.c
void tetris_display_j_shape(uint16_t x, uint16_t y, uint16_t borderColor) 
{
    tetris_display_filled_square(x, y, COLOR_BLUE, borderColor);
    int i;
    for (i = 0; i < 3; i++) {
        tetris_display_filled_square(x + i * SQUARE_SIZE, y + SQUARE_SIZE, COLOR_BLUE, borderColor);
    }
}

// Draw L-shape - REUSED from Sample/KEIL/gameLoop.c
void tetris_display_l_shape(uint16_t x, uint16_t y, uint16_t borderColor) 
{
    int i;
    for (i = 0; i < 3; i++) {
        tetris_display_filled_square(x + i * SQUARE_SIZE, y + SQUARE_SIZE, COLOR_ORANGE, borderColor);
    }
    tetris_display_filled_square(x + 2 * SQUARE_SIZE, y, COLOR_ORANGE, borderColor);
}

// Draw O-shape - REUSED from Sample/KEIL/gameLoop.c
void tetris_display_o_shape(uint16_t x, uint16_t y, uint16_t borderColor) 
{
    tetris_display_filled_square(x, y, COLOR_YELLOW, borderColor);
    tetris_display_filled_square(x + SQUARE_SIZE, y, COLOR_YELLOW, borderColor);
    tetris_display_filled_square(x, y + SQUARE_SIZE, COLOR_YELLOW, borderColor);
    tetris_display_filled_square(x + SQUARE_SIZE, y + SQUARE_SIZE, COLOR_YELLOW, borderColor);
}

// Draw S-shape - REUSED from Sample/KEIL/gameLoop.c
void tetris_display_s_shape(uint16_t x, uint16_t y, uint16_t borderColor) 
{
    tetris_display_filled_square(x + SQUARE_SIZE, y, COLOR_GREEN, borderColor);
    tetris_display_filled_square(x + 2 * SQUARE_SIZE, y, COLOR_GREEN, borderColor);
    tetris_display_filled_square(x, y + SQUARE_SIZE, COLOR_GREEN, borderColor);
    tetris_display_filled_square(x + SQUARE_SIZE, y + SQUARE_SIZE, COLOR_GREEN, borderColor);
}

// Draw T-shape - REUSED from Sample/KEIL/gameLoop.c
void tetris_display_t_shape(uint16_t x, uint16_t y, uint16_t borderColor) 
{
    int i;
    for (i = 0; i < 3; i++) {
        tetris_display_filled_square(x + i * SQUARE_SIZE, y, COLOR_PURPLE, borderColor);
    }
    tetris_display_filled_square(x + SQUARE_SIZE, y + SQUARE_SIZE, COLOR_PURPLE, borderColor);
}

// Draw Z-shape - REUSED from Sample/KEIL/gameLoop.c
void tetris_display_z_shape(uint16_t x, uint16_t y, uint16_t borderColor) 
{
    tetris_display_filled_square(x, y, COLOR_RED, borderColor);
    tetris_display_filled_square(x + SQUARE_SIZE, y, COLOR_RED, borderColor);
    tetris_display_filled_square(x + SQUARE_SIZE, y + SQUARE_SIZE, COLOR_RED, borderColor);
    tetris_display_filled_square(x + 2 * SQUARE_SIZE, y + SQUARE_SIZE, COLOR_RED, borderColor);
}

// ============================================================================
// UI DRAWING FUNCTIONS (Reused from Sample/KEIL/gameLoop.c)
// ============================================================================

// Draw sidebar UI - REUSED from Sample/KEIL/gameLoop.c
void tetris_display_sidebar_ui(void) 
{
    uint16_t sidebarX = 175;  // Grid width + 1-block padding = 120 px
    uint16_t sidebarX1 = 165;
    uint16_t lineY;
    
    // Title: "NEXT"
    LCD_PutString(sidebarX, 25, (uint8_t *)"NEXT", COLOR_WHITE, COLOR_BACKGROUND);
    
    // "SCORE"
    lineY = 95;
    LCD_PutString(sidebarX, lineY, (uint8_t *)"SCORE", COLOR_WHITE, COLOR_BACKGROUND);

    // "TIME"
    lineY = 145;
    LCD_PutString(sidebarX, lineY, (uint8_t *)"TIME", COLOR_WHITE, COLOR_BACKGROUND);

    // "LEVEL"
    lineY = 195;
    LCD_PutString(sidebarX, lineY, (uint8_t *)"LEVEL", COLOR_WHITE, COLOR_BACKGROUND);

    // Note: RESTART removed, PAUSE/PLAY text is now handled by tetris_display_game_status()
}

// Display dynamic game status - NEW function for PLAY/PAUSE display
void tetris_display_game_status(uint8_t is_playing)
{
    uint16_t sidebarX1 = 175; // Centered better in the sidebar area
    uint16_t lineY = 280;
    
    // Clear the area first to avoid text overlap - reduced width to avoid border overlay
    LCD_BlankArea(sidebarX1, lineY, 40, 15, COLOR_BACKGROUND); // Smaller clear area (40 instead of 70)
    
    if (is_playing) {
        LCD_PutString(sidebarX1, lineY, (uint8_t *)"PLAY", COLOR_WHITE, COLOR_BACKGROUND);
    } else {
        LCD_PutString(sidebarX1, lineY, (uint8_t *)"PAUSE", COLOR_WHITE, COLOR_BACKGROUND);
    }
}

// Draw border - EXACTLY REUSED from Sample/KEIL/gameLoop.c LCD_Draw_Border
void tetris_display_border(void)
{
    tetris_display_picture(0, 0, 240, 320, backgroundScreenPlay);
    tetris_display_square_border(0, 0, 32, 24, COLOR_PURPLE, COLOR_BACKGROUND);  // Mauve fill, unified background outline
    
    // Draw vertical grey column (20 height between play area and side panel)
    tetris_display_square_column(15 * SQUARE_SIZE, 0, 31, COLOR_PURPLE, COLOR_BACKGROUND);  // x=15 since play area is 14 + 1 spacing - mauve fill, unified background outline

    // Draw top horizontal grey row (under NEXT)
    tetris_display_square_row(15 * SQUARE_SIZE, 7 * SQUARE_SIZE, 8, COLOR_PURPLE, COLOR_BACKGROUND);  // 7 squares wide - mauve fill, unified background outline

    // Draw bottom horizontal grey row (above RESTART)
    tetris_display_square_row(15 * SQUARE_SIZE, 24 * SQUARE_SIZE, 8, COLOR_PURPLE, COLOR_BACKGROUND);  // 7 squares wide - mauve fill, unified background outline
    
    tetris_display_sidebar_ui();
}// Display time - REUSED from Sample/KEIL/gameLoop.c
void tetris_display_time(uint8_t min, uint8_t sec)
{
    uint16_t sidebarX = 175;  
    uint16_t lineY;
    char buffer[6];
    sprintf(buffer, "%02d:%02d", min, sec);
    
    lineY = 165;
    
    // Clear the time display area first to prevent text overlap
    LCD_BlankArea(sidebarX, lineY, 35, 15, COLOR_BACKGROUND); // Clear background for time
    
    // Draw updated time at a clearly visible place
    LCD_PutString(sidebarX, lineY, (uint8_t *)buffer, COLOR_WHITE, COLOR_BACKGROUND);     // Show time
}

// Draw score and level - REUSED from Sample/KEIL/gameLoop.c
void tetris_display_score_level(uint32_t score, uint8_t level) 
{
    uint16_t sidebarX = 175;  
    char buffer[16];          

    // Draw Score
    sprintf(buffer, "%lu", score); 
    // Clear score area first to prevent text overlap
    LCD_BlankArea(sidebarX, 115, 50, 15, COLOR_BACKGROUND); 
    LCD_PutString(sidebarX, 115, (uint8_t *)buffer, COLOR_WHITE, COLOR_BACKGROUND);

    // Draw Level
    sprintf(buffer, "%u", level);
    // Clear level area first to prevent text overlap
    LCD_BlankArea(sidebarX, 215, 30, 15, COLOR_BACKGROUND);
    LCD_PutString(sidebarX, 215, (uint8_t *)buffer, COLOR_WHITE, COLOR_BACKGROUND); 
}