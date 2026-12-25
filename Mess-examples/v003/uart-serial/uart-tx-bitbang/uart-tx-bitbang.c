#include "ch32fun.h"
#include "../../../../Mess-libs/modules/fun_uart_bitbang.h"
#include <stdio.h>

#define UART_TX_PIN PD5
// #define UART_BAUD 115200
#define UART_BAUD 9600

int main(void) {
	static const char message[] = "Hello from CH32V003 bitbang UART!\r\n";

	SystemInit();
	funGpioInitAll();
	funPinMode(UART_TX_PIN, GPIO_Speed_10MHz | GPIO_CNF_OUT_PP);
	funDigitalWrite(UART_TX_PIN, 1); // UART idle is high.
	uint32_t bit_ticks = (FUNCONF_SYSTEM_CORE_CLOCK + (UART_BAUD >> 1)) / UART_BAUD;

	uint32_t last_send_ticks = funSysTick32();

	for (;;) {
		uint32_t now = funSysTick32();

		if (now - last_send_ticks >= DELAY_MS_TIME * 1000u) {
			last_send_ticks = now;
			uint32_t start_ticks = funSysTick32();
			uart_bitbang_tx(UART_TX_PIN, bit_ticks, message);
			uint32_t tx_ticks = funSysTick32() - start_ticks;

			// ~ 1750k ticks - 9600
			// ~875k ticks - 19200
			// ~73k ticks - 115200
			// ~68k ticks - 250000
			printf("Bitbang TX ticks: %lu\r\n", (unsigned long)tx_ticks);
		}
	}
}
