// shared/src/ndlib/render/particle/ngen/particle-make-instance.cpp (TU 1466, 0xc5b4a0..0xc5c9f5, 7 functions).
// Reconstruction by o55-rpart-3.  Path from the assert strings.
//
// Instance building of the particle cull job: every live particle of a block that
// passes the distance cull gets a 0x90-byte instance (position, rotation, scale,
// colour, time); the instances are sorted by the job's sort mode (QuickSort from
// corelib/util/bigsort.h) and appended to the job's sorted items.
//
// The functions use the CullJob object (particle-cull.cpp, TU 1454) as 'this'; that
// they are CullJob members is INFERRED.  Names with image evidence: BuildInstances and
// InstStandardPos (assert __FUNCTION__), 'lifespan' (assert text), QuickSort (bigsort.h
// assert).  Everything else is a placeholder.
#include <stddef.h>
#include <stdint.h>
#include <math.h>
#include <x86intrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/msg.h"           // ScopedTempAllocator
#include "unk/simd-vec.h"      // Unk_Mat44, UnkV_*, sub_0cd1060
#include "unk/bound-frame.h"   // UnkQ_Mul
#include "unk/particle-ngen.h" // CullJob, particle / instance views

#define PARTICLE_MAKE_INSTANCE_FILE \
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/particle/ngen/particle-make-instance.cpp"

// @func 0x00c5b4a0 sym=_ZL11sub_0c5b4a0PcmPKcz
// @func 0x00c5b560 sym=_ZL11sub_0c5b560PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0c5b4a0, sub_0c5b560)

// Three floats into lanes 0..2, lane 3 repeats lane 1: the image inserts the y value
// into lane 3 explicitly (vinsertps ..., 0x30 at 0xc5c4a6, 0xc5c4e2, 0xc5c4f0, 0xc5c572),
// and that lane reaches the instance (m_pos, field_80).
static inline __m128 UnkP_Load3(const float* p)
{
    return _mm_setr_ps(p[0], p[1], p[2], p[1]);
}

// t + (1 - t) * k, with k = 0 at every use.  INFERRED shape (a curve with a zero
// parameter: the multiply by 0 is kept by the compiler).
static inline float UnkP_Curve(float t, float k)
{
    return t + (1.0f - t) * k;
}

// Linear ramp of d over [r[0], r[1]], clamped to [0, 1].
static inline float UnkP_Ramp(float d, const float* r)
{
    float t = (d - r[0]) / (r[1] - r[0]);
    t = t > 0.0f ? t : 0.0f;
    t = t < 1.0f ? t : 1.0f;
    return UnkP_Curve(t, 0.0f);
}

// bigsort.h QuickSort (Numerical Recipes, insertion sort below 7 elements); same
// algorithm as msg-mem.cpp sub_0c86420 and ss-menu.cpp Unk_QuickSort.  INFERRED
// template, inlined twice in BuildInstances.
template <class T, class Cmp>
static inline void Unk_QuickSort(T* arr, uint32_t n, Cmp cmp, int32_t* istack, uint32_t bufferSize)
{
    int32_t ir = (int32_t)n - 1;
    int32_t l = 0;
    int32_t jstack = 0;
    for (;;) {
        if (ir - l < 7) {
            for (int32_t j = l + 1; j <= ir; ++j) {
                T a = arr[j];
                int32_t i;
                for (i = j - 1; i >= 0; --i) {
                    if (cmp(arr[i], a) <= 0)
                        break;
                    arr[i + 1] = arr[i];
                }
                arr[i + 1] = a;
            }
            if (jstack == 0)
                break;
            ir = istack[jstack];
            l = istack[jstack - 1];
            jstack -= 2;
        } else {
            const int32_t k = (l + ir) >> 1;
            T t = arr[k]; arr[k] = arr[l + 1]; arr[l + 1] = t;
            if (cmp(arr[l], arr[ir]) > 0) { t = arr[l]; arr[l] = arr[ir]; arr[ir] = t; }
            if (cmp(arr[l + 1], arr[ir]) > 0) { t = arr[l + 1]; arr[l + 1] = arr[ir]; arr[ir] = t; }
            if (cmp(arr[l], arr[l + 1]) > 0) { t = arr[l]; arr[l] = arr[l + 1]; arr[l + 1] = t; }
            int32_t i = l + 1;
            int32_t j = ir;
            T a = arr[l + 1];
            for (;;) {
                do ++i; while (i <= j && cmp(arr[i], a) < 0);
                do --j; while (j >= i && cmp(arr[j], a) > 0);
                if (j < i)
                    break;
                t = arr[i]; arr[i] = arr[j]; arr[j] = t;
            }
            arr[l + 1] = arr[j];
            arr[j] = a;
            jstack += 2;
            RECON_ASSERT(jstack <= (int32_t)bufferSize, "jstack <= (I32)bufferSize",
                         ".\\corelib/util/bigsort.h", "QuickSort", 0x4f);
            if (ir - i + 1 >= j - l) {
                istack[jstack] = ir;
                istack[jstack - 1] = i;
                ir = j - 1;
            } else {
                istack[jstack] = j - 1;
                istack[jstack - 1] = l;
                l = i;
            }
        }
    }
}

// Entry orders: largest key first.
static inline int Unk_CompareKey(const Unk_CullEntry& a, const Unk_CullEntry& b)
{
    int32_t d = b.m_key - a.m_key;
    return (d > 0) - (d < 0);
}
static inline float Unk_CompareDist(const Unk_CullEntry& a, const Unk_CullEntry& b)
{
    return b.m_dist - a.m_dist;
}

template <class Cmp>
static inline void Unk_SortEntries(Unk_CullEntry* arr, uint32_t n, Cmp cmp)
{
    ScopedTempAllocator scope("", 0, "");
    uint64_t bufferSize = (uint64_t)n * 16;
    Unk_QuickSort(arr, n, cmp, (int32_t*)::operator new[](bufferSize), (uint32_t)bufferSize);
}

// @func 0x00c5b680
// Makes instances of up to 'count' live particles of the block, sorts them by the
// sort mode and appends them to the sorted items.  Returns 'count' (0 when the key
// flags carry no data).
uint32_t CullJob::BuildInstances(Unk_PartBlock* pBlock, uint32_t count)
{
    if (m_pKeyFlags->field_48 == 0) {
        m_flags |= 0x2000;
        return 0;
    }
    if (count == 0)
        return 0;

    uint32_t numSlots = pBlock->field_0e;
    Unk_Particle* pParts = (Unk_Particle*)((char*)pBlock + 0x30);
    sub_0c4c4d0();
    uint32_t left = count;
    for (uint32_t i = 0; i < numSlots;) {
        Unk_Particle* pPart = UnkP_At(pParts, i);
        i += m_stride;
        if (!(pPart->m_flags05 & 0x40))
            continue;
        float* lifespan = UnkP_Field(pPart, m_pDef->m_pLayout->m_lifespan);
        RECON_ASSERT(lifespan, "lifespan", PARTICLE_MAKE_INSTANCE_FILE, "BuildInstances", 0x4e);
        sub_0c5c130(pPart);
        if (--left == 0)
            break;
    }

    uint32_t n = m_numEntries;
    if (n != 0) {
        switch (m_sortMode) {
        case 2:
        case 3:
        case 5:
        case 6:
            if (n >= 2)
                Unk_SortEntries(m_entries, n, Unk_CompareKey);
            break;
        case 1:
        case 4:
            if (n >= 2)
                Unk_SortEntries(m_entries, n, Unk_CompareDist);
            break;
        }
        for (uint32_t i = 0; i < m_numEntries; ++i) {
            uint8_t key = (uint8_t)pBlock->field_16;   // low byte only (movzx byte at 0xc5c0b4)
            sub_0c4ae30(m_entries[i].m_pInst, (uint16_t)(key + (key >= 0xe ? m_pEmitter->field_22 : 0)), 0x3ff,
                        &m_entries[i], false);
        }
    }
    WriteOutput();
    return count;
}

// @func 0x00c5c130
// Distance cull, then builds the instance of one particle and adds its entry.
bool CullJob::sub_0c5c130(Unk_Particle* pPart)
{
    if (m_pDef->m_flags & 0x10000) {
        __m128 p = _mm_loadu_ps(pPart->m_data);
        __m128 w = _mm_add_ps(_mm_mul_ps(UnkV_Splat2(p), m_xform[2]),
                              _mm_add_ps(_mm_mul_ps(UnkV_Splat0(p), m_xform[0]),
                                         _mm_mul_ps(UnkV_Splat1(p), m_xform[1])));
        w = _mm_add_ps(w, m_xform[3]);
        __m128 d = _mm_sub_ps(*m_pCamPos, w);
        float dist = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(d, d)));
        if (m_pDef->m_fadeIn[0] >= dist)
            return false;
        if (dist >= m_pDef->m_fadeOut[1])
            return false;
    }

    Unk_PartInstance* pInst = sub_0c4d930();
    if (pInst == NULL)
        return false;

    Unk_PartInstTemp temp;
    sub_0c4c810(&temp, pPart);
    InstStandardPos(pPart, &temp, pInst);
    sub_0c5c8b0(pPart, &temp, pInst);
    sub_0c5c9e0(&temp, pInst);

    uint8_t mode = m_sortMode;
    bool invert = mode == 3 || mode == 6;
    if (mode == 2 || mode == 3) {
        m_entries[m_numEntries].m_key = temp.m_key ^ -(int32_t)invert;
        m_entries[m_numEntries].m_pInst = pInst;
    } else if (mode == 1 || mode == 4) {
        m_entries[m_numEntries].m_dist = temp.m_dist;
        m_entries[m_numEntries].m_pInst = pInst;
    } else {
        m_entries[m_numEntries].m_key = (int32_t)m_numEntries;
        m_entries[m_numEntries].m_pInst = pInst;
    }
    ++m_numEntries;
    return true;
}

// @func 0x00c5c450
// Position, rotation (orientation matrix times the particle's axis / angle), scale
// and time of the instance.
void CullJob::InstStandardPos(Unk_Particle* pPart, Unk_PartInstTemp* pTemp, Unk_PartInstance* pInst)
{
    __m128 pos = UnkP_Load3(pTemp->m_pos);
    __m128 scale = UnkP_Load3(pTemp->m_scale);
    if (m_pEmitter->m_flags & 8)
        scale = _mm_mul_ps(scale, UnkP_Load3(m_pEmitter->m_scale));
    __m128 axis = UnkP_Load3(pTemp->m_axis);
    float angle = pTemp->m_angle;
    if (m_pDef->m_fieldMode == 2 && (pPart->m_flags04 & 2))
        scale = _mm_mul_ps(scale, _mm_broadcast_ss(&pPart->m_data[m_pDef->m_pLayout->m_scale]));

    Unk_Mat44 m;
    sub_0c4d490(&m, this, pTemp);
    const __m128 xyz = _mm_castsi128_ps(_mm_setr_epi32(-1, -1, -1, 0));
    Unk_Mat44 r;
    r.row[0] = _mm_and_ps(m.row[0].m, xyz);
    r.row[1] = _mm_and_ps(m.row[1].m, xyz);
    r.row[2] = _mm_and_ps(m.row[2].m, xyz);
    r.row[3] = _mm_blend_ps(m.row[3].m, _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), 8);
    Unk_Vec4 q;
    sub_0cd1060(&q, r);

    float half = angle * 0.5f * 0.0174532924f;
    __m128 s = _mm_setr_ps(sinf(half), sinf(half), sinf(half), sinf(half));
    __m128 c = _mm_setr_ps(cosf(half), cosf(half), cosf(half), cosf(half));
    axis = _mm_mul_ps(axis, UnkV_RsqrtNR(UnkV_Dot3(axis, axis)));
    // INFERRED: the image uses lane 3 of the sine and cosine vectors.
    __m128 rot = _mm_blend_ps(_mm_mul_ps(axis, UnkV_Splat3(s)), c, 8);
    q.m = UnkQ_Mul(q.m, rot);

    float* lifespan = UnkP_Field(pPart, m_pDef->m_pLayout->m_lifespan);
    RECON_ASSERT(lifespan, "lifespan", PARTICLE_MAKE_INSTANCE_FILE, "InstStandardPos", 0xd1);
    float age = (float)(uint32_t)(m_frame - pPart->m_birth) / 300.0f;
    float t = age / *lifespan;
    _mm_storeu_ps(pInst->m_pos, pos);
    _mm_storeu_ps(pInst->m_rot, q.m);
    _mm_storeu_ps(pInst->m_scale, scale);
    _mm_storeu_ps(pInst->field_50, _mm_setzero_ps());
    _mm_storeu_ps(pInst->field_60, _mm_setzero_ps());
    _mm_storeu_ps(pInst->m_time, _mm_setr_ps(t, age, 0.0f, 0.0f));
    _mm_storeu_ps(pInst->field_80, pos);
}

// @func 0x00c5c8b0
// Colour of the instance: the particle colour (alpha only when field_208c), tinted by
// the emitter, alpha times the per-particle alpha and the distance fade.
void CullJob::sub_0c5c8b0(Unk_Particle* pPart, Unk_PartInstTemp* pTemp, Unk_PartInstance* pInst)
{
    const Unk_PartEmitter* pEmitter = m_pEmitter;
    const Unk_PartDef* pDef = m_pDef;
    uint16_t tint = pEmitter->m_flags & 8;
    uint64_t fade = pDef->m_flags & 0x10000;
    float alpha = 1.0f;
    if (pDef->m_fieldMode == 1 && (pPart->m_flags04 & 2))
        alpha = pPart->m_data[pDef->m_pLayout->m_scale];
    __m128 color;
    if (field_208c)
        color = _mm_setr_ps(0.0f, 0.0f, 0.0f, pTemp->m_color[3]);
    else
        color = _mm_setr_ps(pTemp->m_color[0], pTemp->m_color[1], pTemp->m_color[2], pTemp->m_color[3]);
    if (tint)
        color = _mm_mul_ps(color, pEmitter->m_color);
    if (fade) {
        float d = pTemp->m_dist;
        alpha *= UnkP_Ramp(d, pDef->m_fadeIn) - UnkP_Ramp(d, pDef->m_fadeOut);
    }
    _mm_storeu_ps(pInst->m_color, _mm_mul_ps(color, _mm_setr_ps(1.0f, 1.0f, 1.0f, alpha)));
}

// @func 0x00c5c9e0
void CullJob::sub_0c5c9e0(Unk_PartInstTemp* pTemp, Unk_PartInstance* pInst)
{
    _mm_storeu_ps(pInst->field_50, _mm_loadu_ps(pTemp->field_64));
    _mm_storeu_ps(pInst->field_60, _mm_loadu_ps(pTemp->field_74));
}
