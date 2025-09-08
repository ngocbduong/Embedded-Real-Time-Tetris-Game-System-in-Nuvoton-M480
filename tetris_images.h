#ifndef TETRIS_IMAGES_H
#define TETRIS_IMAGES_H

#include <stdint.h>

// Image dimensions
#define LCD_W 240
#define LCD_H 320

// Image arrays declarations
extern const uint16_t WelcomeScreen[LCD_W * LCD_H];
extern const uint16_t backgroundScreenPlay[LCD_W * LCD_H];

#endif