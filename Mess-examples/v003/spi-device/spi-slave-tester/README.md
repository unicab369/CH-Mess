# SPI slave tester

Flash this example to a second CH32V003 to test `spi-slave-basic`. Connect
PC4 to the slave's PC4 (CS), PC5 to PC5 (SCK), PC6 to PC6 (MOSI), PC7 to PC7
(MISO), and connect grounds. The tester is the SPI master and uses mode 0.
`SPI_PRESCALER` in the source sets the SPI clock. With a CH32V003 slave using
hardware SPI, prescaler `/4` was tested to work, while `/2` did not. The
bitbang slave worked with `/256` but did not work with `/128`.

The tester sends `12 34 56 00` (hex). The slave returns each byte on the next
byte clock, so received bytes 2 through 4 should be `12 34 56`. The first
received byte should be `00`. The tester prints the sent and received bytes plus PASS or FAIL every
500 ms through debug printf.

Build and flash from this directory with `make` and `make flash`.
