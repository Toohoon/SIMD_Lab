#include "../include/ARGB8888Utils.h"

#include <array>
#include <iostream>

using namespace std;

void PrintARGB8888Summary(
    const uint8_t* argb,
    int width,
    int height,
    size_t sampleCount
) {
    const size_t pixelCount = static_cast<size_t>(width) * height;
    const size_t byteCount = pixelCount * 4;

    array<size_t, 256> alphaHistogram{};
    uint8_t minAlpha = 255;
    uint8_t maxAlpha = 0;

    for (size_t i = 0; i < pixelCount; i++) {
        uint8_t alpha = argb[i * 4 + 0];
        alphaHistogram[alpha]++;

        if (alpha < minAlpha) minAlpha = alpha;
        if (alpha > maxAlpha) maxAlpha = alpha;
    }

    size_t uniqueAlphaCount = 0;
    for (size_t count : alphaHistogram) {
        if (count > 0) {
            uniqueAlphaCount++;
        }
    }

    cout << "ARGB8888 summary:" << endl;
    cout << "Pixels: " << pixelCount << endl;
    cout << "Bytes: " << byteCount << endl;
    cout << "Layout: A R G B" << endl;
    cout << "Alpha min: " << static_cast<int>(minAlpha) << endl;
    cout << "Alpha max: " << static_cast<int>(maxAlpha) << endl;
    cout << "Unique alpha values: " << uniqueAlphaCount << endl;

    size_t outputCount = sampleCount;
    if (sampleCount == 0 || sampleCount > pixelCount) {
        outputCount = pixelCount;
    }

    if (outputCount == pixelCount) {
        cout << "All pixels:" << endl;
    } else {
        cout << "First " << outputCount << " pixels:" << endl;
    }

    for (size_t i = 0; i < outputCount; i++) {
        size_t index = i * 4;
        cout << "pixel[" << i << "] "
             << "A=" << static_cast<int>(argb[index + 0]) << " "
             << "R=" << static_cast<int>(argb[index + 1]) << " "
             << "G=" << static_cast<int>(argb[index + 2]) << " "
             << "B=" << static_cast<int>(argb[index + 3]) << endl;
    }
}
