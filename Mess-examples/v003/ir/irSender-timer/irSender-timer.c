#include "ch32fun.h"
#include <stdio.h>
#include "../../../../Mess-libs/modules/systick_irq.h"
#include "../../../../Mess-libs/modules/fun_irSender.h"

#define IR_SENDER_PIN PD0
#define IR_TIMER_TICK_HZ 1000000u
#define IR_CARRIER_MARK_US 560u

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
static volatile u32 timer_irq_count;
static volatile u32 timer_irq_total_ticks;
static volatile u32 timer_irq_min_ticks = UINT32_MAX;
static volatile u32 timer_irq_max_ticks;

// Test payload sent repeatedly so it can be checked with an IR receiver.
static const u8 data_out[] = {
	0x00, 0xFF, 0xAA, 0x11, 0x22, 0x33, 0x44, 0x55,
	0x66, 0x77, 0x88, 0x99, 0xAA, 0xBB, 0xCC, 0xDD
};

// Set the next frame state and load its duration into TIM2 (one tick per microsecond).
static inline void ir_timer_schedule_state(u16 duration_us, ir_timer_state_t next_state) {
	timer_state = next_state;
	TIM2->ATRLR = duration_us; // No -1: interval is one 1 us timer tick longer.
	TIM2->CNT = 0;
}

// TIM2 calls this at the end of each scheduled mark or space.
void TIM2_IRQHandler(void) __attribute__((interrupt));
void TIM2_IRQHandler(void) {
	if (!(TIM2->INTFR & TIM_UIF)) return;
	u32 irq_start_ticks = SysTick->CNT;
	// Clear the update flag before scheduling the following frame interval.
	TIM2->INTFR = (uint16_t)~TIM_UIF;

	switch (timer_state) {
		case IR_TIMER_LEADER_MARK:
			// Turn off the carrier for the leader space.
			TIM1->CCER &= ~TIM_CC1NE;
			ir_timer_schedule_state(NEC_LEADER_SPACE_US, IR_TIMER_LEADER_SPACE);
			break;

		case IR_TIMER_LEADER_SPACE:
			// NEC sends each byte most-significant bit first.
			// Start the carrier for the first data mark.
			TIM1->CCER |= TIM_CC1NE;
			ir_timer_schedule_state(IR_CARRIER_MARK_US, IR_TIMER_DATA_MARK);
			break;

		case IR_TIMER_DATA_MARK: {
			// Turn off the carrier while the current bit's space is timed.
			TIM1->CCER &= ~TIM_CC1NE;
			// Select the current byte and its MSB-first bit from the payload.
			u8 byte = timer_data[timer_bit_index >> 3];
			u8 bit = (byte >> (7u - (timer_bit_index & 7u))) & 1u;
			u16 space_us = bit ? NEC_LOGICAL_1_US : NEC_LOGICAL_0_US;
			ir_timer_schedule_state(space_us, IR_TIMER_DATA_SPACE);
			break;
		}

		case IR_TIMER_DATA_SPACE:
			timer_bit_index++;
			// After this mark, either send the next bit or finish the frame.
			ir_timer_state_t next_state = (timer_bit_index < timer_total_bits)
										? IR_TIMER_DATA_MARK : IR_TIMER_FINAL_MARK;
			TIM1->CCER |= TIM_CC1NE;
			ir_timer_schedule_state(IR_CARRIER_MARK_US, next_state);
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

	// Measure the handler body in core clock ticks.
	u32 irq_ticks = SysTick->CNT - irq_start_ticks;
	timer_irq_count++;
	timer_irq_total_ticks += irq_ticks;
	if (irq_ticks < timer_irq_min_ticks) timer_irq_min_ticks = irq_ticks;
	if (irq_ticks > timer_irq_max_ticks) timer_irq_max_ticks = irq_ticks;
}

static void ir_timer_setup(void) {
	// Enable and reset TIM2 before configuring its clock and interrupt.
	RCC->APB1PCENR |= RCC_APB1Periph_TIM2;
	RCC->APB1PRSTR |= RCC_APB1Periph_TIM2;
	RCC->APB1PRSTR &= ~RCC_APB1Periph_TIM2;

	// Divide the peripheral clock to one tick per microsecond.
	TIM2->PSC = (FUNCONF_SYSTEM_CORE_CLOCK / IR_TIMER_TICK_HZ) - 1u;
	TIM2->ATRLR = IR_CARRIER_MARK_US - 1u;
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
	ir_timer_schedule_state(NEC_LEADER_MARK_US, IR_TIMER_LEADER_MARK);
	// Start TIM2 after its first interval and state are ready.
	TIM2->CTLR1 |= TIM_CEN;
}

int main(void) {
	SystemInit();
	systick_init();
	funGpioInitAll();
	// TIM1 creates the carrier; TIM2 controls when that carrier is enabled.
	fun_irSender_init(IR_SENDER_PIN);
	// Start with the IR carrier disabled until a frame begins.
	TIM1->CCER &= ~TIM_CC1NE;
	ir_timer_setup();

	printf("Timer-driven IR sender test.\r\n");
	uint32_t last_send_ms = millis();
	uint32_t report_ms = last_send_ms;
	uint32_t loop_count = 0;
	uint32_t min_loop_ticks = UINT32_MAX;
	uint32_t max_loop_ticks = 0;
	uint32_t total_loop_ticks = 0;

	for (;;) {
		u32 loop_start_ticks = SysTick->CNT;
		uint32_t now_ms = millis();
		uint8_t timer_idle = (timer_state == IR_TIMER_IDLE);
		uint8_t send_due = timer_idle && (now_ms - last_send_ms) >= 4000u;
		uint8_t report_due = timer_idle && (now_ms - report_ms) >= 1000u;

		// Start a due frame while idle; exclude the status print from its loop timing.
		if (send_due) {
			loop_start_ticks = SysTick->CNT;
			ir_timer_send(data_out, sizeof(data_out));
			last_send_ms = millis();
		}

		// Measure polling and send scheduling, but not serial reporting time.
		u32 loop_ticks = SysTick->CNT - loop_start_ticks;
		if (loop_ticks < min_loop_ticks) min_loop_ticks = loop_ticks;
		if (loop_ticks > max_loop_ticks) max_loop_ticks = loop_ticks;
		total_loop_ticks += loop_ticks;
		loop_count++;

		// Report only when idle, and defer if a frame was started this iteration.
		if (report_due && !send_due) {
			printf("\nMain loop: %lu cycles, \tavg | min | max ticks: %lu | %lu | %lu\r\n",
				(unsigned long)loop_count,
				(unsigned long)(total_loop_ticks / loop_count),
				(unsigned long)min_loop_ticks,
				(unsigned long)max_loop_ticks);
			printf("TIM2 updates: %lu, \t\tavg | min | max ticks: %lu | %lu | %lu\r\n",
				(unsigned long)timer_irq_count,
				(unsigned long)(timer_irq_count ? timer_irq_total_ticks / timer_irq_count : 0u),
				(unsigned long)(timer_irq_count ? timer_irq_min_ticks : 0u),
				(unsigned long)timer_irq_max_ticks);

			timer_irq_count = 0;
			timer_irq_total_ticks = 0;
			timer_irq_min_ticks = UINT32_MAX;
			timer_irq_max_ticks = 0;
			report_ms = millis();
			loop_count = 0;
			min_loop_ticks = UINT32_MAX;
			max_loop_ticks = 0;
			total_loop_ticks = 0;
		}
	}
}
