#ifndef ARGB8888_TO_YUV420_H
#define ARGB8888_TO_YUV420_H

#include <cstdint>

void ARGB8888ToYUV420(
    const uint8_t* argb,
    uint8_t* yuv420,
    int width,
    int height
);

#endif
