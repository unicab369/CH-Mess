# CH32V003 joystick with SSD1306 progress bars

This example reads both joystick axes with `fun_joystick` and displays their
0–100 values as separate horizontal progress bars on an SSD1306 display.

| Signal | CH32V003F4P6 pin |
| --- | --- |
| Joystick VRx | PA2 |
| Joystick VRy | PA1 |
| Joystick VCC / GND | 3.3 V / GND |
| SSD1306 SDA | PC1 |
| SSD1306 SCL | PC2 |
| SSD1306 VCC / GND | 3.3 V / GND |

The display is expected at I2C address `0x3C`. Move the joystick to change the
X and Y bars. Build and flash with `make fl` from this directory.
