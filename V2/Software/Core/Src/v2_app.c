#include "v2_app.h"
#include "v2_distance.h"
#include "v2_range.h"
#include "v2_ui.h"
#include "v2_wave.h"
#include "v1_time.h"
#include "main.h"
#include "i2c.h"
#include "usart.h"
#include <stdio.h>
#include <string.h>

volatile V2_Debug g_v2_debug;
volatile uint8_t g_v2_boot_stage;
volatile uint8_t g_v2_init_error;

static uint32_t last_range_ms;
static uint32_t last_heartbeat_ms;
static uint32_t sequence;

/* ES096 2.8.7. Only generate an edge sequence when both released lines read high. */
static void RecoverI2CBusyOnce(void)
{
    const uint16_t scl = GPIO_PIN_6;
    const uint16_t sda = GPIO_PIN_7;
    const uint16_t bus = scl | sda;
    g_v2_debug.i2c_before_sr2 = I2C1->SR2;
    if (!(I2C1->SR2 & I2C_SR2_BUSY)) {
        g_v2_debug.i2c_after_sr2 = I2C1->SR2;
        return;
    }
    g_v2_debug.i2c_attempted = 1;
    __HAL_I2C_DISABLE(&hi2c1);

    HAL_GPIO_WritePin(GPIOB, bus, GPIO_PIN_SET);
    GPIO_InitTypeDef io = {.Pin = bus, .Mode = GPIO_MODE_OUTPUT_OD,
                           .Pull = GPIO_NOPULL, .Speed = GPIO_SPEED_FREQ_HIGH};
    HAL_GPIO_Init(GPIOB, &io);
    V1_DelayUs(5);
    g_v2_debug.i2c_released_idr = GPIOB->IDR;
    if ((g_v2_debug.i2c_released_idr & bus) != bus) {
        g_v2_debug.i2c_failed_step = 1;
    } else {
        const uint16_t pins[] = {sda, scl, scl, sda};
        const uint16_t expected[] = {scl, 0u, scl, bus};
        for (unsigned i = 0; i < 4; ++i) {
            HAL_GPIO_WritePin(GPIOB, pins[i], i < 2 ? GPIO_PIN_RESET : GPIO_PIN_SET);
            V1_DelayUs(5);
            if ((GPIOB->IDR & bus) != expected[i]) {
                g_v2_debug.i2c_failed_step = (uint8_t)(i + 2);
                break;
            }
        }
    }

    HAL_GPIO_WritePin(GPIOB, bus, GPIO_PIN_SET);
    io.Mode = GPIO_MODE_AF_OD;
    HAL_GPIO_Init(GPIOB, &io);
    /* HAL_I2C_Init toggles SWRST even when MSP initialization is skipped. */
    const HAL_StatusTypeDef init_status = HAL_I2C_Init(&hi2c1);
    g_v2_debug.i2c_init_status = (uint8_t)init_status;
    g_v2_debug.i2c_after_sr2 = I2C1->SR2;
}

static void SendText(const char *text)
{
    HAL_UART_Transmit(&huart2, (const uint8_t *)text, (uint16_t)strlen(text), 50);
}

static void TakeMeasurement(V2_RangeMode mode, bool waveform)
{
    const bool diagnostic = waveform || mode != V2_RANGE_NORMAL;
    if (diagnostic) V2_Ui_SetDiagnostic(true);
    V2_RangeResult result = V2_Range_Run(V2_RANGE_DEFAULT_PERIODS, mode, waveform);
    ++g_v2_debug.range_attempts;
    g_v2_debug.raw_capture_us = result.raw_capture_us;
    g_v2_debug.tof_us = result.tof_us;
    g_v2_debug.rejected_edges = result.rejected_edges;
    g_v2_debug.sample_count = result.sample_count;
    g_v2_debug.first_sample_ns = result.first_sample_ns;
    g_v2_debug.range_status = (uint8_t)result.status;
    g_v2_debug.last_mode = (uint8_t)mode;
    int16_t temperature = g_v2_ui_debug.temperature_centi;

    if (mode == V2_RANGE_NORMAL) {
        uint16_t distance = 0;
        if (result.status == V2_RANGE_OK)
            distance = V2_DistanceCm(result.tof_us, temperature);
        g_v2_debug.distance_cm = distance;
        V2_Ui_SetRange(distance, result.tof_us, (uint8_t)result.status);
    }

    if (waveform) {
        const V2_WaveMeta meta = {
            .sequence = ++sequence,
            .sample_rate_hz = V2_RANGE_SAMPLE_RATE_HZ,
            .first_sample_ns = result.first_sample_ns,
            .temperature_centi = temperature,
            .raw_capture_us = result.raw_capture_us,
            .tof_us = result.tof_us,
            .sample_count = result.sample_count,
            .mode = (uint8_t)mode,
            .range_status = (uint8_t)result.status,
            .temperature_valid = g_v2_ui_debug.temperature_valid,
        };
        const uint16_t *samples = result.sample_count ? V2_Range_Samples() : NULL;
        if (V2_Wave_Send(&huart2, &meta, samples))
            ++g_v2_debug.frames_sent;
        else
            ++g_v2_debug.frame_send_errors;
    } else if (mode == V2_RANGE_TX_ONLY) {
        SendText(result.status == V2_RANGE_TX_DONE ? "TX done\r\n" : "TX fault\r\n");
    }

    if (diagnostic) V2_Ui_SetDiagnostic(false);
    last_range_ms = HAL_GetTick();
}

static void HandleCommand(void)
{
    uint8_t command;
    if (__HAL_UART_GET_FLAG(&huart2, UART_FLAG_ORE)) {
        __HAL_UART_CLEAR_OREFLAG(&huart2);
        return;
    }
    if (HAL_UART_Receive(&huart2, &command, 1, 0) != HAL_OK) return;

    switch (command) {
    case 'W':
        TakeMeasurement(V2_RANGE_NORMAL, true);
        break;
    case 'I':
        g_v2_debug.ranging_enabled = 0u;
        TakeMeasurement(V2_RANGE_INJECT, true);
        break;
    case 'P':
        TakeMeasurement(V2_RANGE_TX_ONLY, false);
        break;
    case 'R':
        g_v2_debug.ranging_enabled ^= 1u;
        last_range_ms = HAL_GetTick();
        SendText(g_v2_debug.ranging_enabled ? "Ranging on\r\n" : "Ranging paused\r\n");
        break;
    case 'S': {
        char line[132];
        (void)snprintf(line, sizeof(line),
                       "auto=%u mode=%u rx=%u raw=%u us tof=%u us adc=%u oled=%u temp=%d valid=%u\r\n",
                       (unsigned)g_v2_debug.ranging_enabled, (unsigned)g_v2_debug.last_mode,
                       (unsigned)g_v2_debug.range_status,
                       (unsigned)g_v2_debug.raw_capture_us, (unsigned)g_v2_debug.tof_us,
                       (unsigned)g_v2_debug.sample_count, (unsigned)g_v2_ui_debug.oled_present,
                       (int)g_v2_ui_debug.temperature_centi, (unsigned)g_v2_ui_debug.temperature_valid);
        SendText(line);
        break;
    }
    default:
        break;
    }
}

void V2_App_Init(void)
{
    V1_TimeInit();
    RecoverI2CBusyOnce();
    V2_Ui_Init();
    g_v2_debug.range_init_ok = V2_Range_Init();
    g_v2_debug.range_status = V2_RANGE_CONFIG_ERROR;
    g_v2_debug.ranging_enabled = HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_9) == GPIO_PIN_SET;
    last_range_ms = HAL_GetTick();
    last_heartbeat_ms = last_range_ms;
}

void V2_App_Task(void)
{
    HandleCommand();
    uint32_t now = HAL_GetTick();
    if (g_v2_debug.ranging_enabled && now - last_range_ms >= 100u)
        TakeMeasurement(V2_RANGE_NORMAL, false);
    now = HAL_GetTick();
    if (now - last_heartbeat_ms >= 500u) {
        HAL_GPIO_TogglePin(HEART_LED_GPIO_Port, HEART_LED_Pin);
        last_heartbeat_ms = now;
    }
    V2_Ui_Task();
    HAL_Delay(1);
}
