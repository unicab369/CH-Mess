#include "ch32fun.h"
#include <stdio.h>
#include "../../../../Mess-libs/modules/systick_irq.h"
#include "../../../../Mess-libs/modules/fun_irSender.h"

#define IR_SENDER_PIN PD0
#define IR_TIMER_TICK_HZ 1000000u
#define IR_CARRIER_MARK_US 560u

typedef enum {
	IR_TIMER_IDLE,
	IR_TIMER_LEADER_MARK,
	IR_TIMER_LEADER_SPACE,
	IR_TIMER_DATA_MARK,
	IR_TIMER_DATA_SPACE,
	IR_TIMER_FINAL_MARK,
} ir_timer_state_t;

static volatile ir_timer_state_t timer_state = IR_TIMER_IDLE;
static const u8 * volatile timer_data;
static volatile u16 timer_total_bits;
static volatile u16 timer_bit_index;

static const u8 data_out[] = {
	0x00, 0xFF, 0xAA, 0x11, 0x22, 0x33, 0x44, 0x55,
	0x66, 0x77, 0x88, 0x99, 0xAA, 0xBB, 0xCC, 0xDD
};

// Load the next interval into TIM2; its counter runs at one tick per microsecond.
static inline void ir_timer_schedule_us(u16 duration_us) {
	TIM2->ATRLR = duration_us - 1u;
	TIM2->CNT = 0;
}

static inline void ir_carrier_on(void) {
	TIM1->CCER |= TIM_CC1NE;
}

static inline void ir_carrier_off(void) {
	TIM1->CCER &= ~TIM_CC1NE;
}

// TIM2 schedules each mark and space while TIM1 continues producing the carrier.
void TIM2_IRQHandler(void) __attribute__((interrupt));
void TIM2_IRQHandler(void) {
	if (!(TIM2->INTFR & TIM_UIF)) return;
	TIM2->INTFR = (uint16_t)~TIM_UIF;

	switch (timer_state) {
		case IR_TIMER_LEADER_MARK:
			ir_carrier_off();
			timer_state = IR_TIMER_LEADER_SPACE;
			ir_timer_schedule_us(NEC_START_LO_US);
			break;

		case IR_TIMER_LEADER_SPACE:
			// NEC sends each byte most-significant bit first.
			timer_state = IR_TIMER_DATA_MARK;
			ir_carrier_on();
			ir_timer_schedule_us(IR_CARRIER_MARK_US);
			break;

		case IR_TIMER_DATA_MARK: {
			ir_carrier_off();
			timer_state = IR_TIMER_DATA_SPACE;
			u8 byte = timer_data[timer_bit_index >> 3];
			u8 bit = (byte >> (7u - (timer_bit_index & 7u))) & 1u;
			ir_timer_schedule_us(bit ? NEC_LOGICAL_1_US : NEC_LOGICAL_0_US);
			break;
		}

		case IR_TIMER_DATA_SPACE:
			timer_bit_index++;
			if (timer_bit_index < timer_total_bits) {
				timer_state = IR_TIMER_DATA_MARK;
				ir_carrier_on();
				ir_timer_schedule_us(IR_CARRIER_MARK_US);
			} else {
				// NEC frames finish with one final carrier mark.
				timer_state = IR_TIMER_FINAL_MARK;
				ir_carrier_on();
				ir_timer_schedule_us(IR_CARRIER_MARK_US);
			}
			break;

		case IR_TIMER_FINAL_MARK:
			ir_carrier_off();
			TIM2->CTLR1 &= ~TIM_CEN;
			timer_state = IR_TIMER_IDLE;
			break;

		case IR_TIMER_IDLE:
		default:
			ir_carrier_off();
			TIM2->CTLR1 &= ~TIM_CEN;
			timer_state = IR_TIMER_IDLE;
			break;
	}
}

static void ir_timer_setup(void) {
	RCC->APB1PCENR |= RCC_APB1Periph_TIM2;
	RCC->APB1PRSTR |= RCC_APB1Periph_TIM2;
	RCC->APB1PRSTR &= ~RCC_APB1Periph_TIM2;

	TIM2->PSC = (FUNCONF_SYSTEM_CORE_CLOCK / IR_TIMER_TICK_HZ) - 1u;
	TIM2->ATRLR = IR_CARRIER_MARK_US - 1u;
	TIM2->DMAINTENR = TIM_UIE;
	TIM2->SWEVGR = TIM_UG;
	TIM2->INTFR = (uint16_t)~TIM_UIF;
	TIM2->CTLR1 = 0;
	NVIC_EnableIRQ(TIM2_IRQn);
}

// Start a frame by enabling the carrier and scheduling its 9 ms leader mark.
static void ir_timer_send(const u8 *data, u16 length) {
	if (!data || !length || timer_state != IR_TIMER_IDLE) return;

	timer_data = data;
	timer_total_bits = length * 8u;
	timer_bit_index = 0;
	timer_state = IR_TIMER_LEADER_MARK;
	ir_carrier_on();
	ir_timer_schedule_us(NEC_START_HI_US);
	TIM2->CTLR1 |= TIM_CEN;
}

int main(void) {
	SystemInit();
	systick_init();
	funGpioInitAll();
	fun_irSender_init(IR_SENDER_PIN);
	ir_carrier_off();
	ir_timer_setup();

	printf("Timer-driven IR sender test.\r\n");
	uint32_t last_send_ms = millis();
	for (;;) {
		// The main loop stays free while TIM2 schedules the message timings.
		if ((millis() - last_send_ms) < 4000u) continue;
		if (timer_state != IR_TIMER_IDLE) continue;

		printf("Sending NEC data with TIM2 scheduling\r\n");
		ir_timer_send(data_out, sizeof(data_out));
		last_send_ms = millis();
	}
}
