// IR debugging example only: storing raw timings uses substantial RAM.
// It is not intended as a normal application IR receive function.

#include "../../../../Mess-libs/modules/systick_irq.h"
#include "../../../../Mess-libs/modules/fun_irReceiver_gpio.h"

// Hardware interface required by fun_irReceiver_gpio.h.
u8 FUN_DIGITAL_READ(u8 pin) {
	return funDigitalRead(pin);
}

u32 GET_TICKS(void) {
	return funSysTick32();
}
#include "../../../../Mess-libs/modules/fun_utilities.h"

// Comment this out to disable SSD1306 output.
#define IR_RECEIVER_USE_SSD1306

#ifdef IR_RECEIVER_USE_SSD1306
#include <stdio.h>
#include "../../../../Mess-libs/i2c/lib_i2c.h"

i2c_device_t display = {
	.clkr = I2C_CLK_100KHZ,
	.type = I2C_ADDR_7BIT,
	.addr = 0x3C,
	.regb = 1,
};

#include "../../../../Mess-libs/i2c/fun_ssd1306.h"

uint8_t SSD1306_DATA(uint8_t *data, int length) {
	return i2c_write_raw(&display, data, (size_t)length);
}
#endif

#define IR_RECEIVER_PIN PD2

#define IR_RECEIVER_TIMING_BUFFER_LEN 260
#define IR_THRESHOLD_TIMING_BUFFER_LEN 5u
#define IR_HEX_WORD_TEXT_WIDTH 5u // Four hex digits and one separating space.
#define IR_RECEIVED_HEX_MAX_CHARS 100u

#ifdef IR_RECEIVER_USE_SSD1306
// Keep the display text in static RAM instead of using more stack during capture processing.
static char received_hex[IR_RECEIVED_HEX_MAX_CHARS + 1u];
#endif

#ifndef ABS
	#define ABS(x) ((x) < 0 ? -(x) : (x))
#endif

// Track the timing range for entries in the main capture table.
static u32 max_timing_ticks;
static u32 min_timing_ticks = 0xFFFFFFFFu;
u16 receive_buf[IR_RECEIVER_TIMING_BUFFER_LEN];
u16 receive_buf_idx;

// Hold long timings separately so they do not clutter the data timing table.
static u32 threshold_timings[IR_THRESHOLD_TIMING_BUFFER_LEN];
static u16 threshold_timing_count;

//* PROCESS BUFFER FUNCTION
void irReceiver_processCapture(
	u32 logical_1_ticks, u32 logical_0_ticks, u32 start_threshold_ticks
) {
	//! check for valid length
	if (receive_buf_idx > 0) {
		printf("\n\nState changes count: %d\n", receive_buf_idx);
		printf("Timing range: max %lu ticks, min %lu ticks\n",
			(unsigned long)max_timing_ticks, (unsigned long)min_timing_ticks);
		// Reset the extrema before collecting the next capture.
		max_timing_ticks = 0;
		min_timing_ticks = 0xFFFFFFFF;

		// Print the long timings that were kept out of the main capture table.
		printf("\nLong timings (>= %lu ticks), count: %u\n",
			(unsigned long)start_threshold_ticks, threshold_timing_count);
		for (u16 i = 0; i < threshold_timing_count; i++)
			printf("%lu ", (unsigned long)threshold_timings[i]);
		printf("\n");

		// Clear the long-timing list for the next capture.
		memset(threshold_timings, 0, sizeof(threshold_timings));
		threshold_timing_count = 0;

		//! print the header
		printf("\n%5s %3s | %7s | %3s | %7s | %7s | %7s \n",
				"", "idx", "ticks", "Bit", "Delta_1", "Delta_0", "Delta");

		u16 word = 0x0000;
		u8 data_bit_idx = 0;

		#ifdef IR_RECEIVER_USE_SSD1306
		// Collect decoded words for wrapping across the display pages.
		received_hex[0] = '\0';
		uint16_t hex_length = 0;
		memset(frame_buffer, 0, sizeof(frame_buffer));
		ssd1306_displayPages(0, SSD1306_MAX_PAGE_IDX);
		ssd1306_render_str_line("Received hex:", 0, 0, 1);
		#endif

		for (u16 i = 0; i < receive_buf_idx; i++) {
			// Capture storage uses half-ticks to fit the timing buffer in RAM.
			u32 timing_ticks = (u32)receive_buf[i] * 2u;
			u32 delta_1 = (logical_1_ticks > timing_ticks)
							? logical_1_ticks - timing_ticks
							: timing_ticks - logical_1_ticks;
			u32 delta_0 = (logical_0_ticks > timing_ticks)
							? logical_0_ticks - timing_ticks
							: timing_ticks - logical_0_ticks;
			u32 delta_diff = delta_1 > delta_0 ? delta_1 - delta_0
												: delta_0 - delta_1;
			int bit = delta_1 < delta_0;

			// NEC data is encoded by the space after each mark; marks are ignored.
			// Display '-' for the carrier-burst mark; '.' or '1' labels the data space.
			const char *bitStr = (i & 1u) ? (bit ? "1" : ".") : "-";
			const char *maxStr = (timing_ticks == max_timing_ticks) ? "(max)" :
							(timing_ticks == min_timing_ticks) ? "(min)" : "";

			//! print out the values
			printf("%5s %3d | %7lu | %3s | %7lu | %7lu | %7lu \n",
				maxStr, i, (unsigned long)timing_ticks, bitStr,
				(unsigned long)delta_1, (unsigned long)delta_0,
				(unsigned long)delta_diff);

			//! Assemble each word from 16 spaces, one space per NEC data bit.
			if (i & 1u) {
				u8 bit_pos = 15u - (data_bit_idx & 0x0Fu);
				if (bit) word |= 1u << bit_pos;
				data_bit_idx++;
				if ((data_bit_idx & 0x0Fu) == 0) {
					#ifdef IR_RECEIVER_USE_SSD1306
					// Keep complete words only, leaving room for the string terminator.
					if (hex_length + IR_HEX_WORD_TEXT_WIDTH <= IR_RECEIVED_HEX_MAX_CHARS) {
						if (hex_length) received_hex[hex_length++] = ' ';
						ssd1306_word_to_hex(word, received_hex + hex_length);
						hex_length += HEX_WORD_LEN;
					}
					if (hex_length <= IR_RECEIVED_HEX_MAX_CHARS) {
						received_hex[hex_length] = '\0';
					}
					#endif

					printf("0x%04X ", word);
					word = 0x0000;
				}
			}

			// separator
			if (i % 8 == 7) printf("\n");
		}

		printf("\r\n");
		#ifdef IR_RECEIVER_USE_SSD1306
		// Wrap at spaces only when the decoded text exceeds a page's width.
		ssd1306_render_wrapped_str(received_hex, 1, 0, 1, 1);
		ssd1306_displayPages(0, SSD1306_MAX_PAGE_IDX);
		#endif
	}

	//! Reset values
	// Reset the extrema for the next capture.
	max_timing_ticks = 0;
	min_timing_ticks = 0xFFFFFFFF;
	memset(receive_buf, 0, sizeof(receive_buf));
	receive_buf_idx = 0;
	// Clear any saved long timings, including captures with no ordinary entries.
	memset(threshold_timings, 0, sizeof(threshold_timings));
	threshold_timing_count = 0;
}

benchmark_t cycle;

int main() {
	SystemInit();
	systick_init();			//! REQUIRED for millis()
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
	// Show that the display is ready before an IR message arrives.
	ssd1306_render_str_line("Waiting for IR", 0, 0, 1);
	ssd1306_displayPages(0, SSD1306_MAX_PAGE_IDX);
	#endif

	printf("\r\nIR Receiver Test.\r\n");

	IR_Receiver_t receiver = {
		.pin = IR_RECEIVER_PIN,
		.logical_1_ticks = IR_NEC_LOGICAL_1_TICKS,
		.logical_0_ticks = IR_NEC_LOGICAL_0_TICKS,
		.start_signal_threshold_ticks = IR_NEC_START_SIGNAL_THRESHOLD_TICKS
	};

	fun_irReceiver_gpio_init(&receiver);
	util_benchmark_clear(&cycle);
	receiver.last_edge_ticks = funSysTick32();
	receiver.last_activity_ticks = receiver.last_edge_ticks;

	while (1) {
		if (receiver.pin == -1) continue;
		util_benchmark_begin(&cycle);
		receiver.current_state = funDigitalRead(receiver.pin);
		u32 moment = funSysTick32();

		//! check for state change
		if (receiver.current_state != receiver.prev_state) {
			u32 elapsed = moment - receiver.last_edge_ticks;

			if (threshold_timing_count + 1 < IR_THRESHOLD_TIMING_BUFFER_LEN &&
				elapsed >= receiver.start_signal_threshold_ticks
			) {
				// Save long timings separately from the main data table.
				threshold_timings[threshold_timing_count] = elapsed;
				threshold_timing_count++;
			} else {
				//! STEP 1: Add ordinary timings to the main capture table.
				if (elapsed < receiver.start_signal_threshold_ticks) {
					if (elapsed > max_timing_ticks) max_timing_ticks = elapsed;
				}
				if (elapsed < min_timing_ticks) min_timing_ticks = elapsed;

				//! STEP 2: collect data
				receive_buf[receive_buf_idx] = elapsed / 2u;
				receive_buf_idx++;

				//! prevent overflow
				if (receive_buf_idx >= IR_RECEIVER_TIMING_BUFFER_LEN) {
					printf("Timing buffer full: %d entries\n", receive_buf_idx);

					//! STEP 3: Process Buffer when its full
					irReceiver_processCapture(receiver.logical_1_ticks,
						receiver.logical_0_ticks, receiver.start_signal_threshold_ticks);
					receiver.prev_state = receiver.current_state;
					continue;
				}
			}

			receiver.last_edge_ticks = moment;
			receiver.last_activity_ticks = moment;
		}

		receiver.prev_state = receiver.current_state;
		util_benchmark_update(&cycle);

		//! STEP 4: Timeout handler
		if ((moment - receiver.last_activity_ticks) > IR_RECEIVER_TIMEOUT_TICKS) {
			receiver.last_activity_ticks = moment;

			if (receive_buf_idx > 0 || threshold_timing_count > 0) {
				//! process captured data and report its processing cost
				irReceiver_processCapture(receiver.logical_1_ticks,
					receiver.logical_0_ticks, receiver.start_signal_threshold_ticks);
				util_benchmark_flush(&cycle, "IR receive loop");
			}
		}
	}
}
