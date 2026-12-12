#ifndef FUN_UTILITIES_H
#define FUN_UTILITIES_H

#include "ch32fun.h"
#include <stdint.h>
#include <stdio.h>


typedef struct {
    u32 count;
    u32 limit_counter;
    u32 time_max;
    u16 time_min;
} Cycle_Info_t;

void UTIL_cycleInfo_clear(Cycle_Info_t *info) {
    info->count = 0;
    info->limit_counter = 0;
    info->time_max = 0;
    info->time_min = 0xFFFF;
}

void UTIL_cycleInfo_flush(Cycle_Info_t *info) {
    printf("\nCycle count: %ld, max/min: %ld/%d us, lim_counter: %ld\n",
            info->count, info->time_max, info->time_min, info->limit_counter);
    UTIL_cycleInfo_clear(info);
}

void UTIL_cycleInfo_update(Cycle_Info_t *info, u32 elapsed) {
    info->count++;
    if (elapsed > info->time_max) info->time_max = elapsed;
    if (elapsed < info->time_min) info->time_min = elapsed;
}

void UTIL_cycleInfo_updateWithLimit(Cycle_Info_t *info, u32 elapsed, u32 limit) {
    UTIL_cycleInfo_update(info, elapsed);
    if (elapsed < limit) info->limit_counter++;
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

#endif
