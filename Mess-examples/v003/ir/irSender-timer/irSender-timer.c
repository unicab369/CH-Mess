#include "ch32fun.h"
#include <stdio.h>
#include "../../../../Mess-libs/modules/systick_irq.h"
#include "../../../../Mess-libs/modules/fun_irSender.h"
#include "../../../../Mess-libs/modules/fun_utilities.h"

#define IR_SENDER_PIN PD0
#define IR_TIMER_TICK_HZ 1000000u

typedef struct {
	u16 leader_mark_us;       // Carrier burst at the start of the frame.
	u16 leader_space_us;      // Quiet interval after the leader burst.
	u16 carrier_mark_us;      // Carrier burst before each data bit.
	u16 logical_1_space_us;   // Quiet interval representing a data bit 1.
	u16 logical_0_space_us;   // Quiet interval representing a data bit 0.
} ir_timer_config_t;

// Change these values to configure the timing pattern sent by this example.
static const ir_timer_config_t ir_config = {
	.leader_mark_us = NEC_LEADER_MARK_US,
	.leader_space_us = NEC_LEADER_SPACE_US,
	.carrier_mark_us = 560u,
	.logical_1_space_us = NEC_LOGICAL_1_US,
	.logical_0_space_us = NEC_LOGICAL_0_US,
};

// Each state is one timed part of the NEC frame; TIM2 advances between states.
typedef enum {
	IR_TIMER_IDLE,         // No frame is being sent.
	IR_TIMER_LEADER_MARK,  // Initial 9 ms carrier burst.
	IR_TIMER_LEADER_SPACE, // 4.5 ms pause after the leader burst.
	IR_TIMER_DATA_MARK,    // 560 us carrier burst before a data bit.
	IR_TIMER_DATA_SPACE,   // Bit-dependent pause: 560 us for 0, 1600 us for 1.
	IR_TIMER_FINAL_MARK,   // Final 560 us carrier burst after the last bit.
} ir_timer_state_t;

// These values are shared with the TIM2 interrupt handler, so mark them volatile.
static volatile ir_timer_state_t timer_state = IR_TIMER_IDLE;
static const u8 * volatile timer_data;
static volatile u16 timer_total_bits;
static volatile u16 timer_bit_index;
static volatile benchmark_t timer_irq_benchmark;

// Test payload sent repeatedly so it can be checked with an IR receiver.
static const u8 data_out[] = {
	0x00, 0xFF, 0xAA, 0x11, 0x22, 0x33, 0x44, 0x55,
	0x66, 0x77, 0x88, 0x99, 0xAA, 0xBB, 0xCC, 0xDD
};

// Set the next frame state and load its duration into TIM2 (one tick per microsecond).
static void ir_timer_schedule_state(u16 duration_us, ir_timer_state_t next_state) {
	timer_state = next_state;
	TIM2->ATRLR = duration_us; // No -1: interval is one 1 us timer tick longer.
	TIM2->CNT = 0;
}

// TIM2 calls this at the end of each scheduled mark or space.
void TIM2_IRQHandler(void) __attribute__((interrupt));
void TIM2_IRQHandler(void) {
	if (!(TIM2->INTFR & TIM_UIF)) return;
	util_benchmark_begin(&timer_irq_benchmark);
	// Clear the update flag before scheduling the following frame interval.
	TIM2->INTFR = (uint16_t)~TIM_UIF;

	switch (timer_state) {
		case IR_TIMER_LEADER_MARK:
			// Turn off the carrier for the leader space.
			TIM1->CCER &= ~TIM_CC1NE;
			ir_timer_schedule_state(ir_config.leader_space_us, IR_TIMER_LEADER_SPACE);
			break;

		case IR_TIMER_LEADER_SPACE:
			// NEC sends each byte most-significant bit first.
			// Start the carrier for the first data mark.
			TIM1->CCER |= TIM_CC1NE;
			ir_timer_schedule_state(ir_config.carrier_mark_us, IR_TIMER_DATA_MARK);
			break;

		case IR_TIMER_DATA_MARK: {
			// Turn off the carrier while the current bit's space is timed.
			TIM1->CCER &= ~TIM_CC1NE;
			// Select the current byte and its MSB-first bit from the payload.
			u8 byte = timer_data[timer_bit_index >> 3];
			u8 bit = (byte >> (7u - (timer_bit_index & 7u))) & 1u;
			u16 space_us = bit ? ir_config.logical_1_space_us : ir_config.logical_0_space_us;
			ir_timer_schedule_state(space_us, IR_TIMER_DATA_SPACE);
			break;
		}

		case IR_TIMER_DATA_SPACE:
			timer_bit_index++;
			// After this mark, either send the next bit or finish the frame.
			ir_timer_state_t next_state = (timer_bit_index < timer_total_bits)
										? IR_TIMER_DATA_MARK : IR_TIMER_FINAL_MARK;
			TIM1->CCER |= TIM_CC1NE;
			ir_timer_schedule_state(ir_config.carrier_mark_us, next_state);
			break;

		case IR_TIMER_FINAL_MARK:
			// End the frame by turning off the final carrier mark.
			TIM1->CCER &= ~TIM_CC1NE;
			TIM2->CTLR1 &= ~TIM_CEN;
			timer_state = IR_TIMER_IDLE;
			break;

		case IR_TIMER_IDLE:
		default:
			// Keep the output off if the state is idle or invalid.
			TIM1->CCER &= ~TIM_CC1NE;
			TIM2->CTLR1 &= ~TIM_CEN;
			timer_state = IR_TIMER_IDLE;
			break;
	}

	// Record this timer interrupt's elapsed core ticks.
	util_benchmark_update(&timer_irq_benchmark);
}

static void ir_timer_setup(void) {
	// Enable and reset TIM2 before configuring its clock and interrupt.
	RCC->APB1PCENR |= RCC_APB1Periph_TIM2;
	RCC->APB1PRSTR |= RCC_APB1Periph_TIM2;
	RCC->APB1PRSTR &= ~RCC_APB1Periph_TIM2;

	// Divide the peripheral clock to one tick per microsecond.
	TIM2->PSC = (FUNCONF_SYSTEM_CORE_CLOCK / IR_TIMER_TICK_HZ) - 1u;
	TIM2->ATRLR = ir_config.carrier_mark_us - 1u;
	// Interrupt on each update; the handler chooses the next NEC interval.
	TIM2->DMAINTENR = TIM_UIE;
	TIM2->SWEVGR = TIM_UG;
	TIM2->INTFR = (uint16_t)~TIM_UIF;
	TIM2->CTLR1 = 0;
	// Enable the IRQ now; the timer itself starts when a frame is sent.
	NVIC_EnableIRQ(TIM2_IRQn);
}

// Save the payload and start the 9 ms leader mark; no delay loop blocks main.
static void ir_timer_send(const u8 *data, u16 length) {
	if (!data || !length || timer_state != IR_TIMER_IDLE) return;

	timer_data = data;
	timer_total_bits = length * 8u;
	timer_bit_index = 0;
	// Begin the leader mark by enabling TIM1's carrier output.
	TIM1->CCER |= TIM_CC1NE;
	ir_timer_schedule_state(ir_config.leader_mark_us, IR_TIMER_LEADER_MARK);
	// Start TIM2 after its first interval and state are ready.
	TIM2->CTLR1 |= TIM_CEN;
}

int main(void) {
	SystemInit();
	systick_init();
	funGpioInitAll();

	util_benchmark_clear(&timer_irq_benchmark);
	// TIM1 creates the carrier; TIM2 controls when that carrier is enabled.
	fun_irSender_init(IR_SENDER_PIN);
	ir_timer_setup();

	printf("Timer-driven IR sender test.\r\n");
	uint32_t last_send_ms = millis();
	uint32_t report_ms = last_send_ms;
	benchmark_t loop_benchmark;
	util_benchmark_clear(&loop_benchmark);

	for (;;) {
		uint32_t now_ms = millis();
		uint8_t timer_idle = (timer_state == IR_TIMER_IDLE);
		uint8_t send_due = timer_idle && (now_ms - last_send_ms) >= 4000u;
		uint8_t report_due = timer_idle && (now_ms - report_ms) >= 1000u;
		util_benchmark_begin(&loop_benchmark);

		// Start a due frame while idle; exclude the status print from its loop timing.
		if (send_due) {
			printf("\nSending NEC data with TIM2 scheduling\r\n");
			util_benchmark_begin(&loop_benchmark); // Exclude serial print time.
			ir_timer_send(data_out, sizeof(data_out));
			last_send_ms = millis();
		}

		// Measure polling and send scheduling
		util_benchmark_update(&loop_benchmark);

		// Report only when idle, and defer if a frame was started this iteration.
		if (report_due && !send_due) {
			util_benchmark_flush(&loop_benchmark, "Main loop");
			util_benchmark_flush(&timer_irq_benchmark, "TIM2 updates");
			report_ms = millis();
		}
	}
}
