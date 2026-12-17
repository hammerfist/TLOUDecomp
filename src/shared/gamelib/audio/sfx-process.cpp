// sfx-process.cpp -- TU 724, 0x6ffed0..0x704d22, 72 functions.
// Original path (assert file string of RefreshSnapshot, 0x700196):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/audio/sfx-process.cpp
// Reconstructed by o55-glib-5.
//
// The sound-effect process.  Names from the type registrations of the static initialiser
// 0x704b90 [N]: "SfxProcess" (parent "Process", factory 0x6ffed0, object 0x320 bytes, heap size
// 0x438, vtable vt_14d81b8, record g_1622050), "SfxProcessSnapshot" (parent "ProcessSnapshot",
// 0xe8 bytes, vtable vt_14d8410, record g_16220f0) and the states "Active" (g_1622180, vtable
// vt_14d8478), "Zombie" (g_16221a0, vt_14d84c0), "Done" (g_16221c0, vt_14d8430), all priority 6.
// The class is declared in unk/sfx-process.h as Unk_SfxProcess (VoxProcess, TU 11, derives from
// it).  The spawn info (vtable vt_14d83b8, 0x220 bytes) has no name in the image; its in-place
// builders (0x702e10 .. 0x7049c0) are written as free functions over placement new because
// other TUs call them through those names (unk/sfx-process.h).
//
// Roles are INFERRED unless tagged; offsets are [V].
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "unk/assert.h"
#include "unk/process.h"
#include "unk/ndlib-util.h"     // Unk_TypeRecord
#include "unk/simd-vec.h"
#include "unk/script.h"         // sub_0bc4d50, sub_0be8610
#include "unk/startup.h"        // g_1524a70
#include "unk/game-object.h"    // Unk_ProcessStateObj, Unk_StateRecord, sub_001b9a0
#include "unk/movie.h"          // sub_07229d0, sub_0722aa0, sub_0722db0 (arm.cpp)
#include "unk/level.h"          // sub_0796840, sub_07e5850, Locator, UnkQ_ helpers
#include "unk/region.h"         // Unk_Region, sub_0807430
#include "unk/sfx-process.h"

void* operator new(size_t size);
void  operator delete(void* p) noexcept;
inline void* operator new(size_t, void* p) noexcept { return p; }

#define SFX_PROCESS_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/audio/sfx-process.cpp"

static_assert(offsetof(Unk_SfxProcess, field_318) == 0x318, "Unk_SfxProcess layout");
static_assert(sizeof(Unk_SfxProcess) == 0x320, "Unk_SfxProcess size");
static_assert(sizeof(Unk_SfxProcessSnapshot) == 0xe8, "Unk_SfxProcessSnapshot size");
static_assert(sizeof(Unk_SoundParams) == 0x140, "Unk_SoundParams size");
static_assert(offsetof(Unk_SfxSpawnInfo, field_1d0) == 0x1d0, "Unk_SfxSpawnInfo layout");
static_assert(sizeof(Unk_SfxSpawnInfo) == 0x220, "Unk_SfxSpawnInfo size");

class Unk_SfxProcess::Active : public Unk_ProcessStateObj
{
public:
    virtual ~Active();          // 0x704b20 / D0 0x704b30 [N]
    virtual void Update();      // 0x704b50
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);   // 0x7002a0 [N]
};

class Unk_SfxProcess::Zombie : public Unk_ProcessStateObj
{
public:
    virtual ~Zombie();          // 0x704b60 / D0 0x704b70 [N]
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);   // 0x7002e0 [N]
};

class Unk_SfxProcess::Done : public Unk_ProcessStateObj
{
public:
    virtual ~Done();            // 0x704af0 / D0 0x704b00 [N]
    virtual void Enter();       // 0x700320
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);   // 0x700330 [N]
};

// Type records and state records (built by the static initialiser below).
__attribute__((aligned(16))) uint8_t g_1622050[0x90];   // "SfxProcess" (declared in unk/sfx-process.h)
Unk_TypeRecord  g_16220f0;   // "SfxProcessSnapshot"
Unk_StateRecord g_1622180;   // "Active"
Unk_StateRecord g_16221a0;   // "Zombie"
Unk_StateRecord g_16221c0;   // "Done"

// Sound-id search of vf_1d8 (0x701870 / 0x7018d0).
static U32      g_16220e0;   // [V] sound id searched for; the initialiser stores 0
static Process* g_16220e8;   // [V] result of the walk

static inline Unk_SoundParams* SpawnParams(Unk_SfxSpawnInfo* p)
{
    return (Unk_SoundParams*)p->m_params;
}

// Clear of a parameter block, inlined in vf_60 (0x700370), sub_0702fc0 and the spawn-info
// constructors [V]: zero, point m_88/m_90 at the block's own storage, then m_80 and the name
// again.  INFERRED helper (an inline member in the original).
static inline void ClearSoundParams(Unk_SoundParams* p)
{
    memset(p, 0, sizeof(*p));
    p->m_88 = &p->m_98;
    p->m_90 = p->m_bc;
    p->m_80 = 0;
    p->m_name[0] = 0;
}

// Stops the playing sound unless flag 2 or 4 says it is stopped already; inlined in vf_158
// (0x7008f0) and the destructor (0x701780) [V].  INFERRED helper.
static inline void StopSound(Unk_SfxProcess* p)
{
    if (p->field_150 != 0 && !(p->field_12c & 6))
        sub_0718fb0(&g_1622210, p->field_150, 0, 0, 0);
    p->field_12c |= 2;
    p->field_150 = 0;
}

static inline __m128 NoPosition()
{
    return _mm_set1_ps(3.40282347e+38f);   // FLT_MAX [V mem_ro 0x110eba0]
}

static inline __m128 IdentityRotation()
{
    return _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);   // [V mem_ro 0x110ebb0]
}

// ===========================================================================
// SfxProcess
// ===========================================================================

// @func 0x006ffed0 sym=_ZL22SfxProcess_TypeFactoryPvS_
// Name: DB 'SfxProcess::$TypeFactory' [string-evidence].
__attribute__((used)) static void* SfxProcess_TypeFactory(void* a, void* pMem)
{
    (void)a;
    if (pMem == NULL)
        pMem = operator new(0x320);
    return new (pMem) Unk_SfxProcess;
}

// @func 0x006fff20
// Checked downcast Process* -> sound process.
Unk_SfxProcess* sub_06fff20(Process* p)
{
    if (p == NULL)
        return NULL;
    if (Unk_TypeRecordIsA(p->field_38, g_1622050)) return (Unk_SfxProcess*)p; // Q14: Return the downcast directly on success.
    return NULL;
}

// @func 0x006fff60
// Const overload of sub_06fff20 (identical code).
const Unk_SfxProcess* sub_06fff60(const Process* p)
{
    if (p == NULL)
        return NULL;
    if (Unk_TypeRecordIsA(p->field_38, g_1622050)) return (const Unk_SfxProcess*)p; // Q14: Return the downcast directly on success.
    return NULL;
}

// @func 0x006fffa0 sym=_ZL30SfxProcessSnapshot_TypeFactoryPvS_
// Name: DB 'SfxProcessSnapshot::$TypeFactory' [string-evidence].
__attribute__((used)) static void* SfxProcessSnapshot_TypeFactory(void* a, void* pMem)
{
    if (pMem == NULL)
        pMem = operator new(0xe8);
    return new (pMem) Unk_SfxProcessSnapshot((Process*)a, StringToStringId("SfxProcessSnapshot", true));
}

// @func 0x00700000
// Same body as vf_170 as a free function.
ProcessSnapshot* sub_0700000(Unk_SfxProcess* p)
{
    return (ProcessSnapshot*)sub_0bebbc0(&g_16220f0, p, NULL);
}

// @func 0x00700020
void* sub_0700020()
{
    return &g_16220f0;
}

// @func 0x00700030
// Checked downcast ProcessSnapshot* -> sound snapshot.
Unk_SfxProcessSnapshot* sub_0700030(ProcessSnapshot* p)
{
    if (p == NULL)
        return NULL;
    if (Unk_TypeRecordIsA(p->m_pTypeRecord, &g_16220f0)) return (Unk_SfxProcessSnapshot*)p; // Q14: Return the downcast directly on success.
    return NULL;
}

// @func 0x00700070
const Unk_SfxProcessSnapshot* sub_0700070(const ProcessSnapshot* p)
{
    if (p == NULL)
        return NULL;
    if (Unk_TypeRecordIsA(p->m_pTypeRecord, &g_16220f0)) return (const Unk_SfxProcessSnapshot*)p; // Q14: Return the downcast directly on success.
    return NULL;
}

// @func 0x007000b0
ProcessSnapshot* Unk_SfxProcess::vf_170()
{
    return (ProcessSnapshot*)sub_0bebbc0(&g_16220f0, this, NULL);
}

// @func 0x007000d0
// Copies the owner's sound name, then the base refresh.
U32 Unk_SfxProcessSnapshot::vf_00(Process* pOwner)
{
    if (pOwner && Unk_TypeRecordIsA(pOwner->field_38, g_1622050)) {
        strncpy(field_64, ((Unk_SfxProcess*)pOwner)->field_158, 0x7f);
        field_64[0x7f] = 0;
    }
    return ProcessSnapshot::vf_00(pOwner);
}

// @func 0x00700140
// Original behaviour kept: without a snapshot the assert fires and the stores below write
// through NULL.
void Unk_SfxProcess::RefreshSnapshot(ProcessSnapshot* pSnapshot)
{
    RECON_ASSERT(pSnapshot, "pSnapshot", SFX_PROCESS_FILE, "RefreshSnapshot", 0x67);
    Unk_SfxProcessSnapshot* s = NULL;
    if (pSnapshot && Unk_TypeRecordIsA(pSnapshot->m_pTypeRecord, &g_16220f0))
        s = (Unk_SfxProcessSnapshot*)pSnapshot;
    s->pad_54 = sub_0722b70(&g_1622210, field_150);   // stream key (+0x54, base tail padding)
    s->field_58 = sub_07229d0(&g_1622210, field_150);
    s->field_5c = sub_0722aa0(&g_1622210, field_150);
    s->field_60 = sub_0722db0(&g_1622210, field_150);
    Process::RefreshSnapshot(pSnapshot);
}

// @func 0x00700230
// Byte +0x37 of the DC entry `id` (module id at game info +0x2f84) when the audio system is
// enabled and the entry has type 0xf9e725b3.  Roles [I].
bool sub_0700230(U8* pOut, StringId32 id)
{
    *pOut = 0;
    if (!sub_07077d0(&g_1622210))
        return false;
    const void* pEntry = sub_0bc4d50(id, *(const U32*)((const U8*)g_1524a70.field_00 + 0x2f84), NULL);
    if (pEntry == NULL)
        return false;
    const U8* pData = ((const U8* const*)pEntry)[1];
    if (((const U32*)pData)[-1] != 0xf9e725b3)
        return false;
    *pOut = pData[0x37];
    return true;
}

// @func 0x007002a0
// Name: DB 'SfxProcess::Active::$StateFactory' [string-evidence].
Unk_ProcessStateObj* Unk_SfxProcess::Active::StateFactory(const Unk_StateRecord* pRecord, void* pMem)
{
    (void)pMem;
    Active* s = new Active;
    s->m_pRecord = pRecord;
    return s;
}

// @func 0x007002d0
// Go to "Active".
void Unk_SfxProcess::vf_58()
{
    sub_0a802a0(this, &g_1622180);
}

// @func 0x007002e0
// Name: DB 'SfxProcess::Zombie::$StateFactory' [string-evidence].
Unk_ProcessStateObj* Unk_SfxProcess::Zombie::StateFactory(const Unk_StateRecord* pRecord, void* pMem)
{
    (void)pMem;
    Zombie* s = new Zombie;
    s->m_pRecord = pRecord;
    return s;
}

// @func 0x00700310
// Go to "Zombie".
void Unk_SfxProcess::vf_188()
{
    sub_0a802a0(this, &g_16221a0);
}

// @func 0x00700320
// Entering "Done" kills the process.
void Unk_SfxProcess::Done::Enter()
{
    sub_0a7f5a0(m_pOwner);
}

// @func 0x00700330
// Name: DB 'SfxProcess::Done::$StateFactory' [string-evidence].
Unk_ProcessStateObj* Unk_SfxProcess::Done::StateFactory(const Unk_StateRecord* pRecord, void* pMem)
{
    (void)pMem;
    Done* s = new Done;
    s->m_pRecord = pRecord;
    return s;
}

// @func 0x00700360
// Go to "Done".
void Unk_SfxProcess::vf_180()
{
    sub_0a802a0(this, &g_16221c0);
}

// @func 0x00700370
// Init: clears the sound state and parameters, no position, identity rotation; names the
// process "sfx-process" when it has no user id; then the base Init.
I32 Unk_SfxProcess::vf_60(Unk_ProcessSpawnInfo* pInfo)
{
    field_150 = 0;
    field_12c = 2;   // [V 0x7003a8] overwritten below (0x70046a); both stores are in the image
    ClearSoundParams((Unk_SoundParams*)field_158);
    field_298 = 0;
    field_d0 = NoPosition();
    field_e0 = _mm_setzero_ps();
    field_f0 = _mm_setzero_ps();
    field_110 = IdentityRotation();
    field_100 = _mm_setzero_ps();
    field_120[0] = 3.40282347e+38f;   // [V] copied from a 12-byte FLT_MAX constant (0x110f144)
    field_120[1] = 3.40282347e+38f;
    field_120[2] = 3.40282347e+38f;
    field_12c = 0;
    m_flags &= ~0x20000u;
    if (field_a8 == 0)
        sub_0a6ef30(this, "sfx-process");
    return Process::vf_60(pInfo);
}

// @func 0x007004a0
// Second init step: copies the spawn info's sound parameters (0xcf10002 when that fails) and
// members.  A region sound (+0x78) takes the region sphere's radius and, without a valid owner
// handle, attaches to the process of the region's spawner at the region tag's attach point
// (the inverse of that locator is kept at +0x100); an unknown sound in a region reports an
// error and ends the init, outside a region it goes to the base slot +0x50.  Otherwise a
// spawn position is used when there is one.  Spawn flag 2 attaches to the owner's level.
I32 Unk_SfxProcess::vf_68(Unk_ProcessSpawnInfo* pInfoBase)
{
    Unk_SfxSpawnInfo* pInfo = (Unk_SfxSpawnInfo*)pInfoBase;
    I32 err = Process::vf_68(pInfoBase);
    if (err > 0)
        return err;
    const bool ok = sub_07060e0((Unk_SoundParams*)field_158, SpawnParams(pInfo), false, true, true);
    field_298 |= pInfo->field_1d0;
    if (!ok)
        return 0xcf10002;
    U32 spawnFlags = pInfo->field_200;
    if (spawnFlags & 0x48)
        field_298 = ((spawnFlags >> 3) & 1) | field_298 | ((spawnFlags >> 1) & 0x20);
    sub_0a6ef30(this, vf_198());
    field_130 = pInfo->field_200;
    field_140 = pInfo->field_210;
    field_138 = (Unk_ProcessHandleRec*)pInfo->field_208;
    field_148 = pInfo->field_218;
    field_14c = pInfo->field_21c;
    if (field_130 & 1)
        field_298 |= 0x10;
    if (field_130 & 0x10)
        field_12c |= 0x2000;
    field_2bc = 1.0f;
    field_2c0 = 1.0f;
    memset(field_2c4, 0, sizeof(field_2c4));
    field_318 = (Unk_Region*)pInfo->field_78;

    const U32 flags = (field_1e0 ? *field_1e0 : 0) | field_298;
    if (field_318) {
        if ((I32)flags < 0) {
            char buf[0x100];
            // UNRESOLVED: the '%s' argument is "" in the image (a name lookup compiled out?).
            snprintf(buf, sizeof(buf),
                     field_1d8 ? "Region sound '%s' not found in sfx metadata!" : "Region sound is undefined!",
                     "");
            buf[0xff] = 0;
            sub_0a7f2f0(this, buf);
            return 0;
        }
        Unk_RegionShape* pShape = field_318->m_pShapes;
        if (pShape && pShape->m_type == 0)
            field_120[2] = ((const float*)&pShape->m_center)[3];   // sphere radius
        EntitySpawner* pSpawner = field_318->m_pSpawner;
        bool noOwner = true;
        Unk_ProcessHandleRec* pRec = field_138;
        if (pRec && field_140 && pRec->m_pProcess)
            noOwner = pRec->m_pProcess->field_8c != field_140;
        if (pSpawner && noOwner) {
            Process* pOwner = sub_0796840(pSpawner);
            if (pOwner) {
                field_138 = pOwner->m_pHandle;
                field_140 = pOwner->field_8c;
                const StringId32 tag = sub_0807430(field_318);
                field_148 = tag;
                field_14c = 3;
                Locator loc = sub_07e5850((Unk_AttachObj*)pOwner, tag);
                const __m128 rot = UnkQ_Conj(loc.m_rot.m);
                const __m128 pos = UnkQ_Rotate(rot, _mm_sub_ps(_mm_setzero_ps(), loc.m_pos.m));
                field_100 = pos;
                field_110 = rot;
                vf_1c8();
            }
        }
    } else if ((I32)flags < 0) {
        vf_50();
        return 0;
    }

    if (field_14c == 0) {
        const __m128 pos = pInfo->field_1e0.m;
        if ((_mm_movemask_ps(_mm_cmpeq_ps(pos, NoPosition())) & 7) != 7) {
            field_12c |= 0x40;
            field_d0 = pos;
            field_100 = pos;
            field_110 = pInfo->field_1f0;
            field_f0 = _mm_setzero_ps();
            vf_1c8();
        }
    }
    if (field_14c)
        field_12c |= 0x20;
    else
        field_12c &= ~0x20u;
    if (field_130 & 2) {
        Process* pOwner = Unk_ProcessFromHandle(field_138, field_140);
        if (pOwner)
            sub_0a7f3f0(this, pOwner->m_pLevel);
    }
    return 0;
}

// @func 0x007008f0
// OnKillProcess: stop the sound, then the base.
void Unk_SfxProcess::vf_158()
{
    StopSound(this);
    Process::vf_158();
}

// @func 0x00700940
// Relocation: the two parameter-block pointers move with the object unless flagged as
// pointing outside it (+0x1dc bits 0 / 1).
void Unk_SfxProcess::vf_10(I64 delta, uintptr_t lo, uintptr_t hi)
{
    const U32 flags = field_1dc;
    if (!(flags & 1)) {
        char* q = (char*)field_1e0;
        if (q < (char*)hi && q >= (char*)lo && q)
            field_1e0 = (U32*)(q + delta);
    }
    if (!(flags & 2)) {
        char* q = (char*)field_1e8;
        if (q < (char*)hi && q >= (char*)lo && q)
            field_1e8 = q + delta;
    }
    Process::vf_10(delta, lo, hi);
}

// @func 0x00701540
U32 Unk_SfxProcess::vf_80()
{
    return 0x18;
}

// @func 0x00701550
// Debug text: ` @{x,y,z}` unless there is no position or flag bit 0 is set.  Nothing is
// written otherwise.
void Unk_SfxProcess::vf_130(char* buf, int size)
{
    __m128 pos = field_d0.m;
    if ((_mm_movemask_ps(_mm_cmpeq_ps(pos, NoPosition())) & 7) == 7)
        return;
    U32 flags = field_1e0 ? *field_1e0 : 0;
    if ((flags | field_298) & 1)
        return;
    float xyz[4];
    _mm_storeu_ps(xyz, pos);
    snprintf(buf, size, " @{%6.2f,%6.2f,%6.2f}", (double)xyz[0], (double)xyz[1], (double)xyz[2]);
    buf[size - 1] = 0;
}

// @func 0x007015d0
// sub_0700230 for the process's sound: the id is the sound id, or the id of the name
// continued from seed 0xb766a143 when the process has a name.
bool sub_07015d0(Unk_SfxProcess* p, U8* pOut)
{
    *pOut = 0;
    if (!sub_07077d0(&g_1622210))
        return false;
    StringId32 id = p->field_1d8;
    const char* name = p->vf_190();
    if (*name)
        id = sub_0be8610(0xb766a143, name, true);
    return sub_0700230(pOut, id);
}

// @func 0x00701690
const char* Unk_SfxProcess::vf_198()
{
    const char* name = vf_190();
    return *name ? name : "";
}

// @func 0x007016b0
// Sets the end time (+0x2c8): now + f seconds of ARM ticks, never 0; 0 when f is 0.
void Unk_SfxProcess::vf_1a0(float f)
{
    U32 t = 0;
    if (f != 0.0f) {
        const I32 rate = sub_070d410(&g_1622210);
        const U32 now = sub_070d3d0(&g_1622210);
        t = (I32)((float)rate * f) + now;
        if (t == 0)
            t = 1;
    }
    field_2c4[1] = t;
}

// @func 0x00701720
bool Unk_SfxProcess::vf_1a8()
{
    if (!sub_07077d0(&g_1622210))
        return false;
    if (!(m_flags & 0x40))
        return false;
    if (field_1e0 == NULL)
        return false;
    if (field_1e8 == NULL)
        return false;
    return sub_0a7fb20(this);
}

// @func 0x00701780 sym=_ZN14Unk_SfxProcessD2Ev
// Name: DB 'SfxProcess::~SfxProcess' [string-evidence].  D0 0x7017e0.
// @func 0x007017e0 sym=_ZN14Unk_SfxProcessD0Ev
Unk_SfxProcess::~Unk_SfxProcess()
{
    StopSound(this);
}

// @func 0x00701850
bool Unk_SfxProcess::vf_1d0()
{
    U32 flags = field_1e0 ? *field_1e0 : 0;
    return ((flags | field_298) & 0x2000000) >> 25;
}

// @func 0x007018d0
// Walk callback of vf_1d8: stops at the sound process (name id 0xf18aaf1b) with spawn flag
// bit 3 playing the searched sound id.
static bool sub_07018d0(Process* p, void* pData)
{
    (void)pData;
    Unk_SfxProcess* s = (Unk_SfxProcess*)p;
    if (p->field_30 == 0xf18aaf1b && (s->field_130 & 8) && s->field_1d8 == g_16220e0) {
        g_16220e8 = p;
        return false;
    }
    return true;
}

// @func 0x00701870
// The sound process (under the SfxTree, g_1769bb0 +0x118) playing this one's sound id; *pOut
// is cleared.
Process* Unk_SfxProcess::vf_1d8(Process** pOut)
{
    if (pOut)
        *pOut = NULL;
    g_16220e8 = NULL;
    g_16220e0 = field_1d8;
    if (g_16220e0 == 0)
        return NULL;
    sub_0a7a750(&g_1769bb0, g_1769bb0.field_118, sub_07018d0, NULL);
    return g_16220e8;
}

// @func 0x00701900
void Unk_SfxProcess::vf_1e0(Process* pObj, Process* p, bool b)
{
    (void)pObj;
    (void)b;
    if (p)
        sub_0a7f5b0(p);
}

// @func 0x00701910
float Unk_SfxProcess::vf_1b0()
{
    return sub_0722960(&g_1622210, field_150);
}

// @func 0x00701930
float sub_0701930(Unk_SfxProcess* p)
{
    return sub_07229d0(&g_1622210, p->field_150);
}

// @func 0x00701950
U32 sub_0701950(Unk_SfxProcess* p)
{
    return sub_0722b70(&g_1622210, p->field_150);
}

// @func 0x00702d50
// Walk callback of sub_0702d30.
static bool sub_0702d50(Process* p, void* pData)
{
    (void)pData;
    if (Unk_TypeRecordIsA(p->field_38, g_1622050))
        ((Unk_SfxProcess*)p)->vf_1e8();
    return true;
}

// @func 0x00702d30
void sub_0702d30()
{
    sub_0a7a750(&g_1769bb0, g_1769bb0.field_118, sub_0702d50, NULL);
}

// @func 0x00702d90
// Reloads the parameters of the sound id; kills the process when the id is gone, the name no
// longer matches or the copy fails.
void Unk_SfxProcess::vf_1e8()
{
    if (field_1d8 != 0) {
        Unk_SoundParams params;
        if (sub_0706c10(&params, field_1d8) && strcmp(vf_190(), params.m_name) == 0 &&
            sub_07060e0((Unk_SoundParams*)field_158, &params, true, false, false))
            return;
    }
    sub_0a7f5b0(this);
}

// ===========================================================================
// Spawn info
// ===========================================================================

// @func 0x00702fc0
void sub_0702fc0(Unk_SfxSpawnInfo* pInfo)
{
    ClearSoundParams(SpawnParams(pInfo));
    pInfo->field_1d0 = 0x80000000;
}

// @func 0x00703050
// Spawn flags (+0x48): bit 0 when the parameter flags have 0x4000000, or 0x400 with byte +0x1b
// of the flags block equal to 1; bit 1 otherwise.
void sub_0703050(Unk_SfxSpawnInfo* pInfo)
{
    const Unk_SoundParams* pp = SpawnParams(pInfo);
    U32 flags = (pp->m_88 ? *pp->m_88 : 0) | pInfo->field_1d0;
    if (flags & 0x400) {
        if ((flags & 0x4000000) || pp->m_b3 == 1)
            pInfo->field_48 |= 1;
        else
            pInfo->field_48 |= 2;
    } else {
        if (flags & 0x4000000)
            pInfo->field_48 |= 1;
        else
            pInfo->field_48 |= 2;
    }
}

static inline Unk_SfxSpawnInfo* NewSfxSpawnInfo(void* pInfo)
{
    return new (pInfo) Unk_SfxSpawnInfo(0xf18aaf1b, g_1769bb0.field_118);
}

// Lookup by sound id (sub_0706c10); not found: cleared block with flag 0x80000000 and the id.
static inline void SetSoundById(Unk_SfxSpawnInfo* p, StringId32 soundId)
{
    if (!sub_0706c10(SpawnParams(p), soundId)) {
        sub_0702fc0(p);
        SpawnParams(p)->m_80 = soundId;
    }
}

static inline void SetSoundByRef(Unk_SfxSpawnInfo* p, const Unk_SfxDcRef* pRef, StringId32 typeId)
{
    if (!sub_07062d0(SpawnParams(p), pRef->m_pData, typeId == 0xf9e725b3 ? pRef->m_pData : NULL, pRef,
                     true))
        sub_0702fc0(p);
}

static inline void SetSoundByParams(Unk_SfxSpawnInfo* p, const Unk_SoundParams* pParams)
{
    if (!sub_07060e0(SpawnParams(p), pParams, false, true, true))
        sub_0702fc0(p);
}

// @func 0x00702e10
void sub_0702e10(Unk_SfxSpawnInfo* pInfo, StringId32 soundId, Unk_ProcessHandle hParent, U32 a5,
                 StringId32 a6, U32 a7)
{
    Unk_SfxSpawnInfo* p = NewSfxSpawnInfo(pInfo);
    p->field_1d0 = 0;
    p->field_1e0 = NoPosition();
    p->field_1f0 = IdentityRotation();
    p->field_200 = a5;
    p->field_208 = (U64)hParent.m_pRec;
    p->field_210 = hParent.m_id;
    p->field_218 = a6;
    p->field_21c = a7;
    SetSoundById(p, soundId);
    sub_0703050(p);
}

// @func 0x007030a0
void sub_07030a0(Unk_SfxSpawnInfo* pInfo, StringId32 soundId, const Unk_Vec4& pos, const Unk_Vec4& rot,
                 U32 flags)
{
    Unk_SfxSpawnInfo* p = NewSfxSpawnInfo(pInfo);
    p->field_1d0 = 0;
    p->field_1e0 = pos;
    p->field_1f0 = rot;
    p->field_200 = flags;
    p->field_208 = 0;
    p->field_210 = 0;
    p->field_218 = 0;
    p->field_21c = 0;
    SetSoundById(p, soundId);
    sub_0703050(p);
}

// @func 0x00703250
void sub_0703250(void* pInfo, StringId32 soundId, Unk_Vec4 pos, uint32_t flags)
{
    Unk_SfxSpawnInfo* p = NewSfxSpawnInfo(pInfo);
    p->field_1d0 = 0;
    p->field_1e0 = pos;
    p->field_1f0 = IdentityRotation();
    p->field_200 = flags;
    p->field_208 = 0;
    p->field_210 = 0;
    p->field_218 = 0;
    p->field_21c = 0;
    SetSoundById(p, soundId);
    sub_0703050(p);
}

// @func 0x007033f0
void sub_07033f0(void* pInfo, StringId32 soundId, uint32_t flags)
{
    Unk_SfxSpawnInfo* p = NewSfxSpawnInfo(pInfo);
    p->field_1d0 = 0;
    p->field_1e0 = NoPosition();
    p->field_1f0 = IdentityRotation();
    p->field_200 = flags;
    p->field_208 = 0;
    p->field_210 = 0;
    p->field_218 = 0;
    p->field_21c = 0;
    SetSoundById(p, soundId);
    sub_0703050(p);
}

// @func 0x00703590
void sub_0703590(Unk_SfxSpawnInfo* pInfo, const Unk_SfxDcRef* pRef, StringId32 typeId,
                 Unk_ProcessHandle hParent, U32 a5, U32 a6, U32 a7)
{
    Unk_SfxSpawnInfo* p = NewSfxSpawnInfo(pInfo);
    p->field_1d0 = 0;
    p->field_1e0 = NoPosition();
    p->field_1f0 = IdentityRotation();
    p->field_200 = a5;
    p->field_208 = (U64)hParent.m_pRec;
    p->field_210 = hParent.m_id;
    p->field_218 = a6;
    p->field_21c = a7;
    SetSoundByRef(p, pRef, typeId);
    sub_0703050(p);
}

// @func 0x00703760
void sub_0703760(Unk_SfxSpawnInfo* pInfo, const Unk_SfxDcRef* pRef, StringId32 typeId, const Unk_Vec4& pos,
                 const Unk_Vec4& rot, U32 flags)
{
    Unk_SfxSpawnInfo* p = NewSfxSpawnInfo(pInfo);
    p->field_1d0 = 0;
    p->field_1e0 = pos;
    p->field_1f0 = rot;
    p->field_200 = flags;
    p->field_208 = 0;
    p->field_210 = 0;
    p->field_218 = 0;
    p->field_21c = 0;
    SetSoundByRef(p, pRef, typeId);
    sub_0703050(p);
}

// @func 0x00703920
void sub_0703920(Unk_SfxSpawnInfo* pInfo, const Unk_SfxDcRef* pRef, StringId32 typeId, const Unk_Vec4& pos,
                 U32 flags)
{
    Unk_SfxSpawnInfo* p = NewSfxSpawnInfo(pInfo);
    p->field_1d0 = 0;
    p->field_1e0 = pos;
    p->field_1f0 = IdentityRotation();
    p->field_200 = flags;
    p->field_208 = 0;
    p->field_210 = 0;
    p->field_218 = 0;
    p->field_21c = 0;
    SetSoundByRef(p, pRef, typeId);
    sub_0703050(p);
}

// @func 0x00703ae0
void sub_0703ae0(Unk_SfxSpawnInfo* pInfo, const Unk_SfxDcRef* pRef, StringId32 typeId, U32 flags)
{
    Unk_SfxSpawnInfo* p = NewSfxSpawnInfo(pInfo);
    p->field_1d0 = 0;
    p->field_1e0 = NoPosition();
    p->field_1f0 = IdentityRotation();
    p->field_200 = flags;
    p->field_208 = 0;
    p->field_210 = 0;
    p->field_218 = 0;
    p->field_21c = 0;
    SetSoundByRef(p, pRef, typeId);
    sub_0703050(p);
}

// @func 0x00703ca0
void sub_0703ca0(Unk_SfxSpawnInfo* pInfo, const Unk_SoundParams* pParams, Unk_ProcessHandle hParent,
                 U32 a5, U32 a6, U32 a7)
{
    Unk_SfxSpawnInfo* p = NewSfxSpawnInfo(pInfo);
    p->field_1d0 = 0;
    p->field_1e0 = NoPosition();
    p->field_1f0 = IdentityRotation();
    p->field_200 = a5;
    p->field_208 = (U64)hParent.m_pRec;
    p->field_210 = hParent.m_id;
    p->field_218 = a6;
    p->field_21c = a7;
    SetSoundByParams(p, pParams);
    sub_0703050(p);
}

// @func 0x00703e60
void sub_0703e60(Unk_SfxSpawnInfo* pInfo, const Unk_SoundParams* pParams, const Unk_Vec4& pos,
                 const Unk_Vec4& rot, U32 flags)
{
    Unk_SfxSpawnInfo* p = NewSfxSpawnInfo(pInfo);
    p->field_1d0 = 0;
    p->field_1e0 = pos;
    p->field_1f0 = rot;
    p->field_200 = flags;
    p->field_208 = 0;
    p->field_210 = 0;
    p->field_218 = 0;
    p->field_21c = 0;
    SetSoundByParams(p, pParams);
    sub_0703050(p);
}

// @func 0x00704020
void sub_0704020(Unk_SfxSpawnInfo* pInfo, const Unk_SoundParams* pParams, const Unk_Vec4& pos, U32 flags)
{
    Unk_SfxSpawnInfo* p = NewSfxSpawnInfo(pInfo);
    p->field_1d0 = 0;
    p->field_1e0 = pos;
    p->field_1f0 = IdentityRotation();
    p->field_200 = flags;
    p->field_208 = 0;
    p->field_210 = 0;
    p->field_218 = 0;
    p->field_21c = 0;
    SetSoundByParams(p, pParams);
    sub_0703050(p);
}

// @func 0x007041d0
void sub_07041d0(Unk_SfxSpawnInfo* pInfo, const Unk_SoundParams* pParams, U32 flags)
{
    Unk_SfxSpawnInfo* p = NewSfxSpawnInfo(pInfo);
    p->field_1d0 = 0;
    p->field_1e0 = NoPosition();
    p->field_1f0 = IdentityRotation();
    p->field_200 = flags;
    p->field_208 = 0;
    p->field_210 = 0;
    p->field_218 = 0;
    p->field_21c = 0;
    SetSoundByParams(p, pParams);
    sub_0703050(p);
}

// @func 0x00704380
// Region sound: the region goes to +0x78; a found sound gets flag 0x800.
void sub_0704380(void* pInfo, uint32_t id, Unk_Region* pRegion, uint32_t flags)
{
    Unk_SfxSpawnInfo* p = NewSfxSpawnInfo(pInfo);
    p->field_1d0 = 0;
    p->field_1e0 = NoPosition();
    p->field_1f0 = IdentityRotation();
    p->field_200 = flags;
    p->field_208 = 0;
    p->field_210 = 0;
    p->field_218 = 0;
    p->field_21c = 0;
    p->field_78 = (U64)pRegion;
    if (sub_0706c10(SpawnParams(p), id))
        p->field_1d0 |= 0x800;
    else {
        sub_0702fc0(p);
        SpawnParams(p)->m_80 = id;
    }
    sub_0703050(p);
}

// @func 0x00704540
// Region vox line: the sound 0xca8f811c with the stream name "%X" of voxLine (flags 0x1000400,
// byte +0xb4 = 100, id 0).  `id` is not read.
void sub_0704540(void* pInfo, uint32_t id, int32_t voxLine, Unk_Region* pRegion, uint32_t flags)
{
    (void)id;
    Unk_SfxSpawnInfo* p = NewSfxSpawnInfo(pInfo);
    p->field_1d0 = 0;
    p->field_1e0 = NoPosition();
    p->field_1f0 = IdentityRotation();
    p->field_200 = flags;
    p->field_208 = 0;
    p->field_210 = 0;
    p->field_218 = 0;
    p->field_21c = 0;
    p->field_78 = (U64)pRegion;
    Unk_SoundParams* pp = SpawnParams(p);
    if (sub_0706c10(pp, 0xca8f811c)) {
        p->field_1d0 |= 0x800;
        char buf[9];
        snprintf(buf, sizeof(buf), "%X", voxLine);
        buf[8] = 0;
        pp->m_98 |= 0x1000400;
        strncpy(pp->m_name, buf, 0x80);
        pp->m_name[0x7f] = 0;
        pp->m_b4 = 100;
        pp->m_80 = 0;
    } else {
        sub_0702fc0(p);
        pp->m_80 = 0xca8f811c;
    }
    sub_0703050(p);
}

// @func 0x00704760
// No sound lookup: the parameters are cleared and the flags are 0.
Unk_SfxSpawnInfo::Unk_SfxSpawnInfo(U64 a, U32 b, StringId32 type, Process* pParent, U32 c, U32 d, U32 e)
    : Unk_SpawnInfo_14ed1f0(type, pParent)
{
    field_1e0 = NoPosition();
    field_1f0 = IdentityRotation();
    field_200 = c;
    field_208 = a;
    field_210 = b;
    field_218 = d;
    field_21c = e;
    ClearSoundParams(SpawnParams(this));
    field_1d0 = 0;
}

// @func 0x00704890
void sub_0704890(Unk_SfxSpawnInfo* pInfo, const Unk_Vec4& pos, const Unk_Vec4& rot, StringId32 type,
                 Process* pParent, U32 c, U32 d, U32 e)
{
    Unk_SfxSpawnInfo* p = new (pInfo) Unk_SfxSpawnInfo(type, pParent);
    p->field_1e0 = pos;
    p->field_1f0 = rot;
    p->field_200 = c;
    p->field_208 = 0;
    p->field_210 = 0;
    p->field_218 = d;
    p->field_21c = e;
    ClearSoundParams(SpawnParams(p));
    p->field_1d0 = 0;
}

// @func 0x007049c0
void sub_07049c0(Unk_SfxSpawnInfo* pInfo, const Unk_Vec4& pos, StringId32 type, Process* pParent, U32 c,
                 U32 d, U32 e)
{
    Unk_SfxSpawnInfo* p = new (pInfo) Unk_SfxSpawnInfo(type, pParent);
    p->field_1e0 = pos;
    p->field_1f0 = IdentityRotation();
    p->field_200 = c;
    p->field_208 = 0;
    p->field_210 = 0;
    p->field_218 = d;
    p->field_21c = e;
    ClearSoundParams(SpawnParams(p));
    p->field_1d0 = 0;
}

// ===========================================================================
// States
// ===========================================================================

// @func 0x00704af0 sym=_ZN14Unk_SfxProcess4DoneD2Ev
// Name: DB 'SfxProcess::Done::~Done' [string-evidence].  D0 0x704b00.
// @func 0x00704b00 sym=_ZN14Unk_SfxProcess4DoneD0Ev
Unk_SfxProcess::Done::~Done()
{
}

// @func 0x00704b20 sym=_ZN14Unk_SfxProcess6ActiveD2Ev
// Name: DB 'SfxProcess::Active::~Active' [string-evidence].  D0 0x704b30.
// @func 0x00704b30 sym=_ZN14Unk_SfxProcess6ActiveD0Ev
Unk_SfxProcess::Active::~Active()
{
}

// @func 0x00704b50
// Per-frame update of the owner (slot +0x1b8).
void Unk_SfxProcess::Active::Update()
{
    ((Unk_SfxProcess*)m_pOwner)->vf_1b8();
}

// @func 0x00704b60 sym=_ZN14Unk_SfxProcess6ZombieD2Ev
// Name: DB 'SfxProcess::Zombie::~Zombie' [string-evidence].  D0 0x704b70.
// @func 0x00704b70 sym=_ZN14Unk_SfxProcess6ZombieD0Ev
Unk_SfxProcess::Zombie::~Zombie()
{
}

// ===========================================================================
// Static initialiser (0x704b90)
// ===========================================================================

static const char kSfxProcessName[] = "SfxProcess";

// @func 0x00704b90 sym=_GLOBAL__sub_I_sfx_process.cpp
static void RegisterSfxProcessTypes()
{
    StringId32 id = StringToStringId(kSfxProcessName, true);
    sub_0beb8e0((Unk_TypeRecord*)g_1622050, (void*)kSfxProcessName, id, SfxProcess_TypeFactory, 0x438,
                StringToStringId("Process", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, g_1622050, g_1520448);

    g_16220e0 = 0;   // [V 0x704c11] INFERRED: dynamic initialiser of the search id

    static const char kSnap[] = "SfxProcessSnapshot";
    id = StringToStringId(kSnap, true);
    sub_0beb8e0(&g_16220f0, (void*)kSnap, id, SfxProcessSnapshot_TypeFactory, 0xe8,
                StringToStringId("ProcessSnapshot", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_16220f0, g_1520448);

    sub_001b9a0(&g_1622180, kSfxProcessName, "Active", Unk_SfxProcess::Active::StateFactory,
                StringToStringId("Active", true), 6);
    sub_001b9a0(&g_16221a0, kSfxProcessName, "Zombie", Unk_SfxProcess::Zombie::StateFactory,
                StringToStringId("Zombie", true), 6);
    sub_001b9a0(&g_16221c0, kSfxProcessName, "Done", Unk_SfxProcess::Done::StateFactory,
                StringToStringId("Done", true), 6);
}
// Q14: internal linkage, so the constructor is inlined into the static initialiser.
namespace {
struct Unk_Init724 { Unk_Init724() { RegisterSfxProcessTypes(); } } s_init724;
}  // namespace

#include "unk/audio-724.h"

template<class T> static T& at724(const void* p,U32 offset) {
    return *(T*)((U8*)p+offset);
}
static const char* ownerName724(Unk_SfxProcess* p) {
    auto* owner=Unk_ProcessFromHandle(p->field_138,p->field_140);
    return owner ? (const char*)owner->vf_30() : "<invalid process>";
}
static bool finite724(__m128 v,int lanes) {
    __m128 mask=_mm_castsi128_ps(_mm_set1_epi32(0x7f800000));
    return !(_mm_movemask_ps(_mm_cmpeq_ps(_mm_and_ps(v,mask),mask))&lanes);
}


// @func 0x007028f0
void Unk_SfxProcess::vf_1c8() {
    __m128 pos=field_d0.m;
    if (!finite724(pos,7)) {
        RECON_ASSERTF(false,"IsFinite(vPosition)",SFX_PROCESS_FILE,"ValidatePositionAndLocator",0x603,
            "Some evil bastard set sfx m_position to INF/QNaN: sound=\"%s\", gameobj=\"%s\",\n"
            "***            position=(%f, %f, %f, %f)",vf_198(),ownerName724(this),pos[0],pos[1],pos[2],1.);
        field_d0=_mm_setzero_ps();
    }
    pos=field_100.m;
    if (!finite724(pos,7)) {
        RECON_ASSERTF(false,"IsFinite(vLocPosition)",SFX_PROCESS_FILE,"ValidatePositionAndLocator",0x627,
            "Some evil bastard set sfx m_loc position to INF/QNaN: sound=\"%s\", gameobj=\"%s\",\n"
            "***            position=(%f, %f, %f, %f)",vf_198(),ownerName724(this),pos[0],pos[1],pos[2],1.);
        field_100=_mm_setzero_ps();
    }
    auto rot=field_110.m;
    if (!finite724(rot,15)) {
        RECON_ASSERTF(false,"IsFinite(vLocRotation)",SFX_PROCESS_FILE,"ValidatePositionAndLocator",0x64b,
            "Some evil bastard set sfx m_loc rotation to INF/QNaN: sound=\"%s\", gameobj=\"%s\",\n"
            "***            rotation=(%f, %f, %f, %f)",vf_198(),ownerName724(this),rot[0],rot[1],rot[2],rot[3]);
        field_110=IdentityRotation();
    }
}


// @func 0x00702520
void Unk_SfxProcess::vf_1c0() {
    if (!vf_1a8()) {
        sub_0a7f5b0(this);
        return;
    }
    if (field_12c&0x40) return;
    if (field_318 && !field_14c) {
        auto* shape=at724<U8*>(field_318,0x28);
        if (!shape || at724<U16>(shape,0x10)) return;
        // Inline 0x805990 to preserve the bool forwarded by 0x807230 in AL.
        Locator inverse;
        if (!sub_0807230(field_318,&inverse)) return;
        auto rot=UnkQ_Conj(inverse.m_rot.m);
        auto pos=UnkQ_Rotate(rot,_mm_sub_ps(_mm_setzero_ps(),inverse.m_pos.m));
        field_d0=_mm_add_ps(UnkQ_Rotate(rot,_mm_loadu_ps((float*)(shape+32))),pos);
        field_100=field_d0;
        field_110=rot;
        vf_1c8();
        return;
    }
    if ((field_12c&0x28)!=0x20) return;
    auto* owner=Unk_ProcessFromHandle(field_138,field_140);
    if (!owner) {
        field_12c|=8;
        return;
    }
    if (!(field_12c&0x1000)) field_f0=at724<Unk_Vec4>(owner,0x230);
    if (field_14c) {
        if (field_14c==3 && field_148 && sub_07dea90(owner)) {
            auto* data=(Unk_AnimData*)sub_07dea90(owner);
            auto* cache=&at724<Unk_AnimDataSub28>(data,0x28);
            U16 count=at724<U16>(cache->m_00,12);
            I16 index=data->FindJointIndex(field_148);
            if (index>=0 && index<count) {
                auto* loc=sub_09f6a80(cache,index);
                field_100=loc[0];
                field_110=loc[1];
                vf_1c8();
                field_12c|=16;
            } else vf_198();
        } else {
            Locator loc;
            bool found=true;
            if (field_14c==2 && field_148) {
                Unk_AttachIndex index(255);
                found=sub_0a053b0(sub_07e05f0(owner),&index,field_148);
                if (found) loc=GetLocator(sub_07e05f0(owner),index);
            } else loc=at724<BoundFrame>(owner,0xd0).GetLocatorWs();
            if (found) {
                field_100=loc.m_pos;
                field_110=loc.m_rot;
                field_12c|=16;
                vf_1c8();
            } else vf_198();
        }
    }
    if (!(field_12c&16)) return;
    field_d0=_mm_add_ps(UnkQ_Rotate(field_110.m,field_e0.m),field_100.m);
    if (field_130&4)
        field_d0=_mm_add_ps(field_d0.m,_mm_set_ps(.05f,0.f,.05f,0.f));
    vf_1c8();
}

static void reply724(Unk_Event* event,U32 type,U32 bits) {
    event->m_response.m_value=bits;
    event->m_response.m_type=type;
}
static void replyFloat724(Unk_Event* event,float value) {
    U32 bits;
    memcpy(&bits,&value,4);
    reply724(event,6,bits);
}


// @func 0x007009a0
void Unk_SfxProcess::vf_78(Unk_Event* event) {
    const auto& first=event->m_numParams>0 ? event->m_params[0] : g_17697c0;
    const auto& second=event->m_numParams>1 ? event->m_params[1] : g_17697c0;
    U32 key=first.m_value;
    switch (event->m_message) {
    case 0x327df4a9:
        field_2bc=at724<float>(&first,0);
        field_12c|=0x200;
        break;
    case 0x94e8c1a4:
        if (field_12c&0x40) {
            field_12c&=~0x40;
            field_d0=_mm_set1_ps(__FLT_MAX__);
            vf_1c0();
        }
        break;
    case 0x9611633d:
        field_12c|=0x2000;
        break;
    case 0x98d1427e:
        field_120[1]=at724<float>(&first,0);
        break;
    case 0xf4e74c83:
        field_12c|=0x40;
        field_d0=field_100=_mm_loadu_ps((const float*)first.m_value);
        field_110=IdentityRotation();
        vf_1c8();
        break;
    case 0x019fe6d8:
        field_120[0]=at724<float>(&first,0);
        break;
    case 0x020cd8c3:
        if (field_150 && !(field_12c&6))
            sub_0721dd0(&g_1622210,field_150,6,at724<float>(&first,0),0.f);
        field_12c|=2;
        break;
    case 0xb9e5ac9f:
    case 0x9ae879a5:
        if (void* data=Unk_AsBoxed(&first)->GetPointer()) {
            bool upper=event->m_message==0xb9e5ac9f;
            memcpy(pad_29c+(upper?16:0),data,16);
            field_12c|=upper ? 0x100 : 0x80;
        }
        break;
    case 0xbb76b2fb:
        field_12c|=0xc000;
        break;
    case 0xc3564d6e:
        if (field_150) {
            sub_0718fb0(&g_1622210,field_150,1,0,0);
            field_150=0;
        }
        field_12c|=6;
        sub_0a7f5b0(this);
        break;
    case 0x1d93c87d:
    case 0x0a7c52c1: {
        I32 value=0;
        if (key<8) {
            if (event->m_message==0x1d93c87d) {
                sub_0722360(&g_1622210,field_150,&value,key);
                at724<U8>(this,0x2cc+key)=value;
            } else {
                sub_0722290(&g_1622210,field_150,&value,key,second.m_value);
                at724<U8>(this,0x2cc+key)=second.m_value;
            }
            field_12c&=~(0x1000000u<<key);
        }
        reply724(event,2,value);
        break;
    }
    case 0x2c3c4b24:
        replyFloat724(event,vf_1b0());
        break;
    case 0x2e0270f5: {
        U32 index=event->m_numParams>0 ? key : g_1512a38->m_value;
        if (index<8) {
            at724<U8>(this,0x2cc+index)=event->m_numParams>1 ? second.m_value : g_1512a38->m_value;
            field_12c|=0x1000000u<<index;
        }
        break;
    }
    case 0x9c76647b:
        reply724(event,1,(field_12c>>14)&1);
        break;
    case 0xa75e1fee: {
        auto v=_mm_loadu_ps((const float*)first.m_value);
        field_e0=v;
        if (!finite724(v,7)) {
            RECON_ASSERTF(false,"IsFinite(vLocalPos)",SFX_PROCESS_FILE,"EventHandler",0x242,
                "Some evil bastard sent an INF/QNaN set-ls-position event: sound=\"%s\", gameobj=\"%s\",\n"
                "***            set position=(%f, %f, %f, %f)",vf_198(),ownerName724(this),v[0],v[1],v[2],0.);
            field_e0=_mm_setzero_ps();
        }
        break;
    }
    case 0x09702065: {
        field_12c|=0x1000;
        auto v=_mm_loadu_ps((const float*)first.m_value);
        field_f0=v;
        if (!finite724(v,7)) {
            RECON_ASSERTF(false,"IsFinite(vVelocity)",SFX_PROCESS_FILE,"EventHandler",0x219,
                "Some evil bastard sent an INF/QNaN set-velocity event: sound=\"%s\", gameobj=\"%s\",\n"
                "***            set position=(%f, %f, %f, %f)",vf_198(),ownerName724(this),v[0],v[1],v[2],0.);
            field_f0=_mm_setzero_ps();
        }
        break;
    }
    case 0x1b734328:
        field_120[2]=at724<float>(&first,0);
        break;
    case 0xc799f880:
        if (field_150 && !(field_12c&6)) sub_0718fb0(&g_1622210,field_150,0,0,0);
        field_12c|=2;
        break;
    case 0xe4417ed5: {
        I32 slot=-1;
        if (key) {
            for (I32 i=0;i<8;++i) {
                U32 id=at724<U32>(this,0x2f4+4*i);
                if (id==key) { slot=i; break; }
                if (!id && slot<0) slot=i;
            }
        }
        float value=-1.f;
        if (slot>=0) {
            value=at724<float>(&second,0);
            at724<float>(this,0x2d4+slot*4)=value;
            at724<U32>(this,0x2f4+slot*4)=key;
            field_12c|=0x10000u<<slot;
        }
        replyFloat724(event,value);
        break;
    }
    case 0xf47c1a14:
        field_2c0=at724<float>(&first,0);
        field_2c4[0]=second.m_value;
        field_12c|=0x400;
        break;
    case 0x34d09351:
        field_12c=(field_12c&~0xc000)|0x8000;
        break;
    case 0x697fad42:
        if (field_12c&0x1000) {
            field_12c&=~0x1000;
            field_f0=_mm_set1_ps(__FLT_MAX__);
        }
        break;
    case 0x2fb8b210:
        reply724(event,1,(((field_1e0 ? *field_1e0 : 0)|field_298)>>4)&1);
        break;
    }
}


// @func 0x00701970
void Unk_SfxProcess::vf_1b8() {
    if (!vf_1a8()) {
        sub_0a7f5b0(this);
        return;
    }
    auto* config=field_1e0;
    U32 flags=(config ? *config : 0)|field_298;
    if (field_2c4[1] && (I32)sub_070d3d0(&g_1622210)>(I32)field_2c4[1]) {
        sub_0a7f5b0(this);
        return;
    }
    bool detached=field_130&8;
    if (!detached) vf_1c0();
    bool inactive=field_318 && (at724<U8>(field_318,14)&1);
    bool ready=sub_07077d0(&g_1622210);
    bool lost=field_12c&8;
    bool gated=(field_130&16) && !(field_12c&0x2000);
    bool playing=sub_0718ff0(&g_1622210,field_150);
    bool loop=(flags&16)||(field_130&1);
    bool stopped=field_12c&6;
    bool stop=(lost||inactive||gated)&&playing;
    bool retry=loop && !detached && !stopped && !stop && !lost && ready;
    bool start=!stopped && ready && !inactive && !((field_12c&1) && (playing||!retry));
    if (!((flags|field_12c)&1) && (_mm_movemask_ps(_mm_cmpeq_ps(field_d0.m,NoPosition()))&7)==7) {
        vf_198();
        if (loop) vf_188();
        else sub_0a7f5b0(this);
        return;
    }
    if (start) {
        if (field_12c&1) field_298|=0x20000000;
        field_12c|=1;
        bool transfer=vf_1d0();
        Unk_SoundPlayArgs args={0xffff,2};
        field_150=sub_0719040(&g_1622210,(Unk_SoundParams*)field_158,field_298,&args,
                              detached||transfer,{m_pHandle,field_8c},{field_138,field_140});
        if (!field_150) {
            if (!retry) {
                sub_0a7f5b0(this);
                return;
            }
        } else {
            if (field_130&32) sub_0722050(&g_1622210,field_150,true);
            if (detached) {
                U32 command[8]={0x24000,0,0x7f7fffff,0,0x7f7fffff};
                sub_0719d20(&g_1622210,field_150,command);
            } else if (transfer) {
                Process* owner=nullptr;
                auto* old=(Unk_SfxProcess*)vf_1d8(&owner);
                bool moved=old && old!=this && sub_0722f10(&g_1622210,field_150,old->field_150);
                if (moved) {
                    old->field_150=0;
                    sub_0718fb0(&g_1622210,field_150,3,0,0);
                }
                vf_1e0(owner,old,moved);
            }
        }
    }
    if (!stopped && stop) {
        field_150=sub_0718fb0(&g_1622210,field_150,0,0,0);
        field_12c|=2;
    }
    if (!detached && field_150) {
        if ((field_12c&0x80) && sub_0721ec0(&g_1622210,field_150,pad_29c)) field_12c&=~0x80;
        if ((field_12c&0x100) && sub_0721fc0(&g_1622210,field_150,pad_29c+16)) field_12c&=~0x100;
        for (I32 i=0;i<8;++i) {
            U32 bit=0x1000000u<<i;
            if (!(field_12c&bit)) continue;
            sub_07220e0(&g_1622210,field_150,i,at724<int8_t>(this,0x2cc+i));
            field_12c&=~bit;
        }
        for (I32 i=0;i<8;++i) {
            U32 bit=0x10000u<<i;
            if (!(field_12c&bit)) continue;
            sub_07224f0(&g_1622210,field_150,at724<U32>(this,0x2f4+i*4),at724<float>(this,0x2d4+i*4));
            field_12c&=~bit;
        }
        if ((field_12c&0x8000) && sub_0718fb0(&g_1622210,field_150,8-((field_12c>>14)&1),0,0))
            field_12c&=~0x8000;
        if (flags&1) {
            U32 command[8]={0x24000};
            memcpy(command+2,&field_120[0],4);
            memcpy(command+4,&field_120[1],4);
            field_150=sub_0719d20(&g_1622210,field_150,command);
        } else if ((_mm_movemask_ps(_mm_cmpeq_ps(field_d0.m,NoPosition()))&7)!=7) {
            vf_1c8();
            U32 command[24]={0x1068001};
            memcpy(command+2,&field_120[0],4);
            memcpy(command+4,&field_120[1],4);
            memcpy(command+8,&field_d0,16);
            memcpy(command+12,&field_110,16);
            memcpy(command+16,&field_f0,16);
            memcpy(command+20,&field_120[2],4);
            field_150=sub_0719d20(&g_1622210,field_150,command);
            if (field_150 && config[4] && !(field_12c&0x800)) {
                field_12c|=0x800;
                sub_070bc70(&g_1622210,config[4],&field_d0,Unk_ProcessFromHandle(field_138,field_140),0);
            }
        }
        if ((field_12c&0x200) && sub_0721dd0(&g_1622210,field_150,4,field_2bc,0.f))
            field_12c&=~0x200;
        if ((field_12c&0x400) && sub_0721dd0(&g_1622210,field_150,5,field_2c0,at724<float>(field_2c4,0)))
            field_12c&=~0x400;
    }
    bool active=sub_0718ff0(&g_1622210,field_150);
    field_12c&=~0x2000;
    if (!retry && !active) vf_180();
}
