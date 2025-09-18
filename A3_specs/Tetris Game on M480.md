# Project Overview
Develop a comprehensive embedded Tetris game demonstrating advanced microcontroller programming, real-time systems design, and hardware-software integration on the Nuvoton M480 platform.

# Core System Components

## Hardware Setup
### Clock configuration
Hiểu cơ bản là có 1 tinh thể lắp sẵn trên mạch, khi cho dòng điện chạy qua nó sẽ dao động với tần số 12MHz và mạch lấy dao động đó làm nguồn cho các thao tác liên quan đến thời gian (clock source)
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
	    WELCOME,         // Welcome screen với background image
	    READY,           // Countdown screen trước khi bắt đầu
	    PLAYING,         // Gameplay chính
	    PAUSE,           // Tạm dừng game
	    GGWP,            // Game over screen
	    SCOREBOARD,      // Hiển thị high scores
	    EASTER_EGG_MENU  // Hidden menu với special features
	} Game_State;
	
	extern volatile Game_State current_state;
	```

- State Transition Logic (tetris_states.c)
	```c
	void tetris_states_update(void) {
		switch (current_state) {
			case WELCOME:        tetris_states_handle_welcome(); break;
			case READY:          tetris_states_handle_ready(); break;
			case PLAYING:        tetris_states_handle_playing(); break;
			case PAUSE:          tetris_states_handle_pause(); break;
			case GGWP:           tetris_states_handle_ggwp(); break;
			case SCOREBOARD:     tetris_states_handle_scoreboard(); break;
			case EASTER_EGG_MENU: tetris_states_handle_easter_egg_menu(); break;
		}
	}
	```


### Core Game Logic System
#### Tetromino Data Structure & Management

- Tetromino Structure Definition
	```c
	typedef struct {
		Block blocks[4];      // Tetromino có tối đa 4 blocks
		uint16_t color;       // 16-bit RGB565 color
		uint8_t block_count;  // Số blocks thực tế (1-4)
	} Tetromino;
	
	typedef struct {
		int x, y;             // Tọa độ của từng block
	} Block;
	```

  

- Shape Database (tetris_game.c)
    - 7 Standard Tetris pieces: I, J, L, O, S, T, Z
    - 5 Special pieces (Easter egg): Dot, V-shape, Backslash, Slash, Shortened L
```c
    Tetromino shapes[TOTAL_SHAPES] = {
        // Standard pieces (indices 0-6)
        {{{0,0}, {1,0}, {2,0}, {3,0}}, COLOR_CYAN, 4},     // I
        {{{0,0}, {0,1}, {1,1}, {2,1}}, COLOR_BLUE, 4},     // J

        // ... other standard shapes

        // Special pieces (indices 7-11)
        {{{0,0}, {0,0}, {0,0}, {0,0}}, COLOR_WHITE, 1},    // Dot
        {{{0,1}, {1,0}, {2,1}, {1,1}}, COLOR_MAGENTA, 3}, // V shape
        // ... other special shapes
    };
```
#### Game Board & Collision System
- Board Representation
	```c
	#define BOARD_WIDTH_2D 14
	#define BOARD_HEIGHT_2D 32  // exclude borders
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
	//các biến để cho vào timer 1, thay đổi tốc độ rơi của khối tetromino
	const uint32_t level_cmp[11] = {
	    0,        // unused
	    5999999,  // Level 1: 0.5s drop interval
	    5399999,  // Level 2: 0.45s
	    4799999,  // Level 3: 0.4s
	    // ... decreasing intervals
	    599999    // Level 10: 0.05s (very fast)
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
		INPUT_NONE,     // No input detected
	    INPUT_LEFT,     // Move tetromino left  
	    INPUT_RIGHT,    // Move tetromino right
	    INPUT_DOWN,     // Soft drop (faster fall)
	    INPUT_ROTATE,   // Rotate tetromino (UP button)
	    INPUT_PAUSE,    // Pause/resume game
	    INPUT_SELECT    // SW1 button selection
	} Input_Action;
	```

  

- Debouncing Logic (tetris_input.c)
	```c
	#define DEBOUNCE_DELAY_MS 300  // Anti-noise protection
	// Interrupt flags từ main.c được đọc và clear
	uint8_t tetris_input_is_pressed_up(void) {
	    if (upPressed) {
	        upPressed = 0; // Clear flag after reading, cái đoạn mà sau khi bấm nút 
	        return 1;
	    }
	    return 0;
	}
	```

  
#### Konami Code Detection System

- Sequential Input Detection (tetris_input.c)
	```c
	typedef enum {
	    KONAMI_EXPECTING_UP,     // Chờ UP
	    KONAMI_EXPECTING_DOWN,   // Chờ DOWN  
	    KONAMI_EXPECTING_LEFT,   // Chờ LEFT
	    KONAMI_EXPECTING_RIGHT,  // Chờ RIGHT
	    KONAMI_EXPECTING_SW3,    // Chờ SW3
	    KONAMI_COMPLETE          // Sequence hoàn thành
	} Konami_State;
	// Unlock Easter Egg Menu: UP -> DOWN -> LEFT -> RIGHT -> SW3
	```

  

### Display & Graphics System  

#### LCD Interface & Color Management

- Display Configuration
	```c
	#define LCD_W 240          // Screen width
	#define LCD_H 320          // Screen height
	#define SQUARE_SIZE 10     // Game unit size (10x10 pixels)
	```

  

- Catppuccin Mocha Color Theme (tetris_display.h)
	```c
	// 16-bit RGB565 color palette
	#define COLOR_CYAN    0x8efd  // I-piece - Sky blue
	#define COLOR_BLUE    0x8dbf  // J-piece - Primary blue  
	#define COLOR_ORANGE  0xfd90  // L-piece - Peach
	#define COLOR_YELLOW  0xff15  // O-piece - Gentle yellow
	#define COLOR_GREEN   0xa714  // S-piece - Calming green
	#define COLOR_PURPLE  0xcd3e  // T-piece - Mauve
	#define COLOR_RED     0xf455  // Z-piece - Strong red
	#define COLOR_BACKGROUND 0x18e5  // Main background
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
	
	void tetris_display_border(void);           // Game border
	void tetris_display_sidebar_ui(void);       // Score, level, next piece
	void tetris_display_time(uint8_t min, uint8_t sec);  // Game timer
	```

  

- Image Asset Management (tetris_images.c)
	```c
	// Pre-rendered background images
	extern const uint16_t WelcomeScreen[LCD_W * LCD_H];      // Welcome screen  
	extern const uint16_t backgroundScreenPlay[LCD_W * LCD_H]; // Game background
	
	// Image display function
	void tetris_display_picture(uint16_t x, uint16_t y, uint16_t width, uint16_t height, const uint16_t *img);
	```

  

### Main Game Loop & Integration

#### Real-Time Game Loop (tetris_states.c)

```c
void tetris_states_game_loop(void) {
    tetris_states_display_time();     // Update timer display
    if (current_state == PLAYING) {
        if (needsRedraw) {            // Redraw optimization
            needsRedraw = 0;
            tetris_game_draw_board(); // Refresh game board
        }

        // Auto-drop logic driven by Timer1 interrupt
        if (Timer1_flag == 1) {
            Timer1_flag = 0;
            tetris_game_move_down();  // Drop tetromino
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