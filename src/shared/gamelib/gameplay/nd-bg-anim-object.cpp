// nd-bg-anim-object.cpp
//
// TU 820, 16 functions, 0x007ed340 .. 0x007eda36.
// Original path (assert file string of the TU):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/nd-bg-anim-object.cpp
//
// What it is: NdBgAnimObject, an NdSimpleObject that drives background entries: every
// frame it maps the joints of the registered bg entries whose mapping tag equals its
// "AttachedFGTagName" (spawn key 0xec3a4b3a) to joints of its own skeleton and queues the
// mapping for an async job (g_1646610).
//
// Names with image evidence: NdBgAnimObject, NdBgAnimObject::Active (static initialiser
// 0x7ed990), PostAnimBlending_Async, m_numMappings, kMaxNumMappings (assert text in
// 0x7ed5b0).  Everything else is sub_/INFERRED.  Class declarations:
// src/include/unk/game-object.h.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"
#include "unk/ndlib-util.h"
#include "unk/bound-frame.h"
#include "unk/game-object.h"

// 0x9f5120 (tu_1111), as declared in unk/anim-layer.h.
class AnimLayer;
void sub_09f5120(AnimLayer* pLayer, float target, float time, uint8_t mode);

void* operator new(size_t size);
inline void* operator new(size_t, void* p) noexcept { return p; }

// ---- callees outside this TU (roles INFERRED) ----
void  sub_0a7f2f0(Process* p, const char* fmt, ...);   // process.cpp: formatted process error
void* sub_07dea90(Process* pObj);                       // TU 818: anim/skeleton data of the object
I32   sub_09c78a0(void* pSkel, StringId32 id);          // joint index, -1 when missing (returns I16)
I32   sub_09d7600(U32 a);
void  sub_09f8ad0(U64 a1, I32 a2);
void* sub_09f9460(U64 a1, StringId32 layer, I32 a3, I32 a4);
void* sub_09f9d20(void* pAnimControl, StringId32 layer);
void  sub_09e1050(void* pLayer, StringId32 anim, const void* pParams);

// Registered bg entries (reader-locked list) [V layout].
struct Unk_BgEntryList
{
    U8*          m_entries[48];   // +0x000
    U32          m_count;         // +0x180
    U32          pad_184[3];
    volatile I64 m_lock;          // +0x190 reader count; top bit = writer
};
extern Unk_BgEntryList g_179fe00;

// Reader lock around one read (INFERRED helper, inlined in the original).
static inline void Unk_ReadLock(volatile I64* p)
{
    for (;;) {
        const I64 v = *p & 0x7fffffffffffffffLL;
        if (__sync_val_compare_and_swap(p, v, v + 1) == v)
            break;
    }
    __builtin_ia32_lfence();
}
static inline void Unk_ReadUnlock(volatile I64* p)
{
    __builtin_ia32_sfence();
    __sync_fetch_and_sub(p, 1);
}

static const char kFile[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/nd-bg-anim-object.cpp";

Unk_TypeRecord  g_1646568;
Unk_StateRecord g_1647210;
U32             g_1646600;
Unk_BgAnimJob   g_1646610[64];

// @func 0x007ed340 sym=_ZL22NdBgAnimObject_FactoryPvS_
// Name: DB 'NdBgAnimObject::$TypeFactory' [string-evidence: type record].
static void* NdBgAnimObject_Factory(void* a, void* b)
{
    (void)a;
    if (b == NULL)
        b = operator new(sizeof(NdBgAnimObject));
    return new (b) NdBgAnimObject();
}

// @func 0x007ed3a0
// Init: tag id from spawn key 0xec3a4b3a (error 0xcf10000 without it), clear the
// mapping tables, move under the process manager's "PlatformTree".
I32 NdBgAnimObject::vf_60(Unk_ProcessSpawnInfo* pInfo)
{
    I32 rc = NdSimpleObject::vf_60(pInfo);
    if (rc > 0)
        return rc;
    I32 def = 0;
    typedef StringId32 (*Fn)(Unk_ProcessSpawnInfo*, StringId32, const I32*);
    field_40c = ((Fn)(*(void***)pInfo)[4])(pInfo, 0xec3a4b3a, &def);
    if (field_40c == 0) {
        sub_0a7f2f0(this, "No property AttachedFGTagName found");
        return 0xcf10000;
    }
    m_numMappings = 0;
    for (I32 i = 0; i < kMaxNumMappings; i++) {
        field_418[i] = NULL;
        field_1b88[i] = NULL;
        field_2b28[i] = -1;
        field_13b8[i] = 0;
        field_32f8[i] = -1;
    }
    ChangeParentProcess(g_1769bb0.field_b8);
    return rc;
}

// @func 0x007ed480
U32 NdBgAnimObject::vf_5d8(U64 a1)
{
    void* ac = sub_07dcc00(this);
    sub_09d7600(*(const U32*)(*(U8**)(*(U8**)((U8*)ac + 0x18) + 0x18) + 0x50));   // result unused
    sub_09f8ad0(a1, 1);
    sub_09f5120((AnimLayer*)(sub_09f9460(a1, 0x7339d08c, 1, 0)), 1.0f, 0.0f, 1);
    return 0;
}

// @func 0x007ed4f0
// Second init step: start animation 0x41c84248 on the base layer, then NdSimpleObject's.
I32 NdBgAnimObject::vf_68(Unk_ProcessSpawnInfo* pInfo)
{
    if (void* ac = sub_07dcc00(this)) {
        if (void* layer = sub_09f9d20(ac, 0x7339d08c)) {
            // Start parameters (0x90 bytes); member meanings UNRESOLVED, offsets [V].
            struct {
                U8 mode; U8 pad1[3]; float f4[4]; U32 f14; U16 f18; U8 f1a; U8 pad1b[5];
                BoundFrame frame; U32 f80; float fade; U16 f88;
            } params;
            params.mode = 2;
            params.f4[0] = 0.0f;
            params.f4[1] = 0.0f;
            params.f4[2] = 1.0f;
            params.f4[3] = 1.0f;
            params.f1a = 0;
            params.f18 = 0;
            params.f14 = 0;
            params.f80 = 0;
            params.fade = 0.3f;
            params.f88 = 2;
            sub_09e1050(layer, 0x41c84248, &params);
        }
    }
    return NdSimpleObject::vf_68(pInfo);
}

// @func 0x007ed5b0
// PostAnimBlending_Async [N: assert function name]: rebuild the joint mappings when an
// attached entry changed (or none is mapped), then queue them for the async job.
// UNRESOLVED: declared U64; the original returns nothing meaningful.
void NdBgAnimObject::vf_348()
{
    NdGameObject::vf_348();
    U8* anim = (U8*)sub_07dea90(this);
    const I64 n = m_numMappings;
    bool changed = false;
    if (n > 0) {
        U32 diff = 0;
        for (I64 i = 0; i < n; i++)
            diff |= field_13b8[i] ^ *(const U32*)((const U8*)field_418[i] + 0x100);
        changed = diff != 0;
    }
    if (changed || n == 0) {
        m_numMappings = 0;
        for (U64 i = 0;; i++) {
            Unk_ReadLock(&g_179fe00.m_lock);
            const U32 count = g_179fe00.m_count;
            Unk_ReadUnlock(&g_179fe00.m_lock);
            if (i >= count)
                break;
            Unk_ReadLock(&g_179fe00.m_lock);
            U8* e = g_179fe00.m_entries[i];
            Unk_ReadUnlock(&g_179fe00.m_lock);
            if (!*(void**)(e + 0x130) || !*(void**)(e + 0x138) || !*(void**)(e + 0x140) ||
                !*(U32*)(e + 0x128))
                continue;
            for (U64 j = 0; j < *(U32*)(e + 0x128); j++) {
                const U8* m = *(U8**)(e + 0x130) + j * 0x18;
                if (*(const U32*)(m + 0xc) != field_40c)
                    continue;
                field_32f8[m_numMappings] = (I32)j;
                field_418[m_numMappings] = e;
                field_13b8[m_numMappings] = *(U32*)(e + 0x100);
                field_1b88[m_numMappings] = m;
                field_2b28[m_numMappings] = (I16)sub_09c78a0(anim, *(const U32*)(m + 0x10));
                if (field_2b28[m_numMappings] >= 0) {
                    if (++m_numMappings >= kMaxNumMappings)
                        RECON_ASSERT_FAIL("m_numMappings < kMaxNumMappings", kFile,
                                          "PostAnimBlending_Async", "", 0x96);
                }
            }
        }
    }
    if (g_1646600 >= 0x40) {
        sub_0a7f2f0(this, "NdBgAnimObject: exceeded the max attached bg-entries count\n");
        return;
    }
    Unk_BgAnimJob& job = g_1646610[g_1646600++];
    job.m_count = m_numMappings;
    job.m_pMapIdx = field_32f8;
    job.m_pEntries = field_418;
    job.m_pSkel = *(void**)(anim + 0x38);
    job.m_pJointIdx = field_2b28;
    job.m_pMappings = field_1b88;
}

// @func 0x007ed8b0
Unk_ProcessStateObj* NdBgAnimObject::Active::StateFactory(const Unk_StateRecord* pRecord, void* pMem)
{
    (void)pMem;
    Active* s = new Active;
    s->m_pRecord = pRecord;
    return s;
}

// @func 0x007ed8e0
void NdBgAnimObject::vf_58()
{
    sub_0a802a0(this, &g_1647210);
}

// @func 0x007ed8f0
// INFERRED: start of a frame: empty the job list.
void sub_07ed8f0()
{
    g_1646600 = 0;
}

// @func 0x007ed900
// INFERRED: empty function (no references found).
void sub_07ed900()
{
}

// @func 0x007ed910
// INFERRED: empty function (no references found).
void sub_07ed910()
{
}

// @func 0x007ed920
// INFERRED: empty function (no references found).
void sub_07ed920()
{
}

// @func 0x007ed930
// @func 0x007ed940 sym=_ZN14NdBgAnimObjectD0Ev
NdBgAnimObject::~NdBgAnimObject()
{
}

// @func 0x007ed960
// @func 0x007ed970 sym=_ZN14NdBgAnimObject6ActiveD0Ev
NdBgAnimObject::Active::~Active()
{
}

// @func 0x007ed990 sym=_GLOBAL__sub_I_nd_bg_anim_object.cpp
// Static initialiser: type "NdBgAnimObject" (parent NdSimpleObject, 0x10000), state
// "Active" (priority 6).
static void RegisterTypes()
{
    static const char kName[] = "NdBgAnimObject";
    const StringId32 id = StringToStringId(kName, true);
    sub_0beb8e0(&g_1646568, (void*)kName, id, NdBgAnimObject_Factory, 0x10000,
                StringToStringId("NdSimpleObject", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_1646568, g_1520448);
    sub_001b9a0(&g_1647210, kName, "Active", NdBgAnimObject::Active::StateFactory,
                StringToStringId("Active", true), 6);
}
static struct Unk_Init820 { Unk_Init820() { RegisterTypes(); } } s_init820;
