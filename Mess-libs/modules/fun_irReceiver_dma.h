#ifndef FUN_IRRECEIVER_DMA_H
#define FUN_IRRECEIVER_DMA_H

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
