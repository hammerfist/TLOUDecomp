// shared/src/gamelib/camera/camera-animated.cpp (TU 738, 0x73d390..0x74265c, 60 functions).
// Reconstruction by o55-gcam-3.  Path from the assert file string (AddAnimation).
//
// Animated cameras: CameraControlAnimated (type record g_162d260, parent "CameraControl",
// 0x10000) and CameraControlAnimatedOverride (g_162d388), configurations "kCameraAnimated"
// (priority 2) and "kCameraAnimatedOverride" (priority 3), start info 0x70 bytes.  Objects that
// play an animation with a camera channel register a source per frame (sub_073d790 ->
// g_1635820, TU 734); sub_07414f0 evaluates the channels of an anim control and collects them
// in the per-screen list g_162d4c0 (AddAnimation, at most 50 per frame).  A camera accepts
// params whose +0x11c id matches its start info (sub_0740ed0) and copies them into m_frame.
// Also here: the "ndi_lightN" light-update table (sub_07413f0, called by light-update.cpp),
// visitors over the instances of a state layer (vtables 0x14d9540 / 0x14d9578) and the walkers
// 0x73e9f0 / 0x7421b0.  Declarations: unk/camera.h (section "camera-animated.cpp").
//
// Names with image evidence: CameraControlAnimated(Override) and their factories / destructors
// (type-registration strings, DB); AddAnimation (assert function name); GetSource is the assert
// function name of 0x741fb0 ('.\gamelib/camera/camera-animation-handle.h').
//
// Remaining camera helpers reconstructed from the same TU.
#include <stddef.h>
#include <stdint.h>
#include <math.h>

#include "unk/assert.h"
#include "unk/process.h"
#include "unk/simd-vec.h"
#include "unk/bound-frame.h"
#include "unk/anim-layer.h"
#include "unk/camera.h"
#include "unk/gamelib-script.h"   // sub_07dcc00 (anim control of an object)

void* operator new(size_t size);
void  operator delete(void* p) noexcept;
#include "unk/camera-pose-recon.h"
using namespace Unk_Cam;

#define CAMERA_ANIMATED_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/camera/camera-animated.cpp"
static const char kCameraAnimationHandleHeader[] = ".\\gamelib/camera/camera-animation-handle.h";

static const float kFltMax = 3.40282347e+38f;

// Light updates of "ndi_lightN" (32 entries of 0xbc bytes).  Both accessed rip-relative. [V]
struct Unk_CameraLightEntry
{
    U32             m_index;    // +0x00
    Unk_LightUpdate m_update;   // +0x04
};
static I32                  g_1636050;       // count
static Unk_CameraLightEntry g_1636060[32];

// Per-screen lists, defined (and constructed, after the configurations) at the end of the file.
// Internal: the original addresses them with lea only.
namespace {
extern Unk_CameraAnimList g_162d4c0[2];
extern Unk_1635820        g_1635820[2];
}

// The identity BoundFrame constructor 0xa7b8e0 (declared as a free function in bound-frame.h).
// UNRESOLVED: the original passes esi = 0 as a second argument.
static inline void Unk_IdentityFrame(BoundFrame* pOut)
{
    alignas(16) U8 buf[sizeof(BoundFrame)];
    sub_0a7b8e0((BoundFrame*)buf);
    *pOut = *(BoundFrame*)buf;
}

// Instance tracks of a state layer: pointer array at +0x4b8, count at +0x4c0. [V 0x73ea21]
static inline U32 Unk_LayerTrackCount(const Unk_AnimStateLayer* p)
{
    return *(const U32*)((const char*)p + 0x4c0);
}
static inline const Unk_AnimStateInstanceTrack* Unk_LayerTrack(const Unk_AnimStateLayer* p, U32 i)
{
    return (*(const Unk_AnimStateInstanceTrack* const* const*)((const char*)p + 0x4b8))[i];
}

// ===========================================================================
// Visitors (file-local classes; vtables 0x14d9540 and 0x14d9578).
// ===========================================================================

// Frame visitor (vtable 0x14d9540): evaluates the camera params of each instance that has a
// registered source.  Fields [V 0x741fb0, 0x741d70]; roles [I].
class Unk_14d9540 : public Unk_CameraAnimFrameVisitor
{
public:
    virtual ~Unk_14d9540();
    virtual Unk_CameraAnimFrameResult vf_10();
    virtual bool vf_18(const Unk_AnimStateInstance* pInst, Unk_CameraAnimFrameResult* pOut);
    virtual Unk_CameraAnimFrameResult vf_20(const Unk_CameraAnimFrameResult& a,
                                            const Unk_CameraAnimFrameResult& b, float f0, float f1,
                                            float f2);

    const Unk_CameraAnimSource* GetSource(const Unk_AnimStateInstance* pInst) const;

    U32                             field_08;    // +0x08 [V] passed to sub_0736ea0
    Process*                        m_pObject;   // +0x10 [V]
    const AnimLayer*                m_pLayer;    // +0x18 [V] m_20 = layer id
    const Unk_CameraAnimSourceList* m_pList;     // +0x20 [V]
};

// Transform visitor (vtable 0x14d9578): accumulates one channel of each instance. [V 0x7420e0,
// 0x742100]
class Unk_14d9578 : public Unk_CameraAnimXformVisitor
{
public:
    virtual ~Unk_14d9578();
    virtual Unk_CameraAnimXformResult vf_10();
    virtual bool vf_18(const Unk_AnimStateInstance* pInst, Unk_CameraAnimXformResult* pOut);
    virtual Unk_CameraAnimXformResult vf_20(const Unk_CameraAnimXformResult& a,
                                            const Unk_CameraAnimXformResult& b, float f0, float f1,
                                            float f2);

    Unk_CameraChannelResult field_10;   // +0x10 [V]
    Unk_CameraChannelQuery  field_60;   // +0x60 [V]
};

// ===========================================================================
// Factories
// ===========================================================================

class DynamicGameLight;
DynamicGameLight* sub_0a68f90(U64);
bool GetCameraAnimationChannel(Unk_CameraChannelQuery*,Unk_CameraChannelResult*);
U32 sub_09d07b0(const Unk_AnimSimpleInstance*,const U32*,U32,Unk_AnimEvalResult*,float,bool,bool,void*);
void sub_07373b0(Unk_CameraAnimSourceList*);
void sub_07374b0(Unk_CameraAnimSourceList*);
Unk_CameraAnimXformResult sub_0740190(Unk_CameraAnimXformVisitor*,const Unk_AnimStateLayer*,const Unk_CameraAnimXformResult&);
static I32 sub_0740490();

static Locator channelPose(const Unk_CameraChannelResult& chan)
{
    Locator loc;
    at<Unk_Vec4>(&loc,0)=chan.m_xf.m_20;
    at<Unk_Vec4>(&loc,16)=chan.m_xf.m_10;
    return loc;
}
static void flipChannel(BoundFrame& frame)
{
    Locator loc=frame.GetLocatorWs();
    frame.sub_0a7c0a0(Unk_Vec4(multiply(vec(&loc,16),halfAngle(Y(),1.57079633f))));
}

// @func 0x0073d390 sym=_ZL33CameraControlAnimated_TypeFactoryPvS_
// Name: DB 'CameraControlAnimated::$TypeFactory' [string-evidence].
__attribute__((used)) static void* CameraControlAnimated_TypeFactory(void* a, void* pMem)
{
    (void)a;
    if (pMem == NULL)
        pMem = operator new(0x660);
    return new (pMem) CameraControlAnimated;
}

// @func 0x0073d430 sym=_ZL41CameraControlAnimatedOverride_TypeFactoryPvS_
// Name: DB 'CameraControlAnimatedOverride::$TypeFactory' [string-evidence].
__attribute__((used)) static void* CameraControlAnimatedOverride_TypeFactory(void* a, void* pMem)
{
    (void)a;
    if (pMem == NULL)
        pMem = operator new(0x660);
    return new (pMem) CameraControlAnimatedOverride;
}

// 0x0073d4e0: __cxx_global_array_dtor of g_1635820 (see the static initialiser at the end).

// @func 0x0073d500
// Called by RunCameras: empty the screen's lists for the next frame.
void sub_073d500(I32 screen)
{
    g_162d4c0[screen].m_numAnimations = 0;
    g_1635820[screen].m_list.m_numAnimations = 0;
}

// @func 0x0073d540
void sub_073d540(Unk_CameraAnimParams anim, U32 a, U32 b, I32 screen)
{
    g_162d4c0[screen].AddAnimation(anim, a, b);
}

// @func 0x0073d620
// Name: assert function 'AddAnimation' [string-evidence].  The assert follows the increment.
void Unk_CameraAnimList::AddAnimation(Unk_CameraAnimParams anim, U32 a, U32 b)
{
    m_entries[m_numAnimations].m_params = anim;
    m_entries[m_numAnimations].field_140 = a;
    m_entries[m_numAnimations].field_144 = b;
    m_numAnimations++;
    RECON_ASSERT(m_numAnimations < 50, "m_numAnimations < kMaxOneFrameCameraAnimations",
                 CAMERA_ANIMATED_FILE, "AddAnimation", 0x6a);
}

// @func 0x0073d790
// Register a camera animation source; for screen 0 the object's anim control is evaluated at
// once (tail call into 0x73d840).  The handle is resolved without the lfence/sfence pair.
void sub_073d790(I32 screen, const Unk_CameraAnimSource* p)
{
    g_1635820[screen].sub_07377b0(p);
    if (screen != 0)
        return;
    Unk_ProcessHandleRec* pRec = p->m_pRec;
    if (pRec == NULL)
        return;
    U32 id = p->m_pid;
    if (id == 0)
        return;
    Process* pObj = pRec->m_pProcess;
    if (pObj == NULL || pObj->field_8c != id)
        return;
    if (g_177157b | g_177157c)
        CheckProcessAccessConflict(pObj);
    if (g_177157d)
        RecordProcessAccess(pObj, "", 0, "");
    sub_073d840(sub_07dcc00(pObj), (BoundFrame*)((char*)pObj + 0xd0));   // NdLocatableObject frame
}

// @func 0x0073d840
void sub_073d840(void* control,BoundFrame* frame)
{
    for (U32 i=0;;++i) {
        Unk_CameraChannelQuery pose,params;
        pose.field_20=params.field_20=(U64)control;
        pose.field_38=sub_0be8750(0x2415a17e,i+1,true);
        params.field_38=sub_0be8750(0xa0e1bf3d,i+1,true);
        params.field_3c=true;
        params.field_48=(Unk_CameraChannelModeFn)sub_0740490;
        Unk_CameraChannelResult a,b;
        if (!GetCameraAnimationChannel(&pose,&a) || !GetCameraAnimationChannel(&params,&b)) break;
        auto* light=sub_0a68f90(at<U64>(g_1524a70.field_18,0x28));
        if (!light) continue;
        auto& dst=at<BoundFrame>(light,0x10);
        dst=BoundFrame(channelPose(a),*frame);
        flipChannel(dst);
        store3(light,0xc8,vec(&a,0));
        fl(light,0xd4)=1;
        fl(light,0xc4)=fl(&b,0x20);
        if (fl(&b,0x24)>0) {
            at<U8>(light,0x10e)=1;
            fl(light,0xf0)=fl(&b,0x24)*0.017453293f;
            fl(light,0xf4)=fl(&b,8)*0.017453293f*fl(g_1a85e50,0x3dc);
            at<U32>(light,0)=1;
        } else {
            at<U8>(light,0x10e)=2;
            at<U32>(light,0)=0;
        }
        if (fl(&b,0x28)==0) at<U8>(light,0x10e)=0;
        fl(light,0xe8)=fl(&b,0);
        U32 type=(I32)fl(&b,4);
        if (type<4) at<U8>(light,0x10d)=type;
        at<U32>(light,8)=sub_0be8750(0xdc880bc4,i+1,true);
        for (int j=0;j<g_1636050;j++) {
            const auto& entry=g_1636060[j];
            if (entry.m_index!=i) continue;
            const auto& u=entry.m_update;
            Unk_Vec4 pos(read3(&u,0x90)),dir(read3(&u,0x9c));
            dst=BoundFrame(pos,sub_0c6e230(dir,Unk_Vec4(Y()),true),*frame);
            store3(light,0xc8,read3(&u,0x80));
            fl(light,0xd4)=1;
            fl(light,0xe8)=u.m_values[3];
            fl(light,0xc4)=u.m_values[10];
            fl(light,0xf0)=u.m_angles[0];
            fl(light,0xf4)=u.m_angles[1];
            break;
        }
    }
}

// @func 0x0073dee0
// Start: target, frame at the screen's final camera, ids and flags from the start info.
Unk_CameraBlend CameraControlAnimated::vf_188(const Unk_CameraStartInfo& baseInfo)
{
    const Unk_CameraAnimatedStartInfo& info = (const Unk_CameraAnimatedStartInfo&)baseInfo;
    // UNRESOLVED: the handle is resolved twice; the first result is unused.
    Unk_ProcessFromHandle(info.m_hTarget.m_pRec, info.m_hTarget.m_id);
    Process* pTarget = Unk_ProcessFromHandle(info.m_hTarget.m_pRec, info.m_hTarget.m_id);
    Unk_ProcessHandleRec* pRec = NULL;
    U32 id = 0;
    if (pTarget != NULL) {
        pRec = pTarget->m_pHandle;
        id = pTarget->field_8c;
    }
    field_d0.m_pRec = pRec;
    field_d0.m_id = id;
    field_e8.b3 = 1;
    field_2d0 = info.field_60;
    field_2d8 = info.field_64;
    m_frame.m_frame0 = BoundFrame(g_172db10[m_screenIndex].m_loc, Unk_Binding((const RigidBody*)NULL));
    field_2c4 = info.field_54;
    float fov = info.m_fov;
    if (fov == g_115de80)
        fov = 75.0f;
    m_frame.m_fov = fov;
    field_2c0 = -1;
    field_2cc = info.field_58;
    m_frame.field_cc.v[0] = -1.0f;
    m_frame.field_c4 = kFltMax;
    field_2d4 = kFltMax;
    m_frame.field_c8 = false;
    field_2d9 = info.field_5c;
    field_2da = info.field_5d;
    field_2db = info.field_65;
    sub_0742b10(info);   // result unused [V 0x73e133]
    g_1635820[m_screenIndex].sub_0737650(this);
    if (!g_181a770[0x74a])
        g_1636050 = 0;
    Unk_CameraBlend blend;
    blend.m_time.m_value = 0x5a;
    blend.m_curve = 2;
    return blend;
}

// @func 0x0073e1a0
I32 CameraControlAnimated::vf_60(Unk_ProcessSpawnInfo* pInfo)
{
    field_2e0.field_48 = ((Unk_CameraSpawnInfo*)pInfo)->field_80;
    return CameraControl::vf_60(pInfo);
}

// @func 0x0073e1c0
// OnKillProcess (slot +0x158).
void CameraControlAnimated::vf_158()
{
    g_1635820[m_screenIndex].sub_0737720(this);
    g_1636050 = 0;
    Process::vf_158();
}

// @func 0x0073e200
// May this camera serve the request: same ids, and (when the request carries a source list and
// this camera has sources) the same sources.
bool CameraControlAnimated::vf_190(const Unk_CameraStartInfo& baseInfo)
{
    const Unk_CameraAnimatedStartInfo& info = (const Unk_CameraAnimatedStartInfo&)baseInfo;
    if (!CameraControl::vf_190(info))
        return false;
    if (field_2c4 != info.field_54)
        return false;
    if (field_2cc != 0 && field_2cc != info.field_58)
        return false;
    if (field_2d9 != info.field_5c)
        return false;
    if (info.field_68 != NULL && field_350.m_numAnimations > 0 && !info.field_68->sub_0737140(&field_350))
        return false;
    return true;
}

// @func 0x0073e290
void CameraControlAnimated::vf_1b0()
{
    auto frame=m_frame;
    auto& sources=g_1635820[m_screenIndex].m_list;
    for (int i=0;i<sources.m_numAnimations;i++)
        if (sources.m_sources[i].field_2c==field_2cc) field_350.sub_0737000(sources.m_sources+i);
    sub_07373b0(&field_350);
    sub_07374b0(&field_350);
    Process* last=nullptr;
    for (int i=field_350.m_numAnimations-1;i>=0;i--) {
        auto& s=field_350.m_sources[i];
        auto* object=Unk_ProcessFromHandleNoMark(s.m_pRec,s.m_pid);
        auto* layer=sub_09fa9e0(sub_07dcc00(object),s.m_layerId);
        if (last==object) continue;
        last=object;
        if (at<U32>(layer,8)==1) {
            auto params=sub_0736ea0(&s,field_2c4);
            if (!params.field_100) continue;
            frame=sub_073e900(params);
            break;
        }
        if (at<U32>(layer,8)==2) {
            Unk_14d9540 visitor;
            visitor.field_08=field_2c4;
            visitor.m_pObject=object;
            visitor.m_pLayer=layer;
            visitor.m_pList=&field_350;
            auto result=sub_073e9f0(&visitor,(const Unk_AnimStateLayer*)layer,Unk_CameraAnimFrameResult());
            if (!result.m_valid) continue;
            frame=result.m_frame;
            break;
        }
    }
    if (game()[0x2eaa] && !field_350.m_numAnimations) {
        auto& list=g_162d4c0[m_screenIndex];
        for (int i=0;i<list.m_numAnimations;i++) {
            auto& e=list.m_entries[i];
            sub_0740ed0(e.m_params,e.field_140,e.field_144);
        }
    }
    if (field_350.m_numAnimations>0) vf_260(frame);
    I32 duration=0;
    sub_0bca690(0x21e130a9,&fl(g_1524a70.field_18,0x90),&m_frame.field_e0,10,&duration,1);
    sub_0bca690(0x21e130a9,&fl(g_1524a70.field_18,0x48),&m_frame.field_e0,10,&duration,1);
    field_2c0=-1;
    if (m_frame.field_c4!=kFltMax && field_2d4!=kFltMax && fabsf(field_2d4-m_frame.field_c4)>0.5f)
        m_frame.field_c8=true;
    if (m_frame.field_c8) sub_0749f00(sub_0748060(m_screenIndex));
}

// @func 0x0073e860
// Copy the screen's sources whose +0x2c key matches into pOut.
void sub_073e860(U32 key, Unk_CameraAnimSourceList* pOut, U32 screen)
{
    Unk_CameraAnimSourceList& list = g_1635820[screen].m_list;
    for (I32 i = 0; i < list.m_numAnimations; i++) {
        if (list.m_sources[i].field_2c == key)
            pOut->sub_0737000(&list.m_sources[i]);
    }
}

// @func 0x0073e8f0 sym=_ZL11sub_073e8f0v
// UNRESOLVED: empty function without references (role and parameters unknown).
__attribute__((used)) static void sub_073e8f0()
{
}

// @func 0x0073e900
// Frame from params, returned by value (rax = sret [V 0x73e9db]).
Unk_CameraAnimFrame sub_073e900(const Unk_CameraAnimParams& p)
{
    Unk_CameraAnimFrame f;
    f.m_frame0 = p.m_frame0;
    f.m_fov = p.m_fov;
    f.field_c4 = p.field_130;
    f.field_c8 = p.field_12c != 0;
    f.m_frame1 = p.m_frame1;
    f.field_c9 = p.field_101;
    if (reinterpret_cast<const U8&>(p.field_104.m_valid) != 0)
        f.field_cc = p.field_104.m_dof;
    else
        f.field_cc.v[0] = -1.0f;
    f.field_e0 = p.field_138;
    return f;
}

// @func 0x0073e9f0
// Walk the instance tracks of a layer from the last one down, blending each track's result into
// the running result with the visitor (weights 1 for the first track visited).
Unk_CameraAnimFrameResult sub_073e9f0(Unk_CameraAnimFrameVisitor* pVisitor, const Unk_AnimStateLayer* pLayer,
                                      const Unk_CameraAnimFrameResult& init)
{
    if (pLayer == NULL)
        return init;
    Unk_CameraAnimFrameResult r(init);
    U32 n = Unk_LayerTrackCount(pLayer);
    I32 j = 0;
    for (I32 i = n - 1; i >= 0; i--, j++) {
        const Unk_AnimStateInstanceTrack* pTrack = Unk_LayerTrack(pLayer, i);
        if (pTrack == NULL)
            continue;
        Unk_CameraAnimFrameResult sub = sub_07421b0(pVisitor, pTrack, r);
        float f0 = 1.0f;
        float f1 = 1.0f;
        float f2 = 1.0f;
        if (j != 0) {
            f0 = pTrack->sub_09b7760();
            f1 = pTrack->sub_09b7790();
            f2 = pTrack->sub_09b77c0();
        }
        r = pVisitor->vf_20(r, sub, f0, f1, f2);
    }
    return r;
}

// @func 0x0073ec90 sym=_ZN11Unk_14d9540D2Ev
Unk_14d9540::~Unk_14d9540()
{
}

// @func 0x0073eca0
Unk_CameraLocation CameraControlAnimated::vf_1b8(const Unk_CameraLocation& input)
{
    bool cut=m_frame.field_c8;
    m_frame.field_c8=false;
    field_2d4=m_frame.field_c4;
    auto* settings=g_1a85e50+0x1110*m_screenIndex;
    const float* d=m_frame.field_cc.v;
    const int offsets[]={0xcc8,0xce0,0xce4,0xce8,0xcec,0xcf0,0xcf4,0xcf8,0xcfc,
                         0xcdc,0xccc,0xcd0,0xcd4,0xe20,0xe14,0xe18,0xe1c};
    if (d[0]!=-1 && g_181a770[0x473] && !at<U8>(&g_1525030,4)) {
        const float values[]={1,0.4f,0,0,dofFalloff(d[0]),d[1],high(d[2],d[1])+0.01f,
                              d[3],high(d[4],d[3])+0.01f,1,0.35f,1,1,22,10,35,20};
        for (int i=0;i<17;i++) sub_0bca190(&fl(settings,offsets[i]),values+i,0x66,this,fl(&input,0x78));
    } else {
        for (int i=0;i<17;i++) {
            sub_0bcac50(settings+offsets[i],this);
            if (i==10) sub_0bcac50(settings+0xcc8,this);
        }
    }
    auto loc=m_frame.m_frame0.GetLocatorWs();
    Process* p=resolve(field_d0);
    if (p && field_2d9) {
        Unk_Vec4 point;
        if (field_2db) {
            __m128 axis=rotate3(vec(&loc,16),Z());
            point=Unk_Vec4(vec(&loc,0)+axis+axis);
        } else {
            point=targetPoint(p);
            Unk_AttachIndex index(0xff);
            if (sub_0a053b0(sub_07e05f0(p),&index,0x9c4fb3b0))
                point=GetAttachPosition((Unk_AttachSystem*)sub_07e05f0(p),index);
        }
        Unk_Vec4 prev(rotate3(vec(&input,16),Z()));
        loc=sub_073bab0(&field_2e0,(const U8*)&input+0x54,&loc,&point,&prev,m_frame.m_fov,field_2d0,cut,field_2d8);
    }
    loc=at<Unk_Camera1f4>(this,0x2c8).sub_0750310(m_screenIndex,loc,1,false);
    return Unk_CameraLocation(loc,m_frame.m_fov);
}

// @func 0x0073f5b0 sym=_ZN22Unk_CameraChannelQueryC2Ev
Unk_CameraChannelQuery::Unk_CameraChannelQuery()
    : field_00(_mm_setzero_ps()), field_10(_mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f)), field_20(0), field_28(0),
      field_30(0), field_38(0), field_3c(false), field_3d(true), field_40(NULL), field_48(NULL), field_50(0)
{
}

// @func 0x0073f5f0 sym=_ZN23Unk_CameraChannelResultC2Ev
Unk_CameraChannelResult::Unk_CameraChannelResult()
{
    m_xf.m_10 = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
    m_xf.m_00 = _mm_set1_ps(1.0f);
    m_xf.m_20 = _mm_setzero_ps();
    m_count = 0;
    m_id = 0;
    field_38 = -1.0f;
    field_3c = 0;
    field_40 = -1.0f;
}

// @func 0x0073f630 sym=_ZN22Unk_CameraAnimIterator5ResetEv
// field_7c is not written [V: zero stores cover +0x60..+0x7b and +0x80..+0x97].
void Unk_CameraAnimIterator::Reset()
{
    Unk_IdentityFrame(&m_frame);
    m_pAnimControl = NULL;
    field_68 = 0;
    field_6c = 0;
    field_70 = 0;
    field_74 = 0;
    m_index = 0;
    field_80 = 0;
    field_88 = 0;
    field_90 = 0;
}

// @func 0x0073f690 sym=_ZN22Unk_CameraAnimDofParamC2Ev
Unk_CameraAnimDofParam::Unk_CameraAnimDofParam()
{
    m_dof.v[0] = -1.0f;
    m_dof.v[1] = 0.0f;
    m_dof.v[2] = 0.0f;
    m_dof.v[3] = 0.0f;
    m_dof.v[4] = 0.0f;
    m_valid = false;
}

// @func 0x0073f6b0 sym=_ZN20Unk_CameraAnimParams5ResetEv
void Unk_CameraAnimParams::Reset()
{
    Unk_IdentityFrame(&m_frame0);
    Unk_IdentityFrame(&m_frame1);
    m_fov = 0.0f;
    m_scale = _mm_set1_ps(1.0f);
    m_rot = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
    m_trans = _mm_setzero_ps();
    field_100 = false;
    field_101 = false;
    field_104 = Unk_CameraAnimDofParam();
    field_11c = 0;
    field_120 = 0;
    field_124 = 0;
    field_128 = -1.0f;
    field_12c = 0;
    field_130 = -1.0f;
    field_134 = 1.0f;
    field_138 = 1.0f;
}

// @func 0x0073f7b0
// Leaf of the transform visitor: query the channel of an instance; the first hit sets the
// accumulator, every hit counts.  Always returns true; pOut->m_valid tells whether it was found.
bool sub_073f7b0(const Unk_AnimStateInstance* pInst, Unk_CameraChannelQuery* pQuery,
                 Unk_CameraAnimXformResult* pOut, Unk_CameraChannelResult* pAccum)
{
    Unk_073f920Ctx ctx;
    ctx.m_pInst = pInst;
    ctx.field_08 = 0;
    I32 mode = 2;
    if (Unk_CameraChannelModeFn fn = pQuery->field_48)
        mode = fn(pQuery, pInst->sub_09e2b40());
    Unk_CameraChannelResult chan;
    bool found = false;
    if (sub_073f920(&ctx, pQuery->field_38, pQuery, pQuery->field_3c, &chan, mode)) {
        Unk_CameraChannelFilterFn filter = pQuery->field_40;
        if (filter == NULL || filter(pQuery, &chan, pInst->sub_09e2b40())) {
            if (pAccum->m_count == 0) {
                pAccum->m_xf = chan.m_xf;
                pAccum->field_38 = chan.field_38;
                pAccum->m_id = pInst->sub_09e2b40();
                pAccum->field_40 = chan.field_40;
            }
            pAccum->m_count++;
            pAccum->field_3c += chan.field_3c;
            found = true;
        }
    }
    pOut->m_xf = chan.m_xf;
    pOut->m_valid = found;
    return true;
}

// @func 0x0073f920
bool sub_073f920(Unk_073f920Ctx* ctx,U32 id,Unk_CameraChannelQuery* q,
                        bool flag,Unk_CameraChannelResult* out,I32 mode)
{
    auto* state=ctx->m_pInst;
    auto* simple=(const Unk_AnimSimpleInstance*)ctx->field_08;
    auto phase=[&](){return state?state->sub_09e2e50():sub_09e0140(simple);};
    auto evaluate=[&](U32 key,float time,Unk_AnimEvalResult* result,bool details,bool* changed) {
        if (state) return const_cast<Unk_AnimStateInstance*>(state)->sub_09b6ad0(&key,1,result,mode,details,changed,false);
        return sub_09d07b0(simple,&key,1,result,time,false,details,changed);
    };
    float time=phase();
    float frame=state?state->sub_09b6bb0():sub_09d0690(simple);
    alignas(16) Unk_AnimEvalResult channel,root;
    bool changed=false;
    if (!evaluate(id,time,&channel,true,&changed)) return false;
    out->field_40=fl(&channel,8);
    if (changed) out->field_3c++;
    Locator parent=at<Locator>(q,0);
    if (evaluate(0xeb87513f,phase(),&root,false,nullptr)) {
        bool anchored=state?state->sub_09b7080():sub_09d0780(simple);
        if (!flag && anchored) {
            Locator inverse=relative(identity(),channelPose(*(const Unk_CameraChannelResult*)&root));
            BoundFrame binding=state?state->sub_09e2d40():sub_09d07a0(simple);
            parent=world(inverse,binding.GetLocatorWs());
        }
    }
    Locator local=channelPose(*(const Unk_CameraChannelResult*)&channel);
    Locator result=world(local,parent);
    out->m_xf.m_00=at<Unk_Vec4>(&channel,0);
    out->m_xf.m_10=at<Unk_Vec4>(&result,16);
    out->m_xf.m_20=at<Unk_Vec4>(&result,0);
    out->field_38=frame;
    return true;
}

// @func 0x0073fd90
bool GetCameraAnimationChannel(Unk_CameraChannelQuery* q,Unk_CameraChannelResult* out)
{
    *out=Unk_CameraChannelResult();
    if (q->field_28) {
        Unk_CameraAnimXformResult leaf;
        sub_073f7b0((const Unk_AnimStateInstance*)q->field_28,q,&leaf,out);
        return out->m_count!=0;
    }
    auto* instance=(const Unk_AnimSimpleInstance*)q->field_30;
    if (!instance) {
        AnimLayer* layer=sub_09fa9e0((void*)q->field_20,0x7339d08c);
        if (!layer) return false;
        int type=at<I32>(layer,8);
        if (type==2) {
            Unk_14d9578 visitor;
            visitor.field_60=*q;
            Unk_CameraAnimXformResult init;
            init.m_xf=out->m_xf;
            init.m_valid=true;
            auto r=sub_0740190(&visitor,(const Unk_AnimStateLayer*)layer,init);
            *out=visitor.field_10;
            out->m_xf=r.m_xf;
            return out->m_count!=0;
        }
        RECON_ASSERT(type==1,"pAnimLayer->GetType() == kAnimLayerTypeState",CAMERA_ANIMATED_FILE,
                     "GetCameraAnimationChannel",0x3ac);
        instance=sub_09b5ee0((const Unk_AnimSimpleLayer*)layer);
        RECON_ASSERT(instance,"pInst",CAMERA_ANIMATED_FILE,"GetCameraAnimationChannel",0x3a7);
    }
    constexpr U32 simpleId=0x2241c91e;
    I32 mode=q->field_48?q->field_48(q,simpleId):2;
    Unk_073f920Ctx ctx={nullptr,(U64)instance};
    Unk_CameraChannelResult result;
    if (sub_073f920(&ctx,q->field_38,q,q->field_3c,&result,mode) &&
        (!q->field_40 || q->field_40(q,&result,simpleId))) {
        *out=result;
        out->m_count=1;
        out->m_id=simpleId;
    }
    return out->m_count!=0;
}

// @func 0x00740190
Unk_CameraAnimXformResult sub_0740190(Unk_CameraAnimXformVisitor* visitor,
                           const Unk_AnimStateLayer* layer,const Unk_CameraAnimXformResult& initial)
{
    if (!layer) return initial;
    auto result=initial;
    for (int i=Unk_LayerTrackCount(layer)-1,j=0;i>=0;i--,j++) {
        auto* track=Unk_LayerTrack(layer,i);
        if (!track) continue;
        auto inner=result;
        for (int k=track->m_numInstances-1,l=0;k>=0;k--,l++) {
            auto* p=track->sub_09b7380(k);
            if (!p) continue;
            Unk_CameraAnimXformResult leaf;
            leaf.m_xf.m_00=_mm_set1_ps(1);
            leaf.m_xf.m_10=W();
            leaf.m_xf.m_20=_mm_setzero_ps();
            leaf.m_valid=false;
            if (!visitor->vf_18(p,&leaf)) continue;
            float a=l?p->m_148:1,b=l?p->m_154:1;
            inner=visitor->vf_20(inner,leaf,low(a,b),a,b);
        }
        float w0=j?track->sub_09b7760():1;
        float w1=j?track->sub_09b7790():1;
        float w2=j?track->sub_09b77c0():1;
        result=visitor->vf_20(result,inner,w0,w1,w2);
    }
    return result;
}

// @func 0x00740480 sym=_ZN11Unk_14d9578D2Ev
Unk_14d9578::~Unk_14d9578()
{
}

// @func 0x00740490 sym=_ZL11sub_0740490v
// UNRESOLVED: callback stored by 0x73d840 / 0x740520; returns 0, parameter
// list unknown.
__attribute__((used)) static I32 sub_0740490()
{
    return 0;
}

// @func 0x007404a0
// Field of view in degrees from lens value x (x <= 0: 46.916), blended towards 75 by y in [0, 1].
float sub_07404a0(const Unk_Vec4& v)
{
    __m128 m = v.m;
    float x = _mm_cvtss_f32(m);
    float r = x <= 0.0f ? 46.916f : x + x;
    float fov = 2.0f * atan2f(36.0f, r) * 57.29578f;
    float t = _mm_cvtss_f32(_mm_movehdup_ps(m));
    t = t > 0.0f ? t : 0.0f;
    t = t < 1.0f ? t : 1.0f;
    float s = 1.0f - t;
    return t * 75.0f + fov * s;
}

// @func 0x00740520
bool Unk_CameraAnimIterator::sub_0740520(Unk_CameraAnimParams* out)
{
    out->Reset();
    out->field_11c=m_index;
    auto query=[&](Unk_CameraChannelResult& channel,U32 seed,bool local,bool blend) {
        Unk_CameraChannelQuery q;
        q.field_20=(U64)m_pAnimControl;
        q.field_28=at<U64>(this,0x68);
        q.field_30=at<U64>(this,0x70);
        if (!local) at<Locator>(&q,0)=m_frame.GetLocatorWs();
        q.field_38=seed==0xcab796e9?seed:sub_0be8750(seed,m_index+1,true);
        q.field_3c=local;
        q.field_3d=blend;
        if (local) {
            if (seed!=0xcab796e9) q.field_48=(Unk_CameraChannelModeFn)sub_0740490;
        } else {
            q.field_40=(Unk_CameraChannelFilterFn)field_80;
            q.field_48=(Unk_CameraChannelModeFn)field_88;
        }
        q.field_50=field_90;
        return GetCameraAnimationChannel(&q,&channel);
    };
    Unk_CameraChannelResult main;
    if (!query(main,0x47ca5e64,false,true)) return false;
    out->field_100=true;
    out->m_frame0=BoundFrame(channelPose(main),m_frame);
    flipChannel(out->m_frame0);
    float lens=fl(&main,0);
    float t=clamp(fl(&main,4));
    out->m_fov=2*atan2f(36,lens>0?2*lens:46.916f)*57.29578f*(1-t)+75*t;
    Unk_CameraChannelResult dof;
    if (query(dof,0x1129c474,true,true)) {
        out->field_104.m_valid=true;
        float* v=out->field_104.m_dof.v;
        store3(v,0,vec(&dof,0x20));
        v[3]=fl(&dof,0);
        v[4]=fl(&dof,4);
        if (fl(&dof,8)>=0.5f) v[0]=-1;
    }
    Unk_CameraChannelResult extra;
    if (query(extra,0xcab796e9,true,true)) {
        fl(out,0xc4)=fl(&extra,0x20);
        fl(out,0xc8)=fl(&extra,0x24);
        if (fl(&extra,0x28)<0.5f) fl(out,0xc4)=fl(out,0xc8)=-1;
    }
    if (query(extra,0x7954bd4d,true,false)) {
        out->field_134=fabsf(fl(&extra,0x20));
        out->field_138=game()[0x2eab]?high(fabsf(fl(&extra,0)),0.1f):1;
    }
    if (query(extra,0x5562016d,false,true)) {
        out->m_frame1=BoundFrame(channelPose(extra),m_frame);
        out->field_101=true;
        out->m_frame1.GetLocatorWs();
    }
    out->m_scale=main.m_xf.m_00;
    out->m_rot=main.m_xf.m_10;
    out->m_trans=main.m_xf.m_20;
    out->field_120=main.m_count;
    out->field_124=main.m_id;
    out->field_128=main.field_38;
    out->field_12c=main.field_3c;
    out->field_130=main.field_40;
    return out->field_120!=0;
}

// @func 0x00740ed0
// Offer evaluated params to the camera: accepted when the camera id filter allows it, the
// priority is not lower than the current one, the ids match and the params are valid.
void CameraControlAnimated::sub_0740ed0(const Unk_CameraAnimParams& p, I32 priority, U32 id)
{
    if (g_1520554 != -1 && g_1520554 != priority)
        return;
    if (field_2c0 > priority)
        return;
    if (p.field_11c != field_2c4)
        return;
    if (field_2cc != 0 && field_2cc != id)
        return;
    if (!p.field_100)
        return;
    field_2c0 = priority;
    vf_258(p);
}

// @func 0x00740f30
void CameraControlAnimated::vf_258(const Unk_CameraAnimParams& p)
{
    vf_260(sub_073e900(p));
}

// @func 0x00740f80
void CameraControlAnimated::sub_0740f80(const Unk_CameraAnimSource* p)
{
    field_350.sub_07370a0(p);
}

// @func 0x00740f90
Unk_CameraAnimatedStartInfo CameraControlAnimated::sub_0740f90() const
{
    Unk_CameraAnimatedStartInfo info;
    info.field_54 = field_2c4;
    info.field_58 = field_2cc;
    info.field_5c = field_2d9;
    info.field_5d = field_2da;
    info.field_60 = field_2d0;
    info.field_64 = field_2d8;
    return info;
}

// @func 0x00741030
// Blend two camera frames: position lerp and rotation slerp (sub_0cd19b0), bound like b; fov and
// the scalars lerped; the dof block only when both are set; m_frame1 blended when both have one.
Unk_CameraAnimFrame sub_0741030(const Unk_CameraAnimFrame& a, const Unk_CameraAnimFrame& b, float t)
{
    Unk_CameraAnimFrame r;
    Locator la = const_cast<BoundFrame&>(a.m_frame0).GetLocatorWs();
    Locator lb = const_cast<BoundFrame&>(b.m_frame0).GetLocatorWs();
    Unk_Vec4 tv(UnkV_Splat0(_mm_set_ss(t)));
    __m128 pos = _mm_add_ps(la.m_pos.m, _mm_mul_ps(tv.m, _mm_sub_ps(lb.m_pos.m, la.m_pos.m)));
    Unk_Vec4 rot = sub_0cd19b0(la.m_rot, lb.m_rot, tv);
    r.m_frame0 = BoundFrame(Locator(pos, rot.m), b.m_frame0);
    float s = 1.0f - t;
    r.m_fov = s * a.m_fov + t * b.m_fov;
    r.field_e0 = s * a.field_e0 + t * b.field_e0;
    r.field_c4 = s * a.field_c4 + t * b.field_c4;
    r.field_c8 = a.field_c8 || b.field_c8;
    if (a.field_cc.v[0] >= 0.0f && b.field_cc.v[0] >= 0.0f) {
        __m128 va = _mm_setr_ps(a.field_cc.v[0], a.field_cc.v[1], a.field_cc.v[2], a.field_cc.v[3]);
        __m128 vb = _mm_setr_ps(b.field_cc.v[0], b.field_cc.v[1], b.field_cc.v[2], b.field_cc.v[3]);
        _mm_storeu_ps(r.field_cc.v, _mm_add_ps(_mm_mul_ps(_mm_set1_ps(s), va), _mm_mul_ps(vb, tv.m)));
        r.field_cc.v[4] = s * a.field_cc.v[4] + t * b.field_cc.v[4];
    }
    if (!a.field_c9) {
        if (b.field_c9) {
            r.field_c9 = true;
            r.m_frame1 = b.m_frame1;
        }
    } else {
        r.field_c9 = true;
        if (!b.field_c9) {
            r.m_frame1 = a.m_frame1;
        } else {
            Locator la1 = const_cast<BoundFrame&>(a.m_frame1).GetLocatorWs();
            Locator lb1 = const_cast<BoundFrame&>(b.m_frame1).GetLocatorWs();
            __m128 pos1 = _mm_add_ps(la1.m_pos.m, _mm_mul_ps(tv.m, _mm_sub_ps(lb1.m_pos.m, la1.m_pos.m)));
            Unk_Vec4 rot1 = sub_0cd19b0(la1.m_rot, lb1.m_rot, tv);
            r.m_frame1 = BoundFrame(Locator(pos1, rot1.m), b.m_frame1);
        }
    }
    return r;
}

// @func 0x007413a0
void CameraControlAnimated::vf_260(const Unk_CameraAnimFrame& frame)
{
    m_frame = frame;
}

// @func 0x007413f0
// Light update for "ndi_light<index+1>" (light-update.cpp): replace the entry with the same
// index, or append while fewer than 32.
void sub_07413f0(U32 index, const Unk_LightUpdate* pUpdate)
{
    I32 count = g_1636050;
    for (U32 i = 0; i < (U32)count; i++) {
        if (g_1636060[i].m_index == index) {
            g_1636060[i].m_update = *pUpdate;
            return;
        }
    }
    if (count < 32) {
        g_1636060[count].m_index = index;
        g_1636060[count].m_update = *pUpdate;
        g_1636050 = count + 1;
    }
}

// @func 0x007414f0
// Evaluate the camera channels of an anim control and add them to the screen's list; for
// screen 0 also run 0x73d840.  g_1520554 filters by camera id.
void sub_07414f0(void* pAnimControl, BoundFrame* pFrame, U32 cam, U32 b, I32 screen)
{
    if (g_1520554 != -1 && g_1520554 != (I32)cam)
        return;
    Unk_CameraAnimIterator it;
    it.m_pAnimControl = pAnimControl;
    it.m_frame = *pFrame;
    Unk_CameraAnimParams params;
    for (it.m_index = 0; it.sub_0740520(&params); it.m_index++)
        sub_073d540(params, cam, b, screen);
    if (screen == 0)
        sub_073d840(pAnimControl, pFrame);
}

// @func 0x00741890 sym=_ZN19Unk_CameraAnimFrameC2Ev
Unk_CameraAnimFrame::Unk_CameraAnimFrame()
{
    field_e0 = 1.0f;
    field_cc.v[0] = -1.0f;
    field_c8 = false;
    field_c4 = kFltMax;
    field_c9 = false;
}

// @func 0x007418e0 sym=_ZN21CameraControlAnimatedD1Ev
// @func 0x007418f0 sym=_ZN21CameraControlAnimatedD0Ev
// CameraControlAnimated::~CameraControlAnimated is inline in unk/camera.h (empty; the original's derived destructors call the base
// destructor directly); emitted here with the vtable.

// @func 0x00741910 sym=_ZN29CameraControlAnimatedOverrideD2Ev
// @func 0x00741920 sym=_ZN29CameraControlAnimatedOverrideD0Ev
CameraControlAnimatedOverride::~CameraControlAnimatedOverride()
{
}

// @func 0x00741940
bool CameraControlAnimatedOverride::vf_218()
{
    return false;
}

// @func 0x00741950
bool CameraControlAnimatedOverride::vf_250()
{
    return true;
}

// @func 0x00741960 sym=_ZN18Unk_CameraAnimListC2Ev
Unk_CameraAnimList::Unk_CameraAnimList()
    : m_numAnimations(0)
{
}

// @func 0x00741bd0 sym=_ZN20Unk_CameraAnimParamsC2Ev
Unk_CameraAnimParams::Unk_CameraAnimParams()
{
    Reset();
}

// @func 0x00741d00 sym=_ZN11Unk_14d9540D0Ev
// (deleting destructor of the frame visitor; defined with ~Unk_14d9540 above)

// @func 0x00741d10
Unk_CameraAnimFrameResult Unk_14d9540::vf_10()
{
    return Unk_CameraAnimFrameResult();
}

// @func 0x00741d70
bool Unk_14d9540::vf_18(const Unk_AnimStateInstance* pInst, Unk_CameraAnimFrameResult* pOut)
{
    pOut->m_valid = false;
    const Unk_CameraAnimSource* pSrc = GetSource(pInst);
    if (pSrc == NULL)
        return false;
    Unk_CameraAnimParams p = sub_0736ea0(pSrc, field_08);
    if (!p.field_100)
        return false;
    pOut->m_frame = sub_073e900(p);
    pOut->m_valid = true;
    return true;
}

// @func 0x00741e20
Unk_CameraAnimFrameResult Unk_14d9540::vf_20(const Unk_CameraAnimFrameResult& a,
                                             const Unk_CameraAnimFrameResult& b, float f0, float f1,
                                             float f2)
{
    (void)f0;
    (void)f1;
    Unk_CameraAnimFrameResult r;
    if (b.m_valid) {
        r = b;
        if (a.m_valid)
            r.m_frame = sub_0741030(a.m_frame, b.m_frame, f2);
    } else if (a.m_valid) {
        r = a;
    }
    return r;
}

// @func 0x00741fb0
// Name: assert function 'GetSource' [string-evidence] ('.\gamelib/camera/camera-animation-handle.h').
const Unk_CameraAnimSource* Unk_14d9540::GetSource(const Unk_AnimStateInstance* pInst) const
{
    Unk_ProcessHandleRec* pRec = NULL;
    U32 pid = 0;
    if (m_pObject != NULL) {
        pRec = m_pObject->m_pHandle;
        pid = m_pObject->field_8c;
    }
    U32 layerId = m_pLayer != NULL ? m_pLayer->m_20 : 0;
    U32 instanceId = pInst != NULL ? *(const U32*)((const char*)pInst + 0x164) : 0;
    const Unk_CameraAnimSourceList* pList = m_pList;
    for (I32 i = 0; i < pList->m_numAnimations; i++) {
        const Unk_CameraAnimSource& s = pList->m_sources[i];
        if (s.m_pRec == pRec && s.m_pid == pid && s.m_layerId == layerId && s.field_1c == 1 &&
            s.m_instanceId == instanceId && !s.field_18) {
            RECON_ASSERT(i < pList->m_numAnimations, "i < m_numAnimations", kCameraAnimationHandleHeader,
                         "GetSource", 0x8c);
            return &pList->m_sources[i];
        }
    }
    return NULL;
}

// @func 0x007420a0 sym=_ZN11Unk_14d9578D0Ev
// (deleting destructor of the transform visitor; defined with ~Unk_14d9578 above)

// @func 0x007420b0
Unk_CameraAnimXformResult Unk_14d9578::vf_10()
{
    Unk_CameraAnimXformResult r;
    r.m_xf.m_10 = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
    r.m_xf.m_00 = _mm_set1_ps(1.0f);
    r.m_xf.m_20 = _mm_setzero_ps();
    r.m_valid = false;
    return r;
}

// @func 0x007420e0
bool Unk_14d9578::vf_18(const Unk_AnimStateInstance* pInst, Unk_CameraAnimXformResult* pOut)
{
    sub_073f7b0(pInst, &field_60, pOut, &field_10);
    return true;
}

// @func 0x00742100
// Blend: b over a; with two or more channels found the weight is f2, otherwise b replaces a.
// Without field_3d the x translation of an invalid b is cleared.
Unk_CameraAnimXformResult Unk_14d9578::vf_20(const Unk_CameraAnimXformResult& a,
                                             const Unk_CameraAnimXformResult& b, float f0, float f1,
                                             float f2)
{
    (void)f0;
    (void)f1;
    Unk_CameraAnimXformResult r = a;
    if (b.m_valid) {
        if (r.m_valid && field_10.m_count >= 2) {
            sub_09f53d0(&r.m_xf, &a.m_xf, &b.m_xf, f2);
        } else {
            sub_09f53d0(&r.m_xf, &a.m_xf, &b.m_xf, 1.0f);
            r.m_valid = true;
        }
    }
    if (!field_60.field_3d && !b.m_valid)
        r.m_xf.m_20 = _mm_blend_ps(_mm_setzero_ps(), r.m_xf.m_20.m, 0xe);
    return r;
}

// @func 0x007421b0
// Walk the instances of a track from the last one down, blending each leaf result into the
// running result (weights 1 for the first instance; else min(m_154, m_148), m_148, m_154).
Unk_CameraAnimFrameResult sub_07421b0(Unk_CameraAnimFrameVisitor* pVisitor,
                                      const Unk_AnimStateInstanceTrack* pTrack,
                                      Unk_CameraAnimFrameResult init)
{
    U32 n = pTrack->m_numInstances;
    Unk_CameraAnimFrameResult r(init);
    I32 j = 0;
    for (I32 i = n - 1; i >= 0; i--, j++) {
        const Unk_AnimStateInstance* pInst = pTrack->sub_09b7380(i);
        if (pInst == NULL)
            continue;
        Unk_CameraAnimFrameResult leaf;
        if (!pVisitor->vf_18(pInst, &leaf))
            continue;
        float f0 = 1.0f;
        float f1 = 1.0f;
        float f2 = 1.0f;
        if (j != 0) {
            f1 = pInst->m_148;
            f2 = pInst->m_154;
            f0 = f2 < f1 ? f2 : f1;
        }
        r = pVisitor->vf_20(r, leaf, f0, f1, f2);
    }
    return r;
}

// ===========================================================================
// Static initialiser (0x7423a0): types "CameraControlAnimated" / "CameraControlAnimatedOverride"
// (parent "CameraControl" / "CameraControlAnimated", 0x10000), their configurations, the
// per-screen lists and the TU 734 objects (array destructor 0x73d4e0).
// ===========================================================================
static const char kCameraControlAnimatedName[] = "CameraControlAnimated";
static const char kCameraControlAnimatedOverrideName[] = "CameraControlAnimatedOverride";

// @func 0x007423a0 sym=_GLOBAL__sub_I_camera_animated.cpp
// @func 0x0073d4e0 sym=__cxx_global_array_dtor
// (array destructor of g_1635820: ~Unk_1635820 on both elements, last to first.)
static void RegisterCameraControlAnimatedType()
{
    StringId32 id = StringToStringId(kCameraControlAnimatedName, true);
    sub_0beb8e0(&g_162d260, (void*)kCameraControlAnimatedName, id, CameraControlAnimated_TypeFactory, 0x10000,
                StringToStringId("CameraControl", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_162d260, g_1520448);
}
static struct Unk_Init738a { Unk_Init738a() { RegisterCameraControlAnimatedType(); } } s_init738a;

Unk_CameraAnimatedStartInfo g_162d2f0;
Unk_CameraConfig            g_162d360("kCameraAnimated", kCameraControlAnimatedName, &g_162d2f0, 0x70,
                                      Unk_CameraKind(3, 0), Unk_CameraPriority(2));

static void RegisterCameraControlAnimatedOverrideType()
{
    StringId32 id = StringToStringId(kCameraControlAnimatedOverrideName, true);
    sub_0beb8e0(&g_162d388, (void*)kCameraControlAnimatedOverrideName, id,
                CameraControlAnimatedOverride_TypeFactory, 0x10000,
                StringToStringId(kCameraControlAnimatedName, true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_162d388, g_1520448);
}
static struct Unk_Init738b { Unk_Init738b() { RegisterCameraControlAnimatedOverrideType(); } } s_init738b;

Unk_CameraAnimatedStartInfo g_162d420;
Unk_CameraConfig            g_162d490("kCameraAnimatedOverride", kCameraControlAnimatedOverrideName, &g_162d420,
                                      0x70, Unk_CameraKind(2, 0xfffffff), Unk_CameraPriority(3));

namespace {
Unk_CameraAnimList g_162d4c0[2];   // Unk_CameraAnimList() each
Unk_1635820        g_1635820[2];   // Unk_1635820() each (0x737930)
}
