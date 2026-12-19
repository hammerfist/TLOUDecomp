// process-light.cpp
//
// TU 1189, 32 functions, 0x00a5ca90 .. 0x00a60596.
// Original path (assert file string of the TU):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/lights/process-light.cpp
//
// What it is: ProcessDynLight, an NdGameObject driving one dynamic light of the level's static
// light table, with states "On" (fade in, optional sounds and a particle) and "Off" (fade out,
// optional sound); mode 0xe8b3d8ff alternates the two on timers.  The destructor writes the
// light's current values back into the static table record.  Also a deferred kill list of up
// to 8 process handles (sub_0a5cc70 / sub_0a5ccc0).
// Init (vf_60) reads the spawner properties or a description record; sub_0a5e9a0 is the per-frame
// update: script light functions (TU 1192), the animation of the light skeleton, then a game light
// or the static table record.
//
// Names with image evidence: ProcessDynLight, NdGameObject, states On / Off (type and state
// registrations in the static initialiser 0xa60430); Init (assert function name in 0xa5cd50).
// Everything else is sub_/vf_/field_/INFERRED.  Class declaration: src/include/unk/ndlib-fx.h.
//
// Reconstructed by o55-ndfx-2; Init (0xa5cd50), sub_0a5e2b0 and sub_0a5e9a0 by render-90.
#include <stddef.h>
#include <stdint.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "unk/nd-tu-statics.h"
#include "unk/process.h"
#include "unk/ndlib-util.h"     // StringToStringId, BoxedValue, sub_0bed100
#include "unk/script.h"         // LookupPointer
#include "unk/sfx-process.h"    // sub_0703250
#include "unk/simd-vec.h"
#include "unk/game-object.h"
#include "unk/ndlib-fx.h"
#include "unk/anim-layer.h"       // sub_09d14d0, sub_09d7100, sub_09dd7e0
#include "unk/assert.h"
#include "unk/camera.h"           // sub_074a020
#include "unk/corelib-memory.h"   // sub_0c81090
#include "unk/joint-modifiers.h"  // sub_0a74fc0, UnkLoc_Transform / UnkLoc_Untransform
#include "unk/level.h"            // EntitySpawner, Level, property lookups
#include "unk/mat33.h"            // sub_0c73ab0
#include "unk/memory.h"           // sub_0c6f700
#include "unk/ndphys.h"           // Unk_ArtSkel, Unk_RsxSkel
#include "unk/render.h"           // MsgSetThreadChannel
#include "unk/startup.h"          // g_1524a70, sub_0c6acc0, sub_0c84a70
#include "unk/state-script.h"     // Unk_ScriptPointer

void* operator new(size_t size);
void  operator delete(void* p) noexcept;
inline void* operator new(size_t, void* p) noexcept { return p; }

static const char kFile[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/lights/process-light.cpp";

Unk_TypeRecord    g_1757c00;     // "ProcessDynLight"
Unk_StateRecord   g_1757c90;     // ProcessDynLight "On", priority 6
Unk_StateRecord   g_1757cb0;     // ProcessDynLight "Off", priority 6
Unk_ProcessHandle g_1757b70[8];
I32               g_1757bf0;

// @func 0x00a5ca90 sym=_ZL11sub_0a5ca90PcmPKcz
// @func 0x00a5cb50 sym=_ZL11sub_0a5cb50PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a5ca90, sub_0a5cb50)

// INFERRED: view of the ProcessDynLight fields that the class declaration in unk/ndlib-fx.h still
// keeps as padding (same object, same offsets); only fields not declared there are named here.
// To be folded into the class by its owner.  Offsets [V 0xa5cd50, 0xa5e2b0, 0xa5e9a0]; roles [I].
struct Unk_DynLightFields
{
    U8                   pad_000[0x404];
    float                field_404;      // +0x404 cone angle in degrees; 0: no cone
    float                field_408;      // +0x408 inner cone angle in degrees (static type 0xd3ff3c40)
    float                field_40c;      // +0x40c property 0x7a26d6dc
    U32                  pad_410;
    float                field_414;      // +0x414 intensity
    U8                   pad_418[8];
    Unk_Vec4             field_420;      // +0x420 colour
    U32                  pad_430;
    float                field_434;      // +0x434 no update beyond this distance from the camera; <= 0: none
    float                field_438;      // +0x438 time offset in seconds; -1: random in [0, 100)
    U8                   pad_43c[8];
    U8                   field_444;      // +0x444 property 0x77ae3d26
    U8                   pad_445;
    U8                   field_446;      // +0x446 property 0x949ff026, copied to the game light's +0x130
    U8                   field_447;      // +0x447 property 0xec6b6f79: follow the spawner every update
    U8                   field_448;      // +0x448 cleared by Init, copied to the game light's +0x133
    U8                   pad_449[0xf];
    float                field_458;      // +0x458 creation time in seconds
    U8                   field_45c;      // +0x45c static light index out of range
    U8                   pad_45d[0x93];
    Locator              field_4f0;      // +0x4f0 world locator of the last update
    U8                   pad_510[0x18];
    float                field_528[4];   // +0x528 light function parameters
    float                field_538;      // +0x538 copied to the game light's +0x100
    float                field_53c;      // +0x53c copied to the game light's +0x104
    float                field_540;      // +0x540 copied to the game light's +0x108
    StringId32           field_544;      // +0x544 animation of the light skeleton
    bool                 field_548;      // +0x548 the animation drives: position
    bool                 field_549;      // +0x549 rotation
    bool                 field_54a;      // +0x54a colour
    bool                 field_54b;      // +0x54b intensity
    bool                 field_54c;      // +0x54c field_40c
    bool                 field_54d;      // +0x54d cone angles
    bool                 field_54e;      // +0x54e flag field_410
    bool                 field_54f;      // +0x54f not read in this TU
    Unk_ArtSkel*         field_550;      // +0x550 light skeleton (SID 0xf741ca7f)
    U8                   pad_558[8];
    Locator              field_560;      // +0x560 locator of the animation's first frame
    U8                   field_580;      // +0x580 property 0xc9ce72e4: flag 0x200 of the static record
    U8                   pad_581[0x1f];
};
static_assert(sizeof(Unk_DynLightFields) == sizeof(ProcessDynLight), "ProcessDynLight view size");
static_assert(offsetof(Unk_DynLightFields, field_4f0) == 0x4f0, "ProcessDynLight view");
static_assert(offsetof(Unk_DynLightFields, field_560) == 0x560, "ProcessDynLight view");

// INFERRED: view of a static light record with the fields Unk_StaticLightRec lacks
// (0x48-byte kind: up to +0x44; the 0x3c-byte kinds end after +0x38).
struct Unk_StaticLightRecView
{
    Unk_Float3 m_00;   // +0x00 [V] colour
    Unk_Float3 m_0c;   // +0x0c [V] position
    Unk_Float3 m_18;   // +0x18 [V] direction
    Unk_Float3 m_24;   // +0x24 [V] same value as m_0c
    U32        m_30;   // +0x30 [V] flags: 0x8, 0x10 (intensity > 0), 0x200; 0x8000: not updated
    float      m_34;   // +0x34 [V]
    float      m_38;   // +0x38 [V] intensity
    float      m_3c;   // +0x3c [V] type 0xd3ff3c40: cone angle in radians
    float      m_40;   // +0x40 [V] type 0xd3ff3c40: inner cone angle in radians
    U32        m_44;   // +0x44 [V] type 0xd3ff3c40: cleared
};

// Light description read by sub_0a5e2b0 (DC data, spawn info +0x28).  Offsets [V], roles [I].
struct Unk_DynLightScriptDesc
{
    float      m_00;         // +0x00 field_404
    float      m_04;         // +0x04 field_40c
    I32        m_08;         // +0x08 != 0: field_410
    float      m_0c;         // +0x0c field_414
    Unk_Vec4   m_10;         // +0x10 field_420
    float      m_20;         // +0x20 fade time in seconds
    StringId32 m_24;         // +0x24 field_440
    float      m_28;         // +0x28 field_434
    U8         m_2c;         // +0x2c field_444
    U8         m_2d;         // +0x2d field_445
    U8         pad_2e[2];
    StringId32 m_30;         // +0x30 light function set
    float      m_34[4];      // +0x34 field_528
    float      m_44;         // +0x44 field_438
    float      m_48;         // +0x48 field_498
    StringId32 m_4c;         // +0x4c field_49c
    StringId32 m_50;         // +0x50 field_4a0
    float      m_54;         // +0x54 field_4ac
    StringId32 m_58;         // +0x58 field_4a8
    StringId32 m_5c;         // +0x5c field_4a4
    Unk_Vec4   m_60;         // +0x60 particle offset
    float      m_70[3];      // +0x70 particle rotation axis
    float      m_7c;         // +0x7c particle rotation angle in degrees
    U8         m_80;         // +0x80 field_446
    U8         pad_81[3];
    float      m_84[3];      // +0x84 field_538, field_53c, field_540
    StringId32 m_90;         // +0x90 field_544
    bool       m_94[8];      // +0x94 field_548 .. field_54f
};
static_assert(offsetof(Unk_DynLightScriptDesc, m_94) == 0x94, "Unk_DynLightScriptDesc layout");

// Light function set looked up through field_510: one function per channel, NULL when the
// channel has none [V 0xa5ed06..0xa5eefe].
struct Unk_DcLightFunc
{
    U8           m_type;     // +0x00 [V]
    U8           pad_01[7];
    const float* m_pData;    // +0x08 [V] 16 bytes copied (half floats, see TU 1192)
    U32          m_10;       // +0x10 [V]
};
struct Unk_DcLightFuncSet
{
    const Unk_DcLightFunc* m_funcs[12];
};

// Entry of the light skeleton's joint-name table (Unk_ArtSkel +0x38); the float channels follow
// the joints.  [V 0xa5e030]
struct Unk_SkelNameEntry
{
    U32         m_id;        // +0x00
    U32         pad_04;
    const char* m_name;      // +0x08 [V] text with a '.'; the part after it selects the channel
};

// --- INFERRED helpers (inlined in the image) ---

static inline Unk_DynLightFields* Fields(ProcessDynLight* p) { return (Unk_DynLightFields*)p; }

static inline Unk_StaticLightEntry* StaticLightEntries()
{
    return (Unk_StaticLightEntry*)(g_179fe00 + 0x668);
}

static inline bool IsHandleLive(const Unk_ProcessHandleRec* pRec, U32 id)
{
    return pRec != NULL && id != 0 && pRec->m_pProcess != NULL && pRec->m_pProcess->field_8c == id;
}

// Spawner properties with a default.
static inline float PropFloat(const EntitySpawner* pSpawner, StringId32 key, float def)
{
    const Unk_EntityDbValue* v = sub_079ea80(pSpawner->m_pProps, key);
    return v ? sub_079ebe0(v, &def) : def;
}
static inline I32 PropInt(const EntitySpawner* pSpawner, StringId32 key, I32 def)
{
    const Unk_EntityDbValue* v = sub_079ea80(pSpawner->m_pProps, key);
    return v ? sub_079eb40(v, &def) : def;
}
static inline bool PropBool(const EntitySpawner* pSpawner, StringId32 key, bool def)
{
    const Unk_EntityDbValue* v = sub_079ea80(pSpawner->m_pProps, key);
    return v ? sub_079eb50(v, &def) : def;
}
static inline StringId32 PropStringId(const EntitySpawner* pSpawner, StringId32 key, StringId32 def)
{
    const Unk_EntityDbValue* v = sub_079ea80(pSpawner->m_pProps, key);
    return v ? sub_079eba0(v, &def) : def;
}
static inline const char* PropString(const EntitySpawner* pSpawner, StringId32 key, const char* def)
{
    const Unk_EntityDbValue* v = sub_079ea80(pSpawner->m_pProps, key);
    return v ? sub_079ebd0(v, &def) : def;
}
static inline Unk_Vec4 PropVec4(const EntitySpawner* pSpawner, StringId32 key, __m128 defValue)
{
    Unk_Vec4 def(defValue);
    const Unk_EntityDbValue* v = sub_079ea80(pSpawner->m_pProps, key);
    if (v != NULL)
        return sub_079ec10(v, &def);
    return def;
}

// Point the light function set at symbol `id`.  The message prints an empty string, not the id [V].
static inline void SetLightFuncs(Unk_ScriptPointer* pDst, StringId32 id)
{
    Unk_ScriptPointer ptr;
    ptr.m_ptr = NULL;
    ptr.m_loadCount = -1;
    ptr.m_id = id;
    ptr.m_pInfo = NULL;
    sub_002e8f0(&ptr);
    *pDst = ptr;
    if (Unk_ScriptPointerGet(pDst) == NULL) {
        MsgSetThreadChannel(6);
        sub_0c84a70("ERROR: COULD NOT FIND SCRIPT %s FOR EVALUATOR!\n", "");
    }
}

static inline __m128 IdentityRot() { return _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f); }

template <int kLane>
static inline void SetLane(__m128* v, float f)
{
    *v = _mm_blend_ps(*v, _mm_set1_ps(f), 1 << kLane);
}

// Evaluate the float channels of the light animation at `phase` (root transform: identity).
static inline void EvalLightAnim(const Unk_ArtSkel* pSkel, const Unk_9f99e0_Entry* pAnim,
                                 float* pChannels, float phase)
{
    Unk_Mat44 xform;
    xform.row[0] = _mm_setr_ps(1.0f, 0.0f, 0.0f, 0.0f);
    xform.row[1] = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
    xform.row[2] = _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f);
    xform.row[3] = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
    // Unk_ArtSkel and Unk_AnimSkelInfo are two declarations of the same skeleton item.
    sub_09dd7e0(&xform, (const Unk_AnimSkelInfo*)pSkel, pAnim, NULL, NULL, NULL, pChannels, false,
                phase);
}

// Number of float channels of the skeleton (+0x10, padding in Unk_RsxSkel) [V 0xa5df3a].
static inline U16 NumFloatChannels(const Unk_RsxSkel* pRsx)
{
    return *(const U16*)((const U8*)pRsx + 0x10);
}

// Locator from the animated position and Euler angles; the rotation is combined with half a turn
// about y.
static inline Locator AnimLocator(__m128 pos, __m128 angles)
{
    const Unk_Vec4 rot = sub_0c73ab0(Unk_Vec4(angles), 0);
    return Locator(pos, UnkQ_Mul(rot.m, _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f)));
}

// @func 0x00a5cc70
// Queue p for a deferred kill (the first 8 requests are kept).  No direct callers [V].
void sub_0a5cc70(Process* p)
{
    const I32 i = __atomic_fetch_add(&g_1757bf0, 1, __ATOMIC_SEQ_CST);
    if (i <= 7) {
        Unk_ProcessHandleRec** ppRec = &g_1757b70[i].m_pRec;   // Q14: the slot address is taken before p is tested [V 0xa5cc99]
        Unk_ProcessHandleRec* pRec = NULL;
        U32 id = 0;
        if (p) {
            pRec = p->m_pHandle;
            id = p->field_8c;
        }
        *ppRec = pRec;
        g_1757b70[i].m_id = id;
    }
}

// @func 0x00a5ccc0
// Kill the queued processes and empty the queue.  Caller: ExecuteProcesses.
void sub_0a5ccc0()
{
    I32 n = __atomic_load_n(&g_1757bf0, __ATOMIC_RELAXED);
    n = n <= 8 ? n : 8;
    // Q14: Guard the empty queue before iterating over the capped process count.
    if (n > 0) {
        I64 i = 0;
        do {
            sub_0a7f5c0(g_1757b70[i].m_pRec, g_1757b70[i].m_id);
        } while (++i < n);
    }
    __atomic_exchange_n(&g_1757bf0, 0, __ATOMIC_SEQ_CST);
}

// @func 0x00a5cd30
// Initial state: "Off" when field_445 is set, else "On".
void ProcessDynLight::vf_70()
{
    if (field_445)
        vf_650();
    else
        vf_648();
}

// @func 0x00a5cd50
// Name: Init [N: assert function name].  From the spawner's properties, or without a spawner from
// the description at spawn info +0x28; then binds the light to its static table record, whose
// values replace the properties.  Returns 0 or an error code.
I32 ProcessDynLight::vf_60(Unk_ProcessSpawnInfo* pInfo)
{
    Unk_DynLightFields* f = Fields(this);
    ChangeParentProcess(g_1769bb0.field_110);
    const I32 result = NdGameObject::vf_60(pInfo);
    if (result > 0)
        return result;
    sub_0a7f3f0(this, ((Unk_SpawnInfo_14ed1f0*)pInfo)->sub_0a6ed30());
    sub_0a802f0(this, pInfo->GetNameId(field_a8));
    m_flags |= 0x2000000;
    f->field_45c = 0;
    f->field_408 = 0.0f;
    field_454 = 0xffffffff;
    field_3b8 = Unk_ParticleRef();
    field_400 = 1.0f;
    f->field_4f0 = Locator(_mm_setzero_ps(), IdentityRot());
    field_4e0 = false;
    f->field_580 = 0;

    if (m_pSpawner != NULL) {
        f->field_404 = PropFloat(m_pSpawner, 0x92af47c4, 0.0f);
        f->field_40c = PropFloat(m_pSpawner, 0x7a26d6dc, 4.0f);
        field_410 = PropInt(m_pSpawner, 0xec715cff, 1) != 0;
        f->field_414 = PropFloat(m_pSpawner, 0x67379a61, 1.0f);
        f->field_420 = PropVec4(m_pSpawner, 0x71e73c6c, _mm_set1_ps(1.0f));
        field_430 = 1.0f / PropFloat(m_pSpawner, 0x5a4fadd4, 10.0f);
        field_440 = PropStringId(m_pSpawner, 0x2ae7a28b, 0xf19e22dc);
        f->field_434 = PropFloat(m_pSpawner, 0x504e924b, -1.0f);
        f->field_444 = PropInt(m_pSpawner, 0x77ae3d26, 0) > 0;
        f->field_446 = PropInt(m_pSpawner, 0x949ff026, 0) > 0;
        field_445 = PropInt(m_pSpawner, 0x37cacd11, 0) > 0;
        f->field_447 = PropInt(m_pSpawner, 0xec6b6f79, 1) > 0;
        field_44c = PropStringId(m_pSpawner, 0xf70726ca, 0);
        field_450 = PropInt(m_pSpawner, 0x6b77adc5, -1);
        f->field_528[0] = PropFloat(m_pSpawner, 0x413b056c, 0.0f);
        f->field_528[1] = PropFloat(m_pSpawner, 0x45fa18db, 0.0f);
        f->field_528[2] = PropFloat(m_pSpawner, 0x48b93e02, 0.0f);
        f->field_528[3] = PropFloat(m_pSpawner, 0x4c7823b5, 0.0f);
        const StringId32 funcs = PropStringId(m_pSpawner, 0x038f7d03, 0);
        if (funcs != 0)
            SetLightFuncs((Unk_ScriptPointer*)&field_510, funcs);

        // The process of the parent spawner, when there is one.
        if (const EntitySpawner* pParent = m_pSpawner->m_pParent) {
            bool valid = false;
            if (Process* p = pParent->GetProcess()) {
                field_4d0 = p->m_pHandle;
                field_4d8 = p->field_8c;
                valid = IsHandleLive(field_4d0, field_4d8);
            } else {
                field_4d0 = NULL;
                field_4d8 = 0;
            }
            field_4e0 = valid;
        }
        field_494 = IsHandleLive(field_4d0, field_4d8);

        f->field_438 = PropFloat(m_pSpawner, 0x30b8eef7, -1.0f);
        field_498 = PropFloat(m_pSpawner, 0xe23ad3d0, 2.0f);
        field_49c = PropStringId(m_pSpawner, 0x99b9825d, 0);
        field_4a0 = PropStringId(m_pSpawner, 0x5dd2e3a7, 0);
        field_4a4 = StringToStringId(PropString(m_pSpawner, 0x852ff270, ""), true);
        field_4a8 = PropStringId(m_pSpawner, 0x6df0cfe8, 0);
        field_4ac = PropFloat(m_pSpawner, 0xb4ac8b7b, 2.0f);
        f->field_538 = PropFloat(m_pSpawner, 0xafab1e37, 0.0f);
        f->field_53c = PropFloat(m_pSpawner, 0xf9243e1e, 0.0f);
        f->field_540 = PropFloat(m_pSpawner, 0x8957b451, 0.0f);
        f->field_544 = PropStringId(m_pSpawner, 0xcf9975c2, 0);
        f->field_548 = PropBool(m_pSpawner, 0xb97d497f, true);
        f->field_549 = PropBool(m_pSpawner, 0x0e0fd585, true);
        f->field_54a = PropBool(m_pSpawner, 0xf5e2b8c8, true);
        f->field_54b = PropBool(m_pSpawner, 0x9e1d2c01, true);
        f->field_54c = PropBool(m_pSpawner, 0x05aae4ee, true);
        f->field_54d = PropBool(m_pSpawner, 0x21d0ffc0, true);
        f->field_54e = PropBool(m_pSpawner, 0xb8b8cea5, true);
        f->field_54f = PropBool(m_pSpawner, 0x44267551, true);
        f->field_580 = PropBool(m_pSpawner, 0xc9ce72e4, false);
        field_4b0 = Locator(_mm_setzero_ps(), IdentityRot());
    } else {
        if (pInfo->field_28 == NULL)
            return 0xcf10002;
        sub_0a5e2b0(pInfo->field_28);
        bool valid = false;
        if (Process* p = pInfo->field_10) {
            field_4d0 = p->m_pHandle;
            field_4d8 = p->field_8c;
            valid = IsHandleLive(field_4d0, field_4d8);
        } else {
            field_4d0 = NULL;
            field_4d8 = 0;
        }
        field_4e0 = valid;
        field_494 = 1;
    }

    if (f->field_438 == -1.0f)
        f->field_438 = sub_0c6f700() * 100.0f;

    if (field_44c != 0) {
        RECON_ASSERT(field_450 != -1, "m_lightTableIndex != -1", kFile, "Init", 0xb5);
        const Unk_StaticLightEntry* pEntries = StaticLightEntries();
        const void* pBg = m_pSpawner->m_pLevel->field_1b0;
        U32 slot = 0;
        while (slot < 0x20 && pEntries[slot].m_pBg != pBg)
            ++slot;
        if (slot == 0x20) {
            slot = field_454;
            if (slot == 0xffffffff) {
                MsgSetThreadChannel(6);
                sub_0c84a70("Could not find background level in static light table database!\n");
                return 0xcf10002;
            }
        }
        field_454 = slot;
        const Unk_StaticLightTable* pTable = pEntries[slot].m_pTable;
        if (pTable == NULL) {
            field_44c = 0;
        } else {
            const StringId32 type = field_44c;
            const I64 index = field_450;
            const Unk_StaticLightRecView* pRec = NULL;
            U32 count = 0;   // an unknown type takes the out-of-range path
            switch (type) {
            case 0x74068ba2:
                pRec = (const Unk_StaticLightRecView*)(pTable->m_recs48 + index * 0x3c);
                count = pTable->m_count1c & 0xffffff;
                break;
            case 0xe7070802:
                pRec = (const Unk_StaticLightRecView*)(pTable->m_recs30 + index * 0x3c);
                count = pTable->m_count10 & 0xffffff;
                break;
            case 0xea2e0d72:
                pRec = (const Unk_StaticLightRecView*)(pTable->m_recs38 + index * 0x44);
                count = pTable->m_count14 & 0xffffff;
                break;
            case 0x77ae3d26:
                pRec = (const Unk_StaticLightRecView*)(pTable->m_recs50 + index * 0xa8);
                count = pTable->m_count20 & 0xffffff;
                break;
            case 0xd3ff3c40:
                pRec = (const Unk_StaticLightRecView*)(pTable->m_recs40 + index * 0x48);
                count = pTable->m_count18 & 0xffffff;
                break;
            }
            if ((U32)index >= count) {
                MsgSetThreadChannel(6);
                // The light type is printed as an empty string [V].
                sub_0c84a70("Dynamic %s light index %d out of range for level \"%s\"!\n"
                            "PLEASE OPEN THE LEVEL IN CHARTER AND IMPORT BACKGROUND ACTORS, THEN BL GAME!\n",
                            "", field_450, m_pSpawner->m_pLevel->m_name);
                f->field_45c = 1;
            } else if (pRec != NULL) {
                field_460 = pRec->m_00;
                f->field_420 = Unk_Vec4(_mm_setr_ps(field_460.x, field_460.y, field_460.z, field_460.y));
                field_46c = pRec->m_38;
                f->field_414 = pRec->m_38;
                field_470 = pRec->m_34;
                f->field_40c = pRec->m_34;
                if (type == 0xd3ff3c40) {
                    field_48c = pRec->m_3c;
                    f->field_404 = pRec->m_3c * 57.2957795f;
                    // Original quirk: not converted to degrees, although sub_0a5e9a0 scales
                    // field_408 as degrees when it writes the record [V 0xa5dd26].
                    f->field_408 = pRec->m_40;
                }
                field_480 = pRec->m_18;
                field_474 = pRec->m_0c;
                const U32 flags = pRec->m_30;
                __builtin_memcpy(&field_490, &flags, sizeof(flags));   // the flag word, bit for bit
                field_410 = (flags >> 3) & 1;
            }
        }
    }

    Unk_LightFuncResult* pResult =
        (Unk_LightFuncResult*)sub_0c81090(sizeof(Unk_LightFuncResult), 0x80);
    field_588 = pResult;
    pResult->m_pos = m_boundFrame.GetLocatorWs().m_pos;
    pResult = (Unk_LightFuncResult*)field_588;
    pResult->m_10 = 0.0f;
    pResult->m_14 = 0.0f;
    pResult->m_color = Unk_Vec4(_mm_blend_ps(_mm_set1_ps(f->field_414), f->field_420.m, 7));
    pResult->m_34 = f->field_40c;
    pResult->m_38 = f->field_404;
    pResult->m_30 = 1.0f;
    f->field_458 = (float)sub_0a74fc0()->m_frame / 300.0f;
    field_3e0 = m_boundFrame.GetLocatorWs();
    if (field_445)
        field_400 = 0.0f;
    f->field_448 = 0;

    // Animated light: remember the attribute id of every float channel and the locator of the
    // first frame.
    Unk_ArtSkel* pSkel = sub_09d14d0(0xf741ca7f);
    f->field_550 = pSkel;
    f->field_560 = Locator(_mm_setzero_ps(), IdentityRot());
    field_558 = NULL;
    if (pSkel == NULL || f->field_544 == 0)
        return 0;
    const Unk_RsxSkel* pRsx = pSkel->m_pRsxSkel;
    const Unk_9f99e0_Entry* pAnim =
        sub_09d7100(pSkel->field_50, pRsx->m_hierarchyId, f->field_544, true);
    if (pAnim == NULL)
        return 0;
    const U32 numChannels = NumFloatChannels(pRsx);
    float* pChannels = (float*)(((uintptr_t)__builtin_alloca(numChannels * sizeof(float) + 15) + 15) &
                                ~(uintptr_t)15);
    field_558 = new U32[numChannels];
    EvalLightAnim(f->field_550, pAnim, pChannels, 0.0f);
    __m128 angles = _mm_setzero_ps();
    __m128 pos = _mm_setzero_ps();
    for (U32 i = 0; i < numChannels; ++i) {
        const Unk_ArtSkel* pNameSkel = f->field_550;
        const U32 numJoints = ((const Unk_AnimSkelInfo*)pNameSkel)->m_numJoints;
        const char* pName = ((const Unk_SkelNameEntry*)pNameSkel->field_38)[numJoints + i].m_name;
        I64 dot = (I32)((U32)strlen(pName) - 1);
        while (dot >= 0 && pName[dot] != '.')
            --dot;
        if (dot < 0)
            continue;   // original bug: the id of a channel without '.' stays uninitialised
        const float value = pChannels[i];
        const StringId32 id = StringToStringId(pName + dot + 1, true);
        ((U32*)field_558)[i] = id;
        switch (id) {
        case 0x020baee5: if (f->field_548) SetLane<0>(&pos, value); break;
        case 0x06cab352: if (f->field_548) SetLane<1>(&pos, value); break;
        case 0x0b89958b: if (f->field_548) SetLane<2>(&pos, value); break;
        case 0xbaa00b6a: if (f->field_549) SetLane<0>(&angles, value); break;
        case 0xbe6116dd: if (f->field_549) SetLane<1>(&angles, value); break;
        case 0xb3223004: if (f->field_549) SetLane<2>(&angles, value); break;
        }
    }
    f->field_560 = AnimLocator(pos, angles);
    return 0;
}

// @func 0x00a5e2b0
// Take the light's settings from a description (spawn info +0x28, or event 0x88d2d474).
void ProcessDynLight::sub_0a5e2b0(const void* pScript)
{
    const Unk_DynLightScriptDesc* d = (const Unk_DynLightScriptDesc*)pScript;
    Unk_DynLightFields* f = Fields(this);
    f->field_404 = d->m_00;
    f->field_40c = d->m_04;
    field_410 = d->m_08 != 0;
    f->field_414 = d->m_0c;
    f->field_420 = d->m_10;
    field_430 = 1.0f / d->m_20;
    field_440 = d->m_24;
    f->field_434 = d->m_28;
    f->field_444 = d->m_2c;
    f->field_446 = d->m_80;
    field_445 = d->m_2d;
    f->field_447 = 0;
    field_44c = 0;
    field_450 = -1;
    f->field_528[0] = d->m_34[0];
    f->field_528[1] = d->m_34[1];
    f->field_528[2] = d->m_34[2];
    f->field_528[3] = d->m_34[3];
    f->field_438 = d->m_44;
    if (d->m_30 != 0)
        SetLightFuncs((Unk_ScriptPointer*)&field_510, d->m_30);
    field_498 = d->m_48;
    field_49c = d->m_4c;
    field_4a0 = d->m_50;
    field_4a4 = d->m_5c;
    field_4a8 = d->m_58;
    field_4ac = d->m_54;

    // Particle locator: offset, and a rotation of m_7c degrees about the axis m_70.
    field_4b0.m_pos = d->m_60;
    __m128 axis = _mm_setr_ps(d->m_70[0], d->m_70[1], d->m_70[2], d->m_70[1]);
    axis = UnkV_NormalizeOr(axis, UnkV_Dot3(axis, axis), _mm_set_ss(1.0f));
    const float half = d->m_7c * 0.0174532924f * 0.5f;
    const __m128 xyz = _mm_mul_ps(_mm_blend_ps(axis, _mm_setzero_ps(), 8), _mm_set1_ps(sinf(half)));
    const __m128 q = _mm_blend_ps(_mm_set1_ps(cosf(half)), xyz, 7);
    field_4b0.m_rot = Unk_Vec4(_mm_mul_ps(q, UnkV_RsqrtNR(UnkV_Dot4(q, q))));

    f->field_538 = d->m_84[0];
    f->field_53c = d->m_84[1];
    f->field_540 = d->m_84[2];
    f->field_544 = d->m_90;
    f->field_548 = d->m_94[0];
    f->field_549 = d->m_94[1];
    f->field_54a = d->m_94[2];
    f->field_54b = d->m_94[3];
    f->field_54c = d->m_94[4];
    f->field_54d = d->m_94[5];
    f->field_54e = d->m_94[6];
    f->field_54f = d->m_94[7];
}

// @func 0x00a5e630
ProcessDynLight::ProcessDynLight()
{
    field_3c8 = NULL;
    field_3d0 = 0;
    field_44c = 0;
    field_4d0 = NULL;
    field_4d8 = 0;
    field_510 = 0;
    field_518 = -1;
    field_51c = 0;
    field_520 = 0;
}

// @func 0x00a5e6d0
// @func 0x00a5e870 sym=_ZN15ProcessDynLightD0Ev
// Writes the light's values back into its static table record (when the level's table exists
// and the index is in range).
ProcessDynLight::~ProcessDynLight()
{
    const StringId32 type = field_44c;
    if (type == 0)
        return;
    const Unk_StaticLightTable* pTable =
        *(Unk_StaticLightTable* const*)(g_179fe00 + (U64)field_454 * 0x38 + 0x670);
    if (pTable == NULL)
        return;
    const I64 index = field_450;
    if (index == -1)
        return;
    Unk_StaticLightRec* pRec;
    switch (type) {
    case 0x74068ba2:
        if ((U32)index >= (pTable->m_count1c & 0xffffff))
            return;
        pRec = (Unk_StaticLightRec*)(pTable->m_recs48 + index * 0x3c);
        break;
    case 0xe7070802:
        if ((U32)index >= (pTable->m_count10 & 0xffffff))
            return;
        pRec = (Unk_StaticLightRec*)(pTable->m_recs30 + index * 0x3c);
        break;
    case 0xea2e0d72:
        if ((U32)index >= (pTable->m_count14 & 0xffffff))
            return;
        pRec = (Unk_StaticLightRec*)(pTable->m_recs38 + index * 0x44);
        break;
    case 0x77ae3d26:
        if ((U32)index >= (pTable->m_count20 & 0xffffff))
            return;
        pRec = (Unk_StaticLightRec*)(pTable->m_recs50 + index * 0xa8);
        break;
    case 0xd3ff3c40:
        if ((U32)index >= (pTable->m_count18 & 0xffffff))
            return;
        pRec = (Unk_StaticLightRec*)(pTable->m_recs40 + index * 0x48);
        break;
    default:
        return;
    }
    if (pRec == NULL)
        return;
    pRec->m_00 = field_460;
    pRec->m_38 = field_46c;
    pRec->m_34 = field_470;
    pRec->m_0c = field_474;
    // Q14: the second copy loads both words before storing them (memmove expansion).
    __builtin_memmove(&pRec->m_24, &field_474, sizeof(pRec->m_24));
    pRec->m_18 = field_480;
    pRec->m_30 = field_490;
    if (field_44c == 0xd3ff3c40)
        pRec->m_3c = field_48c;
}

// @func 0x00a5e890
// After the base: remember the process owning a1 (a rigid body [I]) and whether the handle
// is valid.
void ProcessDynLight::vf_1a8(U64 a1)
{
    NdGameObject::vf_1a8(a1);
    if (a1 == 0) {
        field_4d0 = NULL;
        field_4d8 = 0;
        field_4e0 = false;
        return;
    }
    Process* p = sub_0a6c2d0((const RigidBody*)a1);
    if (p == NULL) {
        field_4d0 = NULL;
        field_4d8 = 0;
        field_4e0 = false;
        return;
    }
    Unk_ProcessHandleRec* pRec = p->m_pHandle;
    const U32 id = p->field_8c;
    field_4d0 = pRec;
    field_4d8 = id;
    bool valid = false;
    if (pRec != NULL && id != 0)
        valid = pRec->m_pProcess != NULL && pRec->m_pProcess->field_8c == id;
    field_4e0 = valid;
}

// @func 0x00a5e950
void ProcessDynLight::vf_10(I64 delta, uintptr_t lo, uintptr_t hi)
{
    char* q = (char*)field_588;
    if (q < (char*)hi && q >= (char*)lo && q)
        field_588 = q + delta;
    q = (char*)field_558;
    if (q < (char*)hi && q >= (char*)lo && q)
        field_558 = q + delta;
    NdGameObject::vf_10(delta, lo, hi);
}

// Copy one function of the light function set into record `slot` of a request [I helper].
static inline void CopyLightFunc(Unk_LightFuncRequest* pReq, U32 slot, const Unk_DcLightFunc* pFunc)
{
    if (pFunc == NULL)
        return;
    Unk_LightFuncRec& rec = pReq->m_funcs[slot];
    rec.m_type = pFunc->m_type;
    rec.m_04 = pFunc->m_10;
    _mm_storeu_ps(rec.m_data, _mm_loadu_ps(pFunc->m_pData));
}

// Local z axis of a rotation [I helper].
static inline __m128 QuatAxisZ(__m128 q)
{
    const __m128 x = UnkV_Splat0(q);
    const __m128 y = UnkV_Splat1(q);
    const __m128 z = UnkV_Splat2(q);
    const __m128 w = UnkV_Splat3(q);
    const __m128 sq = _mm_mul_ps(q, q);
    const __m128 vx = _mm_add_ps(_mm_mul_ps(x, z), _mm_mul_ps(w, y));
    const __m128 vy = _mm_sub_ps(_mm_mul_ps(y, z), _mm_mul_ps(w, x));
    const __m128 vz = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(UnkV_Splat0(sq), UnkV_Splat1(sq)));
    const __m128 v = _mm_unpackhi_ps(_mm_unpackhi_ps(vx, vz), vy);
    return _mm_add_ps(_mm_add_ps(v, v), _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
}

// @func 0x00a5e9a0
// Per-frame update: applies the light functions and the animation to the light's settings, then
// hands them to a game light (no static type) or writes them to the static table record.
void ProcessDynLight::sub_0a5e9a0()
{
    Unk_DynLightFields* f = Fields(this);
    if (f->field_45c) {
        // What is left of a debug text at the light's position [I]: neither result is used.
        char buf[0x200];
        snprintf(buf, sizeof(buf),
                 "%s\nTHIS LIGHT PROCESS HAS BAD LIGHT DATA.\nYOU *NEED* TO OPEN THIS LEVEL IN CHARTER\n"
                 "AND MERGE BACKGROUND ACTORS.\n=============> DO IT NOW. <=============", "");
        m_boundFrame.GetLocatorWs();
        return;
    }
    if (field_4e0 && !IsHandleLive(field_4d0, field_4d8)) {
        sub_0a5cc70(this);   // the process the light belongs to is gone
        return;
    }

    float fade = field_400 > 0.0f ? field_400 : 0.0f;
    fade = fade < 1.0f ? fade : 1.0f;
    field_400 = fade;
    const float frame = (float)sub_0a74fc0()->m_frame;
    if (f->field_447) {
        Locator spawnLoc = m_boundFrame.GetLocatorWs();
        if (m_pSpawner != NULL && !field_4e0)
            spawnLoc = sub_0795d20(m_pSpawner);
        const __m128 q = spawnLoc.m_rot.m;
        spawnLoc.m_rot = Unk_Vec4(_mm_mul_ps(q, UnkV_RsqrtNR(UnkV_Dot4(q, q))));
        sub_07cdd90(spawnLoc);
    }

    Locator loc = m_boundFrame.GetLocatorWs();
    float f40c = f->field_40c;
    float cone = f->field_404;
    float innerCone = f->field_408;
    bool flag410 = field_410 & 1;
    float scale = 1.0f;
    __m128 color = _mm_blend_ps(f->field_420.m, _mm_set1_ps(f->field_414), 8);
    const Unk_DcLightFuncSet* pFuncs =
        (const Unk_DcLightFuncSet*)Unk_ScriptPointerGet((Unk_ScriptPointer*)&field_510);
    const float time = frame / 300.0f;

    if (pFuncs != NULL) {
        Unk_LightFuncRequest* pReq = sub_0a62010((Unk_LightFuncMgr*)g_1757da0);
        if (pReq != NULL) {
            pReq->m_color = Unk_Vec4(color);
            pReq->m_pos = loc.m_pos;
            pReq->m_10 = 0.0f;
            pReq->m_14 = 0.0f;
            pReq->m_38 = cone;
            pReq->m_34 = f40c;
            pReq->m_30 = 1.0f;
            pReq->m_18 = f->field_438;
            pReq->m_1c = time - f->field_458;
            _mm_storeu_ps(pReq->m_params, _mm_loadu_ps(f->field_528));
            pReq->m_pResult = (Unk_LightFuncResult*)field_588;
            CopyLightFunc(pReq, 0, pFuncs->m_funcs[0]);
            CopyLightFunc(pReq, 1, pFuncs->m_funcs[1]);
            CopyLightFunc(pReq, 2, pFuncs->m_funcs[2]);
            CopyLightFunc(pReq, 4, pFuncs->m_funcs[3]);
            CopyLightFunc(pReq, 3, pFuncs->m_funcs[4]);
            CopyLightFunc(pReq, 5, pFuncs->m_funcs[5]);
            CopyLightFunc(pReq, 6, pFuncs->m_funcs[6]);
            CopyLightFunc(pReq, 7, pFuncs->m_funcs[7]);
            CopyLightFunc(pReq, 8, pFuncs->m_funcs[8]);
            CopyLightFunc(pReq, 11, pFuncs->m_funcs[9]);
            CopyLightFunc(pReq, 10, pFuncs->m_funcs[10]);
            CopyLightFunc(pReq, 9, pFuncs->m_funcs[11]);
        }
        // The result of an earlier request (Init's values until the first one is evaluated) [I].
        const Unk_LightFuncResult* pResult = (const Unk_LightFuncResult*)field_588;
        loc.m_pos = pResult->m_pos;
        cone = pResult->m_38;
        color = pResult->m_color.m;
        f40c = pResult->m_34;
        scale = pResult->m_30;
    }

    if (f->field_544 != 0 && f->field_550 != NULL) {
        const Unk_RsxSkel* pRsx = f->field_550->m_pRsxSkel;
        const Unk_9f99e0_Entry* pAnim =
            sub_09d7100(f->field_550->field_50, pRsx->m_hierarchyId, f->field_544, true);
        if (pAnim != NULL) {
            __m128 angles = _mm_setzero_ps();
            __m128 pos = _mm_setzero_ps();
            const Unk_9f99e0_Clip* pClip = pAnim->field_28;
            const float phase = (float)fmod((time - f->field_458 + f->field_438) * pClip->field_1c,
                                            (double)pClip->field_22);
            const U32 numChannels = NumFloatChannels(pRsx);
            float* pChannels = (float*)(((uintptr_t)__builtin_alloca(numChannels * sizeof(float) + 15) +
                                         15) & ~(uintptr_t)15);
            EvalLightAnim(f->field_550, pAnim, pChannels, phase);
            const U32* pIds = (const U32*)field_558;
            for (U32 i = 0; i < numChannels; ++i) {
                const float value = pChannels[i];
                switch (pIds[i]) {
                case 0x020baee5: if (f->field_548) SetLane<0>(&pos, value); break;
                case 0x06cab352: if (f->field_548) SetLane<1>(&pos, value); break;
                case 0x0b89958b: if (f->field_548) SetLane<2>(&pos, value); break;
                case 0xbaa00b6a: if (f->field_549) SetLane<0>(&angles, value); break;
                case 0xbe6116dd: if (f->field_549) SetLane<1>(&angles, value); break;
                case 0xb3223004: if (f->field_549) SetLane<2>(&angles, value); break;
                case 0x725cfc39: if (f->field_54a) SetLane<0>(&color, value); break;
                case 0x29884c22: if (f->field_54a) SetLane<1>(&color, value); break;
                case 0x3e4d2749: if (f->field_54a) SetLane<2>(&color, value); break;
                case 0x67379a61: if (f->field_54b) SetLane<3>(&color, value); break;
                case 0x7a26d6dc: if (f->field_54c) f40c = value; break;
                case 0xa7ea0934: if (f->field_54d) cone = value * 57.2957795f; break;
                case 0x70c8735a: if (f->field_54d) innerCone = value * 57.2957795f; break;
                case 0xf7b9d1ac: if (f->field_54e) flag410 = value > 0.5f; break;
                }
            }
            // Motion since the animation's first frame, applied in the light's space.
            loc = UnkLoc_Transform(loc, UnkLoc_Untransform(f->field_560, AnimLocator(pos, angles)));
        }
    }
    f->field_4f0 = loc;

    if (f->field_434 > 0.0f) {
        const Locator camera = sub_074a020(0);
        const __m128 d = _mm_sub_ps(camera.m_pos.m, loc.m_pos.m);
        if (_mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(d, d))) > f->field_434 * f->field_434)
            return;
    }

    alignas(16) float rgbi[4];
    _mm_store_ps(rgbi, color);
    const float intensity = rgbi[3] * field_400;

    if (field_44c == 0) {
        const U64 key = *(const U64*)((const U8*)g_1524a70.field_18 + 0x28);
        DynamicGameLight* pLight = field_494 ? sub_0a68f90(key) : sub_0a68ff0(key);
        if (pLight == NULL)
            return;
        pLight->m_c8[0] = rgbi[0];
        pLight->m_c8[1] = rgbi[1];
        pLight->m_c8[2] = rgbi[2];
        pLight->m_d4 = 1.0f;
        pLight->m_e8 = intensity;
        pLight->m_f8 = scale;
        pLight->m_133 = f->field_448;
        pLight->m_04 = 0;
        pLight->m_frame = m_boundFrame;
        pLight->m_frame.SetLocatorWs(UnkLoc_Transform(loc, field_4b0));
        pLight->m_c4 = f40c;
        const U8 flag446 = f->field_446;
        pLight->m_130 = flag446;
        if (flag446)
            __builtin_memcpy(&pLight->m_118[4], g_1a75f30 + 0x7f0, sizeof(U64));   // +0x128, a qword copy
        pLight->m_100 = f->field_538;
        pLight->m_104 = f->field_53c;
        pLight->m_108 = f->field_540;
        if (cone > 0.0f) {
            pLight->m_10e = 1;
            pLight->m_00 = 1;
            pLight->m_f0 = cone * 0.0174532924f;
            const float inner = flag446 ? 0.9f : *(const float*)(g_1a85e50 + 0x3dc);
            pLight->m_f4 = cone * inner * 0.0174532924f;
            if (f->field_444)
                pLight->m_00 = 2;
        } else {
            pLight->m_10e = 2;
            pLight->m_00 = 0;
        }
        // Here the stored flag is tested, not the animated one (flag410) [V 0xa5fb40].
        if (!field_410)
            pLight->m_10e = 0;
        pLight->m_08 = (I32)field_8c;
        return;
    }

    // Static light: the table pointer and the index are not checked here [V].
    const Unk_StaticLightEntry& entry = StaticLightEntries()[field_454];
    const Unk_StaticLightTable* pTable = entry.m_pTable;
    const I64 index = field_450;
    Unk_StaticLightRecView* pRec;
    float* pScale;
    switch (field_44c) {
    case 0x74068ba2:
        pRec = (Unk_StaticLightRecView*)(pTable->m_recs48 + index * 0x3c);
        pScale = entry.m_28 + index;
        break;
    case 0xe7070802:
        pRec = (Unk_StaticLightRecView*)(pTable->m_recs30 + index * 0x3c);
        pScale = entry.m_10 + index;
        break;
    case 0xea2e0d72:
        pRec = (Unk_StaticLightRecView*)(pTable->m_recs38 + index * 0x44);
        pScale = entry.m_18 + index;
        break;
    case 0x77ae3d26:
        pRec = (Unk_StaticLightRecView*)(pTable->m_recs50 + index * 0xa8);
        pScale = entry.m_30 + index;
        break;
    case 0xd3ff3c40:
        pRec = (Unk_StaticLightRecView*)(pTable->m_recs40 + index * 0x48);
        pScale = entry.m_20 + index;
        if (pRec != NULL && !(pRec->m_30 & 0x8000)) {
            pRec->m_3c = cone * 0.0174532924f;
            pRec->m_40 = innerCone * 0.0174532924f * *(const float*)(g_1a85e50 + 0x3dc);
            pRec->m_44 = 0;
        }
        break;
    default:
        return;
    }

    if (pRec != NULL && !(pRec->m_30 & 0x8000)) {
        const float len = sqrtf(rgbi[2] * rgbi[2] + (rgbi[0] * rgbi[0] + rgbi[1] * rgbi[1]));
        const float inv = 1.08420217e-19f >= len ? 1.0f : 1.0f / len;
        U32 flags = pRec->m_30 & ~0x18u;
        pRec->m_00.x = rgbi[0] * inv;
        pRec->m_00.y = rgbi[1] * inv;
        pRec->m_00.z = rgbi[2] * inv;
        pRec->m_38 = intensity;
        pRec->m_34 = f40c;
        flags |= (flag410 ? 0x8u : 0u) | (intensity > 0.0f ? 0x10u : 0u);
        pRec->m_30 = flags;

        // The record is in the level's space.
        Locator local = loc;
        if (const Level* pLevel = (const Level*)m_pLevel) {
            Locator parent;
            if (const Unk_LevelFrame* pFrame = pLevel->field_1b0) {
                Unk_c6acc0_out info;
                const bool ok = sub_0c6acc0(&info);
                parent = (ok && info.field_38 < 0) ? pFrame->m_locB0 : pFrame->m_loc90;
            } else {
                parent = Locator(pLevel->m_origin.m, IdentityRot());
            }
            local = UnkLoc_Untransform(parent, loc);
        }
        alignas(16) float v[4];
        _mm_store_ps(v, local.m_pos.m);
        pRec->m_0c.x = v[0];
        pRec->m_0c.y = v[1];
        pRec->m_0c.z = v[2];
        pRec->m_24 = pRec->m_0c;
        _mm_store_ps(v, QuatAxisZ(local.m_rot.m));
        pRec->m_18.x = v[0];
        pRec->m_18.y = v[1];
        pRec->m_18.z = v[2];
        pRec->m_30 = (pRec->m_30 & ~0x200u) | (f->field_580 ? 0x200u : 0u);
    }
    if (pScale != NULL)
        *pScale = scale;
}

// @func 0x00a5fd10
void ProcessDynLight::vf_78(Unk_Event* pEvent)
{
    switch (pEvent->m_message) {
    case 0xa198cb5c:
        field_410 = 0;
        return;
    case 0xc6daffde:
        field_410 = 1;
        return;
    case 0x6242c309:
        field_494 = 1;
        return;
    case 0x5cc41a10: {
        // Move to the locator passed as the first parameter (a pointer).
        BoundFrame frame(m_boundFrame);
        const Unk_BoxedValue* pArg = pEvent->m_numParams > 0 ? &pEvent->m_params[0] : &g_17697c0;
        frame.SetLocatorWs(*(const Locator*)Unk_AsBoxed(pArg)->GetPointer());
        sub_07cddc0(frame);
        return;
    }
    case 0x88d2d474: {
        // Script named by the first parameter.
        const Unk_BoxedValue* pArg = pEvent->m_numParams > 0 ? &pEvent->m_params[0] : &g_17697c0;
        const void* pScript = LookupPointer(sub_0bed100(Unk_AsBoxed(pArg), 0));
        if (pScript != NULL)
            sub_0a5e2b0(pScript);
        return;
    }
    case 0x9bf51f1b:
        sub_07cdd90(field_3e0);
        sub_0a5e9a0();
        vf_58();
        return;
    default:
        NdGameObject::vf_78(pEvent);
        return;
    }
}

// @func 0x00a5fe50
void ProcessDynLight::vf_128()
{
}

// @func 0x00a5fe60
// Starts the sounds field_49c (fire and forget) and field_4a0 (kept in field_3c8 / field_3d0)
// at the light's position; in timed mode the timer gets the on time.
void ProcessDynLight::On::Enter()
{
    ProcessDynLight* o = (ProcessDynLight*)m_pOwner;
    if (o->field_440 == 0xe8b3d8ff)
        o->field_43c = o->field_498;
    m_particleStarted = false;
    const Locator loc = o->m_boundFrame.GetLocatorWs();
    if (o->field_49c) {
        alignas(16) U8 info[0x220];   // sound-process spawn info (sfx-process.cpp) [I size]
        sub_0703250(info, o->field_49c, loc.m_pos, 0);
        sub_0a80bb0((Unk_ProcessSpawnInfo*)info, NULL);
    }
    if (o->field_4a0) {
        alignas(16) U8 info[0x220];
        sub_0703250(info, o->field_4a0, loc.m_pos, 0);
        Process* p = sub_0a80bb0((Unk_ProcessSpawnInfo*)info, NULL);
        Unk_ProcessHandleRec* pRec = NULL;
        U32 id = 0;
        if (p != NULL) {
            pRec = p->m_pHandle;
            id = p->field_8c;
        }
        o->field_3c8 = pRec;
        o->field_3d0 = id;
    }
}

// @func 0x00a5ff50
// Kills the kept sound process (when its handle is still valid) and the particle.
void ProcessDynLight::On::Exit()
{
    ProcessDynLight* o = (ProcessDynLight*)m_pOwner;
    Unk_ProcessHandleRec* pRec = o->field_3c8;
    if (pRec != NULL && o->field_3d0 != 0 && pRec->m_pProcess != NULL &&
        pRec->m_pProcess->field_8c == o->field_3d0)
        sub_0a7f5c0(pRec, o->field_3d0);
    sub_08ce0a0(g_16970f0, &o->field_3b8, false);
}

// @func 0x00a5ffb0
// Fade in at field_430 per second (at once when the rate is <= 0); in timed mode switch "Off"
// when the timer runs out; update the light; on the first update spawn the particle
// field_4a4 at the frame with parent-space locator field_4b0.
void ProcessDynLight::On::Update()
{
    ProcessDynLight* o = (ProcessDynLight*)m_pOwner;
    const float dt = GetProcessDeltaTime();
    if (o->field_400 < 1.0f) {
        if (o->field_430 <= 0.0f) {
            o->field_400 = 1.0f;
        } else {
            const float f = o->field_400 + dt * o->field_430;
            o->field_400 = f < 1.0f ? f : 1.0f;
        }
    }
    if (o->field_440 == 0xe8b3d8ff) {
        o->field_43c = o->field_43c - dt;
        if (o->field_43c <= 0.0f)
            o->vf_650();
    }
    o->sub_0a5e9a0();
    if (!m_particleStarted) {
        if (o->field_4a4) {
            BoundFrame frame(o->m_boundFrame);
            frame.m_loc = o->field_4b0;
            o->field_3b8 = sub_08cffe0(g_16970f0, &frame, o->field_4a4, NULL, 0, kFile, 0x3e5);
        } else {
            o->field_3b8 = Unk_ParticleRef();
        }
        m_particleStarted = true;
    }
}

// @func 0x00a600f0
// 0x3e26a766 (fade reset to 0) and 0xe31ee130 switch "Off".
void ProcessDynLight::On::OnEvent(Unk_Event* pEvent)
{
    ProcessDynLight* o = (ProcessDynLight*)m_pOwner;
    switch (pEvent->m_message) {
    case 0x3e26a766:
        o->field_400 = 0.0f;
        // fall through
    case 0xe31ee130:
        o->vf_650();
        return;
    default:
        Unk_ProcessStateObj::OnEvent(pEvent);
        return;
    }
}

// @func 0x00a60130 sym=_ZL23ProcessDynLight_FactoryPvS_
// Name: DB 'ProcessDynLight::$TypeFactory' [string-evidence: type record].
static void* ProcessDynLight_Factory(void* a, void* b)
{
    (void)a;
    if (b == NULL)
        b = operator new(sizeof(ProcessDynLight));
    return new (b) ProcessDynLight();
}

// @func 0x00a601e0
Unk_ProcessStateObj* ProcessDynLight::On::StateFactory(const Unk_StateRecord* pRecord, void* pMem)
{
    (void)pMem;
    On* s = new On;
    s->m_pRecord = pRecord;
    return s;
}

// @func 0x00a60210
void ProcessDynLight::vf_648()
{
    sub_0a802a0(this, &g_1757c90);
}

// @func 0x00a60220
Unk_ProcessStateObj* ProcessDynLight::Off::StateFactory(const Unk_StateRecord* pRecord, void* pMem)
{
    (void)pMem;
    Off* s = new Off;
    s->m_pRecord = pRecord;
    return s;
}

// @func 0x00a60250
void ProcessDynLight::vf_650()
{
    sub_0a802a0(this, &g_1757cb0);
}

// @func 0x00a60260 sym=_ZN15ProcessDynLight2OnD1Ev
// @func 0x00a60270 sym=_ZN15ProcessDynLight2OnD0Ev
// ProcessDynLight::On::~On is inline in unk/ndlib-fx.h (empty; the original's derived destructors call the base
// destructor directly); emitted here with the vtable.

// @func 0x00a60290
// @func 0x00a602a0 sym=_ZN15ProcessDynLight3OffD0Ev
ProcessDynLight::Off::~Off()
{
}

// @func 0x00a602c0
// 0x816d3343 (fade set to 1) and 0x93f72b34 switch "On".
void ProcessDynLight::Off::OnEvent(Unk_Event* pEvent)
{
    ProcessDynLight* o = (ProcessDynLight*)m_pOwner;
    switch (pEvent->m_message) {
    case 0x816d3343:
        o->field_400 = 1.0f;
        // fall through
    case 0x93f72b34:
        o->vf_648();
        return;
    default:
        Unk_ProcessStateObj::OnEvent(pEvent);
        return;
    }
}

// @func 0x00a60300
// Starts the sound field_4a8 at the light's position; in timed mode the timer gets the off time.
void ProcessDynLight::Off::Enter()
{
    ProcessDynLight* o = (ProcessDynLight*)m_pOwner;
    const StringId32 sound = o->field_4a8;
    if (sound) {
        const Locator loc = o->m_boundFrame.GetLocatorWs();
        alignas(16) U8 info[0x220];
        sub_0703250(info, sound, loc.m_pos, 0);
        sub_0a80bb0((Unk_ProcessSpawnInfo*)info, NULL);
    }
    if (o->field_440 == 0xe8b3d8ff)
        o->field_43c = o->field_4ac;
}

// @func 0x00a60390
// Fade out at field_430 per second (at once when the rate is <= 0); in timed mode switch "On"
// when the timer runs out; update the light.
void ProcessDynLight::Off::Update()
{
    ProcessDynLight* o = (ProcessDynLight*)m_pOwner;
    const float dt = GetProcessDeltaTime();
    if (o->field_400 > 0.0f) {
        if (o->field_430 <= 0.0f) {
            o->field_400 = 0.0f;
        } else {
            const float f = o->field_400 - dt * o->field_430;
            o->field_400 = f > 0.0f ? f : 0.0f;
        }
    }
    if (o->field_440 == 0xe8b3d8ff) {
        o->field_43c = o->field_43c - dt;
        if (o->field_43c <= 0.0f)
            o->vf_648();
    }
    o->sub_0a5e9a0();
}

// @func 0x00a60430 sym=_GLOBAL__sub_I_process_light.cpp
// Static initialiser: the deferred kill list, type "ProcessDynLight" (parent NdGameObject,
// 0x10000), states "On" and "Off" (priority 6).
static void RegisterTypes()
{
    for (I32 i = 0; i < 8; ++i) {
        g_1757b70[i].m_pRec = NULL;
        g_1757b70[i].m_id = 0;
    }
    __atomic_exchange_n(&g_1757bf0, 0, __ATOMIC_SEQ_CST);
    static const char kName[] = "ProcessDynLight";
    const StringId32 id = StringToStringId(kName, true);
    sub_0beb8e0(&g_1757c00, (void*)kName, id, ProcessDynLight_Factory, 0x10000,
                StringToStringId("NdGameObject", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_1757c00, g_1520448);
    sub_001b9a0(&g_1757c90, kName, "On", ProcessDynLight::On::StateFactory, StringToStringId("On", true), 6);
    sub_001b9a0(&g_1757cb0, kName, "Off", ProcessDynLight::Off::StateFactory, StringToStringId("Off", true), 6);
}
// Q14: internal linkage, so the constructor is inlined into the static initialiser.
namespace {
struct Unk_Init1189 { Unk_Init1189() { RegisterTypes(); } } s_init1189;
}  // namespace
