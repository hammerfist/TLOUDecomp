// shared/src/gamelib/cutscene/nd-cutscene-loader.cpp (TU 976)
// Address range 0x959d30..0x95b36d, 39 functions (39 reconstructed here).
// Path evidence: the assert file string 'c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/
// cutscene/nd-cutscene-loader.cpp' (unique-cpp-path-string).
// Reconstructed by o55-gcut-1.
//
// NdCutsceneLoader (type record g_16e2bc0, parent Process, vtable 0x14e8bd0, 0x100 bytes [N: the
// registration strings in the static initialiser 0x95b220]) is spawned with a DC sequence
// (NdCutsceneLoaderSpawnInfo [N: error text]).  It requests the sequence's levels and actor package
// and walks four states [N: state records]:
//   WaitingForLevels  (g_16e2c50, vtable 0x14e8d80)  until every level is loaded
//   WaitingForData    (g_16e2c70, vtable 0x14e8dc8)  until every cutscene of the sequence is logged in
//   WaitingForActors  (g_16e2c90, vtable 0x14e8e10)  until every wanted actor package is loaded
//   NotifyController  (g_16e2cb0, vtable 0x14e8e58)  sends 0xc02fc362 to the cutscene process, dies
// The three waiting states carry a debug text ('LOADING LEVELS' ...), a screen position / colour
// block and an animated "..." suffix; the formatted text is not used (the draw call is compiled out).
//
// WaitingForActors::Enter reconstructed by pending8.
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>

#include "unk/assert.h"
#include "unk/process.h"         // Process, Unk_ProcessSpawnInfo, Unk_TypeRecordIsA, sub_0beb8e0
#include "unk/game-object.h"     // Unk_ProcessStateObj, Unk_StateRecord, sub_001b9a0, sub_0a802a0
#include "unk/level.h"           // WantLoadInfo, Level, AddActorWantLoad, sub_0794650, sub_07a0370
#include "unk/gamelib-script.h"  // sub_079f6c0
#include "unk/gamelib-tasks.h"   // g_164a780_obj, sub_0834390
#include "unk/startup.h"         // g_1524a70, sub_0a30870, sub_0c84610
#include "unk/msg.h"             // sub_0c84640 PrintToActiveMsgOutput
#include "unk/cutscene.h"

void* operator new(size_t size);
void* operator new[](size_t size);
inline void* operator new(size_t, void* p) noexcept { return p; }

// ListArray<WantLoadInfo> (corelib/containers/list-array.h [N: assert text in 0x95a850]).
// 0x10 bytes [V 0x95a15c]; the actor list holds 0x80 entries [V].
struct Unk_WantLoadListArray
{
    U32           m_size;        // +0x00 [N 'm_size']
    U32           m_allocSize;   // +0x04 [N 'm_allocSize']
    WantLoadInfo* m_data;        // +0x08 [V]
};

class NdCutsceneLoader : public Process
{
public:
    NdCutsceneLoader();
    virtual ~NdCutsceneLoader();
    virtual void vf_10(I64 delta, uintptr_t lo, uintptr_t hi);   // +0x010 0x95a240
    virtual I32  vf_60(Unk_ProcessSpawnInfo* pInfo);            // +0x060 0x959e60
    virtual void vf_70();                                       // +0x070 0x95a1e0
    virtual U32  vf_80();                                       // +0x080 0x95a460
    virtual void vf_158();                                      // +0x158 0x95a230
    virtual void vf_180();                                      // +0x180 0x95a350 go to WaitingForLevels
    virtual void vf_188();                                      // +0x188 0x95a3b0 go to WaitingForData
    virtual void vf_190();                                      // +0x190 0x95a410 go to WaitingForActors
    virtual void vf_198();                                      // +0x198 0x95a450 go to NotifyController

    class WaitingForLevels;
    class WaitingForData;
    class WaitingForActors;
    class NotifyController;

    const Unk_CutsceneSeqInfo* m_pSeq;       // +0xc8 [V]
    U32*                       m_ids;        // +0xd0 [V] cutscene ids to wait for
    U32                        m_numIds;     // +0xd8 [V]
    U32                        m_numLevels;  // +0xdc [V]
    U32*                       m_levelIds;   // +0xe0 [V]
    Unk_WantLoadListArray*     m_pActors;    // +0xe8 [V]
    I32                        m_index;      // +0xf0 [V] -1 after construction
    bool                       m_flag;       // +0xf4 [V]
};

// The three "waiting" states share the debug text block [V: identical constructors and Update tails].
// INFERRED: a common base; the original may repeat the members per state.
class Unk_CutsceneLoadState : public Unk_ProcessStateObj
{
public:
    Unk_CutsceneLoadState(const char* text)
        : m_text(text), m_x(0.26f), m_y(0.45f), m_r(0.0f), m_g(1.0f), m_b(0.0f), m_a(1.0f),
          m_timer(0), m_dots(0) {}
    void UpdateText();

    const char* m_text;    // +0x18 [V]
    float       m_x;       // +0x20 [V] 0.26 [I role]
    float       m_y;       // +0x24 [V] 0.45 [I role]
    float       m_r;       // +0x28 [V] 0    [I role]
    float       m_g;       // +0x2c [V] 1    [I role]
    float       m_b;       // +0x30 [V] 0    [I role]
    float       m_a;       // +0x34 [V] 1    [I role]
    I32         m_timer;   // +0x38 [V] ticks (1/300 s)
    I32         m_dots;    // +0x3c [V] 0..3
};

// Animated "..." suffix; the formatted text is not used [V: the snprintf buffer is dead].
inline void Unk_CutsceneLoadState::UpdateText()
{
    m_timer += (I32)(GetProcessDeltaTime() * 300.0f);
    I32 dots = m_dots;
    if (m_timer >= 0x5b) {
        dots = (dots + 1) % 4;
        m_dots = dots;
        m_timer = 0;
    }
    char suffix[4];
    if (dots > 0)
        memset(suffix, '.', dots);
    suffix[dots] = 0;
    char text[32];
    snprintf(text, sizeof(text), "%s%s", m_text, suffix);
}

class NdCutsceneLoader::WaitingForLevels : public Unk_CutsceneLoadState
{
public:
    WaitingForLevels() : Unk_CutsceneLoadState("LOADING LEVELS") {}
    virtual ~WaitingForLevels();
    virtual void Enter();
    virtual void Update();
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);
};

class NdCutsceneLoader::WaitingForData : public Unk_CutsceneLoadState
{
public:
    WaitingForData() : Unk_CutsceneLoadState("LOADING PACKAGE") {}
    virtual ~WaitingForData();
    virtual void Enter();
    virtual void Update();
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);
};

class NdCutsceneLoader::WaitingForActors : public Unk_CutsceneLoadState
{
public:
    WaitingForActors() : Unk_CutsceneLoadState("LOADING ACTORS") {}
    virtual ~WaitingForActors();
    virtual void Enter();    // 0x95a850
    virtual void Exit();
    virtual void Update();
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);
};

class NdCutsceneLoader::NotifyController : public Unk_ProcessStateObj
{
public:
    virtual ~NotifyController();
    virtual void Enter();
    virtual void Update();
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);
};

Unk_TypeRecord  g_16e2bc0;   // type record "NdCutsceneLoader"
Unk_StateRecord g_16e2c50;   // "WaitingForLevels"
Unk_StateRecord g_16e2c70;   // "WaitingForData"
Unk_StateRecord g_16e2c90;   // "WaitingForActors"
Unk_StateRecord g_16e2cb0;   // "NotifyController"

static inline NdCutsceneLoader* Unk_Loader(Unk_ProcessStateObj* s)
{
    return (NdCutsceneLoader*)s->m_pOwner;
}

// @func 0x00959d30 sym=_ZL24NdCutsceneLoader_FactoryPvS_
static void* NdCutsceneLoader_Factory(void* a, void* b)
{
    (void)a;
    if (b == NULL)
        // operator new(0x100) at 0x959d3e: the process is larger than sizeof(NdCutsceneLoader) as declared.
        b = operator new(0x100);
    return new (b) NdCutsceneLoader();
}

// @func 0x00959d90
Process* sub_0959d90(Process* p)
{
    return p && Unk_TypeRecordIsA(p->field_38, &g_16e2bc0) ? p : NULL;
}

// @func 0x00959dd0
const Process* sub_0959dd0(const Process* p)
{
    return p && Unk_TypeRecordIsA(p->field_38, &g_16e2bc0) ? p : NULL;
}

// @func 0x00959e10
NdCutsceneLoader::NdCutsceneLoader()
    : m_pSeq(NULL), m_ids(NULL), m_numIds(0), m_numLevels(0), m_levelIds(NULL), m_pActors(NULL),
      m_index(-1)
{
}

// @func 0x00959e60
// Init: copies the spawn info, builds the list of cutscene ids, requests the levels and the
// actor package and switches the clock.
I32 NdCutsceneLoader::vf_60(Unk_ProcessSpawnInfo* pInfo)
{
    I32 err = Process::vf_60(pInfo);
    if (err > 0)
        return err;

    const NdCutsceneLoaderSpawnInfo* pSpawn = (const NdCutsceneLoaderSpawnInfo*)pInfo->field_28;
    if (pSpawn == NULL) {
        sub_0a7f2f0(this, "NdCutsceneLoaderSpawnInfo expected!");
        return 0xcf10002;
    }
    m_pSeq = pSpawn->m_pSeq;
    m_index = pSpawn->m_index;
    m_flag = pSpawn->m_flag;
    if (m_pSeq == NULL) {
        sub_0a7f2f0(this, "No DC Sequence Information specified!");
        return 0xcf10002;
    }

    U32 count = 1;
    if (m_index < 0)
        count = m_pSeq->m_numEntries;
    m_numIds = count;
    m_ids = new U32[count];
    for (U32 i = 0; i < count; i++)
        m_ids[i] = m_pSeq->m_entries[m_index < 0 ? (I32)i : m_index].m_id;

    sub_0794cd0(g_1524a70.field_40);

    const Unk_CutsceneSeqInfo* pSeq = m_pSeq;
    if (pSeq->m_numLevels) {
        m_levelIds = new U32[pSeq->m_numLevels];
        for (U32 i = 0; i < (U32)pSeq->m_numLevels; i++) {
            WantLoadInfo info(*(const Unk_LevelNameId*)&pSeq->m_levels[i]);   // 0x10-byte elements [V]
            sub_0794650(g_1524a70.field_40, &info);
            m_levelIds[m_numLevels++] = info.m_id;
        }
        pSeq = m_pSeq;
    }
    WantLoadInfo actor(pSeq->m_name);
    AddActorWantLoad(g_1524a70.field_40, &actor);

    Unk_WantLoadListArray* pActors = new Unk_WantLoadListArray;
    pActors->m_size = 0;
    pActors->m_allocSize = 0;
    m_pActors = pActors;
    pActors->m_size = 0;
    pActors->m_allocSize = 0x80;
    pActors->m_data = (WantLoadInfo*)new U8[0x80 * sizeof(WantLoadInfo)];

    field_b0 = (Clock*)((U8*)g_1524a70.field_18 + 0x120);
    m_flags = (m_flags & 0xfff9ffff) | 0x40000;
    return 0;
}

// @func 0x0095a1d0
const char* sub_095a1d0(const Process* p)
{
    return ((const NdCutsceneLoader*)p)->m_pSeq->m_name;
}

// @func 0x0095a1e0
void NdCutsceneLoader::vf_70()
{
    sub_0a30870((Unk_1568970*)g_1524a70.field_20, 1);
    if (m_numLevels != 0)
        vf_180();
    else
        vf_188();
}

// @func 0x0095a230
void NdCutsceneLoader::vf_158()
{
    Process::vf_158();
}

// In-range pointer relocation through a reference to the pointer.  Q14: the reference form keeps
// the reload of m_pActors after its m_data is relocated [V 0x95a2c2].  Remaining difference:
// register allocation only (this / hi swapped between rbx and r12).
template <class T>
static inline void RelocatePointer(T*& p, I64 delta, uintptr_t lo, uintptr_t hi)
{
    char* q = (char*)p;
    if (q < (char*)hi && q >= (char*)lo && q)
        p = (T*)(q + delta);
}

// @func 0x0095a240
void NdCutsceneLoader::vf_10(I64 delta, uintptr_t lo, uintptr_t hi)
{
    Process::vf_10(delta, lo, hi);
    RelocatePointer(m_ids, delta, lo, hi);
    RelocatePointer(m_levelIds, delta, lo, hi);
    if (m_pActors)
        RelocatePointer(m_pActors->m_data, delta, lo, hi);
    RelocatePointer(m_pActors, delta, lo, hi);
}

// @func 0x0095a2f0
uint32_t sub_095a2f0(Process* p)
{
    return ((NdCutsceneLoader*)p)->m_pSeq->m_id;
}

// @func 0x0095a300
Unk_ProcessStateObj* NdCutsceneLoader::WaitingForLevels::StateFactory(const Unk_StateRecord* pRecord, void* pMem)
{
    (void)pMem;
    WaitingForLevels* s = new WaitingForLevels;
    s->m_pRecord = pRecord;
    return s;
}

// @func 0x0095a350
void NdCutsceneLoader::vf_180()
{
    sub_0a802a0(this, &g_16e2c50);
}

// @func 0x0095a360
Unk_ProcessStateObj* NdCutsceneLoader::WaitingForData::StateFactory(const Unk_StateRecord* pRecord, void* pMem)
{
    (void)pMem;
    WaitingForData* s = new WaitingForData;
    s->m_pRecord = pRecord;
    return s;
}

// @func 0x0095a3b0
void NdCutsceneLoader::vf_188()
{
    sub_0a802a0(this, &g_16e2c70);
}

// @func 0x0095a3c0
Unk_ProcessStateObj* NdCutsceneLoader::WaitingForActors::StateFactory(const Unk_StateRecord* pRecord, void* pMem)
{
    (void)pMem;
    WaitingForActors* s = new WaitingForActors;
    s->m_pRecord = pRecord;
    return s;
}

// @func 0x0095a410
void NdCutsceneLoader::vf_190()
{
    sub_0a802a0(this, &g_16e2c90);
}

// @func 0x0095a420
Unk_ProcessStateObj* NdCutsceneLoader::NotifyController::StateFactory(const Unk_StateRecord* pRecord, void* pMem)
{
    (void)pMem;
    NotifyController* s = new NotifyController;
    s->m_pRecord = pRecord;
    return s;
}

// @func 0x0095a450
void NdCutsceneLoader::vf_198()
{
    sub_0a802a0(this, &g_16e2cb0);
}

// @func 0x0095a460
U32 NdCutsceneLoader::vf_80()
{
    return 0x40;
}

// @func 0x0095a480 sym=_ZN16NdCutsceneLoaderD0Ev

// @func 0x0095a470 sym=_ZN16NdCutsceneLoaderD2Ev
NdCutsceneLoader::~NdCutsceneLoader()
{
}

// @func 0x0095a4b0 sym=_ZN16NdCutsceneLoader16WaitingForLevelsD0Ev

// @func 0x0095a4a0 sym=_ZN16NdCutsceneLoader16WaitingForLevelsD2Ev
NdCutsceneLoader::WaitingForLevels::~WaitingForLevels()
{
}

// @func 0x0095a4d0
void NdCutsceneLoader::WaitingForLevels::Enter()
{
}

// @func 0x0095a4e0
void NdCutsceneLoader::WaitingForLevels::Update()
{
    NdCutsceneLoader* pLoader = Unk_Loader(this);
    for (U32 i = 0; i < pLoader->m_numLevels; i++) {
        if (!sub_07a0370(g_1524a70.field_48, pLoader->m_levelIds[i])) {
            UpdateText();
            return;
        }
    }
    pLoader->vf_188();
}

// @func 0x0095a600 sym=_ZN16NdCutsceneLoader14WaitingForDataD0Ev

// @func 0x0095a5f0 sym=_ZN16NdCutsceneLoader14WaitingForDataD2Ev
NdCutsceneLoader::WaitingForData::~WaitingForData()
{
}

// @func 0x0095a620
void NdCutsceneLoader::WaitingForData::Enter()
{
    NdCutsceneLoader* pLoader = Unk_Loader(this);
    sub_0834390(&g_164a780_obj, 2);
    sub_0a30870((Unk_1568970*)g_1524a70.field_20, 1);
    bool allLoaded = true;
    for (U32 i = 0; i < pLoader->m_numIds; i++) {
        if (sub_075cfb0(pLoader->m_ids[i]) == NULL)
            allLoaded = false;
    }
    if (allLoaded)
        pLoader->vf_190();
}

// @func 0x0095a6c0
void NdCutsceneLoader::WaitingForData::Update()
{
    NdCutsceneLoader* pLoader = Unk_Loader(this);
    I32 missing = 0;
    for (U32 i = 0; i < pLoader->m_numIds; i++) {
        if (sub_075cfb0(pLoader->m_ids[i]) == NULL)
            missing++;
    }
    sub_0c84610(2);
    sub_0c84640("Cutscene %s: Loading data...\n", pLoader->m_pSeq->m_name);
    sub_0c84610(2);
    sub_0c84640("    Loaded: %d/%d\n", pLoader->m_numIds - missing, pLoader->m_numIds);
    if (missing == 0) {
        pLoader->vf_190();
        return;
    }
    UpdateText();
}

// @func 0x0095a830 sym=_ZN16NdCutsceneLoader16WaitingForActorsD0Ev

// @func 0x0095a820 sym=_ZN16NdCutsceneLoader16WaitingForActorsD2Ev
NdCutsceneLoader::WaitingForActors::~WaitingForActors()
{
}

// @func 0x0095ae50
void NdCutsceneLoader::WaitingForActors::Exit()
{
    g_181a770[0x6df] = 1;
}

// @func 0x0095ae60
void NdCutsceneLoader::WaitingForActors::Update()
{
    NdCutsceneLoader* pLoader = Unk_Loader(this);
    sub_0c84610(2);
    sub_0c84640("Cutscene %s: Loading actors...\n", pLoader->m_pSeq->m_name);
    I32 loaded = 0;
    for (WantLoadInfo* p = pLoader->m_pActors->m_data;
         p != pLoader->m_pActors->m_data + pLoader->m_pActors->m_size; p++) {
        Level* pLevel = (Level*)sub_079f6c0(g_1524a70.field_48, p->m_id);
        if (pLevel == NULL)
            continue;
        if (sub_079bb70(pLevel)) {
            loaded++;
        } else if (!sub_079e6e0(pLevel) || pLevel->m_state == 0xd) {
            sub_0a7f2f0(pLoader, "Couldn't load actor '%s'!", pLevel->m_name);
            return;
        }
    }
    sub_0c84610(2);
    sub_0c84640("    Loaded: %d/%d", loaded, pLoader->m_pActors->m_size);
    if (const char* pActive = sub_07a3600(g_1524a70.field_48)) {
        sub_0c84610(2);
        sub_0c84640(" Active Level: %s", pActive);
    }
    sub_0c84610(2);
    sub_0c84640("\n");
    if ((U32)loaded == pLoader->m_pActors->m_size) {
        pLoader->vf_198();
        return;
    }
    UpdateText();
}

// @func 0x0095b0a0 sym=_ZN16NdCutsceneLoader16NotifyControllerD0Ev

// @func 0x0095b090 sym=_ZN16NdCutsceneLoader16NotifyControllerD2Ev
NdCutsceneLoader::NotifyController::~NotifyController()
{
}

// @func 0x0095b0c0
void NdCutsceneLoader::NotifyController::Enter()
{
    sub_0a30870((Unk_1568970*)g_1524a70.field_20, 0);
    Update();
}

// @func 0x0095b0f0
// Sends 0xc02fc362 (index, flag) to the cutscene process and dies; without the process it
// waits for the levels' spawner groups, then dies.
void NdCutsceneLoader::NotifyController::Update()
{
    NdCutsceneLoader* pLoader = Unk_Loader(this);
    Process* pCutscene = sub_07553b0(pLoader->m_pSeq->m_id);
    if (pCutscene) {
        Unk_ProcessHandleRec* senderRec = NULL;
        U32 senderPid = 0;
        if (pLoader) {
            senderRec = pLoader->m_pHandle;
            senderPid = pLoader->field_8c;
        }
        Unk_BoxedValue r, p0, p1, p2, p3;
        *(I32*)&p0.m_value = pLoader->m_index;
        p0.m_type = 2;
        *(bool*)&p1.m_value = pLoader->m_flag;
        p1.m_type = 1;
        p2.m_value = 0;
        p2.m_type = 0;
        p3.m_value = 0;
        p3.m_type = 0;
        sub_0a71ca0(&r, senderRec, senderPid, 0xc02fc362, pCutscene->m_pHandle, pCutscene->field_8c,
                    &p0, &p1, &p2, &p3);
        sub_0a7f5b0(pLoader);
        return;
    }
    for (U32 i = 0; i < pLoader->m_numLevels; i++) {
        Level* pLevel = sub_079f680(g_1524a70.field_48, pLoader->m_levelIds[i]);
        if (pLevel && !sub_095cfa0(pLevel->m_pSpawners))
            return;
    }
    sub_0a7f5b0(pLoader);
}

// Q14: internal linkage, so the constructor is inlined into the static initialiser.
namespace {
// @func 0x0095b220 sym=_GLOBAL__sub_I_nd_cutscene_loader.cpp
struct Unk_Init976
{
    Unk_Init976()
    {
        sub_0beb8e0(&g_16e2bc0, (void*)"NdCutsceneLoader", StringToStringId("NdCutsceneLoader", true),
                    NdCutsceneLoader_Factory, 0x10000, StringToStringId("Process", true));
        __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_16e2bc0, g_1520448);
        sub_001b9a0(&g_16e2c50, "NdCutsceneLoader", "WaitingForLevels",
                    NdCutsceneLoader::WaitingForLevels::StateFactory,
                    StringToStringId("WaitingForLevels", true), 6);
        sub_001b9a0(&g_16e2c70, "NdCutsceneLoader", "WaitingForData",
                    NdCutsceneLoader::WaitingForData::StateFactory,
                    StringToStringId("WaitingForData", true), 6);
        sub_001b9a0(&g_16e2c90, "NdCutsceneLoader", "WaitingForActors",
                    NdCutsceneLoader::WaitingForActors::StateFactory,
                    StringToStringId("WaitingForActors", true), 6);
        sub_001b9a0(&g_16e2cb0, "NdCutsceneLoader", "NotifyController",
                    NdCutsceneLoader::NotifyController::StateFactory,
                    StringToStringId("NotifyController", true), 6);
    }
};
Unk_Init976 s_init976;
}  // namespace

#include "unk/gl-976.h"

static void addPackage(Unk_WantLoadListArray* list, const char* name)
{
    WantLoadInfo item(name);
    for (U32 i = 0; i < list->m_size; ++i)
        if (list->m_data[i].m_id == item.m_id)
            return;
    RECON_ASSERTF(list->m_size < list->m_allocSize, "m_size < m_allocSize",
                  ".\\corelib/containers/list-array.h", "PushBack", 0xc4,
                  "ListArray: m_size(%u) met or exceeded m_allocSize(%u)", list->m_size, list->m_allocSize);
    list->m_data[list->m_size++] = item;
}

static void AddActorToWantLoadArray(Unk_WantLoadListArray* list, const char* name, U32 id)
{
    if (void* found = sub_0bee120(id)) {
        auto* count = *(U32**)((U8*)found + 0x20);
        for (U32 i = 0; i < *count; ++i)
            addPackage(list, ""); // Name strings are empty on this path in the image.
        return;
    }
    addPackage(list, name);
    auto* table = (const ActorDependencyTable*)LookupPointer(0xd3d1d1c9);
    for (U32 i = 0; i < table->count; ++i) {
        auto& row = table->rows[i];
        if (row.id != id)
            continue;
        const char* names[32];
        for (U32 j = 0; j < row.count; ++j) {
            RECON_ASSERT(j < 32, "numDependentActors >= 0", LOADER_PATH, "AddActorToWantLoadArray", 0x251);
            names[j] = *(const char**)(*row.data + j * 0x90 + 0x30);
        }
        for (U32 j = 0; j < row.count; ++j)
            addPackage(list, names[j]);
        break;
    }
}

// @func 0x0095a850
void NdCutsceneLoader::WaitingForActors::Enter()
{
    auto* loader = (NdCutsceneLoader*)m_pOwner;
    g_181a770[0x6df] = 0;
    for (U32 i = 0; i < loader->m_numIds; ++i) {
        auto* data = sub_075cfb0(loader->m_ids[i]);
        RECON_ASSERT(data, "pData", LOADER_PATH, "Enter", 0x157);
        for (U32 j = 0; j < U32(data->m_numActors); ++j) {
            const auto& actor = data->m_actors[j];
            const char* name = *(const char* const*)(actor.pad_00 + 8);
            U32 id = actor.pad_14;
            auto& overrides = *(const ActorOverrides*)((const U8*)loader->m_pSeq + 0x38);
            for (I32 k = 0; k < overrides.count; ++k)
                if (overrides.entries[k].actor == actor.m_id) {
                    name = overrides.entries[k].name;
                    id = overrides.entries[k].id;
                    break;
                }
            AddActorToWantLoadArray(loader->m_pActors, name, id);
        }
    }

    auto* list = loader->m_pActors;
    for (U32 i = 0; i < list->m_size;) {
        if (sub_0794840(g_1524a70.field_40, list->m_data[i].m_id))
            list->m_data[i] = list->m_data[--list->m_size];
        else
            ++i;
    }
    for (U32 i = 0; i < list->m_size; ++i)
        AddActorWantLoad(g_1524a70.field_40, &list->m_data[i]);
}
