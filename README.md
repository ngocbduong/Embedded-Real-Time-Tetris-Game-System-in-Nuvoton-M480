# Real-Time Tetris on a Nuvoton M480

Bare-metal Tetris for the Nuvoton M480 (ARM Cortex-M4), written in C with no RTOS and no
HAL. Clocks, timers, GPIO and the display bus are driven by writing to registers directly.

Built as a university course assignment by a team of two.

## Hardware

| | |
|---|---|
| MCU | Nuvoton M480, ARM Cortex-M4 |
| Core clock | 192 MHz, from HXT through the PLL (`INDIV`/`FBDIV`/`OUTDIV` set by hand) |
| Display | colour LCD on the External Bus Interface (EBI) |
| Input | 4-way joystick plus SW1 and SW3, read over GPIO and EADC |
| Timers | Timer0 game tick, Timer1 gravity interval, Timer2 |
| Debug | UART |

## How it works

**A finite state machine** drives the whole application: `WELCOME`, `READY`, `PLAYING`,
`PAUSE`, `GGWP`, `SCOREBOARD`. Each state owns its screen and its input handling, so
transitions stay explicit instead of leaking across the main loop.

**Timers instead of blocking delays.** Timer0 paces the game tick and Timer1 sets how fast
pieces fall; `tetris_game_timer1_set_interval_by_level()` reprograms that interval as the
level rises. Interrupt handlers only set flags, which the main loop consumes, so no handler
does real work and nothing is lost while the LCD is being written.

**Drawing only what changed.** Full-screen repaints are too slow over the EBI to look
smooth, so the renderer erases and redraws just the active tetromino
(`tetris_game_draw_current_shape` / `erase_current_shape`, with separate paths for
rotation) and touches the board only when a line clears.

**Debounced input.** The joystick and buttons are sampled and filtered rather than read
raw, which is what stops one physical press from registering as several moves.

**Memory.** Sprite data dominates the image: `tetris_images.c` alone is over 1 MB of
pre-computed bitmaps, so buffers are sized and laid out deliberately against the part's
limited RAM.

Gameplay covers the seven tetrominoes, collision tests, clockwise rotation, soft and hard
drop, line clearing, scoring, level-based speed-up, and a persisted high-score table.

## Layout

| File | Contents |
|---|---|
| `main.c` | clock and peripheral bring-up, timer configuration, main loop |
| `tetris_states.c/.h` | state machine and screens |
| `tetris_game.c/.h` | board, pieces, collision, scoring, high scores |
| `tetris_display.c/.h` | rendering |
| `tetris_input.c/.h` | joystick and button reading, debouncing |
| `EBI_LCD_Module.c/.h` | LCD driver over the EBI |
| `tetris_images.c`, `image*.c` | sprite and glyph bitmaps |
| `game_state.h` | the state enumeration |

## Building

Open `A3.uvproj` in Keil µVision, build, and flash with Nu-Link. A `CMakeLists.txt` is
included for editor and IDE indexing.

## Authors

Course assignment by [@ngocbduong](https://github.com/ngocbduong) and
[@ddl0620](https://github.com/ddl0620). See `A3_Group2_HN_Docs.pdf` for the submitted
report.
