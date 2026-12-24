# CH32V003 SSD1306 basic example

Initializes an SSD1306 over bit-banged I²C and draws a simple text and rectangle
screen using `fun_ssd1306.h`. The default pins are PC2 (SCL) and PC1 (SDA); use
pull-up resistors on both lines.

Build and flash from this directory with `make fl`.
