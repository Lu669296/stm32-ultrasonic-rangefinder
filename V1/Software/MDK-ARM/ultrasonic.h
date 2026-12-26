#ifndef ULTRASONIC_H
#define ULTRASONIC_H
#include "stm32f1xx_hal.h"
typedef enum { US_IDLE=0,US_BUSY,US_OK,US_TIMEOUT,US_RX_LOW,US_OUT_OF_RANGE } UltrasonicStatus;
extern volatile uint32_t capture_val;
extern volatile uint32_t rejected_edges;
extern volatile uint8_t echo_flag;
extern volatile UltrasonicStatus ultrasonic_status;
extern float distance;
void Ultrasonic_Init(void);
void Ultrasonic_DelayUs(uint32_t us);
void Ultrasonic_Trigger(void);
void Ultrasonic_TestBurst(void);
int Ultrasonic_Measure(float temperature_c);
#endif
