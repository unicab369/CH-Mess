# CH32V003 SSD1306 bitbang loading bar benchmark

Runs the same landscape and portrait loading bar workload as
`ssd1306-loading-bar`, using `lib_i2c_bitbang.h` on PC2 (SCL) and PC1 (SDA).
The reported ticks include both rendering and I²C transfers. Compare against
the hardware I²C example with the same display, wiring, clock, and build setup.

Build and flash with `make fl` from this directory.
