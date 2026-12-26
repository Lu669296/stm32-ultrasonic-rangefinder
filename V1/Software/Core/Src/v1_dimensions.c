#include "v1_dimensions.h"
#include "v1_config.h"
#include "main.h"

/* Keep these STM32F103C8 pages outside the Keil target's IROM1 range. */
#define FIRST_PAGE 0x0800F800u
#define LAST_PAGE  (FIRST_PAGE+FLASH_PAGE_SIZE)

enum {
    RECORD_SEQUENCE, RECORD_LENGTH, RECORD_WIDTH, RECORD_HEIGHT,
    RECORD_CRC, RECORD_COMMIT, RECORD_WORDS
};
enum { RECORD_BYTES = RECORD_WORDS*sizeof(uint16_t), COMMITTED_V1 = 0x51D1u };

static const volatile uint16_t *FlashWords(uint32_t address)
{
    return (const volatile uint16_t *)(uintptr_t)address;
}

static uint16_t RecordCrc(const uint16_t *record)
{
    uint16_t crc = UINT16_MAX;
    for (unsigned i = 0; i < RECORD_CRC; ++i) {
        crc ^= record[i];
        for (unsigned bit = 0; bit < 16; ++bit) {
            const uint16_t polynomial = (crc & 0x8000u) ? 0x1021u : 0u;
            crc = (uint16_t)((crc << 1) ^ polynomial);
        }
    }
    return crc;
}

static int DimensionsInRange(uint16_t length, uint16_t width, uint16_t height)
{
    return length <= V1_MAX_DISTANCE_CM && width <= V1_MAX_DISTANCE_CM &&
           height <= V1_MAX_DISTANCE_CM;
}

static uint32_t FindLatest(uint16_t *latest)
{
    uint32_t found = 0;
    for (uint32_t page = FIRST_PAGE; page <= LAST_PAGE; page += FLASH_PAGE_SIZE) {
        const uint32_t end = page+FLASH_PAGE_SIZE;
        for (uint32_t address = page; address+RECORD_BYTES <= end; address += RECORD_BYTES) {
            const volatile uint16_t *slot = FlashWords(address);
            if (slot[RECORD_COMMIT] != COMMITTED_V1) continue;
            /* The two pages hold fewer than half of the 16-bit sequence space. */
            const uint16_t delta = (uint16_t)(slot[RECORD_SEQUENCE]-latest[RECORD_SEQUENCE]);
            if (found && (delta == 0u || delta >= 0x8000u)) continue;

            uint16_t record[RECORD_WORDS];
            for (unsigned i = 0; i < RECORD_WORDS; ++i) record[i] = slot[i];
            if (record[RECORD_CRC] != RecordCrc(record) ||
                !DimensionsInRange(record[RECORD_LENGTH], record[RECORD_WIDTH],
                                   record[RECORD_HEIGHT])) continue;

            for (unsigned i = 0; i < RECORD_WORDS; ++i) latest[i] = record[i];
            found = address;
        }
    }
    return found;
}

static uint32_t FindFreeSlot(uint32_t start, uint32_t page)
{
    const uint32_t end = page+FLASH_PAGE_SIZE;
    for (uint32_t address = start; address+RECORD_BYTES <= end; address += RECORD_BYTES) {
        const volatile uint16_t *slot = FlashWords(address);
        unsigned i = 0;
        while (i < RECORD_WORDS && slot[i] == UINT16_MAX) ++i;
        if (i == RECORD_WORDS) return address;
    }
    return 0;
}

V1_Dimensions V1_DimensionsLoad(void)
{
    uint16_t latest[RECORD_WORDS] = {0};
    FindLatest(latest);
    return (V1_Dimensions){latest[RECORD_LENGTH], latest[RECORD_WIDTH], latest[RECORD_HEIGHT]};
}

int V1_DimensionsSave(const V1_Dimensions *dimensions)
{
    if (!DimensionsInRange(dimensions->length_cm, dimensions->width_cm,
                           dimensions->height_cm)) return 0;

    uint16_t latest[RECORD_WORDS] = {0};
    const uint32_t previous = FindLatest(latest);
    if (previous &&
        latest[RECORD_LENGTH] == dimensions->length_cm &&
        latest[RECORD_WIDTH] == dimensions->width_cm &&
        latest[RECORD_HEIGHT] == dimensions->height_cm) return 1;

    const uint32_t active_page = previous >= LAST_PAGE ? LAST_PAGE : FIRST_PAGE;
    const uint32_t start = previous ? previous+RECORD_BYTES : active_page;
    uint32_t address = FindFreeSlot(start, active_page);
    uint16_t record[RECORD_WORDS] = {
        (uint16_t)(latest[RECORD_SEQUENCE]+1u),
        dimensions->length_cm, dimensions->width_cm, dimensions->height_cm,
        0u, COMMITTED_V1
    };
    record[RECORD_CRC] = RecordCrc(record);

    if (HAL_FLASH_Unlock() != HAL_OK) return 0;
    HAL_StatusTypeDef status = HAL_OK;
    if (!address) {
        /* Erase the other page, so a power cut leaves the newest record intact. */
        address = active_page == FIRST_PAGE ? LAST_PAGE : FIRST_PAGE;
        FLASH_EraseInitTypeDef erase = {
            .TypeErase = FLASH_TYPEERASE_PAGES, .PageAddress = address, .NbPages = 1u
        };
        uint32_t page_error;
        status = HAL_FLASHEx_Erase(&erase, &page_error);
    }

    const volatile uint16_t *slot = FlashWords(address);
    /* Write and verify the whole payload before programming the commit word. */
    for (unsigned i = 0; status == HAL_OK && i < RECORD_WORDS; ++i) {
        if (record[i] != UINT16_MAX)
            status = HAL_FLASH_Program(FLASH_TYPEPROGRAM_HALFWORD,
                                       address+i*sizeof(uint16_t), record[i]);
        if (slot[i] != record[i]) status = HAL_ERROR;
    }
    HAL_FLASH_Lock();
    return status == HAL_OK;
}
