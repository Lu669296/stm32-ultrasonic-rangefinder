#include "oled.h"
#include "i2c.h"
#include "stm32f1xx_hal.h"
I2C_HandleTypeDef hi2c1;
static unsigned calls, data_bytes;
static uint8_t first_byte, fail;
HAL_StatusTypeDef HAL_I2C_Mem_Write(I2C_HandleTypeDef *hi2c,uint16_t address,uint16_t mem,uint16_t mem_size,uint8_t *data,uint16_t size,uint32_t timeout)
{
    (void)hi2c; (void)address; (void)mem_size; (void)timeout;
    ++calls;
    if (fail) return HAL_ERROR;
    if (mem==0x40) { data_bytes+=size; first_byte=data[0]; }
    return HAL_OK;
}
unsigned logic_run_tests(void)
{
    OLED_ClearBuffer();
    if (calls) return 1; /* Clearing RAM must not block on I2C. */
    OLED_DrawPoint(0,0,1);
    OLED_RefreshPage(7);
    if (calls!=4 || data_bytes!=128 || first_byte!=0x80) return 2;
    OLED_RefreshPage(8);
    if (calls!=4) return 3;
    fail=1;
    OLED_RefreshPage(0);
    if (!OLED_HasIOError() || calls!=5) return 4;
    OLED_RefreshPage(1);
    if (calls!=5) return 5;
    OLED_ClearIOError(); fail=0;
    OLED_RefreshPage(0);
    if (OLED_HasIOError() || calls!=9 || data_bytes!=256) return 6;
    return 0;
}
