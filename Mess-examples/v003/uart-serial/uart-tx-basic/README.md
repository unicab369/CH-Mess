# UART TX basic

This example sends a message about once per second using USART1 polling,
without DMA. Like `encoder-basic`, it schedules sends by checking elapsed
SysTick ticks in the main loop. After each message it prints the elapsed
transmit ticks as `Polling ticks: N`. `fun_uart.h` configures TX on PD5 at
115200 baud. In `funconfig.h`, set `POLLING_TICKS_USE_UART` to `1` to route
`printf()` through USART1, or `0` to route it through ch32fun's debug interface.

Connect a USB-to-UART adapter's RX to PD5 and connect GND to GND. Open the
adapter's serial port at **115200 baud, 8 data bits, no parity, 1 stop bit**.

Build and flash with:

```sh
make
make fl
```
