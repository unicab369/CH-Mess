// Debug-focused NEC receiver. Unlike fun_irReceiver_task(), this example stores
// raw pulse timings and prints them before decoding, using more RAM and CPU time.
// Use fun_irReceiver_task() for normal applications that only need received bytes.

#include "ch32fun.h"
#include <stdio.h>
#include <string.h>
#include "../../../../Mess-libs/modules/systick_irq.h"

#define IR_RECEIVER_NEC_USE_DMA

#define IR_DECODE_TIMEOUT_US 100000		// 100ms
// Nine words hold up to 18 bytes before printing can pause polling.
#define IR_NEC_BUFFER_LEN 9

//# Debug Mode: 0 = disable, 1 = log level 1, 2 = log level 2
#define IR_RECEIVER_DEBUGLOG 0

//# for DMA
#define IR_NEC_LOGICAL_1_THRESHOLD_TICK 300
#define IR_NEC_START_PULSE_THRESHOLD_TICK 700

//# for GPIO
#define IR_PULSE_BUF_LEN (IR_NEC_BUFFER_LEN * 16u)

typedef enum {
	IR_RX_WAITING,
	IR_RX_START,
	IR_RX_RECEIVING,
} ir_receiver_state_t;

typedef struct {
	int pin;
	ir_receiver_state_t state;
	u16 BUFFER[IR_NEC_BUFFER_LEN];	// store the received data

	int16_t counterIdx;			// store pulses count (for gpio) Or tails (for DMA)
	u32 bits_processed;			// number of bits processed
	u32 time_ref;

    // for GPIO ONLY
    u32 pulse_buf[IR_PULSE_BUF_LEN];
    u8 prev_state, current_state;
} ir_receiver_t;

#ifdef IR_RECEIVER_NEC_USE_DMA
    // TIM2_CH1 -> PD2 -> DMA1_CH2
    #define IR_DMA_IN	DMA1_Channel2

    //! ####################################
    //! SETUP FUNCTION USIND DMA
    //! ####################################

    //! For generating the mask/modulus, this must be a power of 2 size.
    #define IR_MAX_PULSES 128
    #define TIM1_BUFFER_LAST_IDX (IR_MAX_PULSES - 1)
    uint16_t ir_ticks_buff[IR_MAX_PULSES];

    void fun_irReceiver_NEC_init(ir_receiver_t* model) {
        printf("IRReceiver DMA init\n");
        funPinMode(model->pin, GPIO_CFGLR_IN_PUPD);
        funDigitalWrite(model->pin, 1);
        model->state = IR_RX_WAITING;

        // Enable GPIOs
        RCC->APB2PCENR |= RCC_APB2Periph_TIM1 | RCC_APB2Periph_AFIO;
        RCC->AHBPCENR |= RCC_AHBPeriph_DMA1;

        //# TIM1_TRIG/TIM1_COM/TIM1_CH4
        IR_DMA_IN->MADDR = (uint32_t)ir_ticks_buff;
        IR_DMA_IN->PADDR = (uint32_t)&TIM1->CH1CVR; // Input
        IR_DMA_IN->CFGR = 	0					|	// PERIPHERAL to MEMORY
            				0					|	// Low priority.
           	 				DMA_CFGR1_MSIZE_0	|	// 16-bit memory
           	 				DMA_CFGR1_PSIZE_0	|	// 16-bit peripheral
           	 				DMA_CFGR1_MINC		|	// Increase memory.
           	 				DMA_CFGR1_CIRC		|	// Circular mode.
           	 				0					|	// NO Half-trigger
           	 				0					|	// NO Whole-trigger
           	 				DMA_CFGR1_EN;			// Enable
        IR_DMA_IN->CNTR = IR_MAX_PULSES;

        TIM1->PSC = 0x00DF;		// set TIM1 clock prescaler divider (Massive prescaler)
        TIM1->ATRLR = 65535;	// set PWM total cycle width
        //# Tim 1 input / capture (CC1S = 01)
        TIM1->CHCTLR1 = TIM_CC1S_0;
        //# Add here CC1P to switch from UP->GOING to DOWN->GOING log times.
        TIM1->CCER = TIM_CC1E; // | TIM_CC1P;
        //# initialize counter
        TIM1->SWEVGR = TIM_UG;

        //# Enable TIM1
        TIM1->CTLR1 = TIM_ARPE | TIM_CEN;
        TIM1->DMAINTENR = TIM_CC1DE | TIM_UDE; // Enable DMA for T1CC1
    }

    //! ####################################
    //! RECEIVE FUNCTION USING DMA
    //! ####################################

    void _irReceiver_NEC_flush(ir_receiver_t* model, void(*handler)(u16*, u8)) {
        handler(model->BUFFER, IR_NEC_BUFFER_LEN);
        //# clear out ir data
        memset(model->BUFFER, 0, IR_NEC_BUFFER_LEN * sizeof(model->BUFFER[0]));
        model->bits_processed = 0;
    }

#else
	// low state: average 500us-600us
	// high state: average 1500us-1700us
	// estimated threshold: greater than 1000 for high state
	#define IR_LOGIC_1_THRESHOLD_US 1000
    #define IR_START_THRESHOLD_US 2000

	void fun_irReceiver_NEC_init(ir_receiver_t* receiver) {
		printf("IRReceiver GPIO init\n");
		funPinMode(receiver->pin, GPIO_CFGLR_IN_PUPD);
		funDigitalWrite(receiver->pin, 1);

		//! restart states
		receiver->state = IR_RX_WAITING;
		receiver->current_state = 0;
		receiver->prev_state = 0;
	}

	//! ####################################
	//! RECEIVE FUNCTIONS USING GPIO
	//! ####################################

    void _irReceiver_NEC_flush(ir_receiver_t* model, void (*handler)(u16*, u8)) {
        // even elements are low signals (logical spacing)
        for (int i = 0; i < model->counterIdx; i += 1) {
            int word_idx = model->bits_processed >> 4;     		// >>4 is /16
            int bit_pos = 15 - (model->bits_processed & 0x0F);  // &0x0F is %16
            model->bits_processed++;
            // printf("puslse buf: %d\n", model->pulse_buf[i]);

            //! collect the data - MSB first (reversed)
            int bit =  model->pulse_buf[i] > IR_LOGIC_1_THRESHOLD_US;
            if (bit) model->BUFFER[word_idx] |= 1 << bit_pos;

            //! IMPORTANTE: printf statements introduce delays
            #if IR_RECEIVER_DEBUGLOG == 1
                const char *bitStr = bit ? "1" : ".";
                printf("%d \t %s \t 0x%04X D%d\n",
                    model->pulse_buf[i], bitStr, model->BUFFER[word_idx], bit_pos);
                // separator
                if (bit_pos % 8 == 0) printf("\n");
            #endif
        }

        // handle completed packet
        handler(model->BUFFER, IR_NEC_BUFFER_LEN);

        //! clear data
		memset(model->BUFFER, 0, IR_NEC_BUFFER_LEN * sizeof(model->BUFFER[0]));
        model->counterIdx = model->bits_processed = 0;
    }

#endif

#define IR_RECEIVER_PIN PD2

void onHandle_irReceiver_NEC(u16* words, u8 len) {
	printf("\nreceived NEC data\n");

	for (int i = 0; i < len; i++) {
		printf("0x%04X  ", words[i]);
	}
	printf("\n");
}

int main() {
	SystemInit();
	systick_init();			//! REQUIRED for millis()
	Delay_Ms(100);
	funGpioInitAll();

	ir_receiver_t receiver = {
		.pin = IR_RECEIVER_PIN,
	};

	fun_irReceiver_NEC_init(&receiver);

	while(1) {
		// TIM1 captures IR edge timestamps; DMA copies them into a circular buffer.
		// This loop reads new timestamps, measures their intervals, and decodes NEC bits.
		#ifdef IR_RECEIVER_NEC_USE_DMA
		// Must perform modulus here, in case DMA_IN->CNTR == 0.
		int head = (IR_MAX_PULSES - IR_DMA_IN->CNTR) & TIM1_BUFFER_LAST_IDX;

		if (head != receiver.counterIdx) {
			u32 time_of_event = ir_ticks_buff[receiver.counterIdx];
			u8 prev_event_idx = (receiver.counterIdx - 1) & TIM1_BUFFER_LAST_IDX; // modulus to loop back
			// Unsigned 16-bit subtraction handles one timer wraparound.
			u16 elapsed = (u16)(time_of_event - ir_ticks_buff[prev_event_idx]);

			//! Performs modulus to loop back.
			receiver.counterIdx = (receiver.counterIdx + 1) & TIM1_BUFFER_LAST_IDX;

			if (elapsed > IR_NEC_START_PULSE_THRESHOLD_TICK) {
				if (receiver.state == IR_RX_WAITING) {
					//! STEP 1: filter HIGH start frame. Expect > 1200 ticks
					// printf("\nFrame HIGH: %d\n", elapsed);
					receiver.state = IR_RX_RECEIVING;
					receiver.bits_processed = 0;
				} else {
					//! STEP 2: filter LOW start frame (> 1000 ticks)
					// printf("\nFrame LOW: %d\n", elapsed);
					continue;
				}
			} else if (receiver.state != IR_RX_WAITING) {
				// printf("elapsed: %d\n", elapsed);
				int bit_pos = 15 - (receiver.bits_processed & 0x0F);	// bits_processed % 16
				int word_idx = receiver.bits_processed >> 4;			// bits_processed / 16
				receiver.bits_processed++;

				//! STEP 3: Collect data, filter for Logical HIGH
				if (elapsed > IR_NEC_LOGICAL_1_THRESHOLD_TICK)
					receiver.BUFFER[word_idx] |= (1 << bit_pos);	// MSB first (reversed)

				//! STEP 4: Complete frame
				if (bit_pos == 0 && word_idx == IR_NEC_BUFFER_LEN - 1)
					_irReceiver_NEC_flush(&receiver, onHandle_irReceiver_NEC);
			}

			receiver.time_ref = micros();
		}

		//! STEP 5: handle timeout
		if (receiver.state != IR_RX_WAITING &&
			((micros() - receiver.time_ref) > IR_DECODE_TIMEOUT_US)
		) {
			// printf("Timeout %d\n", micros() - receiver.time_ref);
			_irReceiver_NEC_flush(&receiver, onHandle_irReceiver_NEC);
			receiver.state = IR_RX_WAITING;
		}
		#else
		if (receiver.pin == -1) continue;
		receiver.current_state = funDigitalRead(receiver.pin);

		//! STEP 1: clear and wait for first pulse
		if (receiver.state == IR_RX_WAITING && !receiver.current_state) {
			receiver.state = IR_RX_START;
			receiver.counterIdx = 0;	// clear pulses count
			receiver.time_ref = micros();
		}

		//! STEP 2: detecting start signals
		else if (receiver.state == IR_RX_START) {
			//# State changed
			if (receiver.current_state != receiver.prev_state) {
				receiver.pulse_buf[receiver.counterIdx] = micros() - receiver.time_ref;
				receiver.counterIdx++;
				receiver.time_ref = micros();

				//! IMPORTANTE: printf statements introduce delays
				//! start pulses: 9ms HIGH, 4.5ms LOW
				if (receiver.counterIdx == 2) {
					if (receiver.pulse_buf[0] > IR_START_THRESHOLD_US ||
						receiver.pulse_buf[1] > IR_START_THRESHOLD_US
					) {
						receiver.state = IR_RX_RECEIVING;	// start handling data pulses
					} else {
						receiver.state = IR_RX_WAITING;	// restart
					}

					//! clear data
					memset(receiver.BUFFER, 0, IR_NEC_BUFFER_LEN * sizeof(receiver.BUFFER[0]));
					receiver.counterIdx = 0;
					receiver.bits_processed = 0;
				}
			}
		}

		//! STEP 3: handling data pulses
		else if (receiver.state == IR_RX_RECEIVING) {
			//# State changed
			if (receiver.current_state != receiver.prev_state) {
				if (!receiver.current_state) {
					//! only record low signals (logical spacing)
					receiver.pulse_buf[receiver.counterIdx] = micros() - receiver.time_ref;
					receiver.counterIdx++;
				}
				receiver.time_ref = micros();

				//! STEP 4: Flush a full buffer; keep receiving until the frame timeout.
				if (receiver.counterIdx >= IR_PULSE_BUF_LEN)
					_irReceiver_NEC_flush(&receiver, onHandle_irReceiver_NEC);
			}

			//! STEP 5: handle outout - restart states
			else if (micros() - receiver.time_ref > IR_DECODE_TIMEOUT_US) {
				_irReceiver_NEC_flush(&receiver, onHandle_irReceiver_NEC);
				receiver.state = IR_RX_WAITING;	// restart states
				receiver.current_state = 0;
				receiver.prev_state = 0;
			}
		}

		receiver.prev_state = receiver.current_state;
		#endif
	}
}
