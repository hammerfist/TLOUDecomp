// t1ps4/src/game/vehicle/rail-vehicle.cpp (TU 638, 0x659f60..0x65e65b, 71 functions; 71 reconstructed here).
// Path: assert file string 'c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/vehicle/
// rail-vehicle.cpp' (GetVehicleClass, OnIgcBind, OnIgcUnbind, DebugDraw).
// Reconstruction by o55-gveh-1 and gplead.
//
// What it is: RailVehicle (unk/game-vehicle.h), an NdSimpleObject that drives along a spline
// with a VehicleSplineTracker (+0x470, vehicle-spline-tracker.cpp) and keeps to the ground with a
// HugGroundController (+0x7a0, hug-ground-controller.cpp) created from its DC vehicle class
// (spawner property 0x3e76fedd, default 0x39bad0f3).  Script natives rail-get-spline,
// rail-set-spline-distance, rail-set-speed-mps, rail-enable-ground-hug and
// rail-use-fixed-apref-in-igc drive it; in-game cutscenes bind / unbind it (m_igcBindCount).
//
#include <stddef.h>
#include <stdint.h>

#include "unk/static-init.h"
#include "unk/assert.h"
#include "unk/process.h"        // Process, Unk_TypeRecordIsA, Unk_SpawnInfo_14ed1f0
#include "unk/ndlib-util.h"     // Unk_TypeRecord, sub_0bedd70
#include "unk/level.h"          // EntitySpawner, Unk_EntityDbTable, sub_079ea80, sub_079eba0
#include "unk/script.h"         // LookupPointer
#include "unk/game-object.h"    // NdSimpleObject, Unk_StateRecord, sub_0a802a0
#include "unk/game-vehicle.h"

void* operator new(size_t size);
inline void* operator new(size_t, void* p) noexcept { return p; }

#define RAIL_VEHICLE_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/vehicle/rail-vehicle.cpp"

Unk_TypeRecord  g_1600ee8;          // type record "RailVehicle" (registered by 0x65e4c0)
Unk_StateRecord g_1600f78;          // RailVehicle "Active"
U8    g_15203ac = 1;                // [V] .data initial value
float g_15203b0 = 0.5f;             // [V] .data initial value

// 'IsFinite' test as compiled: exponent not all ones.
static inline bool IsFinite(float f)
{
    uint32_t bits;
    __builtin_memcpy(&bits, &f, sizeof(bits));
    return (bits & 0x7f800000) != 0x7f800000;
}
static inline float MaxF(float a, float b) { return a > b ? a : b; }
static inline float MinF(float a, float b) { return a < b ? a : b; }

// @func 0x00659f60 sym=_ZL19RailVehicle_FactoryPvS_
// Name: DB 'RailVehicle::$TypeFactory' [string-evidence: type record].
__attribute__((used)) static void* RailVehicle_Factory(void* a, void* b)
{
    (void)a;
    if (b == NULL)
        b = operator new(sizeof(RailVehicle));
    return new (b) RailVehicle();
}

// @func 0x0065a030
RailVehicle* sub_065a030(Process* p)
{
    RailVehicle* pResult = NULL;
    if (p != NULL && Unk_TypeRecordIsA(p->field_38, &g_1600ee8))
        pResult = (RailVehicle*)p;
    return pResult;
}

// @func 0x0065a070
const RailVehicle* sub_065a070(const Process* p)
{
    const RailVehicle* pResult = NULL;
    if (p != NULL && Unk_TypeRecordIsA(p->field_38, &g_1600ee8))
        pResult = (const RailVehicle*)p;
    return pResult;
}

// @func 0x0065a0b0 sym=_ZN11RailVehicleC2Ev
RailVehicle::RailVehicle()
{
    field_7a8.m_ptr = NULL;
    field_7a8.m_loadCount = -1;
    field_7a8.m_id = 0;
    field_7a8.m_pInfo = NULL;
    field_7d4 = 0;
    field_7e0 = 0;
    field_808 = 0;
    field_830 = 0;
    field_834 = 0;
    field_838 = 0;
}

// @func 0x0065a170 sym=_ZN11RailVehicleD1Ev
// @func 0x0065a190 sym=_ZN11RailVehicleD0Ev
RailVehicle::~RailVehicle()
{
}

// @func 0x0065a9b0
// Vehicle class id: spawner property 0x3e76fedd, default 0x39bad0f3 (inlined in Init).
StringId32 RailVehicle::sub_065a9b0(const Unk_SpawnInfo_14ed1f0* pInfo)
{
    // UNRESOLVED: the type of the second word; the default id sits in an 8-byte slot [V 0x65a9bc].
    struct { StringId32 id; U32 unk; } def;
    const EntitySpawner* sp = (const EntitySpawner*)pInfo->field_58;
    def.id = 0x39bad0f3;
    const Unk_EntityDbValue* v = sub_079ea80(sp->m_pProps, 0x3e76fedd);
    return v ? sub_079eba0(v, &def.id) : 0x39bad0f3;
}

// @func 0x0065aa00
const Unk_DcRailVehicleClass* RailVehicle::GetVehicleClass()
{
    // vf_138 returns the entity spawner (NdLocatableObject +0x130); its name is at +0x20.
    RECON_ASSERTF(m_dcVehicleClassStructId != 0, "m_dcVehicleClassStructId != INVALID_STRING_ID",
                  RAIL_VEHICLE_FILE, "GetVehicleClass", 0x2d7, "No vehicle class set for Rail Vehicle: '%s'",
                  ((EntitySpawner*)vf_138())->m_name);
    if (m_pDcVehicleClass == NULL) {
        m_pDcVehicleClass = (const Unk_DcRailVehicleClass*)LookupPointer(m_dcVehicleClassStructId);
        RECON_ASSERT(m_pDcVehicleClass, "m_pDcVehicleClass && \"Unable to find rail vehicle class!\"",
                     RAIL_VEHICLE_FILE, "GetVehicleClass", 0x2dc);
    }
    return m_pDcVehicleClass;
}

// @func 0x0065b0a0
void RailVehicle::vf_10(I64 delta, uintptr_t lo, uintptr_t hi)
{
    char* q = (char*)field_828;
    if (q < (char*)hi && q >= (char*)lo && q)
        field_828 = q + delta;
    if (field_7a0) {
        field_7a0->vf_00(delta, lo, hi);
        q = (char*)field_7a0;
        if (q < (char*)hi && q >= (char*)lo && q)
            field_7a0 = (HugGroundController*)(q + delta);
    }
    field_470.sub_0665dc0(delta, lo, hi);
    NdSimpleObject::vf_10(delta, lo, hi);
}

// @func 0x0065b140
void RailVehicle::sub_065b140(bool b)
{
    m_bit3 = b;
}

// @func 0x0065b160
bool RailVehicle::sub_065b160() const
{
    return m_bit3;
}

// @func 0x0065b170
void RailVehicle::sub_065b170(bool b)
{
    m_bit6 = !b;
}

// @func 0x0065b1a0
bool RailVehicle::sub_065b1a0() const
{
    return !m_bit6;
}

// @func 0x0065b1b0
const Unk_CatmullRom* RailVehicle::sub_065b1b0() const
{
    return field_470.sub_0666370();
}

// @func 0x0065b1c0
// Target speed: |speed| clamped to the class bounds, with the sign of speed (> 0 forwards).
void RailVehicle::sub_065b1c0(float speed)
{
    if (!IsFinite(speed)) {
        sub_0bedd70("rail-set-speed: target speed not finite - did you pass integers instead of floats?");
        speed = 0.0f;
    }
    const float s = MaxF(__builtin_fabsf(speed), GetVehicleClass()->field_b0);
    field_7c8 = MinF(s, GetVehicleClass()->field_b4) * (speed > 0.0f ? 1.0f : -1.0f);
}

// @func 0x0065b260
float RailVehicle::sub_065b260()
{
    return GetVehicleClass()->field_b0;
}

// @func 0x0065b280
float RailVehicle::sub_065b280()
{
    return GetVehicleClass()->field_b4;
}

// @func 0x0065b2a0
// As sub_065b1c0, and the current speed jumps to it.
void RailVehicle::sub_065b2a0(float speed)
{
    if (!IsFinite(speed)) {
        sub_0bedd70("rail-set-speed: speed not finite - did you pass integers instead of floats?");
        speed = 0.0f;
    }
    const float s = MaxF(__builtin_fabsf(speed), GetVehicleClass()->field_b0);
    const float v = MinF(s, GetVehicleClass()->field_b4) * (speed > 0.0f ? 1.0f : -1.0f);
    field_7c8 = v;
    field_7cc = v;
}

// @func 0x0065b5d0
void RailVehicle::sub_065b5d0(bool b)
{
    if (field_7a0)
        field_7a0->field_75d = !b;
}

// @func 0x0065b5f0
bool RailVehicle::sub_065b5f0() const
{
    const HugGroundController* p = field_7a0;
    if (p == NULL || p->field_75d)
        return false;
    return g_15203ac || m_igcBindCount <= 0;
}

// @func 0x0065b630
bool RailVehicle::sub_065b630() const
{
    return m_igcBindCount > 0;
}

// @func 0x0065b640
void RailVehicle::sub_065b640(bool b)
{
    m_bit7 = !b;
}

// @func 0x0065b670
bool RailVehicle::sub_065b670() const
{
    return !m_bit7;
}

// @func 0x0065b680
void RailVehicle::OnIgcBind()
{
    RECON_ASSERT(m_igcBindCount >= 0, "m_igcBindCount >= 0", RAIL_VEHICLE_FILE, "OnIgcBind", 0x1d7);
    ++m_igcBindCount;
    field_7ec = -1;
}

// @func 0x0065b6f0
void RailVehicle::OnIgcUnbind()
{
    RECON_ASSERT(m_igcBindCount >= 0, "m_igcBindCount >= 0", RAIL_VEHICLE_FILE, "OnIgcUnbind", 0x1e2);
    if (m_igcBindCount > 0) {
        if (--m_igcBindCount == 0) {
            m_bit5 = 1;
            m_bit9 = 1;
            field_7f0 = 0;
            field_7e8 = g_15203b0 + 0.1f;
        }
    }
}

// @func 0x0065bd20
// UNRESOLVED: returns 0; no callers and no table references.
U32 RailVehicle::sub_065bd20()
{
    return 0;
}

// @func 0x0065bf20
// With vf_688: past (length - 1); otherwise before 1 m.  Vehicle-point distance (mode 2).
bool RailVehicle::vf_680()
{
    if (field_470.sub_0666370() == NULL)
        return false;
    const bool b = vf_688();
    const float d = field_470.sub_0666400(2);
    if (b) {
        if (d > field_470.sub_06663c0() + -1.0f)
            return true;
    } else {
        if (1.0f > d)
            return true;
    }
    return false;
}

// @func 0x0065def0
// Name: DB 'RailVehicle::Active::$StateFactory' [string-evidence: state record].
Unk_ProcessStateObj* RailVehicle::Active::StateFactory(const Unk_StateRecord* pRecord, void* pMem)
{
    (void)pMem;
    Active* s = new Active;
    s->m_pRecord = pRecord;
    return s;
}

// @func 0x0065df20
void RailVehicle::vf_58()
{
    sub_0a802a0(this, &g_1600f78);
}

// @func 0x0065e410
void RailVehicle::vf_70()
{
    vf_58();
}

// @func 0x0065e420
bool RailVehicle::vf_688()
{
    return field_840 & 1;
}

// @func 0x0065e430
bool RailVehicle::vf_690()
{
    return m_bit1;
}

// @func 0x0065e440 sym=_ZN11RailVehicle6ActiveD1Ev
// @func 0x0065e450 sym=_ZN11RailVehicle6ActiveD0Ev
RailVehicle::Active::~Active()
{
}

// @func 0x0065e490
void RailVehicle::Active::Exit()
{
}

#include "unk/vehicle-probes.h"
#include "unk/gamelib-script.h"
#include "unk/state-script.h"
#include "unk/game-player.h"
using namespace Unk_Vehicle;

void sub_0a7ddc0(Process*);
void* sub_0bc4c30(U32);
U8 sub_0062b50(I32);
bool sub_001b080(StringIdSelection*,Unk_ProcessHandleRec*,U32);
extern Unk_ProcessHandle g_164a9c8;
extern int g_1647b98;
extern U8 g_1600ed6,g_1600edf;
void sub_065d550(RailVehicle*);
void sub_065bfa0(RailVehicle*);
void sub_065c3f0(RailVehicle*);
void sub_065ca70(RailVehicle*);


// @func 0x0065aaf0
void sub_065aaf0(RailVehicle* r)
{
    auto sys=(Unk_AttachSystem*)sub_07e05f0(r);
    Unk_AttachPointSpec center(0x19d64d2a,0);
    sub_0a05200(sys,&center);
    auto add=[r](U32 id,float x,float z) {
        auto sys=(Unk_AttachSystem*)sub_07e05f0(r);
        Locator loc;
        loc.m_pos.m=_mm_setr_ps(x,0,z,0);
        loc.m_rot.m=_mm_setr_ps(0,0,0,1);
        Unk_AttachPointSpec spec(id,0,loc);
        sub_0a05200(sys,&spec);
    };
    add(0x6e5494c4,1.5f,0);
    add(0x6317b21d,-1.5f,0);
    add(0x67d6afaa,0,1.5f);
    add(0x7991ffaf,0,-1.5f);
}

// @func 0x0065ac80
bool sub_065ac80(RailVehicle* r)
{
    if (auto body=at<void*>(r,0x210)) {
        sub_091c500(body,2);
        return true;
    }
    sub_0776d40(&g_1642b90,"Error initializing composite body for Rail Vehicle: '%s'\n",
                at<char*>((void*)r->vf_138(),0x20));
    return false;
}
static __m128 railUnit(__m128 v) {
    return UnkV_NormalizeOr(v,UnkV_Dot3(v,v),_mm_setzero_ps());
}

// @func 0x0065ace0
void sub_065ace0(RailVehicle* r,const Unk_CatmullRom* path)
{
    float front=r->field_7a0->sub_065f5c0();
    float rear=r->field_7a0->sub_065f5d0();
    I32 hint=-1;
    auto pos=at<BoundFrame>(r,0xd0).GetLocatorWs().m_pos;
    float arc=sub_0788d20(path,&pos,&hint);
    r->field_470.SetSpline(path,fabsf(front),fabsf(rear));
    r->field_470.SetCurrentVirtualDistance_m(arc,2);
    auto u=sub_0787200(path,nullptr,arc);
    Unk_Vec4 pt,dir,tangent;
    EvaluateLocal(path,u.m_segment,u.m_t,&pt,&dir,&tangent);
    auto facing=forward(at<BoundFrame>(r,0xd0).GetLocatorWs().m_rot.m);
    r->m_bit1=!(_mm_cvtss_f32(UnkV_Dot3(facing,railUnit(dir.m)))<0);
}

// @func 0x0065af00
Unk_Vec4 sub_065af00(RailVehicle* r)
{
    auto p=r->field_470.sub_0666690(2);
    auto d=r->field_470.sub_06666e0(2).m;
    auto side=cycle(d*_mm_set_ss(1)-cycle(d)*_mm_setr_ps(0,1,0,0));
    return p.m+railUnit(side)*_mm_set1_ps(at<float>(r,0x7d8));
}

// @func 0x0065aff0
U32 RailVehicle::vf_5d8(U64 a1)
{
    at<U32>(this,0x3c0)=1;
    sub_07dcc00(this);
    at<U8>(this,0x3fc)=2;
    auto control=(void*)a1;
    sub_09f8a20(control,0x7339d08c,1,0,2);
    sub_09f8a20(control,0xa778e922,1,1,2);
    auto layer=sub_09f9c90(control,0x7339d08c);
    sub_09f5120(layer, 1, 0, 1);
    sub_09f9c90(control,0xa778e922);
    sub_09f5120(layer, 0, 0, 1);
    return 0;
}

// @func 0x0065b340
Unk_Vec4 sub_065b340(RailVehicle* r)
{
    return forward(at<BoundFrame>(r,0xd0).GetLocatorWs().m_rot.m)*_mm_set1_ps(r->field_7cc);
}
static void railDamp(float& x,float goal,float& velocity,float rate,float dt)
{
    float t=rate*dt;
    float decay=1/(1+t+0.48f*t*t+0.235f*t*t*t);
    float delta=x-goal;
    float step=(velocity+rate*delta)*dt;
    velocity=(velocity-rate*step)*decay;
    x=goal+(delta+step)*decay;
}

// @func 0x0065b3f0
void sub_065b3f0(RailVehicle* r)
{
    auto dc=r->GetVehicleClass();
    railDamp(at<float>(r,0x7d8),at<float>(r,0x7dc),at<float>(r,0x7e0),2,GetProcessDeltaTime());
    float rate=at<float>((void*)dc,0xb8)*at<float>(r,0x7d0);
    if (GetProcessDeltaTime()>0) {
        auto& speed=r->field_7cc;
        railDamp(speed,r->field_7c8,at<float>(r,0x7d4),rate,GetProcessDeltaTime());
        if (fabsf(speed)<1 && r->field_7c8==0) {
            float step=MaxF(GetProcessDeltaTime(),0);
            speed+=speed>0 ? MaxF(-speed,-step) : MinF(-speed,step);
        }
    }
}

// @func 0x0065bd30
void RailVehicle::vf_158()
{
    if (field_828) {
        slot<void>(field_828,8);
        field_828=nullptr;
    }
    if (field_7a0) slot<void>(field_7a0,8);
    if (g_1645f10.sub_07ce550(at<U8>(this,0x178),sub_0062b50(0))) {
        Unk_BoxedValue a,b,c,d,out;
        a.m_type=0; b.m_type=0; c.m_type=0; d.m_type=0;
        a.m_value=0; b.m_value=0; c.m_value=0; d.m_value=0;
        sub_0a71ca0(&out,nullptr,0,0xbfd1d80,g_164a9c8.m_pRec,g_164a9c8.m_id,
                    &a,&b,&c,&d);
    }
    NdGameObject::vf_158();
}

// @func 0x0065be30
int sub_065be30(RailVehicle*) { return 5; }

// @func 0x0065be40
bool RailVehicle::vf_458(U64 a1,U32 a2,float f1)
{
    float current=field_470.sub_06664b0(2,true);
    auto spline=field_470.sub_0666370();
    bool valid=f1>current && spline;
    if (valid) {
        auto p=(Process*)a1;
        sub_076ea40(&at<Unk_SsAction>(this,0x288),p->m_pHandle,p->field_8c,a2);
    }
    at<float>(this,0x284)=valid ? f1 : __FLT_MAX__;
    sub_078b000(&at<Unk_CatmullRomHandle>(this,0x2b0),valid ? spline : nullptr);
    return valid;
}

// @func 0x0065c350
void sub_065c350(RailVehicle* r)
{
    r->GetVehicleClass();
    sub_065bfa0(r);
    if (!sub_07dcc00(r)) {
        RECON_ASSERT_FAIL("GetAnimControl()",RAIL_VEHICLE_FILE,"Update","",0x37c);
    }
    // Q14: Select the mode before calling the vehicle helper.
    if (r->m_bit7)
        sub_07e0830(r, 2);
    else
        sub_07e0830(r, 3);
    if (!r->m_bit8) sub_065c3f0(r);
    sub_065ca70(r);
    r->DebugDraw();
}

// @func 0x0065d2a0
void sub_065d2a0(RailVehicle* r,U32 value,bool dirty)
{
    if (r->m_igcBindCount>0 || r->field_7e8>0) return;
    r->field_7f0=value;
    if (dirty) r->m_bit9=1;
}

// @func 0x0065d2d0
void sub_065d2d0(RailVehicle* r)
{
    auto layer=sub_09f9d20(sub_07dcc00(r),0x7339d08c);
    BoundFrame frame=at<BoundFrame>(r,0xd0);
    frame.SetLocatorWs(at<Locator>(r,0x430));
    bool debug=g_1600ed6 && sub_001b080(sub_0a73e90(),r->m_pHandle,r->field_8c);
    U32 count=layer ? at<U32>(layer,0x84) : 0;
    for (U32 i=0;i<count;++i) {
        auto inst=sub_09e1350(layer,i);
        if (!(at<U8>(inst,0x98)&16) && (r->m_bit3 || g_1600edf)) continue;
        sub_09d0790(inst,frame);
        if (!sub_09d0780(inst)) r->sub_07cddc0(frame);
        if (debug) frame.GetLocatorWs();
    }
}

// @func 0x0065d4a0
void RailVehicle::vf_a0()
{
    auto p=sub_07e29c0(this);
    auto pos=at<BoundFrame>(this,0xd0).GetLocatorWs().m_pos;
    sub_07fe830(p,&at<Unk_Vec4>(this,0x450),&pos,this,0,0.5f,0.01f);
}

// @func 0x0065d510
void RailVehicle::vf_348()
{
    NdGameObject::vf_348();
    if (!m_bit7) {
        if (field_7a0) slot<void>(field_7a0,0x10);
        sub_065d550(this);
    }
}

// @func 0x0065daf0
void RailVehicle::vf_350() { NdSimpleObject::vf_350(); }

// @func 0x0065db00
float sub_065db00(RailVehicle*,U32 mode)
{
    // Q14: the original switches on a signed value (cmp 4; ja; movsxd); the shared declaration takes U32.
    switch (I32(mode)) {
    case 0: return 0.5f;
    case 1: return 0.5f;
    case 2: return 0.0f;
    case 3: return 0.0f;
    case 4: return 0.5f;
    default: return 0.0f;
    }
}

// @func 0x0065db20
void sub_065db20(RailVehicle* r,U32 id)
{
    at<void*>(r,0x820)=id ? sub_0bc4c30(id) : nullptr;
    r->m_bit9=1;
}

// @func 0x0065db50
U32 sub_065db50(RailVehicle* r,U32 group,U32 row,U32 col)
{
    auto dc=r->GetVehicleClass();
    if (group) return 0;
    auto own=at<U32*>(r,0x820), shared=at<U32*>((void*)dc,0x90);
    auto table=own ? own : shared;
    if (!table) return 0;
    switch (row) {
    case 0: break;
    case 1: table+=4; break;
    case 2: table+=8; break;
    case 3: table+=12; break;
    case 4: table+=16; break;
    default: return 0;
    }
    switch (col) {
    case 0: return table[0];
    case 1: return table[1];
    case 2: return table[2];
    case 3: return table[3];
    }
    return 0;
}

// @func 0x0065dbf0
void RailVehicle::vf_128() {}

// @func 0x0065df30
Unk_ScriptValue sub_065df30(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    auto r=sub_065a030(it.sub_0812670(g_1520710,g_1520714));
    return Unk_SV(r ? r->field_470.sub_0666380() : 0);
}

// @func 0x0065dfd0
Unk_ScriptValue sub_065dfd0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    auto r=sub_065a030(it.sub_0812670(g_1520710,g_1520714));
    float d=it.NextFloat(0,g_1520714);
    if (r) r->field_470.SetCurrentVirtualDistance_m(d,2);
    return Unk_SV(0);
}

// @func 0x0065e090
Unk_ScriptValue sub_065e090(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    auto r=sub_065a030(it.sub_0812670(g_1520710,g_1520714));
    float speed=it.NextFloat(0,g_1520714);
    bool immediate=it.sub_08119d0(false,g_1520714);
    if (r) {
        if (immediate) r->sub_065b2a0(speed);
        else r->sub_065b1c0(speed);
    }
    return Unk_SV(0);
}

// @func 0x0065e270
Unk_ScriptValue sub_065e270(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    auto r=sub_065a030(it.sub_0812670(g_1520710,g_1520714));
    bool enabled=it.sub_08119d0(true,g_1647b98);
    if (r) r->sub_065b5d0(enabled);
    return Unk_SV(0);
}

// @func 0x0065e340
Unk_ScriptValue sub_065e340(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    auto r=sub_065a030(it.sub_0812670(g_1520710,g_1520714));
    bool enabled=it.sub_08119d0(true,g_1647b98);
    if (r) r->sub_065b140(enabled);
    return Unk_SV(0);
}

// @func 0x0065e470
void RailVehicle::Active::Enter()
{
    sub_0a7ddc0(m_pOwner);
    sub_07e9990(this);
}

// @func 0x0065e4a0
void RailVehicle::Active::Update()
{
    NdDrawableObject::Active::Update();
    sub_065c350((RailVehicle*)m_pOwner);
}

static Unk_StaticWord g_1600ec8(0);
Unk_ScriptNativeRecord g_1600f98,g_1600fb0,g_1600fc8,g_1600fe0,g_1600ff8;

// Q14: internal linkage, so the constructor is inlined into the static initialiser.
namespace {
// @func 0x0065e4c0 sym=_GLOBAL__sub_I_rail_vehicle.cpp
struct Unk_Init638 {
    Unk_Init638() {
        static const char name[]="RailVehicle";
        auto id=StringToStringId(name,true);
        sub_0beb8e0(&g_1600ee8,(void*)name,id,RailVehicle_Factory,0xc000,StringToStringId("NdSimpleObject",true));
        __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_1600ee8,g_1520448);
        sub_001b9a0(&g_1600f78,name,"Active",RailVehicle::Active::StateFactory,StringToStringId("Active",true),6);
        RECON_REGISTER_NATIVE(g_1600f98,"rail-get-spline",sub_065df30);
        RECON_REGISTER_NATIVE(g_1600fb0,"rail-set-spline-distance",sub_065dfd0);
        RECON_REGISTER_NATIVE(g_1600fc8,"rail-set-speed-mps",sub_065e090);
        RECON_REGISTER_NATIVE(g_1600fe0,"rail-enable-ground-hug",sub_065e270);
        RECON_REGISTER_NATIVE(g_1600ff8,"rail-use-fixed-apref-in-igc",sub_065e340);
    }
} s_init638;
}  // namespace

#include <stdio.h>
#include "unk/startup.h"
extern U8 g_15dee08[],g_1600ed8,g_1600ed9,g_1600eda,g_1600edb,g_1600edc;
extern U8 g_1600ede,g_1600ee0,g_1600ee1;
float g_15203a4=1,g_15203a8=3.6f;
extern float g_1600ecc;
bool sub_0418430(void*);
Unk_Vec4 sub_0c6e230(const Unk_Vec4&,const Unk_Vec4&,bool);
Clock* sub_0a74fc0();
struct Unk_Vec4f;
void sub_0aa4930(const Unk_Vec4f*);
void OverrideApOrigin(Unk_SsAnimateParams*,const BoundFrame&);


// @func 0x0065bfa0
void sub_065bfa0(RailVehicle* r)
{
    if ((at<U8>(r,0x40)&4) || !sub_0a7f180(r,0xc82fa912)) return;
    r->GetVehicleClass();
    auto& frame=at<BoundFrame>(r,0xd0);
    frame.GetLocatorWs();
    r->field_7e8=MaxF(r->field_7e8-at<float>(g_156a480,0xa8),0);
    if (r->m_bit6 || r->m_bit8) {
        sub_065b3f0(r);
    } else {
        auto& tracker=r->field_470;
        if (r->m_bit4 && r->m_igcBindCount>0) {
            tracker.sub_0666570();
            auto spline=tracker.sub_0666370();
            auto pos=frame.GetLocatorWs().m_pos;
            tracker.SetCurrentVirtualDistance_m(sub_0788d20(spline,&pos,nullptr),2);
        }
        float dist=tracker.sub_0666400(2);
        tracker.sub_06664b0(2,true);
        float end=tracker.sub_06663c0();
        sub_065b3f0(r);
        r->vf_688();
        tracker.SetCurrentVirtualDistance_m(dist+GetProcessDeltaTime()*r->field_7cc*g_15203a4,2);
        float arc=tracker.sub_06664b0(2,true);
        if (arc>end && !sub_0785810(tracker.sub_0666370()) && sub_0418430(g_15dee08))
            r->m_bit8=1;
        auto& wait=at<float>(r,0x284);
        if (wait!=__FLT_MAX__ && arc>=wait) {
            wait=__FLT_MAX__;
            sub_076ec60(&at<Unk_SsAction>(r,0x288));
        }
        auto p=sub_065af00(r);
        auto d=tracker.sub_06666e0(2);
        Unk_Vec4 up=_mm_setr_ps(0,1,0,0);
        auto q=sub_0c6e230(d,up,true);
        at<Unk_Vec4>(r,0x410)=p;
        at<Unk_Vec4>(r,0x420)=q;
    }
    if (g_1600ee0) {
        char buf[255];
        snprintf(buf,sizeof(buf),"%s\nt=%6.1f c=%6.1f",r->vf_30(),r->field_7c8,r->field_7cc);
        frame.GetLocatorWs();
    }
}

static Unk_BoxedValue railEvent(RailVehicle* r,Process* sender,U32 event,Unk_BoxedValue arg)
{
    Unk_BoxedValue out,blank={};
    sub_0a71ca0(&out,sender ? sender->m_pHandle : nullptr,sender ? sender->field_8c : 0,
                event,r->m_pHandle,r->field_8c,&arg,&blank,&blank,&blank);
    return out;
}

// @func 0x0065c3f0
void sub_065c3f0(RailVehicle* r)
{
    r->field_840&=~0x400;
    if ((r->m_bit9 || r->field_7ec!=(I32)r->field_7f0) && !g_1600edb && r->m_igcBindCount<=0) {
        U32 anim=sub_065db50(r,0,r->field_7f0,0);
        if (anim) {
            BoundFrame ap=at<BoundFrame>(r,0xd0);
            auto layer=sub_09f9d20(sub_07dcc00(r),0x7339d08c);
            if (layer && at<U32>(layer,0x84)) {
                auto i=sub_09e1350(layer,0);
                if (sub_09d0780(i)) ap=sub_09d07a0(i);
            }
            Unk_SsAnimateParams params;
            params.m_animId=anim;
            params.m_fadeIn=r->m_bit5 ? g_15203b0 : 0.2f;
            params.m_fadeOut=0;
            auto& flags=at<U32>(&params,0x70);
            flags=(flags&~24u)|(r->field_7f0 ? 8 : 0);
            OverrideApOrigin(&params,at<BoundFrame>(r,0xd0));
            flags|=0x200;
            if (!r->field_7f0) {
                flags|=2;
                r->field_840|=0x800;
            }
            auto sender=GetContextProcess();
            Unk_BoxedValue value={0,0,15};
            sub_0becb40((void**)&value.m_value,&params);
            auto reply=railEvent(r,sender,0x9a3f435,value);
            r->field_840&=~0x800;
            r->field_7ec=r->field_7f0;
            if (!(U8)reply.m_value) {
                r->field_840|=0x400;
                r->field_7f0=0;
            }
        } else r->field_7ec=r->field_7f0;
    }
    auto control=sub_07dcc00(r);
    if (control && r->m_igcBindCount<=0) {
        if (auto layer=sub_09f9d20(control,0xa778e922)) {
            float turn=at<float>(r,0x804);
            at<float>(r,0x800)=turn;
            int mode=turn < -g_1600ecc ? 3 : turn>g_1600ecc ? 2 : -1;
            float amount=0;
            if (mode>=0) {
                U32 anim=sub_065db50(r,0,mode,0);
                if (anim) {
                    auto current=sub_09b5ef0(layer);
                    if (!current || at<U32>(current,0x68)!=anim) {
                        Unk_AnimSimplePlayParams p={};
                        p.m_00=2;
                        p.m_0c=p.m_10=1;
                        p.m_18=1;
                        at<float>(&p,0x84)=0.3f;
                        at<U8>(&p,0x88)=2;
                        p.m_apRef=at<BoundFrame>(r,0xd0);
                        sub_09e1050(layer,anim,&p);
                    }
                    amount=(mode==3 ? -turn : turn)*g_15203a8;
                }
            }
            sub_09f5120((AnimLayer*)layer, amount, 0, 1);
            at<int>(r,0x7fc)=mode;
        }
    }
    r->m_bit9=0;
    if (!g_1600edc && r->m_igcBindCount<=0) {
        float speed=1;
        U32 mode=r->field_7ec;
        if (mode<5 && mode!=2 && mode!=3) {
            float max=sub_065db00(r,mode)*r->GetVehicleClass()->field_b4;
            speed=max<0.001f ? 0 : MinF(fabsf(r->field_7cc)/max,1);
        }
        Unk_BoxedValue arg={0,0,6};
        memcpy(&arg.m_value,&speed,4);
        railEvent(r,nullptr,0xaf4a581f,arg);
    }
    r->m_bit5=0;
}

// @func 0x0065ca70
void sub_065ca70(RailVehicle* r)
{
    I32 ticks=at<I32>(sub_0a74fc0(),0x10);
    auto& duration=at<float>(r,0x83c);
    float fade;
    if (r->field_830==r->field_834) fade=(I32)(ticks-r->field_830)/300.f*2;
    else {
        if (duration==0) duration=0.5f;
        fade=1-(I32)(ticks-r->field_834)/300.f/duration;
    }
    if (!r->field_828) return;
    auto& frame=at<BoundFrame>(r,0xd0);
    frame.GetLocatorWs();
    auto vel=forward(frame.GetLocatorWs().m_rot.m)*_mm_set1_ps(r->field_7cc);
    slot<void>(r->field_828,0x30,MaxF(0,MinF(fade,1)));
    float speed=sqrtf(_mm_cvtss_f32(UnkV_Dot3(vel,vel)));
    float strength=MinF(speed/3,1);
    auto q=_mm_blend_ps(frame.GetLocatorWs().m_rot.m,_mm_setzero_ps(),5);
    auto axis=forward(q*UnkV_RsqrtNR(UnkV_Dot4(q,q)));
    if (_mm_cvtss_f32(UnkV_Dot3(vel,railUnit(_mm_blend_ps(axis,_mm_setzero_ps(),10))))<0)
        strength=MinF(strength,0.45f);
    bool reduce=slot<float>(r->field_828,0x38)*0.85f>strength;
    slot<void>(r->field_828,0x18,0,(int)reduce,reduce ? strength*0.25f : strength,0.f);
}


// @func 0x0065b780
void RailVehicle::vf_78(Unk_Event* event)
{
    auto& reply=event->m_response;
    auto args=event->m_numParams;
    auto p=event->m_params;
    float value=0;
    if (args>0) memcpy(&value,&p->m_value,4);
    switch (event->m_message) {
    case 0x490dc812:
        if (args>0) {
            field_470.sub_0666570();
            field_470.SetCurrentVirtualDistance_m(value,2);
            reply={1,0,1};
            return;
        }
        break;
    case 0x0985239f:
        if (args>0) {
            if (auto spline=sub_07824a0(&g_1643670,p->m_value,0)) sub_065ace0(this,spline);
            reply={1,0,1};
            return;
        }
        break;
    case 0xdc3d0961:
        reply={field_470.sub_0666380(),0,3};
        return;
    case 0x7d6c9090:
        if (args>0) {
            at<float>(this,0x7d0)=MinF(MaxF(value,0.01f),25);
            reply={1,0,1};
            return;
        }
        break;
    case 0x26344b84:
        if (args>=2) {
            if ((U8)p[1].m_value) sub_065b2a0(value);
            else sub_065b1c0(value);
            reply={1,0,1};
            return;
        }
        break;
    case 0x89bc72b5:
    case 0xc132c051:
        if ((args<=0 || (U8)p->m_value) && !(field_840&0x800)) {
            if (event->m_message==0x89bc72b5) OnIgcUnbind();
            else OnIgcBind();
        }
        break;
    case 0x9a1d7399:
        reply={0,0,9};
        sub_0becb40((void**)&reply.m_value,(void*)GetVehicleClass());
        return;
    case 0xf515bd98:
        if (args>=2) {
            if (auto path=sub_07824a0(&g_1643670,p->m_value,0))
                field_470.sub_0666840(path,p[1].m_value);
        }
        break;
    case 0x03fb7b87:
        reply={field_470.sub_0666620(),0,1};
        return;
    case 0xda169d5e:
        value=field_470.sub_06664b0(2,true);
        reply={0,0,6};
        memcpy(&reply.m_value,&value,4);
        return;
    case 0x6f86970a:
        if (!(field_840&0x800)) field_7f0=0;
        break;
    case 0xb9f39beb:
        pad_83c=args>0 ? p->m_value : g_17697c0.m_value;
        field_834=at<U32>(sub_0a74fc0(),0x10);
        break;
    }
    NdDrawableObject::vf_78(event);
}

// @func 0x0065ce30
void RailVehicle::vf_340()
{
    NdDrawableObject::vf_340();
    auto dc=GetVehicleClass();
    auto layer=sub_09f9d20(sub_07dcc00(this),0x7339d08c);
    if (layer && at<U32>(layer,0x84)) {
        auto inst=sub_09e1350(layer,0);
        if (!(at<U8>(inst,0x98)&16) && m_igcBindCount>0 && !m_bit3 && !g_1600edf) {
            Locator in,out;
            in.m_pos.m=_mm_setzero_ps();
            in.m_rot.m=_mm_setr_ps(0,0,0,1);
            if (sub_09e6a60(inst,&in,&out)) sub_07cdd90(out);
        }
    }
    auto& frame=at<BoundFrame>(this,0xd0);
    auto previous=frame.GetLocatorWs().m_pos;
    auto& raw=at<Locator>(this,0x410);
    auto& adjusted=at<Locator>(this,0x430);
    bool hug=!(m_bit3 && m_igcBindCount!=0);
    if (!hug || !field_7a0->HugGround((U64)&raw,(U64)&adjusted)) adjusted=raw;
    if (!g_1600ee1) {
        float now=at<I32>(g_156a480,0xa0)/300.f;
        if (now-at<float>(this,0x7f8)>=1.5f) {
            auto up=field_7a0->vf_38();
            auto rear=field_7a0->vf_40();
            auto front=field_7a0->vf_38();
            if (_mm_cvtss_f32(UnkV_Dot3(rear.m,front.m))<0.99619472f && up.m[1]>=0.9396926f) {
                sub_065d2a0(this,4,true);
                at<float>(this,0x7f8)=now;
            }
        }
    }
    auto dir=forward(adjusted.m_rot.m);
    auto& last=at<Unk_Vec4>(this,0x810);
    float turn=0;
    if ((field_840&0x1000) && field_7a0->vf_20()) {
        auto c=cycle(dir)*last.m-dir*cycle(last.m);
        float len=sqrtf(_mm_cvtss_f32(UnkV_Dot3(c,c)));
        turn=c[2]<0 ? -len : len;
    }
    at<float>(this,0x804)=turn;
    last.m=dir;
    field_840|=0x1000;
    sub_065d2d0(this);
    if (g_1600ede && hug) sub_07cdd90(adjusted);
    auto sphere=frame.GetLocatorWs().m_pos;
    sphere.m[3]=at<float>((void*)dc,0xbc);
    sub_0aa4930((const Unk_Vec4f*)&sphere);
    at<Unk_Vec4>(this,0x450)=previous;
    auto& flags=at<U32>(this,0x40);
    flags=(flags&~0x400000)|(sub_07e29c0(this) ? 0x400000 : 0);
}
extern U8 g_1600edd;

// @func 0x0065d550
void sub_065d550(RailVehicle* r)
{
    auto cache=(Unk_AnimDataSub28*)sub_09f88d0(sub_07dcc00(r));
    auto joints=&at<I32>(r,0x7c0);
    if (!cache || (joints[0]<0 && joints[1]<0)) return;
    float scale=at<float>(Unk_ScriptPointerGet(&r->field_7a8),8);
    auto a=railUnit(r->field_470.sub_06666e0(1).m);
    auto b=railUnit(r->field_470.sub_06666e0(0).m);
    if (scale!=1) {
        auto v=a+_mm_set1_ps(scale)*(b-a);
        b=UnkV_NormalizeOr(v,UnkV_Dot3(v,v),b);
    }
    float dot=_mm_cvtss_f32(UnkV_Dot3(a,b));
    auto cross=cycle(a*cycle(b)-b*cycle(a));
    float len=sqrtf(_mm_cvtss_f32(UnkV_Dot3(cross,cross)));
    auto axis=_mm_setr_ps(1,0,0,0);
    float angle=0;
    if (dot<0.999999f) {
        if (len>1e-5f) {
            axis=cross/_mm_set1_ps(len);
            angle=2*atan2f(sqrtf(MaxF(0,0.5f-dot*0.5f)),sqrtf(MaxF(0,0.5f+dot*0.5f)));
        } else if (dot<0) {
            axis=_mm_setr_ps(0,1,0,0);
            angle=3.14159265f;
        }
    }
    float limit=scale*0.17453293f;
    float half=(limit>angle ? MaxF(angle,-limit) : limit)*0.5f;
    for (int i=0,n=joints[0]==joints[1] ? 1 : 2;i<n;i++) {
        if (joints[i]<0) continue;
        auto x=*sub_09f6c50(cache,joints[i]);
        auto q=axis*_mm_set1_ps(sinf(half));
        q[3]=cosf(half);
        x.m_rot.m=q*UnkV_RsqrtNR(UnkV_Dot4(q,q));
        sub_09f7160(cache,joints[i],&x);
        if (g_1600edd) sub_09f6a80((const Unk_AnimDataSub28*)cache,(U32)joints[i]);
    }
}

// @func 0x0065dc00
void RailVehicle::DebugDraw()
{
    if (!sub_001b080(sub_0a73e90(),m_pHandle,field_8c)) return;
    if (field_828) slot<void>(field_828,0x28);
    if (g_1600ed8) {
        field_470.sub_0666a70();
        if (auto p=field_470.sub_0666360()) sub_0789f20(p,nullptr);
    }
    if (!g_1600ed9 && !g_1600eda) return;
    static const char* const names[]={"invalid","vibrate","vibrate-na","turn-l","turn-r","bump"};
    RECON_ASSERT(field_7ec>=-1 && field_7ec<5,
        "iAnimStateNameIndex >= 0 && iAnimStateNameIndex < ARRAY_ELEMENT_COUNT(kAnimationStateName)",
        RAIL_VEHICLE_FILE,"DebugDraw",0x6bd);
    char buf[1024];
    int n=snprintf(buf,sizeof(buf),"%s\n",vf_30());
    if ((unsigned)n>=sizeof(buf)) n=sizeof(buf)-1;
    if (g_1600eda) {
        snprintf(buf+n,sizeof(buf)-n,"anim: %s turn: %.2f(%.2f) %s\nfacing: %s (req %s)\n",
                 names[field_7ec+1],at<float>(this,0x800),at<float>(this,0x804),
                 field_840&0x400 ? "(missing)" : "","front","front");
    } else {
        auto name=sub_0784d80(field_470.sub_0666360());
        float arc=field_470.sub_06664b0(2,true);
        snprintf(buf+n,sizeof(buf)-n,"%s:  %.1f\ntarget speed:   %.1f m/s\ncurrent speed:  %.1f m/s max: %.1f m/s\naccel:  %.1f\n",
                 name,arc,field_7c8,field_7cc,GetVehicleClass()->field_b4,1.0);
    }
    at<BoundFrame>(this,0xd0).GetLocatorWs();
}

void sub_07e27c0(NdGameObject*,bool);
U8 sub_0062b70(U32);
void sub_07fde00(Unk_07fde00*,U32,bool);
extern void* vt_149b8c0[];

// @func 0x0065a1c0
I32 RailVehicle::vf_60(Unk_ProcessSpawnInfo* info)
{
    at<U32>(this,0x840)=8;
    field_828=nullptr;
    field_830=field_834=field_838=at<U32>(sub_0a74fc0(),0x10);
    pad_83c=0;
    at<U8>(this,0x145)|=0x20;
    I32 result=NdSimpleObject::vf_60(info);
    if (result>0) return result;
    at<U8>(this,0x400)=0;
    auto& pose=at<Locator>(this,0x410);
    pose.m_pos.m=_mm_setzero_ps();
    pose.m_rot.m=_mm_setr_ps(0,0,0,1);
    at<Locator>(this,0x430)=pose;
    field_840&=~0x83;
    at<float>(this,0x7d0)=1;
    field_7c8=field_7cc=0;
    memset(&field_7d4,0,16);
    m_igcBindCount=0;
    field_7ec=-1;
    field_7f0=0;
    at<float>(this,0x800)=at<float>(this,0x804)=0;
    at<I32>(this,0x7fc)=-1;
    at<float>(this,0x7f8)=-__FLT_MAX__;
    field_7e8=0;
    slot<void>(this,0xc8,g_1769bb0.field_b8);
    m_pDcVehicleClass=nullptr;
    at<void*>(this,0x820)=nullptr;
    auto spawn=(Unk_SpawnInfo_14ed1f0*)info;
    U32 id=m_dcVehicleClassStructId=sub_065a9b0(spawn);
    auto dc=(void*)GetVehicleClass();
    field_7a0=CreateHugGroundController(this,at<U32>(dc,0x14));
    if (!field_7a0) {
        sub_0776d40(&g_1642b90,"RailVehicle: Error spawning %s. Invalid hug ground info\n",
                    slot<const char*>(info,0,"unknown"));
        return 0xcf10000;
    }
    field_7a0->field_75d=0;
    Unk_ScriptPointer ptr={nullptr,-1,at<U32>(dc,0x18),nullptr};
    sub_002e8f0(&ptr);
    field_7a8=ptr;
    auto faction=sub_0062b70(at<U32>(dc,0x10));
    if (g_1645f10.sub_07ce750(faction)) vf_3b8(faction);
    sub_07e27c0(this,false);
    sub_07e27a0(this,new Unk_Targetable(this));
    sub_0a04e30((Unk_AttachSystem*)sub_07e05f0(this),5);
    sub_065aaf0(this);
    if (!sub_065ac80(this)) return 0xcf10000;
    auto region=(Unk_07fde00*)operator new(0x40);
    sub_07fde00(region,at<U32>((void*)spawn->field_58,0x28),true);
    sub_07dea80(this,region);
    at<I32>(this,0x7c0)=at<I32>(this,0x7c4)=-1;
    if (Unk_ScriptPointerGet(&field_7a8)) {
        RECON_ASSERT(sub_07dcc00(this),"GetAnimControl()",RAIL_VEHICLE_FILE,"Init",0xd9);
        auto data=at<Unk_AnimData*>(sub_07dcc00(this),0x18);
        for (int i=0;i<2;++i)
            at<I32>(this,0x7c0+4*i)=data->FindJointIndex(at<U32>(Unk_ScriptPointerGet(&field_7a8),4*i));
    }
    U32 def=0;
    auto spline=sub_07824a0(&g_1643670,slot<U32>(info,0x20,0x32b8755bu,&def),0);
    if (!spline) {
        sub_0bedd70("RailVehicle: Can't find spline %s. Does spline exist? Is spline parent spawned?\n","");
        return 0xcf10000;
    }
    sub_065ace0(this,spline);
    auto p=sub_065af00(this);
    auto q=sub_0c6e230(field_470.sub_06666e0(2),Unk_Vec4(_mm_setr_ps(0,1,0,0)),true);
    Unk_Mat44 mat;
    for (int i=0;i<3;i++) {
        __m128 axis=_mm_setzero_ps();
        axis[i]=1;
        mat.row[i].m=_mm_blend_ps(rotate(q.m,axis),_mm_setzero_ps(),8);
    }
    mat.row[3]=p;
    mat.row[3].m[3]=1;
    sub_0cd1060(&pose.m_rot,mat);
    pose.m_pos=mat.row[3];
    sub_07cdd90(pose);
    sub_07e0830(this,3);
    if (id==0x1bb0d334) {
        field_828=operator new(0xc8);
        memset((U8*)field_828+8,0,0x90);
        *(void***)field_828=vt_149b8c0+2;
    }
    if (field_828) slot<void>(field_828,0,this);
    return 0;
}
