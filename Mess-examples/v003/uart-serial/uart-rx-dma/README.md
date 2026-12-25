# UART RX DMA

This example receives lines using USART1 and circular DMA on PD6. Each line is
printed with a `UART RX:` prefix over USART1 TX on PD5.

Connect the USB-to-UART adapter's TX to PD6, RX to PD5, and GND to GND. Set the
serial terminal to **115200 baud, 8 data bits, no parity, 1 stop bit**. Set
`RX_DMA_USE_UART` in `funconfig.h` to `0` to route `printf()` output through
ch32fun's debug interface instead.

Build and flash with:

```sh
make
make fl
```
