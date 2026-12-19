#ifndef FUN_IRRECEIVER_DMA_H
#define FUN_IRRECEIVER_DMA_H

#define IR_RECEIVER_PIN PD2

// Comment this out to receive the custom half-width logical spaces.
#define USE_NEC_PROTOCOL

// 40 sender pairs are 80 bytes, stored as 40 16-bit words by this receiver.
#define IR_NEC_BUFFER_WORDS 48

// 10 ms timeout
#define IR_DECODE_TIMEOUT_TICKS (10000u * (FUNCONF_SYSTEM_CORE_CLOCK / 1000000u))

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
	// 4000us less than (the leader mark + space) and greater than (carrier mark + logical 1)
	#define IR_START_THRESHOLD_TICKS (4000u * IR_TIM1_TICK_HZ / 1000000u)
#else
	// Cutoff equation: carrier_mark_us + (logical_1_space_us + logical_0_space_us) / 2.
	// Captured square-wave intervals (marks carry the IR signal; spaces do not):
	// 0: |=========|_________|
	// 1: |=========|___________________|
	#define IR_LOGICAL_1_THRESHOLD_TICKS (790 * IR_TIM1_TICK_HZ / 1000000u)
	// 2000us less than (the leader mark + space) and greater than (carrier mark + logical 1)
	#define IR_START_THRESHOLD_TICKS (1500 * IR_TIM1_TICK_HZ / 1000000u)
#endif // USE_NEC_PROTOCOL

// TIM2_CH1 -> PD2 -> DMA1_CH2
#define IR_DMA_IN DMA1_Channel2
//! For generating the mask/modulus, this must be a power of 2 size.
#define IR_MAX_PULSES 128

typedef enum {
	IR_RX_WAITING,
	IR_RX_START, // Skip the first capture because it has no previous timestamp.
	IR_RX_RECEIVING,
} ir_receiver_state_t;

extern ir_receiver_state_t ir_state;
extern u16 ir_buffer[IR_NEC_BUFFER_WORDS];
extern u32 ir_bits_processed;
extern u32 ir_last_event_ticks;
extern u16 ir_last_capture_ticks;
extern int16_t ir_counter_idx;
extern uint16_t ir_ticks_buff[IR_MAX_PULSES];

void ir_dma_init(void) {
	ir_counter_idx = 0;
	ir_state = IR_RX_START;

	// Enable GPIOs
	RCC->APB2PCENR |= RCC_APB2Periph_TIM1 | RCC_APB2Periph_AFIO;
	RCC->AHBPCENR |= RCC_AHBPeriph_DMA1;

	//# TIM1_TRIG/TIM1_COM/TIM1_CH4
	IR_DMA_IN->MADDR = (uint32_t)ir_ticks_buff;
	IR_DMA_IN->PADDR = (uint32_t)&TIM1->CH1CVR; // Input
	IR_DMA_IN->CFGR = 	0				|	// PERIPHERAL to MEMORY
						0				|	// Low priority.
						DMA_CFGR1_MSIZE_0	|	// 16-bit memory
						DMA_CFGR1_PSIZE_0	|	// 16-bit peripheral
						DMA_CFGR1_MINC		|	// Increase memory.
						DMA_CFGR1_CIRC		|	// Circular mode.
						0				|	// NO Half-trigger
						0				|	// NO Whole-trigger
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
	TIM1->CCER = TIM_CC1E;	// | TIM_CC1P;
	//# initialize counter
	TIM1->SWEVGR = TIM_UG;

	//# Enable TIM1
	TIM1->CTLR1 = TIM_ARPE | TIM_CEN;
	TIM1->DMAINTENR = TIM_CC1DE; // Request DMA only for captured IR input edges.
}

#endif // FUN_IRRECEIVER_DMA_H
