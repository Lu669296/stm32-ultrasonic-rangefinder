#include "ultrasonic.h"
#include "main.h"
#include "tim.h"
#include "v1_config.h"
#include "v1_logic.h"
#include "v1_time.h"

void Ultrasonic_TestBurst(void)
{
    TRIG_EN_HIGH;
    V1_DelayUs(V1_TX_BURST_US);
    TRIG_EN_LOW;
}

#if !V1_TX_TEST_ONLY
volatile uint32_t capture_val=0;
volatile uint32_t rejected_edges=0;
volatile uint8_t echo_flag=0;
volatile UltrasonicStatus ultrasonic_status=US_IDLE;
float distance=0.0f;

static void StopCapture(void)
{
    TRIG_EN_LOW;
    HAL_TIM_IC_Stop_IT(&htim2,TIM_CHANNEL_1);
    __HAL_TIM_DISABLE_IT(&htim2,TIM_IT_UPDATE);
    __HAL_TIM_CLEAR_FLAG(&htim2,TIM_FLAG_CC1|TIM_FLAG_CC1OF|TIM_FLAG_UPDATE);
    HAL_NVIC_ClearPendingIRQ(TIM2_IRQn);
}
void Ultrasonic_DelayUs(uint32_t us) { V1_DelayUs(us); }
void Ultrasonic_Init(void)
{
    V1_TimeInit();
    StopCapture();
    __HAL_TIM_SET_CAPTUREPOLARITY(&htim2,TIM_CHANNEL_1,TIM_INPUTCHANNELPOLARITY_FALLING);
    ultrasonic_status=US_IDLE;
}
void Ultrasonic_Trigger(void)
{
    StopCapture();
    capture_val=0;
    rejected_edges=0;
    distance=0.0f;
    echo_flag=0;
    /* Idle LOW means threshold/wiring may already be triggering the receiver. */
    if (HAL_GPIO_ReadPin(ECHO_PORT,ECHO_PIN)==GPIO_PIN_RESET) {
        ultrasonic_status=US_RX_LOW;
        return;
    }
    __HAL_TIM_SET_CAPTUREPOLARITY(&htim2,TIM_CHANNEL_1,TIM_INPUTCHANNELPOLARITY_FALLING);
    ultrasonic_status=US_BUSY;
    echo_flag=1;
    uint32_t irq_state=__get_PRIMASK();
    __disable_irq();
    HAL_TIM_IC_Start_IT(&htim2,TIM_CHANNEL_1);
    __HAL_TIM_CLEAR_FLAG(&htim2,TIM_FLAG_CC1|TIM_FLAG_CC1OF|TIM_FLAG_UPDATE);
    /* This zero precedes EN rising by a few instructions; scope verifies offset. */
    __HAL_TIM_SET_COUNTER(&htim2,0);
    TRIG_EN_HIGH;
    __set_PRIMASK(irq_state);
    V1_DelayUs(V1_TX_BURST_US);
    TRIG_EN_LOW;
}
void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance!=TIM2 || htim->Channel!=HAL_TIM_ACTIVE_CHANNEL_1 || ultrasonic_status!=US_BUSY) return;
    uint16_t captured=(uint16_t)HAL_TIM_ReadCapturedValue(htim,TIM_CHANNEL_1);
    if (!V1_EchoInWindow(captured,V1_RX_BLANKING_US,V1_ECHO_TIMEOUT_US)) {
        ++rejected_edges;
        return;
    }
    capture_val=captured;
    echo_flag=2;
    ultrasonic_status=US_OK;
    __HAL_TIM_DISABLE_IT(htim,TIM_IT_CC1);
}
int Ultrasonic_Measure(float temperature_c)
{
    Ultrasonic_Trigger();
    uint32_t started_ms=HAL_GetTick();
    while (ultrasonic_status==US_BUSY) {
        if (__HAL_TIM_GET_COUNTER(&htim2)>=V1_ECHO_TIMEOUT_US ||
            V1_TimeReached32(HAL_GetTick(),started_ms,35)) {
            uint32_t irq_state=__get_PRIMASK();
            __disable_irq();
            if (ultrasonic_status==US_BUSY) { ultrasonic_status=US_TIMEOUT; echo_flag=0; }
            __set_PRIMASK(irq_state);
        }
    }
    StopCapture();
    if (ultrasonic_status!=US_OK) return -1;
    if (!(temperature_c>=-55.0f && temperature_c<=125.0f)) temperature_c=20.0f;
    distance=(331.4f+0.607f*temperature_c)*(float)capture_val/2000000.0f;
    int cm=(int)(distance*100.0f+0.5f);
    if (cm<(int)V1_MIN_DISTANCE_CM || cm>(int)V1_MAX_DISTANCE_CM) {
        ultrasonic_status=US_OUT_OF_RANGE;
        return -1;
    }
    return cm;
}
#endif
