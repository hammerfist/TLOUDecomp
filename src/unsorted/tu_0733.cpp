// Reconstruction of TU 733 (0x736870..0x736e9f, 16 functions).
// Reconstruction by o55-gunk-6.
// No source-path string (no asserts).  The TU sits among the gamelib/audio TUs (arm.cpp is
// TU 725) and its spawner is called by arm.cpp (0x70d540); the file name is not evidenced.
//
// Contents: Listener, a Process (type record g_162ce08, parent "Process", 0x100 bytes, vtable
// 0x14d89a0) with one state "Active" (record g_162ce98, priority 6).  A Listener keeps a
// position (+0xd0) and a TU 831 region object (+0xe0) that it updates when it receives event
// 0xf4e74c83 with a position; +0xe8 is its listener index (0 or 1).  Two handles at g_162cde0
// keep the two listeners; sub_0736b40 sends the position to a live one or spawns it,
// sub_0736d10 / sub_0736d50 kill them.
//
// Names with image evidence: Listener (type registration), its state Active.  Member names
// and roles are INFERRED.
#include <stddef.h>
#include <stdint.h>
#include <immintrin.h>

#include "unk/process.h"
#include "unk/ndlib-util.h"   // Unk_TypeRecord, sub_0becb40
#include "unk/bound-frame.h"  // Locator
#include "unk/game-object.h"  // Unk_StateRecord, Unk_ProcessStateObj, sub_001b9a0, sub_0a802a0
#include "unk/sfx-process.h"  // g_1622210, sub_07077d0, sub_0736b40, sub_0736d10, sub_0736d50, g_162ce00/01
#include "unk/region.h"       // Unk_07fde00 (TU 831), g_1647396, sub_0804600

void* operator new(size_t size);
inline void* operator new(size_t, void* p) noexcept { return p; }

class Listener : public Process
{
public:
    Listener() {}
    virtual ~Listener();
    virtual void vf_10(I64 delta, uintptr_t lo, uintptr_t hi);   // relocate
    virtual void vf_58();                                         // go to "Active"
    virtual I32  vf_60(Unk_ProcessSpawnInfo* pInfo);              // Init
    virtual void vf_70();
    virtual void vf_78(Unk_Event* pEvent);                        // event handler
    virtual void vf_e0();

    class Active;

    U8           pad_c8[8];
    float        m_pos[4];    // +0xd0 [V] position (unaligned 16-byte copies)
    Unk_07fde00* m_pRegion;   // +0xe0 [V] TU 831 object, id 0x794b37d3 [I role]
    U32          m_index;     // +0xe8 [V] spawn info +0x3c: listener index (0 or 1)
    U8           pad_ec[0x100 - 0xec];
};

class Listener::Active : public Unk_ProcessStateObj   // vtable 0x14d8b30
{
public:
    virtual ~Active();
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);
};

// File-local: the two listener handles {record, id} (16-byte entries, zeroed by the static
// initialiser).  Only this TU touches them.  UNRESOLVED: original handle class.
struct Unk_ListenerHandle
{
    Unk_ProcessHandleRec* m_pRec;   // +0x00
    U32                   m_id;     // +0x08
    U32                   pad_0c;
    Unk_ListenerHandle() : m_pRec(NULL), m_id(0) {}
};
extern Unk_ListenerHandle g_162cde0[2];   // [V] lea-addressed (extern form)

Unk_ListenerHandle g_162cde0[2];
Unk_TypeRecord     g_162ce08;   // type record "Listener"
Unk_StateRecord    g_162ce98;   // state record Listener "Active"

// @func 0x00736870 sym=_ZL16Listener_FactoryPvS_
// Name: DB 'Listener::$TypeFactory' [string-evidence: type record].
static void* Listener_Factory(void* a, void* b)
{
    (void)a;
    if (b == NULL)
        b = operator new(sizeof(Listener));
    return new (b) Listener();
}

// @func 0x007368b0
// Init: Process::Init, then flag 0x40000, the position (spawn info +0x20), the region object and
// the listener index (spawn info +0x3c).
I32 Listener::vf_60(Unk_ProcessSpawnInfo* pInfo)
{
    const I32 rc = Process::vf_60(pInfo);
    if (rc > 0)
        return rc;
    m_flags |= 0x40000;
    _mm_storeu_ps(m_pos, _mm_loadu_ps((const float*)pInfo->field_20));
    Unk_07fde00* pRegion = (Unk_07fde00*)operator new(0x40);
    sub_07fde00(pRegion, 0x794b37d3, true);
    m_pRegion = pRegion;
    m_index = pInfo->field_3c;
    return 0;
}

// @func 0x00736920 sym=_ZN8ListenerD2Ev
// @func 0x00736960 sym=_ZN8ListenerD0Ev
Listener::~Listener()
{
    sub_07fe060(m_pRegion, NULL);
}

// @func 0x007369a0
void Listener::vf_e0()
{
    sub_07fefa0(m_pRegion, m_pLevel, NULL);
}

// @func 0x007369c0
void Listener::vf_70()
{
    vf_58();
}

// @func 0x007369d0
// Event 0xf4e74c83: parameter 0 points to the new position; update the region object with it
// (and, for listener 0, two debug hooks), then keep it.  Other events go to Process.
void Listener::vf_78(Unk_Event* pEvent)
{
    if (pEvent->m_message != 0xf4e74c83) {
        Process::vf_78(pEvent);
        return;
    }
    const Unk_BoxedValue* pArg = pEvent->m_numParams > 0 ? &pEvent->m_params[0] : &g_17697c0;
    float pos[4];
    _mm_storeu_ps(pos, _mm_loadu_ps((const float*)pArg->m_value));
    sub_07fe1f0(m_pRegion, pos, NULL, 0, 3.0f);
    if (m_index == 0) {
        if (g_162ce00)
            sub_07fe1b0(m_pRegion, 0, 0);
        if (g_162ce01)
            sub_0804600(g_1647396, pos);
    }
    _mm_storeu_ps(m_pos, _mm_loadu_ps(pos));
}

// @func 0x00736a90
// Relocation: the region object relocates itself, then its pointer is moved when it lies in
// [lo, hi).
void Listener::vf_10(I64 delta, uintptr_t lo, uintptr_t hi)
{
    if (m_pRegion)
        m_pRegion->vf_00(delta, lo, hi);
    char* q = (char*)m_pRegion;
    if (q < (char*)hi && q >= (char*)lo && q)
        m_pRegion = (Unk_07fde00*)(q + delta);
    Process::vf_10(delta, lo, hi);
}

// @func 0x00736b00
// Name: DB 'Listener::Active::$StateFactory' [string-evidence].
Unk_ProcessStateObj* Listener::Active::StateFactory(const Unk_StateRecord* pRecord, void* pMem)
{
    (void)pMem;
    Active* s = new Active;
    s->m_pRecord = pRecord;
    return s;
}

// @func 0x00736b30
void Listener::vf_58()
{
    sub_0a802a0(this, &g_162ce98);
}

// @func 0x00736b40
// Sends the position to listener `index` when its process is alive, otherwise spawns it there
// (type 0x263b65f2 under the SfxTree, identity rotation) and keeps its handle.  Only while
// bit 0 of the ARM's +0x40 word is set.
void sub_0736b40(I32 index, const float* pPos)
{
    const bool enabled = sub_07077d0(&g_1622210);
    if (index < 0 || index > 1 || !enabled)
        return;
    Unk_ListenerHandle& h = g_162cde0[index];
    Unk_ProcessHandleRec* pRec = h.m_pRec;
    U32 id;
    if (pRec && (id = h.m_id) != 0 && pRec->m_pProcess && pRec->m_pProcess->field_8c == id) {
        Unk_BoxedValue ret, p0, p1, p2, p3;
        p0.m_type = 10;
        sub_0becb40((void**)&p0.m_value, (void*)pPos);
        p1.m_value = 0; p1.m_type = 0;
        p2.m_value = 0; p2.m_type = 0;
        p3.m_value = 0; p3.m_type = 0;
        sub_0a71ca0(&ret, NULL, 0, 0xf4e74c83, pRec, id, &p0, &p1, &p2, &p3);
        return;
    }
    Locator loc(_mm_loadu_ps(pPos), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
    Unk_SpawnInfo_14ed1f0 info(0x263b65f2, g_1769bb0.field_118, &loc);
    info.field_3c = index;
    Process* p = sub_0a80bb0(&info, NULL);
    Unk_ProcessHandleRec* pNewRec = NULL;
    U32 newId = 0;
    if (p) {
        pNewRec = p->m_pHandle;
        newId = p->field_8c;
    }
    h.m_pRec = pNewRec;
    g_162cde0[index].m_id = newId;
}

// @func 0x00736d10
void sub_0736d10(I32 index)
{
    if (index < 0 || index > 1)
        return;
    sub_0a7f5c0(g_162cde0[index].m_pRec, g_162cde0[index].m_id);
    g_162cde0[index].m_pRec = NULL;
    g_162cde0[index].m_id = 0;
}

// @func 0x00736d50
void sub_0736d50()
{
    sub_0a7f5c0(g_162cde0[0].m_pRec, g_162cde0[0].m_id);
    g_162cde0[0].m_pRec = NULL;
    g_162cde0[0].m_id = 0;
    sub_0a7f5c0(g_162cde0[1].m_pRec, g_162cde0[1].m_id);
    g_162cde0[1].m_pRec = NULL;
    g_162cde0[1].m_id = 0;
}

// @func 0x00736da0 sym=_ZN8Listener6ActiveD2Ev
// @func 0x00736db0 sym=_ZN8Listener6ActiveD0Ev
Listener::Active::~Active()
{
}

// @func 0x00736dd0 sym=_GLOBAL__sub_I_tu_0733.cpp
// Static initialiser: the two handles, type "Listener" (parent Process, 0x10000), state
// "Active" (priority 6).
static void RegisterTypes()
{
    static const char kName[] = "Listener";
    const StringId32 id = StringToStringId(kName, true);
    sub_0beb8e0(&g_162ce08, (void*)kName, id, Listener_Factory, 0x10000,
                StringToStringId("Process", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_162ce08, g_1520448);
    sub_001b9a0(&g_162ce98, kName, "Active", Listener::Active::StateFactory,
                StringToStringId("Active", true), 6);
}
static struct Unk_Init733 { Unk_Init733() { RegisterTypes(); } } s_init733;
