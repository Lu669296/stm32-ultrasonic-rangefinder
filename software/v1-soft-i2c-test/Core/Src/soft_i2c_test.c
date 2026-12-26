#include "soft_i2c_test.h"
#include "v1_config.h"
#include "v1_time.h"

#if V1_SOFT_I2C_TEST_ONLY
volatile SoftI2C_Diag g_soft_i2c_diag;
#define SCL GPIO_PIN_6
#define SDA GPIO_PIN_7
#define BOTH (SCL | SDA)

/* 50 us low/high: about 10 kHz, with external pull-ups (no push-pull high). */
static void Hold(void) { V1_DelayUs(50u); }
static void Set(uint16_t pins, GPIO_PinState state)
{ HAL_GPIO_WritePin(GPIOB, pins, state); }
static uint32_t Read(uint16_t pin)
{ return HAL_GPIO_ReadPin(GPIOB, pin)==GPIO_PIN_SET; }

static uint32_t RaiseScl(void)
{
  uint32_t start=HAL_GetTick(), budget=100000u;
  Set(SCL, GPIO_PIN_SET);
  do {
    if (Read(SCL)) return 1u;
    if ((uint32_t)(HAL_GetTick()-start)>=5u) break;
  } while (--budget!=0u);
  return 0u;
}

static uint32_t Stop(void)
{
  uint32_t high;
  Set(SCL,GPIO_PIN_RESET);
  Set(SDA,GPIO_PIN_RESET);
  Hold();
  high=RaiseScl();
  Hold();
  Set(SDA,GPIO_PIN_SET);
  Hold();
  return high && Read(SCL) && Read(SDA);
}

static void Probe(volatile SoftI2C_Probe *p, uint32_t address)
{
  uint32_t bits;
  uint8_t value=(uint8_t)(address<<1); /* Address + write bit: 0x78 / 0x7A. */
  p->address7=address;
  p->address_byte=value;
  Set(BOTH,GPIO_PIN_SET);
  Hold();
  if (!Read(SCL) || !Read(SDA)) {
    p->result=3u;
    return;
  }

  /* START: SDA falls while SCL is high, then take SCL low. */
  Set(SDA,GPIO_PIN_RESET);
  Hold();
  Set(SCL,GPIO_PIN_RESET);
  for (bits=0; bits<8u; ++bits) {
    Set(SDA,(value & 0x80u) ? GPIO_PIN_SET : GPIO_PIN_RESET);
    Hold();
    if (!RaiseScl()) { p->result=4u; goto finish; }
    Hold();
    if ((value & 0x80u) && !Read(SDA)) {
      p->result=5u; /* A released SDA cannot be read high. */
      goto finish;
    }
    Set(SCL,GPIO_PIN_RESET);
    value=(uint8_t)(value<<1);
  }

  /* Ninth clock: master RELEASES SDA; slave alone may acknowledge low. */
  Set(SDA,GPIO_PIN_SET);
  Hold();
  if (!RaiseScl()) { p->result=4u; goto finish; }
  Hold();
  p->ack_idr=GPIOB->IDR;
  p->ack=(p->ack_idr & SDA) ? 2u : 1u;
  p->result=p->ack;
  Set(SCL,GPIO_PIN_RESET);
  Hold();

finish:
  p->stop_ok=Stop();
  if (!p->stop_ok && p->result<=2u) p->result=6u;
}

void SoftI2C_TestRun(void)
{
  GPIO_InitTypeDef pins={0};
  if (g_soft_i2c_diag.started) return;
  g_soft_i2c_diag.started=1u;

  /* Never call MX_I2C1_Init. Reset the hardware block and leave its clock OFF. */
  __HAL_RCC_I2C1_FORCE_RESET();
  __HAL_RCC_I2C1_RELEASE_RESET();
  __HAL_RCC_I2C1_CLK_DISABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_AFIO_CLK_ENABLE();
  Set(BOTH,GPIO_PIN_SET);
  pins.Pin=BOTH;
  pins.Mode=GPIO_MODE_OUTPUT_OD;
  pins.Pull=GPIO_NOPULL;
  pins.Speed=GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB,&pins);
  V1_TimeInit();
  HAL_Delay(100u); /* Allow external OLED power-up, without display init. */

  g_soft_i2c_diag.initial_idr=GPIOB->IDR;
  g_soft_i2c_diag.initial_scl=(g_soft_i2c_diag.initial_idr & SCL)!=0u;
  g_soft_i2c_diag.initial_sda=(g_soft_i2c_diag.initial_idr & SDA)!=0u;
  g_soft_i2c_diag.gpio_crl=GPIOB->CRL;
  g_soft_i2c_diag.gpio_odr=GPIOB->ODR;
  g_soft_i2c_diag.afio_mapr=AFIO->MAPR;
  g_soft_i2c_diag.rcc_apb1enr=RCC->APB1ENR;
  if (!g_soft_i2c_diag.initial_scl || !g_soft_i2c_diag.initial_sda) {
    g_soft_i2c_diag.result=3u;
    goto done;
  }

  Probe(&g_soft_i2c_diag.probe_3c,0x3cu);
  HAL_Delay(5u);
  Probe(&g_soft_i2c_diag.probe_3d,0x3du);
  if (g_soft_i2c_diag.probe_3c.result>2u ||
      g_soft_i2c_diag.probe_3d.result>2u) {
    g_soft_i2c_diag.result=3u;
  } else if (g_soft_i2c_diag.probe_3c.ack==1u ||
             g_soft_i2c_diag.probe_3d.ack==1u) {
    g_soft_i2c_diag.result=1u;
  } else {
    g_soft_i2c_diag.result=2u;
  }
done:
  Set(BOTH,GPIO_PIN_SET);
  Hold();
  g_soft_i2c_diag.final_idr=GPIOB->IDR;
  g_soft_i2c_diag.completed=1u;
}
#endif
