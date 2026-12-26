#include "v1_logic.h"
#define CHECK(condition) do { ++checks; if (!(condition)) return checks; } while (0)
unsigned logic_run_tests(void)
{
    unsigned checks=0;
    int16_t value=0;
    uint8_t scratch[9]={0x91,0x01,0x4b,0x46,0x7f,0xff,0x0c,0x10,0x70};
    uint8_t zero[9]={0};
    const uint8_t crc_vector[]="123456789";
    V1_Key key={0};
    CHECK(V1_CRC8(crc_vector,9)==0xa1);
    CHECK(V1_DecodeTemperature(scratch,&value) && value==2506);
    scratch[0]^=1; CHECK(!V1_DecodeTemperature(scratch,&value));
    CHECK(!V1_DecodeTemperature(zero,&value));
    scratch[0]=0x5e; scratch[1]=0xff; scratch[8]=V1_CRC8(scratch,8);
    CHECK(V1_DecodeTemperature(scratch,&value) && value==-1012);
    scratch[0]=0x90; scratch[1]=0x07; scratch[8]=V1_CRC8(scratch,8);
    CHECK(V1_DecodeTemperature(scratch,&value) && value==12100);
    scratch[1]=0x08; scratch[8]=V1_CRC8(scratch,8);
    CHECK(!V1_DecodeTemperature(scratch,&value));
    CHECK(V1_Elapsed16(65530,5814)==5820);
    CHECK(!V1_EchoInWindow(999,1000,30000));
    CHECK(V1_EchoInWindow(1000,1000,30000));
    CHECK(V1_EchoInWindow(5820,1000,30000));
    CHECK(!V1_EchoInWindow(30000,1000,30000));
    CHECK(V1_TimeReached32(10,0xfffffff0u,26));
    CHECK(!V1_TimeReached32(10,0xfffffff0u,27));
    CHECK(!V1_KeyUpdate(&key,1,100));
    CHECK(!V1_KeyUpdate(&key,1,119));
    CHECK(V1_KeyUpdate(&key,1,120));
    CHECK(!V1_KeyUpdate(&key,1,300));
    CHECK(!V1_KeyUpdate(&key,0,301));
    CHECK(!V1_KeyUpdate(&key,0,321));
    CHECK(!V1_KeyUpdate(&key,1,330));
    CHECK(V1_KeyUpdate(&key,1,350));
    key=(V1_Key){0};
    CHECK(!V1_KeyUpdate(&key,1,0xfffffff0u));
    CHECK(V1_KeyUpdate(&key,1,4));
    CHECK(!V1_KeyUpdate(&key,0,5));
    CHECK(!V1_KeyUpdate(&key,1,6));
    CHECK(!V1_KeyUpdate(&key,1,26));
    return 0;
}
