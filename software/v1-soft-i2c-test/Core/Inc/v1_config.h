#ifndef V1_CONFIG_H
#define V1_CONFIG_H

/* 1: isolated PB6/PB7 software-I2C address test. 0: normal V1. */
#define V1_SOFT_I2C_TEST_ONLY        1

/* 0: complete V1 application. 1: EN bursts only; OLED/RX/temperature not needed. */
#define V1_TX_TEST_ONLY              0
#define V1_TX_BURST_US               300u
#define V1_SHOT_INTERVAL_MS          1000u
#define V1_RX_BLANKING_US            1000u /* Starting value: adjust from scope traces. */
#define V1_ECHO_TIMEOUT_US           30000u
#define V1_MIN_DISTANCE_CM           10u
#define V1_MAX_DISTANCE_CM           350u
#define V1_FALLBACK_TEMP_CENTI       2000 /* Display marks this fallback explicitly. */
#define V1_TEMP_CONVERSION_MS        750u
#define V1_TEMP_MAX_WAIT_MS          1000u
#define V1_TEMP_STALE_MS             3000u
#define V1_KEY_DEBOUNCE_MS           20u

#if V1_RX_BLANKING_US <= V1_TX_BURST_US || V1_ECHO_TIMEOUT_US >= 65536u
#error Invalid blanking/timeout: TIM2 is a 16-bit, 1 MHz timer.
#endif
#endif
