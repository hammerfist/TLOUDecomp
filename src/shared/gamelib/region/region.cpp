// region.cpp
//
// TU 834, 45 functions, 0x805200 .. 0x8083d5.  Reconstructed by o55-greg-1.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/region/region.cpp
//
// A region of a level ('Region' [N: assert text 'Region::kScriptCount']) is a list of
// shapes (spheres, capsules, planar polygon nodes), a tag list (16-byte Unk_ParamEntry
// records, TU 777 getters), a sorted script list evaluated with EvalEx, an optional control
// object that spawns or finds a process for the region, and a parent spawner or level that
// gives its frame.  Regions carrying the 0x2983e4c9 / 0xada5fcbf tags are logged into a
// global tag table (LoginRegion [N]) that resolves those tags to other regions.
// Layouts: unk/region.h.  Neighbours: region-shared.cpp (TU 833, point / shape tests),
// level.cpp (region entries), level-mgr.cpp (lookup by name).
//
// Segment tests use the shared closest-segment routine from TU917.
#include <float.h>
#include <math.h>

#include "unk/assert.h"
#include "unk/memory.h"        // Unk_SpinLock, Unk_SpinLockAcquire / Release
#include "unk/corelib-memory.h"
#include "unk/process.h"
#include "unk/level.h"
#include "unk/game-object.h"   // NdSimpleObject, sub_07ba100
#include "unk/gamelib-script.h" // sub_07eaa10
#include "unk/state-script.h"  // g_1642b90, sub_0775be0, StateScript, Unk_SsOptions
#include "unk/script.h"        // EvalEx, Unk_ScriptValue
#include "unk/sfx-process.h"   // sub_0704380 / sub_0704540
#include "unk/ndphys.h"        // sub_08eb3d0
#include "unk/startup.h"       // vox (sub_0022ec0, IsVoxLineInBank), Unk_c6acc0_out
#include "unk/simd-vec.h"
#include "unk/bound-frame.h"   // Locator, UnkQ_* helpers
#include "unk/region.h"

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/region/region.cpp";

static const float kIdentityRot[4] = { 0.0f, 0.0f, 0.0f, 1.0f };   // 0x1123dc0 / 0x1123e00 / 0x1123e10

// ---- globals (bss) ----
Unk_RegionTagTable* g_16473a0;              // 0x16473a0 tag table (sub_0806070)
static Unk_SpinLock s_regionScriptLock;     // 0x16473b0 (constructed by 0x8083c0)
static I32 s_regionScriptDepth[4];          // 0x16473d0 [N 's_regionScriptDepth[scriptType]'], kScriptCount = 4

// Lane 1 (y) of a vector.
static inline float LaneY(__m128 v)
{
    return _mm_cvtss_f32(_mm_movehdup_ps(v));
}

// Inverse of a locator: (Rotate(conj(rot), -pos), conj(rot)).  Inlined at every site.  [I helper]
static inline void InvertInto(Locator* pOut, const Locator& l)
{
    __m128 q = UnkQ_Conj(l.m_rot.m);
    pOut->m_pos = UnkQ_Rotate(q, _mm_sub_ps(_mm_setzero_ps(), l.m_pos.m));
    pOut->m_rot = q;
}

// @func 0x00805200
// State-script controls: mark the control (state 2) when the script's options have bit 1.
void sub_0805200(Unk_RegionControl* p)
{
    if (p->m_type == 0xc013a7cd) {
        StateScript* pScript = sub_0775be0(&g_1642b90, p->m_id);
        if (pScript != NULL && pScript->m_pOptions != NULL && (pScript->m_pOptions->m_flags & 2))
            p->m_state = 2;
    }
}

// @func 0x00805250
// The control's process, with the process-access hooks.
Process* sub_0805250(Unk_RegionControl* p)
{
    // The {record, id} pair at +0x10 is a process handle: the id is loaded after the record test.
    return Unk_ProcessFromHandle(*(const Unk_ProcessHandle*)&p->m_hProcess);
}

// @func 0x008052d0
// May a process be spawned: not for 0xde420f16 controls, not while one is alive, not with
// bit 30 / the failure bit, and for state-script controls only when the script exists.
bool sub_08052d0(Unk_RegionControl* p)
{
    if (p->m_type == 0xde420f16)
        return false;
    if (Unk_ProcessFromHandle(*(const Unk_ProcessHandle*)&p->m_hProcess) != NULL)   // handle form [V]
        return false;
    if (p->m_bit30 || p->m_spawnFailed)
        return false;
    if (p->m_type == 0xc013a7cd && sub_0775be0(&g_1642b90, p->m_id) == NULL)
        return false;
    return true;
}

// @func 0x00805390
// Spawns the control's process.  Sound controls (0xf18aaf1b) build a sound-process spawn
// info: with an int tag 0x426a46d4 >= 0 (vox line, replaced by the line of m_id when that is
// > 0) the line must be >= 2 and not already in the bank; else the bool tag 0x8d2619e5 picks
// flags 9 or 1.  Other controls spawn type m_type under the script tree with the region at
// spawn-info +0x78.  On success the process is attached to the level and its handle kept;
// otherwise the failure bit is set.
Process* sub_0805390(Unk_RegionControl* p, Unk_Region* pRegion)
{
    StringId32 type = p->m_type;
    if (type == 0xde420f16)
        return NULL;

    Process* pProcess;
    if (type == 0xf18aaf1b) {
        bool defFlag = false;
        const Unk_ParamEntry* e = sub_07a3700(0x8d2619e5, pRegion->m_numTags, pRegion->m_pTags);
        bool flag = e != NULL ? *sub_07a3770(e, &defFlag) : false;
        I32 defLine = -1;
        alignas(16) U8 info[0x228];   // sound-process spawn info (sfx-process.cpp) [I size]
        e = sub_07a3700(0x426a46d4, pRegion->m_numTags, pRegion->m_pTags);
        I32 line;
        if (e != NULL && (line = *sub_07a3730(e, &defLine)) >= 0) {
            if (p->m_id != 0) {
                I32 n = sub_0022ec0(p->m_id);
                if (n > 0)
                    line = n;
            }
            if (line < 2)
                return NULL;
            if (IsVoxLineInBank(line))
                return NULL;
            sub_0704540(info, p->m_id, line, pRegion, 9);
        } else {
            sub_0704380(info, p->m_id, pRegion, flag ? 9 : 1);
        }
        ((Unk_ProcessSpawnInfo*)info)->field_30 = (void*)pRegion->field_00;
        pProcess = sub_0a80bb0((Unk_ProcessSpawnInfo*)info, NULL);
    } else {
        Unk_SpawnInfo_14ed1f0 info(type, g_1769bb0.field_f0);   // "ScriptTree"
        info.field_30 = (void*)pRegion->field_00;
        info.field_3c = p->m_id;
        info.field_78 = (U64)pRegion;
        pProcess = sub_0a80bb0(&info, NULL);
    }

    if (pProcess != NULL && !(pProcess->m_flags & 2)) {
        sub_079dde0(pRegion->m_pLevel, pProcess);
        p->m_hProcess = pProcess->m_pHandle;
        p->m_processId = pProcess->field_8c;
        return pProcess;
    }
    p->m_spawnFailed = 1;
    return NULL;
}

// @func 0x00805550
// Kills the control's process when it agrees (Process::vf_e8(kind)); clears the failure bit.
void sub_0805550(Unk_RegionControl* p, U32 kind)
{
    if (p->m_type == 0xde420f16)
        return;
    Process* pProcess = Unk_ProcessFromHandle(p->m_hProcess, p->m_processId);
    if (pProcess != NULL && pProcess->vf_e8(kind)) {
        p->m_spawnFailed = 0;
        sub_0a7f5c0(p->m_hProcess, p->m_processId);
    }
}

// @func 0x00805620
// Vertical extent (max y - min y) of the shapes in region space: spheres (y +- radius) and
// capsules (centre plus the rotated half axis, +- half height) as stored; polygon nodes by the
// first corner of each node, moved into region space.  0 without a region frame; the empty
// range (-FLT_MAX - FLT_MAX) without shapes.
float sub_0805620(Unk_Region* pRegion)
{
    Locator loc;
    if (!sub_0807230(pRegion, &loc))
        return 0.0f;

    float hi, lo;
    Unk_RegionShape* s = pRegion->m_pShapes;
    if (s == NULL) {
        lo = FLT_MAX;
        hi = -FLT_MAX;
    } else {
        hi = -FLT_MAX;
        lo = FLT_MAX;
        __m128 q = UnkQ_Conj(loc.m_rot.m);
        float y0 = LaneY(UnkQ_Rotate(q, _mm_sub_ps(_mm_setzero_ps(), loc.m_pos.m)));
        for (; s != NULL; s = s->m_pNext) {
            U32 type = s->m_type;
            if (type == 1 || type == 2) {
                Unk_RegionShapeNode* n = Unk_RegionNodes(s);
                for (I64 i = 0; i < s->m_numNodes; ++i) {
                    __m128 r = UnkQ_Mul(q, n[i].m_rot.m);
                    __m128 c = _mm_setr_ps(n[i].m_corners[0][0], n[i].m_corners[0][1], 0.0f,
                                           n[i].m_corners[0][1]);
                    float y = y0 + LaneY(UnkQ_Rotate(q, n[i].m_pos.m)) + LaneY(UnkQ_Rotate(r, c));
                    hi = y > hi ? y : hi;
                    lo = y < lo ? y : lo;
                }
            } else if (type == 0) {
                __m128 c = s->m_center.m;
                float y = LaneY(c);
                float r = _mm_cvtss_f32(UnkV_Splat3(c));
                float top = y + r;
                hi = hi > top ? hi : top;
                float bottom = y - r;
                lo = lo < bottom ? lo : bottom;
            } else if (type == 3) {
                float h = s->m_height;
                float half = h * 0.5f;
                __m128 v = _mm_unpackhi_ps(_mm_setzero_ps(), _mm_mul_ps(_mm_set1_ps(h), _mm_set1_ps(0.5f)));
                float y = s->m_center.m[1] + LaneY(UnkQ_Rotate(s->m_rot.m, v));
                float top = y + half;
                hi = hi > top ? hi : top;
                float bottom = y - half;
                lo = lo < bottom ? lo : bottom;
            }
        }
    }
    return hi - lo;
}

// @func 0x00805990
// The region frame inverted (region space -> world).
bool sub_0805990(Unk_Region* pRegion, Locator* pOut)
{
    Locator loc;
    bool found=sub_0807230(pRegion, &loc);
    InvertInto(pOut, loc);
    return found;
}

// @func 0x00805a20
void sub_0805a20(Unk_Region* pRegion)
{
    if (pRegion->m_flags & 2)
        sub_08062c0(g_16473a0, pRegion);
}

// @func 0x00805a40
void sub_0805a40(Unk_Region* pRegion)
{
    sub_08062c0(g_16473a0, pRegion);
}

// Adds a point / sphere to the running bounding sphere (the first one replaces it).
static inline void GrowSphere(Unk_Vec4* pSphere, bool* pFirst, const Unk_Vec4& s)
{
    if (*pFirst) {
        *pSphere = s;
        *pFirst = false;
    } else {
        sub_0c74340(pSphere, s);
    }
}

// @func 0x00805a60
// Login of a region into its level: stores the level, converts every polygon node's matrix
// into (inverse position, conj(rotation)) at +0x00, (position, rotation) at +0x20, and the node
// plane at +0x40, builds one bounding sphere of all shapes (heap, 16 bytes, shared by every
// shape), sets the level bits of the string-id tags 0xd47b3261 / 0xd766d29f (sub_08eb3d0 index)
// in the two bit sets at level +0x130 / +0x150, refreshes the control and logs the region into
// the tag table when flag 0x2 is set.
void sub_0805a60(Unk_Region* pRegion, Level* pLevel)
{
    pRegion->m_pLevel = pLevel;
    Unk_Vec4 sphere(_mm_setzero_ps());
    bool first = true;
    for (Unk_RegionShape* s = pRegion->m_pShapes; s != NULL; s = s->m_pNext) {
        U32 type = s->m_type;
        if (type == 1 || type == 2) {
            for (I64 i = 0; i < s->m_numNodes; ++i) {
                Unk_RegionShapeNode* n = &Unk_RegionNodes(s)[i];
                const __m128 zero = _mm_setzero_ps();
                Unk_Mat44 m;
                m.row[0] = Unk_Vec4(_mm_blend_ps(zero, n->m_pos.m, 7));
                m.row[1] = Unk_Vec4(_mm_blend_ps(zero, n->m_rot.m, 7));
                m.row[2] = Unk_Vec4(_mm_blend_ps(zero, n->m_matPos.m, 7));
                m.row[3] = Unk_Vec4(_mm_blend_ps(_mm_loadu_ps(kIdentityRot), n->m_matRot.m, 7));
                Unk_Vec4 rot;
                sub_0cd1060(&rot, m);
                n->m_matPos = m.row[3];
                n->m_matRot = rot;
                __m128 q = UnkQ_Conj(rot.m);
                __m128 pos = UnkQ_Rotate(q, _mm_sub_ps(_mm_setzero_ps(), m.row[3].m));
                n->m_pos = Unk_Vec4(pos);
                n->m_rot = Unk_Vec4(q);
                // Third column of the rotation matrix of q, and the plane distance.
                __m128 x = UnkV_Splat0(q), y = UnkV_Splat1(q), z = UnkV_Splat2(q), w = UnkV_Splat3(q);
                __m128 a = _mm_add_ps(_mm_mul_ps(x, z), _mm_mul_ps(w, y));
                __m128 b = _mm_sub_ps(_mm_mul_ps(y, z), _mm_mul_ps(w, x));
                __m128 sq = _mm_mul_ps(q, q);
                __m128 c = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(UnkV_Splat0(sq), UnkV_Splat1(sq)));
                __m128 axis = _mm_unpackhi_ps(_mm_unpackhi_ps(a, c), b);
                axis = _mm_add_ps(_mm_add_ps(axis, axis), _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
                __m128 d = _mm_sub_ps(_mm_setzero_ps(), UnkV_Dot3(pos, axis));
                n->m_plane = Unk_Vec4(_mm_blend_ps(axis, d, 8));
                for (int j = 0; j < 4; ++j) {
                    __m128 v = _mm_setr_ps(n->m_corners[j][0], n->m_corners[j][1], 0.0f, n->m_corners[j][1]);
                    __m128 pt = _mm_add_ps(n->m_pos.m, UnkQ_Rotate(n->m_rot.m, v));
                    GrowSphere(&sphere, &first, Unk_Vec4(_mm_blend_ps(pt, _mm_setzero_ps(), 8)));
                }
            }
        } else if (type == 0) {
            GrowSphere(&sphere, &first, s->m_center);
        } else if (type == 3) {
            float h = s->m_height;
            float r = h * 0.5f + s->m_radius;
            __m128 v = _mm_unpackhi_ps(_mm_setzero_ps(), _mm_mul_ps(_mm_set1_ps(h), _mm_set1_ps(0.5f)));
            __m128 c = _mm_add_ps(UnkQ_Rotate(s->m_rot.m, v), s->m_center.m);
            GrowSphere(&sphere, &first, Unk_Vec4(_mm_blend_ps(c, _mm_set1_ps(r), 8)));
        }
    }

    Unk_Vec4* pSphere = (Unk_Vec4*)sub_0c81090(0x10, 0x10);
    *pSphere = sphere;
    for (Unk_RegionShape* s = pRegion->m_pShapes; s != NULL; s = s->m_pNext)
        s->m_pSphere = pSphere;

    U64* bits130 = (U64*)((U8*)pLevel + 0x130);   // [V] two bit sets of the level (roles UNRESOLVED)
    U64* bits150 = (U64*)((U8*)pLevel + 0x150);
    StringId32 id;
    if (sub_0805ff0(pRegion, 0xd47b3261, &id) && id != 0) {
        U32 index = (U32)sub_08eb3d0(id);
        if (index != 0xffffffffu) {
            bits130[index >> 6] |= 1ull << (index & 63);
            bits150[index >> 6] |= 1ull << (index & 63);
        }
    }
    if (sub_0805ff0(pRegion, 0xd766d29f, &id) && id != 0) {
        U32 index = (U32)sub_08eb3d0(id);
        if (index != 0xffffffffu) {
            bits130[index >> 6] |= 1ull << (index & 63);
            bits150[index >> 6] |= 1ull << (index & 63);
        }
    }

    Unk_RegionControl* c = pRegion->m_pControl;
    if (c != NULL) {
        sub_0805200(c);
        if (c->m_type == 0xde420f16)
            pRegion->m_flags |= 0x10;
    }
    if (pRegion->m_flags & 2)
        LoginRegion(g_16473a0, pRegion);
}

// @func 0x00805ff0
// Tag as a string id: type 4 value, type 3 string hashed; false otherwise.
bool sub_0805ff0(Unk_Region* pRegion, U32 key, U32* pOut)
{
    const Unk_ParamEntry* e = sub_07a3700(key, pRegion->m_numTags, pRegion->m_pTags);
    if (e == NULL)
        return false;
    switch (e->m_type) {   // Q14: switch with case 3 first gives the original block order
    case 3:
        *pOut = StringToStringId(e->m_value.s, true);
        return true;
    case 4:
        *pOut = e->m_value.sid;
        return true;
    }
    return false;
}

// @func 0x00806050
void sub_0806050(Unk_Region* pRegion)
{
    LoginRegion(g_16473a0, pRegion);
}

// @func 0x00806070
// Allocates the empty tag table (allocator context 5).
void sub_0806070()
{
    Unk_AllocContext ctx = { 5 };
    Unk_RegionTagTable* t = (Unk_RegionTagTable*)sub_0c81190(sizeof(Unk_RegionTagTable), &ctx);
    t->m_numTableEntries = 0;
    t->m_numHandles = 0;
    g_16473a0 = t;
}

// @func 0x008060c0
// LoginRegion [N]: appends the region, turns each 0x2983e4c9 / 0xada5fcbf tag into a handle
// (target id, target slot or 0x400, own index) whose address replaces the tag value, and
// points every handle that targets this region at its new slot.
void LoginRegion(Unk_RegionTagTable* t, Unk_Region* pRegion)
{
    RECON_ASSERT(t->m_numTableEntries < 0x400, "m_numTableEntries < kMaxNumRegionTagTableEntries",
                 s_file, "LoginRegion", 0x1e2);
    t->m_regions[t->m_numTableEntries] = pRegion;
    t->m_numTableEntries++;
    for (I32 i = 0; i < pRegion->m_numTags; ++i) {
        Unk_ParamEntry* tag = &pRegion->m_pTags[i];
        if (tag->m_key == 0x2983e4c9 || tag->m_key == 0xada5fcbf) {
            RECON_ASSERT(t->m_numHandles < 0x400, "m_numHandles < kMaxNumRegionTagTableHandles",
                         s_file, "LoginRegion", 0x1ee);
            t->m_handles[t->m_numHandles].m_ref.m_regionId = tag->m_value.sid;
            t->m_handles[t->m_numHandles].m_ref.m_index = 0x400;
            for (U32 j = 0; j < t->m_numTableEntries; ++j)
                if (t->m_regions[j]->m_nameId == tag->m_value.sid)
                    t->m_handles[t->m_numHandles].m_ref.m_index = j;
            t->m_handles[t->m_numHandles].m_self = t->m_numHandles;
            *(Unk_RegionTagHandle**)&tag->m_value = &t->m_handles[t->m_numHandles];
            t->m_numHandles++;
        }
    }
    for (U32 k = 0; k < t->m_numHandles; ++k)
        if (t->m_handles[k].m_ref.m_regionId == pRegion->m_nameId)
            t->m_handles[k].m_ref.m_index = t->m_numTableEntries - 1;
}

// @func 0x008062c0
// Logout: the last region takes the removed slot (handles retargeted; the scan goes on at the
// next slot, so the moved region is not re-tested: original behaviour), then each of the
// region's handles is replaced by the last handle.  The tag of the region that owns the moved
// handle is not updated (original behaviour).
void sub_08062c0(Unk_RegionTagTable* t, Unk_Region* pRegion)
{
    for (U64 i = 0; i < t->m_numTableEntries; ++i) {   // Q14: 64-bit indices, as the original
        if (t->m_regions[i] == pRegion) {
            t->m_regions[i] = t->m_regions[t->m_numTableEntries - 1];
            for (U64 j = 0; j < t->m_numHandles; ++j)
                if (t->m_handles[j].m_ref.m_index == t->m_numTableEntries - 1)
                    t->m_handles[j].m_ref.m_index = i;
            t->m_numTableEntries--;
        }
    }
    for (I32 i = 0; i < pRegion->m_numTags; ++i) {
        Unk_ParamEntry* tag = &pRegion->m_pTags[i];
        if (tag->m_key == 0x2983e4c9 || tag->m_key == 0xada5fcbf) {
            U32 self = (*(Unk_RegionTagHandle**)&tag->m_value)->m_self;
            const Unk_RegionTagHandle& from = t->m_handles[t->m_numHandles - 1];
            Unk_RegionTagHandle& to = t->m_handles[self];
            to.m_ref.m_regionId = from.m_ref.m_regionId;
            memcpy(&to.m_ref.m_index, &from.m_ref.m_index, 8);   // m_index and m_self in one 8-byte copy [V 0x8063a1]
            to.m_self = self;
            t->m_numHandles--;
        }
    }
}

// @func 0x008063e0
// Region of a tag reference when its slot still holds the region with that id.
Unk_Region* sub_08063e0(Unk_RegionTagRef ref)
{
    const Unk_RegionTagTable* t = g_16473a0;
    if (ref.m_index < t->m_numTableEntries) {
        Unk_Region* r = t->m_regions[ref.m_index];
        return r->m_nameId == ref.m_regionId ? r : NULL;
    }
    return NULL;
}

// @func 0x00806410
const Unk_ParamEntry* sub_0806410(Unk_Region* pRegion, U32 key)
{
    return sub_07a3700(key, pRegion->m_numTags, pRegion->m_pTags);
}

// @func 0x00806430
// Has a 0x10a28888 tag whose value is `value`.
bool sub_0806430(Unk_Region* pRegion, U32 value)
{
    for (I64 i = 0; i < pRegion->m_numTags; ++i)
        if (pRegion->m_pTags[i].m_key == 0x10a28888 && pRegion->m_pTags[i].m_value.sid == value)
            return true;
    return false;
}

// @func 0x00806470
// Collects up to `max` tags with key `key`.
int sub_0806470(Unk_Region* pRegion, const Unk_ParamEntry** out, int max, uint32_t key)
{
    int n = 0;
    if (max <= 0)   // Q14: count checked before the loop and after each match, as the original
        return n;
    for (I32 i = 0; i < pRegion->m_numTags; ++i) {
        if (pRegion->m_pTags[i].m_key == key)
            out[n++] = &pRegion->m_pTags[i];
        if (n >= max)
            break;
    }
    return n;
}

// @func 0x008064d0
// Task condition: true (and flag 0x8 set) without a 0xe1a8c886 task tag; else when one
// 0x3da64e6a tag value passes sub_0835a10 for the task, or when there is no such tag and
// sub_08359e0 accepts the task.  Flag 0x8 is cleared first.
bool sub_08064d0(Unk_Region* pRegion)
{
    pRegion->m_flags &= ~8;
    const Unk_ParamEntry* task = sub_07a3700(0xe1a8c886, pRegion->m_numTags, pRegion->m_pTags);
    if (task != NULL) {
        I32 n = 0;
        for (I64 i = 0; i < pRegion->m_numTags; ++i) {
            if (pRegion->m_pTags[i].m_key == 0x3da64e6a) {
                if (sub_0835a10(g_164a780, task->m_value.sid, pRegion->m_pTags[i].m_value.sid))
                    goto active;
                ++n;
            }
        }
        if (n != 0)
            return false;
        if (!sub_08359e0(g_164a780, task->m_value.sid))
            return false;
    }
active:
    pRegion->m_flags |= 8;
    return true;
}

// @func 0x008065a0
// The same test as sub_08064d0 without touching the flag.
bool sub_08065a0(Unk_Region* pRegion)
{
    const Unk_ParamEntry* task = sub_07a3700(0xe1a8c886, pRegion->m_numTags, pRegion->m_pTags);
    if (task == NULL)
        return true;
    I32 n = 0;
    for (I64 i = 0; i < pRegion->m_numTags; ++i) {
        if (pRegion->m_pTags[i].m_key == 0x3da64e6a) {
            if (sub_0835a10(g_164a780, task->m_value.sid, pRegion->m_pTags[i].m_value.sid))
                return true;
            ++n;
        }
    }
    if (n != 0)
        return false;
    return sub_08359e0(g_164a780, task->m_value.sid);
}

// @func 0x00806660
// Has shapes and a 0xe601ddf1 or 0x12b1cfdb tag.
bool sub_0806660(Unk_Region* pRegion)
{
    if (pRegion->m_pShapes == NULL)
        return false;
    for (I64 i = 0; i < pRegion->m_numTags; ++i) {
        U32 key = pRegion->m_pTags[i].m_key;
        if (key == 0xe601ddf1 || key == 0x12b1cfdb)
            return true;
    }
    return false;
}

// A type-1 shape record seen as its node array (nodes start at +0x20, see Unk_RegionNodes).
struct Unk_RegionNodeShape
{
    Unk_RegionNodeShape* m_pNext;       // +0x00
    U8                   pad_08[8];
    U16                  m_type;        // +0x10
    U8                   pad_12[0xe];
    Unk_RegionShapeNode  m_nodes[1];    // +0x20
};

// @func 0x008066b0
// Two end nodes of a type-1 shape list: with tag 0x54dea28b nodes 5 and 4 of the first shape,
// else node 2 of the last shape and node 0 of the first; NULL for other regions.
void sub_08066b0(Unk_Region* pRegion, Unk_RegionShapeNode** pA, Unk_RegionShapeNode** pB)
{
    Unk_RegionNodeShape* s = (Unk_RegionNodeShape*)pRegion->m_pShapes;
    if (s != NULL && s->m_type == 1) {
        if (sub_07a3700(0x54dea28b, pRegion->m_numTags, pRegion->m_pTags) != NULL) {
            *pA = &s->m_nodes[5];
            *pB = &s->m_nodes[4];
        } else {
            *pB = &s->m_nodes[0];
            Unk_RegionNodeShape* last;
            do {
                last = s;
                s = s->m_pNext;
            } while (s != NULL);
            *pA = &last->m_nodes[2];
        }
        return;
    }
    *pA = NULL;
    *pB = NULL;
}

// @func 0x00806740
// Tag 0xbbb3b618 as a float, 0 by default.
float sub_0806740(Unk_Region* pRegion)
{
    float def = 0.0f;
    const Unk_ParamEntry* e = sub_07a3700(0xbbb3b618, pRegion->m_numTags, pRegion->m_pTags);
    if (e == NULL)
        return 0.0f;
    return *sub_07a3790(e, &def);
}

// @func 0x00806780
// Object of a 0xde420f16 control: the handle's process when it is a simple object whose +0x30
// is 0xde420f16, else the object found by m_id (handle refreshed), else NULL.
Process* sub_0806780(Unk_Region* pRegion)
{
    Unk_RegionControl* c = pRegion->m_pControl;
    if (c == NULL || c->m_type != 0xde420f16)
        return NULL;
    NdSimpleObject* pObj = sub_07ba100(Unk_ProcessFromHandle(*(const Unk_ProcessHandle*)&c->m_hProcess));   // handle form [V]
    if (pObj != NULL && pObj->field_30 == 0xde420f16)
        return pObj;
    pObj = sub_07ba100(sub_07eaa10(c->m_id));
    if (pObj == NULL || pObj->field_30 != 0xde420f16)
        return NULL;
    // Both handle words are read before either is stored (a handle copy).
    Unk_ProcessHandleRec* pRec = pObj->m_pHandle;
    U32 id = pObj->field_8c;
    c->m_hProcess = pRec;
    c->m_processId = id;
    return pObj;
}

// @func 0x00806870
// Average point of the shapes in region space: sphere centres, both capsule ends (centre and
// centre + rot * (0, height, 0)), the four corners of every polygon node.  The region frame is
// fetched again for every shape; shapes are skipped while it is unavailable.  Writes the
// average and returns true only when something was summed.
bool sub_0806870(Unk_Region* pRegion, Unk_Vec4* pOut)
{
    __m128 sum = _mm_setzero_ps();
    __m128 count = _mm_setzero_ps();
    for (Unk_RegionShape* s = pRegion->m_pShapes; s != NULL; s = s->m_pNext) {
        Locator loc;
        if (!sub_0807230(pRegion, &loc))
            continue;
        __m128 q = UnkQ_Conj(loc.m_rot.m);
        __m128 p0 = UnkQ_Rotate(q, _mm_sub_ps(_mm_setzero_ps(), loc.m_pos.m));
        U32 type = s->m_type;
        if (type == 1 || type == 2) {
            Unk_RegionShapeNode* n = Unk_RegionNodes(s);
            for (I64 i = 0; i < s->m_numNodes; ++i) {
                __m128 base = _mm_add_ps(p0, UnkQ_Rotate(q, n[i].m_pos.m));
                __m128 r = UnkQ_Mul(q, n[i].m_rot.m);
                for (int j = 0; j < 4; ++j) {
                    __m128 v = _mm_setr_ps(n[i].m_corners[j][0], n[i].m_corners[j][1], 0.0f,
                                           n[i].m_corners[j][1]);
                    sum = _mm_add_ps(sum, _mm_add_ps(base, UnkQ_Rotate(r, v)));
                }
                count = _mm_add_ps(count, _mm_set1_ps(1.0f));
                count = _mm_add_ps(count, _mm_set1_ps(1.0f));
                count = _mm_add_ps(count, _mm_set1_ps(1.0f));
                count = _mm_add_ps(count, _mm_set1_ps(1.0f));
            }
        } else if (type == 0) {
            sum = _mm_add_ps(sum, _mm_add_ps(p0, UnkQ_Rotate(q, s->m_center.m)));
            count = _mm_add_ps(count, _mm_set1_ps(1.0f));
        } else if (type == 3) {
            __m128 c = _mm_add_ps(p0, UnkQ_Rotate(q, s->m_center.m));
            __m128 r = UnkQ_Mul(q, s->m_rot.m);
            float h = s->m_height;
            __m128 a = _mm_add_ps(c, UnkQ_Rotate(r, _mm_setzero_ps()));
            __m128 b = _mm_add_ps(c, UnkQ_Rotate(r, _mm_setr_ps(0.0f, h, 0.0f, h)));
            sum = _mm_add_ps(b, _mm_add_ps(sum, a));
            count = _mm_add_ps(count, _mm_set1_ps(2.0f));
        }
    }
    bool ok = UnkV_AllTrue(_mm_cmplt_ps(_mm_setzero_ps(), count));
    if (ok)
        *pOut = Unk_Vec4(_mm_mul_ps(UnkV_RecipNR(count), sum));
    return ok;
}

// @func 0x00806ed0
// Empty (debug draw in other builds [I]).
void sub_0806ed0(Unk_Region* pRegion)
{
}

// @func 0x00806ee0
// Script by key (binary search, unsigned keys).
const Unk_ScriptLambda* sub_0806ee0(Unk_Region* pRegion, U32 key)
{
    I32 lo = 0;
    I32 hi = pRegion->m_numScripts - 1;
    while (lo <= hi) {
        I32 mid = (lo + hi) / 2;
        U32 k = pRegion->m_pScripts[mid].m_key;
        if (k < key)
            lo = mid + 1;
        else if (k > key)
            hi = mid - 1;
        else
            return pRegion->m_pScripts[mid].m_pLambda;
    }
    return NULL;
}

// @func 0x00806f50
// Eval [N assert function]: runs the script `key` (no arguments) with the depth counter of
// `scriptType` raised under the region-script lock.  The third argument is not read.
Unk_ScriptValue sub_0806f50(Unk_Region* pRegion, U32 key, U32 unused, U32 scriptType)
{
    Unk_ScriptValue result;
    result.m_u64 = 0;
    const Unk_ScriptLambda* pLambda = sub_0806ee0(pRegion, key);
    if (pLambda != NULL) {
        Unk_SpinLockAcquire(&s_regionScriptLock.m_word);
        RECON_ASSERT((I32)scriptType >= 0 && (I32)scriptType < 4,
                     "(I32)scriptType >= 0 && (I32)scriptType < Region::kScriptCount", s_file, "Eval", 0x527);
        RECON_ASSERT(s_regionScriptDepth[scriptType] >= 0, "s_regionScriptDepth[scriptType] >= 0",
                     s_file, "Eval", 0x528);
        s_regionScriptDepth[scriptType]++;
        Unk_SpinLockRelease(&s_regionScriptLock.m_word);
        result = EvalEx(pLambda, 0, NULL);
        Unk_SpinLockAcquire(&s_regionScriptLock.m_word);
        RECON_ASSERT(s_regionScriptDepth[scriptType] > 0, "s_regionScriptDepth[scriptType] > 0",
                     s_file, "Eval", 0x530);
        s_regionScriptDepth[scriptType]--;
        Unk_SpinLockRelease(&s_regionScriptLock.m_word);
    }
    return result;
}

// @func 0x00807170
// Eval with scriptType; the unread third argument register still holds scriptType
// (`mov ecx, edx; jmp`).  UNRESOLVED: what the original passed there.
Unk_ScriptValue sub_0807170(Unk_Region* pRegion, U32 key, U32 scriptType)
{
    return sub_0806f50(pRegion, key, scriptType, scriptType);
}

// @func 0x00807180
// InRegionScript [N]: a script of that type is being evaluated.
bool InRegionScript(U32 scriptType)
{
    RECON_ASSERT((I32)scriptType >= 0 && (I32)scriptType < 4,
                 "(I32)scriptType >= 0 && (I32)scriptType < Region::kScriptCount", s_file,
                 "InRegionScript", 0x53f);
    Unk_SpinLockAcquire(&s_regionScriptLock.m_word);
    bool r = s_regionScriptDepth[scriptType] > 0;
    Unk_SpinLockRelease(&s_regionScriptLock.m_word);
    return r;
}

// @func 0x00807230
// World -> region transform (the inverse of the region frame).  The frame is the parent
// spawner's process attach point (tag 0x990eb6f7), or the spawner's locator when it has no
// process (returns false), or the level's moving frame / origin without a spawner.
bool sub_0807230(Unk_Region* pRegion, Locator* pOut)
{
    Locator loc;
    if (pRegion->m_pSpawner != NULL) {
        Process* pProcess = sub_0796840(pRegion->m_pSpawner);
        if (pProcess == NULL) {
            loc = sub_0796a00(pRegion->m_pSpawner);
            InvertInto(pOut, loc);
            return false;
        }
        loc = sub_07e5850((Unk_AttachObj*)pProcess, sub_0807430(pRegion));
    } else {
        const Level* pLevel = pRegion->m_pLevel;
        const Unk_LevelFrame* f = pLevel->field_1b0;
        if (f == NULL) {
            loc.m_rot = Unk_Vec4(_mm_loadu_ps(kIdentityRot));
            loc.m_pos = pLevel->m_origin;
        } else {
            Unk_c6acc0_out info;
            bool ok = sub_0c6acc0(&info);
            loc = (ok && info.field_38 < 0) ? f->m_locB0 : f->m_loc90;
        }
    }
    InvertInto(pOut, loc);
    return true;
}

// @func 0x00807430
// Tag 0x990eb6f7 (attach point) as a string id, 0 when absent.
U32 sub_0807430(Unk_Region* pRegion)
{
    StringId32 id;
    const Unk_ParamEntry* e = sub_07a3700(0x990eb6f7, pRegion->m_numTags, pRegion->m_pTags);
    if (e == NULL)
        return 0;
    switch (e->m_type) {   // Q14: switch with case 3 first gives the original block order
    case 3:
        return StringToStringId(e->m_value.s, true);
    case 4:
        return e->m_value.sid;
    }
    (void)id;
    return 0;
}

// @func 0x00807480
// The shared bounding sphere (via the first shape).
Unk_Vec4 sub_0807480(Unk_Region* pRegion)
{
    return *pRegion->m_pShapes->m_pSphere;
}

// @func 0x00807b90
// Point inside the region (TU 833 sub_08047b0 in region space).  The region frame is skipped
// with `noLocator`; without a frame the test fails unless `allowNoLocator`.  With neither
// pFlag nor pOut the region must be enabled (flag 0x1 clear) and pass its task condition
// before the test, else after it.  pOut is moved back to world space.
bool sub_0807b90(Unk_Region* pRegion, const Unk_Vec4* pPos, bool* pFlag, bool noLocator,
                 bool allowNoLocator, Unk_Vec4* pOut, float radius)
{
    Locator loc(_mm_setzero_ps(), _mm_loadu_ps(kIdentityRot));
    if (!noLocator && !sub_0807230(pRegion, &loc) && !allowNoLocator)
        return false;
    bool active = false;
    if (pFlag == NULL && pOut == NULL) {
        if (pRegion->m_flags & 1)
            return false;
        if (!sub_08064d0(pRegion))
            return false;
        active = true;
    }
    Unk_Vec4 local(_mm_add_ps(loc.m_pos.m, UnkQ_Rotate(loc.m_rot.m, pPos->m)));
    bool inside = sub_08047b0(pRegion, &local, pFlag, pOut, radius);
    if (pOut != NULL)
        *pOut = Unk_Vec4(UnkQ_InvRotate(loc.m_rot.m, _mm_sub_ps(pOut->m, loc.m_pos.m)));
    if (!active)
        active = !(pRegion->m_flags & 1) && sub_08064d0(pRegion);
    return inside && active;
}

// Point (px, py) on the inner side of the edge (x0, y0) -> (x1, y1) by at least tol times
// the edge length (the test fails only when len * tol > cross, so NaN passes).
static inline bool EdgeOk(float px, float py, float x0, float y0, float x1, float y1, float tol)
{
    float dx = x1 - x0;
    float dy = y1 - y0;
    float cross = dx * (py - y0) - (px - x0) * dy;
    float len = sqrtf(dx * dx + dy * dy);
    return !(len * tol > cross);
}

// @func 0x00807d70
// Segment A -> B (world) through the type-2 polygon nodes of an enabled region whose task
// condition holds: per node both ends go into the node frame (m_matPos + m_matRot * p); when
// z crosses `tol` (A above and B not: 2; A not above and B above: 1) the crossing point
// (interpolated to z = 0) must lie inside the four corner edges.  Returns the OR of the
// directions found; 0 without a region frame.
U32 sub_0807d70(Unk_Region* pRegion, const Unk_Vec4* pA, const Unk_Vec4* pB, float tol)
{
    U32 result = 0;
    if (pRegion->m_flags & 1)
        return 0;
    if (!sub_08064d0(pRegion))
        return 0;
    Locator loc(_mm_setzero_ps(), _mm_loadu_ps(kIdentityRot));
    if (!sub_0807230(pRegion, &loc))
        return 0;
    Unk_RegionShape* s = pRegion->m_pShapes;
    if (s == NULL)
        return 0;
    __m128 a = _mm_add_ps(loc.m_pos.m, UnkQ_Rotate(loc.m_rot.m, pA->m));
    __m128 b = _mm_add_ps(loc.m_pos.m, UnkQ_Rotate(loc.m_rot.m, pB->m));
    for (; s != NULL; s = s->m_pNext) {
        if (s->m_type != 2)
            continue;
        Unk_RegionShapeNode* n = Unk_RegionNodes(s);
        for (I64 i = 0; i < s->m_numNodes; ++i) {
            __m128 la = _mm_add_ps(n[i].m_matPos.m, UnkQ_Rotate(n[i].m_matRot.m, a));
            __m128 lb = _mm_add_ps(n[i].m_matPos.m, UnkQ_Rotate(n[i].m_matRot.m, b));
            float za = la[2];
            float zb = lb[2];
            U32 dir;
            if (za > tol && tol >= zb)
                dir = 2;
            else if (tol >= za && zb > tol)
                dir = 1;
            else
                continue;
            __m128 dz = UnkV_Splat2(_mm_sub_ps(la, lb));
            __m128 rv = _mm_rcp_ps(dz);
            float r = rv[0];
            float inv = r + r * (0.0f - (_mm_mul_ps(dz, rv)[0] + -1.0f));
            float t = za * inv;
            float u = 1.0f - t;
            float py = lb[1] * t + la[1] * u;
            float px = lb[0] * t + la[0] * u;
            const float (*c)[2] = n[i].m_corners;
            U32 hit = 0;
            if (EdgeOk(px, py, c[3][0], c[3][1], c[0][0], c[0][1], tol) &&
                EdgeOk(px, py, c[0][0], c[0][1], c[1][0], c[1][1], tol) &&
                EdgeOk(px, py, c[1][0], c[1][1], c[2][0], c[2][1], tol) &&
                EdgeOk(px, py, c[2][0], c[2][1], c[3][0], c[3][1], tol))
                hit = dir;
            result |= hit;
        }
    }
    return result;
}

// @func 0x008081c0
// Tag as a string (type 3); pOut may be NULL.
bool sub_08081c0(Unk_Region* pRegion, U32 key, const char** pOut)
{
    const Unk_ParamEntry* e = sub_07a3700(key, pRegion->m_numTags, pRegion->m_pTags);
    if (e == NULL)
        return false;
    if (e->m_type != 3)
        return false;
    if (pOut != NULL)
        *pOut = e->m_value.s;
    return true;
}

// @func 0x00808210
// Tag as a float (type 2).
bool sub_0808210(Unk_Region* pRegion, U32 key, float* pOut)
{
    const Unk_ParamEntry* e = sub_07a3700(key, pRegion->m_numTags, pRegion->m_pTags);
    if (e == NULL)
        return false;
    if (e->m_type != 2)
        return false;
    *pOut = e->m_value.f;
    return true;
}

// @func 0x00808250
// Tag as an int (type 1).
bool sub_0808250(Unk_Region* pRegion, U32 key, int32_t* pOut)
{
    const Unk_ParamEntry* e = sub_07a3700(key, pRegion->m_numTags, pRegion->m_pTags);
    if (e == NULL)
        return false;
    if (e->m_type != 1)
        return false;
    *pOut = e->m_value.i;
    return true;
}

// @func 0x00808290
// Level handle set (an inline header function emitted here).
void sub_0808290(Unk_LevelHandle* h, Level* pLevel)
{
    if (pLevel != NULL) {
        h->m_pLevel = pLevel;
        h->m_id = pLevel->m_uniqueId;
    } else {
        h->m_pLevel = NULL;
        h->m_id = 0;
    }
}

// @func 0x008082b0
// Level handle get: the level while its unique id still matches.
Level* sub_08082b0(const Unk_LevelHandle* h)
{
    Level* pLevel = h->m_pLevel;
    if (pLevel == NULL || h->m_id == 0)
        return NULL;
    return h->m_id == pLevel->m_uniqueId ? pLevel : NULL;
}

// @func 0x008082d0
// Sets the name and looks the region up (level manager), caching its level handle.
void Unk_RegionHandle::sub_08082d0(int32_t nameId)
{
    m_nameId = nameId;
    m_pRegion = NULL;
    m_pLevel = NULL;
    m_levelId = 0;
    if (nameId != 0) {
        m_pRegion = (Unk_Region*)sub_07a0120(Unk_GetLevelMgr(), nameId);
        if (m_pRegion != NULL) {
            Level* pLevel = m_pRegion->m_pLevel;
            Level* pCached = NULL;
            uint32_t levelId = 0;
            if (pLevel != NULL) {
                levelId = pLevel->m_uniqueId;
                pCached = pLevel;
            }
            m_pLevel = pCached;
            m_levelId = levelId;
        }
    }
}

// @func 0x00808340
// GetTarget [N zone.cpp assert text]: the cached region while its level is alive, else looked
// up again by name (cache refreshed).
Unk_Region* Unk_RegionHandle::sub_0808340() const
{
    if (m_nameId == 0)
        return NULL;
    if (m_pRegion != NULL && m_pLevel != NULL && m_levelId != 0 && m_levelId == m_pLevel->m_uniqueId)
        return m_pRegion;
    m_pRegion = (Unk_Region*)sub_07a0120(Unk_GetLevelMgr(), m_nameId);
    Level* pLevel = NULL;
    U32 id = 0;
    if (m_pRegion != NULL && m_pRegion->m_pLevel != NULL) {
        id = m_pRegion->m_pLevel->m_uniqueId;
        pLevel = m_pRegion->m_pLevel;
    }
    m_pLevel = pLevel;
    m_levelId = id;
    return m_pRegion;
}

// @func 0x008083c0 sym=_GLOBAL__sub_I_region.cpp
// Static initialiser: the region-script lock (free word, +0x10 cleared).
static struct Unk_Init834
{
    Unk_Init834()
    {
        __sync_lock_test_and_set(&s_regionScriptLock.m_word, (int64_t)0);
        s_regionScriptLock.field_10 = 0;
    }
} s_init834;


#include "unk/feature.h"
static bool crossesFace834(Unk_RegionShapeNode& face,__m128 a,__m128 b) {
    auto u=UnkQ_Rotate(face.m_matRot.m,a)+face.m_matPos.m;
    auto v=UnkQ_Rotate(face.m_matRot.m,b)+face.m_matPos.m;
    if (u[2]*v[2]>0) return false;
    auto delta=v-u;
    auto pt=u+delta*_mm_set1_ps(-u[2]/delta[2]);
    RECON_ASSERT(fabsf(pt[2])<0.1f,"Abs(pIntersect.Z()) < 0.1f",
                 "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/region/region.cpp",
                 "DoesSegmentIntersect",0x5c8);
    for (int i=0;i<4;++i) {
        auto p=face.m_corners[i],q=face.m_corners[(i+1)&3];
        if ((pt[0]-p[0])*(q[1]-p[1])-(pt[1]-p[1])*(q[0]-p[0])>0) return false;
    }
    return true;
}
static float sphereDistance834(__m128 center,const Unk_FeatureSeg& segment) {
    Unk_Vec3 c={center[0],center[1],center[2]};
    Unk_FeatureSeg point={c,c};
    Unk_SegSegResult result;
    sub_08dc430(&result,&point,&segment);
    return result.m_dist;
}

// @func 0x008074a0
bool DoesSegmentIntersect(Unk_Region* region,const Unk_Vec4* start,const Unk_Vec4* end,
                                  bool allowNoLocator) {
    Locator loc(_mm_setzero_ps(),_mm_set_ps(1,0,0,0));
    if (!sub_0807230(region,&loc) && !allowNoLocator) return false;
    auto a=UnkQ_Rotate(loc.m_rot.m,start->m)+loc.m_pos.m;
    auto b=UnkQ_Rotate(loc.m_rot.m,end->m)+loc.m_pos.m;
    Unk_FeatureSeg segment={{a[0],a[1],a[2]},{b[0],b[1],b[2]}};
    auto sphere=region->m_pShapes->m_pSphere->m;
    // Both stack segments receive the same endpoints before the call at 0x807653.
    Unk_SegSegResult check;
    sub_08dc430(&check,&segment,&segment);
    if (check.m_dist>sphere[3]) return false;
    bool hit=false;
    for (auto s=region->m_pShapes;s && !hit;s=s->m_pNext) {
        if (s->m_type==0) hit=sphereDistance834(s->m_center.m,segment)<s->m_center.m[3];
        else if (s->m_type==1) {
            auto nodes=Unk_RegionNodes(s);
            float ma=-FLT_MAX,mb=-FLT_MAX;
            for (int j=0;j<s->m_numNodes;++j) {
                auto p=nodes[j].m_plane.m;
                float da=p[0]*a[0]+p[1]*a[1]+p[2]*a[2]+p[3];
                float db=p[0]*b[0]+p[1]*b[1]+p[2]*b[2]+p[3];
                if (da>ma) ma=da;
                if (db>mb) mb=db;
            }
            hit=ma<0 || mb<0;
            for (int j=0;j<s->m_numNodes && !hit;++j) hit=crossesFace834(nodes[j],a,b);
        } else if (s->m_type==3) {
            RECON_ASSERT(false,"false && \"This isn't implemented.  Talk to a programmer!\"",
                         "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/region/region.cpp",
                         "DoesSegmentIntersect",0x5ed);
        }
    }
    return hit && !(region->m_flags&1) && sub_08064d0(region);
}
