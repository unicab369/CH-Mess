# UART DMA basic

This example sends `Hello from CH32V003 UART1 via fun_uart!` about once per
second using `Mess-libs/modules/fun_uart.h`. It measures from DMA start until
the UART finishes transmitting and prints `DMA TX ticks: N`. In `funconfig.h`,
set `DMA_TICKS_USE_UART` to `1` for USART1 output or `0` for ch32fun's debug
interface.

Connect a USB-to-UART adapter's RX to the CH32V003 PD5 / USART1 TX pin and
connect grounds. Open the adapter's serial port in a terminal or VS Code Serial
Monitor at **115200 baud, 8 data bits, no parity, 1 stop bit (8N1)**.

Build and flash with:

```sh
make
make fl
```
