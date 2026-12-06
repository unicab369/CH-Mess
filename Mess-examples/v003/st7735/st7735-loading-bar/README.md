# CH32V003 ST7735 loading bar

This example draws a horizontal loading bar on a 160×80 ST7735 display. It
continuously advances the bar from 0 to 100 percent, then resets and repeats.
It prints the accumulated SysTick ticks spent drawing the bar once per second.
The example uses `tft_draw_progress_bar()` to initialize the bar and
`tft_update_progress_bar()` to change its percentage incrementally. Each update
draws only the columns whose color needs to change.

| ST7735 module | CH32V003 |
| --- | --- |
| SCL / SCK | PC5 |
| SDA / MOSI | PC6 |
| CS | PD0 |
| DC / A0 | PC3 |
| RES / RESET | PC4 |
| MISO / SDO | Not used |
| LED / BL | 3.3 V (or board's backlight supply) |
| VCC | 3.3 V |
| GND | GND |

Build and flash from this directory with `make flash`.
