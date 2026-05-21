#include "../include/YUV420ToARGB8888.h"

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

void YUV420ToARGB8888(
    const uint8_t* yuv420,
    uint8_t* argb,
    int width,
    int height
) {
    int ySize = width * height;
    int uvSize = ySize / 4;

    const uint8_t* yPlane = yuv420;
    const uint8_t* uPlane = yuv420 + ySize;
    const uint8_t* vPlane = yuv420 + ySize + uvSize;

#ifdef USE_AVX2
    const __m256i rgbWordMask = _mm256_set_epi16(
        static_cast<short>(0xffff),
        static_cast<short>(0xffff),
        static_cast<short>(0xffff),
        static_cast<short>(0x0000),
        static_cast<short>(0xffff),
        static_cast<short>(0xffff),
        static_cast<short>(0xffff),
        static_cast<short>(0x0000),
        static_cast<short>(0xffff),
        static_cast<short>(0xffff),
        static_cast<short>(0xffff),
        static_cast<short>(0x0000),
        static_cast<short>(0xffff),
        static_cast<short>(0xffff),
        static_cast<short>(0xffff),
        static_cast<short>(0x0000)
    );
    const __m256i alphaWord = _mm256_set_epi16(
        static_cast<short>(0x0000),
        static_cast<short>(0x0000),
        static_cast<short>(0x0000),
        static_cast<short>(0x00ff),
        static_cast<short>(0x0000),
        static_cast<short>(0x0000),
        static_cast<short>(0x0000),
        static_cast<short>(0x00ff),
        static_cast<short>(0x0000),
        static_cast<short>(0x0000),
        static_cast<short>(0x0000),
        static_cast<short>(0x00ff),
        static_cast<short>(0x0000),
        static_cast<short>(0x0000),
        static_cast<short>(0x0000),
        static_cast<short>(0x00ff)
    );

    for (int y = 0; y < height; y++) {
        int rowStart = y * width;
        int uvRowStart = (y / 2) * (width / 2);
        int x = 0;

        for (; x + 7 < width; x += 8) {
            int yIndex = rowStart + x;
            int uvIndex = uvRowStart + (x / 2);

            int d0 = uPlane[uvIndex] - 128;
            int e0 = vPlane[uvIndex] - 128;
            int d1 = uPlane[uvIndex + 1] - 128;
            int e1 = vPlane[uvIndex + 1] - 128;
            int d2 = uPlane[uvIndex + 2] - 128;
            int e2 = vPlane[uvIndex + 2] - 128;
            int d3 = uPlane[uvIndex + 3] - 128;
            int e3 = vPlane[uvIndex + 3] - 128;

            int rAdd0 = (359 * e0) >> 8;
            int gAdd0 = -((88 * d0) >> 8) - ((183 * e0) >> 8);
            int bAdd0 = (454 * d0) >> 8;
            int rAdd1 = (359 * e1) >> 8;
            int gAdd1 = -((88 * d1) >> 8) - ((183 * e1) >> 8);
            int bAdd1 = (454 * d1) >> 8;
            int rAdd2 = (359 * e2) >> 8;
            int gAdd2 = -((88 * d2) >> 8) - ((183 * e2) >> 8);
            int bAdd2 = (454 * d2) >> 8;
            int rAdd3 = (359 * e3) >> 8;
            int gAdd3 = -((88 * d3) >> 8) - ((183 * e3) >> 8);
            int bAdd3 = (454 * d3) >> 8;

            __m256i offsets0123 = _mm256_set_epi16(
                static_cast<short>(bAdd1),
                static_cast<short>(gAdd1),
                static_cast<short>(rAdd1),
                static_cast<short>(0),
                static_cast<short>(bAdd1),
                static_cast<short>(gAdd1),
                static_cast<short>(rAdd1),
                static_cast<short>(0),
                static_cast<short>(bAdd0),
                static_cast<short>(gAdd0),
                static_cast<short>(rAdd0),
                static_cast<short>(0),
                static_cast<short>(bAdd0),
                static_cast<short>(gAdd0),
                static_cast<short>(rAdd0),
                static_cast<short>(0)
            );
            __m256i offsets4567 = _mm256_set_epi16(
                static_cast<short>(bAdd3),
                static_cast<short>(gAdd3),
                static_cast<short>(rAdd3),
                static_cast<short>(0),
                static_cast<short>(bAdd3),
                static_cast<short>(gAdd3),
                static_cast<short>(rAdd3),
                static_cast<short>(0),
                static_cast<short>(bAdd2),
                static_cast<short>(gAdd2),
                static_cast<short>(rAdd2),
                static_cast<short>(0),
                static_cast<short>(bAdd2),
                static_cast<short>(gAdd2),
                static_cast<short>(rAdd2),
                static_cast<short>(0)
            );
            __m256i y0123 = _mm256_set_epi16(
                static_cast<short>(yPlane[yIndex + 3]),
                static_cast<short>(yPlane[yIndex + 3]),
                static_cast<short>(yPlane[yIndex + 3]),
                static_cast<short>(yPlane[yIndex + 3]),
                static_cast<short>(yPlane[yIndex + 2]),
                static_cast<short>(yPlane[yIndex + 2]),
                static_cast<short>(yPlane[yIndex + 2]),
                static_cast<short>(yPlane[yIndex + 2]),
                static_cast<short>(yPlane[yIndex + 1]),
                static_cast<short>(yPlane[yIndex + 1]),
                static_cast<short>(yPlane[yIndex + 1]),
                static_cast<short>(yPlane[yIndex + 1]),
                static_cast<short>(yPlane[yIndex]),
                static_cast<short>(yPlane[yIndex]),
                static_cast<short>(yPlane[yIndex]),
                static_cast<short>(yPlane[yIndex])
            );
            __m256i y4567 = _mm256_set_epi16(
                static_cast<short>(yPlane[yIndex + 7]),
                static_cast<short>(yPlane[yIndex + 7]),
                static_cast<short>(yPlane[yIndex + 7]),
                static_cast<short>(yPlane[yIndex + 7]),
                static_cast<short>(yPlane[yIndex + 6]),
                static_cast<short>(yPlane[yIndex + 6]),
                static_cast<short>(yPlane[yIndex + 6]),
                static_cast<short>(yPlane[yIndex + 6]),
                static_cast<short>(yPlane[yIndex + 5]),
                static_cast<short>(yPlane[yIndex + 5]),
                static_cast<short>(yPlane[yIndex + 5]),
                static_cast<short>(yPlane[yIndex + 5]),
                static_cast<short>(yPlane[yIndex + 4]),
                static_cast<short>(yPlane[yIndex + 4]),
                static_cast<short>(yPlane[yIndex + 4]),
                static_cast<short>(yPlane[yIndex + 4])
            );

            __m256i pixels0123 = _mm256_add_epi16(y0123, offsets0123);
            __m256i pixels4567 = _mm256_add_epi16(y4567, offsets4567);

            pixels0123 = _mm256_or_si256(_mm256_and_si256(pixels0123, rgbWordMask), alphaWord);
            pixels4567 = _mm256_or_si256(_mm256_and_si256(pixels4567, rgbWordMask), alphaWord);

            __m256i packed = _mm256_packus_epi16(pixels0123, pixels4567);
            packed = _mm256_permute4x64_epi64(packed, 0xd8);
            _mm256_storeu_si256(reinterpret_cast<__m256i*>(argb + yIndex * 4), packed);
        }

        for (; x < width; x++) {
            int yIndex = rowStart + x;
            int uvIndex = uvRowStart + (x / 2);

            int Y = yPlane[yIndex];
            int U = uPlane[uvIndex];
            int V = vPlane[uvIndex];

            int D = U - 128;
            int E = V - 128;

            int R = Y + ((359 * E) >> 8);
            int G = Y - ((88 * D) >> 8) - ((183 * E) >> 8);
            int B = Y + ((454 * D) >> 8);

            int argbIndex = yIndex * 4;

            argb[argbIndex + 0] = 255;
            argb[argbIndex + 1] = clip(R);
            argb[argbIndex + 2] = clip(G);
            argb[argbIndex + 3] = clip(B);
        }
    }
#elif defined(USE_SSE2)
    const __m128i rgbWordMask = _mm_set_epi16(
        static_cast<short>(0xffff),
        static_cast<short>(0xffff),
        static_cast<short>(0xffff),
        static_cast<short>(0x0000),
        static_cast<short>(0xffff),
        static_cast<short>(0xffff),
        static_cast<short>(0xffff),
        static_cast<short>(0x0000)
    );
    const __m128i alphaWord = _mm_set_epi16(
        static_cast<short>(0x0000),
        static_cast<short>(0x0000),
        static_cast<short>(0x0000),
        static_cast<short>(0x00ff),
        static_cast<short>(0x0000),
        static_cast<short>(0x0000),
        static_cast<short>(0x0000),
        static_cast<short>(0x00ff)
    );

    for (int y = 0; y < height; y++) {
        int rowStart = y * width;
        int uvRowStart = (y / 2) * (width / 2);
        int x = 0;

        for (; x + 3 < width; x += 4) {
            int yIndex = rowStart + x;
            int uvIndex0 = uvRowStart + (x / 2);
            int uvIndex1 = uvIndex0 + 1;

            int d0 = uPlane[uvIndex0] - 128;
            int e0 = vPlane[uvIndex0] - 128;
            int d1 = uPlane[uvIndex1] - 128;
            int e1 = vPlane[uvIndex1] - 128;

            int rAdd0 = (359 * e0) >> 8;
            int gAdd0 = -((88 * d0) >> 8) - ((183 * e0) >> 8);
            int bAdd0 = (454 * d0) >> 8;
            int rAdd1 = (359 * e1) >> 8;
            int gAdd1 = -((88 * d1) >> 8) - ((183 * e1) >> 8);
            int bAdd1 = (454 * d1) >> 8;

            __m128i offsets01 = _mm_set_epi16(
                static_cast<short>(bAdd0),
                static_cast<short>(gAdd0),
                static_cast<short>(rAdd0),
                static_cast<short>(0),
                static_cast<short>(bAdd0),
                static_cast<short>(gAdd0),
                static_cast<short>(rAdd0),
                static_cast<short>(0)
            );
            __m128i offsets23 = _mm_set_epi16(
                static_cast<short>(bAdd1),
                static_cast<short>(gAdd1),
                static_cast<short>(rAdd1),
                static_cast<short>(0),
                static_cast<short>(bAdd1),
                static_cast<short>(gAdd1),
                static_cast<short>(rAdd1),
                static_cast<short>(0)
            );
            __m128i y01 = _mm_set_epi16(
                static_cast<short>(yPlane[yIndex + 1]),
                static_cast<short>(yPlane[yIndex + 1]),
                static_cast<short>(yPlane[yIndex + 1]),
                static_cast<short>(yPlane[yIndex + 1]),
                static_cast<short>(yPlane[yIndex]),
                static_cast<short>(yPlane[yIndex]),
                static_cast<short>(yPlane[yIndex]),
                static_cast<short>(yPlane[yIndex])
            );
            __m128i y23 = _mm_set_epi16(
                static_cast<short>(yPlane[yIndex + 3]),
                static_cast<short>(yPlane[yIndex + 3]),
                static_cast<short>(yPlane[yIndex + 3]),
                static_cast<short>(yPlane[yIndex + 3]),
                static_cast<short>(yPlane[yIndex + 2]),
                static_cast<short>(yPlane[yIndex + 2]),
                static_cast<short>(yPlane[yIndex + 2]),
                static_cast<short>(yPlane[yIndex + 2])
            );

            __m128i pixels01 = _mm_add_epi16(y01, offsets01);
            __m128i pixels23 = _mm_add_epi16(y23, offsets23);

            pixels01 = _mm_or_si128(_mm_and_si128(pixels01, rgbWordMask), alphaWord);
            pixels23 = _mm_or_si128(_mm_and_si128(pixels23, rgbWordMask), alphaWord);

            __m128i packed = _mm_packus_epi16(pixels01, pixels23);
            _mm_storeu_si128(reinterpret_cast<__m128i*>(argb + yIndex * 4), packed);
        }

        for (; x < width; x++) {
            int yIndex = rowStart + x;
            int uvIndex = uvRowStart + (x / 2);

            int Y = yPlane[yIndex];
            int U = uPlane[uvIndex];
            int V = vPlane[uvIndex];

            int D = U - 128;
            int E = V - 128;

            int R = Y + ((359 * E) >> 8);
            int G = Y - ((88 * D) >> 8) - ((183 * E) >> 8);
            int B = Y + ((454 * D) >> 8);

            int argbIndex = yIndex * 4;

            argb[argbIndex + 0] = 255;
            argb[argbIndex + 1] = clip(R);
            argb[argbIndex + 2] = clip(G);
            argb[argbIndex + 3] = clip(B);
        }
    }
#elif defined(USE_MMX)
    /*
     * Alternative MMX idea kept for reference:
     *
     * Use _mm_madd_pi16 to compute one pixel as dot products:
     *
     * const __m64 rCoeff = _mm_set_pi16(359, 0, 256, 0);
     * const __m64 gCoeff = _mm_set_pi16(-183, -88, 256, 0);
     * const __m64 bCoeff = _mm_set_pi16(0, 454, 256, 0);
     *
     * __m64 data = _mm_set_pi16(e, d, Y, 0);
     *
     * __m64 rPairs = _mm_madd_pi16(data, rCoeff);
     * __m64 gPairs = _mm_madd_pi16(data, gCoeff);
     * __m64 bPairs = _mm_madd_pi16(data, bCoeff);
     *
     * __m64 rSum = _mm_add_pi32(rPairs, _mm_srli_si64(rPairs, 32));
     * __m64 gSum = _mm_add_pi32(gPairs, _mm_srli_si64(gPairs, 32));
     * __m64 bSum = _mm_add_pi32(bPairs, _mm_srli_si64(bPairs, 32));
     *
     * int R = _mm_cvtsi64_si32(rSum) >> 8;
     * int G = _mm_cvtsi64_si32(gSum) >> 8;
     * int B = _mm_cvtsi64_si32(bSum) >> 8;
     *
     * This keeps the formula as:
     * R = (256 * Y + 359 * E) >> 8
     * G = (256 * Y - 88 * D - 183 * E) >> 8
     * B = (256 * Y + 454 * D) >> 8
     */
    const __m64 rgbWordMask = _mm_set_pi16(
        static_cast<short>(0xffff),
        static_cast<short>(0xffff),
        static_cast<short>(0xffff),
        static_cast<short>(0x0000)
    );
    const __m64 alphaWord = _mm_set_pi16(
        static_cast<short>(0x0000),
        static_cast<short>(0x0000),
        static_cast<short>(0x0000),
        static_cast<short>(0x00ff)
    );

    for (int y = 0; y < height; y++) {
        int rowStart = y * width;
        int uvRowStart = (y / 2) * (width / 2);
        int x = 0;

        for (; x + 1 < width; x += 2) {
            int yIndex = rowStart + x;
            int uvIndex = uvRowStart + (x / 2);

            int y0 = yPlane[yIndex];
            int y1 = yPlane[yIndex + 1];
            int d = uPlane[uvIndex] - 128;
            int e = vPlane[uvIndex] - 128;

            int rAdd = (359 * e) >> 8;
            int gAdd = -((88 * d) >> 8) - ((183 * e) >> 8);
            int bAdd = (454 * d) >> 8;

            __m64 offsets = _mm_set_pi16(
                static_cast<short>(bAdd),
                static_cast<short>(gAdd),
                static_cast<short>(rAdd),
                static_cast<short>(0)
            );

            __m64 firstPixel = _mm_add_pi16(_mm_set1_pi16(static_cast<short>(y0)), offsets);
            __m64 secondPixel = _mm_add_pi16(_mm_set1_pi16(static_cast<short>(y1)), offsets);

            firstPixel = _mm_or_si64(_mm_and_si64(firstPixel, rgbWordMask), alphaWord);
            secondPixel = _mm_or_si64(_mm_and_si64(secondPixel, rgbWordMask), alphaWord);

            __m64 packed = _mm_packs_pu16(firstPixel, secondPixel);
            *reinterpret_cast<__m64*>(argb + yIndex * 4) = packed;
        }

        for (; x < width; x++) {
            int yIndex = rowStart + x;
            int uvIndex = uvRowStart + (x / 2);

            int Y = yPlane[yIndex];
            int U = uPlane[uvIndex];
            int V = vPlane[uvIndex];

            int D = U - 128;
            int E = V - 128;

            int R = Y + ((359 * E) >> 8);
            int G = Y - ((88 * D) >> 8) - ((183 * E) >> 8);
            int B = Y + ((454 * D) >> 8);

            int argbIndex = yIndex * 4;

            argb[argbIndex + 0] = 255;
            argb[argbIndex + 1] = clip(R);
            argb[argbIndex + 2] = clip(G);
            argb[argbIndex + 3] = clip(B);
        }
    }

    _mm_empty();
#else
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            int yIndex = y * width + x;

            int uvIndex = (y / 2) * (width / 2) + (x / 2);

            int Y = yPlane[yIndex];
            int U = uPlane[uvIndex];
            int V = vPlane[uvIndex];

            int D = U - 128;
            int E = V - 128;

            int R = Y + ((359 * E) >> 8);
            int G = Y - ((88 * D) >> 8) - ((183 * E) >> 8);
            int B = Y + ((454 * D) >> 8);

            int argbIndex = yIndex * 4;

            argb[argbIndex + 0] = 255;       // A
            argb[argbIndex + 1] = clip(R);   // R
            argb[argbIndex + 2] = clip(G);   // G
            argb[argbIndex + 3] = clip(B);   // B
        }
    }
#endif
}
