// Debug-focused NEC DMA receiver. Unlike fun_irReceiver_gpio_task(), this example
// stores timer timestamps and prints decoded words, using more RAM for capture.
// Use fun_irReceiver_gpio_task() for normal applications that only need received bytes.

#include "ch32fun.h"
#include <stdio.h>
#include <string.h>
#include "../../../../Mess-libs/modules/fun_utilities.h"

// System tick source for DMA timeout and benchmark reporting.
#define GET_TICKS() funSysTick32()

// Comment this out to disable SSD1306 output.
#define IR_RECEIVER_USE_SSD1306

#include "../../../../Mess-libs/modules/fun_irReceiver_dma.h"

#ifdef IR_RECEIVER_USE_SSD1306
	#include "../../../../Mess-libs/i2c/lib_i2c.h"
	#include "../../../../Mess-libs/i2c/fun_ssd1306.h"

	i2c_device_t display = {
		.clkr = I2C_CLK_100KHZ,
		.type = I2C_ADDR_7BIT,
		.addr = 0x3C,
		.regb = 1,
	};

	uint8_t SSD1306_DATA(uint8_t *data, int length) {
		return i2c_write_raw(&display, data, (size_t)length);
	}

	static char received_hex[IR_NEC_BUFFER_WORDS * 5u + 1u];
#endif // IR_RECEIVER_USE_SSD1306


void IR_RECEIVER_FLUSH(u16 *data, u16 word_count) {
	// Print the completed packet.
	printf("\nreceived NEC data\n");
	for (int i = 0; i < word_count; i++) {
		printf("0x%04X  ", data[i]);
		// Each word contains two bytes, so wrap after four words (eight bytes).
		if ((i + 1) % 4 == 0) printf("\n");
	}
	if (word_count % 4 != 0) printf("\n");

	#ifdef IR_RECEIVER_USE_SSD1306
		// Convert the decoded words into space-separated hex for wrapped display.
		uint16_t hex_length = 0;
		for (u16 i = 0; i < word_count; i++) {
			if (hex_length) received_hex[hex_length++] = ' ';
			ssd1306_word_to_hex(data[i], received_hex + hex_length);
			hex_length += HEX_WORD_LEN;
		}
		received_hex[hex_length] = '\0';

		memset(frame_buffer, 0, sizeof(frame_buffer));
		ssd1306_displayPages(0, SSD1306_MAX_PAGE_IDX);
		// Wrap at spaces so complete hex words stay together on each line.
		ssd1306_render_wrapped_str(received_hex, 0, 0, 1, 1);
		ssd1306_displayPages(0, SSD1306_MAX_PAGE_IDX);
	#endif // IR_RECEIVER_USE_SSD1306
}

int main() {
	SystemInit();
	Delay_Ms(100);
	funGpioInitAll();

	#ifdef IR_RECEIVER_USE_SSD1306
		if (i2c_init(&display) != I2C_OK || i2c_ping(display.addr) != I2C_OK) {
			printf("SSD1306 not found at 0x%02X\n", display.addr);
			return 1;
		}
		if (ssd1306_setup(0x8F) != 0) {
			printf("SSD1306 setup failed\n");
			return 1;
		}
		ssd1306_render_str_line("Waiting for IR", 0, 0, 1);
		ssd1306_displayPages(0, SSD1306_MAX_PAGE_IDX);
		#endif // IR_RECEIVER_USE_SSD1306

	printf("IRReceiver DMA init\n");
	fun_irReceiver_dma_init();
	benchmark_t loop_benchmark;
	util_benchmark_clear(&loop_benchmark);
	u32 report_ticks = GET_TICKS();
	const u32 report_interval_ticks = FUNCONF_SYSTEM_CORE_CLOCK;

	while(1) {
		util_benchmark_begin(&loop_benchmark);
		fun_irReceiver_dma_task();
		util_benchmark_update(&loop_benchmark);

		u32 now_ticks = GET_TICKS();
		if (now_ticks - report_ticks >= report_interval_ticks) {
			util_benchmark_flush(&loop_benchmark, "IR DMA loop");
			report_ticks = now_ticks;
		}
	}
}
