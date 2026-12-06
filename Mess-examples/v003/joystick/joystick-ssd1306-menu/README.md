# CH32V003 joystick SSD1306 menu

This example uses both joystick axes to move through a wrapping SSD1306 menu.
Push the stick in any direction to move one item; return it to the center dead
zone before moving again.

| Signal | CH32V003F4P6 pin |
| --- | --- |
| Joystick VRx | PA2 |
| Joystick VRy | PA1 |
| Joystick VCC / GND | 3.3 V / GND |
| SSD1306 SDA | PC1 |
| SSD1306 SCL | PC2 |
| SSD1306 VCC / GND | 3.3 V / GND |

The display is expected at I2C address `0x3C`. Menu movement wraps from the
last item to the first and vice versa. Build and flash with `make fl` from this
directory.
