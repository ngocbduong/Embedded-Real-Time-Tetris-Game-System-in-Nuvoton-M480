/**************************************************************************/ /**
 * @file     EBI_LCD_MODULE.h
 * @brief    External Bus Interface LCD Module Driver API
 * @version  1.0.0
 * @date     2016
 * @author   Nuvoton Technology Corp.
 *
 * @details  This header file provides the interface definitions for the EBI-based
 *           LCD module driver, including display configuration constants, color
 *           definitions, and function prototypes for LCD operations.
 *
 * @copyright (C) 2016 Nuvoton Technology Corp. All rights reserved.
 ******************************************************************************/
#ifndef __EBI_LCD_MODULE_H__
#define __EBI_LCD_MODULE_H__

/*==============================================================================
 * DISPLAY CONFIGURATION CONSTANTS
 *============================================================================*/

/**
 * @defgroup LCD_DIMENSIONS LCD Display Dimensions
 * @brief Physical dimensions of the LCD display in pixels
 * @{
 */
#define LCD_W       240     // LCD Width at pixels
#define LCD_H       320     // LCD Hight at pixels

/**
 * @defgroup APP_DIMENSIONS Application Icon Dimensions
 * @brief Standard dimensions for application icons
 * @{
 */
#define APP_W       60      // APP Icon Width at pixels
#define APP_H       60      // APP Icon Hight at pixels

/*==============================================================================
 * COLOR DEFINITIONS
 *============================================================================*/

/**
 * @defgroup RGB565_COLORS Standard RGB565 Color Palette
 * @brief Predefined colors in RGB565 format (16-bit color depth)
 * @details RGB565 format: 5 bits red, 6 bits green, 5 bits blue
 * @{
 */
#define C_WHITE     0xFFFF
#define C_BLACK     0x0000
#define C_BLUE      0x001F
#define C_BLUE2     0x051F
#define C_RED       0xF800
#define C_MAGENTA   0xF81F
#define C_GREEN     0x07E0
#define C_CYAN      0x7FFF
#define C_YELLOW    0xFFE0

/*==============================================================================
 * EXTERNAL FONT RESOURCES
 *============================================================================*/

/**
 * @defgroup FONT_RESOURCES Font Character Sets
 * @brief External font data arrays for text rendering
 * @{
 */
extern uint8_t Font8x16[];
extern uint16_t Font16x32[];

/*==============================================================================
 * FUNCTION PROTOTYPES
 *============================================================================*/

/**
 * @defgroup LCD_INIT_FUNCTIONS LCD Initialization Functions
 * @brief Hardware initialization and configuration functions
 * @{
 */

/**
 * @brief Initialize ILI9341 LCD controller
 * @details Configures the ILI9341 LCD controller with default settings
 *          including display orientation, color format, and timing parameters
 * @return None
 */
void ILI9341_Initial(void);

void Timer3_Init(void);

void LCD_WR_REG(uint16_t cmd);

void LCD_WR_DATA(uint16_t dat);

uint16_t LCD_RD_DATA(void);

void LCD_SetWindow(uint16_t x_s, uint16_t x_e, uint16_t y_s, uint16_t y_e);

void LCD_PutString(uint16_t x, uint16_t y, uint8_t *s, uint32_t fColor, uint32_t bColor);

void LCD_PutChar16x32(uint16_t x, uint16_t y, uint16_t c, uint32_t fColor, uint32_t bColor);

void LCD_BlankArea(uint16_t X, uint16_t Y, uint16_t W, uint16_t H, uint16_t color);

uint16_t Get_TP_X(void);

uint16_t Get_TP_Y(void);

#endif  /* __EBI_LCD_MODULE_H__ */

/*** (C) COPYRIGHT 2016 Nuvoton Technology Corp. ***/
