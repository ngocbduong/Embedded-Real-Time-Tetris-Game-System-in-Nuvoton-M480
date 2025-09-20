/**************************************************************************/ /**
 * @file     tetris_display.c
 * @brief    Tetris Game Display Rendering Engine
 * @version  1.0.0
 * @date     2016
 * @author   Nuvoton Technology Corp.
 *
 * @details  This module provides comprehensive display rendering functionality
 *           for the Tetris game implementation. It handles all visual elements
 *           including tetromino shapes, game board, UI elements, and real-time
 *           game statistics display using optimized LCD drawing operations.
 *
 * @par Display Architecture:
 * - Grid-based coordinate system (10x10 pixel squares)
 * - Hardware-accelerated LCD operations via EBI interface
 * - Optimized rendering for real-time game performance
 * - Modular shape rendering with consistent color schemes
 *
 * @note     All drawing functions are optimized for the ILI9341 LCD controller
 *           with 240x320 pixel resolution and 16-bit color depth.
 *
 * @copyright (C) 2016 Nuvoton Technology Corp. All rights reserved.
 ******************************************************************************/

#include "tetris_display.h"

/*==============================================================================
 * PRIMITIVE DRAWING OPERATIONS
 *============================================================================*/

/**
 * @brief Optimized Picture Rendering Function
 * @details Renders a bitmap image to the LCD using hardware-accelerated
 *          window operations. Optimized for fast background and sprite
 *          rendering with minimal CPU overhead.
 *
 * @param[in] x         Top-left X coordinate (pixels)
 * @param[in] y         Top-left Y coordinate (pixels)
 * @param[in] width     Image width in pixels
 * @param[in] height    Image height in pixels
 * @param[in] img       Pointer to 16-bit color image data array
 *
 * @par Performance Optimization:
 * - Uses LCD_SetWindow() for efficient bulk data transfer
 * - Single loop for maximum throughput to LCD controller
 * - Direct memory-to-LCD transfer without intermediate buffering
 *
 * @par Memory Layout:
 * - Image data stored as consecutive 16-bit RGB565 values
 * - Row-major order (left-to-right, top-to-bottom)
 * - No padding or alignment requirements
 *
 * @note Image data must remain valid throughout function execution
 * @warning No bounds checking - caller must ensure coordinates are valid
 */
void tetris_display_picture(uint16_t x, uint16_t y, uint16_t width, uint16_t height, const uint16_t *img) {
    uint32_t i;
    LCD_SetWindow(x, x + width - 1, y, y + height - 1);
    for (i = 0; i < width * height; i++) {
        LCD_WR_DATA(img[i]);
    }
}

/**
 * @brief Tetris Block Rendering with Border Effect
 * @details Renders a single Tetris block (square) with a distinctive border
 *          effect. Creates a 3D appearance using a two-layer rendering
 *          technique for enhanced visual appeal.
 *
 * @param[in] x             Top-left X coordinate (pixels)
 * @param[in] y             Top-left Y coordinate (pixels)
 * @param[in] fillColor     Interior fill color (RGB565)
 * @param[in] borderColor   Border/outline color (RGB565)
 *
 * @par Rendering Technique:
 * - Outer layer: Full SQUARE_SIZE × SQUARE_SIZE border
 * - Inner layer: (SQUARE_SIZE-2) × (SQUARE_SIZE-2) fill with 1-pixel margin
 * - Creates raised/embossed visual effect for game pieces
 *
 * @par Visual Design:
 * - Standard block size: 10×10 pixels
 * - Inner fill area: 8×8 pixels (1-pixel border margin)
 * - Consistent appearance across all tetromino types
 *
 * @note SQUARE_SIZE constant defines the grid unit size (typically 10 pixels)
 */
void tetris_display_filled_square(uint16_t x, uint16_t y, uint16_t fillColor, uint16_t borderColor) {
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

/**
 * @brief Rectangular Border Rendering Function
 * @details Renders a hollow rectangular border using the block-based grid
 *          system. Optimized for drawing game area boundaries and UI panels
 *          with consistent visual styling.
 *
 * @param[in] x             Top-left X coordinate (pixels)
 * @param[in] y             Top-left Y coordinate (pixels)
 * @param[in] rows          Border height in grid units
 * @param[in] cols          Border width in grid units
 * @param[in] fillColor     Border block fill color
 * @param[in] borderColor   Border block outline color
 *
 * @par Rendering Strategy:
 * - Top row: Full width border
 * - Bottom row: Full width border
 * - Left column: Height minus corners (avoids overlap)
 * - Right column: Height minus corners (avoids overlap)
 *
 * @par Optimization Features:
 * - Minimal overlap between border segments
 * - Efficient corner handling
 * - Consistent block appearance throughout border
 *
 * @note Grid coordinates are automatically converted to pixel coordinates
 */
void tetris_display_square_border(uint16_t x, uint16_t y, uint16_t rows, uint16_t cols, uint16_t fillColor,
                                  uint16_t borderColor) {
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

/**
 * @brief Horizontal Block Row Rendering
 * @details Renders a horizontal sequence of blocks in a single row.
 *          Optimized for drawing completed lines, UI elements, and
 *          horizontal game boundaries.
 *
 * @param[in] x             Starting X coordinate (pixels)
 * @param[in] y             Row Y coordinate (pixels)
 * @param[in] cols          Number of blocks in row
 * @param[in] fillColor     Block fill color
 * @param[in] borderColor   Block border color
 *
 * @par Use Cases:
 * - Completed line highlighting before removal
 * - Horizontal UI separator elements
 * - Game area boundary components
 *
 * @note Blocks are rendered left-to-right with consistent spacing
 */
void tetris_display_square_row(uint16_t x, uint16_t y, uint16_t cols, uint16_t fillColor, uint16_t borderColor) {
    uint16_t i;
    for (i = 0; i < cols; i++) {
        tetris_display_filled_square(x + i * SQUARE_SIZE, y, fillColor, borderColor);
    }
}

/**
 * @brief Vertical Block Column Rendering
 * @details Renders a vertical sequence of blocks in a single column.
 *          Used for drawing vertical game boundaries, UI panels, and
 *          column-based visual elements.
 *
 * @param[in] x             Column X coordinate (pixels)
 * @param[in] y             Starting Y coordinate (pixels)
 * @param[in] rows          Number of blocks in column
 * @param[in] fillColor     Block fill color
 * @param[in] borderColor   Block border color
 *
 * @par Use Cases:
 * - Vertical game area boundaries
 * - UI panel separators
 * - Column-based visual indicators
 *
 * @note Blocks are rendered top-to-bottom with consistent spacing
 */
void tetris_display_square_column(uint16_t x, uint16_t y, uint16_t rows, uint16_t fillColor, uint16_t borderColor) {
    uint16_t i;
    for (i = 0; i < rows; i++) {
        tetris_display_filled_square(x, y + i * SQUARE_SIZE, fillColor, borderColor);
    }
}

/*==============================================================================
 * TETROMINO SHAPE RENDERING FUNCTIONS
 *============================================================================*/

/**
 * @brief I-Tetromino (Line Piece) Rendering
 * @details Renders the I-shaped tetromino in its canonical horizontal
 *          orientation. The I-piece is the only 4-block straight line
 *          piece in Tetris, essential for clearing multiple lines.
 *
 * @param[in] x             Left-most block X coordinate (pixels)
 * @param[in] y             Top-most block Y coordinate (pixels)
 * @param[in] borderColor   Border color for all blocks
 *
 * @par Shape Configuration:
 * - 4 blocks in horizontal line
 * - Standard color: Cyan (COLOR_CYAN)
 * - Dimensions: 4×1 grid units
 *
 * @par Tetris Significance:
 * - Only piece capable of clearing 4 lines simultaneously ("Tetris")
 * - Most valuable piece for high-scoring gameplay
 * - Critical for advanced Tetris strategies
 *
 * @note Rendered in default horizontal orientation (0° rotation)
 */
void tetris_display_i_shape(uint16_t x, uint16_t y, uint16_t borderColor) {
    int i;
    for (i = 0; i < 4; i++) {
        tetris_display_filled_square(x + i * SQUARE_SIZE, y, COLOR_CYAN, borderColor);
    }
}

/**
 * @brief J-Tetromino (Reverse L-Shape) Rendering
 * @details Renders the J-shaped tetromino in its canonical orientation.
 *          Forms a reverse L-shape with the hook extending to the left.
 *
 * @param[in] x             Left-most block X coordinate (pixels)
 * @param[in] y             Top-most block Y coordinate (pixels)
 * @param[in] borderColor   Border color for all blocks
 *
 * @par Shape Configuration:
 * - 4 blocks in reverse L formation
 * - Standard color: Blue (COLOR_BLUE)
 * - Dimensions: 3×2 grid units
 * - Hook extends left from bottom row
 *
 * @par Block Layout:
 * ```
 * [X][ ][ ]  ← Top row (hook)
 * [X][X][X]  ← Bottom row (base)
 * ```
 *
 * @note Rendered in default orientation (0° rotation)
 */
void tetris_display_j_shape(uint16_t x, uint16_t y, uint16_t borderColor) {
    tetris_display_filled_square(x, y, COLOR_BLUE, borderColor);
    int i;
    for (i = 0; i < 3; i++) {
        tetris_display_filled_square(x + i * SQUARE_SIZE, y + SQUARE_SIZE, COLOR_BLUE, borderColor);
    }
}

/**
 * @brief L-Tetromino (L-Shape) Rendering
 * @details Renders the L-shaped tetromino in its canonical orientation.
 *          Forms a standard L-shape with the hook extending to the right.
 *
 * @param[in] x             Left-most block X coordinate (pixels)
 * @param[in] y             Top-most block Y coordinate (pixels)
 * @param[in] borderColor   Border color for all blocks
 *
 * @par Shape Configuration:
 * - 4 blocks in L formation
 * - Standard color: Orange (COLOR_ORANGE)
 * - Dimensions: 3×2 grid units
 * - Hook extends right from bottom row
 *
 * @par Block Layout:
 * ```
 * [ ][ ][X]  ← Top row (hook)
 * [X][X][X]  ← Bottom row (base)
 * ```
 *
 * @note Rendered in default orientation (0° rotation)
 */
void tetris_display_l_shape(uint16_t x, uint16_t y, uint16_t borderColor) {
    int i;
    for (i = 0; i < 3; i++) {
        tetris_display_filled_square(x + i * SQUARE_SIZE, y + SQUARE_SIZE, COLOR_ORANGE, borderColor);
    }
    tetris_display_filled_square(x + 2 * SQUARE_SIZE, y, COLOR_ORANGE, borderColor);
}

/**
 * @brief O-Tetromino (Square Block) Rendering
 * @details Renders the O-shaped tetromino as a 2×2 square block.
 *          This is the only tetromino that maintains the same shape
 *          in all rotational orientations.
 *
 * @param[in] x             Left-most block X coordinate (pixels)
 * @param[in] y             Top-most block Y coordinate (pixels)
 * @param[in] borderColor   Border color for all blocks
 *
 * @par Shape Configuration:
 * - 4 blocks in 2×2 square formation
 * - Standard color: Yellow (COLOR_YELLOW)
 * - Dimensions: 2×2 grid units
 * - Rotation invariant (same shape at all angles)
 *
 * @par Block Layout:
 * ```
 * [X][X]
 * [X][X]
 * ```
 *
 * @par Tetris Characteristics:
 * - Simplest piece for placement
 * - Cannot be rotated (visually identical in all orientations)
 * - Useful for filling rectangular gaps
 */
void tetris_display_o_shape(uint16_t x, uint16_t y, uint16_t borderColor) {
    tetris_display_filled_square(x, y, COLOR_YELLOW, borderColor);
    tetris_display_filled_square(x + SQUARE_SIZE, y, COLOR_YELLOW, borderColor);
    tetris_display_filled_square(x, y + SQUARE_SIZE, COLOR_YELLOW, borderColor);
    tetris_display_filled_square(x + SQUARE_SIZE, y + SQUARE_SIZE, COLOR_YELLOW, borderColor);
}

/**
 * @brief S-Tetromino (S-Shape) Rendering
 * @details Renders the S-shaped tetromino in its canonical orientation.
 *          Forms a zigzag pattern that slopes upward from left to right.
 *
 * @param[in] x             Left-most block X coordinate (pixels)
 * @param[in] y             Top-most block Y coordinate (pixels)
 * @param[in] borderColor   Border color for all blocks
 *
 * @par Shape Configuration:
 * - 4 blocks in S-curve formation
 * - Standard color: Green (COLOR_GREEN)
 * - Dimensions: 3×2 grid units
 * - Zigzag pattern ascending left-to-right
 *
 * @par Block Layout:
 * ```
 * [ ][X][X]  ← Top row (right side)
 * [X][X][ ]  ← Bottom row (left side)
 * ```
 *
 * @par Strategic Use:
 * - Complementary to Z-piece for interlocking patterns
 * - Useful for creating stepped formations
 * - Challenging piece for tight space filling
 */
void tetris_display_s_shape(uint16_t x, uint16_t y, uint16_t borderColor) {
    tetris_display_filled_square(x + SQUARE_SIZE, y, COLOR_GREEN, borderColor);
    tetris_display_filled_square(x + 2 * SQUARE_SIZE, y, COLOR_GREEN, borderColor);
    tetris_display_filled_square(x, y + SQUARE_SIZE, COLOR_GREEN, borderColor);
    tetris_display_filled_square(x + SQUARE_SIZE, y + SQUARE_SIZE, COLOR_GREEN, borderColor);
}

/**
 * @brief T-Tetromino (T-Shape) Rendering
 * @details Renders the T-shaped tetromino in its canonical orientation.
 *          Forms a T-shape with a horizontal base and central vertical stem.
 *
 * @param[in] x             Left-most block X coordinate (pixels)
 * @param[in] y             Top-most block Y coordinate (pixels)
 * @param[in] borderColor   Border color for all blocks
 *
 * @par Shape Configuration:
 * - 4 blocks in T formation
 * - Standard color: Purple (COLOR_PURPLE)
 * - Dimensions: 3×2 grid units
 * - Central stem extends downward
 *
 * @par Block Layout:
 * ```
 * [X][X][X]  ← Top row (horizontal base)
 * [ ][X][ ]  ← Bottom row (central stem)
 * ```
 *
 * @par Tetris Significance:
 * - Most versatile piece for T-spin maneuvers
 * - Advanced technique: T-spin triple line clears
 * - Central to high-level competitive play
 */
void tetris_display_t_shape(uint16_t x, uint16_t y, uint16_t borderColor) {
    int i;
    for (i = 0; i < 3; i++) {
        tetris_display_filled_square(x + i * SQUARE_SIZE, y, COLOR_PURPLE, borderColor);
    }
    tetris_display_filled_square(x + SQUARE_SIZE, y + SQUARE_SIZE, COLOR_PURPLE, borderColor);
}

/**
 * @brief Z-Tetromino (Z-Shape) Rendering
 * @details Renders the Z-shaped tetromino in its canonical orientation.
 *          Forms a zigzag pattern that slopes downward from left to right.
 *
 * @param[in] x             Left-most block X coordinate (pixels)
 * @param[in] y             Top-most block Y coordinate (pixels)
 * @param[in] borderColor   Border color for all blocks
 *
 * @par Shape Configuration:
 * - 4 blocks in Z-curve formation
 * - Standard color: Red (COLOR_RED)
 * - Dimensions: 3×2 grid units
 * - Zigzag pattern descending left-to-right
 *
 * @par Block Layout:
 * ```
 * [X][X][ ]  ← Top row (left side)
 * [ ][X][X]  ← Bottom row (right side)
 * ```
 *
 * @par Strategic Use:
 * - Complementary to S-piece for interlocking patterns
 * - Mirror image of S-piece functionality
 * - Useful for creating alternating stepped patterns
 */
void tetris_display_z_shape(uint16_t x, uint16_t y, uint16_t borderColor) {
    tetris_display_filled_square(x, y, COLOR_RED, borderColor);
    tetris_display_filled_square(x + SQUARE_SIZE, y, COLOR_RED, borderColor);
    tetris_display_filled_square(x + SQUARE_SIZE, y + SQUARE_SIZE, COLOR_RED, borderColor);
    tetris_display_filled_square(x + 2 * SQUARE_SIZE, y + SQUARE_SIZE, COLOR_RED, borderColor);
}

/*==============================================================================
 * USER INTERFACE RENDERING FUNCTIONS
 *============================================================================*/

/**
 * @brief Sidebar User Interface Rendering
 * @details Renders the static text elements of the game's sidebar interface.
 *          Provides labels for game statistics, group identification, and next piece preview area.
 *
 * @par UI Layout Design:
 * - Sidebar positioned at X=175 pixels (right side of game area)
 * - Group02 label positioned at X=170 pixels for better alignment
 * - Vertical spacing optimized for readability and visual balance
 * - Consistent text positioning and color scheme throughout
 *
 * @par Text Elements Layout:
 * - "NEXT": Next piece preview label (Y=25)
 * - "Group02": Group identifier label (Y=95, X=170 for centering)
 * - "SCORE": Current score label (Y=120)
 * - "TIME": Elapsed time label (Y=170)
 * - "LEVEL": Current level label (Y=220)
 *
 * @par Spacing Strategy:
 * - NEXT to Group02: 70 pixels (accommodates next piece preview area)
 * - Group02 to SCORE: 25 pixels (compact spacing for related elements)
 * - SCORE to TIME: 50 pixels (standard spacing for game statistics)
 * - TIME to LEVEL: 50 pixels (consistent with other statistics)
 *
 * @par Color Scheme:
 * - Text: White (COLOR_WHITE) for high contrast against background
 * - Background: Transparent (COLOR_BACKGROUND) for clean appearance
 *
 * @note Static elements only - dynamic values rendered by separate specialized functions
 * @note Group02 uses slightly adjusted X position (170) for better visual centering
 */
void tetris_display_sidebar_ui(void) {
    uint16_t sidebarX = 175; // Grid width + 1-block padding = 120 px
    uint16_t lineY;

    // Title: "NEXT"
    LCD_PutString(sidebarX, 25, (uint8_t *) "NEXT", COLOR_WHITE, COLOR_BACKGROUND);

    // "HIGH SCORE" - display highest score achieved
    lineY = 88;
    LCD_PutString(168, lineY, (uint8_t *) "H-SCORE", COLOR_WHITE, COLOR_BACKGROUND);

    // "SCORE"
    lineY = 130;  // Moved down from original 80 to accommodate Group02 label
    LCD_PutString(sidebarX, lineY, (uint8_t *) "SCORE", COLOR_WHITE, COLOR_BACKGROUND);

    // "TIME"
    lineY = 180;  // Moved down from original 130, maintains 50px spacing from SCORE
    LCD_PutString(sidebarX, lineY, (uint8_t *) "TIME", COLOR_WHITE, COLOR_BACKGROUND);

    // "LEVEL"
    lineY = 230;  // Moved down from original 180, maintains 50px spacing from TIME
    LCD_PutString(sidebarX, lineY, (uint8_t *) "LEVEL", COLOR_WHITE, COLOR_BACKGROUND);

    // Note: RESTART removed, PAUSE/PLAY text is now handled by tetris_display_game_status()
}

/**
 * @brief High Score Display Function
 * @details Updates the high score display with the current highest score value.
 *          Positioned below the "H-SCORE" label in the sidebar with consistent
 *          formatting matching other sidebar elements.
 *
 * @param[in] high_score    Current highest score value
 *
 * @par Display Characteristics:
 * - Variable-width numeric display (supports up to 10 digits)
 * - White text on transparent background for consistency
 * - Positioned directly below "H-SCORE" label
 * - Decimal format with no thousands separators
 *
 * @par Position Specifications:
 * - X Position: 175 pixels (aligned with other sidebar elements)
 * - Y Position: 108 pixels (20 pixels below H-SCORE label at Y=88)
 * - Clear Area: 50×15 pixels (consistent with score display sizing)
 */
void tetris_display_high_score(uint32_t high_score) {
    uint16_t sidebarX = 175;  // Consistent with other sidebar elements
    char buffer[16];
    sprintf(buffer, "%lu", high_score);

    // Clear high score area first to prevent text overlap - consistent sizing
    LCD_BlankArea(sidebarX, 108, 50, 15, COLOR_BACKGROUND);  // Same 50×15 as score display

    // Display the high score value - consistent positioning
    LCD_PutString(sidebarX, 108, (uint8_t *) buffer, COLOR_WHITE, COLOR_BACKGROUND);
}


/**
 * @brief Dynamic Game Status Display
 * @details Updates the game status indicator to show current play/pause state.
 *          Provides immediate visual feedback for game state changes with
 *          optimized text clearing to prevent display artifacts and ensure
 *          responsive user interface updates.
 *
 * @param[in] is_playing    Game state flag (1=playing/active, 0=paused/inactive)
 *
 * @par Display Behavior:
 * - Playing state (is_playing=1): Shows "PLAY" text in white
 * - Paused state (is_playing=0): Shows "PAUSE" text in white
 * - Automatic background clearing prevents text overlap between state changes
 * - Immediate visual feedback provides responsive user experience
 *
 * @par Optimization Features:
 * - Minimal clear area (40×15 pixels) optimized to avoid border interference
 * - Precise positioning prevents overlap with adjacent UI elements
 * - Single-pass rendering for maximum responsiveness during state changes
 * - Reduced clear width (40 vs 70 pixels) prevents sidebar border overlay
 *
 * @par Position Specifications:
 * - X Position: 175 pixels (aligned with other sidebar elements for consistency)
 * - Y Position: 285 pixels (bottom of sidebar area, above game border)
 * - Clear Area: 40×15 pixels (optimized size for "PLAY"/"PAUSE" text)
 * - Positioned to maintain visual hierarchy within sidebar layout
 *
 * @par State Management:
 * - Responds to game engine play/pause state changes
 * - Provides visual confirmation of user input (pause/resume actions)
 * - Maintains consistent appearance with other sidebar text elements
 * - Clear area sizing prevents interference with game border elements
 *
 * @par User Experience Considerations:
 * - Immediate visual feedback for responsive gameplay feel
 * - High contrast white text ensures visibility during gameplay
 * - Strategic positioning provides quick status reference without gameplay distraction
 * - Optimized for frequent updates during pause/resume operations
 *
 * @note Function optimized for frequent updates during gameplay state changes
 * @note Clear area width reduced to 40 pixels to prevent border overlay issues
 */
void tetris_display_game_status(uint8_t is_playing) {
    uint16_t sidebarX1 = 175; // Aligned with other sidebar elements for visual consistency
    uint16_t lineY = 285;

    // Clear the area first to avoid text overlap - reduced width to avoid border overlay
    LCD_BlankArea(sidebarX1, lineY, 40, 15, COLOR_BACKGROUND); // Optimized clear area (40 instead of 70)

    if (is_playing) {
        LCD_PutString(sidebarX1, lineY, (uint8_t *) "PLAY", COLOR_WHITE, COLOR_BACKGROUND);
    } else {
        LCD_PutString(sidebarX1, lineY, (uint8_t *) "PAUSE", COLOR_WHITE, COLOR_BACKGROUND);
    }
}

/**
 * @brief Complete Game Border and UI Initialization
 * @details Renders the complete game interface including background, borders,
 *          play area boundaries, and sidebar panels. This function establishes
 *          the visual framework for the entire game display.
 *
 * @par Layout Architecture:
 * - Background: Full-screen background image (240×320 pixels)
 * - Play Area: 14×24 grid with purple border outline
 * - Sidebar: Separated by vertical column at X=150 pixels
 * - UI Panels: Horizontal dividers for organized information display
 *
 * @par Border Components:
 * - Main border: 32×24 grid units (full screen outline)
 * - Vertical separator: 31 units high at X=150 (play area boundary)
 * - Top panel separator: 8 units wide at Y=70 (below NEXT area)
 * - Bottom panel separator: 8 units wide at Y=240 (above status area)
 *
 * @par Color Scheme:
 * - Border fill: Purple (COLOR_PURPLE) for visual consistency
 * - Border outline: Background color (COLOR_BACKGROUND) for clean edges
 * - Creates unified visual theme throughout interface
 *
 * @note This function should be called once during game initialization
 */
void tetris_display_border(void) {
    tetris_display_picture(0, 0, 240, 320, backgroundScreenPlay);
    tetris_display_square_border(0, 0, 32, 24, COLOR_PURPLE, COLOR_BACKGROUND);
    // Mauve fill, unified background outline

    // Draw vertical grey column (20 height between play area and side panel)
    tetris_display_square_column(15 * SQUARE_SIZE, 0, 32, COLOR_PURPLE, COLOR_BACKGROUND);
    // x=15 since play area is 14 + 1 spacing - mauve fill, unified background outline

    // Draw top horizontal grey row (under NEXT)
    tetris_display_square_row(15 * SQUARE_SIZE, 7 * SQUARE_SIZE, 8, COLOR_PURPLE, COLOR_BACKGROUND);
    // 7 squares wide - mauve fill, unified background outline

    // Draw bottom horizontal grey row (above RESTART)
    tetris_display_square_row(15 * SQUARE_SIZE, 27 * SQUARE_SIZE, 8, COLOR_PURPLE, COLOR_BACKGROUND);
    // 7 squares wide - mauve fill, unified background outline

    tetris_display_sidebar_ui();
}

/**
 * @brief Game Timer Display Function
 * @details Updates the elapsed time display in MM:SS format with optimized
 *          rendering to prevent text artifacts and ensure clean, flicker-free updates.
 *
 * @param[in] min   Minutes elapsed (0-99, displayed with leading zero)
 * @param[in] sec   Seconds elapsed (0-59, displayed with leading zero)
 *
 * @par Display Format:
 * - Format: "MM:SS" (e.g., "05:23", "12:07")
 * - Leading zeros maintained for consistent 5-character width
 * - Fixed-width display prevents layout shifts during updates
 * - Colon separator provides clear time format indication
 *
 * @par Rendering Optimization Strategy:
 * - Pre-clear background area (35×15 pixels) to eliminate text overlap artifacts
 * - Precise positioning ensures clean updates without affecting adjacent UI elements
 * - Minimal clear area dimensions optimized for "MM:SS" format requirements
 * - Single-pass rendering for maximum performance during frequent updates
 *
 * @par Position Specifications:
 * - X Position: 175 pixels (aligned with sidebar labels for visual consistency)
 * - Y Position: 190 pixels (20 pixels below TIME label for optimal readability)
 * - Clear Area: 35×15 pixels (precisely sized for time format with safety margin)
 *
 * @par Update Frequency Considerations:
 * - Designed for frequent updates (typically every second during gameplay)
 * - Optimized rendering pipeline minimizes LCD controller overhead
 * - Background clearing prevents cumulative display artifacts over time
 *
 * @note Function positioned 40 pixels lower than original to accommodate Group02 label
 * @note Clear area dimensions optimized to prevent interference with adjacent elements
 */
void tetris_display_time(uint8_t min, uint8_t sec) {
    uint16_t sidebarX = 175;
    uint16_t lineY;
    char buffer[6];
    sprintf(buffer, "%02d:%02d", min, sec);

    lineY = 200;  // Positioned 40 pixels lower than original (150) to accommodate Group02

    // Clear the time display area first to prevent text overlap
    LCD_BlankArea(sidebarX, lineY, 35, 15, COLOR_BACKGROUND); // Clear background for time

    // Draw updated time at a clearly visible place
    LCD_PutString(sidebarX, lineY, (uint8_t *) buffer, COLOR_WHITE, COLOR_BACKGROUND); // Show time
}

/**
 * @brief Score and Level Display Function
 * @details Updates the game score and current level displays with optimized
 *          rendering for clean, artifact-free updates during active gameplay.
 *          Handles both statistics atomically to ensure visual consistency.
 *
 * @param[in] score     Current game score (0-4294967295, displayed as decimal)
 * @param[in] level     Current game level (0-255, displayed as decimal)
 *
 * @par Display Characteristics:
 * - Score: Variable-width numeric display (supports up to 10 digits)
 * - Level: Fixed-width numeric display (typically 1-3 digits)
 * - Both use white text on transparent background for consistency
 * - Decimal format with no thousands separators for clean appearance
 *
 * @par Rendering Optimization Strategy:
 * - Individual background clearing for each field prevents cross-interference
 * - Appropriately sized clear areas accommodate maximum expected values
 * - Positioned to align precisely with corresponding static labels
 * - Atomic update approach ensures both values appear simultaneously
 *
 * @par Position Specifications:
 * - Score Display: X=175, Y=140 pixels with 50×15 pixel clear area
 * - Level Display: X=175, Y=240 pixels with 30×15 pixel clear area
 * - Vertical alignment with SCORE and LEVEL labels respectively
 * - Horizontal alignment maintains sidebar visual consistency
 *
 * @par Performance Considerations:
 * - Score updates may be frequent (every line clear, bonus points)
 * - Level updates are less frequent (typically every 10 lines cleared)
 * - Optimized string formatting for efficient numeric conversion
 * - Clear area sizing minimizes LCD operations while preventing artifacts
 *
 * @par Layout Integration:
 * - Score positioned 20 pixels below SCORE label for optimal readability
 * - Level positioned 20 pixels below LEVEL label for visual consistency
 * - Both positions adjusted 40 pixels lower to accommodate Group02 label
 *
 * @note Function handles both statistics for atomic display updates
 * @note Clear areas sized to accommodate maximum expected values without waste
 */
void tetris_display_score_level(uint32_t score, uint8_t level) {
    uint16_t sidebarX = 175;
    char buffer[16];

    // Draw Score
    sprintf(buffer, "%lu", score);
    // Clear score area first to prevent text overlap
    LCD_BlankArea(sidebarX, 150, 50, 15, COLOR_BACKGROUND);  // Moved from 100 to 140 (+40) for Group02
    LCD_PutString(sidebarX, 150, (uint8_t *) buffer, COLOR_WHITE, COLOR_BACKGROUND);  // Moved from 100 to 140 (+40) for Group02

    // Draw Level
    sprintf(buffer, "%u", level);
    // Clear level area first to prevent text overlap
    LCD_BlankArea(sidebarX, 250, 30, 15, COLOR_BACKGROUND);  // Moved from 200 to 240 (+40) for Group02
    LCD_PutString(sidebarX, 250, (uint8_t *) buffer, COLOR_WHITE, COLOR_BACKGROUND);  // Moved from 200 to 240 (+40) for Group02
}
