#include "ch32fun.h"
#include <stdio.h>
#include "../../../../Mess-libs/modules/systick_irq.h"

#define IR_USE_NEC_PROTOCOL
#define IR_SENDER_PIN PD0

u8 irSender_pin;

void _irSender_init(u8 pin) {
	irSender_pin = pin;
	// Set the pin to alternate-function output for TIM1 PWM.
	funPinMode(irSender_pin, GPIO_Speed_10MHz | GPIO_CNF_OUT_PP_AF);

	// Enable TIM1's peripheral clock.
	RCC->APB2PCENR |= RCC_APB2Periph_TIM1;
	// Reset TIM1 to start with known register values.
	RCC->APB2PRSTR |= RCC_APB2Periph_TIM1;
	RCC->APB2PRSTR &= ~RCC_APB2Periph_TIM1;

	// Set the PWM prescaler, period (38 kHz), and 50 percent duty cycle.
	TIM1->PSC = 0x0000; // Prescaler
	TIM1->ATRLR = 1263; // 48 MHz / 38 kHz
	TIM1->CH1CVR = 632; // 50 percent duty cycle
	TIM1->SWEVGR |= TIM_UG; // Apply the settings immediately.

	// Select PWM mode on channel 1.
	TIM1->CHCTLR1 |= TIM_OC1M_2 | TIM_OC1M_1;
	// Enable TIM1 outputs and start the timer.
	TIM1->BDTR |= TIM_MOE;
	TIM1->CTLR1 |= TIM_CEN;
	// Set complementary channel polarity for the IR output.
	TIM1->CCER |= TIM_CC1NP;
}

#define NEC_LOGIC_1_WIDTH_US 1600
#define NEC_LOGIC_0_WIDTH_US 560

#define NfS_LOGIC_1_WIDTH_US 550
#define NfS_LOGIC_0_WIDTH_US 300

//* PWM carrier pulse (blocking)
void _IR_carrier_pulse_PWM(u32 duration_us) {
	// Enable the IR carrier for the requested burst duration.
	TIM1->CCER |= TIM_CC1NE;
	Delay_Us(duration_us);
	// Disable the carrier during the following space.
	TIM1->CCER &= ~TIM_CC1NE;
}

void _send_Custom_Byte(u8 data) {
	static u8 state = 0;

	// loop through the bits
	for (int i = 7; i >= 0; i--)  {
		u8 bit = (data >> i) & 1;        // MSB first
		u32 space = bit ? NfS_LOGIC_1_WIDTH_US : NfS_LOGIC_0_WIDTH_US;

		//! Custom protocol does not need a signal pulse
		//! it uses any of the GPIO states spacing LOGICAL value
		if (state == 0) {
			_IR_carrier_pulse_PWM(space);
		} else {
			Delay_Us(space);
		}

		state = !state;
	}
}

u8 data[] = "ST HELLO WOLRD 123456";

int main() {
	SystemInit();
	systick_init();			//! REQUIRED for millis()
	Delay_Ms(100);
	funGpioInitAll();

	printf("\r\nIR Sender Basic Test\r\n");
	_irSender_init(IR_SENDER_PIN);
	printf("Mode: TIM1 PWM\r\n");

	u16 data_len = sizeof(data) - 1u; // Exclude the string's terminating NUL byte.

	// Print each byte MSB-first, showing zero bits as dots, before transmitting it.
	for (u16 i = 0; i < data_len; i++) {
		for (int bit = 7; bit >= 0; bit--)
			putchar((data[i] & (1u << bit)) ? '1' : '.');
		printf("  %c\n", data[i]);
	}

	u32 moment = millis();

	while(1) {
		if ((millis() - moment) > 3000) {
			u32 ref = millis();

			#ifdef IR_USE_NEC_PROTOCOL
				static u8 data_out[] = { 0x00, 0xFF, 0xAA, 0x11 };
				_IR_carrier_pulse_PWM(3000);
				Delay_Us(3000);

				// Send each byte MSB first; the space duration carries each NEC bit.
				for (u16 k = 0; k < sizeof(data_out); k++) {
					for (int i = 7; i >= 0; i--) {
						u8 bit = (data_out[k] >> i) & 1u;
						u32 space = bit ? NEC_LOGIC_1_WIDTH_US : NEC_LOGIC_0_WIDTH_US;
						_IR_carrier_pulse_PWM(NEC_LOGIC_0_WIDTH_US);
						Delay_Us(space);
					}
				}

				// Finish the frame with its final carrier pulse.
				_IR_carrier_pulse_PWM(NEC_LOGIC_0_WIDTH_US);
			#else
				_IR_carrier_pulse_PWM(3000);
				Delay_Us(3000);

				// Send the string bytes; omit the terminating NUL byte.
				for (u16 i = 0; i < data_len; i++) {
					_send_Custom_Byte(data[i]);
				}

				// End the custom test frame.
				_IR_carrier_pulse_PWM(NfS_LOGIC_0_WIDTH_US);
			#endif

			printf("messages in %lu ms\r\n", (unsigned long)(millis() - ref));
			moment = millis();
		}
	}
}
