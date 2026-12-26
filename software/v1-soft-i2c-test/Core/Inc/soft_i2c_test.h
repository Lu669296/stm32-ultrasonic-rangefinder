#ifndef SOFT_I2C_TEST_H
#define SOFT_I2C_TEST_H
#include "stm32f1xx_hal.h"

typedef struct {
  uint32_t address7, address_byte;
  uint32_t ack;       /* 0=not sampled, 1=ACK(low), 2=NACK(high) */
  uint32_t ack_idr;
  uint32_t result;    /* 0=not run, 1=ACK, 2=NACK, 3=idle low,
                        4=SCL timeout, 5=SDA high failed, 6=STOP failed */
  uint32_t stop_ok;   /* 0=failed/not run, 1=both lines released high */
} SoftI2C_Probe;

typedef struct {
  uint32_t started, completed;
  uint32_t initial_idr, initial_scl, initial_sda;
  uint32_t gpio_crl, gpio_odr, afio_mapr, rcc_apb1enr;
  SoftI2C_Probe probe_3c, probe_3d;
  uint32_t final_idr;
  uint32_t result;    /* 0=pending, 1=at least one ACK, 2=both NACK,
                        3=bus/line fault (see each probe.result) */
} SoftI2C_Diag;

extern volatile SoftI2C_Diag g_soft_i2c_diag;
void SoftI2C_TestRun(void);
#endif
