#pragma once
void mq2_init(void);
/* Averaged raw ADC value (0..4095). Higher = more gas/smoke (relative level, not ppm). */
int  mq2_read_raw(void);
