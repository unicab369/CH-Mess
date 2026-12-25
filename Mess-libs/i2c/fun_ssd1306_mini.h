#ifndef FUN_SSD1306_MINI_H
#define FUN_SSD1306_MINI_H

// This mini library draws directly to the display and does not maintain a
// buffer. Drawing calls overwrite existing pixels in the affected area.
// Use a full buffer transfer when you need to preserve and combine shapes.

#include <stdint.h>
#include "../word_font.h"

#if defined(SSD1306_128X64)
#define SSD1306_MINI_WIDTH 128
#define SSD1306_MINI_HEIGHT 64
#elif defined(SSD1306_128X32)
#define SSD1306_MINI_WIDTH 128
#define SSD1306_MINI_HEIGHT 32
#elif defined(SSD1306_64X32)
#define SSD1306_MINI_WIDTH 64
#define SSD1306_MINI_HEIGHT 32
#else
#define SSD1306_MINI_WIDTH 128
#define SSD1306_MINI_HEIGHT 64
#endif

#define CHUNK_SIZE 32

#ifndef SSD1306_MINI_ADDRESS
#define SSD1306_MINI_ADDRESS 0x3C
#endif

// Interface
uint8_t SSD1306_DATA(uint8_t *data, int length);

static uint8_t ssd1306_mini_command(uint8_t command) {
	uint8_t packet[2] = { 0x00, command };
	return SSD1306_DATA(packet, sizeof(packet));
}

static void ssd1306_mini_setwindow(
	uint8_t start_page, uint8_t end_page,
	uint8_t start_column, uint8_t end_column
) {
	uint8_t packet[] = {
		0x00, // Command control byte
		0x21, start_column, end_column, // Set Column Address
		0x22, start_page, end_page, // Set Page Address
	};
	SSD1306_DATA(packet, sizeof(packet));
}

static void ssd1306_mini_clear(void) {
	uint8_t packet[CHUNK_SIZE + 1] = { 0x40 };

	for (uint8_t page = 0; page < SSD1306_MINI_HEIGHT / 8; ++page) {
		ssd1306_mini_setwindow(page, page, 0, SSD1306_MINI_WIDTH - 1);
		for (uint16_t column = 0; column < SSD1306_MINI_WIDTH; column += CHUNK_SIZE)
			SSD1306_DATA(packet, sizeof(packet));
	}
}

static void ssd1306_mini_clear_page_columns(uint8_t page, uint8_t start_column, uint8_t end_column) {
	uint8_t packet[CHUNK_SIZE + 1] = { 0x40 };
	ssd1306_mini_setwindow(page, page, start_column, end_column);

	for (uint16_t column = start_column; column <= end_column; column += CHUNK_SIZE) {
		uint8_t length = end_column - column + 1;
		if (length > CHUNK_SIZE) length = CHUNK_SIZE;
		SSD1306_DATA(packet, length + 1);
	}
}

static void ssd1306_mini_clear_page(uint8_t page) {
	ssd1306_mini_clear_page_columns(page, 0, SSD1306_MINI_WIDTH - 1);
}

static void ssd1306_mini_str_line(const char *str, uint8_t page, uint8_t x, uint8_t spacing) {
	uint8_t packet[CHUNK_SIZE + 1];
	uint8_t count = 0;
	uint8_t step = 5 + spacing;
	uint8_t max_chars = (SSD1306_MINI_WIDTH - x) / step;
	uint8_t char_count = 0;
	for (const char *p = str; *p && char_count < max_chars; ++p) ++char_count;
	if (!char_count) return;

	uint8_t end_column = x + char_count * step - 1;
	ssd1306_mini_setwindow(page, page, x, end_column);
	packet[0] = 0x40;

	for (uint8_t i = 0; i < char_count; ++i) {
		uint8_t c = (uint8_t)str[i];
		if (c < 32 || c > 126) c = ' ';

		for (uint8_t column = 0; column < step; ++column) {
			packet[count + 1] = column < 5 ? FONT_7x5[c - 32][column] : 0;
			if (++count == CHUNK_SIZE) {
				SSD1306_DATA(packet, count + 1);
				count = 0;
				packet[0] = 0x40;
			}
		}
	}
	if (count) SSD1306_DATA(packet, count + 1);
}

static uint8_t ssd1306_mini_init(void) {
	static const uint8_t init_commands[] = {
		0xAE,             // display off
		// 0xD5, 0x80,    // clock divide (hardware reset default)
		0xA8, 0x3F,       // multiplex ratio: 64 rows
		// 0xD3, 0x00,    // display offset (hardware reset default)
		// 0x40,          // start line (hardware reset default)
		0x8D, 0x14,       // charge pump
		0x20, 0x00,       // horizontal addressing
		0xA1, 0xC8,       // segment and COM remap
		0xDA, 0x12,       // COM pins
		0x81, 0x8F,       // contrast
		0xD9, 0xF1,       // precharge
		0xDB, 0x40,       // VCOMH
		// 0xA4, 0xA6,    // resume RAM display, normal mode (hardware reset defaults)
		0xAF              // display on
	};
	for (uint8_t i = 0; i < sizeof(init_commands); ++i)
		if (ssd1306_mini_command(init_commands[i])) return 1;
	return 0;
}

static uint8_t ssd1306_mini_display(const uint8_t *buffer) {
	uint8_t packet[CHUNK_SIZE + 1];
	ssd1306_mini_setwindow(0, (SSD1306_MINI_HEIGHT / 8) - 1,
                            0, SSD1306_MINI_WIDTH - 1);
	packet[0] = 0x40;

	for (uint16_t offset = 0; offset < SSD1306_MINI_WIDTH * (SSD1306_MINI_HEIGHT / 8); offset += CHUNK_SIZE) {
		for (uint8_t i = 0; i < CHUNK_SIZE; ++i)
            packet[i + 1] = buffer[offset + i];
		if (SSD1306_DATA(packet, sizeof(packet))) return 1;
	}
	return 0;
}

static void ssd1306_mini_horLine(uint8_t y, uint8_t x_min, uint8_t x_max) {
	uint8_t page = y >> 3; // Divide y by 8 to select the page containing this row.
	ssd1306_mini_setwindow(page, page, x_min, x_max);
	uint8_t packet[CHUNK_SIZE + 1];
	packet[0] = 0x40; // SSD1306 I2C control byte: following bytes are display data
	// Each page stores 8 rows. y & 7 is y % 8, selecting the row's bit in each column byte.
	uint8_t line = 1 << (y & 7);

	for (uint16_t x = x_min; x <= x_max; x += CHUNK_SIZE) {
		uint8_t length = x_max - x + 1;
		if (length > CHUNK_SIZE) length = CHUNK_SIZE;

		for (uint8_t i = 0; i < length; ++i)
			packet[i + 1] = line;
		SSD1306_DATA(packet, length + 1);
	}
}

static void ssd1306_mini_verLine(uint8_t x, uint8_t y_min, uint8_t y_max) {
	uint8_t first_page = y_min >> 3; // Divide by 8 to get the page containing y_min.
	uint8_t last_page = y_max >> 3; // Divide by 8 to get the page containing y_max.

	for (uint8_t page = first_page; page <= last_page; ++page) {
		// y & 7 is y % 8: it selects a row (0-7) within this page.
		uint8_t first_bit = (page == first_page) ? (y_min & 7) : 0;
		uint8_t last_bit = (page == last_page) ? (y_max & 7) : 7;
		uint8_t pixels = 0;
		for (uint8_t bit = first_bit; bit <= last_bit; ++bit)
			pixels |= 1 << bit;
		ssd1306_mini_setwindow(page, page, x, x);

		uint8_t packet[] = { 0x40, pixels };
		SSD1306_DATA(packet, sizeof(packet));
	}
}

static void ssd1306_mini_rect(uint8_t x, uint8_t y, uint8_t width, uint8_t height) {
	uint8_t x_max = x + width - 1;
	uint8_t y_max = y + height - 1;

	ssd1306_mini_horLine(y, x, x_max);
	ssd1306_mini_horLine(y_max, x, x_max);
	ssd1306_mini_verLine(x, y, y_max);
	ssd1306_mini_verLine(x_max, y, y_max);
}

static void ssd1306_mini_rect_fill(uint8_t x, uint8_t y, uint8_t width, uint8_t height) {
	// Clip the rectangle's bottom-right corner to the display edges.
	uint8_t x_max = x + width - 1;
	uint8_t y_max = y + height - 1;
	uint8_t packet[CHUNK_SIZE + 1];
	packet[0] = 0x40; // SSD1306 I2C control byte: following bytes are display data
	uint8_t first_page = y >> 3;
	uint8_t last_page = y_max >> 3;

	for (uint8_t page = first_page; page <= last_page; ++page) {
		// Build the bits covered by this rectangle in the current 8-row page.
		uint8_t first_bit = (page == first_page) ? (y & 7) : 0;
		uint8_t last_bit = (page == last_page) ? (y_max & 7) : 7;
		uint8_t pixels = 0;
		// Set one bit for each covered row in this 8-pixel page byte.
		for (uint8_t bit = first_bit; bit <= last_bit; ++bit)
			pixels |= 1 << bit;
		ssd1306_mini_setwindow(page, page, x, x_max);

		// Send at most CHUNK_SIZE columns per packet after its control byte.
		for (uint16_t column = x; column <= x_max; column += CHUNK_SIZE) {
			uint8_t length = x_max - column + 1;
			if (length > CHUNK_SIZE) length = CHUNK_SIZE;
			for (uint8_t i = 0; i < length; ++i) packet[i + 1] = pixels;
			SSD1306_DATA(packet, length + 1);
		}
	}
}

static void ssd1306_mini_line(uint8_t x0, uint8_t y0, uint8_t x1, uint8_t y1) {
	int16_t dx = (x1 > x0) ? x1 - x0 : x0 - x1;
	int16_t dy = (y1 > y0) ? y1 - y0 : y0 - y1;
	int16_t sx = (x0 < x1) ? 1 : -1;
	int16_t sy = (y0 < y1) ? 1 : -1;
	int16_t error = dx - dy;
	uint8_t x = x0, y = y0;
	uint8_t run_x = x, run_y = y;
	uint8_t x_major = dx >= dy;

	for (;;) {
		if (x == x1 && y == y1) {
			if (x_major) ssd1306_mini_horLine(y, run_x, x);
			else ssd1306_mini_verLine(x, run_y, y);
			break;
		}
		int16_t twice_error = 2 * error;
		uint8_t next_x = x, next_y = y;
		if (twice_error > -dy) { error -= dy; next_x += sx; }
		if (twice_error < dx) { error += dx; next_y += sy; }

		if ((x_major && next_y != y) || (!x_major && next_x != x)) {
			if (x_major) ssd1306_mini_horLine(y, run_x, x);
			else ssd1306_mini_verLine(x, run_y, y);
			run_x = next_x;
			run_y = next_y;
		}
		x = next_x;
		y = next_y;
	}
}

#endif
