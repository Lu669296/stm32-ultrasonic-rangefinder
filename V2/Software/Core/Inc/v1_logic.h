#ifndef V1_LOGIC_H
#define V1_LOGIC_H
#include <stdint.h>

typedef struct { uint32_t changed_ms; uint8_t raw_down, stable_down; } V1_Key;

static inline uint8_t V1_CRC8(const uint8_t *data, unsigned count)
{
    uint8_t crc=0;
    while (count--) {
        uint8_t in=*data++;
        for (unsigned bit=0;bit<8;++bit) {
            uint8_t mix=(uint8_t)((crc^in)&1u);
            crc>>=1;
            if (mix) crc^=0x8cu;
            in>>=1;
        }
    }
    return crc;
}
static inline int V1_DecodeTemperature(const uint8_t sp[9], int16_t *centi)
{
    uint8_t nonzero=0;
    for (unsigned i=0;i<9;++i) nonzero|=sp[i];
    if (!nonzero || V1_CRC8(sp,8)!=sp[8]) return 0;
    int16_t raw=(int16_t)((uint16_t)sp[0]|((uint16_t)sp[1]<<8));
    unsigned resolution=(sp[4]>>5)&3u;
    if (resolution<3u) raw=(int16_t)(raw & (int16_t)~((1u<<(3u-resolution))-1u));
    if (raw < -880 || raw > 2000) return 0;
    *centi=(int16_t)(((int32_t)raw*100)/16);
    return 1;
}
static inline uint16_t V1_Elapsed16(uint16_t start, uint16_t end)
{ return (uint16_t)(end-start); }
static inline int V1_EchoInWindow(uint16_t elapsed, uint16_t blank, uint16_t deadline)
{ return elapsed>=blank && elapsed<deadline; }
static inline int V1_TimeReached32(uint32_t now, uint32_t start, uint32_t delay)
{ return (uint32_t)(now-start)>=delay; }
static inline int V1_KeyUpdate(V1_Key *key, uint8_t down, uint32_t now)
{
    if (down!=key->raw_down) { key->raw_down=down; key->changed_ms=now; }
    if (key->stable_down!=down && V1_TimeReached32(now,key->changed_ms,20)) {
        key->stable_down=down;
        return down!=0;
    }
    return 0;
}
#endif
