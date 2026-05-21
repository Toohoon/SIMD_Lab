#include "../include/alphamix.h"

#include <cstddef>

#ifdef USE_MMX
#include <mmintrin.h>
#endif

#ifdef USE_SSE2
#include <emmintrin.h>
#endif

#ifdef USE_AVX2
#include <immintrin.h>
#endif

using namespace std;

void AlphaMixARGB8888(
    const uint8_t* inputArgb,
    uint8_t* outputArgb,
    int width,
    int height,
    int alpha
) {
    const size_t pixelCount = static_cast<size_t>(width) * height;

    if (alpha < 0) alpha = 0;
    if (alpha > 255) alpha = 255;

#ifdef USE_AVX2
    const __m256i zero = _mm256_setzero_si256();
    const __m256i alphaWords = _mm256_set1_epi16(static_cast<short>(alpha));
    const __m256i rgbMask = _mm256_set1_epi32(static_cast<int>(0xffffff00));
    const __m256i alphaBytes = _mm256_set1_epi32(alpha);

    size_t i = 0;
    for (; i + 7 < pixelCount; i += 8) {
        const size_t index = i * 4;
        __m256i pixels = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(inputArgb + index));

        __m256i lo = _mm256_unpacklo_epi8(pixels, zero);
        __m256i hi = _mm256_unpackhi_epi8(pixels, zero);

        lo = _mm256_srli_epi16(_mm256_mullo_epi16(lo, alphaWords), 8);
        hi = _mm256_srli_epi16(_mm256_mullo_epi16(hi, alphaWords), 8);

        __m256i mixed = _mm256_packus_epi16(lo, hi);
        mixed = _mm256_or_si256(_mm256_and_si256(mixed, rgbMask), alphaBytes);

        _mm256_storeu_si256(reinterpret_cast<__m256i*>(outputArgb + index), mixed);
    }

    for (; i < pixelCount; i++) {
        size_t index = i * 4;

        outputArgb[index + 0] = static_cast<uint8_t>(alpha);
        outputArgb[index + 1] = static_cast<uint8_t>(inputArgb[index + 1] * alpha / 256);
        outputArgb[index + 2] = static_cast<uint8_t>(inputArgb[index + 2] * alpha / 256);
        outputArgb[index + 3] = static_cast<uint8_t>(inputArgb[index + 3] * alpha / 256);
    }
#elif defined(USE_SSE2)
    const __m128i zero = _mm_setzero_si128();
    const __m128i alphaWords = _mm_set1_epi16(static_cast<short>(alpha));
    const __m128i rgbMask = _mm_set_epi8(
        static_cast<char>(0xff), static_cast<char>(0xff), static_cast<char>(0xff), static_cast<char>(0x00),
        static_cast<char>(0xff), static_cast<char>(0xff), static_cast<char>(0xff), static_cast<char>(0x00),
        static_cast<char>(0xff), static_cast<char>(0xff), static_cast<char>(0xff), static_cast<char>(0x00),
        static_cast<char>(0xff), static_cast<char>(0xff), static_cast<char>(0xff), static_cast<char>(0x00)
    );
    const __m128i alphaBytes = _mm_set_epi8(
        static_cast<char>(0x00), static_cast<char>(0x00), static_cast<char>(0x00), static_cast<char>(alpha),
        static_cast<char>(0x00), static_cast<char>(0x00), static_cast<char>(0x00), static_cast<char>(alpha),
        static_cast<char>(0x00), static_cast<char>(0x00), static_cast<char>(0x00), static_cast<char>(alpha),
        static_cast<char>(0x00), static_cast<char>(0x00), static_cast<char>(0x00), static_cast<char>(alpha)
    );

    size_t i = 0;
    for (; i + 3 < pixelCount; i += 4) {
        const size_t index = i * 4;
        __m128i pixels = _mm_loadu_si128(reinterpret_cast<const __m128i*>(inputArgb + index));

        __m128i lo = _mm_unpacklo_epi8(pixels, zero);
        __m128i hi = _mm_unpackhi_epi8(pixels, zero);

        lo = _mm_srli_epi16(_mm_mullo_epi16(lo, alphaWords), 8);
        hi = _mm_srli_epi16(_mm_mullo_epi16(hi, alphaWords), 8);

        __m128i mixed = _mm_packus_epi16(lo, hi);
        mixed = _mm_or_si128(_mm_and_si128(mixed, rgbMask), alphaBytes);

        _mm_storeu_si128(reinterpret_cast<__m128i*>(outputArgb + index), mixed);
    }

    for (; i < pixelCount; i++) {
        size_t index = i * 4;

        outputArgb[index + 0] = static_cast<uint8_t>(alpha);
        outputArgb[index + 1] = static_cast<uint8_t>(inputArgb[index + 1] * alpha / 256);
        outputArgb[index + 2] = static_cast<uint8_t>(inputArgb[index + 2] * alpha / 256);
        outputArgb[index + 3] = static_cast<uint8_t>(inputArgb[index + 3] * alpha / 256);
    }
#elif defined(USE_MMX)
    const __m64 zero = _mm_setzero_si64();
    const __m64 alphaWords = _mm_set1_pi16(static_cast<short>(alpha));
    const __m64 rgbMask = _mm_set_pi8(
        static_cast<char>(0xff), static_cast<char>(0xff),
        static_cast<char>(0xff), static_cast<char>(0x00),
        static_cast<char>(0xff), static_cast<char>(0xff),
        static_cast<char>(0xff), static_cast<char>(0x00)
    );
    const __m64 alphaBytes = _mm_set_pi8(
        static_cast<char>(0x00), static_cast<char>(0x00),
        static_cast<char>(0x00), static_cast<char>(alpha),
        static_cast<char>(0x00), static_cast<char>(0x00),
        static_cast<char>(0x00), static_cast<char>(alpha)
    );

    size_t i = 0;
    for (; i + 1 < pixelCount; i += 2) {
        const size_t index = i * 4;
        __m64 pixels = *reinterpret_cast<const __m64*>(inputArgb + index);

        __m64 lo = _mm_unpacklo_pi8(pixels, zero);//防止乘法溢出（前半部分）
        __m64 hi = _mm_unpackhi_pi8(pixels, zero);//防止乘法溢出（后半部分）

        lo = _mm_srli_pi16(_mm_mullo_pi16(lo, alphaWords), 8);
        hi = _mm_srli_pi16(_mm_mullo_pi16(hi, alphaWords), 8);

        __m64 mixed = _mm_packs_pu16(lo, hi);
        mixed = _mm_or_si64(_mm_and_si64(mixed, rgbMask), alphaBytes);

        *reinterpret_cast<__m64*>(outputArgb + index) = mixed;
    }

    _mm_empty();

    for (; i < pixelCount; i++) {
        size_t index = i * 4;

        outputArgb[index + 0] = static_cast<uint8_t>(alpha);
        outputArgb[index + 1] = static_cast<uint8_t>(inputArgb[index + 1] * alpha / 256);
        outputArgb[index + 2] = static_cast<uint8_t>(inputArgb[index + 2] * alpha / 256);
        outputArgb[index + 3] = static_cast<uint8_t>(inputArgb[index + 3] * alpha / 256);
    }
#else
    for (size_t i = 0; i < pixelCount; i++) {
        size_t index = i * 4;

        outputArgb[index + 0] = static_cast<uint8_t>(alpha);
        outputArgb[index + 1] = static_cast<uint8_t>(inputArgb[index + 1] * alpha / 256);
        outputArgb[index + 2] = static_cast<uint8_t>(inputArgb[index + 2] * alpha / 256);
        outputArgb[index + 3] = static_cast<uint8_t>(inputArgb[index + 3] * alpha / 256);
    }
#endif
}

void AlphaBlendTwoARGB8888(
    const uint8_t* firstArgb,
    const uint8_t* secondArgb,
    uint8_t* outputArgb,
    int width,
    int height,
    int alpha
) {
    const size_t pixelCount = static_cast<size_t>(width) * height;

    if (alpha < 0) alpha = 0;
    if (alpha > 255) alpha = 255;

    int reverseAlpha = 256 - alpha;

#ifdef USE_AVX2
    const __m256i zero = _mm256_setzero_si256();
    const __m256i alphaWords = _mm256_set1_epi16(static_cast<short>(alpha));
    const __m256i reverseAlphaWords = _mm256_set1_epi16(static_cast<short>(reverseAlpha));
    const __m256i rgbMask = _mm256_set1_epi32(static_cast<int>(0xffffff00));
    const __m256i alphaBytes = _mm256_set1_epi32(alpha);

    size_t i = 0;
    for (; i + 7 < pixelCount; i += 8) {
        const size_t index = i * 4;
        __m256i firstPixels = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(firstArgb + index));
        __m256i secondPixels = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(secondArgb + index));

        __m256i firstLo = _mm256_unpacklo_epi8(firstPixels, zero);
        __m256i firstHi = _mm256_unpackhi_epi8(firstPixels, zero);
        __m256i secondLo = _mm256_unpacklo_epi8(secondPixels, zero);
        __m256i secondHi = _mm256_unpackhi_epi8(secondPixels, zero);

        __m256i blendedLo = _mm256_add_epi16(
            _mm256_mullo_epi16(firstLo, reverseAlphaWords),
            _mm256_mullo_epi16(secondLo, alphaWords)
        );
        __m256i blendedHi = _mm256_add_epi16(
            _mm256_mullo_epi16(firstHi, reverseAlphaWords),
            _mm256_mullo_epi16(secondHi, alphaWords)
        );

        blendedLo = _mm256_srli_epi16(blendedLo, 8);
        blendedHi = _mm256_srli_epi16(blendedHi, 8);

        __m256i blended = _mm256_packus_epi16(blendedLo, blendedHi);
        blended = _mm256_or_si256(_mm256_and_si256(blended, rgbMask), alphaBytes);

        _mm256_storeu_si256(reinterpret_cast<__m256i*>(outputArgb + index), blended);
    }

    for (; i < pixelCount; i++) {
        size_t index = i * 4;

        outputArgb[index + 0] = static_cast<uint8_t>(alpha);
        outputArgb[index + 1] = static_cast<uint8_t>(
            (firstArgb[index + 1] * reverseAlpha + secondArgb[index + 1] * alpha) / 256
        );
        outputArgb[index + 2] = static_cast<uint8_t>(
            (firstArgb[index + 2] * reverseAlpha + secondArgb[index + 2] * alpha) / 256
        );
        outputArgb[index + 3] = static_cast<uint8_t>(
            (firstArgb[index + 3] * reverseAlpha + secondArgb[index + 3] * alpha) / 256
        );
    }
#elif defined(USE_SSE2)
    const __m128i zero = _mm_setzero_si128();
    const __m128i alphaWords = _mm_set1_epi16(static_cast<short>(alpha));
    const __m128i reverseAlphaWords = _mm_set1_epi16(static_cast<short>(reverseAlpha));
    const __m128i rgbMask = _mm_set_epi8(
        static_cast<char>(0xff), static_cast<char>(0xff), static_cast<char>(0xff), static_cast<char>(0x00),
        static_cast<char>(0xff), static_cast<char>(0xff), static_cast<char>(0xff), static_cast<char>(0x00),
        static_cast<char>(0xff), static_cast<char>(0xff), static_cast<char>(0xff), static_cast<char>(0x00),
        static_cast<char>(0xff), static_cast<char>(0xff), static_cast<char>(0xff), static_cast<char>(0x00)
    );
    const __m128i alphaBytes = _mm_set_epi8(
        static_cast<char>(0x00), static_cast<char>(0x00), static_cast<char>(0x00), static_cast<char>(alpha),
        static_cast<char>(0x00), static_cast<char>(0x00), static_cast<char>(0x00), static_cast<char>(alpha),
        static_cast<char>(0x00), static_cast<char>(0x00), static_cast<char>(0x00), static_cast<char>(alpha),
        static_cast<char>(0x00), static_cast<char>(0x00), static_cast<char>(0x00), static_cast<char>(alpha)
    );

    size_t i = 0;
    for (; i + 3 < pixelCount; i += 4) {
        const size_t index = i * 4;
        __m128i firstPixels = _mm_loadu_si128(reinterpret_cast<const __m128i*>(firstArgb + index));
        __m128i secondPixels = _mm_loadu_si128(reinterpret_cast<const __m128i*>(secondArgb + index));

        __m128i firstLo = _mm_unpacklo_epi8(firstPixels, zero);
        __m128i firstHi = _mm_unpackhi_epi8(firstPixels, zero);
        __m128i secondLo = _mm_unpacklo_epi8(secondPixels, zero);
        __m128i secondHi = _mm_unpackhi_epi8(secondPixels, zero);

        __m128i blendedLo = _mm_add_epi16(
            _mm_mullo_epi16(firstLo, reverseAlphaWords),
            _mm_mullo_epi16(secondLo, alphaWords)
        );
        __m128i blendedHi = _mm_add_epi16(
            _mm_mullo_epi16(firstHi, reverseAlphaWords),
            _mm_mullo_epi16(secondHi, alphaWords)
        );

        blendedLo = _mm_srli_epi16(blendedLo, 8);
        blendedHi = _mm_srli_epi16(blendedHi, 8);

        __m128i blended = _mm_packus_epi16(blendedLo, blendedHi);
        blended = _mm_or_si128(_mm_and_si128(blended, rgbMask), alphaBytes);

        _mm_storeu_si128(reinterpret_cast<__m128i*>(outputArgb + index), blended);
    }

    for (; i < pixelCount; i++) {
        size_t index = i * 4;

        outputArgb[index + 0] = static_cast<uint8_t>(alpha);
        outputArgb[index + 1] = static_cast<uint8_t>(
            (firstArgb[index + 1] * reverseAlpha + secondArgb[index + 1] * alpha) / 256
        );
        outputArgb[index + 2] = static_cast<uint8_t>(
            (firstArgb[index + 2] * reverseAlpha + secondArgb[index + 2] * alpha) / 256
        );
        outputArgb[index + 3] = static_cast<uint8_t>(
            (firstArgb[index + 3] * reverseAlpha + secondArgb[index + 3] * alpha) / 256
        );
    }
#elif defined(USE_MMX)
    const __m64 zero = _mm_setzero_si64();
    const __m64 alphaWords = _mm_set1_pi16(static_cast<short>(alpha));
    const __m64 reverseAlphaWords = _mm_set1_pi16(static_cast<short>(reverseAlpha));
    const __m64 rgbMask = _mm_set_pi8(
        static_cast<char>(0xff), static_cast<char>(0xff),
        static_cast<char>(0xff), static_cast<char>(0x00),
        static_cast<char>(0xff), static_cast<char>(0xff),
        static_cast<char>(0xff), static_cast<char>(0x00)
    );
    const __m64 alphaBytes = _mm_set_pi8(
        static_cast<char>(0x00), static_cast<char>(0x00),
        static_cast<char>(0x00), static_cast<char>(alpha),
        static_cast<char>(0x00), static_cast<char>(0x00),
        static_cast<char>(0x00), static_cast<char>(alpha)
    );

    size_t i = 0;
    for (; i + 1 < pixelCount; i += 2) {
        const size_t index = i * 4;
        __m64 firstPixels = *reinterpret_cast<const __m64*>(firstArgb + index);
        __m64 secondPixels = *reinterpret_cast<const __m64*>(secondArgb + index);

        __m64 firstLo = _mm_unpacklo_pi8(firstPixels, zero);//防止乘法溢出（前半部分）
        __m64 firstHi = _mm_unpackhi_pi8(firstPixels, zero);//防止乘法溢出（后半部分）
        __m64 secondLo = _mm_unpacklo_pi8(secondPixels, zero);//防止乘法溢出（前半部分）
        __m64 secondHi = _mm_unpackhi_pi8(secondPixels, zero);//防止乘法溢出（后半部分）

        __m64 blendedLo = _mm_add_pi16(
            _mm_mullo_pi16(firstLo, reverseAlphaWords),
            _mm_mullo_pi16(secondLo, alphaWords)
        );
        __m64 blendedHi = _mm_add_pi16(
            _mm_mullo_pi16(firstHi, reverseAlphaWords),
            _mm_mullo_pi16(secondHi, alphaWords)
        );

        blendedLo = _mm_srli_pi16(blendedLo, 8);
        blendedHi = _mm_srli_pi16(blendedHi, 8);

        __m64 blended = _mm_packs_pu16(blendedLo, blendedHi);
        blended = _mm_or_si64(_mm_and_si64(blended, rgbMask), alphaBytes);

        *reinterpret_cast<__m64*>(outputArgb + index) = blended;
    }

    _mm_empty();

    for (; i < pixelCount; i++) {
        size_t index = i * 4;

        outputArgb[index + 0] = static_cast<uint8_t>(alpha);
        outputArgb[index + 1] = static_cast<uint8_t>(
            (firstArgb[index + 1] * reverseAlpha + secondArgb[index + 1] * alpha) / 256
        );
        outputArgb[index + 2] = static_cast<uint8_t>(
            (firstArgb[index + 2] * reverseAlpha + secondArgb[index + 2] * alpha) / 256
        );
        outputArgb[index + 3] = static_cast<uint8_t>(
            (firstArgb[index + 3] * reverseAlpha + secondArgb[index + 3] * alpha) / 256
        );
    }
#else
    for (size_t i = 0; i < pixelCount; i++) {
        size_t index = i * 4;

        outputArgb[index + 0] = static_cast<uint8_t>(alpha);
        outputArgb[index + 1] = static_cast<uint8_t>(
            (firstArgb[index + 1] * reverseAlpha + secondArgb[index + 1] * alpha) / 256
        );
        outputArgb[index + 2] = static_cast<uint8_t>(
            (firstArgb[index + 2] * reverseAlpha + secondArgb[index + 2] * alpha) / 256
        );
        outputArgb[index + 3] = static_cast<uint8_t>(
            (firstArgb[index + 3] * reverseAlpha + secondArgb[index + 3] * alpha) / 256
        );
    }
#endif
}
