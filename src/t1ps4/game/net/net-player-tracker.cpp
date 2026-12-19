// t1ps4/src/game/net/net-player-tracker.cpp, TU 397, 0x3808a0..0x38afe1.
// 136 functions, reconstructed by net6. Source path from GetSpawnLocator
// (0x382866) and AssignTeam (0x3883d6). Member roles are inferred where
// only raw offsets are known. Shared tracker view in unk/game-net.h.
#include "unk/net-player-tracker.h"

template<class T> static inline T& at(void* p,I32 off) { return *(T*)((U8*)p+off); }
template<class T> static inline const T& at(const void* p,I32 off) { return *(const T*)((const U8*)p+off); }
static inline Process* actorOf(Unk_Tracker* t) { return Unk_ProcessFromHandle(t->field_08,t->field_10); }
static inline bool aliveHandle(Unk_Tracker* t)
{
    auto* rec=t->field_08;
    return rec && t->field_10 && rec->m_pProcess && rec->m_pProcess->field_8c==t->field_10;
}

// @func 0x003808a0
void sub_03808a0(Unk_NetDamageHistory* p)
{
    p->sequence = 0;
    for (auto& r:p->list) {
        r.sequence = 0;
        r.amount = 0;
        r.slot = -1;
    }
}

// @func 0x00380940
// Returns nothing: rax keeps the incremented sequence byte only by accident (no zero-extension).
void sub_0380940(void* data,I32 amount,I32 slot,float time)
{
    auto* p=(Unk_NetDamageHistory*)data;
    U8 seq=++p->sequence;
    for (int i=7;i>0;--i)
        p->list[i]=p->list[i-1];
    p->list[0]={seq,amount,time,slot};
}

// @func 0x003809a0
U8 sub_03809a0(void* data) { return ((Unk_NetDamageHistory*)data)->sequence; }

static inline void subtractAmount(I32& value,I32 amount)
{
    value -= amount;
    if (value<0)
        value=0;
}

// @func 0x003809b0
I32 sub_03809b0(void* data,U8 seq,I32 slot,I32 first,I32 second,I32 amount,float time)
{
    auto* p=(Unk_NetDamageHistory*)data;
    if (amount>0) {
        if (first>0)
            subtractAmount(first,amount);
        else if (second>0)
            subtractAmount(second,amount);
    }
    for (int i=7;i>=0;--i) {
        auto& r=p->list[i];
        if (r.sequence<=seq || time-r.time>10.0f || r.slot!=slot)
            continue;
        if (first>0)
            subtractAmount(first,r.amount);
        else if (second>0)
            subtractAmount(second,r.amount);
        else
            break;
    }
    return second==0 ? 2 : first==0;
}

// @func 0x00380a50
void sub_0380a50() {} // [V] single ret

// @func 0x00380a60
void sub_0380a60(Unk_NetFactor* p)
{
    p->peak=p->current=1;
    p->limit=10;
    if (auto* limit=(const float*)LookupPointerOrDefault(0x4475eb15,nullptr))
        p->limit=*limit;
}

// @func 0x00380aa0
float sub_0380aa0(Unk_NetFactor* p) { return p->current; }

// @func 0x00380ab0
void sub_0380ab0(Unk_NetFactor* p,float value)
{
    p->current=value<p->limit ? value : p->limit;
    p->peak=p->current>p->peak ? p->current : p->peak;
}

// @func 0x00380ad0
float sub_0380ad0(Unk_NetFactor* p) { return p->peak; }

// @func 0x00380ae0
void sub_0380ae0(Unk_NetFactor* p,float delta)
{
    float value=p->peak+delta;
    p->peak=value<p->limit ? value : p->limit;
}

// @func 0x00380af0
void sub_0380af0(I32 index)
{
    g_1598b2d[index]=0;
    sub_06503d0(g_1598b30+(I64)index*0x560);   // movsxd; imul in 64 bits
}

// @func 0x00380b20
void sub_0380b20(Character* actor)
{
    if (!actor)
        return;
    U32 index=at<U32>(actor,0x27d4);
    g_1598b2d[index]=1;
    auto h=Unk_NetHandleOf((Process*)actor);
    // Q14: separate the pointer argument from the three invalid boxes.
    // The reply follows all four arguments on the stack.
    Unk_BoxedValue param0, param1, param2, param3, result;
    param0.m_type = 9;
    sub_0becb40((void**)&param0.m_value, g_1598b30 + (U64)index * 0x560);
    param1.m_type = 0;
    param1.m_value = 0;
    param2.m_type = 0;
    param2.m_value = 0;
    param3.m_type = 0;
    param3.m_value = 0;
    sub_0a71ca0(&result, nullptr, 0, 0x32dd7fc4, h.m_pRec, h.m_id,
                &param0, &param1, &param2, &param3);
}

// @func 0x00381120
U8* sub_0381120(I32 index) { return g_15995f0+I64(index)*0x560; }

// @func 0x00381140
U8* sub_0381140(U32 index) { return g_1598b30+I64(I32(index))*0x560; }

// @func 0x00381160
bool sub_0381160(I32 index) { return g_1598b2d[index]; }

// @func 0x00381ba0
void sub_0381ba0(Unk_Tracker* t)
{
    if (t->vf_18()) {
        U8* record=g_15989c0+at<U32>(t,0x1e4)*0x28;
        __builtin_memset(record,0,0x21);
        at<I32>(record,0x24)=-0x40000000;
    }
}

// @func 0x00381fb0
bool sub_0381fb0(Unk_Tracker* t,U32 buff,Unk_NetBuffSource* out)
{
    for (U32 i=0;i<at<U32>(t,0x7a0);++i) {
        if (at<U32>(t,0x7a4+20*i)==buff) {
            if (out)
                __builtin_memcpy(out,(U8*)t+0x7b0+20*i,6);
            return true;
        }
    }
    if (out)
        Unk_NetBuffSourceClear(out);
    return false;
}

// @func 0x00382380
void sub_0382380(Unk_Tracker* t,I32 slot,I32 id,I32 level)
{
    at<I32>(t,0xa60+4*slot)=id;
    at<U32>(t,0xa34+4*slot)=sub_0403780(g_15dd368,id);
    at<I32>(t,0x684+4*slot)=level;
}

// @func 0x003823d0
bool sub_03823d0(Unk_Tracker* t,U32 id)
{
    if (sub_0403710(g_15dd368))
        for (int i=0;i<11;++i)
            if (at<U32>(t,0xa34+4*i)==id)
                return true;
    return false;
}

// @func 0x00382460
void* sub_0382460(Unk_Tracker* t,I32 slot)
{
    if (!sub_0403710(g_15dd368))
        return nullptr;
    return sub_04034a0(g_15dd368,(&at<U32>(t,0xa34))[(I64)slot]);
}

// @func 0x003824a0
const Unk_NetBoosterLevel* sub_03824a0(Unk_Tracker* t,U32 slot)
{
    if (!sub_0403710(g_15dd368))
        return nullptr;
    void* def=sub_0382460(t,slot);
    if (!def)
        return nullptr;
    U32 level=(&at<U32>(t,0x684))[(I64)(I32)slot];   // movsxd: slot read as signed
    if (level>=at<U32>(def,8))
        return nullptr;
    return (const Unk_NetBoosterLevel*)(at<U8*>(def,0x10)+0x28*(U64)level);
}

// @func 0x00382520
I32 sub_0382520(Unk_Tracker* t,U32 id)
{
    if (sub_0403710(g_15dd368))
        for (int i=0;i<11;++i)
            if (at<U32>(t,0xa34+4*i)==id)
                return at<I32>(t,0x684+4*i);
    return -1;
}

// @func 0x003825f0
I32 sub_03825f0(Unk_Tracker* t,I32 slot)
{
    return sub_0403710(g_15dd368) ? (&at<I32>(t,0x684))[slot] : -1;
}

// @func 0x00382630
bool sub_0382630(Unk_Tracker* t,bool allow)
{
    if (allow && at<U8>(t,0xe0) && at<U8>(t,0x504) && !sub_03f6e60(g_15d5d40) && aliveHandle(t))
        return true;
    return at<U8>(t,0xe0) && !at<U8>(t,0x504);
}

// @func 0x003826b0
bool sub_03826b0(Unk_Tracker* t)
{
    return GetMeNetPlayerTracker(g_15d5d40,0)==t || GetMeNetPlayerTracker(g_15d5d40,1)==t;
}

// @func 0x003826f0
bool sub_03826f0(Unk_Tracker* t)
{
    auto* local=GetMeNetPlayerTracker(g_15d5d40,0);
    return local && local->field_214==t->field_214;
}

// @func 0x00382730
bool sub_0382730(Unk_Tracker* t)
{
    auto* other=sub_03f4a70(g_15d5d40);
    return other && other->vf_00()==t->vf_00();
}

static inline I32 currentFrame() { return at<I32>(g_156a480,0x250); }
static inline void traceTracker(int type)
{
    sub_0c84ff0(0x16,type);
    sub_0c84ff0(0x16,0);
}
static const char trackerFile[]="c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/net/net-player-tracker.cpp";

// @func 0x00382d10
bool sub_0382d10(I32 index)
{
    return g_15c1f88[index]!=g_15c1f94[index] || g_15c1f8c[index]!=g_15c1f98[index];
}

// @func 0x00383e70
const void* sub_0383e70(Unk_Tracker* t) { return sub_03fce00(g_15d5d40,at<I32>(t,0x218)); }

// @func 0x00383e90
const void* sub_0383e90(Unk_Tracker* t)
{
    int team=t->field_214<0 ? 0 : t->field_214;
    if (g_159b218[0x34c])
        team=team==0;
    return (U8*)t+0x520+I64(team)*0x28;
}

// @func 0x00384520
void sub_0384520(Unk_Tracker* t)
{
    auto& h=at<Unk_ProcessHandle>(t,0x258);
    if (auto* p=Unk_ProcessFromHandle(h.m_pRec,h.m_id))
        Unk_NetVSlot<void(*)(Process*)>(p,0x1c0)(p);
}

// @func 0x003845b0
void sub_03845b0(Unk_Tracker* t,I32 id)
{
    at<bool>(t,0x640)=true;
    at<I32>(t,0x644)=id;
    at<I32>(t,0x274)=currentFrame();
    at<I32>(t,0x270)=currentFrame()-300;
}

// @func 0x00384940
void sub_0384940(Unk_Tracker* t,bool flag)
{
    if (!at<U8>(t,0x2f0)) {
        // 8-byte slot at rbp-0x20 [V 0x384966]; sub_03fcbb0 writes the first word.
        // UNRESOLVED: the type of the second word.
        struct { I32 frame; U32 unk; } slot;
        sub_03fcbb0(&slot.frame,g_15d5d40,t->field_214);
        sub_0434850(t,flag,&slot.frame);
        at<bool>(t,0x2f0)=true;
    }
}

// @func 0x003849a0
I32 sub_03849a0(Unk_Tracker* t)
{
    I32 value=sub_03fcae0(g_15d5d40,t->field_214);
    if (at<I32>(t,0x284)>=at<I32>(t,0x268))
        if (auto* info=sub_03f2950(g_15d5d40))
            value+=at<I32>(info,0x24);
    return value;
}

// @func 0x003849f0
bool sub_03849f0(Unk_Tracker* t)
{
    if (!t->vf_00() || sub_038b540(t->vf_00()))
        return true;
    return !at<U8>(t,0x510) || at<U8>(t,0x511);
}

// @func 0x00384e30
bool sub_0384e30(Unk_Tracker* t)
{
    return at<U8>(t,0x510) || (at<I32>(t,0x274)<at<I32>(t,0x270) && !at<U8>(t,0x640));
}

// @func 0x00384e60
void sub_0384e60(Unk_Tracker*,bool flag,float amount)
{
    if (at<I32>(g_15d5d40,0xc)>0)
        amount=1;
    Unk_BoxedValue params[4]={},result;
    at<float>(params,0)=amount;
    params[0].m_type=6;
    params[1].m_value=flag;
    params[1].m_type=1;
    sub_0a71ca0(&result,nullptr,0,0xa1a13050,g_164a9c8.m_pRec,g_164a9c8.m_id,params,params+1,params+2,params+3);
}

// @func 0x00385fb0
bool sub_0385fb0(Unk_Tracker*) { return true; }

// @func 0x00385fc0
bool sub_0385fc0(Unk_Tracker* t)
{
    auto& h=at<Unk_ProcessHandle>(t,0x258);
    return h.m_pRec && h.m_id && h.m_pRec->m_pProcess && h.m_pRec->m_pProcess->field_8c==h.m_id;
}

// @func 0x00387820
I32 sub_0387820(U32 index,U32 id)
{
    // One record slot serves both lookups [V 0x387832, 0x38784d].
    Unk_NetWeaponLoadoutSel sel = GetNetWeaponLoadoutSelection(index,0,-1);
    if (sel.m_weaponId==id)
        return 0;
    sel = GetNetWeaponLoadoutSelection(index,1,-1);
    return sel.m_weaponId==id ? 1 : -1;
}

// @func 0x003880e0
void sub_03880e0() {} // [V] single ret

// @func 0x003882b0
void sub_03882b0(Unk_Tracker* t,const U8* p)
{
    __builtin_memcpy((U8*)t+0xa98,p,32);
    sub_037e660(g_1598730,t);
    __builtin_memset((U8*)t+0x6b0,0,16);
}

// @func 0x003882f0
void sub_03882f0(Unk_Tracker* t,I32 index,U64 value)
{
    sub_037e670(g_1598730,index,t);
    (&at<U64>(t,0x6b0))[index]=value;
}

// @func 0x00388330
void sub_0388330(Unk_Tracker* t,U32 value)
{
    at<U32>(t,0xa8c)=value;
    at<U64>(t,0xa90)=0;
}

// @func 0x00388350
void sub_0388350() {} // [V] single ret

// @func 0x00388360
void AssignTeam(Unk_Tracker* t,I32 teamId,I32 index,I32 value)
{
    at<bool>(t,0x23b)=true;
    t->field_214=teamId;
    at<I32>(t,0x218)=index;
    traceTracker(1);
    RECON_ASSERT(teamId>=0,"teamId >= 0",trackerFile,"AssignTeam",0x87d);
    at<I32>(t,0x2f8)=value;
    I32 overrideValue=at<I32>(g_151f734,0xa0);
    if (overrideValue>=0)
        at<I32>(t,0x2f8)=overrideValue;
}

// @func 0x00388830
bool sub_0388830(Process* actor,const U32* value)
{
    auto h=Unk_NetHandleOf(actor);
    Unk_BoxedValue params[4]={},result;
    params[0].m_value=*value;
    params[0].m_type=2;
    sub_0a71ca0(&result,nullptr,0,0x75a9eee5,h.m_pRec,h.m_id,params,params+1,params+2,params+3);
    return true;
}

// @func 0x003888d0
Unk_NetTeamInfo sub_03888d0(Unk_Tracker* t,I32 a,I32) { return GetTeamInfo(g_15d5d40,t->field_214,a,true); }

// @func 0x00388900
Unk_Vec4 sub_0388900(Unk_Tracker* t)
{
    return Unk_Vec4(sub_03880f0(t).m+(__m128){0,.1f,0,.1f});
}

// @func 0x00388930
bool sub_0388930(Unk_Tracker* t,I32 index) { return ((bool*)((U8*)t+0x304))[index]; }

// Q14: Validate the tracker record before loading the process ID.
static Process* trackedActor(Unk_Tracker* t)
{
    if (!t->field_08)
        return nullptr;
    return actorOf(t);
}

// @func 0x00388940
bool sub_0388940(Unk_Tracker* t)
{
    Process* actor=trackedActor(t);
    if (!actor || at<U32>(actor,0x30)!=0xf2c86c22)
        return false;
    auto* data=Unk_NetVSlot<void*(*)(Process*)>(actor,0x9a8)(actor);
    return data && (at<U8>(data,0x518)&2);
}

// @func 0x00388a00
bool sub_0388a00(Unk_Tracker* t)
{
    Process* actor=trackedActor(t);
    return actor && at<U32>(actor,0x30)==0xf2c86c22 && currentFrame()-at<I32>(actor,0x5f8)<600;
}

// @func 0x00388ac0
bool sub_0388ac0(Unk_Tracker* t)
{
    Process* actor=trackedActor(t);
    return actor && at<U32>(actor,0x30)==0xf2c86c22 &&
           at<I32>(at<void*>(actor,0xb0),0x10)-at<I32>(actor,0x5f8)<150;
}

// @func 0x00388b70
bool sub_0388b70(Unk_Tracker* t)
{
    auto* conn=g_1524840->vf_48(t->field_4d0);
    return conn && at<float>(conn->vf_60(),0x10)>=1;
}

// @func 0x00388bc0
bool sub_0388bc0(Unk_Tracker* t)
{
    if (t->vf_18())
        return false;
    auto* conn=g_1524840->vf_48(t->field_4d0);
    return conn && conn->vf_60()->sub_09a3bf0();
}

// @func 0x00388c10
bool sub_0388c10(Unk_Tracker* t)
{
    if (t->vf_18())
        return false;
    auto* conn=g_1524840->vf_48(t->field_4d0);
    return conn && conn->vf_60()->sub_09a3bd0();
}

// @func 0x00388c60
bool sub_0388c60(Unk_Tracker* t)
{
    auto* a=(Character*)actorOf(t);
    if (!a || Unk_NetVSlot<bool(*)(Character*)>(a,0x6c0)(a) || sub_07c0330(a) || IsRagdollPhysicalized(a))
        return true;
    if (at<U32>(a,0x30)==0xa5a63e9b && sub_0a7f180((Process*)a,0x4f875693))
        return true;
    // Q14: route the last physical-state test through the same success path as the earlier checks.
    if (at<U32>(a, 0x30) == 0xf2c86c22) {
        if (sub_0a7f180((Process*)a, 0xea3f5816))
            return true;
        if (sub_07c0330(a))
            return true;
        if (IsRagdollPhysicalized(a))
            return true;
    }
    return false;
}

// @func 0x00388d70
bool sub_0388d70(Unk_Tracker* t)
{
    if (auto* p=trackedActor(t))
        return (at<U8>(p,0x480)&1)!=0;
    return false;
}

// @func 0x00388e00
bool sub_0388e00(Unk_Tracker* t)
{
    if (auto* p=trackedActor(t))
        return (at<U8>(p,0x480)&4)!=0;
    return false;
}

// @func 0x00388e90
bool sub_0388e90(Unk_Tracker* t)
{
    if (auto* p=trackedActor(t))
        return (at<U8>(p,0x480)&2)!=0;
    return false;
}

// @func 0x00388f20
bool sub_0388f20(Unk_Tracker* t)
{
    I32 frame=at<I32>(t,0x6c0);
    return frame && at<I32>(g_15c2aa0,0x10)>=frame;
}

// @func 0x00388f40
void* sub_0388f40(Unk_Tracker* t)
{
    auto* p=sub_03f1850(g_15d5d40,at<U32>(t,0x664));
    return p ? p : sub_03f1850(g_15d5d40,at<U32>(t,0x65c));
}

// @func 0x00388f80
U32 sub_0388f80(Unk_Tracker* t)
{
    return at<U32>(t,sub_03f1850(g_15d5d40,at<U32>(t,0x664)) ? 0x668 : 0x660);
}

// @func 0x00388fc0
Unk_Tracker* sub_0388fc0(Unk_Tracker* t)
{
    return at<U8>(t,0x24c) ? sub_03ec900(g_15d5d40,at<U32>(t,0x248)) : nullptr;
}

// @func 0x00388fe0
U32 sub_0388fe0(Unk_Tracker* t)
{
    U32 id=at<U32>(t,0x1e0)&0xfff;
    if (id && at<U8>(t,0x1e8))
        id+=0x800;
    return id+(at<U32>(t,0x1e4)<<12);
}

static inline float distanceSquared(__m128 delta)
{
    __m128 d=delta*delta;
    return (d[0]+d[1])+d[2];
}

// @func 0x00389020
bool sub_0389020(Unk_Tracker* t)
{
    float radiusSq=100;
    if (auto* config=sub_03ee260(g_15d5d40))
        if (auto* table=LookupPointer(at<U32>(config,0x70))) {
            float radius=at<float>(table,0x58);
            radiusSq=radius*radius;
        }
    for (U32 i=0;i<8;++i) {
        auto* candidate=sub_03ec900(g_15d5d40,i);
        if (!candidate->vf_20(false) || candidate->field_214==t->field_214 || sub_0384e30(candidate))
            continue;
        float ds=distanceSquared(at<__m128>(t,0x20)-at<__m128>(candidate,0x20));
        if (!__builtin_signbit(radiusSq-ds))
            return true;
    }
    return false;
}

// @func 0x00389190
bool sub_0389190(Process* actor,void* context)
{
    U32 type=at<U32>(actor,0x30);
    if (type==0x5db3d1a5 || type==0x1caece01) {
        auto location=at<BoundFrame>(actor,0xd0).GetLocatorWs();
        float ds=distanceSquared(at<__m128>(context,0x20)-location.m_pos.m);
        __m128 inv=__builtin_ia32_rsqrtps((__m128){ds,ds,ds,ds});
        float r=inv[0];
        float distance=ds>=__FLT_MIN__ ? ds*(r+0.5f*r*(1.0f-r*r*ds)) : 0;
        if (distance<10) {
            g_159a0b0=true;
            return false;
        }
    }
    return true;
}

// @func 0x00389150
bool sub_0389150(Unk_Tracker* t)
{
    g_159a0b0=false;
    sub_0a7a750(&g_1769bb0,at<Process*>(&g_1769bb0,0xc0),sub_0389190,t);
    return g_159a0b0;
}

// @func 0x00389260
I32 sub_0389260(Unk_Tracker* t) { return t->field_214; }

// @func 0x00389270
bool sub_0389270(Unk_Tracker* t) { return at<bool>(t,0xab9); }

// @func 0x00389280
bool sub_0389280() { return sub_0403710(g_15dd368); }

// @func 0x00389520
float sub_0389520(float x,float y) { return x+y; }

// @func 0x00389530
float sub_0389530(float x,float y) { return x*y; }

// @func 0x00389540
float sub_0389540(float x,float y) { return x+y-1; }

// @func 0x00389550
float sub_0389550(float x,float y) { return x>y ? x : y; }

// @func 0x00389560
float sub_0389560(float x,float y) { return x<y ? x : y; }

// @func 0x00389570
float sub_0389570(float,float y) { return y; }

// The reducer table at 0x14affe0 and its initial values at 0x10cf150
// are indexed by the first word of the per-buff definition.
static inline float reduceBuff(Unk_Tracker* t,U32 id,const U32* secondary,float base,Unk_NetBuffSource* out)
{
    using Reducer=float(*)(float,float);
    static const Reducer ops[]={sub_0389520,sub_0389530,sub_0389540,sub_0389550,sub_0389560};
    static const float initial[]={0,1,1,1,__FLT_MAX__};
    auto* map=(const Unk_DcMap*)LookupPointerInModule(0x8a2f9764,0x90edd819);
    auto* value=(const U32*)sub_0bc4820(map,id);
    Reducer apply=sub_0389570;
    float sum=0;
    if (value && *value<5) {
        apply=ops[*value];
        sum=initial[*value];
    }
    bool found=false;
    for (U32 i=0;i<at<U32>(t,0x7a0);++i) {
        U8* entry=(U8*)t+0x7a4+20*i;
        if (at<U32>(entry,0)!=id || (secondary && at<U32>(entry,4)!=*secondary))
            continue;
        if (out)
            __builtin_memcpy(out,entry+12,6);
        sum=apply(sum,at<float>(entry,8));
        found=true;
    }
    if (!found && out)
        Unk_NetBuffSourceClear(out);
    return found ? sum : base;
}

// @func 0x00389290
float sub_0389290(Unk_Tracker* t,U32 id,float base,Unk_NetBuffSource* out)
{
    return reduceBuff(t,id,nullptr,base,out);
}

// @func 0x003893c0
float sub_03893c0(Unk_Tracker* t,U32 a,U32 b,float base,Unk_NetBuffSource* out)
{
    return reduceBuff(t,a,&b,base,out);
}

// @func 0x00389580
U32 sub_0389580(Unk_Tracker* t,U32 id,Unk_NetBuffSource* out)
{
    for (U32 i=0;i<at<U32>(t,0x7a0);++i) {
        auto* entry=(U8*)t+0x7a4+20*i;
        if (at<U32>(entry,0)==id) {
            if (out)
                __builtin_memcpy(out,entry+12,6);
            return at<U32>(entry,4);
        }
    }
    if (out)
        Unk_NetBuffSourceClear(out);
    return 0;
}

// @func 0x003880f0
Unk_Vec4 sub_03880f0(Unk_Tracker* t)
{
    Process* actor=actorOf(t);
    void* sys=actor ? sub_07e05f0(actor) : nullptr;
    __m128 lift={0,.1f,0,.1f};
    if (!sys)
        return Unk_Vec4(at<__m128>(t,0x20)+lift);
    Unk_Vec4 result(sub_0a058f0((Unk_AttachSystem*)sub_07e05f0(actor),0x9c4fb3b0).m_pos.m+lift);
    if (at<I32>(actor,0x5a0)==3) {
        Unk_AttachIndex index(0xff);
        U32 points[]={0xe446a2ce,0x61a48e01};
        for (auto id:points) {
            if (sub_0a053b0(sys,&index,id)) {
                auto p=GetLocator(sys,index).m_pos;
                if (p.m[1]>result.m[1])
                    result=p;
            }
        }
    }
    return result;
}

// @func 0x003895f0
void sub_03895f0(Unk_Tracker* t,U32 id,bool localOnly)
{
    if (!t->vf_18() && localOnly)
        return;
    auto* a=actorOf(t);
    if (!a)
        return;
    alignas(16) U8 info[0x190];
    sub_07b8330(info,0x68a84033,id,&at<BoundFrame>(a,0xd0),1,a);
    at<U32>(info,4)=0x68a84033;
    at<Unk_ProcessHandle>(info,0x20)=Unk_NetHandleOf(a);
    info[0x58]=1;
    info[0x59]=1;
    at<Process*>(info,0x170)=a;
    at<__m128>(info,0x40)=(__m128){__FLT_MAX__,__FLT_MAX__,0,1};
    at<U64>(info,0xd8)=0;
    info[0x5c]=0;
    at<U32>(info,8)=id;
    at<U32>(info,0x68)=0xabe8fb6b;
    at<float>(info,0x54)=-1;
    auto* anim=at<U8*>(sub_07dcc00(a),0x18);
    U16 count=at<U16>(at<void*>(anim,0x28),0xc);
    I16 joint=sub_09c78a0(anim,at<U32>(info,0x68));
    Unk_SpawnInfo_14ed1f0 spawn(at<U32>(g_1524a70.field_00,0x2fa0));
    // [V] No spawn call after the joint selection at 0x3897a7.
    if (joint>=0 && joint<count)
        at<const Locator*>(&spawn,0x20)=sub_09f6a80(anim+0x28,joint);
}

// @func 0x003897c0
BoundFrame sub_03897c0(Unk_Tracker* t)
{
    if (auto* a=actorOf(t))
        return at<BoundFrame>(a,0xd0);
    Locator loc(at<__m128>(t,0x20),(__m128){0,0,0,1});
    return BoundFrame(loc,Unk_Binding());
}

// @func 0x00389890
U32 sub_0389890(Unk_Tracker*) { return 0x1ad223b4; }

// @func 0x003898a0
void* sub_03898a0(Unk_Tracker* t,U32 type,I32* out)
{
    if (!t)
        return nullptr;
    for (int i=0;i<11;++i) {
        if (auto* level=sub_03824a0(t,i)) {
            for (U32 j=0;j<level->m_numEffects;++j) {
                if (level->m_pEffects[j].m_type==type) {
                    if (out)
                        *out=i;
                    return (void*)level;
                }
            }
        }
    }
    if (out)
        *out=-1;
    return nullptr;
}

// @func 0x00389de0
bool sub_0389de0(Unk_Tracker* t,Unk_ProcessHandle handle)
{
    float now=at<I32>(g_15c2aa0,0x10)/300.0f;
    for (int i=0;i<8;++i) {
        U8* slot=(U8*)t+0x6e0+24*i;
        const auto& h=at<Unk_ProcessHandle>(slot,0);
        if (h.m_pRec==handle.m_pRec && h.m_id==handle.m_id)
            return at<I32>(slot,16)/300.0f+1.0f>now;
    }
    return false;
}

// @func 0x00389ee0
void EquipAllNetArmor(Unk_Tracker* t,Process* pPlayer,bool)
{
    RECON_ASSERT(pPlayer,"pPlayer",trackerFile,"EquipAllNetArmor",0xc3f);
    for (U32 i=0;i<at<U32>(t,0x7a0);++i) {
        U32 effect=at<U32>(t,0x7a4+20*i);
        if (effect==0xf31d0f58 || effect==0x4c433cea)
            Unk_NetVSlot<void(*)(Process*,int)>(pPlayer,0x9b8)(pPlayer,effect==0x4c433cea);
    }
}

// @func 0x00389f90
I32 sub_0389f90(Unk_Tracker* t,U32 id)
{
    if (auto* table=LookupPointerOrDefault(0x90b47563,nullptr)) {
        auto* records=at<const U8*>(table,8);
        for (U32 i=0;i<at<U32>(table,0);++i)
            if (at<U32>(records,24*i)==id)
                return at<int8_t>(t,0xa24+i);
    }
    return 0;
}

// @func 0x00389ff0
void sub_0389ff0(Unk_Tracker* t,U64 index,U8 value) { ((U8*)t+0xa24)[index]=value; }

// @func 0x0038a000
I32 sub_038a000() { return 0; }

static inline U8* localQueue(Unk_Tracker* t)
{
    return g_15989c0+at<U32>(t,0x1e4)*0x28;
}

// @func 0x0038a010
U64 sub_038a010(Unk_Tracker* t)
{
    if (!t->vf_18())
        return 0;
    auto* q=localQueue(t);
    return at<I32>(q,0x18)>0 ? at<U64>(q,0) : 0;
}

// @func 0x0038a050
U64 sub_038a050(Unk_Tracker* t)
{
    if (!t->vf_18())
        return 0;
    auto* q=localQueue(t);
    auto& count=at<I32>(q,0x18);
    if (count<=0)
        return 0;
    U64 first=at<U64>(q,0);
    for (int i=1;i<count;++i)
        at<U64>(q,(i-1)*8)=at<U64>(q,i*8);
    at<U64>(q,(count-1)*8)=0;
    --count;
    return first;
}

// @func 0x0038a780
bool sub_038a780(Unk_Tracker* t)
{
    if (!t->vf_18())
        return false;
    auto* q=localQueue(t);
    int delta=at<I32>(g_15c2aa0,0x10)-at<I32>(q,0x24);
    return delta<(q[0x20] ? 1200 : 150);
}

// @func 0x0038a7e0
void sub_038a7e0(Unk_Tracker* t,bool flag)
{
    if (t->vf_18()) {
        auto* q=localQueue(t);
        if (flag)
            at<I32>(q,0x24)=at<I32>(g_15c2aa0,0x10);
        q[0x20]=flag;
    }
}

// @func 0x0038a840
const Unk_NetSelectionTable* sub_038a840(I32 slot)
{
    if (slot!=0 && slot!=1)
        return nullptr;
    return (const Unk_NetSelectionTable*)sub_0bc4d50(slot ? 0xba3d55fb : 0x6523024d,0x4240ef2e,nullptr);
}

// @func 0x0038a870
I32 sub_038a870(U32 slot) { return slot<=6 ? I32(slot+7) : -1; }

// @func 0x0038a890
Unk_NetWeaponLoadoutSel sub_038a890(I32 slot,U32 id,I32 index,bool fallback)
{
    auto* table=sub_038a840(slot);
    if (table && index>=0) {
        for (int i=0;i<table->count;++i) {
            auto& row=table->rows[i];
            if (index<row.count) {
                auto* item=(const Unk_NetWeaponLoadoutSel*)(row.data+index*0x2c);
                if (item->m_weaponId==id)
                    return *item;
            }
        }
    }
    Unk_NetWeaponLoadoutSel result={};
    if (!fallback)
        result.m_weaponId=id;
    else if (table && table->count>0 && table->rows[0].count>0)
        result=*(const Unk_NetWeaponLoadoutSel*)table->rows[0].data;
    return result;
}

// @func 0x0038a9a0
Unk_NetWeaponLoadoutSel GetNetWeaponLoadoutSelection(I32 screenIndex,I32 slot,I32 loadout)
{
    RECON_ASSERT(U32(screenIndex)<2,"screenIndex >= 0 && screenIndex < 2",trackerFile,
                 "GetNetWeaponLoadoutSelection",0xd71);
    if (loadout==-1 && g_15c1f8c[screenIndex]) {
        auto* row=sub_038ac80(g_15c1f8c[screenIndex]);
        auto* entry=sub_038acf0(row,slot);
        if (entry)
            return sub_038a890(slot,entry->id,entry->index,false);
        return {};
    }
    U32 id=GetLoadoutData((U8*)g_15c1f80+(I64)screenIndex*0xf170,slot,loadout);
    int index=GetLoadoutData((U8*)g_15c1f80+(I64)screenIndex*0xf170,sub_038a870(slot),loadout);
    return sub_038a890(slot,id,index,true);
}

// @func 0x0038ac80
void* sub_038ac80(I32 id)
{
    auto* list=sub_038ae00();
    if (list) {
        auto* rows=(Unk_NetLoadoutRow*)list->m_pData;
        for (int i=0;i<list->m_count;++i)
            if (rows[i].id==id)
                return rows+i;
    }
    return nullptr;
}

// @func 0x0038acf0
Unk_NetLoadoutItem* sub_038acf0(void* data,I32 slot)
{
    auto* row=(Unk_NetLoadoutRow*)data;
    if (row)
        for (int i=0;i<row->count;++i)
            if (row->entries[i].slot==slot)
                return row->entries+i;
    return nullptr;
}

// @func 0x0038ad30
I32 sub_038ad30(I32 player,U32* out,I32 capacity)
{
    if (capacity<=0)
        return 0;
    U32 id=sub_0402c90(g_15dd368,player,6,-1);
    auto* booster=sub_04034a0(g_15dd368,id);
    if (!booster)
        return 0;
    I32 index=sub_0403180(g_15dd368,player,6,-1);
    if (index<0)
        return 0;
    auto* level=(Unk_NetBoosterLevel*)(at<U8*>(booster,0x10)+0x28*index);
    int count=0;
    for (U32 i=0;i<level->m_numEffects;++i) {
        const auto& effect=level->m_pEffects[i];
        if (effect.m_type==0x47a25f2c) {
            out[count++]=effect.m_id;
            if (count>=capacity)
                break;
        }
    }
    return count;
}

// @func 0x0038ae00
Unk_NetPlIdList* sub_038ae00() { return (Unk_NetPlIdList*)sub_0bc4d50(0x6c17db7b,0x4240ef2e,nullptr); }

// @func 0x0038ae20
const char* sub_038ae20(Unk_Tracker* a,Unk_Tracker* b)
{
    auto team=GetTeamInfo(g_15d5d40,b->field_214,a->field_214,true);
    snprintf(g_1598a10,128,"|@C%08x|%s|@CFFFFFFFF|",team.m_08[0]|0xff000000,(char*)b+0xe0);
    g_1598a10[127]=0;
    return g_1598a10;
}

// @func 0x0038ae90
U32 sub_038ae90(Unk_Tracker* t) { return t->field_4d0; }

// @func 0x0038aea0
bool sub_038aea0(Unk_Tracker* t) { return at<bool>(t,0x50d); }

// @func 0x0038aeb0
I32 sub_038aeb0(Unk_Tracker* t) { return t->field_214; }

// @func 0x0038aec0
void sub_038aec0()
{
    g_15989b0=0;
    g_15989b4=150;
    g_15989b8=300;
    g_15989bc=300;
    for (int i=0;i<2;++i) {
        U8* rec=g_1598a90+i*0x4c;
        at<I32>(rec,8)=-1;
        rec[0x14]=0;
        for (int j=0;j<6;++j)
            at<U32>(rec,0x1c+8*j)=0;
    }
    sub_0650350(g_1598b30);
    sub_0650350(g_1598b30+0x560);
    sub_0650350(g_15995f0);
    sub_0650350(g_15995f0+0x560);
    for (int i=0;i<2;++i) {
        U8* record=g_15989c0+i*0x28;
        __builtin_memset(record,0,0x21);
        at<I32>(record,0x24)=-0x40000000;
    }
}

// The two directions copy the same fields, leaving the gaps in the
// 0x560-byte records untouched.
static inline void copyLocalRecord(U8* dst,const U8* src)
{
    at<U32>(dst,0)=at<U32>(src,0);
    __builtin_memcpy(dst+8,src+8,0x36c-8);
    __builtin_memcpy(dst+0x370,src+0x370,0x128);
    __builtin_memcpy(dst+0x4a0,src+0x4a0,0x28);
    __builtin_memcpy(dst+0x4d0,src+0x4d0,0x6c);
    __builtin_memcpy(dst+0x540,src+0x540,0x20);
}

// @func 0x00380bf0
void sub_0380bf0(Character* actor)
{
    U64 offset=U64(at<U32>(actor,0x27d4))*0x560;
    copyLocalRecord(g_15995f0+offset,g_1598b30+offset);
}

// @func 0x00380e90
void sub_0380e90(I32 index)
{
    copyLocalRecord(g_1598b30+(I64)index*0x560,g_15995f0+(I64)index*0x560);   // movsxd; 64-bit imul
}

// @func 0x00381170
void sub_0381170(Unk_Tracker* t)
{
    U8* p=(U8*)t;
    t->field_08=nullptr;
    t->field_10=0;
    at<void**>(p,0)=vt_14aff90+2;
    __builtin_memset(p+0x40,0,0x1c);
    new (p+0x70) BoundFrame;
    __builtin_memset(p+0xd0,0,12);
    at<U64>(p,0x22c)=0;
    at<U32>(p,0x23c)=at<U32>(p,0x240)=at<U32>(p,0x250)=0;
    __builtin_memset(p+0x258,0,12);
    __builtin_memset(p+0x268,0,32);
    new (p+0x290) BoundFrame;
    sub_0935bc0((Unk_CastJob*)(p+0x310));
    sub_0935bc0((Unk_CastJob*)(p+0x3e0));
    at<U32>(p,0x63c)=at<U32>(p,0x654)=at<U32>(p,0x66c)=at<U32>(p,0x670)=0;
    __builtin_memset(p+0x6c0,0,12);
    for (int i=0;i<8;++i) {
        auto* slot=p+0x6e0+24*i;
        at<U64>(slot,0)=0;
        at<U32>(slot,8)=at<U32>(slot,16)=0;
    }
    for (int i=0;i<32;++i)
        Unk_NetBuffSourceClear((Unk_NetBuffSource*)(p+0x7b0+i*20));
    at<U32>(p,0xac0)=at<U32>(p,0xacc)=0;
}

static inline void resetFactor(Unk_Tracker* t)
{
    auto* f=(Unk_NetFactor*)((U8*)t+0x6cc);
    sub_0380a60(f);
    at<float>(t,0x6d8)=f->current;
}

// @func 0x003819c0
void sub_03819c0(Unk_Tracker* t)
{
    if (aliveHandle(t))
        sub_0a7f5c0(t->field_08,t->field_10);
    t->field_08=nullptr;
    t->field_10=0;
    U8* p=(U8*)t;
    p[0x24c]=0;
    at<U32>(p,0x244)=0;
    at<I32>(p,0x248)=-1;
    at<U32>(p,0x250)=0;
    auto& h=at<Unk_ProcessHandle>(p,0x258);
    sub_0a7f5c0(h.m_pRec,h.m_id);
    at<U32>(p,0x23c)=at<U32>(p,0x240)=at<U32>(p,0x2f4)=0;
    p[0x2fc]=p[0x50d]=p[0x50c]=p[0x505]=0;
    __builtin_memset(p+0x4c8,0,8);
    __builtin_memset(p+0x6c0,0,12);
    __builtin_memset(p+0x514,0,8);
    __builtin_memset(p+0x21c,0,24);
    __builtin_memset(p+0x268,0,0x25);
    __builtin_memset(p+0x4b0,0,16);
    __builtin_memset(p+0x65c,0,20);
    p[0x238]=0xff;
    __builtin_memset(p+0xac0,0,16);
    resetFactor(t);
    __builtin_memset(p+0x6e0,0,0xc0);
    at<U32>(p,0x204)=at<U32>(p,0x210)=0;
}

// @func 0x00381680
void sub_0381680(Unk_Tracker* t)
{
    U8* p=(U8*)t;
    __builtin_memset(p+0x20,0,16);
    p[0xe0]=p[0x1a0]=0;
    at<U64>(p,0x1e0)=at<U64>(p,0x214)=0;
    at<U32>(p,0x2f8)=at<U32>(p,0xa8c)=at<U32>(p,0x300)=0;
    __builtin_memset(p+0xa98,0xff,16);
    at<U64>(p,0xa90)=0;
    sub_037e660(g_1598730,t);
    at<U32>(p,0x670)=at<U32>(p,0x4fc)=0;
    p[0x504]=p[0x50e]=p[0x239]=p[0x23a]=0;
    __builtin_memset(p+0x6b0,0,16);
    t->field_4d0=U32(-1);
    __builtin_memset(p+0x4d8,0,0x24);
    __builtin_memset(p+0xa34,0,44);
    __builtin_memset(p+0x684,0,44);
    __builtin_memset(p+0xa60,0xff,44);
    at<U32>(p,0x1fc)=0;
    p[0x50f]=p[0x510]=p[0x512]=0;
    sub_03819c0(t);
    at<U32>(p,0x680)=0;
    p[0x2f0]=0;
    sub_03808a0((Unk_NetDamageHistory*)(p+0x5b4));
    p[0x638]=p[0x639]=p[0x63a]=p[0x60]=p[0x640]=p[0x650]=p[0x23b]=p[0x648]=0;
    at<U32>(p,0x64c)=0;
    p[0xaba]=p[0xabc]=p[0xabd]=p[0xabe]=0;
    resetFactor(t);
    sub_0381ba0(t);
    __builtin_memset(p+0xa24,0,16);
}

static inline bool finiteLocation(const Locator& loc)
{
    for (int i=0;i<3;++i)
        if (!__builtin_isfinite(loc.m_pos.m[i]))
            return false;
    for (int i=0;i<4;++i)
        if (!__builtin_isfinite(loc.m_rot.m[i]))
            return false;
    return true;
}

static inline EntitySpawner* fallbackSpawner(Unk_Tracker* t)
{
    bool odd=at<I32>(g_15d5d40,0x578c)%2==1;
    U32 id=sub_03f4ce0(g_15d5d40,t,odd);
    return sub_079d520(sub_03fd830(g_15d5d40),id);
}

// @func 0x00382770
bool GetSpawnLocator(Unk_Tracker* t,Locator* out,U32 id)
{
    if (at<U8>(t,0x28c)) {
        *out=at<BoundFrame>(t,0x290).GetLocatorWs();
        return true;
    }
    auto* spawner=sub_07a0730(g_1524a70.field_48,id);
    if (!spawner) {
        RECON_ASSERTF(false,"pSpawner",trackerFile,"GetSpawnLocator",0x273,
                      "Missing spawner '%s' trying to spawn player, level %s\n","",
                      sub_03fd830(g_15d5d40) ? (char*)sub_03fd830(g_15d5d40)+0x34 : "[no level]");
        spawner=fallbackSpawner(t);
        if (!spawner)
            return false;
    }
    bool player=sub_0795990(spawner,0xa5a63e9b);
    Locator loc=sub_0795d20(spawner);
    if (player) {
        RECON_ASSERT(finiteLocation(loc),"IsFinite(loc)",trackerFile,"GetSpawnLocator",0x27e);
    } else if (auto* alternate=at<EntitySpawner*>(spawner,0x60)) {
        loc=sub_0795d20(alternate);
    }
    *out=loc;
    return player;
}

// @func 0x003829d0
bool GetSpawnBoundFrame(Unk_Tracker* t,BoundFrame* out,U32 id)
{
    if (at<U8>(t,0x28c)) {
        *out=BoundFrame(at<BoundFrame>(t,0x290).GetLocatorWs(),Unk_Binding());
        return true;
    }
    auto* spawner=sub_07a0730(g_1524a70.field_48,id);
    if (!spawner) {
        RECON_ASSERTF(false,"pSpawner",trackerFile,"GetSpawnBoundFrame",0x29d,
                      "Missing spawner '%s' trying to spawn player, level %s\n","",
                      (char*)sub_03fd830(g_15d5d40)+0x34);
        spawner=fallbackSpawner(t);
        if (!spawner)
            return false;
    }
    bool player=sub_0795990(spawner,0xa5a63e9b);
    BoundFrame frame=sub_0796fb0(spawner);
    Process* actor=sub_07960d0(spawner);
    if (actor && sub_0bebb00(at<void*>(actor,0x38),0x4a7b7792)) {
        Locator loc=frame.GetLocatorWs();
        frame=BoundFrame(loc,sub_07e5540((Unk_AttachObj*)actor,0));
    } else if (!player && at<EntitySpawner*>(spawner,0x60)) {
        frame=sub_0796fb0(at<EntitySpawner*>(spawner,0x60));
    }
    if (player)
        RECON_ASSERT(finiteLocation(frame.GetLocatorWs()),"IsFinite(bf.GetLocator())",trackerFile,
                     "GetSpawnBoundFrame",0x2ad);
    *out=frame;
    return player;
}

// @func 0x003830b0
void sub_03830b0(Unk_Tracker* t)
{
    for (int i=0;i<11;++i) {
        U32 id=sub_0402c90(g_15dd368,at<I32>(t,0x1e4),i,-1);
        auto* def=sub_04034a0(g_15dd368,id);
        int level=0;
        if (def) {
            level=sub_0403180(g_15dd368,at<U32>(t,0x1e4),i,-1);
            if (level<0)
                continue;
        }
        U32 member=t->vf_00();
        int8_t index=sub_0403760(g_15dd368,def ? at<U32>(def,0) : 0x32db4671);
        sub_04379a0(member,index,level,i);
    }
}

// @func 0x00382d50
bool sub_0382d50(Unk_Tracker* t)
{
    auto& screen=at<I32>(t,0x1e4);
    if (!sub_0382d10(screen))
        return false;
    U32 old[3];
    for (int i=0;i<3;++i)
        old[i]=GetInGameStoreBoosterId(g_15dd368,screen,i,-1);
    g_15c1f88[screen]=g_15c1f94[screen];
    g_15c1f8c[screen]=g_15c1f98[screen];
    bool changed[3];
    for (int i=0;i<3;++i)
        changed[i]=old[i]!=GetInGameStoreBoosterId(g_15dd368,screen,i,-1);
    U8* save=g_1598b2d[screen] ? sub_0381140(screen) : nullptr;
    if (sub_0403a70(g_15dd368)) {
        if (save) {
            for (int i=0;i<3;++i) {
                if (!changed[i])
                    continue;
                save[0x484+i]=0xff;
                at<U16>(save,0x488)&=~(1u<<i);
                if (i!=0)
                    continue;
                auto* def=sub_04034a0(g_15dd368,old[0]);
                if (!def)
                    continue;
                for (U32 j=0;j<at<U32>(def,8);++j) {
                    auto* level=(Unk_NetBoosterLevel*)(at<U8*>(def,0x10)+j*0x28);
                    for (U32 k=0;k<level->m_numEffects;++k) {
                        auto& effect=level->m_pEffects[k];
                        if (effect.m_type==0x47a25f2c)
                            at<U16>(save,0x380+2*sub_045a070(sub_06c3fc0(effect.m_id)))=0;
                    }
                }
            }
            SetUpgradeState(g_15dd368,screen,save+0x484);
        } else {
            sub_0402b90(g_15dd368,screen);
        }
    }
    sub_03830b0(t);
    UpdateAppliedBuffs(t);
    if (save)
        sub_04ac3b0(screen,save+8,save+0x380,true);
    return true;
}

// @func 0x00383190
void UpdateAppliedBuffs(Unk_Tracker* t)
{
    U32& count=at<U32>(t,0x7a0);
    count=0;
    for (int i=0;i<11;++i) {
        auto* level=sub_03824a0(t,i);
        if (!level)
            continue;
        for (U32 j=0;j<level->m_numEffects;++j) {
            RECON_ASSERT(count<32,"m_numAppliedBuffs < kMaxAppliedBuffs",trackerFile,"UpdateAppliedBuffs",0xa6b);
            if (count>=32)
                break;
            auto& effect=level->m_pEffects[j];
            auto* entry=(U8*)t+0x7a4+20*count++;
            at<U32>(entry,0)=effect.m_type;
            at<U32>(entry,4)=effect.m_id;
            at<float>(entry,8)=effect.m_value;
            at<U32>(entry,12)=at<U32>(t,0xa34+i*4);
            entry[17]=at<U8>(t,0x684+i*4);
            entry[16]=1;
        }
    }
    float value=sub_0389290(t,0x905704e4,0,nullptr)+1;
    sub_0380ab0((Unk_NetFactor*)((U8*)t+0x6cc),value);
    if (value>at<float>(t,0x6d8))
        at<float>(t,0x6d8)=value;
    if (t->vf_18()) {
        auto* local=GetMeNetPlayerTracker(g_15d5d40,0);
        bool enabled=local && sub_0381fb0(local,0x9a9b9bcd,nullptr);
        if (!enabled) {
            local=GetMeNetPlayerTracker(g_15d5d40,1);
            enabled=local && sub_0381fb0(local,0x9a9b9bcd,nullptr);
        }
        sub_02d82f0(enabled);
    }
    if (auto* table=LookupPointerOrDefault(0x90b47563,nullptr)) {
        for (U32 i=0;i<at<U32>(table,0);++i) {
            U32 id=at<U32>(at<U8*>(table,8),24*i);
            int next=I32(sub_03893c0(t,0xeab3b071,id,0,nullptr));
            if (next>at<int8_t>(t,0xa24+i))
                at<int8_t>(t,0xa24+i)=next;
        }
    }
}

// @func 0x003843f0
bool sub_03843f0(Unk_Tracker* t,U32 id)
{
    if (!id)
        return false;
    at<U8>(t,0x510)=0;
    if (t->vf_18()) {
        sub_0384520(t);
        int index=at<I32>(t,0x1e4);
        g_1598b28[index]=0;
        auto* hud=at<U8*>(g_15ff120,index*0x5f0+0x568);
        at<U32>(hud,0x1180)=0;
        return sub_03835e0(t,id);
    }
    sub_03845b0(t,id);
    return true;
}

// @func 0x003845e0
void NetRespawn(Unk_Tracker* t,U32 spawnerId,bool hasFrame,const BoundFrame* frame)
{
    if (!hasFrame)
        RECON_ASSERT(spawnerId,"spawnOnAlly || spawnerId != INVALID_STRING_ID",trackerFile,"NetRespawn",0x441);
    at<U32>(t,0x288)=spawnerId;
    at<bool>(t,0x28c)=hasFrame;
    if (hasFrame)
        at<BoundFrame>(t,0x290)=*frame;
    at<U8>(t,0x510)=0;
    bool local=t->vf_18();
    sub_0a7f5b0(actorOf(t));
    if (local)
        at<I32>(t,0x27c)=currentFrame();
    else
        sub_03845b0(t,spawnerId);
    at<U32>(t,0x2f4)=0;
    auto& h=at<Unk_ProcessHandle>(t,0x50);
    sub_0a7f5c0(h.m_pRec,h.m_id);
}

// @func 0x00384770
void sub_0384770(Unk_Tracker* t,U32 a,U32 b,U32 c,U32 d,Unk_ProcessFrames time)
{
    at<I32>(t,0x270)=time.m_value;
    at<U32>(t,0x65c)=a;
    at<U32>(t,0x660)=b;
    at<U32>(t,0x664)=c;
    at<U32>(t,0x668)=d;
    at<U8>(t,0x513)=0;
    if (time.m_value<at<I32>(t,0x274))
        at<I32>(t,0x274)=time.m_value-30;
    if (t->vf_18()) {
        if (sub_03fc910(g_15d5d40,t->field_214) && !sub_0381fb0(t,0x68393e87,nullptr))
            g_1598b2a[at<I32>(t,0x1e4)]=1;
        at<U8>(t,0x28d)=0;
    } else if (auto* a=actorOf(t)) {
        auto* obj=at<void*>(a,0x3e8);
        Unk_NetVSlot<void(*)(void*)>(obj,0x30)(obj);
        obj=Unk_NetVSlot<void*(*)(Process*)>(a,0x9d8)(a);
        Unk_NetVSlot<void(*)(void*)>(obj,0x30)(obj);
        if (auto* body=at<U8*>(a,0x210)) {
            sub_091dd60(body,9);
            for (U32 i=0;i<at<U32>(body,0x10);++i) {
                auto* part=(RigidBody*)(at<U8*>(body,0x48)+i*0x120);
                if (sub_0907650((const RigidBody*)part)==0x19d64d2a || !(at<U8>(part,0xad)&0xe0))
                    sub_0908d70(part,0);
            }
        }
    }
}

static inline float clipUnit(float t)
{
    t=t>0 ? t : 0;
    return t<1 ? t : 1;
}

static inline float fadeAfter(float elapsed,float start,float end)
{
    return 1-clipUnit((elapsed-start)/(end-start));
}

static inline I32 contextFrame()
{
    return at<I32>(at<void*>(GetContextProcess(),0xb0),0x10);
}

// @func 0x00381bf0
float sub_0381bf0(Unk_Tracker* t,void* other,I32 force)
{
    auto* player=sub_046ef40(actorOf(t));
    if (!other || !player)
        return 0;
    Process* target=actorOf((Unk_Tracker*)other);
    if (!target)
        return 0;
    bool enemy=g_1645f10.sub_07ce550(at<U8>(player,0x178),at<U8>(target,0x178));
    if ((Process*)player!=target && !enemy)
        return 1;
    auto b=at<BoundFrame>(target,0xd0).GetLocatorWs();
    auto a=at<BoundFrame>(player,0xd0).GetLocatorWs();
    float radius=g_151dbf8.sub_038d490(0x6347be22,Unk_NetHandleOf(target),0,nullptr);
    auto* cfg=(const float*)LookupPointer(0x0aaf85af);
    if (!cfg)
        return 0;
    float ds=distanceSquared(a.m_pos.m-b.m_pos.m);
    float value=0;
    float sq=radius*radius;
    if (sq>0 && ds<sq)
        value=fadeAfter(ds,sq*.5f,sq);
    if (!sub_0381fb0(t,0x63670bec,nullptr) && ds<cfg[2]*cfg[2]) {
        float elapsed=(contextFrame()-at<I32>(player,0x5fc))/300.0f;
        float gain=fadeAfter(elapsed,cfg[3],cfg[3]+.5f);
        if (gain>value)
            value=gain;
    }
    if (!U8(force) && sub_0381fb0(t,0xb70bf409,nullptr))
        return value;
    float elapsed=(currentFrame()-at<I32>(player,0x5f4))/300.0f;
    float gain=fadeAfter(elapsed,cfg[4],cfg[4]+.5f);
    return value>gain ? value : gain;
}

// @func 0x00382020
float sub_0382020(Unk_Tracker* t,void* other,I32 force)
{
    auto* player=sub_046ef40(actorOf(t));
    if (!other || !player)
        return 0;
    Process* target=actorOf((Unk_Tracker*)other);
    if (!target)
        return 0;
    auto b=at<BoundFrame>(target,0xd0).GetLocatorWs();
    auto a=at<BoundFrame>(player,0xd0).GetLocatorWs();
    g_151dbf8.sub_038d490(0x6347be22,Unk_NetHandleOf(target),0,nullptr);
    auto* cfg=(const float*)LookupPointer(0x0aaf85af);
    if (!cfg || (!U8(force) && sub_0381fb0(t,0xb70bf409,nullptr)))
        return 0;
    float elapsed=(currentFrame()-at<I32>(player,0x5f4))/300.0f;
    float value=clipUnit(elapsed/cfg[5]);
    if (value!=1)
        return value;
    if (sub_0381fb0(t,0x63670bec,nullptr) || !(distanceSquared(a.m_pos.m-b.m_pos.m)<cfg[2]*cfg[2]))
        return 1;
    float age=(contextFrame()-at<I32>(player,0x5fc))/300.0f;
    int tick=contextFrame();
    float duration=cfg[6];
    if (!(duration>age))
        return 1;
    return clipUnit(fmodf((tick-at<I32>(player,0x600))/300.0f,duration)/duration);
}

// @func 0x00387670
void sub_0387670(Unk_Tracker* t,void* request,void*,void*,U16* amounts)
{
    U32& id=at<U32>(request,0);
    if (!id)
        return;
    auto& screen=at<U32>(t,0x1e4);
    U32 sound;
    if (at<I32>(request,4)>=0) {
        if (!SpendInGameStoreCurrency(g_15dd368,screen,at<I32>(request,8)))
            return;
        sub_04316c0(t,id,at<int8_t>(request,12));
        sound=0x0d8156d0;
    } else {
        I32 index=sub_045a070(sub_06c3fc0(id));
        auto* table=sub_0459fc0();
        if (index==-1 || !table)
            return;
        int cost=0,amount=0;
        int capacity=at<I32>(at<void*>(table,8),index*0x58+0x1c);
        if (!sub_054f350(screen,amounts[index],capacity,id,&cost,&amount) ||
            !SpendInGameStoreCurrency(g_15dd368,screen,cost))
            return;
        amounts[index]+=amount;
        int slot=sub_0387820(screen,id);
        IncrementAmmoPurchaseCountForWeaponSlot(g_15dd368,screen,slot);
        sound=0xb25ffc0b;
    }
    Unk_SpawnInfo_14d83b8 spawn(sound,0);
    sub_0a80bb0(&spawn,nullptr);
}

static inline Process* startTrackerCamera(Unk_Tracker* t,const Unk_CameraConfig* config,Unk_CameraStartInfo& info)
{
    Unk_CameraManager* manager=sub_0748060(at<I32>(t,0x1e4));
    Unk_CameraBlend blend;
    blend.m_curve=2;
    auto* cam=(Process*)sub_0749c20(manager,&config,&blend,&info);
    at<Unk_ProcessHandle>(t,0x258)=Unk_NetHandleOf(cam);
    return cam;
}

// @func 0x00384f00
bool sub_0384f00(Unk_Tracker* t,U32 index)
{
    sub_03f8a80(g_15d5d40);
    int count=at<I32>(g_15d5d40,0x59c0);
    if (!count)
        return false;
    int slot=I32(index)<0 ? count-1 : I32(index)>=count ? 0 : I32(index);
    auto* spawner=at<EntitySpawner*>(g_15d5d40,0x57c0+8*slot);
    sub_0384520(t);
    Unk_CameraFixedStartInfo info;
    info.m_fov=85;
    info.field_51=true;
    info.m_kind=0x50000064;
    info.m_spawnerId=at<U32>(spawner,0x28);
    info.field_18=true;
    info.m_loc=sub_0795d20(spawner);
    info.field_50=true;
    auto* cam=startTrackerCamera(t,&g_162d1a0,info);
    Process* owner=nullptr;
    if (cam) {
        auto& handle=at<Unk_ProcessHandle>(t,0x258);
        owner=Unk_ProcessFromHandle(handle.m_pRec,handle.m_id);
    }
    float value=0;
    sub_0bca190(&g_1a89180,&value,150,owner,1);
    sub_0bccc20(true);
    at<I32>(t,0x250)=currentFrame();
    at<I32>(t,0x244)=slot;
    return true;
}

// @func 0x003851d0
bool sub_03851d0(Unk_Tracker* t,I32 step)
{
    if (sub_03ed940(g_15d5d40)==1)
        return false;
    int index=at<I32>(t,0x248)+step;
    bool wrapped=false;
    index=index<0 ? 7 : index>7 ? 0 : index;
    for (;;) {
        auto* candidate=sub_03ec900(g_15d5d40,index);
        if (candidate->vf_20(false) && candidate!=t && !sub_0384e30(candidate) &&
            candidate->field_214==t->field_214 && !at<U8>(candidate,0x1e8))
            break;
        index+=step;
        if (index<0 || index>=8) {
            if (wrapped)
                return false;
            wrapped=true;
            index=index<0 ? 7 : 0;
        }
    }
    if (index==at<I32>(t,0x248) && at<U8>(t,0x24c))
        return false;
    sub_0384520(t);
    alignas(16) U8 storage[sizeof(BoundFrame)];
    auto& frame=*(BoundFrame*)storage;
    sub_0a7b8e0(&frame);
    float fov=75;
    auto* target=sub_03ec900(g_15d5d40,index);
    if (!target)
        return false;
    Process* actor=actorOf(target);
    if (!actor)
        return false;
    bool local=at<U32>(actor,0x30)==0xa5a63e9b;
    if (local)
        frame=BoundFrame(sub_074a020(at<I32>(target,0x1e4)),Unk_Binding());
    else if (at<U32>(actor,0x30)!=0xf2c86c22 || !sub_03919c0((U8*)actor+0x1030,&frame,&fov))
        return false;
    Unk_CameraFixedStartInfo info;
    const Unk_CameraConfig* config;
    if (g_151f734[0xb8]) {
        config=(const Unk_CameraConfig*)g_158ad80;
        at<float>(&info,0x54)=-1;
        info.m_hTarget=Unk_NetHandleOf(actor);
        info.m_loc=frame.GetLocatorWs();
    } else {
        info.m_loc=frame.GetLocatorWs();
        info.m_fov=fov;
        info.m_spawnerId=target->vf_00();
        if (local) {
            config=&g_162d1a0;
            info.field_51=true;
        } else {
            config=(const Unk_CameraConfig*)g_1588a50;
            info.m_hTarget=Unk_NetHandleOf(actor);
        }
    }
    info.m_kind=0x50000064;
    info.field_18=info.field_50=true;
    startTrackerCamera(t,config,info);
    at<I32>(t,0x250)=currentFrame();
    at<I32>(t,0x248)=index;
    at<bool>(t,0x24c)=true;
    return true;
}

// @func 0x003859a0
void sub_03859a0(Unk_Tracker* t)
{
    if (!at<U8>(t,0x24c) || !sub_0385fc0(t))
        return;
    auto& screen=at<U32>(t,0x1e4);
    auto* display=g_1520380[screen];
    Unk_NetVSlot<void(*)(void*,float)>(display,0x30)(display,1);
    auto* target=sub_03ec900(g_15d5d40,at<U32>(t,0x248));
    if (!target || !target->vf_20(false) || sub_0384e30(target) || target->field_214!=t->field_214) {
        if (!sub_03851d0(t,1)) {
            at<bool>(t,0x24c)=false;
            sub_0384f00(t,at<U32>(t,0x244));
        }
    } else if (auto* a=actorOf(target)) {
        alignas(16) U8 storage[sizeof(BoundFrame)];
        auto& frame=*(BoundFrame*)storage;
        sub_0a7b8e0(&frame);
        float fov=75;
        bool show=false;
        U8 flag=0;
        U32 id=0;
        float x=0,y=0,z=0;
        if (at<U32>(a,0x30)==0xa5a63e9b) {
            frame=BoundFrame(sub_074a020(at<I32>(target,0x1e4)),Unk_Binding());
        } else if (at<U32>(a,0x30)==0xf2c86c22) {
            U8* source=(U8*)actorOf(target)+0x1030;
            sub_03919c0(source,&frame,&fov);
            show=sub_0391d60(source,&flag,&id,(U32*)&x,(U32*)&z,(U32*)&y);
            if ((&g_1526220)[screen]<1)
                show=false;
        }
        if (g_151f734[0xb8]) {
            auto& h=at<Unk_ProcessHandle>(t,0x258);
            auto* p=Unk_ProcessFromHandle(h.m_pRec,h.m_id);
            auto set=Unk_NetVSlot<void(*)(Process*,const Unk_Vec4*)>(p,0x2a0);
            __m128 q=frame.GetLocatorWs().m_rot.m;
            Unk_Vec4 forward((__m128){-2*(q[0]*q[2]+q[3]*q[1]),-2*(q[1]*q[2]-q[3]*q[0]),
                                        2*(q[0]*q[0]+q[1]*q[1])-1,-2*(q[1]*q[2]-q[3]*q[0])});
            set(p,&forward);
        } else if (show) {
            sub_0610e20(g_15ff120,id,x,y,z);
            sub_0af4740(g_15ff120,flag ? 0x20 : 8);
        }
    }
    for (int i=0;i<4;++i) {
        float value=0;
        I32 duration=0;
        sub_0bca690(0xf368a27a,(float*)(g_1a85e50+screen*0x1110+0xce0+4*i),&value,233,&duration,1);
    }
}

static inline void trackerEvent(U32 event,U32 id,U32 type)
{
    Unk_BoxedValue p[4]={{id,0,type}};
    sub_0777390(&g_1642b90,event,p,p+1,p+2,p+3);
}

// @func 0x00384a40
void sub_0384a40(Unk_Tracker* t)
{
    if (at<U8>(t,0x61) || at<U8>(t,0x60)) return;
    if (t->vf_20(false)) {
        bool ready=false;
        bool immediate=at<U8>(t,0x510);
        if (immediate) {
            if (at<U8>(t,0x511) && at<U8>(t,0x50d) && !at<U8>(g_15d5d40,0x59d1)) {
                trackerEvent(0xa7ed44a6,t->vf_00(),2);
                if (sub_03ed940(g_15d5d40)==3) return;
                ready=true;
            }
        } else if (at<I32>(t,0x274)<at<I32>(t,0x270) && !at<U8>(t,0x640) && !at<U8>(t,0x2f0)) {
            I32 delay=sub_03fcae0(g_15d5d40,t->field_214);
            if (at<I32>(t,0x284)>=at<I32>(t,0x268))
                if (auto* cfg=sub_03f2950(g_15d5d40)) delay+=at<I32>(cfg,0x24);
            I32 last=at<I32>(t,0x270);
            ready=at<I32>(t,0x27c)<last && !at<U8>(g_15d5d40,0x59d1) && currentFrame()-last>I32(delay*300.f);
        }
        if (ready) {
            if (!at<U8>(t,0x2f0)) {
                I32 frame;
                sub_03fcbb0(&frame,g_15d5d40,t->field_214);
                sub_0434850(t,immediate,&frame);
                at<U8>(t,0x2f0)=1;
            }
            return;
        }
    }
    Process* actor=actorOf(t);
    if (!actor) return;
    U8 faction=at<U8>(actor,0x178);
    Unk_NpcManagerAccess access;
    bool exposed=false;
    U32 count=at<U32>(access.m_pMgr,0);
    for (U32 i=0;i<count;++i) {
        auto* npc=sub_00c9250(access.m_pMgr,i);
        if (!npc || Unk_NetVSlot<bool(*)(Process*)>(npc,0x6c0)(npc)) continue;
        if (!g_1645f10.sub_07ce550(at<U8>(npc,0x178),faction)) continue;
        auto* entity=sub_00bab90((Character*)npc,Unk_NetHandleOf(actor));
        if (entity && sub_020d100(entity)) { exposed=true; break; }
    }
    if (at<U8>(t,0xabe)!=exposed) {
        Unk_ProcessFrames time;
        time.m_value=at<I32>(g_15c2aa0,0x10);
        SendNetEventSetPlayerExposed(t,exposed,&time);
    }
}

static inline bool spawnOption(EntitySpawner* p,U32 key)
{
    I32 def=0;
    auto* value=sub_079ea80(at<Unk_EntityDbTable*>(p,0x68),key);
    return value && sub_079eb40(value,&def)==1;
}

// @func 0x003835e0
bool sub_03835e0(Unk_Tracker* t,U32 id)
{
    if (IsMeLateJoining()) sub_038b780();
    RECON_ASSERT(at<U32>(t,0x1e4)<2,"m_screenId >= 0 && m_screenId < 2",trackerFile,"SpawnPlayer",0x331);
    if (GetPlayer(at<I32>(t,0x1e4))) return true;
    at<I32>(t,0xac0)=at<I32>(g_15c2aa0,0x10);
    at<I32>(t,0x284)=0;
    at<Unk_NetFactor>(t,0x6cc)={1,1,10};
    if (auto* v=LookupPointerOrDefault(0x4475eb15,nullptr)) at<float>(t,0x6d4)=at<float>(v,0);
    sub_06126a0(g_1512a10+at<I32>(t,0x1e4)*0x5f0);
    bool active=sub_0382d50(t);
    I32 screen=at<I32>(t,0x1e4);
    U8* data=g_1598b2d[screen] ? g_1598b30+screen*0x560 : nullptr;
    if (!active) {
        if (sub_0403a70(g_15dd368)) {
            if (data) SetUpgradeState(g_15dd368,at<I32>(t,0x1e4),data+0x484);
            else sub_0402b90(g_15dd368,at<I32>(t,0x1e4));
        }
        UpdateAppliedBuffs(t);
    }
    Locator loc;
    if (!GetSpawnLocator(t,&loc,id)) return false;
    at<U64>(t,0x4c8)=0;
    __builtin_memset((U8*)t+0x4b0,0,16);
    for (int i=0;i<8;++i) {
        auto* player=sub_03ec900(g_15d5d40,i);
        at<U32>(player,0x4b8)=at<U32>(player,0x4b0)=0;
    }
    auto* spawner=sub_079d520(sub_03fd830(g_15d5d40),id);
    void* extra=spawner ? at<void*>(spawner,0x60) : nullptr;
    RigidBody* body=nullptr;
    if (spawner) {
        traceTracker(1);
        if (sub_0796160(spawner)) body=sub_07e54d0((NdGameObject*)sub_0796160(spawner));
    }
    RigidBodyHandle h;
    sub_0a6dec0(&h,body);
    __builtin_memcpy((U8*)t+0xd0,&h,12);
    bool send=false,adjust=false;
    if (spawner && !at<U8>(t,0x28c)) {
        send=spawnOption(spawner,0x791956b2);
        if (!send) adjust=spawnOption(spawner,0xbfa55ea9);
    }
    auto* cfg=sub_0383e70(t);
    U32 pack=0x578b1316;
    if (cfg && !at<U8>(g_156a488,0x34c5)) pack=StringToStringId(at<const char*>(cfg,8),true);
    at<Level*>(t,0x678)=sub_079f700(g_1524a70.field_48,pack);
    auto q=loc.m_rot.m;
    float x=q[0],y=q[1],z=q[2],w=q[3];
    __m128 forward={x*z+w*y,y*z-w*x,-(x*x+y*y),y*z-w*x};
    __m128 up={x*y-w*z,-(x*x+z*z),y*z+w*x,-(x*x+z*z)};
    Locator offset(loc.m_pos.m-(forward+forward+(__m128){0,0,1,0})+(up+up+(__m128){0,1,0,0}),q);
    U32 a=0,b=0;
    if (auto* settings=sub_03f2950(g_15d5d40)) {
        b=at<U32>(settings,0x40);
        if (auto* rec=sub_03f2a10(g_15d5d40,settings)) a=at<U32>(rec,4);
    }
    at<U8>(t,0x24c)=0;
    g_151b7ec[1]=g_151b7ec[0]=-1;
    at<U32>(t,0x65c)=at<U32>(t,0x664)=0;
    at<U8>(t,0xab9)=0;
    I32 team=t->field_214<0 ? 0 : t->field_214;
    if (g_159b218[0x34c]) team=!team;
    auto* appearance=(const Unk_PlayerNetAppearance*)((U8*)t+0x520+team*40);
    Process* player=(Process*)NetSpawnPlayer(at<I32>(t,0x1e4),pack,&loc,&offset,a,b,t->field_214,
                                            appearance,(U64)extra,data);
    if (!player) return false;
    auto slot=Unk_NetVSlot<void(*)(Process*,U8)>(player,0x3b8);
    slot(player,sub_0062b00(t->field_214));
    if (send) {
        auto target=Unk_NetHandleOf(player);
        Unk_BoxedValue result,p[4]={{id,0,3}};
        sub_0a71ca0(&result,nullptr,0,0x791956b2,target.m_pRec,target.m_id,p,p+1,p+2,p+3);
    } else if (adjust) {
        sub_04b0b80(player);
        at<__m128>(player,0x1ec0)=(__m128){0,-0.6f,0,-0.6f};
    }
    auto handle=Unk_NetHandleOf(player);
    t->field_08=handle.m_pRec;
    t->field_10=handle.m_id;
    at<__m128>(t,0x20)=at<BoundFrame>(player,0xd0).GetLocatorWs().m_pos.m;
    sub_03ec930(g_15d5d40,t);
    sub_0736d10(at<I32>(t,0x1e4));
    I32 index=at<I32>(t,0x2f8);
    if (sub_03eb200(g_15d5d40) && !g_151f734[0x91]) {
        if (sub_03ed940(g_15d5d40)==1) index=t->field_214;
    } else index+=4*t->field_214;
    sub_0a802f0(player,sub_0be8750(0x9e807964,index,true));
    trackerEvent(0x898e2c3a,at<U32>(player,0xa8),3);
    sub_04f5690(g_15eed78,0x32bbf78e,player,0,0,0);
    at<U8>(t,0x648)=0;
    return true;
}

// @func 0x00383ed0
bool sub_0383ed0(Unk_Tracker* t,U32 id)
{
    at<U8>(g_15d5d40,0x14)=1;
    at<U64>(t,0x4c8)=0;
    at<U8>(t,0x24c)=0;
    __builtin_memset((U8*)t+0x4b0,0,16);
    sub_03808a0((Unk_NetDamageHistory*)((U8*)t+0x5b4));
    at<U8>(t,0x638)=at<U8>(t,0x639)=at<U8>(t,0x63a)=0;
    at<Level*>(t,0x678)=sub_079f700(g_1524a70.field_48,0xc07ec033);
    at<Unk_NetFactor>(t,0x6cc)={1,1,10};
    if (auto* v=LookupPointerOrDefault(0x4475eb15,nullptr)) at<float>(t,0x6d4)=at<float>(v,0);
    UpdateAppliedBuffs(t);
    alignas(32) U8 params[0x5c];
    __builtin_memset(params,0,0x38);
    at<U32>(params,0x34)=t->vf_00();
    at<I32>(params,0x38)=t->field_214;
    params[0x30]=1;
    I32 team=t->field_214<0 ? 0 : t->field_214;
    if (g_159b218[0x34c]) team=!team;
    __builtin_memcpy(params,(U8*)t+team*40+0x520,40);
    Unk_SpawnInfo_14ed1f0 spawn(0xf2c86c22,at<Process*>(&g_1769bb0,0xc8));
    at<U32>(&spawn,0x60)=0xc07ec033;
    at<void*>(&spawn,0x28)=params;
    BoundFrame frame;
    if (!GetSpawnBoundFrame(t,&frame,id)) return false;
    auto loc=frame.GetLocatorWs();
    at<Locator*>(&spawn,0x20)=&loc;
    Process* player=sub_0a80bb0(&spawn,nullptr);
    if (!player) return false;
    auto slot=Unk_NetVSlot<void(*)(Process*,U8)>(player,0x3b8);
    slot(player,sub_0062b00(t->field_214));
    sub_0a7f5b0(actorOf(t));
    auto h=Unk_NetHandleOf(player);
    t->field_08=h.m_pRec;
    t->field_10=h.m_id;
    at<U8>(t,0x2f0)=0;
    Unk_NetVSlot<void(*)(Process*,BoundFrame*)>(player,0x1b0)(player,&frame);
    at<__m128>(t,0x20)=at<BoundFrame>(player,0xd0).GetLocatorWs().m_pos.m;
    I32 index=at<I32>(t,0x2f8);
    if (sub_03eb200(g_15d5d40) && !g_151f734[0x91]) {
        if (sub_03ed940(g_15d5d40)==1) index=t->field_214;
    } else index+=4*t->field_214;
    sub_0a802f0(player,sub_0be8750(0x9e807964,index,true));
    void* draw=sub_07e0050(player);
    if (!at<U8>(t,0x1e8)) {
        sub_0acf840(draw,0);
        sub_0acf840(draw,1);
        sub_07aaa10(at<void*>(player,0xfe0),2);
        sub_07aaa10(at<void*>(player,0xfe0),5);
    }
    trackerEvent(0x898e2c3a,at<U32>(player,0xa8),3);
    sub_04f5690(g_15eed78,0x32bbf78e,player,0,0,0);
    at<U8>(t,0x648)=0;
    return true;
}

static inline Unk_HudTexRef trackerIcon(Unk_Tracker* tracker,U32 effect)
{
    Unk_HudTexRef icon={};
    icon.m_index=~0u;
    bool found=false;
    for (int i=0;i<11 && !found;++i) {
        auto* level=sub_03824a0(tracker,i);
        if (!level) continue;
        for (U32 j=0;j<level->m_numEffects;++j) {
            if (at<U32>(level->m_pEffects,12*j)==effect) {
                icon=sub_0af6800((U8*)level+0x18);
                found=true;
                break;
            }
        }
    }
    return icon;
}

// @func 0x00389980
void sub_0389980(Unk_Tracker* t,U32 userId,const Unk_ProcessFrames* expires)
{
    I32 now=currentFrame();
    Process* other=(Process*)sub_07dbfd0(sub_0a7a3d0(&g_1769bb0,userId));
    for (int i=0;i<8;i++) {
        U8* record=(U8*)t+0x6e0+24*i;
        if (now>at<I32>(record,16)) {
            auto h=other ? Unk_NetHandleOf(other) : Unk_ProcessHandle{};
            at<Unk_ProcessHandleRec*>(record,0)=h.m_pRec;
            at<U32>(record,8)=h.m_id;
            at<I32>(record,16)=expires->m_value;
            break;
        }
    }
    auto* player=actorOf(t);
    if (!player) return;
    auto* character=(Process*)sub_07be670(other);
    if (!character) {
        if (sub_06a1f70(other) && g_1645f10.sub_07ce550(at<U8>(other,0x178),at<U8>(player,0x178)))
            sub_0017270(g_1565d90,0x8e928bb0,(Character*)player,nullptr,&g_16207d0,nullptr);
        return;
    }
    if (!g_1645f10.sub_07ce550(at<U8>(other,0x178),at<U8>(player,0x178))) return;
    sub_00172b0(g_1565d90,0xdefb3682,player,character,nullptr,&g_16207d0,nullptr);
    auto* tracker=sub_03f42e0(g_15d5d40,character);
    if (!tracker || !sub_0381fb0(tracker,0x8b1f1cb0,nullptr)) return;
    I32 team=Unk_NetVSlot<I32(*)(Unk_Tracker*)>(tracker,0x30)(tracker);
    auto info=GetTeamInfo(g_15d5d40,t->field_214,team,true);
    char name[256],message[256];
    snprintf(name,256,"|@C%08x|%s|@CFFFFFFFF|",info.m_08[0]|0xff000000,(char*)t+0x160);
    sub_0be51e0(&g_1a89460,message,256,0x47154828,name,nullptr,nullptr);
    auto icon=trackerIcon(tracker,0x8b1f1cb0);
    I32 duration=1200;
    auto* hud=(Unk_GameHud*)(g_1512a10+at<U32>(tracker,0x1e4)*0x5f0);
    sub_0612d50(hud,9,message,&icon,-1,&duration);
}

// @func 0x00387c40
void sub_0387c40(Unk_Tracker* t,Character* target)
{
    for (int i=0;i<2;++i) {
        auto* player=GetPlayer(i);
        auto* job=(Unk_CastJob*)((U8*)t+0x310+i*0xd0);
        auto& visible=at<U8>(t,0x304+i);
        visible=0;
        if (sub_0935fa0(job)) {
            sub_0927f80(job);
            if (player) {
                if (!sub_09367e0(job,0)) visible=1;
                else {
                    auto hit=sub_0936bc0(job,0,0);
                    if (Unk_ProcessFromHandle((Unk_ProcessHandleRec*)hit.m_rec,hit.m_pid)==(Process*)target)
                        visible=1;
                }
            }
            Unk_NetVSlot<void(*)(Unk_CastJob*)>(job,0x20)(job);
        }
        if (!player || at<I32>(at<void*>(player,0xb0),0x10)<=at<I32>(player,0x300)) visible=0;
    }
    auto dest=sub_03880f0(t);
    for (int i=0;i<2;++i) {
        auto* player=GetPlayer(i);
        if (!player || player==target) continue;
        auto start=sub_074a020(at<I32>(player,0x27d4)).m_pos;
        auto* job=(Unk_CastJob*)((U8*)t+0x310+i*0xd0);
        using Init=void(*)(Unk_CastJob*,int,int,int,int,int,int);
        Unk_NetVSlot<Init>(job,0x10)(job,1,16,0,7,0,0);
        sub_0935fd0(job,0,&start,&dest);
        auto handle=target ? Unk_NetHandleOf((Process*)target) : Unk_ProcessHandle{};
        sub_0936310(job,0,0x10001a,0,&handle);
        using Submit=void(*)(Unk_CastJob*,const char*,int,const char*,int);
        Unk_NetVSlot<Submit>(job,0x18)(job,"",0,"",0);
    }
}

// @func 0x00387890
void sub_0387890(Unk_Tracker* t)
{
    auto* player=sub_046ef40(actorOf(t));
    if (!player) {
        if (at<U8>(t,0x640) && !at<U8>(g_15d5d40,0x14) && sub_0383ed0(t,at<U32>(t,0x644)))
            at<U8>(t,0x640)=0;
        return;
    }
    at<__m128>(t,0x20)=at<BoundFrame>(player,0xd0).GetLocatorWs().m_pos.m;
    sub_0387c40(t,player);
    if (!t->vf_18()) {
        for (int i=0;i<2;++i) {
            if (!GetMeNetPlayerTracker(g_15d5d40,i)) continue;
            sub_0383e70(t);
            auto* draw=sub_07e0050((Process*)player);
            auto* net=sub_03aded0((Process*)player);
            if (net && sub_0390960((U8*)net+0x1030,at<I32>(t,0x27c)/300.f)<=1 && !at<U8>(t,0x1e8)) {
                sub_0acf840(draw,i);
                sub_07aaa10(at<void*>(player,0xfe0),2);
                sub_07aaa10(at<void*>(player,0xfe0),5);
            } else {
                sub_046e830(player,i);
                sub_07aaaf0(at<void*>(player,0xfe0),2);
                sub_07aaaf0(at<void*>(player,0xfe0),5);
            }
        }
    }
    at<U8>(t,0x570)=0;
    for (U32 i=0;i<GetProjectileLimitCount();++i) {
        auto* p=GetLimitedProjectile(i);
        if (!p || !g_1645f10.sub_07ce550(at<U8>(p,0x178),at<U8>(player,0x178))) continue;
        auto* settings=sub_0677350(p);
        if (!settings || !(at<float>(settings,0xe4)>0)) continue;
        auto pos=at<BoundFrame>(p,0xd0).GetLocatorWs().m_pos;
        float radius=at<float>(settings,0xe4);
        if (radius*radius>distanceSquared(at<__m128>(t,0x20)-pos.m)) at<U8>(t,0x570)=1;
    }
}

// @func 0x00388410
void sub_0388410(Unk_Tracker* t)
{
    if (auto* conn=g_1524840->vf_48(t->field_4d0)) conn->vf_60()->sub_09a3c00(1);
    if (!sub_0418720(g_15dee08)) {
        for (int i=0;i<2;++i)
            if (GetMeNetPlayerTracker(g_15d5d40,i))
                sub_0841af0(g_15ffd10,0x18f5a422,sub_03f4080(g_15d5d40,t->vf_00()));
    }
    at<U8>(t,0x504)=1;
    I32 frames;
    sub_03eede0(&frames);
    at<I32>(t,0x508)=I64(frames/300.f);
    sub_0a7a750(&g_1769bb0,at<Process*>(&g_1769bb0,0xa0),(Unk_ProcessWalkFn)sub_0388830,(U8*)t+0x1e0);
    if (sub_03f6e60(g_15d5d40) && aliveHandle(t)) sub_0a7f5c0(t->field_08,t->field_10);
    if (!at<U8>(t,0x510) && sub_03eb200(g_15d5d40)) {
        auto* name=(char*)t+0x4d8;
        bool host=Unk_NetVSlot<bool(*)(Unk_Tracker*)>(t,0x10)(t) && g_151c030.sub_099fbe0(name) &&
                  g_151c030.sub_09a04a0(at<U32>(g_151c030.sub_099fbe0(name),0xe8));
        if (!host && sub_03edb60(g_15d5d40)!=2) {
            sub_038b780();
            for (int i=0;i<8;++i) {
                auto* member=sub_03ec900(g_15d5d40,i);
                if (at<U8>(member,0x510)) g_151dc30.sub_09a09b0(at<U32>(member,0x1e0),true);
            }
            Unk_BoxedValue result,p[4]={{1,0,2}};
            sub_0a71ca0(&result,nullptr,0,0x15f1cf05,g_164a9c8.m_pRec,g_164a9c8.m_id,p,p+1,p+2,p+3);
        }
    }
    at<U32>(t,0x1e0)=0;
    sub_03a5e30(g_15c1f80);
}

static inline void giftMessage(Unk_Tracker* t,int screen,int type,const char* text,int duration)
{
    auto icon=trackerIcon(t,0x8dcd3a70);
    auto* hud=(Unk_GameHud*)(g_1512a10+screen*0x5f0);
    sub_0612d50(hud,type,(void*)text,&icon,-1,&duration);
}

// @func 0x0038a0e0
void sub_038a0e0(Unk_Tracker* t)
{
    if (!t->vf_18()) return;
    auto* actor=actorOf(t);
    if (!actor) return;
    U32 i=0;
    while (i<at<U32>(t,0x7a0) && at<U32>(t,0x7a4+20*i)!=0x8dcd3a70) ++i;
    if (i>=at<U32>(t,0x7a0)) return;
    U32 id=at<U32>(t,0x7a8+20*i);
    if (!id) return;
    I32 required=I32(at<float>(t,0x7ac+20*i));
    RECON_ASSERTF(sub_0bc4d50(id,0x4240ef2e,nullptr)!=nullptr,
        "ScriptManager::LookupInModule<DC::NetGiftboxArray>(giftboxListId, StringId(0x4240ef2eU), NULL)",
        trackerFile,"IncrementGiftboxProgress",0xce0,"giftbox list %s not found!","");
    RECON_ASSERTF(at<I32>(sub_0bc4d50(id,0x4240ef2e,nullptr),0)>0,
        "ScriptManager::LookupInModule<DC::NetGiftboxArray>(giftboxListId, StringId(0x4240ef2eU), NULL)->m_num > 0",
        trackerFile,"IncrementGiftboxProgress",0xce1,"giftbox list %s is empty!","");
    int screen=at<I32>(t,0x1e4);
    U8* q=localQueue(t);
    I32& progress=at<I32>(q,0x1c);
    I32& count=at<I32>(q,0x18);
    I32 remaining=required-++progress;
    if (remaining>0) {
        char text[128]={};
        sub_0be5380(&g_1a89460,text,128,0x6bf20dd7,remaining,0);
        giftMessage(t,screen,4,text,900);
        return;
    }
    if (count>=3) {
        progress=required;
        giftMessage(t,screen,5,sub_0be50f0(&g_1a89460,0x2018fe6d),1200);
        return;
    }
    if (t->vf_18()) {
        auto* local=localQueue(t);
        int delta=at<I32>(g_15c2aa0,0x10)-at<I32>(local,0x24);
        if (delta<(local[0x20] ? 1200 : 150)) return;
    }
    progress=0;
    auto* list=sub_0bc4d50(id,0x4240ef2e,nullptr);
    if (!list || at<I32>(list,0)<=0) return;
    auto item=at<const U64*>(list,8)[rand()%at<I32>(list,0)];
    count=count<3 ? count+1 : 3;
    for (int j=count-1;j>0;--j) at<U64>(q,j*8)=at<U64>(q,j*8-8);
    at<U64>(q,0)=item;
    void* obj=at<void*>(actor,0x11c0);
    using Notify=void(*)(void*,U32,int,int,int,int);
    Unk_NetVSlot<Notify>(obj,0x80)(obj,0x9d6d748c,1,1,0,0);
    giftMessage(t,screen,3,sub_0be50f0(&g_1a89460,0x82851d25),1200);
}

static inline bool trackerCameraAlive(Unk_Tracker* t)
{
    auto& h=at<Unk_ProcessHandle>(t,0x258);
    return h.m_pRec && h.m_id && h.m_pRec->m_pProcess && h.m_pRec->m_pProcess->field_8c==h.m_id;
}

static inline bool loadoutPending(int screen)
{
    return g_15c1f88[screen]!=g_15c1f94[screen] || g_15c1f8c[screen]!=g_15c1f98[screen];
}

static inline U8* trackerHud(int screen) { return g_15ff120+screen*0x5f0; }
static inline U8* trackerPage(int screen) { return at<U8*>(trackerHud(screen),0x568); }
static inline float& storeFade(int screen) { return at<float>(trackerPage(screen),0x1180); }

static inline void updateDeadStore(Unk_Tracker* t,Unk_Joypad* pad)
{
    I32& screen=at<I32>(t,0x1e4);
    if (loadoutPending(screen)) {
        sub_0382d50(t);
        U8* save=sub_0381140(screen);
        sub_04ac3b0(screen,save+8,save+0x380,false);
        RECON_ASSERT(!loadoutPending(screen),"!IsLoadoutChangePending(m_screenId)",trackerFile,"LocalUpdateDead",0x730);
    }
    if (!sub_0403a70(g_15dd368) || !g_1598b2d[screen]) return;
    bool allowed=false;
    switch (sub_03ed940(g_15d5d40)) {
    case 2:
        allowed=I32(GetRespawnPool(g_15d5d40,Unk_NetVSlot<U32(*)(Unk_Tracker*)>(t,0x30)(t)))>0;
        break;
    case 3: {
        I32 round=at<I32>(g_15d5d40,0x578c);
        allowed=round<sub_03ee1f0(g_15d5d40)-1;
        break;
    }
    case 4: allowed=true; break;
    }
    if (!g_1598b28[screen] && storeFade(screen)<=0 &&
        (sub_0a44b40(pad,0xd19c7696,false) || sub_0a44b40(pad,0x210a1589,false) || g_1598b2a[screen]) &&
        at<I32>(g_15d5d40,0x57a8)==3 && allowed) {
        g_1598b28[screen]=1;
        g_1598b2a[screen]=0;
        __builtin_memset(g_1598a90+0x4c*screen,0,0x4c);
        SetUpgradeState(g_15dd368,screen,sub_0381140(screen)+0x484);
    } else if (g_1598b28[screen] && storeFade(screen)>=1 &&
               (sub_0a44b40(pad,0x210a1589,false) || sub_0a44b40(pad,0xd19c7696,false) ||
               loadoutPending(screen) || !allowed)) {
        g_1598b28[screen]=0;
    }
    float& fade=storeFade(screen);
    float step=4*at<float>(g_156a480,0x258);
    step=step>0 ? step : 0;
    float delta=(g_1598b28[screen]?1.f:0.f)-fade;
    fade+=delta<0 ? (delta>-step ? delta : -step) : (delta<step ? delta : step);
    if (!(fade>0)) return;
    U8* save=sub_0381140(screen);
    alignas(16) U8 slots[0x378];
    auto* inv=(Unk_InvWeaponSlotInfo*)slots;
    auto* selection=(Unk_InvSelection*)(g_1598a90+screen*0x4c);
    __builtin_memcpy(slots,save+8,sizeof(slots));
    sub_054f2c0(slots+4);
    sub_045ae10((Unk_InvHudPages*)(trackerPage(screen)+0x1740),selection,inv);
    sub_0af4740(trackerHud(screen),0x40);
    if (g_1598b28[screen] && storeFade(screen)>=1) {
        U32 purchase[4]={};
        sub_045ab00(screen,pad,(Unk_InvSelection*)(g_1598a90+screen*0x4c),inv,(Unk_InvPurchase*)purchase);
        sub_0387670(t,purchase,nullptr,nullptr,(U16*)(save+0x380));
    }
}

// @func 0x00387020
void LocalUpdateDead(Unk_Tracker* t)
{
    if (trackerCameraAlive(t) && !sub_03145e0(g_158d680)) {
        auto* pad=(Unk_Joypad*)((U8*)g_156a480+0x830+at<I32>(t,0x1e4)*0x310);
        updateDeadStore(t,pad);
        if (!at<I32>(g_158d680,8)) {
            if (sub_0a44b40(pad,0xd75f5e6b,false)) {
                at<U8>(t,0x24c)=0;
                sub_0384f00(t,at<U32>(t,0x244)+1);
            } else if (sub_0a44b40(pad,0xb01f1974,false) && sub_03851d0(t,1)) at<U8>(t,0x24c)=1;
        }
    } else if (!trackerCameraAlive(t) && at<U8>(t,0x510) && at<U8>(t,0x511) &&
               sub_03ed940(g_15d5d40)==3 && !sub_03851d0(t,1)) {
        sub_0384f00(t,0);
    }
    sub_03859a0(t);
}

static inline Unk_BoxedValue queryTracker(Unk_Tracker* t,U32 id)
{
    auto& h=at<Unk_ProcessHandle>(t,0x50);
    auto* p=Unk_ProcessFromHandle(h.m_pRec,h.m_id);
    auto target=p ? Unk_NetHandleOf(p) : Unk_ProcessHandle{};
    Unk_BoxedValue result,params[4]={};
    sub_0a71ca0(&result,nullptr,0,id,target.m_pRec,target.m_id,params,params+1,params+2,params+3);
    return result;
}

static inline bool trackerLoadsReady(U32 id)
{
    Unk_TrackerLoads loads;
    loads.count=0;
    loads.extra[0]=loads.extra[1]=0;
    sub_0793270(g_1524a70.field_40,&loads,1);
    auto* spawn=sub_07a0730(g_1524a70.field_48,id);
    if (!loads.count) return true;
    if (!spawn) return false;
    auto* db=at<Unk_EntityDbTable*>(spawn,0x68);
    if (!db) return false;
    bool found=false;
    for (int i=0;i<loads.count;i++) {
        U32 name=StringToStringId(loads.names[i],true);
        auto* r=sub_079eae0(db,0x38a0841f);
        while (r->m_key==0x38a0841f) {
            U32 def=0;
            if (sub_079eba0(r->m_pValue,&def)==name) { found=true; break; }
            ++r;
        }
    }
    return found;
}

static inline bool canSpawnTracker(Unk_Tracker* t)
{
    I32 last=at<I32>(t,0x27c);
    return last>=at<I32>(t,0x270) && last>0 && !at<U8>(t,0x61);
}

static inline void advanceTrackerSpawn(Unk_Tracker* t,const void* clock)
{
    if (at<U8>(t,0x510) && !at<U8>(t,0x511) && !at<I32>(t,0x27c)) {
        sub_0384e60(t,true,1);
        return;
    }
    Locator loc;
    auto& spawn=at<U32>(t,0x288);
    if (!canSpawnTracker(t) || !GetSpawnLocator(t,&loc,spawn)) return;
    auto& state=at<I32>(t,0x680);
    switch (state) {
    case 0:
        sub_03ee520(g_15d5d40,spawn,t);
        state=1;
        break;
    case 1:
        if (trackerLoadsReady(spawn)) state=2;
        break;
    case 2:
        at<U8>(t,0x2f0)=0;
        sub_03843f0(t,spawn);
        at<I32>(t,0x274)=at<I32>(clock,0x250);
        state=0;
        break;
    }
}

static inline void sampleTeamDistances(Unk_Tracker* t,const void* clock)
{
    if (at<I32>(clock,0x250)<=at<I32>(t,0xacc)) return;
    if (auto* p=actorOf(t)) {
        auto pos=at<BoundFrame>(p,0xd0).GetLocatorWs().m_pos;
        using Team=I32(*)(Unk_Tracker*);
        for (int i=0;i<8;i++) {
            auto* other=sub_03ec900(g_15d5d40,i);
            if (!other || other->vf_00()==t->vf_00()) continue;
            if (Unk_NetVSlot<Team>(other,0x30)(other)!=Unk_NetVSlot<Team>(t,0x30)(t)) continue;
            auto* actor=actorOf(other);
            if (!actor) continue;
            auto& count=at<I32>(t,0xac8);
            auto& avg=at<float>(t,0xac4);
            float total=count*avg;
            auto loc=at<BoundFrame>(actor,0xd0).GetLocatorWs();
            float d=distanceSquared(pos.m-loc.m_pos.m);
            float inv=__builtin_ia32_rsqrtps((__m128){d,d,d,d})[0];
            float distance=d>=1.17549435e-38f ? d*(inv+(inv*0.5f)*(1-inv*inv*d)) : 0;
            avg=(distance+total)/float(++count);
        }
    }
    at<I32>(t,0xacc)=at<I32>(clock,0x250)+300;
}

// @func 0x00386000
void sub_0386000(Unk_Tracker* t)
{
    auto& screen=at<I32>(t,0x1e4);
    auto* stamp=&at<I32>(t,0x63c);
    if (sub_0a750e0(stamp) && sub_0418450(g_15dee08) && sub_09a3670()>20) {
        ++at<I32>(sub_03a6f50((U8*)g_15c1f80+screen*0xf170),0x370);
        sub_0a75080(stamp,30);
    }
    if (at<U8>(t,0xab9) && actorOf(t) && !sub_0a7f180(actorOf(t),0x25d76468)) at<U8>(t,0xab9)=0;
    if (at<U8>(t,0x60)) {
        at<U16>(t,0x60)=0x100;
        sub_04343a0(t,&at<BoundFrame>(t,0x70));
        return;
    }
    auto* clock=g_156a480;
    auto* player=GetPlayer(screen);
    I32 delay=sub_03849a0(t);
    const auto& now=at<I32>(clock,0x250);
    auto& death=at<I32>(t,0x270);
    auto& spawn=at<I32>(t,0x274);
    auto& pending=at<U8>(t,0x640);
    auto& joining=at<U8>(t,0x510);
    auto& ready=at<U8>(t,0x511);
    I32 remaining=death-now;
    auto result=queryTracker(t,0x6ede4585);
    float time=result.m_type ? sub_0bed080(Unk_AsBoxed(&result),0) : __FLT_MAX__;
    result=queryTracker(t,0xc2ab5582);
    bool active=result.m_type && sub_0becf20(Unk_AsBoxed(&result),false);
    if (joining) {
        bool special=sub_03ed940(g_15d5d40)==3 && ready;
        sub_0384e60(t,false,special ? 0 : 1);
    } else if (player && now-spawn>=76 && (spawn>=death || pending)) {
        sub_0384e60(t,true,0);
    } else {
        I32 first=at<I32>(t,0x280);
        if (now-first<=29) sub_0384e60(t,true,1);
        else if ((remaining+I32(delay*300.f))/300.f<=1 && first<death) sub_0384e60(t,false,1);
        else if ((active && I32(GetRespawnPool(g_15d5d40,t->field_214))>0) || canSpawnTracker(t))
            sub_0384e60(t,true,1);
        else {
            bool respawn=time<1 && I32(GetRespawnPool(g_15d5d40,t->field_214))>0;
            sub_0384e60(t,false,respawn ? 1 : 0);
        }
    }
    if (!player) advanceTrackerSpawn(t,clock);
    if (joining && (!ready || sub_03ed940(g_15d5d40)!=3)) {
        auto& cam=at<Unk_ProcessHandle>(t,0x258);
        if (!Unk_ProcessFromHandle(cam.m_pRec,cam.m_id)) sub_0384e60(t,true,1);
    }
    if (!at<U8>(g_15d5d40,8)) sub_0384e60(t,true,1);
    if (joining ? bool(ready) : spawn<death && !pending) LocalUpdateDead(t);
    else g_1598b28[screen]=0;
    auto* timer=&at<I32>(t,0x654);
    if ((!joining && (spawn>=death || pending)) || sub_0a750e0(timer)) sub_0a75080(timer,0.5f);
    sampleTeamDistances(t,clock);
}
