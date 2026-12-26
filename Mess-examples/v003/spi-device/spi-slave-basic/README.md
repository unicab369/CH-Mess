# SPI slave basic

This example uses `Mess-libs/spi/lib_spi_slave.h` on the CH32V003. SPI1 uses
PC4 as a software CS input and SPI mode 0.
PC4 edge interrupts select and deselect the slave; SPI1 receive interrupts
read each byte and prepare the next response.
The example calls `lib_spi_slave_setup(true)` for interrupt mode. To use
polling instead, call `lib_spi_slave_setup(false)` and then `lib_spi_slave_poll()`
continuously in the main loop.
Connect the master CS to PC4, SCK to PC5, MOSI to PC6, MISO to PC7, and
connect grounds. The master must leave CS low for at least 10 us before
clocking the first byte so the slave can enable SPI and load its response.

The first byte read in each transfer is `0x00`. Each later byte read is the
byte the master sent one byte clock earlier. Keep the master clock slow enough
for the SPI interrupt to read and load each byte before the next byte begins.

Build and flash from this directory with `make` and `make flash`.
