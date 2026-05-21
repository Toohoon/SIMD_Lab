#ifndef YUV420_TO_ARGB8888_H
#define YUV420_TO_ARGB8888_H

#include <cstdint>

void YUV420ToARGB8888(
    const uint8_t* yuv420,
    uint8_t* argb,
    int width,
    int height
);

#endif
