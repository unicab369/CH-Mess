# CH32V003 SSD1306 drawing benchmark

This example benchmarks thin and thick lines, horizontal and vertical spans,
and outline and filled rectangles. It prints average SysTick ticks per shape
to the serial/debug output. Rectangle tests draw 500 32×24 rectangles per
round; line tests use six representative segments.

Both functions draw into the same frame buffer. After timing, the example
sends line samples to the SSD1306 display. The module uses I2C address `0x3C`
and the library's default pins: PC2 for SCL and PC1 for SDA. Build and flash
from this directory with `make flash`.
