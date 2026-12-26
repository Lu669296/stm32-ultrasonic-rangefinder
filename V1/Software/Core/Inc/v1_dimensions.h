#ifndef V1_DIMENSIONS_H
#define V1_DIMENSIONS_H

#include <stdint.h>

typedef struct {
    uint16_t length_cm;
    uint16_t width_cm;
    uint16_t height_cm;
} V1_Dimensions;

V1_Dimensions V1_DimensionsLoad(void);
int V1_DimensionsSave(const V1_Dimensions *dimensions);

#endif
