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
 *          optimized for LCD display characteristics.
 *
 * @par Color Psychology:
 * - Warm, inviting tones reduce eye strain during extended gameplay
 * - High contrast ratios ensure excellent readability
 * - Consistent color hierarchy improves user experience
 * - Professional aesthetic suitable for all age groups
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
 *          assignment following the Catppuccin Mocha theme. Colors are
 *          carefully selected for optimal visual distinction and aesthetic appeal.
 *
 * @par Color-Shape Associations:
 * - I-piece (Cyan): Represents openness and flow
 * - J-piece (Blue): Stable, trustworthy primary accent
 * - L-piece (Orange): Warm, energetic highlight
 * - O-piece (Yellow): Cheerful, approachable base color
 * - S-piece (Green): Natural, calming progression
 * - T-piece (Purple): Signature Catppuccin flavor
 * - Z-piece (Red): Strong, attention-grabbing accent
 *
 * @par Visual Consistency:
 * - All colors maintain sufficient contrast against dark background
 * - Hue distribution provides easy piece identification
 * - Saturation levels optimized for LCD display characteristics
 */
/* Standard Tetromino Colors */
#define COLOR_CYAN    0x8efd  // I shape - Sky - Bright cyan, airy feel
#define COLOR_BLUE    0x8dbf  // J shape - Blue - Primary blue accent  
#define COLOR_ORANGE  0xfd90  // L shape - Peach - Warm orange highlight
#define COLOR_YELLOW  0xff15  // O shape - Yellow - Gentle yellow
#define COLOR_GREEN   0xa714  // S shape - Green - Calming green
#define COLOR_PURPLE  0xcd3e  // T shape - Mauve - Pinkish purple, signature flavor
#define COLOR_RED     0xf455  // Z shape - Red - Strong highlights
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
 * TETROMINO SHAPE RENDERING FUNCTION PROTOTYPES
 *============================================================================*/

/**
 * @brief Tetromino Shape Rendering Functions
 * @details Complete set of functions for rendering all seven standard
 *          Tetris pieces in their canonical orientations. Each function
 *          handles the specific block layout and color scheme for its
 *          corresponding tetromino type.
 *
 * @par Shape Specifications:
 * - All shapes rendered in default (0°) rotation
 * - Consistent color assignments per official Tetris guidelines
 * - Optimized block positioning for visual appeal
 * - Border color parameter for flexible styling
 */

void tetris_display_i_shape(uint16_t x, uint16_t y, uint16_t borderColor);

void tetris_display_j_shape(uint16_t x, uint16_t y, uint16_t borderColor);

void tetris_display_l_shape(uint16_t x, uint16_t y, uint16_t borderColor);

void tetris_display_o_shape(uint16_t x, uint16_t y, uint16_t borderColor);

void tetris_display_s_shape(uint16_t x, uint16_t y, uint16_t borderColor);

void tetris_display_t_shape(uint16_t x, uint16_t y, uint16_t borderColor);

void tetris_display_z_shape(uint16_t x, uint16_t y, uint16_t borderColor);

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
