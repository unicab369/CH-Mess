# CH32V003 SSD1306 bit-banged I²C example

This minimal example drives an SSD1306 with `lib_i2c_bitbang.h` and the drawing
helpers in `fun_ssd1306.h`. The default pins are PC2 for SCL and PC1 for SDA;
change `I2C_SCL` and `I2C_SDA` in the source to use other GPIO pins. Add pull-up
resistors to both I²C lines.

Build and flash from this directory with `make fl`.
