#include "ch32fun.h"
#include "../../../../Mess-libs/modules/fun_uart.h"
#include "../../../../Mess-libs/modules/fun_uart_bitbang.h"
#include <stdio.h>

#define UART_RX_PIN PD6
#define UART_BAUD 9600

int main(void) {
	uint32_t bit_ticks = (FUNCONF_SYSTEM_CORE_CLOCK + (UART_BAUD >> 1)) / UART_BAUD;
	char line[64];

	SystemInit();
	funGpioInitAll();
	funPinMode(UART_RX_PIN, GPIO_CNF_IN_FLOATING);
	printf("bit_ticks: %lu\n", bit_ticks);

	for (;;) {
		uint32_t line_len = uart_bitbang_rx_line(UART_RX_PIN, bit_ticks, line, sizeof(line));
		if (line_len) printf("%s", line);
	}
}
