#ifndef DS18_H
#define DS18_H
#include <stdint.h>
typedef enum { DS18_OK=0,DS18_NO_PRESENCE,DS18_NOT_READY,DS18_DATA_ERROR } DS18_Status;
extern DS18_Status ds18_status;
void Delay_us(uint16_t us);
int DS18B20_Reset(void);
void DS18B20_WriteByte(uint8_t data);
uint8_t DS18B20_ReadByte(void);
int DS18B20_StartConversion(void);
int DS18B20_ReadResult(int16_t *centi_c);
int DS18B20_ReadTemp(void); /* Legacy blocking API: INT16_MIN on failure. */
#endif
