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


// DMA receiver state and decoded data buffer.
ir_receiver_state_t ir_state = IR_RX_START;
u16 ir_buffer[IR_NEC_BUFFER_WORDS];
u32 ir_bits_processed;
u32 ir_last_event_ticks;
u16 ir_last_capture_ticks;
int16_t ir_counter_idx;
uint16_t ir_ticks_buff[IR_MAX_PULSES];

void ir_receiver_flush(void) {
	// Print the completed packet.
	printf("\nreceived NEC data\n");
	for (int i = 0; i < IR_NEC_BUFFER_WORDS; i++) {
		printf("0x%04X  ", ir_buffer[i]);
		// Each word contains two bytes, so wrap after four words (eight bytes).
		if ((i + 1) % 4 == 0) printf("\n");
	}
	if (IR_NEC_BUFFER_WORDS % 4 != 0) printf("\n");

	#ifdef IR_RECEIVER_USE_SSD1306
		// Convert the decoded words into space-separated hex for wrapped display.
		uint16_t hex_length = 0;
		for (u16 i = 0; i < IR_NEC_BUFFER_WORDS; i++) {
			if (hex_length) received_hex[hex_length++] = ' ';
			ssd1306_word_to_hex(ir_buffer[i], received_hex + hex_length);
			hex_length += HEX_WORD_LEN;
		}
		received_hex[hex_length] = '\0';

		memset(frame_buffer, 0, sizeof(frame_buffer));
		ssd1306_displayPages(0, SSD1306_MAX_PAGE_IDX);
		// Wrap at spaces so complete hex words stay together on each line.
		ssd1306_render_wrapped_str(received_hex, 0, 0, 1, 1);
		ssd1306_displayPages(0, SSD1306_MAX_PAGE_IDX);
	#endif // IR_RECEIVER_USE_SSD1306

	//# clear out ir data
	memset(ir_buffer, 0, IR_NEC_BUFFER_WORDS * sizeof(ir_buffer[0]));
	ir_bits_processed = 0;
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
	funPinMode(IR_RECEIVER_PIN, GPIO_CFGLR_IN_PUPD);
	funDigitalWrite(IR_RECEIVER_PIN, 1);

	ir_dma_init();
	benchmark_t loop_benchmark;
	util_benchmark_clear(&loop_benchmark);
	u32 report_ticks = GET_TICKS();
	const u32 report_interval_ticks = FUNCONF_SYSTEM_CORE_CLOCK;

	while(1) {
		util_benchmark_begin(&loop_benchmark);
		u32 moment = GET_TICKS();
		// TIM1 captures IR edge timestamps; DMA copies them into a circular buffer.
		// This loop reads new timestamps, measures their intervals, and decodes NEC bits.
		// Must perform modulus here, in case DMA_IN->CNTR == 0.
		int head = (IR_MAX_PULSES - IR_DMA_IN->CNTR) & (IR_MAX_PULSES - 1);

		if (head != ir_counter_idx) {
			u16 time_of_event = ir_ticks_buff[ir_counter_idx];
			// Any captured edge resets the receive timeout, even if its interval is discarded.
			ir_last_event_ticks = moment;

			//! Performs modulus to loop back.
			ir_counter_idx = (ir_counter_idx + 1) & (IR_MAX_PULSES - 1);

			if (ir_state == IR_RX_START) {
				// The first capture has no earlier timestamp to subtract from.
				ir_last_capture_ticks = time_of_event;
				ir_state = IR_RX_WAITING;
			} else {
				// Unsigned 16-bit subtraction handles one timer wraparound.
				u16 elapsed = (u16)(time_of_event - ir_last_capture_ticks);
				ir_last_capture_ticks = time_of_event;

				if (elapsed > IR_START_THRESHOLD_TICKS) {
					if (ir_state == IR_RX_WAITING) {
						//! STEP 1: filter HIGH start frame. Expect > 1200 ticks
						// printf("\nFrame HIGH: %d\n", elapsed);
						ir_state = IR_RX_RECEIVING;
						ir_bits_processed = 0;
					} else {
						//! STEP 2: filter LOW start frame (> 1000 ticks)
						// printf("\nFrame LOW: %d\n", elapsed);
						util_benchmark_update(&loop_benchmark);
						continue;
					}
				} else if (ir_state != IR_RX_WAITING) {
					// printf("elapsed: %d\n", elapsed);
					int bit_pos = 15 - (ir_bits_processed & 0x0F);	// bits_processed % 16
					int word_idx = ir_bits_processed >> 4;				// bits_processed / 16
					ir_bits_processed++;

					//! STEP 3: Collect data, filter for Logical HIGH
					if (elapsed > IR_LOGICAL_1_THRESHOLD_TICKS)
						ir_buffer[word_idx] |= (1 << bit_pos);	// MSB first (reversed)

					//! STEP 4: Complete frame
					if (bit_pos == 0 && word_idx == IR_NEC_BUFFER_WORDS - 1) {
						ir_receiver_flush();
						ir_state = IR_RX_WAITING;
					}
				}
			}
		}
		util_benchmark_update(&loop_benchmark);

		//! STEP 5: handle timeout
		if (ir_state == IR_RX_RECEIVING &&
			(moment - ir_last_event_ticks > IR_DECODE_TIMEOUT_TICKS)
		) {
			// printf("Timeout ticks: %lu\n", (unsigned long)(moment - ir_last_event_ticks));
			ir_receiver_flush();
			ir_state = IR_RX_WAITING;
		}

		u32 now_ticks = GET_TICKS();
		if (now_ticks - report_ticks >= report_interval_ticks) {
			util_benchmark_flush(&loop_benchmark, "IR DMA loop");
			report_ticks = now_ticks;
		}
	}
}
