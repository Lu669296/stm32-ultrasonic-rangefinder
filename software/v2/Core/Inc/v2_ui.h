#ifndef V2_UI_H
#define V2_UI_H

#include <stdbool.h>
#include <stdint.h>

#define V2_UI_FALLBACK_TEMP_CENTI 2000

typedef struct {
    uint64_t volume_cm3;
    uint32_t area_cm2;
    int16_t temperature_centi;
    uint16_t distance_cm;
    uint16_t tof_us;
    uint16_t length_cm;
    uint16_t width_cm;
    uint16_t height_cm;
    uint8_t temperature_valid;
    uint8_t temperature_error;
    uint8_t oled_present;
    uint8_t receiver_status;
    uint8_t diagnostic_active;
    uint8_t last_key;
    uint8_t save_ok;
} V2_UiDebug;

/* Main-loop state for Keil Watch. Temperature holds the effective fallback when invalid. */
extern volatile V2_UiDebug g_v2_ui_debug;

void V2_Ui_Init(void);
void V2_Ui_Task(void);
void V2_Ui_SetRange(uint16_t distance_cm, uint16_t tof_us, uint8_t status);
void V2_Ui_SetDiagnostic(bool active);

#endif
