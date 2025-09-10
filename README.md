# Tetris Game for M480 Microcontroller

This project implements a full-featured Tetris game for the Nuvoton M480 microcontroller with LCD display and touch interface. The game features a state machine architecture, complete Tetris mechanics, high score tracking, and a Catppuccin Mocha color theme.

## Project Overview

This is an embedded Tetris game built for the M480 development board with:
- **320x240 ILI9341 LCD display** via EBI interface
- **Joystick/button controls** for game navigation
- **Touch panel support** for additional input
- **Timer-based game mechanics** with auto-drop functionality
- **State machine architecture** for robust game flow
- **High score tracking** with persistent storage
- **Catppuccin Mocha color theme** for modern aesthetics

## Architecture

The project follows a modular architecture with clear separation of concerns:

```
┌─────────────────┬──────────────────┬─────────────────┐
│   Game States   │   Game Logic     │   Hardware      │
│   Management    │   & Display      │   Abstraction   │
├─────────────────┼──────────────────┼─────────────────┤
│ tetris_states.c │ tetris_game.c    │ main.c          │
│ tetris_states.h │ tetris_game.h    │ EBI_LCD_Module  │
│ game_state.h    │ tetris_display.c │ tetris_input    │
│                 │ tetris_display.h │ tetris_images   │
└─────────────────┴──────────────────┴─────────────────┘
```

## Core Files and Functions

### 1. main.c
**Main system initialization and hardware setup**

#### Key Functions:
- `SYS_Init()` - Complete system initialization including clocks, PLL configuration, and peripheral setup
- `Joystick_Init()` - Configure joystick pins (PG.2/UP, PG.4/RIGHT, PC.9/LEFT, PC.10/DOWN) with pull-up
- `UART0_Config()` - UART communication setup for debugging (115200 baud)
- `EBI_Config()` - External Bus Interface setup for LCD communication
- `GPIO_Config()` - GPIO pins configuration for LEDs and control signals
- `EADC_Config()` - Enhanced ADC setup for touch panel input
- `Timer0_Init()` - Game timer (1-second intervals for time tracking)
- `Timer1_Init()` - Tetromino auto-drop timer (variable speed by level)
- `Timer2_Init()` - Millisecond precision timer for debouncing
- `SW1_Interrupt_Setup()` - Hardware interrupt for SW1 button
- `TMR0_IRQHandler()` - Timer0 interrupt handler for game timing
- `TMR1_IRQHandler()` - Timer1 interrupt handler for auto-drop
- `TMR2_IRQHandler()` - Timer2 interrupt handler for millis counter
- `GPA_IRQHandler()` - SW1 button interrupt handler with debouncing

### 2. tetris_states.c / tetris_states.h
**State machine management and game flow control**

#### Key Functions:
- `tetris_states_init()` - Initialize all game modules and reset state
- `tetris_states_update()` - Main state machine dispatcher
- `tetris_states_handle_welcome()` - Welcome screen state with image display
- `tetris_states_handle_ready()` - Pre-game ready state
- `tetris_states_handle_playing()` - Main gameplay state with full game loop
- `tetris_states_handle_pause()` - Pause state with timer management
- `tetris_states_handle_ggwp()` - Game over state
- `tetris_states_handle_scoreboard()` - High score display state
- `tetris_states_display_time()` - Time tracking display (reused from Sample project)
- `tetris_states_game_loop()` - Main game loop with drawing and input processing

#### Game States:
- `WELCOME` - Initial welcome screen with image
- `READY` - Pre-game preparation screen
- `PLAYING` - Active gameplay state
- `PAUSE` - Game paused state
- `GGWP` - Game over state
- `SCOREBOARD` - High score display

### 3. tetris_game.c / tetris_game.h
**Core Tetris game logic and mechanics**

#### Key Data Structures:
- `Block` - Individual block coordinates (x, y)
- `Tetromino` - Complete tetromino shape with 4 blocks and color
- `board[32][14]` - Game board array (0=empty, 1=filled)

#### Key Functions:
- `tetris_game_init()` - Initialize game board, score, and spawn first tetromino
- `tetris_game_create_tetromino()` - Create tetromino with position and color
- `tetris_game_get_shape_color()` - Get official Catppuccin Mocha color for shape
- `tetris_game_spawn_new_tetromino()` - Spawn new tetromino at top
- `tetris_game_check_collision()` - Collision detection for movement/rotation
- `tetris_game_move_down()` - Handle downward movement and auto-drop
- `tetris_game_move_left()` - Move tetromino left with collision check
- `tetris_game_move_right()` - Move tetromino right with collision check
- `tetris_game_hard_drop()` - Instant drop to bottom
- `tetris_game_rotate_clockwise()` - 90-degree clockwise rotation
- `tetris_game_lock_tetromino_to_board()` - Lock tetromino to board when landed
- `tetris_game_check_and_clear_lines()` - Line clearing detection and scoring
- `tetris_game_draw_board()` - Render entire game board
- `tetris_game_update_score()` - Score calculation and level progression
- `tetris_game_timer1_set_interval_by_level()` - Adjust auto-drop speed by level
- `tetris_game_save_high_score()` - Save and sort high scores
- `tetris_game_display_high_scores()` - Display top 5 scores

#### Tetromino Shapes:
All 7 standard Tetris pieces with official colors:
- I-piece (Cyan) - 4-block line
- J-piece (Blue) - L-shaped with short leg left
- L-piece (Orange) - L-shaped with short leg right  
- O-piece (Yellow) - 2x2 square
- S-piece (Green) - Z-shaped right
- T-piece (Purple) - T-shaped
- Z-piece (Red) - Z-shaped left

### 4. tetris_display.c / tetris_display.h
**Display rendering and UI management**

#### Color Scheme (Catppuccin Mocha):
- **Text/UI**: `C_WHITE` (0xcebe) - Soft lavender white
- **Background**: `COLOR_BACKGROUND` (0x18e5) - Deep purple-gray
- **Borders**: `COLOR_SURFACE0` (0x3188) - Dark panel surface
- **Tetromino Colors**: Official Catppuccin Mocha RGB565 colors

#### Key Functions:
- `tetris_display_picture()` - Display full-screen images (welcome screen)
- `tetris_display_filled_square()` - Draw individual game squares with border
- `tetris_display_square_border()` - Draw rectangular borders for UI elements
- `tetris_display_square_row()` - Draw horizontal lines of squares
- `tetris_display_square_column()` - Draw vertical lines of squares
- Shape-specific drawing functions:
  - `tetris_display_i_shape()` - Draw I-tetromino
  - `tetris_display_j_shape()` - Draw J-tetromino
  - `tetris_display_l_shape()` - Draw L-tetromino
  - `tetris_display_o_shape()` - Draw O-tetromino
  - `tetris_display_s_shape()` - Draw S-tetromino
  - `tetris_display_t_shape()` - Draw T-tetromino
  - `tetris_display_z_shape()` - Draw Z-tetromino
- `tetris_display_border()` - Draw complete game UI border
- `tetris_display_sidebar_ui()` - Draw sidebar with next piece area
- `tetris_display_time()` - Display game timer (MM:SS format)
- `tetris_display_score_level()` - Display current score and level
- `tetris_display_game_status()` - Display PLAY/PAUSE status

### 5. tetris_input.c / tetris_input.h
**Input handling and debouncing**

#### Input Actions:
- `INPUT_LEFT` - Move tetromino left
- `INPUT_RIGHT` - Move tetromino right
- `INPUT_DOWN` - Hard drop tetromino
- `INPUT_ROTATE` - Rotate tetromino clockwise (UP button)
- `INPUT_SELECT` - SW1 button (state transitions)
- `INPUT_PAUSE` - Pause/resume game
- `INPUT_RESTART` - Restart game

#### Key Functions:
- `tetris_input_init()` - Initialize input debouncing system
- `tetris_input_get_action()` - Poll all inputs and return action
- `tetris_input_is_pressed_up()` - Check UP button (rotate)
- `tetris_input_is_pressed_down()` - Check DOWN button (hard drop)
- `tetris_input_is_pressed_left()` - Check LEFT button
- `tetris_input_is_pressed_right()` - Check RIGHT button
- `tetris_input_is_sw1_pressed()` - Check SW1 with interrupt flag

### 6. EBI_LCD_Module.c / EBI_LCD_Module.h
**LCD hardware abstraction layer**

#### Key Functions:
- `ILI9341_Initial()` - Initialize ILI9341 LCD controller
- `LCD_WR_REG()` - Write register command to LCD
- `LCD_WR_DATA()` - Write data to LCD
- `LCD_RD_DATA()` - Read data from LCD
- `LCD_SetWindow()` - Set drawing window coordinates
- `LCD_PutString()` - Display text string with colors
- `LCD_PutChar16x32()` - Display single large character
- `LCD_BlankArea()` - Fill area with solid color
- `Get_TP_X()` - Get touch panel X coordinate
- `Get_TP_Y()` - Get touch panel Y coordinate

#### LCD Specifications:
- **Resolution**: 240x320 pixels
- **Color Format**: RGB565 (16-bit)
- **Interface**: EBI (External Bus Interface)
- **Controller**: ILI9341

### 7. tetris_images.c / tetris_images.h
**Image data and graphics resources**

#### Image Arrays:
- `WelcomeScreen[76800]` - 240x320 welcome screen image in RGB565 format
- `backgroundScreenPlay[76800]` - 240x320 gameplay background image

#### Functions:
Images are stored as constant arrays in RGB565 format for direct LCD display.

### 8. game_state.h
**Game state enumeration**

#### States:
- `WELCOME` - Welcome screen display
- `READY` - Pre-game ready screen
- `PLAYING` - Active gameplay
- `PAUSE` - Game paused
- `GGWP` - Game over
- `SCOREBOARD` - High score display

### 9. script.py
**Image conversion utility**

#### Key Functions:
- `rgb888_to_rgb565()` - Convert 24-bit RGB to 16-bit RGB565
- `convert_image_to_hex()` - Convert image to C array format
- `main()` - Process all images in images/ folder

#### Features:
- Converts PNG/JPG images to RGB565 hex arrays
- Generates C-compatible array declarations
- Processes multiple images automatically
- Validates image dimensions (expects 320x240)

## Sample Project Integration

The project reuses and extends code from the `Sample/` directory:

### Sample/main.c
Base system initialization and timer setup for M480 platform.

### Sample/KEIL/ Directory
Contains the original game logic implementation:
- `gameLogic.c/h` - Original Tetris mechanics
- `gameLoop.c` - Original game loop and rendering
- `gameHeader.h` - Common definitions and constants
- `gameState.h` - Original state management
- `WelcomeScreen.c` - Welcome screen image data
- `backgroundScreenPlay.c` - Game background image
- `picture.c` - Image handling utilities

## Build System

### Keil µVision Project Files:
- `A3.uvproj` - Main project file
- `A3.uvopt` - Project options and settings
- `A3.uvgui.*` - GUI configuration files

### Generated Files:
- `Objects/` - Compiled object files and build outputs
- `Listings/` - Assembly listings and memory map
- `A3.axf` - Final executable image

## Hardware Configuration

### M480 Microcontroller Setup:
- **CPU**: ARM Cortex-M4 @ 192MHz
- **Flash**: Program storage
- **SRAM**: Data and stack memory
- **Timers**: 3 timers for game timing and debouncing
- **EBI**: External bus interface for LCD
- **EADC**: Enhanced ADC for touch input
- **GPIO**: Joystick and button inputs

### Peripheral Configuration:
- **Timer0**: 1-second game timer (score/time display)
- **Timer1**: Variable auto-drop timer (speed by level)
- **Timer2**: 1ms precision timer (input debouncing)
- **UART0**: Debug output (115200 baud)
- **EBI**: 16-bit LCD interface
- **ADC**: Touch panel input processing

### Pin Assignments:
- **LCD Data**: PG.9-14, PD.8-9, PE.0,1,14,15, PH.8-11 (AD0-15)
- **LCD Control**: PE.4 (nWR), PE.5 (nRD), PD.14 (nCS0), PH.3 (RS)
- **LCD Power**: PB.6 (RST), PB.7 (Backlight)
- **Joystick**: PG.2 (UP), PG.4 (RIGHT), PC.9 (LEFT), PC.10 (DOWN)
- **Button**: PA.0 (SW1)
- **LEDs**: PH.6, PH.7
- **UART**: PD.2 (RXD), PD.3 (TXD)

## Game Features

### Core Tetris Mechanics:
- **7 Standard Pieces**: I, J, L, O, S, T, Z with official colors
- **Rotation**: Clockwise rotation with collision detection
- **Line Clearing**: Standard Tetris line clearing rules
- **Soft Drop**: Manual downward movement
- **Hard Drop**: Instant drop to bottom
- **Level Progression**: Speed increases with score
- **Scoring System**: Points for lines cleared and level bonuses

### Additional Features:
- **High Score Tracking**: Top 5 scores saved persistently
- **Pause/Resume**: Full game state preservation
- **Timer Display**: Real-time game duration (MM:SS)
- **Level Display**: Current difficulty level
- **Next Piece Preview**: Shows upcoming tetromino
- **Modern UI**: Catppuccin Mocha color scheme
- **Smooth Controls**: Hardware-debounced input
- **State Management**: Robust state machine architecture

### Control Scheme:
- **Joystick Left**: Move piece left
- **Joystick Right**: Move piece right
- **Joystick Up**: Rotate piece clockwise
- **Joystick Down**: Hard drop piece
- **SW1 Button**: Select/Pause/Resume/Continue

## Memory Layout

### Flash Memory:
- **Program Code**: ~50-100KB (game logic, display functions)
- **Image Data**: ~150KB (welcome screen, background images)
- **Font Data**: ~10KB (character fonts)

### SRAM Usage:
- **Game Board**: 448 bytes (32x14 array)
- **High Scores**: 20 bytes (5 scores)
- **Display Buffer**: Minimal (direct LCD writing)
- **Stack/Variables**: ~2-4KB

## Development Environment

### Required Tools:
- **Keil µVision 5** - Primary IDE and compiler
- **ARM Compiler 6** - Code generation
- **Nu-Link Debugger** - Programming and debugging
- **Python 3** - Image conversion script

### Libraries Used:
- **CMSIS**: ARM Cortex-M standard library
- **Nuvoton StdDriver**: M480 peripheral drivers
- **emWin**: Optional GUI framework (not actively used)

## Future Enhancements

### Potential Improvements:
- **Sound Effects**: Add audio feedback for actions
- **Animations**: Smooth piece movement and line clearing
- **Ghost Piece**: Show preview of piece landing position
- **Hold Feature**: Ability to hold and swap pieces
- **Multiplayer**: Two-player competitive mode
- **Touch Controls**: Full touch screen navigation
- **Settings Menu**: Customizable game options
- **Statistics**: Detailed gameplay statistics tracking

## Conclusion

This Tetris implementation demonstrates professional embedded software development with:
- **Modular Architecture**: Clean separation of concerns
- **Hardware Abstraction**: Platform-independent game logic
- **Real-time Performance**: Smooth 60fps gameplay
- **Robust Input Handling**: Hardware-debounced controls
- **Professional UI**: Modern color scheme and typography
- **Complete Game Experience**: All standard Tetris features

The project successfully combines low-level embedded programming with high-level game development concepts, creating a fully functional and enjoyable Tetris game on microcontroller hardware.
