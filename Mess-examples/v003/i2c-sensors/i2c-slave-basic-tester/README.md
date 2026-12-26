# I2C slave basic tester

This CH32V003 I2C master example writes known values to all eight registers of
the `i2c-slave-basic` example at address `0x09`, reads them back, and prints each
register value and the comparison result once per second through debug printf.

Connect PC1 (SDA) and PC2 (SCL) on both boards, connect their grounds, and use
pull-up resistors on SDA and SCL. Flash `i2c-slave-basic` to one board and
`i2c-slave-basic-tester` to the other.

Build and flash from this directory with:

```sh
make
make flash
```
