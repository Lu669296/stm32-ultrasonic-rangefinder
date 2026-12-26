#ifndef V2_DISTANCE_H
#define V2_DISTANCE_H

#include <stdint.h>

/* Use mm/s and us, then divide by two for the return trip and by ten for cm. */
static inline uint16_t V2_DistanceCm(uint16_t tof_us, int16_t temperature_centi)
{
    const uint32_t speed_mm_s = (uint32_t)(331300 + (606 * (int32_t)temperature_centi) / 100);
    const uint64_t travelled = (uint64_t)tof_us * speed_mm_s;
    return (uint16_t)((travelled + 10000000u) / 20000000u);
}

#endif
