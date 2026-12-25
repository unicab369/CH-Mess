# UART RX bitbang

This example receives 8N1 bytes on PD6 using software timing and prints each
complete line after `\n` with `printf()` through USART1 on PD5. Set the terminal to
**115200 baud, 8 data bits, no parity, 1 stop bit**.

Connect the USB-to-UART adapter's TX to PD6, RX to PD5, and GND to GND.

Build and flash with:

```sh
make
make fl
```
