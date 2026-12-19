// music.cpp
//
// TU 726 (0x726710..0x72b94c, 49 functions).  Reconstruction by o55-caudio-4.
// Original path (assert file string, 0x726ef9):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/audio/music.cpp
//
// NdMusicManager [N] (constructor __FUNCTION__ and its singleton message 'Error; attempt to
// construct multiple NdMusicManager singletons!').  'Initialize' [N] is the assert function name
// of 0x726f70.  The game derives one class from it (TU 12, common/audio, path-less: vtable at
// 0x1474648 overriding slots +0x10/+0x18 and the two pure virtuals +0x58/+0x60); its one instance
// is g_1566198, and the game interface keeps a pointer to the manager at g_1524a70 +0x90.
//
// The manager plays music "playlists" (DC records looked up by id in the module at +0x2f8c of the
// game interface; 0xa20f08a3 is the default record and 0xf114b39d / 0 mean "none") on two tracks
// (0xf0 bytes each, +0x220 and +0x310): the current one and the one fading in.  A track keeps the
// sound handle of the ARM object g_1622210 (arm.cpp), a copy of the record header, the mix of the
// chosen entry, the entry name and three category levels that approach the manager's targets
// (+0x38) at the record's rates.  Two hash tables (id -> float; unk/hashtable.h) hold
// per-id values from the DC list 0x727fed0c (table A) and from the current record (table B).
// The ScriptManager observer (key 0x975024a6) forwards module (re)loads to slots +0x38..+0x48.
//
// Times are clock ticks of 1/300 s from one of two ARM clocks (sub_070d3d0 / sub_070d3f0, chosen
// by +0x4a0); a time of 0 means "unset", so adjusted times never become 0.
//
// Half-float members (DC data) are decoded with the inlined conversion below.  Field roles are
// INFERRED unless an assert names them.
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <math.h>

#include "unk/assert.h"        // RECON_ASSERTF
#include "unk/hashtable.h"     // Unk_HashTable
#include "unk/startup.h"       // g_1524a70, PushAllocator, PopAllocator, sub_0c7d010
#include "unk/corelib-memory.h"   // sub_0c7cf50
#include "unk/script.h"        // sub_0bc4d50, sub_0bba720, sub_0bba850
#include "unk/ndlib-io.h"      // Unk_Prefetcher, PrefetchFile, sub_0a4bf50, sub_0bcba40, sub_0bca5c0
#include "unk/ndlib-util.h"    // Unk_RandomMother, sub_0c6f940
#include "unk/sfx-process.h"   // g_1622210 and the arm.cpp functions, Unk_SoundParams, sub_0706c10
#include "../../corelib/memory/allocator-heap.h"   // AllocatorHeap

void* operator new(size_t size);
void  operator delete(void* p) noexcept;

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/audio/music.cpp";

enum
{
    kMusicDefaultId = 0xa20f08a3u,   // default playlist record [V]
    kMusicNoneId    = 0xf114b39du,   // "no playlist" [V]
};

// ---------------------------------------------------------------------------
// Inlined helpers (INFERRED shapes)
// ---------------------------------------------------------------------------

// IEEE half to float as inlined here (same conversion as audiospline.cpp).
static inline float Unk_HalfToFloat(I16 h)
{
    const I32 x = h;
    const U32 em = (U32)x & 0x7fff;
    const U32 mag = em ? (em << 13) + 0x38000000u : 0;
    const U32 inf = em > 0x7bff ? 0x7f800000u : 0;
    union { U32 u; float f; } bits;
    bits.u = (((U32)x << 16) & 0x80000000u) | inf | mag;
    return bits.f;
}

static inline char Unk_ToLower(char c)
{
    return (char)(c + ((U8)(c - 'A') < 26 ? 0x20 : 0));
}

static inline U32 Unk_MusicModule()
{
    return *(const U32*)((const U8*)g_1524a70.field_00 + 0x2f8c);
}

// g_1524a70 members not declared in unk/startup.h (+0x30 prefetcher, +0x98 object).
static inline Unk_Prefetcher* Unk_GamePrefetcher()
{
    return *(Unk_Prefetcher**)((U8*)&g_1524a70 + 0x30);
}

// A time of 0 means "unset": a shifted time that becomes 0 is stored as 1.
static inline void Unk_ShiftTime(U32& t, I32 delta)
{
    if (t != 0) {
        const U32 n = t + delta;
        t = n ? n : 1;
    }
}

// Two neighbouring times, read together as one 8-byte value before either is written [V 0x727d35].
// Q14: the pair is passed by value, which keeps the single 8-byte load.
struct Unk_TimePair { U32 a, b; };
static inline void Unk_ShiftTimes(Unk_TimePair old, U32& t0, U32& t1, I32 delta)
{
    if (old.a != 0)
        t0 = old.a + delta ? old.a + delta : 1;
    if (old.b != 0)
        t1 = old.b + delta ? old.b + delta : 1;
}

// Clear a table: the (empty) element walk of the inlined clear(), then every node back on the
// dead list and the buckets emptied.
template <typename K, typename V>
static inline void Unk_HashClear(Unk_HashTable<K, V>& t)
{
    for (typename Unk_HashTable<K, V>::Iter it = t.Begin(); it.node != t.EndNode();
         Unk_HashTable<K, V>::Advance(it)) {
    }
    t.RelinkPool();
    memset(t.m_buckets, 0, (size_t)(int64_t)(int32_t)t.m_numBuckets * 8);
}

// ---------------------------------------------------------------------------
// Types.  The music types (NdMusicManager, its track/record types and the TU 12 class) are in
// unk/sfx-process.h; the script observer stays file-local.
// ---------------------------------------------------------------------------

// Script observer base (script-manager.cpp, TU 1372); same file-local copy as conversation.cpp.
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
    virtual void vf_10(uint32_t a, uint32_t b, uint32_t key, void* pSymbol, uint64_t e,
                       Unk_ScriptObserverArg arg);
    virtual void vf_18(uint32_t a, uint32_t b, uint32_t key, uint64_t d, uint64_t e, uint64_t f,
                       uint64_t g, Unk_ScriptObserverArg arg);
    virtual void vf_20(uint32_t a, uint32_t b, uint32_t key, void* pSymbol, Unk_ScriptObserverArg arg);
    virtual void vf_28(uint32_t a, Unk_ScriptObserverArg arg);
    virtual void vf_30(uint32_t a, Unk_ScriptObserverArg arg, I64 delta, uintptr_t lo, uintptr_t hi);
    virtual void vf_38(uint32_t a, Unk_ScriptObserverArg arg);

    Unk_ScriptObserver* m_next;    // +0x08
    Unk_ScriptObserver* m_prev;    // +0x10
    uint32_t            m_key;     // +0x18
    const char*         m_file;    // +0x20
    uint32_t            m_line;    // +0x28
};

// The music observer: vtable vt_14d87f0 (slots 0x72b700, 0x72b710, base 0x2de60 / 0x17f00 /
// 0x2de70, then 0x72b720, 0x72b750, 0x72b790).  0x30 bytes, key 0.  Class name UNRESOLVED.
class Unk_MusicObserver : public Unk_ScriptObserver
{
public:
    Unk_MusicObserver() : Unk_ScriptObserver("", 0, "", 0) {}
    virtual ~Unk_MusicObserver();
    virtual void vf_28(uint32_t a, Unk_ScriptObserverArg arg);
    virtual void vf_30(uint32_t a, Unk_ScriptObserverArg arg, I64 delta, uintptr_t lo, uintptr_t hi);
    virtual void vf_38(uint32_t a, Unk_ScriptObserverArg arg);
};

// Object at g_1524a70 +0x98 [V 0x72b3c0]: slot 0 returns the clock choice.  Type UNRESOLVED.
class Unk_1524a70_98
{
public:
    virtual bool vf_00();
};

static inline NdMusicManager* Unk_GameMusicManager()
{
    return *(NdMusicManager**)((U8*)&g_1524a70 + 0x90);
}

// Globals of this TU.
extern bool             g_162a410;   // [V] singleton flag
// g_162a3fc (the music RNG, 0x14 bytes) is defined here with the static initialiser
// 0x72b940 (sub_0c6fbd0); Unk_RandomMother is incomplete in the shared headers.
extern Unk_RandomMother g_162a3fc;
bool g_162a410;

// ---------------------------------------------------------------------------

// @func 0x00726710
// INFERRED: seed the music RNG.
void sub_0726710(U32 seed)
{
    sub_0c6f940(&g_162a3fc, seed);
}

// @func 0x00726720
// Move *pValue towards target by the time t1 - t0 (ticks) at upSeconds / downSeconds per unit,
// without overshooting, clamped to [0, 1].  Inlined three times in sub_072aa60.
void sub_0726720(I32 t0, I32 t1, float* pValue, float target, float upSeconds, float downSeconds)
{
    const I32 dt = t1 - t0;
    if (dt <= 0)
        return;
    const float v = *pValue;
    const float fdt = (float)dt;
    const bool up = target >= v;
    const float seconds = up ? upSeconds : downSeconds;
    float n = v + fdt / (seconds * 300.0f) * (up ? 1.0f : -1.0f);
    if ((up && n > target) || (!up && target > n))
        n = target;
    n = n > 0.0f ? n : 0.0f;
    *pValue = n < 1.0f ? n : 1.0f;
}

// @func 0x00726790
// INFERRED: shut the game's music manager down unless it is initialised.
void sub_0726790()
{
    NdMusicManager* pMgr = Unk_GameMusicManager();
    if (!pMgr->m_initialized)
        pMgr->sub_07267b0();
}

// @func 0x007267b0
// INFERRED: stop both tracks and the fading sound, unregister the observer.
U32 NdMusicManager::sub_07267b0()
{
    if (m_tracks[0].m_hSound != 0)
        sub_0718fb0(&g_1622210, m_tracks[0].m_hSound, 1, 0, 0);
    m_tracks[0].Reset();
    if (m_tracks[1].m_hSound != 0)
        sub_0718fb0(&g_1622210, m_tracks[1].m_hSound, 1, 0, 0);
    m_tracks[1].Reset();
    if (m_hFading != 0) {
        sub_0718fb0(&g_1622210, m_hFading, 1, 0, 0);
        m_hFading = 0;
    }
    if (m_pObserver != NULL) {
        sub_0bba850(m_pObserver);
        m_pObserver = NULL;
    }
    m_initialized = false;
    return 0;
}

// @func 0x00726a60
// Defaults come from the game's manager g_1566198 (its record header and mix when it is
// initialised, zero otherwise).
void Unk_MusicTrack::Reset()
{
    m_hSound = 0;
    m_playlistId = kMusicDefaultId;
    m_time = 0;
    m_d8 = 0;
    m_dc = -1.0f;
    m_prefetchIndex = -1;
    m_e4 = false;
    m_e5 = false;
    m_e6 = false;
    m_e7 = true;
    m_e8 = false;
    m_ec = 0;
    // Q14: the header address is taken once before the branch (one lea shared by
    // the copy and both clears).
    auto* pHdr = &m_hdr;
    if (g_1566198.m_initialized) {
        if (g_1566198.m_pDef != NULL)
            *pHdr = g_1566198.m_pDef->m_hdr;
        else
            memset(pHdr, 0, sizeof(m_hdr));
        m_mix = g_1566198.m_defMix;
    } else {
        memset(pHdr, 0, sizeof(m_hdr) + sizeof(m_mix));
    }
    memset(m_name, 0, sizeof(m_name));
    m_levels = g_1566198.m_levels;
}

// @func 0x00726b50
// INFERRED: prefetch the track's stream (lower-case name) once while it plays; true when there
// is nothing to do or the prefetcher took it.
bool Unk_MusicTrack::sub_0726b50()
{
    if (!sub_0718ff0(&g_1622210, m_hSound))
        return true;
    if (m_name[0] == '\0')
        return true;
    if (m_prefetchIndex < 0)
        return true;
    char name[0x80];
    U64 i = 0;
    for (char c = m_name[0]; c != '\0'; c = m_name[++i]) {
        name[i] = Unk_ToLower(c);
        if (i == sizeof(name) - 1) {
            name[sizeof(name) - 1] = '\0';
            goto done;
        }
    }
    name[i] = '\0';
done:
    char path[0x400];
    sub_0707190(&g_1622210, path, sizeof(path), name, 3, NULL, 0);
    const bool ok = sub_0a4bf50(Unk_GamePrefetcher(), path, m_prefetchIndex, 0x200000);
    if (ok)
        m_prefetchIndex = -1;
    return ok;
}

// @func 0x00726c60
NdMusicManager::NdMusicManager() : m_initialized(false)
{
    if (g_162a410)
        RECON_ASSERTF(false, "0", s_file, "NdMusicManager", 0xe7,
                      "Error; attempt to construct multiple NdMusicManager singletons!\n");
    else
        g_162a410 = true;
}

// @func 0x00726f20 sym=_ZN14NdMusicManagerD2Ev
// @func 0x00726f40 sym=_ZN14NdMusicManagerD0Ev
NdMusicManager::~NdMusicManager()
{
    m_initialized = false;
    g_162a410 = false;
}

// @func 0x00726f70
// 'Initialize' [N].  0xcf10000 when already initialised.  The two tables get numValues nodes
// each, allocated from memory map entry 0x4b.
U32 NdMusicManager::Initialize(U32 numValues)
{
    if (m_initialized)
        return 0xcf10000;

    m_pObserver = NULL;
    m_pDef = &m_defRecord;
    m_suppress = 0;
    memset(&m_defRecord, 0, sizeof(m_defRecord));
    m_defRecord.m_hdr.m_01 = 1;
    m_defRecord.m_hdr.m_02 = 2;
    m_defRecord.m_hdr.m_flags = 1;
    m_defRecord.m_hdr.m_04 = 0;
    m_defRecord.m_hdr.m_05 = 0;
    m_defRecord.m_hdr.m_08 = 0;
    m_defRecord.m_hdr.m_0c = 0;              // 0.0
    m_defRecord.m_hdr.m_0e = 0x3c00;         // 1.0
    m_defRecord.m_hdr.m_10 = (I16)0xbc00;    // -1.0
    m_defRecord.m_hdr.m_16 = 0;              // 0.0
    m_defRecord.m_hdr.m_18 = 0x4200;         // 3.0
    m_defRecord.m_hdr.m_1a = 0x3c00;         // 1.0
    m_defRecord.m_hdr.m_1c = 0x4000;         // 2.0
    m_defRecord.m_hdr.m_levelLo = 0x4f80;    // 30.0
    m_defRecord.m_hdr.m_levelHi = 0x5460;    // 70.0
    m_defRecord.m_hdr.m_levelMax = 0x5640;   // 100.0
    m_defRecord.m_hdr.m_rateUp = 0x3800;     // 0.5
    m_defRecord.m_hdr.m_rateDown = 0x4000;   // 2.0
    m_defRecord.m_hdr.m_holdLo = 0x4d00;     // 20.0
    m_defRecord.m_hdr.m_holdHi = 0x4b80;     // 15.0
    m_defRecord.m_hdr.m_2e = 0x4200;         // 3.0
    m_pDef = (const Unk_MusicRecord*)sub_0bc4d50(kMusicDefaultId, Unk_MusicModule(), &m_defRecord);
    m_tracks[0].Reset();
    m_tracks[1].Reset();

    const U32 now = sub_07274c0();
    m_state = 1;
    m_time0c = now;
    m_time10 = now;
    m_time14 = now;
    m_time18 = 0;
    m_time1c = 0;
    m_time20 = 0;
    m_24 = false;
    m_28 = 0.0f;
    m_2c = 0.0f;
    m_30 = 0.0f;
    m_34 = 0.0f;
    m_levels.m_v[0] = 1.0f;
    m_levels.m_v[1] = 0.0f;
    m_levels.m_v[2] = 0.0f;
    m_44 = true;
    m_hFading = 0;
    m_4c = true;
    m_4d = false;
    m_mixMode = 0;
    m_54 = 0;
    m_58 = 0.0f;
    m_5c = 0;
    m_c8 = true;

    const bool bFound = sub_0706c10(&m_params, 0xe3a5a434);
    RECON_ASSERTF(bFound, "bFound", s_file, "Initialize", 0x154,
                  "missing metadata for sfx-music; this is fatal!\n");
    m_params.m_80 = 0;
    memset(&m_defMix, 0, sizeof(m_defMix));
    m_defMix.m_volumeDb = (I16)0x8000;       // -0.0
    m_defMix.m_0a = 4;
    const I32 suppressDefault = 0;
    sub_0bcba40(&m_suppress, &suppressDefault);
    m_4a1 = false;

    void* mem = sub_0c7cf50(0x4b, "", 0, "");
    const U64 size = sub_0c7d010(0x4b);
    {
        AllocatorHeap heap(NULL);
        heap.sub_0c7ec20(mem, size);
        PushAllocator((Unk_Allocator*)&heap, "", 0, "");
        m_pObserver = new Unk_MusicObserver;
        sub_0bba720(m_pObserver);
        m_numValues = numValues;
        m_tableA.Init(numValues, "", 0, "");
        m_tableB.Init(m_numValues, "", 0, "");
        PopAllocator();
    }
    m_useOtherClock = false;
    m_initialized = true;
    sub_0727620();
    sub_0726790();
    return 0;
}

// @func 0x007274c0
// INFERRED: current time (ticks) of the selected ARM clock.
U32 NdMusicManager::sub_07274c0()
{
    if (m_useOtherClock)
        return sub_070d3f0(&g_1622210);
    return sub_070d3d0(&g_1622210);
}

// @func 0x007274f0 sym=_ZN13Unk_HashTableIjfE4InitEiPKcjS2_
template void Unk_HashTable<U32, float>::Init(int32_t, const char*, uint32_t, const char*);

// @func 0x00727620
// INFERRED: (re)load the records: the default one, the header of each track's playlist, the
// entry (by name, no case) of each track with its mix and sound parameters, then table A from
// DC list 0x727fed0c and table B (sub_072b4f0).  A track whose entry is gone is stopped.
void NdMusicManager::sub_0727620()
{
    if (!m_initialized)
        return;
    m_pDef = (const Unk_MusicRecord*)sub_0bc4d50(kMusicDefaultId, Unk_MusicModule(), &m_defRecord);
    for (U64 i = 0; i < 2; ++i) {
        Unk_MusicTrack& t = m_tracks[i];
        const Unk_MusicRecord* pRec = sub_07299a0(t.m_playlistId, true);
        t.m_hdr = pRec->m_hdr;
        const Unk_MusicEntry* pEntry = NULL;
        for (I64 j = 0; j < pRec->m_count; ++j) {
            const char* b = pRec->m_pEntries[j].m_name;
            if (b == NULL)
                continue;
            const char* a = t.m_name;
            bool equal;
            for (;;) {
                const char ca = Unk_ToLower(*a);
                const char cb = Unk_ToLower(*b);
                const bool end = *b == '\0' || *a == '\0';
                if (end || ca != cb) {
                    equal = end && ca == cb;
                    break;
                }
                ++a;
                ++b;
            }
            if (equal == true) {
                pEntry = &pRec->m_pEntries[j];
                break;
            }
        }
        if (pEntry == NULL) {
            sub_07296d0((U32)i, 0.0f, false);
            continue;
        }
        t.m_mix = pEntry->m_mix;

        // INFERRED: the copy of the parameter block re-points two inner pointers (+0x88 -> +0x98,
        // +0x90 -> +0xbc) after the memcpy [V 0x72782b..0x72785b].
        Unk_SoundParams params;
        memcpy(&params, &m_params, sizeof(params));
        U8* p = (U8*)&params;
        *(void**)(p + 0x88) = p + 0x98;
        *(void**)(p + 0x90) = p + 0xbc;
        p[0xb1] = t.m_hdr.m_02;
        float volume = 0.0f;
        const float db = Unk_HalfToFloat(t.m_mix.m_volumeDb);
        if (!(-120.0f >= db))
            volume = powf(10.0f, (db < 0.0f ? db : 0.0f) / 20.0f);
        *(float*)(p + 0xbc) = volume;
        p[0xb2] = t.m_mix.m_02;
        p[0xb4] = t.m_e4 ? 0x65 : 0x64;
        *(float*)(p + 0xc4) = Unk_HalfToFloat(t.m_hdr.m_0c);
        *(U32*)(p + 0xa4) = t.m_hdr.m_08;
        sub_0721c00(&g_1622210, t.m_hSound, &params);
    }

    Unk_HashClear(m_tableA);
    Unk_HashClear(m_tableB);
    const Unk_MusicValueList* pList =
        (const Unk_MusicValueList*)sub_0bc4d50(0x727fed0c, Unk_MusicModule(), NULL);
    if (pList != NULL && pList->m_count > 0) {
        for (I64 i = 0; i < pList->m_count; ++i) {
            const Unk_MusicValue* v = &pList->m_pValues[i];
            if (v->m_id == 0)
                continue;
            Unk_HashTable<U32, float>::Iter it = m_tableA.Find(v->m_id);
            if (it.node != m_tableA.EndNode())
                continue;
            if (m_tableA.m_pDeadList == NULL)
                break;
            m_tableA.Insert(v->m_id, v->m_value, 0);
        }
    }
    sub_072b4f0();
    m_44 = true;
}

// @func 0x00727c60
U32 NdMusicManager::sub_0727c60()
{
    if (m_initialized)
        return sub_07267b0();
    return 0xcf10000;
}

// @func 0x00727c80
bool NdMusicManager::sub_0727c80()
{
    return m_initialized;
}

// @func 0x00727c90
// INFERRED: timed setting 0x92abcccc of the suppress counter (priority 100, 300 ticks, blend 1).
void NdMusicManager::sub_0727c90(I32 value)
{
    const I32 duration = 300;
    sub_0bca5c0(0x92abcccc, &m_suppress, &value, 100, &duration, 1.0f);
}

// @func 0x00727ce0
void NdMusicManager::vf_28(I32 delta)
{
    if (m_useOtherClock)
        return;
    Unk_ShiftTime(m_tracks[0].m_time, delta);
    Unk_ShiftTime(m_tracks[1].m_time, delta);
    Unk_ShiftTime(m_time0c, delta);
    Unk_ShiftTimes(*(const Unk_TimePair*)&m_time10, m_time10, m_time14, delta);
    Unk_ShiftTimes(*(const Unk_TimePair*)&m_time18, m_time18, m_time1c, delta);
    Unk_ShiftTime(m_time20, delta);
}

// @func 0x00727db0
// INFERRED: switch clocks, moving every stored time by the difference of the two clocks.
void NdMusicManager::vf_30(bool useOtherClock)
{
    if (useOtherClock == m_useOtherClock)
        return;
    const U32 a = sub_070d3d0(&g_1622210);
    const I32 diff = sub_070d3f0(&g_1622210) - a;
    const I32 delta = useOtherClock ? diff : -diff;
    Unk_ShiftTime(m_tracks[0].m_time, delta);
    Unk_ShiftTime(m_tracks[1].m_time, delta);
    Unk_ShiftTime(m_time0c, delta);
    Unk_ShiftTimes(*(const Unk_TimePair*)&m_time10, m_time10, m_time14, delta);
    Unk_ShiftTimes(*(const Unk_TimePair*)&m_time18, m_time18, m_time1c, delta);
    Unk_ShiftTime(m_time20, delta);
    m_useOtherClock = useOtherClock;
}

// @func 0x00729640
// INFERRED: the playlist that should play: vf_58's answer, else track 0's (default when unset).
U32 NdMusicManager::sub_0729640()
{
    U32 h = m_tracks[0].m_hSound;
    const bool e4 = m_tracks[0].m_e4;
    if (!sub_0718ff0(&g_1622210, h)) {
        sub_07296d0(0, 0.0f, false);
        h = m_tracks[0].m_hSound;
    }
    U32 id = vf_58(&m_4c, &m_4d);
    if (id == 0) {
        const U32 own = m_tracks[0].m_playlistId ? m_tracks[0].m_playlistId : (U32)kMusicDefaultId;
        id = (h != 0 || !e4) ? own : (U32)kMusicDefaultId;
    }
    return id;
}

// @func 0x007296d0
// INFERRED: stop track `index`: track 1, a zero fade or `reset` stop at once; track 0 fades out
// over fadeSeconds (the handle is kept in m_hFading) and m_time10 marks the end of the fade.
void NdMusicManager::sub_07296d0(U32 index, float fadeSeconds, bool reset)
{
    if (index > 1)
        return;
    Unk_MusicTrack& t = m_tracks[index];
    const U32 h = t.m_hSound;
    bool wasPlaying = false;
    if (h != 0) {
        const bool immediate = fadeSeconds == 0.0f || index != 0;
        wasPlaying = sub_0718ff0(&g_1622210, h);
        bool fade = false;
        if (fadeSeconds >= 0.0f && index == 0 && fadeSeconds != 0.0f)
            fade = !t.m_e4 || !(t.m_hdr.m_flags & 0x10);
        if (immediate || fade)
            sub_0721dd0(&g_1622210, h, immediate ? 1 : 6, fadeSeconds, 0.0f);
        else
            sub_0718fb0(&g_1622210, h, 9, 0, 0);
        if (!immediate)
            m_hFading = h;
        t.m_hSound = 0;
    }
    if (index != 0 || reset) {
        t.Reset();
        return;
    }
    if (!wasPlaying)
        return;
    U32 now = sub_07274c0();
    now = now ? now : 1;
    m_time10 = now + (I32)((fadeSeconds < 0.0f ? 0.0f : fadeSeconds) * 300.0f);
}

// @func 0x007299a0
// INFERRED: playlist record of an id; the default record (or NULL) for none.
const Unk_MusicRecord* NdMusicManager::sub_07299a0(U32 id, bool useDefault)
{
    const Unk_MusicRecord* pDef = useDefault ? m_pDef : NULL;
    if (id == kMusicNoneId || id == 0)
        return pDef;
    return (const Unk_MusicRecord*)sub_0bc4d50(id, Unk_MusicModule(), pDef);
}

// @func 0x0072a700
// INFERRED: per-frame level and state update: the level (m_30 + m_34, capped by m_levelMax)
// selects state 1..3 by the record's thresholds (or the fixed state m_hdr.m_04); a falling state
// is held for m_holdLo / m_holdHi seconds.  On a change of state or mix mode the category
// targets m_levels are set.
void NdMusicManager::sub_072a700()
{
    if (m_44) {
        const float x = vf_60();
        const float maxLevel = Unk_HalfToFloat(m_tracks[0].m_hdr.m_levelMax);
        m_28 = x < maxLevel ? x : maxLevel;
        m_44 = false;
    }
    const float maxLevel = Unk_HalfToFloat(m_tracks[0].m_hdr.m_levelMax);
    float level = m_28 + m_2c;
    level = level < maxLevel ? level : maxLevel;
    m_30 = level;
    float extra = m_34;
    if (extra + level > maxLevel) {
        extra = maxLevel - level;
        extra = extra > 0.0f ? extra : 0.0f;
        m_34 = extra;
    }
    int8_t state = (int8_t)m_tracks[0].m_hdr.m_04;
    if (state == 0) {
        const float total = level + extra;
        if (total >= Unk_HalfToFloat(m_tracks[0].m_hdr.m_levelHi))
            state = 3;
        else
            state = (total >= Unk_HalfToFloat(m_tracks[0].m_hdr.m_levelLo)) + 1;
    }
    m_24 = false;
    const int8_t cur = m_state;
    if (state < cur && state == 1 && m_time1c != 0) {
        const I32 held = m_time18 - m_time1c;
        state = 1;
        if (held < (I32)(Unk_HalfToFloat(m_tracks[0].m_hdr.m_holdLo) * 300.0f)) {
            state = 2;
            m_24 = true;
        }
    }
    if (state < cur && state == 2 && m_time20 != 0) {
        const I32 held = m_time18 - m_time20;
        state = 2;
        if (held < (I32)(Unk_HalfToFloat(m_tracks[0].m_hdr.m_holdHi) * 300.0f)) {
            state = 3;
            m_24 = true;
        }
    }
    if (state > cur) {
        if (state == 3) {
            if (cur == 1)
                m_time1c = m_time18;
            m_time20 = m_time18;
        } else if (state == 2) {
            m_time1c = m_time18;
        }
    }
    const I32 mode = m_tracks[0].m_mix.m_03;
    if ((U8)cur == (U8)state && m_mixMode == mode)
        return;
    float l0, l1, l2;
    if (state == 3) {
        l2 = 1.0f;
        l1 = ((U8)mode == 0 || (U8)mode == 3) ? 1.0f : 0.0f;
        l0 = (U8)mode == 0 ? 1.0f : 0.0f;
    } else if (state == 2) {
        l2 = 0.0f;
        l1 = 1.0f;
        l0 = (U8)(mode | 2) == 2 ? 1.0f : 0.0f;
    } else {
        l2 = 0.0f;
        l1 = 0.0f;
        l0 = 1.0f;
    }
    m_levels.m_v[0] = l0;
    m_levels.m_v[1] = l1;
    m_levels.m_v[2] = l2;
    m_state = state;
    m_mixMode = mode;
}

// @func 0x0072aa60
// INFERRED: move the category levels of track `index` towards m_levels and pass them to the
// ARM sound.
void NdMusicManager::sub_072aa60(U32 index)
{
    if (index > 1)
        return;
    U32 now = sub_07274c0();
    now = now ? now : 1;
    Unk_MusicTrack& t = m_tracks[index];
    U32 last = t.m_time;
    t.m_time = now;
    if (last == 0)
        last = now;
    const float up = Unk_HalfToFloat(t.m_hdr.m_rateUp);
    const float down = Unk_HalfToFloat(t.m_hdr.m_rateDown);
    sub_0726720(last, now, &t.m_levels.m_v[0], m_levels.m_v[0], up, down);
    sub_0726720(last, now, &t.m_levels.m_v[1], m_levels.m_v[1], up, down);
    sub_0726720(last, now, &t.m_levels.m_v[2], m_levels.m_v[2], up, down);
    if (t.m_hSound != 0)
        sub_0721e10(&g_1622210, t.m_hSound, 3, t.m_levels.m_v);
}

// @func 0x0072ad00
void NdMusicManager::vf_50()
{
}

// @func 0x0072ad10
// INFERRED: when nothing suppresses it, play the playlist vf_58 asks for (else track 0's) with
// mode 3.
void NdMusicManager::sub_072ad10()
{
    if (!m_initialized || m_suppress != 0 || m_tracks[0].m_e4 || m_tracks[1].m_hSound != 0)
        return;
    if (!sub_0718ff0(&g_1622210, m_tracks[0].m_hSound))
        sub_07296d0(0, 0.0f, false);
    U32 id = vf_58(&m_4c, &m_4d);
    if (id == 0)
        id = m_tracks[0].m_playlistId ? m_tracks[0].m_playlistId : (U32)kMusicDefaultId;
    sub_07299e0(id, 3, m_4c, m_4d);
}

// @func 0x0072adc0
// INFERRED: play a stinger (mode 6), unless a stinger plays and the record forbids it (flag 2).
void NdMusicManager::sub_072adc0(U32 id)
{
    if (!m_initialized || id == kMusicNoneId || id == 0)
        return;
    const Unk_MusicRecord* pRec = (const Unk_MusicRecord*)sub_0bc4d50(id, Unk_MusicModule(), NULL);
    if (pRec == NULL)
        return;
    if ((m_tracks[0].m_e4 || m_tracks[1].m_e4) && (pRec->m_hdr.m_flags & 2))
        return;
    sub_07299e0(id, 6, false, false);
}

// @func 0x0072ae40
// INFERRED: prefetch the streams of every entry of a record.  NOTE: an invalid id leaves the
// record NULL and it is dereferenced anyway (kept as compiled).
void NdMusicManager::sub_072ae40(U32 id)
{
    const Unk_MusicRecord* pRec = NULL;
    if (id != kMusicNoneId && id != 0)
        pRec = (const Unk_MusicRecord*)sub_0bc4d50(id, Unk_MusicModule(), NULL);
    char name[0x80];   // Q14: 'name' before 'path', the original stack order
    char path[0x400];
    for (I64 i = 0; i < pRec->m_count; ++i) {
        const char* src = pRec->m_pEntries[i].m_name;
        U32 j;
        for (j = 0; j != sizeof(name); ++j) {
            const char c = src[j];
            if (c == '\0') {
                name[j] = '\0';
                goto copied;
            }
            name[j] = Unk_ToLower(c);
        }
        name[sizeof(name) - 1] = '\0';
    copied:
        sub_0707190(&g_1622210, path, sizeof(path), name, 3, NULL, 0);
        PrefetchFile(Unk_GamePrefetcher(), path, 5, 0, false);
    }
}

// @func 0x0072af60
void NdMusicManager::sub_072af60(bool b)
{
    if (m_initialized)
        m_tracks[0].m_hdr.m_04 = b;
}

// @func 0x0072af70
// INFERRED: add the value of an id to the extra level.
void NdMusicManager::vf_10(U32 id)
{
    if (m_initialized)
        m_34 += sub_072afa0(id);
}

// @func 0x0072afa0
// INFERRED: value of an id: table B first, then table A, else 0.
float NdMusicManager::sub_072afa0(U32 id)
{
    if (!m_initialized)
        return 0.0f;
    Unk_HashTable<U32, float>::Iter it = m_tableB.Find(id);
    if (it.node != m_tableB.EndNode())
        return it.node->value;
    it = m_tableA.Find(id);
    if (it.node != m_tableA.EndNode())
        return it.node->value;
    return 0.0f;
}

// @func 0x0072b090
// INFERRED: reset the levels; for modes 1-5 and 8 (unless track 0's record keeps playing) stop
// both tracks and the fading sound.  The result of the first sub_0718ff0 call is unused.
void NdMusicManager::vf_18(U32 mode)
{
    m_28 = 0.0f;
    m_2c = 0.0f;
    m_30 = 0.0f;
    m_34 = 0.0f;
    m_44 = true;
    m_time1c = 0;
    m_time20 = 0;
    m_24 = false;
    if (m_tracks[0].m_hdr.m_flags & 8)
        return;
    if (!(mode == 1 || mode == 2 || mode == 3 || mode == 4 || mode == 5 || mode == 8))
        return;
    // Q14: Walk the two track records directly while stopping and resetting them.
    Unk_MusicTrack* track = m_tracks;
    int left = 2;
    do {
        const U32 h = track->m_hSound;
        if (h != 0) {
            sub_0718ff0(&g_1622210, h);
            sub_0721dd0(&g_1622210, h, 1, 0.0f, 0.0f);
            track->m_hSound = 0;
        }
        track->Reset();
        ++track;
    } while (--left);
    if (m_hFading != 0) {
        sub_0718fb0(&g_1622210, m_hFading, 1, 0, 0);
        m_hFading = 0;
    }
}

// @func 0x0072b3b0
// INFERRED: pick the clock the object at g_1524a70 +0x98 asks for.
void NdMusicManager::vf_20()
{
    Unk_1524a70_98* p = *(Unk_1524a70_98**)((U8*)&g_1524a70 + 0x98);
    // The argument is computed before this object's vtable slot is loaded.
    auto arg = p->vf_00();
    vf_30(arg);
}

// @func 0x0072b3f0
// INFERRED: a track plays.
bool NdMusicManager::sub_072b3f0()
{
    if (!m_initialized)
        return false;
    return sub_0718ff0(&g_1622210, m_tracks[0].m_hSound) ||
           sub_0718ff0(&g_1622210, m_tracks[1].m_hSound);
}

// @func 0x0072b440
// INFERRED: current playlist (get-current-music-playlist native).
U32 NdMusicManager::sub_072b440()
{
    if (!m_initialized)
        return 0;
    return m_tracks[0].m_playlistId;
}

// @func 0x0072b450
const Unk_MusicHeader* NdMusicManager::sub_072b450()
{
    return &m_tracks[0].m_hdr;
}

// @func 0x0072b460
void NdMusicManager::vf_38(Unk_ScriptObserverArg arg)
{
    (void)arg;
    sub_0727620();
}

// @func 0x0072b470
void NdMusicManager::vf_40(Unk_ScriptObserverArg arg, I64 delta, uintptr_t lo, uintptr_t hi)
{
    (void)arg; (void)delta; (void)lo; (void)hi;
    m_pDef = (const Unk_MusicRecord*)sub_0bc4d50(kMusicDefaultId, Unk_MusicModule(), &m_defRecord);
}

// @func 0x0072b4b0
void NdMusicManager::vf_48(Unk_ScriptObserverArg arg)
{
    (void)arg;
    m_pDef = (const Unk_MusicRecord*)sub_0bc4d50(kMusicDefaultId, Unk_MusicModule(), &m_defRecord);
}

// @func 0x0072b4f0
// INFERRED: refill table B from the value list of track 0's record.
void NdMusicManager::sub_072b4f0()
{
    if (!m_initialized)
        return;
    Unk_HashClear(m_tableB);
    const Unk_MusicValueList* pList = sub_07299a0(m_tracks[0].m_playlistId, true)->m_pValues;
    if (pList == NULL || pList->m_count <= 0)
        return;
    for (I64 i = 0; i < pList->m_count; ++i) {
        const Unk_MusicValue* v = &pList->m_pValues[i];
        if (v->m_id == 0)
            continue;
        Unk_HashTable<U32, float>::Iter it = m_tableB.Find(v->m_id);
        if (it.node != m_tableB.EndNode())
            continue;
        if (m_tableB.m_pDeadList == NULL)
            return;
        m_tableB.Insert(v->m_id, v->m_value, 0);
    }
}

// @func 0x0072b700 sym=_ZN17Unk_MusicObserverD2Ev
// @func 0x0072b710 sym=_ZN17Unk_MusicObserverD0Ev
Unk_MusicObserver::~Unk_MusicObserver()
{
}

// @func 0x0072b720
void Unk_MusicObserver::vf_28(uint32_t a, Unk_ScriptObserverArg arg)
{
    if (a == 0x975024a6)
        g_1566198.vf_38(arg);
}

// @func 0x0072b750
void Unk_MusicObserver::vf_30(uint32_t a, Unk_ScriptObserverArg arg, I64 delta, uintptr_t lo, uintptr_t hi)
{
    if (a == 0x975024a6)
        g_1566198.vf_40(arg, delta, lo, hi);
}

// @func 0x0072b790
void Unk_MusicObserver::vf_38(uint32_t a, Unk_ScriptObserverArg arg)
{
    if (a == 0x975024a6)
        g_1566198.vf_48(arg);
}

// @func 0x0072b7c0 sym=_ZN13Unk_HashTableIjfE6InsertEjRKfi
template Unk_HashTable<U32, float>::Iter
Unk_HashTable<U32, float>::Insert(U32, const float&, int);

#include "unk/audio-726.h"

Unk_RandomMother g_162a3fc;

// @func 0x0072b940 sym=_GLOBAL__sub_I_music.cpp
static struct InitMusicRandom {
    InitMusicRandom() { sub_0c6fbd0(&g_162a3fc); }
} initMusicRandom;

// m_40 holds the indices of the four most recently promoted entries.
static I32 chooseMusicEntry(const Unk_MusicRecord* record,const Unk_MusicTrack& active,I32 current)
{
    const I32 count=record->m_count;
    if (count<=0) return -1;
    const I32 last=record->m_40[0];
    const U8 mode=record->m_hdr.m_00;
    if (mode==1) return last < -1 || last>=count-1 ? 0 : last+1;
    if (mode==3 && active.m_hSound) return current%count;
    if (count<=2 || (last<0 && mode==2)) {
        if (last<0 && mode==2) return 0;
        return sub_0c6f870(&g_162a3fc)%count;
    }
    I32* choices=(I32*)__builtin_alloca(count*sizeof(I32));
    for (I32 i=0;i<count;++i) choices[i]=i;
    for (I32 i=0;i<4 && i<count-2;++i)
        if (record->m_40[i]<(U32)count) choices[record->m_40[i]]=-1;
    I32 n=count;
    for (I32 i=0;i<n;) {
        if (choices[i]>=0) ++i;
        else {
            choices[i]=choices[--n];
            choices[n]=-1;
        }
    }
    if (n<=0) return 0;
    return choices[n==1 ? 0 : sub_0c6f870(&g_162a3fc)%n];
}


// @func 0x007299e0
void NdMusicManager::sub_07299e0(U32 id,U32 mode,bool a,bool b)
{
    if (!m_initialized || (mode!=6 && m_suppress)) return;
    auto* record=sub_07299a0(id,true);
    if (mode==6) {
        auto* current=sub_07299a0(m_tracks[0].m_playlistId,true);
        auto* next=sub_07299a0(m_tracks[1].m_playlistId,true);
        int8_t priority=record->m_hdr.m_05;
        if (((int8_t)m_tracks[0].m_hdr.m_05>priority && current->m_count>0) ||
            ((int8_t)m_tracks[1].m_hdr.m_05>priority && next->m_count>0)) return;
    }
    I32 index=chooseMusicEntry(record,m_tracks[0],m_54);
    m_54=index<0 ? 0 : index;
    if (mode==6) {
        sub_0bcb380(0x92abcccc,&m_suppress);
        m_suppress=0;
    }
    sub_07296d0(1,0.f,false);
    auto& t=m_tracks[1];
    const auto* entry=index>=0 ? record->m_pEntries+index : nullptr;
    const char* name=entry && entry->m_name ? entry->m_name : "";
    strncpy(t.m_name,name,127);
    t.m_name[127]=0;
    t.m_hdr=record->m_hdr;
    t.m_mix=entry ? entry->m_mix : m_defMix;
    t.m_playlistId=id;
    t.m_e4=mode==6;
    t.m_ec=mode;
    t.m_e5=true;
    t.m_d8=0;
    t.m_dc=-1.f;
    t.m_e6=sub_0c6f780(&g_162a3fc)*100.f>=Unk_HalfToFloat(*(I16*)t.m_hdr.pad_30);
    t.m_e7=a;
    t.m_e8=b;

    Unk_SoundParams params=m_params;
    params.m_88=&params.m_98;
    params.m_90=params.m_bc;
    strncpy(params.m_name,name,127);
    params.m_name[127]=0;
    params.m_80=0;
    U8* p=(U8*)&params;
    p[0xb1]=t.m_hdr.m_02;
    float db=Unk_HalfToFloat(t.m_mix.m_volumeDb);
    *(float*)(p+0xbc)=db<=-120.f ? 0.f : powf(10.f,(db<0 ? db : 0.f)/20.f);
    p[0xb2]=t.m_mix.m_02;
    params.m_b4=t.m_e4 ? 101 : 100;
    *(float*)(p+0xc4)=Unk_HalfToFloat(t.m_hdr.m_0c);
    *(U32*)(p+0xa4)=t.m_hdr.m_08;
    t.m_hSound=0;
    if (!params.m_name[0]) return;
    Unk_SoundPlayArgs args={1,2};
    t.m_hSound=sub_0719040(&g_1622210,&params,0,&args,true,{},{});
    if (t.m_hSound) {
        char lower[128],path[1024];
        I32 i=0;
        for (;i<127 && t.m_name[i];++i) lower[i]=Unk_ToLower(t.m_name[i]);
        lower[i]=0;
        sub_0707190(&g_1622210,path,sizeof(path),lower,3,NULL,0);
        t.m_prefetchIndex=PrefetchFile(Unk_GamePrefetcher(),path,5,0,false);
    }
}


// @func 0x0072a270
void NdMusicManager::sub_072a270()
{
    if (!m_initialized) return;
    auto& current=m_tracks[0];
    auto& next=m_tracks[1];
    float fade=current.m_hSound ? Unk_HalfToFloat(current.m_hdr.m_18) : 0.f;
    if (next.m_e4) {
        float overrideFade=Unk_HalfToFloat(next.m_hdr.pad_1e);
        if (overrideFade>=0.f) fade=overrideFade;
    }
    if (next.m_ec==4) fade=-1.f;
    sub_07296d0(0,fade,false);

    float minimum=Unk_HalfToFloat(next.m_hdr.m_0e);
    if (minimum<0.f) minimum=0.f;
    float maximum=Unk_HalfToFloat(next.m_hdr.m_10);
    if (maximum<minimum) maximum=minimum;
    m_58=minimum+sub_0c6f780(&g_162a3fc)*(maximum-minimum);
    float duration=Unk_HalfToFloat(next.m_hdr.m_16);
    if (duration>0.f) {
        sub_0721dd0(&g_1622210,next.m_hSound,4,0.f,0.f);
        sub_0721dd0(&g_1622210,next.m_hSound,5,1.f,duration);
    }
    m_44=true;
    m_time0c=m_time18;
    auto* record=const_cast<Unk_MusicRecord*>(sub_07299a0(next.m_playlistId,true));
    U32* history=record->m_40;
    U32 pos=0;
    while (pos<4 && history[pos]!=m_54) ++pos;
    if (pos==4) memmove(history+1,history,3*sizeof(U32));
    else history[pos]=history[0];
    history[0]=m_54;
    current=next;
    next.Reset();
    sub_072b4f0();
    current.m_e5=false;
}

static void musicTime(char* dst,U32 ticks,U32 rate)
{
    snprintf(dst,23,"%02u:%02u:%03u",ticks/rate/60,ticks/rate%60,(ticks%rate)*1000/rate);
    dst[23]=0;
}
static float musicDb(float value)
{
    if (value<=0) return -__builtin_inff();
    float db=20.f*_FLog(value<1.f ? value : 1.f, 1);
    return db<=-120.f ? -__builtin_inff() : db>=0.f ? -0.f : db;
}
template<size_t N> static const char* musicLabel(const char* const (&table)[N],U32 index)
{
    return index<N ? table[index] : "*unknown*";
}


// @func 0x00727ed0
void NdMusicManager::sub_0727ed0()
{
    if (!m_initialized) return;
    sub_0c6f870(&g_162a3fc);
    U32 now=sub_07274c0();
    if (!now) now=1;
    U32 previous=m_time18 ? m_time18 : now;
    m_time18=now;
    m_2c=0.f;
    vf_50();

    auto& track=m_tracks[0];
    auto& next=m_tracks[1];
    bool wasStinger=track.m_e4;
    if (!sub_0718ff0(&g_1622210,track.m_hSound)) sub_07296d0(0,0.f,false);
    U32 requested=vf_58(&m_4c,&m_4d);
    U32 current=track.m_playlistId;
    if (!requested) {
        requested=current ? current : kMusicDefaultId;
        if (wasStinger && !track.m_hSound) requested=kMusicDefaultId;
    }
    bool immediate=false;
    if (requested!=current && !track.m_e4 && !next.m_e4) {
        sub_07296d0(1,0.f,false);
        if (m_c8) {
            m_c8=false;
            m_time0c=m_time10=now;
            m_58=3.f;
            track.m_hdr.m_flags&=~1;
        }
        m_time14=now;
        immediate=sub_07299a0(requested,true)->m_hdr.m_flags&1;
    }
    if (track.m_hSound) m_time10=now;
    for (auto& t : m_tracks) {
        float elapsed=sub_07229d0(&g_1622210,t.m_hSound);
        if (elapsed>=0) memcpy(&t.m_d8,&elapsed,4);
        if (t.m_dc<0) {
            float duration=sub_0722aa0(&g_1622210,t.m_hSound);
            if (duration>0) t.m_dc=duration;
        }
    }

    float bpm,elapsed;
    memcpy(&bpm,track.m_mix.pad_04,4);
    memcpy(&elapsed,&track.m_d8,4);
    I32 beats=(int8_t)track.m_mix.m_0a;
    float barDuration=bpm>0 ? beats*60.f/bpm : 0.f;
    float barOffset=barDuration>0 ? fmodf(elapsed,barDuration) : 0.f;
    U32 beat=barDuration>0 ? 1+(U32)floorf(barOffset/barDuration*beats) : 1;
    U32 bar=barDuration>0 ? 1+(U32)floorf(elapsed/barDuration) : 1;
    bool nearEnd=barDuration-barOffset<=0.03333f;
    bool nearStart=barOffset<=0.06667f;
    float exitTime=Unk_HalfToFloat(*(I16*)(track.m_mix.pad_04+4));
    bool useExit=exitTime>0 && !track.m_e6;
    bool atExit=useExit && elapsed>=exitTime;
    U8 flags=track.m_hdr.m_flags;
    bool approachingExit=useExit && (flags&0x60) && elapsed>=exitTime-5.f;
    I32 elapsedTicks=now-(track.m_hdr.m_01 ? m_time10 : m_time0c);
    I32 lead=now-m_time0c;
    if (track.m_hdr.m_01)
        lead=track.m_dc>0 ? I32(now)-I32(track.m_dc*300.f) : -1;
    I32 endDelay=I32(m_58*300.f);
    I32 suppress=m_suppress;
    if (suppress) {
        if (track.m_hSound && !track.m_e4 && !next.m_e4) {
            float fade=Unk_HalfToFloat(suppress==2 ? track.m_hdr.m_1a : track.m_hdr.m_1c);
            sub_07296d0(0,fade,false);
        }
        if (next.m_e5 && !next.m_e4) sub_07296d0(1,0.f,false);
    } else if (!next.m_e5) {
        bool change=elapsedTicks>endDelay && requested!=current;
        bool force=immediate && requested!=current;
        bool repeat=(int8_t)track.m_mix.m_02>=0 &&
                    (elapsedTicks>endDelay || (lead>=0 && lead+1500>endDelay));
        if (change || force || repeat || approachingExit) {
            U32 mode=approachingExit ? 4+((flags>>5)&1) : force ? 1 : change ? 0 : 2;
            sub_07299e0(requested,mode,m_4c,m_4d);
            if (next.m_e7!=track.m_e7 && !next.m_e4 && !track.m_e4) {
                float low=Unk_HalfToFloat(next.m_hdr.pad_12[0]);
                float high=Unk_HalfToFloat(next.m_hdr.pad_12[1]);
                if (low<0) low=0;
                if (high<low) high=low;
                float delay=low+sub_0c6f780(&g_162a3fc)*(high-low);
                memcpy(&m_5c,&delay,4);
            }
        }
    }

    float delay;
    memcpy(&delay,&m_5c,4);
    I32 startDelay=I32(delay*300.f);
    U8 nextFlags=next.m_hdr.m_flags;
    bool different=next.m_playlistId && next.m_playlistId!=track.m_playlistId;
    bool promote=false;
    if (next.m_e5) {
        U32 sound=track.m_hSound;
        promote=next.sub_0726b50();
        if (sound && promote) {
            if (next.m_ec==2) promote=elapsedTicks>endDelay;
            else if (!((nextFlags&0x60)&&atExit) &&
                     !((nextFlags&4)&&different&&(nearEnd||nearStart)) &&
                     (nextFlags&0x64))
                promote=delay>0 && I32(now-m_time14)>=startDelay;
        }
    }
    if (promote) sub_072a270();
    sub_072a700();
    sub_072aa60(0);
    if (promote) sub_0718fb0(&g_1622210,track.m_hSound,3,0,0);

    if (m_4a1) {
        static const char* const states[]={"auto","low","medium","high"};
        static const char* const delays[]={"from-start","from-end"};
        static const char* const orders[]={"random","sequential","first-then-random","match-previous"};
        static const char* const mixes[]={"(L/A M/AB H/ABC)","(L/A M/B  H/C  )",
                                          "(L/A M/AB H/C  )","(L/A M/B  H/BC )"};
        const auto& hdr=track.m_hdr;
        char time[24],length[24],exit[24],end[24],start[24],tempo[24],position[48];
        memcpy(&elapsed,&track.m_d8,4);
        musicTime(time,(U32)(elapsed*1024.f),1024);
        if (track.m_dc<0) strcpy(length,"--:--:----");
        else musicTime(length,(U32)(track.m_dc*1024.f),1024);
        if (exitTime>0) musicTime(exit,(U32)(exitTime*1024.f),1024);
        else strcpy(exit,"<none>");
        musicTime(end,elapsedTicks<0?0:elapsedTicks,300);
        I32 ticks=now-m_time14;
        if (ticks>startDelay) ticks=startDelay;
        musicTime(start,ticks<0?0:ticks,300);
        if (bpm>0) {
            snprintf(tempo,23,"%6.2fbpm",bpm);
            snprintf(position,47,"  beats/bar:%u  beat#/bar#:%c%u/%u",beats,nearEnd?'*':' ',beat,bar);
        } else {
            strcpy(tempo,"<none>");
            strcpy(position,"  beats/bar:-  beat#/bar#: -/-");
        }
        float low=Unk_HalfToFloat(hdr.m_0e),high=Unk_HalfToFloat(hdr.m_10);
        sub_0c84610(2);
        sub_0c84640(" music: %s%s%s%s\n"
                    "     i:%6.2f  b:%6.2f  a:%6.2f  l:%s%s  rev:%s  send:%4.2f\n"
                    "   med:%6.2f high:%6.2f max:%6.2f dmin:%6.2f dmax:%6.2f dm:%s pm:%s im:%s st:%c\n"
                    "  mode:%1d %s  layer A:%7.2fdB  layer B:%7.2fdB  layer C:%7.2fdB\n"
                    " track:%s%s%s%s%s\n"
                    "  time:%s  exit(%s:%6.2f%%):%s  end delay:%s  start delay:%s\n"
                    "   len:%s  tempo:%s%s  clock:%c\n",
                    track.m_playlistId?"":"*none*",requested!=track.m_playlistId?" -> ":"",
                    !requested && requested!=track.m_playlistId?"*none*":"",suppress?"  (SUPPRESSED)":"",
                    m_30+m_34,m_30,m_34,musicLabel(states,m_state),m_24?"*":"","",Unk_HalfToFloat(hdr.m_0c),
                    Unk_HalfToFloat(hdr.m_levelLo),Unk_HalfToFloat(hdr.m_levelHi),Unk_HalfToFloat(hdr.m_levelMax),
                    low,low>high?low:high,musicLabel(delays,hdr.m_01),musicLabel(orders,hdr.m_00),
                    musicLabel(states,hdr.m_04),track.m_e4?'t':'f',track.m_mix.m_03,musicLabel(mixes,track.m_mix.m_03),
                    musicDb(track.m_levels.m_v[0]),musicDb(track.m_levels.m_v[1]),musicDb(track.m_levels.m_v[2]),
                    track.m_name[0]?track.m_name:"<none>",next.m_e5?" -> ":"",
                    next.m_e5?(next.m_name[0]?next.m_name:"<none>"):"",
                    next.m_e5 && different && (nextFlags&4)?"  bl":"",
                    next.m_e5 && (nextFlags&0x60)?((nextFlags&0x20)?"  emf":"  emnf"):"",
                    time,useExit?"t":"f",Unk_HalfToFloat(*(I16*)hdr.pad_30),exit,end,start,
                    length,tempo,position,m_useOtherClock?'R':'G');
    }
    float added=m_34+(I32)(now-previous)*Unk_HalfToFloat(track.m_hdr.m_2e)/-300.f;
    m_34=added>0 ? added : 0.f;
}
