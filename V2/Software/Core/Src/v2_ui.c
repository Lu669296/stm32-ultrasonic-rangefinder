#include "v2_ui.h"

#include "ds18.h"
#include "i2c.h"
#include "oled.h"
#include "v1_logic.h"
#include "v1_time.h"
#include "v2_range.h"

#include <stdio.h>
#include <string.h>

enum {
    TEMPERATURE_PERIOD_MS = 1000,
    TEMPERATURE_CONVERSION_MS = 750,
    TEMPERATURE_MAX_WAIT_MS = 1000,
    TEMPERATURE_READ_RETRY_MS = 10,
    TEMPERATURE_STALE_MS = 3000,
    DISTANCE_STALE_MS = 1500,
    OLED_PROBE_MS = 1000,
    OLED_FRAME_MS = 250,
    OLED_PAGE_COUNT = 8,
    OLED_TEXT_SIZE = 12,
    OLED_ROW_CAPACITY = 22
};

volatile V2_UiDebug g_v2_ui_debug;

static V1_Key keys[3];
static uint32_t distance_time;
static uint32_t last_temperature_start;
static uint32_t last_temperature_read;
static uint32_t last_temperature_good;
static uint32_t temperature_started;
static uint32_t last_oled_probe;
static uint32_t last_oled_frame;
static uint8_t oled_next_page;
static bool temperature_pending;
static bool oled_initialized;

static void UseFallbackTemperature(void)
{
    g_v2_ui_debug.temperature_centi = V2_UI_FALLBACK_TEMP_CENTI;
    g_v2_ui_debug.temperature_valid = 0;
}

static void TemperatureTask(uint32_t now)
{
    if (temperature_pending &&
        V1_TimeReached32(now, temperature_started, TEMPERATURE_CONVERSION_MS) &&
        V1_TimeReached32(now, last_temperature_read, TEMPERATURE_READ_RETRY_MS)) {
        int16_t temperature;
        last_temperature_read = now;
        if (DS18B20_ReadResult(&temperature)) {
            g_v2_ui_debug.temperature_centi = temperature;
            g_v2_ui_debug.temperature_valid = 1;
            last_temperature_good = HAL_GetTick();
            temperature_pending = false;
        } else if (ds18_status != DS18_NOT_READY ||
                   V1_TimeReached32(now, temperature_started, TEMPERATURE_MAX_WAIT_MS)) {
            UseFallbackTemperature();
            temperature_pending = false;
        }
        g_v2_ui_debug.temperature_error = (uint8_t)ds18_status;
    }

    now = HAL_GetTick();
    if (!temperature_pending &&
        V1_TimeReached32(now, last_temperature_start, TEMPERATURE_PERIOD_MS)) {
        last_temperature_start = now;
        temperature_pending = DS18B20_StartConversion() != 0;
        temperature_started = HAL_GetTick();
        last_temperature_read = temperature_started;
        g_v2_ui_debug.temperature_error = (uint8_t)ds18_status;
        if (!temperature_pending) {
            UseFallbackTemperature();
        }
    }

    if (g_v2_ui_debug.temperature_valid &&
        V1_TimeReached32(HAL_GetTick(), last_temperature_good, TEMPERATURE_STALE_MS)) {
        UseFallbackTemperature();
    }
}

static bool HasFreshDistance(uint32_t now)
{
    return g_v2_ui_debug.receiver_status == V2_RANGE_OK &&
           g_v2_ui_debug.distance_cm != 0 &&
           !V1_TimeReached32(now, distance_time, DISTANCE_STALE_MS);
}

static void KeyTask(uint32_t now)
{
    GPIO_TypeDef *const ports[] = {GPIOA, GPIOB, GPIOB};
    const uint16_t pins[] = {GPIO_PIN_9, GPIO_PIN_13, GPIO_PIN_14};
    volatile uint16_t *const dimensions[] = {
        &g_v2_ui_debug.length_cm, &g_v2_ui_debug.width_cm, &g_v2_ui_debug.height_cm
    };

    for (unsigned i = 0; i < 3; ++i) {
        const uint8_t down = HAL_GPIO_ReadPin(ports[i], pins[i]) == GPIO_PIN_RESET;
        if (!V1_KeyUpdate(&keys[i], down, now)) {
            continue;
        }

        g_v2_ui_debug.last_key = (uint8_t)(i + 1u);
        g_v2_ui_debug.save_ok = HasFreshDistance(now);
        if (g_v2_ui_debug.save_ok) {
            *dimensions[i] = g_v2_ui_debug.distance_cm;
            const uint32_t area = (uint32_t)g_v2_ui_debug.length_cm * g_v2_ui_debug.width_cm;
            g_v2_ui_debug.area_cm2 = area;
            g_v2_ui_debug.volume_cm3 = (uint64_t)area * g_v2_ui_debug.height_cm;
        }
    }
}

static const char *RangeStatusText(uint8_t status)
{
    switch (status) {
    case V2_RANGE_OK: return "OK";
    case V2_RANGE_RX_LOW: return "RX LOW";
    case V2_RANGE_TIMEOUT: return "TIMEOUT";
    case V2_RANGE_OUT_OF_RANGE: return "RANGE";
    case V2_RANGE_CONFIG_ERROR: return "CONFIG";
    case V2_RANGE_TX_DONE: return "TX DONE";
    case V2_RANGE_ADC_ERROR: return "ADC ERR";
    default: return "WAIT";
    }
}

static void ShowRow(uint8_t y, const char *row)
{
    OLED_ShowString(0, y, (const unsigned char *)row, OLED_TEXT_SIZE);
}

static void FormatHundredths(char *text, size_t capacity, uint64_t value, bool negative)
{
    snprintf(text, capacity, "%s%lu.%02u", negative ? "-" : "",
             (unsigned long)(value / 100u), (unsigned)(value % 100u));
}

static void FormatDimension(char *text, size_t capacity, uint64_t value, uint32_t divisor)
{
    if (value == 0) {
        snprintf(text, capacity, "--");
    } else {
        FormatHundredths(text, capacity, value / divisor, false);
    }
}

static void DrawFrame(uint32_t now)
{
    /* 21 characters at 6 pixels fit the 128-pixel OLED without driver wrapping. */
    char row[OLED_ROW_CAPACITY];
    char temperature[10], length[10], width[10], height[10], area[12], volume[14];
    const int32_t centi = g_v2_ui_debug.temperature_centi;
    const bool negative = centi < 0;
    FormatHundredths(temperature, sizeof(temperature), (uint32_t)(negative ? -centi : centi), negative);
    FormatDimension(length, sizeof(length), g_v2_ui_debug.length_cm, 1);
    FormatDimension(width, sizeof(width), g_v2_ui_debug.width_cm, 1);
    FormatDimension(height, sizeof(height), g_v2_ui_debug.height_cm, 1);
    FormatDimension(area, sizeof(area), g_v2_ui_debug.area_cm2, 100);
    FormatDimension(volume, sizeof(volume), g_v2_ui_debug.volume_cm3, 10000);

    OLED_ClearBuffer();
    snprintf(row, sizeof(row), "T:%sC%s K%u%s", temperature,
             g_v2_ui_debug.temperature_valid ? "" : "*",
             (unsigned)g_v2_ui_debug.last_key, g_v2_ui_debug.save_ok ? "+" : "-");
    ShowRow(0, row);

    if (HasFreshDistance(now)) {
        const unsigned distance = g_v2_ui_debug.distance_cm;
        snprintf(row, sizeof(row), "D:%u.%02um %uus", distance / 100u, distance % 100u,
                 (unsigned)g_v2_ui_debug.tof_us);
    } else {
        const uint8_t status = g_v2_ui_debug.receiver_status;
        snprintf(row, sizeof(row), "D:-- %s", status == V2_RANGE_OK ? "STALE" : RangeStatusText(status));
    }
    ShowRow(12, row);

    snprintf(row, sizeof(row), "L:%s W:%s m", length, width);
    ShowRow(24, row);
    snprintf(row, sizeof(row), "H:%sm A:%sm2", height, area);
    ShowRow(36, row);
    snprintf(row, sizeof(row), "V:%sm3", volume);
    ShowRow(48, row);
}

static void MarkDisplayLost(void)
{
    oled_initialized = false;
    g_v2_ui_debug.oled_present = 0;
    oled_next_page = OLED_PAGE_COUNT;
}

static void DisplayTask(uint32_t now)
{
    if (V1_TimeReached32(now, last_oled_probe, OLED_PROBE_MS)) {
        last_oled_probe = now;
        if (HAL_I2C_IsDeviceReady(&hi2c1, OLED_ADDRESS, 1, 10) != HAL_OK) {
            MarkDisplayLost();
        } else if (!oled_initialized) {
            OLED_ClearIOError();
            OLED_Init();
            if (OLED_HasIOError()) {
                MarkDisplayLost();
            } else {
                oled_initialized = true;
                g_v2_ui_debug.oled_present = 1;
                last_oled_frame = HAL_GetTick() - OLED_FRAME_MS;
            }
        }
    }
    if (!oled_initialized) {
        return;
    }

    now = HAL_GetTick();
    if (oled_next_page == OLED_PAGE_COUNT) {
        if (!V1_TimeReached32(now, last_oled_frame, OLED_FRAME_MS)) {
            return;
        }
        last_oled_frame = now;
        DrawFrame(now);
        oled_next_page = 0;
    }

    /* Initial OLED_Init clears the screen. Routine refresh transfers one page per task call. */
    OLED_RefreshPage(oled_next_page++);
    if (OLED_HasIOError()) {
        MarkDisplayLost();
    }
}

void V2_Ui_Init(void)
{
    V1_TimeInit();
    const uint32_t now = HAL_GetTick();
    memset(keys, 0, sizeof(keys));
    g_v2_ui_debug = (V2_UiDebug){
        .temperature_centi = V2_UI_FALLBACK_TEMP_CENTI,
        .temperature_error = DS18_NO_PRESENCE,
        .receiver_status = UINT8_MAX
    };
    temperature_pending = false;
    last_temperature_start = now - TEMPERATURE_PERIOD_MS;
    last_oled_probe = now - OLED_PROBE_MS;
    oled_initialized = false;
    oled_next_page = OLED_PAGE_COUNT;
}

void V2_Ui_Task(void)
{
    if (g_v2_ui_debug.diagnostic_active) {
        return;
    }

    const uint32_t now = HAL_GetTick();
    KeyTask(now);
    TemperatureTask(now);
    DisplayTask(HAL_GetTick());
}

void V2_Ui_SetRange(uint16_t distance_cm, uint16_t tof_us, uint8_t status)
{
    g_v2_ui_debug.distance_cm = status == V2_RANGE_OK ? distance_cm : 0;
    g_v2_ui_debug.tof_us = tof_us;
    g_v2_ui_debug.receiver_status = status;
    distance_time = HAL_GetTick();
}

void V2_Ui_SetDiagnostic(bool active)
{
    if ((g_v2_ui_debug.diagnostic_active != 0) == active) {
        return;
    }
    g_v2_ui_debug.diagnostic_active = active;
    oled_next_page = OLED_PAGE_COUNT;
    if (!active) {
        last_oled_frame = HAL_GetTick() - OLED_FRAME_MS;
        return;
    }

    if (oled_initialized) {
        /* Logical y=48 covers controller pages 0 and 1 in the existing driver. */
        ShowRow(48, "UART capture         ");
        OLED_RefreshPage(0);
        OLED_RefreshPage(1);
        if (OLED_HasIOError()) {
            MarkDisplayLost();
        }
    }
}
