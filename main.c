/**************************************************************************//**
 * @file     main.c
 * @brief    M480 EBI-Based Tetris Game Implementation with LCD Display
 * @version  1.0.0
 * @date     2016
 * @author   Nuvoton Technology Corp.
 *
 * @details  This is the main application file for a Tetris game implementation
 *           on the M480 microcontroller platform. The system utilizes:
 *           - EBI (External Bus Interface) for LCD module communication
 *           - GPIO interrupts for joystick and button input handling
 *           - Multiple timers for game timing and debouncing
 *           - State machine architecture for game flow control
 *
 * @note     The implementation focuses on real-time gaming performance with
 *           hardware-accelerated display updates and interrupt-driven input
 *           processing for responsive user interaction.
 *
 * @copyright (C) 2016 Nuvoton Technology Corp. All rights reserved.
 ******************************************************************************/
#include <stdio.h>
#include "NuMicro.h"
#include "EBI_LCD_Module.h"
#include "game_state.h"
#include "tetris_states.h"


/*==============================================================================
 * SYSTEM CONFIGURATION CONSTANTS
 *============================================================================*/

/**
 * @defgroup CLOCK_CONFIG Clock Configuration Masks
 * @brief Hardware clock source and stability flag definitions
 * @{
 */
#define HXTSTB 1 << 0     // HXT Clock Sourse Stable Flag
#define PLLSTB 1<<2				// Internal PLL Clock Source Stable Flag
#define HXTEN  1<<0				// HXT Enable Bit, write 1 to enable

/** @} */

/**
 * @defgroup INPUT_CONFIG Input Processing Configuration
 * @brief User input debouncing and timing parameters
 * @{
 */
#define DEBOUNCE_DELAY_MS 250   //Debounce delay time (REDUCED for better sensitivity)



/** @} */

/*==============================================================================
 * GLOBAL STATE VARIABLES
 *============================================================================*/

/**
 * @defgroup TIMER_FLAGS Timer Interrupt Status Flags
 * @brief Global flags for timer-based event coordination
 * @{
 */
volatile uint8_t Timer0_flag = 0;
volatile uint8_t Timer0_cnt = 0;
volatile uint8_t Timer1_flag = 0;
volatile uint8_t Timer1_cnt = 0;
volatile uint32_t millis = 0;

/** @} */

/**
 * @defgroup GAME_STATE Game State Management
 * @brief Core game state and input processing variables
 * @{
 */
volatile Game_State current_state = WELCOME; /**< Current game state (FSM) */

/** @} */

/**
 * @defgroup INPUT_FLAGS Input Event Flags
 * @brief Debounced input event flags for interrupt-driven processing
 * @{
 */
volatile uint8_t switchPressed = 0; // Flag for SW1 debouncing
volatile uint8_t switch3Pressed = 0; // Flag for SW3 debouncing
volatile uint8_t rightPressed = 0; // Flag for RIGHT joystick debouncing (PG.4)
volatile uint8_t upPressed = 0; // Flag for UP joystick debouncing (PG.2)
volatile uint8_t leftPressed = 0; // Flag for LEFT joystick debouncing (PC.9)
volatile uint8_t downPressed = 0; // Flag for DOWN joystick debouncing (PC.10)

/** @} */

/*==============================================================================
 * HARDWARE INITIALIZATION FUNCTIONS
 *============================================================================*/

/**
 * @brief Debug Pin Configuration Setup
 * @details Configures GPIO pins for development debugging and status indication.
 *          Sets up multiple pins as outputs for logic analyzer probing and
 *          visual debugging during development phases.
 *
 * @par Pin Assignments:
 * - PH.0: Red LED indicator
 * - PB.2: Primary debug signal output
 * - PD.10: Secondary debug signal
 * - PG.0, PG.1: Additional debug channels
 *
 * @note All debug pins are initialized to logic low state
 */
void Debug_Pin_Setup(void) {
    SYS_UnlockReg();

    // Enable GPIO H and GPIO B clocks
    CLK->AHBCLK |= (1 << 7);  // Enable GPIOH clock
    CLK->AHBCLK |= (1 << 6);  // Enable GPIOG clock
    CLK->AHBCLK |= (1 << 1);  // Enable GPIOB clock
    CLK->AHBCLK |= (1 << 3);  // Enable GPIOD clock //PD.10

    // Set PH.0 as output mode (Red LED)
    PH->MODE &= ~(0x3 << 0);   // Clear mode bits for PH.0
    PH->MODE |= (0x1 << 0);    // Set as push-pull output mode

    // Set PB.2 as output mode (Debug pin)
    PB->MODE &= ~(0x3 << 4);   // Clear mode bits for PB.2 (bits [5:4])
    PB->MODE |= (0x1 << 4);    // Set as push-pull output mode

    // PD.10
    PD->MODE &= ~(0x3 << 20); // Clear mode bits for PD.10 (bits [21:20])
    PD->MODE |= (0x1 << 20);  // Set as push-pull output mode

    //PG.0
    PG->MODE &= ~(0x3 << 0);  // Clear mode bits for PG.0 (bits [1:0])
    PG->MODE |= (0x1 << 0);   // Set as push-pull output mode

    //PG.1
    PG->MODE &= ~(0x3 << 2);      // Clear mode bits for PG.1 (bits [3:2])
    PG->MODE |= (0x1 << 2);       // Set as push-pull output mode

    // Initialize both pins to low
    PH->DOUT &= ~(1 << 0);     // PH.0 low
    PB->DOUT &= ~(1 << 2);     // PB.2 low
    PD->DOUT &= ~(1 << 10);   // Initialize to low
    PG->DOUT &= ~(1 << 0);    // Initialize to low
    PG->DOUT &= ~(1 << 1);    // Initialize PG.1 to low


    SYS_LockReg();
}


/**
 * @brief System Clock and Peripheral Initialization
 * @details Comprehensive system initialization including:
 *          - High-speed external crystal (HXT) configuration
 *          - PLL setup for 192MHz operation
 *          - Clock tree configuration for optimal performance
 *          - Peripheral clock enables for required modules
 *          - Multi-function pin assignments for EBI and UART
 *
 * @par Clock Configuration:
 * - Input: 12MHz HXT crystal
 * - PLL Output: 192MHz (HCLK)
 * - PCLK0/PCLK1: 96MHz (HCLK/2)
 * - UART0: 12MHz (HXT direct)
 *
 * @par Peripheral Enables:
 * - EBI Controller (LCD interface)
 * - UART0 (Debug/communication)
 * - Timer0, Timer1, Timer2 (Game timing)
 *
 * @warning This function modifies protected registers and handles
 *          critical system timing. Modification requires careful
 *          consideration of timing constraints.
 */
void SYS_Init(void)
{
    /* Unlock protected registers */
    SYS_UnlockReg();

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
		
    /* PLL Frequency Calculation:
     * FIN = 12MHz, FOUT = 192MHz
     * Formula: FOUT = FIN × (FBDIV+2) / ((INDIV+1) × 2^OUTDIV)
     * 192 = 12 × 32 / (2 × 2) → FBDIV=30, INDIV=1, OUTDIV=1 */
	CLK->PLLCTL |= (1 << 9); 	  // INDIV
	CLK->PLLCTL |= (30 << 0);    // FBDIV
	CLK->PLLCTL |= (0b11 << 14); // OUTDIV
	CLK->PLLCTL &= ~(1 << 18);   // PLL clock enable
    while (!(CLK->STATUS & PLLSTB)); // Wait for PLL to stabilize

    /*=== System Clock Tree Configuration ===*/
    // Set HCLK to PLLFOUT
	CLK->CLKSEL0 &= (~(0x07 << 0)); // Clear current settings for 
    CLK->CLKSEL0 |= 0x02; 					// Set a new value

    // Set HCLK Divider to 0
	CLK->CLKDIV0 &= (~(0x0F<<0)); // Clear current settings for HCLKDIV
	CLK->CLKDIV0 |= (0x00 << 0);			// Set new value

    /* Set peripheral clocks to HCLK/2 = 96MHz */
    // Set both PCLK0 and PCLK1 as HCLK/2
    CLK->PCLKDIV &= ~((0x07 << 0) | (0x07 << 4));
	CLK->PCLKDIV |= ((0x1 << 0) | (0x1 << 4));

    //UART 0 clock setting: Set UART0 clock source to HXT
	CLK->CLKSEL1 &= ~(0b11 << 24); 		// Clear bits 25:24 
	CLK->CLKSEL1 |= (0b00 << 24);       // Set to HXT
	CLK->CLKDIV0 &= ~(0xF << 8);		// Clock divider is 1
	CLK->APBCLK0 |= (1 << 16); 			// Enable UART0 clock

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

    /*=== Multi-Function Pin Configuration ===*/

    /*--- EBI (LCD Module) Pin Assignments ---*/
    /* EBI Address/Data pins AD0-AD5 on PG.9-PG.14 */
    SYS->GPG_MFPH &= ~(SYS_GPG_MFPH_PG9MFP_Msk  | SYS_GPG_MFPH_PG10MFP_Msk |
                       SYS_GPG_MFPH_PG11MFP_Msk | SYS_GPG_MFPH_PG12MFP_Msk |
                       SYS_GPG_MFPH_PG13MFP_Msk | SYS_GPG_MFPH_PG14MFP_Msk);
    SYS->GPG_MFPH |= (SYS_GPG_MFPH_PG9MFP_EBI_AD0  | SYS_GPG_MFPH_PG10MFP_EBI_AD1 |
                      SYS_GPG_MFPH_PG11MFP_EBI_AD2 | SYS_GPG_MFPH_PG12MFP_EBI_AD3 |
                      SYS_GPG_MFPH_PG13MFP_EBI_AD4 | SYS_GPG_MFPH_PG14MFP_EBI_AD5);

    /* EBI Address/Data pins AD6-AD7 on PD.8-PD.9 */
    SYS->GPD_MFPH &= ~(SYS_GPD_MFPH_PD8MFP_Msk | SYS_GPD_MFPH_PD9MFP_Msk);
    SYS->GPD_MFPH |= (SYS_GPD_MFPH_PD8MFP_EBI_AD6 | SYS_GPD_MFPH_PD9MFP_EBI_AD7);

    /* EBI Address/Data pins AD8-AD9 on PE.14-PE.15 */
    SYS->GPE_MFPH &= ~(SYS_GPE_MFPH_PE14MFP_Msk | SYS_GPE_MFPH_PE15MFP_Msk);
    SYS->GPE_MFPH |= (SYS_GPE_MFPH_PE14MFP_EBI_AD8 | SYS_GPE_MFPH_PE15MFP_EBI_AD9);

    /* EBI Address/Data pins AD10-AD11 on PE.1-PE.0 */
    SYS->GPE_MFPL &= ~(SYS_GPE_MFPL_PE1MFP_Msk | SYS_GPE_MFPL_PE0MFP_Msk);
    SYS->GPE_MFPL |= (SYS_GPE_MFPL_PE1MFP_EBI_AD10 | SYS_GPE_MFPL_PE0MFP_EBI_AD11);

    /* EBI Address/Data pins AD12-AD15 on PH.8-PH.11 */
    SYS->GPH_MFPH &= ~(SYS_GPH_MFPH_PH8MFP_Msk  | SYS_GPH_MFPH_PH9MFP_Msk |
                       SYS_GPH_MFPH_PH10MFP_Msk | SYS_GPH_MFPH_PH11MFP_Msk);
    SYS->GPH_MFPH |= (SYS_GPH_MFPH_PH8MFP_EBI_AD12  | SYS_GPH_MFPH_PH9MFP_EBI_AD13 |
                      SYS_GPH_MFPH_PH10MFP_EBI_AD14 | SYS_GPH_MFPH_PH11MFP_EBI_AD15);

    /* Configure PH.3 as Output mode for LCD_RS (use GPIO PH.3 to control LCD_RS) */
    GPIO_SetMode(PH, BIT3, GPIO_MODE_OUTPUT);
    PH3 = 1;

    /* EBI Read/Write control pins on PE.4-PE.5 */
    SYS->GPE_MFPL &= ~(SYS_GPE_MFPL_PE4MFP_Msk | SYS_GPE_MFPL_PE5MFP_Msk);
    SYS->GPE_MFPL |= (SYS_GPE_MFPL_PE4MFP_EBI_nWR | SYS_GPE_MFPL_PE5MFP_EBI_nRD);

    /* EBI Chip Select CS0 on PD.14 */
    SYS->GPD_MFPH &= ~SYS_GPD_MFPH_PD14MFP_Msk;
    SYS->GPD_MFPH |= SYS_GPD_MFPH_PD14MFP_EBI_nCS0;

    /* LCD Reset and Backlight control pins */
    GPIO_SetMode(PB, BIT6, GPIO_MODE_OUTPUT);
    GPIO_SetMode(PB, BIT7, GPIO_MODE_OUTPUT);
    PB6 = 1;
    PB7 = 0;

    /*--- UART Multi-Function Pin Assignment ---*/
    /* Set PD.2 and PD.3 multi-function pins for UART0 RXD, TXD */
    SYS->GPD_MFPL &= ~(SYS_GPD_MFPL_PD2MFP_Msk | SYS_GPD_MFPL_PD3MFP_Msk);
    SYS->GPD_MFPL |= (SYS_GPD_MFPL_PD2MFP_UART0_RXD | SYS_GPD_MFPL_PD3MFP_UART0_TXD);
    
    SYS_LockReg();
}

/**
 * @brief Legacy Joystick Initialization Function
 * @details This function is maintained for compatibility with existing code
 *          but is no longer required since joystick configuration is now
 *          handled directly in the interrupt setup functions.
 *
 * @deprecated Use Joystick_Interrupt_Setup() for new implementations
 */
void Joystick_Init(void)
{
    // Function body intentionally empty - configuration moved to interrupt setup
    // Maintained for backward compatibility with existing code modules
}

/**
 * @brief UART0 Communication Interface Configuration
 * @details Configures UART0 for 115200 baud, 8-N-1 serial communication.
 *          Uses alternative pin assignment (PB.12/PB.13) for flexibility
 *          in board layout design.
 *
 * @par Communication Parameters:
 * - Baud Rate: 115200 bps (calculated using Mode 1 formula)
 * - Data Bits: 8
 * - Parity: None
 * - Stop Bits: 1
 * - Flow Control: None
 *
 * @par Baud Rate Calculation:
 * ```
 * Baud Rate = UART_CLK / [(EDIVM1 + 1) × (BRD + 2)]
 *           = 12,000,000 / [13 × 8] = 115,384.6 bps
 * ```
 *
 * @note Pin assignment uses PB.12 (RX) and PB.13 (TX) with MFP6 selection
 */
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

/**
 * @brief External Bus Interface (EBI) Configuration for LCD Module
 * @details Configures EBI Bank 0 for interfacing with the ILI9341 LCD controller.
 *          Optimizes timing parameters for reliable high-speed display updates
 *          required for smooth Tetris gameplay.
 *
 * @par EBI Configuration:
 * - Data Bus Width: 16-bit for efficient pixel data transfer
 * - Address Mode: Non-separated (address/data multiplexed)
 * - Access Mode: Continuous for burst transfers
 * - Chip Select: Active low (standard LCD interface)
 *
 * @par Timing Optimization:
 * - Data hold time disabled for maximum transfer speed
 * - Optimized for LCD controller's timing requirements
 *
 * @note Bank 0 is dedicated to LCD module communication
 */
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

/**
 * @brief General Purpose I/O Configuration
 * @details Configures GPIO pins for LED indicators and other general-purpose
 *          digital outputs used in the Tetris game interface.
 *
 * @par Pin Assignments:
 * - PH.7: LED1 (Game status indicator)
 * - PH.6: LED2 (Secondary status indicator)
 *
 * @note LEDs are initialized to ON state (logic high) for visual confirmation
 */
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

/**
 * @brief EADC Configuration (Disabled for Tetris Implementation)
 * @details This function is intentionally disabled as the Tetris game uses
 *          digital joystick and button inputs instead of analog touch detection.
 *          The original ADC-based touch sensing has been replaced with more
 *          responsive interrupt-driven digital input processing.
 *
 * @deprecated ADC functionality replaced by digital input system
 * @note Kept for reference and potential future analog input features
 */
void EADC_Config(void)
{
    /*
         * EADC configuration commented out - Tetris game uses digital inputs
         * Original implementation used ADC for touch position detection
         * Current implementation uses joystick and buttons for better gaming experience
         *
         * If analog input is needed in future versions, uncomment and modify:
         * - Enable EADC clock in SYS_Init()
         * - Configure appropriate analog input pins
         * - Set up ADC conversion parameters
         * - Implement interrupt handlers for ADC completion
         */
}

/*==============================================================================
 * TIMER SUBSYSTEM CONFIGURATION
 *============================================================================*/

/**
 * @brief Timer0 Configuration - Game Timing Controller
 * @details Configures Timer0 as the primary game timing source, generating
 *          1-second intervals for game score tracking, level progression,
 *          and other time-based game mechanics.
 *
 * @par Timer Configuration:
 * - Clock Source: HXT (12MHz)
 * - Prescaler: 12 (1MHz timer clock)
 * - Compare Value: 999,999 (1 second period)
 * - Mode: Periodic with interrupt generation
 *
 * @par Interrupt Handling:
 * - NVIC IRQ: TMR0_IRQn (Vector 32)
 * - Priority: Standard system priority
 * - Handler: TMR0_IRQHandler()
 *
 * @note Timer is initialized but not started - game logic controls timing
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

/**
 * @brief Timer0 Interrupt Service Routine
 * @details Handles Timer0 overflow interrupts for game timing events.
 *          Provides 1-second tick for game mechanics and updates global
 *          timing variables for game state management.
 *
 * @par ISR Responsibilities:
 * - Clear timer interrupt flag
 * - Set application-level timer flag
 * - Increment game timer counter
 * - Optional debug output toggle
 *
 * @note ISR is kept minimal for real-time performance
 */

void TMR0_IRQHandler(void)
{
	if (TIMER0->INTSTS & (1 << 0))
	{
		TIMER0->INTSTS = (1 << 0); // Clear Timer 0 overflow flag

//		PD->DOUT ^= (1 << 10);
			
		/* Set Timer0_flag = 1 */
		Timer0_flag = 1;

		/* Timer0_cnt + 1 */
		Timer0_cnt = Timer0_cnt + 1;
	}
}

/**
 * @brief Timer1 Configuration - Tetromino Auto-Drop Controller
 * @details Configures Timer1 for controlling the automatic downward movement
 *          of Tetris pieces. The timer period determines the game difficulty
 *          level and can be dynamically adjusted based on player progress.
 *
 * @par Timer Configuration:
 * - Clock Source: HXT (12MHz)
 * - Prescaler: 1 (12MHz timer clock)
 * - Compare Value: 5,999,999 (500ms period)
  * - Mode: Periodic with interrupt generation
  *
  * @par Auto-Drop Timing:
  * - Base Period: 500ms (adjustable for difficulty scaling)
  * - Higher levels: Shorter periods for faster gameplay
  * - Timer period can be modified by game logic for level progression
  *
  * @par Interrupt Handling:
  * - NVIC IRQ: TMR1_IRQn (Vector 33)
  * - Handler: TMR1_IRQHandler()
  * - Signals tetromino drop events to game state machine
  *
  * @note Timer starts immediately upon initialization for continuous operation
  */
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

/**
 * @brief Timer1 Interrupt Service Routine - Auto-Drop Handler
 * @details Handles Timer1 interrupts for tetromino automatic dropping.
 *          This ISR is critical for maintaining consistent game timing
 *          regardless of other system activities.
 *
 * @par ISR Responsibilities:
 * - Clear timer interrupt flag immediately
 * - Set auto-drop flag for game state processing
 * - Optional debug output for timing verification
 *
 * @note Kept minimal for deterministic timing behavior
 */
void TMR1_IRQHandler(void)
{
    // Clear Timer 1 overflow flag
    TIMER1->INTSTS = (1 << 0);

//    PB->DOUT ^= (1 << 2);  // Toggle PB.2 (Debug pin)

    // Set flag for tetris_states to handle auto-drop
    Timer1_flag = 1;

}

/**
 * @brief Timer2 Configuration - Millisecond Time Base
 * @details Configures Timer2 as a high-precision millisecond counter for
 *          input debouncing, animation timing, and other precise timing
 *          requirements in the game system.
 *
 * @par Timer Configuration:
 * - Clock Source: HXT (12MHz)
 * - Prescaler: 1 (12MHz timer clock)
 * - Compare Value: 11,999 (1ms period)
 * - Mode: Continuous periodic operation
 *
 * @par Applications:
 * - Button/joystick debouncing timing
 * - Animation frame timing
 * - Precise delay generation
 * - System uptime tracking
 *
 * @par Interrupt Handling:
 * - NVIC IRQ: TMR2_IRQn (Vector 34)
 * - High frequency operation (1kHz)
 * - Updates global millisecond counter
 *
 * @warning High frequency interrupt - ISR must be optimized for minimal overhead
 */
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

/**
 * @brief Timer2 Interrupt Service Routine - Millisecond Counter
 * @details High-frequency ISR for maintaining system millisecond counter.
 *          Critical for precise timing operations throughout the system.
 *
 * @par ISR Responsibilities:
 * - Clear timer interrupt flag
 * - Increment global millisecond counter
 * - Optional debug output for timing verification
 *
 * @warning Executes at 1kHz - must be highly optimized
 * @note Global variable 'millis' provides system uptime in milliseconds
 */
void TMR2_IRQHandler(void)
{
		if (TIMER2->INTSTS & (1 << 0))
		{
			TIMER2->INTSTS = (1 << 0); // Clear Timer 0 overflow flag	

//			PG->DOUT ^= (1 << 0);     // Toggle PG.0

			millis++;

		}
}

/*==============================================================================
 * INPUT SUBSYSTEM CONFIGURATION
 *============================================================================*/

/**
 * @brief SW1 Button Interrupt Configuration
 * @details Configures PA.0 (SW1) for interrupt-driven input processing with
 *          hardware debouncing support. SW1 serves as the primary action
 *          button for piece rotation and menu selection.
 *
 * @par Pin Configuration:
 * - Pin: PA.0 (SW1 button)
 * - Mode: Input with internal pull-up
 * - Trigger: Falling edge (button press)
 * - Debouncing: Software-based in ISR
 *
 * @par Interrupt Configuration:
 * - NVIC IRQ: GPA_IRQn (Vector 16)
 * - Priority: Standard input priority
 * - Handler: GPA_IRQHandler()
 *
 * @note Button press sets global flag for main loop processing
 */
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

/**
 * @brief SW3 Button Interrupt Configuration
 * @details Configures PF.11 (SW3) for interrupt-driven input processing.
 *          SW3 serves as a secondary action button for game pause/resume
 *          and menu navigation functions.
 *
 * @par Pin Configuration:
 * - Pin: PF.11 (SW3 button)
 * - Mode: Input with internal pull-up enabled
 * - Trigger: Falling edge (button press)
 * - Pull-up: Internal pull-up resistor enabled
 *
 * @par Interrupt Configuration:
 * - NVIC IRQ: GPF_IRQn (Vector 21)
 * - Handler: GPF_IRQHandler()
 * - Debouncing: Software-based in ISR
 *
 * @note Internal pull-up ensures reliable button state detection
 */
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

/**
 * @brief Joystick Multi-Direction Interrupt Configuration
 * @details Configures all four joystick direction inputs for interrupt-driven
 *          processing. This provides responsive directional control for
 *          tetromino movement and menu navigation.
 *
 * @par Pin Assignments:
 * - PG.2: UP direction (joystick up)
 * - PG.4: RIGHT direction (joystick right)
 * - PC.9: LEFT direction (joystick left)
 * - PC.10: DOWN direction (joystick down)
 *
 * @par Configuration Features:
 * - All pins configured as inputs with internal pull-ups
 * - Falling edge trigger for immediate response
 * - Multi-port interrupt handling (Port G and Port C)
 * - Individual flag management for each direction
 *
 * @par Interrupt Vectors:
 * - Port G: GPG_IRQn (Vector 72) - handles UP and RIGHT
 * - Port C: GPC_IRQn (Vector 18) - handles LEFT and DOWN
 *
 * @note Separate port handling allows for simultaneous multi-direction detection
 */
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

/*==============================================================================
 * INPUT INTERRUPT SERVICE ROUTINES
 *============================================================================*/

/**
 * @brief Port A GPIO Interrupt Handler - SW1 Button Processing
 * @details Handles SW1 button press interrupts with software debouncing.
 *          Implements busy-wait debouncing and validates button state
 *          before setting application flag.
 *
 * @par Debouncing Strategy:
 * - Clear interrupt flag immediately
 * - Busy-wait delay for contact settling
 * - Re-read pin state for validation
 * - Set application flag only if button confirmed pressed
 *
 * @par Debug Features:
 * - Optional debug pin toggle for timing analysis
 * - Visual confirmation of button processing
 *
 * @note Debouncing delay optimized for responsive gaming experience
 */
void GPA_IRQHandler(void) {
    if (PA->INTSRC & (1 << 0)) {
        PA->INTSRC |= (1 << 0); // Clear interrupt flag
        // Simple debounce
        volatile uint32_t i;
        for (i = 0; i < 100000; i++);
        if (!(PA->PIN & (1 << 0))) {
            PB->DOUT ^= (1 << 2);   // Toggle PB.2 (Debug pin)
            switchPressed = 1;
        }
    }
}

/**
 * @brief Port F GPIO Interrupt Handler - SW3 Button Processing
 * @details Handles SW3 button press interrupts with identical debouncing
 *          strategy as SW1. Provides secondary button functionality for
 *          game control and menu navigation.
 *
 * @par Processing Flow:
 * - Immediate interrupt flag clearing
 * - Software debouncing delay
 * - Button state validation
 * - Application flag setting
 *
 * @note Consistent debouncing across all button inputs ensures uniform response
 */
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

/**
 * @brief Port G GPIO Interrupt Handler - Joystick UP/RIGHT Processing
 * @details Handles joystick UP (PG.2) and RIGHT (PG.4) direction interrupts.
 *          Implements individual processing for each direction with separate
 *          debouncing and flag management.
 *
 * @par Multi-Direction Handling:
 * - Independent processing for each active interrupt
 * - Separate debouncing for each direction
 * - Individual flag setting for precise control
 * - Optional debug output for development
 *
 * @par Directions Handled:
 * - PG.2: UP direction (tetromino rotation/menu up)
 * - PG.4: RIGHT direction (tetromino right movement)
 *
 * @note Allows simultaneous detection of multiple directions if needed
 */
void GPG_IRQHandler(void) {
    // Handle PG.2 (UP) interrupt
    if (PG->INTSRC & (1 << 2)) {
        PG->INTSRC |= (1 << 2); // Clear interrupt flag
        // Simple debounce
        volatile uint32_t i;
        for (i = 0; i < 100000; i++);
        if (!(PG->PIN & (1 << 2))) {
// PB->DOUT ^= (1 << 2); // Toggle PB.2 (Debug pin)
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

/**
 * @brief Port C GPIO Interrupt Handler - Joystick LEFT/DOWN Processing
 * @details Handles joystick LEFT (PC.9) and DOWN (PC.10) direction interrupts.
 *          Complements the Port G handler to provide complete 4-direction
 *          joystick control with consistent processing methodology.
 *
 * @par Multi-Direction Handling:
 * - Independent LEFT and DOWN direction processing
 * - Consistent debouncing strategy across all directions
 * - Separate flag management for precise game control
 * - Symmetric implementation with Port G handler
 *
 * @par Directions Handled:
 * - PC.9: LEFT direction (tetromino left movement)
 * - PC.10: DOWN direction (tetromino fast drop)
 *
 * @note DOWN direction typically used for accelerated piece dropping in Tetris
 */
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


/*==============================================================================
 * MAIN APPLICATION ENTRY POINT
 *============================================================================*/

/**
 * @brief Main Application Entry Point
 * @details Primary application entry point for the M480 Tetris game system.
 *          Initializes all hardware subsystems, configures peripherals,
 *          and enters the main game loop for continuous operation.
 *
 * @par Initialization Sequence:
 * 1. System clock and peripheral initialization
 * 2. Communication interface setup (UART0)
 * 3. Display subsystem initialization (EBI + LCD)
 * 4. Timer subsystem configuration (game timing)
 * 5. Input subsystem setup (buttons + joystick)
 * 6. Debug interface configuration
 *
 * @par Game Loop Architecture:
 * - Continuous polling of game state machine
 * - Event-driven input processing via interrupts
 * - Timer-driven game mechanics (auto-drop, scoring)
 * - Real-time display updates for smooth gameplay
 *
 * @par Timer Control Strategy:
 * - Timer0: Controlled by game logic (started when game begins)
 * - Timer1: Controlled by game logic (started when pieces are active)
 * - Timer2: Always running (system timing and debouncing)
 *
 * @return int32_t Application exit code (never reached in embedded context)
 *
 * @note Function never returns in normal embedded operation
 * @warning Ensure all interrupt vectors are properly configured before main loop
 */

int32_t main(void)
{

    /*=== Hardware Subsystem Initialization ===*/
    SYS_Init();
    Joystick_Init();
    UART0_Config();
    EBI_Config();
    ILI9341_Initial();
    PB->DOUT |= (1 << 7); //turn on LCD backlight
    GPIO_Config();
    /*=== Timer Subsystem Initialization ===*/
    Timer0_Init();
    Timer1_Init(); //later, remember to implement game logic
    //Timer1_SetIntervalByLevel(1); //later, when implement game logic
    Timer2_Init();
    /*=== Input Subsystem Initialization ===*/
    SW1_Interrupt_Setup();
    SW3_Interrupt_Setup();
    Joystick_Interrupt_Setup();

    //Ensure timer 0 and 1 do not counting before game, timer 2 should always counting
    TIMER0->CTL &= ~(1 << 30);
	TIMER1->CTL &= ~(1 << 30);
    
    /*=== Development Support Initialization ===*/
    Debug_Pin_Setup();

    /*=== Main Game Loop ===*/
        /**
         * @brief Infinite Game Loop
         * @details Continuously processes game state updates, handles user input,
         *          and maintains game timing. The loop is designed for real-time
         *          performance with minimal latency between input and response.
         *
         * @par Loop Responsibilities:
         * - Process game state machine transitions
         * - Handle interrupt-driven input events
         * - Update display based on game state changes
         * - Manage timer-based game mechanics
         *
         * @note Loop execution time is critical for maintaining smooth gameplay
         */

    while(1) {
        tetris_states_update();
    }
}

/*** (C) COPYRIGHT 2016 Nuvoton Technology Corp. ***/

