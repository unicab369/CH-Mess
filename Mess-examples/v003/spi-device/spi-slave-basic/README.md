# SPI slave basic

This example uses `Mess-libs/spi/lib_spi_slave.h` on the CH32V003. SPI1 uses
PC4 as a software CS input and SPI mode 0.
The example calls `lib_spi_slave_setup(false)` and polls continuously. For
interrupt mode, call `lib_spi_slave_setup(true)` and omit the polling call.
Define `ON_SPI_RECEIVE(uint8_t received)` to handle each incoming byte;
the example buffers four bytes and prints them after CS goes high.
Connect the master CS to PC4, SCK to PC5, MOSI to PC6, MISO to PC7, and
connect grounds. The master must leave CS low for at least 10 us before
clocking the first byte so the slave can enable SPI and load its response.

The first byte read in each transfer is `0x00`. Each later byte read is the
byte the master sent one byte clock earlier. Keep the master clock slow enough
for the selected polling or interrupt path to load each byte before the next
byte begins.

Build and flash from this directory with `make` and `make flash`.
