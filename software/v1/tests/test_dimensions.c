#include "main.h"
#include <stdint.h>

#define TEST_FIRST_PAGE 0x0800F800u
#define TEST_END        0x08010000u
#define TEST_PAGE_SIZE  0x400u
#define CHECK(condition) do { ++checks; if (!(condition)) return checks; } while (0)

static int writes_before_error;
static unsigned programs, erases;
static int unlocked, erase_fails;

static volatile uint16_t *FlashWord(uint32_t address)
{
    return (volatile uint16_t *)(uintptr_t)address;
}

static void EmulateErase(uint32_t address, uint32_t bytes)
{
    for (uint32_t off = 0; off < bytes; off += 2)
        *FlashWord(address+off) = UINT16_MAX;
}

HAL_StatusTypeDef HAL_FLASH_Unlock(void) { unlocked = 1; return HAL_OK; }
HAL_StatusTypeDef HAL_FLASH_Lock(void) { unlocked = 0; return HAL_OK; }

HAL_StatusTypeDef HAL_FLASH_Program(uint32_t type, uint32_t address, uint64_t data)
{
    if (!unlocked || type != FLASH_TYPEPROGRAM_HALFWORD ||
        address < TEST_FIRST_PAGE || address >= TEST_END || (address & 1u) ||
        *FlashWord(address) != UINT16_MAX) return HAL_ERROR;

    ++programs;
    if (writes_before_error == 0) {
        *FlashWord(address) = (uint16_t)data | 0x8000u;
        return HAL_ERROR;
    }
    if (writes_before_error > 0) --writes_before_error;
    *FlashWord(address) = (uint16_t)data;
    return HAL_OK;
}

HAL_StatusTypeDef HAL_FLASHEx_Erase(FLASH_EraseInitTypeDef *erase, uint32_t *page_error)
{
    if (!unlocked || erase->TypeErase != FLASH_TYPEERASE_PAGES ||
        erase->NbPages != 1 ||
        (erase->PageAddress != TEST_FIRST_PAGE &&
         erase->PageAddress != TEST_FIRST_PAGE+TEST_PAGE_SIZE)) return HAL_ERROR;

    ++erases;
    if (erase_fails) {
        EmulateErase(erase->PageAddress, TEST_PAGE_SIZE/2);
        *page_error = erase->PageAddress;
        return HAL_ERROR;
    }
    EmulateErase(erase->PageAddress, TEST_PAGE_SIZE);
    *page_error = UINT32_MAX;
    return HAL_OK;
}

/* Compile the production storage code against the simulated Flash HAL above. */
#include "../Core/Src/v1_dimensions.c"

static int HasValues(uint16_t length, uint16_t width, uint16_t height)
{
    const V1_Dimensions values = V1_DimensionsLoad();
    return values.length_cm == length && values.width_cm == width && values.height_cm == height;
}

unsigned logic_run_tests(void)
{
    unsigned checks = 0;
    V1_Dimensions values = {121, 0, 0};
    EmulateErase(TEST_FIRST_PAGE, TEST_END-TEST_FIRST_PAGE);
    writes_before_error = -1;
    CHECK(HasValues(0, 0, 0));
    CHECK(V1_DimensionsSave(&values));
    CHECK(HasValues(121, 0, 0));
    const unsigned first_programs = programs;
    CHECK(V1_DimensionsSave(&values) && programs == first_programs && erases == 0);

    /* Cut a halfword write at every position, including the commit marker. */
    values.width_cm = 204;
    for (int cut = 0; cut < 6; ++cut) {
        writes_before_error = cut;
        CHECK(!V1_DimensionsSave(&values) && !unlocked);
        CHECK(HasValues(121, 0, 0));
    }
    writes_before_error = -1;
    CHECK(V1_DimensionsSave(&values) && HasValues(121, 204, 0));

    values.height_cm = 143;
    CHECK(V1_DimensionsSave(&values) && HasValues(121, 204, 143));
    CHECK(erases == 0);

    /* Fill the first page, cut power during page rollover, and then retry. */
    EmulateErase(TEST_FIRST_PAGE, TEST_END-TEST_FIRST_PAGE);
    values = (V1_Dimensions){10, 110, 210};
    for (unsigned i = 0; i < 85; ++i) {
        values.length_cm = (uint16_t)(10+i);
        CHECK(V1_DimensionsSave(&values));
    }
    values.length_cm = 120;
    erase_fails = 1;
    CHECK(!V1_DimensionsSave(&values) && !unlocked && HasValues(94, 110, 210));
    erase_fails = 0;
    writes_before_error = 5;
    CHECK(!V1_DimensionsSave(&values) && !unlocked && HasValues(94, 110, 210));
    writes_before_error = -1;
    CHECK(V1_DimensionsSave(&values) && HasValues(120, 110, 210));
    /* Corrupt the last record's stored length and load the previous page. */
    *FlashWord(TEST_FIRST_PAGE+TEST_PAGE_SIZE+sizeof(uint16_t)) ^= 0x01u;
    CHECK(HasValues(94, 110, 210));

    values.length_cm = V1_MAX_DISTANCE_CM+1u;
    CHECK(!V1_DimensionsSave(&values) && HasValues(94, 110, 210));

    /* Seed a populated page at sequence 65535 and verify rollover to zero. */
    EmulateErase(TEST_FIRST_PAGE, TEST_END-TEST_FIRST_PAGE);
    uint16_t record[RECORD_WORDS] = {UINT16_MAX, 94, 110, 210, 0, COMMITTED_V1};
    record[RECORD_CRC] = RecordCrc(record);
    const uint32_t last_slot = TEST_FIRST_PAGE+84u*RECORD_BYTES;
    for (unsigned i = 0; i < RECORD_WORDS; ++i)
        *FlashWord(last_slot+i*sizeof(uint16_t)) = record[i];
    CHECK(HasValues(94, 110, 210));
    values.length_cm = 125;
    CHECK(V1_DimensionsSave(&values) && HasValues(125, 110, 210));
    return 0;
}
