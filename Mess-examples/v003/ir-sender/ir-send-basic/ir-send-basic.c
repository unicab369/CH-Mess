#include "ch32fun.h"
#include <stdio.h>

#define IR_SENDER_PIN PD0
#define GET_TICKS() funSysTick32()

#define NEC_LEADER_MARK_US 9000u // Carrier burst at the start of a NEC frame.
#define NEC_LEADER_SPACE_US 4500u // Quiet space immediately after the leader mark.
#define NEC_LOGIC_1_WIDTH_US 1600u
#define NEC_LOGIC_0_WIDTH_US 560u

// A software-generated 38 kHz carrier has a roughly 13 us half-period.
#define IR_CARRIER_HALF_PERIOD_US 13u

static void ir_carrier_pulse_gpio(u32 duration_us) {
	u16 carrier_cycles = duration_us / (IR_CARRIER_HALF_PERIOD_US * 2u);

	for (u32 i = 0; i < carrier_cycles; i++) {
		funDigitalWrite(IR_SENDER_PIN, 1);
		Delay_Us(IR_CARRIER_HALF_PERIOD_US);
		funDigitalWrite(IR_SENDER_PIN, 0);
		Delay_Us(IR_CARRIER_HALF_PERIOD_US);
	}

	// Leave the IR output off between carrier bursts.
	funDigitalWrite(IR_SENDER_PIN, 0);
}

int main(void) {
	SystemInit();
	Delay_Ms(100);
	funGpioInitAll();
	funPinMode(IR_SENDER_PIN, GPIO_CFGLR_OUT_50Mhz_PP);
	funDigitalWrite(IR_SENDER_PIN, 0);

	printf("\r\nIR Sender GPIO Test\r\n");
	static const u8 data_out[] = { 0x00, 0xFF, 0xAA, 0x11, 0x22, 0x33, 0x44,
									0x55, 0x66, 0x77, 0x88, 0x99, 0xAA, 0xBB };

	u32 last_send_ticks = GET_TICKS();

	while (1) {
		if (GET_TICKS() - last_send_ticks < 3u * FUNCONF_SYSTEM_CORE_CLOCK) continue;

		// NEC leader: 9 ms carrier burst, then a 4.5 ms gap.
		ir_carrier_pulse_gpio(NEC_LEADER_MARK_US);
		Delay_Us(NEC_LEADER_SPACE_US);

		// NEC sends each data byte most-significant bit first.
		for (u16 byte_idx = 0; byte_idx < sizeof(data_out); byte_idx++) {
			for (int bit_idx = 7; bit_idx >= 0; bit_idx--) {
				u8 bit = (data_out[byte_idx] >> bit_idx) & 1u;
				u32 space_us = bit ? NEC_LOGIC_1_WIDTH_US : NEC_LOGIC_0_WIDTH_US;

				ir_carrier_pulse_gpio(NEC_LOGIC_0_WIDTH_US);
				Delay_Us(space_us);
			}
		}

		// End the frame with its final carrier burst.
		ir_carrier_pulse_gpio(NEC_LOGIC_0_WIDTH_US);
		last_send_ticks = GET_TICKS();
	}
}
