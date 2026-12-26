#ifndef V2_WAVE_H
#define V2_WAVE_H

#include <stdbool.h>
#include <stdint.h>
#include "stm32f1xx_hal.h"

#define V2_WAVE_VERSION 1u
#define V2_WAVE_HEADER_BYTES 32u
#define V2_WAVE_MAX_SAMPLES 4096u

typedef struct {
    uint32_t sequence;
    uint32_t sample_rate_hz;
    int32_t first_sample_ns;
    int16_t temperature_centi;
    uint16_t raw_capture_us;
    uint16_t tof_us;
    uint16_t sample_count;
    uint8_t mode;
    uint8_t range_status;
    uint8_t temperature_valid;
} V2_WaveMeta;

/* Send one frame on a ready 115200 8N1 UART. A zero-sample status frame
 * may pass NULL samples. A false return means the host must discard the
 * frame. No other code may transmit on the same UART during this call. */
bool V2_Wave_Send(UART_HandleTypeDef *port, const V2_WaveMeta *meta,
                 const uint16_t *samples);

#endif
