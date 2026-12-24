# Two SSD1306 displays with bit-banged I²C

Connect the first display to PC2 (SCL) and PC1 (SDA), and the second to PD1
(SCL) and PD0 (SDA). Give each bus its own pull-ups. Both displays use address
`0x3C`; separate SCL/SDA pairs let them share that address. It draws a
different label on each display.

Build and flash from this directory with `make fl`.
