// TU 119, game/ai/base, 0x104ac0..0x108ce0, 85 functions. pending4.

#include "unk/ai-game-util.h"
using namespace AiGameUtil;
#define UTIL_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/base/ai-game-util.cpp"


// @func 0x00104ac0
U32 sub_0104ac0() {return sub_0be8750(0x414fde26,sub_0a7d650(),true);}

// @func 0x00104ae0
float sub_0104ae0(float lo,float hi) {return lo+(hi-lo)*sub_0c6f700();}

// @func 0x00104b10
float sub_0104b10() {return sub_0c6f700();}

// @func 0x00104b20
I32 sub_0104b20(I32 lo,I32 hi) {return lo+sub_0c6f800()%(1u-lo+hi);}

// @func 0x00104b50
I32 sub_0104b50(I32 lo,I32 hi,const float* weights,float r)
{
    float sum=0;
    for (I32 i=lo;i<=hi;i++) sum+=weights[i-lo];
    if (r<0) r=sub_0c6f700();
    float threshold=0;
    for (I32 i=lo;i<=hi;i++) {
        threshold+=weights[i-lo]/sum;
        if (threshold>r) return i;
    }
    return hi;
}

// @func 0x00104c00
void sub_0104c00(Unk_Event* event,Process* root)
{
    Process* p=root;
    while ((p=sub_0a6f450(p,root)))
        if (at<U8>(p,0x40)&1) sub_0a72050(event,p,false);
}

// @func 0x00104c60
float sub_0104c60(const float* range)
{
    RECON_ASSERT(range,"pRange",UTIL_FILE,"RandomRange",0x7b);
    return range?sub_0104ae0(range[0],range[1]):0;
}

// @func 0x00104ce0
U32 sub_0104ce0(const U32* range)
{
    RECON_ASSERT(range,"pRange",UTIL_FILE,"RandomRange",0x84);
    return range?sub_0104b20(range[0],range[1]):0;
}

// @func 0x00104d50
bool sub_0104d50() {return sub_0c6f800()&1;}

// @func 0x00104d60
bool sub_0104d60(const Unk_Vec4* start,const Unk_Vec4* dir,float distance,
                        Unk_Vec4* point,Unk_Vec4* normal,U64* surface)
{
    Unk_ProbeResult hit={};
    hit.m_normal.m=_mm_setzero_ps();
    hit.m_t=-1;
    sub_0923d00("",0,"");
    Unk_Vec4 step(dir->m*_mm_set1_ps(distance));
    Unk_ProbeFilter28 filter={0x178a5a};
    if (!(_SimpleProbe(start,&step,&hit,&filter,0,false,0,0)>=0)) return false;
    *point=hit.m_point;
    if (normal) *normal=hit.m_normal;
    if (surface) *surface=hit.m_surface;
    return true;
}

// @func 0x00104e90
bool sub_0104e90(const Unk_Vec4* start,const Unk_Vec4* dir,float distance,Unk_Vec4* point)
{
    return sub_0104d60(start,dir,distance,point,nullptr,nullptr);
}

// @func 0x00104f80
U64 sub_0104f80(NdGameObject* p,NdGameObject* other)
{
    float amount=slot<float>(at<void*>(p,0x3e8),0x108);
    bool same=other && g_1645f10.sub_07ce520(at<U8>(other,0x178),at<U8>(p,0x178));
    return (1ull<<(amount<.5f?47:48))|(1ull<<(same?49:50));
}
U64 sub_0105080(U32 id);

// @func 0x00105020
U64 sub_0105020(NdGameObject* obj)
{
    return sub_0105080(obj?slot<U32>((void*)sub_07e3dd0(obj),0x50):0);
}

// @func 0x00105080
U64 sub_0105080(U32 id)
{
    U32 kind=sub_001fa50(id);
    return (U64(kind==1)<<47)|(U64(kind==2)<<48)|(U64(id==0x3b6fa41c)<<49);
}

// @func 0x001050d0
void RequestVox(Character* n,U32 id,const void* arg)
{
    RECON_ASSERT(n,"pNpc",UTIL_FILE,"RequestVox",0xce);
    slot<void>(slot<void*>(n,0x370),0xb8,id,arg,0);
}

static __m128 cross119(__m128 a,__m128 b)
{
    auto product=a*_mm_permute_ps(b,9)-b*_mm_permute_ps(a,9);
    return _mm_permute_ps(product,9);
}

// Z axis of a rotation quaternion (x, y, z, w), operation for operation as inlined.
static __m128 localZ119(__m128 q)
{
    __m128 x=UnkV_Splat0(q),y=UnkV_Splat1(q),z=UnkV_Splat2(q),w=UnkV_Splat3(q);
    __m128 qq=_mm_mul_ps(q,q);
    __m128 a=_mm_add_ps(_mm_mul_ps(x,z),_mm_mul_ps(w,y));
    __m128 c=_mm_sub_ps(_mm_mul_ps(y,z),_mm_mul_ps(w,x));
    __m128 b=_mm_sub_ps(_mm_setzero_ps(),_mm_add_ps(UnkV_Splat0(qq),UnkV_Splat1(qq)));
    __m128 fwd=_mm_unpackhi_ps(_mm_unpackhi_ps(a,b),c);
    return _mm_add_ps(_mm_add_ps(fwd,fwd),_mm_setr_ps(0,0,1,0));
}

static float len119(__m128 v)
{
    auto sq=UnkV_Dot3(v,v);
    return sq[0]>=1.17549435e-38f?(sq*UnkV_RsqrtNR(sq))[0]:0;
}

static ProcessSnapshot* npcSnapshot119(Process* p,bool checked)
{
    auto snap=at<ProcessSnapshot*>(p,0x80);
    if (checked && !snap) return nullptr;
    if (!sub_0a73a90(snap) && checked) return nullptr;
    U32 bit=*(const U32*)((const U8*)sub_00c6a30()+0x14);
    snap=at<ProcessSnapshot*>(p,0x80);
    return at<U64*>(snap,8)[4+bit/64]&(1ull<<(bit%64))?snap:nullptr;
}
I32 sub_0105360(Unk_ProcessHandle*,I32);

// @func 0x00105150
Unk_ProcessHandle sub_0105150(const Unk_Vec4* start,const Unk_Vec4* direction)
{
    Unk_ProcessHandle visible[100]={};
    U32 count=sub_0105360(visible,100);
    Unk_ProcessHandle best={};
    float nearest=__FLT_MAX__;
    for (U32 i=0;i<count;i++) {
        auto snap=npcSnapshot119(visible[i].m_pRec->m_pProcess,false);
        auto sphere=at<Unk_Vec4>(snap,0xd0).m;
        auto delta=sphere-start->m;
        if (!(sphere[3]>len119(cross119(direction->m,delta)))) continue;
        float sq=UnkV_Dot3(delta,delta)[0];
        if (sq<nearest) {
            nearest=sq;
            best=visible[i];
        }
    }
    return best;
}
bool sub_0105520(Unk_ProcessHandleRec*,U32);

// @func 0x00105360
I32 sub_0105360(Unk_ProcessHandle* out,I32 limit)
{
    if (!out) return 0;
    Unk_NpcManagerAccess2 access;
    auto m=access.m_pMgr;
    U32 count=at<U32>(m,0);
    U32 written=0;
    for (U32 i=0;i<count && written<(U32)limit;i++) {
        auto h=sub_00d1380(m,i);
        if (sub_0105520(h.m_pRec,h.m_id)) out[written++]=h;
    }
    return written;
}

// @func 0x00105520
bool sub_0105520(Unk_ProcessHandleRec* rec,U32 id)
{
    if (!rec || !id || !rec->m_pProcess || rec->m_pProcess->field_8c!=id) return false;
    auto sphere=at<Unk_Vec4>(npcSnapshot119(rec->m_pProcess,true),0xd0);
    return sub_0aaa8a0((Unk_RenderCamera*)sub_0aa82a0(0),(const Unk_Vec4f*)&sphere);
}

// @func 0x001055d0
bool sub_01055d0(Process* p)
{
    if (!p) return false;
    auto forward=localZ119(sub_074a020(0).m_rot.m);
    auto origin=sub_074a020(0).m_pos.m;
    auto sphere=at<Unk_Vec4>(sub_0acf4e0(sub_07e0050(p)),0).m;
    auto offset=sphere-origin;
    // Q14: swapped-pair horizontal sums (vaddps operand order of the original).
    if (UnkV_Dot3P(offset,forward)[0]<0) return false;
    auto side=cross119(forward,offset);
    return (sphere*sphere)[3]>UnkV_Dot3P(side,side)[0];
}

static bool is119(Process* p,U32 type)
{
    return sub_0bebb00(at<Unk_TypeRecord*>(p,0x38),type);
}
static Process* from119(void* p,int offset)
{
    auto& h=at<Unk_ProcessHandle>(p,offset);
    return Unk_ProcessFromHandle(h);
}
static void* inventory119(void* p)
{
    return at<void*>(at<void*>(at<void*>(p,0x610),8),0x98);
}

// @func 0x00105710
U32 sub_0105710(Process* p)
{
    if (!p) return 0;
    // 0x10574f takes the zero-result path when the property is absent.
    if (is119(p, 0xc45de637))
        return sub_0a7f180(p, 0xff44a856) ? sub_06c0f30(p) : 0;
    if (is119(p,0x262e333b)) return at<U8>(p,0x425)&1?0:at<U32>(p,0x500);
    if (is119(p,0x5904944a)) {
        auto entry=((ItemPickup*)p)->sub_02c0c90();
        return entry?*(const U32*)((const U8*)entry+0x10):0;
    }
    if (!is119(p,0x5969341b)) return 0;
    auto target=from119(p,0x3e0);
    if (!target || !is119(target,0xac6f8fdd)) return 0;
    // Q14: read the recipient before boxing p and reserve the return
    // slot ahead of the pointer argument and three invalid arguments.
    auto* receiver = target->m_pHandle;
    const U32 receiverId = target->field_8c;
    Unk_BoxedValue value, param0, param1, param2, param3;
    param0.m_type = 9;
    sub_0becb40((void**)&param0.m_value, p);
    param1.m_type = 0;
    param1.m_value = 0;
    param2.m_type = 0;
    param2.m_value = 0;
    param3.m_type = 0;
    param3.m_value = 0;
    sub_0a71ca0(&value, nullptr, 0, 0xc10c134c, receiver, receiverId,
                &param0, &param1, &param2, &param3);
    return value.m_type?(U32)value.m_value:0;
}

// @func 0x00105910
Process* sub_0105910(Character* n,U32 id)
{
    if (!id) return nullptr;
    auto inv=inventory119(n);
    if (!inv) return nullptr;
    auto p=slot<Process*>(inv,0xe8);
    if (p && sub_0105710(p)==id) return p;
    slot<void>(inv,0x98);
    bool flag=false;
    p=sub_00bfa40(n,id,-1,&flag);
    if (p) slot<void>(inv,0xc8,p);
    return p;
}

static void interact119(Process* item,Character* who,int line)
{
    auto control=slot<NdInteractControl*>(item,0x1e8);
    RECON_ASSERT(control,"pInteractCtrl",UTIL_FILE,"PickupItemImmediate",line);
    sub_07ad600(control,item,(Process*)who,0);
}

// @func 0x001059c0
void* PickupItemImmediate(Character* n,Process* item)
{
    if (!item) return nullptr;
    Process* selected=nullptr;
    if (is119(item,0xc45de637) || is119(item,0x5a749586)) {
        auto old=slot<Process*>(n,0x718);
        interact119(item,n,0x19b);
        selected=slot<Process*>(n,0x718);
        if (selected==old) selected=nullptr;
    } else if (is119(item,0x310f465e)) {
        interact119(item,n,0x1a8);
        Unk_BoxedValue result,empty[4]={};
        auto p=(Process*)n;
        sub_0a71ca0(&result,p?p->m_pHandle:nullptr,p?p->field_8c:0,0x60389c5e,
                    item->m_pHandle,item->field_8c,empty,empty+1,empty+2,empty+3);
        selected=item;
    }
    if (auto inv=inventory119(n)) slot<void>(inv,0xc8,selected);
    return selected;
}

// @func 0x00105bd0
bool sub_0105bd0(Character*,Process* item,const U32* ids)
{
    if (!item || !(is119(item,0xc45de637) || is119(item,0x5a749586) || is119(item,0x310f465e))) return false;
    if (ids) sub_0105710(item);
    return true;
}

// @func 0x00105c50
bool sub_0105c50(Character* n)
{
    Unk_FindNavMeshParams q={};
    q.m_pos=at<BoundFrame>(n,0xd0).GetLocatorWs().m_pos;
    q.m_radius=1;
    q.m_yThreshold=.7f;
    sub_089a6e0(g_1520860,&q);
    return q.m_pMesh!=nullptr;
}
struct Unk_Float4 { float x, y, z, w; };
struct Query119 {
    Character* npc;
    Unk_Vec4 origin;
    Process* nearest;
    Unk_Vec4 limit;
    const U32* ids;
    I32 count;
};
static_assert(offsetof(Query119,ids)==0x40,"query layout");
bool sub_0105d40(Process*,void*);

// @func 0x00105cb0
Process* sub_0105cb0(void* owner,const Unk_Float4* scale,const U32* ids,int count)
{
    Query119 q;
    q.npc=(Character*)owner;
    q.nearest=nullptr;
    q.origin=at<BoundFrame>(owner,0xd0).GetLocatorWs().m_pos;
    auto s=_mm_loadu_ps(&scale->x);
    q.limit.m=s*s;
    q.ids=ids;
    q.count=count;
    sub_0a7a750(&g_1769bb0,g_1769bb0.field_c0,sub_0105d40,&q);
    return q.nearest;
}

// @func 0x00105d40
bool sub_0105d40(Process* item,void* data)
{
    auto q=(Query119*)data;
    if (!sub_0105bd0(q->npc,item,q->ids)) return true;
    Locator loc=at<BoundFrame>(item,0xd0).GetLocatorWs();
    auto point=loc.m_pos;
    auto delta=q->origin.m-point.m;
    // Q14: swapped-pair horizontal sum (vaddps operand order of the original).
    auto distance=UnkV_SafeSqrt(UnkV_Dot3P(delta,delta));
    if (_mm_movemask_ps(_mm_cmplt_ps(distance,q->limit.m))==15 &&
        inZone119(sub_00b8630(q->npc),&point,nullptr,.5f)) {
        q->nearest=item;
        q->limit.m=distance;
    }
    return true;
}

// @func 0x00105e80
Process* sub_0105e80(Character* n)
{
    auto inv=inventory119(n);
    return inv?slot<Process*>(inv,0xe8):nullptr;
}

// @func 0x00105eb0
Process* sub_0105eb0(Character* n) {return sub_0105e80(n);}

// @func 0x00105ee0
bool sub_0105ee0(Character* n) {return sub_0105e80(n)!=nullptr;}

struct Curve119 {
    I32 count;
    struct Key {float value,threshold;} keys[1];
};
static float unit119(float t) {return t>0?(t<1?t:1):0;}

// @func 0x00105f10
float sub_0105f10(const Curve119* curve,float x)
{
    if (!curve || !curve->count) return __FLT_MAX__;
    auto keys=curve->keys;
    if (x>keys[0].threshold) return keys[0].value;
    for (I32 i=1;i<curve->count;i++) {
        if (x>keys[i].threshold) {
            float t=unit119((x-keys[i-1].threshold)/(keys[i].threshold-keys[i-1].threshold));
            return (1-t)*keys[i-1].value+t*keys[i].value;
        }
    }
    return curve->count<0?__FLT_MAX__:keys[curve->count-1].value;
}

// @func 0x00105fe0
I32 sub_0105fe0(const Curve119* curve,float x)
{
    if (!curve || !curve->count) return -1;
    if (curve->keys[0].value>x) return 0;
    I32 i=1;
    for (;i<curve->count;++i) if (curve->keys[i].value>x) break;
    return i;
}
// Single ret.

// @func 0x00106030
void sub_0106030() {}


// @func 0x00106040
const char* sub_0106040(I32 i)
{
    static const char* const names[]={"Unknown","Harmless","Fist","Melee","Firearm","Creature"};
    return i>=0&&i<6?names[i]:"<unknown>";
}

// @func 0x00106060
I32 sub_0106060(void* item)
{
    if (item && sub_06c1070(item)) return 4;
    // Q14: Match the branch order at the return.
    if (item && ((ProcessWeaponBase*)item)->sub_06c1390()) return 3;
    return 2;
}
I32 sub_01061e0(NdGameObject*);

// @func 0x001060b0
I32 sub_01060b0(Unk_ProcessHandleRec* rec,U32 id)
{
    Unk_ScopedProcessWriteLock lock("",0,"");
    Process* p=rec && id?rec->m_pProcess:nullptr;
    if (p && p->field_8c==id) {
        if (g_177157b|g_177157c) CheckProcessAccessConflict(p);
        if (g_177157d) RecordProcessAccess(p,"",0,"");
    } else p=nullptr;
    return sub_01061e0((NdGameObject*)p);
}

// @func 0x001061e0
I32 sub_01061e0(NdGameObject* obj)
{
    auto p=(Process*)sub_07be6b0((const Process*)obj);
    if (!p) return 1;
    if (slot<bool>(p,0x6c0)) return 9;
    U32 id=slot<U32>(p,0x270);
    if (id==0xa525823e || id==0x47332a86) return 4;
    return Unk_TypeRecordIsA(at<void*>(p,0x38),&g_15790d0)?4:3;
}

// @func 0x00106270
U32 sub_0106270(void* item)
{
    if (item) {
        if (auto def=sub_06c10f0(item)) return def[0x20]?3:2;
        if (sub_06c1070(item)) return 3;
        if (((ProcessWeaponBase*)item)->sub_06c1390()) return 2;
    }
    return 0;
}

// @func 0x001062e0
StringId32 sub_01062e0(I32 i)
{
    switch (i) {
    case 0: return 0xfa6c3b52;
    case 1: return 0xc6fe7863;
    case 2: return 0x54b4d6f4;
    case 3: return 0x4ea61eea;
    case 4: return 0x2d591c30;
    case 5: return 0x6cc50261;
    case 6: return 0xd4c25ac0;
    case 7: return 0xaf661882;
    case 8: return 0xa2459fab;
    case 9: return 0x8fed4799;
    default: return 0;
    }
}

// @func 0x00106300
U32 sub_0106300(U32 i)
{
    // Q14: switched on as int (cmp 4; ja; movsxd), see sub_0106320.
    switch (I32(i)) {
    case 0: return 0xfa6c3b52;
    case 1: return 0xf114b39d;
    case 2: return 0xbffc9108;
    case 3: return 0xefc5ba0;
    case 4: return 0x37ff0408;
    default: return 0;
    }
}

// @func 0x00106320
const char* sub_0106320(U32 i)
{
    // Q14: the original switches on a signed enum (cmp 3; ja; movsxd), so the
    // U32 parameter of the shared declaration is switched on as int.
    switch (I32(i)) {
    case 0: return "unknown";
    case 1: return "friend";
    case 2: return "neutral";
    case 3: return "enemy";
    default: return "<error>";
    }
}

// @func 0x00106340
const char* sub_0106340(I32 i)
{
    static const char* const names[]={"any","none","partial","full"};
    return (U32)i+1<4?names[i+1]:"???";
}

// @func 0x00106360
Unk_Vec4 sub_0106360(I32 level,bool alternate)
{
    static const Unk_Vec4 full[]={Unk_Vec4(_mm_setr_ps(1,0,0,1)),Unk_Vec4(_mm_setr_ps(0,1,0,1))};
    static const Unk_Vec4 partial[]={Unk_Vec4(_mm_setr_ps(.5f,0,0,1)),Unk_Vec4(_mm_setr_ps(0,.5f,0,1))};
    static const Unk_Vec4 none[]={Unk_Vec4(_mm_set1_ps(1)),Unk_Vec4(_mm_setr_ps(0,0,1,1))};
    static const Unk_Vec4 any[]={Unk_Vec4(_mm_set1_ps(1)),Unk_Vec4(_mm_setr_ps(0,0,1,1))};
    switch (level) {
    case -1:return any[alternate];
    case 1:return partial[alternate];
    case 2:return full[alternate];
    default:return none[alternate];
    }
}
static void nearCamera119(Character* p,const __m128& pos)
{
    auto d=at<Unk_Vec4>(sub_0aa82a0(0),0x230).m-pos;
    // Q14: swapped-pair horizontal sum (vaddps operand order of the original).
    if (UnkV_AllTrue(_mm_cmplt_ps(UnkV_Dot3P(d,d),_mm_set1_ps(400)))) slot<void>(p,0x30);
}

// @func 0x001064d0
void sub_01064d0(Character* p,Unk_ActionPack* pack)
{
    if (!pack) return;
    at<BoundFrame>(p,0xd0).GetLocatorWs();
    auto pos=at<BoundFrame>(pack,0x20).GetLocatorWs().m_pos.m;
    nearCamera119(p,pos-sub_0898be0(pack).m*_mm_set1_ps(.25f));
}

// @func 0x00106590
void sub_0106590(Character* p,Unk_ActionPack* pack) {sub_01064d0(p,pack);}

// @func 0x00106650
void sub_0106650(Character* p,const Unk_Vec4* pos)
{
    at<BoundFrame>(p,0xd0).GetLocatorWs();
    nearCamera119(p,pos->m);
}

// @func 0x001066d0
void sub_01066d0(Character* p,const Unk_Vec4* pos) {sub_0106650(p,pos);}

// @func 0x00106750
const char* sub_0106750(I32 i)
{
    static const char* const names[]={"none","mild","strong"};
    return (U32)i+1<3?names[i+1]:"???";
}

// @func 0x00106770
Unk_AiEntity* sub_0106770(Character* n)
{
    auto p=slot<Process*>(at<void*>(&g_1524a70,0),0x60,0);
    return p?sub_021cab0(at<void*>(n,0xf40),{p->m_pHandle,p->field_8c}):nullptr;
}

// @func 0x001067c0
bool sub_01067c0(Unk_AiEntity* entity)
{
    auto p=entity?from119(entity,0x38):nullptr;
    return p && Unk_TypeRecordIsA(at<void*>(p,0x38),&g_1645530) && slot<bool>(p,0x6c0);
}

struct KnownEntities119 {
    Unk_AiEntity* first;
    Unk_AiEntity* end;
    explicit KnownEntities119(Character* n) {
        first=sub_021ac60(at<void*>(n,0xf40));
        end=sub_021ac70(at<void*>(n,0xf40));
    }
    static Unk_AiEntity* next(Unk_AiEntity* e) {return at<Unk_AiEntity*>(e,0);}
};
static bool enemy119(Unk_AiEntity* e,const char* func,int line)
{
    RECON_ASSERT(e,"pEntity",UTIL_FILE,func,line);
    return sub_020aed0(e) && sub_020c870(e)==3;
}
static Process* npc119(Unk_AiEntity* e)
{
    auto p=from119(e,0x38);
    return p && Unk_TypeRecordIsA(at<void*>(p,0x38),g_156feb0)?p:nullptr;
}
static Unk_AiEntity* reverse119(Character* n,Unk_AiEntity* e)
{
    auto p=npc119(e);
    if (!p || slot<bool>(p,0x6c0)) return nullptr;
    auto owner=(Process*)n;
    return sub_021cab0(at<void*>(p,0xf40),{owner->m_pHandle,owner->field_8c});
}
static int visibility119(Unk_AiEntity* e) {return (I32)(at<U32>(e,0x1fc)<<28)>>28;}


// @func 0x001068a0
Unk_AiFrame sub_01068a0(Character* n,I32 index)
{
    KnownEntities119 list(n);
    I32 last=-0x40000000;
    for (auto e=list.first;e!=list.end;e=list.next(e)) {
        if (!enemy119(e,"GetTimeSinceLastSeenByKnownEnemies",0x3b7)) continue;
        if (auto other=reverse119(n,e)) {
            I32 stamp=sub_020b3c0(other,index).m_value;
            if (stamp>last) last=stamp;
        }
    }
    Unk_AiFrame result;
    result.m_value=((Process*)n)->field_b0->m_frame-(U32)last;
    return result;
}

// @func 0x00106ab0
bool sub_0106ab0(Character* n,Process** out)
{
    KnownEntities119 list(n);
    for (auto e=list.first;e!=list.end;e=list.next(e)) {
        if (!enemy119(e,"CanSeeAnyEnemyAimingAtMe",0x3dc) || sub_01067c0(e)) continue;
        if (sub_020c010(e,(Process*)n)) {
            if (out) if (auto p=npc119(e)) *out=p;
            return true;
        }
    }
    if (out) *out=nullptr;
    return false;
}

// @func 0x00106c50
bool sub_0106c50(Character* n,I32 minimum)
{
    if (minimum<1) minimum=1;
    KnownEntities119 list(n);
    for (auto e=list.first;e!=list.end;e=list.next(e))
        if (enemy119(e,"HasAnyVisibleEnemies",0x401) && visibility119(e)>=minimum && !sub_01067c0(e))
            return true;
    return false;
}

// @func 0x00106d40
bool sub_0106d40(Character* n,I32 minimum)
{
    if (minimum<1) minimum=1;
    KnownEntities119 list(n);
    for (auto e=list.first;e!=list.end;e=list.next(e)) {
        if (!enemy119(e,"CanAnyVisibleEnemiesSeeMe",0x419) || visibility119(e)<minimum) continue;
        if (auto other=reverse119(n,e)) {
            Unk_AiFrame limit;
            limit.m_value=300;
            if (sub_020d0c0(other,sub_020bed0(other)?-1:2,limit)) return true;
        }
    }
    return false;
}
static __m128 enemyDist119(Unk_AiEntity* e,__m128 pos)
{
    auto d=pos-sub_020b6c0(e,sub_020cc60(e)).m;
    return UnkV_Dot3(d,d);
}
// Q14: the same with the swapped-pair add order.
static __m128 enemyDist119P(Unk_AiEntity* e,__m128 pos)
{
    auto d=pos-sub_020b6c0(e,sub_020cc60(e)).m;
    return UnkV_Dot3P(d,d);
}

// World position through a scoped Locator, whose slot the entity lookups below reuse.
static __m128 posWs119(Character* n)
{
    Locator loc=at<BoundFrame>(n,0xd0).GetLocatorWs();
    return loc.m_pos.m;
}

// @func 0x00106f30
bool sub_0106f30(Character* n,const Unk_Vec4* range)
{
    KnownEntities119 list(n);
    auto pos=posWs119(n);
    if (list.first==list.end) return false;
    auto threshold=range->m*range->m;
    for (auto e=list.first;e!=list.end;e=list.next(e)) {
        if (!enemy119(e,"KnowsAboutAnyNearbyEnemies",0x445) || sub_01067c0(e)) continue;
        if (_mm_movemask_ps(_mm_cmplt_ps(enemyDist119P(e,pos),threshold))==15) return true;
    }
    return false;
}

// @func 0x00107080
void CollectClosestThreats(Character* n,Unk_AiEntity** entities,float* weights,U32 limit,U32* count)
{
    *count=0;
    auto pos=at<BoundFrame>(n,0xd0).GetLocatorWs().m_pos.m;
    KnownEntities119 list(n);
    for (auto e=list.first;e!=list.end;e=list.next(e)) {
        if (!enemy119(e,"CollectClosestThreats",0x45d) || sub_01067c0(e)) continue;
        float sq=enemyDist119(e,pos)[0];
        sub_020bed0(e);
        U32 i=*count;
        if (i<limit) ++*count;
        else {
            // The original compares the stored weight to squared distance.
            for (i=0;i<limit;i++) if (weights[i]>sq) break;
            if (i==limit) continue;
        }
        entities[i]=e;
        weights[i]=1.f/(sq>1?sq:1);
    }
}

// @func 0x00107320
void sub_0107320(Process* p,U32 a,U32 b,U32 c,bool flag)
{
    if (!p || !sub_07dcc00((NdGameObject*)p)) return;
    if (auto state=sub_09f9630(sub_07dcc00((NdGameObject*)p))) {
        at<U32>(state,0x80)=a;
        at<U32>(state,0x84)=b;
        at<U32>(state,0x88)=c;
        at<bool>(state,0x8c)=flag;
    }
}

// @func 0x00107390
float sub_0107390(Unk_NavCharacter* p,float current,float target,float speed)
{
    if (!p) return current;
    float t=speed*((Process*)p)->field_b0->m_deltaTime;
    return current+(target-current)*(t<=1?(t>=0?t:0):1);
}

// @func 0x001073e0
bool sub_01073e0(Process* p,U32 id,float a,float b)
{
    auto script=sub_07762f0(&g_1642b90,0xd159a3f5,nullptr,nullptr,true,0,nullptr);
    if (!script) return false;
    auto vars=(SsInstance*)((U8*)script+0xc8);
    sub_0765e70(vars,0x65e40c7c,at<U32>(p,0xa8));
    sub_0765e70(vars,0xde926993,id);
    sub_0766040(a,vars,0x82a42925);
    sub_0766040(b,vars,0x351aafe2);
    auto obj=(Process*)script;
    // Q14: read the recipient before setting up four separate invalid arguments.
    // PushParam skips these, so only type and payload are initialized.
    auto* receiver = obj->m_pHandle;
    const U32 receiverId = obj->field_8c;
    Unk_BoxedValue param0, param1, param2, param3, ret;
    param0.m_type = 0;
    param0.m_value = 0;
    param1.m_type = 0;
    param1.m_value = 0;
    param2.m_type = 0;
    param2.m_value = 0;
    param3.m_type = 0;
    param3.m_value = 0;
    sub_0a71ca0(&ret, nullptr, 0, 0x0cfbdd92, receiver, receiverId,
                &param0, &param1, &param2, &param3);
    return true;
}

// @func 0x00107520
bool sub_0107520(Unk_NavCharacter* n)
{
    if (!sub_0867170(n) || slot<bool>(n,0x9b0,0)) return false;
    auto ctrl=at<void*>(n,0x610);
    auto action=ctrl?slot<void*>(ctrl,0x60):nullptr;
    return action && !slot<bool>(action,0x60) && slot<bool>(action,0xc8);
}

// @func 0x001075a0
bool sub_01075a0(Character* n,bool* flag)
{
    *flag=false;
    U32 kind=sub_086b7c0(n);
    if (kind==3) *flag=true;
    return kind!=1 && kind!=2;
}

static I32 count119(const Unk_PathWaypoints* path)
{
    RECON_ASSERT((U32)path->m_count<=64,"m_count >= 0 && m_count <= kMaxCount",
                 "../../shared/src\\gamelib/gameplay/nav/path-waypoints.h","GetWaypointCount",0x26);
    return (U32)path->m_count<=64?path->m_count:0;
}
static __m128 norm119(__m128 v)
{
    // Q14: swapped-pair horizontal sum (vaddps operand order of the original).
    return UnkV_NormalizeOr(v,UnkV_Dot3P(v,v),_mm_setzero_ps());
}

// @func 0x001075e0
bool sub_01075e0(const Unk_PathWaypoints* path,Unk_Vec4* dir)
{
    if (path && count119(path)>1) {
        dir->m=norm119(path->m_points[1].m-path->m_points[0].m);
        return true;
    }
    dir->m=_mm_setzero_ps();
    return false;
}

// @func 0x001076c0
bool sub_01076c0(const Unk_PathWaypoints* path,Unk_Vec4* dir)
{
    I32 n=path?count119(path):0;
    dir->m=n>1?norm119(path->m_points[n-1].m-path->m_points[n-2].m):_mm_setzero_ps();
    return n>1;
}

// @func 0x001077c0
bool sub_01077c0(const Unk_PathWaypoints* path,const Unk_Vec4* distance,Unk_Vec4* point)
{
    int n=path?count119(path):0;
    if (!n) {
        point->m=_mm_setzero_ps();
        return false;
    }
    float total=0;
    for (int i=1;i<n;i++) {
        auto start=path->m_points[i-1].m;
        auto segment=path->m_points[i].m-start;
        float len=len119(segment);
        if (_mm_movemask_ps(_mm_cmplt_ps(distance->m,_mm_set1_ps(total+len)))==15) {
            float inv=_mm_rcp_ps(_mm_set1_ps(len))[0];
            inv+=inv*(1-len*inv);
            float t=(distance->m[0]-total)*inv;
            point->m=start+segment*_mm_set1_ps(t<=1?(t>=0?t:0):1);
            return true;
        }
        total+=len;
    }
    *point=path->m_points[n-1];
    return true;
}

// The public walker exposes only its direction. Name the remaining
// components locally for the segment traversal and path trimming routines.
struct Walker119 {
    const Unk_PathWaypoints* path;
    Unk_Vec4 dir,base,length,travelled,offset,segment;
    I32 index;
    bool end,valid;
    void select(I32 i) {
        base=path->m_points[i];
        auto delta=path->m_points[i+1].m-base.m;
        // Q14: swapped-pair horizontal sum (vaddps operand order of the original).
        segment.m=UnkV_SafeSqrt(UnkV_Dot3P(delta,delta));
        dir.m=norm119(delta);
    }
};
static_assert(offsetof(Walker119,valid)==0x75,"walker layout");
static const Walker119& walker119(const Unk_PathWalker* w) {return *(const Walker119*)w;}


// @func 0x00107970
void sub_0107970(Unk_PathWaypoints* path,const Unk_Vec4* trim)
{
    Unk_Vec4 remaining(_mm_set1_ps(path->sub_08975f0())-trim->m);
    int index=0;
    Unk_Vec4 point;
    if (_mm_movemask_ps(_mm_cmple_ps(remaining.m,_mm_set1_ps(__FLT_EPSILON__)))==15) {
        point.m=count119(path)>0?path->m_points[0].m:_mm_setzero_ps();
    } else {
        Unk_PathWalker w;
        sub_0108080(&w,path);
        if (!walker119(&w).valid) return;
        sub_0107d40(&w,&remaining);
        auto& current=walker119(&w);
        index=current.index;
        point=path->m_points[index];
        if (_mm_movemask_ps(_mm_cmpgt_ps(current.offset.m,_mm_setzero_ps()))==15 && index<count119(path)-1) {
            auto delta=path->m_points[++index].m-point.m;
            point.m+=current.offset.m*norm119(delta);
        }
    }
    while (count119(path)-1>index) --path->m_count;
    path->sub_0897210(point);
}

// @func 0x00107d30
bool sub_0107d30(const Unk_PathWalker* w) {return walker119(w).valid;}

// @func 0x00107d40
void sub_0107d40(Unk_PathWalker* w,const Unk_Vec4* step)
{
    auto& cursor=*(Walker119*)w;
    if (!cursor.valid || cursor.end) return;
    int last=count119(cursor.path)-1;
    auto zero=_mm_setzero_ps();
    auto remaining=step->m;
    bool exhausted=false;
    while (_mm_movemask_ps(_mm_cmpgt_ps(remaining,zero))==15) {
        cursor.offset.m+=remaining;
        if (_mm_movemask_ps(_mm_cmpgt_ps(cursor.offset.m,cursor.segment.m))!=15) {
            cursor.travelled.m+=remaining;
            break;
        }
        auto excess=_mm_max_ps(zero,cursor.offset.m-cursor.segment.m);
        cursor.travelled.m+=remaining-excess;
        cursor.offset.m=zero;
        if (++cursor.index>=last) {
            exhausted=true;
            break;
        }
        cursor.select(cursor.index);
        remaining=excess;
    }
    cursor.travelled.m=_mm_min_ps(_mm_max_ps(cursor.travelled.m,zero),cursor.length.m);
    auto nearEnd=_mm_cmple_ps(cursor.length.m-_mm_set1_ps(.001f),cursor.travelled.m);
    if (!exhausted && _mm_movemask_ps(nearEnd)!=15) return;
    cursor.end=true;
    cursor.index=last;
    cursor.base=cursor.path->m_points[last];
    if (last>0) cursor.dir.m=norm119(cursor.base.m-cursor.path->m_points[last-1].m);
    cursor.offset.m=cursor.segment.m=zero;
    cursor.travelled=cursor.length;
}

// @func 0x00107ff0
I32 sub_0107ff0(const Unk_PathWalker* w) {return walker119(w).index;}

// @func 0x00108000
Unk_Vec4 sub_0108000(const Unk_PathWalker* w) {return walker119(w).offset;}

// @func 0x00108010
void sub_0108010(Unk_PathWaypoints* path,const Unk_Vec4* trim)
{
    sub_0107970(path,trim);
    int n=count119(path);
    if (n) at<Unk_Vec4>(path,0x450)=path->m_points[(U32)(n-1)];   // Q14: zero-extended index (mov eax, eax)
}

// @func 0x00108080
void sub_0108080(Unk_PathWalker* w,const Unk_PathWaypoints* path)
{
    auto& cursor=*(Walker119*)w;
    cursor.path=path;
    cursor.dir.m=cursor.base.m=cursor.length.m=_mm_setzero_ps();
    cursor.travelled.m=cursor.offset.m=cursor.segment.m=_mm_setzero_ps();
    cursor.index=0;
    cursor.end=true;
    cursor.valid=false;
    if (!path || count119(path)<=0) return;
    cursor.valid=true;
    if (count119(cursor.path)>1) {
        auto delta=cursor.path->m_points[1].m-cursor.path->m_points[0].m;
        // Q14: swapped-pair horizontal sum (vaddps operand order of the original).
        cursor.segment.m=UnkV_SafeSqrt(UnkV_Dot3P(delta,delta));
        cursor.dir.m=norm119(delta);
        cursor.end=false;
    } else {
        cursor.dir.m=_mm_setzero_ps();
        cursor.segment.m=_mm_setzero_ps();
        cursor.end=true;
    }
    cursor.base=cursor.path->m_points[0];
    cursor.offset.m=_mm_setzero_ps();
    cursor.length.m=_mm_set1_ps(cursor.path->sub_08975f0());
}

// @func 0x00108240
bool sub_0108240(const Unk_PathWalker* w) {return walker119(w).end;}

// @func 0x00108250
Unk_Vec4 sub_0108250(const Unk_PathWalker* w)
{
    auto& c=walker119(w);
    return Unk_Vec4(c.base.m+c.dir.m*c.offset.m);
}

// @func 0x00108270
Unk_Vec4 sub_0108270(const Unk_PathWalker* w) {return walker119(w).travelled;}

// @func 0x00108280
Unk_Vec4 sub_0108280(const Unk_PathWalker* w)
{
    auto& c=walker119(w);
    return Unk_Vec4(c.length.m-c.travelled.m);
}


// @func 0x001082a0
Unk_Vec4 sub_01082a0(Unk_AiEntity* e,const Unk_AiFrame* ahead)
{
    auto p=from119(e,0x38);
    if (!p) return sub_020b6c0(e,sub_020cc60(e));
    auto nav=(Unk_NavCharacter*)p;
    auto& frame=at<BoundFrame>(p,0xd0);
    if (!Unk_TypeRecordIsA(at<void*>(p,0x38),g_167af58) || !sub_08693c0(nav) ||
        slot<void*>(p,0x850) || !sub_086b7d0(nav)) return frame.GetLocatorWs().m_pos;
    int mode=at<I32>(p,0x668);
    float speed=mode==1?3.f:mode==2?6.f:1.5f;
    I32 ticks=ahead->m_value;
    auto parent=*frame.GetParentSpace();
    frame.GetLocatorWs();
    auto path=(const Unk_PathWaypoints*)sub_086b860(nav);
    Unk_Vec4 distance(_mm_set1_ps((ticks/300.f)*speed)),point;
    if (!sub_01077c0(path,&distance,&point)) return frame.GetLocatorWs().m_pos;
    return Unk_Vec4(parent.m_pos.m+UnkQ_Rotate(parent.m_rot.m,point.m));
}

// @func 0x00108640
bool sub_0108640(Unk_NavCharacter* n,const Unk_Vec4* goal,const Unk_Vec4* threshold)
{
    auto path=(const Unk_PathWaypoints*)sub_086b860(n);
    if (!sub_0867170(n) || slot<void*>(n,0x850) || !path) return false;
    if (sub_06e0110(sub_08695f0((Process*)n),*goal,Unk_Vec4(_mm_set1_ps(1)))) return false;
    Unk_Vec4 oldDir,newDir;
    if (!sub_01075e0(path,&oldDir)) return false;
    auto parent=*at<BoundFrame>(n,0xd0).GetParentSpace();
    auto start=at<Unk_Vec4>(n,0x110);
    auto ctrl=sub_08693c0(n);
    Unk_PathFindResults result;
    memset(&result,0,sizeof(result));
    result.field_410=-1;
    result.field_444=__FLT_MAX__;
    auto current=sub_08693c0(n);
    auto poly=at<Unk_NavId>(ctrl,8);
    NavPolyHandle end(nullptr);
    bool ok=sub_089ffa0(current,parent,(Process*)n,start,*goal,poly,end.m_id,&result);
    if ((U32)result.m_count-1<64 && !ok) return false;
    if (!sub_01075e0((const Unk_PathWaypoints*)&result,&newDir)) return false;
    return !sub_06e0150(oldDir,newDir,*threshold);
}


// @func 0x001089a0
void sub_01089a0(Character* p,float rate)
{
    if (auto anim=sub_07dcc00((NdGameObject*)p))
        if (auto state=sub_09f9630(anim)) at<float>(state,0xa0)=rate;
}

// @func 0x001089e0
void sub_01089e0(Character* p)
{
    Locator loc=at<BoundFrame>(p,0xd0).GetLocatorWs();
    auto pos=loc.m_pos;
    Unk_Vec4 angle(_mm_set1_ps(80));
    sub_01089a0(p,sub_037e1a0(&pos,(const float*)&angle)?1:1.2f);
}

// @func 0x00108a70
void sub_0108a70(Character* p) {sub_01089a0(p,1);}

// @func 0x00108aa0
U32 sub_0108aa0(U32 i)
{
    // Q14: switched on as int (cmp 0x10; ja; movsxd), see sub_0106320.
    switch (I32(i)) {
    case 0: return 0xcf60b89d;
    case 1: return 0x4f849d14;
    case 2: return 0xf0b04201;
    case 3: return 0x6bb2ae88;
    case 4: return 0x58f3fc46;
    case 5: return 0xc4b361f0;
    case 6: return 0xa36cd4e0;
    case 7: return 0x4a25d546;
    case 8: return 0x560edf3e;
    case 9: return 0xbc1c6da4;
    case 10: return 0x30d634fe;
    case 11: return 0xde420f16;
    case 12: return 0x67c9a71e;
    case 13: return 0x5e87d215;
    case 14: return 0x53c4f4cc;
    case 15: return 0x5705e97b;
    case 16: return 0x4942b97e;
    default: return 0;
    }
}

// @func 0x00108ac0
U32 sub_0108ac0(U32 id)
{
    for (U32 i=1;i<=16;i++) if (id==sub_0108aa0(i)) return i;
    return 0;
}

// @func 0x00108c00
bool sub_0108c00(Unk_NavMesh* mesh)
{
    if (!mesh) return false;
    auto spawner=sub_07a0730(at<Unk_LevelMgr*>(&g_1524a70,0x48),at<U32>(mesh,0x108));
    if (!spawner || !at<void*>(spawner,0x70)) return false;
    // Q14: Initialize the fallback value before looking up the entity database entry.
    bool fallback=false;
    auto v=sub_079ea80(at<Unk_EntityDbTable*>(spawner,0x68),0x14c4c3b4);
    return v && sub_079eb50(v,&fallback);
}

// @func 0x00108c70
U32 sub_0108c70(U32 i)
{
    const U32 ids[]={0xf114b39d,0x41c84248,0xd61ee7,0x6299e3f0,0x465123bf};
    return ids[i];
}

// @func 0x00108c90
U32 sub_0108c90(const char* prefix,const char* a,const char* b)
{
    char key[1024];
    sprintf(key,"-%s-%s-%s",prefix,a,b);
    return sub_0be8610(0x90ef76eb,key,true);
}

// @func 0x00108ce0
const char* sub_0108ce0(U32 i)
{
    // Q14: switched on as int, see sub_0106320.
    switch (I32(i)) {
    case 0: return "stop";
    case 1: return "walk";
    case 2: return "run";
    case 3: return "sprint";
    default: return "<unknown entry reached type>";
    }
}
