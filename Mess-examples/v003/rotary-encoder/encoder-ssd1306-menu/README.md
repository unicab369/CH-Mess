# CH32V003 rotary encoder SSD1306 menu

This example uses the rotary encoder to move the selection in an SSD1306 text
menu. It uses `ssd1306_menu_move_wrap()` to wrap the selection between the
first and last items.

| Signal | CH32V003F4P6 pin |
| --- | --- |
| Encoder A / CLK | PD4 (package pin 1) |
| Encoder B / DT | PD3 (package pin 20) |
| Encoder common | GND |
| SSD1306 SDA | PC1 |
| SSD1306 SCL | PC2 |
| SSD1306 VCC / GND | 3.3 V / GND |

The display is expected at I2C address `0x3C`. The example counts four TIM2
quadrature edges per menu item; change `COUNTS_PER_ITEM` if your encoder has a
different number of edges per detent. Build and flash with `make fl` from this
directory.
