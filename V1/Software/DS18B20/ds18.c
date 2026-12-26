#include "ds18.h"
#include "main.h"
#include "v1_logic.h"
#include "v1_time.h"

DS18_Status ds18_status=DS18_NO_PRESENCE;
void Delay_us(uint16_t us) { V1_DelayUs(us); }

static void OutputMode(void)
{
    GPIO_InitTypeDef io={0};
    HAL_GPIO_WritePin(GPIOB,GPIO_PIN_9,GPIO_PIN_SET);
    io.Pin=GPIO_PIN_9;
    io.Mode=GPIO_MODE_OUTPUT_OD;
    io.Pull=GPIO_NOPULL; /* Board has 4.7k to 3.3V; VDD powers sensor. */
    io.Speed=GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(GPIOB,&io);
}
static void Release(void) { HAL_GPIO_WritePin(GPIOB,GPIO_PIN_9,GPIO_PIN_SET); }
static void PullLow(void) { HAL_GPIO_WritePin(GPIOB,GPIO_PIN_9,GPIO_PIN_RESET); }
static uint8_t ReadBit(void)
{
    uint32_t irq=__get_PRIMASK();
    __disable_irq();
    PullLow(); V1_DelayUs(3);
    Release(); V1_DelayUs(10);
    uint8_t bit=(HAL_GPIO_ReadPin(GPIOB,GPIO_PIN_9)==GPIO_PIN_SET);
    __set_PRIMASK(irq);
    V1_DelayUs(57);
    return bit;
}
int DS18B20_Reset(void)
{
    OutputMode();
    PullLow(); V1_DelayUs(480);
    uint32_t irq=__get_PRIMASK();
    __disable_irq();
    Release(); V1_DelayUs(70);
    int presence=(HAL_GPIO_ReadPin(GPIOB,GPIO_PIN_9)==GPIO_PIN_RESET);
    __set_PRIMASK(irq);
    V1_DelayUs(410);
    if (HAL_GPIO_ReadPin(GPIOB,GPIO_PIN_9)==GPIO_PIN_RESET) presence=0;
    return presence;
}
void DS18B20_WriteByte(uint8_t data)
{
    for (unsigned i=0;i<8;++i) {
        uint32_t irq=__get_PRIMASK();
        __disable_irq();
        PullLow();
        if (data&1u) { V1_DelayUs(6); Release(); __set_PRIMASK(irq); V1_DelayUs(64); }
        else { V1_DelayUs(60); Release(); __set_PRIMASK(irq); V1_DelayUs(10); }
        data>>=1;
    }
}
uint8_t DS18B20_ReadByte(void)
{
    uint8_t value=0;
    for (unsigned i=0;i<8;++i) value|=(uint8_t)(ReadBit()<<i);
    return value;
}
int DS18B20_StartConversion(void)
{
    if (!DS18B20_Reset()) { ds18_status=DS18_NO_PRESENCE; return 0; }
    DS18B20_WriteByte(0xcc); /* One sensor on bus. */
    DS18B20_WriteByte(0x44);
    Release();
    ds18_status=DS18_OK;
    return 1;
}
int DS18B20_ReadResult(int16_t *centi_c)
{
    if (!ReadBit()) { ds18_status=DS18_NOT_READY; return 0; }
    if (!DS18B20_Reset()) { ds18_status=DS18_NO_PRESENCE; return 0; }
    DS18B20_WriteByte(0xcc);
    DS18B20_WriteByte(0xbe);
    uint8_t scratch[9];
    for (unsigned i=0;i<9;++i) scratch[i]=DS18B20_ReadByte();
    if (!V1_DecodeTemperature(scratch,centi_c)) { ds18_status=DS18_DATA_ERROR; return 0; }
    ds18_status=DS18_OK;
    return 1;
}
int DS18B20_ReadTemp(void)
{
    int16_t temp;
    if (!DS18B20_StartConversion()) return INT16_MIN;
    HAL_Delay(750);
    return DS18B20_ReadResult(&temp) ? temp : INT16_MIN;
}
