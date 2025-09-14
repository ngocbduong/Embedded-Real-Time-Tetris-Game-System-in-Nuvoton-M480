#ifndef TETRIS_DISPLAY_H
#define TETRIS_DISPLAY_H

#include <stdint.h>
#include <stdio.h>
#include "EBI_LCD_Module.h"
#include "tetris_images.h"

// Constants reused from Sample/KEIL/gameHeader.h
#define SQUARE_SIZE 10

// Catppuccin Mocha Theme Colors (Official RGB565 values)
#define C_WHITE     0xcebe  // Text - Primary text, soft white with lavender tint
#define C_BLACK     0x18e5  // Match background - unified background color
#define C_BLUE      0x8dbf  // Blue - Primary blue accent
#define C_BLUE2     0x8dbf  // Blue - Primary blue accent
#define C_RED       0xf455  // Red - For errors, warnings, strong highlights
#define C_MAGENTA   0xf61c  // Pink - Sweet pink, standout accents
#define C_GREEN     0xa714  // Green - Calming green, success indicators
#define C_CYAN      0x8efd  // Sky - Bright cyan, airy feel
#define C_YELLOW    0xff15  // Yellow - Gentle yellow, warnings/annotations

// Catppuccin Mocha Tetromino Colors (Official RGB565 values)
#define COLOR_CYAN    0x8efd  // I shape - Sky - Bright cyan, airy feel
#define COLOR_BLUE    0x8dbf  // J shape - Blue - Primary blue accent  
#define COLOR_ORANGE  0xfd90  // L shape - Peach - Warm orange highlight
#define COLOR_YELLOW  0xff15  // O shape - Yellow - Gentle yellow
#define COLOR_GREEN   0xa714  // S shape - Green - Calming green
#define COLOR_PURPLE  0xcd3e  // T shape - Mauve - Pinkish purple, signature flavor
#define COLOR_RED     0xf455  // Z shape - Red - Strong highlights
#define COLOR_BORDER  0x6b90  // Overlay0 - Visible border while keeping backgrounds unified
#define COLOR_WHITE   0xcebe  // Text - Primary text

// Special Piece Colors (Catppuccin Mocha Extended)
#define COLOR_MAGENTA 0xf61c  // Pink - Sweet pink, standout accents
#define COLOR_BROWN   0x7c3a  // Surface2 - Medium brown/gray
#define COLOR_PINK    0xf61c  // Pink - Sweet pink (same as magenta for consistency)
#define COLOR_LIME    0xa714  // Green - Bright lime (same as green for consistency)

// Additional Catppuccin Mocha UI colors (Official RGB565 values)
#define COLOR_BACKGROUND  0x18e5  // Base - Main background, deep smooth dark purple-gray
#define COLOR_SURFACE0    0x18e5  // Match background - unified background color  
#define COLOR_OVERLAY0    0x6b90  // Overlay0 - Muted overlay, near-disabled look
#define COLOR_ERASE       0x18e5  // Match background - unified background color

// Basic drawing functions (reused from Sample/KEIL/gameLoop.c)
void tetris_display_picture(uint16_t x, uint16_t y, uint16_t width, uint16_t height, const uint16_t *img);
void tetris_display_filled_square(uint16_t x, uint16_t y, uint16_t fillColor, uint16_t borderColor);
void tetris_display_square_border(uint16_t x, uint16_t y, uint16_t rows, uint16_t cols, uint16_t fillColor, uint16_t borderColor);
void tetris_display_square_row(uint16_t x, uint16_t y, uint16_t cols, uint16_t fillColor, uint16_t borderColor);
void tetris_display_square_column(uint16_t x, uint16_t y, uint16_t rows, uint16_t fillColor, uint16_t borderColor);

// Shape drawing functions (reused from Sample/KEIL/gameLoop.c)
void tetris_display_i_shape(uint16_t x, uint16_t y, uint16_t borderColor);
void tetris_display_j_shape(uint16_t x, uint16_t y, uint16_t borderColor);
void tetris_display_l_shape(uint16_t x, uint16_t y, uint16_t borderColor);
void tetris_display_o_shape(uint16_t x, uint16_t y, uint16_t borderColor);
void tetris_display_s_shape(uint16_t x, uint16_t y, uint16_t borderColor);
void tetris_display_t_shape(uint16_t x, uint16_t y, uint16_t borderColor);
void tetris_display_z_shape(uint16_t x, uint16_t y, uint16_t borderColor);

// UI drawing functions (reused from Sample/KEIL/gameLoop.c)
void tetris_display_border(void);
void tetris_display_sidebar_ui(void);
void tetris_display_time(uint8_t min, uint8_t sec);
void tetris_display_score_level(uint32_t score, uint8_t level);
void tetris_display_game_status(uint8_t is_playing); // Dynamic PLAY/PAUSE display

#endif