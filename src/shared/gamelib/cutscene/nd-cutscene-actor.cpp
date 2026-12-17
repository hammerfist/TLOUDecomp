// shared/src/gamelib/cutscene/nd-cutscene-actor.cpp (TU 751, 0x759be0..0x75a175, 16 functions).
// Reconstruction by claude-opus.  Path from the assert strings.
//
// NdCutsceneActor: an NdDrawableObject (vtable 0x14da9a0, 0x400 bytes, process heap 0x28000)
// spawned for a cutscene.  Its Init reads an actor description from spawn-info field_28 (+0x08
// the art/look record, +0x00 / look +0x14 the user id), names the process after the look and
// builds a composite body; actors of kind 0xcde4b742 get a cloth body built from the
// script-defined set 0x8e44e12c instead.
//
// Names with image evidence: NdCutsceneActor (type record), SetupAttachSystem (assert
// function name, expression 'GetAnimControl()').  Everything else is sub_/vf_/INFERRED.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"
#include "unk/ndlib-util.h"
#include "unk/script.h"
#include "unk/game-object.h"
#include "unk/anim-layer.h"     // Unk_AttachSystem, sub_0a04ea0 (attach-system.cpp)

void* operator new(size_t size);
void  operator delete(void* p) noexcept;
inline void* operator new(size_t, void* p) noexcept { return p; }

#define ND_CUTSCENE_ACTOR_FILE \
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/cutscene/nd-cutscene-actor.cpp"

// ---- callees outside this TU (roles INFERRED from the call sites) ----
void  sub_0a6ef30(Process* p, const char* name);     // process-tree.cpp: set the debug name
void  sub_07e0830(Process* pObj, U32 a);             // nd-game-object.cpp (TU 818)
void* sub_07dcc00(NdGameObject* p);                  // nd-game-object.cpp: anim control (field_150)
void* sub_07e05f0(NdGameObject* p);                  // nd-game-object.cpp (TU 818)
void  FindClothPrototypes(NdGameObject* pObj, Unk_CompositeBodyDesc* pDesc);   // TU 818
// Composite body (gamelib/ndphys, TUs 1150-1200):
void  sub_091c500(void* pBody, U32 a);
void  sub_091dc40(void* pBody, StringId32 id);
void  sub_091dd60(void* pBody, U32 a);
void  sub_091deb0(void* pBody, U32 a);
void  sub_091e040(void* pBody, U32 a);
void  sub_091e0f0(void* pBody, U32 a);

static const StringId32 kClothActorKind = 0xcde4b742;
static const I32 kErrNoActorInfo = 0xcf10002;

// Actor description (spawn-info field_28).  Layout [V] for the fields read here.
struct Unk_CutsceneActorLook
{
    const char* m_name;          // +0x00 debug name of the process
    U64         field_08;
    StringId32  m_userId;        // +0x10
    StringId32  m_defUserId;     // +0x14 used when the actor has none
};
struct Unk_CutsceneActorInfo
{
    StringId32             m_userId;   // +0x00 0: take the look's
    StringId32             m_kind;     // +0x04 0xcde4b742: cloth actor
    const Unk_CutsceneActorLook* m_pLook;   // +0x08
};

class NdCutsceneActor : public NdDrawableObject
{
public:
    NdCutsceneActor();
    virtual ~NdCutsceneActor();                                  // +0x000 D1 0x75a0a0, +0x008 D0 0x75a0b0
    virtual void vf_10(I64 delta, uintptr_t lo, uintptr_t hi);   // +0x010 0x75a050
    virtual I32  vf_60(Unk_ProcessSpawnInfo* pInfo);             // +0x060 0x759cf0
    virtual void vf_158();                                       // +0x158 0x759fb0
    virtual U32  vf_260();                                       // +0x260 0x75a0d0
    virtual U32  vf_278();                                       // +0x278 0x75a030
    virtual void vf_378(U64 a1);                                 // +0x378 0x759fc0 SetupAttachSystem
    virtual U32  vf_398();                                       // +0x398 0x75a0e0
    virtual U32  vf_468();                                       // +0x468 0x75a0f0

    void sub_0759e40();

    const Unk_CutsceneActorInfo* m_pInfo;   // +0x3e0 not set by the constructor
    const Unk_CutsceneActorLook* m_pLook;   // +0x3e8
    StringId32                   m_userId;  // +0x3f0
    U32                          pad_3f4;
    U64                          pad_3f8;
};

Unk_TypeRecord g_163a648;   // type record "NdCutsceneActor"

// Default composite-body description, as built on the stack by both callers (bytes
// +0x3c..+0x3f are left as they are).
static inline void Unk_InitDesc(Unk_CompositeBodyDesc* d)
{
    // UNRESOLVED: the original zeroes +0x00..+0x3b with two overlapping 32-byte stores
    // (field-wise zeroing merged by the original compiler [I]); stock clang 3.8.1 keeps
    // separate stores.
    d->m_pOwner = NULL;
    d->field_08 = 0;
    d->field_10 = 0;
    d->m_count = 0;
    d->m_pPhysFxSet = NULL;
    d->m_pCloths = NULL;
    d->m_pClothInst = NULL;
    d->field_30 = 0;
    d->field_34 = 0;
    d->m_numCloths = 0;
    d->m_pSrcA = NULL;
    d->m_pSrcB = NULL;
    d->field_50 = 1.0f;
    d->field_54 = -1.0f;
    d->field_58 = 0;  d->field_59 = 1;  d->field_5a = 0;  d->field_5b = 1;  d->field_5c = 0;
    d->field_60 = _mm_setzero_ps();
    d->field_70 = 1;
    d->field_74 = 0;
    d->field_78 = 0;
}

// @func 0x00759be0 sym=_ZL23NdCutsceneActor_FactoryPvS_
// Name: DB 'NdCutsceneActor::$TypeFactory' [string-evidence: type record].
static void* NdCutsceneActor_Factory(void* a, void* b)
{
    (void)a;
    if (b == NULL)
        b = operator new(sizeof(NdCutsceneActor));
    return new (b) NdCutsceneActor();
}

// @func 0x00759c30
// INFERRED: checked downcast to NdCutsceneActor.
NdCutsceneActor* sub_0759c30(Process* p)
{
    if (p == NULL)
        return NULL;
    // Q14: Spell out the type check to match the return sequence.
    if (Unk_TypeRecordIsA(p->field_38, &g_163a648))
        return (NdCutsceneActor*)p;
    return NULL;
}

// @func 0x00759c70
// INFERRED: const overload of sub_0759c30.
const NdCutsceneActor* sub_0759c70(const Process* p)
{
    if (p == NULL)
        return NULL;
    // Q14: Spell out the type check to match the return sequence.
    if (Unk_TypeRecordIsA(p->field_38, &g_163a648))
        return (const NdCutsceneActor*)p;
    return NULL;
}

// @func 0x00759cb0
NdCutsceneActor::NdCutsceneActor()
{
    m_pLook = NULL;
    m_userId = 0;
}

// @func 0x00759cf0
// Init.
I32 NdCutsceneActor::vf_60(Unk_ProcessSpawnInfo* pInfo)
{
    const Unk_CutsceneActorInfo* pActor = (const Unk_CutsceneActorInfo*)pInfo->field_28;
    m_pInfo = pActor;
    if (!pActor)
        return kErrNoActorInfo;
    m_pLook = pActor->m_pLook;
    if (!m_pLook)
        return kErrNoActorInfo;
    const StringId32* pUserId = pActor->m_userId ? &pActor->m_userId : &m_pLook->m_defUserId;
    m_userId = *pUserId;

    const I32 result = NdDrawableObject::vf_60(pInfo);
    if (result > 0)
        return result;

    sub_0a6ef30(this, m_pLook->m_name);
    sub_0a802f0(this, m_pLook->m_userId);
    m_flags &= ~0x20000u;
    if (m_pInfo->m_kind == kClothActorKind) {
        sub_0759e40();
    } else {
        Unk_CompositeBodyDesc desc;
        Unk_InitDesc(&desc);
        desc.field_10 = 8;
        vf_380((U64)&desc);
        if (field_210)
            sub_091deb0(field_210, 9);
    }
    sub_07e0830(this, 3);
    return 0;
}

// @func 0x00759e40
// Cloth actor: composite body from the script-defined set 0x8e44e12c, every cloth instance
// set to the script value 0xb742b1a7, then the body is configured.
void NdCutsceneActor::sub_0759e40()
{
    const void* pSet = LookupPointer(0x8e44e12c);
    if (!pSet)
        return;
    Unk_CompositeBodyDesc desc;
    Unk_InitDesc(&desc);
    desc.m_pOwner = this;
    desc.m_count = *(const U32*)pSet;
    desc.field_10 = 2;
    typedef void* (*Fn)(NdGameObject*);
    desc.m_pPhysFxSet = ((Fn)(*(void***)this)[0x3a8 / 8])(this);   // slot +0x3a8 declared void [UNRESOLVED]
    desc.m_pSrcA = (void*)pSet;
    FindClothPrototypes(this, &desc);
    if (desc.m_numCloths) {
        void* pInst = LookupPointerOrDefault(0xb742b1a7, NULL);
        for (U64 i = 0; i < desc.m_numCloths; i++)
            desc.m_pClothInst[i] = pInst;
    }
    vf_380((U64)&desc);
    void* pBody = field_210;
    if (!pBody)
        return;
    sub_091dc40(pBody, kClothActorKind);
    sub_091dd60(pBody, 5);
    sub_091e040(pBody, 0xd);
    sub_091e0f0(pBody, 1);
    sub_091c500(pBody, 2);
    if (*(U32*)((U8*)pBody + 0x2c))
        *((U8*)**(void***)((U8*)pBody + 0x78) + 0xac) = 1;
}

// @func 0x00759fb0
void NdCutsceneActor::vf_158()
{
    NdDrawableObject::vf_158();
}

// @func 0x00759fc0
// Name: SetupAttachSystem [string-evidence: assert function name].
void NdCutsceneActor::vf_378(U64 a1)
{
    (void)a1;
    RECON_ASSERT(sub_07dcc00(this), "GetAnimControl()", ND_CUTSCENE_ACTOR_FILE, "SetupAttachSystem", 0x58);
    sub_0a04ea0((Unk_AttachSystem*)sub_07e05f0(this), m_pInfo->m_kind, 0);
}

// @func 0x0075a030
U32 NdCutsceneActor::vf_278()
{
    return m_pInfo->m_kind == kClothActorKind ? 0xde7baff5 : 0;
}

// @func 0x0075a050
void NdCutsceneActor::vf_10(I64 delta, uintptr_t lo, uintptr_t hi)
{
    NdDrawableObject::vf_10(delta, lo, hi);
    char* p = (char*)m_pLook;
    if (p < (char*)hi && p >= (char*)lo && p)
        m_pLook = (const Unk_CutsceneActorLook*)(p + delta);
}

// @func 0x0075a0b0 sym=_ZN15NdCutsceneActorD0Ev

// @func 0x0075a0a0 sym=_ZN15NdCutsceneActorD1Ev
NdCutsceneActor::~NdCutsceneActor()
{
}

// @func 0x0075a0d0
U32 NdCutsceneActor::vf_260()
{
    return m_userId;
}

// @func 0x0075a0e0
U32 NdCutsceneActor::vf_398()
{
    return 0;
}

// @func 0x0075a0f0
U32 NdCutsceneActor::vf_468()
{
    return 0;
}

// @func 0x0075a100 sym=_GLOBAL__sub_I_nd_cutscene_actor.cpp
// Static initialiser: type "NdCutsceneActor" (parent NdDrawableObject, 0x28000).
static void RegisterTypes()
{
    static const char kName[] = "NdCutsceneActor";
    StringId32 id = StringToStringId(kName, true);
    sub_0beb8e0(&g_163a648, (void*)kName, id, NdCutsceneActor_Factory, 0x28000,
                StringToStringId("NdDrawableObject", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_163a648, g_1520448);
}
static struct Unk_Init751 { Unk_Init751() { RegisterTypes(); } } s_init751;
