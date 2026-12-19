// t1ps4/src/game/camera/camera-interface.cpp (TU 337, 0x28baa0..0x28d8dd, 41 functions; 41
// reconstructed here). Water and ray helpers by gplead.  Reconstruction by o55-gply-21; the type factories and the static
// initialiser by o55-gply-23.  Path: the assert file string of
// AdjustToWaterSurface (0x28c1bf), unique to this TU.
//
// The game's side of the camera system:
//  * per-screen helpers that forward to the screen's camera manager (camera-manager.cpp,
//    sub_0748060) and are called by the game and by the script functions named in the comments
//    ($script::camera-*);
//  * per-screen state g_158a370 (stored locator, aim override, default-follow setting);
//  * the game camera interface object g_158a5d0 (vtable vt_149c610, 7 slots) that
//    camera-manager.cpp calls through g_1637a70: it adjusts locations to the water surface,
//    restarts cameras when the default-follow setting changes and remaps some requests.
//  * is-a tests on the camera classes CameraControlFollow / CameraControlStrafe (not the
//    "kCameraCheat" configuration) and on the fixed / pivot / spline / animated cameras;
//  * the type factories of CameraControlStick / CameraControlStickT1 (classes in unk/camera.h,
//    overrides in TU 343) and the static initialiser 0x28d6a0 (the globals at the end of the file).
//
// Names: none added (all sub_ / vf_ / field_ placeholders; roles in comments are INFERRED from
// the script function names of the callers).
#include <stddef.h>
#include <stdint.h>
#include <math.h>

#include "unk/simd-vec.h"
#include "unk/bound-frame.h"   // Locator, UnkQ_Rotate
#include "unk/process.h"       // Process, Unk_ProcessHandleRec, access hooks, sub_0bebb70, Unk_TypeRecordIsA
#include "unk/camera.h"        // CameraControl, Unk_CameraManager, g_158a370, Unk_149c610
#include "unk/game-net.h"      // g_15dee08, g_15d5d40, sub_03eb200
#include "unk/game-player.h"   // g_15f5110, sub_049dc90
#include "unk/startup.h"       // g_156a488
#include "unk/ndlib-io.h"      // sub_0bcbce0, sub_0bca830, g_179f820
#include "unk/ndlib-util.h"    // sub_0be8750
#include "unk/script.h"        // LookupPointerOrDefault, Unk_DcMap, sub_0bc4820
#include "unk/render.h"        // sub_0aa82a0, sub_0aad640
#include "unk/ndphys.h"        // Unk_WaterDetector (g_158a5d0 +0x10)
// File-local: the original addresses it directly (mov [rip+g]), not through the GOT.
static Unk_CameraScreenState g_158a370[2];

void* operator new(size_t size);
inline void* operator new(size_t, void* p) noexcept { return p; }

#define UNK_AT(T, p, off) (*(T*)((U8*)(p) + (off)))

// Per-screen state g_158a370 (.bss 0x158a370) and the other globals of the TU are defined with
// the static initialiser 0x28d6a0 at the end of the file, in initialisation order.

// Members of the camera manager (camera-manager.cpp) read here; Unk_CameraManager in
// unk/camera.h declares only +0xe8.  Offsets [V] at the uses.
static inline Unk_CameraListNode* CameraList(Unk_CameraManager* pMgr) { return UNK_AT(Unk_CameraListNode*, pMgr, 0xc8); }
static inline U32 ManagerScreen(const Unk_CameraManager* pMgr) { return UNK_AT(U32, pMgr, 0xec); }

// Slot +0x2e0 of ICameraControlZoom (camera-zoom2.cpp): a 2D offset [V 0x28ccea, xmm0 pair].
typedef Unk_Vec2f (*Unk_ZoomOffsetFn)(Process* pCam);
static inline Unk_Vec2f ZoomOffset(Process* pCam)
{
    return (*(Unk_ZoomOffsetFn* const*)pCam)[0x2e0 / 8](pCam);
}

// Follow or strafe camera configuration other than "kCameraCheat" (inlined in 0x28bf30).
static inline bool IsFollowConfig(const Unk_CameraConfig* pConfig)
{
    Unk_TypeRecord* pRec = sub_0bebb70(&g_1a89ce8, pConfig->m_classId);
    return (Unk_TypeRecordIsA(pRec, &g_158ac90) || Unk_TypeRecordIsA(pRec, &g_158a688))
        && pConfig != &g_158a5a0;
}

// @func 0x0028baa0 sym=_ZL30CameraControlStick_TypeFactoryPvS_
// Name: DB 'CameraControlStick::$TypeFactory' [string-evidence].  The class (unk/camera.h) adds
// no data to CameraControlFollow (0x8740 bytes).
__attribute__((used)) static void* CameraControlStick_TypeFactory(void* a, void* pMem)
{
    (void)a;
    if (pMem == NULL)
        pMem = operator new(0x8740);
    return new (pMem) CameraControlStick;
}

// @func 0x0028bae0 sym=_ZL32CameraControlStickT1_TypeFactoryPvS_
// Name: DB 'CameraControlStickT1::$TypeFactory' [string-evidence].
__attribute__((used)) static void* CameraControlStickT1_TypeFactory(void* a, void* pMem)
{
    (void)a;
    if (pMem == NULL)
        pMem = operator new(0x8740);
    return new (pMem) CameraControlStickT1;
}

// @func 0x0028bb20
// The camera runs a follow / strafe configuration other than "kCameraCheat".
bool sub_028bb20(const CameraControl* pCam)
{
    if (pCam == NULL)
        return false;
    return IsFollowConfig(pCam->field_118);
}

// @func 0x0028bba0
// Same test on a configuration.  By reference: the pointer is read again after the lookup
// call [V 0x28bbff].
bool sub_028bba0(const Unk_CameraConfigRef& config)
{
    Unk_TypeRecord* pRec = sub_0bebb70(&g_1a89ce8, config.m_p->m_classId);
    return (Unk_TypeRecordIsA(pRec, &g_158ac90) || Unk_TypeRecordIsA(pRec, &g_158a688))
        && config.m_p != &g_158a5a0;
}

// @func 0x0028bc20
// The process is a fixed, pivot, spline or animated camera.
bool sub_028bc20(const Process* p)
{
    if (p == NULL)
        return false;
    const void* pRec = p->field_38;
    return Unk_TypeRecordIsA(pRec, &g_162d0b0) || Unk_TypeRecordIsA(pRec, &g_163a2c8)
        || Unk_TypeRecordIsA(pRec, &g_1637938) || Unk_TypeRecordIsA(pRec, &g_162d260);
}

// @func 0x0028bce0
// Some camera of the screen with a blend weight above 0 is one of the sub_028bc20 types.
// Called by camera-follow.cpp (0x2ad639).
bool sub_028bce0(U32 screen)
{
    Unk_CameraListNode* pHead = CameraList(sub_0748060(screen));
    for (Unk_CameraListNode* pNode = pHead->m_pNext; pNode != pHead; pNode = pNode->m_pNext)
    {
        Process* p = Unk_ProcessFromHandle(pNode->m_hCamera.m_pRec, pNode->m_hCamera.m_id);
        if (p == NULL)
            continue;
        CameraControl* pCam = (CameraControl*)p;
        if (pCam->vf_1f8() > 0.0f && sub_028bc20(pCam))
            return true;
    }
    return false;
}

// @func 0x0028be60 sym=_ZN11Unk_149c6105vf_28EP17Unk_CameraManagerP17Unk_CameraRequestb
// Remaps a request unless `flag` (1 from 0x74e8a4, 0 from 0x749dc8): with the g_15f5110 +0x13a
// flag, swim / knocked-down / follow and strafe (when its +0x98 is clear) become
// "kCameraContextualLook"; with the byte +0x3525 of *g_156a488, follow becomes strafe.
bool Unk_149c610::vf_28(Unk_CameraManager* pMgr, Unk_CameraRequest* pReq, bool flag)
{
    (void)pMgr;
    if (!flag)
    {
        if (g_15f5110[0x13a])
        {
            if (pReq->m_pConfig == &g_158afd0 || pReq->m_pConfig == &g_1588800
                || pReq->m_pConfig == (const Unk_CameraConfig*)g_158ad80)
                sub_07470f0(pReq, &g_158a270, NULL);
            if (pReq->m_pConfig == &g_158a780 && !pReq->field_98)
                sub_07470f0(pReq, &g_158a270, NULL);
        }
        if (UNK_AT(U8, g_156a488, 0x3525) && pReq->m_pConfig == (const Unk_CameraConfig*)g_158ad80)
            sub_07470f0(pReq, &g_158a780, NULL);
    }
    return true;
}

// @func 0x0028bf30 sym=_ZN11Unk_149c6105vf_30EP17Unk_CameraManagerPK17Unk_CameraRequestS4_
// Called for each pending request (0x74ed67, 0x74e21e): a class-3 follow request is accepted
// only while the current request (pCurrent, else the current camera) is a follow camera too.
bool Unk_149c610::vf_30(Unk_CameraManager* pMgr, const Unk_CameraRequest* pReq,
                        const Unk_CameraRequest* pCurrent)
{
    if ((pReq->field_40 & 0xf0000000) == 0x30000000 && IsFollowConfig(pReq->m_pConfig))
    {
        CameraControl* pCam = sub_0748420(pMgr, false);
        const Unk_CameraConfig* pConfig;
        if (pCurrent != NULL)
            pConfig = pCurrent->m_pConfig;
        else if (pCam != NULL)
            pConfig = pCam->field_118;
        else
            return false;
        return IsFollowConfig(pConfig);
    }
    return true;
}

// @func 0x0028c080 sym=_ZN11Unk_149c6105vf_10EP17Unk_CameraManager
// When the screen's default-follow setting changed, restart the current camera configuration
// (unless it is "kCameraNone").
void Unk_149c610::vf_10(Unk_CameraManager* pMgr)
{
    Unk_CameraScreenState& s = g_158a370[ManagerScreen(pMgr)];
    if (s.field_48 == s.field_44)
        return;
    s.field_48 = s.field_44;
    if (sub_074dce0(pMgr, false).m_p == &g_16378d0)
        return;
    Unk_CameraConfigRef config = sub_074dce0(pMgr, false);
    Unk_CameraBlend blend;
    sub_0749c20(pMgr, &config.m_p, &blend, NULL);
}

// @func 0x0028c6b0
// Current camera of the screen.
Process* sub_028c6b0(U32 index)
{
    return sub_0748420(sub_0748060(index), false);
}

// @func 0x0028c6d0
U32 sub_028c6d0(U32 screen)
{
    return g_158a370[screen].field_44;
}

// File-local overlay: the value, default and duration words of 0x28c6f0 each sit in an 8-aligned
// slot (rbp-0x20/-0x28/-0x30 [V 0x28c704]), the stack placement of a class object, not of a
// scalar (as 0x29ad10 in camera-strafe.cpp).  INFERRED: a 4-byte wrapper; UNRESOLVED: the original type.
struct Unk_CameraSettingWord { U32 m_value; };

// @func 0x0028c6f0
// $script::camera-set-default-follow: timed setting of field_44 (key sub_0be8750(0x5d6910e6,
// screen), default 0, priority max(priority, 0) + 100, 30 frames, blend 1).
void sub_028c6f0(U32 screen, U32 value, I32 priority)
{
    // Q14: the value is copied into a wrapper so it gets the original's 8-aligned slot.
    Unk_CameraSettingWord val;
    val.m_value = value;
    I32 prio = priority < 0 ? 0 : priority;
    U32 key = sub_0be8750(0x5d6910e6, screen, true);
    Unk_CameraSettingWord def;
    def.m_value = 0;
    sub_0bcbce0(&g_158a370[screen].field_44, &def.m_value);
    Unk_CameraSettingWord duration;
    duration.m_value = 0x1e;
    sub_0bca830(key, &g_158a370[screen].field_44, &val.m_value, prio + 100, (const I32*)&duration.m_value,
                1.0f);
}

// @func 0x0028c780
// Request a camera configuration on a screen (forwards to sub_0749c20).  The declared
// parameter types are those of the existing callers (unk/camera.h): pCamera points at the
// configuration pointer, pParams at an Unk_CameraBlend, p is the start info.
void sub_028c780(U32 index, void* const* pCamera, U32 unused, const uint64_t* pParams, void* p)
{
    (void)unused;
    Unk_CameraManager* pMgr = sub_0748060(index);
    const Unk_CameraConfig* pConfig = (const Unk_CameraConfig*)*pCamera;
    Unk_CameraBlend blend = *(const Unk_CameraBlend*)pParams;
    sub_0749c20(pMgr, &pConfig, &blend, (const Unk_CameraStartInfo*)p);
}

// @func 0x0028c7d0
// Camera of the screen running the configuration.
CameraControl* sub_028c7d0(I32 screen, const Unk_CameraConfig* const* ppConfig)
{
    Unk_CameraManager* pMgr = sub_0748060(screen);
    return sub_074dd20(pMgr, *ppConfig);
}

// @func 0x0028c800
// Camera of the screen whose Process +0x30 is `id`.
CameraControl* sub_028c800(U32 screen, StringId32 id)
{
    return sub_074de20(sub_0748060(screen), id);
}

// @func 0x0028c820
// $script::camera-abandon.  UNRESOLVED: whether the bool of sub_074ebf0 is returned (tail call).
void sub_028c820(U32 screen, StringId32 id)
{
    sub_074ebf0(sub_0748060(screen), id);
}

// @func 0x0028c840
// $script::camera-disable: blend {0 ticks, curve 2}.  Return value UNRESOLVED (as 0x28c820).
void sub_028c840(U32 screen, StringId32 id)
{
    Unk_CameraManager* pMgr = sub_0748060(screen);
    Unk_CameraBlend blend;
    blend.m_time.m_value = 0;
    blend.m_curve = 2;
    sub_074ec40(pMgr, id, blend);
}

// @func 0x0028c870
// $script::camera-fade-out: blend {seconds * 300 ticks, curve 2}.  Return value UNRESOLVED.
void sub_028c870(U32 screen, StringId32 id, float seconds)
{
    Unk_CameraManager* pMgr = sub_0748060(screen);
    Unk_CameraBlend blend;
    blend.m_time.m_value = (I32)(seconds * 300.0f);
    blend.m_curve = 2;
    sub_074ec40(pMgr, id, blend);
}

// @func 0x0028c8c0
void sub_028c8c0(U32 screen)
{
    sub_074ec90(sub_0748060(screen), Unk_CameraBlend());
}

// @func 0x0028c8f0
void sub_028c8f0(U32 screen)
{
    sub_074dab0(sub_0748060(screen));
}

// @func 0x0028c910
// $script::camera-store-locator.
void sub_028c910(U32 screen)
{
    Locator loc = sub_074a020(screen);
    g_158a370[screen].field_00 = loc;
}

// @func 0x0028c960
// $script::camera-restore-locator.
void sub_028c960(U32 screen)
{
    g_158a370[screen].field_4c = true;
}

// @func 0x0028c980
// Called by camera-follow.cpp (0x2a85d5): the stored locator when a restore was requested.
bool sub_028c980(U32 screen, Locator* pOut)
{
    Unk_CameraScreenState& s = g_158a370[screen];
    bool restore = s.field_4c;
    if (restore)
        *pOut = s.field_00;
    s.field_4c = false;
    return restore;
}

// @func 0x0028c9c0
void sub_028c9c0(U32 screen, const Locator* pLoc)
{
    UNK_AT(Locator, sub_0748060(screen), 0x170) = *pLoc;
}

// @func 0x0028c9f0
const Locator* sub_028c9f0(U32 screen)
{
    return &UNK_AT(Locator, sub_0748060(screen), 0x170);
}

// @func 0x0028ca10
// $script::camera-aim-override-point.
void sub_028ca10(U32 screen, const Unk_Vec4* pPoint)
{
    Unk_CameraScreenState& s = g_158a370[screen];
    s.field_40 = 1;
    s.field_20 = *pPoint;
}

// Angle in degrees wrapped to [-180, 180], in radians.
static inline float WrapToRadians(float deg)
{
    float a = fmodf(deg, 360.0f);
    if (a < -180.0f)
        a += 360.0f;
    else if (a > 180.0f)
        a += -360.0f;
    return a * 0.0174532924f;
}

// @func 0x0028ca40
// $script::camera-aim-override-direction: +z rotated by the Euler angles (a, b, 0) in degrees,
// normalised (+z when degenerate).
void sub_028ca40(U32 screen, float a, float b)
{
    Unk_CameraScreenState& s = g_158a370[screen];
    s.field_40 = 2;
    float x = WrapToRadians(a);
    float y = WrapToRadians(b);
    Unk_Vec4 q = sub_0cd1360(x, y, 0.0f, 0);
    const __m128 kZ = _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f);
    __m128 dir = UnkQ_Rotate(q.m, kZ);
    s.field_30 = UnkV_NormalizeOr(dir, UnkV_Dot3(dir, dir), kZ);
}

// @func 0x0028cbe0
// $script::camera-cancel-aim-override.
void sub_028cbe0(U32 screen)
{
    g_158a370[screen].field_40 = 0;
}

// @func 0x0028cc00
// Called by camera-zoom2.cpp (0x2a4eb0): the aim override point, if one is set.
bool sub_028cc00(U32 screen, Unk_Vec4* pOut)
{
    Unk_CameraScreenState& s = g_158a370[screen];
    if (s.field_40 != 1)
        return false;
    *pOut = s.field_20;
    return true;
}

// @func 0x0028cc30
// Sum over the screen's cameras of the zoom offset (ICameraControlZoom slot +0x2e0, else 0)
// weighted by the blend (vf_1f8).  The handles are resolved without the NULL / id checks.
// No callers or references (UNRESOLVED user).
Unk_Vec2f sub_028cc30(U32 screen)
{
    Unk_CameraListNode* pHead = CameraList(sub_0748060(screen));
    Unk_Vec2f sum = { 0.0f, 0.0f };
    for (Unk_CameraListNode* pNode = pHead->m_pNext; pNode != pHead; pNode = pNode->m_pNext)
    {
        Process* p = pNode->m_hCamera.m_pRec->m_pProcess;
        if (g_177157b | g_177157c)
            CheckProcessAccessConflict(p);
        if (g_177157d)
            RecordProcessAccess(p, "", 0, "");
        __builtin_ia32_lfence();
        p->field_46 = 1;
        __builtin_ia32_sfence();
        Unk_Vec2f offset = { 0.0f, 0.0f };
        if (Unk_TypeRecordIsA(p->field_38, &g_158a9d8))
            offset = ZoomOffset(p);
        float blend = ((CameraControl*)p)->vf_1f8();
        sum.x += offset.x * blend;
        sum.y += offset.y * blend;
    }
    return sum;
}

// @func 0x0028cd40
// Called by 0x4b8070, 0x54b990, 0x54ca70 (which subtract the result from a screen position).
// The point m_pos + m_dir of the camera ray is projected to the screen, but the projected
// coordinates are never read: the result is the screen centre (width / 2, height / 2).  Kept
// as in the image.
Unk_Vec2f sub_028cd40(U32 screen)
{
    float x, y;
    Unk_CameraRay ray = sub_028cdd0(screen);
    Unk_Vec4 point(_mm_add_ps(ray.m_pos.m, ray.m_dir.m));
    sub_0aad640(sub_0aa82a0(screen), &x, &y, &point);
    Unk_Vec2f r = { (float)(g_179f820.field_08 >> 1), (float)(g_179f820.field_0c >> 1) };
    return r;
}

// @func 0x0028d5d0
// Maps `id` through the DC map named by the player's character settings (+0x20), or by
// 0x138af3d in network games where sub_03eb200 is false; unchanged when absent.  Called by
// camera code in TUs 331..342.
U32 sub_028d5d0(U32 id, Process* pPlayer)
{
    if (pPlayer != NULL)
    {
        U32 mapId = sub_049dc90(pPlayer)->field_20;
        if (Unk_NetIsNetGame() && !sub_03eb200(g_15d5d40))
            mapId = 0x138af3d;
        if (mapId != 0)
        {
            const Unk_DcMap* pMap = (const Unk_DcMap*)LookupPointerOrDefault(mapId, NULL);
            if (pMap != NULL)
            {
                const U32* pValue = (const U32*)sub_0bc4820(pMap, id);
                if (pValue != NULL)
                    id = *pValue;
            }
        }
    }
    return id;
}

// @func 0x0028d640 sym=_ZN11Unk_149c6105vf_00EP17Unk_CameraManager
void Unk_149c610::vf_00(Unk_CameraManager* pMgr)
{
    (void)pMgr;
}

// @func 0x0028d650 sym=_ZN11Unk_149c6105vf_08EP17Unk_CameraManager
void Unk_149c610::vf_08(Unk_CameraManager* pMgr)
{
    (void)pMgr;
}

// @func 0x0028d660 sym=_ZN11Unk_149c6105vf_20EPK17Unk_CameraManagerRK18Unk_CameraLocation
// The location unchanged.
Unk_CameraLocation Unk_149c610::vf_20(const Unk_CameraManager* pMgr, const Unk_CameraLocation& loc)
{
    (void)pMgr;
    return loc;
}

// ===========================================================================
// Static initialiser (0x28d6a0), in initialisation order: the object at .bss 0x158a360, the
// types "CameraControlStick" (parent "CameraControlFollow") and "CameraControlStickT1" (parent
// "CameraControlStick"), both 0xc000; the configuration "kCameraCheat" (class
// "CameraControlStick"); the per-screen state g_158a370; the camera interface object g_158a5d0.
// ===========================================================================

// .bss 0x158a360: 4 bytes whose only reference is the store of 0 at 0x28d6bd.  Type and role
// UNRESOLVED; INFERRED as an object whose constructor stores 0.
struct Unk_158a360
{
    U32 m_value;
    Unk_158a360() : m_value(0) {}
};
static Unk_158a360 g_158a360;

Unk_TypeRecord g_158a420;   // type record "CameraControlStick" (.bss 0x158a420)
Unk_TypeRecord g_158a4b0;   // type record "CameraControlStickT1" (.bss 0x158a4b0)

static const char kCameraControlStickName[] = "CameraControlStick";

// @func 0x0028d6a0 sym=_GLOBAL__sub_I_camera_interface.cpp
static void RegisterCameraControlStickTypes()
{
    StringId32 id = StringToStringId(kCameraControlStickName, true);
    sub_0beb8e0(&g_158a420, (void*)kCameraControlStickName, id, CameraControlStick_TypeFactory, 0xc000,
                StringToStringId("CameraControlFollow", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_158a420, g_1520448);

    const char* kT1Name = "CameraControlStickT1";
    id = StringToStringId(kT1Name, true);
    sub_0beb8e0(&g_158a4b0, (void*)kT1Name, id, CameraControlStickT1_TypeFactory, 0xc000,
                StringToStringId(kCameraControlStickName, true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_158a4b0, g_1520448);
}
// Q14: internal linkage, so the constructor is inlined into the static initialiser.
namespace {
struct Unk_Init337 { Unk_Init337() { RegisterCameraControlStickTypes(); } } s_init337;
}  // namespace

Unk_CameraFollowStartInfo g_158a540;   // start info of "kCameraCheat" (.bss 0x158a540)
Unk_CameraConfig          g_158a5a0("kCameraCheat", kCameraControlStickName, &g_158a540, 0x60,
                                    Unk_CameraKind(5, 0xffffffd), Unk_CameraPriority(2));


// Inlined into the static initialiser: vtable, then the water detector at +0x10 (tail call
// 0x948730 at 0x28d8d8).
inline Unk_149c610::Unk_149c610()
{
    ((Unk_WaterDetector*)field_10)->sub_0948730();
}
Unk_149c610 g_158a5d0;

#include "unk/assert.h"
Character* GetPlayer(I32);
U32 sub_0a7f280(const Process*);
float sub_1085fb0(float,I32,I32);

// UNRESOLVED: no callers or references for either zero-return entry.
// @func 0x0028bcc0
I32 sub_028bcc0() { return 0; }
// @func 0x0028bcd0
I32 sub_028bcd0() { return 0; }

static const char kInterfaceFile[]="c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/camera/camera-interface.cpp";

// @func 0x0028c110
Unk_CameraLocation Unk_149c610::vf_18(const Unk_CameraManager* mgr,const Unk_CameraLocation& input)
{
    Unk_CameraLocation result=input;
    auto& loc=result.m_loc;
    auto pos=loc.m_pos.m,q=loc.m_rot.m;
    auto mask=_mm_castsi128_ps(_mm_set1_epi32(0x7f800000));
    auto finite=[&](__m128 v,int lanes) {
        return !(_mm_movemask_ps(_mm_cmpeq_ps(_mm_and_ps(v,mask),mask))&lanes);
    };
    RECON_ASSERT(finite(pos,7) && finite(q,15),"IsFinite(adjustedLoc.GetLocator())",kInterfaceFile,"AdjustToWaterSurface",320);
    auto screen=ManagerScreen(mgr);
    auto player=GetPlayer(screen);
    if (!player) return result;
    auto state=sub_0a7f280((Process*)player);
    auto controller=UNK_AT(void*,player,0x1138);
    bool active=(*(bool(***)(void*))controller)[0x168/8](controller);
    if (state!=0xb713a9fd && !active) return result;

    float nearPlane=UNK_AT(float,g_181a770,0x20);
    auto forward=UnkQ_Rotate(q,_mm_setr_ps(0,0,1,0));
    auto view=pos+forward*_mm_set1_ps(.6f*nearPlane);
    float aspect=float(g_179f820.field_0c)/float(g_179f820.field_08);
    float halfWidth=nearPlane*tanf(input.GetFov()*.5f*.01745329252f);
    float halfHeight=aspect*halfWidth;
    float margin=UNK_AT(float,g_1524a70.field_00,0x2ea4);
    auto& detector=*(Unk_WaterDetector*)field_10;
    detector.Update(view+_mm_setr_ps(0,-2.5f,0,-2.5f),5);
    float surface;
    if (detector.m_80) {
        if (!detector.m_30 || !detector.m_31) return result;
        surface=detector.m_surface.m[1];
    } else {
        if (!detector.m_pResult || !detector.m_pResult->m_hit) return result;
        surface=detector.m_pResult->m_waterSurface.m[1];
    }
    RECON_ASSERT(__builtin_isfinite(surface),"IsFinite(waterSurfaceY)",kInterfaceFile,"AdjustToWaterSurface",352);
    float radius=sqrtf(halfWidth*halfWidth+halfHeight*halfHeight);
    float height=view[1]-surface;
    bool special=sub_0748420(sub_0748060(screen),false) &&
                 sub_0748420(sub_0748060(screen),false)->field_30==0x0d78aaa7;
    float clearance=radius+margin;
    // The guard at 0x158a418 initialises this once for all screens.
    static float jump=clearance*2;
    float old=field_a0;
    field_a0=height;
    if (height>(special ? -.3f : 0)) field_a4=false;
    else if (height<(fabsf(height-old)>jump ? 0 : (special ? -.5f : -.2f))) field_a4=true;
    float y=view[1];
    if (field_a4) {
        if (y>surface-clearance) y=surface-clearance;
    } else if (y<surface+clearance) y=surface+clearance;
    RECON_ASSERT(__builtin_isfinite(y),"IsFinite(yAdjView)",kInterfaceFile,"AdjustToWaterSurface",395);
    loc.m_pos=_mm_blend_ps(pos,pos+_mm_set1_ps(y)-view,2);
    return result;
}

static inline __m128 Unk_ZoomAxis(__m128 axis,float degrees)
{
    float angle=degrees*.01745329252f*.5f;
    auto xyz=axis*_mm_set1_ps(sub_1085fb0(angle,0,0));
    auto q=_mm_blend_ps(xyz,_mm_set1_ps(sub_1085fb0(angle,1,0)),8);
    return q*UnkV_RsqrtNR(UnkV_Dot4(q,q));
}
static inline __m128 Unk_ZoomDirection(__m128 rotation,Unk_Vec2f offset)
{
    auto pitch=Unk_ZoomAxis(_mm_setr_ps(1,0,0,0),offset.y);
    auto yaw=Unk_ZoomAxis(_mm_setr_ps(0,1,0,0),offset.x);
    return UnkQ_Rotate(UnkQ_Mul(rotation,UnkQ_Mul(pitch,yaw)),_mm_setr_ps(0,0,1,0));
}
// @func 0x0028cdd0
Unk_CameraRay sub_028cdd0(U32 screen)
{
    auto loc=sub_074a020(screen);
    Unk_CameraRay ray;
    if (g_15f5110[0x202] && g_15f5110[0x201])
        ray.m_dir=Unk_ZoomDirection(loc.m_rot.m,sub_028cc30(screen));
    else ray.m_dir=UnkQ_Rotate(loc.m_rot.m,_mm_setr_ps(0,0,1,0));
    float distance=UNK_AT(float,sub_0aa82a0(screen),0x248);
    ray.m_pos=loc.m_pos.m+ray.m_dir.m*_mm_set1_ps(distance);
    return ray;
}
// @func 0x0028d1e0
Unk_Vec4 sub_028d1e0(U32 screen,const Unk_Vec4& dir)
{
    if (!g_15f5110[0x202] || !g_15f5110[0x201]) return dir;
    auto offset=sub_028cc30(screen);
    auto q=sub_0c6e230(dir,_mm_setr_ps(0,1,0,0),true);
    return Unk_ZoomDirection(q.m,offset);
}
