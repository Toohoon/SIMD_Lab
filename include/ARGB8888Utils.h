#ifndef ARGB8888_UTILS_H
#define ARGB8888_UTILS_H

#include <cstdint>
#include <cstddef>

void PrintARGB8888Summary(
    const uint8_t* argb,
    int width,
    int height,
    size_t sampleCount
);

#endif
