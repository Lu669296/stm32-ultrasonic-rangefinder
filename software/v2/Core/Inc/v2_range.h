#ifndef V2_RANGE_H
#define V2_RANGE_H

#include <stdbool.h>
#include <stdint.h>

enum {
    V2_RANGE_DEFAULT_PERIODS = 12,
    V2_RANGE_MAX_PERIODS = 32,
    V2_RANGE_SAMPLE_COUNT = 4096,
    V2_RANGE_SAMPLE_RATE_HZ = 200000,
    V2_RANGE_BLANK_US = 1200,
    V2_RANGE_TIMEOUT_US = 25000
};

typedef enum {
    V2_RANGE_NORMAL = 0,
    V2_RANGE_TX_ONLY = 1,
    V2_RANGE_INJECT = 2
} V2_RangeMode;

typedef enum {
    V2_RANGE_OK = 0,
    V2_RANGE_RX_LOW = 1,
    V2_RANGE_TIMEOUT = 2,
    V2_RANGE_OUT_OF_RANGE = 3,
    V2_RANGE_CONFIG_ERROR = 4,
    V2_RANGE_TX_DONE = 5,
    V2_RANGE_ADC_ERROR = 6
} V2_RangeStatus;

typedef struct {
    uint16_t raw_capture_us;
    uint16_t tof_us;
    uint16_t rejected_edges;
    uint16_t sample_count;
    int32_t first_sample_ns;
    V2_RangeStatus status;
} V2_RangeResult;

/* Call after generated GPIO, DMA, TIM and ADC initialization. */
bool V2_Range_Init(void);
/* Run from the foreground with HAL time-base interrupts enabled. */
V2_RangeResult V2_Range_Run(uint8_t periods, V2_RangeMode mode, bool capture);
/* The buffer is valid for result.sample_count elements until the next capture. */
const uint16_t *V2_Range_Samples(void);

#endif
