# SPI slave bitbang

This CH32V003 example uses `Mess-libs/spi/lib_spi_slave_bitbang.h` to
implement a mode 0 SPI slave in software. Connect
tester PC4 to slave PC4 (CS), PC5 to PC5 (SCK), PC6 to PC6 (MOSI), PC7 to PC7
(MISO), and connect grounds. It works with `spi-slave-tester`: the first
response byte is `00`, then each byte echoes the previous MOSI byte.

The main loop must sample every SCK edge. Keep the master clock slow and do
not run other work while CS is low. The existing tester waits 10 us after
selecting the slave and 20 us between bytes. Received bytes are printed in
hex after CS rises.
The application defines `ON_SPI_RECEIVE()` to collect each incoming byte.
Call `slave_bb_init(mosi, miso, sck, cs)` once, then
`slave_bb_poll(mosi, miso, sck, cs)` continuously.
`DIGITAL_READ()` samples CS, SCK, and MOSI, while `DIGITAL_WRITE()` drives
MISO. Both macros can be overridden before including the library. With the
earlier direct GPIO version, `spi-slave-tester` worked at prescaler `/256` but
not `/128`; this version needs a new timing check.

Build and flash from this directory with `make` and `make flash`.
