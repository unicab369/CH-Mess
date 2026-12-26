# I2C bitbang slave

This example uses `Mess-libs/i2c/lib_i2c_slave-bitbang.h` to implement an I2C
slave in software on PC1 (SDA) and PC2 (SCL), at address `0x09`. It uses the
same `0xA0` write and `0xA1` read commands and the same eight-register layout
as `i2c-slave-basic`. Reads are limited to the registers available from the
requested index. Call `slave_bb_poll()` continuously from the
main loop; keep the bus at 100 kHz or slower and avoid long interrupt handlers.

Connect SDA and SCL to the master, connect grounds, and add pull-up resistors
to both bus lines. This example uses GPIO open-drain on SDA and never drives
SCL.

Build and flash from this directory with:

```sh
make
make flash
```
