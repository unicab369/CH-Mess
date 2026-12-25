#include "ch32fun.h"
#include "../../../../Mess-libs/modules/fun_uart.h"
#include <stdio.h>

static const char message[] = "Hello from CH32V003 UART1 dma\r\n";
volatile uint32_t tx_dma_ticks;

int main(void) {
	SystemInit();
	funGpioInitAll();

	// fun_uart configures USART1 TX on PD5 and DMA1 channel 4 at 115200 baud.
	uart_setup(115200);
	uart_dma_setup();
	uint32_t last_send_ticks = funSysTick32();

	for (;;) {
		uint32_t now = funSysTick32();

		if (now - last_send_ticks >= DELAY_MS_TIME * 1000u) {
			last_send_ticks = now;
			uint32_t start_ticks = funSysTick32();

			// ~20 ticks
			uart_dma_tx(message, sizeof(message) - 1);
			tx_dma_ticks = funSysTick32() - start_ticks;
			printf("DMA TX ticks: %lu\r\n", (unsigned long)tx_dma_ticks);
		}
	}
}
