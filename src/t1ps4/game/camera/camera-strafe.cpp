// TU 338, t1ps4/src/game/camera/camera-strafe.cpp, 92 functions.
// Script settings by o55-gply-23, camera controller and probes by gp1.
#include "unk/camera-strafe.h"
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"          // RECON_ASSERT_FAIL
#include "unk/gamelib-script.h"  // ScriptArgIterator, Unk_SV, g_1520710, g_1520714
#include "unk/script.h"          // LookupPointerOrDefault
#include "unk/state-script.h"    // g_1642b90, sub_0776d40
#include "unk/ndlib-io.h"        // sub_0bcbce0, sub_0bca830
#include "unk/ndlib-util.h"      // sub_0be8750

#define CAMERA_STRAFE_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/camera/camera-strafe.cpp"

// Settings ids of the strafe camera per screen (.bss 0x158a830, 2 x 0x20 bytes), timed values
// set by SetCameraSettings and read by 0x2995d0 / 0x299700.  Roles of the slots from the
// natives that set them [I].  Only this TU references them.
struct Unk_StrafeSettingsIds
{
    U32 m_idle;             // +0x00 camera-set-strafe-idle
    U32 m_flashlight;       // +0x04 camera-set-flashlight
    U32 m_run;              // +0x08 camera-set-strafe-run
    U32 m_sprint;           // +0x0c camera-set-strafe-sprint
    U32 m_crouch;           // +0x10 camera-set-strafe-crouch
    U32 m_flashlightCrouch; // +0x14 camera-set-flashlight-crouch
    U32 m_jump;             // +0x18 camera-set-strafe-jump
    U32 m_melee;            // +0x1c camera-set-strafe-melee
};
Unk_StrafeSettingsIds g_158a830[2];
// .bss 0x158a870 / 0x158a874: set by set-e3-hack-crouch-camera-settings and
// camera-set-push-pull-override.  The static initialiser 0x29b770 stores 0
// into both [V 0x29b8b4, 0x29b8c1].
U32 g_158a870;
U32 g_158a874;

using namespace Unk_Strafe;

// @func 0x0028d8e0
void* CameraControlStrafe_TypeFactory(void*,void* p)
{
    if (!p) p=operator new(0x1cc0);
    sub_07426b0((CameraControl*)p);
    at<void**>(p)=vt_149c658+2;
    sub_029a8d0(ptr(p,0x1d0));
    memset(ptr(p,0x214),0,8);
    new(ptr(p,0x220)) Unk_Camera8440;
    word(p,0x378)=word(p,0x37c)=word(p,0x3b4)=0;
    value(p,0x3d0)=zero();
    memset(ptr(p,0x388),0,32);
    sub_029af80(ptr(p,0x570));
    word(p,0x1c20) = 0;
    word(p,0x1c24) = 0;
    memset(ptr(p,0x1c2c),0,8);
    at<U64>(p,0x1c58)=0;
    word(p,0x1c60)=word(p,0x1c74)=word(p,0x1c78)=0;
    sub_02f01a0(ptr(p,0x1c6c));
    memset(ptr(p,0x1c94),0,8);
    return p;
}

// @func 0x0028da30
V sub_028da30(const V& pos,const V& end,const V& base,const V& weight,float offset)
{
    Vec origin=pos.m-splat(offset)*norm(end.m-base.m);
    return origin+(base.m-origin)*weight.m;
}

// @func 0x0028dad0
V sub_028dad0(const V& pos,const V& end,const V& base,const V& sample,float offset)
{
    Vec origin=pos.m-splat(offset)*norm(base.m-end.m);
    return clamp(length3(sample.m-origin)*UnkV_RecipNR(length3(end.m-origin)));
}

// @func 0x0028dc40
void sub_028dc40(void* p,NdGameObject* obj)
{
    flag(p,0x94)=obj ? FindAttachPoint(obj,0xc41df4de).GetValue() : 255;
    word(p,0x1620)=0;
    scalar(p,0x180)=1;
    scalar(p,0x162c)=-1;
    word(p,0xb0)=word(g_181a770,0x20);
    word(p,0xb4)=0;
    flag(p,0x1630)=0;
    for (int i=0x110;i<=0x148;i+=0x38) {
        word(p,i+4)=word(p,i+0x14)=word(p,i+0x10)=0;
        word(p,i+0x18) = 0;
        word(p,i+0x20) = 0;
        at<U64>(p,i+0x30)=0;
    }
    word(p,0x188) = 0;
    word(p,0x184) = 0;
    scalar(p,0x18c)=FLT_MAX;
    word(p,0x1628)=0xc0000000;
}

// @func 0x0028dd50
void sub_028dd50(void* p,float amount)
{
    auto* player=Unk_ProcessFromHandle(at<Unk_ProcessHandle>(p,0));
    word(p,0x98)=0;
    at<U64>(p,0xa8)=0;
    word(p,0xb8)=word(slot<void*>(player,0x258),0x168);
    scalar(p,0x180)=amount;
    if (amount<1) indexAt(p,0x1628)=tick();
}

// Single return instruction.
// @func 0x0028de40
void sub_028de40() {}

// @func 0x0028f980
V sub_028f980(void* p)
{
    RECON_ASSERT(flag(p,0x1c28),"m_safePosValid",CAMERA_STRAFE_FILE,"GetCameraSafePos",0x696);
    return safe(p);
}

// @func 0x0028f9f0
V sub_028f9f0(void* p)
{
    return lerp(value(p,0x60),value(p,0x70),scalar(p,0xa8));
}

// @func 0x0028fa20
V sub_028fa20(void* p,const V& v)
{
    return UnkQ_Rotate(value(p,0x3c0),v.m);
}

// @func 0x0028fcb0
void sub_028fcb0(void*,void* probes,void* group)
{
    scalar(group,0x28)=1;
    scalar(group,0x2c)=0.99f;
    I32 mid=indexAt(group,4)/2;
    float t=*(float*)((U8*)probes+(indexAt(group)+mid)*0x90+0x30);
    if (!(t>=0)) t=1;
    if (auto* values=ref(group,0x30)) {
        // Stored one component at a time (x, y, z = t, w = 0).
        float* v=&scalar(values,mid*16);
        v[0]=t;
        v[1]=t;
        v[2]=t;
        v[3]=0;
    }
    scalar(group,0x28)=t;
}

// Single return instruction.
// @func 0x00291040
void sub_0291040() {}

// @func 0x00291330
I32 sub_0291330(void* p,void*,I32 def)
{
    if (g_15f5110[0x253]) {
        switch (word(p,0x15c)) {
        case 1: return 1;
        case 2: return 0;
        }
    }
    if (g_15f5110[0x56])
        def=1;
    return def;
}

// @func 0x00291370
void* sub_0291370(void* p)
{
    auto* owner=control(p);
    void* result=nullptr;
    if (owner && (flag(owner,0x147)&2))
        result=owner;
    return result;
}

// Q14: UnkQ_InvRotate with both permutes of the first cross product taken first, v's first.
static inline __m128 InvRotateB(__m128 q, __m128 v)
{
    __m128 vp = _mm_permute_ps(v, 9);
    __m128 qp = _mm_permute_ps(q, 9);
    __m128 a = _mm_mul_ps(v, qp);
    __m128 t = _mm_sub_ps(a, _mm_mul_ps(q, vp));
    __m128 u = _mm_permute_ps(t, 9);
    __m128 c = _mm_mul_ps(q, t);
    __m128 wu = _mm_mul_ps(UnkV_Splat3(q), u);
    __m128 f = _mm_sub_ps(_mm_permute_ps(c, 9), _mm_mul_ps(q, _mm_permute_ps(u, 9)));
    __m128 g = _mm_add_ps(wu, _mm_permute_ps(f, 9));
    return _mm_add_ps(v, _mm_add_ps(g, g));
}

// @func 0x002917c0
V sub_02917c0(void* p,const V& v)
{
    return InvRotateB(value(p,0x3c0),v.m);
}

// @func 0x00291830
bool sub_0291830(void* p,V* out)
{
    out->m=value(p,0x1bd0);
    return true;
}

// @func 0x002919f0
void sub_02919f0(CameraControl* p)
{
    sub_02f0b50(g_158bf10,false,true,false);
    p->Process::vf_158();
}

// @func 0x00291a20
bool sub_0291a20(void* p)
{
    if (flag(p,0x1c68) && sub_02f0ba0((const void*)g_158bf10) && g_158bf10[0xd8])
        return true;
    return false;
}

// @func 0x002934a0
void sub_02934a0(void* p)
{
    const float half08=g_179f820.field_08*0.5f;
    const float half0c=g_179f820.field_0c*0.5f;
    scalar(p,0x1c34)=half08;
    scalar(p,0x1c38)=half0c;
    memset(ptr(p,0x1c2c),0,8);
    flag(p,0x1c50)=0;
}

// @func 0x002937c0
void sub_02937c0(void* p,void* event)
{
    if (event && word(event,0xa8)==0xac8694cb) {
        flag(p,0x42)|=2;
        flag(p,0xe8)|=4;
        sub_02f0b50(g_158bf10,false,false,false);
    }
}

// @func 0x00295410
void sub_0295410(CameraControl* p,I64 delta,uintptr_t lo,uintptr_t hi)
{
    at<Unk_Camera8440>(p,0x220).sub_0753ef0(delta,lo,hi);
    p->CameraControl::vf_10(delta,lo,hi);
}

// @func 0x00295880
Locator sub_0295880(void*,Character* player) { return sub_04a08f0(player); }

// @func 0x00298440
void sub_0298440(void* p,const V& pos,bool active,float t)
{
    value(p,0x10)=pos.m;
    flag(p,0x28)=1;
    indexAt(p,0x24)=tick();
    scalar(p,0x2c)=t;
    flag(p,0x29)=active;
}

// @func 0x002995d0
void sub_02995d0(U32 screen)
{
    const U32 defaults[]={0x248ad9c3,0x58fffc39,0xc8f636e2,0x0187c6ca,
                          0xdf2ebc15,0x2b213b46,0xa142e451,0xfbca4cf0};
    for (int i=0;i<8;i++) {
        U32 id=defaults[i];
        U32* dst=&word(g_158a830+screen,i*4);
        *dst=id;
        sub_0bcbce0(dst,&id);
    }
    U32 none=0;
    sub_0bcbce0(&g_158a870,&none);
}

// @func 0x0029a0d0
bool sub_029a0d0(void*,I32 mode)
{
    if (mode==4) sub_0754e50(g_1589d80+0x60);
    return true;
}

// Single return instruction.
// @func 0x0029a0f0
void sub_029a0f0() {}

// @func 0x0029a890
bool sub_029a890(void* p) { return at<bool>(p,0x1f8); }
// @func 0x0029a8a0
V sub_029a8a0(void* p) { return value(p,0x1e0); }
// @func 0x0029a8b0
float sub_029a8b0(void* p) { return scalar(p,0x6fc); }

// Empty virtual slot 0x230.
// @func 0x0029a8c0
void sub_029a8c0(void*) {}

// @func 0x0029a8d0
void sub_029a8d0(void* p)
{
    value(p,0x10)=axisZ();
    value(p)=axisZ();
    word(p,0x20)=0;
    word(p,0x24)=0xc0000000;
    flag(p,0x28) = 0;
    flag(p,0x29) = 0;
    scalar(p,0x2c)=-1;
    scalar(p,0x30) = 0;
    scalar(p,0x34) = 0;
    scalar(p,0x38)=10000;
}

// @func 0x0029aee0
void sub_029aee0(CameraControl* p)
{
    at<void**>(p)=vt_149c658+2;
    sub_0927c10((Unk_CastJob*)ptr(p,0x700));
    p->CameraControl::~CameraControl();
}

// @func 0x0029af20
void sub_029af20(CameraControl* p)
{
    sub_029aee0(p);
    ::operator delete(p);
}

// @func 0x0029af60
bool sub_029af60(void* p) { return at<bool>(p,0x1c68); }
// @func 0x0029af70
void* sub_029af70(void* p) { return ptr(p,0x3f0); }

// @func 0x0029af80
void sub_029af80(void* p)
{
    assign(p,0,nullptr);
    assign(p,0x10,nullptr);
    flag(p,0x94)=255;
    word(p,0xac) = 0;
    word(p,0xb4) = 0;
    memset(ptr(p,0x128),0,16);
    memset(ptr(p,0x160),0,16);
    sub_0936f00((Unk_CastJob*)ptr(p,0x190));
    for (I32 i=0;i<35;++i) {
        auto* probe=ptr(p,0x260+0x90*i);
        memset(probe,0,0x24);
        scalar(probe,0x30)=-1;
        memset(probe+0x40,0,0x44);
    }
    word(p,0x1628)=0;
    at<U64>(p,0x1620)=0;
}

// @func 0x00293700
void sub_0293700(void* p)
{
    float ratio=scalar(sub_0aa82a0(word(p,0xf0)),0x240);
    float w=scalar(p,0x620)*tanf(scalar(p,0x438)*0.5f*0.017453292f);
    scalar(p,0x3ac)=w;
    scalar(p,0x3b0)=w*ratio;
    RECON_ASSERT(w>0.005f && w<10,"m_nearPlaneHalfWidthWs > 0.005f && m_nearPlaneHalfWidthWs < 10.0f",CAMERA_STRAFE_FILE,"UpdateNearPlane",0x9f1);
}

// @func 0x00293a70
V sub_0293a70(void* p,const V& base,const V& dir,float t,float scale)
{
    V delta=curve(p,t);
    return base.m+splat(scale)*_mm_setr_ps(delta.m[0]*dir.m[0],delta.m[1],delta.m[0]*dir.m[2],delta.m[1]);
}

// @func 0x002951b0
bool sub_02951b0(void* p)
{
    Process* obj=sub_049c950(Unk_ProcessFromHandle(at<Unk_ProcessHandle>(p,0xd0)));
    return obj && (sub_0472b10(ptr(obj,0x2528))[0x88] || sub_0a7f180(obj,0x9a3985af) || sub_0a7f180(obj,0x492861a1));
}

// @func 0x00295350
U32 sub_0295350(void* p)
{
    Process* obj=sub_049c950(Unk_ProcessFromHandle(at<Unk_ProcessHandle>(p,0xd0)));
    return obj ? sub_09cd890(sub_09fad80(sub_07dcc00((NdGameObject*)obj))) : 0;
}

// @func 0x00295290
bool sub_0295290(void* p)
{
    Process* obj=sub_049c950(Unk_ProcessFromHandle(at<Unk_ProcessHandle>(p,0xd0)));
    return obj && slot<bool>(obj,0x950) && sub_0295350(p)==0x9c07ca40;
}

// @func 0x00299d50
void sub_0299d50(CameraControl* p,void* out,EntitySpawner* spawner)
{
    p->sub_07429b0((Unk_CameraSettings*)out,spawner);
    sub_0753990(ptr(out,0x60),spawner);
    if (!spawner) return;
    auto* table=(Unk_EntityDbTable*)ref(spawner,0x68);
    if (!table) return;
    I32 enabled=flag(out,0x160);
    if (auto* entry=sub_079ea80(table,0x826f3eb4)) enabled=sub_079eb40(entry,&enabled);
    flag(out,0x160)=enabled!=0;
    auto read=[&](U32 key,int offset) {
        float& dest=scalar(out,offset);
        if (auto* v=sub_079ea80(table,key)) dest=sub_079ebe0(v,&dest);
    };
    read(0xef04ef4b,0xd8);
    read(0x15a8ad07,0xdc);
    read(0xdcc065a,0x120);
}

// @func 0x00299ba0
EntitySpawner* sub_0299ba0(CameraControl* p,void* out,U32 id,U32 spawnId)
{
    const char* file="../../shared/src\\gamelib/camera/camera-control.h";
    RECON_ASSERT(id,"dcSettingsId != INVALID_STRING_ID && \"A camera must always have some kind of valid DC settings id! Make a default if you don't have one.\"",file,"ReadSettingsFromDcAndSpawner",0x89);
    void* src=sub_0bc4c30(id);
    RECON_ASSERT(src,"pSettings",file,"ReadSettingsFromDcAndSpawner",0x8b);
    memcpy(out,src,0x128);
    memcpy(ptr(out,0x130),ptr(src,0x130),0x50);
    EntitySpawner* spawner=sub_07a0730(g_1524a70.field_48,spawnId);
    sub_0299d50(p,out,spawner);
    return spawner;
}

// @func 0x00299e60
V sub_0299e60(void* p,void* obj)
{
    auto* player=sub_049c950(resolve(p,0xd0));
    Vec pos=player ? slot<Locator>(player,0x258,0xb7483642u).m_pos.m : world(obj);
    return pos+axisY()*splat(scalar(p,0x4c0));
}

// @func 0x00299f60
V sub_0299f60(void* p,void* obj,const void* frame)
{
    return UnkQ_InvRotate(value(frame,0x10),sub_0299e60(p,obj).m-value(frame));
}

// @func 0x0029a100
float sub_029a100(void* ctx,float t)
{
    void* obj=ref(ctx);
    Vec tangent=sub_0754c20(ptr(obj,0x220),V(zero()),V(axisX()),V(axisY()),t).m;
    Vec a=curve(obj,t).m;
    Vec u=norm(tangent-a,axisZ()),v=norm(value(ctx,0x10)-a,axisZ());
    Vec d=UnkV_Dot3(u,u);
    if (d[0]<0.001f) return 0;
    return (v-u*(UnkV_Dot3(u,v)*UnkV_RecipNR(d)))[1];
}

// @func 0x00291610
U32 sub_0291610(void* p)
{
    U32 id=slot<U32>(p,0x268);
    return sub_028d5d0(id,sub_049c950(resolve(p,0xd0)));
}

// @func 0x002916c0
ProbeFilter sub_02916c0(void* p)
{
    auto* player=GetPlayer(indexAt(p,0xf0));
    U64 mask=0x17aa1e;
    Process *attachment=nullptr,*target=nullptr;
    if (player) {
        if (slot<bool>(player,0xb50)||slot<bool>(player,0xb78)) mask=0x17aa1a;
        if (slot<Process*>(player,0x9b0)) attachment=slot<Process*>(player,0x9b0);
        if (sub_04a0870((Process*)player) && ref(player,0x1180)) target=slot<Process*>(ref(player,0x1180),0x88);
    }
    // Q14: Match the stack alignment of this argument.
    alignas(16) ProbeFilter f;
    f.mask=mask;
    f.flags=0x2000;
    assign(&f,0x10,attachment ? attachment : target);
    f.extra=0;
    return f;
}

// @func 0x00291840
V sub_0291840(CameraControl* p,bool useVector)
{
    V up=p->CameraControl::vf_240(useVector);
    if (auto* parent=activeControl(resolve(p,0xd0))) {
        Vec v=UnkQ_Rotate(at<BoundFrame>(parent,0xd0).GetLocatorWs().m_rot.m,up.m);
        up.m=lerp(up.m,v*UnkV_RsqrtNR(UnkV_Dot3(v,v)),scalar(p,0x55c));
    }
    sub_02f40b0(g_158bf10,&up);
    return up;
}

// @func 0x002913a0
bool sub_02913a0(CameraControl* p,const Unk_CameraStartInfo& info)
{
    if (!p->CameraControl::vf_190(info)) return false;
    U32 id=word(&info,8);
    if (!id) id=sub_0291610(p);
    if (word(&info,4)) {
        auto* spawn=sub_07a0730(g_1524a70.field_48,word(&info,4));
        if (spawn) {
            auto* table=(Unk_EntityDbTable*)ref(spawn,0x68);
            if (auto* v=sub_079ea80(table,0x6e0e10c1)) id=sub_079eba0(v,&id);
        }
    }
    if (word(p,0xe4)!=id) return false;
    void* dc=sub_0bc4cb0(id,false);
    U32 mode=g_158a9a4[word(p,0xf0)];
    if (dc) {
        if (g_15f5110[0x253] && word(dc,0x15c)==1) mode=1;
        else if (g_15f5110[0x253] && word(dc,0x15c)==2) mode=0;
        else if (g_15f5110[0x56]) mode=1;
    }
    if (mode!=word(p,0x3e0)) return false;
    auto* first=activeControl(resolve(p,0xd0));
    return first==activeControl(resolve(&info,0x40)) && flag(p,0x1c68)==flag(&info,0x58);
}

// @func 0x002934f0
void sub_02934f0(CameraControl* p)
{
    void* out=ptr(p,0x3f0);
    sub_0299ba0(p,out,word(p,0xe4),word(p,0xc8));
    void* dest=g_1589d80[0x180] ? out : g_1589d80;
    void* src=g_1589d80[0x180] ? g_1589d80 : out;
    memcpy(dest,src,0x128);
    memcpy(ptr(dest,0x130),ptr(src,0x130),0x50);
    word(p,0x330)=word(p,0x1c6c);
    at<Unk_Camera8440>(p,0x220).sub_0753eb0();
}

// @func 0x002982a0
void sub_02982a0(Process* p,const void* pos,bool active,float t)
{
    Vec dir=UnkQ_InvRotate(value(p,0x3c0),value(pos));
    value(p,0x1e0)=zero()-norm(_mm_blend_ps(dir,zero(),10),axisZ());
    flag(p,0x1f8)=1;
    indexAt(p,0x1f4)=tick();
    scalar(p,0x1fc)=t>=0 ? t : -1;
    flag(p,0x1f9)=active;
    if (auto* player=GetPlayer(indexAt(p,0xf0))) {
        Locator loc=sub_04a08f0(player);
        sub_0298470(ptr(p,0x1d0),&loc,ptr(p,0x3f0),activeControl(player));
    }
}

// @func 0x0028ee80
int sub_028ee80(void* p,void* probes,int i,float radius)
{
    Vec pos=value(p,0x70)+_mm_setr_ps(0,-0.05f,0,-0.05f);
    Vec d=value(p,0x60)-pos;
    probe(probes,i,pos+norm(d)*splat((radius-radius)+0.05f),d,radius);
    return 1;
}

// @func 0x0028ef40
int sub_028ef40(void* p,void* probes,int i)
{
    auto* player=resolve(p,0x10);
    Vec pos=value(p,0x40);
    if (flag(p,0x94)!=g_115ae20.m_value && !slot<bool>(player,0x3d8)) {
        auto loc=GetLocator(sub_07e05f0(player),Unk_AttachIndex(flag(p,0x94)));
        float h=maximum(loc.m_pos.m[1],world(player)[1]+0.5f);
        pos[1]=scalar(p,0x98)=minimum(maximum(scalar(p,0x98),h-0.07f),h+0.07f);
    }
    probe(probes,i,pos,_mm_setr_ps(0,0.5f,0,0.5f),0.2f);
    return 1;
}

// @func 0x0028f0f0
int sub_028f0f0(void* p,void* probes,int i,void* cam,float radius)
{
    if (!flag(cam,0x1c68)) return 0;
    Vec dir=UnkQ_Rotate(value(cam,0x3c0),value(cam,0x1d0));
    RECON_ASSERT(finite3(dir),"IsFinite(cameraDirXZ)",CAMERA_STRAFE_FILE,"PopulatePhotoModeProbe",0x1c8);
    Vec right=_mm_setr_ps(dir[2],0,-dir[0],-dir[0]);
    right=splat(scalar(p,0xa4))*(right*UnkV_RsqrtNR(UnkV_Dot3(right,right)));
    Vec begin=_mm_blend_ps(value(cam,0x1c00)-value(cam,0x1cb0),value(cam,0x1bf0),13);
    probe(probes,i,begin,zero()-right,radius*1.1f);
    probe(probes,i+1,begin,right,radius*1.1f);
    probe(probes,i+2,begin,axisY()*splat(scalar(p,0x9c)),radius*1.1f);
    probe(probes,i+3,begin,axisY()*splat(scalar(p,0xa0)),radius*1.1f);
    return 4;
}

// @func 0x0028f350
int sub_028f350(void* p,void* probes,int start,int count,float radius)
{
    float distance=scalar(p,0xb0);
    RECON_ASSERT(count&1,"(numProbes & 1u) != 0u",CAMERA_STRAFE_FILE,"PopulateProbesHorizontal",0x1ef);
    Vec d=value(p,0x20)-value(p,0x40);
    float step=count>1 ? 1.f/(count-1) : 1;
    for (int i=0;i<count;++i) {
        Vec q=rotation(value(p,0x80),(2*(i*step)-1)*0.61086524f);
        Vec end=UnkQ_Rotate(q,d)+value(p,0x40)+splat(distance)*UnkQ_Rotate(q,value(p,0x1610));
        Vec begin=sub_028f9f0(p).m;
        probe(probes,start+i,begin,end-begin,radius);
    }
    scalar(p,0x11c)=0.5f;
    scalar(p,0x118)=step;
    indexAt(p,0x114)=count;
    indexAt(p,0x110)=start;
    return count;
}

// @func 0x0028f650
int sub_028f650(void* p,void* probes,int start,int count,Unk_Camera8440* path,float radius,float center)
{
    float distance=scalar(p,0xb0);
    RECON_ASSERT(count&1,"(numProbes & 1u) != 0u",CAMERA_STRAFE_FILE,"PopulateProbesVertical",0x220);
    Vec d=value(p,0x20)-value(p,0x50),up=value(p,0x80);
    V dir=norm(d-up*UnkV_Dot3(d,up));
    float step=count>1 ? 1.f/(count-1) : 1;
    float t=center-0.5f;
    for (int i=0;i<count;++i,t+=step) {
        V sample=path->sub_0754a00(limited(t));
        Vec end=value(p,0x50)+sub_0754de0(sample,at<V>(p,0x50),dir,at<V>(p,0x80)).m;
        Vec begin=sub_028f9f0(p).m;
        end+=splat(distance)*norm(value(p,0x30)-end);
        probe(probes,start+i,begin,end-begin,radius);
    }
    scalar(p,0x154)=center;
    scalar(p,0x150)=step;
    indexAt(p,0x14c)=count;
    indexAt(p,0x148)=start;
    return count;
}

// @func 0x0028fa90
void sub_028fa90(void*,void* probes,void* group)
{
    float best=1,score=0;
    scalar(group,0x28)=best;
    scalar(group,0x2c)=score;
    if (indexAt(group,4)<=0) return;
    float center=scalar(group,0xc);
    auto* debug=ref(group,0x30);
    for (int i=0;i<indexAt(group,4);++i) {
        float hit=scalar(probes,(indexAt(group)+i)*0x90+0x30);
        if (!(hit>=0)) hit=1;
        float offset=i*scalar(group,8)+(center-0.5f)-center;
        float t=limited(fabsf(offset)*2);
        float w=limited(1-t+t*scalar(group,offset>0 ? 0x14 : 0x10));
        w=(1-t)*(w+0.3f*(1-w));
        float distance=hit*w+(1-w);
        float priority=1-powf(t,0.1f);
        if (debug) value(debug,16*i)=_mm_setr_ps(hit,hit*(1-t)+(1-(1-t)),distance,t);
        if (best>distance) {
            scalar(group,0x28)=best=distance;
            if (priority>score) scalar(group,0x2c)=score=priority;
        }
    }
}

// @func 0x00291050
float* sub_0291050(float* out,float* velocity,const V& current,const V& desired,bool turn,bool debug,float dt,float rate)
{
    float to=yaw(desired.m),from=yaw(current.m);
    float d=from-to;
    if (d>=180) d=from-(from+(360-d));
    else d=from-(from-(d<=-180 ? d+360 : d));
    if (turn && current.m[2]*desired.m[0]-current.m[0]*desired.m[2]>0) d=360-d;
    float change=stepSpring(d,*velocity,dt,rate);
    float bound=deltaTime()*720;
    float adjusted=minimum(maximum(change,d-bound),d+bound);
    *out=wrap(to+adjusted);
    if (debug) {
        sprintf(g_158a7b0,"angle des = %.1f deg, cur = %.1f deg [diff = %.3f] new = %.1f deg",to,from,adjusted,*out);
        V white=splat(1);
        ((void(*)(char*,V*,float))sub_051ecf0)(g_158a7b0,&white,0);
    }
    return out;
}

// @func 0x002937f0
V sub_02937f0(void* p,const V* direction,V* out)
{
    Process* obj=resolve(p,0xd0);
    world(obj);
    V result=sub_0299e60(p,obj);
    if (out) *out=result;
    if (slot<bool>(p,0x180) && direction) {
        Vec dir=direction->m;
        Vec right=_mm_setr_ps(dir[2],0,-dir[0],-dir[0]);
        right*=UnkV_RsqrtNR(UnkV_Dot3(right,right));
        value(p,0x1cb0)=axisY()*splat(scalar(p,0x1c80))+right*splat(scalar(p,0x1c7c));
        result.m+=value(p,0x1cb0);
    }
    return result;
}

// @func 0x00294ca0
void sub_0294ca0(void* p,float speed,float rate)
{
    scalar(p,0x30)=fabsf(speed);
    scalar(p,0x20)=speed;
    float t=rate*(1.f/30),decay=damping(t);
    float adjust=(speed*(1.f/30))*(1-decay)/((1+t)*decay-1);
    value(p,0x10)=heading(wrap(yaw(value(p))-adjust));
}

// @func 0x0028ea00
int sub_028ea00(void* p,void* probes,int i,float radius)
{
    float half=radius*0.5f;
    auto* out=ptr(probes,i*0x90);
    scalar(out,0x20)=half;
    Process* cam=resolve(p);
    scalar(p,0x188)=radius+radius;
    Vec top=value(cam,0x1c00)+splat(radius+radius+scalar(out,0x20)+0.15f)*value(p,0x80);
    auto* player=resolve(p,0x10);
    RECON_ASSERT(player,"pPlayer",CAMERA_STRAFE_FILE,"PopulateCeilingProbe",0x17d);
    Vec base=world(player);
    if (slot<bool>(player,0x668)) base=lerp(base,_mm_blend_ps(sub_028f980(cam).m,base,2),0.3f);
    Vec head=slot<Locator>(player,0x258,0xb7483642u).m_pos.m;
    if (flag(p,0x94)!=g_115ae20.m_value && !slot<bool>(player,0x3d8)) {
        auto loc=GetLocator(sub_07e05f0(player),Unk_AttachIndex(flag(p,0x94)));
        head[1]=maximum(loc.m_pos.m[1],world(player)[1]+0.5f);
    }
    Vec up=value(p,0x80);
    Vec start=base+up*_mm_min_ps(UnkV_Dot3(up,head-base),UnkV_Dot3(up,top-base)-splat(half));
    value(out)=start;
    value(out,0x10)=up*UnkV_Dot3(up,top-start);
    return 1;
}

// @func 0x0028de50
void sub_028de50(void* p,Unk_Camera8440* path,const ProbeFilter& filter,float center)
{
    flag(p,0x1630)=0;
    auto* cam=resolve(p);
    value(p,0x1610)=norm(value(p,0x30)-value(p,0x20));
    ProbeFilter main=filter;
    if (flag(cam,0x1c68)) main.mask&=0xfffffffffff875ffull;
    ProbeFilter ceiling={main.mask & 0xfffffffffff855fbull,0x2000,{},0};
    ProbeFilter side=ceiling;
    side.mask|=4;
    auto* probes=ptr(p,0x260);
    float x=scalar(cam,0x3ac),y=scalar(cam,0x3b0);
    float radius=sqrtf(x*x+y*y);
    sub_028ea00(p,probes,0,radius);
    sub_028ee80(p,probes,1,radius);
    sub_028ef40(p,probes,2);
    int start=3+sub_028f0f0(p,probes,3,cam,radius);
    sub_028f350(p,probes,start,11,radius);
    sub_028f650(p,probes,start+11,17,path,radius,center);
    int n=(flag(cam,0x1c68) ? 7 : 3)+indexAt(p,0x114)+17;
    flag(p,0x1630)=n!=0;
    if (!n) return;
    auto* job=(Unk_CastJob*)ptr(p,0x190);
    sub_0936fc0(job,n,1,0x840,4,nullptr,0);
    for (int i=0;i<n;++i) {
        auto* test=ptr(probes,i*0x90);
        sub_0937270(job,i,&at<V>(test),&at<V>(test,0x10),1);
        sub_09372b0(job,i,scalar(test,0x20));
        sub_09375a0(job,i,&main);
    }
    sub_09375a0(job,0,&ceiling);
    sub_09375a0(job,2,&ceiling);
    sub_09375a0(job,5,&side);
    sub_09375a0(job,6,&side);
    sub_09370e0(job,"",0,"",n);
}

// @func 0x00298470
void sub_0298470(void* p,const Locator* loc,void* settings,void* parent)
{
    Vec q=loc->m_rot.m;
    if (parent) q=UnkQ_Mul(UnkQ_Conj(at<BoundFrame>(parent,0xd0).GetLocatorWs().m_rot.m),q);
    Vec d=zero()-value(p,0x10);
    bool absolute=flag(settings,0xfc);
    if (!absolute) d=UnkQ_InvRotate(q,d);
    float lo=scalar(settings,0xf4),hi=scalar(settings,0xf8),mid=(lo+hi)*0.5f;
    float angle=wrap(atan2f(d[0],d[2])*57.29578f-mid);
    Vec result=heading(wrap(mid+minimum(maximum(angle,lo-mid),hi-mid)));
    if (!absolute) result=UnkQ_Rotate(q,_mm_blend_ps(result,d,2));
    result=zero()-result;
    value(p,0x10)=result*UnkV_RsqrtNR(UnkV_Dot3(result,result));
}

// @func 0x002987e0
float sub_02987e0(void* ctx,float t)
{
    void* obj=ref(ctx);
    Vec tangent=sub_0754c20(ptr(obj,0x220),V(zero()),V(axisX()),V(axisY()),t).m;
    Vec u=norm(tangent-curve(obj,t).m,axisZ()),v=value(ctx,0x10);
    Vec d=UnkV_Dot3(u,u);
    if (d[0]<0.001f) return 0;
    return (v-u*(UnkV_Dot3(u,v)*UnkV_RecipNR(d)))[1];
}

// @func 0x00298950
float sub_0298950(float (*fn)(void*,float),void* ctx,U32 iterations,float a,float b,float tolerance)
{
    float lo=minimum(a,b),hi=maximum(a,b);
    auto sign=[](float x){ return x<0 ? -1 : x==0 ? 0 : 1; };
    float fa=fn(ctx,lo),fb=fn(ctx,hi);
    RECON_ASSERT(sign(fa)!=sign(fb),"Sign(fa) != Sign(fb)","../../shared/src\\corelib/math/bisection.h","Solve",0x15);
    for (U32 i=0;i<iterations;++i) {
        float mid=(lo+hi)*0.5f,f=fn(ctx,mid);
        if (fabsf(f)<tolerance || (hi-lo)*0.5f<tolerance) return mid;
        if (sign(fa)==sign(f)) { lo=mid; fa=f; }
        else hi=mid;
    }
    return (lo+hi)*0.5f;
}

// @func 0x00298bc0
void sub_0298bc0(void* p,bool reset,void* settings,float input,float deadzone)
{
    float dt=deltaTime();
    float& speed=scalar(p,0x30);
    if (fabsf(input)<0.5f && reset) speed=scalar(settings,0xe8);
    if (!(fabsf(input)>deadzone) || flag(p,0x28)) return;
    float top=scalar(settings,0xec);
    float step=maximum((top-scalar(settings,0xe8))/scalar(settings,0xf0)*dt,0);
    float diff=top-speed;
    speed=minimum(speed+(diff<0 ? maximum(diff,-step) : minimum(diff,step)),scalar(p,0x38));
    float angle=wrap(-((speed*dt)*input*scalar(settings,0x120)));
    if (flag(&g_1525030,0x35)) angle=wrap(angle*0.5f);
    value(p,0x10)=heading(wrap(angle+yaw(value(p,0x10))));
}

// @func 0x0029a2d0
void sub_029a2d0(void* p,void* update,void* settings,float dt,float deltaYaw)
{
    Vec& current=value(p);
    Vec& target=value(p,0x10);
    current=heading(wrap(yaw(current)+deltaYaw));
    target=heading(wrap(yaw(target)+deltaYaw));
    float rate=scalar(p,0x2c);
    if (rate==-1) {
        float elapsed=(indexAt(update,0x10)-indexAt(p,0x24))/300.f;
        rate=flag(&g_1525030,0x35) ? 10 : scalar(settings,elapsed>1.f/15 ? 0x10c : 0x108);
    }
    if (rate>0) {
        V rot;
        if (sub_0659b40(&rot)) target=norm(_mm_blend_ps(UnkQ_Rotate(rot.m,target),zero(),10));
        float angle;
        sub_0291050(&angle,&scalar(p,0x20),at<V>(p),at<V>(p,0x10),flag(p,0x29),false,dt,rate);
        scalar(p,0x34)=dt>0 ? wrap(yaw(current)-angle)/dt : 0;
        current=heading(angle);
    } else {
        float prev=yaw(current);
        current=target;
        scalar(p,0x34)=dt>0 ? wrap(yaw(target)-prev)/dt : 0;
    }
    if (UnkV_Dot3(current,target)[0]>0.99f) {
        scalar(p,0x2c)=-1;
        at<U16>(p,0x28)=0;
    }
}

// @func 0x00298290
void sub_0298290(void* p,void* update,void* settings,float dt,float deltaYaw)
{
    sub_029a2d0(ptr(p,0x1d0),update,settings,dt,deltaYaw);
}

// @func 0x00299700
U32 sub_0299700(void* p)
{
    if (slot<bool>(p,0x180)) return sub_02951b0(p) ? 0x83efcd3c : 0x718c55d8;
    auto* player=sub_049c950(resolve(p,0xd0));
    const auto& ids=g_158a830[word(p,0xf0)];
    if (!player) return ids.m_idle;
    auto state=[&](U32 key){ return sub_0a7f180(player,key); };
    if (state(0x9a3985af)) return 0x1c7cb999;
    bool flashlight=false;
    if (auto* lamp=slot<Process*>(ref(player,0x1088),0x108,7)) {
        Unk_BoxedValue answer,blank={};
        sub_0a71ca0(&answer,nullptr,0,0xb1e5fa22,lamp->m_pHandle,lamp->field_8c,&blank,&blank,&blank,&blank);
        flashlight=sub_0becf20((BoxedValue*)&answer,false);
    }
    if (state(0xfc5d1b9d)) return 0xbd67b957;
    bool special=state(0xc6766de4)||sub_0a7f1e0(player,0xc6766de4);
    if (flag(player,0x13a9)) return 0xec90a6aa;
    if (state(0xbc9990a7)) {
        if (!slot<Process*>(player,0x7f8) || !slot<bool>(sub_05d5620(slot<Process*>(player,0x7f8)),0x40)) return ids.m_melee;
        special=true;
    }
    if (special) {
        if (U32 id=slot<U32>(ref(player,0x1178),0x50)) return id;
    }
    if (state(0xf60bc7de)||state(0xd5e3b1db)) {
        if (U32 id=slot<U32>(ref(player,0x1190),0xa8)) return id;
    }
    if (slot<bool>(player,0xb68)) {
        U32 id=slot<U32>(ref(player,0x11a8),0x70);
        if (g_158a874) return g_158a874;
        if (id) return id;
    }
    if (slot<bool>(player,0x968)) return 0x50f4aa55;
    if (state(0xd69dcc37)) return 0x9a89f4c0;
    if (state(0x2fd87916)) {
        if (U32 id=slot<U32>(ref(player,0x1180),0xf0)) return id;
    }
    if (state(0x8934fe7e)||state(0x88c59470)) return 0x731a67c2;
    if (state(0xb1b36a3c)) return 0xe676bb46;
    if (sub_02951b0(p)) {
        if (g_158a870) return g_158a870;
        return flashlight ? ids.m_flashlightCrouch : ids.m_crouch;
    }
    if (sub_0295290(p)) return ids.m_sprint;
    if (sub_0295350(p)==0x25a767cf) return ids.m_run;
    if ((state(0x5ec9a3e7)||state(0x6a3a8c4c)) && !flashlight) return ids.m_run;
    return flashlight ? ids.m_flashlight : ids.m_idle;
}

// @func 0x00298df0
Unk_CameraLocation sub_0298df0(void* p,const Unk_CameraLocation& input)
{
    if (!flag(p,0x1c29)) slot<void>(p,0x1a8,&input);
    auto* player=sub_049c950(resolve(p,0xd0));
    int screen=player ? indexAt(player,0x27d4) : 0;
    if (!g_158a680 && !flag(p,0x1c68) && sub_074df10(sub_0748060(screen),0x19d7b399)) return input;
    RECON_ASSERT(flag(p,0x1c28),"m_safePosValid",CAMERA_STRAFE_FILE,"UpdateLocation",0x89a);
    Vec& pos=value(p,0x1bc0);
    V& dir=at<V>(p,0x1be0);
    if (flag(g_156a488,0x352a)) {
        scalar(p,0x6f4)=0;
        scalar(p,0x6fc)=FLT_MAX;
    } else {
        float t=sub_028fd30(ptr(p,0x570),flag(p,0x1c68),scalar(p,0x1bb4),0,scalar(p,0x53c));
        Vec from=sub_028f9f0(ptr(p,0x570)).m-splat(scalar(p,0x620))*norm(value(p,0x1bd0)-pos);
        pos=lerp(from,pos,t);
        scalar(p,0x1bb0)=t;
    }
    RECON_ASSERT(finite3(pos),"IsFinite(m_preparedCameraPos)",CAMERA_STRAFE_FILE,"UpdateLocation",0x8bd);
    RECON_ASSERT(finite3(dir.m),"IsFinite(m_preparedCameraDir)",CAMERA_STRAFE_FILE,"UpdateLocation",0x8be);
    V up=slot<V>(p,0x240,false);
    V rot=sub_0c6e230(dir,up,true);
    auto& additives=at<Unk_Camera1f4>(p,0x3b8);
    Locator loc=additives.sub_0750310(indexAt(p,0xf0),Locator(pos,rot.m),1,true);
    return Unk_CameraLocation(loc,additives.sub_0750650(indexAt(p,0xf0),scalar(p,0x438),1));
}

// @func 0x00299220
void sub_0299220(void* p,void* update)
{
    int screen=indexAt(p,0xf0);
    auto* player=GetPlayer(screen);
    if (!player) return;
    auto aim=[&]() { return ref(player,0x11b0); };
    auto camera=[&]() { return (Unk_RenderCamera*)sub_0aa82a0(screen); };
    float& x=scalar(p,0x1c34);
    float& y=scalar(p,0x1c38);
    if (!flag(update,0x50)||!slot<bool>(aim(),0x78)) {
        x=word(&g_179f820,8)*0.5f;
        y=word(&g_179f820,12)*0.5f;
        memset(ptr(p,0x1c2c),0,8);
        at<U16>(p,0x1c50)=0;
        return;
    }
    V point=slot<V>(aim(),0x60);
    float sx,sy;
    if (!sub_0aad820(camera(),&sx,&sy,(Unk_Vec4f*)&point)) { sx=640; sy=360; }
    if (flag(p,0x1c50)) {
        float a,b;
        if (sub_0aad820(camera(),&a,&b,(Unk_Vec4f*)ptr(p,0x1c40))) { x=a; y=b; }
    }
    if (flag(p,0x1c51)&&!slot<bool>(aim(),0x30)) {
        float dt=GetProcessDeltaTime();
        x=sx+stepSpring(x-sx,scalar(p,0x1c2c),dt,20);
        y=sy+stepSpring(y-sy,scalar(p,0x1c30),dt,20);
    } else { x=sx; y=sy; }
    if (slot<bool>(aim(),0x80)) {
        float a[3],b[3];
        sub_0aadb50(camera(),a,b,x,y);
        value(p,0x1c40)=_mm_setr_ps(a[0],a[1],a[2],a[1])+splat(100)*_mm_setr_ps(b[0],b[1],b[2],b[1]);
        flag(p,0x1c50)=1;
    } else flag(p,0x1c50)=0;
    float blend=minimum(1,scalar(p,0x1c54)+scalar(update,0x74));
    sub_0610e40((Unk_GameHud*)ptr(g_1512a10,screen*0x5f0),x,y);
    auto& target=g_15e1f70[screen];
    target.sub_04b8cc0(slot<bool>(aim(),0x68));
    target.sub_04b8ce0(slot<bool>(aim(),0x80));
    target.sub_04b8d00(slot<bool>(aim(),0x70));
    sub_029bf40(screen,false,false,slot<ProcessWeaponBase*>(player,0x718),blend);
    flag(p,0x1c51)=1;
}

// @func 0x00294e00
void sub_0294e00(void* p)
{
    auto* previous=resolve(p,0x1c58);
    float t=1;
    if (previous) {
        U32 type=word(&g_158a688,0x14);
        bool strafe=(at<U64>(ref(previous,0x38),0x20+8*(type/64))>>(type%64))&1;
        if (!strafe || scalar(previous,0x1bb0)<0.99f) {
            sub_074a020(indexAt(p,0xf0));
            Vec oldPos=sub_074a020(indexAt(p,0xf0)).m_pos.m;
            Vec pos=value(p,0x1bc0);
            Vec from=sub_028f980(p).m-splat(scalar(g_181a770,0x20))*norm(value(p,0x1bd0)-pos);
            t=clamp(length3(oldPos-from)*UnkV_RecipNR(length3(pos-from)))[0];
        }
    }
    scalar(p,0x1bb0)=t;
    sub_028dd50(ptr(p,0x570),t);
}

// @func 0x00295450
V sub_0295450(void* p,const V& a,const V& b,const V& axis)
{
    Process* player=sub_049c950(resolve(p,0xd0));
    float distance=scalar(p,0x4cc);
    if (player && flag(p,0x4d1)) {
        auto* mode=sub_0472b10(ptr(player,0x2528));
        float t=limited(length3(value(player,0x230))[0]/scalar(mode,0x10));
        float base=scalar(p,0x4d4);
        distance=minimum(maximum(distance*t+base*(1-t),minimum(base,distance)),maximum(base,distance));
    }
    Vec d=a.m-b.m;
    Vec side=norm(_mm_setr_ps(d[2],0,-d[0],-d[0]));
    if (player) slot<void>(ref(player,0x1190),0x60);
    if (!word(p,0x3e0)||flag(p,0x548)) distance=-distance;
    float limit=scalar(p,0x504);
    distance*=1-limited((length3(d)[0]-limit)/-limit);
    if (slot<bool>(p,0x180)) distance=0;
    float& offset=scalar(p,0x21c);
    offset=offset==FLT_MAX ? distance : distance+stepSpring(offset-distance,scalar(p,0x218),deltaTime(),10);
    return splat(offset)*(flag(p,0x4d0) ? axis.m : side);
}

// @func 0x002958a0
void sub_02958a0(void* p,const V& direction,const V& anchor)
{
    auto* player=sub_049c950(resolve(p,0xd0));
    Vec offset=value(p,0x520);
    RECON_ASSERT(player,"pPlayer",CAMERA_STRAFE_FILE,"CalcCameraSafePos",0x6a4);
    Locator loc=slot<Locator>(p,0x270,player);
    if (flag(&g_1525030,0x22)) {
        Vec v=UnkQ_InvRotate(loc.m_rot.m,value(sub_0aa82a0(word(p,0xf0)),0x230)-loc.m_pos.m);
        sub_0c84610(2);
        sub_0c84640("currentCamPos in align space =  (%g, %g, %g)\n",v[0],v[1],v[2]);
        sub_0c84610(2);
        sub_0c84640("currentSafePos in align space = (%g, %g, %g)\n",offset[0],offset[1],offset[2]);
    }
    Vec point=sub_049fbf0(player,V(UnkQ_Rotate(loc.m_rot.m,offset)+loc.m_pos.m)).m;
    if (flag(p,0x1c68)) point=_mm_blend_ps(value(p,0x1bf0),point,2);
    point[1]+=limited(direction.m[1])*scalar(p,0x620);
    Vec base=anchor.m;
    Vec q=yawRotation(at<BoundFrame>(player,0xd0).GetLocatorWs().m_rot.m);
    Vec turn=between(flat(UnkQ_Rotate(q,axisZ())),flat(direction.m));
    Vec& raw=value(p,0x1c00);
    if (flag(p,0x1c68)) raw=point+value(p,0x1cb0);
    else if (g_151a428) raw=_mm_blend_ps(base,point,2)+UnkQ_Rotate(turn,_mm_blend_ps(point-base,zero(),10));
    else raw=point;
    float target=minimum(scalar(p,0x6f4)+scalar(p,0x6f8),0);
    float& adjust=scalar(p,0x1c14);
    if (flag(p,0x1c28)) {
        float blend=limited(powf(scalar(p,0x1bb0),1.f/3));
        float rate=target<adjust ? 100 : blend+50*(1-blend);
        I16 sign=target<adjust ? 1 : -1;
        if (at<I16>(p,0x1c24)!=sign) scalar(p,0x1c20)=0;
        at<I16>(p,0x1c24)=at<I16>(p,0x1c26);
        at<I16>(p,0x1c26)=sign;
        adjust=target+stepSpring(adjust-target,scalar(p,0x1c20),scalar(p,0x1bb4),rate);
    } else {
        adjust=target;
        flag(p,0x1c28)=1;
    }
    RECON_ASSERT(finite3(raw),"IsFinite(m_rawSafePosWs)",CAMERA_STRAFE_FILE,"CalcCameraSafePos",0x6fb);
    RECON_ASSERT(finite3(value(p,0x1c10)),"IsFinite(m_safePosCeilingAdjust)",CAMERA_STRAFE_FILE,"CalcCameraSafePos",0x6fc);
}

// @func 0x00293b00
void sub_0293b00(void* p,const V& dir,bool yawOnly)
{
    Vec horizontalDir=norm(_mm_blend_ps(dir.m,zero(),10),axisZ());
    value(p,0x1d0)=value(p,0x1e0)=zero()-UnkQ_InvRotate(value(p,0x3c0),horizontalDir);
    if (yawOnly) return;
    Vec up=slot<V>(p,0x240,false).m;
    Vec wanted=UnkQ_InvRotate(between(axisY(),up),dir.m);
    Vec forward=UnkQ_Rotate(value(p,0x3c0),value(p,0x1d0));
    Vec side=norm(cross(slot<V>(p,0x240,false).m,forward),axisZ());
    wanted-=side*UnkV_Dot3(side,wanted);
    CurveTarget ctx={p,UnkQ_InvRotate(sub_0c6e0b0(V(zero()-side)).m,wanted)};
    float a=sub_02987e0(&ctx,0),b=sub_02987e0(&ctx,1);
    float t=differentSign(a,b) ? sub_0298950(sub_02987e0,&ctx,16,0,1,0) : (dir.m[1]>0 ? 0.f : 1.f);
    scalar(p,0x380)=scalar(p,0x340)=t;
}

// @func 0x00294340
void sub_0294340(void* p,const V& position)
{
    Vec base=sub_02937f0(p,nullptr,nullptr).m;
    Vec d=_mm_blend_ps(position.m-base,zero(),10);
    float ratio=UnkV_RecipNR(length3(d))[0]*scalar(p,0x4cc);
    float angle=asinf(ratio<=1 ? maximum(ratio,-1) : 1);
    Vec dir=UnkQ_Rotate(rotation(axisY(),angle),norm(d,axisZ()));
    value(p,0x1d0)=value(p,0x1e0)=zero()-dir;
    Vec side=cross(dir,axisY());
    base+=splat(scalar(p,0x4cc))*(side*UnkV_RsqrtNR(UnkV_Dot3(side,side)));
    Vec forward=UnkQ_Rotate(value(p,0x3c0),value(p,0x1d0));
    Vec axis=norm(cross(axisY(),forward),axisZ());
    Vec delta=position.m-base;
    Vec target=base+(delta-axis*UnkV_Dot3(axis,delta));
    CurveTarget ctx={p,UnkQ_InvRotate(sub_0c6e0b0(V(zero()-axis)).m,target-base)};
    float a=sub_029a100(&ctx,0),b=sub_029a100(&ctx,1);
    float t=differentSign(a,b) ? sub_0298950(sub_029a100,&ctx,16,0,1,0) : (fabsf(a)<fabsf(b) ? 0.f : 1.f);
    scalar(p,0x380)=scalar(p,0x340)=t;
}

// @func 0x0028fd30
float sub_028fd30(void* p,bool photo,float dt,float,float response)
{
    auto* cam=resolve(p);
    int now=tick();
    auto* probes=ptr(p,0x260);
    float& amount=scalar(p,0x180);
    float target=1,priority=0,rate=50;
    if (!flag(p,0x1630)) {
        amount=1;
        scalar(p,0x18c)=FLT_MAX;
    } else {
        sub_092a5c0((Unk_CastJob*)ptr(p,0x190),(Unk_CastProbe90*)probes,flag(cam,0x1c68) ? 35 : 31);
        V plane;
        if (sub_02f3f80(g_158bf10,&plane)) {
            auto clip=[&](int i) {
                auto* test=ptr(probes,i*0x90);
                Vec start=value(test),dir=value(test,0x10);
                float& hit=scalar(test,0x30);
                Vec dot=UnkV_Dot3(plane.m,norm(dir));
                if (dot[0]>=0) return;
                float r=scalar(test,0x20);
                if (fabsf(-plane.m[3]-UnkV_Dot3(plane.m,start)[0])<=r) { hit=0; return; }
                Vec length=length3(dir);
                if (length[0]<0.001f) return;
                V projected,intersection;
                V planePoint=plane.m*(zero()-UnkV_Splat3(plane.m));
                Vec t=sub_0924c90(planePoint,plane,at<V>(test),V(dir+start),&projected,&intersection).m;
                Vec dist=length*t+UnkV_RecipNR(dot)*splat(r);
                if (_mm_movemask_ps(_mm_cmplt_ps(dist,length))!=15) return;
                float fraction=length[0]>1.e-6f ? (dist*UnkV_RecipNR(length))[0] : 0;
                if (hit<0 || hit>fraction) hit=fraction;
            };
            for (int i=0;i<(flag(cam,0x1c68) ? 7 : 3);++i) clip(i);
            for (int n=0;n<2;++n) {
                auto* group=ptr(p,0x110+n*0x38);
                for (int i=0;i<indexAt(group,4);++i) clip(indexAt(group)+i);
            }
        }
        auto fraction=[&](int i) {
            float t=scalar(probes,i*0x90+0x30);
            return t>=0 ? t : 1.f;
        };
        if (photo) {
            scalar(p,0x184)=0;
            scalar(p,0x18c)=FLT_MAX;
            sub_028fcb0(p,probes,ptr(p,0x110));
            target=scalar(p,0x138);
            priority=0.99f;
            scalar(cam,0x1c9c)=-minimum(fraction(3),1)*scalar(p,0xa4);
            scalar(cam,0x1ca0)=minimum(fraction(4),1)*scalar(p,0xa4);
            scalar(cam,0x1ca4)=minimum(fraction(5),1)*scalar(p,0x9c);
            scalar(cam,0x1ca8)=minimum(fraction(6),1)*scalar(p,0xa0);
        } else {
            Vec dir=value(p,0x270);
            scalar(p,0x184)=-((1-fraction(0))*length3(dir)[0]);
            scalar(p,0x18c)=FLT_MAX;
            if (scalar(p,0x290)>=0) {
                Vec hit=value(p,0x260)+dir*splat(fraction(0));
                scalar(p,0x18c)=hit[1];
                if (auto* player=sub_049c950(resolve(cam,0xd0))) scalar(p,0x18c)=(hit-world(player))[1];
            }
            float blend=1-fraction(1);
            float& weight=scalar(p,0xa8);
            weight=blend+stepSpring(weight-blend,scalar(p,0xac),dt,blend>weight ? 30 : 10);
            float t=limited((weight-0.2f)*2);
            if (scalar(p,0x3b0)>=0) {
                float h=limited((scalar(p,0x3b0)-1)*-2);
                float v=limited((scalar(p,0x154)-0.4f)/0.6f);
                t+=limited(h+(1-h)*0.5f)*(v*1.5f+(1-v)*0.9f);
            }
            if (t>0) {
                t=minimum(t,1);
                float nearDistance=t*0.05f+(1-t)*0.24f;
                I32 duration=20;
                sub_0bca690(0xec663650,&scalar(g_181a770,0x20),&nearDistance,10,&duration,1);
            }
            for (int i=0;i<2;++i) {
                auto* group=ptr(p,0x110+i*0x38);
                for (int j=0;j<2;++j) {
                    float& w=scalar(group,0x10+4*j);
                    float wanted=now-indexAt(cam,0x398+8*i+4*j)<11 ? 1 : 0;
                    bool rising=wanted>w;
                    w=directedSpring(w,wanted,ptr(group,0x18+8*j),dt,rising ? 5 : 2,rising);
                }
                sub_028fa90(p,probes,group);
            }
            bool vertical=scalar(p,0x13c)==scalar(p,0x174) ? scalar(p,0x170)<=scalar(p,0x138) : scalar(p,0x13c)<=scalar(p,0x174);
            target=scalar(p,vertical ? 0x170 : 0x138);
            priority=scalar(p,vertical ? 0x174 : 0x13c);
            float w=limited(priority);
            rate=w*50+(1-w)*response;
        }
    }
    bool retract=target<=amount||slot<bool>(cam,0x180);
    if (retract) {
        if (priority>=1) rate=150;
        indexAt(p,0x1628)=now;
        scalar(p,0x162c)=0.2f;
    } else {
        float elapsed=minimum((now-indexAt(p,0x1628))/300.f,(now-indexAt(cam,0x390))/300.f);
        float w=limited(elapsed*0.5f);
        float next=(now-indexAt(cam,0x38c))/300.f<1.f/15 ? response : w*response+(1-w)*0.2f;
        float& recovery=scalar(p,0x162c);
        if (recovery==-1 || next>recovery) recovery=next;
        rate=recovery;
    }
    amount=limited(directedSpring(amount,target,ptr(p,0x1620),dt,rate,retract));
    return amount;
}

// @func 0x00297440
void sub_0297440(void* p,void* input)
{
    U32 screen=word(p,0xf0);
    Character* player=GetPlayer(screen);
    if (!player || (flag(p,0x1c68)&&word(g_158bf10,0x78))) return;
    if (sub_02f0ba0(g_158bf10)&&g_158bf10[0xd8]&&!sub_02f0b00(g_158bf10,0,false)) return;
    int now=tick();
    auto* time=ptr(g_156a480,0x1b0);
    Vec stick=sub_07be3d0((Unk_PlayerJoypad*)ptr(player,0x1cb0),0).m;
    if (UnkV_Dot3(stick,stick)[0]>=0.5f) indexAt(p,0x38c)=now;
    auto* zoom=ptr(p,0x1c6c);
    if (flag(p,0x1c68)) {
        auto* cfg=sub_0bc4c30(0x9353ed16);
        if (!word(g_158bf10,0x78)) {
            auto* pad=(Unk_Joypad*)ptr(g_156a480,0x830+(word(player,0x27d4)+4)*0x310);
            float step=sub_0a44b40(pad,0x0eb20a69,false) ? -1 : sub_0a44b40(pad,0xfe6e6c4b,false) ? 1 : 0;
            sub_02f01d0(zoom,time,step*scalar(cfg,0xe64),scalar(cfg,0xe6c),scalar(cfg,0xe70));
            float dx=scalar(cfg,0xe4c)*scalar(input)*deltaTime(),dy=scalar(cfg,0xe4c)*scalar(input,4)*deltaTime();
            scalar(p,0x1c90)=0;
            scalar(p,0x1c88)=maximum(minimum(scalar(p,0x1c88)+dx,scalar(p,0x1ca0)),scalar(p,0x1c9c));
            scalar(p,0x1c8c)=maximum(minimum(scalar(p,0x1c8c)-dy,scalar(p,0x1ca8)),scalar(p,0x1ca4));
            if (sub_0a44b40(pad,0x24dc5f68,false)) {
                scalar(p,0x1c88)=scalar(p,0x1c8c)=scalar(p,0x1c90)=0;
                scalar(p,0x1c70)=1;
            }
        }
        sub_02f0200(zoom,time,scalar(cfg,0xe68));
        scalar(g_158bf10,0x100)=scalar(zoom);
        for (int i=0;i<2;++i) {
            float& cur=scalar(p,0x1c7c+4*i);
            float target=scalar(p,0x1c88+4*i);
            cur=target+stepSpring(cur-target,scalar(p,0x1c94+4*i),deltaTime(),scalar(cfg,0xe50));
        }
        memcpy(ptr(g_158bf10,0x104),ptr(p,0x1c7c),12);
    } else sub_02f01b0(zoom,1);
    float x=sub_0753620(input,screen),y=sub_0753650(input,screen);
    int elapsed=tick()-indexAt(p,0x3b4);
    bool locked=slot<bool>(ref(player,0x1190),0xb8);
    float rate=flag(&g_1525030,0x35) ? 10 : scalar(p,0x4f4);
    float& pitchInput=scalar(p,0x210);
    pitchInput=y+stepSpring(pitchInput-y,scalar(p,0x214),deltaTime(),rate);
    auto* config=g_15198f8.sub_0072830();
    float delay=scalar(config,0x14);
    float& pitch=scalar(p,0x380);
    if (delay>=0) {
        float angle=asinf(scalar(p,0x1be4))*57.29578f;
        if (!flag(p,0x370) && (now-indexAt(p,0x390))/300.f>delay && scalar(input)!=0 && scalar(input,4)!=0) {
            bool high=angle>scalar(config,0x1c);
            if (high || angle<scalar(config,0x24)) {
                float s=_FSin(scalar(config,high ? 0x20 : 0x28)*0.017453292f,0);
                flag(p,0x370)=1;
                scalar(p,0x374)=0.5f;
                CurveTarget ctx={p,_mm_setr_ps(-sqrtf(1-s*s),s,0,s)};
                float a=sub_02987e0(&ctx,0),b=sub_02987e0(&ctx,1);
                scalar(p,0x374)=differentSign(a,b) ? sub_0298950(sub_02987e0,&ctx,16,0,1,0) : (fabsf(a)<fabsf(b) ? 0.f : 1.f);
            }
        }
        float target=scalar(p,0x374);
        if (flag(p,0x370)&&fabsf(target-pitch)>0.001f)
            scalar(p,0x340)=pitch=target+stepSpring(pitch-target,scalar(p,0x378),deltaTime(),scalar(config,0x18));
    }
    if (!locked) {
        float weight=limited((elapsed/300.f-0.1f)/0.4f);
        if (!flag(p,0x370)&&fabsf(pitchInput)>0.01f) {
            float delta=weight*(pitchInput*(scalar(p,0x4f0)*deltaTime())*scalar(p,0x514));
            scalar(p,0x340)=pitch=sub_0754610(ptr(p,0x220),pitch,delta);
        }
        auto* state=ptr(p,0x1d0);
        sub_0298bc0(state,x*x+y*y<=0.81f,ptr(p,0x3f0),x*weight,0.01f);
        Locator loc=sub_04a08f0(player);
        sub_0298470(state,&loc,ptr(p,0x3f0),activeControl(player));
    }
    float& strength=scalar(p,0x3a8);
    if (locked || (x==0 && y==0)) {
        strength=0;
        indexAt(p,0x394)=now;
    } else {
        indexAt(p,0x390)=now;
        flag(p,0x370)=0;
        if (x<0) indexAt(p,0x39c)=now;
        if (x>0) indexAt(p,0x398)=now;
        if (y<0) indexAt(p,0x3a0)=now;
        if (y>0) indexAt(p,0x3a4)=now;
        if (now-indexAt(p,0x394)>int(scalar(p,0x50c)*300) && scalar(p,0x508)>0) {
            float step=maximum(deltaTime()*(1/scalar(p,0x508)),0);
            strength+=strength>1 ? maximum(1-strength,-step) : minimum(1-strength,step);
        }
    }
    sub_0bca190(&scalar(g_1a85e50,screen*0x1110+0xd60),&strength,100,p,1);
}

// @func 0x002961a0
void sub_02961a0(CameraControl* p,void* input)
{
    bool prepared=flag(p,0x1c29);
    flag(p,0x1c29)=1;
    float& dt=scalar(p,0x1bb4);
    dt=deltaTime();
    auto* player=sub_049c950(resolve(p,0xd0));
    auto* joy=player ? (Unk_PlayerJoypad*)ptr(player,0x1cb0) : nullptr;
    float& distance=scalar(p,0x620);
    if ((player && (sub_07be490(joy,0)>0 || sub_07be490(joy,1)>0)) || scalar(g_181a770,0x20)>distance) {
        float target=scalar(g_181a770,0x20);
        distance=target+stepSpring(distance-target,scalar(p,0x624),dt,5);
    }
    sub_02934f0(p);
    sub_0293700(p);
    if (!player) return;
    if (!g_158a680 && !flag(p,0x1c68) && sub_074df10(sub_0748060(indexAt(p,0xf0)),0x19d7b399)) return;
    auto* parent=activeControl(player);
    V orientation=parent ? at<BoundFrame>(parent,0xd0).GetLocatorWs().m_rot.m : identity();
    at<V>(p,0x3c0)=sub_0bf7c90(&at<V>(p,0x3d0),at<V>(p,0x3c0),orientation,dt,scalar(p,0x560));
    if (parent && word(parent,0xa8)==0xac8694cb) {
        flag(p,0x42)|=2;
        flag(p,0xe8)|=4;
        sub_02f0b50(g_158bf10,false,false,false);
    }
    sub_0297440(p,ptr(input,0x54));
    BoundFrame& frame=at<BoundFrame>(player,0xd0);
    Vec prev=UnkQ_Rotate(value(p,0x360),axisZ());
    Vec cur=UnkQ_Rotate(frame.GetLocatorWs().m_rot.m,axisZ());
    float angle=acosf(minimum(maximum(UnkV_Dot3(prev,cur)[0],-1),1));
    RECON_ASSERT(finite3(splat(angle)),"IsFinite(updateYawDelta)",CAMERA_STRAFE_FILE,"Prepare",0x731);
    Vec right=UnkQ_Rotate(value(p,0x360),axisX());
    cur=UnkQ_Rotate(frame.GetLocatorWs().m_rot.m,axisZ());
    if (UnkV_Dot3(right,cur)[0]<0) angle=-angle;
    at<Locator>(p,0x350)=frame.GetLocatorWs();
    sub_029a2d0(ptr(p,0x1d0),ptr(g_156a480,0x1b0),ptr(p,0x3f0),dt,angle*g_158a684*57.29578f);
    V dir=UnkQ_Rotate(value(p,0x3c0),value(p,0x1d0));
    RECON_ASSERT(finite3(dir.m),"IsFinite(cameraDirXZ)",CAMERA_STRAFE_FILE,"Prepare",0x740);
    V base=sub_02937f0(p,&dir,&at<V>(p,0x1bf0));
    float& pitch=scalar(p,0x340);
    float target=scalar(p,0x380);
    pitch=target+stepSpring(pitch-target,scalar(p,0x37c),dt,5);
    V look=sub_0754c20(ptr(p,0x220),base,dir,V(axisY()),pitch);
    V pos=sub_0293a70(p,base,dir,pitch,1);
    V axis=UnkQ_Rotate(yawRotation(frame.GetLocatorWs().m_rot.m),axisX());
    V side=sub_0295450(p,look,pos,axis);
    Vec origin=base.m;
    Vec upRotation=between(axisY(),slot<V>(p,0x240,false).m);
    auto transform=[&](Vec v) { return base.m+UnkQ_Rotate(upRotation,UnkQ_InvRotate(identity(),v-origin)); };
    Vec anchor=transform(base.m);
    look.m=transform(look.m);
    pos.m=transform(pos.m);
    side.m=UnkQ_Rotate(upRotation,UnkQ_InvRotate(identity(),side.m));
    value(p,0x1be0)=norm(look.m-pos.m,axisZ());
    value(p,0x1bd0)=look.m+side.m;
    value(p,0x1bc0)=side.m+pos.m;
    sub_02958a0(p,V(norm(value(p,0x1bd0)-value(p,0x1bc0))),V(anchor));
    V up=slot<V>(p,0x240,false);
    Vec shifted=anchor+side.m;
    if (!prepared) {
        assign(p,0x570,(Process*)p);
        sub_0294e00(p);
    }
    if (flag(g_156a488,0x352a)) return;
    assign(p,0x580,player);
    value(p,0x590)=value(p,0x1bc0);
    value(p,0x5a0)=value(p,0x1bd0);
    value(p,0x5b0)=anchor;
    value(p,0x5c0)=shifted;
    Vec safePos=sub_028f980(p).m;
    value(p,0x5d0)=safePos;
    value(p,0x5e0)=_mm_blend_ps(lerp(anchor,safePos,0.25f),safePos+splat(0.1f),2);
    value(p,0x5f0)=up.m;
    scalar(p,0x600)=scalar(p,0x1bb0);
    ProbeFilter filter=slot<ProbeFilter>(p,0x260);
    sub_028de50(ptr(p,0x570),&at<Unk_Camera8440>(p,0x220),filter,pitch);
}

// @func 0x00291a60
Unk_CameraBlend sub_0291a60(CameraControl* p,const Unk_CameraStartInfo& info)
{
    auto* cfg=sub_0bc4c30(0x9353ed16);
    flag(p,0x1c68)=flag(&info,0x58);
    auto applyMode=[&]() { flag(p,0xe8)=(flag(p,0xe8)&0xfd)|(flag(p,0x1c68)<<1); };
    applyMode();
    sub_02f01b0(ptr(p,0x1c6c),flag(p,0x1c68) ? scalar(g_158bf10,0x100) : 1);
    U32 mode=flag(p,0x1c68) ? slot<U32>(p,0x268) : 0;
    memcpy(ptr(p,0x1c88),ptr(g_158bf10,0x104),12);
    memcpy(ptr(p,0x1c7c),ptr(g_158bf10,0x104),12);
    value(p,0x1cb0)=zero();
    scalar(p,0x614)=scalar(cfg,0xe54);
    scalar(p,0x60c)=scalar(cfg,0xe58);
    scalar(p,0x610)=scalar(cfg,mode==0x9d857a56 ? 0xe60 : 0xe5c);
    scalar(p,0x1c9c)=-scalar(p,0x614);
    scalar(p,0x1ca0)=scalar(p,0x614);
    scalar(p,0x1ca4)=scalar(p,0x60c);
    scalar(p,0x1ca8)=scalar(p,0x610);
    p->sub_0742b10(info);
    applyMode();
    assign(p,0xd0,resolve(&info,0x40));
    flag(p,0xe8)|=8;
    scalar(p,0x210)=scalar(p,0x214)=scalar(p,0x218)=scalar(p,0x388)=scalar(p,0x37c)=0;
    flag(p,0x370)=flag(p,0x1c28)=flag(p,0x1c29)=0;
    value(p,0x1c10)=zero();
    scalar(p,0x1c20)=0;
    scalar(p,0x1bb0)=1;
    sub_028dc40(ptr(p,0x570),(NdGameObject*)resolve(p,0xd0));
    for (int i=0x38c;i<=0x3a4;i+=4) word(p,i)=0xc0000000;
    scalar(p,0x3a8)=0;
    scalar(p,0x1bb4)=0.001f;
    value(p,0x1bc0)=_mm_setr_ps(0,1,0,1);
    value(p,0x1bd0)=zero();
    value(p,0x1be0)=_mm_setr_ps(0,-1,0,-1);
    word(p,0x3b4)=0xc0000000;
    word(p,0x1cc)=slot<U32>(p,0x268);
    U32& id=word(p,0xe4);
    id=sub_028d5d0(word(p,0x1cc),sub_049c950(resolve(p,0xd0)));
    EntitySpawner *spawn=nullptr,*target=nullptr;
    bool preserve=false;
    if (word(&info,4)) spawn=sub_07a0730(g_1524a70.field_48,word(&info,4));
    if (spawn) {
        auto* table=(Unk_EntityDbTable*)ref(spawn,0x68);
        if (auto* v=sub_079ea80(table,0x6e0e10c1)) id=sub_079eba0(v,&id);
        I32 def=0;
        if (auto* v=sub_079ea80(table,0x4c4a6999)) preserve=sub_079eb40(v,&def)!=0;
        U32 none=0;
        if (auto* v=sub_079ea80(table,0x9bb8717f)) {
            U32 targetId=sub_079eba0(v,&none);
            if (targetId) target=sub_07a0730(g_1524a70.field_48,targetId);
        }
    }
    scalar(p,0x1c34)=word(&g_179f820,8)*0.5f;
    scalar(p,0x1c38)=word(&g_179f820,12)*0.5f;
    memset(ptr(p,0x1c2c),0,8);
    at<U16>(p,0x1c50)=0;
    sub_02934f0(p);
    sub_0293700(p);
    scalar(p,0x330)=scalar(p,0x1c6c);
    sub_0753e70(ptr(p,0x220),ptr(p,0x450),ptr(g_1589d80,0x60));
    int screen=indexAt(p,0xf0);
    auto* previous=sub_0748420(sub_0748060(screen),false);
    assign(p,0x1c58,(Process*)previous);
    Vec rot;
    if (previous) rot=sub_074a020(screen).m_rot.m;
    else if (flag(&info,0x50)) rot=value(&info,0x30);
    else if (resolve(&info,0x40)) {
        auto* obj=resolve(&info,0x40);
        rot=obj ? yawRotation(at<BoundFrame>(resolve(&info,0x40),0xd0).GetLocatorWs().m_rot.m) : identity();
    } else rot=sub_074a020(screen).m_rot.m;
    auto* focus=resolve(p,0xd0);
    RECON_ASSERT(focus,"pFocusGo",CAMERA_STRAFE_FILE,"CameraStart",0x52f);
    auto* parent=activeControl(focus);
    value(p,0x3c0)=parent ? at<BoundFrame>(parent,0xd0).GetLocatorWs().m_rot.m : identity();
    value(p,0x3d0)=zero();
    if (parent && word(parent,0xa8)==0xac8694cb) {
        flag(p,0x42)|=2;
        flag(p,0xe8)|=4;
        sub_02f0b50(g_158bf10,false,false,false);
    }
    auto was=[&](Unk_TypeRecord& type) {
        U32 bit=word(&type,0x14);
        return previous && ((at<U64>(ref(previous,0x38),0x20+8*(bit/64))>>(bit%64))&1);
    };
    Vec forward=UnkQ_Rotate(rot,axisZ());
    value(p,0x1d0)=value(p,0x1e0)=UnkQ_InvRotate(value(p,0x3c0),zero()-forward);
    scalar(p,0x21c)=FLT_MAX;
    scalar(p,0x1c54)=0;
    scalar(p,0x380)=0.5f;
    if (was(g_158a688)&&!flag(p,0x1c68)) {
        scalar(p,0x380)=scalar(previous,0x340);
        memcpy(ptr(p,0x1d0),ptr(previous,0x1d0),0x3c);
        scalar(p,0x37c)=scalar(previous,0x37c);
        memcpy(ptr(p,0x1c34),ptr(previous,0x1c34),8);
        value(p,0x1c40)=value(previous,0x1c40);
        at<U16>(p,0x1c50)=at<U16>(previous,0x1c50);
        scalar(p,0x1c54)=scalar(previous,0x130);
    }
    float initial=scalar(&info,0x54);
    if (initial>=0) scalar(p,0x380)=initial;
    float pitch=scalar(p,0x340)=scalar(p,0x380);
    V dir=UnkQ_Rotate(value(p,0x3c0),value(p,0x1d0));
    V base=sub_02937f0(p,&dir,&at<V>(p,0x1bf0));
    at<V>(p,0x1bd0)=sub_0754c20(ptr(p,0x220),base,dir,V(axisY()),pitch);
    at<V>(p,0x1bc0)=sub_0293a70(p,base,dir,pitch,1);
    value(p,0x1be0)=norm(value(p,0x1bd0)-value(p,0x1bc0),axisZ());
    auto blend=[](int ticks) {
        Unk_CameraBlend out;
        out.m_time.m_value=ticks;
        out.m_curve=2;
        return out;
    };
    auto* player=sub_049c950(focus);
    if (player) {
        at<Locator>(p,0x350)=at<BoundFrame>(player,0xd0).GetLocatorWs();
        word(p,0x3e0)=g_158a9a4[screen];
        auto* config=sub_074dce0(sub_0748060(screen),false).m_p;
        if (!g_15f5110[0x252]&&(config==g_1512d48||config==g_1512b40)) {
            Vec facing=UnkQ_Rotate(sub_074a020(screen).m_rot.m,axisZ());
            sub_0293b00(p,V(facing),initial>=0);
        } else if (config==g_1512d20||config==g_1512d48||config==g_1512d58) {
            sub_0294340(p,sub_0510f10(ref(player,0x1090)));
            if (config==g_1512d48) indexAt(p,0x3b4)=tick();
        } else if (!previous || (initial<0&&!was(g_158a688))) sub_0293b00(p,V(forward),initial>=0);
        if (config==g_1512d20) {
            float seconds=scalar(ref(&g_1524a70,0x78),0xc0);
            if (seconds>0) return blend(int(seconds*300));
        }
        if (spawn && target) sub_0294340(p,sub_0796fb0(target).GetLocatorWs().m_pos);
        else if (spawn&&!preserve) {
            Vec facing=UnkQ_Rotate(sub_0796fb0(spawn).GetLocatorWs().m_rot.m,axisZ());
            sub_0293b00(p,V(facing),false);
        }
    }
    if (was(g_158a9d8)) {
        if (auto* dc=sub_0bc4cb0(id,false)) sub_0294ca0(ptr(p,0x1d0),slot<float>(previous,0x2f0),scalar(dc,0x10c));
    }
    if (auto* dc=sub_0bc4cb0(id,false)) {
        if (g_15f5110[0x56]) g_158a9a4[screen]=1;
        else if (g_15f5110[0x253]) {
            if (word(dc,0x15c)==1) g_158a9a4[screen]=1;
            if (word(dc,0x15c)==2) g_158a9a4[screen]=0;
            word(p,0x3e0)=g_158a9a4[screen];
        }
        if (scalar(dc,0x150)>=0) return blend(int(scalar(dc,0x150)*300));
    }
    if (!g_15f5110[0x253]) word(p,0x3e0) = 0;
    g_158a9a4[screen] = 0;
    if (was(g_158a688)) {
        auto* dc=sub_0bc4cb0(word(previous,0xe4),false);
        if (dc && scalar(dc,0x154)>=0) return blend(int(scalar(dc,0x154)*300));
    }
    U32 requested=word(p,0x1cc);
    if (requested==0xb0922da1) return blend(150);
    if (requested==0x0187c6ca) return blend(180);
    auto* current=sub_0748420(sub_0748060(screen),false);
    if (current&&(word(current,0xe4)==0x0187c6ca || word(current,0xe4)==0xc8f636e2)) return blend(450);
    int ticks=sub_0a7f1b0(player,0xb1b36a3c) ? 450 : 150;
    if (current) {
        if (sub_0bebb00((const void*)ref(current,0x38),0x32b86952) && g_15f5110[0x56]!=flag(current,0x1c2a)) ticks=600;
        else if (word(current,0xe4)==id&&word(current,0x3e0)!=word(p,0x3e0)) ticks=300;
    }
    flag(p,0x1c2a)=g_15f5110[0x56];
    if (previous&&word(previous,0x30)==0xde66bbf4) ticks=450;
    if (slot<U32>(ref(player,0x1178),0x50)==requested||requested==0xec90a6aa) ticks=450;
    if (current&&word(current,0x30)==0xcfbc0055) ticks=300;
    if (current&&word(current,0x30)==0x07fb23d3) ticks=450;
    return blend(ticks);
}

// @func 0x0029a960 sym=_ZL17SetCameraSettingsiP17ScriptArgIterator
// Name: assert function 'SetCameraSettings' [string-evidence].  Arguments: settings id, priority
// (clamped to >= 0, + 100) and screen (clamped to 0..1).  The id is the timed value of the
// slot selected by `type`, keyed by sub_0be8750(type, screen).  The switch compares are signed
// (jg), so `type` is a signed int.
static void SetCameraSettings(I32 type, ScriptArgIterator* pArgs)
{
    U32 settingsId = pArgs->sub_0811a90(0, g_1520714);
    I32 priority = pArgs->sub_08119f0(0, g_1520714);
    if (priority < 0)
        priority = 0;
    I32 screen = pArgs->sub_08119f0(0, g_1520714);
    if (screen < 0)
        screen = 0;
    screen = screen < 2 ? screen : 1;
    if (settingsId == 0)
        return;
    if (LookupPointerOrDefault(settingsId, NULL) == NULL)
    {
        // The %s argument is "" in this build (.rodata 0x10bf588) [V 0x29aa45].
        sub_0776d40(&g_1642b90, "camera-set-strafe: settings not found %s \n", "");
        return;
    }
    U32 key = sub_0be8750(type, screen, true);
    U32* pSlot = NULL;
    switch (type)
    {
    case (I32)0xf8fddc9e: pSlot = &g_158a830[screen].m_idle; break;
    case (I32)0xadf27aa8: pSlot = &g_158a830[screen].m_flashlight; break;
    case (I32)0x7d7a8017: pSlot = &g_158a830[screen].m_run; break;
    case (I32)0xd0691780: pSlot = &g_158a830[screen].m_sprint; break;
    case (I32)0x0ec06d5f: pSlot = &g_158a830[screen].m_crouch; break;
    case (I32)0xbacd6e19: pSlot = &g_158a830[screen].m_flashlightCrouch; break;
    case (I32)0x8e2714fc: pSlot = &g_158a830[screen].m_jump; break;
    case (I32)0x1521c3f1: pSlot = &g_158a830[screen].m_melee; break;
    default:
        RECON_ASSERT_FAIL("false", CAMERA_STRAFE_FILE, "SetCameraSettings", "", 0xc7a);
        break;
    }
    I32 duration = 0x1e;
    sub_0bca830(key, pSlot, &settingsId, priority + 100, &duration, 1.0f);
}

// @func 0x0029a910 sym=_ZL11sub_029a910iP15Unk_ScriptValuePKv
// Name: '$script::camera-set-strafe-idle' [string-evidence].
__attribute__((used)) static Unk_ScriptValue sub_029a910(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    SetCameraSettings((I32)0xf8fddc9e, &it);
    return Unk_SV(0);
}

// @func 0x0029ab80 sym=_ZL11sub_029ab80iP15Unk_ScriptValuePKv
// Name: '$script::camera-set-strafe-run' [string-evidence].
__attribute__((used)) static Unk_ScriptValue sub_029ab80(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    SetCameraSettings((I32)0x7d7a8017, &it);
    return Unk_SV(0);
}

// @func 0x0029abd0 sym=_ZL11sub_029abd0iP15Unk_ScriptValuePKv
// Name: '$script::camera-set-strafe-sprint' [string-evidence].
__attribute__((used)) static Unk_ScriptValue sub_029abd0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    SetCameraSettings((I32)0xd0691780, &it);
    return Unk_SV(0);
}

// @func 0x0029ac20 sym=_ZL11sub_029ac20iP15Unk_ScriptValuePKv
// Name: '$script::camera-set-strafe-crouch' [string-evidence].
__attribute__((used)) static Unk_ScriptValue sub_029ac20(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    SetCameraSettings((I32)0x0ec06d5f, &it);
    return Unk_SV(0);
}

// @func 0x0029ac70 sym=_ZL11sub_029ac70iP15Unk_ScriptValuePKv
// Name: '$script::camera-set-strafe-jump' [string-evidence].  Expects 2 arguments (the others 1).
__attribute__((used)) static Unk_ScriptValue sub_029ac70(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    SetCameraSettings((I32)0x8e2714fc, &it);
    return Unk_SV(0);
}

// @func 0x0029acc0 sym=_ZL11sub_029acc0iP15Unk_ScriptValuePKv
// Name: '$script::camera-set-flashlight' [string-evidence].
__attribute__((used)) static Unk_ScriptValue sub_029acc0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    SetCameraSettings((I32)0xadf27aa8, &it);
    return Unk_SV(0);
}

// File-local overlay: the id, default and duration locals of 0x29ad10 and 0x29ae50 each sit in
// an 8-aligned slot (rbp-0x48/-0x50/-0x58 [V 0x29ad62]), the stack placement of a class object,
// not of a scalar.  INFERRED: a 4-byte wrapper; UNRESOLVED: the original types.
struct Unk_StrafeSettingWord { U32 m_value; };

// @func 0x0029ad10 sym=_ZL11sub_029ad10iP15Unk_ScriptValuePKv
// Name: '$script::camera-set-push-pull-override' [string-evidence].  Timed value g_158a874
// (key 0x7c2f7800, default 0, priority 100, 30 frames).
__attribute__((used)) static Unk_ScriptValue sub_029ad10(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    Unk_StrafeSettingWord id;
    id.m_value = it.NextStringId(g_1520710, g_1520714);
    Unk_StrafeSettingWord def;
    def.m_value = 0;
    sub_0bcbce0(&g_158a874, &def.m_value);
    Unk_StrafeSettingWord duration;
    duration.m_value = 0x1e;
    sub_0bca830(0x7c2f7800, &g_158a874, &id.m_value, 100, (const I32*)&duration.m_value, 1.0f);
    return Unk_SV(0);
}

// @func 0x0029adb0 sym=_ZL11sub_029adb0iP15Unk_ScriptValuePKv
// Name: '$script::camera-set-flashlight-crouch' [string-evidence].
__attribute__((used)) static Unk_ScriptValue sub_029adb0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    SetCameraSettings((I32)0xbacd6e19, &it);
    return Unk_SV(0);
}

// @func 0x0029ae00 sym=_ZL11sub_029ae00iP15Unk_ScriptValuePKv
// Name: '$script::camera-set-strafe-melee' [string-evidence].
__attribute__((used)) static Unk_ScriptValue sub_029ae00(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    SetCameraSettings((I32)0x1521c3f1, &it);
    return Unk_SV(0);
}

// @func 0x0029ae50 sym=_ZL11sub_029ae50iP15Unk_ScriptValuePKv
// Name: '$script::set-e3-hack-crouch-camera-settings' [string-evidence].  Timed value g_158a870
// (key 0x2a22de17, priority 100, 30 frames); unlike push-pull no default is registered.
__attribute__((used)) static Unk_ScriptValue sub_029ae50(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    Unk_StrafeSettingWord id;
    id.m_value = it.NextStringId(g_1520710, g_1520714);
    Unk_StrafeSettingWord duration;
    duration.m_value = 0x1e;
    sub_0bca830(0x2a22de17, &g_158a870, &id.m_value, 100, (const I32*)&duration.m_value, 1.0f);
    return Unk_SV(0);
}

Unk_TypeRecord g_158a688;
static const char kStrafeName[]="CameraControlStrafe";
struct Unk_StrafeStartInfo : Unk_CameraStartInfo {
    float offset;
    bool enabled;
    Unk_StrafeStartInfo() : offset(-1),enabled(false) {}
};
static_assert(__builtin_offsetof(Unk_StrafeStartInfo,offset)==0x54,"extension");
Unk_ScriptNativeRecord g_158a878[10];

// @func 0x0029b770 sym=_GLOBAL__sub_I_camera_strafe.cpp
static struct Unk_Init338 {
    Unk_Init338() {
        auto id=StringToStringId(kStrafeName,true);
        sub_0beb8e0(&g_158a688,(void*)kStrafeName,id,CameraControlStrafe_TypeFactory,
                    0x10000,StringToStringId("CameraControl",true));
        __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_158a688,g_1520448);
    }
} s_init338;
Unk_StrafeStartInfo g_158a720;
Unk_CameraConfig g_158a780("kCameraStrafe",kStrafeName,&g_158a720,0x60,
                            Unk_CameraKind(1,0),Unk_CameraPriority(2));
static struct Unk_Natives338 {
    Unk_Natives338() {
        g_158a870 = 0;
        g_158a874 = 0;
        RECON_REGISTER_NATIVE(g_158a878[0],"camera-set-strafe-idle",sub_029a910);
        RECON_REGISTER_NATIVE(g_158a878[1],"camera-set-strafe-run",sub_029ab80);
        RECON_REGISTER_NATIVE(g_158a878[2],"camera-set-strafe-sprint",sub_029abd0);
        RECON_REGISTER_NATIVE(g_158a878[3],"camera-set-strafe-crouch",sub_029ac20);
        RECON_REGISTER_NATIVE(g_158a878[4],"camera-set-strafe-jump",sub_029ac70);
        RECON_REGISTER_NATIVE(g_158a878[5],"camera-set-flashlight",sub_029acc0);
        RECON_REGISTER_NATIVE(g_158a878[6],"camera-set-push-pull-override",sub_029ad10);
        RECON_REGISTER_NATIVE(g_158a878[7],"camera-set-flashlight-crouch",sub_029adb0);
        RECON_REGISTER_NATIVE(g_158a878[8],"camera-set-strafe-melee",sub_029ae00);
        RECON_REGISTER_NATIVE(g_158a878[9],"set-e3-hack-crouch-camera-settings",sub_029ae50);
    }
} s_natives338;
