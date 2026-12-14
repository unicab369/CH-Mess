// Debug-focused NEC DMA receiver. Unlike fun_irReceiver_task(), this example
// stores timer timestamps and prints decoded words, using more RAM for capture.
// Use fun_irReceiver_task() for normal applications that only need received bytes.

#include "ch32fun.h"
#include <stdio.h>
#include <string.h>
#include "../../../../Mess-libs/modules/systick_irq.h"
#include "../../../../Mess-libs/modules/fun_utilities.h"

#define IR_RECEIVER_PIN PD2

// Comment this out to receive the custom half-width logical spaces.
// #define USE_NEC_PROTOCOL

// Comment this out to disable SSD1306 output.
#define IR_RECEIVER_USE_SSD1306

// 40 sender pairs are 80 bytes, stored as 40 16-bit words by this receiver.
// #define IR_NEC_BUFFER_WORDS 40
#define IR_NEC_BUFFER_WORDS 64

// 10 ms timeout
#define IR_DECODE_TIMEOUT_TICKS (10000u * SYSTICK_ONE_MICROSECOND)


// NEC timing is specified in microseconds; the thresholds below convert to TIM1 capture ticks.
// NEC signal timing (mark = carrier on, space = carrier off):
// Leader: |--- 9000 us mark ---|--- 4500 us space ---|
// Bit 0:  | 560 us mark | 560 us space |
// Bit 1:  | 560 us mark |------ 1690 us space ------|

// TIM1 captures rising edges, so each data interval includes a 560 us mark:
// The timer divides by PSC + 1: 0x00DF + 1 = 224.
// At 48 MHz, TIM1 ticks at 48,000,000 / 224 = 214,285.7 Hz.
// One tick is 1,000,000 / 214,285.7 = about 4.67 us.
#define IR_TIM1_PRESCALER 0x00DFu
// TIM1 capture ticks per second, using the configured prescaler value.
#define IR_TIM1_TICK_HZ (FUNCONF_SYSTEM_CORE_CLOCK / (IR_TIM1_PRESCALER + 1u))

#ifdef USE_NEC_PROTOCOL
	// NEC intervals are about 1120 us for 0 and 2250 us for 1; use a 1400 us cutoff.
	#define IR_LOGICAL_1_THRESHOLD_TICKS (1400u * IR_TIM1_TICK_HZ / 1000000u)
	// The NEC leader interval is longer than 4000 us.
	#define IR_START_THRESHOLD_TICKS (4000u * IR_TIM1_TICK_HZ / 1000000u)
#else
	// Cutoff equation: carrier_mark_us + (logical_1_space_us + logical_0_space_us) / 2.
	// Example: 400 + (800 + 400) / 2 = 1000 us.
	// Captured square-wave intervals (marks carry the IR signal; spaces do not):
	// 0: |=========|_________|
	//       400us	+  400us  = 800us
	// 1: |=========|___________________|
	//       400us  +      800us        = 1200 us
	#define IR_LOGICAL_1_THRESHOLD_TICKS (430 * IR_TIM1_TICK_HZ / 1000000u)
	// The custom protocol keeps the NEC leader interval.
	#define IR_START_THRESHOLD_TICKS (900 * IR_TIM1_TICK_HZ / 1000000u)
#endif // USE_NEC_PROTOCOL

// 300 + (800+300)/2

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


typedef enum {
	IR_RX_WAITING,
	IR_RX_START, // Skip the first capture because it has no previous timestamp.
	IR_RX_RECEIVING,
} ir_receiver_state_t;

// DMA receiver state and decoded data buffer.
static ir_receiver_state_t ir_state = IR_RX_START;
static u16 ir_buffer[IR_NEC_BUFFER_WORDS];
static u32 ir_bits_processed;
static u32 ir_last_event_ticks;
static u16 ir_last_capture_ticks;
static int16_t ir_counter_idx;

// TIM2_CH1 -> PD2 -> DMA1_CH2
#define IR_DMA_IN	DMA1_Channel2

//! For generating the mask/modulus, this must be a power of 2 size.
#define IR_MAX_PULSES 128
uint16_t ir_ticks_buff[IR_MAX_PULSES];

void ir_dma_init(void) {
	ir_counter_idx = 0;
	ir_state = IR_RX_START;

	// Enable GPIOs
	RCC->APB2PCENR |= RCC_APB2Periph_TIM1 | RCC_APB2Periph_AFIO;
	RCC->AHBPCENR |= RCC_AHBPeriph_DMA1;

	//# TIM1_TRIG/TIM1_COM/TIM1_CH4
	IR_DMA_IN->MADDR = (uint32_t)ir_ticks_buff;
	IR_DMA_IN->PADDR = (uint32_t)&TIM1->CH1CVR; // Input
	IR_DMA_IN->CFGR = 	0					|	// PERIPHERAL to MEMORY
	    				0					|	// Low priority.
	   	 				DMA_CFGR1_MSIZE_0	|	// 16-bit memory
	   	 				DMA_CFGR1_PSIZE_0	|	// 16-bit peripheral
	   	 				DMA_CFGR1_MINC		|	// Increase memory.
	   	 				DMA_CFGR1_CIRC		|	// Circular mode.
	   	 				0					|	// NO Half-trigger
	   	 				0					|	// NO Whole-trigger
	   	 				DMA_CFGR1_EN;			// Enable
	IR_DMA_IN->CNTR = IR_MAX_PULSES;

	// TIM1 counts continuously as a stopwatch for the IR input.
	// Each configured input edge copies the current count into CH1CVR.
	// DMA stores those captured counts in ir_ticks_buff without CPU polling.
	// The main loop subtracts consecutive counts to measure each signal interval.
	TIM1->PSC = IR_TIM1_PRESCALER;		// set TIM1 clock prescaler divider (Massive prescaler)
	TIM1->ATRLR = 65535;				// set PWM total cycle width
	//# Tim 1 input / capture (CC1S = 01)
	TIM1->CHCTLR1 = TIM_CC1S_0;
	//# Add here CC1P to switch from UP->GOING to DOWN->GOING log times.
	TIM1->CCER = TIM_CC1E; 	// | TIM_CC1P;
	//# initialize counter
	TIM1->SWEVGR = TIM_UG;

	//# Enable TIM1
	TIM1->CTLR1 = TIM_ARPE | TIM_CEN;
	TIM1->DMAINTENR = TIM_CC1DE; // Request DMA only for captured IR input edges.
}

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
		ssd1306_render_str_line("Waiting for IR", 0, 0, 1);
		ssd1306_displayPages(0, SSD1306_MAX_PAGE_IDX);
		#endif // IR_RECEIVER_USE_SSD1306

	printf("IRReceiver DMA init\n");
	funPinMode(IR_RECEIVER_PIN, GPIO_CFGLR_IN_PUPD);
	funDigitalWrite(IR_RECEIVER_PIN, 1);

	ir_dma_init();
	benchmark_t loop_benchmark;
	util_benchmark_clear(&loop_benchmark);
	u32 report_ms = millis();

	while(1) {
		util_benchmark_begin(&loop_benchmark);
		u32 moment = funSysTick32();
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

		if (millis() - report_ms >= 1000u) {
			util_benchmark_flush(&loop_benchmark, "IR DMA loop");
			report_ms = millis();
		}
	}
}
