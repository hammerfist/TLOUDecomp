// Reconstruction of TU 264 (0x237de0..0x237fa5, 7 functions) by o55-weap-1.
// No source-path string; the TU sits between ai/reaction/hit-reaction.cpp (TU 263) and
// ai/requests/requests.cpp (TU 265), next to death-hint-mgr.cpp (TU 262).  Class name from the
// type record "DeathHint" (parent "NdLocatableObject", registered by 0x237f30) and the curated
// names of the factory and destructors.
//
// DeathHint (vtable 0x14967a0, 0x160 bytes): a locatable process that reads two spawn
// parameters (0xf8f32d4e as a 32-bit value, 0xe8f7c14 as a float, both defaulting to 0), registers
// with the death-hint manager and unregisters on kill.  Parameter roles UNRESOLVED.  0x237e30 is
// an unreferenced out-of-line copy of the constructor.  The class is a file-local overlay: no
// other reconstructed TU uses it.
#include <stddef.h>
#include <stdint.h>

#include "unk/process.h"       // Process, Unk_ProcessSpawnInfo, sub_0beb8e0, __cxa_atexit
#include "unk/ndlib-util.h"    // Unk_TypeRecord
#include "unk/game-object.h"   // NdLocatableObject
#include "unk/game-ai.h"       // sub_02356e0, sub_0235750

void* operator new(size_t size);
void  operator delete(void* p) noexcept;
inline void* operator new(size_t, void* p) noexcept { return p; }

class DeathHint : public NdLocatableObject
{
public:
    DeathHint() : field_13c(0), field_140(0.0f) {}
    virtual ~DeathHint();
    virtual I32 vf_60(Unk_ProcessSpawnInfo* pInfo);
    virtual void vf_158();

    static void* TypeFactory(void* pParams, void* pMem);

    U32   field_13c;           // +0x13c [V] spawn parameter 0xf8f32d4e
    float field_140;           // +0x140 [V] spawn parameter 0xe8f7c14
    U8    pad_144[0x1c];
};   // 0x160 [V 0x237dee]

// Spawn-info getters with a default (slots +0x18 float, +0x20 32-bit; bodies in TU 61 return
// *pDef).  [V 0x57580 / 0x57590]
static inline U32 Unk_SpawnGetU32(Unk_ProcessSpawnInfo* p, StringId32 key, const U32* pDef)
{
    typedef U32 (*Fn)(Unk_ProcessSpawnInfo*, StringId32, const U32*);
    return (*(Fn*)(*(uint8_t**)p + 0x20))(p, key, pDef);
}
static inline float Unk_SpawnGetFloat(Unk_ProcessSpawnInfo* p, StringId32 key, const float* pDef)
{
    typedef float (*Fn)(Unk_ProcessSpawnInfo*, StringId32, const float*);
    return (*(Fn*)(*(uint8_t**)p + 0x18))(p, key, pDef);
}

// @func 0x00237de0 sym=_ZN9DeathHint11TypeFactoryEPvS0_
void* DeathHint::TypeFactory(void*, void* pMem)
{
    if (pMem == NULL)
        pMem = operator new(0x160);
    new (pMem) DeathHint();
    return pMem;
}

// @func 0x00237e30
// Out-of-line constructor body (no references).
void sub_0237e30(DeathHint* p)
{
    new (p) DeathHint();
}

// @func 0x00237e60 sym=_ZN9DeathHintD2Ev
DeathHint::~DeathHint()
{
}

// @func 0x00237e70 sym=_ZN9DeathHintD0Ev
// (deleting destructor)

// @func 0x00237e90 sym=_ZN9DeathHint5vf_60EP20Unk_ProcessSpawnInfo
// Init: read the parameters, register, then the base init; returns 0 (the base result is dropped).
I32 DeathHint::vf_60(Unk_ProcessSpawnInfo* pInfo)
{
    // Q14: the default sits in an object, which takes the 8-aligned slot the original uses.
    struct { U32 m_value; } defU = { 0 };
    field_13c = Unk_SpawnGetU32(pInfo, 0xf8f32d4e, &defU.m_value);
    float defF = 0.0f;
    field_140 = Unk_SpawnGetFloat(pInfo, 0x0e8f7c14, &defF);
    sub_02356e0(this);
    NdLocatableObject::vf_60(pInfo);
    return 0;
}

// @func 0x00237f10 sym=_ZN9DeathHint6vf_158Ev
// OnKillProcess: unregister, then the Process handler.
void DeathHint::vf_158()
{
    sub_0235750(this);
    Process::vf_158();
}

extern Unk_TypeRecord g_15873f0;   // DeathHint type record

static void RegisterTypes()
{
    StringId32 id = StringToStringId("DeathHint", true);
    sub_0beb8e0(&g_15873f0, (void*)"DeathHint", id, (Unk_TypeCreateFn)DeathHint::TypeFactory, 0x10000,
                StringToStringId("NdLocatableObject", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_15873f0, g_1520448);
}

// @func 0x00237f30 sym=_GLOBAL__sub_I_tu_0264.cpp
// Static initialiser: the DeathHint type record (field60 0x10000 as passed by the image).
static struct Unk_Init264 { Unk_Init264() { RegisterTypes(); } } s_init264;
