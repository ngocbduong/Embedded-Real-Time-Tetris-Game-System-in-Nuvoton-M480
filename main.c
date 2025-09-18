/******************************************************************************
 * @file     main.c
 * @brief    This is a M480 EBI sample code to drive the LCD displaying and
 *           also utilize ADC to judge the position of finger touch.
 * @version  1.0.0
 * @Copyright (C) 2016 Nuvoton Technology Corp. All rights reserved.
 ******************************************************************************/
#include <stdio.h>
#include "NuMicro.h"
#include "EBI_LCD_Module.h"
#include "game_state.h"
#include "tetris_states.h"


/*---------------------------------------------------------------------------*/
/* Define                                                                    */
/*---------------------------------------------------------------------------*/
#define HXTSTB 1 << 0     // HXT Clock Sourse Stable Flag
#define PLLSTB 1<<2				// Internal PLL Clock Source Stable Flag
#define HXTEN  1<<0				// HXT Enable Bit, write 1 to enable 
#define DEBOUNCE_DELAY_MS 250   //Debounce delay time (REDUCED for better sensitivity)


/*---------------------------------------------------------------------------*/
/* Global variables                                                          */
/*---------------------------------------------------------------------------*/
volatile uint8_t Timer0_flag = 0;
volatile uint8_t Timer0_cnt = 0;
volatile uint8_t Timer1_flag = 0;
volatile uint8_t Timer1_cnt = 0;
volatile uint32_t millis = 0;
volatile Game_State current_state = WELCOME; //Initial state for test compiling configuration.
volatile uint8_t switchPressed = 0; // Flag for SW1 debouncing
volatile uint8_t switch3Pressed = 0; // Flag for SW3 debouncing
volatile uint8_t rightPressed = 0; // Flag for RIGHT joystick debouncing (PG.4)
volatile uint8_t upPressed = 0; // Flag for UP joystick debouncing (PG.2)
volatile uint8_t leftPressed = 0; // Flag for LEFT joystick debouncing (PC.9)
volatile uint8_t downPressed = 0; // Flag for DOWN joystick debouncing (PC.10)

/*---------------------------------------------------------------------------*/
/* Functions                                                                 */
/*---------------------------------------------------------------------------*/
//System intialization
void SYS_Init(void)
{
    /* Unlock protected registers */
    SYS_UnlockReg();

    // /* Enable External XTAL (4~24 MHz) */
    // CLK_EnableXtalRC(CLK_PWRCTL_HXTEN_Msk);

    // /* Waiting for 12MHz clock ready */
    // CLK_WaitClockReady(CLK_STATUS_HXTSTB_Msk);

    // /* Switch HCLK clock source to HXT */
    // CLK_SetHCLK(CLK_CLKSEL0_HCLKSEL_HXT,CLK_CLKDIV0_HCLK(1));

    // /* Set core clock as PLL_CLOCK from PLL */
    // CLK_SetCoreClock(FREQ_192MHZ);

    // /* Set both PCLK0 and PCLK1 as HCLK/2 */
    // CLK->PCLKDIV = CLK_PCLKDIV_PCLK0DIV2 | CLK_PCLKDIV_PCLK1DIV2;

    // /* Select IP clock source */
    // CLK_SetModuleClock(UART0_MODULE, CLK_CLKSEL1_UART0SEL_HXT, CLK_CLKDIV0_UART0(1));
    // CLK_SetModuleClock(EADC_MODULE, 0, CLK_CLKDIV0_EADC(8));
    // CLK_SetModuleClock(TMR3_MODULE, CLK_CLKSEL1_TMR3SEL_HXT, 0);

    // /* Enable IP clock */
    // CLK_EnableModuleClock(UART0_MODULE);
    // CLK_EnableModuleClock(EBI_MODULE);
    // CLK_EnableModuleClock(EADC_MODULE);
    // CLK_EnableModuleClock(TMR3_MODULE);

    //Enable and wait HXT stable
    CLK->PWRCTL |= HXTEN; // Enable HXT
    while(!(CLK->STATUS & HXTSTB));

    //Switch HCLK clock source to HXT (safe practice)
    CLK->CLKSEL0 &= ~(0b111 << 0);
	CLK->CLKSEL0 |= (0b000 << 0);

    //Set core clock as PLL_CLOCK from PLL
    CLK->PLLCTL &=(~(0xFFFF << 0));      // Clear PLLCTL[15:0]
	CLK->PLLCTL &= (~(1 << 19)); 				// PLL Source is HXT
	CLK->PLLCTL &= (~(1 << 16));				// PLL is in normal mode
		
	// Configure PLL output frequency
	// FIN = 12 MHZ; FOUT = 192 MHZ
	// NR = 2 -> INDIV = 1
	// NF = 32 -> FBDIV = 30
	// NO = 2 -> OUTDIV = "01"
	CLK->PLLCTL |= (1 << 9); 	  // INDIV
	CLK->PLLCTL |= (30 << 0);    // FBDIV
	CLK->PLLCTL |= (0b11 << 14); // OUTDIV
	CLK->PLLCTL &= ~(1 << 18);   // PLL clock enable
    while (!(CLK->STATUS & PLLSTB)); // Wait for PLL to stabilize

    // Set HCLK to PLLFOUT
	CLK->CLKSEL0 &= (~(0x07 << 0)); // Clear current settings for 
    CLK->CLKSEL0 |= 0x02; 					// Set a new value

    // Set HCLK Divider to 0
	CLK->CLKDIV0 &= (~(0x0F<<0)); // Clear current settings for HCLKDIV
	CLK->CLKDIV0 |= (0x00 << 0);			// Set new value

    // Set both PCLK0 and PCLK1 as HCLK/2
    CLK->PCLKDIV &= ~((0x07 << 0) | (0x07 << 4));
	CLK->PCLKDIV |= ((0x1 << 0) | (0x1 << 4));

    //UART 0 clock setting: Set UART0 clock source to HXT
	CLK->CLKSEL1 &= ~(0b11 << 24); 		// Clear bits 25:24 
	CLK->CLKSEL1 |= (0b00 << 24);       // Set to HXT
	CLK->CLKDIV0 &= ~(0xF << 8);		// Clock divider is 1
	CLK->APBCLK0 |= (1 << 16); 			// Enable UART0 clock

	//EADC clock setting: EADC clock source is PCLK1 96 MHz (COMMENTED OUT - NOT USED IN TETRIS GAME)
	// CLK->CLKDIV0 &= ~(0x0FF << 16);		// Clear current settings
	// CLK->CLKDIV0 |= (7 << 16); 		// EADC clock divider is (7+1)
	// CLK->APBCLK0 |= (1 << 28); 			// enable EADC0 clock

    // TM1 clock selection 
	CLK->CLKSEL1 &= ~ (0b111 << 12); // clear setting
	CLK->CLKSEL1 |= (0b000 << 12); 	// Clock source from HXT
	CLK->APBCLK0 |= (1 << 3); 		// Clock enable for Timer 1
		
	// TM0 clock selection 
	CLK->CLKSEL1 &= ~ (0b111 << 8); // clear setting
	CLK->CLKSEL1 |= (0b000 << 8); 	// Clock source from HXT
	CLK->APBCLK0 |= (1 << 2); 		// Clock enable for Timer 0
		
	// TM2 clock selection
	CLK->CLKSEL1 &= ~ (0b111 << 16); // clear setting
	CLK->CLKSEL1 |= (0b000 << 16);  // Clock source from HXT
	CLK->APBCLK0 |= (1 << 4);       // Clock enable for Timer 2

	// EBI Controller Clock Enable Bit
	CLK->AHBCLK |= (1 << 3);  

    /*---------------------------------------------------------------------------------------------------------*/
    /* Init I/O Multi-function                                                                                 */
    /*---------------------------------------------------------------------------------------------------------*/

    /*=== EBI (LCD module) mult-function pins ===*/
    /* EBI AD0~5 pins on PG.9~14 */
    SYS->GPG_MFPH &= ~(SYS_GPG_MFPH_PG9MFP_Msk  | SYS_GPG_MFPH_PG10MFP_Msk |
                       SYS_GPG_MFPH_PG11MFP_Msk | SYS_GPG_MFPH_PG12MFP_Msk |
                       SYS_GPG_MFPH_PG13MFP_Msk | SYS_GPG_MFPH_PG14MFP_Msk);
    SYS->GPG_MFPH |= (SYS_GPG_MFPH_PG9MFP_EBI_AD0  | SYS_GPG_MFPH_PG10MFP_EBI_AD1 |
                      SYS_GPG_MFPH_PG11MFP_EBI_AD2 | SYS_GPG_MFPH_PG12MFP_EBI_AD3 |
                      SYS_GPG_MFPH_PG13MFP_EBI_AD4 | SYS_GPG_MFPH_PG14MFP_EBI_AD5);

    /* EBI AD6, AD7 pins on PD.8, PD.9 */
    SYS->GPD_MFPH &= ~(SYS_GPD_MFPH_PD8MFP_Msk | SYS_GPD_MFPH_PD9MFP_Msk);
    SYS->GPD_MFPH |= (SYS_GPD_MFPH_PD8MFP_EBI_AD6 | SYS_GPD_MFPH_PD9MFP_EBI_AD7);

    /* EBI AD8, AD9 pins on PE.14, PE.15 */
    SYS->GPE_MFPH &= ~(SYS_GPE_MFPH_PE14MFP_Msk | SYS_GPE_MFPH_PE15MFP_Msk);
    SYS->GPE_MFPH |= (SYS_GPE_MFPH_PE14MFP_EBI_AD8 | SYS_GPE_MFPH_PE15MFP_EBI_AD9);

    /* EBI AD10, AD11 pins on PE.1, PE.0 */
    SYS->GPE_MFPL &= ~(SYS_GPE_MFPL_PE1MFP_Msk | SYS_GPE_MFPL_PE0MFP_Msk);
    SYS->GPE_MFPL |= (SYS_GPE_MFPL_PE1MFP_EBI_AD10 | SYS_GPE_MFPL_PE0MFP_EBI_AD11);

    /* EBI AD12~15 pins on PH.8~11 */
    SYS->GPH_MFPH &= ~(SYS_GPH_MFPH_PH8MFP_Msk  | SYS_GPH_MFPH_PH9MFP_Msk |
                       SYS_GPH_MFPH_PH10MFP_Msk | SYS_GPH_MFPH_PH11MFP_Msk);
    SYS->GPH_MFPH |= (SYS_GPH_MFPH_PH8MFP_EBI_AD12  | SYS_GPH_MFPH_PH9MFP_EBI_AD13 |
                      SYS_GPH_MFPH_PH10MFP_EBI_AD14 | SYS_GPH_MFPH_PH11MFP_EBI_AD15);

    /* Configure PH.3 as Output mode for LCD_RS (use GPIO PH.3 to control LCD_RS) */
    GPIO_SetMode(PH, BIT3, GPIO_MODE_OUTPUT);
    PH3 = 1;

    /* EBI RD and WR pins on PE.4 and PE.5 */
    SYS->GPE_MFPL &= ~(SYS_GPE_MFPL_PE4MFP_Msk | SYS_GPE_MFPL_PE5MFP_Msk);
    SYS->GPE_MFPL |= (SYS_GPE_MFPL_PE4MFP_EBI_nWR | SYS_GPE_MFPL_PE5MFP_EBI_nRD);

    /* EBI CS0 pin on PD.14 */
    SYS->GPD_MFPH &= ~SYS_GPD_MFPH_PD14MFP_Msk;
    SYS->GPD_MFPH |= SYS_GPD_MFPH_PD14MFP_EBI_nCS0;

    /* Configure PB.6 and PB.7 as Output mode for LCD_RST and LCD_Backlight */
    GPIO_SetMode(PB, BIT6, GPIO_MODE_OUTPUT);
    GPIO_SetMode(PB, BIT7, GPIO_MODE_OUTPUT);
    PB6 = 1;
    PB7 = 0;

    /*=== UART mult-function pins ===*/
    /* Set PD.2 and PD.3 multi-function pins for UART0 RXD, TXD */
    SYS->GPD_MFPL &= ~(SYS_GPD_MFPL_PD2MFP_Msk | SYS_GPD_MFPL_PD3MFP_Msk);
    SYS->GPD_MFPL |= (SYS_GPD_MFPL_PD2MFP_UART0_RXD | SYS_GPD_MFPL_PD3MFP_UART0_TXD);
    
    SYS_LockReg();
}

void Joystick_Init(void)
{
    // All joystick pins now configured in interrupt setup functions
    // This function kept for compatibility but no longer needed
}

void UART0_Config(void)
{
    SYS_UnlockReg();
    // Pin configuration
    // PB.12 (RX) --> Input ; PB.13 (TX) --> output
    PB->MODE &= ~(0b11 << 24);           // PB.12 as input
    PB->MODE &= ~(0b11 << 26);           // clear setting PB.13
    PB->MODE |=  (0b01 << 26);           // PB.13 as output push-pull mode

    // Set GPB Multi-function pins for UART0 RXD and TXD
    SYS->GPB_MFPH &= ~((0xF << 16) | (0xF << 20));   // Clear current settings PB.12 -> [19:16]; PB.13 [23:20]
    SYS->GPB_MFPH |=  ((6 << 16) | (6 << 20));       // UART0 - MFP6

    /* Init UART to 115200-8n1 for print message */
    // UART 0 operation configuration
    UART0->LINE |=  (0b11 << 0);        // 8 data bit
    UART0->LINE &= ~(1 << 2);           // One stop bit
    UART0->LINE &= ~(1 << 3);           // No parity bit

    UART0->FIFO |=  ((1 << 1)           // Clear RX FIFO
                   | (1 << 2));         // Clear TX FIFO
    UART0->FIFO &= ~(0xF << 16);        // FIFO Trigger level is 1 byte

    // Baud rate config: Mode 1 - 115200 bps - Page 1191 - TRM
    UART0->BAUD &= ~((0b11 << 28) | (0xF << 24) | (0xFFFF << 0)); // clear the current bits
    UART0->BAUD |=  ((0b10 << 28)      // set to mode 1
                   | (12 << 24)        // set the extra divider EDIVM1 = 12
                   | 6);               // BRD = 6

    /* Calucation backward the Baud rate to check
    Baud Rate = UART_CLK / [ (EDIVM1 + 1) × (BRD + 2) ]
              = 12,000,000 / [13 × 8]
              = 12,000,000 / 104
              = 115,384.6 bps */

    SYS_LockReg();
}

void EBI_Config(void)
{
    SYS_UnlockReg();
    /* Initialize EBI bank0 to access external LCD Module */
    // Configure EBI_CTL0 for bank 0
    EBI->CTL0 &= ~((1 << 0) | (1 << 1) | (1 << 2) | (1 << 3) | (1 << 4) | (0b111 << 8)); // clear the current bit

    EBI->CTL0 |= ((1 << 0)      // Enable EBI
               | (1 << 1)       // 16-bit data bus
               | (0 << 2)       // CS active low
               | (0 << 3)       // Address/Data not separated
               | (1 << 4))      // Continuous access
               | (0b001 << 8); 

    EBI->TCTL0 &= ~((1 << 22) | (1 << 23)); // clear the current bit
    EBI->TCTL0 |=  (1 << 22)    // Data Access Hold Time (tAHD) during EBI reading Disabled
                | (1 << 23);    // Data Access Hold Time (tAHD) during EBI writing Disabled
    SYS_LockReg();
}

void GPIO_Config(void)
{
    SYS_UnlockReg();
    /* Set PH7/PH6 as output mode for LED1/LED2 */
    // Configure PH.7 and PH.6 as output (each pin uses 2 bits in PH->MODE)
    PH->MODE &= ~((0x3 << 14) | (0x3 << 12));   // Clear mode bits for PH.7 and PH.6
    PH->MODE |=  ((0x1 << 14) | (0x1 << 12));   // Set to push-pull output mode

    // Set PH.7 and PH.6 high
    PH->DOUT |= (1 << 7) | (1 << 6);
    SYS_LockReg();
}

void EADC_Config(void)
{
    // COMMENTED OUT - EADC NOT USED IN TETRIS GAME (USES JOYSTICK/BUTTONS INSTEAD)
    /*
    SYS_UnlockReg();
    EADC->CTL    &= ~(1 << 8);         // Single-end analog input mode
    EADC->CTL    &= ~(0b11 << 6);      // clear the current bit
    EADC->CTL    |=  (0b11 << 6);      // 12-bit resolution

    EADC->CTL    |=  (1 << 0);         // Enable EADC
    while (!(EADC0->PWRM & (1 << 0))); // Wait for EADC is ready for conversion

    // Configure sample module 0 for EADC0_CH1, software trigger
    EADC->SCTL[0] &= ~(0x1F << 16);    // TRGSEL = 0 -> Disable trigger or software trigger
    EADC->SCTL[0] &= ~(0xF << 0);      // Clear settings for channel selection
    EADC->SCTL[0] |=  (1 << 0);        // Select EADC0_CH1

    EADC->STATUS2 =  (1 << 0);         // Clear any previous interrupt flags for sure
    EADC->SWTRG   |= (1 << 0);         // Trigger conversion
    SYS_LockReg();
    */
}

/*
TIMR0 - GAME TIMER COUNTER
TIMR1 - TETROMINO AUTO_DROP SPED
TIMR2 - MS counter for debouncing precision
*/

void Timer0_Init(void)
{
    SYS_UnlockReg();
    // Set Prescale
    TIMER0->CTL &= ~(0xFF << 0);        // clear current setting for Prescale
    TIMER0->CTL |=  (11 << 0);          // Prescale = (11+1) = 12

    // Duration = 1s => Target Timer Count = 999999
    TIMER0->CMP = 999999;

    // Set TM0 operation mode to Periodic Mode
    TIMER0->CTL &= ~(0b11 << 27);       // Clear current settings
    TIMER0->CTL |=  (0b01 << 27);       // Periodic Mode

    // The behavior selection in periodic mode is Enabled.
    TIMER0->CTL |=  (1 << 20);

    // // Enable TM0 interrupt flag TIF
    // TIMER0->CTL |=  (1 << 29);

    // Configure Interrupt
    // Enable TM0 interrupt flag TIF
    TIMER0->CTL |=  (1 << 29);

    // NVIC interrupt configuration
    NVIC->ISER[1] |= (1 << 0);          // (32 - 32 = 0)

    // Clear Timer 0 overflow flag
    TIMER0->INTSTS = (1 << 0);          // Write 1 to clear TIF

    // TM0 Start Counting
    TIMER0->CTL |= (1 << 30);

    /* Clear Timer0_flag */
    Timer0_flag = 0;

    /* Reset Timer0_cnt */
    Timer0_cnt = 0;
    SYS_LockReg();
}

void TMR0_IRQHandler(void)
{
	if (TIMER0->INTSTS & (1 << 0))
	{
		TIMER0->INTSTS = (1 << 0); // Clear Timer 0 overflow flag	
			
		/* Set Timer0_flag = 1 */
		Timer0_flag = 1;

		/* Timer0_cnt + 1 */
		Timer0_cnt = Timer0_cnt + 1;
	}
}

void Timer1_Init(void)
{
    SYS_UnlockReg();
    // Set Prescale
    TIMER1->CTL &= ~(0xFF << 0);        // clear current setting for Prescale
    TIMER1->CTL |=  (0 << 0);           // Prescale = (0+1) = 1
    /* (1/12MHz * 1200000) - 1 = 100ms */
    TIMER1->CMP = 5999999;

    // Set TM1 operation mode to Periodic Mode
    TIMER1->CTL &= ~(0b11 << 27);       // Clear current settings
    TIMER1->CTL |=  (0b01 << 27);       // Periodic Mode

    // The behavior selection in periodic mode is Enabled.
    TIMER1->CTL |=  (1 << 20);

    // Enable TM1 interrupt flag TIF
    TIMER1->CTL |=  (1 << 29);

    /* Enable Timer1 IRQ */
    // NVIC interrupt configuration
    NVIC->ISER[1] |= (1 << 1);

    // TM1 Start Counting
    TIMER1->CTL |= (1 << 30);
    SYS_LockReg();
}

void TMR1_IRQHandler(void)
{
    // Clear Timer 1 overflow flag
    TIMER1->INTSTS = (1 << 0);
    
    // Set flag for tetris_states to handle auto-drop
    Timer1_flag = 1;
}

void Timer2_Init(void)
{
    SYS_UnlockReg();
    // Set Prescale
    TIMER2->CTL &= ~(0xFF << 0);        // clear current setting for Prescale
    TIMER2->CTL |=  (0 << 0);           // Prescale = (0+1) = 1

    // Duration = 1ms => Target Timer Count = 11999
    TIMER2->CMP = 11999;

    // Set TM2 operation mode to Periodic Mode
    TIMER2->CTL &= ~(0b11 << 27);       // Clear current settings
    TIMER2->CTL |=  (0b01 << 27);       // Periodic Mode

    // The behavior selection in periodic mode is Enabled.
    TIMER2->CTL |=  (1 << 20);

    // Enable TM0 interrupt flag TIF
    TIMER2->CTL |=  (1 << 29);

    // Configure Interrupt
    // Enable TM2 interrupt flag TIF
    TIMER2->CTL |=  (1 << 29);

    // NVIC interrupt configuration
    NVIC->ISER[1] |= (1 << 2);          // (34 - 32 = 2)

    // Clear Timer 2 overflow flag
    TIMER2->INTSTS = (1 << 0);          // Write 1 to clear TIF

    // TM2 Start Counting
    TIMER2->CTL |= (1 << 30);
    SYS_LockReg();
}

void TMR2_IRQHandler(void)
{
		if (TIMER2->INTSTS & (1 << 0))
		{
			TIMER2->INTSTS = (1 << 0); // Clear Timer 0 overflow flag	
			
			millis++;
		}
}

void SW1_Interrupt_Setup(void)
{
    SYS_UnlockReg();
    // Configure PA.0 (SW1) as input mode
    PA->MODE    &= ~(0x3 << 0);         // Clear bits [1:0] for PA.0

    PA->INTTYPE &= ~(1 << 0);           // Edge trigger interrupt for PA.0
    PA->INTEN   |=  (1 << 0);           // Falling edge interrupt enable
    PA->INTSRC  |=  (1 << 0);           // Clear any pending interrupt flag for PA.0

    // NVIC interrupt configuration
    NVIC->ISER[0] |= (1 << 16);         // Enable NVIC for the GPIO interrupt on Port A
    SYS_LockReg();
}

void SW3_Interrupt_Setup(void)
{
    SYS_UnlockReg();
    // Configure PF.11 (SW3) as input mode with pull-up
    PF->MODE    &= ~(0x3 << 22);        // Clear bits [23:22] for PF.11
    PF->PUSEL   &= ~(0x3 << 22);        // Clear PUSEL11
    PF->PUSEL   |=  (0x1 << 22);        // Set 01 = pull-up

    PF->INTTYPE &= ~(1 << 11);          // Edge trigger interrupt for PF.11
    PF->INTEN   |=  (1 << 11);          // Falling edge interrupt enable
    PF->INTSRC  |=  (1 << 11);          // Clear any pending interrupt flag for PF.11

    // NVIC interrupt configuration
    NVIC->ISER[0] |= (1 << 21);         // Enable NVIC for the GPIO interrupt on Port F
    SYS_LockReg();
}

void Joystick_Interrupt_Setup(void)
{
    SYS_UnlockReg();
    
    // Configure Port G pins: PG.2 (UP) and PG.4 (RIGHT) as input mode with pull-up
    PG->MODE    &= ~((0x3 << 4) | (0x3 << 8));  // Clear bits for PG.2, PG.4
    PG->PUSEL   &= ~((0x3 << 4) | (0x3 << 8));  // Clear PUSEL2, PUSEL4
    PG->PUSEL   |=  ((0x1 << 4) | (0x1 << 8));  // Set 01 = pull-up

    PG->INTTYPE &= ~((1 << 2) | (1 << 4));      // Edge trigger interrupt for PG.2, PG.4
    PG->INTEN   |=  ((1 << 2) | (1 << 4));      // Falling edge interrupt enable
    PG->INTSRC  |=  ((1 << 2) | (1 << 4));      // Clear any pending interrupt flags

    // NVIC interrupt configuration for Port G (GPG_IRQn = 72)
    NVIC->ISER[2] |= (1 << (72-64));    // Enable NVIC for GPIO Port G (IRQ 72 → ISER[2] bit 8)
    
    // Configure Port C pins: PC.9 (LEFT) and PC.10 (DOWN) as input mode with pull-up
    PC->MODE    &= ~((0x3 << 18) | (0x3 << 20)); // Clear bits for PC.9, PC.10
    PC->PUSEL   &= ~((0x3 << 18) | (0x3 << 20)); // Clear PUSEL9, PUSEL10
    PC->PUSEL   |=  ((0x1 << 18) | (0x1 << 20)); // Set 01 = pull-up

    PC->INTTYPE &= ~((1 << 9) | (1 << 10));      // Edge trigger interrupt for PC.9, PC.10
    PC->INTEN   |=  ((1 << 9) | (1 << 10));      // Falling edge interrupt enable
    PC->INTSRC  |=  ((1 << 9) | (1 << 10));      // Clear any pending interrupt flags

    // NVIC interrupt configuration for Port C (GPC_IRQn = 18)
    NVIC->ISER[0] |= (1 << 18);         // Enable NVIC for GPIO Port C (IRQ 18 → ISER[0] bit 18)
    
    SYS_LockReg();
}

void GPA_IRQHandler(void) {
    if (PA->INTSRC & (1 << 0)) {
        PA->INTSRC |= (1 << 0); // Clear interrupt flag
        // Simple debounce
        volatile uint32_t i;
        for (i = 0; i < 100000; i++);
        if (!(PA->PIN & (1 << 0))) {
            switchPressed = 1;
        }
    }
}

void GPF_IRQHandler(void) {
    if (PF->INTSRC & (1 << 11)) {
        PF->INTSRC |= (1 << 11); // Clear interrupt flag
        // Simple debounce
        volatile uint32_t i;
        for (i = 0; i < 100000; i++);
        if (!(PF->PIN & (1 << 11))) {
            switch3Pressed = 1;
        }
    }
}

void GPG_IRQHandler(void) {
    // Handle PG.2 (UP) interrupt
    if (PG->INTSRC & (1 << 2)) {
        PG->INTSRC |= (1 << 2); // Clear interrupt flag
        // Simple debounce
        volatile uint32_t i;
        for (i = 0; i < 100000; i++);
        if (!(PG->PIN & (1 << 2))) {
            upPressed = 1;
        }
    }
    
    // Handle PG.4 (RIGHT) interrupt
    if (PG->INTSRC & (1 << 4)) {
        PG->INTSRC |= (1 << 4); // Clear interrupt flag
        // Simple debounce
        volatile uint32_t i;
        for (i = 0; i < 100000; i++);
        if (!(PG->PIN & (1 << 4))) {
            rightPressed = 1;
        }
    }
}

void GPC_IRQHandler(void) {
    // Handle PC.9 (LEFT) interrupt
    if (PC->INTSRC & (1 << 9)) {
        PC->INTSRC |= (1 << 9); // Clear interrupt flag
        // Simple debounce
        volatile uint32_t i;
        for (i = 0; i < 100000; i++);
        if (!(PC->PIN & (1 << 9))) {
            leftPressed = 1;
        }
    }
    
    // Handle PC.10 (DOWN) interrupt
    if (PC->INTSRC & (1 << 10)) {
        PC->INTSRC |= (1 << 10); // Clear interrupt flag
        // Simple debounce
        volatile uint32_t i;
        for (i = 0; i < 100000; i++);
        if (!(PC->PIN & (1 << 10))) {
            downPressed = 1;
        }
    }
}


/*---------------------------------------------------------------------------------------------------------*/
/*  Main Function                                                                                          */
/*---------------------------------------------------------------------------------------------------------*/

int32_t main(void)
{

    /* Init System, IP clock and multi-function I/O
       In the end of SYS_Init() will issue SYS_LockReg()
       to lock protected register. If user want to write
       protected register, please issue SYS_UnlockReg()
       to unlock protected register if necessary */
    SYS_Init();
    Joystick_Init();
    UART0_Config();
    EBI_Config();
    ILI9341_Initial();
    PB->DOUT |= (1 << 7); //turn on LCD backlight
    GPIO_Config();
    // EADC_Config();  // COMMENTED OUT - NOT USED IN TETRIS GAME
    Timer0_Init();
    Timer1_Init(); //later, remember to implement game logic
    //Timer1_SetIntervalByLevel(1); //later, when implement game logic
    Timer2_Init();
    SW1_Interrupt_Setup();
    SW3_Interrupt_Setup();
    Joystick_Interrupt_Setup();

    //Ensure timer 0 and 1 do not counting before game, timer 2 should always counting
    TIMER0->CTL &= ~(1 << 30);
	TIMER1->CTL &= ~(1 << 30);
    

    

    

    while(1) {
        tetris_states_update();
    }

}



/*** (C) COPYRIGHT 2016 Nuvoton Technology Corp. ***/

