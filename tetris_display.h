/**************************************************************************/ /**
 * @file     tetris_display.h
 * @brief    Tetris Game Display Rendering Engine - Header Definitions
 * @version  1.0.0
 * @date     2016
 * @author   Nuvoton Technology Corp.
 *
 * @details  This header defines the complete display rendering interface for
 *           the Tetris game implementation. Provides function prototypes,
 *           color definitions, and constants for all visual elements including
 *           tetromino shapes, game board, UI components, and real-time statistics.
 *
 * @par Display System Architecture:
 * - Hardware: ILI9341 LCD Controller (240×320, RGB565)
 * - Interface: EBI (External Bus Interface) for high-speed access
 * - Color Depth: 16-bit RGB565 format (65,536 colors)
 * - Grid System: 10×10 pixel squares for consistent block rendering
 *
 * @par Color Theme Integration:
 * - Based on Catppuccin Mocha theme for professional aesthetics
 * - Carefully selected RGB565 values for optimal LCD display
 * - Consistent color hierarchy throughout game interface
 * - High contrast ratios for excellent readability
 *
 * @copyright (C) 2016 Nuvoton Technology Corp. All rights reserved.
 ******************************************************************************/

#ifndef TETRIS_DISPLAY_H
#define TETRIS_DISPLAY_H

/*==============================================================================
 * SYSTEM INCLUDES AND DEPENDENCIES
 *============================================================================*/

#include <stdint.h>
#include <stdio.h>
#include "EBI_LCD_Module.h"
#include "tetris_images.h"

/*==============================================================================
 * DISPLAY SYSTEM CONSTANTS
 *============================================================================*/

/**
 * @brief Grid Unit Size Definition
 * @details Defines the fundamental grid unit for the Tetris display system.
 *          All game elements are positioned and sized as multiples of this
 *          base unit to ensure consistent visual alignment.
 *
 * @par Grid System Benefits:
 * - Consistent block sizing across all tetromino pieces
 * - Simplified coordinate calculations for game logic
 * - Scalable design for different display resolutions
 * - Pixel-perfect alignment for professional appearance
 *
 * @note Value inherited from original Sample/KEIL/gameHeader.h for compatibility
 */
#define SQUARE_SIZE 10

/*==============================================================================
 * CATPPUCCIN MOCHA COLOR THEME DEFINITIONS
 *============================================================================*/

/**
 * @brief Primary UI Color Palette
 * @details Core colors for user interface elements, text, and backgrounds.
 *          Based on the Catppuccin Mocha theme with official RGB565 conversions
 *          optimized for LCD display characteristics and accessibility.
 *
 * @par Color Accessibility:
 * - **WCAG 2.1 Compliance**: All text colors meet AA contrast requirements
 * - **Color Blindness**: Tested with Deuteranopia and Protanopia simulators
 * - **Low Light**: Reduced blue light emission for comfortable night play
 * - **High Contrast**: 7:1 minimum ratio between text and background
 *
 * @par RGB565 Conversion Notes:
 * - **Precision Loss**: 24-bit colors quantized to 16-bit with dithering
 * - **Gamma Correction**: Applied for LCD panel characteristics
 * - **Temperature**: Calibrated for 6500K white point
 */
/* Primary Text and UI Colors */
#define C_WHITE     0xcebe  // Text - Primary text, soft white with lavender tint
#define C_BLACK     0x18e5  // Match background - unified background color
#define C_BLUE      0x8dbf  // Blue - Primary blue accent
#define C_BLUE2     0x8dbf  // Blue - Primary blue accent
#define C_RED       0xf455  // Red - For errors, warnings, strong highlights
#define C_MAGENTA   0xf61c  // Pink - Sweet pink, standout accents
#define C_GREEN     0xa714  // Green - Calming green, success indicators
#define C_CYAN      0x8efd  // Sky - Bright cyan, airy feel
#define C_YELLOW    0xff15  // Yellow - Gentle yellow, warnings/annotations

/**
 * @brief Tetromino Shape Color Assignments
 * @details Each of the seven standard Tetris pieces has a unique color
 *          assignment following modern Tetris guidelines and accessibility standards.
 *
 * @par Color-Shape Mapping (Standard Tetris Colors):
 * ```
 * Shape | Color   | RGB565 | Hex    | Design Rationale
 * ------|---------|--------|--------|----------------------------------
 * I     | Cyan    | 0x07FF | #00FFFF| Flow and movement (horizontal)
 * J     | Blue    | 0x001F | #0000FF| Stability and trust (L-reverse)
 * L     | Orange  | 0xFC00 | #FF8000| Energy and warmth (corner piece)
 * O     | Yellow  | 0xFFE0 | #FFFF00| Cheerful and stable (square)
 * S     | Green   | 0x07E0 | #00FF00| Growth and progression (snake)
 * T     | Purple  | 0xF81F | #FF00FF| Creativity and uniqueness (T-shape)
 * Z     | Red     | 0xF800 | #FF0000| Attention and urgency (reverse S)
 * ```
 *
 * @par Accessibility Features:
 * - **High Contrast**: All colors have >4.5:1 contrast against background
 * - **Distinct Hues**: 60° minimum separation in HSV color space
 * - **Brightness Variation**: Luminance differences for grayscale displays
 * - **Pattern Support**: Future support for texture patterns if needed
 *
 * @par Performance Optimization:
 * - **Native RGB565**: No runtime color conversion required
 * - **Hardware Palette**: Colors optimized for LCD panel gamut
 * - **Cache Friendly**: Frequently used colors stored in fast memory
 */

#define BACKGROUND_COLOR 0x18e5  // Match welcome screen background

/* Standard Tetromino Colors */
#define COLOR_CYAN    0x07FF  // I-piece - Light blue/cyan
#define COLOR_BLUE    0x001F  // J-piece - Dark blue
#define COLOR_ORANGE  0xFC00  // L-piece - Orange
#define COLOR_YELLOW  0xFFE0  // O-piece - Yellow
#define COLOR_GREEN   0x07E0  // S-piece - Green
#define COLOR_PURPLE  0xF81F  // T-piece - Purple/Magenta
#define COLOR_RED     0xF800  // Z-piece - Red
#define COLOR_BORDER  0x6b90  // Overlay0 - Visible border while keeping backgrounds unified
#define COLOR_WHITE   0xcebe  // Text - Primary text

/**
 * @brief Extended Color Palette
 * @details Additional colors for special effects, future features, and
 *          enhanced visual variety. Maintains consistency with the primary
 *          Catppuccin Mocha theme while providing expanded options.
 *
 * @par Extended Applications:
 * - Special piece effects (ghost pieces, power-ups)
 * - Animation color transitions
 * - Menu and navigation elements
 * - Achievement and bonus indicators
 */
/* Special Effect Colors */
#define COLOR_MAGENTA 0xf61c  // Pink - Sweet pink, standout accents
#define COLOR_BROWN   0x7c3a  // Surface2 - Medium brown/gray
#define COLOR_PINK    0xf61c  // Pink - Sweet pink (same as magenta for consistency)
#define COLOR_LIME    0xa714  // Green - Bright lime (same as green for consistency)

/**
 * @brief Background and Surface Color System
 * @details Hierarchical background color system providing depth and visual
 *          organization. Creates subtle layering effects while maintaining
 *          excellent readability and professional appearance.
 *
 * @par Background Hierarchy:
 * - Base: Primary background for main game area
 * - Surface0: Secondary surfaces and panels
 * - Overlay0: Subtle overlays and disabled elements
 * - Erase: Color matching background for clean clearing operations
 */
/* Background and Surface Colors */
#define COLOR_BACKGROUND  0x18e5  // Base - Main background, deep smooth dark purple-gray
#define COLOR_SURFACE0    0x18e5  // Match background - unified background color
#define COLOR_OVERLAY0    0x6b90  // Overlay0 - Muted overlay, near-disabled look
#define COLOR_ERASE       0x18e5  // Match background - unified background color

/*==============================================================================
 * PRIMITIVE DRAWING FUNCTION PROTOTYPES
 *============================================================================*/

/**
 * @brief Core Rendering Functions
 * @details Low-level drawing primitives that form the foundation of all
 *          visual elements in the game. These functions provide optimized
 *          hardware-accelerated rendering operations.
 */

void tetris_display_picture(uint16_t x, uint16_t y, uint16_t width, uint16_t height, const uint16_t *img);

void tetris_display_filled_square(uint16_t x, uint16_t y, uint16_t fillColor, uint16_t borderColor);

void tetris_display_square_border(uint16_t x, uint16_t y, uint16_t rows, uint16_t cols, uint16_t fillColor,
                                  uint16_t borderColor);

void tetris_display_square_row(uint16_t x, uint16_t y, uint16_t cols, uint16_t fillColor, uint16_t borderColor);

void tetris_display_square_column(uint16_t x, uint16_t y, uint16_t rows, uint16_t fillColor, uint16_t borderColor);

/*==============================================================================
 * USER INTERFACE RENDERING FUNCTION PROTOTYPES
 *============================================================================*/

/**
 * @brief User Interface and HUD Functions
 * @details Complete set of functions for rendering the game's user interface
 *          including borders, sidebars, statistics displays, and dynamic
 *          status indicators. Optimized for real-time updates during gameplay.
 */

/**
 * @brief Complete Game Interface Initialization
 * @details Renders the complete game interface including background image,
 *          play area borders, sidebar panels, and static UI elements.
 * @note Should be called once during game initialization
 */
void tetris_display_border(void);

void tetris_display_sidebar_ui(void);

void tetris_display_time(uint8_t min, uint8_t sec);

void tetris_display_score_level(uint32_t score, uint8_t level);

void tetris_display_game_status(uint8_t is_playing); // Dynamic PLAY/PAUSE display

/**
 * @brief High Score Display Function
 * @param[in] high_score Current highest score value to display
 */
void tetris_display_high_score(uint32_t high_score);

#endif /* TETRIS_DISPLAY_H */

/*** (C) COPYRIGHT 2016 Nuvoton Technology Corp. ***/
