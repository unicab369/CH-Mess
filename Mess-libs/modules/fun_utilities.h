#ifndef FUN_UTILITIES_H
#define FUN_UTILITIES_H

#include "ch32fun.h"
#include <stdint.h>
#include <stdio.h>

#ifndef MIN
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#endif
#ifndef MAX
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#endif

typedef struct {
    u32 count;
    u32 limit_counter;
    u32 time_max;
    u16 time_min;
} Cycle_Info_t;

void UTIL_cycleInfo_clear(Cycle_Info_t *bench) {
    bench->count = 0;
    bench->limit_counter = 0;
    bench->time_max = 0;
    bench->time_min = 0xFFFF;
}

void UTIL_cycleInfo_flush(Cycle_Info_t *bench) {
    printf("Cycle count: %ld, max/min: %ld/%d us, lim_counter: %ld\n",
            bench->count, bench->time_max, bench->time_min, bench->limit_counter);
    UTIL_cycleInfo_clear(bench);
}

void UTIL_cycleInfo_update(Cycle_Info_t *bench, u32 elapsed) {
    bench->count++;
    if (elapsed > bench->time_max) bench->time_max = elapsed;
    if (elapsed < bench->time_min) bench->time_min = elapsed;
}

void UTIL_cycleInfo_updateWithLimit(Cycle_Info_t *bench, u32 elapsed, u32 limit) {
    UTIL_cycleInfo_update(bench, elapsed);
    if (elapsed < limit) bench->limit_counter++;
}

typedef struct {
    u16 *buf;
    u16 buf_idx;
    u16 buf_len;
} Debug_Buffer_t;

void UTIL_DebugBuffer_clear(Debug_Buffer_t *model) {
    memset(model->buf, 0, sizeof(u16) * model->buf_len);
    model->buf_idx = 0;
}

void UTIL_DebugBuffer_flush(Debug_Buffer_t *model) {
    if (model->buf_idx < 1) return;
    printf("\nDEBUG BUFFER\n");

    for (int i = 0; i < model->buf_idx; i++) {
        u8 bit = model->buf[i] > 1000;
        printf("[%3d] %d \t%d\n", i, model->buf[i], bit);
        if (i%8 == 7) printf("\n");
    }
    printf("\n");

    UTIL_DebugBuffer_clear(model);
}

void UTIL_DebugBuffer_addValue(Debug_Buffer_t *model, u16 value) {
    if (model->buf_idx + 1 >= model->buf_len) return;
    model->buf[model->buf_idx] = value;
    model->buf_idx++;
}



#ifndef BENCHMARK_PREFIX_WIDTH
#define BENCHMARK_PREFIX_WIDTH 32u
#endif

typedef struct {
    u32 start_ticks;
    u32 total_ticks;
    u32 min_ticks;
    u32 max_ticks;
    u32 count;
} benchmark_t;

static inline void util_benchmark_begin(volatile benchmark_t *bench) {
    bench->start_ticks = SysTick->CNT;
}

static inline void util_benchmark_clear(volatile benchmark_t *bench) {
    bench->start_ticks = 0;
    bench->min_ticks = UINT32_MAX;
    bench->max_ticks = 0;
    bench->total_ticks = 0;
    bench->count = 0;
}

static inline void util_benchmark_update(volatile benchmark_t *bench) {
    u32 elapsed_ticks = SysTick->CNT - bench->start_ticks;
    bench->min_ticks = MIN(bench->min_ticks, elapsed_ticks);
    bench->max_ticks = MAX(bench->max_ticks, elapsed_ticks);
    bench->total_ticks += elapsed_ticks;
    bench->count++;
}

static inline void util_benchmark_flush(volatile benchmark_t *bench, const char *label) {
    if (!bench || !bench->count) return;
    int prefix_width = printf("%s: %lu count,", label, (unsigned long)bench->count);
    for (int i = prefix_width; i < (int)BENCHMARK_PREFIX_WIDTH; i++) printf(" ");

    printf(" avg | min | max ticks: %lu | %lu | %lu\r\n",
        (unsigned long)(bench->total_ticks / bench->count),
        (unsigned long)bench->min_ticks, (unsigned long)bench->max_ticks);
    util_benchmark_clear(bench);
}
#endif
