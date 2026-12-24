#include <stdint.h>
#include <stdio.h>
#include "ch32fun.h"
#include "../../../../Mess-libs/i2c/lib_i2c_bitbang.h"

// Separate buses allow both displays to use the same I2C address.
#define SDA_AAA PD4
#define SDA_BBB PD3
#define SDA_CCC PD5
#define SDA_DDD PC0

#define SHARED_SCL PD6
#define DISPLAY_ADDRESS 0x3C

static int selected_sda;

// The fun_ssd1306 header uses one transport callback and one framebuffer.
uint8_t SSD1306_DATA(uint8_t *data, int length) {
	if (length < 2) return 1;
	i2c_bb_sendstart(SHARED_SCL, selected_sda);
	int r = i2c_bb_sendbyte(DISPLAY_ADDRESS << 1, SHARED_SCL, selected_sda);
	if(r) return r;

	i2c_bb_sendbyte(data[0] == 0x00 ? 0x00 : 0x44, SHARED_SCL, selected_sda);
	for (int i = 1; i < length; ++i) {
		if (i2c_bb_sendbyte(data[i], SHARED_SCL, selected_sda)) return 1;
	}

	i2c_bb_sendstop(SHARED_SCL, selected_sda);
	return 0;
}

#include "../../../../Mess-libs/i2c/fun_ssd1306.h"

static void draw_display(int sda, const char *title, const char *label) {
	selected_sda = sda;
	memset(frame_buffer, 0, sizeof(frame_buffer));
	ssd1306_render_str(title, &font_7x5, 28, 12, ROTATE_0);
	ssd1306_render_rect(8, 8, 112, 32);
	ssd1306_render_str(label, &font_7x5, 38, 32, ROTATE_0);
	ssd1306_displayPages(0, SSD1306_MAX_PAGE_IDX);
}

int main(void) {
	SystemInit();
	funGpioInitAll();

	selected_sda = SDA_AAA;
	i2c_bb_setup(SHARED_SCL, selected_sda);
	if (ssd1306_setup(0x8F)) return 1;
	printf("\nDisplay 1 READY!");

	#ifdef SDA_BBB
		selected_sda = SDA_BBB;
		i2c_bb_setup(SHARED_SCL, selected_sda);
		if (ssd1306_setup(0x8F)) return 1;
		printf("\nDisplay 2 READY!");
	#endif

	#ifdef SDA_CCC
		selected_sda = SDA_CCC;
		i2c_bb_setup(SHARED_SCL, selected_sda);
		if (ssd1306_setup(0x8F)) return 1;
		printf("\nDisplay 3 READY!");
	#endif

	#ifdef SDA_DDD
		selected_sda = SDA_DDD;
		i2c_bb_setup(SHARED_SCL, selected_sda);
		if (ssd1306_setup(0x8F)) return 1;
		printf("\nDisplay 4 READY!");
	#endif

	char count_text[] = "0";
	uint32_t last_update = funSysTick32();

	for (;;) {
		uint32_t now = funSysTick32();

		if ((uint32_t)(now - last_update) >= Ticks_from_Ms(1000)) {
			last_update += Ticks_from_Ms(1000);
			count_text[0] = (count_text[0] == '9') ? '0' : count_text[0] + 1;
			draw_display(SDA_AAA, "DISPLAY AAA", count_text);

			#ifdef SDA_BBB
				draw_display(SDA_BBB, "DISPLAY BBB", count_text);
			#endif

			#ifdef SDA_CCC
				draw_display(SDA_CCC, "DISPLAY CCC", count_text);
			#endif

			#ifdef SDA_DDD
				draw_display(SDA_DDD, "DISPLAY DDD", count_text);
			#endif
		}
	}
}
