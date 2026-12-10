// vox-process.cpp -- TU 11, 0x184d0..0x1be52, 44 functions (41 reconstructed here).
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
// Not reconstructed (too large for this pass; claims released): 0x186e0 (vf_68, 3683 bytes),
// 0x19d80 (vf_1b8, 4864 bytes), 0x1b250 (vf_158, 1531 bytes).  They are declared in the class
// below so the vtable is complete.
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
    virtual I32  vf_68(Unk_ProcessSpawnInfo* pInfo);               // 0x186e0 NOT RECONSTRUCTED (3683 bytes)
    virtual void vf_78(Unk_Event* pEvent);                         // 0x197b0 event handler
    virtual U32  vf_80();                                          // 0x19a20
    virtual void vf_130(char* buf, int size);                      // 0x19c80 debug text
    virtual void vf_158();                                         // 0x1b250 NOT RECONSTRUCTED (1531 bytes)
    virtual ProcessSnapshot* vf_170();                             // 0x19550
    virtual void RefreshSnapshot(ProcessSnapshot* pSnapshot);      // 0x19590 [N assert function]
    virtual void vf_180();                                         // 0x1b9c0 go to "Done"
    virtual const char* vf_198();                                  // 0x19d70
    virtual void vf_1b8();                                         // 0x19d80 NOT RECONSTRUCTED (4864 bytes)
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
    return Unk_TypeRecordIsA(p->field_38, &g_1566048) ? (VoxProcess*)p : NULL;
}

// @func 0x000185e0
// INFERRED: const overload of sub_00185a0 (identical code, no references).
const VoxProcess* sub_00185e0(const Process* p)
{
    if (p == NULL)
        return NULL;
    return Unk_TypeRecordIsA(p->field_38, &g_1566048) ? (const VoxProcess*)p : NULL;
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
    return Unk_TypeRecordIsA(p->m_pTypeRecord, &g_15660f8) ? (VoxProcessSnapshot*)p : NULL;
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

// @func 0x0001b1b0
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
// Callback used by vf_158 (0x1b250, not reconstructed): unless b, pass p+0x20 to the dialog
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
    return Unk_TypeRecordIsA(p->m_pTypeRecord, &g_15660f8) ? (const VoxProcessSnapshot*)p : NULL;
}

// @func 0x0001bc00
// Unk_SfxProcess slot +0x190 (an inline of the sound-process header emitted in this TU; the
// SfxProcess vtable points here too).
char* Unk_SfxProcess::vf_190()
{
    return field_158;
}

// @func 0x0001bc10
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

// Static block 0x1565f60 (0x58 bytes), read only by vf_158 (0x1b250, not reconstructed):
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
static struct Unk_Init11 { Unk_Init11() { RegisterVoxProcessTypes(); } } s_init11;
