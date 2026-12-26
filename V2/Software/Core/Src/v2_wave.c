#include "v2_wave.h"

#include <stddef.h>

#define FRAME_TIMEOUT_MS 1200u
#define SAMPLE_CHUNK 64u

static void WriteLe16(uint8_t *out, uint16_t value)
{
    out[0] = (uint8_t)value;
    out[1] = (uint8_t)(value >> 8);
}

static void WriteLe32(uint8_t *out, uint32_t value)
{
    WriteLe16(out, (uint16_t)value);
    WriteLe16(out + 2, (uint16_t)(value >> 16));
}

static uint32_t CrcUpdate(uint32_t crc, const uint8_t *bytes, uint16_t length)
{
    for (uint16_t i = 0; i < length; ++i) {
        crc ^= bytes[i];
        for (unsigned bit = 0; bit < 8u; ++bit) {
            uint32_t polynomial = (crc & 1u) ? UINT32_C(0xedb88320) : 0u;
            crc = (crc >> 1) ^ polynomial;
        }
    }
    return crc;
}

static bool SendBytes(UART_HandleTypeDef *port, const uint8_t *bytes,
                      uint16_t length, uint32_t start)
{
    uint32_t elapsed = HAL_GetTick() - start;
    if (elapsed >= FRAME_TIMEOUT_MS) {
        return false;
    }
    return HAL_UART_Transmit(port, bytes, length, FRAME_TIMEOUT_MS - elapsed) == HAL_OK;
}

bool V2_Wave_Send(UART_HandleTypeDef *port, const V2_WaveMeta *meta,
                 const uint16_t *samples)
{
    if (port == NULL || meta == NULL || meta->sample_rate_hz == 0u ||
        meta->sample_count > V2_WAVE_MAX_SAMPLES || meta->mode > 2u ||
        meta->temperature_valid > 1u ||
        (meta->sample_count != 0u && samples == NULL)) {
        return false;
    }

    /* Check the entire payload before the first transmitted byte. */
    for (uint16_t i = 0; i < meta->sample_count; ++i) {
        if (samples[i] > 4095u) {
            return false;
        }
    }

    /* Wire layout is explicit so compiler struct padding cannot change it. */
    uint8_t header[V2_WAVE_HEADER_BYTES] = {
        'U', '2', 'W', 'F', V2_WAVE_VERSION, V2_WAVE_HEADER_BYTES,
    };
    header[6] = meta->mode;
    header[7] = meta->range_status;
    WriteLe32(header + 8, meta->sequence);
    WriteLe32(header + 12, meta->sample_rate_hz);
    WriteLe32(header + 16, (uint32_t)meta->first_sample_ns);
    WriteLe16(header + 20, (uint16_t)meta->temperature_centi);
    WriteLe16(header + 22, meta->raw_capture_us);
    WriteLe16(header + 24, meta->tof_us);
    WriteLe16(header + 26, meta->sample_count);
    header[28] = meta->temperature_valid;
    WriteLe16(header + 30, (uint16_t)(meta->sample_count * 2u));

    uint32_t start = HAL_GetTick();
    uint32_t crc = CrcUpdate(UINT32_MAX, header, sizeof(header));
    if (!SendBytes(port, header, sizeof(header), start)) {
        return false;
    }

    uint8_t chunk[SAMPLE_CHUNK * 2u];
    uint16_t index = 0;
    while (index < meta->sample_count) {
        uint16_t count = (uint16_t)(meta->sample_count - index);
        if (count > SAMPLE_CHUNK) {
            count = SAMPLE_CHUNK;
        }
        for (uint16_t i = 0; i < count; ++i) {
            WriteLe16(chunk + i * 2u, samples[index + i]);
        }
        uint16_t bytes = (uint16_t)(count * 2u);
        crc = CrcUpdate(crc, chunk, bytes);
        if (!SendBytes(port, chunk, bytes, start)) {
            return false;
        }
        index = (uint16_t)(index + count);
    }

    uint8_t trailer[4];
    WriteLe32(trailer, crc ^ UINT32_MAX);
    return SendBytes(port, trailer, sizeof(trailer), start);
}
