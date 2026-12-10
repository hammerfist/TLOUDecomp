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
// Left out (too large to reconstruct faithfully in this batch; claims released):
//   0x727ed0 (5993 bytes, per-frame update with the debug text output), 0x7299e0 (2191 bytes,
//   play a playlist), 0x72a270 (1158 bytes, promote the fading-in track), 0x72b940 (static
//   initialiser: sub_0c6fbd0(&g_162a3fc)).  They are declared below so the other members can call
//   them.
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
    return (U8)(c - 'A') < 26 ? (char)(c + 0x20) : c;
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
// Types (only this TU is reconstructed; TU 12 will need them in unk/sfx-process.h)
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

// Mix of a playlist entry (12 bytes, copied as 8 + 4 bytes) [V].
struct Unk_MusicMix
{
    I16 m_volumeDb;   // +0x00 [V 0x727870] half: dB, -120 or less is silence
    U8  m_02;         // +0x02 [V 0x7278e5] -> sound params +0xb2
    int8_t  m_03;         // +0x03 [V 0x72a9ca] category mode 0..3 (selects the level targets)
    U8  pad_04[6];
    U8  m_0a;         // +0x0a [V 0x727379] 4 by default
    U8  pad_0b;
};

// Entry of a playlist record (0x18 bytes) [V 0x727730].
struct Unk_MusicEntry
{
    const char*  m_name;   // +0x00 stream name, compared without case
    Unk_MusicMix m_mix;    // +0x08
    U32          pad_14;
};

// {id, value} list (DC) [V 0x727b82, 0x72b63b].
struct Unk_MusicValue
{
    U32   m_id;
    float m_value;
};
struct Unk_MusicValueList
{
    I32                   m_count;      // +0x00
    U32                   pad_04;
    const Unk_MusicValue* m_pValues;    // +0x08
};

// First 0x34 bytes of a playlist record, copied into each track [V].
struct Unk_MusicHeader
{
    U8  m_00;
    U8  m_01;          // +0x01 1 by default
    U8  m_02;          // +0x02 [V 0x727862] -> sound params +0xb1; 2 by default
    U8  m_flags;       // +0x03 [V] bit 1: not over a stinger-blocking track, bit 3: vf_18 keeps
                       //       playing, bit 4: track 0 not faded out by sub_07296d0
    U8  m_04;          // +0x04 [V 0x72a7e7] fixed state when nonzero (sub_072af60)
    U8  m_05;
    U8  pad_06[2];
    U32 m_08;          // +0x08 [V 0x727965] -> sound params +0xa4
    I16 m_0c;          // +0x0c [V 0x727914] half -> sound params +0xc4
    I16 m_0e;          // +0x0e half 1.0 by default
    I16 m_10;          // +0x10 half -1.0 by default
    I16 pad_12[2];
    I16 m_16;
    I16 m_18;          // +0x18 [V 0x72a2ac] half 3.0 by default
    I16 m_1a;          // +0x1a half 1.0 by default
    I16 m_1c;          // +0x1c half 2.0 by default
    I16 pad_1e;
    I16 m_levelLo;     // +0x20 [V 0x72a7f5] half: level of state 2
    I16 m_levelHi;     // +0x22 [V] half: level of state 3
    I16 m_levelMax;    // +0x24 [V 0x72a718] half
    I16 m_rateUp;      // +0x26 [V 0x72aacb] half: seconds per unit when rising
    I16 m_rateDown;    // +0x28 [V 0x72aac2] half: seconds per unit when falling
    I16 m_holdLo;      // +0x2a [V 0x72a8b6] half: seconds state 2 is held
    I16 m_holdHi;      // +0x2c [V 0x72a937] half: seconds state 3 is held
    I16 m_2e;
    U8  pad_30[4];
};

// Playlist record (DC, 0x60 bytes: the manager keeps a default one at +0x60) [V].
struct Unk_MusicRecord
{
    Unk_MusicHeader           m_hdr;        // +0x00
    U8                        pad_34[4];
    const Unk_MusicValueList* m_pValues;    // +0x38 [V 0x72b62e] values of table B
    U32                       m_40[4];      // +0x40 [V] (0x72a270)
    I32                       m_count;      // +0x50 [V] entries
    U32                       pad_54;
    const Unk_MusicEntry*     m_pEntries;   // +0x58 [V]
};

struct Unk_MusicLevels
{
    float m_v[3];
};

// A music track (0xf0 bytes) [V].
class Unk_MusicTrack
{
public:
    Unk_MusicTrack() { Reset(); }
    void Reset();                 // 0x726a60
    bool sub_0726b50();           // 0x726b50 prefetch the stream

    U32             m_hSound;          // +0x00 ARM sound handle
    U32             m_playlistId;      // +0x04
    U32             m_time;            // +0x08 last level update
    Unk_MusicHeader m_hdr;             // +0x0c
    Unk_MusicMix    m_mix;             // +0x40
    char            m_name[0x80];      // +0x4c entry (stream) name
    Unk_MusicLevels m_levels;          // +0xcc current category levels
    U32             m_d8;              // +0xd8
    float           m_dc;              // +0xdc -1
    I32             m_prefetchIndex;   // +0xe0 -1: none
    bool            m_e4;              // +0xe4 [V 0x72adfd] stinger
    bool            m_e5;              // +0xe5
    bool            m_e6;              // +0xe6
    bool            m_e7;              // +0xe7 true by default
    bool            m_e8;              // +0xe8
    U32             m_ec;              // +0xec [V 0x72a28c] 4 / 5 tested
};

// id -> value table; zeroed by the constructor like Unk_SsScriptTable (ss-manager.cpp).
struct Unk_MusicValueTable : public Unk_HashTable<U32, float>
{
    Unk_MusicValueTable()
    {
        m_numBuckets = 0;
        m_initialized = false;
        m_buckets = NULL;
        m_pDeadList = NULL;
    }
};

// vtable vt_14d8708 (13 slots; +0x58 and +0x60 are __cxa_pure_virtual).
class NdMusicManager
{
public:
    NdMusicManager();                                           // 0x726c60 [N]
    virtual ~NdMusicManager();                                  // +0x00 0x726f20, +0x08 0x726f40
    virtual void  vf_10(U32 id);                                // +0x10 0x72af70
    virtual void  vf_18(U32 mode);                              // +0x18 0x72b090
    virtual void  vf_20();                                      // +0x20 0x72b3b0
    virtual void  vf_28(I32 delta);                             // +0x28 0x727ce0 shift the times
    virtual void  vf_30(bool useOtherClock);                    // +0x30 0x727db0
    virtual void  vf_38(Unk_ScriptObserverArg arg);             // +0x38 0x72b460
    virtual void  vf_40(Unk_ScriptObserverArg arg, I64 delta, uintptr_t lo, uintptr_t hi);   // +0x40 0x72b470
    virtual void  vf_48(Unk_ScriptObserverArg arg);             // +0x48 0x72b4b0
    virtual void  vf_50();                                      // +0x50 0x72ad00
    virtual U32   vf_58(bool* pOut4c, bool* pOut4d) = 0;        // +0x58 playlist to play, 0: none
    virtual float vf_60() = 0;                                  // +0x60 level

    U32  sub_07267b0();                                         // shut down, returns 0
    U32  Initialize(U32 numValues);                             // 0x726f70 [N]
    U32  sub_07274c0();                                         // current time
    void sub_0727620();                                         // reload the records
    U32  sub_0727c60();
    bool sub_0727c80();
    void sub_0727c90(I32 value);
    void sub_0727ed0();                                         // LEFT OUT
    U32  sub_0729640();
    void sub_07296d0(U32 index, float fadeSeconds, bool reset);
    const Unk_MusicRecord* sub_07299a0(U32 id, bool useDefault);
    void sub_07299e0(U32 id, U32 mode, bool a, bool b);         // LEFT OUT
    void sub_072a270();                                         // LEFT OUT
    void sub_072a700();
    void sub_072aa60(U32 index);
    void sub_072ad10();
    void sub_072adc0(U32 id);
    void sub_072ae40(U32 id);
    void sub_072af60(bool b);
    float sub_072afa0(U32 id);
    bool sub_072b3f0();
    U32  sub_072b440();
    const Unk_MusicHeader* sub_072b450();
    void sub_072b4f0();

    // vptr                                    // +0x000
    bool                m_initialized;         // +0x008 [V] 0xcf10000 returned when wrong
    int8_t                  m_state;               // +0x009 [V] 1..3
    U8                  pad_0a[2];
    U32                 m_time0c;              // +0x00c
    U32                 m_time10;              // +0x010 [V 0x729982] end of a fade-out
    U32                 m_time14;              // +0x014
    U32                 m_time18;              // +0x018 [V] now (per-frame update)
    U32                 m_time1c;              // +0x01c [V] state 2 entered
    U32                 m_time20;              // +0x020 [V] state 3 entered
    bool                m_24;                  // +0x024 [V] state held
    U8                  pad_25[3];
    float               m_28;                  // +0x028 [V] base level (vf_60, capped)
    float               m_2c;                  // +0x02c
    float               m_30;                  // +0x030 [V] level
    float               m_34;                  // +0x034 [V] added level (vf_10)
    Unk_MusicLevels     m_levels;              // +0x038 [V] category level targets
    bool                m_44;                  // +0x044 [V] refresh m_28
    U8                  pad_45[3];
    U32                 m_hFading;             // +0x048 [V] sound handle fading out
    bool                m_4c;                  // +0x04c [V] vf_58 out
    bool                m_4d;                  // +0x04d [V] vf_58 out
    U8                  pad_4e[2];
    I32                 m_mixMode;             // +0x050 [V] track 0 m_mix.m_03 of the last levels
    U32                 m_54;                  // +0x054
    float               m_58;                  // +0x058
    U32                 m_5c;                  // +0x05c
    Unk_MusicRecord     m_defRecord;           // +0x060 [V] default record
    const Unk_MusicRecord* m_pDef;             // +0x0c0 [V]
    bool                m_c8;                  // +0x0c8
    U8                  pad_c9[7];
    Unk_SoundParams     m_params;              // +0x0d0 [V] 'sfx-music' (0xe3a5a434) parameters
    Unk_MusicMix        m_defMix;              // +0x210 [V]
    I32                 m_suppress;            // +0x21c [V] setting 0x92abcccc (suppress-music)
    Unk_MusicTrack      m_tracks[2];           // +0x220 [V]
    Unk_MusicObserver*  m_pObserver;           // +0x400 [V]
    U32                 m_numValues;           // +0x408 [V]
    U32                 pad_40c;
    Unk_MusicValueTable m_tableA;              // +0x410 [V] values of DC list 0x727fed0c
    Unk_MusicValueTable m_tableB;              // +0x458 [V] values of the current record
    bool                m_useOtherClock;       // +0x4a0 [V]
    bool                m_4a1;                 // +0x4a1 [V]
};

// The game's music manager (TU 12; vtable 0x1474648).  Declared only for the global.
class Unk_1566198 : public NdMusicManager
{
public:
    virtual ~Unk_1566198();
    virtual U32   vf_58(bool* pOut4c, bool* pOut4d);   // 0x1c380
    virtual float vf_60();                             // 0x1c480
};
extern Unk_1566198 g_1566198;   // [V] defined in TU 12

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
// UNRESOLVED: g_162a3fc (the music RNG, 0x14 bytes) is defined here with the static initialiser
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
    const bool up = target >= v;
    const float seconds = up ? upSeconds : downSeconds;
    float n = v + (float)dt / (seconds * 300.0f) * (up ? 1.0f : -1.0f);
    if ((up && n > target) || (target < v && target > n))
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
    if (g_1566198.m_initialized) {
        if (g_1566198.m_pDef != NULL)
            m_hdr = g_1566198.m_pDef->m_hdr;
        else
            memset(&m_hdr, 0, sizeof(m_hdr));
        m_mix = g_1566198.m_defMix;
    } else {
        memset(&m_hdr, 0, sizeof(m_hdr) + sizeof(m_mix));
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
    Unk_ShiftTime(m_time10, delta);
    Unk_ShiftTime(m_time14, delta);
    Unk_ShiftTime(m_time18, delta);
    Unk_ShiftTime(m_time1c, delta);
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
    Unk_ShiftTime(m_time10, delta);
    Unk_ShiftTime(m_time14, delta);
    Unk_ShiftTime(m_time18, delta);
    Unk_ShiftTime(m_time1c, delta);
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
    char path[0x400];
    char name[0x80];
    for (I64 i = 0; i < pRec->m_count; ++i) {
        const char* src = pRec->m_pEntries[i].m_name;
        U64 j;
        for (j = 0; j < sizeof(name); ++j) {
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
    for (int i = 0; i < 2; ++i) {
        Unk_MusicTrack& t = m_tracks[i];
        const U32 h = t.m_hSound;
        if (h != 0) {
            sub_0718ff0(&g_1622210, h);
            sub_0721dd0(&g_1622210, h, 1, 0.0f, 0.0f);
            t.m_hSound = 0;
        }
        t.Reset();
    }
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
    vf_30(p->vf_00());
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
