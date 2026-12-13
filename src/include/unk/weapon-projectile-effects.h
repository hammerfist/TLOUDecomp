#pragma once
// Not original. Local support for the projectile TUs (gp6).
// Offsets [V] from callers, external prototypes and field roles [I].
#include <stddef.h>
#include "unk/assert.h"
#include "unk/process.h"
#include "unk/ndlib-util.h"
#include "unk/memory.h"
#include "unk/simd-vec.h"
#include "unk/bound-frame.h"
#include "unk/game-object.h"
#include "unk/game-player.h"
#include "unk/game-weapon.h"
#include "unk/camera.h"
#include "unk/render.h"

void* operator new(size_t);
void operator delete(void*) noexcept;
inline void* operator new(size_t, void* p) noexcept { return p; }

extern U8 g_15dee08[], g_15761d0[];
void* sub_0bc4cb0(U32, bool);
void sub_0c84610(I32);
void sub_0c84640(const char*, ...);

namespace Unk_Projectile {
template<class T> inline T& at(void* p, size_t offset)
{
    return *(T*)((U8*)p + offset);
}
inline Unk_ProcessHandle handle(Process* p)
{
    return {p ? p->m_pHandle : nullptr, p ? p->field_8c : 0, 0};
}
inline Process* resolve(Unk_ProcessHandle h)
{
    return Unk_ProcessFromHandle(h.m_pRec, h.m_id);
}
inline bool live(Unk_ProcessHandle h)
{
    return h.m_pRec && h.m_id && h.m_pRec->m_pProcess &&
           h.m_pRec->m_pProcess->field_8c == h.m_id;
}
inline void touch(Process* p)
{
    if (g_177157b | g_177157c)
        CheckProcessAccessConflict(p);
    if (g_177157d)
        RecordProcessAccess(p, "", 0, "");
    _mm_lfence();
    p->field_46 = 1;
    _mm_sfence();
}
}

class Character;
Character* GetPlayer(I32 index);

#include "unk/game-explosion.h"
#include "unk/sfx-process.h"
#include "unk/ndphys.h"
Process* sub_049c950(Process*);
Process* sub_06778e0(Process*);
void sub_091dd60(void*, U32);
void sub_07deaa0(NdGameObject*, const Unk_Vec4*);
void* sub_07e05f0(Process*);
void* sub_07e27b0(NdGameObject*);
I32 sub_07e00e0(Process*, U32);
void* sub_0bc4c30(U32);
U8 sub_0062a50();
U8 sub_0062b00(U32);
bool sub_0930960(const Unk_Vec4*);
void sub_0becb40(void**, void*);
namespace Unk_Projectile {
template<class T> inline const T& at(const void* p, size_t offset)
{
    return *(const T*)((const U8*)p + offset);
}
template<class R, class... A> inline R slot(void* p, size_t offset, A... args)
{
    return ((R(*)(void*, A...))(*(void***)p)[offset/8])(p, args...);
}
inline float length(__m128 v)
{
    return UnkV_SafeSqrt(UnkV_Dot3(v, v))[0];
}
inline float clamp(float x)
{
    return _mm_cvtss_f32(_mm_min_ss(_mm_max_ss(_mm_set_ss(x), _mm_setzero_ps()), _mm_set_ss(1)));
}
inline void sound(Process* p, U32 soundId, U32 attachId)
{
    alignas(16) U8 storage[sizeof(Unk_SfxSpawnInfo)];
    auto info = (Unk_SfxSpawnInfo*)storage;
    sub_0702e10(info, soundId, handle(p), 0, attachId, 3);
    sub_0a80bb0(info, nullptr);
}
inline bool valid(const Unk_ParticleRef& ref)
{
    return ref.m_p && ref.m_gen && *(U32**)ref.m_p && **(U32**)ref.m_p == ref.m_gen;
}
}
