// TU 912 (0x8c1260..0x8c1cce, 9 functions), source path unknown.
// Reconstruction by render-41.
//
// No source-path string in the TU; it sits between gamelib/render/light/light-update.cpp
// (TU 911) and gamelib/render/particle/module-pool.cpp (TU 913).  db/curated/tu_modules.csv
// labels it gamelib/render/particle (neighbour interpolation + call graph, low confidence);
// every function here drives the particle manager g_16970f0.
//
// One object, the static g_1694c60: a spin-locked list of at most 64 particle emitters,
// each a spawned effect bound to a BoundFrame.  The dev-menu strings 'Draw Decal Emitters' /
// 'Decal Emitter Radius' and the debug label 'Emitter %d' are the only names in the TU; the
// type and function names below are placeholders (Unk_ / sub_).  "decal" in the type name is
// INFERRED from those strings.
//
//   0x8c1260  constructor (also inlined into the static initialiser 0x8c1c60)
//   0x8c12d0  per-frame update (caller GameFramePreRenderUpdate): drops dead emitters
//   0x8c1490  add or reuse the nearest emitter of an effect (caller sub_06b8390)
//   0x8c16e0  nearest emitter of an effect, unlocked
//   0x8c17e0  evict one emitter when the list is full
//   0x8c19f0  append an emitter, unlocked
//   0x8c1ac0  kill and clear every emitter
//   0x8c1bc0  dev menu items
//   0x8c1c60  static initialiser of g_1694c60
#include <stddef.h>
#include <stdint.h>
#include <xmmintrin.h>
#include <emmintrin.h>

#include "unk/game-object.h"   // Unk_ParticleRef, g_16970f0, sub_08cffe0, sub_08ce0a0, BoundFrame
#include "unk/memory.h"        // Unk_SpinLockAcquire / Unk_SpinLockRelease
#include "unk/level.h"         // sub_07a0370, g_1524a70, dev menu items
#include "unk/render.h"        // Unk_RenderCamera, sub_0aa82a0, sub_0aaa8a0
#include "unk/ailib.h"         // sub_06d42a0 (sprintf)
#include "unk/particle-ngen.h"  // sub_08cfa30 (particle.cpp)

inline void* operator new(size_t, void* p) noexcept { return p; }   // placement new (no <new>)

enum { kMaxEmitters = 64 };   // 0x2400 / 0x90 in the constructor loop; '> 0x3f' checks [V]

// One emitter, 0x90 bytes [V stride].
struct Unk_DecalEmitter
{
    StringId32      m_level;      // +0x00 [V] passed to sub_07a0370 (level loaded); 0 = none
    StringId32      m_effect;     // +0x04 [V] effect id passed to sub_08cffe0
    Unk_ParticleRef m_ref;        // +0x08 [V] spawned instance
    U8              pad_18[8];    // +0x18
    BoundFrame      m_frame;      // +0x20 [V]
    float           m_radiusSq;   // +0x80 [V] reuse radius, squared by sub_08c1490 (role INFERRED)
    U32             pad_84;       // +0x84 copied with +0x80 as one 16-byte move
    U64             m_numUses;    // +0x88 [V] incremented per attach (role INFERRED)
};

// g_1694c60, 0x2438 bytes.  File-local layout: no other TU touches it (no references to
// g_1694c60 or these functions in src/).
struct Unk_DecalEmitterList
{
    Unk_SpinLock     m_lock;                     // +0x0000 [V] word +0x00, field_10 zeroed
    U64              m_count;                    // +0x0020 [V]
    U8               pad_28[8];                  // +0x0028
    Unk_DecalEmitter m_emitters[kMaxEmitters];   // +0x0030 [V]
    float            m_radius;                   // +0x2430 [V] 'Decal Emitter Radius', 1.0
    bool             m_draw;                     // +0x2434 [V] 'Draw Decal Emitters'

    Unk_DecalEmitterList();
};

void sub_08c17e0(Unk_DecalEmitterList* list);   // defined below (0x8c17e0)

static inline bool IsRefAlive(const Unk_ParticleRef& ref)
{
    if (ref.m_p == NULL || ref.m_gen == 0)
        return false;
    const U32* p = *(const U32* const*)ref.m_p;
    return p != NULL && *p == ref.m_gen;
}

// |a - b|^2 splatted to all lanes (vsubps / vmulps / two permute-adds / broadcast).
static inline __m128 DistSq(const Unk_Vec4& a, const Unk_Vec4& b)
{
    __m128 d = _mm_sub_ps(a.m, b.m);
    d = _mm_mul_ps(d, d);
    __m128 s = _mm_add_ps(d, _mm_shuffle_ps(d, d, 0x39));
    s = _mm_add_ps(_mm_shuffle_ps(d, d, 0x4e), s);
    return _mm_shuffle_ps(s, s, 0);
}

static inline bool AllLess(__m128 a, __m128 b)
{
    return _mm_movemask_ps(_mm_cmplt_ps(a, b)) == 0xf;
}

// Swap-remove: kill entry i's instance, then move the last entry into slot i.
static inline void RemoveAt(Unk_DecalEmitterList* list, U64 i)
{
    Unk_DecalEmitter* e = &list->m_emitters[i];
    sub_08ce0a0(g_16970f0, &e->m_ref, false);
    U64 last = --list->m_count;
    Unk_DecalEmitter* l = &list->m_emitters[last];
    e->m_level      = l->m_level;
    e->m_effect     = l->m_effect;
    e->m_ref.m_gen  = l->m_ref.m_gen;
    e->m_ref.m_p    = l->m_ref.m_p;
    e->m_frame      = l->m_frame;
    e->m_radiusSq   = l->m_radiusSq;   // +0x80..+0x8f copied as one 16-byte move
    e->pad_84       = l->pad_84;
    e->m_numUses    = l->m_numUses;
}

// @func 0x008c1260
// Constructor.  The emitters' +0x00/+0x04/+0x80/+0x88 and m_draw are not initialised.
Unk_DecalEmitterList::Unk_DecalEmitterList()
{
    __sync_lock_test_and_set(&m_lock.m_word, (int64_t)0);   // xchg [this], 0
    m_lock.field_10 = 0;
    m_count = 0;
    for (int i = 0; i < kMaxEmitters; ++i) {
        m_emitters[i].m_ref.m_p   = NULL;
        m_emitters[i].m_ref.m_gen = 0;
        new (&m_emitters[i].m_frame) BoundFrame();
    }
    m_radius = 1.0f;
}

// @func 0x008c12d0
// Per-frame update (caller GameFramePreRenderUpdate).  An emitter is dropped when its
// instance is gone or its level (if any) is no longer loaded.  With m_draw set it builds the
// debug label 'Emitter %d' and the world locators; the draw calls themselves are compiled
// out (both GetLocatorWs results are unused) [V].
void sub_08c12d0(Unk_DecalEmitterList* list)
{
    Unk_SpinLockAcquire(&list->m_lock.m_word);
    for (int i = 0; (U64)(I64)i < list->m_count; ++i) {
        Unk_DecalEmitter* e = &list->m_emitters[i];
        bool dead = !IsRefAlive(e->m_ref);
        if (e->m_level != 0 && !sub_07a0370(g_1524a70.field_48, e->m_level))
            dead = true;
        if (!dead) {
            if (list->m_draw) {
                char label[32];
                Locator loc = e->m_frame.GetLocatorWs();
                sub_06d42a0(label, "Emitter %d", i);
                Locator loc2 = e->m_frame.GetLocatorWs();
                (void)loc; (void)loc2;
            }
            continue;
        }
        RemoveAt(list, (U64)(I64)i);
        --i;
    }
    Unk_SpinLockRelease(&list->m_lock.m_word);
}

// @func 0x008c1490
// Spawns effect at pFrame, or reuses the nearest emitter of the same (effect, level) when
// pFrame lies within its radius.  When the list is full one emitter is evicted first; if it
// is still full nothing happens.  The frame is then attached to the chosen emitter's instance
// and its use counter incremented.  Original behaviour kept: when the spawn fails, the attach
// and the counter increment still go to the unused slot m_emitters[m_count] [V 0x8c16a7].
void sub_08c1490(Unk_DecalEmitterList* list, StringId32 effect, StringId32 level, BoundFrame* pFrame)
{
    Unk_SpinLockAcquire(&list->m_lock.m_word);

    Unk_DecalEmitter* target;
    U64 count = 0;
    if (list->m_count != 0) {
        Unk_DecalEmitter* best = NULL;
        // Read only once best is set.  The original spills xmm0 here before writing it (abi
        // reports an SSE argument); the only caller, sub_06b8390 (0x6b8eb5), does not set xmm0,
        // so it is an uninitialised register, not a parameter [V].
        __m128 bestDist;
        Unk_DecalEmitter* e = list->m_emitters;
        for (U64 i = 0; i < list->m_count; ++i, ++e) {
            if (e->m_level != level || e->m_effect != effect)
                continue;
            Unk_Vec4 a = pFrame->GetLocatorWs().m_pos;
            Unk_Vec4 b = e->m_frame.GetLocatorWs().m_pos;
            __m128 d = DistSq(b, a);
            if (best == NULL || AllLess(d, bestDist)) {
                bestDist = d;
                best = e;
            }
        }
        count = list->m_count;
        if (best != NULL && !(_mm_cvtss_f32(bestDist) > best->m_radiusSq)) {
            target = best;
            goto attach;
        }
        if (count > kMaxEmitters - 1) {
            sub_08c17e0(list);
            count = list->m_count;
            if (count > kMaxEmitters - 1)
                goto unlock;
        }
    }

    {
        float radiusSq = list->m_radius * list->m_radius;
        target = &list->m_emitters[count];
        target->m_ref = sub_08cffe0(g_16970f0, pFrame, effect, NULL, 0, "", 0);
        if (IsRefAlive(target->m_ref)) {
            target->m_level    = level;
            target->m_frame    = *pFrame;
            target->m_effect   = effect;
            target->m_radiusSq = radiusSq;
            target->m_numUses  = 0;
            ++list->m_count;
        }
    }

attach:
    sub_08cfa30(g_16970f0, &target->m_ref, pFrame);
    ++target->m_numUses;

unlock:
    Unk_SpinLockRelease(&list->m_lock.m_word);
}

// @func 0x008c16e0
// Nearest emitter of (effect, level) to pFrame, without the lock.  *pDistSq receives the
// squared distance (splatted) of each new best; its incoming value is ignored until a first
// match is found.  Returns NULL when nothing matches.
Unk_DecalEmitter* sub_08c16e0(Unk_DecalEmitterList* list, StringId32 effect, StringId32 level,
                              BoundFrame* pFrame, Unk_Vec4* pDistSq)
{
    Unk_DecalEmitter* best = NULL;
    Unk_DecalEmitter* e = list->m_emitters;
    for (U64 i = 0; i < list->m_count; ++i, ++e) {
        if (e->m_level != level || e->m_effect != effect)
            continue;
        Unk_Vec4 a = pFrame->GetLocatorWs().m_pos;
        Unk_Vec4 b = e->m_frame.GetLocatorWs().m_pos;
        __m128 d = DistSq(b, a);
        if (best == NULL || AllLess(d, pDistSq->m)) {
            best = e;
            pDistSq->m = d;
        }
    }
    return best;
}

// @func 0x008c17e0
// Evicts one emitter (caller sub_08c1490 when the list is full): the farthest from camera 0
// whose bounding sphere (position, sqrt(m_radiusSq)) is not visible, or else the farthest
// overall.  Only emitters farther than the farthest invisible one so far are tested for
// visibility.
void sub_08c17e0(Unk_DecalEmitterList* list)
{
    const Unk_RenderCamera* cam = (const Unk_RenderCamera*)sub_0aa82a0(0);
    int farthest = -1;
    int farthestHidden = -1;
    if (list->m_count != 0) {
        __m128 maxDist = _mm_setzero_ps();
        __m128 maxHidden = _mm_setzero_ps();
        Unk_DecalEmitter* e = list->m_emitters;
        for (U64 i = 0; i < list->m_count; ++i, ++e) {
            Unk_Vec4 pos = e->m_frame.GetLocatorWs().m_pos;
            Unk_Vec4 camPos;
            camPos.m = _mm_loadu_ps(cam->m_230.m);
            __m128 d = DistSq(camPos, pos);
            if (AllLess(maxDist, d)) {
                maxDist = d;
                farthest = (int)i;
            }
            if (AllLess(maxHidden, d)) {
                Unk_Vec4 p = e->m_frame.GetLocatorWs().m_pos;
                float r = __builtin_sqrtf(e->m_radiusSq);
                Unk_Vec4f sphere;
                _mm_storeu_ps(sphere.m, p.m);
                sphere.m[3] = r;
                if (!sub_0aaa8a0(cam, &sphere)) {
                    maxHidden = d;
                    farthestHidden = (int)i;
                }
            }
        }
    }
    int victim = farthestHidden >= 0 ? farthestHidden : farthest;
    if (victim >= 0)
        RemoveAt(list, (U64)(I64)victim);
}

// @func 0x008c19f0
// Appends an emitter without the lock and without the radius check.  radiusSq is stored as
// given (sub_08c1490 squares m_radius itself).  Returns the slot, or NULL when the list is
// full; the slot is returned even when the spawn failed (then m_count is unchanged).
Unk_DecalEmitter* sub_08c19f0(Unk_DecalEmitterList* list, StringId32 effect, StringId32 level,
                              BoundFrame* pFrame, float radiusSq)
{
    Unk_DecalEmitter* e = list->m_count < kMaxEmitters ? &list->m_emitters[list->m_count] : NULL;
    if (e != NULL) {
        e->m_ref = sub_08cffe0(g_16970f0, pFrame, effect, NULL, 0, "", 0);
        if (IsRefAlive(e->m_ref)) {
            e->m_level    = level;
            e->m_frame    = *pFrame;
            e->m_effect   = effect;
            e->m_radiusSq = radiusSq;
            e->m_numUses  = 0;
            ++list->m_count;
        }
    }
    return e;
}

// @func 0x008c1ac0
// Kills every emitter's instance and resets the entries; m_count becomes 0.
void sub_08c1ac0(Unk_DecalEmitterList* list)
{
    Unk_SpinLockAcquire(&list->m_lock.m_word);
    Unk_DecalEmitter* e = list->m_emitters;
    for (U64 i = 0; i < list->m_count; ++i, ++e) {
        sub_08ce0a0(g_16970f0, &e->m_ref, false);
        e->m_level = 0;
        U8 storage[sizeof(BoundFrame)] __attribute__((aligned(16)));
        BoundFrame* tmp = (BoundFrame*)storage;
        sub_0a7b8e0(tmp);   // second BoundFrame constructor (esi = 0, unread)
        e->m_frame    = *tmp;
        e->m_effect   = 0;
        e->m_radiusSq = 0.0f;
        e->m_numUses  = 0;
    }
    list->m_count = 0;
    Unk_SpinLockRelease(&list->m_lock.m_word);
}

// @func 0x008c1bc0
// Dev menu: bool 'Draw Decal Emitters' (m_draw) and float 'Decal Emitter Radius' (m_radius,
// range 0.1..10, steps 0.1 / 1.0).
void sub_08c1bc0(Unk_DecalEmitterList* list, Unk_DMenu* menu)
{
    Unk_DMenuItem* it = (Unk_DMenuItem*)::operator new(0xa0);
    sub_0a29830(it, "Draw Decal Emitters", &list->m_draw);
    sub_0a2dcc0(menu, it);

    it = (Unk_DMenuItem*)::operator new(0xc8);
    Unk_DMenuFloatPair range = { 0.1f, 10.0f };
    Unk_DMenuFloatPair steps = { 0.1f, 1.0f };
    sub_0a2ba30(it, "Decal Emitter Radius", &list->m_radius, &range, &steps);
    sub_0a2dcc0(menu, it);
}

// @func 0x008c1c60 sym=_GLOBAL__sub_I_tu_0912.cpp
// Static initialiser (init_array slot 0x15550e8): the constructor above, inlined.
Unk_DecalEmitterList g_1694c60;
