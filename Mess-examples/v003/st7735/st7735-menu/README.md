# CH32V003 ST7735 menu

This example displays a five-item menu on a 160×80 ST7735 display. The selected
item advances automatically every 250 ms. It measures the time to redraw the
screen and reports average ticks and estimated redraws per second every 250 ms.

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
