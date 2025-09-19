/******************************************************************************
 * @file     EBI_LCD_Module.c
 * @brief    LCD module interface driver using External Bus Interface (EBI)
 * @version  1.0.0
 * @date     2016
 *
 * @details  This module provides hardware abstraction layer for ILI9341 LCD
 *           controller communication via EBI interface. Includes touch panel
 *           ADC integration and timer-based control mechanisms.
 *
 * @copyright (C) 2016 Nuvoton Technology Corp. All rights reserved.
 ******************************************************************************/
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "NuMicro.h"
#include "EBI_LCD_Module.h"

/*===========================================================================*/
/* Hardware Configuration Macros                                            */
/*===========================================================================*/

/** @brief LCD Register Select (RS) pin control configuration */
#define PH_CTRL_RS      1

#if PH_CTRL_RS

/** @brief Set RS pin high - Data mode */
#define SET_RS          PH3 = 1;
/** @brief Set RS pin low - Command mode */
#define CLR_RS          PH3 = 0;
#endif

/** @brief LCD Reset pin control macros */
#define SET_RST         PB6 = 1;
#define CLR_RST         PB6 = 0;

/*===========================================================================*/
/* Global Variables                                                         */
/*===========================================================================*/

/** @brief Timer3 interrupt service flag */
volatile    uint8_t     Timer3_flag = 0;
/** @brief Timer3 interrupt counter for periodic operations */
volatile    uint8_t     Timer3_cnt = 0;
/** @brief ADC conversion complete flag for touch panel */
volatile    uint32_t    g_u32AdcIntFlag_TP;

/*===========================================================================*/
/* Timer Management Functions                                               */
/*===========================================================================*/

/**
 * @brief   Timer3 interrupt service routine
 * @details Handles 100ms periodic timer interrupts for system timing control.
 *          Updates global timing flags and counters for application use.
 * @note    This ISR is referenced in startup_M480.s vector table
 */
void TMR3_IRQHandler(void)
{
    /* Clear timer interrupt flag */
    TIMER3->INTSTS |= TIMER_INTSTS_TIF_Msk;

    /* Signal timer event completion */
    Timer3_flag = 1;

    /* Increment periodic counter */
    Timer3_cnt = Timer3_cnt + 1;

}

/**
 * @brief   Initialize Timer3 for periodic operation
 * @details Configures Timer3 in periodic mode with 100ms interval.
 *          Enables interrupt generation and starts timer operation.
 * @note    Timer frequency calculation: 1/12MHz * 1200000 = 100ms
 */
void Timer3_Init(void)
{
    /* Configure compare value for 100ms period at 12MHz clock */
    TIMER3->CMP = 1200000;

    /* Enable Timer3 interrupt and set Timer3 as Periodic Mode, prescale = 0 (/1) */
    TIMER3->CTL = TIMER_CTL_INTEN_Msk | TIMER_PERIODIC_MODE;

    /* Enable Timer3 interrupt in NVIC */
    NVIC_EnableIRQ(TMR3_IRQn);

    /* Start timer operation */
    TIMER3->CTL |= TIMER_CTL_CNTEN_Msk;

    /* Clear Timer3_flag */
    Timer3_flag = 0;

    /* Reset Timer3_cnt */
    Timer3_cnt = 0;

}

/*===========================================================================*/
/* LCD Communication Interface Functions                                    */
/*===========================================================================*/

/**
 * @brief   Transmit command to LCD controller
 * @param   cmd Command value to be transmitted
 * @details Sends command via EBI interface with proper RS pin control.
 *          RS pin is set low for command mode transmission.
 */
#if PH_CTRL_RS
void LCD_WR_REG(uint16_t cmd)
{
    CLR_RS /* Command mode */
    EBI0_WRITE_DATA16(0x00000000, cmd);
    SET_RS /* Return to data mode */
}
#else
void LCD_WR_REG(uint16_t cmd)
{
    EBI0_WRITE_DATA16(0x00000000, cmd);
}
#endif

/**
 * @brief   Transmit data to LCD controller
 * @param   dat Data value to be transmitted
 * @details Sends data via EBI interface in data mode (RS high).
 */
void LCD_WR_DATA(uint16_t dat)
{
    EBI0_WRITE_DATA16(0x00030000, dat);

}

/**
 * @brief   Read data from LCD controller
 * @return  16-bit data value read from LCD
 * @details Performs read operation via EBI interface from LCD memory.
 */
uint16_t LCD_RD_DATA(void)
{
    return EBI0_READ_DATA16(0x00030000);
}

/*===========================================================================*/
/* LCD Display Control Functions                                           */
/*===========================================================================*/

/**
 * @brief   Configure LCD display window
 * @param   x_s X-axis start coordinate
 * @param   x_e X-axis end coordinate
 * @param   y_s Y-axis start coordinate
 * @param   y_e Y-axis end coordinate
 * @details Sets the active drawing area for subsequent pixel operations.
 *          Uses standard LCD controller commands for window definition.
 */
void LCD_SetWindow(uint16_t x_s, uint16_t x_e, uint16_t y_s, uint16_t y_e)
{
    /* Configure column address range */
    LCD_WR_REG(0x2A);
    LCD_WR_DATA(x_s>>8);
    LCD_WR_DATA(x_s);
    LCD_WR_DATA(x_e>>8);
    LCD_WR_DATA(x_e);

    /* Configure row address range */
    LCD_WR_REG(0x2B);
    LCD_WR_DATA(y_s>>8);
    LCD_WR_DATA(y_s);
    LCD_WR_DATA(y_e>>8);
    LCD_WR_DATA(y_e);

    /* Prepare for memory write operation */
    LCD_WR_REG(0x2C);

}

/**
 * @brief   Initialize ILI9341 LCD controller
 * @details Performs complete hardware and software initialization sequence
 *          including reset timing, register configuration, and display setup.
 *          Configures power management, gamma correction, and display parameters.
 */
void ILI9341_Initial(void)
{
    /* Hardware reset sequence with proper timing */
    SET_RST;
    CLK_SysTickDelay(5000);     // Delay 5ms

    CLR_RST;
    CLK_SysTickDelay(20000);    // Delay 20ms

    SET_RST;
    CLK_SysTickDelay(40000);    // Delay 40ms

    /* Power control configuration sequence */
    LCD_WR_REG(0xCB);
    LCD_WR_DATA(0x39);
    LCD_WR_DATA(0x2C);
    LCD_WR_DATA(0x00);
    LCD_WR_DATA(0x34);
    LCD_WR_DATA(0x02);

    LCD_WR_REG(0xCF);
    LCD_WR_DATA(0x00);
    LCD_WR_DATA(0xC1);
    LCD_WR_DATA(0x30);

    /* Driver timing control */
    LCD_WR_REG(0xE8);
    LCD_WR_DATA(0x85);
    LCD_WR_DATA(0x00);
    LCD_WR_DATA(0x78);

    LCD_WR_REG(0xEA);
    LCD_WR_DATA(0x00);
    LCD_WR_DATA(0x00);

    /* Power on sequence control */
    LCD_WR_REG(0xED);
    LCD_WR_DATA(0x64);
    LCD_WR_DATA(0x03);
    LCD_WR_DATA(0x12);
    LCD_WR_DATA(0x81);

    /* Pump ratio control */
    LCD_WR_REG(0xF7);
    LCD_WR_DATA(0x20);

    /* Power control registers */
    LCD_WR_REG(0xC0);
    LCD_WR_DATA(0x23);

    LCD_WR_REG(0xC1);
    LCD_WR_DATA(0x10);

    /* VCOM control */
    LCD_WR_REG(0xC5);
    LCD_WR_DATA(0x3e);
    LCD_WR_DATA(0x28);

    LCD_WR_REG(0xC7);
    LCD_WR_DATA(0x86);

    /* Memory access control - Display orientation */
    LCD_WR_REG(0x36);
    LCD_WR_DATA(0x48);

    /* Pixel format - 16-bit RGB565 */
    LCD_WR_REG(0x3A);
    LCD_WR_DATA(0x55);

    /* Frame rate control */
    LCD_WR_REG(0xB1);
    LCD_WR_DATA(0x00);
    LCD_WR_DATA(0x18);

    /* Display function control */
    LCD_WR_REG(0xB6);
    LCD_WR_DATA(0x08);
    LCD_WR_DATA(0x82);
    LCD_WR_DATA(0x27);

    /* 3Gamma function disable */
    LCD_WR_REG(0xF2);
    LCD_WR_DATA(0x00);

    /* Gamma curve selection */
    LCD_WR_REG(0x26);
    LCD_WR_DATA(0x01);

    /* Positive gamma correction */
    LCD_WR_REG(0xE0);
    LCD_WR_DATA(0x0F);
    LCD_WR_DATA(0x31);
    LCD_WR_DATA(0x2B);
    LCD_WR_DATA(0x0C);
    LCD_WR_DATA(0x0E);
    LCD_WR_DATA(0x08);
    LCD_WR_DATA(0x4E);
    LCD_WR_DATA(0xF1);
    LCD_WR_DATA(0x37);
    LCD_WR_DATA(0x07);
    LCD_WR_DATA(0x10);
    LCD_WR_DATA(0x03);
    LCD_WR_DATA(0x0E);
    LCD_WR_DATA(0x09);
    LCD_WR_DATA(0x00);

    /* Negative gamma correction */
    LCD_WR_REG(0xE1);
    LCD_WR_DATA(0x00);
    LCD_WR_DATA(0x0E);
    LCD_WR_DATA(0x14);
    LCD_WR_DATA(0x03);
    LCD_WR_DATA(0x11);
    LCD_WR_DATA(0x07);
    LCD_WR_DATA(0x31);
    LCD_WR_DATA(0xC1);
    LCD_WR_DATA(0x48);
    LCD_WR_DATA(0x08);
    LCD_WR_DATA(0x0F);
    LCD_WR_DATA(0x0C);
    LCD_WR_DATA(0x31);
    LCD_WR_DATA(0x36);
    LCD_WR_DATA(0x0F);

    /* Exit sleep mode */
    LCD_WR_REG(0x11);
    CLK_SysTickDelay(200000);   // Delay 200ms

    /* Enable display output */
    LCD_WR_REG(0x29);           //Display on

    printf("Initial ILI9341 LCD Module done.\n\n");

}

/*===========================================================================*/
/* Text Rendering Functions                                                 */
/*===========================================================================*/

/**
 * @brief   Render 8x16 ASCII character
 * @param   x X-coordinate for character placement
 * @param   y Y-coordinate for character placement
 * @param   c ASCII character code
 * @param   fColor Foreground color (16-bit RGB565)
 * @param   bColor Background color (16-bit RGB565)
 * @details Renders character using bitmap font data with pixel-level control.
 */
void LCD_PutChar8x16(uint16_t x, uint16_t y, uint8_t c, uint32_t fColor, uint32_t bColor)
{
    uint32_t    i, j;
    uint8_t     m;

    for(i=0; i<16; i++) {
        m = Font8x16[c*16+i];
        LCD_SetWindow(x, x+7, y+i, y+i);
        for(j=0; j<8; j++) {
            if((m & 0x80) == 0x80) {
                LCD_WR_DATA(fColor);
            } else {
                LCD_WR_DATA(bColor);
            }
            m <<= 1;
        }
    }

}

/**
 * @brief   Render ASCII string
 * @param   x X-coordinate for string start position
 * @param   y Y-coordinate for string start position
 * @param   s Pointer to null-terminated string
 * @param   fColor Foreground color (16-bit RGB565)
 * @param   bColor Background color (16-bit RGB565)
 * @details Renders string with automatic character spacing using 8x16 font.
 */
void LCD_PutString(uint16_t x, uint16_t y, uint8_t *s, uint32_t fColor, uint32_t bColor)
{
    uint8_t     l = 0;

    while(*s) {
        if(*s < 0x80) {
            LCD_PutChar8x16(x+l*8, y, *s, fColor, bColor);
            s++;
            l++;
        }
    }

}

/**
 * @brief   Render large 16x32 numeric digit
 * @param   x X-coordinate for digit placement
 * @param   y Y-coordinate for digit placement
 * @param   c Numeric digit (0-9)
 * @param   fColor Foreground color (16-bit RGB565)
 * @param   bColor Background color (16-bit RGB565)
 * @details Renders large numeric digits using 16x32 bitmap font data.
 */
void LCD_PutChar16x32(uint16_t x, uint16_t y, uint16_t c, uint32_t fColor, uint32_t bColor)
{
    uint32_t    i, j;
    uint16_t    m;

    for(i=0; i<32; i++) {
        m = Font16x32[c*32+i];
        LCD_SetWindow(x, x+15, y+i, y+i);
        for(j=0; j<16; j++) {
            if((m & 0x8000) == 0x8000) {
                LCD_WR_DATA(fColor);
            } else {
                LCD_WR_DATA(bColor);
            }
            m <<= 1;
        }
    }

}

/*===========================================================================*/
/* Graphics Primitive Functions                                            */
/*===========================================================================*/

/**
 * @brief   Fill rectangular area with solid color
 * @param   X Left boundary coordinate (0-239)
 * @param   Y Top boundary coordinate (0-319)
 * @param   W Area width in pixels
 * @param   H Area height in pixels
 * @param   color Fill color (16-bit RGB565)
 * @details Efficiently fills specified rectangular region with uniform color.
 * @note    Coordinates must satisfy: X+W < 240, Y+H < 320
 */
void LCD_BlankArea(uint16_t X, uint16_t Y, uint16_t W, uint16_t H, uint16_t color)
{
    uint16_t    i, j;

    LCD_SetWindow(X, X+W-1, Y, Y+H-1);
    for(j=0; j<H; j++) {
        for(i=0; i<W; i++)
            LCD_WR_DATA(color);
    }

}

/*===========================================================================*/
/* Touch Panel Interface Functions                                         */
/*===========================================================================*/


/**
 * @brief   Acquire X-coordinate from resistive touch panel
 * @return  X-coordinate in LCD pixel space (0 to LCD_W-1)
 * @details Configures GPIO pins for X-axis measurement, performs ADC conversion,
 *          and applies calibration transform to convert raw ADC to screen coordinates.
 * @note    Uses ADC channel 8 (PB8) for Y+ measurement with X-axis drive
 */
uint16_t Get_TP_X(void)
{
    uint16_t    x_adc_in;
    uint16_t    X_pos;

    /* Configure GPIO for X-axis measurement */
    PB9 = 1;
    PH4 = 0;
    GPIO_SetMode(PB, BIT9, GPIO_MODE_OUTPUT);   // XR
    GPIO_SetMode(PH, BIT4, GPIO_MODE_OUTPUT);   // XL
    GPIO_SetMode(PH, BIT5, GPIO_MODE_INPUT);    // YD

    /* Configure ADC input pin (PB8 - Y+) */
    SYS->GPB_MFPH &= ~(SYS_GPB_MFPH_PB8MFP_Msk | SYS_GPB_MFPH_PB9MFP_Msk);
    SYS->GPB_MFPH |= SYS_GPB_MFPH_PB8MFP_EADC0_CH8;

    /* Disable digital input path to prevent leakage */
    GPIO_DISABLE_DIGITAL_PATH(PB, BIT8);

    /* Configure ADC sample module for software trigger */
    EADC_ConfigSampleModule(EADC, 1, EADC_SOFTWARE_TRIGGER, 8); // YU

    /* Clear previous interrupt flags */
    EADC_CLR_INT_FLAG(EADC, EADC_STATUS2_ADIF1_Msk);

    /* Enable ADC interrupts */
    EADC_ENABLE_INT(EADC, BIT1);    //Enable sample module A/D ADINT1 interrupt.
    EADC_ENABLE_SAMPLE_MODULE_INT(EADC, 1, BIT1);    //Enable sample module 1 interrupt.
    NVIC_EnableIRQ(EADC01_IRQn);

    /* Initiate ADC conversion */
    g_u32AdcIntFlag_TP = 0;
    EADC_START_CONV(EADC, BIT1);

    /* Wait ADC interrupt (g_u32AdcIntFlag_TP will be set at IRQ_Handler function) */
    while(g_u32AdcIntFlag_TP == 0) {};
    x_adc_in = EADC_GET_CONV_DATA(EADC, 1)>>2;

    /* Apply calibration transformation */
    X_pos = (x_adc_in - 170)/2.8;	// range of x_adc_in is [0:842]

    if(X_pos >= (LCD_W - 1)) X_pos = LCD_W - 1;

    printf("Position X: %d\n", X_pos);
    return X_pos;

}

/**
 * @brief   Acquire Y-coordinate from resistive touch panel
 * @return  Y-coordinate in LCD pixel space (0 to LCD_H-1)
 * @details Configures GPIO pins for Y-axis measurement, performs ADC conversion,
 *          and applies calibration transform to convert raw ADC to screen coordinates.
 * @note    Uses ADC channel 9 (PB9) for X+ measurement with Y-axis drive
 */
uint16_t Get_TP_Y(void)
{
    uint16_t    y_adc_in;
    uint16_t    Y_pos;

    /* Configure GPIO for Y-axis measurement */
    PB8 = 1;
    PH5 = 0;
    GPIO_SetMode(PB, BIT8, GPIO_MODE_OUTPUT);   // YU
    GPIO_SetMode(PH, BIT5, GPIO_MODE_OUTPUT);   // YD
    GPIO_SetMode(PH, BIT4, GPIO_MODE_INPUT);    // XL

    /* Configure ADC input pin (PB9 - X+) */
    SYS->GPB_MFPH &= ~(SYS_GPB_MFPH_PB8MFP_Msk | SYS_GPB_MFPH_PB9MFP_Msk);
    SYS->GPB_MFPH |= SYS_GPB_MFPH_PB9MFP_EADC0_CH9;

    /* Disable digital input path to prevent leakage */
    GPIO_DISABLE_DIGITAL_PATH(PB, BIT9);

    /* Configure ADC sample module for software trigger */
    EADC_ConfigSampleModule(EADC, 2, EADC_SOFTWARE_TRIGGER, 9); // XR

    /* Clear the A/D ADINT1 interrupt flag for safe */
    EADC_CLR_INT_FLAG(EADC, EADC_STATUS2_ADIF1_Msk);

    /* Enable the sample module 2 interrupt. */
    EADC_ENABLE_INT(EADC, BIT2);    //Enable sample module A/D ADINT1 interrupt.
    EADC_ENABLE_SAMPLE_MODULE_INT(EADC, 1, BIT2);    //Enable sample module 2 interrupt.
    NVIC_EnableIRQ(EADC02_IRQn);

    /* Reset the ADC interrupt indicator and trigger sample module 2 to start A/D conversion */
    g_u32AdcIntFlag_TP = 0;
    EADC_START_CONV(EADC, BIT2);

    /* Wait ADC interrupt (g_u32AdcIntFlag_TP will be set at IRQ_Handler function) */
    while(g_u32AdcIntFlag_TP == 0) {};
    y_adc_in = EADC_GET_CONV_DATA(EADC, 2)>>2;

    /* Apply calibration transformation */
	Y_pos = (y_adc_in - 150)/2.34; // range of y_adc_in is [0:898.8]

    /* Clamp to valid screen bounds */
    if(Y_pos >= (LCD_H - 1)) Y_pos = LCD_H - 1;

    printf("Position Y : %d \n", Y_pos);
    return Y_pos;

}

/*===========================================================================*/
/* ADC Interrupt Service Routines                                          */
/*===========================================================================*/

/**
 * @brief   ADC01 interrupt service routine
 * @details Handles ADC conversion completion for touch panel X/Y measurements.
 *          Clears interrupt flags and signals completion to application layer.
 * @note    This ISR is referenced in startup_M480.s vector table
 */
void EADC01_IRQHandler(void)
{
    /* Clear ADC interrupt status */
    EADC_CLR_INT_FLAG(EADC, EADC_STATUS2_ADIF1_Msk);

    /* Signal conversion completion */
    g_u32AdcIntFlag_TP = 1;

}

