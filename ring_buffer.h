#pragma once
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

#define LOG_SIZE 32

typedef struct {
    int16_t temp_c;
    int16_t hum_pct;
    int16_t gas_raw;
    int64_t ts_ms;
} sample_t;

typedef struct {
    sample_t buf[LOG_SIZE];
    size_t   head;     /* next write position */
    size_t   count;    /* valid entries (<= LOG_SIZE) */
} ring_t;

void   ring_init(ring_t *r);
void   ring_push(ring_t *r, const sample_t *s);          /* overwrites oldest when full */
size_t ring_count(const ring_t *r);
bool   ring_get(const ring_t *r, size_t i, sample_t *out); /* i = 0 is the oldest */
