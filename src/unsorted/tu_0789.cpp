// tu_0789.cpp
//
// TU 789 (no source path in the image), 10 functions, 0x007b1f30 .. 0x007b216b.
//
// What it is: Annotation, a Process placed at its spawner's position that keeps a text
// pointer (spawn key 0xf3d3f1a9) and a radius (spawn key 0xf477eead, default 15.0).
// Names with image evidence: Annotation (type record g_1644cb0, parent "Process") and
// its state "Active" (record g_1644d40, priority 6) from the static initialiser.  Member
// names and roles are INFERRED.
#include <stddef.h>
#include <stdint.h>
#include <immintrin.h>

#include "unk/process.h"
#include "unk/ndlib-util.h"
#include "unk/bound-frame.h"
#include "unk/level.h"         // sub_0795d20 (spawner locator)
#include "unk/game-object.h"   // Unk_StateRecord, Unk_ProcessStateObj, sub_001b9a0, sub_0a802a0

void* operator new(size_t size);
inline void* operator new(size_t, void* p) noexcept { return p; }

class Annotation : public Process
{
public:
    Annotation() {}
    virtual ~Annotation();
    virtual void vf_58();                                // go to "Active"
    virtual I32  vf_60(Unk_ProcessSpawnInfo* pInfo);     // Init

    class Active;

    U8          pad_c8[8];
    float       m_pos[4];    // +0xd0 [V] spawner position (unaligned 16-byte copy)
    float       m_radius;    // +0xe0 [V] spawn key 0xf477eead, default 15.0 [I role]
    U32         pad_e4;
    const void* m_pText;     // +0xe8 [V] spawn key 0xf3d3f1a9, default NULL [I role]
    U8          pad_f0[0x10];
};

class Annotation::Active : public Unk_ProcessStateObj   // vtable 0x14dc638
{
public:
    virtual ~Active();
    virtual void Update();
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);
};

Unk_TypeRecord  g_1644cb0;   // type record "Annotation"
Unk_StateRecord g_1644d40;   // state record Annotation "Active"

// @func 0x007b1f30 sym=_ZL18Annotation_FactoryPvS_
// Name: DB 'Annotation::$TypeFactory' [string-evidence: type record].
static void* Annotation_Factory(void* a, void* b)
{
    (void)a;
    if (b == NULL)
        b = operator new(sizeof(Annotation));
    return new (b) Annotation();
}

// @func 0x007b1f70
// Init: position from the spawner, then the two spawn properties, Process::Init, and the
// "Active" state when that succeeded.
I32 Annotation::vf_60(Unk_ProcessSpawnInfo* pInfo)
{
    const Locator loc = sub_0795d20((const EntitySpawner*)((Unk_SpawnInfo_14ed1f0*)pInfo)->field_58);
    _mm_storeu_ps(m_pos, loc.m_pos.m);
    // Spawn-info getters through raw slots: +0x28 pointer, +0x18 float (key, const T* def).
    typedef const void* (*PtrFn)(Unk_ProcessSpawnInfo*, StringId32, const void* const*);
    typedef float (*FloatFn)(Unk_ProcessSpawnInfo*, StringId32, const float*);
    const void* defText = NULL;
    m_pText = ((PtrFn)(*(void***)pInfo)[5])(pInfo, 0xf3d3f1a9, &defText);
    const float defRadius = 15.0f;
    m_radius = ((FloatFn)(*(void***)pInfo)[3])(pInfo, 0xf477eead, &defRadius);
    const I32 rc = Process::vf_60(pInfo);
    if (rc <= 0)
        vf_58();
    return rc;
}

// @func 0x007b2010
Unk_ProcessStateObj* Annotation::Active::StateFactory(const Unk_StateRecord* pRecord, void* pMem)
{
    (void)pMem;
    Active* s = new Active;
    s->m_pRecord = pRecord;
    return s;
}

// @func 0x007b2040
void Annotation::vf_58()
{
    sub_0a802a0(this, &g_1644d40);
}

// @func 0x007b2050 sym=_ZN10AnnotationD2Ev
// @func 0x007b2060 sym=_ZN10AnnotationD0Ev
Annotation::~Annotation()
{
}

// @func 0x007b2080 sym=_ZN10Annotation6ActiveD2Ev
// @func 0x007b2090 sym=_ZN10Annotation6ActiveD0Ev
Annotation::Active::~Active()
{
}

// @func 0x007b20b0
// State Update: empty.
void Annotation::Active::Update()
{
}

// @func 0x007b20c0 sym=_GLOBAL__sub_I_tu_0789.cpp
// Static initialiser: type "Annotation" (parent Process, 0x10000), state "Active"
// (priority 6).
static void RegisterTypes()
{
    static const char kName[] = "Annotation";
    const StringId32 id = StringToStringId(kName, true);
    sub_0beb8e0(&g_1644cb0, (void*)kName, id, Annotation_Factory, 0x10000,
                StringToStringId("Process", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_1644cb0, g_1520448);
    sub_001b9a0(&g_1644d40, kName, "Active", Annotation::Active::StateFactory,
                StringToStringId("Active", true), 6);
}
static struct Unk_Init789 { Unk_Init789() { RegisterTypes(); } } s_init789;
