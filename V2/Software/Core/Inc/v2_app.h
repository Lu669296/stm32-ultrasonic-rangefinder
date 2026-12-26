#ifndef V2_APP_H
#define V2_APP_H

#include <stdint.h>

typedef struct {
    uint32_t range_attempts;
    uint32_t frames_sent;
    uint32_t frame_send_errors;
    uint32_t i2c_before_sr2;
    uint32_t i2c_released_idr;
    uint32_t i2c_after_sr2;
    int32_t first_sample_ns;
    uint16_t raw_capture_us;
    uint16_t tof_us;
    uint16_t rejected_edges;
    uint16_t sample_count;
    uint16_t distance_cm;
    uint8_t range_status;
    uint8_t last_mode;
    uint8_t range_init_ok;
    uint8_t ranging_enabled;
    uint8_t i2c_attempted;
    uint8_t i2c_failed_step;
    uint8_t i2c_init_status;
} V2_Debug;

extern volatile V2_Debug g_v2_debug;
extern volatile uint8_t g_v2_boot_stage;
extern volatile uint8_t g_v2_init_error;

void V2_App_Init(void);
void V2_App_Task(void);

#endif
