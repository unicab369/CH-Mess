# CH32V003 rotary encoder with SSD1306 progress bar

This example reads a quadrature rotary encoder with `fun_encoder` and displays
its 0–100 position as a horizontal SSD1306 progress bar using
`ssd1306_show_progress()`.

| Signal | CH32V003F4P6 pin |
| --- | --- |
| Encoder A / CLK | PD4 (package pin 1) |
| Encoder B / DT | PD3 (package pin 20) |
| Encoder common | GND |
| SSD1306 SDA | PC1 |
| SSD1306 SCL | PC2 |
| SSD1306 VCC / GND | 3.3 V / GND |

The display is expected at I2C address `0x3C`. Turn the encoder to move the
bar; turning back clears and redraws the progress. Build and flash with
`make fl` from this directory.
