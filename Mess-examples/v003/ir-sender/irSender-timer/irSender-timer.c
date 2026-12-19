#include "ch32fun.h"
#include <stdio.h>
#include "../../../../Mess-libs/modules/fun_irSender.h"

#define IR_SENDER_PIN PD0
#define GET_TICKS() funSysTick32()
#define SEND_DUE_MS 4000u
#define REPORT_DUE_MS 1000u
#define IR_TICKS_PER_MILLISECOND (FUNCONF_SYSTEM_CORE_CLOCK / 1000u)

// Change these values to configure the timer-driven NEC timing pattern.
static const ir_config_t ir_config = {
	.leader_mark_us = NEC_LEADER_MARK_US,
	.leader_space_us = NEC_LEADER_SPACE_US,
	.carrier_mark_us = 560u,
	.logical_1_space_us = NEC_LOGICAL_1_US,
	.logical_0_space_us = NEC_LOGICAL_0_US,
};

// Test payload sent repeatedly so it can be checked with an IR receiver.
static const u8 data_out[] = {
	0x00, 0xFF, 0x01, 0xFE, 0x02, 0xFD, 0x03, 0xFC,
	0x04, 0xFB, 0x05, 0xFA, 0x06, 0xF9, 0x07, 0xF8,
	0x08, 0xF7, 0x09, 0xF6, 0x0A, 0xF5, 0x0B, 0xF4,
	0x0C, 0xF3, 0x0D, 0xF2, 0x0E, 0xF1, 0x0F, 0xF0,

	0x00, 0xFF, 0x01, 0xFE, 0x02, 0xFD, 0x03, 0xFC,
	0x04, 0xFB, 0x05, 0xFA, 0x06, 0xF9, 0x07, 0xF8,
	0x08, 0xF7, 0x09, 0xF6, 0x0A, 0xF5, 0x0B, 0xF4,
	0x0C, 0xF3, 0x0D, 0xF2, 0x0E, 0xF1, 0x0F, 0xF2,
};

int main(void) {
	SystemInit();
	funGpioInitAll();

	// TIM1 generates the carrier; the API configures TIM2 to schedule its marks/spaces.
	fun_irSender_init(IR_SENDER_PIN, &ir_config);
	fun_irSender_timer_setup();

	printf("Timer-driven IR sender test.\r\n");
	uint32_t last_send_ticks = GET_TICKS();
	uint32_t report_ticks = last_send_ticks;
	benchmark_t loop_benchmark;
	util_benchmark_clear(&loop_benchmark);

	for (;;) {
		uint32_t now_ticks = GET_TICKS();
		uint8_t timer_idle = timer_state == IR_TIMER_IDLE;
		uint8_t send_due = timer_idle &&
			(now_ticks - last_send_ticks) >= SEND_DUE_MS * IR_TICKS_PER_MILLISECOND;
		uint8_t report_due = timer_idle &&
			(now_ticks - report_ticks) >= REPORT_DUE_MS * IR_TICKS_PER_MILLISECOND;
		util_benchmark_begin(&loop_benchmark);

		// Start a due frame while idle; exclude the status print from its loop timing.
		if (send_due) {
			printf("\nSending NEC data with TIM2 scheduling\r\n");
			util_benchmark_begin(&loop_benchmark); // Exclude serial print time.
			fun_irSender_timer_send(data_out, sizeof(data_out));
			last_send_ticks = GET_TICKS();
		}

		// Measure polling and send scheduling, but not serial reporting time.
		util_benchmark_update(&loop_benchmark);

		// Report only while idle; defer if a frame was started this iteration.
		if (report_due && !send_due) {
			util_benchmark_flush(&loop_benchmark, "Main loop");
			util_benchmark_flush(&timer_benchmark, "TIM2 updates");
			report_ticks = GET_TICKS();
		}
	}
}
