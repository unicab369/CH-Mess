#ifndef FUN_UART_BITBANG_H
#define FUN_UART_BITBANG_H

#include "ch32fun.h"

#ifndef GET_TICKS
#define GET_TICKS() funSysTick32()
#endif

#ifndef DIGITAL_WRITE
#define DIGITAL_WRITE(pin, value) funDigitalWrite((pin), (value))
#endif

#ifndef DIGITAL_READ
#define DIGITAL_READ(pin) funDigitalRead((pin))
#endif

static void uart_bitbang_tx(int pin, uint32_t bit_ticks, const char *text) {
	if (bit_ticks == 0) return;

	while (*text) {
		uint8_t data = (uint8_t)*text++;
		uint32_t next_bit_ticks = GET_TICKS();

		DIGITAL_WRITE(pin, 0);
		next_bit_ticks += bit_ticks;
		while ((int32_t)(GET_TICKS() - next_bit_ticks) < 0) {}

		for (uint32_t bit = 0; bit < 8; bit++) {
			DIGITAL_WRITE(pin, (data >> bit) & 1u);
			next_bit_ticks += bit_ticks;
			while ((int32_t)(GET_TICKS() - next_bit_ticks) < 0) {}
		}

		DIGITAL_WRITE(pin, 1);
		next_bit_ticks += bit_ticks;
		while ((int32_t)(GET_TICKS() - next_bit_ticks) < 0) {}
	}
}

// Wait for one 8N1 byte. Returns 1 for a valid frame, 0 for a bad start/stop bit.
static int uart_bitbang_rx_byte(int pin, uint32_t bit_ticks, uint8_t *data) {
	if (bit_ticks == 0 || data == 0) return 0;

	while (DIGITAL_READ(pin)) {} // wait for start bit

	uint32_t sample_ticks = GET_TICKS() + (bit_ticks >> 1);
	while ((int32_t)(GET_TICKS() - sample_ticks) < 0) {}
	if (DIGITAL_READ(pin)) return 0; // reject a short low pulse

	uint8_t value = 0;
	for (uint32_t bit = 0; bit < 8; bit++) {
		sample_ticks += bit_ticks;
		while ((int32_t)(GET_TICKS() - sample_ticks) < 0) {}
		value |= (uint8_t)(DIGITAL_READ(pin) << bit);
	}

	sample_ticks += bit_ticks; // center of stop bit
	while ((int32_t)(GET_TICKS() - sample_ticks) < 0) {}
	if (!DIGITAL_READ(pin)) return 0;

	*data = value;
	return 1;
}

// Blocks until a newline is received. Returns the stored line length,
// including the newline, and always NUL-terminates when line_size is nonzero.
static uint32_t uart_bitbang_rx_line(int pin, uint32_t bit_ticks, char *line, uint32_t line_size) {
	if (line == 0 || line_size == 0 || bit_ticks == 0) return 0;

	uint32_t line_len = 0;
	uint8_t received;
	for (;;) {
		if (!uart_bitbang_rx_byte(pin, bit_ticks, &received)) continue;

		if (line_len < line_size - 1) {
			line[line_len++] = (char)received;
		}

		if (received == '\n') {
			line[line_len] = '\0';
			return line_len;
		}
	}
}

#endif
