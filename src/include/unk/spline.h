// Provisional declarations for gamelib/spline (shared/src/gamelib/spline/): the spline
// manager catmull-rom-manager.cpp (TU 768) and the Catmull-Rom spline object of
// catmull-rom.cpp (TU 769, not reconstructed; only what TU 768 calls is declared).
// NOT an original header.  Owner: o55-gspl-1.  Others may append; keep edits small.
// Evidence tags: [V] offset/role read from the machine code (address given), [N] name from
// image text (assert / __FUNCTION__ strings), [I] inferred.
//
// spline-tracker.cpp (TU 806) keeps a file-local view of the same objects (Unk_Spline,
// Unk_SplineData, Unk_SplineSlot); the names here differ so both can coexist until it is
// switched to this header.
#ifndef UNK_SPLINE_H
#define UNK_SPLINE_H

#include <stddef.h>
#include <stdint.h>

#include "unk/process.h"    // U8..U64, I32, StringId32
#include "unk/simd-vec.h"   // Unk_Vec4, Unk_Mat44
#include "unk/memory.h"     // Unk_SpinLock
#include "unk/assert.h"     // RECON_ASSERT (FdIterator::GetNextPoint)

class NdGameObject;
class Level;
struct Unk_ParamEntry;

// ---------------------------------------------------------------------------
// Spline data (DC data the spline object is built from).  [V offsets]
// ---------------------------------------------------------------------------
struct Unk_CatmullRomData
{
    StringId32            m_nameId;    // +0x00 [V 0x7811b0, 0x7824a0] compared with a name id
    U32                   pad_04;
    U64                   field_08;    // +0x08 [V 0x77fbc0] compared with NdGameObject::vf_138()
    U32                   m_type;      // +0x10 [V 0x7800e0 rewritten from tags, 0x781340 compared]
    U32                   pad_14;
    I32                   m_numTags;   // +0x18 [V 0x7800e0] tag count
    U32                   pad_1c;
    const Unk_ParamEntry* m_tags;      // +0x20 [V 0x7800e0] 16-byte tag entries (TU 777 lookups)
    U32                   field_28;    // +0x28 [V 0x780960] tested by initTributaries
    // Appended by o55-gspl-3 (spline-tracker.cpp): field_28 is also the control-point count
    // bounding the index of get/set-spline-point [V 0x7c8a30, 0x7c8b60].
    U32                   pad_2c;
    Unk_Vec4*             m_points;    // +0x30 [V 0x7c8a30 read, 0x7c8b60 written] control points
};

// Forward-difference data of one segment (0x50 bytes) [V 0x7804c0 stride, stores].
struct Unk_CatmullRomFdStep
{
    Unk_Vec4 m_point;    // +0x00 control point 1 of the segment (start of the segment)
    Unk_Vec4 m_d1;       // +0x10 first difference
    Unk_Vec4 m_d2;       // +0x20 second difference
    Unk_Vec4 m_d3;       // +0x30 third difference
    Unk_Vec4 m_steps;    // +0x40 step count (splatted)
};

// Four control points of one segment, returned by sub_0784f40 (0x40 bytes, sret) [V 0x7804c0].
struct Unk_CatmullRomSegment
{
    Unk_Vec4 m_p[4];
};

// Debug draw options (0x20 bytes) filled by sub_0783050 from the manager's debug globals.
struct Unk_SplineDrawParams
{
    U64  field_00;   // +0x00 [V 0x783050] 0
    float field_08;  // +0x08 [V] g_15205f8
    float field_0c;  // +0x0c [V] g_15205f4
    U8   field_10;   // +0x10 [V] g_1643730
    U8   field_11;   // +0x11 [V] g_1520600
    U8   field_12;   // +0x12 [V] g_164387c
    U8   field_13;   // +0x13 [V] g_164387d
    U8   field_14;   // +0x14 [V] 0
    U8   field_15;   // +0x15 [V] 1
    U8   pad_16[2];
    I64  field_18;   // +0x18 [V] -1
};

// ---------------------------------------------------------------------------
// Catmull-Rom spline object (catmull-rom.cpp, TU 769), 0x110 bytes inside a SplineRecord.
// Class name UNRESOLVED (INFERRED from the file name).
// ---------------------------------------------------------------------------
enum
{
    kCatmullRomFlagDisabled   = 0x01,   // [V 0x781c80] skipped by debug draw unless g_1643730; 0x785800
    kCatmullRomFlagNewlyAdded = 0x02,   // [N 'm_flags.m_newlyAdded' 0x780960]; set by InitCommon
    kCatmullRomFlagInactive   = 0x04,   // [V 0x785800]
    kCatmullRomFlag20         = 0x20,   // [V 0x77ffa0] cleared by the manager; role UNRESOLVED
};

struct Unk_CatmullRom;

struct Unk_CatmullRom
{
    U8                        m_flags;          // +0x00 [V] kCatmullRomFlag*
    U8                        pad_01[0x10 - 0x01];
    const Unk_CatmullRomData* m_pData;          // +0x10 [N 'spline.m_pData']
    Level*                    m_pLevel;         // +0x18 [V InitCommon 0x783164] 'pLevel' of AddSpline
    U8                        pad_20[0x70 - 0x20];
    Unk_CatmullRomFdStep*     m_pFdData;        // +0x70 [V 0x7804c0] one entry per segment
    U32                       m_numTributaries; // +0x78 [V 0x780960] incremented by initTributaries [I]
    U8                        pad_7c[0x88 - 0x7c];
    Unk_CatmullRom*           m_tributaries;    // +0x88 [N 'primaryCatmull.m_tributaries']
    U8                        pad_90[0x110 - 0x90];

    Unk_CatmullRom();                           // calls sub_07830b0
    void sub_07800b0();                         // 0x7800b0 (emitted in TU 768): m_flags &= ~0x20
};

// catmull-rom.cpp (TU 769) functions called by TU 768.  Roles INFERRED from the call sites.
void          sub_07830b0(Unk_CatmullRom* p);                                  // constructor (BoundFrame at +0xa0..)
void          sub_0783050(Unk_SplineDrawParams* p);                            // draw-params constructor
void          sub_0783120(Unk_CatmullRom* p, const Unk_CatmullRomData* pData, Level* pLevel);   // thunk to InitCommon
void          sub_07844e0(Unk_CatmullRom* p, NdGameObject* pObj);              // bind to (or, NULL, unbind from) a game object [I]
Unk_CatmullRomSegment sub_0784f40(const Unk_CatmullRom* p, U32 segment);       // control points of a segment
Unk_Vec4      sub_0785470(const Unk_CatmullRom* p);                            // bounding sphere (center, radius in w)
Unk_Vec4      sub_07855e0(const Unk_CatmullRom* p, I32 index);                 // control point
bool          sub_0785800(const Unk_CatmullRom* p);                            // (m_flags & 5) == 0 [V]
U32           sub_0785870(const Unk_CatmullRom* p);                            // control-point count
void          sub_0789f20(const Unk_CatmullRom* p, const Unk_SplineDrawParams* pParams);   // debug draw
void          sub_078add0(const Unk_CatmullRom* p, U32 index, const Unk_Vec4* pSphere,
                          const Unk_Vec4* pInnerSphere);                       // debug draw (labels) [I]

inline Unk_CatmullRom::Unk_CatmullRom() { sub_07830b0(this); }

// ---------------------------------------------------------------------------
// CatmullRomManager (catmull-rom-manager.cpp, TU 768).  Name [N]: assert
// 'sizeof(CatmullRomManager::SplineRecord) * kMaxSplineCount < Memory::GetSize(ALLOCATION_CATMULL_ROM)'.
// The instance is g_1643690 (0x98 bytes); every public entry point goes through a spin lock
// at g_1643670 (the free functions sub_0781f10 .. sub_0782cd0 below).
// ---------------------------------------------------------------------------
typedef void (*Unk_SplineCallback)(Unk_CatmullRom* pSpline, void* pUser);

class CatmullRomManager
{
public:
    enum { kMaxSplineCount = 300 };   // [N] 0x12c

    struct SplineRecord               // 0x120 bytes [N type name, V stride]
    {
        const Unk_CatmullRomData* m_pSplineData;   // +0x00 [N] NULL: free slot
        U64                       pad_08;
        Unk_CatmullRom            m_spline;        // +0x10
    };

    U32                m_numSplines;        // +0x00 [N]
    U32                pad_04;
    SplineRecord*      m_aSplineRecord;     // +0x08 [N] kMaxSplineCount records
    U64                m_usedBits[5];       // +0x10 [V] bit i set while record i is in use
    float              m_tension;           // +0x38 [V] 0.5 by default [I name]
    U32                pad_3c;
    Unk_Mat44          m_basis;             // +0x40 [V] cardinal basis matrix of m_tension
    Unk_SplineCallback m_pfnOnAdd;          // +0x80 [V 0x7804c0] called for new splines
    Unk_SplineCallback m_pfnOnRemove;       // +0x88 [V 0x7803a0] called before a spline is removed
    void*              m_pCallbackData;     // +0x90 [V] second argument of both callbacks

    CatmullRomManager();                                                     // 0x77fba0
    void            Init();                                                  // 0x77fd20 [N]
    void            SetTension(float tension);                               // 0x77ff00
    void            sub_077ffa0();                                           // 0x77ffa0
    void            WalkSplines(Unk_SplineCallback pCallback, void* pUser, U32 mode);   // 0x77ffd0 [N]
    void            SetCallbacks(Unk_SplineCallback pfnOnAdd, Unk_SplineCallback pfnOnRemove,
                                 void* pData);                               // 0x7800c0
    void            AddSpline(const Unk_CatmullRomData* pSplineData, Level* pLevel);    // 0x7800e0 [N]
    void            RemoveSpline(const Unk_CatmullRomData* pSplineData);     // 0x7803a0 [N]
    void            sub_07804c0();                                           // 0x7804c0 forward differences
    void            sub_0780960();                                           // 0x780960 'initTributaries' (not reconstructed)
    Unk_CatmullRom* sub_07811b0(StringId32 nameId, U32 mode);                // 0x7811b0 find by name
    Unk_CatmullRom* sub_0781270(U32 type, U32 mode);                         // 0x781270 find by type
    U32             FindSplinesByType(Unk_CatmullRom** resultArray, U32 maxResults, U32 type,
                                      U32 includeDisabled);                  // 0x781340 [N]
    U32             FindSplines(Unk_Vec4 pos, float radius, Unk_CatmullRom** resultArray,
                                U32 maxResults, U32 type, U32 includeDisabled);   // 0x7816b0 [N]
    void            sub_0781c80(const void* pUnused, I32 onlyIndex);         // 0x781c80 debug draw
    float           sub_0781db0() const;                                     // 0x781db0 m_tension
    void            sub_0781dc0(const void* pViewer, I32 onlyIndex);         // 0x781dc0 debug draw (labels)
    Unk_Mat44*      sub_0781ef0();                                           // 0x781ef0 &m_basis
    void            OnSpawnGameObject(NdGameObject* pObj);                   // 0x77fbc0 [N]
    void            OnDestroyGameObject(NdGameObject* pObj);                 // 0x77fc70 [N]
};

extern CatmullRomManager g_1643690;   // the manager instance (constructed by the TU's static initialiser)

// Lock object at g_1643670 (0x20 bytes): a spin lock whose constructor is 0x781f00 (defined in
// TU 768).  Callers pass &g_1643670 as the first argument of the locked entry points below.
// Class name UNRESOLVED.
struct Unk_CatmullRomLock
{
    Unk_SpinLock m_lock;
    Unk_CatmullRomLock();
};

extern Unk_CatmullRomLock g_1643670;

// Locked entry points (first argument: the lock object, &g_1643670).
void            sub_0781f10(void* pLock);                                    // Init
void            sub_0781f80(void* pLock);                                    // sub_077ffa0
void            sub_0782020(void* pLock, Unk_SplineCallback pCallback, void* pUser, U32 mode);   // WalkSplines
void            sub_0782150(void* pLock, Unk_SplineCallback pfnOnAdd, Unk_SplineCallback pfnOnRemove,
                            void* pData);                                    // SetCallbacks
void            sub_07821f0(void* pLock, float tension);                     // SetTension
float           sub_0782310();                                               // m_tension (no lock)
Unk_Mat44*      sub_0782320();                                               // &m_basis (no lock)
void            sub_0782330(void* pLock, const Unk_CatmullRomData* pSplineData, Level* pLevel);   // AddSpline
void            sub_07823c0(void* pLock, const Unk_CatmullRomData* pSplineData);   // RemoveSpline
void            sub_0782430(void* pLock);                                    // sub_07804c0
Unk_CatmullRom* sub_07824a0(void* pLock, StringId32 nameId, U32 mode);       // find by name
Unk_CatmullRom* sub_07825e0(void* pLock, U32 type, U32 mode);                // find by type
U32             sub_0782720(void* pLock, Unk_CatmullRom** resultArray, U32 maxResults, U32 type,
                            U32 includeDisabled);                            // FindSplinesByType
U32             sub_07827b0(void* pLock, Unk_Vec4 pos, Unk_CatmullRom** resultArray, U32 maxResults,
                            U32 type, U32 includeDisabled, float radius);    // FindSplines
void            sub_0782860(void* pLock, const void* pUnused, I32 onlyIndex);   // sub_0781c80
void            sub_07828d0(void* pLock, const void* pViewer, I32 onlyIndex);   // sub_0781dc0
void            sub_0782a70(void* pLock, NdGameObject* pObj);                // OnSpawnGameObject
void            sub_0782ba0(void* pLock, NdGameObject* pObj);                // OnDestroyGameObject
CatmullRomManager::SplineRecord* sub_0782cd0(void* pLock);                   // m_aSplineRecord
struct Unk_DMenu;
Unk_DMenu*      sub_0782d40();                                               // "Splines" debug menu

// Debug options of TU 768 (read by catmull-rom.cpp through sub_0783050).  Menu labels [N].
extern bool  g_1643730;   // 'Draw Disabled Splines'
extern bool  g_1643731;   // 'Draw All Splines'
extern bool  g_1643732;   // 'Draw Spline Points'
extern bool  g_1643733;   // 'Draw Spline Point Distances'
extern bool  g_164387c;   // 'Draw Spline Tangents'
extern bool  g_164387d;   // 'Draw Spline PointData'
extern bool  g_1520600;   // 'Draw Splines On Top' (1)
extern I32   g_15205fc;   // 'Only Draw Spline' (-1)
extern float g_15205f4;   // 'Distance of Minimum Draw Accuracy (m)' (400.0)
extern float g_15205f8;   // 'Spline Draw Radius (m)' (250.0)

// ---------------------------------------------------------------------------
// Forward-difference iterator over the points of a spline (catmull-rom.cpp / catmull-rom.h),
// declared by o55-caudio-2 for audiospline.cpp (0x72c560 inlines GetNextPoint).  Name [N]:
// __FUNCTION__ 'FdIterator' of the constructor's assert (0x78b167) and 'GetNextPoint' with
// file '.\gamelib/spline/catmull-rom.h' (0x72cb3b); 'm_uNumSteps' [N] from both asserts.
// 0x88 bytes; offsets [V 0x78b090 stores, 0x72ca00 loop].  Enclosing class UNRESOLVED.
// ---------------------------------------------------------------------------
struct Locator;
struct FdIterator
{
    Unk_Vec4                    m_locPos;       // +0x00 [V] spline locator (as sub_0784dd0)
    Unk_Vec4                    m_locRot;       // +0x10 [V]
    Unk_CatmullRomFdStep        m_cur;          // +0x20 [V] current point and differences
    U32                         m_step;         // +0x70 [V]
    U32                         m_uNumSteps;    // +0x74 [N]
    U32                         m_segment;      // +0x78 [V]
    U32                         m_numSegments;  // +0x7c [V]
    const Unk_CatmullRomFdStep* m_pFd;          // +0x80 [V] m_pFdData of the spline, NULL: empty

    explicit FdIterator(const Unk_CatmullRom* pSpline);   // 0x78b090 [N]

    // INFERRED inline (catmull-rom.h): loop condition of 0x72ca00.
    bool HasNext() const
    {
        return m_pFd != NULL && (m_segment < m_numSegments || m_step < m_uNumSteps);
    }
    // catmull-rom.h, inlined at 0x72ca22: returns the current point, steps the differences and
    // loads the next segment after the last step (assert line 0x2eb).
    Unk_Vec4 GetNextPoint()
    {
        Unk_Vec4 p = m_cur.m_point;
        m_cur.m_point = _mm_add_ps(p.m, m_cur.m_d1.m);
        m_cur.m_d1    = _mm_add_ps(m_cur.m_d1.m, m_cur.m_d2.m);
        m_cur.m_d2    = _mm_add_ps(m_cur.m_d2.m, m_cur.m_d3.m);
        ++m_step;
        if (m_step >= m_uNumSteps) {
            ++m_segment;
            if (m_segment < m_numSegments) {
                m_cur       = m_pFd[m_segment];
                m_step      = 0;
                m_uNumSteps = (U32)_mm_cvtss_f32(m_cur.m_steps.m);
                RECON_ASSERT(m_uNumSteps < 10000, "m_uNumSteps < 10000",
                             ".\\gamelib/spline/catmull-rom.h", "GetNextPoint", 0x2eb);
            }
        }
        return p;
    }
};

// catmull-rom.cpp (TU 769): world locator of the spline (BoundFrame parent space, plus a
// rotation when m_flags & 0x10) [V 0x784dd0]; returned through sret.
Locator sub_0784dd0(const Unk_CatmullRom* p);

// ---------------------------------------------------------------------------
// Weak reference to a managed spline (catmull-rom.cpp, TU 769): record index + the
// spline data it was taken from (0x10 bytes; same layout as spline-tracker.cpp's
// file-local Unk_SplineHandle).  Appended by o55-gaic-1 for ai/component/patrol.cpp.
// ---------------------------------------------------------------------------
struct Unk_CatmullRomHandle
{
    U32                       m_index;   // +0x00 [V 0x78aff0] 0xffffffff = none
    U32                       pad_04;
    const Unk_CatmullRomData* m_pData;   // +0x08 [V] must equal the record's spline data
};
void sub_078aff0(Unk_CatmullRomHandle* pHandle);   // 0x78aff0 constructor: none
// Point-data value of a spline: tag `key` of point `index` (an entry whose kind bit is in
// mask 9), else `def`.  [V 0x78b590]
U32  sub_078b590(const Unk_CatmullRomData* pData, StringId32 key, U32 index, U32 def);

// ---------------------------------------------------------------------------
// Closest-point query of a spline (catmull-rom.cpp, TU 769, not reconstructed).  Appended by
// o55-gint-1 for push-object-taps.cpp (TU 361).  Prototypes from the call site 0x2d6270 [V];
// roles [I].
// ---------------------------------------------------------------------------
struct Unk_CatmullRomParam          // returned packed in rax [V 0x2d629e]
{
    I32   m_segment;
    float m_t;
};
float               sub_0787b80(Unk_CatmullRom* p, const Unk_Vec4* pPos, I32 hint, void* pOut);   // find the closest point
Unk_CatmullRomParam sub_0786e20(const Unk_CatmullRom* p, float t);                              // its segment + t
Unk_Vec4            sub_0786340(const Unk_CatmullRom* p, I32 segment, float t);        // position

// ---------------------------------------------------------------------------
// Arc-length helpers of the spline (catmull-rom.cpp, TU 769, not reconstructed).  Appended by
// o55-gply-2 for cover-edge-spline.cpp (TU 477).  Prototypes from the call sites [V]; roles [I].
// ---------------------------------------------------------------------------
float               sub_0785ea0(const Unk_CatmullRom* p);              // GetTotalArcLength [N assert]
float               sub_0785ff0(const Unk_CatmullRom* p, U32 segment); // arc length of one segment
float               sub_0787470(const Unk_CatmullRom* p, U32 index);   // cumulative arc length before index
Unk_CatmullRomParam sub_0787200(const Unk_CatmullRom* p, const I32* pFirstSegment, float arc);   // arc -> segment + t
float               sub_07892e0(const Unk_CatmullRom* p, const Unk_Vec4* pPos, I32 first, I32 last);   // closest arc
void                sub_078b9e0(Unk_CatmullRom** ppSpline, I64 delta, uintptr_t lo, uintptr_t hi);   // relocate owner

// catmull-rom.cpp (TU 769): position, a second vector and the tangent at (segment, t).  Same
// argument order as spline-tracker.cpp's local declaration [V call sites 0x57d0d3].  Appended by
// o55-gply-5 (player-flame.cpp).
void EvaluateLocal(const Unk_CatmullRom* p, I32 segment, float t, Unk_Vec4* pPos, Unk_Vec4* pOut2,
                   Unk_Vec4* pTangent);   // 0x786aa0 [DB name]

// ---------------------------------------------------------------------------
// Spline tracker (shared/src/gamelib/gameplay/spline-tracker.cpp, TU 806).  Moved here from
// spline-tracker.cpp by o55-gspl-3 so that the vehicle tracker (TU 646, which embeds two of
// them) shares one declaration; spline-tracker.cpp now uses this header's spline types.
// Class name UNRESOLVED (Unk_SplineTracker INFERRED from the file name).
// ---------------------------------------------------------------------------

// catmull-rom.cpp (TU 769) functions called by the tracker.  Roles [I] from the call sites.
void        sub_078b000(Unk_CatmullRomHandle* pHandle, const Unk_CatmullRom* p);   // handle of p (NULL: none)
float       sub_0788d20(const Unk_CatmullRom* p, const void* pPos, I32* pHint);   // arc distance of the closest point
const char* sub_0784d80(const Unk_CatmullRom* p);                               // spline name (for messages)
void        sub_07835c0(Unk_CatmullRom* p);                                     // rebuild after a control point changed
Unk_Vec4    sub_0786720(const Unk_CatmullRom* p, I32 segment, float t);         // tangent
bool        sub_0785810(const Unk_CatmullRom* p);                               // looped
// 0x789590: distance of a spawner along a spline; false when the spawner is not found.
bool        sub_0789590(float* pOut, StringId32 spawnerId, StringId32 splineId, const char* who);

// Queued transfer (0x28 bytes).
struct Unk_SplineTransfer
{
    Unk_CatmullRomHandle m_spline;    // +0x00 target spline
    union {
        U64          m_value;         // +0x10
        struct {
            I32      m_mode;          // +0x10 0 none, 1 split (leave at m_point), 2 join (end of the current spline)
            float    m_point;         // +0x14 transfer distance
        };
    };
    Unk_CatmullRomHandle m_from;      // +0x18 spline the transfer leaves
    // Construction order of 0xfa8e0 and the other queue-entry builders: spline handle,
    // value clear, then the second handle.
    Unk_SplineTransfer()
    {
        sub_078b000(&m_spline, NULL);
        m_value = 0;
        sub_078b000(&m_from, NULL);
    }
};

// Blend between the spline being left and the current one (0x38 bytes).  Member names
// m_pSplineA / m_pSplineB from the asserts in GetCurrentPoint [N].
struct Unk_SplineBlend
{
    const Unk_CatmullRom* m_pSplineA;  // +0x00
    float                 m_distA;     // +0x08
    I32*                  m_pHintA;    // +0x10 (relocated by sub_07c4dd0)
    const Unk_CatmullRom* m_pSplineB;  // +0x18
    float                 m_distB;     // +0x20
    I32*                  m_pHintB;    // +0x28 (relocated by sub_07c4dd0)
    float                 m_t;         // +0x30 0: A only, 1: B only
};

// Vtable 0x14dffb8: two slots, no destructor.  0x17c bytes (derived AutoSplineTracker data
// starts at +0x17c).
class Unk_SplineTracker
{
public:
    Unk_SplineTracker();                                                 // 0x7c4a90
    Unk_SplineTracker(const Unk_CatmullRom* pSpline, float distance);    // 0x7c4c00
    virtual StringId32 vf_00() const;                                    // type id
    virtual void       vf_08(const Unk_CatmullRom* pSpline, bool b);     // set the spline (b: used by the follower) [V]

    static I32 sub_07c4a70(I32 mode);
    void  sub_07c4da0(float distance);
    void  sub_07c4dd0(I64 delta, uintptr_t lo, uintptr_t hi);
    float sub_07c4e30() const;
    bool  sub_07c4f50();
    bool  SetupTransferRequest(const Unk_CatmullRom* pInitialSpline, const Unk_CatmullRom* pNewSpline,
                               I32 mode, Unk_SplineTransfer* transfer);
    bool  sub_07c5510(Unk_SplineTransfer* pOut, const Unk_CatmullRom* pNew, I32 mode,
                      const Unk_CatmullRom* pCur);
    bool  sub_07c5660(const Unk_CatmullRom* pSpline, I32 mode);
    void  sub_07c50a0(const Unk_CatmullRom* pSpline, float offset);
    bool  CheckForTransfer();
    bool  sub_07c5bb0();
    const Unk_SplineBlend* sub_07c5be0();
    const Unk_CatmullRom* sub_07c5f60(I32 n) const;
    bool  sub_07c6070(const Unk_CatmullRom* pSpline, float distance);
    float DetermineDistancePastTransferPoint_m(const Unk_SplineTransfer* t) const;
    bool  sub_07c6380(const Unk_SplineTransfer* t, float* pOut);
    Unk_Vec4 GetCurrentPoint();
    Unk_Vec4 GetCurrentTangent();
    void  sub_07c6e70(const Unk_SplineTransfer* t) const;
    const Unk_CatmullRom* GetLastTransferSpline() const;
    bool  sub_07c5ba0() const;
    StringId32 sub_07c6050() const;
    void  sub_07c6180();
    float sub_07c61c0() const;
    void  sub_07c61d0(float v);
    float sub_07c6370(bool b);
    Unk_CatmullRom*       sub_07c6500();
    const Unk_CatmullRom* sub_07c6560() const;
    StringId32 sub_07c65c0() const;
    void  sub_07c6630(const void* pPos);
    float sub_07c66d0(float d) const;
    float sub_07c66e0(float d, bool clamp) const;

    U64                  pad_08;
    Unk_Vec4             m_point;           // +0x10 cached GetCurrentPoint (field_50 bit 1)
    Unk_Vec4             m_tangent;         // +0x20 cached GetCurrentTangent (field_50 bit 2)
    Unk_CatmullRomHandle m_spline;          // +0x30
    float                m_distance;        // +0x40 virtual distance
    float                m_offset;          // +0x44 subtracted from spline distances
    I32                  m_hint;            // +0x48 closest-point search hint, -1
    I32                  field_4c;          // +0x4c -1; search hint on the spline being left
    U32                  field_50;          // +0x50 cache bits (1 blend, 2 point, 4 tangent); 8 allows a big gap
    U32                  pad_54;
    I32                  field_58;          // +0x58 transfer ring: oldest slot
    U32                  field_5c;          // +0x5c transfer ring: next slot
    I32                  field_60;          // +0x60 queued transfers
    U32                  pad_64;
    Unk_SplineTransfer*  m_pTransfers;      // +0x68 ring storage (m_transfers)
    I32                  m_maxTransfers;    // +0x70 4
    U32                  pad_74;
    Unk_SplineTransfer   m_transfers[4];    // +0x78
    Unk_SplineTransfer   m_pending;         // +0x118
    Unk_SplineBlend      m_blend;           // +0x140 (sub_07c5be0)
    float                field_178;         // +0x178 >= 0
};

#endif // UNK_SPLINE_H
