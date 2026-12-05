#include "ch32fun.h"
#include <stdio.h>

#define WS2812DMA_IMPLEMENTATION
#define WSGRB // For SK6805-EC15
#include "ws2812b_dma_spi_led_driver.h"
#include "util_colors.h"

#define WS2812_TICKS_PER_MS (FUNCONF_SYSTEM_CORE_CLOCK / 1000u)

#ifndef NEO_BENCHMARK
#define NEO_BENCHMARK 0
#endif

typedef struct {
    uint32_t frame_interval_ticks;
    uint32_t last_update_ticks;
    int8_t frame_step;          // Step for moving LEDs
    uint8_t frame_value;        // Value for each frame
    uint8_t spacing;            // Dark LEDs between color groups

    uint8_t is_enabled;
    uint8_t direction;
    uint8_t cur_idx;            // Current LED index
} WS2812_frame_t;

typedef struct {
    RGB_t* colors;          // Array of colors to cycle through
    uint8_t num_colors;     // Number of colors in the array
    uint8_t color_idx;      // Current color index
} animation_color_t;

typedef struct {
    uint8_t param1;
    uint8_t param2;
} NeoConfig;

NeoConfig neo_config = { .param1 = 0, .param2 = 200 };


typedef enum {
    NEO_COLOR_CHASE = 0x01,
    NEO_SOLO_COLOR_CHASE = 0x02,
    NEO_COLOR_FADE = 0x03,
    NEO_SOLO_COLOR_FADE = 0x04,
    NEO_COLOR_FLASHING = 0x05,
    NEO_RAINBOW = 0x06,
    NEO_RAINBOW_BAND = 0x07,
    NEO_RAINBOW_RANGE = 0x08,
    NEO_COLOR_FLICKER = 0x09,
    NEO_LIGHT_BLOB = 0x0A,
    NEO_REPEATING_COLOR_FADE = 0x0B,
} Neo_Event_e;

Neo_Event_e Neo_Event_list[] = {
    NEO_COLOR_CHASE,
    NEO_SOLO_COLOR_CHASE,
    NEO_COLOR_FADE,
    NEO_SOLO_COLOR_FADE,
    NEO_COLOR_FLASHING,
    NEO_RAINBOW,
    NEO_RAINBOW_BAND,
    NEO_RAINBOW_RANGE,
    NEO_COLOR_FLICKER,
    NEO_LIGHT_BLOB,
    NEO_REPEATING_COLOR_FADE
};

RGB_t led_arr[NR_LEDS] = {0};

WS2812_frame_t leds_frame = {
    .frame_interval_ticks = 70u * WS2812_TICKS_PER_MS,
    .frame_step = 1,            // Move one LED at a time
    .frame_value = 1,
    .is_enabled = 0,

    .cur_idx = 0,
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

#if NEO_BENCHMARK
volatile uint32_t neo_render_ticks_total = 0;
volatile uint32_t neo_render_calls = 0;
#endif

// NEO_COLOR_CHASE
// direction: selects which end of the strip the color pattern starts from.
// frame_step: number of LEDs the pattern shifts each frame.
// frame_value: number of adjacent LEDs assigned to each color.
// spacing: number of dark LEDs between color groups.
void neo_full_colorChase(WS2812_frame_t* frame, animation_color_t* ani, void* context) {
    (void)context;
    // A group's total repeat width includes its lit LEDs and the dark gap.
    uint16_t group_length = MAX(1, frame->frame_value);
    uint16_t group_period = group_length + frame->spacing;

    for (int i=0; i < NR_LEDS; i++) {
        uint16_t led_idx = frame->direction ? i : (NR_LEDS - 1 - i);
        uint16_t pattern_idx = led_idx + frame->cur_idx;
        uint16_t group_offset = pattern_idx % group_period;

        if (group_offset < group_length) {
            // Lit groups cycle through the configured colors.
            uint16_t color_group_idx = pattern_idx / group_period;
            led_arr[i] = ani->colors[color_group_idx % ani->num_colors];
        } else {
            // Positions after the lit group are the configured dark spacing.
            led_arr[i] = COLOR_BLACK;
        }
    }
    // Shift the whole pattern for the next frame.
    frame->cur_idx += frame->frame_step;
}

// NEO_SOLO_COLOR_CHASE
// direction: selects which end of the strip the moving group starts from.
// frame_step: number of LEDs the group advances each frame.
// frame_value: number of LEDs lit in the moving group.
// spacing: nonzero clears the LED trailing the moving group.
void neo_partial_colorChase(WS2812_frame_t* frame, animation_color_t* ani, void* context) {
    (void)context;
    uint16_t length = frame->frame_value;

    // Remove the LED that falls behind the moving group.
    uint16_t tail_idx = (frame->cur_idx + NR_LEDS - length) % NR_LEDS;
    uint16_t head_idx = frame->cur_idx;
    if (frame->direction) {
        tail_idx = NR_LEDS - 1 - tail_idx;
        head_idx = NR_LEDS - 1 - head_idx;
    }
    // Example: with 8 LEDs and a group length of 3, 3 < 8, so clear the tail LED.
    // Also clear the tail when spacing explicitly requests a gap.
    if (frame->spacing > 0)
        led_arr[tail_idx] = COLOR_BLACK;
    led_arr[head_idx] = ani->colors[ani->color_idx];

    // update next index
    uint8_t next_idx = frame->cur_idx + frame->frame_step;
    frame->cur_idx = next_idx % NR_LEDS;

    if (next_idx >= NR_LEDS) {
        ani->color_idx = (ani->color_idx + 1) % ani->num_colors;
    }
}

// NEO_COLOR_FADE
// direction: selects which way the fading trail moves.
// frame_step: number of LEDs the trail advances each frame.
// frame_value: length of the fading trail in LEDs.
void neo_partial_colorFade(WS2812_frame_t* frame, animation_color_t* ani, void* context) {
    (void)context;
    RGB_t color = ani->colors[ani->color_idx];
    uint16_t length = frame->frame_value;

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
        if (length > 1 && i == length - 1) {
            // Keep only the final LED faintly visible.
            led_arr[led_idx] = MAKE_COLOR_RGB(color.R != 0, color.G != 0, color.B != 0);
        } else {
            led_arr[led_idx] = COLOR_SCALE_QUADRATIC(color, scale);
        }
        scale -= scale_step;
    }

    // Move the head and select the next color after a full pass.
    uint8_t next_idx = frame->cur_idx + frame->frame_step;
    frame->cur_idx = next_idx % NR_LEDS;

    if (next_idx >= NR_LEDS) {
        ani->color_idx = (ani->color_idx + 1) % ani->num_colors;
    }
}

// NEO_REPEATING_COLOR_FADE
// direction: selects which way the fading trail moves.
// frame_step: number of LEDs the trail advances each frame.
// frame_value: length of the fading trail in LEDs.
// config->param1: number of dark LEDs between fade groups.
void Neo_render_repeatingColorFade(WS2812_frame_t* frame, animation_color_t* ani, void* context) {
    const NeoConfig* config = (const NeoConfig*)context;
    RGB_t color = ani->colors[ani->color_idx];
    uint16_t length = MAX(1, MIN(frame->frame_value, NR_LEDS));
    uint16_t spacing = (config != NULL) ? MAX(config->param1, 0) : 0;
    uint16_t max_spacing = (NR_LEDS > length) ? (NR_LEDS - length - 1) : 0;
    spacing = MIN(spacing, max_spacing);

    uint16_t period = length + spacing + 1;
    // The current phase shifts every repeated group together.
    uint16_t offset = frame->cur_idx % period;

    // Precompute the quadratic fade levels; the following period pixel stays black.
    RGB_t fade_colors[NR_LEDS];
    for (uint16_t i = 0; i < length; i++) {
        uint16_t remaining = length - i;
        uint16_t scale = length == 1 ? 256 : (256u * remaining * remaining)
                                            / ((uint32_t)length * length);
        fade_colors[i] = COLOR_SCALE(color, scale);
    }

    uint16_t fade_idx = offset;
    // Repeat the fade trail and its gap across the entire strip.
    for (uint16_t i = 0; i < NR_LEDS; i++) {
        uint16_t led_idx = frame->direction ? i : (NR_LEDS - 1 - i);
        // Use the fade table inside each trail and black for its gap.
        led_arr[led_idx] = fade_idx < length ? fade_colors[fade_idx] : COLOR_BLACK;
        fade_idx++;
        if (fade_idx == period) fade_idx = 0;
    }

    // Advance by frame_step LEDs, defaulting to one LED per frame.
    uint16_t step = MAX(frame->frame_step, 1);
    frame->cur_idx = (offset + step) % period;
}

// NEO_SOLO_COLOR_FADE
// direction: selects which end of the strip the fade starts from.
// frame_step: number of LEDs to advance after each LED fades out.
// config->param1: number of LEDs fading together (0 uses one LED).
// frame_value: shared brightness of the fading LEDs (updated by this renderer).
void Neo_render_soloColorFade(WS2812_frame_t* frame, animation_color_t* ani, void* context) {
    const NeoConfig* config = (const NeoConfig*)context;
    RGB_t color = ani->colors[ani->color_idx];
    uint8_t fade_pixels = config != NULL ? config->param1 : 1;
    fade_pixels = MAX(1, MIN(fade_pixels, NR_LEDS));

    uint8_t advance_trail = frame->frame_value <= 8;
    // All trail LEDs share one brightness, so calculate the scaled color once.
    RGB_t faded_color = advance_trail ? COLOR_BLACK
                                    : COLOR_SCALE_QUADRATIC(color, frame->frame_value);
    uint16_t led_idx = frame->direction ? NR_LEDS - 1 - frame->cur_idx
                                        : frame->cur_idx;

    for (uint16_t i = 0; i < fade_pixels; i++) {
        // Clear the trail in place on the frame it advances; otherwise draw it.
        led_arr[led_idx] = faded_color;
        // Walk the strip with wrap checks instead of dividing each index with modulo.
        if (frame->direction)
            led_idx = (led_idx == 0) ? NR_LEDS - 1 : led_idx - 1;
        else
            led_idx = (led_idx + 1 == NR_LEDS) ? 0 : led_idx + 1;
    }

    // Once the trail is dim, start it at the next position.
    if (advance_trail) {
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
// frame_value: current brightness phase (updated by this renderer).
void Neo_render_colorFlashing(WS2812_frame_t* frame, animation_color_t* ani, void* context) {
    (void)context;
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

// NEO_COLOR_FLICKER
// Random colors fade independently on each LED; frame settings do not affect the pattern.
void Neo_render_colorFlicker(WS2812_frame_t* frame, animation_color_t* ani, void* context) {
    (void)frame;
    (void)ani;
    (void)context;
    static uint32_t random_state = 0xA5C39E17u;
    static RGB_t target[NR_LEDS];
    static uint8_t frames_left[NR_LEDS];

    for (uint16_t i = 0; i < NR_LEDS; i++) {
        if (frames_left[i] == 0) {
            random_state ^= random_state << 13;
            random_state ^= random_state >> 17;
            random_state ^= random_state << 5;
            RGB_t color = MAKE_COLOR_RGB(random_state >> 16, random_state >> 8, random_state);
            uint16_t brightness = 64u + (((random_state >> 24) * 3u) >> 2);
            target[i] = COLOR_SCALE(color, brightness);
            frames_left[i] = 4u + (random_state & 7u);
        }
        frames_left[i]--;

        // Blend toward each LED's target instead of jumping to it.
        led_arr[i].R = (3u * led_arr[i].R + target[i].R) >> 2;
        led_arr[i].G = (3u * led_arr[i].G + target[i].G) >> 2;
        led_arr[i].B = (3u * led_arr[i].B + target[i].B) >> 2;
    }
}

// NEO_LIGHT_BLOB
// A random colored blob fades in and out; frame settings do not affect the pattern.
void Neo_render_lightBlob(WS2812_frame_t* frame, animation_color_t* ani, void* context) {
    (void)frame;
    (void)ani;
    (void)context;
    static uint32_t random_state = 0x73A91C5Du;
    static uint8_t phase = 0;
    static uint16_t center;
    static uint8_t radius;
    static RGB_t color;

    // Pick a new location and color only when the previous blob has faded out.
    if (phase == 0) {
        random_state ^= random_state << 13;
        random_state ^= random_state >> 17;
        random_state ^= random_state << 5;
        center = random_state % NR_LEDS;
        radius = 2u + ((random_state >> 8) % 3u);
        color = MAKE_COLOR_RGB(random_state >> 16, random_state >> 8, random_state);
    }

    uint16_t fade = phase < 128 ? phase * 2u : (255u - phase) * 2u;
    for (uint16_t i = 0; i < NR_LEDS; i++) {
        uint16_t distance = i > center ? i - center : center - i;
        uint16_t brightness = distance <= radius
                            ? fade * (radius + 1u - distance) / (radius + 1u)
                            : 0;
        led_arr[i] = COLOR_SCALE(color, brightness);
    }
    phase += 8;
}

// Rainbow animations
static inline RGB_t Neo_colorFromHue(uint16_t hue) {
    uint16_t ramp = hue * 3;
    if (hue < 85) return MAKE_COLOR_RGB(255 - ramp, ramp, 0);
    if (hue < 170) {
        ramp -= 255;
        return MAKE_COLOR_RGB(0, 255 - ramp, ramp);
    }
    ramp -= 510;
    return MAKE_COLOR_RGB(ramp, 0, 255 - ramp);
}

// NEO_RAINBOW_BAND
// direction: selects which end of the strip the band enters from.
// frame_step: number of LEDs the band advances each frame.
// hue_range: colors spread across the band; band length is half the strip.
void Neo_render_rainbowBand(WS2812_frame_t* frame, animation_color_t* ani, void* context) {
    (void)ani;
    const NeoConfig* config = (const NeoConfig*)context;
    const uint16_t band_length = NR_LEDS / 2;

    for (uint16_t i = 0; i < NR_LEDS; i++) {
        uint16_t led_idx = frame->direction ? NR_LEDS - 1 - i : i;
        int16_t position = (int16_t)i + band_length - frame->cur_idx;
        if (position < 0 || position >= band_length) {
            led_arr[led_idx] = COLOR_BLACK;
            continue;
        }

        uint16_t offset = position * config->param2 / (band_length - 1);
        uint16_t hue = config->param1 + offset;
        if (hue >= 255) hue -= 255;
        RGB_t color = Neo_colorFromHue(hue);

        // Fade the first and last two LEDs into the dark background.
        uint16_t edge = MIN(position, band_length - 1 - position);
        led_arr[led_idx] = COLOR_SCALE(color, MIN(edge * 128u, 255u));
    }

    // Move the band off the end, then start it again at the beginning.
    int16_t next_idx = frame->cur_idx + frame->frame_step;
    if (next_idx >= NR_LEDS + band_length) next_idx = 0;
    if (next_idx < 0) next_idx = NR_LEDS + band_length - 1;
    frame->cur_idx = next_idx;
}

// NEO_RAINBOW
// direction: selects the order of colors along the strip.
// frame_step: number of hue steps the gradient scrolls each frame.
// hue_range: hue span shown across the full strip at one moment.
void Neo_render_rainbow(WS2812_frame_t* frame, animation_color_t* ani, void* context) {
    (void)ani;
    const NeoConfig* config = (const NeoConfig*)context;
    const uint16_t width = NR_LEDS > 1 ? NR_LEDS - 1 : 1;

    for (uint16_t i = 0; i < NR_LEDS; i++) {
        // Cover the full selected hue range from one end of the strip to the other.
        uint16_t offset = i * config->param2 / width;
        int16_t hue = config->param1 + offset - frame->cur_idx;
        if (hue < 0) hue += 255;
        if (hue >= 255) hue -= 255;
        uint16_t led_idx = frame->direction ? NR_LEDS - 1 - i : i;
        led_arr[led_idx] = Neo_colorFromHue(hue);
    }

    // Scroll the gradient through the color wheel without reversing direction.
    int16_t next_idx = frame->cur_idx + frame->frame_step;
    if (next_idx >= 255) next_idx -= 255;
    if (next_idx < 0) next_idx += 255;
    frame->cur_idx = next_idx;
}

// NEO_RAINBOW_RANGE: scroll a full-strip gradient within the selected hues.
// direction: selects the order of colors along the strip.
// frame_step: number of LED positions the gradient scrolls each frame.
// hue_range: limits the colors to a rising and falling gradient.
void Neo_render_rainbowRange(WS2812_frame_t* frame, animation_color_t* ani, void* context) {
    (void)ani;
    const NeoConfig* config = (const NeoConfig*)context;
    const uint16_t width = NR_LEDS > 1 ? NR_LEDS - 1 : 1;
    const uint16_t period = 2u * width;

    for (uint16_t i = 0; i < NR_LEDS; i++) {
        // A rising and falling gradient joins smoothly as it scrolls.
        uint16_t position = (i + period - frame->cur_idx) % period;
        uint16_t distance = position <= width ? position : period - position;
        uint16_t offset = distance * config->param2 / width;
        uint16_t hue = config->param1 + offset;
        if (hue >= 255) hue -= 255;
        uint16_t led_idx = frame->direction ? NR_LEDS - 1 - i : i;
        led_arr[led_idx] = Neo_colorFromHue(hue);
    }

    int16_t next_idx = frame->cur_idx + frame->frame_step;
    if (next_idx >= period) next_idx -= period;
    if (next_idx < 0) next_idx += period;
    frame->cur_idx = next_idx;
}

typedef void (*NeoAnimationFn)(WS2812_frame_t*, animation_color_t*, void*);

NeoAnimationFn neo_animation = Neo_render_colorFlashing;

void Neo_loadAnimation(
    NeoAnimationFn animation, NeoConfig animation_config,
    uint8_t reset_state
) {
    if (animation == NULL) return;
    neo_animation = animation;
    neo_config = animation_config;
    leds_frame.is_enabled = 1;

    if (reset_state) {
        leds_frame.cur_idx = 0;
        leds_frame.last_update_ticks = funSysTick32();
        color_ani.color_idx = 0;
        memset(led_arr, 0, sizeof(led_arr));
    }
}

void Neo_loadCommand(uint8_t cmd) {
	while (WS2812BLEDInUse) { }
    printf("Neo_loadCommand: %02X\n", cmd);
    leds_frame.frame_interval_ticks = 50000;
    NeoAnimationFn animation = Neo_render_colorFlashing;

    switch (cmd) {
        case NEO_COLOR_CHASE:
            leds_frame.frame_value = 3;
            leds_frame.spacing = 0;
            animation = neo_full_colorChase;
            break;
        case NEO_SOLO_COLOR_CHASE:
            leds_frame.frame_value = 1;
            animation = neo_partial_colorChase;
            break;
        case NEO_COLOR_FADE:
            leds_frame.frame_value = 5;
            animation = neo_partial_colorFade;
            break;
        case NEO_REPEATING_COLOR_FADE:
            leds_frame.frame_value = 4;
            leds_frame.frame_step = 1;
            animation = Neo_render_repeatingColorFade;
            break;
        case NEO_SOLO_COLOR_FADE:
            leds_frame.frame_interval_ticks = 200;
            animation = Neo_render_soloColorFade;
            break;
        case NEO_COLOR_FLASHING:
            leds_frame.frame_interval_ticks = 200;
            leds_frame.frame_value = 0;
            animation = Neo_render_colorFlashing;
            break;
        case NEO_RAINBOW:
            leds_frame.frame_step = 1;
            leds_frame.frame_interval_ticks = 700;
            animation = Neo_render_rainbow;
            break;
        case NEO_RAINBOW_BAND:
            leds_frame.frame_step = 1;
            leds_frame.frame_interval_ticks = 50000;
            animation = Neo_render_rainbowBand;
            break;
        case NEO_RAINBOW_RANGE:
            leds_frame.frame_step = 1;
            leds_frame.frame_interval_ticks = 20 * WS2812_TICKS_PER_MS;
            animation = Neo_render_rainbowRange;
            break;
        case NEO_COLOR_FLICKER:
            leds_frame.frame_interval_ticks = 60u * WS2812_TICKS_PER_MS;
            animation = Neo_render_colorFlicker;
            break;
        case NEO_LIGHT_BLOB:
            leds_frame.frame_interval_ticks = 1 * WS2812_TICKS_PER_MS;
            animation = Neo_render_lightBlob;
            break;
        default:
            leds_frame.frame_interval_ticks = 200;
            leds_frame.frame_value = 0;
            break;
    }

    if (cmd == NEO_SOLO_COLOR_CHASE || cmd == NEO_COLOR_FADE || cmd == NEO_REPEATING_COLOR_FADE) {
        // Clamp length to 1..NR_LEDS.
        leds_frame.frame_value = MIN(leds_frame.frame_value, NR_LEDS);
        leds_frame.frame_value = MAX(leds_frame.frame_value, 1);
    }

    Neo_loadAnimation(animation, neo_config, 1);
}

uint32_t WS2812BLEDCallback(int ledIdx){
    uint32_t now = funSysTick32();

    if (now - leds_frame.last_update_ticks > leds_frame.frame_interval_ticks) {
        leds_frame.last_update_ticks = now;
#if NEO_BENCHMARK
        uint32_t start_ticks = funSysTick32();
#endif
        if (neo_animation != NULL) {
            neo_animation(&leds_frame, &color_ani, &neo_config);
        }
#if NEO_BENCHMARK
        neo_render_ticks_total += funSysTick32() - start_ticks;
        neo_render_calls++;
#endif
    }

    return led_arr[ledIdx].packed;
}

void Neo_task(void) {
    static uint32_t last_task_tick = 0;
    uint32_t now = funSysTick32();
    if ((now - last_task_tick) < 10 * WS2812_TICKS_PER_MS) return;
    last_task_tick = now;

#if NEO_BENCHMARK
    static uint32_t last_benchmark_tick = 0;
    if ((now - last_benchmark_tick) >= 10000000) {
        uint32_t calls = neo_render_calls;
        uint32_t ticks = neo_render_ticks_total;
        uint32_t average_ticks = calls ? ticks / calls : 0;
        printf("Neo render: calls=%lu total_ticks=%lu average_ticks=%lu\n",
               (unsigned long)calls,
               (unsigned long)ticks,
               (unsigned long)average_ticks);
        neo_render_calls = 0;
        neo_render_ticks_total = 0;
        last_benchmark_tick = now;
    }
#endif

    if (WS2812BLEDInUse || leds_frame.is_enabled == 0) return;
    WS2812BDMAStart(NR_LEDS);
}
