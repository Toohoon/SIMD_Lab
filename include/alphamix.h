#ifndef ALPHAMIX_H
#define ALPHAMIX_H

#include <cstdint>

void AlphaMixARGB8888(
    const uint8_t* inputArgb,
    uint8_t* outputArgb,
    int width,
    int height,
    int alpha
);

void AlphaBlendTwoARGB8888(
    const uint8_t* firstArgb,
    const uint8_t* secondArgb,
    uint8_t* outputArgb,
    int width,
    int height,
    int alpha
);

#endif
