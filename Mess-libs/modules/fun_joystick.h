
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

uint32_t joystick_timeRef = 0;

void fun_joystick_task(void (*handler)(uint16_t, uint16_t)) {
	uint16_t x = 10 * ((adc_buffer[0] + 5) / 10);		// round to nearest 10
	uint16_t y = 10 * ((adc_buffer[1] + 5) / 10);		// round to nearest 10
	handler(x, y);
	// handler(adc_buffer[0], adc_buffer[1]);
}

void fun_joystick_timerTask(uint32_t time, void (*handler)(uint16_t, uint16_t)) {
	if (time - joystick_timeRef < 100) return;
    joystick_timeRef = time;

	fun_joystick_task(handler);
}
