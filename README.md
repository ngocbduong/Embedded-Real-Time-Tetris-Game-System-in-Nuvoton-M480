# Project Overview
Develop a comprehensive embedded Tetris game demonstrating advanced microcontroller programming, real-time systems design, and hardware-software integration on the Nuvoton M480 platform.

# Core System Components

## Software Architecture
### Modular Design Structure
Hệ thống software được thiết kế theo kiến trúc modular với các module độc lập, dễ bảo trì và mở rộng:

```
Software Modules:
├── main.c - System initialization & interrupt handlers  
├── tetris_states.c/.h - Game state management & main loop
├── tetris_game.c/.h - Core game logic & tetromino mechanics
├── tetris_display.c/.h - LCD rendering & graphics
├── tetris_input.c/.h - Input handling & debouncing
├── tetris_images.c/.h - Image assets & graphics data
├── game_state.h - State enumeration definitions
└── EBI_LCD_Module.c/.h - Hardware abstraction layer
```

### Game State Management System
- Architecture: Finite State Machine (FSM)
  Game states: `WELCOME`, `READY`, `PLAYING`, `PAUSE`, `GGWP`, `SCOREBOARD`, `EASTER_EGG_MENU`

- State Machine Implementation
```c
typedef enum {
    WELCOME,         // Welcome screen với background image
    READY,           // Countdown screen trước khi bắt đầu
    PLAYING,         // Gameplay chính 
    PAUSE,           // Tạm dừng game
    GGWP,            // Game over screen
    SCOREBOARD,      // Hiển thị high scores
    EASTER_EGG_MENU  // Hidden menu với special features
} Game_State;

extern volatile Game_State current_state;
```

- State Transition Logic (tetris_states.c)
	```c
	void tetris_states_update(void) {
		switch (current_state) {
			case WELCOME:        tetris_states_handle_welcome(); break;
			case READY:          tetris_states_handle_ready(); break;
			case PLAYING:        tetris_states_handle_playing(); break;
			case PAUSE:          tetris_states_handle_pause(); break;
			case GGWP:           tetris_states_handle_ggwp(); break;
			case SCOREBOARD:     tetris_states_handle_scoreboard(); break;
			case EASTER_EGG_MENU: tetris_states_handle_easter_egg_menu(); break;
		}
	}
	```

### Core Game Logic System
#### Tetromino Data Structure & Management
- Tetromino Structure Definition (từ Sample/KEIL/gameLogic.h)
	```c
	typedef struct {
		Block blocks[4];      // Tetromino có tối đa 4 blocks
		uint16_t color;       // 16-bit RGB565 color
		uint8_t block_count;  // Số blocks thực tế (1-4)
	} Tetromino;
	
	typedef struct {
		int x, y;             // Tọa độ của từng block
	} Block;
	```

- Shape Database (tetris_game.c)
	- 7 Standard Tetris pieces: I, J, L, O, S, T, Z
	- 5 Special pieces (Easter egg): Dot, V-shape, Backslash, Slash, Shortened L
	```c
	Tetromino shapes[TOTAL_SHAPES] = {
		// Standard pieces (indices 0-6)
		{{{0,0}, {1,0}, {2,0}, {3,0}}, COLOR_CYAN, 4},     // I
		{{{0,0}, {0,1}, {1,1}, {2,1}}, COLOR_BLUE, 4},     // J
		// ... other standard shapes
		
		// Special pieces (indices 7-11) 
		{{{0,0}, {0,0}, {0,0}, {0,0}}, COLOR_WHITE, 1},    // Dot
		{{{0,1}, {1,0}, {2,1}, {1,1}}, COLOR_MAGENTA, 3}, // V shape
		// ... other special shapes
	};
	```

#### Game Board & Collision System
- Board Representation
	```c
	#define BOARD_WIDTH_2D 14
	#define BOARD_HEIGHT_2D 32  // exclude borders
	int board[BOARD_HEIGHT_2D][BOARD_WIDTH_2D]; // 0 = empty, 1 = filled
	```

- Collision Detection Algorithm (tetris_game.c)
	```c
	int tetris_game_check_collision(Tetromino *t) {
		// Check mỗi block của tetromino
		// Validate bounds: x >= 0, x < BOARD_WIDTH_2D, y >= 0, y < BOARD_HEIGHT_2D
		// Check board collision: board[y][x] == 0 (empty)
		// Return 1 if collision detected, 0 if safe
	}
	```

#### Level & Scoring System
- Dynamic Level Progression
	```c
	const uint32_t level_cmp[11] = {
		0,        // unused
		5999999,  // Level 1: 0.5s drop interval
		5399999,  // Level 2: 0.45s
		4799999,  // Level 3: 0.4s
		// ... decreasing intervals
		599999    // Level 10: 0.05s (very fast)
	};
	```

- Score Calculation & Timer Update
	```c
	void tetris_game_update_score(uint32_t points) {
		score += points;
		// Level up every POINTS_PER_LEVEL (5) points
		if (score / POINTS_PER_LEVEL + 1 != level && level < MAX_LEVEL) {
			level = score / POINTS_PER_LEVEL + 1;
			tetris_game_timer1_set_interval_by_level(level);
		}
	}
	```

### Input Processing System
#### Interrupt-Based Input Architecture
- Input Sources (từ main.c GPIO interrupt setup)
	- Joystick: PG.2 (UP), PC.10 (DOWN), PC.9 (LEFT), PG.4 (RIGHT)  
	- Buttons: PA.0 (SW1), PF.11 (SW3)
	- Tất cả đều sử dụng GPIO interrupt thay vì polling

- Input Action Mapping (tetris_input.h)
	```c
	typedef enum {
		INPUT_NONE,     // No input detected
		INPUT_LEFT,     // Move tetromino left  
		INPUT_RIGHT,    // Move tetromino right
		INPUT_DOWN,     // Soft drop (faster fall)
		INPUT_ROTATE,   // Rotate tetromino (UP button)
		INPUT_PAUSE,    // Pause/resume game
		INPUT_SELECT    // SW1 button selection
	} Input_Action;
	```

- Debouncing Logic (tetris_input.c)
	```c
	#define DEBOUNCE_DELAY_MS 300  // Anti-noise protection
	
	// Interrupt flags từ main.c được đọc và clear
	uint8_t tetris_input_is_pressed_up(void) {
		if (upPressed) {
			upPressed = 0; // Clear flag after reading
			return 1;
		}
		return 0;
	}
	```

#### Konami Code Detection System
- Sequential Input Detection (tetris_input.c)
	```c
	typedef enum {
		KONAMI_EXPECTING_UP,     // Chờ UP
		KONAMI_EXPECTING_DOWN,   // Chờ DOWN  
		KONAMI_EXPECTING_LEFT,   // Chờ LEFT
		KONAMI_EXPECTING_RIGHT,  // Chờ RIGHT
		KONAMI_EXPECTING_SW3,    // Chờ SW3
		KONAMI_COMPLETE          // Sequence hoàn thành
	} Konami_State;
	
	// Unlock Easter Egg Menu: UP -> DOWN -> LEFT -> RIGHT -> SW3
	```

### Display & Graphics System  
#### LCD Interface & Color Management
- Display Configuration
	```c
	#define LCD_W 240          // Screen width
	#define LCD_H 320          // Screen height
	#define SQUARE_SIZE 10     // Game unit size (10x10 pixels)
	```

- Catppuccin Mocha Color Theme (tetris_display.h)
	```c
	// 16-bit RGB565 color palette
	#define COLOR_CYAN    0x8efd  // I-piece - Sky blue
	#define COLOR_BLUE    0x8dbf  // J-piece - Primary blue  
	#define COLOR_ORANGE  0xfd90  // L-piece - Peach
	#define COLOR_YELLOW  0xff15  // O-piece - Gentle yellow
	#define COLOR_GREEN   0xa714  // S-piece - Calming green
	#define COLOR_PURPLE  0xcd3e  // T-piece - Mauve
	#define COLOR_RED     0xf455  // Z-piece - Strong red
	#define COLOR_BACKGROUND 0x18e5  // Main background
	```

#### Graphics Rendering Pipeline
- Shape Drawing Functions (tetris_display.c)
	```c
	// Basic primitives
	void tetris_display_filled_square(uint16_t x, uint16_t y, uint16_t fillColor, uint16_t borderColor);
	void tetris_display_square_border(uint16_t x, uint16_t y, uint16_t rows, uint16_t cols, uint16_t fillColor, uint16_t borderColor);
	
	// Tetromino shapes  
	void tetris_display_i_shape(uint16_t x, uint16_t y, uint16_t borderColor);
	void tetris_display_j_shape(uint16_t x, uint16_t y, uint16_t borderColor);
	// ... các shapes khác
	
	// UI elements
	void tetris_display_border(void);           // Game border
	void tetris_display_sidebar_ui(void);       // Score, level, next piece
	void tetris_display_time(uint8_t min, uint8_t sec);  // Game timer
	```

- Image Asset Management (tetris_images.c)
	```c
	// Pre-rendered background images
	extern const uint16_t WelcomeScreen[LCD_W * LCD_H];      // Welcome screen  
	extern const uint16_t backgroundScreenPlay[LCD_W * LCD_H]; // Game background
	
	// Image display function
	void tetris_display_picture(uint16_t x, uint16_t y, uint16_t width, uint16_t height, const uint16_t *img);
	```

### Main Game Loop & Integration
#### Real-Time Game Loop (tetris_states.c)
```c
void tetris_states_game_loop(void) {
	tetris_states_display_time();     // Update timer display
	
	if (current_state == PLAYING) {
		if (needsRedraw) {            // Redraw optimization
			needsRedraw = 0;
			tetris_game_draw_board(); // Refresh game board
		}
		
		// Auto-drop logic driven by Timer1 interrupt
		if (Timer1_flag == 1) {
			Timer1_flag = 0;
			tetris_game_move_down();  // Drop tetromino
		}
		
		// Process user input
		Input_Action action = tetris_input_get_action();
		// Handle action based on current game state
	}
	
	// Update state machine
	tetris_states_update();
}
```

#### Interrupt Integration với Game Logic
- Timer0 (1 second): Game time tracking
- Timer1 (variable): Tetromino auto-drop speed  
- Timer2 (1 millisecond): Input debouncing & Konami detection
- GPIO Interrupts: Immediate input response

## Hardware Setup
### Clock configuration
Hiểu cơ bản là có 1 tinh thể lắp sẵn trên mạch, khi cho dòng điện chạy qua nó sẽ dao động với tần số 12MHz và mạch lấy đó làm nguồn cho các thao tác liên quan đến thời gian (clock source)
Clock System:
- Configures HXT (12MHz external crystal) as main clock source //Cho dòng điện qua tinh thể
	```c
	 //Enable and wait HXT stable
	 CLK->PWRCTL |= HXTEN; // Enable HXT
	 while(!(CLK->STATUS & HXTSTB)); //Wait for stabilization
	```
- Switch HCLK clock source to HXT (safe practice) //Cái này là good practice nên làm
	```c
	//Switch HCLK clock source to HXT (safe practice)
	CLK->CLKSEL0 &= ~(0b111 << 0);
	CLK->CLKSEL0 |= (0b000 << 0);
	```
- Sets up PLL to multiply HXT to 192MHz for main system clock 
  Đôi khi 12MHz là không đủ chính xác cho một số thao tác nên ta nhân nó lên một số nào đấy (ở đây là 96MHz) để tăng độ chính xác
	```c
	//Set core clock as PLL_CLOCK from PLL
	CLK->PLLCTL &=(~(0xFFFF << 0));      // Clear PLLCTL[15:0]
	CLK->PLLCTL &= (~(1 << 19));                // PLL Source is HXT
	CLK->PLLCTL &= (~(1 << 16));                // PLL is in normal mode
	
	// Configure PLL output frequency
	// FIN = 12 MHZ; FOUT = 96 MHZ
	// NR = 2 -> INDIV = 1
	// NF = 32 -> FBDIV = 30
	// NO = 4 -> OUTDIV = "11"
	// FOUT = 12 MHz × (2 × 32 / 2) × (1 / 4) = 96 MHz
	CLK->PLLCTL |= (1 << 9);      // INDIV = 1
	CLK->PLLCTL |= (30 << 0);    // FBDIV = 30
	CLK->PLLCTL |= (0b11 << 14); // OUTDIV = 2 -> 01
	CLK->PLLCTL &= ~(1 << 18);   // PLL clock enable
	
	while (!(CLK->STATUS & PLLSTB)); // Wait for PLL to stabilize
	```
- Set HCLK clock source to PLLFOUT //Nhận nguồn dao động 96MHz cho các thiết bị khác (màn LCD)
	```c
	// Set HCLK to PLLFOUT
	CLK->CLKSEL0 &= (~(0x07 << 0)); // Clear current settings for
	CLK->CLKSEL0 |= 0x02;                   // Set a new value
	```
- Set HCLK divider to $0$ //Không chia bớt đi.
	```c
	// Set HCLK Divider to 0
	CLK->CLKDIV0 &= (~(0x0F<<0)); // Clear current settings for HCLKDIV
	CLK->CLKDIV0 |= (0x00 << 0);            // Set new value
	```

### Timer Setup & configuration
#### Initial Setup
- Architecture: 3-timer
  `TIMER0` - Game Time Counter (1 second intervals)
  `TIMER1` - Tetromino/Blocks Drop Speed (variable by level)
  `TIMER2` - Debouncing handler timer (1 millisecond)

- `TIMER0` Setup
```c
CLK->CLKSEL1 &= ~ (0b111 << 8); // clear setting
CLK->CLKSEL1 |= (0b000 << 8);   // Timer clock source from HXT
CLK->APBCLK0 |= (1 << 2);       // Clock enable for Timer 0
```
- `TIMER1` Setup
```c
CLK->CLKSEL1 &= ~ (0b111 << 12); // clear setting
CLK->CLKSEL1 |= (0b000 << 12);  // Clock source from HXT
CLK->APBCLK0 |= (1 << 3);       // Clock enable for Timer 1
```
- `TIMER2` Setup
```c
CLK->CLKSEL1 &= ~ (0b111 << 16); // clear setting
CLK->CLKSEL1 |= (0b000 << 16);  // Clock source from HXT
CLK->APBCLK0 |= (1 << 4);       // Clock enable for Timer 2
```

#### Configuration
Đoạn này hiểu là một con số mà "bộ đếm" cần phải đếm để hết một khoảng thời gian nhất định (1 giây, 0.5 giây, 1ms).
- `TIMER0` (1 giây)
	```c
	// Set Prescale = 12 -> 12MHz to 1Mhz (1.000.000Hz)
	TIMER0->CTL &= ~(0xFF << 0);        // clear current setting for Prescale
	TIMER0->CTL |=  (11 << 0);          // Prescale = (11+1) = 12
	    
	// Duration = 1s => Target Timer Count = 1.000.000Hz*1s - 1 = 999999
	TIMER0->CMP = 999999;
	
	// Set TM0 operation mode to Periodic Mode
	TIMER0->CTL &= ~(0b11 << 27);       // Clear current settings
	TIMER0->CTL |=  (0b01 << 27);       // Periodic Mode
	
	// The behavior selection in periodic mode is Enabled.
	TIMER0->CTL |=  (1 << 20);
	
	//**INTERRUPT** -> explain logic later, but this is the setup for interrupt
	// Enable TM0 interrupt flag TIF
	TIMER0->CTL |=  (1 << 29);
	
	// NVIC interrupt configuration
	NVIC->ISER[1] |= (1 << 0);
	
	// Clear Timer 0 overflow flag
	TIMER0->CTL |= (1 << 30);
	
	/* Clear Timer0_flag */
	Timer0_flag = 0;
	
	/* Reset Timer0_cnt */
	Timer0_cnt = 0;
	```

- `TIMER1` (0.5 giây)
	```c
	// Set Prescale
	TIMER1->CTL &= ~(0xFF << 0);        // clear current setting for Prescale
	TIMER1->CTL |=  (0 << 0);           // Prescale = (0+1) = 1
	
	//12.000.000Hz*0.5s = 6.000.000 -> CMP = 6.000.000 - 1
	TIMER1->CMP = 5999999; //Initial timer compare value (0.5 second - level 1)
	
	//Set TM1 operation mode to Periodic Mode
	TIMER1->CTL &= ~(0b11 << 27);       // Clear current settings
	TIMER1->CTL |=  (0b01 << 27);       // Periodic Mode
	
	// The behavior selection in periodic mode is Enabled
	TIMER1->CTL |=  (1 << 20);
	
	//**INTERRUPT** -> explain logic later, but this is the setup for interrupt
	// Enable TM1 interrupt flag TIF
	TIMER1->CTL |=  (1 << 29);
	
	// NVIC interrupt configuration
	NVIC->ISER[1] |= (1 << 1);
	
	// TM1 Start Counting
	TIMER1->CTL |= (1 << 30);
	```

- `TIMER2` (1 millisecond)
	```c
	// Set Prescale
	TIMER2->CTL &= ~(0xFF << 0);        // clear current setting for Prescale
	TIMER2->CTL |=  (0 << 0);           // Prescale = (0+1) = 1
	
	// Duration = 1ms => 12MHz * 0.001s = 12.000 -> CNT = 11999
	TIMER2->CMP = 11999;
	
	// Set TM2 operation mode to Periodic Mode
	TIMER2->CTL &= ~(0b11 << 27);       // Clear current settings
	TIMER2->CTL |=  (0b01 << 27);       // Periodic Mode
	
	// The behavior selection in periodic mode is Enabled.
	TIMER2->CTL |=  (1 << 20);
	
	//**INTERRUPT** -> explain logic later, but this is the setup for interrupt
	// Enable TM2 interrupt flag TIF
	TIMER2->CTL |=  (1 << 29);
	
	// NVIC interrupt configuration
	NVIC->ISER[1] |= (1 << 2);          // (34 - 32 = 2)
	
	// Clear Timer 2 overflow flag
	TIMER2->INTSTS = (1 << 0);          // Write 1 to clear TIF
	
	// TM2 Start Counting
	TIMER2->CTL |= (1 << 30);
	```

### INTERRUPT 
***Please read this VERY CAREFULLY, important concept to cover***
- `TIMER0` interrupt
	- How it works:
		- Hiểu `TIMER0` như một cái "bộ đếm" (ở đây nó đếm đến 999999). Với tần số đếm là 12MHz thì để cái "bộ đếm" này đếm đến 999999 sẽ mất tròn 1 giây (cái này vật lý,  không quan trọng lắm nhưng mà cứ hiểu thế này là được).
		- Vậy khi cái bộ đếm này đếm đến đúng 999999, ta sẽ có một bộ ngắt (interrupt). Hiểu interrupt như một cái máy phát tín hiệu từ "bộ đếm" `TIMER0` đến CPU báo rằng "tao đếm đến 999999 rồi"
		- CPU khi nghe thấy tín hiệu "ngắt", nó sẽ tạm dừng một lúc và thực hiện các thao tác trong hàm ngắt (hàm interrupt).
		- Trong hàm ngắt của `TIMER0`, ta khai báo 2 biến sau với các mục đích
			- `Timer0_cnt`: Biến để đo số giây đã trôi qua
			- `Timer0_flag`: Biến để báo cho code biết cần update thời gian hiển thị trên màn hình.  `0` tức là không update gì và ngược lại
		- Mỗi khi "bộ đếm" `TIMER0` đếm đến 999999 (i.e. 1 giây), nó gửi tín hiệu interrupt đến CPU, CPU sau đó thực hiện hàm ngắt. Trong đó ta set `Timer0_flag = 1` để cho code biết cần update thời gian hiển thị và ta tăng 1 (increment) biến `Timer0_cnt`.
	- Code implementation
		```c
		void TMR0_IRQHandler(void) {
			if (TIMER0->INTSTS & (1 << 0)) {
				// Hiểu như đếm đến 999999 rồi reset về 0 đếm tiếp lại từ đầu
				TIMER0->INTSTS = (1 << 0); 
				
				// Chi tiết flag ở trên
				Timer0_flag = 1;
				
				// Chi tiết biến count ở trên
				Timer0_cnt = Timer0_cnt + 1;
			}
		}
		```
	- Sau này ở trong code sẽ có một đoạn đế đọc cái `Timer0_flag` và update thời gian hiển thị trên màn LCD. (hàm display time dòng 71-90 file tetris_states.c)

- `TIMER1` interrupt:
	- How it works:
		- Cách hoạt động như trên, `TIMER1` hoạt động như một bộ đếm và khi đếm đến giá trị cực đại (do mình set, như ở lúc nãy là 999999) thì gửi tín hiệu về CPU. CPU nhận tín hiệu "ngắt" sẽ tạm dừng các thao tác khác và nhảy vào hàm "ngắt" để thực hiện các thao tác trong hàm đó.
		- Khác ở đây, do ta muốn thay đổi tốc độ rơi của các block tetromino, nên cái giá trị đếm cực đại ta sẽ thay đổi nó chứ không set cố định (như ở trên `TIMER0` là 999999) nữa.
		- Ta vẫn có 1 giá trị `Timer1_flag` hoạt động tương tự như `Timer0_flag`. Khác lần này là ta thay vì báo code để update thời gian, thì ta sẽ báo code để hạ cái block tetromino xuống (dòng 251 - 256 file `tetris_states.c`,  khi thấy `Timer1_flag = 1`,  ta set nó về  `0` và ngay sau đó ta hạ miếng tetromino xuống (hàm ở dòng 254)).
		 - Ta update level ở dòng 532 file `tetris_game.c`
		 - Code implementation
			```c
			void TMR1_IRQHandler(void) {
				// Clear Timer 1 overflow flag - như trên, reset bộ đếm
				TIMER1->INTSTS = (1 << 0);
				
				// Chi tiết Timer1_flag ở trên
				Timer1_flag = 1;
			}
			```
- `TIMER2` Interrupt
	- Hoạt động tương tự `TIMER0` và `TIMER1`. Cứ 1ms, "bộ đếm" gửi tín hiệu ngắt đến CPU, CPU nhảy vào hàm ngắt thực hiện code trong hàm ngắt. Ở đây ta cập nhật biến `millis` là một biến global. Mỗi 1 millisecond, ta tăng biến `millis` lên 1 đơn vị.
	- Mục đích chính là để handle độ delay khi ta bấm nút/gạt joystick, không bị nhiễu, ở đây ta set delay 200ms mới đọc tín hiệu để tránh nhiễu.
	- Không cấn set flag như `Timer0_flag` và `Timer1_flag` mà update thẳng biến `millis` trong `main.c`
	- Code implementation
		```c
		void TMR2_IRQHandler(void) {
			if (TIMER2->INTSTS & (1 << 0)) {
				TIMER2->INTSTS = (1 << 0); // Reset bộ đếm
				millis++; //cập nhật biến millis (global)
			}
		}
		```

### EBI Setup & Config
*External Bus Interface* - just understand it as the connection between the board and the LCD module. Cái này là code từ vendor, không động vào nhưng hiểu là cần bật những register đó để 2 bên kết nối với nhau. Lưu ý, EBI cần đồng bộ clock với clock của mạch/system.

- Setup: Use code from vendor (provided in the Tutorials)
	```c
	// EBI Controller Clock Enable Bit
	CLK->AHBCLK |= (1 << 3); //KEY: Understand that the clock will be sync for the EBI connection
	
	//... Abstracted, see code in main.c from line 133 to line 187
	
	SYS_LockReg();
	```
- Configuration
	```
	// clear the current bit
	EBI->CTL0 &= ~((1 << 0) 
				| (1 << 1) 
				| (1 << 2) 
				| (1 << 3) 
				| (1 << 4) 
				| (0b111 << 8)); 
				
	EBI->CTL0 |= ((1 << 0) //EBI EnableTurns on the EBI controller
				//Data width Sets 16-bit data bus (LCD's 16-bit interface) 
			   | (1 << 1)   
			   //Chip Select Polarity-CS signal is active LOW (standard)
			   | (0 << 2) 
			   //Address/Data Separation - Uses multiplexed address/data bus
			   | (0 << 3) 
			   //Continuous Access- Enables faster consecutive reads/writes
			   | (1 << 4)) 
			   // MCLKDIV = 1 (96/2=48MHz) 96 MHz may be too fast
			   | (0b001 << 8);  //đoạn này rule of thumb thôi, không cần động vào
	```
### GPIO Setup & Configuration
*nên biết*: Có 2
cách đọc tín hiệu input từ một pin.
- Cách 1: Polling, ta dùng vòng lặp while, liên tục check xem có thay đổi hay tín hiệu gì từ input pin đó không
- Cách 2: Interrupt, tư tưởng giống interrupt của timer. Khi ta bấm một cái nút, ta dùng code để gửi tín hiệu "ngắt" đến CPU. CPU nhảy vào hàm ngắt và thực hiện code trong hàm ngắt đó.

Đề bài yêu cầu dùng interrupt nên tất cả mọi thứ đều interrupt hết.
- Joystick
	- Joystick thực chất là 4 cái switch, gạt vào đâu tương đương bấm vào đó.
	- Joystick điều khiểu qua 4 pin sau:
		- Port G, Pin 2 (Lên)
		- Port G, Pin 4 (Phải)
		- Port C, Pin 9 (Trái)
		- Port C, Pin 10 (Xuống)
	- Mỗi lần gạt cái joystick tương đương việc bấm 1 cái nút gắn vào cái pin đó
	- Khi gạt joystick, code gửi tín hiệu ngắt đến CPU, CPU nhảy vào hàm ngắt và thực hiện code trong hàm ngắt.
	- Ở trong hàm ngắt ta khai báo một biến `xPressed, x = up, down, left, right`. Biến này đảm nhận vai trò như `TimerX_flag` ở trên. Ở đây nó báo cho code biết mình đã gạt sang phải và code biết việc đó để thực hiện các thao tác khác (vd: di chuyển block sang trái/phải, xoay block, hạ block)
	- Code implementation, ví dụ cho `PA.0 - SW1`
		```c
		//Set up cho hàm ngắt interrupt
		void SW1_Interrupt_Setup(void) {
			// Mở khóa register
			SYS_UnlockReg();
			
			// Cài PA.0 làm input (các cái khác bên trên cũng tương tự)
			PA->MODE    &= ~(0x3 << 0);         // Xóa bit cũ, mặc định 0 là input
			
			PA->INTTYPE &= ~(1 << 0);           // Đoạn này hiểu ngắn gọn là bấm nút
			PA->INTEN   |=  (1 << 0);           // sẽ có tín hiệu để trigger hàm
			PA->INTSRC  |=  (1 << 0);           // ngắt
			
			// NVIC interrupt configuration
			NVIC->ISER[0] |= (1 << 16);         // Cài đặt setup trigger hàm ngắt
			SYS_LockReg();
		}
		
		// hàm ngắt CPU sẽ nhảy vào thực hiện
		void GPA_IRQHandler(void) {
			if (PA->INTSRC & (1 << 0)) {
				PA->INTSRC |= (1 << 0);  //Hiểu như reset để sau bấm tiếp
				volatile uint32_t i;
				for (i = 0; i < 100000; i++);  // Debounce chống nhiễu
				if (!(PA->PIN & (1 << 0))) {
					switchPressed = 1; // Báo hiệu vừa bấm SW1, bật flag
				}
			}
		}
		// Sau này đoạn code khác sẽ xử lý tắt bỏ cái switchPressed kia.
		// Các nút/cổng khác tương tự không khác gì.
		```

## Register-Level Programming Fundamentals

### EBI (External Bus Interface) Core Concepts
*Essential knowledge for understanding LCD communication at hardware level*

**Tại sao cần hiểu EBI?**
EBI giống như một "cây cầu" kết nối giữa vi xử lý M487 và màn hình LCD. Thay vì dùng nhiều dây GPIO riêng lẻ, EBI cho phép ta "ánh xạ" màn hình LCD như một vùng nhớ trong RAM. Khi ta ghi dữ liệu vào địa chỉ nhớ đặc biệt, EBI tự động chuyển đổi thành tín hiệu điều khiển màn hình.

#### Memory-Mapped I/O Architecture
**Khái niệm cơ bản:**
- Thay vì phải viết code phức tạp để điều khiển từng pin GPIO, ta chỉ cần ghi dữ liệu vào địa chỉ nhớ
- CPU "tưởng" rằng đang ghi vào RAM, nhưng thực tế EBI chuyển đổi thành tín hiệu điều khiển LCD
- Giống như viết thư gửi qua bưu điện - ta chỉ cần viết địa chỉ, bưu điện lo phần chuyển phát

- LCD Controller Interface Model
	```c
	// EBI maps LCD controller to specific memory addresses
	#define LCD_CMD_ADDR    0x00000000  // Command register address - Địa chỉ gửi lệnh
	#define LCD_DATA_ADDR   0x00030000  // Data register address - Địa chỉ gửi dữ liệu
	
	// Hardware abstraction through memory mapping
	#define LCD_REG  ((volatile uint16_t *)LCD_CMD_ADDR)
	#define LCD_DATA ((volatile uint16_t *)LCD_DATA_ADDR)
	
	/* 
	 * Giải thích chi tiết:
	 * - 0x00000000: Địa chỉ để gửi lệnh cho LCD (sử dụng với EBI0_WRITE_DATA16)
	 * - 0x00030000: Địa chỉ để gửi dữ liệu thực tế (chênh lệch 0x30000)
	 * - volatile: Bắt buộc compiler không optimize, đảm bảo mỗi lần ghi đều thực sự gửi tín hiệu
	 * - EBI0_WRITE_DATA16: Macro function để ghi 16-bit data qua EBI interface
	 */
	```

- Address Decoding Logic  
**Cách EBI phân biệt Command và Data:**
Màn hình LCD ILI9341 có 2 chế độ:
1. **Command Mode**: Nhận các lệnh điều khiển (như "vẽ hình chữ nhật", "set màu nền")
2. **Data Mode**: Nhận dữ liệu thực tế (như giá trị màu của từng pixel)

EBI dùng đường Address line để tự động chuyển đổi:
	```c
	// EBI uses address lines to distinguish command vs data
	// 0x00000000: Command mode - gửi command qua EBI0_WRITE_DATA16
	// 0x00030000: Data mode - gửi data qua EBI0_WRITE_DATA16
	
	void LCD_WR_REG(uint16_t cmd) {
		CLR_RS                              // Clear RS pin (command mode)
		EBI0_WRITE_DATA16(0x00000000, cmd); // Ghi command qua EBI
		SET_RS                              // Set RS pin (data mode)
	}
	
	void LCD_WR_DATA(uint16_t dat) {
		EBI0_WRITE_DATA16(0x00030000, dat); // Ghi data qua EBI (RS đã được set)
	}
	
	/*
	 * Ví dụ thực tế:
	 * LCD_WR_REG(0x2A);   // Gửi lệnh "Column Address Set" 
	 * LCD_WR_DATA(50);    // Gửi dữ liệu "bắt đầu từ cột 50"
	 * LCD_WR_DATA(100);   // Gửi dữ liệu "kết thúc tại cột 100"
	 * 
	 * Kết quả: LCD hiểu là "chuẩn bị vẽ từ cột 50 đến cột 100"
	 * 
	 * RS Pin Control:
	 * - RS = 0: LCD nhận command
	 * - RS = 1: LCD nhận data
	 * - Code tự động control RS pin trong LCD_WR_REG
	 */
	```

#### EBI Timing Configuration Registers
**Tại sao cần config timing?**
Giống như khi nói chuyện với người nước ngoài, ta cần nói đúng tốc độ - không quá nhanh (họ không kịp hiểu), không quá chậm (lãng phí thời gian). LCD cũng vậy, cần thời gian để "tiêu hóa" mỗi lệnh và dữ liệu.

**Các thông số timing quan trọng:**
- **Access Time (TACC)**: Thời gian LCD cần để xử lý một lệnh/dữ liệu
- **Setup Time**: Thời gian address phải ổn định trước khi gửi dữ liệu  
- **Hold Time**: Thời gian phải giữ address sau khi gửi dữ liệu xong

- Critical EBI Control Register Setup
	```c
	// EBI_CTL0: Primary control register - Thanh ghi điều khiển chính
	EBI->CTL0 = (1 << 0)        // EN: Enable EBI controller - Bật EBI
			  | (1 << 1)        // DW16: 16-bit data width - Dữ liệu 16-bit
			  | (0 << 2)        // CSPOLINV: CS active low - Chip Select kích hoạt mức thấp
			  | (0 << 3)        // CACCESS: Enable continuous access - Cho phép truy cập liên tục
			  | (1 << 4)        // ADSEPEN: Address/data separation - Tách riêng address và data
			  | (0b001 << 8);   // MCLKDIV: Clock divider (96MHz/2=48MHz) - Chia clock
	
	/*
	 * Giải thích từng bit:
	 * 
	 * Bit 0 (EN): Bật/tắt EBI - Giống như công tắc tổng
	 * 
	 * Bit 1 (DW16): LCD ILI9341 dùng bus 16-bit, nên phải set = 1
	 *              Nếu set = 0 sẽ dùng 8-bit → phải gửi 2 lần cho mỗi pixel
	 * 
	 * Bit 2 (CSPOLINV): Chip Select polarity
	 *                  = 0: CS active LOW (chuẩn của ILI9341)
	 *                  = 1: CS active HIGH  
	 * 
	 * Bit 3 (CACCESS): Continuous access mode
	 *                 = 1: Tối ưu cho truy cập liên tiếp (vẽ nhiều pixel)
	 *                 = 0: Mỗi lần ghi phải setup lại → chậm hơn
	 * 
	 * Bit 8-10 (MCLKDIV): Chia clock từ 96MHz xuống
	 *                    001 = chia 2 → 48MHz (phù hợp với LCD)
	 *                    000 = không chia → 96MHz (có thể quá nhanh)
	 */
	```

- Timing Parameter Configuration
	```c
	// EBI_TIMING0: Access timing control - Điều khiển thời gian truy cập
	EBI->TIMING0 = (0x7 << 0)   // TACC: Access time (7 cycles) - Thời gian truy cập
				 | (0x7 << 8)   // TAHD: Address hold time - Thời gian giữ địa chỉ
				 | (0x7 << 16)  // TALE: Address latch enable - Thời gian latch địa chỉ
				 | (0x7 << 24); // TALEC: ALE to read/write delay - Độ trễ từ ALE đến R/W
	
	/*
	 * Giải thích timing:
	 * 
	 * Với clock 48MHz → 1 cycle = 1/48MHz ≈ 20.8ns
	 * 
	 * TACC = 7 cycles = 7 × 20.8ns ≈ 146ns
	 * → LCD có 146ns để xử lý mỗi lệnh/dữ liệu
	 * 
	 * TAHD = 7 cycles = 146ns  
	 * → Giữ địa chỉ ổn định trong 146ns sau khi gửi
	 * 
	 * Tại sao dùng 7 cycles?
	 * - ILI9341 datasheet yêu cầu minimum 15ns cho write pulse
	 * - 146ns >> 15ns → đảm bảo an toàn
	 * - Nếu set quá thấp → LCD không kịp xử lý → lỗi hiển thị
	 * - Nếu set quá cao → chậm không cần thiết
	 */
	
	// Critical: Timing must meet ILI9341 datasheet specifications
	// tAS (Address Setup) ≥ 0ns    - Thời gian setup địa chỉ
	// tAH (Address Hold) ≥ 5ns     - Thời gian hold địa chỉ  
	// tPWLW (Write Pulse Width) ≥ 15ns - Độ rộng xung ghi
	```

### ILI9341 LCD Controller Protocol
*Understanding hardware communication at register level*

**ILI9341 là gì?**
ILI9341 là chip điều khiển màn hình LCD TFT 240x320 pixel. Nó giống như "thông dịch viên" giữa vi xử lý và màn hình:
- **Input**: Nhận lệnh và dữ liệu từ vi xử lý qua EBI
- **Output**: Điều khiển hàng triệu transistor trong LCD để hiển thị màu sắc
- **Protocol**: Có quy tắc giao tiếp riêng, phải tuân theo đúng thứ tự lệnh

#### Command/Data Protocol Implementation
**Nguyên lý hoạt động:**
LCD ILI9341 hoạt động theo mô hình "command-data":
1. **Gửi Command**: Báo cho LCD biết sẽ làm gì (ví dụ: "tôi muốn vẽ hình chữ nhật")
2. **Gửi Data**: Cung cấp thông tin chi tiết (ví dụ: "tọa độ (10,20), kích thước 50x30, màu đỏ")

- Register Selection Mechanism
	```c
	// ILI9341 uses D/C pin to distinguish command vs data
	// EBI automatically controls this through address mapping
	// D/C pin được EBI tự động điều khiển qua việc ánh xạ địa chỉ
	
	void LCD_SetWindow(uint16_t x_s, uint16_t x_e, uint16_t y_s, uint16_t y_e) {
		/*
		 * Mục đích: Thiết lập "cửa sổ vẽ" - vùng màn hình mà ta sẽ vẽ lên
		 * Giống như định nghĩa một hình chữ nhật, chỉ được phép vẽ trong đó
		 * 
		 * Tham số:
		 * x_s, y_s: Góc trên-trái của cửa sổ
		 * x_e, y_e: Góc dưới-phải của cửa sổ
		 */
		
		// Column Address Set (0x2A) - Thiết lập phạm vi cột
		LCD_WR_REG(0x2A);                 // Gửi lệnh "tôi sẽ set cột"
		LCD_WR_DATA((x_s >> 8) & 0xFF);   // X start high byte - Byte cao của x bắt đầu
		LCD_WR_DATA(x_s & 0xFF);          // X start low byte - Byte thấp của x bắt đầu
		LCD_WR_DATA((x_e >> 8) & 0xFF);   // X end high byte - Byte cao của x kết thúc
		LCD_WR_DATA(x_e & 0xFF);          // X end low byte - Byte thấp của x kết thúc
		
		/*
		 * Tại sao phải chia thành 2 byte?
		 * - LCD nhận data 8-bit một lần, nhưng tọa độ là 16-bit (0-239 cho x, 0-319 cho y)
		 * - Ví dụ: x_s = 100 = 0x0064
		 *   → High byte = 0x00, Low byte = 0x64
		 * - Gửi theo thứ tự: High byte trước, Low byte sau (Big Endian)
		 */
		
		// Page Address Set (0x2B) - Thiết lập phạm vi hàng  
		LCD_WR_REG(0x2B);                 // Gửi lệnh "tôi sẽ set hàng"
		LCD_WR_DATA((y_s >> 8) & 0xFF);   // Y start high byte
		LCD_WR_DATA(y_s & 0xFF);          // Y start low byte
		LCD_WR_DATA((y_e >> 8) & 0xFF);   // Y end high byte  
		LCD_WR_DATA(y_e & 0xFF);          // Y end low byte
		
		// Memory Write (0x2C) - Sẵn sàng nhận dữ liệu pixel
		LCD_WR_REG(0x2C);                 // Gửi lệnh "tôi sẽ gửi dữ liệu màu"
		
		/*
		 * Sau lệnh này, mọi LCD_WR_DATA() tiếp theo sẽ được hiểu là dữ liệu màu pixel
		 * LCD sẽ tự động điền màu từ trái → phải, từ trên → dưới trong window đã định
		 * 
		 * Ví dụ thực tế:
		 * LCD_SetWindow(10, 60, 20, 70);  // Window 50x50 pixel
		 * LCD_WR_DATA(0xF800);            // Pixel (10,20) = màu đỏ
		 * LCD_WR_DATA(0x07E0);            // Pixel (11,20) = màu xanh lá
		 * LCD_WR_DATA(0x001F);            // Pixel (12,20) = màu xanh dương
		 * // ... tiếp tục 2497 pixel nữa để fill hết window
		 */
	}
	```

#### RGB565 Color Format Processing
**Tại sao dùng RGB565?**
- **Memory Efficiency**: 16-bit cho mỗi pixel thay vì 24-bit (RGB888)
  → Tiết kiệm 33% bộ nhớ (quan trọng cho embedded systems)
- **Hardware Compatibility**: ILI9341 native hỗ trợ RGB565
- **Performance**: Faster data transfer qua 16-bit EBI bus

**Cấu trúc RGB565:**
```
Bit:  15 14 13 12 11 | 10  9  8  7  6  5 |  4  3  2  1  0
      R  R  R  R  R  | G  G  G  G  G  G  | B  B  B  B  B
      Red (5 bits)   | Green (6 bits)     | Blue (5 bits)
```
*Tại sao Green có 6 bits? Vì mắt người nhạy cảm với Green nhất*

- Bit-Level Color Manipulation
	```c
	// RGB565: 16-bit color format (5R-6G-5B)
	// Bit allocation: RRRRRGGGGGGBBBBB
	
	uint16_t RGB888_to_RGB565(uint8_t r, uint8_t g, uint8_t b) {
		/*
		 * Chuyển đổi từ RGB888 (24-bit) sang RGB565 (16-bit)
		 * 
		 * Input: r, g, b từ 0-255 (8-bit mỗi kênh)
		 * Output: 16-bit RGB565 value
		 * 
		 * Quá trình chuyển đổi:
		 * 1. Red: 8-bit → 5-bit (bỏ 3 bit thấp nhất)
		 * 2. Green: 8-bit → 6-bit (bỏ 2 bit thấp nhất)  
		 * 3. Blue: 8-bit → 5-bit (bỏ 3 bit thấp nhất)
		 */
		
		uint16_t r5 = (r >> 3) & 0x1F;   // 8-bit → 5-bit red: chia 8 (shift right 3)
		uint16_t g6 = (g >> 2) & 0x3F;   // 8-bit → 6-bit green: chia 4 (shift right 2)
		uint16_t b5 = (b >> 3) & 0x1F;   // 8-bit → 5-bit blue: chia 8 (shift right 3)
		
		/*
		 * Ví dụ cụ thể:
		 * Input: r=255, g=128, b=64
		 * 
		 * r5 = (255 >> 3) & 0x1F = 31 & 0x1F = 31 = 0b11111
		 * g6 = (128 >> 2) & 0x3F = 32 & 0x3F = 32 = 0b100000  
		 * b5 = (64 >> 3) & 0x1F = 8 & 0x1F = 8 = 0b01000
		 * 
		 * Kết quả: 0b11111_100000_01000 = 0xFC08
		 */
		
		return (r5 << 11) | (g6 << 5) | b5;  // Ghép các bit lại: Red ở bit 15-11, Green ở bit 10-5, Blue ở bit 4-0
	}
	
	// Color extraction from RGB565 - Tách màu từ RGB565
	void RGB565_to_RGB888(uint16_t color, uint8_t *r, uint8_t *g, uint8_t *b) {
		/*
		 * Chuyển đổi ngược: RGB565 → RGB888
		 * 
		 * Vấn đề: Mất thông tin khi chuyển 888→565, không thể khôi phục hoàn toàn
		 * Giải pháp: Scale up bằng cách shift left
		 */
		
		*r = ((color >> 11) & 0x1F) << 3;  // Lấy 5-bit Red, scale lên 8-bit (nhân 8)
		*g = ((color >> 5) & 0x3F) << 2;   // Lấy 6-bit Green, scale lên 8-bit (nhân 4)
		*b = (color & 0x1F) << 3;          // Lấy 5-bit Blue, scale lên 8-bit (nhân 8)
		
		/*
		 * Ví dụ ngược lại:
		 * Input: color = 0xFC08
		 * 
		 * r = ((0xFC08 >> 11) & 0x1F) << 3 = (31 & 0x1F) << 3 = 31 << 3 = 248
		 * g = ((0xFC08 >> 5) & 0x3F) << 2 = (32 & 0x3F) << 2 = 32 << 2 = 128  
		 * b = (0xFC08 & 0x1F) << 3 = (8 & 0x1F) << 3 = 8 << 3 = 64
		 * 
		 * Kết quả gần đúng với input ban đầu (248≈255, 128=128, 64=64)
		 */
	}
	
	/*
	 * Màu sắc thông dụng trong RGB565:
	 * 
	 * 0x0000 = Black (Đen)     = RGB(0,0,0)
	 * 0xFFFF = White (Trắng)   = RGB(255,255,255)  
	 * 0xF800 = Red (Đỏ)       = RGB(255,0,0)
	 * 0x07E0 = Green (Xanh lá) = RGB(0,255,0)
	 * 0x001F = Blue (Xanh dương) = RGB(0,0,255)
	 * 0xFFE0 = Yellow (Vàng)   = RGB(255,255,0)
	 * 0xF81F = Magenta (Tím)   = RGB(255,0,255)
	 * 0x07FF = Cyan (Xanh cyan) = RGB(0,255,255)
	 */
	```

### Advanced Drawing Algorithm Implementation
*Register-optimized graphics primitives*

**Tại sao cần thuật toán vẽ đặc biệt?**
Khi vẽ trên màn hình LCD, ta không thể "vẽ tự do" như trên giấy. Màn hình chỉ hiểu:
- **Pixel**: Điểm nhỏ nhất có thể vẽ (1 điểm = 1 màu)
- **Coordinate**: Tọa độ (x,y) của mỗi pixel
- **Sequential Access**: Phải vẽ theo thứ tự nhất định

**Thách thức với embedded systems:**
- **Limited Memory**: Không thể lưu toàn bộ frame buffer  
- **Processing Power**: CPU yếu, phải tối ưu thuật toán
- **Real-time**: Phải vẽ đủ nhanh để không lag

#### Bresenham Line Algorithm - Register Optimized
**Tại sao dùng Bresenham?**
- **Integer-only**: Không dùng phép chia, căn bậc hai → nhanh trên embedded CPU
- **Pixel-perfect**: Vẽ đường thẳng mịn, không có lỗ hổng
- **Memory-efficient**: Chỉ cần vài biến, không cần array lớn

**Nguyên lý hoạt động:**
Thay vì tính toán chính xác từng pixel (dùng floating point), Bresenham dùng "error tracking":
1. Bắt đầu từ điểm start
2. Mỗi bước, quyết định đi sang ngang hay đi chéo dựa trên "error" tích lũy
3. Update error và tiếp tục cho đến điểm end

```c
void LCD_Draw_Line_Optimized(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t color) {
	/*
	 * Bresenham Line Algorithm với optimization cho LCD
	 * 
	 * Input: (x0,y0) = điểm bắt đầu, (x1,y1) = điểm kết thúc, color = màu vẽ
	 * 
	 * Ý tưởng: Thay vì set window cho từng pixel (chậm), ta group các pixel liền kề
	 */
	
	// Tính delta và direction
	int dx = abs(x1 - x0);  // Khoảng cách ngang
	int dy = abs(y1 - y0);  // Khoảng cách dọc
	int sx = (x0 < x1) ? 1 : -1;  // Hướng x: +1 (phải) hoặc -1 (trái)
	int sy = (y0 < y1) ? 1 : -1;  // Hướng y: +1 (xuống) hoặc -1 (lên)
	int err = dx - dy;      // Error term - Bresenham magic số
	
	/*
	 * Optimization: Track window changes
	 * LCD_SetWindow() là operation đắt nhất → minimize số lần gọi
	 */
	uint16_t last_x = 0xFFFF, last_y = 0xFFFF;  // Track window changes
	
	while (1) {
		/*
		 * Smart window management:
		 * Chỉ set window mới khi tọa độ thay đổi "nhiều"
		 * Nếu pixel liền kề → có thể dùng window cũ
		 */
		if (abs(x0 - last_x) > 1 || abs(y0 - last_y) > 1) {
			LCD_SetWindow(x0, x0, y0, y0);  // Single pixel window
			last_x = x0; last_y = y0;
		}
		LCD_WR_DATA(color);                     // Write pixel directly
		
		// Điều kiện dừng
		if (x0 == x1 && y0 == y1) break;
		
		/*
		 * Bresenham decision logic:
		 * e2 = 2 * err là cách avoid floating point
		 * 
		 * Nếu e2 > -dy: di chuyển theo x (ngang)
		 * Nếu e2 < dx: di chuyển theo y (dọc)  
		 * Có thể cả hai → di chuyển chéo
		 */
		int e2 = 2 * err;
		if (e2 > -dy) { 
			err -= dy; 
			x0 += sx;   // Bước tiếp theo theo x
		}
		if (e2 < dx) { 
			err += dx; 
			y0 += sy;   // Bước tiếp theo theo y
		}
	}
	
	/*
	 * Ví dụ vẽ đường từ (10,10) đến (15,13):
	 * 
	 * dx = 5, dy = 3, sx = 1, sy = 1, err = 2
	 * 
	 * Bước 1: (10,10) → e2=4, e2>-3 và e2<5 → x=11, y=11, err=0
	 * Bước 2: (11,11) → e2=0, e2>-3 → x=12, err=-3  
	 * Bước 3: (12,11) → e2=-6, e2<5 → y=12, err=2
	 * Bước 4: (12,12) → e2=4, e2>-3 và e2<5 → x=13, y=13, err=0
	 * Bước 5: (13,13) → ... tiếp tục đến (15,13)
	 * 
	 * Kết quả: Đường thẳng mịn không có gap
	 */
}
```

#### Circle Drawing - Midpoint Algorithm
**Tại sao vẽ hình tròn khó?**
- **Floating Point**: Phương trình hình tròn x² + y² = r² cần căn bậc hai
- **Pixel Approximation**: Màn hình là lưới vuông, hình tròn là đường cong
- **Performance**: Phải tính nhiều điểm, dễ lag

**Midpoint Circle Algorithm:**
Tương tự Bresenham, dùng integer arithmetic và "decision function" để tránh floating point.

**Nguyên lý 8-fold symmetry:**
Hình tròn có tính đối xứng → chỉ cần tính 1/8 hình tròn, copy ra 8 vị trí!

```c
void LCD_Draw_Circle_Fast(uint16_t x0, uint16_t y0, uint16_t radius, uint16_t color) {
	/*
	 * Midpoint Circle Algorithm với 8-fold symmetry optimization
	 * 
	 * Input: (x0,y0) = tâm hình tròn, radius = bán kính, color = màu vẽ
	 * 
	 * Ý tưởng: Thay vì tính 360 điểm, chỉ tính 45° đầu (1/8 hình tròn)
	 *          Sau đó mirror ra 8 vị trí khác nhờ tính đối xứng
	 */
	
	int x = radius;   // Bắt đầu từ điểm (radius, 0)
	int y = 0;        // Y bắt đầu từ 0
	int err = 0;      // Error term cho decision making
	
	while (x >= y) {  // Chỉ tính đến khi x >= y (1/8 hình tròn)
		/*
		 * 8-fold symmetry: Từ 1 điểm (x,y), ta có 8 điểm đối xứng:
		 * 
		 * Octant 1: ( x, y)  |  Octant 2: ( y, x)
		 * Octant 3: (-y, x)  |  Octant 4: (-x, y)  
		 * Octant 5: (-x,-y)  |  Octant 6: (-y,-x)
		 * Octant 7: ( y,-x)  |  Octant 8: ( x,-y)
		 * 
		 * Ví dụ: radius=10, điểm đầu tiên (10,0)
		 * → 8 điểm: (10,0), (0,10), (0,10), (-10,0), (-10,0), (0,-10), (0,-10), (10,0)
		 */
		
		// Draw 8 octants simultaneously for efficiency
		LCD_SetWindow(x0 + x, x0 + x, y0 + y, y0 + y); LCD_WR_DATA(color);  // Octant 1
		LCD_SetWindow(x0 + y, x0 + y, y0 + x, y0 + x); LCD_WR_DATA(color);  // Octant 2
		LCD_SetWindow(x0 - y, x0 - y, y0 + x, y0 + x); LCD_WR_DATA(color);  // Octant 3
		LCD_SetWindow(x0 - x, x0 - x, y0 + y, y0 + y); LCD_WR_DATA(color);  // Octant 4
		LCD_SetWindow(x0 - x, x0 - x, y0 - y, y0 - y); LCD_WR_DATA(color);  // Octant 5
		LCD_SetWindow(x0 - y, x0 - y, y0 - x, y0 - x); LCD_WR_DATA(color);  // Octant 6
		LCD_SetWindow(x0 + y, x0 + y, y0 - x, y0 - x); LCD_WR_DATA(color);  // Octant 7
		LCD_SetWindow(x0 + x, x0 + x, y0 - y, y0 - y); LCD_WR_DATA(color);  // Octant 8
		
		/*
		 * Midpoint decision algorithm:
		 * 
		 * Decision function: F(x,y) = x² + y² - r²
		 * - F(x,y) = 0: điểm trên đường tròn
		 * - F(x,y) < 0: điểm trong hình tròn  
		 * - F(x,y) > 0: điểm ngoài hình tròn
		 * 
		 * Mỗi step, ta chọn giữa 2 pixel candidate:
		 * - E (East): (x, y+1) - đi sang phải
		 * - SE (SouthEast): (x-1, y+1) - đi chéo xuống-phải
		 */
		
		// Midpoint circle algorithm increment
		if (err <= 0) {
			/*
			 * Chọn E pixel: chỉ tăng y
			 * Error update: err += 2*y + 1
			 * 
			 * Lý do: ΔF_E = F(x,y+1) - F(x,y) = 2y + 1
			 */
			y += 1;
			err += 2*y + 1;
		}
		if (err > 0) {
			/*
			 * Chọn SE pixel: giảm x và tăng y  
			 * Error update: err -= 2*x + 1
			 * 
			 * Lý do: ΔF_SE = F(x-1,y+1) - F(x,y) = -2x + 2y + 2
			 * Nhưng y đã tăng ở trên → chỉ cần -2x + 1
			 */
			x -= 1;
			err -= 2*x + 1;
		}
	}
	
	/*
	 * Performance comparison:
	 * 
	 * Naive approach: 360 điểm × sin/cos calculations = SLOW
	 * Midpoint approach: ~radius/√2 điểm × integer operations = FAST
	 * 
	 * Ví dụ radius=50:
	 * - Naive: 360 floating point operations
	 * - Midpoint: ~35 integer operations → 10x faster!
	 */
}
```

### Performance Optimization Strategies
*Critical for real-time embedded graphics*

#### Bulk Transfer Optimization
```c
// Efficient rectangle fill using continuous memory write
void LCD_FillRect_Bulk(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color) {
	LCD_SetWindow(x, x + w - 1, y, y + h - 1);  // Set window once
	
	uint32_t total_pixels = (uint32_t)w * h;
	
	// Bulk write - minimize register access overhead
	for (uint32_t i = 0; i < total_pixels; i++) {
		LCD_WR_DATA(color);  // Sequential data writes are faster
	}
}
```

#### DMA Integration for Large Transfers
```c
// Advanced: Use DMA for large image transfers
void LCD_Picture_DMA(uint16_t x, uint16_t y, uint16_t width, uint16_t height, const uint16_t *img) {
	LCD_SetWindow(x, x + width - 1, y, y + height - 1);
	
	// Configure DMA for memory-to-peripheral transfer
	// DMA eliminates CPU overhead for large data transfers
	// Implementation requires DMA controller setup (advanced topic)
}
```

### Hardware Debugging & Validation
*Essential for register-level development*

#### Register State Verification
```c
// Debug function to verify EBI configuration
void Debug_EBI_State(void) {
	printf("EBI_CTL0: 0x%08X\n", EBI->CTL0);
	printf("EBI_TIMING0: 0x%08X\n", EBI->TIMING0);
	printf("CLK_AHBCLK: 0x%08X\n", CLK->AHBCLK);
	
	// Verify critical bits
	if (!(EBI->CTL0 & (1 << 0))) {
		printf("ERROR: EBI not enabled!\n");
	}
	if (!(CLK->AHBCLK & (1 << 3))) {
		printf("ERROR: EBI clock not enabled!\n");
	}
}
```

#### Timing Analysis Tools
```c
// Measure actual timing using GPIO toggle
void Debug_LCD_Timing(void) {
	// Toggle debug pin before LCD operation
	PH->DOUT |= (1 << 0);   // Set debug pin high
	
	LCD_WR_REG(0x2A);       // Command under test
	
	PH->DOUT &= ~(1 << 0);  // Set debug pin low
	
	// Use oscilloscope to measure pulse width
	// Verify against ILI9341 timing requirements
}
```

### Common Register-Level Pitfalls
*Critical knowledge for demo questions*

#### Memory Coherency Issues
```c
// WRONG: Missing volatile qualifier
uint16_t *lcd_reg = (uint16_t *)0x60000000;
*lcd_reg = 0x2A;  // Compiler may optimize away!

// CORRECT: Volatile ensures register access
volatile uint16_t *lcd_reg = (volatile uint16_t *)0x60000000;
*lcd_reg = 0x2A;  // Guaranteed register write
```

#### Clock Domain Synchronization
```c
// WRONG: Using EBI before clock stabilization
CLK->AHBCLK |= (1 << 3);  // Enable EBI clock
LCD_WR_REG(0x01);         // May fail - clock not stable

// CORRECT: Ensure clock stability
CLK->AHBCLK |= (1 << 3);  // Enable EBI clock
__NOP(); __NOP(); __NOP(); // Allow clock to stabilize
LCD_WR_REG(0x01);         // Safe register access
```

#### Timing Violation Detection
```c
// Monitor for timing violations in critical sections
void LCD_Write_With_Timing_Check(uint16_t data) {
	uint32_t start_time = TIMER2->CNT;  // Capture start time
	
	LCD_WR_DATA(data);                  // Perform write
	
	uint32_t end_time = TIMER2->CNT;    // Capture end time
	uint32_t duration = end_time - start_time;
	
	// Verify write timing meets ILI9341 requirements (minimum 15ns)
	if (duration < MINIMUM_WRITE_CYCLES) {
		printf("WARNING: Timing violation detected!\n");
	}
}

## Essential Register Configurations for Demo Questions
*Critical knowledge for explaining implementation at register level*

### Clock System Register Configuration
**Câu hỏi demo thường gặp:** "Giải thích cách bạn config clock system cho LCD interface"

#### HXT (External Crystal) Setup
```c
// Step 1: Enable external 12MHz crystal
CLK->PWRCTL |= (1 << 0);  // HXTEN bit - Enable HXT
/*
 * Register: CLK_PWRCTL (Power Control Register)
 * Address: 0x40000200 + 0x00 = 0x40000200
 * Bit 0 (HXTEN): High-speed External Clock Enable
 * = 0: HXT Disabled  
 * = 1: HXT Enabled → Activate 12MHz external crystal
 * 
 * Tại sao cần HXT?
 * - Internal RC oscillator không đủ chính xác cho LCD timing
 * - HXT cung cấp clock reference ổn định cho PLL
 */

// Step 2: Wait for HXT stabilization
while(!(CLK->STATUS & (1 << 0)));  // Wait HXTSTB bit
/*
 * Register: CLK_STATUS (Clock Status Register)  
 * Address: 0x40000200 + 0x50 = 0x40000250
 * Bit 0 (HXTSTB): HXT Clock Source Stable Flag
 * = 0: HXT chưa ổn định
 * = 1: HXT đã ổn định → safe để sử dụng
 * 
 * Critical: Phải đợi stable trước khi switch clock source
 */
```

#### PLL Configuration for System Clock
```c
// Step 3: Configure PLL for higher frequency operation
CLK->PLLCTL &= ~(0xFFFF << 0);      // Clear PLLCTL[15:0] - Reset PLL config
CLK->PLLCTL &= ~(1 << 19);          // PLLSRC = 0: PLL source from HXT
CLK->PLLCTL &= ~(1 << 16);          // MODE = 0: PLL normal mode

/*
 * PLL Configuration từ working code:
 * Các giá trị này được verify hoạt động với LCD interface
 */
CLK->PLLCTL |= (1 << 9);            // INDIV = 1
CLK->PLLCTL |= (30 << 0);           // FBDIV = 30  
CLK->PLLCTL |= (0b11 << 14);        // OUTDIV = 11 (binary)

CLK->PLLCTL &= ~(1 << 18);          // PD = 0: Enable PLL
while (!(CLK->STATUS & (1 << 2)));  // Wait PLLSTB: PLL stable

/*
 * Register bit details:
 * CLK_PLLCTL bits:
 * [8:0]   FBDIV: Feedback divider (0-511)
 * [13:9]  INDIV: Input divider (0-31)  
 * [15:14] OUTDIV: Output divider (0-3)
 * [16]    MODE: 0=Normal, 1=Fractional
 * [17]    Reserved
 * [18]    PD: 0=Enable, 1=Power down
 * [19]    PLLSRC: 0=HXT, 1=HIRC
 * 
 * Critical: These exact values ensure stable LCD operation
 */
```

#### HCLK Source Selection and Division
```c
// Step 4: Switch HCLK source to PLL output
CLK->CLKSEL0 &= ~(0x07 << 0);       // Clear HCLKSEL[2:0]
CLK->CLKSEL0 |= (0x02 << 0);        // HCLKSEL = 010: PLL as HCLK source

/*
 * Register: CLK_CLKSEL0 (Clock Source Select 0)
 * Bits [2:0] HCLKSEL: HCLK Clock Source Selection
 * 000 = HXT (12MHz)
 * 001 = LXT (32.768kHz)  
 * 010 = PLL (configured frequency)
 * 011 = LIRC (10kHz)
 * 100 = Reserved
 * 101 = Reserved  
 * 110 = HIRC (12MHz internal)
 * 111 = Reserved
 */

// Step 5: Set HCLK divider  
CLK->CLKDIV0 &= ~(0x0F << 0);       // Clear HCLKDIV[3:0]
CLK->CLKDIV0 |= (0x00 << 0);        // HCLKDIV = 0: No division

/*
 * Register: CLK_CLKDIV0 (Clock Divider 0)
 * Bits [3:0] HCLKDIV: HCLK Clock Divider
 * 0000 = /1 (no division)
 * 0001 = /2
 * 0010 = /4  
 * 0011 = /8
 * ... up to /16
 * 
 * Final HCLK = PLL_OUT / (HCLKDIV + 1)
 * With HCLKDIV = 0: HCLK = PLL_OUT / 1 = PLL_OUT
 */
```

### Timer Register Configuration Analysis
**Câu hỏi demo:** "Giải thích cách config Timer cho game timing"

#### Timer Clock Source Setup
```c
// Timer 0/1/2 Clock source configuration
CLK->CLKSEL1 &= ~(0b111 << 8);      // Clear TMR0SEL[10:8]
CLK->CLKSEL1 |= (0b000 << 8);       // TMR0SEL = 000: HXT (12MHz)

CLK->CLKSEL1 &= ~(0b111 << 12);     // Clear TMR1SEL[14:12]  
CLK->CLKSEL1 |= (0b000 << 12);      // TMR1SEL = 000: HXT (12MHz)

CLK->CLKSEL1 &= ~(0b111 << 16);     // Clear TMR2SEL[18:16]
CLK->CLKSEL1 |= (0b000 << 16);      // TMR2SEL = 000: HXT (12MHz)

/*
 * Register: CLK_CLKSEL1 (Clock Source Select 1)
 * Timer clock source options:
 * 000 = HXT (12MHz) - Most accurate for timing
 * 001 = LXT (32.768kHz) - For low power applications
 * 010 = PCLK0 (System dependent)
 * 011 = External clock
 * 100 = LIRC (10kHz internal)
 * 101 = HIRC (12MHz internal)
 * 110-111 = Reserved
 * 
 * Why choose HXT?
 * - Crystal accuracy: ±20ppm vs RC oscillator ±1%
 * - Temperature stability better than internal RC
 * - Critical for precise game timing
 */

// Enable Timer clocks
CLK->APBCLK0 |= (1 << 2);           // TMR0CKEN: Timer 0 clock enable
CLK->APBCLK0 |= (1 << 3);           // TMR1CKEN: Timer 1 clock enable  
CLK->APBCLK0 |= (1 << 4);           // TMR2CKEN: Timer 2 clock enable
```

#### Detailed Timer Control Register Configuration
```c
// Timer 0: 1-second game time counter
TIMER0->CTL &= ~(0xFF << 0);        // Clear PRESCALE[7:0]
TIMER0->CTL |= (11 << 0);           // PRESCALE = 11 → divide by 12

/*
 * Timer Prescaler calculation:
 * Timer clock = HXT / (PRESCALE + 1)
 * Timer clock = 12MHz / (11 + 1) = 12MHz / 12 = 1MHz
 * 
 * With 1MHz timer clock:
 * - Each timer tick = 1/1MHz = 1µs
 * - For 1 second timeout: need 1,000,000 ticks
 * - Set CMPDAT = 1,000,000 - 1 = 999,999
 */

TIMER0->CMP = 999999;               // Compare value for 1 second

TIMER0->CTL &= ~(0b11 << 27);       // Clear OPMODE[28:27]
TIMER0->CTL |= (0b01 << 27);        // OPMODE = 01: Periodic mode

/*
 * Timer Operation Modes:
 * 00 = One-shot mode: Timer runs once then stops
 * 01 = Periodic mode: Timer auto-reloads and continues
 * 10 = Toggle mode: Output toggles on timeout
 * 11 = Continuous counting mode
 */

TIMER0->CTL |= (1 << 29);           // INTEN: Enable timer interrupt
TIMER0->CTL |= (1 << 30);           // CNTEN: Enable timer counting

/*
 * Critical Timer Control Register bits:
 * [7:0]   PRESCALE: Clock prescaler (0-255)
 * [16]    ACTSTS: Timer active status (read-only)
 * [20]    RSTCNT: Reset timer counter
 * [23]    PERIODIC: Periodic mode enable (alternative bit)
 * [24]    TOGGLE: Toggle mode enable
 * [25]    CONTINUOUS: Continuous mode enable  
 * [26]    DBGACK_TMR: Debug acknowledge
 * [28:27] OPMODE: Operation mode
 * [29]    INTEN: Interrupt enable
 * [30]    CNTEN: Counter enable
 * [31]    ICEDEBUG: ICE debug mode
 */
```

### GPIO Interrupt Configuration Deep Dive  
**Câu hỏi demo:** "Giải thích GPIO interrupt setup cho input handling"

#### GPIO Mode and Interrupt Type Configuration
```c
// PA.0 (SW1) interrupt setup example
PA->MODE &= ~(0x3 << 0);            // Clear PA.0 MODE[1:0] 
// MODE = 00: Input mode (default after clear)

/*
 * GPIO Mode Register bits (for each pin):
 * 00 = Input mode
 * 01 = Output mode (push-pull)
 * 10 = Open-drain output mode
 * 11 = Quasi-bidirectional mode
 */

PA->INTTYPE &= ~(1 << 0);           // INTTYPE.0 = 0: Edge trigger
/*
 * GPIO Interrupt Type:
 * 0 = Edge trigger (rising/falling edge detection)
 * 1 = Level trigger (high/low level detection)
 * 
 * Edge trigger preferred for buttons to avoid continuous interrupts
 */

PA->INTEN |= (1 << 0);              // Enable PA.0 interrupt
/*
 * GPIO Interrupt Enable Register:
 * Each bit corresponds to one pin
 * 1 = Enable interrupt for this pin
 * 0 = Disable interrupt for this pin
 */

PA->INTSRC |= (1 << 0);             // Clear any pending interrupt
/*
 * GPIO Interrupt Source Register:
 * Write 1 to clear interrupt flag
 * Read to check which pin triggered interrupt
 * Must clear before enabling to avoid spurious interrupts
 */
```

#### NVIC (Nested Vectored Interrupt Controller) Setup
```c
// Configure NVIC for GPIO Port A interrupts
NVIC->ISER[0] |= (1 << 16);         // Enable IRQ 16 (GPA_IRQn)

/*
 * NVIC Interrupt Set-Enable Register:
 * IRQ numbers for M480:
 * - IRQ 16: GPIO Port A interrupt
 * - IRQ 17: GPIO Port B interrupt  
 * - IRQ 18: GPIO Port C interrupt
 * - IRQ 19: GPIO Port D interrupt
 * - IRQ 20: GPIO Port E interrupt
 * - IRQ 21: GPIO Port F interrupt
 * - IRQ 22: GPIO Port G interrupt
 * - IRQ 23: GPIO Port H interrupt
 * 
 * ISER[0] handles IRQ 0-31
 * ISER[1] handles IRQ 32-63
 * etc.
 */

// Optional: Set interrupt priority
NVIC->IPR[16] = (0x80 << 0);        // Priority level 2 (0x80 in upper byte)
/*
 * Interrupt Priority Register:
 * Lower number = Higher priority
 * M480 implements 4 priority bits → 16 priority levels
 * Priority stored in upper 4 bits of each byte
 */
```

### EBI Register Address Map & Bit Fields
**Câu hỏi demo:** "Giải thích register addresses và bit configurations cho EBI"

#### EBI Base Addresses and Register Offsets
```c
/*
 * EBI Base Address: 0x40010000
 * 
 * Register Map:
 * EBI_CTL0     = 0x40010000 + 0x00 = 0x40010000
 * EBI_CTL1     = 0x40010000 + 0x04 = 0x40010004  
 * EBI_TIMING0  = 0x40010000 + 0x08 = 0x40010008
 * EBI_TIMING1  = 0x40010000 + 0x0C = 0x4001000C
 */

// Detailed EBI_CTL0 bit field analysis
#define EBI_CTL0_EN_Pos         (0)         // Enable position
#define EBI_CTL0_EN_Msk         (1ul << 0)  // Enable mask
#define EBI_CTL0_DW16_Pos       (1)         // Data width position  
#define EBI_CTL0_DW16_Msk       (1ul << 1)  // Data width mask
#define EBI_CTL0_CSPOLINV_Pos   (2)         // CS polarity position
#define EBI_CTL0_CSPOLINV_Msk   (1ul << 2)  // CS polarity mask

/*
 * Memory-mapped LCD addresses:
 * 
 * LCD Command Address = 0x60000000
 * - Maps to EBI Bank 0
 * - A17 = 0 → Command mode
 * 
 * LCD Data Address = 0x60020000  
 * - Maps to EBI Bank 0 + 0x20000
 * - A17 = 1 → Data mode
 * 
 * Address calculation:
 * Base = 0x60000000 (EBI Bank 0 start)
 * A17 offset = 0x20000 (bit 17 = 128KB)
 * Command: Base + 0x00000 = 0x60000000
 * Data:    Base + 0x20000 = 0x60020000
 */
```

### Complete Demo Preparation Checklist
**Essential questions you must be able to answer:**

1. **Clock Configuration (CLK registers)**
   - Explain HXT enable and stabilization check
   - PLL configuration formula and register bits
   - HCLK source selection and divider settings

2. **Timer Setup (TIMER registers)**  
   - Clock source selection rationale
   - Prescaler calculation for desired timing
   - Operation mode configuration
   - Interrupt enable sequence

3. **GPIO Interrupt (GPIO + NVIC registers)**
   - Mode register configuration for input
   - Interrupt type and enable settings  
   - NVIC enable and priority configuration
   - Interrupt handler implementation

4. **EBI Configuration (EBI registers)**
   - Control register bit fields explanation
   - Timing register parameter calculation
   - Memory mapping mechanism
   - Address decoding for command/data

5. **LCD Protocol (ILI9341 commands)**
   - Command vs data differentiation
   - Register write sequence explanation
   - RGB565 format bit manipulation
   - Window setting protocol

