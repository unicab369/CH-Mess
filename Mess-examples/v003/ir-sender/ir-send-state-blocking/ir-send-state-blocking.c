#include "ch32fun.h"
#include <stdio.h>
#include "../../../../Mess-libs/modules/fun_utilities.h"

#define IR_SENDER_PIN PD0
#define GET_TICKS() funSysTick32()
#define IR_TICKS_PER_MICROSECOND (FUNCONF_SYSTEM_CORE_CLOCK / 1000000u)

#define NEC_LOGICAL_1_US 1600u
#define NEC_LOGICAL_0_US 560u
#define NEC_LEADER_MARK_US 9000u
#define NEC_LEADER_SPACE_US 4500u

typedef struct {
	u16 leader_mark_us;
	u16 leader_space_us;
	u16 carrier_mark_us;
	u16 logical_0_space_us;
	u16 logical_1_space_us;
} ir_config_t;

static ir_config_t sender_config;

// Comment this out to use the custom NfS timings instead of NEC.
#define USE_NEC_PROTOCOL

// At 48 MHz, one microsecond is 48 ticks and one millisecond is 48,000 ticks.
static const u8 data_out[] = {
	0x00, 0xFF, 0xAA, 0x11, 0x22, 0x33, 0x44, 0x55,
	0x66, 0x77, 0x88, 0x99, 0xAA, 0xBB, 0xCC, 0xDD
};
static const u16 blocking_total_bits = sizeof(data_out) * 8u;

typedef enum {
	IR_LEADER_START,
	IR_LEADER_BURST,
	IR_LEADER_SPACE,
	IR_DATA_PULSE,
	IR_IDLE
} ir_state_t;

// NOTE: irSender_blocking has been tested and it was not very reliable for me
// Seems like it takes a few cycles until the correct data is sent, tested with 16 bytes of data
static ir_state_t blocking_state = IR_IDLE;
static u32 blocking_time_ref;
static u16 blocking_bit_idx;

static void ir_pwm_init(int pin, const ir_config_t *config) {
	if (!config || !config->leader_mark_us || !config->leader_space_us ||
		!config->carrier_mark_us || !config->logical_1_space_us ||
		!config->logical_0_space_us
	) return;
	sender_config = *config;

	funPinMode(pin, GPIO_Speed_10MHz | GPIO_CNF_OUT_PP_AF);

	// Enable TIM1
	RCC->APB2PCENR |= RCC_APB2Periph_TIM1;
	// Reset TIM1 to init all regs
	RCC->APB2PRSTR |= RCC_APB2Periph_TIM1;
	RCC->APB2PRSTR &= ~RCC_APB2Periph_TIM1;

	// PWM settings
	TIM1->PSC = 0x0000;			// Prescaler
	TIM1->ATRLR = 1263;			// PWM period: 48Mhz/38kHz = 1263
	TIM1->CH1CVR = 632;			// PWM duty cycle: 50% = 1263/2
	TIM1->SWEVGR |= TIM_UG;		// Reload immediately

	// CH1 Mode is output, PWM1 (CC1S = 00, OC1M = 110)
	TIM1->CHCTLR1 |= TIM_OC1M_2 | TIM_OC1M_1;
	TIM1->BDTR |= TIM_MOE;		// Enable TIM1 outputs
	TIM1->CTLR1 |= TIM_CEN;		// Enable TIM1
	// Set complementary channel polarity for the IR output.
	TIM1->CCER |= TIM_CC1NP;
	// Keep the carrier off until a mark is explicitly requested.
	TIM1->CCER &= ~TIM_CC1NE;
}

int main() {
	SystemInit();
	Delay_Ms(100);
	funGpioInitAll();

	#ifdef USE_NEC_PROTOCOL
	static const ir_config_t ir_config = {
		.leader_mark_us = NEC_LEADER_MARK_US,
		.leader_space_us = NEC_LEADER_SPACE_US,
		.carrier_mark_us = NEC_LOGICAL_0_US,
		.logical_1_space_us = NEC_LOGICAL_1_US,
		.logical_0_space_us = NEC_LOGICAL_0_US,
	};
	#else
	static const ir_config_t ir_config = {
		.leader_mark_us = 2500,
		.leader_space_us = 2500,
		.carrier_mark_us = 300,
		.logical_1_space_us = 550,
		.logical_0_space_us = 300,
	};
	#endif // USE_NEC_PROTOCOL

	printf("\r\nIR Sender State Blocking Test\r\n");
	ir_pwm_init(IR_SENDER_PIN, &ir_config);

	u32 moment_ticks = GET_TICKS();
	u32 report_ticks = moment_ticks;
	benchmark_t task_benchmark;
	util_benchmark_clear(&task_benchmark);

	while(1) {
		util_benchmark_begin(&task_benchmark);
		// NEC TRANSMIT ASYNC.
		// NOTE: Only works with PWM
		if (blocking_state != IR_IDLE && sender_config.leader_mark_us) {
			u32 elapsed_ticks = GET_TICKS() - blocking_time_ref;

			switch (blocking_state) {
				case IR_DATA_PULSE:
					//! STEP 4: send the bit
					if (blocking_bit_idx < blocking_total_bits) {
						u8 value = data_out[blocking_bit_idx >> 3];
						// printf("%02X ", value);

						u8 bit = (value >> (7u - (blocking_bit_idx & 7u))) & 1u;
						blocking_bit_idx++;

						//! NEC protocol uses the PWM's OFF state spacing for LOGICAL value
						if (sender_config.logical_1_space_us == NEC_LOGICAL_1_US) {
							TIM1->CCER |= TIM_CC1NE; // Enable the IR carrier.
							Delay_Us(sender_config.carrier_mark_us);
							TIM1->CCER &= ~TIM_CC1NE; // Disable the IR carrier.
						}
						//! Custom protocol uses any of the PWM states for LOGICAL value
						else {
							if (blocking_bit_idx & 1u) {
								TIM1->CCER |= TIM_CC1NE; // Enable the IR carrier.
							} else {
								TIM1->CCER &= ~TIM_CC1NE; // Disable the IR carrier.
							}
						}

						//! ORDER DOES MATTER. requires a fresh tick reference because carrier pulse is blocking
						blocking_time_ref = GET_TICKS();
						// Bypass for STEP 4 - use for debugging only
						Delay_Us(bit ? sender_config.logical_1_space_us : sender_config.logical_0_space_us);
					} else {
						//! STEP 5: DONE - terminating signal
						TIM1->CCER |= TIM_CC1NE; // Enable the IR carrier.
						Delay_Us(sender_config.carrier_mark_us);
						TIM1->CCER &= ~TIM_CC1NE; // Disable the IR carrier.
						blocking_state = IR_IDLE;
					}
					break;

				case IR_LEADER_START:
					//! STEP 1: Begin the leader bust
					TIM1->CCER |= TIM_CC1NE; // Enable the IR carrier.
					blocking_state = IR_LEADER_BURST;
					blocking_time_ref = GET_TICKS();
					break;

				case IR_LEADER_BURST:
					//! STEP 2: Run the leader bust - 9000us (for NEC)
					if (elapsed_ticks > sender_config.leader_mark_us * IR_TICKS_PER_MICROSECOND) {
						TIM1->CCER &= ~TIM_CC1NE; // Disable the IR carrier.
						blocking_state = IR_LEADER_SPACE;
						blocking_time_ref = GET_TICKS();
					}
					break;

				case IR_LEADER_SPACE:
					//! STEP 3: wait for start_pulse space - 4500us (for NEC)
					if (elapsed_ticks > sender_config.leader_space_us * IR_TICKS_PER_MICROSECOND) {
						blocking_state = IR_DATA_PULSE;
						blocking_time_ref = GET_TICKS();
					}
					break;

				case IR_IDLE:
				default:
					break;
			}
		}
		util_benchmark_update(&task_benchmark);

		// Report task-call count and tick timing once per second.
		u32 now_ticks = GET_TICKS();
		if ((now_ticks - report_ticks) >= FUNCONF_SYSTEM_CORE_CLOCK) {
			util_benchmark_flush(&task_benchmark, "Blocking task");
			report_ticks = now_ticks;
		}

		if ((now_ticks - moment_ticks) <= 4u * FUNCONF_SYSTEM_CORE_CLOCK) continue;
		printf("\nSending NEC data\n");
		// Initialize the payload and state before the blocking task sends it.
		blocking_bit_idx = 0;
		blocking_state = IR_LEADER_START;
		blocking_time_ref = GET_TICKS();
		moment_ticks = GET_TICKS();
	}
}
