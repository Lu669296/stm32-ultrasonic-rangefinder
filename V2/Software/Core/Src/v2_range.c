#include "v2_range.h"
#include "adc.h"
#include "tim.h"

enum {
    TX_PERIOD_TICKS = 1800,
    TX_COMPARE_TICKS = 900,
    SAMPLE_PERIOD_TICKS = 360,
    ECHO_PRESCALER = 71,
    TX_FIRST_EDGE_NS = 12500,
    TX_TIME_ZERO_US = (TX_FIRST_EDGE_NS + 500) / 1000,
    FIRST_SAMPLE_TRIGGER_NS = 5000 - TX_FIRST_EDGE_NS,
    BURST_GUARD_MS = 3,
    SHOT_GUARD_MS = 30
};

static bool timers_ready;
static bool adc_ready;
static __ALIGNED(4) uint16_t samples[V2_RANGE_SAMPLE_COUNT];

static void TxGate(GPIO_PinState state)
{
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_8, state);
}

static void SetSlaveStart(TIM_TypeDef *timer, bool enabled)
{
    /* RM0008, TIM2 and TIM3 select TIM1_TRGO on ITR0. */
    MODIFY_REG(timer->SMCR, TIM_SMCR_TS | TIM_SMCR_SMS | TIM_SMCR_MSM,
               enabled ? TIM_SLAVEMODE_TRIGGER : 0U);
}

static void StopTimers(void)
{
    TxGate(GPIO_PIN_RESET);
    CLEAR_BIT(TIM1->CR1, TIM_CR1_CEN);
    TIM1->CNT = 0;
    CLEAR_BIT(TIM2->CCER, TIM_CCER_CC1E);
    CLEAR_BIT(TIM2->CR1, TIM_CR1_CEN);
    CLEAR_BIT(TIM3->CR1, TIM_CR1_CEN);
    SetSlaveStart(TIM2, false);
    SetSlaveStart(TIM3, false);
}

bool V2_Range_Init(void)
{
    timers_ready = false;
    adc_ready = false;
    TxGate(GPIO_PIN_RESET);

    if (htim1.Instance != TIM1 || htim2.Instance != TIM2 || htim3.Instance != TIM3 ||
        HAL_RCC_GetPCLK2Freq() != 72000000U || HAL_RCC_GetPCLK1Freq() != 36000000U ||
        HAL_RCC_GetHCLKFreq() != 72000000U ||
        TIM1->PSC != 0U || TIM1->ARR != TX_PERIOD_TICKS - 1U ||
        TIM1->CCR1 != TX_COMPARE_TICKS ||
        (TIM1->CCMR1 & (TIM_CCMR1_CC1S | TIM_CCMR1_OC1M)) != TIM_OCMODE_PWM2 ||
        (TIM1->CCER & TIM_CCER_CC1P) != 0U ||
        TIM2->PSC != ECHO_PRESCALER || TIM2->ARR != UINT16_MAX ||
        (TIM2->CCMR1 & (TIM_CCMR1_CC1S | TIM_CCMR1_IC1PSC)) != TIM_ICSELECTION_DIRECTTI ||
        (TIM2->CCER & TIM_CCER_CC1P) == 0U ||
        TIM3->PSC != 0U || TIM3->ARR != SAMPLE_PERIOD_TICKS - 1U) {
        return false;
    }

    StopTimers();
    MODIFY_REG(TIM1->CR1, TIM_CR1_DIR | TIM_CR1_CMS | TIM_CR1_UDIS, TIM_CR1_OPM);
    MODIFY_REG(TIM1->CR2, TIM_CR2_MMS, TIM_TRGO_ENABLE);
    MODIFY_REG(TIM3->CR2, TIM_CR2_MMS, TIM_TRGO_UPDATE);
    SET_BIT(TIM1->CCER, TIM_CCER_CC1E);
    SET_BIT(TIM1->BDTR, TIM_BDTR_MOE);
    timers_ready = true;

    if (hadc1.Instance == ADC1 && hadc1.DMA_Handle != NULL &&
        hadc1.DMA_Handle->Instance == DMA1_Channel1 &&
        hadc1.DMA_Handle->Init.Direction == DMA_PERIPH_TO_MEMORY &&
        hadc1.DMA_Handle->Init.PeriphInc == DMA_PINC_DISABLE &&
        hadc1.DMA_Handle->Init.MemInc == DMA_MINC_ENABLE &&
        hadc1.DMA_Handle->Init.PeriphDataAlignment == DMA_PDATAALIGN_HALFWORD &&
        hadc1.DMA_Handle->Init.MemDataAlignment == DMA_MDATAALIGN_HALFWORD &&
        hadc1.DMA_Handle->Init.Mode == DMA_NORMAL &&
        hadc1.Init.NbrOfConversion == 1U &&
        hadc1.Init.ContinuousConvMode == DISABLE &&
        hadc1.Init.DataAlign == ADC_DATAALIGN_RIGHT &&
        hadc1.Init.ExternalTrigConv == ADC_EXTERNALTRIGCONV_T3_TRGO &&
        HAL_RCCEx_GetPeriphCLKFreq(RCC_PERIPHCLK_ADC) == 12000000U) {
        adc_ready = HAL_ADCEx_Calibration_Start(&hadc1) == HAL_OK;
    }
    return adc_ready;
}

static void PrepareTimers(uint8_t periods, bool echo, bool capture)
{
    StopTimers();
    TIM1->RCR = periods - 1U;
    /* UG loads the prescaler and repetition count before CEN. With MMS set
       to Enable this update cannot start either slave timer. */
    TIM1->EGR = TIM_EGR_UG;
    TIM1->SR = 0;
    TIM2->EGR = TIM_EGR_UG;
    TIM2->SR = 0;
    TIM3->EGR = TIM_EGR_UG;
    TIM3->SR = 0;
    if (echo) {
        SetSlaveStart(TIM2, true);
        SET_BIT(TIM2->CCER, TIM_CCER_CC1E);
    }
    SetSlaveStart(TIM3, capture);
}

static void CountRejectedEdge(V2_RangeResult *result)
{
    if (result->rejected_edges < UINT16_MAX) {
        ++result->rejected_edges;
    }
}

static bool PollEcho(V2_RangeResult *result)
{
    const uint32_t flags = TIM2->SR;
    if ((flags & (TIM_SR_CC1IF | TIM_SR_CC1OF)) != 0U) {
        /* Reading CCR1 clears CC1IF. A concurrent overcapture loses the first edge. */
        const uint16_t edge = (uint16_t)TIM2->CCR1;
        if (((flags | TIM2->SR) & TIM_SR_CC1OF) != 0U) {
            __HAL_TIM_CLEAR_FLAG(&htim2, TIM_FLAG_CC1OF);
            CountRejectedEdge(result);
        } else if (edge < V2_RANGE_BLANK_US + TX_TIME_ZERO_US) {
            CountRejectedEdge(result);
        } else {
            result->raw_capture_us = edge;
            result->tof_us = (uint16_t)(edge - TX_TIME_ZERO_US);
            result->status = (result->tof_us <= V2_RANGE_TIMEOUT_US)
                ? V2_RANGE_OK : V2_RANGE_OUT_OF_RANGE;
            return true;
        }
    }
    if (TIM2->CNT >= V2_RANGE_TIMEOUT_US + TX_TIME_ZERO_US) {
        result->status = V2_RANGE_TIMEOUT;
        return true;
    }
    return false;
}

V2_RangeResult V2_Range_Run(uint8_t periods, V2_RangeMode mode, bool capture)
{
    V2_RangeResult result = { .status = V2_RANGE_CONFIG_ERROR };
    TxGate(GPIO_PIN_RESET);
    if (!timers_ready || periods == 0U || periods > V2_RANGE_MAX_PERIODS ||
        (mode != V2_RANGE_NORMAL && mode != V2_RANGE_TX_ONLY && mode != V2_RANGE_INJECT) ||
        __get_IPSR() != 0U || __get_PRIMASK() != 0U) {
        return result;
    }
    if (capture && !adc_ready) {
        result.status = V2_RANGE_ADC_ERROR;
        return result;
    }

    bool waiting_echo = mode != V2_RANGE_TX_ONLY;
    result.status = waiting_echo ? V2_RANGE_TIMEOUT : V2_RANGE_TX_DONE;
    if (waiting_echo && HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_0) == GPIO_PIN_RESET) {
        result.status = V2_RANGE_RX_LOW;
        waiting_echo = false;
        if (!capture && mode == V2_RANGE_NORMAL) {
            return result;
        }
    }

    PrepareTimers(periods, waiting_echo, capture);
    if (capture) {
        /* TIM3 stays stopped until TIM1's hardware start event. */
        const HAL_StatusTypeDef started = HAL_ADC_Start_DMA(&hadc1,
            (uint32_t *)(void *)samples, V2_RANGE_SAMPLE_COUNT);
        if (started != HAL_OK || (DMA1_Channel1->CCR & DMA_CCR_EN) == 0U ||
            __HAL_DMA_GET_COUNTER(hadc1.DMA_Handle) != V2_RANGE_SAMPLE_COUNT) {
            StopTimers();
            (void)HAL_ADC_Stop_DMA(&hadc1);
            result.status = V2_RANGE_ADC_ERROR;
            return result;
        }
    }

    const uint32_t started_ms = HAL_GetTick();
    if (mode != V2_RANGE_INJECT) {
        TxGate(GPIO_PIN_SET);
    }
    SET_BIT(TIM1->CR1, TIM_CR1_CEN);
    bool burst_done = false;
    bool sampling = capture;
    while (!burst_done || waiting_echo || sampling) {
        const uint32_t elapsed_ms = HAL_GetTick() - started_ms;
        if (!burst_done && (TIM1->CR1 & TIM_CR1_CEN) == 0U) {
            TxGate(GPIO_PIN_RESET);
            burst_done = true;
        }
        if (!burst_done && elapsed_ms >= BURST_GUARD_MS) {
            result.status = V2_RANGE_CONFIG_ERROR;
            break;
        }
        if (waiting_echo && PollEcho(&result)) {
            CLEAR_BIT(TIM2->CCER, TIM_CCER_CC1E);
            CLEAR_BIT(TIM2->CR1, TIM_CR1_CEN);
            waiting_echo = false;
        }
        if (sampling && HAL_ADC_GetError(&hadc1) != HAL_ADC_ERROR_NONE) {
            result.status = V2_RANGE_ADC_ERROR;
            break;
        }
        if (sampling && __HAL_DMA_GET_COUNTER(hadc1.DMA_Handle) == 0U) {
            CLEAR_BIT(TIM3->CR1, TIM_CR1_CEN);
            /* The DMA IRQ updates HAL state after the hardware count reaches zero. */
            sampling = HAL_DMA_GetState(hadc1.DMA_Handle) != HAL_DMA_STATE_READY;
        }
        if (elapsed_ms >= SHOT_GUARD_MS && (waiting_echo || sampling)) {
            result.status = sampling ? V2_RANGE_ADC_ERROR : V2_RANGE_TIMEOUT;
            break;
        }
    }

    StopTimers();
    if (capture) {
        if (HAL_ADC_Stop_DMA(&hadc1) != HAL_OK) {
            result.status = V2_RANGE_ADC_ERROR;
        }
        if (!sampling && result.status != V2_RANGE_ADC_ERROR &&
            result.status != V2_RANGE_CONFIG_ERROR) {
            result.sample_count = V2_RANGE_SAMPLE_COUNT;
            /* This is the first TIM3 trigger versus PA8's first edge.
               The ADC sample aperture follows the trigger in hardware. */
            result.first_sample_ns = FIRST_SAMPLE_TRIGGER_NS;
        }
    }
    return result;
}

const uint16_t *V2_Range_Samples(void)
{
    return samples;
}
