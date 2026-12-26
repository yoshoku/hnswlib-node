#pragma once
#include "hnswlib.h"

namespace hnswlib {

static float
InnerProduct(const void *pVect1, const void *pVect2, const void *qty_ptr) {
    size_t qty = *((size_t *) qty_ptr);
    float res = 0;
    for (unsigned i = 0; i < qty; i++) {
        res += ((float *) pVect1)[i] * ((float *) pVect2)[i];
    }
    return res;
}

static float
InnerProductDistance(const void *pVect1, const void *pVect2, const void *qty_ptr) {
    return 1.0f - InnerProduct(pVect1, pVect2, qty_ptr);
}

#if defined(USE_SSE)
static inline float ip_hsum128_ps(__m128 v) {
    __m128 shuf = _mm_movehl_ps(v, v);
    __m128 sums = _mm_add_ps(v, shuf);
    shuf = _mm_shuffle_ps(sums, sums, 1);
    return _mm_cvtss_f32(_mm_add_ss(sums, shuf));
}
#endif

#if defined(USE_AVX)
static inline float ip_hsum256_ps(__m256 v) {
    __m128 lo = _mm256_castps256_ps128(v);
    __m128 hi = _mm256_extractf128_ps(v, 1);
    return ip_hsum128_ps(_mm_add_ps(lo, hi));
}
#endif

#if defined(USE_AVX)

// Favor using AVX if available.
static float
InnerProductSIMD4ExtAVX(const void *pVect1v, const void *pVect2v, const void *qty_ptr) {
    const float *pVect1 = (const float *) pVect1v;
    const float *pVect2 = (const float *) pVect2v;
    size_t qty = *((size_t *) qty_ptr);

    size_t qty32 = qty >> 5;
    size_t qty16 = qty >> 4;
    size_t qty4 = qty >> 2;

    const float *pEnd32 = pVect1 + (qty32 << 5);
    const float *pEnd16 = pVect1 + (qty16 << 4);
    const float *pEnd4 = pVect1 + (qty4 << 2);

    __m256 sum0 = _mm256_setzero_ps();
    __m256 sum1 = _mm256_setzero_ps();
    __m256 sum2 = _mm256_setzero_ps();
    __m256 sum3 = _mm256_setzero_ps();

    while (pVect1 < pEnd32) {
        __m256 a0 = _mm256_loadu_ps(pVect1);
        __m256 b0 = _mm256_loadu_ps(pVect2);
        __m256 a1 = _mm256_loadu_ps(pVect1 + 8);
        __m256 b1 = _mm256_loadu_ps(pVect2 + 8);
        __m256 a2 = _mm256_loadu_ps(pVect1 + 16);
        __m256 b2 = _mm256_loadu_ps(pVect2 + 16);
        __m256 a3 = _mm256_loadu_ps(pVect1 + 24);
        __m256 b3 = _mm256_loadu_ps(pVect2 + 24);
        pVect1 += 32;
        pVect2 += 32;
#if defined(__FMA__)
        sum0 = _mm256_fmadd_ps(a0, b0, sum0);
        sum1 = _mm256_fmadd_ps(a1, b1, sum1);
        sum2 = _mm256_fmadd_ps(a2, b2, sum2);
        sum3 = _mm256_fmadd_ps(a3, b3, sum3);
#else
        sum0 = _mm256_add_ps(sum0, _mm256_mul_ps(a0, b0));
        sum1 = _mm256_add_ps(sum1, _mm256_mul_ps(a1, b1));
        sum2 = _mm256_add_ps(sum2, _mm256_mul_ps(a2, b2));
        sum3 = _mm256_add_ps(sum3, _mm256_mul_ps(a3, b3));
#endif
    }

    if (pVect1 < pEnd16) {
        __m256 a0 = _mm256_loadu_ps(pVect1);
        __m256 b0 = _mm256_loadu_ps(pVect2);
        __m256 a1 = _mm256_loadu_ps(pVect1 + 8);
        __m256 b1 = _mm256_loadu_ps(pVect2 + 8);
        pVect1 += 16;
        pVect2 += 16;
#if defined(__FMA__)
        sum0 = _mm256_fmadd_ps(a0, b0, sum0);
        sum1 = _mm256_fmadd_ps(a1, b1, sum1);
#else
        sum0 = _mm256_add_ps(sum0, _mm256_mul_ps(a0, b0));
        sum1 = _mm256_add_ps(sum1, _mm256_mul_ps(a1, b1));
#endif
    }

    __m256 sum256 = _mm256_add_ps(_mm256_add_ps(sum0, sum1), _mm256_add_ps(sum2, sum3));
    __m128 sum_prod = _mm_add_ps(_mm256_castps256_ps128(sum256), _mm256_extractf128_ps(sum256, 1));

    while (pVect1 < pEnd4) {
        __m128 v1 = _mm_loadu_ps(pVect1);
        __m128 v2 = _mm_loadu_ps(pVect2);
        pVect1 += 4;
        pVect2 += 4;
#if defined(__FMA__)
        sum_prod = _mm_fmadd_ps(v1, v2, sum_prod);
#else
        sum_prod = _mm_add_ps(sum_prod, _mm_mul_ps(v1, v2));
#endif
    }

    return ip_hsum128_ps(sum_prod);
}

static float
InnerProductDistanceSIMD4ExtAVX(const void *pVect1v, const void *pVect2v, const void *qty_ptr) {
    return 1.0f - InnerProductSIMD4ExtAVX(pVect1v, pVect2v, qty_ptr);
}

#endif

#if defined(USE_SSE)

static float
InnerProductSIMD4ExtSSE(const void *pVect1v, const void *pVect2v, const void *qty_ptr) {
    const float *pVect1 = (const float *) pVect1v;
    const float *pVect2 = (const float *) pVect2v;
    size_t qty = *((size_t *) qty_ptr);

    size_t qty16 = qty >> 4;
    size_t qty4 = qty >> 2;

    const float *pEnd1 = pVect1 + (qty16 << 4);
    const float *pEnd2 = pVect1 + (qty4 << 2);

    __m128 sum0 = _mm_setzero_ps();
    __m128 sum1 = _mm_setzero_ps();
    __m128 sum2 = _mm_setzero_ps();
    __m128 sum3 = _mm_setzero_ps();

    while (pVect1 < pEnd1) {
        __m128 a0 = _mm_loadu_ps(pVect1);
        __m128 b0 = _mm_loadu_ps(pVect2);
        __m128 a1 = _mm_loadu_ps(pVect1 + 4);
        __m128 b1 = _mm_loadu_ps(pVect2 + 4);
        __m128 a2 = _mm_loadu_ps(pVect1 + 8);
        __m128 b2 = _mm_loadu_ps(pVect2 + 8);
        __m128 a3 = _mm_loadu_ps(pVect1 + 12);
        __m128 b3 = _mm_loadu_ps(pVect2 + 12);
        pVect1 += 16;
        pVect2 += 16;
        sum0 = _mm_add_ps(sum0, _mm_mul_ps(a0, b0));
        sum1 = _mm_add_ps(sum1, _mm_mul_ps(a1, b1));
        sum2 = _mm_add_ps(sum2, _mm_mul_ps(a2, b2));
        sum3 = _mm_add_ps(sum3, _mm_mul_ps(a3, b3));
    }

    __m128 sum_prod = _mm_add_ps(_mm_add_ps(sum0, sum1), _mm_add_ps(sum2, sum3));

    while (pVect1 < pEnd2) {
        __m128 v1 = _mm_loadu_ps(pVect1);
        __m128 v2 = _mm_loadu_ps(pVect2);
        pVect1 += 4;
        pVect2 += 4;
        sum_prod = _mm_add_ps(sum_prod, _mm_mul_ps(v1, v2));
    }

    return ip_hsum128_ps(sum_prod);
}

static float
InnerProductDistanceSIMD4ExtSSE(const void *pVect1v, const void *pVect2v, const void *qty_ptr) {
    return 1.0f - InnerProductSIMD4ExtSSE(pVect1v, pVect2v, qty_ptr);
}

#endif


#if defined(USE_AVX512)

static float
InnerProductSIMD16ExtAVX512(const void *pVect1v, const void *pVect2v, const void *qty_ptr) {
    const float *pVect1 = (const float *) pVect1v;
    const float *pVect2 = (const float *) pVect2v;
    size_t qty = *((size_t *) qty_ptr);

    size_t qty16 = qty >> 4;
    const float *pEnd1 = pVect1 + (qty16 << 4);

    __m512 sum0 = _mm512_setzero_ps();
    __m512 sum1 = _mm512_setzero_ps();
    __m512 sum2 = _mm512_setzero_ps();
    __m512 sum3 = _mm512_setzero_ps();

    size_t loop = qty16 >> 2;

    while (loop--) {
        __m512 v1 = _mm512_loadu_ps(pVect1);
        __m512 v2 = _mm512_loadu_ps(pVect2);
        __m512 v3 = _mm512_loadu_ps(pVect1 + 16);
        __m512 v4 = _mm512_loadu_ps(pVect2 + 16);
        __m512 v5 = _mm512_loadu_ps(pVect1 + 32);
        __m512 v6 = _mm512_loadu_ps(pVect2 + 32);
        __m512 v7 = _mm512_loadu_ps(pVect1 + 48);
        __m512 v8 = _mm512_loadu_ps(pVect2 + 48);
        pVect1 += 64;
        pVect2 += 64;

        sum0 = _mm512_fmadd_ps(v1, v2, sum0);
        sum1 = _mm512_fmadd_ps(v3, v4, sum1);
        sum2 = _mm512_fmadd_ps(v5, v6, sum2);
        sum3 = _mm512_fmadd_ps(v7, v8, sum3);
    }

    __m512 sum512 = _mm512_add_ps(_mm512_add_ps(sum0, sum1), _mm512_add_ps(sum2, sum3));

    while (pVect1 < pEnd1) {
        __m512 v1 = _mm512_loadu_ps(pVect1);
        __m512 v2 = _mm512_loadu_ps(pVect2);
        pVect1 += 16;
        pVect2 += 16;
        sum512 = _mm512_fmadd_ps(v1, v2, sum512);
    }

    return _mm512_reduce_add_ps(sum512);
}

static float
InnerProductDistanceSIMD16ExtAVX512(const void *pVect1v, const void *pVect2v, const void *qty_ptr) {
    return 1.0f - InnerProductSIMD16ExtAVX512(pVect1v, pVect2v, qty_ptr);
}

#endif

#if defined(USE_AVX)

static float
InnerProductSIMD16ExtAVX(const void *pVect1v, const void *pVect2v, const void *qty_ptr) {
    const float *pVect1 = (const float *) pVect1v;
    const float *pVect2 = (const float *) pVect2v;
    size_t qty = *((size_t *) qty_ptr);

    size_t qty16 = qty >> 4;
    size_t qty32 = qty16 >> 1;

    const float *pEnd32 = pVect1 + (qty32 << 5);
    const float *pEnd16 = pVect1 + (qty16 << 4);

    __m256 sum0 = _mm256_setzero_ps();
    __m256 sum1 = _mm256_setzero_ps();
    __m256 sum2 = _mm256_setzero_ps();
    __m256 sum3 = _mm256_setzero_ps();

    while (pVect1 < pEnd32) {
        __m256 a0 = _mm256_loadu_ps(pVect1);
        __m256 b0 = _mm256_loadu_ps(pVect2);
        __m256 a1 = _mm256_loadu_ps(pVect1 + 8);
        __m256 b1 = _mm256_loadu_ps(pVect2 + 8);
        __m256 a2 = _mm256_loadu_ps(pVect1 + 16);
        __m256 b2 = _mm256_loadu_ps(pVect2 + 16);
        __m256 a3 = _mm256_loadu_ps(pVect1 + 24);
        __m256 b3 = _mm256_loadu_ps(pVect2 + 24);
        pVect1 += 32;
        pVect2 += 32;
#if defined(__FMA__)
        sum0 = _mm256_fmadd_ps(a0, b0, sum0);
        sum1 = _mm256_fmadd_ps(a1, b1, sum1);
        sum2 = _mm256_fmadd_ps(a2, b2, sum2);
        sum3 = _mm256_fmadd_ps(a3, b3, sum3);
#else
        sum0 = _mm256_add_ps(sum0, _mm256_mul_ps(a0, b0));
        sum1 = _mm256_add_ps(sum1, _mm256_mul_ps(a1, b1));
        sum2 = _mm256_add_ps(sum2, _mm256_mul_ps(a2, b2));
        sum3 = _mm256_add_ps(sum3, _mm256_mul_ps(a3, b3));
#endif
    }

    if (pVect1 < pEnd16) {
        __m256 a0 = _mm256_loadu_ps(pVect1);
        __m256 b0 = _mm256_loadu_ps(pVect2);
        __m256 a1 = _mm256_loadu_ps(pVect1 + 8);
        __m256 b1 = _mm256_loadu_ps(pVect2 + 8);
#if defined(__FMA__)
        sum0 = _mm256_fmadd_ps(a0, b0, sum0);
        sum1 = _mm256_fmadd_ps(a1, b1, sum1);
#else
        sum0 = _mm256_add_ps(sum0, _mm256_mul_ps(a0, b0));
        sum1 = _mm256_add_ps(sum1, _mm256_mul_ps(a1, b1));
#endif
    }

    __m256 sum256 = _mm256_add_ps(_mm256_add_ps(sum0, sum1), _mm256_add_ps(sum2, sum3));
    return ip_hsum256_ps(sum256);
}

static float
InnerProductDistanceSIMD16ExtAVX(const void *pVect1v, const void *pVect2v, const void *qty_ptr) {
    return 1.0f - InnerProductSIMD16ExtAVX(pVect1v, pVect2v, qty_ptr);
}

#endif

#if defined(USE_SSE)

static float
InnerProductSIMD16ExtSSE(const void *pVect1v, const void *pVect2v, const void *qty_ptr) {
    const float *pVect1 = (const float *) pVect1v;
    const float *pVect2 = (const float *) pVect2v;
    size_t qty = *((size_t *) qty_ptr);

    size_t qty16 = qty >> 4;
    const float *pEnd1 = pVect1 + (qty16 << 4);

    __m128 sum0 = _mm_setzero_ps();
    __m128 sum1 = _mm_setzero_ps();
    __m128 sum2 = _mm_setzero_ps();
    __m128 sum3 = _mm_setzero_ps();

    while (pVect1 < pEnd1) {
        __m128 a0 = _mm_loadu_ps(pVect1);
        __m128 b0 = _mm_loadu_ps(pVect2);
        __m128 a1 = _mm_loadu_ps(pVect1 + 4);
        __m128 b1 = _mm_loadu_ps(pVect2 + 4);
        __m128 a2 = _mm_loadu_ps(pVect1 + 8);
        __m128 b2 = _mm_loadu_ps(pVect2 + 8);
        __m128 a3 = _mm_loadu_ps(pVect1 + 12);
        __m128 b3 = _mm_loadu_ps(pVect2 + 12);
        pVect1 += 16;
        pVect2 += 16;
        sum0 = _mm_add_ps(sum0, _mm_mul_ps(a0, b0));
        sum1 = _mm_add_ps(sum1, _mm_mul_ps(a1, b1));
        sum2 = _mm_add_ps(sum2, _mm_mul_ps(a2, b2));
        sum3 = _mm_add_ps(sum3, _mm_mul_ps(a3, b3));
    }

    __m128 sum_prod = _mm_add_ps(_mm_add_ps(sum0, sum1), _mm_add_ps(sum2, sum3));
    return ip_hsum128_ps(sum_prod);
}

static float
InnerProductDistanceSIMD16ExtSSE(const void *pVect1v, const void *pVect2v, const void *qty_ptr) {
    return 1.0f - InnerProductSIMD16ExtSSE(pVect1v, pVect2v, qty_ptr);
}

#endif

#if defined(USE_SSE) || defined(USE_AVX) || defined(USE_AVX512)
static DISTFUNC<float> InnerProductSIMD16Ext = InnerProductSIMD16ExtSSE;
static DISTFUNC<float> InnerProductSIMD4Ext = InnerProductSIMD4ExtSSE;
static DISTFUNC<float> InnerProductDistanceSIMD16Ext = InnerProductDistanceSIMD16ExtSSE;
static DISTFUNC<float> InnerProductDistanceSIMD4Ext = InnerProductDistanceSIMD4ExtSSE;

static float
InnerProductDistanceSIMD16ExtResiduals(const void *pVect1v, const void *pVect2v, const void *qty_ptr) {
    size_t qty = *((size_t *) qty_ptr);
    size_t qty16 = qty >> 4 << 4;
    float res = InnerProductSIMD16Ext(pVect1v, pVect2v, &qty16);
    float *pVect1 = (float *) pVect1v + qty16;
    float *pVect2 = (float *) pVect2v + qty16;

    size_t qty_left = qty - qty16;
    float res_tail = InnerProduct(pVect1, pVect2, &qty_left);
    return 1.0f - (res + res_tail);
}

static float
InnerProductDistanceSIMD4ExtResiduals(const void *pVect1v, const void *pVect2v, const void *qty_ptr) {
    size_t qty = *((size_t *) qty_ptr);
    size_t qty4 = qty >> 2 << 2;

    float res = InnerProductSIMD4Ext(pVect1v, pVect2v, &qty4);
    size_t qty_left = qty - qty4;

    float *pVect1 = (float *) pVect1v + qty4;
    float *pVect2 = (float *) pVect2v + qty4;
    float res_tail = InnerProduct(pVect1, pVect2, &qty_left);

    return 1.0f - (res + res_tail);
}
#endif

class InnerProductSpace : public SpaceInterface<float> {
    DISTFUNC<float> fstdistfunc_;
    size_t data_size_;
    size_t dim_;

 public:
    InnerProductSpace(size_t dim) {
        fstdistfunc_ = InnerProductDistance;
#if defined(USE_AVX) || defined(USE_SSE) || defined(USE_AVX512)
    #if defined(USE_AVX512)
        if (AVX512Capable()) {
            InnerProductSIMD16Ext = InnerProductSIMD16ExtAVX512;
            InnerProductDistanceSIMD16Ext = InnerProductDistanceSIMD16ExtAVX512;
        } else if (AVXCapable()) {
            InnerProductSIMD16Ext = InnerProductSIMD16ExtAVX;
            InnerProductDistanceSIMD16Ext = InnerProductDistanceSIMD16ExtAVX;
        }
    #elif defined(USE_AVX)
        if (AVXCapable()) {
            InnerProductSIMD16Ext = InnerProductSIMD16ExtAVX;
            InnerProductDistanceSIMD16Ext = InnerProductDistanceSIMD16ExtAVX;
        }
    #endif
    #if defined(USE_AVX)
        if (AVXCapable()) {
            InnerProductSIMD4Ext = InnerProductSIMD4ExtAVX;
            InnerProductDistanceSIMD4Ext = InnerProductDistanceSIMD4ExtAVX;
        }
    #endif

        if (dim % 16 == 0)
            fstdistfunc_ = InnerProductDistanceSIMD16Ext;
        else if (dim % 4 == 0)
            fstdistfunc_ = InnerProductDistanceSIMD4Ext;
        else if (dim > 16)
            fstdistfunc_ = InnerProductDistanceSIMD16ExtResiduals;
        else if (dim > 4)
            fstdistfunc_ = InnerProductDistanceSIMD4ExtResiduals;
#endif
        dim_ = dim;
        data_size_ = dim * sizeof(float);
    }

    size_t get_data_size() {
        return data_size_;
    }

    DISTFUNC<float> get_dist_func() {
        return fstdistfunc_;
    }

    void *get_dist_func_param() {
        return &dim_;
    }

~InnerProductSpace() {}
};

}  // namespace hnswlib
