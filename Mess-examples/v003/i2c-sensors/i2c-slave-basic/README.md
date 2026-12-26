# I2C slave basic example

This example uses `Mess-libs/i2c/lib_i2c_slave.h` to configure the CH32V003
I2C1 peripheral as a register-based slave at 7-bit address `0x09`. A write transaction sends
`0xA0`, a register index, then one or more data bytes. To read, send `0xA1`, a
register index, and the requested byte count, then issue a repeated start and
read. The slave limits valid register data to the requested count and the
registers available before the end of its array; any extra bytes clocked by
the master are zero. The register array and protocol constants are defined in
`lib_i2c_slave.h`. Define `ON_CUSTOM_CMD_BYTE()` in the application to handle
an unknown magic byte and the remaining bytes in that write transaction.
PD4 toggles every 500 ms while the I2C event handler runs independently.

Connect SDA to PC1 and SCL to PC2, with pull-up resistors on both bus lines.
Connect the master and CH32V003 grounds together.

Build and flash from this directory with:

```sh
make
make flash
```
