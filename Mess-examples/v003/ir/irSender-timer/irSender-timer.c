#include "ch32fun.h"
#include <stdio.h>
#include "../../../../Mess-libs/modules/systick_irq.h"

// Enable the timer-based sender API and TIM2 interrupt from fun_irSender.h.
#define FUN_IR_SENDER_USE_TIMER
#include "../../../../Mess-libs/modules/fun_irSender.h"
#include "../../../../Mess-libs/modules/fun_utilities.h"

#define IR_SENDER_PIN PD0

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
	0x00, 0xFF, 0xAA, 0x11, 0x22, 0x33, 0x44, 0x55,
	0x66, 0x77, 0x88, 0x99, 0xAA, 0xBB, 0xCC, 0xDD
};

int main(void) {
	SystemInit();
	systick_init();
	funGpioInitAll();

	// TIM1 generates the carrier; the API configures TIM2 to schedule its marks/spaces.
	fun_irSender_init(IR_SENDER_PIN);
	fun_irSender_timer_setup(&ir_config);

	printf("Timer-driven IR sender test.\r\n");
	uint32_t last_send_ms = millis();
	uint32_t report_ms = last_send_ms;
	benchmark_t loop_benchmark;
	util_benchmark_clear(&loop_benchmark);

	for (;;) {
		uint32_t now_ms = millis();
		uint8_t timer_idle = timer_state == IR_TIMER_IDLE;
		uint8_t send_due = timer_idle && (now_ms - last_send_ms) >= 4000u;
		uint8_t report_due = timer_idle && (now_ms - report_ms) >= 1000u;
		util_benchmark_begin(&loop_benchmark);

		// Start a due frame while idle; exclude the status print from its loop timing.
		if (send_due) {
			printf("\nSending NEC data with TIM2 scheduling\r\n");
			util_benchmark_begin(&loop_benchmark); // Exclude serial print time.
			fun_irSender_timer_send(data_out, sizeof(data_out));
			last_send_ms = millis();
		}

		// Measure polling and send scheduling, but not serial reporting time.
		util_benchmark_update(&loop_benchmark);

		// Report only while idle; defer if a frame was started this iteration.
		if (report_due && !send_due) {
			util_benchmark_flush(&loop_benchmark, "Main loop");
			util_benchmark_flush(&timer_benchmark, "TIM2 updates");
			report_ms = millis();
		}
	}
}
