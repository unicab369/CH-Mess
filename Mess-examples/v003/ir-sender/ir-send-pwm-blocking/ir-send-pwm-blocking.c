#include "ch32fun.h"
#include <stdio.h>

#define IR_SENDER_PIN PD0
#define GET_TICKS() funSysTick32()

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

// Uncomment to use custom logical spaces instead of NEC timings.
#define USE_NEC_PROTOCOL

#ifdef USE_NEC_PROTOCOL
	static const ir_config_t ir_config = {
		.leader_mark_us = NEC_LEADER_MARK_US,
		.leader_space_us = NEC_LEADER_SPACE_US,
		.carrier_mark_us = NEC_LOGICAL_0_US,
		.logical_0_space_us = NEC_LOGICAL_0_US,
		.logical_1_space_us = NEC_LOGICAL_1_US,
	};
#else
	static const ir_config_t ir_config = {
		.leader_mark_us = 2000,
		.leader_space_us = 2000,
		.carrier_mark_us = 360,
		.logical_0_space_us = 360,
		.logical_1_space_us = 500,
	};
#endif // USE_NEC_PROTOCOL

// static u8 data_out[] = { 0x00, 0xFF, 0xAA, 0x11 };
// Forty pairs: the first byte counts up from 0x00 while the second counts down from 0xFF.
static u8 data_out[] = {
	0x00, 0xFF, 0x01, 0xFE, 0x02, 0xFD, 0x03, 0xFC,
	0x04, 0xFB, 0x05, 0xFA, 0x06, 0xF9, 0x07, 0xF8,
	0x08, 0xF7, 0x09, 0xF6, 0x0A, 0xF5, 0x0B, 0xF4,
	0x0C, 0xF3, 0x0D, 0xF2, 0x0E, 0xF1, 0x0F, 0xF0,

	0x00, 0xFF, 0x01, 0xFE, 0x02, 0xFD, 0x03, 0xFC,
	0x04, 0xFB, 0x05, 0xFA, 0x06, 0xF9, 0x07, 0xF8,
	0x08, 0xF7, 0x09, 0xF6, 0x0A, 0xF5, 0x0B, 0xF4,
	0x0C, 0xF3, 0x0D, 0xF2, 0x0E, 0xF1, 0x0F, 0xF0,

	0x00, 0xFF, 0x01, 0xFE, 0x02, 0xFD, 0x03, 0xFC,
	0x04, 0xFB, 0x05, 0xFA, 0x06, 0xF9, 0x07, 0xF8,
	0x08, 0xF7, 0x09, 0xF6, 0x0A, 0xF5, 0x0B, 0xF4,
	0x0C, 0xF3, 0x0D, 0xF2, 0x0E, 0xF1, 0x0F, 0xF0,
};

//* Generate a PWM carrier burst for the requested duration.
static void fun_ir_send_pwm(u32 duration_us) {
	TIM1->CCER |= TIM_CC1NE;
	Delay_Us(duration_us);
	TIM1->CCER &= ~TIM_CC1NE;
}

static void ir_pwm_init(int pin) {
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

	printf("\r\nIR Sender PWM Blocking Test\r\n");
	ir_pwm_init(IR_SENDER_PIN);
	printf("Mode: TIM1 PWM\r\n");

	u32 moment_ticks = GET_TICKS();

	while(1) {
		if ((GET_TICKS() - moment_ticks) <= 3u * FUNCONF_SYSTEM_CORE_CLOCK) continue;

		fun_ir_send_pwm(ir_config.leader_mark_us);
		Delay_Us(ir_config.leader_space_us);

		// Send each byte MSB first; the configured space duration carries each bit.
		for (u16 k = 0; k < sizeof(data_out); k++) {
			for (int i = 7; i >= 0; i--) {
				u8 bit = (data_out[k] >> i) & 1u;
				u32 space = bit ? ir_config.logical_1_space_us : ir_config.logical_0_space_us;
				fun_ir_send_pwm(ir_config.carrier_mark_us);
				Delay_Us(space);
			}
		}

		// Finish the frame with its final carrier pulse.
		fun_ir_send_pwm(ir_config.carrier_mark_us);
		moment_ticks = GET_TICKS();
	}
}
