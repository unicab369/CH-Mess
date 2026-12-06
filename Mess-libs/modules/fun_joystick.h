
#include "ch32fun.h"
#include <stdio.h>

#define ADC_NUMCHLS 2
volatile uint16_t adc_buffer[ADC_NUMCHLS];

//! Expected funGpioInitAll() before init
void fun_joystick_setup() {
	// ADCCLK = 24 MHz => RCC_ADCPRE = 0: divide by 2
	RCC->CFGR0 &= ~(0x1F<<11);

	// Enable the ADC peripheral; funGpioInitAll() enables GPIO ports.
	RCC->APB2PCENR |= RCC_APB2Periph_ADC1;

	// GPIOD->CFGLR &= ~(0xf<<(4*4));	// PD4, ADC channel 7
	// GPIOD->CFGLR &= ~(0xf<<(4*6));	// PD6, ADC channel 6
	// GPIOD->CFGLR &= ~(0xf<<(4*5));	// PD5, ADC channel 5
	// GPIOD->CFGLR &= ~(0xf<<(4*3));	// PD3, ADC channel 4
	// GPIOD->CFGLR &= ~(0xf<<(4*2));	// PD2, ADC channel 3
	// GPIOC->CFGLR &= ~(0xf<<(4*4));	// PC4, ADC channel 2
	// GPIOA->CFGLR &= ~(0xf<<(4*2));	// PA2, ADC channel 0
	// GPIOA->CFGLR &= ~(0xf<<(4*1));	// PA1, ADC channel 1

    // PA2 is ADC channel 0; PA1 is ADC channel 1.
    int chanA = 0;
    int chanB = 1;
    GPIOA->CFGLR &= ~(0xf << (4 * 2)); // PA2 analog input
    GPIOA->CFGLR &= ~(0xf << (4 * 1)); // PA1 analog input

	// Reset the ADC to init all regs
	RCC->APB2PRSTR |= RCC_APB2Periph_ADC1;
	RCC->APB2PRSTR &= ~RCC_APB2Periph_ADC1;

	// Scan PA2 (ADC channel 0) followed by PA1 (ADC channel 1).
	ADC1->RSQR1 = (ADC_NUMCHLS-1) << 20;	// two conversions in the sequence
	ADC1->RSQR2 = 0;
    ADC1->RSQR3 = (chanA<<(5*0)) | (chanB<<(5*1));

	// Use the longest sample time for both joystick axes.
	// 0:7 => 3/9/15/30/43/57/73/241 cycles
    ADC1->SAMPTR2 = (7<<(3*chanA)) | (7<<(3*chanB));

    // turn on ADC
	ADC1->CTLR2 |= ADC_ADON;

	// Reset and calibrate
	ADC1->CTLR2 |= ADC_RSTCAL;
	while(ADC1->CTLR2 & ADC_RSTCAL);
	ADC1->CTLR2 |= ADC_CAL;
	while(ADC1->CTLR2 & ADC_CAL);

	// Turn on DMA
	RCC->AHBPCENR |= RCC_AHBPeriph_DMA1;

	//DMA1_Channel1 is for ADC
	DMA1_Channel1->PADDR = (uint32_t)&ADC1->RDATAR;
	DMA1_Channel1->MADDR = (uint32_t)adc_buffer;
	DMA1_Channel1->CNTR  = ADC_NUMCHLS;
	DMA1_Channel1->CFGR  = DMA_M2M_Disable |
							DMA_Priority_Medium |
							DMA_MemoryDataSize_HalfWord |
							DMA_PeripheralDataSize_HalfWord |
							DMA_MemoryInc_Enable |
							DMA_Mode_Circular |
							DMA_DIR_PeripheralSRC;

	DMA1_Channel1->CFGR |= DMA_CFGR1_EN;    // Turn on DMA channel 1
	ADC1->CTLR1 |= ADC_SCAN;                // enable scanning

	// Enable continuous conversion and DMA
	ADC1->CTLR2 |= ADC_CONT | ADC_DMA | ADC_EXTSEL;
	ADC1->CTLR2 |= ADC_SWSTART;             // start conversion
}

// Map an ADC value from one range into another, for example 0-1023 to 0-100.
static inline int32_t fun_joystick_map(
	int32_t value, int32_t in_min, int32_t in_max,
	int32_t out_min, int32_t out_max
) {
	if (in_min == in_max) return out_min;
	return (int32_t)(((int64_t)(value - in_min) * (out_max - out_min)) /
		(in_max - in_min) + out_min);
}

// Implement this hook in your application to receive each joystick reading.
// X and Y are raw 10-bit ADC values (0-1023); center is about 512.
void FUN_JOYSTICK_ON_READ(uint16_t x, uint16_t y);

void fun_joystick_task(void) {
	uint16_t x = adc_buffer[0];
	uint16_t y = adc_buffer[1];
	FUN_JOYSTICK_ON_READ(x, y);
}
