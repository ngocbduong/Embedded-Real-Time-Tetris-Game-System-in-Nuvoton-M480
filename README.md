$\hat{y}_i^{(t)} - 1_{i, y^(t)}$  

# Tetris Game on M480 Microcontroller - Demonstration Guide

  

## Project Overview

Embedded Tetris game for Nuvoton M480 microcontroller with 240×320 LCD display, implementing complete game mechanics with hardware-based timing and input systems.

## System Architecture
```

Hardware Layer → Driver Layer → Game Logic → State Machine → UI

     ↓              ↓             ↓           ↓          ↓

   M480 MCU → EBI_LCD_Module → tetris_game → tetris_states → Display

```

## Core System Components
### 1. Hardware Setup & Clock Configuration

**File**: `main.c`
- **Clock System**: 192MHz main clock from PLL (HIRC → PLL → HCLK)
- **Timer Clocks**: All timers use HIRC (12MHz) for stable timing
- **EBI Clock**: Synchronized with LCD interface requirements

  

**Key Functions**:
- `SYS_Init()`: Complete system initialization with PLL setup
  - Unlocks register write protection
  - Configures HIRC (12MHz internal oscillator) as stable clock source
  - Sets up PLL to multiply HIRC to 192MHz for main system clock
  - Configures all peripheral clocks (EBI, UART, Timer, GPIO)
  - Enables necessary power domains and clock gates

- `EBI_Config()`: 16-bit EBI interface for LCD communication
  - Configures EBI Bank0 for 16-bit data width access
  - Sets timing parameters for LCD controller (setup/hold times)
  - Maps LCD to memory address space for direct register access
  - Enables EBI clock and configures data/address pin multiplexing

- `GPIO_Config()`: Joystick pins with pull-up resistors
  - Sets joystick pins (PG.2, PG.4, PC.9, PC.10) as input mode
  - Enables internal pull-up resistors to ensure stable HIGH when not pressed
  - Configures LED pins (PH.6, PH.7) as output for status indication
  - Sets pin drive strength and slew rate for reliable operation

- `Timer0_Init()`: 1-second game timer setup
  - Configures Timer0 in periodic mode with 12MHz HIRC clock
  - Sets compare value to 12,000,000 for exactly 1-second intervals
  - Enables Timer0 interrupt for automatic time increment
  - Used for game duration tracking (minutes:seconds display)

- `Timer1_Init()`: Variable auto-drop timer
  - Configures Timer1 in periodic mode for tetromino auto-drop
  - Compare value changes based on game level (faster = higher level)
  - Enables interrupt to trigger automatic downward movement
  - Provides level-based difficulty progression
 
- `Timer2_Init()`: 1ms debouncing timer
  - Configures Timer2 with 1ms precision (12,000 clock cycles)
  - Provides millisecond counter for input debouncing algorithms
  - Enables interrupt for accurate timing measurements
  - Critical for reliable button press detection

- `SW1_Interrupt_Setup()`: Hardware interrupt configuration
  - Configures PA.0 (SW1) as edge-triggered interrupt input
  - Sets interrupt type to falling edge (button press detection)
  - Enables interrupt in NVIC (Nested Vector Interrupt Controller)
  - Provides immediate response to button presses without polling

- `TMR0_IRQHandler()`: Game time increment (minutes/seconds)
  - Interrupt service routine called every 1 second
  - Increments game_seconds, handles minute rollover
  - Clears Timer0 interrupt flag to prevent re-triggering
  - Updates real-time game duration display
  
- `TMR1_IRQHandler()`: Tetromino auto-drop trigger
  - Called at variable intervals based on game level
  - Triggers automatic downward movement of current tetromino
  - Implements gravity simulation for realistic Tetris physics
  - Clears Timer1 interrupt flag and maintains game flow

- `TMR2_IRQHandler()`: Millisecond counter for debouncing
  - Increments millisecond counter for precise timing
  - Used by input debouncing algorithms to prevent button bounce
  - Clears Timer2 interrupt flag for continuous operation
  - Ensures reliable input detection without false triggers

- `GPA_IRQHandler()`: SW1 button press with debouncing
  - GPIO interrupt handler for PA.0 (SW1 button)
  - Implements software debouncing using Timer2 millisecond counter
  - Sets flag for main loop to process button press
  - Clears GPIO interrupt flag to re-enable interrupt detection

  
**Key Clock Registers**:
- `CLK->PWRCTL`: Power control for PLL and oscillators
- `CLK->PLLCTL`: PLL configuration (multiplication factors)
- `CLK->CLKSEL0`: System clock source selection
- `CLK->CLKDIV0`: Clock divider configuration

  

### 2. Timer System (Critical for Game Mechanics)

**Three-Timer Architecture**:

**Timer0** - Game Time Counter (1 second intervals)
```c

TIMER0->CMP = 12000000 - 1;  // 1 second at 12MHz

TIMER0->CTL = TIMER_PERIODIC_MODE | TIMER_CTL_IE_Msk;

```

**Timer1** - Tetromino Auto-Drop (Variable by level)
```c
// Level-based speed: faster = higher level

uint32_t intervals[] = {1000000, 800000, 600000, 400000, 200000};

TIMER1->CMP = intervals[level] - 1;
```

**Timer2** - Input Debouncing (1ms precision)
```c
TIMER2->CMP = 12000 - 1;  // 1ms at 12MHz
```

  
**Timer Registers Used**:
- `TIMERx->CMP`: Compare register (sets period)
- `TIMERx->CTL`: Control register (mode, enable, interrupt)
- `TIMERx->INTSTS`: Interrupt status flags

  

### 3. Input System with Hardware Debouncing

**GPIO Configuration**:
```c

// Joystick pins with internal pull-up
PC->MODE = (PC->MODE & ~GPIO_MODE_MODE9_Msk) | (GPIO_MODE_INPUT << GPIO_MODE_MODE9_Pos);

PC->PUSEL |= GPIO_PUSEL_PUSEL9_Msk;  // Pull-up enable
```

**Interrupt-Based SW1 Button**:
```c
PA->INTEN |= BIT0;        // Enable interrupt

PA->INTTYPE &= ~BIT0;     // Edge trigger

NVIC_EnableIRQ(GPA_IRQn); // Enable in NVIC
```

  
### 4. EBI (External Bus Interface) for LCD

**16-bit Parallel Interface**:
```c
EBI->CTL0 = EBI_CTL_EN_Msk | EBI_CTL_DW16_Msk;  // 16-bit data width

EBI->TCTL0 = 0x03003318;  // Timing control for LCD
```


**Memory-Mapped LCD Access**:
- Command: `*((__IO uint16_t *)(EBI_BANK0_BASE_ADDR + (0x00 << 1)))`
- Data: `*((__IO uint16_t *)(EBI_BANK0_BASE_ADDR + (0x01 << 1)))`

## Game Logic Implementation

### State Machine (`tetris_states.c`)

**States**: WELCOME → READY → PLAYING ↔ PAUSE → GGWP → SCOREBOARD
```c
typedef enum {

    WELCOME, READY, PLAYING, PAUSE, GGWP, SCOREBOARD

} GameState;
```

  

**Key Functions**:

- `tetris_states_init()`: Initialize all subsystems and variables
  - Resets all game variables (score, level, time) to starting values
  - Initializes game board array to empty state (all zeros)
  - Sets up input debouncing system and timer configurations
  - Calls initialization functions for all game modules
  - Sets initial game state to WELCOME screen

- `tetris_states_update()`: Main state dispatcher (called every loop)
  - Central state machine controller called in main loop
  - Switches between different game states based on current_state variable
  - Calls appropriate handler function for current state
  - Manages state transitions and maintains game flow
  - Ensures only one state is active at any time

- `tetris_states_handle_welcome()`: Welcome screen with background image
  - Displays welcome screen image using full LCD area
  - Shows game title and "Press SW1 to start" message
  - Waits for SW1 button press to transition to READY state
  - Initializes display settings and color scheme
  - Sets up initial UI layout and background graphics
  
- `tetris_states_handle_ready()`: Pre-game countdown screen
  - Shows "GET READY" message to prepare player
  - Displays countdown timer (3-2-1) before game starts
  - Initializes game board and spawns first tetromino piece
  - Sets up sidebar UI elements (score, level, next piece)
  - Transitions automatically to PLAYING state after countdown

- `tetris_states_handle_playing()`: Main game loop with input/rendering
  - Core gameplay state handling all game mechanics
  - Processes joystick input for piece movement and rotation
  - Updates game board display and piece positions
  - Handles line clearing, scoring, and level progression
  - Manages pause/resume functionality via SW1 button
  - Updates sidebar information (score, time, next piece)

- `tetris_states_handle_pause()`: Pause state with timer suspension
  - Suspends all game timers to freeze game progress
  - Displays "PAUSED" message overlay on game screen
  - Waits for SW1 button press to resume gameplay
  - Preserves all game state during pause period
  - Resumes timers and returns to PLAYING state when unpaused

- `tetris_states_handle_ggwp()`: Game over with score saving
  - Triggered when tetromino reaches top of board (game over condition)
  - Stops all timers and disables further piece movement
  - Saves current score to high score list if qualifying
  - Displays "GAME OVER" message with final score
  - Waits for SW1 to transition to scoreboard or restart

- `tetris_states_handle_scoreboard()`: Display top 5 high scores
  - Shows ranked list of top 5 highest scores achieved
  - Displays scores in descending order with position numbers
  - Highlights current session score if it made the list
  - Provides "Press SW1 to return" instruction
  - Allows transition back to welcome screen for new game

  
### Game Logic (`tetris_game.c`)

**Core Data Structures**:
```c
typedef struct { uint16_t x, y; } Block;

typedef struct {

    Block blocks[4];     // 4 blocks per piece

    uint16_t color;      // RGB565 color

} Tetromino;

uint8_t board[32][14];   // Game board (0=empty, 1=filled)
```

  
**Shape Management**:
- `tetris_game_create_tetromino()`: Generate piece with coordinates
  - Creates tetromino structure with 4 block coordinates
  - Takes shape index (0-6), pixel position (x,y), and color as parameters
  - Uses switch statement to define block patterns for each piece type
  - Calculates absolute pixel coordinates for each of the 4 blocks
  - Returns complete Tetromino structure ready for rendering/collision detection

- `tetris_game_get_shape_color()`: Assign Catppuccin colors to pieces
  - Maps shape index (0-6) to specific RGB565 color values
  - Uses official Catppuccin Mocha color palette for consistent theming
  - Returns 16-bit color value for direct LCD display
  - Provides visual distinction between different piece types
  - Ensures color consistency across all game elements

- `tetris_game_spawn_new_tetromino()`: Create new piece at spawn point
  - Creates new tetromino at predefined spawn coordinates (top-center of board)
  - Uses current shape index and assigns appropriate color
  - Checks for immediate collision (game over condition)
  - Sets up piece for player control and rendering
  - Triggers next piece generation for preview display

- `tetris_game_prepare_next_shape()`: Random next piece generation
  - Generates random number (0-6) for next tetromino shape
  - Uses modulo operation on random value for uniform distribution
  - Updates next shape index for preview display
  - Ensures continuous piece supply for gameplay
  - Maintains randomness for challenging gameplay

- `tetris_game_promote_next_shape()`: Move next → current piece
  - Transfers next shape index to current shape index
  - Generates new random shape for next piece preview
  - Ensures seamless piece progression during gameplay
  - Updates preview display with new upcoming piece
  - Maintains game flow without interruption


**Movement & Physics**:
- `tetris_game_move_left/right()`: Horizontal movement with collision check
  - Creates temporary copy of current tetromino
  - Adjusts x-coordinates of all 4 blocks by SQUARE_SIZE pixels
  - Calls collision detection to verify move validity
  - If no collision: erases old position, updates coordinates, redraws piece
  - If collision detected: discards temporary copy, piece stays in place
  - Provides immediate visual feedback for responsive controls

- `tetris_game_move_down()`: Gravity simulation and landing detection
  - Attempts to move current piece down by one square (SQUARE_SIZE pixels)
  - Creates temporary tetromino with decreased y-coordinates
  - Tests for collision with board bottom or existing pieces
  - If move valid: updates position and redraws piece
  - If collision: locks piece to board, checks lines, spawns new piece
  - Handles automatic drop timing based on game level

- `tetris_game_hard_drop()`: Instant drop to bottom
  - Continuously moves piece down until collision detected
  - Provides immediate piece placement for advanced players
  - Skips intermediate positions for instant gratification
  - Automatically locks piece and processes line clearing
  - Updates score with bonus points for hard drop usage

- `tetris_game_rotate_clockwise()`: 90° rotation with wall kick
  - Implements standard Tetris rotation algorithm around piece center
  - Calculates new block positions using rotation matrix transformation
  - Tests rotated position for collisions with walls/pieces
  - If collision: attempts wall kick (slight horizontal adjustment)
  - Updates piece orientation if rotation successful
  - Maintains piece controllability in tight spaces

- `tetris_game_check_collision()`: Boundary and occupied space detection
  - Iterates through all 4 blocks of tetromino
  - Converts pixel coordinates to board array indices
  - Checks for boundary violations (left/right walls, bottom)
  - Tests for overlap with existing pieces on board
  - Returns true if any collision detected, false if move valid
  - Critical function for all movement and rotation validation

  

**Game Mechanics**:
- `tetris_game_lock_tetromino_to_board()`: Permanent piece placement
  - Converts tetromino pixel coordinates to board array indices
  - Sets corresponding board array positions to 1 (occupied)
  - Makes piece part of permanent board structure
  - Prevents further movement of the locked piece
  - Enables collision detection for future pieces
  - Critical for building up the game board

- `tetris_game_check_and_clear_lines()`: Line completion detection
  - Scans board from bottom to top for completely filled rows
  - Counts consecutive horizontal filled squares
  - When complete line found: triggers visual flash effect
  - Shifts all rows above cleared line down by one position
  - Repeats process to handle multiple simultaneous line clears
  - Returns number of lines cleared for scoring calculation

- `tetris_game_update_score()`: Scoring algorithm with level bonuses
  - Calculates points based on lines cleared and current level
  - Formula: lines_cleared × (level + 1) × base_points
  - Awards bonus points for multiple simultaneous line clears
  - Tracks cumulative score for high score comparison
  - Triggers level progression when score thresholds reached
  - Updates display immediately after score changes

- `tetris_game_timer1_set_interval_by_level()`: Speed progression
  - Adjusts Timer1 compare value based on current game level
  - Higher levels = shorter timer intervals = faster piece drops
  - Implements exponential difficulty curve for challenging progression
  - Reconfigures hardware timer without stopping game flow
  - Provides smooth difficulty transition as player advances
  - Maintains consistent timing accuracy across all levels

- `tetris_game_save_high_score()`: Score persistence (top 5)
  - Compares current score with existing high score array
  - If qualifying: inserts score in correct ranked position
  - Shifts lower scores down to maintain top 5 list
  - Stores scores in persistent memory for session retention
  - Provides player achievement tracking and motivation
  - Maintains competitive element across game sessions
- `tetris_game_draw_board()`: Full board rendering
  - Iterates through entire board array (32×14 grid)
  - Renders filled squares using appropriate piece colors
  - Clears empty squares with background color
  - Handles visual effects like line clearing flashes
  - Updates LCD display with current board state
  - Ensures visual consistency with game logic state

### Key Algorithms

  
**Collision Detection**:
```c
bool tetris_game_check_collision(Tetromino* shape) {

    for (int i = 0; i < 4; i++) {

        int boardX = shape->blocks[i].x / SQUARE_SIZE;

        int boardY = shape->blocks[i].y / SQUARE_SIZE;

        if (boardX < 1 || boardX > BOARD_WIDTH_2D ||

            boardY > BOARD_HEIGHT_2D || board[boardY][boardX] != 0)

            return true;

    }

    return false;
}
```

  
**Line Clearing Algorithm**:

```c
// Scan from bottom up, shift rows down when line complete

for (row = BOARD_HEIGHT_2D; row >= 1; row--) {

    int isFull = 1;

    for (col = 1; col < BOARD_WIDTH_2D + 1; col++) {

        if (board[row][col] == 0) { isFull = 0; break; }

    }

    if (isFull) {

        // Flash effect then shift all rows above down

        linesCleared++; row++; // Check same row again

    }

}
```

  

**Scoring Formula**:
```c
score += lines_cleared * (level + 1) * 100;

if (score >= (level + 1) * 1000) level++;  // Level progression
```

## LCD Display System


### Display Driver (`EBI_LCD_Module.c`)

**Core Functions**:
- `ILI9341_Initial()`: LCD controller initialization sequence
  - Sends complete initialization command sequence to ILI9341 controller
  - Configures display parameters (resolution, color format, orientation)
  - Sets up memory access control for proper pixel addressing
  - Enables display output and backlight control
  - Establishes communication protocol between MCU and LCD
  - Must be called before any display operations

- `LCD_WR_REG(cmd)`: Send command to LCD via EBI
  - Writes 8-bit command code to LCD command register
  - Uses memory-mapped EBI interface for direct hardware access
  - Sets register select (RS) pin low to indicate command mode
  - Triggers write strobe signal for command transmission
  - Essential for all LCD configuration and control operations

- `LCD_WR_DATA(data)`: Send 16-bit data to LCD
  - Writes 16-bit color data to LCD data register
  - Uses RGB565 format for efficient color representation
  - Sets register select (RS) pin high to indicate data mode
  - Enables fast pixel data transfer for smooth graphics
  - Core function for all drawing and image display operations

- `LCD_SetWindow(x1,x2,y1,y2)`: Define drawing area
  - Sets column address range (x1 to x2) for horizontal bounds
  - Sets page address range (y1 to y2) for vertical bounds
  - Configures LCD memory pointer for sequential pixel writing
  - Optimizes data transfer by limiting update area
  - Enables efficient partial screen updates

- `LCD_PutString(x,y,str,fg,bg)`: Text rendering with color
  - Renders null-terminated string at specified pixel coordinates
  - Uses foreground color for character pixels, background for spacing
  - Iterates through string characters, calling LCD_PutChar for each
  - Handles character spacing and line positioning automatically
  - Supports colored text display for UI elements

- `LCD_PutChar16x32(x,y,char,fg,bg)`: Large character display
  - Renders single character using 16×32 pixel font
  - Looks up character bitmap in font table array
  - Draws each pixel using foreground/background color selection
  - Provides large, readable text for important game information
  - Used for scores, time display, and menu text

- `LCD_BlankArea(x,y,w,h,color)`: Fill rectangular area
  - Sets drawing window to specified rectangular region
  - Fills entire area with solid color using repeated LCD_WR_DATA calls
  - Efficiently clears screen regions or draws filled rectangles
  - Critical for background clearing and UI element rendering
  - Optimized for fast area filling operations

  

### Display Functions (`tetris_display.c`)

**Drawing Primitives**:

- `tetris_display_picture()`: Full-screen image display (welcome/background)
  - Displays pre-stored image arrays covering entire LCD area (240×320)
  - Sets LCD window to full screen dimensions
  - Transfers RGB565 pixel data directly from flash memory to LCD
  - Used for welcome screen image and game background graphics
  - Optimized for fast full-screen image rendering

- `tetris_display_filled_square()`: 10×10 game square with border
  - Draws individual tetromino block as 10×10 pixel square
  - Creates 1-pixel border in specified border color
  - Fills interior 8×8 area with piece color
  - Fundamental building block for all tetromino rendering
  - Provides visual separation between adjacent pieces

- `tetris_display_square_border()`: UI border rectangles
  - Draws rectangular border outline using filled squares
  - Creates top, bottom, left, and right border edges
  - Used for game area boundaries and UI panel separation
  - Takes row/column count and automatically calculates positions
  - Maintains consistent border appearance across UI elements

- `tetris_display_square_row/column()`: Line drawing functions
  - `square_row()`: Draws horizontal line of connected squares
  - `square_column()`: Draws vertical line of connected squares
  - Used for UI separators and border construction
  - Enables efficient drawing of straight line elements
  - Building blocks for complex UI layout construction

  

**Shape Rendering** (7 standard pieces):

- `tetris_display_i_shape()`: 4-block horizontal line
  - Renders I-piece as 4 consecutive horizontal squares
  - Uses cyan color (COLOR_CYAN) for official Tetris appearance
  - Positions blocks in straight line formation
  - Takes starting coordinates and border color as parameters
  - Most efficient piece for line clearing strategies

- `tetris_display_j_shape()`: L-piece with left foot
  - Renders J-piece as L-shaped formation with foot extending left
  - Uses blue color (COLOR_BLUE) for piece identification
  - Creates 3-block base with 1-block vertical extension
  - Distinctive shape for corner fitting and rotation strategies

- `tetris_display_l_shape()`: L-piece with right foot
  - Renders L-piece as L-shaped formation with foot extending right
  - Uses orange color (COLOR_ORANGE) for visual distinction
  - Mirror image of J-piece for varied gameplay options
  - Useful for right-side wall placements and corner fills

- `tetris_display_o_shape()`: 2×2 square piece
  - Renders O-piece as compact 2×2 square formation
  - Uses yellow color (COLOR_YELLOW) for easy identification
  - Only piece that doesn't change shape when rotated
  - Stable foundation piece for building solid structures

- `tetris_display_s_shape()`: S-shaped piece
  - Renders S-piece in zigzag formation slanting right
  - Uses green color (COLOR_GREEN) for natural association
  - Creates interlocking pattern useful for complex builds
  - Challenging piece requiring careful placement strategy

- `tetris_display_t_shape()`: T-shaped piece
  - Renders T-piece with 3-block horizontal base and center vertical
  - Uses purple color (COLOR_PURPLE) for distinctive appearance
  - Most versatile piece with 4 distinct rotation orientations
  - Central to many advanced Tetris strategies and T-spins

- `tetris_display_z_shape()`: Z-shaped piece
  - Renders Z-piece in zigzag formation slanting left
  - Uses red color (COLOR_RED) for alert/attention association
  - Mirror image of S-piece for balanced gameplay variety
  - Creates complementary interlocking patterns with S-piece

  

**UI Components**:

- `tetris_display_border()`: Complete game area borders
  - Draws full UI layout including game area boundaries
  - Creates main border around entire playing field (32×24 squares)
  - Adds vertical separator between game area and sidebar
  - Draws horizontal separator lines for UI organization
  - Establishes visual framework for all game elements
  - Called once during initialization to set up UI structure

- `tetris_display_sidebar_ui()`: Score/time/next piece panel
  - Renders sidebar text labels ("NEXT", "SCORE", "TIME", "LEVEL")
  - Positions text elements at predetermined coordinates
  - Uses consistent color scheme for UI coherence
  - Provides framework for dynamic information display
  - Creates designated areas for game status information

- `tetris_display_time()`: MM:SS format timer
  - Formats elapsed game time as minutes:seconds string
  - Clears previous time display to prevent text overlap
  - Uses sprintf to convert integers to formatted string
  - Updates display with current game duration
  - Provides player feedback on session length

- `tetris_display_score_level()`: Score and level display
  - Formats current score and level as readable strings
  - Clears previous display areas before updating
  - Uses large font for important game information
  - Updates immediately when score or level changes
  - Provides real-time progress feedback to player

- `tetris_display_game_status()`: PLAY/PAUSE indicator

  - Shows current game state ("PLAY" or "PAUSE")
  - Updates display when game is paused or resumed
  - Provides clear visual indication of game status
  - Uses consistent positioning and color scheme
  - Helps player understand current interaction mode

  

### Color Format (RGB565)

16-bit color encoding: 5 bits Red, 6 bits Green, 5 bits Blue

```c

#define RGB565(r,g,b) (((r>>3)<<11)|((g>>2)<<5)|(b>>3))

// Catppuccin Mocha theme colors

#define COLOR_BACKGROUND 0x18e5  // Deep purple-gray

#define COLOR_WHITE      0xcebe  // Soft lavender

```

  

## Additional System Files

  

### Input Handling (`tetris_input.c`)

**Functions**:

- `tetris_input_init()`: Initialize debouncing system
  - Resets all input state variables to default values
  - Clears button press flags and timing counters
  - Initializes debouncing algorithm parameters
  - Sets up input polling intervals and thresholds
  - Ensures clean startup state for reliable input detection

- `tetris_input_get_action()`: Poll all inputs, return action enum
  - Reads current state of all input devices (joystick, buttons)
  - Applies debouncing algorithms to prevent false triggers
  - Converts raw hardware input to game action enumeration
  - Handles input priority when multiple inputs detected
  - Returns single action for game logic processing

- `tetris_input_is_pressed_up()`: Check joystick UP (rotate)
  - Reads GPIO state of UP joystick pin (PG.2)
  - Applies debouncing to ensure stable input detection
  - Returns boolean true when UP direction confirmed
  - Used for tetromino rotation command
  - Prevents false rotation from electrical noise

- `tetris_input_is_pressed_down()`: Check joystick DOWN (hard drop)
  - Reads GPIO state of DOWN joystick pin (PC.10)
  - Implements debouncing for reliable detection
  - Returns boolean true when DOWN direction confirmed
  - Triggers hard drop (instant piece placement)
  - Critical for advanced player techniques

- `tetris_input_is_pressed_left/right()`: Horizontal movement
  - Reads GPIO states of LEFT (PC.9) and RIGHT (PG.4) pins
  - Applies consistent debouncing across both directions
  - Returns boolean true for confirmed direction input
  - Enables smooth horizontal piece movement
  - Provides responsive left/right game controls

- `tetris_input_is_sw1_pressed()`: SW1 button with interrupt flag
  - Checks interrupt flag set by hardware interrupt handler
  - Implements software debouncing using Timer2 millisecond counter
  - Clears flag after processing to prevent repeated triggers
  - Handles state transitions and pause/resume functionality
  - Provides reliable menu navigation and game control

  

**Input Actions**:

```c

typedef enum {

    INPUT_NONE, INPUT_LEFT, INPUT_RIGHT, INPUT_DOWN,

    INPUT_ROTATE, INPUT_SELECT, INPUT_PAUSE, INPUT_RESTART

} InputAction;

```

  

### Image Resources (`tetris_images.c`)

**Image Arrays**:

- `WelcomeScreen[76800]`: 240×320 welcome image (RGB565)
- `backgroundScreenPlay[76800]`: 240×320 game background
- Images converted from PNG using `script.py`

  

### Image Converter (`script.py`)

**Functions**:

- `rgb888_to_rgb565()`: Convert 24-bit to 16-bit color
  - Takes 8-bit RGB values (0-255) as input parameters
  - Reduces red component from 8 bits to 5 bits (>>3 shift)
  - Reduces green component from 8 bits to 6 bits (>>2 shift)  
  - Reduces blue component from 8 bits to 5 bits (>>3 shift)
  - Packs components into 16-bit RGB565 format for LCD display
  - Maintains color accuracy while reducing memory usage

- `convert_image_to_hex()`: PNG → C array converter
  - Opens PNG/JPG image file using PIL (Python Imaging Library)
  - Resizes image to exact LCD dimensions (240×320) if needed
  - Iterates through each pixel, extracting RGB values
  - Converts each pixel to RGB565 format using rgb888_to_rgb565()
  - Generates C-style array declaration with hex values
  - Writes output to .c file for inclusion in embedded project
  - Handles both portrait and landscape image orientations
  - Validates image format and provides error handling

  

### Game State Header (`game_state.h`)

**Enumerations**:
```c

typedef enum {

    WELCOME,      // Welcome screen

    READY,        // Pre-game ready

    PLAYING,      // Active gameplay

    PAUSE,        // Game paused

    GGWP,         // Game over

    SCOREBOARD    // High score display

} GameState;

```

  

### Build Configuration

**Project Files**:

- `A3.uvproj`: Keil µVision project configuration
- `A3.uvopt`: IDE options and debugging settings
- `Objects/A3.axf`: Final executable (ARM binary)
- `Listings/A3.map`: Memory layout and symbol map

  

**Compiler Settings**:

- ARM Compiler 6 optimization level -O1
- Cortex-M4 target with FPU support
- Debug information included for development

  

## Interrupt System & Real-Time Performance

  

### Interrupt Priorities

1. **Timer Interrupts**: High priority for game timing
2. **GPIO Interrupt**: Medium priority for user input
3. **UART**: Low priority for debugging

  

### Critical Timing Requirements

- **Game Loop**: 60fps equivalent responsiveness
- **Input Response**: <50ms latency
- **Auto-Drop**: Precise level-based timing

  

## Demonstration Key Points

  

### 1. Hardware Setup

- M480 development board with LCD shield
- Oscilloscope connections for timer signal measurement
- Power supply and programming interface

  

### 2. Code Structure Demo

- Modular architecture with clear separation
- State machine implementation
- Timer-driven game mechanics
- Collision detection algorithms

  

### 3. Real-Time Features

- Smooth piece movement and rotation
- Level-based speed progression
- Responsive input handling
- Visual feedback systems

  

### 4. Technical Achievements

- **Zero-lag input**: Hardware debouncing with Timer2
- **Consistent timing**: Hardware timers for game mechanics
- **Efficient rendering**: Direct LCD memory mapping
- **Robust state management**: Interrupt-safe state transitions

  

## Comprehensive Demonstration Q&A Guide

This section provides structured Q&A coverage for all aspects of the project, organized by technical domain for systematic demonstration preparation.

---

## 1. HARDWARE FOUNDATION & MICROCONTROLLER ARCHITECTURE

### Clock System & Power Management
**Q: What is a clock domain and why are multiple domains needed in the M480?**
A: Clock domains are separate timing regions in a microcontroller. The M480 uses multiple domains: HCLK (CPU), PCLK (peripherals), and specialized clocks (timers, UART). This allows peripherals to run at optimal frequencies while maintaining system stability.

**Q: How does the PLL work and why use HIRC instead of external crystal?**
A: The PLL (Phase-Locked Loop) multiplies the 12MHz HIRC input to generate 192MHz system clock using feedback control. Formula: Output = Input × (NF/NR) × (1/NO). HIRC provides sufficient accuracy (±1%) for our application while reducing component count and cost, adequate since human reaction time is ~200ms.

**Q: What are the power consumption considerations for this system?**
A: LCD backlight is major power consumer (~150mA), CPU frequency affects dynamic power, unused peripherals should be clock-gated, sleep modes during idle periods reduce consumption. Typical: ~200mA active, ~50mA with backlight off.

### Timer Architecture & Real-Time Performance
**Q: Explain the three-timer architecture and why each timer is needed.**
A: Timer0 (1-second intervals): Game time counter for MM:SS display. Timer1 (variable intervals): Level-based auto-drop for difficulty progression. Timer2 (1ms precision): Input debouncing for reliable button detection. Each serves distinct real-time requirements.

**Q: How do you calculate timer intervals and ensure timing accuracy?**
A: Compare value = (Clock frequency × desired time) - 1. For 1 second at 12MHz: CMP = 11,999,999. Hardware timers provide ±0.01% accuracy vs software delays which are affected by interrupt latency and CPU load.

**Q: How does the NVIC prioritize interrupts and prevent timing conflicts?**
A: ARM Cortex-M4 uses 8 priority levels (0-7, 0=highest). Our project: Timer interrupts (priority 1), GPIO (priority 2), UART (priority 3). Lower numbers preempt higher numbers, ensuring game timing takes precedence over user input.

### Memory System & Embedded Architecture
**Q: Explain the memory hierarchy and how it affects performance in embedded systems.**
A: L1: CPU registers (fastest), L2: Cache (if present), L3: SRAM (fast access), L4: Flash (slower), L5: External memory (slowest). M480 has no cache, so frequent variables stay in SRAM, constants in flash for efficiency.

**Q: How does memory-mapped I/O work for LCD communication?**
A: Peripherals appear as memory addresses. LCD commands via EBI use specific addresses: Command = Base + (0x00 << 1), Data = Base + (0x01 << 1). CPU treats peripheral access like normal memory read/write, simplifying driver implementation.

**Q: What's the Von Neumann vs Harvard architecture difference in ARM Cortex-M4?**
A: Von Neumann: Single memory space for code and data (simpler). Harvard: Separate code/data memories (faster, no conflicts). ARM Cortex-M4 uses modified Harvard with unified address space but separate instruction/data buses for performance.

---

## 2. PERIPHERAL INTERFACES & COMMUNICATION PROTOCOLS

### EBI Interface & LCD Communication
**Q: How do you determine EBI timing parameters for LCD compatibility?**
A: Based on LCD datasheet requirements: address setup time (tAS), write pulse width (tPWH), data hold time (tDH). Our TCTL0 = 0x03003318 sets: ALE width=3, write pulse=3, recovery=3 cycles, matching ILI9341 timing requirements.

**Q: What communication protocols could replace EBI and what are the trade-offs?**
A: SPI (serial, fewer pins, slower), I2C (2-wire, very slow), MIPI DSI (high-speed serial, complex). EBI chosen for balance of speed (16-bit parallel) and simplicity (memory-mapped access).

**Q: How does the 16-bit parallel interface provide performance advantages?**
A: 16-bit parallel transfers 2 bytes per operation vs 1 byte for SPI, reducing transaction overhead. Memory-mapped access eliminates protocol overhead, enabling direct pixel streaming to LCD for smooth graphics.

### GPIO Configuration & Input Handling
**Q: What electrical characteristics matter for reliable GPIO operation?**
A: Input: High/Low voltage thresholds (VIH=2.0V, VIL=0.8V), pull-up resistance (45kΩ typical). Output: Drive strength (4/8mA), rise/fall times, current sinking capability. Proper configuration prevents false readings and ensures signal integrity.

**Q: Why is debouncing necessary and how do hardware vs software approaches compare?**
A: Mechanical contacts bounce for 1-20ms during press/release, creating multiple transitions. Hardware: RC filter (simple, consistent, costs components). Software: Timer-based sampling (flexible, no components, uses CPU cycles). We use software with Timer2 for cost efficiency.

**Q: How do you implement interrupt-driven input with debouncing?**
A: Configure GPIO interrupt on falling edge, use Timer2 millisecond counter for debouncing timing, set flag in interrupt handler, process in main loop. This provides immediate response while preventing bounce-induced false triggers.

### UART Protocol & Debug Interface
**Q: What UART parameters are used and how do you handle transmission timing?**
A: 115200 baud, 8 data bits, no parity, 1 stop bit (8N1). High baud rate for fast debug output, standard format for terminal compatibility. Check transmit buffer empty flag before sending, use interrupts for continuous transmission.

**Q: How would you implement a robust debug output system?**
A: Circular buffer for non-blocking output, interrupt-driven transmission, formatted output functions (printf-style), and optional flow control. This enables real-time debugging without affecting game timing.

---

## 3. SOFTWARE ARCHITECTURE & DESIGN PATTERNS

### State Machine Implementation
**Q: Why use state machines instead of if-else chains for game flow control?**
A: State machines provide clear, predictable behavior with explicit state transitions. Each state has defined entry/exit actions and valid transitions, making debugging easier and preventing invalid states like "playing while paused."

**Q: How do you design a robust state machine for real-time applications?**
A: Define states clearly (WELCOME, READY, PLAYING, PAUSE, GGWP, SCOREBOARD), specify all valid transitions, handle invalid transitions gracefully, ensure atomic state changes, and provide clear entry/exit actions for each state.

**Q: How does your state machine handle interrupt-safe transitions?**
A: State changes only occur in main loop, not in interrupt handlers. Interrupts set flags that main loop processes. This prevents race conditions and ensures consistent state transitions without disable/enable interrupt complexity.

### Modular Programming & Code Organization
**Q: How does modular design improve maintainability and testing?**
A: Each module has single responsibility: `tetris_game.c` (logic), `tetris_display.c` (rendering), `tetris_input.c` (controls), `tetris_states.c` (flow). Clear interfaces allow independent testing and modification without affecting other modules.

**Q: Explain the data flow through your system from input to display.**
A: 1) Hardware interrupt/polling detects input, 2) `tetris_input.c` debounces and converts to action enum, 3) `tetris_states.c` receives action in current state handler, 4) State handler calls appropriate `tetris_game.c` function, 5) Game logic updates internal state, 6) `tetris_display.c` renders changes to LCD.

**Q: What design patterns did you implement and why?**
A: State pattern (game states), Observer pattern (timer callbacks), Strategy pattern (different piece behaviors), Singleton pattern (global game state), Hardware Abstraction Layer pattern (EBI_LCD_Module separating hardware from application).

### Memory Management & Optimization
**Q: How is memory optimized in this embedded application?**
A: Direct LCD writes (no frame buffer saves 307KB), compact data structures (board as uint8_t array), const arrays in flash (images stored in ROM), minimal dynamic allocation, and efficient variable placement.

**Q: What's the difference between flash and SRAM usage in your project?**
A: Flash stores program code and constants (non-volatile, 1MB available), SRAM stores variables and stack (volatile, 256KB available). Images stay in flash, accessed directly without copying to SRAM, preserving SRAM for runtime variables.

---

## 4. GAME LOGIC & ALGORITHMS

### Collision Detection & Physics Simulation
**Q: How does the collision detection algorithm work in detail?**
A: Convert pixel coordinates to board indices: boardX = pixel_x / SQUARE_SIZE. Check boundaries (0 ≤ x ≤ width) and board occupancy (board[y][x] == 0). Return true immediately on any violation, preventing illegal moves with O(4) complexity.

**Q: How do you handle edge cases in collision detection?**
A: Algorithm checks: 1) Left wall (boardX < 1), 2) Right wall (boardX > BOARD_WIDTH_2D), 3) Bottom (boardY > BOARD_HEIGHT_2D), 4) Existing pieces (board[boardY][boardX] != 0). Boundary checks prevent array overflow crashes.

**Q: What optimizations could improve collision detection performance?**
A: Bounding box pre-check, spatial partitioning, early exit on first collision found, lookup tables for piece shapes, or hierarchical collision detection. Current O(4) complexity is acceptable for real-time gameplay.

### Tetris Game Mechanics
**Q: Explain the line clearing algorithm and its time complexity.**
A: Scan from bottom up, check each row for completion (14 cells), shift all rows above down when line complete. Worst case: 4 simultaneous lines = 4 shifts × ~14 squares × 20 rows = 1,120 operations. At 192MHz, takes ~10μs - negligible vs human reaction time.

**Q: How does the scoring system work and how do you implement level progression?**
A: Score = lines_cleared × (level + 1) × 100. Level progression occurs when score ≥ (level + 1) × 1000. Higher levels increase auto-drop speed by reducing Timer1 interval, creating exponential difficulty curve.

**Q: How do you implement piece rotation with wall kicks?**
A: Standard Tetris rotation algorithm around piece center using rotation matrix. Test rotated position for collisions, if collision detected attempt wall kick (slight horizontal adjustment). Update orientation if successful, providing smooth rotation even near walls.

### Real-Time Constraints & Performance
**Q: What are the real-time requirements for responsive Tetris gameplay?**
A: Input response <50ms (human perception threshold), auto-drop timing accuracy ±10ms, visual update rate >30fps equivalent. Missing deadlines causes noticeable lag or gameplay irregularities affecting user experience.

**Q: How do you ensure timing deadlines are met in interrupt-driven design?**
A: Interrupt-driven design with priority assignment, worst-case execution time analysis, avoid blocking operations in time-critical paths, keep interrupt handlers short and atomic, use flags for main loop processing.

---

## 5. GRAPHICS SYSTEM & RENDERING PIPELINE

### LCD Display & Color Management
**Q: Explain the complete rendering pipeline for a tetromino piece.**
A: 1) Game logic calls `tetris_game_draw_tetromino()` with piece coordinates, 2) Function iterates through 4 blocks calling `tetris_display_filled_square()`, 3) Each square sets LCD window to 10×10 pixel area, 4) Draws border pixels in border color, 5) Draws inner 8×8 pixels in piece color, 6) LCD auto-increments address for sequential pixel writing.

**Q: How do you prevent visual artifacts when moving pieces?**
A: Use erase-then-draw sequence: 1) Call `tetris_game_erase_current_shape()` to draw piece in background color at old position, 2) Update piece coordinates, 3) Call `tetris_game_draw_current_shape()` at new position. This prevents ghosting and ensures clean movement animation.

**Q: Why choose RGB565 color format and what are its limitations?**
A: 16-bit format reduces memory usage vs 24-bit RGB888 (153.6KB vs 230.4KB for images). Human eye is less sensitive to green, so 6 bits allocated to green vs 5 bits for red/blue. Matches LCD native format for direct transfer without conversion. Limited color depth can cause banding in gradients.

### Graphics Optimization & Performance
**Q: What's the difference between direct rendering and frame buffer approaches?**
A: Direct rendering: Write pixels immediately to LCD memory, lower memory usage, real-time updates. Frame buffer: Render to SRAM buffer first, then transfer entire frame. We use direct rendering due to M480's limited SRAM (307KB frame buffer would use most available memory).

**Q: How do you optimize rendering performance for smooth gameplay?**
A: 1) Only redraw changed elements (dirty rectangle approach), 2) Use `LCD_SetWindow()` to minimize data transfer, 3) Batch pixel writes within regions, 4) Avoid frequent small updates, 5) Use hardware timers for consistent frame timing, 6) Keep rendering functions in time-critical sections short.

**Q: How do you handle overlapping UI elements and z-order?**
A: No hardware z-buffer, so rendering order matters. Sequence: 1) Background image, 2) Game board border, 3) Board squares, 4) Current piece, 5) UI text elements. Later renders overwrite earlier ones. UI elements use `LCD_BlankArea()` to clear before redrawing.

### Advanced Graphics Concepts
**Q: How would you implement double buffering for smoother animation?**
A: Allocate two frame buffers in SRAM, draw next frame in background buffer while displaying current buffer, swap buffers atomically. Requires 153.6KB × 2 = 307KB SRAM - exceeds M480 capacity, so direct LCD writing used instead.

**Q: How would you implement transparency effects in this system?**
A: Software alpha blending: `result = (foreground × alpha + background × (255-alpha)) / 255` for each RGB component. Requires reading existing pixel values, performing calculation, writing result. Computationally expensive without hardware acceleration.

---

## 6. DEVELOPMENT PROCESS & TOOLS

### Debugging & Testing Methodologies
**Q: How did you debug timing-critical issues in this real-time system?**
A: Used GPIO pins to output timing signals measurable with oscilloscope, added UART debug output with timestamps, implemented software breakpoints that don't affect timing, used timer capture to measure execution times, tested with different optimization levels.

**Q: How would you implement systematic testing for this embedded system?**
A: Unit tests (individual functions), integration tests (module interfaces), system tests (full gameplay), stress tests (rapid input, long sessions), boundary tests (edge cases), automated regression testing, and hardware-in-the-loop testing.

**Q: What development tools and workflow optimize embedded development?**
A: Keil µVision IDE for compilation and debugging, Nu-Link programmer for flashing, oscilloscope for timing verification, Python script for image conversion, Git for version control, terminal emulator for UART debugging, and static analysis tools.

### Code Quality & Standards
**Q: How did you ensure code quality and maintainability?**
A: Consistent naming conventions (snake_case for functions, CAPS for constants), comprehensive commenting for complex algorithms, function documentation with parameters/returns, consistent indentation and formatting, meaningful variable names that explain purpose.

**Q: Explain your code organization and file structure strategy.**
A: Header files (.h) contain declarations and constants, source files (.c) contain implementations, separate files for each functional area, Library/ contains vendor drivers, Sample/ contains reference implementation, Objects/ contains build outputs, main.c coordinates system initialization.

### Integration & System Considerations
**Q: How does your project integrate with the provided Sample code?**
A: Reuses initialization sequences from Sample/main.c, adapts display functions from Sample/KEIL/, uses similar project structure and build configuration, maintains compatibility with existing hardware drivers, extends functionality while preserving core concepts.

**Q: Explain the role of the linker in embedded development.**
A: Linker combines object files, resolves symbols, assigns memory addresses, creates memory map, generates executable image. Linker script defines memory layout (flash/SRAM regions) and section placement (.text, .data, .bss).

---

## 7. ADVANCED TECHNICAL CONCEPTS

### System Integration & Performance Analysis
**Q: How do you measure and optimize memory usage in embedded systems?**
A: Use linker map file to analyze memory allocation, check stack usage with pattern filling, minimize global variables, use const for read-only data (flash storage), implement efficient data structures, monitor heap usage if dynamic allocation used.

**Q: How would you handle thermal management in a commercial product?**
A: Monitor junction temperature with built-in sensor, implement thermal throttling (reduce CPU frequency when hot), ensure adequate heat sinking, design PCB with thermal vias, test operation across full temperature range (-40°C to +85°C).

**Q: What safety considerations would apply in a commercial embedded product?**
A: EMI/EMC compliance, temperature testing, power supply robustness, ESD protection, software validation, hazard analysis, regulatory approvals (CE, FCC), redundant safety systems, watchdog timers, and formal verification methods.

### Future Enhancements & Scalability
**Q: How would you add multiplayer functionality to this system?**
A: Implement UART communication between two boards, synchronize game states, handle network latency with prediction algorithms, add conflict resolution for simultaneous moves, implement game lobby/matchmaking system.

**Q: How would you port this code to a different microcontroller platform?**
A: 1) Abstract hardware dependencies in driver layer, 2) Create new BSP (Board Support Package), 3) Update peripheral initialization, 4) Verify timing requirements, 5) Test all functionality. Good modular design minimizes porting effort.

**Q: What additional sensors could enhance the gameplay experience?**
A: Accelerometer for tilt controls, gyroscope for rotation input, ambient light sensor for automatic brightness, temperature sensor for thermal management, microphone for voice commands or sound-reactive effects.

---

## 8. PROJECT-SPECIFIC DEMONSTRATION POINTS

### Hardware Verification & Measurement
**Q: How would you measure timer accuracy with an oscilloscope?**
A: Connect oscilloscope probe to GPIO pin that toggles in Timer0 interrupt handler. Set oscilloscope to measure period - should show exactly 1.000s ±0.01%. Use Timer2 output for 1ms verification. This demonstrates hardware timer precision vs software delays.

**Q: What happens if you remove the debouncing code?**
A: Button bouncing would cause multiple rapid state transitions, pieces would rotate/move multiple times per press, making the game unplayable. Demonstrate by commenting out debouncing in `tetris_input.c` and showing erratic behavior.

### Performance Characteristics & Optimization
**Q: What's the worst-case scenario for line clearing performance?**
A: Clearing 4 lines simultaneously (Tetris). Algorithm shifts rows 4 times, each shift moves ~14 squares × 20 rows = 280 operations. At 192MHz, this takes ~10μs - negligible compared to human reaction time.

**Q: How would you add sound effects to enhance the gaming experience?**
A: Use PWM timer to generate square wave audio frequencies. Create frequency arrays for different sounds (line clear = 800Hz, piece drop = 400Hz). Use Timer3 with DMA for background audio generation without CPU overhead.

**Q: How does this project demonstrate embedded systems principles comprehensively?**
A: Shows real-time constraints (timer deadlines), hardware abstraction (driver layers), interrupt handling (responsive I/O), memory management (flash/SRAM usage), system integration (multiple peripherals working together), and practical application of theoretical concepts.