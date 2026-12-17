// vox-process.cpp -- TU 11, 0x184d0..0x1be52, 44 functions (44 reconstructed here).
// Original path (assert file string of RefreshSnapshot, 0x195ed):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/common/audio/vox-process.cpp
// Reconstructed by o55-caudio-2.
//
// VoxProcess: the sound process that plays one line of dialogue.  Names from the type
// registrations in the static initialiser 0x1bcd0 [N]: "VoxProcess" (parent "SfxProcess",
// heap size 0x9d8, factory 0x184d0, object 0x460 bytes, vtable vt_1474380, 63 slots),
// "VoxProcessSnapshot" (parent "SfxProcessSnapshot", 0x140 bytes, vtable vt_1474628) and the
// state "Done" (record g_15660d8, priority 6, vtable vt_14745e0).  The spawn-info class
// (vtable vt_1474588, built for PlayInternalNoLock 0x2b6b0) has no name in the image.
//
// The sound-process base (Unk_SfxProcess, sfx-process.cpp TU 724) is declared in
// unk/sfx-process.h; 0x1bc00 is its inline slot +0x190 emitted in this TU.  0x1b080 is a
// process-selection test (23 callers in other TUs), probably an inline from a header.
//
// Roles are INFERRED unless tagged; offsets are [V].
#define UNK_HASHTABLE_H_FILE "../../shared/src\\corelib/containers/hashtable.h"

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>

#include "unk/assert.h"
#include "unk/process.h"
#include "unk/ndlib-util.h"     // BoxedValue, sub_0becb20, sub_0becb40, Unk_TypeRecord
#include "unk/memory.h"         // Unk_SpinLockAcquire / Release
#include "unk/text.h"           // StringIdSelection
#include "unk/simd-vec.h"
#include "unk/game-object.h"    // NdGameObject, Unk_ParticleRef, Unk_ProcessStateObj, sub_001b9a0, g_16970f0
#include "unk/state-script.h"   // SsInstance, sub_0764080
#include "unk/render.h"         // g_178c858, sub_0a9d7d0
#include "unk/sfx-process.h"
#include "unk/common-audio.h"

void* operator new(size_t size);
void  operator delete(void* p) noexcept;
inline void* operator new(size_t, void* p) noexcept { return p; }

#define VOX_PROCESS_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/common/audio/vox-process.cpp"

// Process handle stored as (record, id); the factory zeroes each one.  INFERRED type.
struct Unk_VoxHandle
{
    Unk_ProcessHandleRec* m_pRec;   // +0x00 [V]
    U32                   m_id;     // +0x08 [V]
    U32                   pad_0c;
    Unk_VoxHandle() : m_pRec(NULL), m_id(0) {}
};

// 0x20-byte member at VoxProcess +0x3c8, copied whole to the snapshot (+0x110).  [V]
struct Unk_VoxLineState
{
    int8_t        field_00;   // +0x00 [V 0x19c29] compared signed with 12
    U8            pad_01[0xf];
    Unk_VoxHandle m_handle;   // +0x10 [V] zeroed by the factory (0x3d8 / snapshot +0x120)
};

// Object returned by NdGameObject slot +0x370 (the vox controller, nd-vox-controller-base.cpp;
// its class is file-local there).  File-local view of the two slots used here.  [V slots]
class Unk_VoxCtrlView
{
public:
    virtual void vf_00(); virtual void vf_08(); virtual void vf_10(); virtual void vf_18();
    virtual void vf_20(); virtual void vf_28(); virtual void vf_30(); virtual void vf_38();
    virtual void vf_40(); virtual void vf_48(); virtual void vf_50(); virtual void vf_58();
    virtual void vf_60(); virtual void vf_68(); virtual void vf_70(); virtual void vf_78();
    virtual void vf_80(); virtual void vf_88(); virtual void vf_90(); virtual void vf_98();
    virtual void vf_a0(); virtual void vf_a8(); virtual void vf_b0(); virtual void vf_b8();
    virtual void vf_c0(); virtual void vf_c8(); virtual void vf_d0(); virtual void vf_d8();
    virtual void vf_e0(); virtual void vf_e8(); virtual void vf_f0(); virtual void vf_f8();
    virtual void vf_100(); virtual void vf_108(); virtual void vf_110(); virtual void vf_118();
    virtual void vf_120(); virtual void vf_128(); virtual void vf_130(); virtual void vf_138();
    virtual Unk_SfxProcess* vf_140();   // +0x140 [V 0x19b12] the line currently playing [I]
    virtual void            vf_148();   // +0x148 [V 0x19c5e]
};

// ---------------------------------------------------------------------------
// VoxProcess (file-local: no other reconstructed TU touches its members)
// ---------------------------------------------------------------------------
class VoxProcess : public Unk_SfxProcess
{
public:
    class Done;

    VoxProcess() {}
    virtual ~VoxProcess();                                         // 0x1b1b0 / D0 0x1b1f0 [N]
    virtual void vf_10(I64 delta, uintptr_t lo, uintptr_t hi);     // 0x196e0 relocate
    virtual I32  vf_60(Unk_ProcessSpawnInfo* pInfo);               // 0x18620 Init
    virtual I32  vf_68(Unk_ProcessSpawnInfo* pInfo);               // 0x186e0 (3683 bytes)
    virtual void vf_78(Unk_Event* pEvent);                         // 0x197b0 event handler
    virtual U32  vf_80();                                          // 0x19a20
    virtual void vf_130(char* buf, int size);                      // 0x19c80 debug text
    virtual void vf_158();                                         // 0x1b250 (1531 bytes)
    virtual ProcessSnapshot* vf_170();                             // 0x19550
    virtual void RefreshSnapshot(ProcessSnapshot* pSnapshot);      // 0x19590 [N assert function]
    virtual void vf_180();                                         // 0x1b9c0 go to "Done"
    virtual const char* vf_198();                                  // 0x19d70
    virtual void vf_1b8();                                         // 0x19d80 (4864 bytes)
    virtual bool vf_1d0();                                         // 0x19a30
    virtual Process* vf_1d8(Process** pOut);                       // 0x19a40
    virtual void vf_1e0(Process* pObj, Process* p, bool force);    // 0x19c20
    virtual void vf_1e8();                                         // 0x19c70
    virtual void vf_1f0();                                         // 0x19d40 (new slot)

    Unk_SsWatchArray* sub_0019790();                               // 0x19790 (no references)
    void sub_001b240(const ConversationHandle* pConv);             // 0x1b240
    void sub_001b870(U32 a, U32 b);                                // 0x1b870

    // +0x000 .. +0x31f Unk_SfxProcess
    char               field_320[0x80];   // +0x320 [V] name (vf_198); [0] cleared by Init; INFERRED length
    void*              field_3a0;         // +0x3a0 [V 0x19c35] byte +0xe bit 0x40 tested
    U64                field_3a8;         // +0x3a8 [V 0x19c8a] non-zero: field_320 is valid [I]
    U32                field_3b0;         // +0x3b0 [V] copied to the snapshot
    U32                field_3b4;         // +0x3b4 [V]
    U32                field_3b8;         // +0x3b8 [V]
    U32                field_3bc;         // +0x3bc [V]
    U32                field_3c0;         // +0x3c0 [V]
    U32                field_3c4;         // +0x3c4 [V] id passed to sub_001f350
    Unk_VoxLineState   field_3c8;         // +0x3c8 [V]
    U32                field_3e8;         // +0x3e8 [V]
    U32                pad_3ec;
    ConversationHandle field_3f0;         // +0x3f0 [V] read by Done::Enter
    Unk_VoxHandle      field_400;         // +0x400 [V] receives event 0xc3564d6e
    Unk_VoxHandle      field_410;         // +0x410 [V] owner of the line (returned for 0xc8559040)
    U64                field_420;         // +0x420 [V] sub_001f350(field_3c4)
    U8                 field_428;         // +0x428 [V] flags; Init keeps only bit 7
    U8                 pad_429[7];
    SsInstance*        field_430;         // +0x430 [V] relocated with sub_0764080
    Unk_SsWatchArray*  field_438;         // +0x438 [V] watch array used when field_430 is NULL
    Unk_ParticleRef    field_440;         // +0x440 [V] effect spawned by sub_001b870
    ConversationHandle field_450;         // +0x450 [V]
};

class VoxProcess::Done : public Unk_ProcessStateObj
{
public:
    Done() : m_endFrame(0) {}
    virtual ~Done();            // 0x1bc10 / D0 0x1bc20 [N]
    virtual void Enter();       // 0x1bc40
    virtual void Exit();        // 0x1bca0 (empty; shared by many state vtables)
    virtual void Update();      // 0x1bcb0
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);   // 0x1b960 [N]

    I32 m_endFrame;             // +0x18 [V] clock frame at which the process is killed
};

class VoxProcessSnapshot : public Unk_SfxProcessSnapshot
{
public:
    // Inline in the factory 0x1bb40 [V].
    explicit VoxProcessSnapshot(Process* pOwner)
        : Unk_SfxProcessSnapshot(pOwner, StringToStringId("VoxProcessSnapshot", true)) {}

    void*            field_e8;    // +0xe8  [V] VoxProcess +0x3a0
    U64              field_f0;    // +0xf0  [V] +0x3a8
    U32              field_f8;    // +0xf8  [V] +0x3b0
    U32              field_fc;    // +0xfc  [V] +0x3b4
    U32              field_100;   // +0x100 [V] +0x3b8
    U32              field_104;   // +0x104 [V] +0x3bc
    U32              field_108;   // +0x108 [V] +0x3c0
    U32              field_10c;   // +0x10c [V] +0x3c4
    Unk_VoxLineState field_110;   // +0x110 [V] +0x3c8
    U32              field_130;   // +0x130 [V] +0x3e8
    U32              pad_134;
    float            field_138;   // +0x138 [V] vf_1b0()
    U32              pad_13c;
};

// Spawn info of a vox process (vtable vt_1474588, no overrides; 0x290 bytes [I]).
struct Unk_VoxSpawnParams   // 0x50 bytes copied to +0x220 [V]
{
    U8 m_data[0x50];
};
struct Unk_VoxSpawnInfo : public Unk_SfxSpawnInfo
{
    Unk_VoxSpawnInfo(const Unk_VoxSpawnParams* pParams, U64 a, U32 b, U32 c);   // 0x1b9d0
    ~Unk_VoxSpawnInfo();                                                         // 0x1bb20

    Unk_VoxSpawnParams m_params;     // +0x220 [V]
    U32                field_270;    // +0x270 [V] 0
    U32                pad_274;
    U64                field_278;    // +0x278 [V] 0
    ConversationHandle field_280;    // +0x280 [V] copy of g_16207d0
};

// Type records and the state record (built by the static initialiser below).
Unk_TypeRecord  g_1566048;   // "VoxProcess"
Unk_StateRecord g_15660d8;   // VoxProcess "Done"
Unk_TypeRecord  g_15660f8;   // "VoxProcessSnapshot"

// Name search of vf_1d8 (0x19a40 / 0x19bb0).
static Process* g_1565fb8;        // [V] result of the walk
static char     g_1565fc0[0x80];  // [V] name searched for (strncpy, last byte 0x156603f cleared)

// ===========================================================================
// VoxProcess
// ===========================================================================

// @func 0x000184d0 sym=_ZL22VoxProcess_TypeFactoryPvS_
// Name: DB 'VoxProcess::$TypeFactory' [string-evidence].
__attribute__((used)) static void* VoxProcess_TypeFactory(void* a, void* pMem)
{
    (void)a;
    if (pMem == NULL)
        pMem = operator new(0x460);
    return new (pMem) VoxProcess;
}

// @func 0x000185a0
// INFERRED: checked downcast Process* -> VoxProcess* (no references in the image).
VoxProcess* sub_00185a0(Process* p)
{
    if (p == NULL)
        return NULL;
    // Q14: Spell out the type check to match the return sequence.
    if (Unk_TypeRecordIsA(p->field_38, &g_1566048))
        return (VoxProcess*)p;
    return NULL;
}

// @func 0x000185e0
// INFERRED: const overload of sub_00185a0 (identical code, no references).
const VoxProcess* sub_00185e0(const Process* p)
{
    if (p == NULL)
        return NULL;
    // Q14: Spell out the type check to match the return sequence.
    if (Unk_TypeRecordIsA(p->field_38, &g_1566048))
        return (const VoxProcess*)p;
    return NULL;
}

// @func 0x00018620
// Init: clears the handles and flags, resets both conversation handles, then the base Init.
I32 VoxProcess::vf_60(Unk_ProcessSpawnInfo* pInfo)
{
    field_138 = NULL;
    field_140 = 0;
    field_410.m_pRec = NULL;
    field_410.m_id = 0;
    field_420 = 0;
    field_428 &= 0x80;
    field_430 = NULL;
    field_438 = NULL;
    field_3f0 = g_16207d0;
    field_320[0] = 0;
    field_440.m_p = NULL;
    field_440.m_gen = 0;
    field_450 = g_16207d0;
    return Unk_SfxProcess::vf_60(pInfo);
}

// @func 0x00019550
ProcessSnapshot* VoxProcess::vf_170()
{
    return (ProcessSnapshot*)sub_0bebbc0(&g_15660f8, this, NULL);
}

// @func 0x00019570
// INFERRED: same body as vf_170 as a free function (no references in the image).
ProcessSnapshot* sub_0019570(VoxProcess* p)
{
    return (ProcessSnapshot*)sub_0bebbc0(&g_15660f8, p, NULL);
}

// @func 0x00019590
// Original behaviour kept: without a snapshot the assert fires and the copies below write
// through NULL.
void VoxProcess::RefreshSnapshot(ProcessSnapshot* pSnapshot)
{
    RECON_ASSERT(pSnapshot, "pSnapshot", VOX_PROCESS_FILE, "RefreshSnapshot", 0x2ad);
    Unk_SfxProcess::RefreshSnapshot(pSnapshot);
    VoxProcessSnapshot* s = NULL;
    if (pSnapshot && Unk_TypeRecordIsA(pSnapshot->m_pTypeRecord, &g_15660f8))
        s = (VoxProcessSnapshot*)pSnapshot;
    s->field_138 = vf_1b0();
    s->field_e8 = field_3a0;
    s->field_f0 = field_3a8;
    s->field_f8 = field_3b0;
    s->field_fc = field_3b4;
    s->field_100 = field_3b8;
    s->field_104 = field_3bc;
    s->field_108 = field_3c0;
    s->field_10c = field_3c4;
    s->field_130 = field_3e8;
    s->field_110 = field_3c8;
}

// @func 0x000196a0
// INFERRED: checked downcast ProcessSnapshot* -> VoxProcessSnapshot* (no references).
VoxProcessSnapshot* sub_00196a0(ProcessSnapshot* p)
{
    if (p == NULL)
        return NULL;
    // Q14: Spell out the type check to match the return sequence.
    if (Unk_TypeRecordIsA(p->m_pTypeRecord, &g_15660f8))
        return (VoxProcessSnapshot*)p;
    return NULL;
}

// @func 0x000196e0
void VoxProcess::vf_10(I64 delta, uintptr_t lo, uintptr_t hi)
{
    if (field_430)
        sub_0764080(field_430, delta, lo, hi);
    {
        char* q = (char*)field_430;
        if (q < (char*)hi && q >= (char*)lo && q)
            field_430 = (SsInstance*)(q + delta);
    }
    if (field_438) {
        char* q = (char*)field_438->m_entries;
        if (q < (char*)hi && q >= (char*)lo && q)
            field_438->m_entries = (Unk_SsWatch*)(q + delta);
    }
    {
        char* q = (char*)field_438;
        if (q < (char*)hi && q >= (char*)lo && q)
            field_438 = (Unk_SsWatchArray*)(q + delta);
    }
    Unk_SfxProcess::vf_10(delta, lo, hi);
}

// @func 0x00019790
Unk_SsWatchArray* VoxProcess::sub_0019790()
{
    return field_430 ? field_430->m_pWatches : field_438;
}

// @func 0x000197b0
void VoxProcess::vf_78(Unk_Event* pEvent)
{
    switch (pEvent->m_message) {
    case 0xc799f880: {
        // Reply 0x20cd8c3 from the sender, with the dword g_1629fa8+0x50 (type 6).
        Process* pSender = Unk_ProcessFromHandle(pEvent->m_senderRec, pEvent->m_senderPid);
        Unk_ProcessHandleRec* pRec = NULL;
        U32 pid = 0;
        if (pSender) {
            pRec = pSender->m_pHandle;
            pid = pSender->field_8c;
        }
        Unk_Event ev;
        sub_00134e0(&ev, 0x20cd8c3, pRec, pid);
        U32 value = *(U32*)(g_1629fa8 + 0x50);
        if (ev.m_numParams >= 0x40)
            RECON_ASSERT_FAIL("m_numParams < kMaxFixedParams", "../../shared/src\\ndlib/process/event.h",
                              "PushParam", "", 0xb8);
        *(U32*)&ev.m_params[ev.m_numParams].m_value = value;
        ev.m_params[ev.m_numParams].m_type = 6;
        ev.m_numParams++;
        Unk_SfxProcess::vf_78(&ev);
        sub_0a72680(&ev);
        return;
    }
    case 0xc3564d6e: {
        Unk_BoxedValue p0, p1, p2, p3, ret;
        p0.m_value = 0; p0.m_type = 0;
        p1.m_value = 0; p1.m_type = 0;
        p2.m_value = 0; p2.m_type = 0;
        p3.m_value = 0; p3.m_type = 0;
        sub_0a71ca0(&ret, NULL, 0, 0xc3564d6e, field_400.m_pRec, field_400.m_id, &p0, &p1, &p2, &p3);
        field_400.m_pRec = NULL;
        field_400.m_id = 0;
        break;
    }
    case 0xc8559040: {
        Unk_ProcessHandle h;
        h.m_pRec = field_410.m_pRec;
        h.m_id = field_410.m_id;
        Unk_BoxedValue v;
        sub_0becb20((BoxedValue*)&v, h);
        pEvent->m_response = v;
        break;
    }
    case 0xdbb01bf4: {
        Unk_BoxedValue v;
        v.m_type = 9;
        sub_0becb40((void**)&v.m_value, field_430);
        pEvent->m_response = v;
        return;
    }
    }
    Unk_SfxProcess::vf_78(pEvent);
}

// @func 0x00019a20
U32 VoxProcess::vf_80()
{
    return Unk_SfxProcess::vf_80();
}

// @func 0x00019a30
bool VoxProcess::vf_1d0()
{
    return true;
}

// @func 0x00019bb0
// Walk callback of vf_1d8: stops at the sound process (Process name id 0xf18aaf1b) with flag
// bit 3, a params byte +0x1b of 2 or 3, and the searched name.  INFERRED roles.
static bool sub_0019bb0(Process* p, void* pData)
{
    (void)pData;
    Unk_SfxProcess* s = (Unk_SfxProcess*)p;
    if (p->field_30 == 0xf18aaf1b && (s->field_130 & 8) && s->field_1e0 &&
        (((U8*)s->field_1e0)[0x1b] & 0xfe) == 2 && strcasecmp(s->field_158, g_1565fc0) == 0) {
        g_1565fb8 = p;
        return false;
    }
    return true;
}

// @func 0x00019a40
// Resolves the owner (field_410) into *pOut; returns the sound process playing this line's
// name: the owner's current line when its name matches, else the first match of a walk over
// the SfxTree (g_1769bb0 +0x118).  INFERRED roles.
Process* VoxProcess::vf_1d8(Process** pOut)
{
    Process* pOwner = Unk_ProcessFromHandle(field_410.m_pRec, field_410.m_id);
    if (pOut)
        *pOut = pOwner;
    if (pOwner == NULL)
        return NULL;
    const char* name = vf_190();
    if (name == NULL)
        return NULL;
    Unk_VoxCtrlView* pCtrl = (Unk_VoxCtrlView*)((NdGameObject*)pOwner)->vf_370();
    Unk_SfxProcess* pLine = pCtrl->vf_140();
    if (pLine && strcmp(pLine->vf_190(), name) == 0)
        return pLine;
    g_1565fb8 = NULL;
    strncpy(g_1565fc0, name, 0x80);
    g_1565fc0[0x7f] = 0;
    if (g_1565fc0[0] == 0)
        return NULL;
    sub_0a7a750(&g_1769bb0, g_1769bb0.field_118, sub_0019bb0, NULL);
    return g_1565fb8;
}

// @func 0x00019c20
void VoxProcess::vf_1e0(Process* pObj, Process* p, bool force)
{
    (void)p;
    if (pObj == NULL)
        return;
    if (!force) {
        if (field_3c8.field_00 < 0xc)
            return;
        if (field_3a0 == NULL || (((U8*)field_3a0)[0xe] & 0x40))
            return;
    }
    Unk_VoxCtrlView* pCtrl = (Unk_VoxCtrlView*)((NdGameObject*)pObj)->vf_370();
    pCtrl->vf_148();
}

// @func 0x00019c70
void VoxProcess::vf_1e8()
{
}

// @func 0x00019c80
// Debug text: ` "name" @{x,y,z}`; position omitted when unset (FLT_MAX) or when flag bit 0 is
// set.  The base class text is not added.
void VoxProcess::vf_130(char* buf, int size)
{
    const char* name = field_3a8 ? field_320 : "";
    __m128 pos = field_d0.m;
    int mask = _mm_movemask_ps(_mm_cmpeq_ps(pos, _mm_set1_ps(3.40282347e+38f))) & 7;
    if (mask != 7) {
        U32 flags = field_1e0 ? *field_1e0 : 0;
        if (!((flags | field_298) & 1)) {
            float xyz[4];
            _mm_storeu_ps(xyz, pos);
            snprintf(buf, size, " \"%s\" @{%6.2f,%6.2f,%6.2f}", name, (double)xyz[0], (double)xyz[1],
                     (double)xyz[2]);
            buf[size - 1] = 0;
            return;
        }
    }
    snprintf(buf, size, " \"%s\"", name);
    buf[size - 1] = 0;
}

// @func 0x00019d40
void VoxProcess::vf_1f0()
{
    field_420 = sub_001f350(field_3c4);
}

// @func 0x00019d70
const char* VoxProcess::vf_198()
{
    return field_320;
}

// @func 0x0001b080
bool sub_001b080(StringIdSelection* pSel, Unk_ProcessHandleRec* pRec, U32 id)
{
    if (pRec == NULL || id == 0 || pRec->m_pProcess == NULL || pRec->m_pProcess->field_8c != id)
        return true;
    Unk_SpinLockAcquire(&pSel->m_lock.m_word);
    bool empty = pSel->m_count == 0;
    Unk_SpinLockRelease(&pSel->m_lock.m_word);
    if (empty)
        return true;
    Process* p = pRec->m_pProcess;
    if (p == NULL || p->field_8c != id)
        return false;
    if (p->field_80 == NULL || !sub_0a73a90((const ProcessSnapshot*)p->field_80))
        return false;
    const U64 index = *(const U32*)((const U8*)sub_0a73930() + 0x14);
    const ProcessSnapshot* s = (const ProcessSnapshot*)p->field_80;
    if (s == NULL ||
        !(((const U64*)((const U8*)s->m_pTypeRecord + 0x20))[index >> 6] & (1ull << (index & 63))))
        return false;
    return pSel->sub_0bead10(s->field_20);
}

// @func 0x0001b1b0 sym=_ZN10VoxProcessD2Ev
// Name: DB 'VoxProcess::~VoxProcess' [string-evidence].  D0 0x1b1f0.
// @func 0x0001b1f0 sym=_ZN10VoxProcessD0Ev
VoxProcess::~VoxProcess()
{
}

// @func 0x0001b240
void VoxProcess::sub_001b240(const ConversationHandle* pConv)
{
    field_450 = *pConv;
}

// @func 0x0001b850
// Callback used by vf_158 (0x1b250): unless b, pass p+0x20 to the dialog
// manager.  The first argument is not read.  INFERRED roles.
void sub_001b850(void* pUnused, bool b, U8* p)
{
    (void)pUnused;
    if (!b)
        sub_0017e10(g_1565d90, p + 0x20);
}

// @func 0x0001b870
// Kills the effect field_440, then spawns a new one on the owner when a != 0.
void VoxProcess::sub_001b870(U32 a, U32 b)
{
    sub_08ce0a0(g_16970f0, &field_440, false);
    field_440.m_p = NULL;
    field_440.m_gen = 0;
    Process* pOwner = Unk_ProcessFromHandle(field_410.m_pRec, field_410.m_id);
    if (pOwner && a != 0)
        field_440 = sub_0a9d7d0(g_178c858, pOwner, &b, &a);
}

// ===========================================================================
// Done state
// ===========================================================================

// @func 0x0001b960
// Name: DB 'VoxProcess::Done::$StateFactory' [string-evidence].
Unk_ProcessStateObj* VoxProcess::Done::StateFactory(const Unk_StateRecord* pRecord, void* pMem)
{
    (void)pMem;
    Done* s = new Done;
    s->m_pRecord = pRecord;
    return s;
}

// @func 0x0001b9a0
// State record constructor (shared by the state records of other TUs; game-object.h).
void sub_001b9a0(Unk_StateRecord* pRecord, const char* className, const char* stateName,
                 Unk_StateFactoryFn factory, StringId32 stateId, I32 priority)
{
    pRecord->m_className = className;
    pRecord->m_stateName = stateName;
    pRecord->m_factory = factory;
    pRecord->m_stateId = stateId;
    pRecord->m_priority = priority;
}

// @func 0x0001b9c0
void VoxProcess::vf_180()
{
    sub_0a802a0(this, &g_15660d8);
}

// ===========================================================================
// Spawn info
// ===========================================================================

// @func 0x0001b9d0
Unk_VoxSpawnInfo::Unk_VoxSpawnInfo(const Unk_VoxSpawnParams* pParams, U64 a, U32 b, U32 c)
    : Unk_SfxSpawnInfo(a, b, 0x6981cdd, Unk_ProcessFromHandle(g_1567f90.m_pRec, g_1567f90.m_id), c,
                       0xd455a42, 3),
      m_params(*pParams), field_270(0), field_278(0), field_280(g_16207d0)
{
    sub_0703050(this);
}

// @func 0x0001bb20
Unk_VoxSpawnInfo::~Unk_VoxSpawnInfo()
{
}

// ===========================================================================
// VoxProcessSnapshot
// ===========================================================================

// @func 0x0001bb40 sym=_ZL30VoxProcessSnapshot_TypeFactoryPvS_
// Name: DB 'VoxProcessSnapshot::$TypeFactory' [string-evidence].
__attribute__((used)) static void* VoxProcessSnapshot_TypeFactory(void* a, void* pMem)
{
    if (pMem == NULL)
        pMem = operator new(0x140);
    return new (pMem) VoxProcessSnapshot((Process*)a);
}

// @func 0x0001bbb0
Unk_TypeRecord* sub_001bbb0()
{
    return &g_15660f8;
}

// @func 0x0001bbc0
// INFERRED: second copy of sub_00196a0 (const overload, no references).
const VoxProcessSnapshot* sub_001bbc0(const ProcessSnapshot* p)
{
    if (p == NULL)
        return NULL;
    // Q14: Spell out the type check to match the return sequence.
    if (Unk_TypeRecordIsA(p->m_pTypeRecord, &g_15660f8))
        return (const VoxProcessSnapshot*)p;
    return NULL;
}

// @func 0x0001bc00
// Unk_SfxProcess slot +0x190 (an inline of the sound-process header emitted in this TU; the
// SfxProcess vtable points here too).
char* Unk_SfxProcess::vf_190()
{
    return field_158;
}

// @func 0x0001bc10 sym=_ZN10VoxProcess4DoneD2Ev
// Name: DB 'VoxProcess::Done::~Done' [string-evidence].  D0 0x1bc20.
// @func 0x0001bc20 sym=_ZN10VoxProcess4DoneD0Ev
VoxProcess::Done::~Done()
{
}

// @func 0x0001bc40
// Ends the process at once when the conversation's delay (+0x10, seconds) is 0, else
// remembers the clock frame (1/300 s ticks) at which Update ends it.
void VoxProcess::Done::Enter()
{
    VoxProcess* pOwner = (VoxProcess*)m_pOwner;
    float t = sub_06fdd60(&pOwner->field_3f0)->field_10;
    if (t == 0.0f) {
        sub_0a7f5a0(pOwner);
        return;
    }
    m_endFrame = (I32)(t * 300.0f) + pOwner->field_b0->m_frame;
}

// @func 0x0001bca0
void VoxProcess::Done::Exit()
{
}

// @func 0x0001bcb0
void VoxProcess::Done::Update()
{
    if (m_pOwner->field_b0->m_frame >= m_endFrame)
        sub_0a7f5a0(m_pOwner);
}

// ===========================================================================
// Static initialiser (0x1bcd0)
// ===========================================================================

// Static block 0x1565f60 (0x58 bytes), read only by vf_158 (0x1b250):
// +0x08, +0x14, +0x24, +0x28, +0x30, +0x50.  Values from the initialiser [V]; roles UNRESOLVED.
struct Unk_VoxProcessStatics
{
    U32   field_00;
    U32   pad_04;
    U64   field_08[4];
    U64   field_28;
    U8    field_30;
    U8    field_31;
    U8    field_32;
    U8    field_33;
    float field_34;
    U32   field_38;
    U32   pad_3c;
    U64   field_40;
    U32   field_48;
    U32   pad_4c;
    I32   field_50;
    U32   pad_54;

    Unk_VoxProcessStatics()
        : field_00(0), field_28(0), field_30(0xff), field_31(0), field_32(1), field_33(0),
          field_34(1.0f), field_38(0), field_40(0), field_48(0), field_50(-1)
    {
        field_08[0] = field_08[1] = field_08[2] = field_08[3] = 0;
    }
};
__attribute__((used)) static Unk_VoxProcessStatics g_1565f60;

static const char kVoxProcessName[] = "VoxProcess";

// @func 0x0001bcd0 sym=_GLOBAL__sub_I_vox_process.cpp
static void RegisterVoxProcessTypes()
{
    StringId32 id = StringToStringId(kVoxProcessName, true);
    sub_0beb8e0(&g_1566048, (void*)kVoxProcessName, id, VoxProcess_TypeFactory, 0x9d8,
                StringToStringId("SfxProcess", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_1566048, g_1520448);

    sub_001b9a0(&g_15660d8, kVoxProcessName, "Done", VoxProcess::Done::StateFactory,
                StringToStringId("Done", true), 6);

    static const char kSnap[] = "VoxProcessSnapshot";
    id = StringToStringId(kSnap, true);
    sub_0beb8e0(&g_15660f8, (void*)kSnap, id, VoxProcessSnapshot_TypeFactory, 0x140,
                StringToStringId("SfxProcessSnapshot", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_15660f8, g_1520448);
}
// Q14: internal linkage, so the constructor is inlined into the static initialiser.
namespace {
struct Unk_Init11 { Unk_Init11() { RegisterVoxProcessTypes(); } } s_init11;
}  // namespace

#include "unk/audio-11.h"

template<class T> static T& at11(const void* p,U32 off) {
    return *(T*)((U8*)p+off);
}
static bool active11(const ConversationHandle& h) {
    return h.m_pRecord && h.m_id && at11<U32>(h.m_pRecord,4)==h.m_id;
}
static Unk_BoxedValue send11(Unk_ProcessHandleRec* rec,U32 pid,U32 message,
                             Unk_BoxedValue first={},Unk_BoxedValue second={},
                             Unk_BoxedValue third={},Unk_BoxedValue fourth={}) {
    Unk_BoxedValue out;
    sub_0a71ca0(&out,nullptr,0,message,rec,pid,&first,&second,&third,&fourth);
    return out;
}
static Unk_BoxedValue value11(U64 n,U32 type) {
    Unk_BoxedValue v={};
    v.m_value=n;
    v.m_type=type;
    return v;
}
static Process* sound11(VoxProcess* self,U32 sound,U32 mode=0) {
    alignas(Unk_SfxSpawnInfo) U8 info[sizeof(Unk_SfxSpawnInfo)];
    Unk_ProcessHandle parent={self->field_138,self->field_140};
    auto* spawn=(Unk_SfxSpawnInfo*)info;
    sub_0702e10(spawn,sound,parent,mode,self->field_148,self->field_14c);
    return sub_0a80bb0(spawn,nullptr);
}
static bool live11(Unk_ProcessHandleRec* rec,U32 id) {
    return rec && id && rec->m_pProcess && rec->m_pProcess->field_8c==id;
}


// @func 0x0001b250
void VoxProcess::vf_158() {
    sub_00202a0(&field_3a0);
    if (field_428&1) {
        U8 slot=field_3c8.field_00;
        if (slot<=16)
            --at11<U32>(g_0015678f0,16*slot+(at11<U8>(&field_3c8,2)?12:8));
        field_428&=~1;
    }
    if (!(field_12c&1)) {
        auto* owner=Unk_ProcessFromHandle(field_410.m_pRec,field_410.m_id);
        Unk_ProcessHandle handle={m_pHandle,field_8c};
        sub_0030100(g_1568008,field_3bc,owner,field_3c4,20,&field_3a0,handle);
    }
    if ((field_428&2) && (!field_3a0 || !(at11<U8>(field_3a0,12)&2))) {
        auto result=send11(m_pHandle,field_8c,0x9c76647b);
        if (!result.m_type || !(U8)result.m_value) {
            auto* p=sound11(this,0x495b0c6a);
            if (p && live11(p->m_pHandle,p->field_8c))
                send11(p->m_pHandle,p->field_8c,0x019fe6d8,value11(at11<U32>(g_1629fa8,0x3c),6));
        }
        sub_0a7f5c0(field_400.m_pRec,field_400.m_id);
        field_400=Unk_VoxHandle();
    }
    if ((field_12c&1) && field_3a0)
        at11<U16>(field_3a0,0x1a)=at11<U16>(g_1524a70.field_00,0x2eac);
    if (auto* p=Unk_ProcessFromHandle(field_410.m_pRec,field_410.m_id))
        if (auto* vox=sub_0023ae0((Character*)p,1))
            sub_002c840(vox,field_400.m_pRec,field_400.m_id);
    static_assert(offsetof(Unk_VoxProcessStatics, field_08) == 8, "Vox reset offset");
    memcpy(&field_3a0, reinterpret_cast<const U8*>(&g_1565f60) + 8, 0x4c);
    if (field_428&4) {
        field_12c|=2;
        field_150=0;
    } else if (field_150 && !(field_12c&6)) {
        sub_0721dd0(&g_1622210,field_150,6,at11<float>(g_1629fa8,0x50),0.f);
        field_12c|=2;
    }
    if (active11(field_3f0) && (at11<U8>(field_3f0.m_pRecord,0x5e)&4)) {
        bool blocked=(field_12c&6) || active11(field_450);
        auto* params=sub_06fdd60(&field_3f0);
        if (at11<U32>(params,12) && !blocked) {
            auto* watches=sub_0019790();
            void* context=allocCallback11();
            at11<decltype(&sub_001b850)>(context,8)=sub_001b850;
            at11<ConversationHandle>(context,0x20)=field_3f0;
            RequestNextDialog(g_1565d90,&field_3f0,params,watches,1,context);
        } else sub_0017e10(g_1565d90,&field_3f0);
    }
    field_3f0=g_16207d0;
    if (field_430) {
        sub_0764790(field_430);
        field_430=nullptr;
    }
    sub_08ce0a0(&g_16970f0,&field_440,false);
    field_440={};
    Unk_SfxProcess::vf_158();
}

static float volume11(U16 half) {
    U32 magnitude=half&0x7fff;
    U32 bits=magnitude ? (magnitude<<13)+0x38000000 : 0;
    if (magnitude>0x7bff) bits|=0x7f800000;
    bits|=U32(half&0x8000)<<16;
    float db;
    memcpy(&db,&bits,4);
    if (db<=-120.f) return 0.f;
    return __builtin_powf(10.f,(db<0.f ? db : 0.f)/20.f);
}
template<class T> static T ctrl11(void* controller,U32 slot) {
    return at11<T (**)(void*)>(controller,0)[slot/8](controller);
}


// @func 0x000186e0
I32 VoxProcess::vf_68(Unk_ProcessSpawnInfo* base) {
    const I32 failure=0xcf10002;
    if (at11<U32>(base,8)!=0x06981cdd) return failure;
    auto* info=(Unk_VoxSpawnInfo*)base;
    auto* line=info->m_params.m_data;
    auto* desc=at11<U8*>(line,0);
    auto* entry=at11<U8*>(line,8);
    U32 slot=line[0x28];
    if (!desc || !entry || !at11<U64>(line,16) || slot>16) return failure;
    U32 flags=at11<U32>(desc,12);
    bool low=(flags&0x20)||(entry[7]&2);
    bool high=!low && ((flags&0x10)||(entry[7]&1));
    if (g_1566040==1) high=false;
    if (g_1566040==2) { high=true; low=false; }
    if (g_1566044==1) low=false;
    if (g_1566044==2) { low=true; high=false; }
    I32 index=high ? 2 : !low;
    Unk_VoxSpawnInfo spawn=*info;
    auto& params=at11<Unk_SoundParams>(&spawn,0x90);
    params.m_80=0;
    const U32 soundIds[2][3]={
        {0x626fd97c,0xca8f811c,0xc22dc1af},
        {0xfffecb68,0x4f4d2851,0xdec94dfd}
    };
    bool alternate=flags&0x1000000;
    if (!sub_0706c10(&params,soundIds[alternate][index])) {
        sub_0702fc0(&spawn);
        char unused[64];
        snprintf(unused,sizeof unused,"%s","");
        return failure;
    }
    auto* p=Unk_ProcessFromHandle(at11<Unk_ProcessHandleRec*>(&spawn,0x208),at11<U32>(&spawn,0x210));
    field_410.m_pRec=p ? p->m_pHandle : nullptr;
    field_410.m_id=p ? p->field_8c : 0;
    auto* owner=(NdGameObject*)Unk_ProcessFromHandle(field_410.m_pRec,field_410.m_id);
    field_428&=~0x20;
    if (!owner) return failure;
    auto result=send11(owner->m_pHandle,owner->field_8c,0x1da9f3f4);
    if (sub_0becf20(Unk_AsBoxed(&result),false)) field_428|=0x20;
    U32 ownerType=owner->field_30;
    auto* ctrl=(void*)owner->vf_370();
    if (!ctrl11<bool>(ctrl,0x100)) return failure;
    bool external=params.m_84&1;
    if (!alternate) {
        params.m_84|=2;
        params.m_90=sub_0027590(ctrl) ? sub_00223e0(1,index) : sub_00223b0(index);
    }
    if (!external) params.m_88=&params.m_98;
    if (!(params.m_84&2)) params.m_90=params.m_bc;
    U32 id=at11<U32>(entry,0);
    char hex[9];
    snprintf(hex,sizeof hex,"%X",id);
    hex[8]=0;
    snprintf(field_320,sizeof field_320,"%s",VoxGetLineDebugName(id));
    field_320[127]=0;
    field_420=sub_001f350(at11<U32>(line,0x24));
    field_428=(field_428&~2)|(line[0x29]<<1);
    bool net=(U8)(desc[0x14]-12)<=2 && g_15dee08[0x32] && line[0x29];
    if (net) at11<U32>(&spawn,0x218)=0;
    else {
        U32 attach=ctrl11<U32>(ctrl,0x60);
        at11<U32>(&spawn,0x218)=attach;
        at11<U32>(&spawn,0x21c)=attach ? 3 : 1;
    }
    ConversationHandle conversation(info->field_280);
    memcpy(&field_3a0,line,0x4c);
    auto prev=sub_00275a0(ctrl);
    field_400.m_pRec=prev.m_pRec;
    field_400.m_id=prev.m_id;
    strncpy(params.m_name,hex,sizeof params.m_name);
    params.m_name[127]=0;
    field_120[0]=at11<float>(line,0x2c)*volume11(at11<U16>(desc,0x12));
    field_120[1]=at11<float>(line,0x30);
    field_120[2]=__FLT_MAX__;
    if (!IsVoxLineInBank(at11<U32>(entry,0))) field_298|=0x400;
    if (g_108cd20[slot*20+16]) field_298|=0x1000000;
    flags=at11<U32>(desc,12);
    field_298|=(flags&4)|((flags>>2)&2);
    if (flags&0x800) field_298|=0xc0;
    if (flags&0x1000) field_298|=0x4000000;
    if (ctrl11<bool>(ctrl,0x120)||net) field_298|=0x4000001;
    if (!field_3c8.pad_01[1]) field_298|=0x10000000;
    if (ownerType==0xa5a63e9b || (desc[14]&16)) {
        field_298&=~0x200000;
        if (!external) params.m_98&=~0x200000;
    }
    if (ownerType==0xa5a63e9b) field_298|=0x8000000;
    if (!external) {
        params.m_b4=g_108cd20[slot*20+12];
        params.pad_b5[0]=(at11<U16>(desc,12)>>14)&2;
        if (ctrl11<bool>(ctrl,0x128)||(desc[15]&2)) params.pad_b5[0]=0x40;
    }
    I32 status=Unk_SfxProcess::vf_68(&spawn);
    if (status>0) return status;
    if (!(field_428&1)) {
        U32 offset=16*slot+(field_3c8.pad_01[1]?4:0);
        at11<U32>(g_0015678f0,offset)=sub_070d3d0(&g_1622210);
        ++at11<U32>(g_0015678f0,offset+8);
        field_428|=1;
    }
    if (auto* previous=sub_0026d10(ctrl)) {
        RECON_ASSERT(this!=previous,"this != pPrevProcess",VOX_PROCESS_FILE,"PostInit",0x20b);
        sub_00289d0(ctrl,&conversation);
    }
    auto exclusive=conversation.GetExclusiveTo();
    auto priority=conversation.sub_06fdf30();
    switch (exclusive) {
    case 0: break;
    case 2: KillAllFactionConversationsExcept(&conversation,priority,at11<U8>(owner,0x178)); break;
    case 3: sub_06ff9e0(&conversation,priority); break;
    default: RECON_ASSERTF(false,"false",VOX_PROCESS_FILE,"PostInit",0x21d,
                           "Invalid vox-exclusive specifier");
    }
    field_3f0=conversation;
    auto* watches=(Unk_SsWatchArray*)info->field_278;
    bool scriptOwnsFacts=false;
    if (info->field_270) {
        field_430=new SsInstance;
        if ((I32)sub_0763720(field_430,info,this,info->field_270,watches)>0) field_430=nullptr;
        else {
            auto* script=field_430 ? sub_0763bc0(field_430) : nullptr;
            bool option=script && script->m_pOptions && (at11<U8>(script->m_pOptions,12)&0x80);
            auto& bits=at11<U32>(this,0x40);
            bits=(bits&0xff5fffff)|0x200000|(option?0x800000:0);
            scriptOwnsFacts=true;
            if (field_430) sub_0768760(field_430);
        }
        if (!field_430)
            sub_0776d40(&g_1642b90,"Failed to init VOX script for %s -- gestures etc. will not play!\n",
                        sub_001eb00(at11<U32>(line,0x1c)));
    }
    RECON_ASSERT(!field_438,"m_pFactDictionary == NULL",VOX_PROCESS_FILE,"PostInit",0x24f);
    if (watches && !scriptOwnsFacts && watches->m_count) {
        U32 capacity=watches->m_capacity;
        field_438=new Unk_SsWatchArray{};
        field_438->m_entries=new Unk_SsWatch[capacity]();
        field_438->m_capacity=capacity;
        RECON_ASSERT(capacity>=watches->m_count,"m_capacity >= other.m_count",
                     "../../shared/src\\corelib/containers/map-array.h","Copy",0xaa);
        field_438->m_count=capacity<watches->m_count ? capacity : watches->m_count;
        memcpy(field_438->m_entries,watches->m_entries,24*field_438->m_count);
    }
    if (active11(field_3f0) && !(at11<U8>(field_3f0.m_pRecord,0x5e)&4)) {
        auto* current=(ConversationHandle*)sub_00282e0(ctrl);
        if (active11(*current) && (at11<U8>(current->m_pRecord,0x5e)&4) &&
            current->sub_06fdc80(owner) && !field_3f0.GetExclusiveTo() &&
            field_3f0.GetNumValidSpeakers()==1)
            field_3f0.AddSpeaker(owner,true);
        else sub_0017c80(g_1565d90,&field_3f0,(const FactDictionary*)watches,owner);
    }
    auto* lambda=at11<Unk_ScriptLambda*>(sub_06fdd60(&field_3f0),24);
    if (lambda) sub_0bbd9e0(lambda,0,nullptr);
    return 0;
}

static Unk_BoxedValue pointer11(void* p) {
    auto arg=value11(0,9);
    sub_0becb40((void**)&arg.m_value,p);
    return arg;
}
static void playerEvent11() {
    Unk_Event event;
    auto* context=GetContextProcess();
    sub_00134e0(&event,0x13011b9c,context?context->m_pHandle:nullptr,context?context->field_8c:0);
    const Unk_BoxedValue params[]={
        value11(0xdd07b9d0,3), value11(0x7f7fffff,6), value11(0x7f7fffff,6),
        value11(0,3), value11(0,5), value11(0xffffffff,3), value11(1,1)
    };
    for (auto& param : params) {
        RECON_ASSERT(event.m_numParams<64,"m_numParams < kMaxFixedParams",
                     "../../shared/src\\ndlib/process/event.h","PushParam",0xb8);
        event.m_params[event.m_numParams++]=param;
    }
    sub_0a72050(&event,(Process*)GetPlayer(0),false);
    sub_0a72680(&event);
}


// @func 0x00019d80
void VoxProcess::vf_1b8() {
    sub_00202a0(&field_3a0);
    if (!vf_1a8()) {
        sub_0a7f5b0(this);
        return;
    }
    auto* owner=(NdGameObject*)Unk_ProcessFromHandle(field_410.m_pRec,field_410.m_id);
    void* ctrl=sub_0023ae0((Character*)owner,0);
    field_428&=~0x20;
    if (owner) {
        auto result=send11(owner->m_pHandle,owner->field_8c,0x1da9f3f4);
        if (sub_0becf20(Unk_AsBoxed(&result),false)) field_428|=0x20;
    }
    float level=1.f;
    if (ctrl) {
        level=__builtin_powf(ctrl11<float>(ctrl,0x130),g_1518428);
        if (level<g_151842c) level=g_151842c;
    }
    if (owner) {
        owner->vf_2b8(0);
        owner->vf_2a8(level);
    }
    if (at11<void*>(&field_440,0) && at11<U32>(&field_440,8))
        sub_08ce1a0(&g_16970f0,&field_440,0x67379a61,level);

    bool wasPlaying=field_12c&1;
    auto* entry=(U8*)field_3a8;
    if (!wasPlaying && (field_428&2)) {
        send11(m_pHandle,field_8c,0x9ae879a5,pointer11(g_1518430));
        send11(m_pHandle,field_8c,0xb9e5ac9f,pointer11(g_1518440));
    }
    if (!(field_428&2)) {
        switch (field_428&0x60) {
        case 0x20:
            send11(m_pHandle,field_8c,0xb9e5ac9f,
                   pointer11(ctrl11<bool>(g_156a488,0x50)?g_1518450:g_1518460));
            field_428|=0x40;
            break;
        case 0x40:
            send11(m_pHandle,field_8c,0xb9e5ac9f,pointer11(g_1518470));
            field_428&=~0x40;
            break;
        }
    }
    bool muted=field_420 && (at11<U8>((void*)field_420,0x24)&1);
    if (g_1622008[11] && owner && !sub_001b080(sub_0a73e90(),owner->m_pHandle,owner->field_8c))
        muted=true;
    auto result=send11(m_pHandle,field_8c,0x9c76647b);
    U32 message=muted ? 0xbb76b2fb : 0x34d09351;
    if ((result.m_type ? (U8)result.m_value : 0)!=muted) {
        send11(m_pHandle,field_8c,message);
        if (live11(field_400.m_pRec,field_400.m_id))
            send11(field_400.m_pRec,field_400.m_id,message);
    }
    Unk_SfxProcess::vf_1b8();
    bool playing=(field_12c&3)==1;
    if (wasPlaying && entry && !playing && (entry[7]&4)) playerEvent11();
    field_428=(field_428&~8)|((field_12c&2)<<2);
    if (owner && playing && owner->field_30==0xa5a63e9b &&
        !ctrl11<bool>(at11<void*>(owner,0x1138),0x1d8) && field_3a0 && field_3a8 &&
        !((at11<U64>(field_3a0,0)|(U64(((U8*)field_3a8)[7])<<42))&0x600000000000ull)) {
        sub_0a7f5b0(this);
    } else if (playing) {
        if (!wasPlaying) {
            if ((field_428&2) && field_3a0 && !(at11<U8>(field_3a0,12)&1)) {
                if (!muted) {
                    auto* sound=sound11(this,0xec859579);
                    if (sound && live11(sound->m_pHandle,sound->field_8c))
                        send11(sound->m_pHandle,sound->field_8c,0x019fe6d8,
                               value11(at11<U32>(g_1629fa8,0x3c),6));
                }
                sub_0a7f5c0(field_400.m_pRec,field_400.m_id);
                auto* sound=sound11(this,0x8c8e1a08,1);
                field_400.m_pRec=sound ? sound->m_pHandle : nullptr;
                field_400.m_id=sound ? sound->field_8c : 0;
                if (live11(field_400.m_pRec,field_400.m_id)) {
                    send11(field_400.m_pRec,field_400.m_id,0x019fe6d8,
                           value11(at11<U32>(g_1629fa8,0x3c),6));
                    send11(field_400.m_pRec,field_400.m_id,message);
                }
            }
            Unk_ProcessHandle handle={m_pHandle,field_8c};
            sub_0030100(g_1568008,field_3bc,owner,field_3c4,0,&field_3a0,handle);
            if (ctrl) sub_002c5c0(ctrl,&field_3a0,sub_0019790(),field_400.m_pRec,field_400.m_id);
        }
        if (ctrl) sub_002c970(ctrl);
    }
    if (field_3a0) {
        U8 slot=at11<U8>(field_3a0,0x14);
        if (slot<=14 && ((1u<<slot)&0x71c0) &&
            (!g_1524a70.field_18 || at11<float>(g_1524a70.field_18,0x60)!=0) &&
            !sub_0014fb0(g_1565d90,0x4eb9055f) && !(field_428&16)) {
            field_428|=16;
            sub_0bedc00("VOX '%s FAILED to acquire sound effect lock\n"
                        "  Add a (wait-dialog-acquire-vox-lock) check just before (say) or (request-dialog)\n","");
        }
    }
}
