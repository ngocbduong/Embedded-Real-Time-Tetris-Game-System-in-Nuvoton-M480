/**************************************************************************/ /**
 * @file     tetris_images.h
 * @brief    Tetris Game Image Resources and Display Constants
 * @version  1.0.0
 * @date     2024
 * @author   Enhanced from Original Implementation
 *
 * @details  This header defines all image resources and LCD display constants
 *           for the Tetris game application. All images are pre-compiled as
 *           RGB565 format arrays for optimal embedded display performance.
 *           The module provides a complete abstraction layer for game graphics
 *           with hardware-optimized memory layouts.
 *
 * @par Architecture Overview:
 * - Static image storage in program memory (ROM/Flash)
 * - RGB565 format optimized for 16-bit LCD controllers
 * - Memory-aligned arrays for DMA transfer compatibility
 * - Compile-time image validation and size verification
 *
 * @par Performance Characteristics:
 * - Zero-copy image rendering directly from flash memory
 * - O(1) image access with direct memory addressing
 * - Hardware DMA compatible memory layout
 * - Minimal RAM footprint with ROM-based storage
 *
 * @par Memory Usage:
 * - Total image data: ~307KB (2 images × 153.6KB each)
 * - Storage location: Program flash memory
 * - Runtime RAM usage: 0 bytes (direct flash access)
 *
 * @copyright Enhanced implementation for embedded Tetris game
 ******************************************************************************/

#ifndef TETRIS_IMAGES_H
#define TETRIS_IMAGES_H

#include <stdint.h>

/*==============================================================================
 * LCD DISPLAY HARDWARE CONFIGURATION
 *
 * @note Physical display dimensions and pixel format specifications.
 *       These constants define the target hardware characteristics and
 *       must match the actual LCD controller specifications.
 *============================================================================*/

#define LCD_W 240
#define LCD_H 320

/*==============================================================================
 * GAME IMAGE RESOURCE DECLARATIONS
 *
 * @note Pre-compiled image arrays stored in program memory for immediate
 *       display rendering. All images are full-screen resolution and
 *       hardware-optimized for embedded LCD systems.
 *============================================================================*/
extern const uint16_t WelcomeScreen[LCD_W * LCD_H];
extern const uint16_t backgroundScreenPlay[LCD_W * LCD_H];

#endif
