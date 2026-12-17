// nd-effect-control.cpp
//
// TU 794, 17 functions, 0x007b7f30 .. 0x007b9322.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/nd-effect-control.cpp
//
// Contents:
//   * the effect record (0x190 bytes, Unk_EffInfo, game-object.h section TU 794):
//     reset + three constructors;
//   * five script natives working on EFF data ("effect anim info": a 0x20-byte header
//     that points at a tag table): new-eff, modify-eff, eff-tag-int32 / -float / -symbol;
//   * a helper that evaluates a script defun expected to return an EFF;
//   * a script observer (vtable 0x14dd740) that counts loads of one module (id
//     0x918e6e5f) and, on its unload, kills every game object that owns effect
//     data (+0x160) and pokes the task graph.
//
// Names: the $script:: names are DB names (registration strings).  The C++ names of
// the natives (DcNewEff, DcModifyEff, DcEffTagInt32, DcEffTagFloat, DcEffTagSymbol)
// are the __FUNCTION__ strings of their asserts [N]; 'pEffectAnimInfo' is the assert
// expression [N] (variable name; the type name stays Unk_).  Everything else is sub_ /
// Unk_ / INFERRED.
#include <float.h>
#include <string.h>
#include "unk/game-object.h"   // Unk_EffInfo (section TU 794)
#include "unk/gamelib-script.h"
#include "unk/gamelib-tasks.h"  // sub_0835960, sub_0836450, sub_0836be0 (task graph, TUs 848/849)
#include "unk/msg.h"           // ScopedTempAllocator

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/nd-effect-control.cpp";

void* sub_0c81270(uint64_t size, const Unk_AllocContext* context, uint32_t align);   // TU 1515 operator new (size, context, align)
void* operator new[](unsigned long size);                                             // 0xc81030
void  sub_0bedd70(const char* fmt, ...);                                              // script error print

// ---------------------------------------------------------------------------
// Callees outside this TU (roles from their use here; signatures provisional).
// ---------------------------------------------------------------------------
// ndlib/anim effect tables (TU ~1121; roles [I])
struct Unk_EffTagTable;   // 0x18-byte tag table hanging off an EFF header (+0x08)
struct Unk_EffTag;
Unk_EffTag* sub_0a0c330(const Unk_EffTagTable* pTable, StringId32 tagId) __asm__("_Z11sub_0a0c330PKvj");   // tag by id, NULL when absent
// Build `pDst` from `pSrc`: overwrite nModify existing tags, append nAdd new tags.
// Returns false when out of memory.  [I]
bool sub_0a0c440(Unk_EffTagTable* pDst, const Unk_EffTagTable* pSrc, U32 frame,
                 U32 nModify, const StringId32* pModifyIds, const U64* pModifyValues,
                 I32 nAdd, const StringId32* pAddIds, const U64* pAddValues,
                 const Unk_AllocContext* pContext, bool newEff);
I32        sub_09d4620(const Unk_EffTag* pTag);   // int value
float      sub_09d4630(const Unk_EffTag* pTag) __asm__("_Z11sub_09d4630PKv");   // float value
StringId32 sub_09d4640(const Unk_EffTag* pTag) __asm__("_Z11sub_09d4640PKv");   // symbol value
// render (TU ~1150) poked after an unload (the task graph calls are in unk/gamelib-tasks.h)
struct Unk_1524a70_20;
void          sub_0a307a0(Unk_1568970* p, U8* host);
void          sub_0a30870(Unk_1568970* p, U32 a);

// EFF header ("pEffectAnimInfo", 0x20 bytes, single-frame memory, align 0x10).  [V]
struct Unk_EffectAnimInfo
{
    U32              field_00;   // +0x00 [V] copied
    U32              pad_04;
    Unk_EffTagTable* m_pTags;    // +0x08 [V] tag table (0x18 bytes)
    U64              field_10;   // +0x10 [V] copied
    U16              field_18;   // +0x18 [V] copied
    U8               pad_1a[6];
};

// Allocator context id 0xb: single-frame memory [I: "out of single-frame memory"].
static inline void* Unk_AllocSingleFrame(U64 size)
{
    Unk_AllocContext ctx;
    ctx.field_00 = 0xb;
    return sub_0c81270(size, &ctx, 0x10);
}

static const StringId32 kEffFrameTag = 0x4ca3d4a0;   // tag that may not be changed (frame index) [V message]

// ---------------------------------------------------------------------------
// Effect record (Unk_EffInfo)
// ---------------------------------------------------------------------------

// @func 0x007b7f50
// Reset: clear the whole record, identity bound frame, defaults.
void Unk_EffInfo::Reset()
{
    memset(this, 0, sizeof(*this));
    m_frame = BoundFrame();
    m_hOwner.m_pRec = NULL;   // INFERRED: the handles are re-cleared field by field [V]
    m_hOwner.m_id = 0;
    m_hTarget.m_pRec = NULL;
    m_hTarget.m_id = 0;
    field_50 = -1.0f;
    field_54 = -1.0f;
    field_40 = 1.0f;
    field_44 = FLT_MAX;
    field_4c = 1.0f;
    m_rot = Unk_Vec4(_mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
    field_90 = 3;
    field_94 = 3;
}

// @func 0x007b8050 sym=_ZN11Unk_EffInfoC2Ev
Unk_EffInfo::Unk_EffInfo()
{
    Reset();
}

// @func 0x007b8180 sym=_ZN11Unk_EffInfoC2EjjP7Processjhm
Unk_EffInfo::Unk_EffInfo(U32 a1, U32 a2, Process* pTarget, U32 a4, U8 a5, U64 a6)
{
    Reset();
    field_04 = a1;
    field_08 = a2;
    Unk_ProcessHandle h;
    h.m_pRec = NULL;
    h.m_id = 0;
    if (pTarget) {
        h.m_pRec = pTarget->m_pHandle;
        h.m_id = pTarget->field_8c;
    }
    m_hTarget.m_pRec = h.m_pRec;
    m_hTarget.m_id = h.m_id;
    field_58 = a5;
    field_59 = a5;
    field_68 = a4;
    field_108 = a6;
}

// @func 0x007b8330 sym=_ZN11Unk_EffInfoC2EjjRK10BoundFramehm
Unk_EffInfo::Unk_EffInfo(U32 a1, U32 a2, const BoundFrame& frame, U8 a4, U64 a5)
{
    Reset();
    field_04 = a1;
    field_08 = a2;
    m_hTarget.m_pRec = NULL;
    m_hTarget.m_id = 0;
    field_58 = a4;
    field_59 = a4;
    m_frame = frame;
    field_68 = 0;
    field_108 = a5;
}

// ---------------------------------------------------------------------------
// Natives
// ---------------------------------------------------------------------------

// @func 0x007b84d0
// (new-eff eff frame [tag value]...): copy an EFF and give it a new frame and extra tags.
static Unk_ScriptValue DcNewEff(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    const Unk_EffectAnimInfo* pEffectAnimInfo =
        (const Unk_EffectAnimInfo*)it.sub_0811b90(g_1520710, g_1520714);
    RECON_ASSERTF(pEffectAnimInfo, "pEffectAnimInfo", s_file, "DcNewEff", 0x89,
                  "%s: called without passing a valid eff as the first argument", it.sub_0811900());

    const Unk_EffectAnimInfo* pResult = pEffectAnimInfo;
    U32 frame = it.sub_0811a90(0, g_1520714);
    if (frame != 0) {
        I32 first = it.m_index;
        Unk_EffectAnimInfo* pNew = (Unk_EffectAnimInfo*)Unk_AllocSingleFrame(0x20);
        Unk_EffTagTable* pTags = (Unk_EffTagTable*)Unk_AllocSingleFrame(0x18);
        if (pNew && pTags) {
            *pNew = *pEffectAnimInfo;
            pNew->m_pTags = pTags;
            I32 rest = argc - first;
            I32 n = rest / 2;
            StringId32* ids = NULL;
            U64* values = NULL;
            if (rest >= 2) {
                ScopedTempAllocator scoped("", 0, "");
                ids = new StringId32[n];
                values = new U64[n];
                StringId32* pId = ids;
                U64* pValue = values;
                for (I32 i = first; i < argc - 1; i += 2) {
                    StringId32 id = it.sub_0811a90(0, g_1520714);
                    U64 value = (U64)it.sub_0811b70(NULL, g_1520714);
                    if (id == 0)
                        continue;
                    if (id == kEffFrameTag) {
                        sub_0bedd70("WARNING: %s: you cannot change the frame index of an EFF (ignored)\n",
                                    it.sub_0811900());
                        continue;
                    }
                    *pId++ = id;
                    *pValue++ = value;
                }
                // UNRESOLVED (original behaviour kept): the arrays are used after the
                // scoped temp allocator is gone, and n counts skipped pairs too.
            }
            Unk_AllocContext ctx;
            ctx.field_00 = 0xb;
            if (sub_0a0c440(pTags, pEffectAnimInfo->m_pTags, frame, 0, NULL, NULL, n, ids, values, &ctx, true))
                return Unk_SVPtr(pNew);
        }
        it.sub_08118f0("%s: out of single-frame memory", it.sub_0811900());
    }
    return Unk_SVPtr(pResult);
}

// @func 0x007b8850
// (modify-eff eff [tag value]...): copy an EFF, changing existing tags and adding new ones.
static Unk_ScriptValue DcModifyEff(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    const Unk_EffectAnimInfo* pEffectAnimInfo =
        (const Unk_EffectAnimInfo*)it.sub_0811b90(g_1520710, g_1520714);
    RECON_ASSERTF(pEffectAnimInfo, "pEffectAnimInfo", s_file, "DcModifyEff", 0xe2,
                  "%s: called without passing a valid eff as the first argument", it.sub_0811900());

    I32 first = it.m_index;
    I32 rest = argc - first;
    if (rest < 2)
        return Unk_SVPtr(pEffectAnimInfo);

    Unk_EffectAnimInfo* pNew = (Unk_EffectAnimInfo*)Unk_AllocSingleFrame(0x20);
    Unk_EffTagTable* pTags = (Unk_EffTagTable*)Unk_AllocSingleFrame(0x18);
    if (!pNew || !pTags) {
        it.sub_08118f0("%s: out of single-frame memory", it.sub_0811900());
        return Unk_SVPtr(pEffectAnimInfo);
    }
    *pNew = *pEffectAnimInfo;
    pNew->m_pTags = pTags;

    ScopedTempAllocator scoped("", 0, "");
    I32 n = rest / 2;
    StringId32* modIds = new StringId32[n];
    StringId32* addIds = new StringId32[n];
    U64* modValues = new U64[n];
    U64* addValues = new U64[n];
    StringId32* pModId = modIds;
    StringId32* pAddId = addIds;
    U64* pModValue = modValues;
    U64* pAddValue = addValues;
    for (I32 i = first; i < argc - 1; i += 2) {
        StringId32 id = it.sub_0811a90(0, g_1520714);
        U64 value = (U64)it.sub_0811b70(NULL, g_1520714);
        if (id == 0)
            continue;
        if (id == kEffFrameTag) {
            sub_0bedd70("WARNING: %s: you cannot change the frame index of an EFF (ignored)\n",
                        it.sub_0811900());
        } else if (sub_0a0c330(pEffectAnimInfo->m_pTags, id)) {
            *pModId++ = id;
            *pModValue++ = value;
        } else if (value) {
            *pAddId++ = id;
            *pAddValue++ = value;
        }
    }
    Unk_AllocContext ctx;
    ctx.field_00 = 0xb;
    if (sub_0a0c440(pTags, pEffectAnimInfo->m_pTags, 0, (U32)(pModId - modIds), modIds, modValues,
                    (I32)(pAddId - addIds), addIds, addValues, &ctx, false))
        return Unk_SVPtr(pNew);
    it.sub_08118f0("%s: out of single-frame memory", it.sub_0811900());
    return Unk_SVPtr(pEffectAnimInfo);
}

// @func 0x007b8cc0
// (eff-tag-int32 eff tag default)
static Unk_ScriptValue DcEffTagInt32(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    const Unk_EffectAnimInfo* pEffectAnimInfo =
        (const Unk_EffectAnimInfo*)it.sub_0811b90(g_1520710, g_1520714);
    RECON_ASSERTF(pEffectAnimInfo, "pEffectAnimInfo", s_file, "DcEffTagInt32", 0x13d,
                  "%s: called without passing a valid eff as the first argument", it.sub_0811900());
    StringId32 id = it.sub_0811a90(0, g_1520714);
    I32 value = it.sub_08119f0(0, g_1520714);
    if (const Unk_EffTag* pTag = sub_0a0c330(pEffectAnimInfo->m_pTags, id))
        value = sub_09d4620(pTag);
    return Unk_SV((U64)(I64)value);
}

// @func 0x007b8de0
// (eff-tag-float eff tag default)
static Unk_ScriptValue DcEffTagFloat(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    const Unk_EffectAnimInfo* pEffectAnimInfo =
        (const Unk_EffectAnimInfo*)it.sub_0811b90(g_1520710, g_1520714);
    RECON_ASSERTF(pEffectAnimInfo, "pEffectAnimInfo", s_file, "DcEffTagFloat", 0x150,
                  "%s: called without passing a valid eff as the first argument", it.sub_0811900());
    StringId32 id = it.sub_0811a90(0, g_1520714);
    float value = it.NextFloat(0.0f, g_1520714);
    if (const Unk_EffTag* pTag = sub_0a0c330(pEffectAnimInfo->m_pTags, id))
        value = sub_09d4630(pTag);
    return Unk_SVFloat(value);
}

// @func 0x007b8f10
// (eff-tag-symbol eff tag default)
static Unk_ScriptValue DcEffTagSymbol(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    const Unk_EffectAnimInfo* pEffectAnimInfo =
        (const Unk_EffectAnimInfo*)it.sub_0811b90(g_1520710, g_1520714);
    RECON_ASSERTF(pEffectAnimInfo, "pEffectAnimInfo", s_file, "DcEffTagSymbol", 0x163,
                  "%s: called without passing a valid eff as the first argument", it.sub_0811900());
    StringId32 id = it.sub_0811a90(0, g_1520714);
    StringId32 value = it.sub_0811a90(0, g_1520714);
    if (const Unk_EffTag* pTag = sub_0a0c330(pEffectAnimInfo->m_pTags, id))
        value = sub_09d4640(pTag);
    return Unk_SV(value);
}

// @func 0x007b9030
// Evaluate the defun `defunId` with (eff, user id of a, user id of b); the result must
// be a block of single-frame memory, otherwise `pDefault` is kept.  The first
// argument is never read (a `this` of an unused object [I]).
const void* sub_07b9030(void* pUnused, Process* a, Process* b, const void* pDefault, StringId32 defunId)
{
    (void)pUnused;
    if (!pDefault)
        return NULL;
    if (defunId) {
        if (const Unk_ScriptLambda* pLambda = (const Unk_ScriptLambda*)LookupPointer(defunId)) {
            Unk_ScriptValue args[3];
            args[0].m_u64 = 0;
            args[1].m_u64 = 0;
            args[2].m_u64 = 0;
            args[0].m_ptr = (void*)pDefault;
            args[1].m_u64 = a ? a->field_a8 : 0;
            args[2].m_u64 = b ? b->field_a8 : 0;
            Unk_ScriptValue r = EvalEx(pLambda, 3, args);
            if (r.m_ptr) {
                Unk_AllocContext ctx;
                ctx.field_00 = 0xb;
                Unk_Allocator* pAlloc = sub_0c7d170(&ctx);
                typedef bool (*Fn)(Unk_Allocator*, const void*);
                if (((Fn)pAlloc->vtbl->slot_50[3])(pAlloc, r.m_ptr))   // slot +0x68: owns the block [I]
                    return r.m_ptr;
                sub_0bedd70("the defun (%s ...) did not return a valid EFF!\n", "");
            }
        }
    }
    return pDefault;
}

// ---------------------------------------------------------------------------
// Script observer (vtable 0x14dd740).  Copy of the base declaration in
// src/shared/ndlib/script/script-manager.cpp (vtable 0x14f2430).  Keep identical.
// ---------------------------------------------------------------------------
struct Unk_ScriptObserverArg
{
    uint32_t m_value;
    Unk_ScriptObserverArg() {}
    Unk_ScriptObserverArg(const Unk_ScriptObserverArg &o) : m_value(o.m_value) {}
};
class Unk_ScriptObserver
{
public:
    Unk_ScriptObserver(const char *file, uint32_t line, const char *func, uint32_t key);
    virtual ~Unk_ScriptObserver() {}
    virtual void vf_10(uint32_t a, uint32_t b, uint32_t key, uint64_t d, uint64_t e,
                       Unk_ScriptObserverArg arg);
    virtual void vf_18(uint32_t a, uint32_t b, uint32_t key, uint64_t d, uint64_t e, uint64_t f,
                       uint64_t g, Unk_ScriptObserverArg arg);
    virtual void vf_20(uint32_t a, uint32_t b, uint32_t key, uint64_t d, Unk_ScriptObserverArg arg);
    virtual void vf_28(uint32_t a, Unk_ScriptObserverArg arg);
    virtual void vf_30(uint32_t a, Unk_ScriptObserverArg arg, uint64_t c, uint64_t d, uint64_t e);
    virtual void vf_38(uint32_t a, Unk_ScriptObserverArg arg);

    Unk_ScriptObserver *m_next;    // +0x08 ring link
    Unk_ScriptObserver *m_prev;    // +0x10
    uint32_t            m_key;     // +0x18 0 = global ring
    const char         *m_file;    // +0x20
    uint32_t            m_line;    // +0x28
};
void sub_0bba720(Unk_ScriptObserver *obs);   // RegisterObserver

static const uint32_t kEffModuleId = 0x918e6e5f;   // module watched by the observer [V]; string UNRESOLVED

class Unk_EffScriptObserver : public Unk_ScriptObserver
{
public:
    Unk_EffScriptObserver() : Unk_ScriptObserver("", 0, "", 0) { m_count = 0; }
    virtual ~Unk_EffScriptObserver();                                    // 0x7b7f30 / 0x7b9110
    virtual void vf_28(uint32_t a, Unk_ScriptObserverArg arg);          // 0x7b9120 module unloaded [I]
    virtual void vf_38(uint32_t a, Unk_ScriptObserverArg arg);          // 0x7b91b0 module loaded [I]

    I32 m_count;   // +0x2c [V] loads seen of kEffModuleId
};

// @func 0x007b9110 sym=_ZN21Unk_EffScriptObserverD0Ev
// @func 0x007b7f30 sym=_ZN21Unk_EffScriptObserverD1Ev
Unk_EffScriptObserver::~Unk_EffScriptObserver()
{
}

// @func 0x007b91c0
// Process walk callback: kill game objects that own effect data.
static bool sub_07b91c0(Process* pProcess, void* pData)
{
    (void)pData;
    Process* pObj = (Process*)sub_07dbfd0(pProcess);
    if (pObj && *(void**)((U8*)pObj + 0x160))   // NdGameObject +0x160 [V]; role effect data [I]
        sub_0a7f5b0(pObj);
    return true;
}

// @func 0x007b9120
void Unk_EffScriptObserver::vf_28(uint32_t a, Unk_ScriptObserverArg arg)
{
    (void)arg;
    if (a != kEffModuleId || m_count <= 0)
        return;
    sub_0a7a750(&g_1769bb0, g_1769bb0.field_c0, sub_07b91c0, NULL);
    if (Unk_TaskNode* pNode = sub_0835960(g_164a780, 0)) {
        auto p = (Unk_1568970*)g_1524a70.field_20;
        sub_0a307a0(p, 0);
        sub_0a30870(p, 0);
        sub_0836be0(pNode, sub_0836450(pNode));
    }
}

// @func 0x007b91b0
void Unk_EffScriptObserver::vf_38(uint32_t a, Unk_ScriptObserverArg arg)
{
    (void)arg;
    if (a == kEffModuleId)
        ++m_count;
}

Unk_EffScriptObserver g_16451b8;

// @func 0x007b7f40
// Called from GameInitInternal.
void sub_07b7f40()
{
    sub_0bba720(&g_16451b8);
}

// ---------------------------------------------------------------------------
// Static initialiser (0x7b91f0): the observer, then the natives in source order.
// ---------------------------------------------------------------------------
Unk_ScriptNativeRecord g_16451e8;
Unk_ScriptNativeRecord g_1645200;
Unk_ScriptNativeRecord g_1645218;
Unk_ScriptNativeRecord g_1645230;
Unk_ScriptNativeRecord g_1645248;

// Q14: internal linkage, so the constructor is inlined into the static initialiser.
namespace {
// @func 0x007b91f0 sym=_GLOBAL__sub_I_nd_effect_control.cpp
struct Unk_StaticInit_794
{
    Unk_StaticInit_794()
    {
        RECON_REGISTER_NATIVE(g_16451e8, "new-eff", DcNewEff);
        RECON_REGISTER_NATIVE(g_1645200, "modify-eff", DcModifyEff);
        RECON_REGISTER_NATIVE(g_1645218, "eff-tag-int32", DcEffTagInt32);
        RECON_REGISTER_NATIVE(g_1645230, "eff-tag-float", DcEffTagFloat);
        RECON_REGISTER_NATIVE(g_1645248, "eff-tag-symbol", DcEffTagSymbol);
    }
} s_staticInit794;
}  // namespace
