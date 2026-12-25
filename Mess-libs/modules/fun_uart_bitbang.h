#ifndef FUN_UART_BITBANG_H
#define FUN_UART_BITBANG_H

#include "ch32fun.h"

static void uart_bitbang_tx(int pin, uint32_t bit_ticks, const char *text) {
	if (bit_ticks == 0) return;

	while (*text) {
		uint8_t data = (uint8_t)*text++;
		uint32_t next_bit_ticks = funSysTick32();

		funDigitalWrite(pin, 0);
		next_bit_ticks += bit_ticks;
		while ((int32_t)(funSysTick32() - next_bit_ticks) < 0) {}

		for (uint32_t bit = 0; bit < 8; bit++) {
			funDigitalWrite(pin, (data >> bit) & 1u);
			next_bit_ticks += bit_ticks;
			while ((int32_t)(funSysTick32() - next_bit_ticks) < 0) {}
		}

		funDigitalWrite(pin, 1);
		next_bit_ticks += bit_ticks;
		while ((int32_t)(funSysTick32() - next_bit_ticks) < 0) {}
	}
}

#endif
