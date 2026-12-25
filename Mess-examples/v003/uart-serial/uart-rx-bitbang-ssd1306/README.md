# UART RX bitbang with SSD1306

Receives newline-terminated UART text on PD6 at 9600 baud using software timing
and displays each received line on an SSD1306 using `lib_i2c_bitbang.h` and
`fun_ssd1306.h`.

Connect the USB-to-UART adapter's TX to PD6 and GND to GND. Connect the OLED to
PC2 (SCL) and PC1 (SDA), with pull-ups on both I2C lines. Use I2C address `0x3C`
and send a newline after the text.

Build and flash from this directory with:

```sh
make
make fl
```
