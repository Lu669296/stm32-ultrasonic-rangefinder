#ifndef V1_APP_H
#define V1_APP_H
#include <stdint.h>
typedef struct {
    uint32_t shot_count, raw_tof_us, rejected_edges;
    int32_t distance_cm, temperature_centi;
    uint16_t length_cm, width_cm, height_cm;
    uint8_t receiver_status, temperature_valid, temperature_error;
    uint8_t oled_present, last_key, save_ok;
    int32_t last_valid_distance_cm;
    uint32_t last_valid_raw_tof_us;
    uint32_t success_count;
} V1_Debug;
extern volatile V1_Debug g_v1_debug;
void V1_App_Init(void);
void V1_App_Task(void);
#endif
