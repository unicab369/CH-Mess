#include "ch32fun.h"
#include <stdio.h>
#include "../../../Mess-libs/modules/systick_irq.h"
#include "../../../Mess-libs/modules/fun_irSender.h"

#define IR_SENDER_PIN PD0

int main() {
	SystemInit();
	systick_init();			//! REQUIRED for millis()
	Delay_Ms(100);
	funGpioInitAll();


	IR_Sender_t irSender = {
		//! Default to NEC protocol
		// .LOGICAL_1_US = 0,

		//! NfS protocol
		.LOGICAL_1_US = 550,
		.LOGICAL_0_US = 300,
		.START_HI_US = 2500,
		.START_LO_US = 2500
	};

	printf("\r\nIR Sender Test 1.\r\n");
	fun_irSender_init(IR_SENDER_PIN);

	u8 send_mode = 0;
	u8 data_out[] = { 0x00, 0xFF, 0xAA, 0x11, 0x22, 0x33, 0x44, 0x55,
						0x66, 0x77, 0x88, 0x99, 0xAA, 0xBB, 0xCC, 0xDD };
	u8 str_out[64] = "ST Hello World!";
	u32 moment = millis();

	while(1) {
		if ((millis() - moment) > 2000) {
			// u64 combined = combine_64(address, command, extra, 0x00);
			// u16 crc = crc16_ccitt_compute(combined);

			// u64 dataout = 0;
			// u64 combined2 = combine_64(address, command, extra, crc);
			// u8 check = crc16_ccitt_check64(combined2, &dataout);

			// #if IR_SENDER_DEBUGLOG > 0
			// 	printf("check crc 0x%04X: %d\r\n", crc, check);
			// 	printf("Data: 0x%08X%08X\n", 
			// 		(uint32_t)(combined2 >> 32), 
			// 		(uint32_t)(combined2 & 0xFFFFFFFF));
			// #endif

			printf("\nSendding message\n");

			if (send_mode) {
				fun_irSender_asyncSend(&irSender, data_out, sizeof(data_out));
			} else {
				// Safe string formatting
				int len = snprintf(str_out, sizeof(str_out), "ST HELLO WORLD %lu", moment);
				if (len > 0 && len < sizeof(str_out)) {
					fun_irSender_asyncSend(&irSender, str_out, len);
				}
			}

			send_mode = !send_mode;
			moment = millis();
		}

		fun_irSender_asyncTask(&irSender);
	}
}
