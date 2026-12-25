# UART RX DMA with SSD1306

Receives newline-terminated UART input with DMA on PD6 at 115200 baud and
displays the most recently received line on an SSD1306 connected through
`lib_i2c` and `fun_ssd1306.h`.

Connect the USB-to-UART adapter's TX to PD6 and GND to GND. Connect the OLED
to the default I2C pins, PC2 (SCL) and PC1 (SDA), with pull-ups on both lines.
Use an I2C address of `0x3C` and send a newline after the text.

Build and flash from this directory with:

```sh
make
make fl
```
