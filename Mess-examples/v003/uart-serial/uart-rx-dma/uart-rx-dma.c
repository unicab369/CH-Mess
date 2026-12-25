#include "ch32fun.h"
#include "../../../../Mess-libs/modules/fun_uart.h"
#include <stdio.h>

void UART_RX_ON_RECEIVE(const u8 *buf, u32 len) {
	printf("UART RX: ");
	for (u32 i = 0; i < len; i++) {
		putchar(buf[i]);
	}
}

int main(void) {
	SystemInit();
	funGpioInitAll();

	// Configure USART1 at 115200 baud, then enable circular DMA reception on PD6.
	// test to work with 250000 baud
	uart_setup(115200);
	uart_dma_rx_setup();

	for (;;) {
		uart_dma_rx_task();
	}
}
