// Cycle through the WS2812 animations on a 12-LED strip.
// Connect the LED data input to PC6 and share ground with the MCU.

#include "ch32fun.h"
#include <string.h>
#include "../../../../Mess-libs/ws2812/fun_ws2812.h"

static void load_animation_example(Neo_Event_e event) {
	NeoAnimationFn animation = Neo_render_colorFlashing;
	NeoConfig config = { .param1 = 0, .param2 = 200 };
	leds_frame.frame_interval_ticks = 50000;

	switch (event) {
		case NEO_COLOR_CHASE:
			leds_frame.frame_value = 3;
			leds_frame.frame_interval_ticks = 50u * WS2812_TICKS_PER_MS;
			animation = neo_full_colorChase;
			break;
		case NEO_SOLO_COLOR_CHASE:
			leds_frame.frame_value = 1;
			leds_frame.frame_interval_ticks = 10u * WS2812_TICKS_PER_MS;
			animation = neo_partial_colorChase;
			break;
		case NEO_COLOR_FADE:
			leds_frame.frame_value = 5;
			leds_frame.frame_step = 1;
			animation = neo_partial_colorFade;
			break;
		case NEO_SOLO_COLOR_FADE:
			leds_frame.frame_value = 255;
			leds_frame.frame_interval_ticks = 100u * WS2812_TICKS_PER_MS;
			animation = Neo_render_soloColorFade;
			break;
		case NEO_COLOR_FLASHING:
			leds_frame.frame_value = 0;
			leds_frame.frame_interval_ticks = 200u * WS2812_TICKS_PER_MS;
			animation = Neo_render_colorFlashing;
			break;
		case NEO_RAINBOW:
			leds_frame.frame_step = 1;
			leds_frame.frame_interval_ticks = 700u * WS2812_TICKS_PER_MS;
			animation = Neo_render_rainbow;
			break;
		case NEO_RAINBOW_BAND:
			leds_frame.frame_step = 1;
			animation = Neo_render_rainbowBand;
			break;
		case NEO_RAINBOW_RANGE:
			leds_frame.frame_step = 1;
			leds_frame.frame_interval_ticks = 20u * WS2812_TICKS_PER_MS;
			animation = Neo_render_rainbowRange;
			break;
		case NEO_COLOR_FLICKER:
			leds_frame.frame_interval_ticks = 60u * WS2812_TICKS_PER_MS;
			animation = Neo_render_colorFlicker;
			break;
		case NEO_LIGHT_BLOB:
			leds_frame.frame_interval_ticks = WS2812_TICKS_PER_MS;
			animation = Neo_render_lightBlob;
			break;
		case NEO_REPEATING_COLOR_FADE:
			leds_frame.frame_value = 4;
			leds_frame.frame_step = 1;
			leds_frame.spacing = 0;
			leds_frame.frame_interval_ticks = 20u * WS2812_TICKS_PER_MS;
			animation = neo_full_colorFade;
			break;
		default:
			break;
	}

	Neo_loadAnimation(animation, config, 1);
}

int main(void) {
	SystemInit();
	WS2812BDMAInit();

	for (;;) {
		for (unsigned int i = 0;
		     i < sizeof(Neo_Event_list) / sizeof(Neo_Event_list[0]);
		     ++i) {
			load_animation_example(Neo_Event_list[i]);
			uint32_t start_time = funSysTick32();
			while (funSysTick32() - start_time < 5000u * WS2812_TICKS_PER_MS) {
				Neo_task();
				Delay_Ms(1);
			}
		}
	}
}
