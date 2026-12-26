#ifndef V1_TIME_H
#define V1_TIME_H
#include "stm32f1xx_hal.h"
/* Cortex-M3 cycle counter, independent of TIM2 and SysTick's down counter. */
static inline void V1_TimeInit(void)
{
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CYCCNT=0;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
}
static inline void V1_DelayUs(uint32_t us)
{
    uint32_t start=DWT->CYCCNT;
    uint32_t ticks=us*(SystemCoreClock/1000000u);
    while ((uint32_t)(DWT->CYCCNT-start)<ticks) { __NOP(); }
}
#endif
