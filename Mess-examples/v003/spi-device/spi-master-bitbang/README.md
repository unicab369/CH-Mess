# SPI master bitbang

Flash this example to a CH32V003 and connect it to `spi-slave-basic` or
`spi-slave-bitbang`. Connect PC4 to PC4 (CS), PC5 to PC5 (SCK), PC6 to PC6
(MOSI), PC7 to PC7 (MISO), and connect grounds.

The software master uses SPI mode 0. `SPI_BB_DELAY()` inserts NOPs between
clock edges and bytes; adjust its call values in the source to change timing.
The 10 us pause after CS goes low gives the slave time to prepare its first byte.
It sends `12 34 56 00` (hex) and expects `00 12 34 56` from the slave.
The result and all bytes print through debug printf every 500 ms.

Build and flash from this directory with `make` and `make flash`.
