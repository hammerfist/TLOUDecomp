// TU 946, 0x0927060..0x0927418, one function. No source path evidence.
// Between havok-phantom.cpp and collision-cast.cpp. Both callers are in TU 934.
// INFERRED: four-weight skinning. The input matrices are reordered in place.
#include <stdint.h>
#include "unk/simd-vec.h"

struct Unk_946Matrix { float m[12]; };
struct Unk_946Influence { uint16_t weight, index; };

static inline void Reorder(Unk_946Matrix& matrix)
{
    const Unk_946Matrix src = matrix;
    float* m = matrix.m;
    m[1] = src.m[5]; m[2] = src.m[10];
    m[4] = src.m[1]; m[5] = src.m[6]; m[6] = src.m[8];
    m[8] = src.m[2]; m[9] = src.m[4]; m[10] = src.m[9];
}

// @func 0x00927060
void sub_0927060(Unk_946Matrix* matrices, uint32_t matrixCount, const Unk_946Influence* influences,
                 uint32_t count, Unk_Vec4* scratch, Unk_Vec4* points, uint32_t stride)
{
    if (!matrixCount)
        return;
    for (uint32_t i = 0; i < matrixCount; ++i)
        Reorder(matrices[i]);
    for (uint32_t i = 0; i < count; ++i)
        scratch[i].m = _mm_castsi128_ps(_mm_set1_epi32(0xdeadbeef));

    for (uint32_t i = 0; i < count; ++i) {
        float w[4];
        const float* m[4];
        for (unsigned j = 0; j < 4; ++j) {
            w[j] = influences[j].weight * (1.0f / 65535.0f);
            m[j] = matrices[influences[j].index].m;
        }
        float blend[12];
        for (unsigned j = 0; j < 12; ++j) {
            const float pair = w[0] * m[0][j] + w[1] * m[1][j];
            blend[j] = (pair + w[2] * m[2][j]) + w[3] * m[3][j];
        }
        // Keep the cyclic order of the three products and the fourth-lane arithmetic.
        float p[4];
        _mm_storeu_ps(p, points[i].m);
        const __m128 a = _mm_setr_ps(p[0]*blend[0], p[1]*blend[1], p[2]*blend[2], 0);
        const __m128 b = _mm_setr_ps(p[1]*blend[4], p[2]*blend[5], p[0]*blend[6], 0);
        const __m128 c = _mm_mul_ps(_mm_setr_ps(blend[8], blend[9], blend[10], 0),
                                    _mm_setr_ps(p[2], p[0], p[1], p[3]));
        const __m128 t = _mm_setr_ps(blend[3], blend[7], blend[11], p[3]);
        points[i].m = _mm_add_ps(c, _mm_add_ps(_mm_blend_ps(b, c, 8), _mm_add_ps(t, a)));
        influences += (stride + stride) / 2;
    }
}
