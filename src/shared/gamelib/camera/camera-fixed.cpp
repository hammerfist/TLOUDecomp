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
// Remaining camera helpers reconstructed from the same TU.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/level.h"         // EntitySpawner, entity property readers, sub_07a0730, sub_0796160
#include "unk/script.h"        // LookupPointer
#include "unk/ndlib-util.h"    // sub_0bedd70
#include "unk/camera.h"

void* operator new(size_t size);
void  operator delete(void* p) noexcept;
#include "unk/camera-pose-recon.h"
using namespace Unk_Cam;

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
{
    // Q14: assigned in the body in the original store order [V]
    field_60 = 0;
    field_40 = -1.0f;
    field_44 = -1.0f;
    field_00 = _mm_setzero_ps();
    field_10 = _mm_setzero_ps();
    field_20 = true;
    field_48 = 0;
}

// @func 0x0073ac70
void sub_073ac70(Unk_Camera1d0* s,const Locator* base,const Unk_Vec4* a,
                        const Unk_Vec4* b,const void* pad,float fov,float scale)
{
    __m128 q=vec(base,16),right=rotate3(q,X()),up=rotate3(q,Y()),forward=rotate3(q,Z());
    auto angle=[forward](__m128 dir,__m128 axis) {
        __m128 plane=norm3(dir-axis*UnkV_Dot3(dir,axis),Z());
        return acosf(clamp(dot3(plane,forward),-1,1))*57.29578f;
    };
    float yaw[2],pitch[2];
    for (int i=0;i<2;i++) {
        __m128 dir=vec(i?b:a,0);
        yaw[i]=angle(dir,up)*(dot3(dir,right)>0?-1:1);
        pitch[i]=angle(dir,right)*(dot3(dir,up)<0?-1:1);
    }
    float x=-sub_0753620(pad,s->field_48);
    float y=sub_0753650(pad,s->field_48);
    if (fabsf(x)>0.7f && fabsf(y)<0.3f) y=0;
    if (fabsf(x)<0.3f && fabsf(y)>0.7f) x=0;
    float dt=fl(g_1524a70.field_18,0x1c8);
    float sensitivity=fl(&g_1525030,0x1c);
    float& sx=fl(s,0x10);
    float& sy=fl(s,0x14);
    damp(sx,fl(s,0),x*sensitivity,15/scale,dt);
    damp(sy,fl(s,4),y*sensitivity,15/scale,dt);
    float& horizontal=fl(s,0x18);
    float& verticalAngle=fl(s,0x1c);
    horizontal+=sx*scale*40*dt;
    verticalAngle+=sy*scale*40*dt;
    if (fabsf(sx)<0.01f && fabsf(sy)<0.01f) {
        if (fabsf(verticalAngle)>5)
            damp(verticalAngle,fl(s,12),verticalAngle>0?5:-5,5,dt);
        if (fabsf(horizontal)>15)
            damp(horizontal,fl(s,8),horizontal>0?15:-15,5,dt);
    }
    auto limit=[](float v,float extent,const float* angles) {
        return low(high(v,-extent-low(angles[0],angles[1])),extent-high(angles[0],angles[1]));
    };
    damp(verticalAngle,fl(s,12),limit(verticalAngle,fov/6,pitch),25,dt);
    damp(horizontal,fl(s,8),limit(horizontal,fov/3,yaw),25,dt);
}

// @func 0x0073b5e0
void sub_073b5e0(Unk_Camera1d0* s,const Locator* base,const Unk_Vec4* previous,
                        bool moving,float* outYaw,float* outPitch)
{
    float& yaw=fl(s,0x18);
    float& pitch=fl(s,0x1c);
    *outYaw=yaw;
    *outPitch=pitch;
    if (moving) {
        float dt=fl(g_1524a70.field_18,0x1c8);
        auto center=[dt](float x) {
            float step=high(0,dt*(5+20*clamp(fabsf(x)/30)));
            return x+clamp(-x,-step,step);
        };
        yaw=center(yaw);
        pitch=center(pitch);
    }
    __m128 q=vec(base,16),up=rotate3(q,Y()),front=rotate3(q,Z()),dir=vec(previous,0);
    __m128 plane=norm3(dir-up*UnkV_Dot3(dir,up),Z());
    float a=acosf(clamp(dot3(plane,front),-1,1))*57.29578f;
    if (dot3(dir,rotate3(q,X()))<0) a=-a;
    if (fabsf(yaw)>fabsf(a)) *outYaw=a;
    __m128 rotated=rotate3(halfAngle(up,-yaw*0.008726646f),dir);
    float b=acosf(clamp(dot3(rotated,front),-1,1))*57.29578f;
    if (dot3(dir,up)>0) b=-b;
    if (fabsf(pitch)>fabsf(b)) *outPitch=b;
}

// @func 0x0073bab0
Locator sub_073bab0(Unk_Camera1d0* s,const void* pad,const Locator* base,
                           const Unk_Vec4* target,const Unk_Vec4* previous,float fov,
                           float scale,bool reset,bool)
{
    __m128 p=vec(base,0),q=vec(base,16);
    Unk_Vec4 a(norm3(vec(target,0)-p,Z())),b=a;
    if (!s->field_20) {
        float yaw,pitch;
        bool moved=length3(vec(target,0)-vec(s,0x30))>0.01f;
        sub_073b5e0(s,base,previous,moved,&yaw,&pitch);
    }
    if (at<U8>(&g_1525030,0x44)) {
        a=Unk_Vec4(norm3(vec(&g_1525030,0x50)-p,Z()));
        b=Unk_Vec4(norm3(vec(&g_1525030,0x60)-p,Z()));
    }
    sub_073ac70(s,base,&a,&b,pad,fov*fl(&g_1525030,0x18),scale);
    __m128 up=at<U8>(&g_1525030,5)?Y():rotate3(q,Y());
    __m128 pitch=halfAngle(rotate3(q,X()),fl(s,0x1c)*0.008726646f);
    __m128 yaw=halfAngle(up,fl(s,0x18)*0.008726646f);
    __m128 dir=rotate3(yaw,rotate3(pitch,rotate3(q,Z())));
    auto& last=vec(s,0x50);
    if (s->field_20 || reset) {
        last=dir;
        s->field_60=0;
    }
    float angle=acosf(clamp(dot3(last,dir),-1,1)),adjusted=angle;
    damp(adjusted,fl(s,0x60),0,20,fl(g_1524a70.field_18,0xa8));
    if (angle>0.0001f) {
        float t=fabsf(adjusted/angle);
        float denom=_FSin(adjusted,0);
        dir=dir*_mm_set1_ps(_FSin((1-t)*adjusted,0)/denom)+last*_mm_set1_ps(_FSin(t*adjusted,0)/denom);
    }
    last=dir;
    Locator loc;
    vec(&loc,0)=p;
    at<Unk_Vec4>(&loc,16)=sub_0c6e230(Unk_Vec4(dir),Unk_Vec4(up),true);
    s->field_20=false;
    at<Unk_Vec4>(s,0x30)=*target;
    return loc;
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

// @func 0x0073cab0
Unk_CameraLocation CameraControlFixed::vf_1b8(const Unk_CameraLocation& input)
{
    if (field_2c0[0]!=-1) {
        const float* d=field_2c0;
        auto set=[&](int offset,float value) {
            sub_0bca190(&fl(g_1a85e50,m_screenIndex*0x1110+offset),&value,0x66,this,fl(&input,0x78));
        };
        set(0xcc8,1);
        set(0xce0,d[6]>=0?d[6]:0.4f);
        set(0xce4,0);
        set(0xce8,0);
        set(0xcec,dofFalloff(d[0]));
        set(0xcf0,d[1]);
        set(0xcf4,high(d[2],d[1])+0.01f);
        set(0xcf8,d[3]);
        set(0xcfc,high(d[4],d[3])+0.01f);
        set(0xcdc,1);
        set(0xccc,d[5]>=0?d[5]:0.35f);
        set(0xcc8,1);
    }
    auto* p=resolve(field_d0);
    Locator loc=field_250.GetLocatorWs();
    if (p && !field_240) {
        Unk_Vec4 target=targetPoint(p);
        Unk_Vec4 prev(rotate3(vec(&input,16),Z()));
        loc=sub_073bab0(&field_1d0,(const U8*)&input+0x54,&loc,&target,&prev,field_2b4,field_2dc,false,false);
    }
    loc=at<Unk_Camera1f4>(this,0x2b0).sub_0750310(m_screenIndex,loc,1,true);
    if (field_2e0)
        at<Unk_Vec4>(&loc,16)=sub_0c6e230(Unk_Vec4(rotate3(vec(&loc,16),Z())),Unk_Vec4(Y()),true);
    RECON_ASSERT(sub_0c6e5d0(at<Unk_Vec4>(&loc,16)),"IsNormal(loc.GetRotation())",
        ".\\gamelib/camera/camera-fixed.cpp","Update",0x18f);
    return Unk_CameraLocation(loc,field_2b4,field_2b8,field_2bc);
}

// @func 0x0073d170 sym=_ZN18CameraControlFixedD2Ev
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
