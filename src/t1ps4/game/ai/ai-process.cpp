// t1ps4/src/game/ai/ai-process.cpp (TU 93, 0x8aa40..0x8bae4, 18 functions).
// Path from the assert file string in cbLogInAnimActors (0x8b879).  Reconstructed by o55-gaip-1.
//
// Two things live here:
//  * AiProcess (type record g_156f5f8: "AiProcess", parent "Process", vtable vt_147d430,
//    0xe0 bytes).  sub_008aaa0 (called by GameLoopUpdate) spawns it under the process tree
//    g_1769bb0.field_d8 ("AiTree") whenever the handle g_156f5e8 no longer resolves.  Its
//    update (ProcessUpdate, slot +0x90) drives two NPC-manager updates and an empty TU 907 hook.
//  * A script observer (vtable vt_147d3e0, the static object at 0x156f5b8, registered by
//    sub_008aa50 from GameInitInternal).  Slot +0x28 reacts to DC module ids: some modules make
//    every anim actor log in again (cbLogInAnimActors over the module's symbols of type
//    0x1c0746f3) and refresh the anim slots of g_172ad80; others re-run per-NPC updates.  Slot
//    +0x30 relocates a controller of every NPC.  Roles of the module ids and callees are
//    UNRESOLVED; the observer class name is UNRESOLVED (file-local copy of the observer base, as
//    every other observer user keeps it).
//
// sub_008ab50 is not in a vtable: a per-frame function called from tasks (0x6490e0).
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"       // Process, Unk_SpawnInfo_14ed1f0, sub_0a80bb0, sub_0a71ca0, sub_0beb8e0
#include "unk/ndlib-util.h"    // Unk_TypeRecord
#include "unk/ailib.h"         // Unk_AiProcessHandle
#include "unk/game-ai.h"       // Unk_NpcManagerAccess*, sub_00c9250, GetPlayer, g_151a138, ...
#include "unk/anim-layer.h"    // Unk_AnimData, Unk_AnimSlotMask, sub_09ffcc0, g_172ad80
#include "unk/nav.h"           // sub_0896670, g_167b580
#include "unk/script.h"        // sub_0bba720, sub_0bbf910

void* operator new(size_t size);
inline void* operator new(size_t, void* p) noexcept { return p; }

#define AI_PROCESS_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/ai-process.cpp"

#define UNK_VCALL(R, obj, off, ...) \
    ((R(*)(void*, ##__VA_ARGS__))((*(void***)(obj))[(off) / 8]))
#define UNK_AT(T, p, off) (*(T*)((U8*)(p) + (off)))

// ---------------------------------------------------------------------------
// Script observer base (script-manager.cpp, TU 1372); the same copy as anim-overlay.cpp's.
// Slots 2..4 are the base defaults 0x2de60, 0x17f00, 0x2de70 (other TUs).
// ---------------------------------------------------------------------------
struct Unk_ScriptObserverArg
{
    uint32_t m_value;
    Unk_ScriptObserverArg() {}
    Unk_ScriptObserverArg(const Unk_ScriptObserverArg& o) : m_value(o.m_value) {}
};
class Unk_ScriptObserver
{
public:
    Unk_ScriptObserver(const char* file, uint32_t line, const char*, uint32_t key)
        : m_next(NULL), m_prev(NULL), m_key(key), m_file(file), m_line(line) {}
    virtual ~Unk_ScriptObserver() {}
    virtual void vf_10(uint32_t a, uint32_t b, uint32_t key, uint64_t d, uint64_t e,
                       Unk_ScriptObserverArg arg);
    virtual void vf_18(uint32_t a, uint32_t b, uint32_t key, uint64_t d, uint64_t e, uint64_t f,
                       uint64_t g, Unk_ScriptObserverArg arg);
    virtual void vf_20(uint32_t a, uint32_t b, uint32_t key, uint64_t d, Unk_ScriptObserverArg arg);
    virtual void vf_28(uint32_t a, Unk_ScriptObserverArg arg);
    virtual void vf_30(uint32_t a, Unk_ScriptObserverArg arg, I64 delta, uintptr_t lo, uintptr_t hi);
    virtual void vf_38(uint32_t a, Unk_ScriptObserverArg arg);

    Unk_ScriptObserver* m_next;    // +0x08
    Unk_ScriptObserver* m_prev;    // +0x10
    uint32_t            m_key;     // +0x18
    const char*         m_file;    // +0x20
    uint32_t            m_line;    // +0x28
};

// The AI observer: vtable vt_147d3e0 (8 slots: 0x8aa40, 0x8abe0, 0x2de60, 0x17f00, 0x2de70,
// 0x8abf0, 0x8b6e0, 0x8b7c0).  0x30 bytes, statically initialised (key 0, file "", line 0).
class Unk_AiScriptObserver : public Unk_ScriptObserver
{
public:
    Unk_AiScriptObserver() : Unk_ScriptObserver("", 0, "", 0) {}
    virtual ~Unk_AiScriptObserver();
    virtual void vf_28(uint32_t a, Unk_ScriptObserverArg arg);
    virtual void vf_30(uint32_t a, Unk_ScriptObserverArg arg, I64 delta, uintptr_t lo, uintptr_t hi);
    virtual void vf_38(uint32_t a, Unk_ScriptObserverArg arg);
};

// ---------------------------------------------------------------------------
// AiProcess: no members beyond Process are touched; the factory allocates 0xe0 bytes.
// ---------------------------------------------------------------------------
class AiProcess : public Process
{
public:
    AiProcess() {}
    virtual ~AiProcess();
    virtual I32  vf_60(Unk_ProcessSpawnInfo* pInfo);   // 0x8b910 Init
    virtual U32  vf_80();                              // 0x8b930
    virtual void ProcessUpdate();                      // 0x8b940

    U8 pad_c8[0xe0 - 0xc8];   // UNRESOLVED: +0xc8..+0xdf never accessed in this TU
};

// Statically initialised data, in the order of the static initialiser 0x8ba10.
struct Unk_156f5b0   // one word stored 0, never read (same pattern as npc-snapshot.cpp's words)
{
    U32 m_value;
    Unk_156f5b0(U32 value) : m_value(value) {}
};
static Unk_156f5b0 s_156f5b0(0);
// The observer (0x156f5b8).  The static initialiser stores its fields and vptr but registers no
// destructor with __cxa_atexit, so it is constructed in place in static storage. [V 0x8ba10]
// INFERRED form (placement new into a buffer).
alignas(8) static U8 s_aiObserverStorage[sizeof(Unk_AiScriptObserver)];
static struct Unk_AiObserverInit
{
    Unk_AiObserverInit() { new (s_aiObserverStorage) Unk_AiScriptObserver(); }
} s_aiObserverInit;
Unk_AiProcessHandle g_156f5e8;             // the spawned AiProcess (lea+load access: external)
Unk_TypeRecord g_156f5f8;                   // type record "AiProcess"

// @func 0x0008aa40 sym=_ZN20Unk_AiScriptObserverD2Ev
// @func 0x0008abe0 sym=_ZN20Unk_AiScriptObserverD0Ev
Unk_AiScriptObserver::~Unk_AiScriptObserver()
{
}

// @func 0x0008aa50
// INFERRED: register the AI observer (called by GameInitInternal).
void sub_008aa50()
{
    sub_0bba720((Unk_AiScriptObserver*)s_aiObserverStorage);
}

// @func 0x0008aa60 sym=_ZL21AiProcess_TypeFactoryPvS_
// Name: DB 'AiProcess::$TypeFactory' [string-evidence: type record].
static void* AiProcess_TypeFactory(void* a, void* b)
{
    (void)a;
    if (b == NULL)
        b = operator new(sizeof(AiProcess));
    return new (b) AiProcess();
}

// @func 0x0008aaa0
// INFERRED: spawn the AiProcess (type SID "AiProcess" = 0xf681360a) under the "AiTree" process
// when the stored handle no longer names a live process.  Called by GameLoopUpdate.
void sub_008aaa0()
{
    Unk_ProcessHandleRec* pRec = g_156f5e8.m_pRec;
    if (pRec && g_156f5e8.m_id && pRec->m_pProcess &&
        pRec->m_pProcess->field_8c == g_156f5e8.m_id)
        return;
    Unk_SpawnInfo_14ed1f0 info(0xf681360a, g_1769bb0.field_d8);
    g_156f5e8 = Unk_AiProcessHandle(sub_0a80bb0(&info, NULL));
}

// @func 0x0008ab50
// INFERRED: per-frame updates of the action-pack manager, the NPC manager and the simple-NPC
// manager.  Called by 0x6490e0.
void sub_008ab50()
{
    sub_0896670(&g_167b580);
    {
        Unk_NpcManagerAccessC access;
        sub_00c8c70(access.m_pMgr);
    }
    sub_00fd100(g_1575e50);
}

// Anim slots selected like the shape queries of nd-game-object-collector.cpp, passed to fn.
// Inlined at both uses; the mask sits in a 128-byte aligned slot (and rsp, -0x80). [V]
static inline __attribute__((always_inline)) void Unk_ForEachAnimSlot(Unk_AnimDataFn fn)
{
    alignas(128) Unk_AnimSlotMask mask;
    mask.SetQuerySlots((const Unk_AnimMgrBits*)g_172ad80);
    sub_09ffcc0((Unk_AnimMgr*)g_172ad80, &mask, fn, NULL);
}

void cbLogInAnimActors(void* ctx, U32 nameId, U32 typeId, U64 value);
void sub_008b7d0(Unk_AnimData* pAnim, void* pData);
void sub_008b8a0(Unk_AnimData* pAnim, void* pData);

// @func 0x0008abf0
// Observer slot +0x28: a DC module `a` was (re)loaded [I].  Module ids are UNRESOLVED.
void Unk_AiScriptObserver::vf_28(uint32_t a, Unk_ScriptObserverArg arg)
{
    switch (a) {
    case 0xce5de1d2: {
        Unk_NpcManagerAccess access;
        for (U32 i = 0; i < access.m_pMgr->m_numNpc; i++)
            sub_009a1d0(sub_00c9250(access.m_pMgr, i));
        break;
    }
    case 0x7bc50a62: {
        Unk_NpcManagerAccess access;
        for (U32 i = 0; i < access.m_pMgr->m_numNpc; i++) {
            Process* pNpc = sub_00c9250(access.m_pMgr, i);
            if (UNK_AT(void*, pNpc, 0x610) && UNK_VCALL(void*, UNK_AT(void*, pNpc, 0x610), 0x50)(UNK_AT(void*, pNpc, 0x610))) {
                void* pCtrl = UNK_VCALL(void*, UNK_AT(void*, pNpc, 0x610), 0x50)(UNK_AT(void*, pNpc, 0x610));
                UNK_VCALL(void, pCtrl, 0x130)(pCtrl);
            }
        }
        break;
    }
    case 0x41673d06:
    case 0x4240ef2e:
    case 0xc552eba1:
    case 0x18446bf8:
    case 0xe94543da:
    case 0x4ec2d815:
        sub_0bbf910(cbLogInAnimActors, a, NULL);
        Unk_ForEachAnimSlot(sub_008b8a0);
        break;
    case 0x28450067:
    case 0xcefcc413:
        Unk_ForEachAnimSlot(sub_008b7d0);
        break;
    case 0x3d90ad2e:
    case 0xe1d26752: {
        Unk_NpcManagerAccess access;
        for (U32 i = 0; i < access.m_pMgr->m_numNpc; i++)
            sub_00b8ad0(sub_00c9250(access.m_pMgr, i));
        if (a == 0x3d90ad2e)
            sub_01b0db0(&g_151a138);
        break;
    }
    case 0xa089a667: {
        Unk_AiProcessHandle hPlayer(GetPlayer(0));
        Unk_BoxedValue r, p0, p1, p2, p3;
        p0.m_value = 0;
        p0.m_type = 0;
        p1.m_value = 0;
        p1.m_type = 0;
        p2.m_value = 0;
        p2.m_type = 0;
        p3.m_value = 0;
        p3.m_type = 0;
        sub_0a71ca0(&r, NULL, 0, 0xfb4207d2, hPlayer.m_pRec, hPlayer.m_id, &p0, &p1, &p2, &p3);
        if (g_15dee08[0x32])
            sub_03fce40(g_15d5d40);
        break;
    }
    }
}

// @func 0x0008b6e0
// Observer slot +0x30 (relocation, as in the other observers): for module 0x742b1b03, pass
// (delta, lo, hi) to slot +0xa0 of the object returned by slot +0x60 of every NPC's +0x610.
void Unk_AiScriptObserver::vf_30(uint32_t a, Unk_ScriptObserverArg arg, I64 delta, uintptr_t lo,
                                 uintptr_t hi)
{
    if (a != 0x742b1b03)
        return;
    Unk_NpcManagerAccess access;
    for (U32 i = 0; i < access.m_pMgr->m_numNpc; i++) {
        Process* pNpc = sub_00c9250(access.m_pMgr, i);
        if (pNpc == NULL)
            continue;
        void* pCtrlSet = UNK_AT(void*, pNpc, 0x610);
        void* pCtrl = UNK_VCALL(void*, pCtrlSet, 0x60)(pCtrlSet);
        if (pCtrl)
            UNK_VCALL(void, pCtrl, 0xa0, I64, uintptr_t, uintptr_t)(pCtrl, delta, lo, hi);
    }
}

// @func 0x0008b7c0
void Unk_AiScriptObserver::vf_38(uint32_t a, Unk_ScriptObserverArg arg)
{
}

// @func 0x0008b7d0
// Anim-slot callback: re-resolve the anim control's tables (+0x58 table, +0x278 tree table),
// then sub_09fb710.  Roles [I].
void sub_008b7d0(Unk_AnimData* pAnim, void* pData)
{
    if (pAnim == NULL || pAnim->m_10 == NULL)
        return;
    sub_09d84e0(sub_09f9640(pAnim->m_10));
    ((Unk_AnimTreeTable*)sub_09f9660(pAnim->m_10))->RelookupMaps();
    sub_09fb710(pAnim->m_10);
}

// @func 0x0008b820
// Name: cbLogInAnimActors [string-evidence: assert function name].  Symbol callback of
// sub_0bbf910: log in every symbol of type 0x1c0746f3 (an anim actor; its first member is its
// name).
void cbLogInAnimActors(void* ctx, U32 nameId, U32 typeId, U64 value)
{
    if (typeId != 0x1c0746f3)
        return;
    void* pActor = (void*)value;
    bool actorLoggedin = sub_09b49e0(pActor);
    RECON_ASSERTF(actorLoggedin, "actorLoggedin", AI_PROCESS_FILE, "cbLogInAnimActors", 0x37,
                  "Anim actor failed to login: %s\n", *(const char**)pActor);
}

// @func 0x0008b8a0
// Anim-slot callback: sub_09fb710 then sub_09fb6a0 on the anim control.  Roles UNRESOLVED.
void sub_008b8a0(Unk_AnimData* pAnim, void* pData)
{
    if (pAnim == NULL || pAnim->m_10 == NULL)
        return;
    sub_09fb710(pAnim->m_10);
    sub_09fb6a0(pAnim->m_10);
}

// @func 0x0008b8e0 sym=_ZN9AiProcessD2Ev
// @func 0x0008b8f0 sym=_ZN9AiProcessD0Ev
// Name: DB 'AiProcess::~AiProcess'.
AiProcess::~AiProcess()
{
}

// @func 0x0008b910
// INFERRED: Init.  Clears Process flag 0x20000 and sets 0x40000, then the base Init.
I32 AiProcess::vf_60(Unk_ProcessSpawnInfo* pInfo)
{
    m_flags = (m_flags & 0xfff9ffff) | 0x40000;
    return Process::vf_60(pInfo);
}

// @func 0x0008b930
U32 AiProcess::vf_80()
{
    return 0;
}

// @func 0x0008b940
// INFERRED: per-frame NPC-manager updates (sub_00cd310, sub_00d15f0), then the TU 907 hook.
void AiProcess::ProcessUpdate()
{
    // Temporaries (not block-scoped locals): the two accessors get separate stack slots. [V]
    sub_00cd310(Unk_NpcManagerAccessB().m_pMgr);
    sub_00d15f0(Unk_NpcManagerAccess().m_pMgr);
    sub_08a8e90(g_1693b80);
}

// @func 0x0008ba10 sym=_GLOBAL__sub_I_ai_process.cpp
// Static initialiser: the word, the observer and the handle above, then the type "AiProcess"
// (parent "Process", field60 0x400).
static void RegisterTypes()
{
    static const char kName[] = "AiProcess";
    StringId32 id = StringToStringId(kName, true);
    sub_0beb8e0(&g_156f5f8, (void*)kName, id, AiProcess_TypeFactory, 0x400,
                StringToStringId("Process", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_156f5f8, g_1520448);
}
static struct Unk_Init93 { Unk_Init93() { RegisterTypes(); } } s_init93;
