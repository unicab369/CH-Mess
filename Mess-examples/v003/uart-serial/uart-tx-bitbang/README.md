# UART TX bitbang

This example uses `Mess-libs/modules/fun_uart_bitbang.h`. It configures PD5
as the software UART TX output and PD6 as a floating input. It sends a message
from PD5 once per second at **115200 baud, 8N1**. RX is not implemented in this
example. It measures the message transmit duration in SysTick ticks and prints
it with `printf()`. Set `TX_USE_UART` in `funconfig.h` to `1` to route
`printf()` through USART1 on PD5, or to `0` to route it through ch32fun's debug
interface.

Connect a USB-to-UART adapter's RX to PD5 and connect GND to GND. Set the
serial monitor to **115200 baud, 8 data bits, no parity, 1 stop bit**.

Build and flash with:

```sh
make
make fl
```
