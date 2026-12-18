// catmull-rom-manager.cpp
//
// TU 768, 47 functions, 0x0077f480 .. 0x0078304a.
// Original path (assert file string of the TU):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/spline/catmull-rom-manager.cpp
//
// What it is: CatmullRomManager [N], a fixed table of kMaxSplineCount (300) spline records
// (0x120 bytes: the spline data pointer and a Catmull-Rom spline object of catmull-rom.cpp,
// TU 769).  Level loading adds and removes splines (AddSpline / RemoveSpline), game code finds
// them by name, type or position, and splines of three audio types get forward-difference data
// and are registered with the audio-spline registry (audiospline.cpp, TU 727).  The instance is
// g_1643690; the public entry points are free functions taking the spin lock object g_1643670.
// Also here: three segment helpers (chord length, polyline length, de Casteljau split), the
// Bezier -> Catmull-Rom control-point conversion, and the "Splines" debug menu.
//
// Names with image evidence (assert __FUNCTION__ strings): Init, AddSpline, RemoveSpline,
// WalkSplines, FindSplines, FindSplinesByType, OnSpawnGameObject, OnDestroyGameObject.  The
// strings 'ComputeCatmullRomFdData' (0x7804c0) and 'initTributaries' (0x780960) come from code
// that may be an inlined helper, so those functions keep sub_ names.
//
//
// Reconstructed by o55-gspl-1.
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/assert.h"
#include "unk/simd-vec.h"
#include "unk/memory.h"          // Unk_SpinLock, Unk_SpinLockAcquire / Release
#include "unk/corelib-memory.h"  // sub_0c814f0
#include "unk/startup.h"         // sub_0c7d010 (Memory::GetSize)
#include "unk/game-object.h"     // NdGameObject::vf_138
#include "unk/level.h"           // Unk_ParamEntry, sub_07a3700 / sub_07a3830, debug menu items
#include "unk/ndlib-io.h"        // sub_0986f20 / sub_0986fb0 (level-memory allocator scope)
#include "unk/sfx-process.h"     // audiospline.cpp registry
#include "unk/spline.h"

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/spline/catmull-rom-manager.cpp";

// operator new[] (memory-map id overload) at 0xc814f0.
inline void* operator new[](size_t size, U32 memId) { return sub_0c814f0(size, memId); }

// ---------------------------------------------------------------------------
// Globals of the TU
// ---------------------------------------------------------------------------

// Lock object at g_1643670 (Unk_CatmullRomLock, declared in unk/spline.h).
Unk_CatmullRomLock g_1643670;
CatmullRomManager  g_1643690;

bool  g_1643730 = false;
bool  g_1643731 = false;
bool  g_1643732 = false;
bool  g_1643733 = false;
bool  g_164387c = false;
bool  g_164387d = false;
bool  g_1520600 = true;
I32   g_15205fc = -1;
float g_15205f4 = 400.0f;
float g_15205f8 = 250.0f;

// ---------------------------------------------------------------------------
// Inlined vector-library helpers (forms read from the machine code; names INFERRED)
// ---------------------------------------------------------------------------

// Row vector times matrix: ((r0*x + r1*y) + r2*z) + r3*w.
static inline __m128 Unk_MulRow(__m128 v, const Unk_Mat44& m)
{
    __m128 r = _mm_add_ps(_mm_mul_ps(m.row[0].m, UnkV_Splat0(v)), _mm_mul_ps(UnkV_Splat1(v), m.row[1].m));
    r = _mm_add_ps(_mm_mul_ps(UnkV_Splat2(v), m.row[2].m), r);
    return _mm_add_ps(_mm_mul_ps(UnkV_Splat3(v), m.row[3].m), r);
}

static inline Unk_Mat44 Unk_MatMul(const Unk_Mat44& a, const Unk_Mat44& b)
{
    Unk_Mat44 r;
    r.row[0] = Unk_MulRow(a.row[0].m, b);
    r.row[1] = Unk_MulRow(a.row[1].m, b);
    r.row[2] = Unk_MulRow(a.row[2].m, b);
    r.row[3] = Unk_MulRow(a.row[3].m, b);
    return r;
}

// (v.xyz, 1)
static inline __m128 Unk_ToPoint(__m128 v)
{
    return _mm_blend_ps(_mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), v, 7);
}

static inline __m128 Unk_Distance(__m128 a, __m128 b)
{
    __m128 d = _mm_sub_ps(b, a);
    return UnkV_SafeSqrt(UnkV_Dot3(d, d));
}

// Iterator over the set bits of CatmullRomManager::m_usedBits: an inlined bit-array iterator
// (lowest set bit by blsi + lzcnt; -1 when the array is empty, kMaxSplineCount at the end).
// Form INFERRED from 0x781340 / 0x7816b0.
struct Unk_UsedBitIter
{
    const U64* m_words;
    U32        m_word;
    U64        m_rest;
    U32        m_index;

    void Take(U64 w)
    {
        U64 low = w & (0 - w);
        m_rest  = w ^ low;
        m_index = ((m_word << 6) | 63) - (U32)__builtin_clzll(low);
    }
    explicit Unk_UsedBitIter(const U64* words) : m_words(words), m_word(0)
    {
        for (; m_word < 5; ++m_word) {
            if (words[m_word] != 0) {
                Take(words[m_word]);
                return;
            }
        }
        m_rest  = 0;
        m_index = 0xffffffffu;
    }
    void Next()
    {
        if (m_rest != 0) {
            Take(m_rest);
            return;
        }
        for (++m_word; m_word <= 4; ++m_word) {
            if (m_words[m_word] != 0) {
                Take(m_words[m_word]);
                return;
            }
        }
        m_rest  = 0;
        m_index = CatmullRomManager::kMaxSplineCount;
    }
};

// Tag lookup of AddSpline: v = value of tag `key` of the spline data, unchanged when absent.
static inline void Unk_ApplySplineTag(const Unk_CatmullRomData* pData, StringId32 key, U32& v)
{
    const Unk_ParamEntry* e = sub_07a3700(key, pData->m_numTags, pData->m_tags);
    v = *(e ? sub_07a3830(e, &v) : &v);
}

// ---------------------------------------------------------------------------
// Segment helpers (no callers in the image; four control points p[0..3])
// ---------------------------------------------------------------------------

// @func 0x0077f480
// Chord length |p3 - p0| (splatted).
Unk_Vec4 sub_077f480(const Unk_Vec4* p)
{
    __m128 d = _mm_sub_ps(p[3].m, p[0].m);
    return UnkV_SafeSqrt(UnkV_Dot3P(d, d));   // Q14: swapped-pair add order
}

// @func 0x0077f4f0
// Control-polygon length |p1 - p0| + |p2 - p1| + |p3 - p2| (splatted).
Unk_Vec4 sub_077f4f0(const Unk_Vec4* p)
{
    __m128 a = Unk_Distance(p[0].m, p[1].m);
    __m128 b = Unk_Distance(p[1].m, p[2].m);
    __m128 c = Unk_Distance(p[2].m, p[3].m);
    return _mm_add_ps(_mm_add_ps(a, b), c);
}

// @func 0x0077f620
// de Casteljau split of the cubic p[0..3] at t: left half to pLeft, right half to pRight.
void sub_077f620(const Unk_Vec4* p, Unk_Vec4* pLeft, Unk_Vec4* pRight, const Unk_Vec4& t)
{
    __m128 p0 = p[0].m, p1 = p[1].m, p2 = p[2].m, p3 = p[3].m;
    __m128 tt = t.m;
    __m128 a  = _mm_add_ps(p0, _mm_mul_ps(_mm_sub_ps(p1, p0), tt));
    __m128 b  = _mm_add_ps(p1, _mm_mul_ps(tt, _mm_sub_ps(p2, p1)));
    __m128 c  = _mm_add_ps(p2, _mm_mul_ps(tt, _mm_sub_ps(p3, p2)));
    pLeft[0] = p0;
    __m128 ab = _mm_add_ps(a, _mm_mul_ps(tt, _mm_sub_ps(b, a)));
    pLeft[1] = a;
    __m128 bc = _mm_add_ps(b, _mm_mul_ps(tt, _mm_sub_ps(c, b)));
    pLeft[2] = ab;
    __m128 abc = _mm_add_ps(ab, _mm_mul_ps(tt, _mm_sub_ps(bc, ab)));
    pLeft[3]  = abc;
    pRight[0] = abc;
    pRight[1] = bc;
    pRight[2] = c;
    pRight[3] = p[3];
}

// @func 0x0077f6b0
// Bezier control points in[0..3] -> Catmull-Rom points out[0..3]:
// out = (inverse(CatmullRom) * Bezier) * P, P the points with w = 1.  The function-local
// static matrices include the opposite conversion (inverse(Bezier) * CatmullRom), which this
// function computes but does not use.
void sub_077f6b0(const Unk_Vec4* in, Unk_Vec4* out)
{
    static const Unk_Mat44 kBezier = {{
        Unk_Vec4(_mm_setr_ps(-1.0f, 3.0f, -3.0f, 1.0f)),
        Unk_Vec4(_mm_setr_ps(3.0f, -6.0f, 3.0f, 0.0f)),
        Unk_Vec4(_mm_setr_ps(-3.0f, 3.0f, 0.0f, 0.0f)),
        Unk_Vec4(_mm_setr_ps(1.0f, 0.0f, 0.0f, 0.0f)),
    }};
    static const Unk_Mat44 kCatmullRom = {{
        Unk_Vec4(_mm_setr_ps(-0.5f, 1.5f, -1.5f, 0.5f)),
        Unk_Vec4(_mm_setr_ps(1.0f, -2.5f, 2.0f, -0.5f)),
        Unk_Vec4(_mm_setr_ps(-0.5f, 0.0f, 0.5f, 0.0f)),
        Unk_Vec4(_mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f)),
    }};
    static const Unk_Mat44 kCatmullRomToBezier = Unk_MatMul(sub_0cd0c90(kBezier), kCatmullRom);
    static const Unk_Mat44 kBezierToCatmullRom = Unk_MatMul(sub_0cd0c90(kCatmullRom), kBezier);
    (void)kCatmullRomToBezier;

    Unk_Mat44 pts;
    pts.row[0] = Unk_ToPoint(in[0].m);
    pts.row[1] = Unk_ToPoint(in[1].m);
    pts.row[2] = Unk_ToPoint(in[2].m);
    pts.row[3] = Unk_ToPoint(in[3].m);
    out[0] = Unk_MulRow(kBezierToCatmullRom.row[0].m, pts);
    out[1] = Unk_MulRow(kBezierToCatmullRom.row[1].m, pts);
    out[2] = Unk_MulRow(kBezierToCatmullRom.row[2].m, pts);
    out[3] = Unk_MulRow(kBezierToCatmullRom.row[3].m, pts);
}

// ---------------------------------------------------------------------------
// CatmullRomManager
// ---------------------------------------------------------------------------

// @func 0x0077fba0
CatmullRomManager::CatmullRomManager()
{
    m_numSplines = 0;
    for (U32 i = 0; i < 5; ++i)
        m_usedBits[i] = 0;
    m_tension = 0.5f;
}

// @func 0x0077fbc0
// Binds every spline whose data names this game object (field_08 == vf_138()) to it.
void CatmullRomManager::OnSpawnGameObject(NdGameObject* pObj)
{
    U64 id = pObj->vf_138();
    if (id == 0)
        return;
    for (U32 i = 0; i < kMaxSplineCount; ++i) {
        SplineRecord& rec = m_aSplineRecord[i];
        if (rec.m_pSplineData == NULL)
            continue;
        const Unk_CatmullRomData* pSplineData = rec.m_spline.m_pData;
        RECON_ASSERT(pSplineData, "pSplineData", s_file, "OnSpawnGameObject", 0xd3);
        if (pSplineData->field_08 == id)
            sub_07844e0(&rec.m_spline, pObj);
    }
}

// @func 0x0077fc70
// Unbinds every spline whose data names this game object.
void CatmullRomManager::OnDestroyGameObject(NdGameObject* pObj)
{
    U64 id = pObj->vf_138();
    if (id == 0)
        return;
    for (U32 i = 0; i < kMaxSplineCount; ++i) {
        SplineRecord& rec = m_aSplineRecord[i];
        if (rec.m_pSplineData == NULL)
            continue;
        const Unk_CatmullRomData* pSplineData = rec.m_spline.m_pData;
        RECON_ASSERT(pSplineData, "pSplineData", s_file, "OnDestroyGameObject", 0xed);
        if (pSplineData->field_08 == id)
            sub_07844e0(&rec.m_spline, NULL);
    }
}

// @func 0x0077fd20
// Allocates the record table from ALLOCATION_CATMULL_ROM (memory id 0x30), clears it, the
// used bits and the callbacks, and rebuilds the basis matrix.  Original quirk kept: the
// records are constructed by the new-expression and then wiped by the memset.
void CatmullRomManager::Init()
{
    RECON_ASSERTF(sizeof(SplineRecord) * kMaxSplineCount < sub_0c7d010(0x30),
                  "sizeof(CatmullRomManager::SplineRecord) * kMaxSplineCount < Memory::GetSize(ALLOCATION_CATMULL_ROM)",
                  s_file, "Init", 0xf9,
                  "ALLOCATION_CATMULL_ROM is too small to contain %d splines!", (int)kMaxSplineCount);
    m_aSplineRecord = new (0x30u) SplineRecord[kMaxSplineCount];
    RECON_ASSERT(m_aSplineRecord, "m_aSplineRecord", s_file, "Init", 0xfc);
    memset(m_aSplineRecord, 0, sizeof(SplineRecord) * kMaxSplineCount);
    for (U32 i = 0; i < 5; ++i)
        m_usedBits[i] = 0;
    SetTension(m_tension);
    m_pfnOnAdd      = NULL;
    m_pfnOnRemove   = NULL;
    m_pCallbackData = NULL;
}

// @func 0x0077ff00
// Cardinal-spline basis of tension s (s = 0.5: Catmull-Rom).
void CatmullRomManager::SetTension(float s)
{
    m_tension = s;
    m_basis.row[0] = _mm_setr_ps(-s, 2.0f - s, s - 2.0f, s);
    m_basis.row[1] = _mm_setr_ps(s + s, s - 3.0f, 3.0f - (s + s), -s);
    m_basis.row[2] = _mm_setr_ps(-s, 0.0f, s, 0.0f);
    m_basis.row[3] = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
}

// @func 0x0077ffa0
// Clears flag 0x20 of every spline in use.
void CatmullRomManager::sub_077ffa0()
{
    for (U32 i = 0; i < kMaxSplineCount; ++i) {
        if (m_aSplineRecord[i].m_pSplineData != NULL)
            m_aSplineRecord[i].m_spline.sub_07800b0();
    }
}

// @func 0x0077ffd0
// Calls pCallback(spline, pUser) for every spline in use (mode 1) or every enabled one.
void CatmullRomManager::WalkSplines(Unk_SplineCallback pCallback, void* pUser, U32 mode)
{
    RECON_ASSERT(pCallback, "pCallback", s_file, "WalkSplines", 0x278);
    if (mode == 1) {
        for (U32 i = 0; i < kMaxSplineCount; ++i) {
            if (m_aSplineRecord[i].m_pSplineData != NULL)
                pCallback(&m_aSplineRecord[i].m_spline, pUser);
        }
    } else {
        for (U32 i = 0; i < kMaxSplineCount; ++i) {
            if (m_aSplineRecord[i].m_pSplineData != NULL) {
                Unk_CatmullRom* pSpline = &m_aSplineRecord[i].m_spline;
                if (sub_0785800(pSpline))
                    pCallback(pSpline, pUser);
            }
        }
    }
}

// @func 0x007800b0
void Unk_CatmullRom::sub_07800b0()
{
    m_flags &= ~kCatmullRomFlag20;
}

// @func 0x007800c0
void CatmullRomManager::SetCallbacks(Unk_SplineCallback pfnOnAdd, Unk_SplineCallback pfnOnRemove, void* pData)
{
    m_pfnOnAdd      = pfnOnAdd;
    m_pfnOnRemove   = pfnOnRemove;
    m_pCallbackData = pData;
}

// @func 0x007800e0
// Takes the first free record, rewrites the data's type from three optional tags (each
// lookup defaults to the previous value), and builds the spline object (InitCommon).
void CatmullRomManager::AddSpline(const Unk_CatmullRomData* pSplineData, Level* pLevel)
{
    RECON_ASSERT(pSplineData, "pSplineData", s_file, "AddSpline", 0x186);
    RECON_ASSERT(pLevel, "pLevel", s_file, "AddSpline", 0x187);

    U32 iRec;
    for (iRec = 0; iRec < kMaxSplineCount; ++iRec) {
        if (m_aSplineRecord[iRec].m_pSplineData == NULL)
            break;
    }
    RECON_ASSERTF(iRec < kMaxSplineCount, "iRec < kMaxSplineCount", s_file, "AddSpline", 0x190,
                  "Too many splines, increase the max number of splines!");

    m_aSplineRecord[iRec].m_pSplineData = pSplineData;
    const U64 bit = iRec;   // INFERRED: 64-bit bit index (shr on the zero-extended index)
    m_usedBits[bit >> 6] |= 1ull << (bit & 63);

    // The data is DC data; the type field is rewritten in place.
    Unk_CatmullRomData* pData = const_cast<Unk_CatmullRomData*>(pSplineData);
    U32 type = pData->m_type;
    Unk_ApplySplineTag(pData, 0x25666a68, type);
    Unk_ApplySplineTag(pData, 0xcf8f2c99, type);
    Unk_ApplySplineTag(pData, 0x4c1a3cbf, type);
    pData->m_type = type;

    Unk_CatmullRom& spline = m_aSplineRecord[iRec].m_spline;
    sub_0783120(&spline, pSplineData, pLevel);
    RECON_ASSERT(m_aSplineRecord[iRec].m_pSplineData == spline.m_pData,
                 "m_aSplineRecord[iRec].m_pSplineData == spline.m_pData", s_file, "AddSpline", 0x19d);
    RECON_ASSERT(spline.m_pData != NULL, "spline.m_pData != NULL", s_file, "AddSpline", 0x19e);

    ++m_numSplines;
    RECON_ASSERT(m_numSplines <= kMaxSplineCount, "m_numSplines <= kMaxSplineCount", s_file,
                 "AddSpline", 0x1a2);
}

// @func 0x007803a0
// Frees every record holding pSplineData (the loop does not stop at the first one).
void CatmullRomManager::RemoveSpline(const Unk_CatmullRomData* pSplineData)
{
    for (U64 i = 0; i < kMaxSplineCount; ++i) {
        if (m_aSplineRecord[i].m_pSplineData != pSplineData)
            continue;
        U32  type    = pSplineData->m_type;
        bool isAudio = type == 0x0e3532c9 || type == 0x642c65b1 || type == 0x6749641e;
        if (m_pfnOnRemove)
            m_pfnOnRemove(&m_aSplineRecord[i].m_spline, m_pCallbackData);
        if (isAudio)
            g_162a420.sub_072c3d0(&m_aSplineRecord[i].m_spline);
        RECON_ASSERT(m_numSplines != 0, "m_numSplines != 0", s_file, "RemoveSpline", 0x1ba);
        --m_numSplines;
        m_aSplineRecord[i].m_pSplineData    = NULL;
        m_aSplineRecord[i].m_spline.m_pData = NULL;
        m_usedBits[i >> 6] &= ~(1ull << (i & 63));
    }
}

// Package of a level for the level-memory scope: Level +0x80 when its id (+0x3c) still
// matches Level +0x88, else NULL.  INFERRED (a handle check); the Level fields are read by
// offset because unk/level.h does not declare them yet.
static inline void* Unk_GetLevelPackage(const Level* pLevel)
{
    void* p = *(void* const*)((const U8*)pLevel + 0x80);
    if (p == NULL)
        return NULL;
    if (*(const U32*)((const U8*)p + 0x3c) != *(const U32*)((const U8*)pLevel + 0x88))
        p = NULL;
    return p;
}

// @func 0x007804c0
// For every newly added spline: the add callback; for the three audio types, forward
// differences per segment ('ComputeCatmullRomFdData' [N assert function], tension 0.5 baked
// in, one step per 2 m, at most 1000 steps) allocated in the level's memory, then the
// spline is registered with the audio-spline registry.  Then initTributaries and the
// newly-added flags are cleared.
void CatmullRomManager::sub_07804c0()
{
    const __m128 kInvStepLength = UnkV_RecipNR(_mm_set1_ps(2.0f));
    for (U64 i = 0; i < kMaxSplineCount; ++i) {
        SplineRecord& rec = m_aSplineRecord[i];
        const Unk_CatmullRomData* pSplineData = rec.m_pSplineData;
        if (pSplineData == NULL || !(rec.m_spline.m_flags & kCatmullRomFlagNewlyAdded))
            continue;
        Unk_CatmullRom* pSpline = &rec.m_spline;
        if (m_pfnOnAdd)
            m_pfnOnAdd(pSpline, m_pCallbackData);
        U32 type = pSplineData->m_type;
        if (!(type == 0x0e3532c9 || type == 0x6749641e || type == 0x642c65b1))
            continue;

        // INFERRED: Unk_ScopedLevelMemAlloc (allocator-levelmem.cpp), 0x78 bytes.
        alignas(16) U8 scope[0x78];
        sub_0986f20(scope, Unk_GetLevelPackage(pSpline->m_pLevel), "", 0, "");

        U32 numPoints = sub_0785870(pSpline);
        U32 numSegs   = numPoints ? numPoints - 1 : 0;
        Unk_CatmullRomFdStep* pFd = new Unk_CatmullRomFdStep[numSegs];
        rec.m_spline.m_pFdData = pFd;
        for (U32 j = 0; j < numSegs; ++j) {
            Unk_CatmullRomSegment seg = sub_0784f40(pSpline, j);
            __m128 steps = _mm_round_ps(_mm_mul_ps(Unk_Distance(seg.m_p[1].m, seg.m_p[2].m), kInvStepLength), 2);
            RECON_ASSERT(_mm_cvtss_f32(steps) < 1000.0f, "kfNumSteps < 1000.0f", s_file,
                         "ComputeCatmullRomFdData", 0x140);
            __m128 h  = UnkV_RecipNR(steps);
            __m128 h2 = _mm_mul_ps(h, h);
            __m128 h3 = _mm_mul_ps(h, h2);
            const __m128 half = _mm_set1_ps(0.5f);

            pFd[j].m_point = seg.m_p[1];
            __m128 p0 = Unk_ToPoint(seg.m_p[0].m);
            __m128 p1 = Unk_ToPoint(seg.m_p[1].m);
            __m128 p2 = Unk_ToPoint(seg.m_p[2].m);
            __m128 p3 = Unk_ToPoint(seg.m_p[3].m);

            // First difference.
            __m128 a0 = UnkV_Splat3(_mm_sub_ps(h2, _mm_add_ps(_mm_mul_ps(h, half), _mm_mul_ps(h3, half))));
            __m128 a1 = UnkV_Splat3(_mm_sub_ps(_mm_mul_ps(h3, _mm_set1_ps(1.5f)), _mm_mul_ps(h2, _mm_set1_ps(2.5f))));
            __m128 a2 = UnkV_Splat3(_mm_sub_ps(_mm_add_ps(_mm_mul_ps(h, half), _mm_add_ps(h2, h2)),
                                               _mm_mul_ps(h3, _mm_set1_ps(1.5f))));
            __m128 a3 = UnkV_Splat3(_mm_sub_ps(_mm_mul_ps(h3, half), _mm_mul_ps(h2, half)));
            __m128 d1 = _mm_add_ps(_mm_mul_ps(p1, a1), _mm_mul_ps(p0, a0));
            d1 = _mm_add_ps(_mm_mul_ps(p2, a2), d1);
            d1 = _mm_add_ps(_mm_mul_ps(p3, a3), d1);
            pFd[j].m_d1 = d1;

            // Second difference.
            __m128 h3x3 = _mm_mul_ps(h3, _mm_set1_ps(3.0f));
            __m128 h3x9 = _mm_mul_ps(h3, _mm_set1_ps(9.0f));
            __m128 b0 = UnkV_Splat3(_mm_sub_ps(_mm_add_ps(h2, h2), h3x3));
            __m128 b1 = UnkV_Splat3(_mm_sub_ps(h3x9, _mm_mul_ps(h2, _mm_set1_ps(5.0f))));
            __m128 b2 = UnkV_Splat3(_mm_sub_ps(_mm_mul_ps(h2, _mm_set1_ps(4.0f)), h3x9));
            __m128 b3 = UnkV_Splat3(_mm_sub_ps(h3x3, h2));
            __m128 d2 = _mm_add_ps(_mm_mul_ps(p0, b0), _mm_mul_ps(p1, b1));
            d2 = _mm_add_ps(_mm_mul_ps(p2, b2), d2);
            d2 = _mm_add_ps(_mm_mul_ps(p3, b3), d2);
            pFd[j].m_d2 = d2;

            // Third difference.
            __m128 c0 = UnkV_Splat3(_mm_sub_ps(_mm_setzero_ps(), h3x3));
            __m128 c1 = UnkV_Splat3(h3x9);
            __m128 c2 = UnkV_Splat3(_mm_sub_ps(_mm_setzero_ps(), h3x9));
            __m128 c3 = UnkV_Splat3(h3x3);
            __m128 d3 = _mm_add_ps(_mm_mul_ps(p1, c1), _mm_mul_ps(p0, c0));
            d3 = _mm_add_ps(_mm_mul_ps(p2, c2), d3);
            d3 = _mm_add_ps(_mm_mul_ps(p3, c3), d3);
            pFd[j].m_d3 = d3;

            pFd[j].m_steps = steps;
        }
        Unk_Vec4 sphere = sub_0785470(pSpline);
        g_162a420.sub_072bfa0(pSpline, &sphere);
        sub_0986fb0(scope);
    }

    sub_0780960();

    for (U32 i = 0; i < kMaxSplineCount; ++i) {
        if (m_aSplineRecord[i].m_pSplineData != NULL)
            m_aSplineRecord[i].m_spline.m_flags &= ~kCatmullRomFlagNewlyAdded;
    }
}

// @func 0x007811b0
// First spline whose data name id is nameId (mode 1: any; otherwise enabled only), or NULL.
Unk_CatmullRom* CatmullRomManager::sub_07811b0(StringId32 nameId, U32 mode)
{
    if (mode == 1) {
        for (U64 i = 0; i < kMaxSplineCount; ++i) {
            SplineRecord& rec = m_aSplineRecord[i];
            if (rec.m_pSplineData != NULL && rec.m_spline.m_pData->m_nameId == nameId)
                return &rec.m_spline;
        }
    } else {
        for (U64 i = 0; i < kMaxSplineCount; ++i) {
            SplineRecord& rec = m_aSplineRecord[i];
            if (rec.m_pSplineData != NULL && rec.m_spline.m_pData->m_nameId == nameId
                && sub_0785800(&rec.m_spline))
                return &rec.m_spline;
        }
    }
    return NULL;
}

// @func 0x00781270
// First spline whose data type is `type` (mode 1: any; otherwise enabled only), or NULL.
Unk_CatmullRom* CatmullRomManager::sub_0781270(U32 type, U32 mode)
{
    if (mode == 1) {
        for (U64 i = 0; i < kMaxSplineCount; ++i) {
            SplineRecord& rec = m_aSplineRecord[i];
            if (rec.m_pSplineData != NULL && rec.m_spline.m_pData->m_type == type)
                return &rec.m_spline;
        }
    } else {
        for (U64 i = 0; i < kMaxSplineCount; ++i) {
            SplineRecord& rec = m_aSplineRecord[i];
            if (rec.m_pSplineData != NULL && rec.m_spline.m_pData->m_type == type
                && sub_0785800(&rec.m_spline))
                return &rec.m_spline;
        }
    }
    return NULL;
}

// @func 0x00781340
// Splines in use of type `type` (0: any type), enabled ones unless includeDisabled; at most
// maxResults are stored.  Returns the count.
U32 CatmullRomManager::FindSplinesByType(Unk_CatmullRom** resultArray, U32 maxResults, U32 type,
                                         U32 includeDisabled)
{
    RECON_ASSERT(resultArray != 0, "resultArray != 0", s_file, "FindSplinesByType", 0x2a2);
    U32 numResults = 0;
    for (Unk_UsedBitIter it(m_usedBits); it.m_index < kMaxSplineCount; it.Next()) {
        Unk_CatmullRom* pSpline = &m_aSplineRecord[it.m_index].m_spline;
        if (type != 0 && pSpline->m_pData->m_type != type)
            continue;
        if (!includeDisabled && !sub_0785800(pSpline))
            continue;
        resultArray[numResults++] = pSpline;
        if (numResults >= maxResults)
            break;
    }
    return numResults;
}

// @func 0x007816b0
// Splines in use (type filter as FindSplinesByType) whose bounding sphere overlaps the sphere
// (pos, radius) and which pass within `radius` of pos along a straight segment between two
// consecutive control points.  Returns the count (at most maxResults).
U32 CatmullRomManager::FindSplines(Unk_Vec4 pos, float radius, Unk_CatmullRom** resultArray,
                                   U32 maxResults, U32 type, U32 includeDisabled)
{
    RECON_ASSERT(maxResults > 0, "maxResults > 0", s_file, "FindSplines", 0x2c3);
    RECON_ASSERT(resultArray != 0, "resultArray != 0", s_file, "FindSplines", 0x2c4);
    const Unk_Vec4 sphere(_mm_blend_ps(_mm_set1_ps(radius), pos.m, 7));
    U32 numResults = 0;
    for (Unk_UsedBitIter it(m_usedBits); it.m_index < kMaxSplineCount; it.Next()) {
        Unk_CatmullRom* pSpline = &m_aSplineRecord[it.m_index].m_spline;
        if (type != 0 && pSpline->m_pData->m_type != type)
            continue;
        if (!includeDisabled && !sub_0785800(pSpline))
            continue;
        Unk_Vec4 bound = sub_0785470(pSpline);
        if (!sub_0c743f0(sphere, bound))
            continue;
        U32 numPoints = sub_0785870(pSpline);
        for (U32 iPoint = 0; iPoint + 1 < numPoints; ++iPoint) {
            Unk_Vec4 a = sub_07855e0(pSpline, iPoint);
            Unk_Vec4 b = sub_07855e0(pSpline, iPoint + 1);
            __m128 seg = _mm_sub_ps(b.m, a.m);
            __m128 rel = _mm_sub_ps(pos.m, a.m);
            float  lenSq = _mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(seg, seg)));
            __m128 distSq;
            if (1.1920929e-07f > lenSq) {
                distSq = UnkV_Dot3(rel, rel);
            } else {
                float  proj = _mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(seg, rel)));
                __m128 l = _mm_set1_ps(lenSq);
                __m128 r = _mm_rcp_ps(l);
                __m128 e = _mm_sub_ss(_mm_setzero_ps(), _mm_add_ss(_mm_mul_ps(l, r), _mm_set_ss(-1.0f)));
                float  inv = _mm_cvtss_f32(_mm_add_ss(r, _mm_mul_ss(r, e)));
                float  t = proj * inv;
                t = (0.0f <= t) ? t : 0.0f;
                t = !(t <= 1.0f) ? 1.0f : t;
                __m128 w = _mm_sub_ps(rel, _mm_mul_ps(seg, _mm_set1_ps(t)));
                distSq = UnkV_Dot3(w, w);
            }
            float dist = _mm_cvtss_f32(UnkV_SafeSqrt(distSq));
            if (radius > dist) {
                resultArray[numResults++] = pSpline;
                if (numResults >= maxResults)
                    return numResults;
                break;
            }
        }
    }
    return numResults;
}

// @func 0x00781c80
// Debug draw of every spline in use (or only record onlyIndex when >= 0); disabled splines
// only with g_1643730.  Resets the tension to 0.5 first.  The second argument is not used.
void CatmullRomManager::sub_0781c80(const void* pUnused, I32 onlyIndex)
{
    (void)pUnused;
    Unk_SplineDrawParams params;
    sub_0783050(&params);
    if (m_tension != 0.5f)
        SetTension(0.5f);
    for (U32 i = 0; i < kMaxSplineCount; ++i) {
        SplineRecord& rec = m_aSplineRecord[i];
        if (rec.m_pSplineData == NULL)
            continue;
        if (onlyIndex >= 0 && i != (U32)onlyIndex)
            continue;
        if (!g_1643730 && (rec.m_spline.m_flags & kCatmullRomFlagDisabled))
            continue;
        sub_0789f20(&rec.m_spline, &params);
    }
}

// @func 0x00781db0
float CatmullRomManager::sub_0781db0() const
{
    return m_tension;
}

// @func 0x00781dc0
// Debug labels of the splines (same filter as sub_0781c80) around the viewer position at
// pViewer +0x230 (type UNRESOLVED): spheres of radius g_15205f4 and 0.15 * g_15205f4.
void CatmullRomManager::sub_0781dc0(const void* pViewer, I32 onlyIndex)
{
    const Unk_Vec4 pos = *(const Unk_Vec4*)((const U8*)pViewer + 0x230);
    const Unk_Vec4 outer(_mm_blend_ps(pos.m, _mm_set1_ps(g_15205f4), 8));
    const Unk_Vec4 inner(_mm_blend_ps(pos.m, _mm_set1_ps(g_15205f4 * 0.15f), 8));
    for (U32 i = 0; i < kMaxSplineCount; ++i) {
        SplineRecord& rec = m_aSplineRecord[i];
        if (rec.m_pSplineData == NULL)
            continue;
        if (onlyIndex >= 0 && i != (U32)onlyIndex)
            continue;
        if (!g_1643730 && (rec.m_spline.m_flags & kCatmullRomFlagDisabled))
            continue;
        sub_078add0(&rec.m_spline, i, &outer, &inner);
    }
}

// @func 0x00781ef0
Unk_Mat44* CatmullRomManager::sub_0781ef0()
{
    return &m_basis;
}

// ---------------------------------------------------------------------------
// Locked entry points (lock object g_1643670, manager g_1643690)
// ---------------------------------------------------------------------------

// @func 0x00781f00
Unk_CatmullRomLock::Unk_CatmullRomLock()
{
    __sync_lock_test_and_set(&m_lock.m_word, (int64_t)0);
    m_lock.field_10 = 0;
}

// @func 0x00781f10
void sub_0781f10(void* pLock)
{
    Unk_SpinLockAcquire((volatile int64_t*)pLock);
    g_1643690.Init();
    Unk_SpinLockRelease((volatile int64_t*)pLock);
}

// @func 0x00781f80
void sub_0781f80(void* pLock)
{
    Unk_SpinLockAcquire((volatile int64_t*)pLock);
    g_1643690.sub_077ffa0();
    Unk_SpinLockRelease((volatile int64_t*)pLock);
}

// @func 0x00782020
void sub_0782020(void* pLock, Unk_SplineCallback pCallback, void* pUser, U32 mode)
{
    Unk_SpinLockAcquire((volatile int64_t*)pLock);
    g_1643690.WalkSplines(pCallback, pUser, mode);
    Unk_SpinLockRelease((volatile int64_t*)pLock);
}

// @func 0x00782150
void sub_0782150(void* pLock, Unk_SplineCallback pfnOnAdd, Unk_SplineCallback pfnOnRemove, void* pData)
{
    Unk_SpinLockAcquire((volatile int64_t*)pLock);
    g_1643690.SetCallbacks(pfnOnAdd, pfnOnRemove, pData);
    Unk_SpinLockRelease((volatile int64_t*)pLock);
}

// @func 0x007821f0
void sub_07821f0(void* pLock, float tension)
{
    Unk_SpinLockAcquire((volatile int64_t*)pLock);
    g_1643690.SetTension(tension);
    Unk_SpinLockRelease((volatile int64_t*)pLock);
}

// @func 0x00782310
float sub_0782310()
{
    return g_1643690.m_tension;
}

// @func 0x00782320
Unk_Mat44* sub_0782320()
{
    return &g_1643690.m_basis;
}

// @func 0x00782330
void sub_0782330(void* pLock, const Unk_CatmullRomData* pSplineData, Level* pLevel)
{
    Unk_SpinLockAcquire((volatile int64_t*)pLock);
    g_1643690.AddSpline(pSplineData, pLevel);
    Unk_SpinLockRelease((volatile int64_t*)pLock);
}

// @func 0x007823c0
void sub_07823c0(void* pLock, const Unk_CatmullRomData* pSplineData)
{
    Unk_SpinLockAcquire((volatile int64_t*)pLock);
    g_1643690.RemoveSpline(pSplineData);
    Unk_SpinLockRelease((volatile int64_t*)pLock);
}

// @func 0x00782430
void sub_0782430(void* pLock)
{
    Unk_SpinLockAcquire((volatile int64_t*)pLock);
    g_1643690.sub_07804c0();
    Unk_SpinLockRelease((volatile int64_t*)pLock);
}

// @func 0x007824a0
Unk_CatmullRom* sub_07824a0(void* pLock, StringId32 nameId, U32 mode)
{
    Unk_SpinLockAcquire((volatile int64_t*)pLock);
    Unk_CatmullRom* p = g_1643690.sub_07811b0(nameId, mode);
    Unk_SpinLockRelease((volatile int64_t*)pLock);
    return p;
}

// @func 0x007825e0
Unk_CatmullRom* sub_07825e0(void* pLock, U32 type, U32 mode)
{
    Unk_SpinLockAcquire((volatile int64_t*)pLock);
    Unk_CatmullRom* p = g_1643690.sub_0781270(type, mode);
    Unk_SpinLockRelease((volatile int64_t*)pLock);
    return p;
}

// @func 0x00782720
U32 sub_0782720(void* pLock, Unk_CatmullRom** resultArray, U32 maxResults, U32 type, U32 includeDisabled)
{
    Unk_SpinLockAcquire((volatile int64_t*)pLock);
    U32 n = g_1643690.FindSplinesByType(resultArray, maxResults, type, includeDisabled);
    Unk_SpinLockRelease((volatile int64_t*)pLock);
    return n;
}

// @func 0x007827b0
U32 sub_07827b0(void* pLock, Unk_Vec4 pos, Unk_CatmullRom** resultArray, U32 maxResults, U32 type,
                U32 includeDisabled, float radius)
{
    Unk_SpinLockAcquire((volatile int64_t*)pLock);
    U32 n = g_1643690.FindSplines(pos, radius, resultArray, maxResults, type, includeDisabled);
    Unk_SpinLockRelease((volatile int64_t*)pLock);
    return n;
}

// @func 0x00782860
void sub_0782860(void* pLock, const void* pUnused, I32 onlyIndex)
{
    Unk_SpinLockAcquire((volatile int64_t*)pLock);
    g_1643690.sub_0781c80(pUnused, onlyIndex);
    Unk_SpinLockRelease((volatile int64_t*)pLock);
}

// @func 0x007828d0
void sub_07828d0(void* pLock, const void* pViewer, I32 onlyIndex)
{
    Unk_SpinLockAcquire((volatile int64_t*)pLock);
    g_1643690.sub_0781dc0(pViewer, onlyIndex);
    Unk_SpinLockRelease((volatile int64_t*)pLock);
}

// @func 0x00782a70
void sub_0782a70(void* pLock, NdGameObject* pObj)
{
    Unk_SpinLockAcquire((volatile int64_t*)pLock);
    g_1643690.OnSpawnGameObject(pObj);
    Unk_SpinLockRelease((volatile int64_t*)pLock);
}

// @func 0x00782ba0
void sub_0782ba0(void* pLock, NdGameObject* pObj)
{
    Unk_SpinLockAcquire((volatile int64_t*)pLock);
    g_1643690.OnDestroyGameObject(pObj);
    Unk_SpinLockRelease((volatile int64_t*)pLock);
}

// @func 0x00782cd0
CatmullRomManager::SplineRecord* sub_0782cd0(void* pLock)
{
    Unk_SpinLockAcquire((volatile int64_t*)pLock);
    CatmullRomManager::SplineRecord* p = g_1643690.m_aSplineRecord;
    Unk_SpinLockRelease((volatile int64_t*)pLock);
    return p;
}

// ---------------------------------------------------------------------------
// Debug menu
// ---------------------------------------------------------------------------

static inline void Unk_AddBoolItem(Unk_DMenu* pMenu, const char* name, bool* pValue)
{
    Unk_DMenuItem* it = (Unk_DMenuItem*)::operator new(0xa0);
    sub_0a29930(it, name, sub_0a298a0, (U64)pValue, *pValue);
    sub_0a2dcc0(pMenu, it);
}

static inline void Unk_AddFloatItem(Unk_DMenu* pMenu, const char* name, float* pValue)
{
    Unk_DMenuItem* it = (Unk_DMenuItem*)::operator new(0xc8);
    sub_0a2b960(it, name, sub_0a2bbd0, 6, "%.1f", pValue);
    // INFERRED: float item steps (+0xb0 1.0, +0xb4 20.0); the item layout is not declared.
    ((float*)((U8*)it + 0xb0))[0] = 1.0f;
    ((float*)((U8*)it + 0xb0))[1] = 20.0f;
    sub_0a2bc70(it, 1.0f, 50000.0f);
    sub_0a2dcc0(pMenu, it);
}

// @func 0x00782d40
Unk_DMenu* sub_0782d40()
{
    Unk_DMenu* pMenu = (Unk_DMenu*)::operator new(0xb0);
    sub_0a2d900(pMenu, "Splines", 0, 0);
    Unk_AddBoolItem(pMenu, "Draw All Splines", &g_1643731);
    Unk_AddBoolItem(pMenu, "Draw Spline Points", &g_1643732);
    Unk_AddBoolItem(pMenu, "Draw Spline Point Distances", &g_1643733);
    Unk_AddBoolItem(pMenu, "Draw Spline PointData", &g_164387d);
    Unk_AddBoolItem(pMenu, "Draw Spline Tangents", &g_164387c);
    Unk_AddBoolItem(pMenu, "Draw Splines On Top", &g_1520600);
    Unk_AddBoolItem(pMenu, "Draw Disabled Splines", &g_1643730);

    Unk_DMenuItem* it = (Unk_DMenuItem*)::operator new(0xc8);
    sub_0a2ae00(it, "Only Draw Spline", sub_0a29e90, 6, "%d", &g_15205fc, 0);
    sub_0a2dcc0(pMenu, it);

    Unk_AddFloatItem(pMenu, "Distance of Minimum Draw Accuracy (m)", &g_15205f4);
    Unk_AddFloatItem(pMenu, "Spline Draw Radius (m)", &g_15205f8);
    return pMenu;
}

// @func 0x00783010 sym=_GLOBAL__sub_I_catmull_rom_manager.cpp
// Static initialiser: constructs g_1643670 (lock) and g_1643690 (manager); emitted by the
// compiler from the two global definitions at the top of the file.


#include "unk/msg.h"

struct Tributary768 {
    Unk_CatmullRom* curve;
    float arc;
    U32 pad;
};
static Tributary768*& branches768(Unk_CatmullRom& curve)
{
    return *(Tributary768**)((U8*)&curve+0x80);
}
static Unk_CatmullRom* primary768(CatmullRomManager* mgr,const Unk_CatmullRomData* d)
{
    if(!d->field_28)return nullptr;
    auto* entry=sub_07a3700(0x1eaa8b9a,d->m_numTags,d->m_tags);
    if(!entry)return nullptr;
    StringId32 def=0;
    auto id=*sub_07a3830(entry,&def);
    if(!id)return nullptr;
    for(int j=0;j<mgr->kMaxSplineCount;j++){
        auto& r=mgr->m_aSplineRecord[j];
        if(r.m_pSplineData&&r.m_spline.m_pData->m_nameId==id&&sub_0785800(&r.m_spline))
            return &r.m_spline;
    }
    return nullptr;
}
static void swap768(Tributary768& a,Tributary768& b)
{
    auto t=a;a=b;b=t;
}
// QuickSort from the inlined '.\\corelib/util/bigsort.h' template (as in msg-mem), with the comparator on the
// projected arc inlined. The stack holds 4*count entries and the bound passed is its size in bytes, so the
// assert compares the entry index against count*16, as in the original.
static void sort768(Tributary768* arr,I32 n)
{
    ScopedTempAllocator temp("",0,"");
    U32 bufferSize=U32(n)*16;
    auto* istack=new I32[4*n];
    I32 ir=n-1,l=0,jstack=0;
    for(;;){
        if(ir-l<7){
            for(I32 j=l+1;j<=ir;++j){
                auto a=arr[j];
                I32 i;
                for(i=j-1;i>=0;--i){
                    if(!(arr[i].arc>a.arc))break;
                    arr[i+1]=arr[i];
                }
                arr[i+1]=a;
            }
            if(jstack==0)break;
            ir=istack[jstack];
            l=istack[jstack-1];
            jstack-=2;
        }else{
            const I32 k=(l+ir)>>1;
            swap768(arr[k],arr[l+1]);
            if(arr[l].arc>arr[ir].arc)swap768(arr[l],arr[ir]);
            if(arr[l+1].arc>arr[ir].arc)swap768(arr[l+1],arr[ir]);
            if(arr[l].arc>arr[l+1].arc)swap768(arr[l],arr[l+1]);
            I32 i=l+1,j=ir;
            auto a=arr[l+1];
            for(;;){
                do ++i; while(i<=j&&arr[i].arc<a.arc);
                do --j; while(j>=i&&arr[j].arc>a.arc);
                if(j<i)break;
                swap768(arr[i],arr[j]);
            }
            arr[l+1]=arr[j];
            arr[j]=a;
            jstack+=2;
            RECON_ASSERT(jstack<=(I32)bufferSize,"jstack <= (I32)bufferSize",".\\corelib/util/bigsort.h","QuickSort",79);
            if(ir-i+1>=j-l){
                istack[jstack]=ir;
                istack[jstack-1]=i;
                ir=j-1;
            }else{
                istack[jstack]=j-1;
                istack[jstack-1]=l;
                l=i;
            }
        }
    }
}

// @func 0x00780960
void CatmullRomManager::sub_0780960()
{
    // Count, allocate, populate, then sort each primary's tributaries by projected arc.
    for(int pass=0;pass<4;pass++){
        for(int i=0;i<kMaxSplineCount;i++){
            auto& record=m_aSplineRecord[i];
            auto& c=record.m_spline;
            auto* d=record.m_pSplineData;
            if(!d||!(c.m_flags&2))continue;
            if(pass==1){
                if(!c.m_numTributaries)continue;
                RECON_ASSERT(!branches768(c),"primaryCatmull.m_tributaries == NULL",s_file,"initTributaries",561);
                branches768(c)=new Tributary768[c.m_numTributaries];
                c.m_numTributaries=0;
            }else if(pass==3){
                if(c.m_numTributaries>1)sort768(branches768(c),c.m_numTributaries);
            }else if(auto* primary=primary768(this,d)){
                if(!pass){
                    RECON_ASSERT(primary->m_flags&2,"pPrimarySpline->m_flags.m_newlyAdded",s_file,"initTributaries",543);
                    primary->m_numTributaries++;
                    c.m_tributaries=primary;
                }else if(auto* entries=branches768(*primary)){
                    auto& entry=entries[primary->m_numTributaries];
                    entry.curve=&c;
                    entry.arc=sub_0788d20(primary,d->m_points+d->field_28-1,nullptr);
                    primary->m_numTributaries++;
                }
            }
        }
    }
}
