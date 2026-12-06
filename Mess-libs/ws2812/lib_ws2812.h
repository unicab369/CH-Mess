#ifndef LIB_WS2812_H
#define LIB_WS2812_H

// Shared WS2812 color, frame, buffer, and animation-rendering code.
#include "ch32fun.h"
#include <stdio.h>
#include <string.h>
#include "util_colors.h"

#ifndef NR_LEDS
#define NR_LEDS 24
#endif

#define WS2812_TICKS_PER_MS (FUNCONF_SYSTEM_CORE_CLOCK / 1000u)

#ifndef NEO_BENCHMARK
#define NEO_BENCHMARK 0
#endif

typedef struct {
    uint8_t param1;
    uint8_t param2;
} neo_option_t;

typedef struct {
    RGB_t* colors;          // Array of colors to cycle through
    uint8_t num_colors;     // Number of colors in the array
    uint8_t color_idx;      // Current color index
} animation_color_t;

typedef struct WS2812_frame WS2812_frame_t;
typedef void (*NeoAnimationFn)(WS2812_frame_t*);

struct WS2812_frame {
    uint32_t frame_interval_ticks;
    uint32_t last_update_ticks;
    int8_t frame_step;          // Step for moving LEDs
    uint8_t frame_value;        // Value for each frame
    uint8_t range;              // LEDs in each moving block
    uint8_t spacing;            // Dark LEDs between color groups

    uint8_t is_enabled;
    uint8_t direction;
    uint8_t cur_idx;            // Current LED index
    const neo_option_t* option; // Pointer to animation-specific settings.
    animation_color_t* color_state; // Pointer to animation color state.
    NeoAnimationFn animation;   // Renderer loaded by Neo_loadAnimation.
};

neo_option_t neo_option = { .param1 = 0, .param2 = 200 };

RGB_t led_arr[NR_LEDS] = {0};

RGB_t color_arr[] = {
    COLOR_RED_LOW, COLOR_GREEN_LOW, COLOR_BLUE_LOW
};

animation_color_t color_ani = {
    .colors = color_arr,
    .num_colors = sizeof(color_arr)/sizeof(RGB_t),
    .color_idx = 0,
};

WS2812_frame_t leds_frame = {
    .frame_interval_ticks = 70u * WS2812_TICKS_PER_MS,
    .frame_step = 1,            // Move one LED at a time
    .frame_value = 1,
    .range = 1,
    .is_enabled = 0,

    .cur_idx = 0,
    .last_update_ticks = 0,
    .option = &neo_option,
    .color_state = &color_ani,
};

#if NEO_BENCHMARK
volatile uint32_t neo_render_ticks_total = 0;
volatile uint32_t neo_render_calls = 0;
#endif

// direction: selects which end of the strip the color pattern starts from.
// frame_step: number of LEDs the pattern shifts each frame.
// frame_value: number of adjacent LEDs assigned to each color.
// spacing: number of dark LEDs between color groups.
// option->param1: brightness of the lit LEDs next to black gaps (0-255).
void neo_full_colorChase(WS2812_frame_t* frame) {
    // A group's total repeat width includes its lit LEDs and the dark gap.
    uint16_t group_length = MAX(1, frame->frame_value);
    uint16_t group_period = group_length + frame->spacing;

    for (int i=0; i < NR_LEDS; i++) {
        uint16_t led_idx = frame->direction ? i : (NR_LEDS - 1 - i);
        uint16_t pattern_idx = led_idx + frame->cur_idx;
        uint16_t group_offset = pattern_idx % group_period;

        if (group_offset < group_length) {
            // Lit groups cycle through the configured colors.
            RGB_t color = frame->color_state->colors[
                (pattern_idx / group_period) % frame->color_state->num_colors
            ];
            uint8_t next_to_gap = frame->spacing > 0 &&
                                (group_offset == 0 || group_offset == group_length - 1);
            led_arr[i] = next_to_gap ? COLOR_SCALE(color, frame->option->param1)
                                    : color;
        } else {
            // Positions after the lit group are the configured dark spacing.
            led_arr[i] = COLOR_BLACK;
        }
    }
    // Shift the whole pattern for the next frame.
    frame->cur_idx += frame->frame_step;
}

// direction: selects the end where each moving block starts.
// frame_step: number of LEDs the block advances each frame.
// frame_value: occupied span at the far end, including gaps.
// range: number of LEDs in each block (0 uses one LED).
// spacing: number of black LEDs between parked blocks.
void neo_full_colorStack(WS2812_frame_t* frame) {
    uint16_t occupied = frame->frame_value;
    uint16_t gap = occupied > 0 ? frame->spacing : 0;

    // Clear when there is no room for another block beyond the next gap.
    if (occupied >= NR_LEDS || gap >= NR_LEDS - occupied) {
        memset(led_arr, 0, sizeof(led_arr));
        frame->cur_idx = 0;
        frame->frame_value = 0;
        return;
    }

    RGB_t color = frame->color_state->colors[frame->color_state->color_idx];
    uint16_t step = MAX(frame->frame_step, 1);
    uint16_t block_size = MIN(MAX(frame->range, 1), NR_LEDS - occupied - gap);
    uint16_t target = NR_LEDS - occupied - gap - block_size;
    uint16_t position = MIN(frame->cur_idx, target);

    // Remove only the block's previous position; parked blocks stay lit.
    if (position > 0) {
        uint16_t previous = position - 1 - ((position - 1) % step);

        for (uint16_t i = 0; i < block_size; i++) {
            uint16_t led_idx = previous + i;
            uint16_t physical_idx = frame->direction ? (NR_LEDS - 1 - led_idx) : led_idx;
            led_arr[physical_idx] = COLOR_BLACK;
        }
    }

    // Move the block toward the next free place beside the parked blocks.
    for (uint16_t i = 0; i < block_size; i++) {
        uint16_t led_idx = position + i;
        uint16_t physical_idx = frame->direction ? (NR_LEDS - 1 - led_idx) : led_idx;
        led_arr[physical_idx] = color;
    }

    if (position == target) {
        frame->frame_value = occupied + gap + block_size;
        frame->cur_idx = 0;
    } else {
        frame->cur_idx = MIN(position + step, target);
    }
}

// direction: selects which end of the strip the moving group starts from.
// frame_step: number of LEDs the group advances each frame.
// frame_value: number of LEDs lit in the moving group.
// spacing: nonzero clears the LED trailing the moving group.
void neo_partial_colorChase(WS2812_frame_t* frame) {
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
    led_arr[head_idx] = frame->color_state->colors[frame->color_state->color_idx];

    // update next index
    uint8_t next_idx = frame->cur_idx + frame->frame_step;
    frame->cur_idx = next_idx % NR_LEDS;

    if (next_idx >= NR_LEDS) {
        frame->color_state->color_idx = (frame->color_state->color_idx + 1) % frame->color_state->num_colors;
    }
}

// direction: selects which way the fading trail moves.
// frame_step: number of LEDs the trail advances each frame.
// frame_value: length of the fading trail in LEDs.
// spacing: number of dark LEDs between fade groups.
void neo_full_colorFade(WS2812_frame_t* frame) {
    RGB_t color = frame->color_state->colors[frame->color_state->color_idx];
    uint16_t length = MAX(1, MIN(frame->frame_value, NR_LEDS));
    uint16_t max_spacing = (NR_LEDS > length) ? (NR_LEDS - length - 1) : 0;
    uint16_t spacing = MIN(frame->spacing, max_spacing);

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

// direction: selects which way the fading trail moves.
// frame_step: number of LEDs the trail advances each frame.
// frame_value: length of the fading trail in LEDs.
void neo_partial_colorFade(WS2812_frame_t* frame) {
    RGB_t color = frame->color_state->colors[frame->color_state->color_idx];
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
        frame->color_state->color_idx = (frame->color_state->color_idx + 1) % frame->color_state->num_colors;
    }
}

// direction: selects which end of the strip the fade starts from.
// frame_step: number of LEDs to advance after each LED fades out.
// spacing: number of LEDs fading together (0 uses one LED).
// frame_value: shared brightness of the fading LEDs (updated by this renderer).
void neo_solo_colorFade(WS2812_frame_t* frame) {
    RGB_t color = frame->color_state->colors[frame->color_state->color_idx];
    uint8_t fade_pixels = frame->spacing;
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
        // Walk behind the moving head, wrapping at either end of the strip.
        if (frame->direction)
            led_idx = (led_idx + 1 == NR_LEDS) ? 0 : led_idx + 1;
        else
            led_idx = (led_idx == 0) ? NR_LEDS - 1 : led_idx - 1;
    }

    // Once the trail is dim, start it at the next position.
    if (advance_trail) {
        frame->frame_value = 255;
        uint8_t next_idx = frame->cur_idx + frame->frame_step;
        frame->cur_idx = next_idx % NR_LEDS;

        // Change color after the moving LED completes a pass across the strip.
        if (next_idx >= NR_LEDS) {
            frame->color_state->color_idx = (frame->color_state->color_idx + 1) % frame->color_state->num_colors;
        }
    } else {
        // Step toward zero for the next render.
        frame->frame_value -= 8;
    }
}

// frame_value: current brightness phase (updated by this renderer).
void neo_full_colorFlashing(WS2812_frame_t* frame) {
    uint8_t phase = frame->frame_value;
    uint8_t edge_dist = (phase < 128) ? phase : (255 - phase);
    RGB_t color = frame->color_state->colors[frame->color_state->color_idx];

    RGB_t faded_color = COLOR_SCALE_QUADRATIC(color, (uint16_t)edge_dist << 1);
    for (int i=0; i < NR_LEDS; i++)
        led_arr[i] = faded_color;

    frame->frame_value = phase + 3;
    if (frame->frame_value < phase) {
        frame->color_state->color_idx = (frame->color_state->color_idx + 1) % frame->color_state->num_colors;
    }
}

// cur_idx: starting LED on the strip.
// frame_step: radius advance per frame.
// spacing: 0 leaves skipped radii black; nonzero fills them with the animation color.
// direction: 0 repeats expansion; 1 repeats contraction.
// frame_value: current radius, updated on each frame.
void neo_full_colorExpand(WS2812_frame_t* frame) {
    uint16_t center = MIN(frame->cur_idx, NR_LEDS - 1);
    uint16_t max_radius = MAX(center, NR_LEDS - 1 - center);
    uint16_t step = MAX(frame->frame_step, 1);
    RGB_t color = frame->color_state->colors[frame->color_state->color_idx];

    // Start expansion from a blank strip or contraction from a filled strip.
    if (frame->frame_value == UINT8_MAX) {
        frame->frame_value = max_radius;

        if (frame->direction) {
            uint8_t fill_gaps = frame->spacing > 0;

            // Prepare the spaced or solid strip before contracting.
            for (uint16_t i = 0; i < NR_LEDS; i++) {
                uint16_t distance = i > center ? i - center : center - i;
                led_arr[i] = fill_gaps || distance % step == 0 || distance == max_radius
                           ? color : COLOR_BLACK;
            }
        } else {
            // Leave the first frame of the next expansion completely empty.
            memset(led_arr, 0, sizeof(led_arr));
            frame->frame_value++;
        }
        return;
    }

    // Show the origin alone between the empty frame and the first radius step.
    if (!frame->direction && frame->frame_value == max_radius + 1) {
        // Delay lighting LED 0 until the first expansion step when it is the origin.
        if (frame->cur_idx != 0) led_arr[center] = color;
        frame->frame_value = 0;
        return;
    }

    uint16_t radius = frame->frame_value;
    uint16_t next_radius;
    uint16_t first_radius;
    uint16_t last_radius;
    RGB_t edge_color;

    if ((!frame->direction && radius >= max_radius) ||
        (frame->direction && radius == 0)
    ) {
        // Start a new cycle with the next color after reaching the endpoint.
        // Clear the final center LED so the completed contraction is empty.
        if (frame->direction)
            led_arr[center] = COLOR_BLACK;
        frame->frame_value = UINT8_MAX;
        frame->color_state->color_idx = (frame->color_state->color_idx + 1) %
                                        frame->color_state->num_colors;
        return;
    }

    if (frame->direction) {
        // Contract by one step, clearing the radius range that falls behind.
        next_radius = radius > step ? radius - step : 0;
        first_radius = next_radius + 1;
        last_radius = radius;
        edge_color = COLOR_BLACK;
    } else {
        // Expand by one step, optionally filling every radius along the way.
        next_radius = (step >= max_radius - radius) ? max_radius
                                                    : (radius + step);
        // fill gap
        first_radius = (frame->spacing > 0) ? radius + 1 : next_radius;
        // Include LED 0 on the first step because its origin-only frame was skipped.
        if (radius == 0 && frame->cur_idx == 0) first_radius = 0;
        last_radius = next_radius;
        edge_color = color;
    }
    frame->frame_value = next_radius;

    // Update only the newly lit or cleared edge pixels for each radius in the step.
    for (uint16_t edge_radius = first_radius; edge_radius <= last_radius; edge_radius++) {
        // Skip the left side when the radius would extend before LED 0.
        if (edge_radius <= center)
            led_arr[center - edge_radius] = edge_color;
        if (edge_radius <= NR_LEDS - 1 - center)
            led_arr[center + edge_radius] = edge_color;
    }
}

// Rainbow animations
static inline RGB_t _colorFromHue(uint16_t hue) {
    uint16_t ramp = hue * 3;
    if (hue < 85) return MAKE_COLOR_RGB(255 - ramp, ramp, 0);
    if (hue < 170) {
        ramp -= 255;
        return MAKE_COLOR_RGB(0, 255 - ramp, ramp);
    }
    ramp -= 510;
    return MAKE_COLOR_RGB(ramp, 0, 255 - ramp);
}

// direction: selects the order of colors along the strip.
// frame_step: number of hue steps the gradient scrolls each frame.
// frame_value: starting hue.
// spacing: hue range across the strip.
void neo_full_rainbowMove(WS2812_frame_t* frame) {
    const uint16_t width = NR_LEDS - 1;
    uint16_t hue_step = frame->spacing / width;
    uint16_t hue_remainder = frame->spacing % width;
    uint16_t hue_offset = 0;
    uint16_t hue_error = 0;

    for (uint16_t i = 0; i < NR_LEDS; i++) {
        // Cover the full selected hue range from one end of the strip to the other.
        int16_t hue = frame->frame_value + hue_offset - frame->cur_idx;
        if (hue < 0) hue += 255;
        if (hue >= 255) hue -= 255;
        uint16_t led_idx = frame->direction ? (width - i) : i;
        led_arr[led_idx] = _colorFromHue(hue);

        // Distribute the remainder so the hue range reaches the strip's far end.
        hue_offset += hue_step;
        hue_error += hue_remainder;
        if (hue_error >= width) {
            hue_offset++;
            hue_error -= width;
        }
    }

    // Scroll the gradient through the color wheel without reversing direction.
    int16_t next_idx = frame->cur_idx + frame->frame_step;
    if (next_idx >= 255) next_idx -= 255;
    if (next_idx < 0) next_idx += 255;
    frame->cur_idx = next_idx;
}

// direction: selects the rainbow's color order along the strip.
// frame_step: number of LEDs the dimming pattern advances each frame.
// frame_value: starting hue.
// spacing: hue range across the stationary rainbow.
// option->param1: repeat period in LEDs; 0 uses a six-LED period.
void neo_full_rainbowChase(WS2812_frame_t* frame) {
    static const uint16_t dim_levels[] = {64, 0, 64};
    const uint16_t width = NR_LEDS - 1;
    uint16_t pattern_period = frame->option->param1;
    uint16_t pattern_idx = frame->cur_idx % pattern_period;
    uint16_t hue_step = frame->spacing / width;
    uint16_t hue_remainder = frame->spacing % width;
    uint16_t hue_offset = 0;
    uint16_t hue_error = 0;

    for (uint16_t i = 0; i < NR_LEDS; i++) {
        // Keep the rainbow fixed; only the dimming pattern moves.
        uint16_t hue = frame->frame_value + hue_offset;
        if (hue >= 255) hue -= 255;
        RGB_t color = _colorFromHue(hue);
        uint16_t led_idx = frame->direction ? i : (NR_LEDS - 1 - i);

        // Use the dim levels for the three-pixel notch; the rest stay full brightness.
        uint16_t brightness = (pattern_idx < 3) ? dim_levels[pattern_idx] : 256;
        led_arr[led_idx] = COLOR_SCALE(color, brightness);

        // Distribute the remainder so the hue range reaches the strip's far end.
        hue_offset += hue_step;
        hue_error += hue_remainder;
        if (hue_error >= width) {
            hue_offset++;
            hue_error -= width;
        }

        pattern_idx++;
        if (pattern_idx == pattern_period) pattern_idx = 0;
    }

    // Advance the dimming pattern without changing the rainbow hues.
    int16_t next_idx = frame->cur_idx + frame->frame_step;
    next_idx %= pattern_period;
    if (next_idx < 0) next_idx += pattern_period;
    frame->cur_idx = next_idx;
}

// direction: selects which end of the strip the band enters from.
// frame_step: number of LEDs the band advances each frame.
// frame_value: starting hue.
// spacing: hue range across the band.
// option->param1: band length in LEDs; 0 uses half the strip.
void neo_partial_rainbowChase(WS2812_frame_t* frame) {
    uint16_t band_length = frame->option->param1;
    int16_t position_offset = (int16_t)band_length - frame->cur_idx;

    for (uint16_t i = 0; i < NR_LEDS; i++) {
        uint16_t led_idx = frame->direction ? (NR_LEDS - 1 - i) : i;
        int16_t position = i + position_offset;

        if (position < 0 || position >= band_length) {
            // Turn off LEDs outside the moving band.
            led_arr[led_idx] = COLOR_BLACK;
            continue;
        }

        // Increase the hue from the band's trailing edge to its moving edge.
        uint16_t hue = frame->frame_value + position * frame->spacing / band_length;
        if (hue >= 255) hue -= 255;
        RGB_t color = _colorFromHue(hue);
        // Keep the band edges visible while fading them toward the center.
        uint16_t edge = MIN(position, band_length - 1 - position);
        uint16_t brightness = MIN(64u + edge * 64u, 255u);
        led_arr[led_idx] = COLOR_SCALE(color, brightness);
    }

    // Move the band off the end, then start it again at the beginning.
    int16_t next_idx = frame->cur_idx + frame->frame_step;
    if (next_idx >= NR_LEDS + band_length)
        next_idx = 0;
    if (next_idx < 0)
        next_idx = NR_LEDS + band_length - 1;
    frame->cur_idx = next_idx;
}

// direction: selects the order of the repeated bands along the strip.
// frame_step: number of LEDs the pattern advances each frame.
// frame_value: starting hue.
// spacing: extra dark LEDs between bands.
// option->param1: band length (0 uses half the strip).
// option->param2: hue range across each band.
void neo_full_rainbowBand(WS2812_frame_t* frame) {
    uint16_t length = frame->option->param1;
    uint16_t period = length + frame->spacing + 1;
    uint16_t pattern_idx = frame->cur_idx % period;
    uint16_t hue_step = frame->option->param2 / length;

    // Repeat the hue band and its dark gap across the full strip.
    for (uint16_t i = 0; i < NR_LEDS; i++) {
        uint16_t led_idx = frame->direction ? i : (NR_LEDS - 1 - i);

        if (pattern_idx >= length) {
            led_arr[led_idx] = COLOR_BLACK;
        } else {
            uint16_t hue = frame->frame_value + pattern_idx * hue_step;
            if (hue >= 255) hue -= 255;
            RGB_t color = _colorFromHue(hue);
            uint16_t edge = MIN(pattern_idx, length - 1 - pattern_idx);
            uint16_t brightness = MIN(64u + edge * 64u, 255u);
            led_arr[led_idx] = COLOR_SCALE(color, brightness);
        }

        pattern_idx++;
        if (pattern_idx == period) pattern_idx = 0;
    }

    // Advance the repeated pattern one or more LEDs for the next frame.
    uint16_t step = MAX(frame->frame_step, 1);
    frame->cur_idx = (frame->cur_idx + step) % period;
}


void Neo_loadAnimation(NeoAnimationFn animation, uint8_t reset_state) {
    if (animation == NULL) return;
    leds_frame.animation = animation;
    leds_frame.is_enabled = 1;

    if (reset_state) {
        leds_frame.cur_idx = 0;
        leds_frame.last_update_ticks = funSysTick32();
        leds_frame.color_state->color_idx = 0;
        memset(led_arr, 0, sizeof(led_arr));
    }
}

// Return the already-rendered pixel. Keep animation rendering out of the DMA
// callback so the LED buffer cannot change while a frame is being transmitted.
uint32_t Neo_updateAnimation(uint32_t ledIdx) {
    if (ledIdx >= NR_LEDS) return 0;
    return led_arr[ledIdx].packed;
}

// Advance the animation from the main loop, before starting another DMA frame.
void Neo_task(void) {
    uint32_t now = funSysTick32();
    if (leds_frame.is_enabled && leds_frame.animation != NULL &&
        now - leds_frame.last_update_ticks > leds_frame.frame_interval_ticks) {
        leds_frame.last_update_ticks = now;
#if NEO_BENCHMARK
        uint32_t start_ticks = funSysTick32();
#endif
        leds_frame.animation(&leds_frame);
#if NEO_BENCHMARK
        neo_render_ticks_total += funSysTick32() - start_ticks;
        neo_render_calls++;
#endif
    }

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
}

#endif // LIB_WS2812_H
