#include "../include/ARGB8888ToYUV420.h"

#ifdef USE_MMX
#include <mmintrin.h>
#endif

#ifdef USE_SSE2
#include <emmintrin.h>
#endif

#ifdef USE_AVX2
#include <immintrin.h>
#endif

static inline uint8_t clip(int value) {
    if (value < 0) return 0;
    if (value > 255) return 255;
    return static_cast<uint8_t>(value);
}

static inline uint8_t RGBToYFixed(int r, int g, int b) {
    return clip((77 * r + 150 * g + 29 * b) >> 8);
}

static inline uint8_t RGBToUFixed(int r, int g, int b) {
    return clip(((-43 * r - 85 * g + 128 * b) >> 8) + 128);
}

static inline uint8_t RGBToVFixed(int r, int g, int b) {
    return clip(((128 * r - 107 * g - 21 * b) >> 8) + 128);
}

#if !defined(USE_MMX) && !defined(USE_SSE2) && !defined(USE_AVX2)
static inline uint8_t RGBToY(int r, int g, int b) {
    return RGBToYFixed(r, g, b);
}

static inline uint8_t RGBToU(int r, int g, int b) {
    return RGBToUFixed(r, g, b);
}

static inline uint8_t RGBToV(int r, int g, int b) {
    return RGBToVFixed(r, g, b);
}
#endif

void ARGB8888ToYUV420(
    const uint8_t* argb,
    uint8_t* yuv420,
    int width,
    int height
) {
    int ySize = width * height;
    int uvSize = ySize / 4;

    uint8_t* yPlane = yuv420;
    uint8_t* uPlane = yuv420 + ySize;
    uint8_t* vPlane = yuv420 + ySize + uvSize;

#ifdef USE_AVX2
    const __m256i zero = _mm256_setzero_si256();
    const __m256i yCoeff = _mm256_set_epi16(
        29, 150, 77, 0,
        29, 150, 77, 0,
        29, 150, 77, 0,
        29, 150, 77, 0
    );
    const __m256i uCoeff = _mm256_set_epi16(
        128, -85, -43, 0,
        128, -85, -43, 0,
        128, -85, -43, 0,
        128, -85, -43, 0
    );
    const __m256i vCoeff = _mm256_set_epi16(
        -21, -107, 128, 0,
        -21, -107, 128, 0,
        -21, -107, 128, 0,
        -21, -107, 128, 0
    );

    int pixelCount = width * height;
    int pixelIndex = 0;
    for (; pixelIndex + 7 < pixelCount; pixelIndex += 8) {
        int argbIndex = pixelIndex * 4;
        __m256i pixels = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(argb + argbIndex));

        __m256i loPixels = _mm256_unpacklo_epi8(pixels, zero);
        __m256i hiPixels = _mm256_unpackhi_epi8(pixels, zero);

        __m256i loPairs = _mm256_madd_epi16(loPixels, yCoeff);
        __m256i hiPairs = _mm256_madd_epi16(hiPixels, yCoeff);

        __m256i loSums = _mm256_add_epi32(loPairs, _mm256_srli_si256(loPairs, 4));
        __m256i hiSums = _mm256_add_epi32(hiPairs, _mm256_srli_si256(hiPairs, 4));

        __m128i loSumsLow = _mm256_castsi256_si128(loSums);
        __m128i hiSumsLow = _mm256_castsi256_si128(hiSums);
        __m128i loSumsHigh = _mm256_extracti128_si256(loSums, 1);
        __m128i hiSumsHigh = _mm256_extracti128_si256(hiSums, 1);

        yPlane[pixelIndex] = static_cast<uint8_t>(_mm_cvtsi128_si32(loSumsLow) >> 8);
        yPlane[pixelIndex + 1] = static_cast<uint8_t>(_mm_cvtsi128_si32(_mm_srli_si128(loSumsLow, 8)) >> 8);
        yPlane[pixelIndex + 2] = static_cast<uint8_t>(_mm_cvtsi128_si32(hiSumsLow) >> 8);
        yPlane[pixelIndex + 3] = static_cast<uint8_t>(_mm_cvtsi128_si32(_mm_srli_si128(hiSumsLow, 8)) >> 8);
        yPlane[pixelIndex + 4] = static_cast<uint8_t>(_mm_cvtsi128_si32(loSumsHigh) >> 8);
        yPlane[pixelIndex + 5] = static_cast<uint8_t>(_mm_cvtsi128_si32(_mm_srli_si128(loSumsHigh, 8)) >> 8);
        yPlane[pixelIndex + 6] = static_cast<uint8_t>(_mm_cvtsi128_si32(hiSumsHigh) >> 8);
        yPlane[pixelIndex + 7] = static_cast<uint8_t>(_mm_cvtsi128_si32(_mm_srli_si128(hiSumsHigh, 8)) >> 8);
    }

    for (; pixelIndex < pixelCount; pixelIndex++) {
        int argbIndex = pixelIndex * 4;
        int r = argb[argbIndex + 1];
        int g = argb[argbIndex + 2];
        int b = argb[argbIndex + 3];

        yPlane[pixelIndex] = RGBToYFixed(r, g, b);
    }

    for (int y = 0; y < height; y += 2) {
        int firstRow = y * width;
        int secondRow = (y + 1) * width;
        int x = 0;

        for (; x + 7 < width; x += 8) {
            int p0 = (firstRow + x) * 4;
            int p8 = (secondRow + x) * 4;

            __m256i row0 = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(argb + p0));
            __m256i row1 = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(argb + p8));

            __m256i row0Lo = _mm256_unpacklo_epi8(row0, zero);
            __m256i row0Hi = _mm256_unpackhi_epi8(row0, zero);
            __m256i row1Lo = _mm256_unpacklo_epi8(row1, zero);
            __m256i row1Hi = _mm256_unpackhi_epi8(row1, zero);

            __m256i leftRows = _mm256_add_epi16(row0Lo, row1Lo);
            __m256i rightRows = _mm256_add_epi16(row0Hi, row1Hi);

            __m256i leftSum = _mm256_add_epi16(leftRows, _mm256_srli_si256(leftRows, 8));
            __m256i rightSum = _mm256_add_epi16(rightRows, _mm256_srli_si256(rightRows, 8));

            __m256i sums = _mm256_unpacklo_epi64(leftSum, rightSum);
            __m256i avg = _mm256_srli_epi16(sums, 2);

            __m256i uPairs = _mm256_madd_epi16(avg, uCoeff);
            __m256i vPairs = _mm256_madd_epi16(avg, vCoeff);

            __m256i uSum = _mm256_add_epi32(uPairs, _mm256_srli_si256(uPairs, 4));
            __m256i vSum = _mm256_add_epi32(vPairs, _mm256_srli_si256(vPairs, 4));

            __m128i uLow = _mm256_castsi256_si128(uSum);
            __m128i vLow = _mm256_castsi256_si128(vSum);
            __m128i uHigh = _mm256_extracti128_si256(uSum, 1);
            __m128i vHigh = _mm256_extracti128_si256(vSum, 1);

            int u0 = (_mm_cvtsi128_si32(uLow) >> 8) + 128;
            int v0 = (_mm_cvtsi128_si32(vLow) >> 8) + 128;
            int u1 = (_mm_cvtsi128_si32(_mm_srli_si128(uLow, 8)) >> 8) + 128;
            int v1 = (_mm_cvtsi128_si32(_mm_srli_si128(vLow, 8)) >> 8) + 128;
            int u2 = (_mm_cvtsi128_si32(uHigh) >> 8) + 128;
            int v2 = (_mm_cvtsi128_si32(vHigh) >> 8) + 128;
            int u3 = (_mm_cvtsi128_si32(_mm_srli_si128(uHigh, 8)) >> 8) + 128;
            int v3 = (_mm_cvtsi128_si32(_mm_srli_si128(vHigh, 8)) >> 8) + 128;
            int uvIndex = (y / 2) * (width / 2) + (x / 2);

            uPlane[uvIndex] = clip(u0);
            vPlane[uvIndex] = clip(v0);
            uPlane[uvIndex + 1] = clip(u1);
            vPlane[uvIndex + 1] = clip(v1);
            uPlane[uvIndex + 2] = clip(u2);
            vPlane[uvIndex + 2] = clip(v2);
            uPlane[uvIndex + 3] = clip(u3);
            vPlane[uvIndex + 3] = clip(v3);
        }

        for (; x < width; x += 2) {
            int p0 = (firstRow + x) * 4;
            int p2 = (secondRow + x) * 4;

            __m128i row0 = _mm_loadl_epi64(reinterpret_cast<const __m128i*>(argb + p0));
            __m128i row1 = _mm_loadl_epi64(reinterpret_cast<const __m128i*>(argb + p2));

            __m128i row0_16 = _mm_unpacklo_epi8(row0, _mm_setzero_si128());
            __m128i row1_16 = _mm_unpacklo_epi8(row1, _mm_setzero_si128());

            __m128i sumRows = _mm_add_epi16(row0_16, row1_16);
            __m128i sum = _mm_add_epi16(sumRows, _mm_srli_si128(sumRows, 8));
            __m128i avg = _mm_srli_epi16(sum, 2);

            __m128i uCoeff128 = _mm_set_epi16(128, -85, -43, 0, 128, -85, -43, 0);
            __m128i vCoeff128 = _mm_set_epi16(-21, -107, 128, 0, -21, -107, 128, 0);
            __m128i uPairs = _mm_madd_epi16(avg, uCoeff128);
            __m128i vPairs = _mm_madd_epi16(avg, vCoeff128);

            __m128i uSum = _mm_add_epi32(uPairs, _mm_srli_si128(uPairs, 4));
            __m128i vSum = _mm_add_epi32(vPairs, _mm_srli_si128(vPairs, 4));

            int u = (_mm_cvtsi128_si32(uSum) >> 8) + 128;
            int v = (_mm_cvtsi128_si32(vSum) >> 8) + 128;
            int uvIndex = (y / 2) * (width / 2) + (x / 2);

            uPlane[uvIndex] = clip(u);
            vPlane[uvIndex] = clip(v);
        }
    }
#elif defined(USE_SSE2)
    const __m128i zero = _mm_setzero_si128();
    const __m128i yCoeff = _mm_set_epi16(29, 150, 77, 0, 29, 150, 77, 0);
    const __m128i uCoeff = _mm_set_epi16(128, -85, -43, 0, 128, -85, -43, 0);
    const __m128i vCoeff = _mm_set_epi16(-21, -107, 128, 0, -21, -107, 128, 0);

    int pixelCount = width * height;
    int pixelIndex = 0;
    for (; pixelIndex + 3 < pixelCount; pixelIndex += 4) {
        int argbIndex = pixelIndex * 4;
        __m128i pixels = _mm_loadu_si128(reinterpret_cast<const __m128i*>(argb + argbIndex));

        __m128i firstTwoPixels = _mm_unpacklo_epi8(pixels, zero);
        __m128i secondTwoPixels = _mm_unpackhi_epi8(pixels, zero);

        __m128i firstPairs = _mm_madd_epi16(firstTwoPixels, yCoeff);
        __m128i secondPairs = _mm_madd_epi16(secondTwoPixels, yCoeff);

        __m128i firstSums = _mm_add_epi32(firstPairs, _mm_srli_si128(firstPairs, 4));//4bytes
        __m128i secondSums = _mm_add_epi32(secondPairs, _mm_srli_si128(secondPairs, 4));//4bytes

        yPlane[pixelIndex] = static_cast<uint8_t>(_mm_cvtsi128_si32(firstSums) >> 8);
        yPlane[pixelIndex + 1] = static_cast<uint8_t>(
            _mm_cvtsi128_si32(_mm_srli_si128(firstSums, 8)) >> 8
        );
        yPlane[pixelIndex + 2] = static_cast<uint8_t>(_mm_cvtsi128_si32(secondSums) >> 8);
        yPlane[pixelIndex + 3] = static_cast<uint8_t>(
            _mm_cvtsi128_si32(_mm_srli_si128(secondSums, 8)) >> 8
        );
    }

    for (; pixelIndex < pixelCount; pixelIndex++) {
        int argbIndex = pixelIndex * 4;
        int r = argb[argbIndex + 1];
        int g = argb[argbIndex + 2];
        int b = argb[argbIndex + 3];

        yPlane[pixelIndex] = RGBToYFixed(r, g, b);
    }

    for (int y = 0; y < height; y += 2) {
        int firstRow = y * width;
        int secondRow = (y + 1) * width;
        int x = 0;

        for (; x + 3 < width; x += 4) {
            int p0 = (firstRow + x) * 4;
            int p4 = (secondRow + x) * 4;

            __m128i row0 = _mm_loadu_si128(reinterpret_cast<const __m128i*>(argb + p0));
            __m128i row1 = _mm_loadu_si128(reinterpret_cast<const __m128i*>(argb + p4));

            __m128i row0Lo = _mm_unpacklo_epi8(row0, zero);
            __m128i row0Hi = _mm_unpackhi_epi8(row0, zero);
            __m128i row1Lo = _mm_unpacklo_epi8(row1, zero);
            __m128i row1Hi = _mm_unpackhi_epi8(row1, zero);

            __m128i leftRows = _mm_add_epi16(row0Lo, row1Lo);
            __m128i rightRows = _mm_add_epi16(row0Hi, row1Hi);

            __m128i leftSum = _mm_add_epi16(leftRows, _mm_srli_si128(leftRows, 8));
            __m128i rightSum = _mm_add_epi16(rightRows, _mm_srli_si128(rightRows, 8));

            __m128i sums = _mm_unpacklo_epi64(leftSum, rightSum);
            __m128i avg = _mm_srli_epi16(sums, 2);

            __m128i uPairs = _mm_madd_epi16(avg, uCoeff);
            __m128i vPairs = _mm_madd_epi16(avg, vCoeff);

            __m128i uSum = _mm_add_epi32(uPairs, _mm_srli_si128(uPairs, 4));//4bytes
            __m128i vSum = _mm_add_epi32(vPairs, _mm_srli_si128(vPairs, 4));//4bytes

            int u0 = (_mm_cvtsi128_si32(uSum) >> 8) + 128;
            int v0 = (_mm_cvtsi128_si32(vSum) >> 8) + 128;
            int u1 = (_mm_cvtsi128_si32(_mm_srli_si128(uSum, 8)) >> 8) + 128;
            int v1 = (_mm_cvtsi128_si32(_mm_srli_si128(vSum, 8)) >> 8) + 128;
            int uvIndex = (y / 2) * (width / 2) + (x / 2);

            uPlane[uvIndex] = clip(u0);
            vPlane[uvIndex] = clip(v0);
            uPlane[uvIndex + 1] = clip(u1);
            vPlane[uvIndex + 1] = clip(v1);
        }

        for (; x < width; x += 2) {
            int p0 = (firstRow + x) * 4;
            int p2 = (secondRow + x) * 4;

            __m128i row0 = _mm_loadl_epi64(reinterpret_cast<const __m128i*>(argb + p0));
            __m128i row1 = _mm_loadl_epi64(reinterpret_cast<const __m128i*>(argb + p2));

            __m128i row0_16 = _mm_unpacklo_epi8(row0, zero);
            __m128i row1_16 = _mm_unpacklo_epi8(row1, zero);

            __m128i sumRows = _mm_add_epi16(row0_16, row1_16);
            __m128i sum = _mm_add_epi16(sumRows, _mm_srli_si128(sumRows, 8));//8bytes
            __m128i avg = _mm_srli_epi16(sum, 2);

            __m128i uPairs = _mm_madd_epi16(avg, uCoeff);
            __m128i vPairs = _mm_madd_epi16(avg, vCoeff);

            __m128i uSum = _mm_add_epi32(uPairs, _mm_srli_si128(uPairs, 4));//4bytes
            __m128i vSum = _mm_add_epi32(vPairs, _mm_srli_si128(vPairs, 4));//4bytes

            int u = (_mm_cvtsi128_si32(uSum) >> 8) + 128;
            int v = (_mm_cvtsi128_si32(vSum) >> 8) + 128;
            int uvIndex = (y / 2) * (width / 2) + (x / 2);

            uPlane[uvIndex] = clip(u);
            vPlane[uvIndex] = clip(v);
        }
    }
#elif defined(USE_MMX)
    const __m64 zero = _mm_setzero_si64();
    const __m64 yCoeff = _mm_set_pi16(29, 150, 77, 0);
    const __m64 uCoeff = _mm_set_pi16(128, -85, -43, 0);
    const __m64 vCoeff = _mm_set_pi16(-21, -107, 128, 0);

    int pixelCount = width * height;
    int pixelIndex = 0;
    for (; pixelIndex + 1 < pixelCount; pixelIndex += 2) {
        int argbIndex = pixelIndex * 4;
        __m64 pixels = *reinterpret_cast<const __m64*>(argb + argbIndex);

        __m64 firstPixel = _mm_unpacklo_pi8(pixels, zero);
        __m64 secondPixel = _mm_unpackhi_pi8(pixels, zero);

        __m64 firstPairs = _mm_madd_pi16(firstPixel, yCoeff);
        __m64 secondPairs = _mm_madd_pi16(secondPixel, yCoeff);

        __m64 firstSum = _mm_add_pi32(firstPairs, _mm_srli_si64(firstPairs, 32));//先进行左移8 位的乘法得到 Y 值的高 32 位和低 32 位，然后将它们相加得到最终的 Y 值
        __m64 secondSum = _mm_add_pi32(secondPairs, _mm_srli_si64(secondPairs, 32));//同上

        yPlane[pixelIndex] = static_cast<uint8_t>(_mm_cvtsi64_si32(firstSum) >> 8);
        yPlane[pixelIndex + 1] = static_cast<uint8_t>(_mm_cvtsi64_si32(secondSum) >> 8);
    }

    for (; pixelIndex < pixelCount; pixelIndex++) {
        int argbIndex = pixelIndex * 4;
        int r = argb[argbIndex + 1];
        int g = argb[argbIndex + 2];
        int b = argb[argbIndex + 3];

        yPlane[pixelIndex] = RGBToYFixed(r, g, b);
    }

    for (int y = 0; y < height; y += 2) {
        int firstRow = y * width;
        int secondRow = (y + 1) * width;

        for (int x = 0; x < width; x += 2) {
            int p0 = (firstRow + x) * 4;
            int p2 = (secondRow + x) * 4;

            __m64 row0 = *reinterpret_cast<const __m64*>(argb + p0);
            __m64 row1 = *reinterpret_cast<const __m64*>(argb + p2);

            __m64 pixel0 = _mm_unpacklo_pi8(row0, zero);
            __m64 pixel1 = _mm_unpackhi_pi8(row0, zero);
            __m64 pixel2 = _mm_unpacklo_pi8(row1, zero);
            __m64 pixel3 = _mm_unpackhi_pi8(row1, zero);

            __m64 sumRows0 = _mm_add_pi16(pixel0, pixel2);
            __m64 sumRows1 = _mm_add_pi16(pixel1, pixel3);
            __m64 sum = _mm_add_pi16(sumRows0, sumRows1);

            __m64 avg = _mm_srli_pi16(sum, 2);

            __m64 uPairs = _mm_madd_pi16(avg, uCoeff);
            __m64 vPairs = _mm_madd_pi16(avg, vCoeff);

            __m64 uSum = _mm_add_pi32(uPairs, _mm_srli_si64(uPairs, 32));
            __m64 vSum = _mm_add_pi32(vPairs, _mm_srli_si64(vPairs, 32));

            int u = (_mm_cvtsi64_si32(uSum) >> 8) + 128;
            int v = (_mm_cvtsi64_si32(vSum) >> 8) + 128;
            int uvIndex = (y / 2) * (width / 2) + (x / 2);

            uPlane[uvIndex] = clip(u);
            vPlane[uvIndex] = clip(v);
        }
    }

    _mm_empty();
#else
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            int pixelIndex = y * width + x;
            int argbIndex = pixelIndex * 4;

            int r = argb[argbIndex + 1];
            int g = argb[argbIndex + 2];
            int b = argb[argbIndex + 3];

            yPlane[pixelIndex] = RGBToY(r, g, b);
        }
    }

    for (int y = 0; y < height; y += 2) {
        for (int x = 0; x < width; x += 2) {
            int rSum = 0;
            int gSum = 0;
            int bSum = 0;

            for (int dy = 0; dy < 2; dy++) {
                for (int dx = 0; dx < 2; dx++) {
                    int pixelIndex = (y + dy) * width + (x + dx);
                    int argbIndex = pixelIndex * 4;

                    rSum += argb[argbIndex + 1];
                    gSum += argb[argbIndex + 2];
                    bSum += argb[argbIndex + 3];
                }
            }

            int r = rSum / 4;
            int g = gSum / 4;
            int b = bSum / 4;
            int uvIndex = (y / 2) * (width / 2) + (x / 2);

            uPlane[uvIndex] = RGBToU(r, g, b);
            vPlane[uvIndex] = RGBToV(r, g, b);
        }
    }
#endif
}
