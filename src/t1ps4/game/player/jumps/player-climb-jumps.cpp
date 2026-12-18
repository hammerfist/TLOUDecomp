// t1ps4/src/game/player/jumps/player-climb-jumps.cpp (TU 565, 0x57f1f0..0x58043b, 18 functions).
// Reconstruction by o55-gply-6.  Path from the assert __FILE__ string in GetEdgeData.
//
// One jump description, "AutoClimbToLadder" (placeholder class Unk_14bfa98, named after its
// vtable; 0x110 bytes, jump kind 0x16), derived from the jump interface Unk_PlayerJump
// (unk/player-jumps.h).  Its factory 0x57f9a0 creates the singleton g_15f77f8 and is registered
// with the jump table by the static initialiser 0x580410.  Members: the edge to climb to (+0x20,
// a feature edge reference), and two bound frames (+0x50 the edge frame, +0xb0 its copy used as
// the target of the "ledge-ladder" move action).
//
// Vtable 0x14bfa98 (43 slots, address point +0x10): D1 0x57fa30, D0 0x57fa40, 0x57fa50, 0x57fa60,
// 0x57fad0, 0x57ef10 (base), 0x57fae0, 0x57ef20 (base), 0x580160, 0x5802a0, 0x5802b0, 0x57ef70
// (base), 0x5802c0, 0x5802d0, GetEdgeData 0x5802e0, then base slots 0x57ef80.. (TU 564).
// 0x57fa50 (22 vtables), 0x5802b0 (15) and 0x5802c0 (6) are shared with other jump vtables:
// inline virtuals of a common class whose copies were kept in this TU (class UNRESOLVED; they are
// written here as overrides).
//
// Also in the TU: two free functions used by other jump TUs and player.cpp (sub_057f1f0, an
// edge / circle test, and sub_057f610, whose debug drawing was compiled out), and the get/set
// pair of the static id g_15f7840.
//
// Names with evidence: GetEdgeData (assert function name).  The jump name string
// "AutoClimbToLadder" is data, not a class name.  Class, member and other function names are
// placeholders.
#include <stddef.h>
#include <stdint.h>
#include <float.h>
#include <math.h>

#include "unk/assert.h"
#include "unk/simd-vec.h"
#include "unk/process.h"          // Process, Unk_ProcessFromHandle
#include "unk/game-object.h"      // Character, sub_07dcc00
#include "unk/bound-frame.h"      // BoundFrame, Locator
#include "unk/feature.h"          // Unk_FeatureEdgeRef
#include "unk/anim-layer.h"       // anim layers, Unk_AnimOverlays
#include "unk/ndphys.h"           // _SimpleProbe, sub_0923d00, Unk_ProbeFilter28
#include "unk/spline.h"           // g_1643670, sub_07827b0, sub_0787b80, sub_0786e20, sub_0786340
#include "unk/game-ai.h"          // sub_049e590
#include "unk/gamelib-player.h"   // Unk_14b9260, Unk_14b9008, Unk_14b8d98, sub_07be3d0
#include "unk/game-player.h"      // g_15f5110, sub_04b0050, sub_04a5ad0
#include "unk/player-jumps.h"

void* operator new(size_t size);
inline void* operator new(size_t, void* p) noexcept { return p; }

#define PLAYER_CLIMB_JUMPS_FILE \
    "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/jumps/player-climb-jumps.cpp"

#define UNK_VCALL(R, obj, off, ...) \
    ((R(*)(void*, ##__VA_ARGS__))((*(void***)(obj))[(off) / 8]))
#define UNK_AT(T, p, off) (*(T*)((U8*)(p) + (off)))

static const float kDegToRad = 0.0174532924f;

// Z axis of a rotation quaternion (same sequence as push-object-taps.cpp's local copy).
static inline __m128 Unk_QuatAxisZ(__m128 q)
{
    __m128 x = UnkV_Splat0(q), y = UnkV_Splat1(q), z = UnkV_Splat2(q), w = UnkV_Splat3(q);
    __m128 sq = _mm_mul_ps(q, q);
    __m128 a = _mm_add_ps(_mm_mul_ps(x, z), _mm_mul_ps(w, y));
    __m128 c = _mm_sub_ps(_mm_mul_ps(y, z), _mm_mul_ps(w, x));
    __m128 n = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(UnkV_Splat0(sq), UnkV_Splat1(sq)));
    __m128 v = _mm_unpackhi_ps(_mm_unpackhi_ps(a, n), c);
    v = _mm_add_ps(v, v);
    return _mm_add_ps(v, _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
}

// Distance between two points (x * rsqrt(x), 0 below FLT_MIN), splatted.
static inline __m128 Unk_Dist(__m128 a, __m128 b)
{
    __m128 d = _mm_sub_ps(b, a);
    // Q14: swapped-pair add order of the dot product.
    return UnkV_SafeSqrt(UnkV_Dot3P(d, d));
}

// Rotation about +Y by `angle` radians: only the half-angle sine and cosine survive in the image
// (the quaternion itself feeds nothing).  INFERRED shape.
static inline void Unk_QuatRotY(float angle)
{
    float s = sinf(angle * 0.5f);
    float c = cosf(angle * 0.5f);
    (void)s;
    (void)c;
}

// Result block of the probe in vf_30 (0x54+ bytes on the stack [V 0x57fd34..0x57fd5b]): the
// probe writes the hit's process handle at +0x40/+0x48 [V 0x57fe53].  File-local view.
struct Unk_ClimbProbeOut
{
    Unk_Vec4              field_00;   // +0x00 [V] 0
    Unk_Vec4              field_10;   // +0x10
    U64                   field_20;   // +0x20 [V] 0
    float                 field_28;   // +0x28 [V] -1
    U32                   field_2c;
    union {
        U32 field_30[7];              // +0x30..+0x4b [V] 0 (cleared as one block)
        struct {
            U32                   pad_30[4];
            Unk_ProcessHandleRec* m_hRec;   // +0x40 [V] hit process handle
            U32                   m_hPid;   // +0x48 [V]
        };
    };
    U32                   field_4c;
    U32                   field_50;   // +0x50 [V] 0
    U32                   pad_54[3];
};

class Unk_14bfa98 : public Unk_PlayerJump
{
public:
    Unk_14bfa98() : Unk_PlayerJump(0x16, "AutoClimbToLadder"), m_edge(NULL, NULL) {}
    virtual ~Unk_14bfa98();

    virtual void     vf_10(intptr_t delta, uintptr_t lo, uintptr_t hi);
    virtual void     vf_18(Unk_JumpController* pCtrl);
    virtual void     vf_20(Unk_JumpController* pCtrl);
    virtual bool     vf_30(Unk_JumpController* pCtrl, const Unk_Vec4& pos, Unk_Vec4* pDir, void** ppEdges,
                           float stick);
    virtual void     vf_40(Unk_JumpController* pCtrl);
    virtual bool     vf_48();
    virtual bool     vf_50();
    virtual bool     vf_60();
    virtual int32_t  vf_68();
    virtual void     GetEdgeData(Unk_FeatureEdgeRef& edge, Locator& edgeLocator);

    Unk_FeatureEdgeRef m_edge;        // +0x20 [V] edge found by sub_0496b10
    U8                 pad_38[0x18];  // UNRESOLVED: not touched by this TU
    BoundFrame         m_frame50;     // +0x50 [V] frame on the edge
    BoundFrame         m_frameB0;     // +0xb0 [V] copy of m_frame50 (target of the move action)
};                                    // sizeof 0x110 [V 0x57f9a6]

Unk_PlayerJump* g_15f77f8;
Unk_Vec4        g_15f7810;
static U32      g_15f7840;

// @func 0x0057f1f0
// Intersection of the edge (XZ plane: the edge vector and the offset to its first vertex lose
// y) with the circle of `radius` around pCenter.  Without a root in [0, 1] (or with a degenerate
// edge) returns false.  The first root is used, unless it lies behind pDir and the second one is
// also on the edge; the point is written to *pOut.  Then true when the XZ direction from pCenter
// to the point is within maxAngleDeg of pDir and points into the wall (more than 0.5 against the
// edge's wall normal).  Roles [I].
bool sub_057f1f0(const Unk_FeatureEdgeRef* pEdge, const Unk_Vec4* pCenter, const Unk_Vec4* pDir,
                 Unk_Vec4* pOut, float radius, float maxAngleDeg)
{
    const Unk_Vec4 v0 = pEdge->GetVert0();
    const __m128 rel = _mm_sub_ps(v0.m, pCenter->m);
    Unk_Vec4 edge = pEdge->sub_06eb310();
    edge.m = _mm_blend_ps(_mm_setzero_ps(), edge.m, 0xd);
    const __m128 a = UnkV_Dot3(edge.m, edge.m);
    if (UnkV_AllTrue(_mm_cmplt_ps(UnkV_SafeSqrt(a), _mm_set1_ps(0.01f))))
        return false;

    const __m128 relXZ = _mm_blend_ps(_mm_setzero_ps(), rel, 0xd);
    const __m128 a4 = _mm_mul_ps(a, _mm_set1_ps(4.0f));
    const __m128 c = _mm_sub_ps(UnkV_Dot3(relXZ, relXZ), _mm_set1_ps(radius * radius));
    __m128 b = UnkV_Dot3(relXZ, edge.m);
    b = _mm_add_ps(b, b);
    const __m128 disc = _mm_sub_ps(_mm_mul_ps(b, b), _mm_mul_ps(c, a4));
    if (UnkV_AllTrue(_mm_cmplt_ps(disc, _mm_setzero_ps())))
        return false;

    const __m128 sq = UnkV_SafeSqrt(disc);
    const __m128 negB = _mm_sub_ps(_mm_setzero_ps(), b);
    const __m128 inv = UnkV_RecipNR(_mm_add_ps(a, a));
    const __m128 t1 = _mm_mul_ps(inv, _mm_sub_ps(negB, sq));
    const __m128 t2 = _mm_mul_ps(inv, _mm_add_ps(negB, sq));
    const __m128 one = _mm_set1_ps(1.0f);
    const __m128 zero = _mm_setzero_ps();

    const bool t1Out = UnkV_AllTrue(_mm_cmplt_ps(t1, zero)) || UnkV_AllTrue(_mm_cmplt_ps(one, t1));
    if (t1Out && (UnkV_AllTrue(_mm_cmplt_ps(t2, zero)) || UnkV_AllTrue(_mm_cmplt_ps(one, t2))))
        return false;

    __m128 hit;
    if (UnkV_AllTrue(_mm_cmplt_ps(t1, zero)) || UnkV_AllTrue(_mm_cmplt_ps(one, t1))) {
        hit = _mm_add_ps(_mm_mul_ps(t2, edge.m), v0.m);
        pOut->m = hit;
    } else {
        hit = _mm_add_ps(v0.m, _mm_mul_ps(t1, edge.m));
        pOut->m = hit;
        if (UnkV_AllTrue(_mm_cmplt_ps(UnkV_Dot3(_mm_sub_ps(hit, pCenter->m), pDir->m), zero)) &&
            UnkV_AllTrue(_mm_cmple_ps(zero, t2)) && UnkV_AllTrue(_mm_cmple_ps(t2, one))) {
            hit = _mm_add_ps(v0.m, _mm_mul_ps(t2, edge.m));
            pOut->m = hit;
        }
    }

    const __m128 toHit = _mm_blend_ps(_mm_sub_ps(hit, pCenter->m), _mm_setzero_ps(), 2);
    const __m128 toHitDir = _mm_mul_ps(toHit, UnkV_RsqrtNR(UnkV_Dot3(toHit, toHit)));
    const float cosAngle = _mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(pDir->m, toHitDir)));
    if (cosAngle >= cosf(maxAngleDeg * kDegToRad)) {
        const Unk_Vec4 wall = pEdge->GetWallNormal(Unk_Vec4(_mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f)));
        const __m128 into = UnkV_Dot3(_mm_sub_ps(_mm_setzero_ps(), wall.m), toHit);
        return UnkV_AllTrue(_mm_cmplt_ps(_mm_set1_ps(0.5f), into));
    }
    return false;
}

// @func 0x0057f5f0
U32 sub_057f5f0()
{
    return g_15f7840;
}

// @func 0x0057f600
void sub_057f600(U32 id)
{
    g_15f7840 = id;
}

// @func 0x0057f610
// What is left of a debug display of the player's jump cone [I]: the move-stick direction
// (normalised; fallback the player's forward axis, the z axis of its rotation), the half-angle
// rotations of a fan of nine directions from -g_15202f0 to +g_15202f0 degrees, and one locator
// query per direction.  The values feed nothing in the image (the drawing calls are compiled
// out); only the calls with side effects (sinf / cosf via _FSin, GetLocatorWs) remain.  The
// shape of the two loops is INFERRED from the call order.
void sub_057f610(Character* pPlayer)
{
    Unk_Vec4 stick = sub_07be3d0(&UNK_AT(Unk_PlayerJoypad, pPlayer, 0x1cb0), 0);
    BoundFrame* pFrame = &pPlayer->m_boundFrame;
    const __m128 fwd = Unk_QuatAxisZ(pFrame->GetLocatorWs().m_rot.m);
    stick.m = UnkV_NormalizeOr(stick.m, UnkV_Dot3(stick.m, stick.m), fwd);

    const float halfAngle = g_15202f0;
    const float step = halfAngle * 0.125f * 2.0f * kDegToRad;
    Unk_QuatRotY(-(halfAngle * kDegToRad));
    for (int i = 0; i <= 8; i++)
        Unk_QuatRotY((float)i * step);
    for (int i = 0; i <= 8; i++)
        pFrame->GetLocatorWs();
}

// @func 0x0057f9a0 sym=_ZL19Unk_14bfa98_Factoryv
static Unk_PlayerJump* Unk_14bfa98_Factory()
{
    Unk_14bfa98* pJump = new Unk_14bfa98;
    g_15f77f8 = pJump;
    return pJump;
}

// @func 0x0057fa30 sym=_ZN11Unk_14bfa98D1Ev
Unk_14bfa98::~Unk_14bfa98()
{
}

// @func 0x0057fa40 sym=_ZN11Unk_14bfa98D0Ev

// @func 0x0057fa50
// Relocate: nothing to do (shared by 22 jump vtables).
void Unk_14bfa98::vf_10(intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    (void)delta;
    (void)lo;
    (void)hi;
}

// @func 0x0057fa60
// Once the base layer's state 0x7220b882 (the ladder animation started by vf_40) has reached
// phase 0.3, calls the controller's slot +0xb0 with 1.  Roles [I].
void Unk_14bfa98::vf_18(Unk_JumpController* pCtrl)
{
    Unk_AnimStateLayer* pLayer = sub_09fad80(sub_07dcc00(pCtrl->m_pOwner));
    if (sub_09cd890(pLayer) == 0x7220b882 && sub_09fbd50(pLayer)->sub_09e2e50() >= 0.3f)
        UNK_VCALL(void, pCtrl, 0xb0, bool)(pCtrl, true);
}

// @func 0x0057fad0
// Clears bit 0x20 of the player's flags +0x1400 (set by vf_40).
void Unk_14bfa98::vf_20(Unk_JumpController* pCtrl)
{
    UNK_AT(U16, pCtrl->m_pOwner, 0x1400) &= ~0x20;
}

// @func 0x0057fae0
// Can the jump start: stick magnitude at least 0.01; target locator ahead of pos along the
// stick direction (XZ, normalised; written to *pDir) must find an edge (sub_0496b10, which
// fills m_edge and m_frame50); the edge frame is rotated to the grab quaternion of the current
// grab mode (g_15f5110 +0x110); a probe from 0.5 above the player to the edge must not hit
// another object than the edge's owner; and no spline of type 0x57b63d18 within 3 m may be
// nearer (XZ) to the player than the edge.  Roles [I].
bool Unk_14bfa98::vf_30(Unk_JumpController* pCtrl, const Unk_Vec4& pos, Unk_Vec4* pDir, void** ppEdges,
                        float stick)
{
    *pDir = sub_07be3d0(&UNK_AT(Unk_PlayerJoypad, pCtrl->m_pOwner, 0x1cb0), 0);
    if (stick < 0.01f)
        return false;

    const __m128 dirXZ = _mm_blend_ps(pDir->m, _mm_setzero_ps(), 2);
    pDir->m = UnkV_NormalizeOr(dirXZ, UnkV_Dot3(dirXZ, dirXZ), _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));

    const float scale = pCtrl->m_pOwner->vf_1a0();
    const float height = sub_04a5ad0(sub_049e590(pCtrl->m_pOwner), false);
    // INFERRED: w of the offset as compiled (the constructor leaves it free; clang fills it with y).
    const __m128 up = _mm_setr_ps(0.0f, scale * height, 0.0f, scale * height);
    const __m128 target = _mm_add_ps(_mm_mul_ps(_mm_set1_ps(scale), _mm_mul_ps(pDir->m, _mm_set1_ps(0.6f))),
                                     _mm_add_ps(up, pos.m));
    const Unk_Vec4 rot = sub_0c6e230(*pDir, Unk_Vec4(_mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f)), true);
    const Locator loc(target, rot.m);
    if (!sub_0496b10(*ppEdges, loc, &m_frame50, &m_edge, 0.4f, 45.0f))
        return false;

    const int32_t grabMode = UNK_AT(int32_t, g_15f5110, 0x110);
    const Unk_Vec4 grabRot = grabMode == 2 ? m_edge.GetGrabQuaternionSpiderMode()
                           : grabMode == 1 ? m_edge.sub_06ebae0()
                                           : m_edge.sub_06ec2c0();
    m_frame50.sub_0a7c0a0(grabRot);
    m_frameB0 = m_frame50;

    Unk_ClimbProbeOut out;
    out.field_00.m = _mm_setzero_ps();
    out.field_20 = 0;
    out.field_28 = -1.0f;
    for (int i = 0; i < 7; i++)
        out.field_30[i] = 0;
    out.field_50 = 0;
    Unk_Vec4 start(_mm_add_ps(pCtrl->m_pOwner->m_boundFrame.GetLocatorWs().m_pos.m,
                              _mm_setr_ps(0.0f, 0.5f, 0.0f, 0.5f)));
    const __m128 edgePos = m_frame50.GetLocatorWs().m_pos.m;
    sub_0923d00("", 0, "");
    Unk_ProbeFilter28 filter;
    filter.m_layers = 0x1000d8;
    filter.field_08 = 0;
    filter.field_10 = NULL;
    filter.field_18 = 0;
    filter.field_20 = 0;
    Unk_Vec4 probeDir(_mm_sub_ps(edgePos, start.m));
    if (_SimpleProbe(&start, &probeDir, &out, &filter, 0.1f, false, 0, 0.0f) >= 0.0f &&
        Unk_ProcessFromHandle(out.m_hRec, out.m_hPid) != NULL) {
        if (Unk_ProcessFromHandle(out.m_hRec, out.m_hPid) != m_edge.sub_06ecd70())
            return false;
    }

    const Unk_Vec4 playerPos = pCtrl->m_pOwner->m_boundFrame.GetLocatorWs().m_pos;
    Unk_CatmullRom* splines[32];
    const U32 numSplines = sub_07827b0(&g_1643670, playerPos, splines, 0x20, 0x57b63d18, 0, 3.0f);
    if (numSplines == 0)
        return true;

    int32_t best = -1;
    float bestDistSq = FLT_MAX;
    __m128 bestPos = _mm_setzero_ps();
    for (U32 i = 0; i < numSplines; i++) {
        Unk_CatmullRom* pSpline = splines[i];
        float splineParam=sub_0787b80(pSpline, &playerPos, -1, NULL);
        const Unk_CatmullRomParam param = sub_0786e20(pSpline,splineParam);
        const Unk_Vec4 pt = sub_0786340(pSpline, param.m_segment, param.m_t);
        const __m128 d = _mm_sub_ps(pt.m, playerPos.m);
        const float distSq = _mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(d, d)));
        if (distSq < bestDistSq) {
            best = (int32_t)i;
            bestPos = pt.m;
        }
        bestDistSq = distSq < bestDistSq ? distSq : bestDistSq;
    }
    if (best < 0)
        return true;

    __m128 e = _mm_sub_ps(pCtrl->m_pOwner->m_boundFrame.GetLocatorWs().m_pos.m, edgePos);
    e = _mm_mul_ps(e, e);
    const float edgeDistSq = _mm_cvtss_f32(_mm_add_ps(UnkV_Splat0(e), UnkV_Splat2(e)));
    __m128 s = _mm_sub_ps(pCtrl->m_pOwner->m_boundFrame.GetLocatorWs().m_pos.m, bestPos);
    s = _mm_mul_ps(s, s);
    const float splineDistSq = _mm_cvtss_f32(_mm_add_ps(UnkV_Splat0(s), UnkV_Splat2(s)));
    if (edgeDistSq > splineDistSq)
        return false;
    return true;
}

// @func 0x00580160
// Starts the climb: overlay set "ledge-ladder", player flag 0x20 (+0x1400), then a move action
// that plays state 0x7220b882 towards m_frameB0 (update component 0x497bf0 with 0.6 / 0.6 / 0),
// and finally slot +0x68 (-1, 1) of the player's +0x1088 object.  The update component is
// allocated after the action and before the move component [V 0x5801b7..0x5801fa]: written with a
// placement new to keep that order (INFERRED source shape).  Roles [I].
void Unk_14bfa98::vf_40(Unk_JumpController* pCtrl)
{
    Unk_AnimOverlays* pOverlays = UNK_AT(Unk_AnimOverlays*, sub_07dcc00(pCtrl->m_pOwner), 0x48);
    pOverlays->sub_09ee180(sub_04b0050("ledge-ladder"), false);
    UNK_AT(U16, pCtrl->m_pOwner, 0x1400) |= 0x20;
    pCtrl->CreateAction(0);
    void* pMem = operator new(sizeof(Unk_14b9260));
    Unk_14b8d98* pUpdate = new Unk_14b8d98(0x7220b882, &m_frameB0, false, false, 0.6f, 0.6f, 0.0f);
    Unk_14b9260* pAction = new (pMem) Unk_14b9260(new Unk_14b9008);
    pAction->m_pUpdate = pUpdate;
    pAction->ValidatePointers();
    pCtrl->sub_07f4cd0(0, pAction);
    void* p1088 = UNK_AT(void*, pCtrl->m_pOwner, 0x1088);
    UNK_VCALL(void, p1088, 0x68, int32_t, bool)(p1088, -1, true);
}

// @func 0x005802a0
bool Unk_14bfa98::vf_48()
{
    return true;
}

// @func 0x005802b0
// Shared by 15 jump vtables.
bool Unk_14bfa98::vf_50()
{
    return true;
}

// @func 0x005802c0
// Shared by 6 jump vtables.
bool Unk_14bfa98::vf_60()
{
    return true;
}

// @func 0x005802d0
int32_t Unk_14bfa98::vf_68()
{
    return 3;
}

// @func 0x005802e0
// The edge and its frame's world locator; checks that the edge-adjusted locator (sub_0495670)
// coincides with it.
void Unk_14bfa98::GetEdgeData(Unk_FeatureEdgeRef& edge, Locator& edgeLocator)
{
    // Built in place [V 0x580309: the reference is the constructor's this].  0x6eba20 returns its
    // this in rax [V 0x6eba46], which an Itanium constructor does not: it may be a method returning
    // *this on a default-constructed object (that would also explain the zero stores to +0x28 /
    // +0x30 before the call in the factory 0x57f9a0, which this source does not reproduce).
    // UNRESOLVED.
    new (&edge) Unk_FeatureEdgeRef(m_edge.m_handle.ToBody(), m_edge.m_pSrcEdge);
    edgeLocator = m_frame50.GetLocatorWs();
    const Locator adjustedLoc = sub_0495670(edgeLocator, &edge);
    RECON_ASSERT(UnkV_AllTrue(_mm_cmplt_ps(Unk_Dist(adjustedLoc.m_pos.m, edgeLocator.m_pos.m), _mm_set1_ps(0.01f))),
                 "Dist(adjustedLoc.GetTranslation(), edgeLocator.GetTranslation()) < Scalar(0.01f)",
                 PLAYER_CLIMB_JUMPS_FILE, "GetEdgeData", 0x3d4);
}

// @func 0x00580410 sym=_GLOBAL__sub_I_player_climb_jumps.cpp
static void RegisterJumps()
{
    sub_059cde0(Unk_14bfa98_Factory);
    g_15f7840 = 0xac7c61f2;
    g_15f7810.m = _mm_setzero_ps();
}
static struct Unk_Init565 { Unk_Init565() { RegisterJumps(); } } s_init565;
