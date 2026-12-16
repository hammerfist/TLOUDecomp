// tu_0809.cpp
//
// TU 809, 34 functions, 0x007cd660 .. 0x007ce1cc.  No source path string in the image.
//
// What it is: NdLocatableObject, the Process subclass that owns a BoundFrame (a locator
// bound to an optional rigid body), and its snapshot NdLocatableSnapshot.  Both class
// names and their parents come from the type registrations in the static initialiser
// 0x7ce0f0 ("NdLocatableObject" <- "Process", "NdLocatableSnapshot" <- "ProcessSnapshot").
// INFERRED: the original file is probably gamelib/gameplay/nd-locatable-object.cpp (it sits
// between process-phys-rope.cpp and nd-attachable-object.cpp in link order), but no string
// says so.
//
// Class declaration: src/include/unk/game-object.h (NdLocatableObject, NdLocatableSnapshot).
// Every other name here is a placeholder; roles are INFERRED from the code.
#include <stddef.h>
#include <stdint.h>

#include "unk/process.h"
#include "unk/bound-frame.h"
#include "unk/level.h"          // EntitySpawner, sub_07962e0, sub_0796840
#include "unk/ndlib-util.h"     // Unk_TypeRecord
#include "unk/msg.h"            // sub_0c84640 'PrintToActiveMsgOutput'
#include "unk/startup.h"        // sub_0c84610 (message channel), sub_0c84a70
#include "unk/game-object.h"

void* operator new(size_t size);
void  operator delete(void* p) noexcept;
inline void* operator new(size_t, void* p) noexcept { return p; }

void sub_0bedd70(const char* fmt, ...);                 // script/error print (same declaration as nd-script-funcs.cpp)
void sub_0a7f2f0(Process* p, const char* fmt, ...);     // process.cpp: formatted process error (passes the text to vf_168)

// Type records (0x90 bytes each, built by the static initialiser below).
Unk_TypeRecord g_1645df0;   // "NdLocatableObject"
Unk_TypeRecord g_1645e80;   // "NdLocatableSnapshot"

// ---------------------------------------------------------------------------
// NdLocatableObject
// ---------------------------------------------------------------------------

// @func 0x007cd660 sym=_ZL25NdLocatableObject_FactoryPvS_
// Name: DB 'NdLocatableObject::$TypeFactory' [string-evidence: type record].
static void* NdLocatableObject_Factory(void* a, void* b)
{
    (void)a;
    if (b == NULL)
        b = operator new(sizeof(NdLocatableObject));
    return new (b) NdLocatableObject();
}

// @func 0x007cd6c0
// INFERRED: checked downcast Process* -> NdLocatableObject* (is-a test against g_1645df0).
NdLocatableObject* sub_07cd6c0(Process* p)
{
    if (p == NULL)
        return NULL;
    return Unk_TypeRecordIsA(p->field_38, &g_1645df0) ? (NdLocatableObject*)p : NULL;
}

// @func 0x007cd700
// INFERRED: const overload of sub_07cd6c0 (identical code, no direct callers).
const NdLocatableObject* sub_07cd700(const Process* p)
{
    if (p == NULL)
        return NULL;
    return Unk_TypeRecordIsA(p->field_38, &g_1645df0) ? (const NdLocatableObject*)p : NULL;
}

// @func 0x007cd740
NdLocatableObject::NdLocatableObject()
{
    m_pSpawner = NULL;
    m_bindSpawnerId = 0;
}

// @func 0x007cd790
// @func 0x007cd7a0 sym=_ZN17NdLocatableObjectD0Ev
NdLocatableObject::~NdLocatableObject()
{
}

// @func 0x007cd7c0
// The exact class NdLocatableObject reports 0, subclasses keep Process' 0x100.
U32 NdLocatableObject::vf_80()
{
    if (((Unk_TypeRecord*)field_38)->id == g_1645df0.id)
        return 0;
    return Process::vf_80();
}

// @func 0x007cd7e0
void NdLocatableObject::RefreshSnapshot(ProcessSnapshot* pSnapshot)
{
    if (pSnapshot && Unk_TypeRecordIsA(pSnapshot->m_pTypeRecord, &g_1645e80)) {
        NdLocatableSnapshot* s = (NdLocatableSnapshot*)pSnapshot;
        s->m_bindSpawnerId = m_bindSpawnerId;
        s->m_boundFrame = m_boundFrame;
        s->m_pSpawner = m_pSpawner;
    }
    Process::RefreshSnapshot(pSnapshot);
}

// @func 0x007cd860
// INFERRED: checked downcast ProcessSnapshot* -> NdLocatableSnapshot*.
NdLocatableSnapshot* sub_07cd860(ProcessSnapshot* p)
{
    if (p == NULL)
        return NULL;
    return Unk_TypeRecordIsA(p->m_pTypeRecord, &g_1645e80) ? (NdLocatableSnapshot*)p : NULL;
}

// @func 0x007cd8a0
// Creates the snapshot through the NdLocatableSnapshot type record.
ProcessSnapshot* NdLocatableObject::vf_170()
{
    return (ProcessSnapshot*)sub_0bebbc0(&g_1645e80, this, NULL);
}

// @func 0x007cd8c0
// INFERRED: same body as vf_170 as a free function (no references in the image).
ProcessSnapshot* sub_07cd8c0(NdLocatableObject* p)
{
    return (ProcessSnapshot*)sub_0bebbc0(&g_1645e80, p, NULL);
}

// @func 0x007cd8e0
// Init.  Spawn info (vt_14ed1f0 layout): +0x58 own spawner, +0x70 bind spawner,
// +0x20 initial locator (vf_180).  Binds to the bind spawner's process at the joint/
// attach id read with key 0x990eb6f7 (UNRESOLVED name), failing with 0xcf10003.
I32 NdLocatableObject::vf_60(Unk_ProcessSpawnInfo* pInfo)
{
    Unk_SpawnInfo_14ed1f0* info = (Unk_SpawnInfo_14ed1f0*)pInfo;

    m_bindSpawnerId = 0;
    if (const EntitySpawner* pBind = (const EntitySpawner*)info->field_70)
        m_bindSpawnerId = pBind->m_nameId;

    // UNRESOLVED: spawn-info slot +0x20 is declared without parameters in unk/process.h;
    // here it is called as (key, const I32* pDefault) and returns a 32-bit id.
    I32 def = 0;
    typedef StringId32 (*Unk_GetIdFn)(Unk_ProcessSpawnInfo*, StringId32, const I32*);
    const StringId32 attachId = ((Unk_GetIdFn)(*(void***)pInfo)[4])(pInfo, 0x990eb6f7, &def);

    if (const EntitySpawner* pSpawner = (const EntitySpawner*)info->field_58) {
        if (pSpawner->m_pParent) {
            Unk_Binding b = sub_07962e0(pSpawner);
            if (!b.m_handle.ToBody())
                sub_0bedd70("unable to parent %s to %s at joint %s\n", pSpawner->m_name,
                            pSpawner->m_pParent->m_name, "");
        }
        pSpawner = (const EntitySpawner*)info->field_58;
        if (pSpawner && !(*(const U16*)&pSpawner->m_flags & 0x800))
            m_pSpawner = (EntitySpawner*)pSpawner;
    }

    I32 rc = Process::vf_60(pInfo);
    if (rc > 0)
        return rc;

    vf_1a8(0);
    vf_180((U64)pInfo);

    if (const EntitySpawner* pBind = (const EntitySpawner*)info->field_70) {
        Process* p = sub_0796840(pBind);
        if (p == NULL) {
            static const char* const kFmt =
                "Spawned entity \"%s\" when bind spawner \"%s\" is NOT spawned or is invalid\n";
            sub_0c84610(2);
            sub_0c84640(kFmt, vf_30(), pBind->m_name);
            sub_0a7f2f0(this, kFmt, vf_30(), pBind->m_name);
            return 0xcf10003;
        }
        // INFERRED: the bind process is an NdGameObject (no type check in the code).
        const U64 body = ((NdGameObject*)p)->vf_418(attachId);
        if (body == 0) {
            sub_0c84610(2);
            sub_0c84640("Spawned entity \"%s\" when bind spawner \"%s\" is NOT spawned or is invalid\n",
                        vf_30(), pBind->m_name);
            sub_0a7f2f0(this, "Spawned entity \"%s\" when bind spawner %s doesn't have valid RigidBody\n",
                        vf_30(), pBind->m_name);
            return 0xcf10003;
        }
        NdLocatableObject::vf_1a8(body);
    }

    if (((Unk_TypeRecord*)field_38)->id == g_1645df0.id) {
        m_flags &= ~0x100000u;
        sub_0a802f0(this, info->GetNameId(field_a8));
    }
    return rc;
}

// @func 0x007cdb00
// INFERRED: BindToRigidBody(const RigidBody* pBody).  Rebinds m_boundFrame keeping the
// world locator; refuses (with the original's message, then rebinding to the old body)
// to bind onto a process that is not in an earlier update bucket.  Calls vf_1b8(old, new)
// before and vf_1c0(old, &oldParentSpace, new) after the change.
void NdLocatableObject::vf_1a8(U64 a1)
{
    const RigidBody* pBody = (const RigidBody*)a1;
    {
        Unk_Binding b(pBody);
        if (m_boundFrame == b)
            return;
    }
    RigidBody* pOld = m_boundFrame.m_handle.ToBody();
    Process* pOwner = NULL;
    if (pBody)
        pOwner = sub_0a6c2d0(pBody);
    if (pOwner == this)
        return;
    if (pOwner) {
        const I32 myBucket = (I32)sub_0a7a0e0(&g_1769bb0, this);
        const I32 otherBucket = (I32)sub_0a7a0e0(&g_1769bb0, pOwner);
        if (otherBucket >= myBucket) {
            sub_0bedd70("NdLocatableObject: ILLEGAL BINDING!\n");
            sub_0c84610(6);
            sub_0c84a70("Process %s (bucket %d) is binding itself to process %s (bucket %d) (it is only "
                        "legal to bind onto a process in an earlier bucket)\n",
                        vf_30(), myBucket, pOwner->vf_30(), otherBucket);
            pBody = pOld;
        }
    }
    {
        Unk_Binding b(pBody);
        if (m_boundFrame == b)
            return;
    }
    vf_1b8((U64)pOld, (U64)pBody);
    Locator oldParent = *m_boundFrame.GetParentSpace();
    m_boundFrame.sub_0a7c150(Unk_Binding(pBody));
    m_bindSpawnerId = 0;
    if (pOwner && pBody) {
        if (const EntitySpawner* pSpawner = (const EntitySpawner*)pOwner->vf_138())
            m_bindSpawnerId = pSpawner->m_nameId;
    }
    if (pBody) {
        Locator tmp = oldParent;
        vf_1c0((U64)pOld, (U64)&tmp, (U64)pBody);
    }
}

// @func 0x007cdcf0
// INFERRED: initial locator from the spawn info (+0x20, a Locator*): world position and
// the normalised rotation.
void NdLocatableObject::vf_180(U64 a1)
{
    const Locator* pLoc = (const Locator*)((Unk_ProcessSpawnInfo*)a1)->field_20;
    if (pLoc == NULL)
        return;
    Locator l;
    l.m_pos = pLoc->m_pos;
    const __m128 q = pLoc->m_rot.m;
    l.m_rot = _mm_mul_ps(q, UnkV_RsqrtNR(UnkV_Dot4(q, q)));
    m_boundFrame.SetLocatorWs(l);
    vf_1c8();
}

// @func 0x007cdd90
// INFERRED: SetLocatorWs.
void NdLocatableObject::sub_07cdd90(const Locator& locWs)
{
    m_boundFrame.SetLocatorWs(locWs);
    vf_1c8();
}

// @func 0x007cddc0
// INFERRED: SetBoundFrame.
void NdLocatableObject::sub_07cddc0(const BoundFrame& frame)
{
    m_boundFrame = frame;
    vf_1c8();
}

// @func 0x007cddf0
// INFERRED: set the locator in parent space.
void NdLocatableObject::sub_07cddf0(const Locator& locPs)
{
    m_boundFrame.m_loc.m_pos.m = locPs.m_pos.m;
    m_boundFrame.m_loc.m_rot.m = locPs.m_rot.m;
    vf_1c8();
}

// @func 0x007cde20
// INFERRED: set the world position.
void NdLocatableObject::sub_07cde20(const Unk_Vec4& posWs)
{
    m_boundFrame.sub_0a7c000(posWs);
    vf_1c8();
}

// @func 0x007cde50
// INFERRED: set the position in parent space.
void NdLocatableObject::sub_07cde50(const Unk_Vec4& posPs)
{
    m_boundFrame.m_loc.m_pos.m = posPs.m;
    vf_1c8();
}

// @func 0x007cde70
// INFERRED: move by a world-space offset.
void NdLocatableObject::sub_07cde70(const Unk_Vec4& deltaWs)
{
    Locator l = m_boundFrame.GetLocatorWs();
    Unk_Vec4 pos(_mm_add_ps(l.m_pos.m, deltaWs.m));
    m_boundFrame.sub_0a7c000(pos);
    vf_1c8();
}

// @func 0x007cded0
// INFERRED: set the world rotation.
void NdLocatableObject::sub_07cded0(const Unk_Vec4& rotWs)
{
    m_boundFrame.sub_0a7c0a0(rotWs);
    vf_1c8();
}

// @func 0x007cdf00
// INFERRED: set the rotation in parent space.
void NdLocatableObject::sub_07cdf00(const Unk_Vec4& rotPs)
{
    m_boundFrame.m_loc.m_rot.m = rotPs.m;
    vf_1c8();
}

// @func 0x007cdf20
// INFERRED: the rigid body the frame is bound to (NULL when unbound or gone).
RigidBody* NdLocatableObject::sub_07cdf20() const
{
    return m_boundFrame.m_handle.ToBody();
}

// @func 0x007cdf30
void NdLocatableObject::vf_1b8(U64 a1, U64 a2)
{
    (void)a1;
    (void)a2;
}

// @func 0x007cdf40
void NdLocatableObject::vf_1c0(U64 a1, U64 a2, U64 a3)
{
    (void)a1;
    (void)a2;
    (void)a3;
}

// @func 0x007cdf50
// INFERRED: bind to the body of another binding (a1 = const Unk_Binding*).
void NdLocatableObject::vf_1b0(U64 a1)
{
    vf_1a8((U64)((const Unk_Binding*)a1)->m_handle.ToBody());
}

// @func 0x007cdf80
// INFERRED: the binding part of m_boundFrame, by value.
Unk_Binding NdLocatableObject::sub_07cdf80() const
{
    return m_boundFrame;
}

// @func 0x007cdfc0
// INFERRED: the process that owns the bound rigid body.
Process* NdLocatableObject::sub_07cdfc0() const
{
    if (const RigidBody* pBody = m_boundFrame.m_handle.ToBody())
        return sub_0a6c2d0(pBody);
    return NULL;
}

// @func 0x007cdff0
// INFERRED: name id of the own spawner, 0 without one.
U32 NdLocatableObject::vf_190()
{
    return m_pSpawner ? m_pSpawner->m_nameId : 0;
}

// ---------------------------------------------------------------------------
// NdLocatableSnapshot
// ---------------------------------------------------------------------------

// @func 0x007ce010 sym=_ZL27NdLocatableSnapshot_FactoryPvS_
// Name: DB 'NdLocatableSnapshot::$TypeFactory' [string-evidence: type record].
static void* NdLocatableSnapshot_Factory(void* a, void* b)
{
    if (b == NULL)
        b = operator new(sizeof(NdLocatableSnapshot));
    return new (b) NdLocatableSnapshot((Process*)a);
}

// @func 0x007ce090
// INFERRED: the NdLocatableSnapshot type record.
Unk_TypeRecord* sub_07ce090()
{
    return &g_1645e80;
}

// @func 0x007ce0a0
// INFERRED: second copy of sub_07cd860 (const overload).
const NdLocatableSnapshot* sub_07ce0a0(const ProcessSnapshot* p)
{
    if (p == NULL)
        return NULL;
    return Unk_TypeRecordIsA(p->m_pTypeRecord, &g_1645e80) ? (const NdLocatableSnapshot*)p : NULL;
}

// @func 0x007ce0e0
void NdLocatableObject::vf_128()
{
}

// @func 0x007ce0f0 sym=_GLOBAL__sub_I_tu_0809.cpp
// Static initialiser: the two type records (heap sizes 0x10000 and 0xd0).
static void RegisterTypes()
{
    static const char kName[] = "NdLocatableObject";
    StringId32 id = StringToStringId(kName, true);
    sub_0beb8e0(&g_1645df0, (void*)kName, id, NdLocatableObject_Factory, 0x10000,
                StringToStringId("Process", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_1645df0, g_1520448);
    static const char kSnap[] = "NdLocatableSnapshot";
    id = StringToStringId(kSnap, true);
    sub_0beb8e0(&g_1645e80, (void*)kSnap, id, NdLocatableSnapshot_Factory, 0xd0,
                StringToStringId("ProcessSnapshot", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_1645e80, g_1520448);
}
// Q14: internal linkage, so the constructor is inlined into the static initialiser.
namespace {
struct Unk_Init0809 { Unk_Init0809() { RegisterTypes(); } } s_init0809;
}  // namespace
