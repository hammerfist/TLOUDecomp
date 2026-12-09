// shared/src/gamelib/camera/camera-fixed.cpp (TU 737, 0x73abb0..0x73d383, 19 functions).
// Reconstruction by o55-gcam-1.  Path from the TU's path string.
//
// CameraControlFixed: a camera at a fixed frame (BoundFrame +0x250, optionally bound to the
// rigid body of the spawner's parent object), set up from DC settings and the spawner's
// properties.  Type record g_162d0b0 "CameraControlFixed" (parent "CameraControl", 0x10000);
// configurations "kCameraFixed" (priority 2) and "kCameraFixedOverride" (priority 3).
// Declarations: unk/camera.h.
//
// Names with image evidence: CameraControlFixed and its factory / destructors (DB, registration
// strings); ReadSettingsFromDcAndSpawner (assert function name in camera-control.h code).
//
// Left out (too large to reconstruct faithfully in this pass; inlined vector maths):
//   0x73ac70 (2401 bytes) and 0x73b5e0 (1231 bytes), both called only by 0x73bab0;
//   0x73bab0 (2120 bytes, also called from 0x73eca0 and 0x745f80);
//   0x73cab0 (1718 bytes, vf_1b8).
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/level.h"         // EntitySpawner, entity property readers, sub_07a0730, sub_0796160
#include "unk/script.h"        // LookupPointer
#include "unk/ndlib-util.h"    // sub_0bedd70
#include "unk/camera.h"

void* operator new(size_t size);
void  operator delete(void* p) noexcept;
inline void* operator new(size_t, void* p) noexcept { return p; }

static const char kCameraControlHeader[] = ".\\gamelib/camera/camera-control.h";

// @func 0x0073abb0 sym=_ZL30CameraControlFixed_TypeFactoryPvS_
// Name: DB 'CameraControlFixed::$TypeFactory' [string-evidence].
__attribute__((used)) static void* CameraControlFixed_TypeFactory(void* a, void* pMem)
{
    (void)a;
    if (pMem == NULL)
        pMem = operator new(0x300);
    return new (pMem) CameraControlFixed;
}

// @func 0x0073ac40 sym=_ZN13Unk_Camera1d0C2Ev
// Also inlined into the factory above; called by the animated / spline camera factories.
Unk_Camera1d0::Unk_Camera1d0()
    : field_00(_mm_setzero_ps()), field_10(_mm_setzero_ps()), field_20(true), field_40(-1.0f),
      field_44(-1.0f), field_48(0), field_60(0)
{
}

// @func 0x0073c300
I32 CameraControlFixed::vf_60(Unk_ProcessSpawnInfo* pInfo)
{
    field_1d0.field_48 = ((Unk_CameraSpawnInfo*)pInfo)->field_80;
    return CameraControl::vf_60(pInfo);
}

// @func 0x0073c320
StringId32 CameraControlFixed::vf_258()
{
    return 0x83b162ce;
}

// @func 0x0073c330
// Start: settings from DC and the spawner, frame from the start info, the spawner or (when the
// spawner is missing) the screen-0 camera; bound to the spawner's parent object.
Unk_CameraBlend CameraControlFixed::vf_188(const Unk_CameraStartInfo& baseInfo)
{
    const Unk_CameraFixedStartInfo& info = (const Unk_CameraFixedStartInfo&)baseInfo;
    Unk_CameraBlend result = sub_0742b10(info);
    field_2c0[0] = -1.0f;

    Unk_CameraFixedSettings settings;
    StringId32 defaultId = vf_258();
    StringId32 dcId = info.m_dcSettingsId != 0 ? info.m_dcSettingsId : defaultId;
    EntitySpawner* pSpawner = sub_073c6d0(&settings, dcId, info.m_spawnerId);

    field_2b8 = 0.0f <= info.field_14 ? info.field_14 : settings.field_4c;
    field_2bc = info.field_10 > 0.0f ? info.field_10 : settings.field_50;
    field_2e0 = info.field_53;
    Process* pParent = pSpawner != NULL ? sub_0796160(pSpawner) : NULL;

    Locator loc;
    if (info.field_50) {
        loc = info.m_loc;
    } else if (pSpawner != NULL) {
        loc = sub_0795d20(pSpawner);
    } else {
        // INFERRED: the spawner name is a string-id lookup compiled to "" in this build.
        sub_0bedd70("Fixed camera spawner is missing!  Spawner name is %s\n.", "");
        loc = sub_074a020(0);
    }

    Process* pTarget = Unk_ProcessFromHandle(info.m_hTarget.m_pRec, info.m_hTarget.m_id);
    Unk_ProcessHandleRec* pRec = NULL;
    U32 id = 0;
    if (pTarget != NULL) {
        pRec = pTarget->m_pHandle;
        id = pTarget->field_8c;
    }
    field_d0.m_pRec = pRec;
    field_d0.m_id = id;
    field_e8.b3 = Unk_ProcessFromHandle(info.m_hTarget.m_pRec, info.m_hTarget.m_id) != NULL;
    field_e8.b6 = info.field_51;
    field_2c0[0] = -1.0f;

    field_250.SetLocatorWs(loc);
    const RigidBody* pBody = pParent != NULL ? Unk_GetObjectBody(pParent, 0) : NULL;
    field_250.sub_0a7c150(Unk_Binding(pBody));
    field_e8.b5 = 1;

    float fov = info.m_fov;
    if (fov == g_115de80)
        fov = settings.m_fov;
    field_2b4 = fov;
    field_240 = pSpawner == NULL || settings.field_60 != 0;

    if (info.field_52) {
        field_250.SetLocatorWs(sub_074a020(m_screenIndex));
        field_2b4 = g_172db10[0].m_fov;   // screen 0, not m_screenIndex [V 0x73c67f]
        field_2b8 = *(const float*)(g_181a770 + 0x6ac);
        field_2bc = *(const float*)(g_181a770 + 0x6b0);
    }
    return result;
}

// @func 0x0073c6d0
// Name: assert function 'ReadSettingsFromDcAndSpawner' [string-evidence] (camera-control.h).
EntitySpawner* CameraControlFixed::sub_073c6d0(Unk_CameraFixedSettings* pOut, StringId32 dcId,
                                               StringId32 spawnerId)
{
    RECON_ASSERT(dcId != 0,
                 "dcSettingsId != INVALID_STRING_ID && \"A camera must always have some kind of valid DC "
                 "settings id! Make a default if you don't have one.\"",
                 kCameraControlHeader, "ReadSettingsFromDcAndSpawner", 0x89);
    const Unk_CameraFixedSettings* pSettings = (const Unk_CameraFixedSettings*)LookupPointer(dcId);
    RECON_ASSERT(pSettings, "pSettings", kCameraControlHeader, "ReadSettingsFromDcAndSpawner", 0x8b);
    *pOut = *pSettings;
    EntitySpawner* pSpawner = sub_07a0730(g_1524a70.field_48, spawnerId);
    sub_073c960(pOut, pSpawner);
    return pSpawner;
}

// @func 0x0073c860
void CameraControlFixed::sub_073c860(const Locator& locWs, float fov, float f2bc, float f2b8)
{
    field_250.SetLocatorWs(locWs);
    field_250.sub_0a7c150(Unk_Binding());
    field_2b4 = fov;
    if (f2bc > 0.0f)
        field_2bc = f2bc;
    if (f2b8 >= 0.0f)
        field_2b8 = f2b8;
}

// @func 0x0073c8f0
void CameraControlFixed::sub_073c8f0(const BoundFrame& frame, float fov, float f2bc, float f2b8)
{
    field_250 = frame;
    field_2b4 = fov;
    if (f2bc > 0.0f)
        field_2bc = f2bc;
    if (f2b8 >= 0.0f)
        field_2b8 = f2b8;
}

// @func 0x0073c960
void CameraControlFixed::sub_073c960(Unk_CameraFixedSettings* pOut, const EntitySpawner* pSpawner)
{
    sub_07429b0(pOut, pSpawner);
    if (pSpawner == NULL)
        return;
    const Unk_EntityDbTable* pTable = pSpawner->m_pProps;
    if (pTable == NULL)
        return;
    I32 defInt = 0;
    const Unk_EntityDbValue* v = sub_079ea80(pTable, 0x7d338c69);
    pOut->field_60 = (v ? sub_079eb40(v, &defInt) : 0) == 0;
    float defFloat = 1.0f;
    v = sub_079ea80(pTable, 0x27aca821);
    field_2dc = v ? sub_079ebe0(v, &defFloat) : 1.0f;
}

// @func 0x0073ca10
Unk_CameraLocation CameraControlFixed::vf_198(const Unk_CameraLocation& loc)
{
    (void)loc;
    return Unk_CameraLocation(field_250.GetLocatorWs(), field_2b4);
}

// @func 0x0073ca60
void CameraControlFixed::vf_10(I64 delta, uintptr_t lo, uintptr_t hi)
{
    CameraControl::vf_10(delta, lo, hi);
}

// @func 0x0073ca70
void CameraControlFixed::sub_073ca70(float a, float b, float c, float d, float e, float f, float g)
{
    field_2c0[0] = a;
    field_2c0[1] = b;
    field_2c0[2] = c;
    field_2c0[3] = d;
    field_2c0[4] = e;
    field_2c0[5] = f;
    field_2c0[6] = g;
}

// @func 0x0073d170
// @func 0x0073d180 sym=_ZN18CameraControlFixedD0Ev
CameraControlFixed::~CameraControlFixed()
{
}

// ===========================================================================
// Static initialiser (0x73d1a0): type "CameraControlFixed" (parent "CameraControl",
// 0x10000) and the configurations "kCameraFixed" / "kCameraFixedOverride".
// ===========================================================================
static const char kCameraControlFixedName[] = "CameraControlFixed";

// @func 0x0073d1a0 sym=_GLOBAL__sub_I_camera_fixed.cpp
static void RegisterCameraControlFixedType()
{
    StringId32 id = StringToStringId(kCameraControlFixedName, true);
    sub_0beb8e0(&g_162d0b0, (void*)kCameraControlFixedName, id, CameraControlFixed_TypeFactory, 0x10000,
                StringToStringId("CameraControl", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_162d0b0, g_1520448);
}
static struct Unk_Init737 { Unk_Init737() { RegisterCameraControlFixedType(); } } s_init737;

Unk_CameraFixedStartInfo g_162d140;
Unk_CameraConfig         g_162d1a0("kCameraFixed", kCameraControlFixedName, &g_162d140, 0x60,
                                   Unk_CameraKind(2, 0), Unk_CameraPriority(2));
Unk_CameraFixedStartInfo g_162d1d0;
Unk_CameraConfig         g_162d230("kCameraFixedOverride", kCameraControlFixedName, &g_162d1d0, 0x60,
                                   Unk_CameraKind(2, 0), Unk_CameraPriority(3));
