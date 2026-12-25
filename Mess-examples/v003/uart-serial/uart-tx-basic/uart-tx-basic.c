#include "ch32fun.h"
#include "../../../../Mess-libs/modules/fun_uart.h"
#include <stdio.h>

#define POLLING_TICKS_USE_UART 1 // 1: USART1 TX; 0: printf()

static const char message[] = "Hello from CH32V003 UART1 (polling)!\r\n";
volatile uint32_t tx_polling_ticks;

int main(void) {
	SystemInit();
	funGpioInitAll();

	// Configure USART1 TX on PD5 at 115200 baud; send without DMA.
	uart_setup(115200);
	uint32_t last_send_ticks = funSysTick32();

	for (;;) {
		uint32_t now = funSysTick32();

		if (now - last_send_ticks >= DELAY_MS_TIME * 1000u) {
			last_send_ticks = now;
			uint32_t start_ticks = funSysTick32();

			// ~1900k ticks - 9600
			// ~952k ticks - 19200
			// ~476k ticks - 38400
			// ~317k ticks - 57600
			// ~160k ticks - 115200
			// ~79k ticks - 230400
			uart_tx_blocking(message, sizeof(message) - 1);
			tx_polling_ticks = funSysTick32() - start_ticks;
			printf("Polling ticks: %lu\r\n", (unsigned long)tx_polling_ticks);
		}
	}
}
