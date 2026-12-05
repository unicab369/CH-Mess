#include "ch32fun.h"
#include <stdio.h>

#define WS2812DMA_IMPLEMENTATION
#define WSGRB // For SK6805-EC15
#include "ws2812b_dma_spi_led_driver.h"
#include "util_colors.h"

#define WS2812_TICKS_PER_MS (FUNCONF_SYSTEM_CORE_CLOCK / 1000u)

typedef struct {
    uint32_t frame_interval_ticks;
    uint32_t last_update_ticks;
    int8_t frame_step;          // Step for moving LEDs
    uint8_t frame_value;        // Value for each frame
    uint8_t is_enabled;

    uint8_t direction;
    uint8_t prev_idx;           // Previous index used
    uint8_t cur_idx;            // Current LED index
} WS2812_frame_t;

typedef struct {
    RGB_t* colors;          // Array of colors to cycle through
    uint8_t num_colors;     // Number of colors in the array
    uint8_t color_idx;      // Current color index
} animation_color_t;


typedef enum {
    NEO_COLOR_CHASE = 0x01,
    NEO_SOLO_COLOR_CHASE = 0x02,
    NEO_COLOR_FADE = 0x03,
    NEO_SOLO_COLOR_FADE = 0x04,
    NEO_COLOR_FLASHING = 0x05,
} Neo_Event_e;

Neo_Event_e Neo_Event_list[] = {
    NEO_COLOR_CHASE,
    NEO_SOLO_COLOR_CHASE,
    NEO_COLOR_FADE,
    NEO_SOLO_COLOR_FADE,
    NEO_COLOR_FLASHING
};

RGB_t led_arr[NR_LEDS] = {0};

WS2812_frame_t leds_frame = {
    .frame_interval_ticks = 70u * WS2812_TICKS_PER_MS,
    .frame_step = 1,            // Move one LED at a time
    .frame_value = 0,
    .is_enabled = 0,

    .cur_idx = 0,
    .prev_idx = 0,
    .last_update_ticks = 0,
};

RGB_t color_arr[] = {
    COLOR_RED_LOW, COLOR_GREEN_LOW, COLOR_BLUE_LOW
};

animation_color_t color_ani = {
    .colors = color_arr,
    .num_colors = sizeof(color_arr)/sizeof(RGB_t),
    .color_idx = 0,
};

void Neo_render_colorChase(WS2812_frame_t* frame, animation_color_t* ani) {
    uint8_t reverse_direction = frame->direction > 0;
    for (int i=0; i < NR_LEDS; i++) {
        uint16_t led_idx = reverse_direction ? (NR_LEDS - 1 - i) : i;
        uint16_t color_group_idx = (led_idx + frame->cur_idx) / frame->frame_value;
        led_arr[i] = ani->colors[color_group_idx % ani->num_colors];
    }
    frame->cur_idx += frame->frame_step;
}

void Neo_render_soloColorChase(WS2812_frame_t* frame, animation_color_t* ani) {
    uint8_t direction = frame->direction > 0;
    uint8_t prev_led_idx = direction ? NR_LEDS - 1 - frame->prev_idx
                                    : frame->prev_idx;
    uint8_t cur_led_idx = direction ? NR_LEDS - 1 - frame->cur_idx
                                    : frame->cur_idx;

    // Turn off previous LED
    led_arr[prev_led_idx] = COLOR_BLACK;
    led_arr[cur_led_idx] = ani->colors[ani->color_idx];

    // set previous index
    frame->prev_idx = frame->cur_idx;

    // update next index
    uint8_t next_idx = frame->cur_idx + frame->frame_step;
    frame->cur_idx = next_idx % NR_LEDS;

    if (next_idx >= NR_LEDS) {
        ani->color_idx = (ani->color_idx + 1) % ani->num_colors;
    }
}

void Neo_render_colorFade(WS2812_frame_t* frame, animation_color_t* ani) {
    // Fade all LEDs slightly
    for (int i = 0; i < NR_LEDS; i++) {
        uint8_t diff = frame->cur_idx - i;
        RGB_t color = ani->colors[ani->color_idx];
        led_arr[i] = COLOR_DECREMENT(color, diff*49);       // Triangular diff growth
    }

    uint8_t next_idx = frame->cur_idx + frame->frame_step;
    frame->cur_idx = next_idx % NR_LEDS;

    if (next_idx >= NR_LEDS) {
        ani->color_idx = (ani->color_idx + 1) % ani->num_colors;
    }
}

void Neo_render_soloColorFade(WS2812_frame_t* frame, animation_color_t* ani) {
    frame->frame_value += 3;
    RGB_t color = ani->colors[ani->color_idx];
    led_arr[frame->cur_idx] = COLOR_SET_BRIGHTNESS(color, frame->frame_value);

    if (frame->frame_value >= 100) {
        frame->frame_value = 0;

        uint8_t next_idx = frame->cur_idx + frame->frame_step;
        frame->cur_idx = next_idx % NR_LEDS;

        if (next_idx >= NR_LEDS) {
            ani->color_idx = (ani->color_idx + 1) % ani->num_colors;
        }
    }
}

void Neo_render_colorFlashing(WS2812_frame_t* frame, animation_color_t* ani) {
    frame->frame_value += 1;
    RGB_t color = ani->colors[ani->color_idx];

    for (int i=0; i < NR_LEDS; i++) {
        led_arr[i] = COLOR_SET_BRIGHTNESS(color, frame->frame_value);
    }

    if (frame->frame_value >= 100) {
        frame->frame_value = 0;
        ani->color_idx = (ani->color_idx + 1) % ani->num_colors;
    }
}

typedef void (*NeoAnimationFn)(WS2812_frame_t*, animation_color_t*);

NeoAnimationFn neo_animation = Neo_render_colorFlashing;

void Neo_loadCommand(uint8_t cmd) {
	while (WS2812BLEDInUse) { }
    printf("Neo_loadCommand: %02X\n", cmd);
    leds_frame.direction = 1;

    switch (cmd) {
        case NEO_COLOR_CHASE:
            leds_frame.frame_value = 3;
            neo_animation = Neo_render_colorChase;
            break;
        case NEO_SOLO_COLOR_CHASE:
            neo_animation = Neo_render_soloColorChase;
            break;
        case NEO_COLOR_FADE:
            neo_animation = Neo_render_colorFade;
            break;
        case NEO_SOLO_COLOR_FADE:
            neo_animation = Neo_render_soloColorFade;
            break;
        case NEO_COLOR_FLASHING:
        default:
            neo_animation = Neo_render_colorFlashing;
            break;
    }

    leds_frame.is_enabled = 1;
    leds_frame.cur_idx = 0;
    leds_frame.last_update_ticks = funSysTick32();
    leds_frame.frame_interval_ticks = 50000;

    color_ani.color_idx = 0;
    memset(led_arr, 0, sizeof(led_arr));
}

uint32_t WS2812BLEDCallback(int ledIdx){
    uint32_t now = funSysTick32();

    if (now - leds_frame.last_update_ticks > leds_frame.frame_interval_ticks) {
        leds_frame.last_update_ticks = now;
        neo_animation(&leds_frame, &color_ani);
    }

    return led_arr[ledIdx].packed;
}

void Neo_task(void) {
    static uint32_t last_task_tick = 0;
    uint32_t now = funSysTick32();
    if ((now - last_task_tick) < 10 * WS2812_TICKS_PER_MS) return;
    last_task_tick = now;

    if (WS2812BLEDInUse || leds_frame.is_enabled == 0) return;
    WS2812BDMAStart(NR_LEDS);
}
