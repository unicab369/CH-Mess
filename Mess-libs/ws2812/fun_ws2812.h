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
    NEO_RAINBOW = 0x06,
} Neo_Event_e;

Neo_Event_e Neo_Event_list[] = {
    NEO_COLOR_CHASE,
    NEO_SOLO_COLOR_CHASE,
    NEO_COLOR_FADE,
    NEO_SOLO_COLOR_FADE,
    NEO_COLOR_FLASHING,
    NEO_RAINBOW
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

volatile uint32_t neo_render_ticks_total = 0;
volatile uint32_t neo_render_calls = 0;

// NEO_COLOR_CHASE
void Neo_render_colorChase(WS2812_frame_t* frame, animation_color_t* ani) {
    for (int i=0; i < NR_LEDS; i++) {
        uint16_t led_idx = frame->direction ? i : (NR_LEDS - 1 - i);
        uint16_t color_group_idx = (led_idx + frame->cur_idx) / frame->frame_value;
        led_arr[i] = ani->colors[color_group_idx % ani->num_colors];
    }
    frame->cur_idx += frame->frame_step;
}

// NEO_SOLO_COLOR_CHASE
void Neo_render_soloColorChase(WS2812_frame_t* frame, animation_color_t* ani) {
    uint8_t prev_led_idx = frame->direction ? NR_LEDS - 1 - frame->prev_idx
                                            : frame->prev_idx;
    uint8_t cur_led_idx = frame->direction ? NR_LEDS - 1 - frame->cur_idx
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

// NEO_COLOR_FADE
void Neo_render_colorFade(WS2812_frame_t* frame, animation_color_t* ani) {
    RGB_t color = ani->colors[ani->color_idx];
    uint16_t length = frame->frame_value;

    // Clipping
    if (length > NR_LEDS) length = NR_LEDS;
    if (length == 0) length = 1;

    // Clear the LED leaving the tail; direction mirrors its physical index.
    uint16_t expired_idx = (frame->cur_idx + NR_LEDS - length) % NR_LEDS;
    if (frame->direction) expired_idx = NR_LEDS - 1 - expired_idx;
    led_arr[expired_idx] = COLOR_BLACK;

    // A scale of 256 is full brightness; subtract one step per trail LED.
    uint16_t scale = 256;
    uint16_t scale_step = (length > 1) ? (256 / (length - 1)) : 0;

    for (uint16_t i = 0; i < length; i++) {
        uint16_t led_idx = (frame->cur_idx + NR_LEDS - i) % NR_LEDS;
        if (frame->direction) led_idx = NR_LEDS - 1 - led_idx;
        uint16_t linear_scale = (length > 1 && i == length - 1) ? 0 : scale;
        // Squaring makes a 50% step produce 25% brightness.
        scale -= scale_step;

        led_arr[led_idx] = COLOR_SCALE_QUADRATIC(color, linear_scale);
    }

    // Move the head and select the next color after a full pass.
    uint8_t next_idx = frame->cur_idx + frame->frame_step;
    frame->cur_idx = next_idx % NR_LEDS;

    if (next_idx >= NR_LEDS) {
        ani->color_idx = (ani->color_idx + 1) % ani->num_colors;
    }
}

// NEO_SOLO_COLOR_FADE
void Neo_render_soloColorFade(WS2812_frame_t* frame, animation_color_t* ani) {
    RGB_t color = ani->colors[ani->color_idx];
    uint8_t led_idx = frame->direction ? NR_LEDS - 1 - frame->cur_idx
                                       : frame->cur_idx;
    // Squaring the fade value makes brightness drop faster than a linear fade.
    led_arr[led_idx] = COLOR_SCALE_QUADRATIC(color, frame->frame_value);

    // Once this LED is dim, turn it off and start the next LED at full brightness.
    if (frame->frame_value <= 8) {
        led_arr[led_idx] = COLOR_BLACK;
        frame->frame_value = 255;
        uint8_t next_idx = frame->cur_idx + frame->frame_step;
        frame->cur_idx = next_idx % NR_LEDS;

        // Change color after the moving LED completes a pass across the strip.
        if (next_idx >= NR_LEDS) {
            ani->color_idx = (ani->color_idx + 1) % ani->num_colors;
        }
    } else {
        // Step toward zero for the next render.
        frame->frame_value -= 8;
    }
}

// NEO_COLOR_FLASHING
void Neo_render_colorFlashing(WS2812_frame_t* frame, animation_color_t* ani) {
    uint8_t phase = frame->frame_value;
    uint8_t edge_dist = (phase < 128) ? phase : (255 - phase);
    RGB_t color = ani->colors[ani->color_idx];

    RGB_t faded_color = COLOR_SCALE_QUADRATIC(color, (uint16_t)edge_dist << 1);
    for (int i=0; i < NR_LEDS; i++)
        led_arr[i] = faded_color;

    frame->frame_value = phase + 3;
    if (frame->frame_value < phase) {
        ani->color_idx = (ani->color_idx + 1) % ani->num_colors;
    }
}

// NEO_RAINBOW
void Neo_render_rainbow(WS2812_frame_t* frame, animation_color_t* ani) {
    (void)ani;
    // Three 64-step ramps make a 192-step RGB color wheel.
    uint16_t hue = frame->cur_idx;
    const uint16_t hue_step = NR_LEDS <= 192 ? 192 / NR_LEDS : 1;

    for (uint16_t i = 0; i < NR_LEDS; i++) {
        uint16_t led_idx = frame->direction ? i : NR_LEDS - 1 - i;
        if (hue < 64) {
            led_arr[led_idx] = MAKE_COLOR_RGB(63 - hue, hue, 0);
        } else if (hue < 128) {
            uint8_t ramp = hue - 64;
            led_arr[led_idx] = MAKE_COLOR_RGB(0, 63 - ramp, ramp);
        } else {
            uint8_t ramp = hue - 128;
            led_arr[led_idx] = MAKE_COLOR_RGB(ramp, 0, 63 - ramp);
        }
        hue += hue_step;
        if (hue >= 192) hue -= 192;
    }

    // Shift the color wheel for the next frame.
    int16_t next_idx = frame->cur_idx + frame->frame_step;
    if (next_idx >= 192) next_idx -= 192;
    if (next_idx < 0) next_idx += 192;
    frame->cur_idx = next_idx;
}

typedef void (*NeoAnimationFn)(WS2812_frame_t*, animation_color_t*);

NeoAnimationFn neo_animation = Neo_render_colorFlashing;

void Neo_loadCommand(uint8_t cmd) {
	while (WS2812BLEDInUse) { }
    printf("Neo_loadCommand: %02X\n", cmd);
    // leds_frame.direction = 1;
    leds_frame.frame_interval_ticks = 50000;

    switch (cmd) {
        case NEO_COLOR_CHASE:
            leds_frame.frame_value = 3;
            neo_animation = Neo_render_colorChase;
            break;
        case NEO_SOLO_COLOR_CHASE:
            neo_animation = Neo_render_soloColorChase;
            break;
        case NEO_COLOR_FADE:
            leds_frame.frame_value = 5;
            neo_animation = Neo_render_colorFade;
            break;
        case NEO_SOLO_COLOR_FADE:
            leds_frame.frame_interval_ticks = 200;
            neo_animation = Neo_render_soloColorFade;
            break;
        case NEO_COLOR_FLASHING:
            leds_frame.frame_interval_ticks = 200;
            leds_frame.frame_value = 0;
            neo_animation = Neo_render_colorFlashing;
            break;
        case NEO_RAINBOW:
            leds_frame.frame_interval_ticks = 400;
            neo_animation = Neo_render_rainbow;
            break;
        default:
            leds_frame.frame_interval_ticks = 200;
            leds_frame.frame_value = 0;
            neo_animation = Neo_render_colorFlashing;
            break;
    }

    leds_frame.is_enabled = 1;
    leds_frame.cur_idx = 0;
    leds_frame.last_update_ticks = funSysTick32();

    color_ani.color_idx = 0;
    memset(led_arr, 0, sizeof(led_arr));
}

uint32_t WS2812BLEDCallback(int ledIdx){
    uint32_t now = funSysTick32();

    if (now - leds_frame.last_update_ticks > leds_frame.frame_interval_ticks) {
        leds_frame.last_update_ticks = now;
        uint32_t start_ticks = funSysTick32();
        neo_animation(&leds_frame, &color_ani);
        neo_render_ticks_total += funSysTick32() - start_ticks;
        neo_render_calls++;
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
