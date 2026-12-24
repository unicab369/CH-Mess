// 12-24-2026 unithecat
// Note: This code was originally handwritten, some modifications were AI assisted

#include "ch32fun.h"
#include <stdio.h>

typedef struct {
	uint16_t last_count;		// previous hardware counter value
	int8_t relative_pos;		// signed position in the range -128..127
	uint8_t direction;
	int16_t delta;
	uint8_t wrap_at_limit;		// nonzero wraps at the signed position limits
} encoder_t;

typedef enum {
	ENC_RAW,
	ENC_0_TO_100,
	ENC_0_TO_UINT8_MAX
} enc_format_t;

// Return raw position, or map it to an unsigned range according to the wrap mode.
int16_t fun_encoder_position(const encoder_t *encoder, enc_format_t format) {
	if (format == ENC_RAW)
		return encoder->relative_pos;
	int16_t position = encoder->relative_pos;
	int16_t max_position = INT8_MAX;

	if (encoder->wrap_at_limit > 0) {
		// Shift -128..127 to 0..255 so the displayed value continues after wrapping.
		position += 128;
		max_position = UINT8_MAX;
	} else if (position < 0) {
		// In hard-stop mode, negative movement stays at the minimum display value.
		position = 0;
	}

	if (format == ENC_0_TO_100)
		return position * 100 / max_position;
	if (format == ENC_0_TO_UINT8_MAX)
		return position * UINT8_MAX / max_position;
	return encoder->relative_pos;
}

//# Timer 2 pin mappings by AFIO->PCFR1
/*	00	AFIO_PCFR1_TIM2_REMAP_NOREMAP
		D4		T2CH1ETR
		D3		T2CH2
		C0		T2CH3
		D7		T2CH4  		//! requires disabling nRST in opt
	01	AFIO_PCFR1_TIM2_REMAP_PARTIALREMAP1
		C5		T2CH1ETR_	//! SPI-SCK
		C2		T2CH2_		//! I2C-SDA
		D2		T2CH3_
		C1		T2CH4_		//! I2C-SCL
	10	AFIO_PCFR1_TIM2_REMAP_PARTIALREMAP2
		C1		T2CH1ETR_	//! I2C-SCL
		D3		T2CH2
		C0		T2CH3
		D7		T2CH4  		//! requires disabling nRST in opt
	11	AFIO_PCFR1_TIM2_REMAP_FULLREMAP
		C1		T2CH1ETR_	//! I2C-SCL
		C7		T2CH2_		//! SPI-MISO
		D6		T2CH3_		//! UART_TX
		D5		T2CH4_		//! UART_RX
*/

//# Timer 1 pin mappings by AFIO->PCFR1
// UART TX/RX use PD5/PD6 and are not moved by these TIM1 remaps.
/*  00  AFIO_PCFR1_TIM1_REMAP_NOREMAP
		C5		T1ETR		//! SPI-SCK
		D2		T1CH1
		A1		T1CH2
		C3		T1CH3		//! ST7735-D/C
		C4		T1CH4		//! ST7735-RESET
		C2		T1BKIN		//! I2C-SCL
		D0		T1CH1N		//! ST7735-CS
		A2		T1CH2N
		D1		T1CH3N
	01  AFIO_PCFR1_TIM1_REMAP_PARTIALREMAP1
		C5		T1ETR		//! SPI-SCK
		C6		T1CH1		//! SPI-MOSI
		C7		T1CH2		//! SPI-MISO
		C0		T1CH3
		D3		T1CH4		//! Encoder-B (TIM2 default mapping)
		C1		T1BKIN		//! I2C-SDA
		C3		T1CH1N		//! ST7735-D/C
		C4		T1CH2N		//! ST7735-RESET
		D1		T1CH3N
	10  AFIO_PCFR1_TIM1_REMAP_PARTIALREMAP2
		D4		T1ETR
		D2		T1CH1
		A1		T1CH2
		C3		T1CH3		//! ST7735-D/C
		C4		T1CH4		//! ST7735-RESET
		C2		T1BKIN		//! I2C-SCL
		D0		T1CH1N		//! ST7735-CS
		A2		T1CH2N
		D1		T1CH3N
	11  AFIO_PCFR1_TIM1_REMAP_FULLREMAP
		C2		T1ETR		//! I2C-SCL
		C4		T1CH1		//! ST7735-RESET
		C7		T1CH2		//! SPI-MISO
		C5		T1CH3		//! SPI-SCK
		D4		T1CH4
		C1		T1BKIN		//! I2C-SDA
		C3		T1CH1N		//! ST7735-D/C
		D2		T1CH2N
		C6		T1CH3N		//! SPI-MOSI
*/

//! Expected funGpioInitAll() before init
void fun_encoder_setup(encoder_t *model) {
	RCC->APB1PCENR |= RCC_APB1Periph_TIM2;

	//! TIM2 remap mode
	AFIO->PCFR1 |= AFIO_PCFR1_TIM2_REMAP_NOREMAP;

	funPinMode(PD3, GPIO_CFGLR_IN_PUPD);
	funPinMode(PD4, GPIO_CFGLR_IN_PUPD);
	funDigitalWrite(PD3, 1);		// T2CH2
	funDigitalWrite(PD4, 1);		// T2CH1/ETR

	//! Reset TIM2 to init all regs
	RCC->APB1PRSTR |= RCC_APB1Periph_TIM2;
	RCC->APB1PRSTR &= ~RCC_APB1Periph_TIM2;

	// set TIM2 clock prescaler If you want to reduce the resolution of the encoder
	// Prescaler: divide by 10 => 4.8MHz
	// TIM1->PSC = 0x0009;

	// set a automatic reload if you want the counter to wrap earlier than 0xffff
	//TIM2->ATRLR = 0xffff;

	// //# added
	// TIM2->ATRLR = 255;			// set PWM total cycle width

	// //# added
	// #define TIM2_DEFAULT 0xff
	// TIM2->CHCTLR2 |= TIM_OC3M_2 | TIM_OC3M_1 | TIM_OC3PE;	// CH3

	// SMCFGR: set encoder mode SMS=011b
	TIM2->SMCFGR |= TIM_EncoderMode_TI12;

	// set count to about mid-scale to avoid wrap-around
	TIM2->CNT = 0x8fff;

	// //# added
	// TIM2->CTLR1 |= TIM_ARPE;								// enable auto-reload of preload
	// TIM2->CCER |= TIM_CC3E | (TIM_CC3P & TIM2_DEFAULT);		// CH3

	TIM2->SWEVGR |= TIM_UG;			// initialize timer
	TIM2->CTLR1 |= TIM_CEN;			// TIM2 Counter Enable

	model->relative_pos = model->wrap_at_limit > 0 ? INT8_MIN : 0;
	model->direction = 0;
	model->delta = 0;
	model->last_count = TIM2->CNT;
};

static uint32_t encoder_debounceTime = 0;

// Implement this interface in the application to receive encoder changes.
void FUN_ENCODER_ON_READ(const encoder_t *encoder);

void fun_encoder_task(encoder_t *model) {
	if (model == NULL) return;
	uint16_t count = TIM2->CNT;

	if (count != model->last_count) {
		// Cast the 16-bit timer difference to get movement across counter rollover.
		int16_t delta = (int16_t)(count - model->last_count);
		int32_t next_pos = model->relative_pos + delta;
		model->delta = delta;
		model->direction = delta < 0;

		if (model->wrap_at_limit > 0) {
			// Convert the low byte back into the signed -128..127 range.
			uint8_t wrapped_pos = next_pos;
			model->relative_pos = (wrapped_pos < 128) ? wrapped_pos
									: (int16_t)wrapped_pos - 256;
		} else {
			if (next_pos > INT8_MAX) next_pos = INT8_MAX;
			else if (next_pos < INT8_MIN) next_pos = INT8_MIN;
			model->relative_pos = next_pos;
		}
		FUN_ENCODER_ON_READ(model);
		model->last_count = count;
	}
}
