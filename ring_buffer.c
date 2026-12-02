#include "ring_buffer.h"

void ring_init(ring_t *r)
{
    r->head = 0;
    r->count = 0;
}

void ring_push(ring_t *r, const sample_t *s)
{
    r->buf[r->head] = *s;
    r->head = (r->head + 1) % LOG_SIZE;
    if (r->count < LOG_SIZE) r->count++;     /* when full, oldest entry is overwritten */
}

size_t ring_count(const ring_t *r)
{
    return r->count;
}

bool ring_get(const ring_t *r, size_t i, sample_t *out)
{
    if (i >= r->count) return false;
    size_t oldest = (r->head + LOG_SIZE - r->count) % LOG_SIZE;
    *out = r->buf[(oldest + i) % LOG_SIZE];
    return true;
}
