// TU 171, game/ai/characters, 0x13a7d0..0x13d040, 61 functions. pending4.

#include "unk/ai-ellie.h"
using namespace HumanAI;
#define ELLIE_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/characters/ellie.cpp"

U32 g_1579480,g_1579484[2];
U8 g_1579d38;
Unk_ProcessHandle g_1579d40;
Unk_TypeRecord g_1579d50;
Unk_StateRecord g_1579de0,g_1579e00;

static NdInteractControl* interaction171(Unk_Npc* n)
{
    return (NdInteractControl*)((U8*)n+0x44f0);
}
static bool valid171(const Unk_ProcessHandle& h)
{
    return h.m_pRec && h.m_id && h.m_pRec->m_pProcess && h.m_pRec->m_pProcess->field_8c==h.m_id;
}

void sub_013a8f0(Unk_Npc*);

// @func 0x0013a7d0
void* sub_013a7d0(void*,void* memory)
{
    auto n=(Unk_Npc*)(memory?memory: ::operator new(0x4580));
    sub_013a8f0(n);
    return n;
}

// @func 0x0013a870
Unk_Npc* sub_013a870(Process* p)
{
    return p && Unk_TypeRecordIsA(at<void*>(p,0x38),&g_1579d50)?(Unk_Npc*)p:nullptr;
}

// @func 0x0013a8b0
const Unk_Npc* sub_013a8b0(const Process* p)
{
    const Unk_Npc* result=nullptr;
    if (p && Unk_TypeRecordIsA(p->field_38,&g_1579d50))
        result=(const Unk_Npc*)p;
    return result;
}

// @func 0x0013a8f0
void sub_013a8f0(Unk_Npc* n)
{
    sub_012e080(n);
    at<void**>(n,0)=vt_148d740+2;
    sub_07ada70(interaction171(n));
    at<void**>(n,0x44f0)=vt_148e610+2;
    auto& handle=at<Unk_ProcessHandle>(n,0x4558);
    handle.m_pRec=nullptr;
    handle.m_id=0;
    at<U32>(n,0x4568)=0;   // Q14: separate stores; a chained assignment stores +0x4570 first
    at<U32>(n,0x456c)=0;
    at<U32>(n,0x4570)=0;
    at<U8>(n,0x44b4)=0;
}

// @func 0x0013a970
I32 sub_013a970(Unk_Npc* n,Unk_ProcessSpawnInfo* info)
{
    at<I32>(n,0x4570)=-0x40000000;
    at<float>(n,0x67c)=.4f;
    I32 result=sub_012e200(n,info);
    if (result>0) return result;
    name(n,"ellie",0x14fef648);
    sub_07c1f20((Character*)n,2);
    // the pointer and id only, not the padding; both are read before either store [V 0x13a9e8]
    auto rec=((Process*)n)->m_pHandle;
    auto id=((Process*)n)->field_8c;
    g_1579d40.m_pRec=rec;
    g_1579d40.m_id=id;
    if (g_1579d38) sub_00c2d80(n);
    if (auto cover=at<void*>(n,0xc30)) {
        at<U32>(cover,0x1a10)=0x3e860a92;
        at<U8>(cover,0xa)=0;
    }
    if (auto open=at<void*>(n,0xc38)) {
        at<U8>(open,8)&=~1;
        sub_02326e0(open,1);
        at<U8>(open,0xa)=0;
    }
    auto ic=interaction171(n);
    ic->vf_b0((Process*)n,info,0x44f1d6b8,false,false);
    ic->sub_07af250(false,false);
    if (auto flags=at<U8**>(n,0xf78)) if (*flags) **flags|=0x30;
    if (auto ctrl=slot<void*>(at<void*>(n,0x610),0x30))
        slot<void>(ctrl,0x1f8,0x3bf8bc80u,0xb891fdccu);
    configure(n,0xfd95c911);
    at<U8>(n,0x43a9)=1;   // two byte stores, +0x43a9 first [V 0x13aaff]
    at<U8>(n,0x43a8)=1;
    at<Unk_Vec4>(n,0x43b0).m=_mm_setr_ps(0,.15f,0,.15f);
    return result;
}

// @func 0x0013ab30
U32 sub_013ab30(Character* n,U64 arg,const void* source)
{
    U32 result=sub_009e2b0(n,arg,source);
    if (sub_07e0050((Process*)n) && !at<U32>(&g_156aad0,0x18) && !g_15dee08[0x32] &&
        sub_07a0260(at<Unk_LevelMgr*>(&g_1524a70,0x48),0x402472ac)) {
        auto draw=at<IDrawControl*>(n,0x148);
        sub_0acda50(draw,sub_09cb420(0x402472ac));
    }
    return result;
}

// @func 0x0013abb0
void sub_013abb0(Unk_Npc* n,I64 delta,uintptr_t lo,uintptr_t hi)
{
    sub_012eff0(n,delta,lo,hi);
    interaction171(n)->vf_18(delta,lo,hi);
}

// @func 0x0013ac00
void sub_013ac00(Unk_Npc*,Unk_PropControl* props)
{
    RECON_ASSERT(props,"pPropInventory",ELLIE_FILE,"AddExtraProps",0x10f);
    if (!props) return;
    auto map=(Unk_DcMap*)LookupPointerOrDefault(0x6d97f76f,nullptr);
    if (!map) return;
    for (U32 id:g_1579484) {
        if (id==0xc5b45caf || id==0x75710c12) {
            U32 resource=id==0xc5b45caf?0x0c6ebc1f:0x304ba777;
            if (!sub_07a0260(at<Unk_LevelMgr*>(&g_1524a70,0x48),resource)) continue;
        }
        auto entry=(const Unk_PropDef**)sub_0bc4820(map,id);
        if (entry && *entry) sub_07a86f0(props,*entry);
    }
}
// Single ret.

// @func 0x0013ad40
void sub_013ad40(Unk_Npc*) {}

// @func 0x0013ad50
void sub_013ad50(Unk_Npc* n)
{
    at<void**>(n,0)=vt_148d740+2;
    if (!(at<U8>(n,0x40)&2)) {
        auto& h=at<Unk_ProcessHandle>(n,0x4558);
        sub_0a7f5c0(h.m_pRec,h.m_id);
        auto& flash=at<Unk_ProcessHandle>(g_15f3600,0xb0);
        if (valid171(flash)) sub_0a7f5c0(flash.m_pRec,flash.m_id);
    }
    interaction171(n)->NdInteractControl::~NdInteractControl();
    sub_012e0c0(n);
}

// @func 0x0013add0
void sub_013add0(NdInteractControl* ic) {ic->NdInteractControl::~NdInteractControl();}

// @func 0x0013ade0
void sub_013ade0(Unk_Npc* n) {sub_013ad50(n); ::operator delete(n);}

// @func 0x0013ae70
const U32* sub_013ae70(Unk_Npc*,U32* count)
{
    static const U32 ids[]={0,11};
    *count=2;
    return ids;
}


// @func 0x0013ae80
void sub_013ae80(Unk_Npc* n)
{
    auto& h=at<Unk_ProcessHandle>(n,0x4558);
    if (valid171(h)) return;
    alignas(16) U8 attach[0x80]={};
    at<U8>(attach,0x65)=g_115ae20.m_value;
    at<Unk_Vec4>(attach,0x10).m=_mm_setr_ps(0,0,0,1);
    auto rot=sub_0cd1360(-1.796011f,.08496549f,3.1259577f,0);
    at<Unk_Vec4>(attach,0x20).m=_mm_setr_ps(.0552121f,-.136554f,.158901f,-.136554f);
    at<Unk_Vec4>(attach,0x30)=rot;
    at<Unk_ProcessHandle>(attach,0x40)={((Process*)n)->m_pHandle,((Process*)n)->field_8c};
    at<U32>(attach,0x58)=0x1ec37151;
    at<U32>(attach,0x50)=0x6cc50261;
    at<U32>(attach,0x5c)=0x19d64d2a;
    auto p=sub_04fa250(attach,Unk_Vec4(_mm_setr_ps(0,.15f,.1f,.15f)),1,false,true);
    if (p) {
        sub_0ad0930(sub_07e0050(p),0x800);
        h={p->m_pHandle,p->field_8c};
    }
}

// @func 0x0013afe0
void sub_013afe0(Unk_Npc* n,Unk_Event* ev)
{
    auto& sender=at<Unk_ProcessHandle>(ev,8);
    sub_07dbfd0(Unk_ProcessFromHandle(sender.m_pRec,sender.m_id));
    switch (at<U32>(ev,0)) {
    case 0xd6f437aa:slot<void>(n,0x58);break;
    case 0xbd93bfef:interaction171(n)->sub_07af250(false,false);break;
    case 0xc6fe745a:interaction171(n)->sub_07af250(true,false);break;
    case 0xff23d9bd: {
        U32 value=(ev->m_numParams>0?ev->m_params[0]:g_17697c0).m_value;
        if (value==7 || value==4) at<I32>(n,0x4570)=((Process*)n)->field_b0->m_frame;
        break;
    }
    case 0x1b7cc6e7: {
        auto& dict=at<FactDictionary>(n,0xcb0);
        auto entry=dict.FindEntry(0xc9e8d056);
        if (!entry) entry=dict.m_entries+dict.m_count;
        U32 value=sub_0becf70(Unk_AsBoxed(&entry->m_value),0)+1u;
        FactEntry counter(0xc9e8d056,{value,0,2});
        sub_0007480(&dict,&counter);
        break;
    }
    case 0x5fd20db0: {
        U8 a=ev->m_numParams>0?ev->m_params[0].m_value:0;
        at<U8>(n,0x4574)=a;
        at<U8>(n,0x4575)=ev->m_numParams>1?ev->m_params[1].m_value:0;
        at<U8>(n,0x4576)=ev->m_numParams>2?ev->m_params[2].m_value:a;
        slot<void>(n,0xe70);
        break;
    }
    default:sub_0130d00(n,ev);break;
    }
}

// @func 0x0013b280
__m128 sub_013b280(NdInteractControl* ic,const void* a,const void* b)
{
    return ic->vf_c8(a,b,true);
}

// @func 0x0013b2a0
Unk_Vec4 sub_013b2a0(NdInteractControl* ic,Process* obj)
{
    return ic->vf_78(obj,nullptr,0,0);
}

// @func 0x0013b2d0
void sub_013b2d0(NdInteractControl* ic,const void* a,Process* who,bool,bool d)
{
    ic->vf_b8(a,who,d,ic->vf_08(a,who?who->m_pHandle:nullptr,who?who->field_8c:0),false);
}

// Event arguments built in place: the value qword and the type dword are written, +0x08 is not
// [V 0x13b3b4, 0x13b3e6..0x13b406].
struct BoxNone171 : Unk_BoxedValue
{
    BoxNone171() { m_type=0; m_value=0; }
};
struct BoxLocator171 : Unk_BoxedValue
{
    explicit BoxLocator171(Locator& loc) { m_type=12; sub_0becb40((void**)&m_value,&loc); }
};

// @func 0x0013b340
// Both handles of obj are NULL-checked; its locator is not [V 0x13b35e, 0x13b378, 0x13b440].
void sub_013b340(NdInteractControl*,Process* obj,Process* who)
{
    auto loc=at<BoundFrame>(obj,0xd0).GetLocatorWs();
    auto rec=obj?obj->m_pHandle:nullptr;
    U32 id=obj?obj->field_8c:0;
    auto whoRec=who?who->m_pHandle:nullptr;
    U32 whoId=who?who->field_8c:0;
    BoxLocator171 param(loc);
    BoxNone171 a1,a2,a3;
    Unk_BoxedValue result;
    sub_0a71ca0(&result,rec,id,0x4825a9f1,whoRec,whoId,&param,&a1,&a2,&a3);
    id=0;
    rec=nullptr;
    if (obj) { rec=obj->m_pHandle; id=obj->field_8c; }
    BoxNone171 b0,b1,b2,b3;
    sub_0a71ca0(&result,rec,id,0xf83daea8,rec,id,&b0,&b1,&b2,&b3);
}
Unk_FactSetResult sub_013ced0(FactDictionary*,const FactEntry*);

// An int-boxed value built in place: the type, then the low dword; the high dword and +0x08 are
// left unwritten [V 0x13b51d, 0x13b52b].
struct BoxInt171 : Unk_BoxedValue
{
    explicit BoxInt171(I32 v) { m_type=2; at<I32>(this,0)=v; }
};

// @func 0x0013b500
I32 sub_013b500(Character* n)
{
    I32 result=sub_009ba10(n);
    if (result>0) return result;
    auto facts=&at<FactDictionary>(n,0xcb0);   // Q14: address taken before the entry is built [V 0x13b524]
    FactEntry counter(0xc9e8d056,BoxInt171(0));
    sub_013ced0(facts,&counter);
    return 0;
}

// @func 0x0013b560
U32 sub_013b560(Unk_Npc*) {return 50;}

// @func 0x0013b570
bool sub_013b570(Character* n)
{
    if (!sub_009bae0(n)) return false;
    auto a=sub_0835010(g_164a780,0xd358b64d);
    auto b=sub_0835010(g_164a780,0xe8768730);
    auto c=sub_0835010(g_164a780,0x8cde112a);
    auto dict=&at<FactDictionary>(n,0xcb0);
    FactEntry first(0x34a102b8,{a && sub_0837ad0(a),0,1});
    sub_0007480(dict,&first);
    FactEntry second(0x4d91ecaf,{b && sub_0837ad0(b),0,1});
    sub_0007480(dict,&second);
    U32 id=a && sub_0837ad0(a)?(c && sub_0837ad0(c)?0x667da900:0x9b322e40):0x7ba0f84b;
    FactEntry third(0x43ff4879,{id,0,3});
    sub_0007480(dict,&third);
    return true;
}

// @func 0x0013b6f0 sym=_Z11sub_013b6f0P7Unk_Npc
void sub_013b6f0(Unk_Npc* n)
{
    sub_00bee00(n);
    struct EllieWet : WetSetup {
        EllieWet() {for (auto& point:points) point.m_charId=2;}
    };
    static EllieWet wet;
    I32 flags[]={2};
    sub_0a35dd0(g_172e520,n,15,wet.points,5,wet.segments,11,g_1519c20,
                6,wet.emitters,(U8*)n+0x4568,1,flags,false,true,true,true,false);
}

// @func 0x0013c1e0
Unk_ProcessStateObj* sub_013c1e0(const Unk_StateRecord* rec,void*)
{
    auto s=(Unk_ProcessStateObj*)::operator new(0x18);
    at<void**>(s,0)=vt_148e728+2;
    s->m_pRecord=rec;
    return s;
}

// @func 0x0013c210
bool sub_013c210(Process* p) {return sub_0a802a0(p,&g_1579de0);}

// @func 0x0013c220
Unk_ProcessStateObj* sub_013c220(const Unk_StateRecord* rec,void*)
{
    auto s=(Unk_ProcessStateObj*)::operator new(0x20);
    at<void**>(s,0)=vt_148e770+2;
    s->m_pRecord=rec;
    return s;
}

// @func 0x0013c250
bool sub_013c250(Process* p) {return sub_0a802a0(p,&g_1579e00);}

static I32 lastPrefix171,lastSuffix171;

// @func 0x0013c260
U32 sub_013c260(char* text)
{
    static const char* const prefix[]={"FUCK","DICK","CHICKEN","SHIT"};
    static const char* const suffix[]={"FACE","STAIN","BALLS","TITS"};
    I32 a=sub_0c6f800()%3;
    a+=a>=lastPrefix171;
    I32 b=sub_0c6f800()%3;
    b+=b>=lastSuffix171;
    lastPrefix171=a;
    lastSuffix171=b;
    snprintf(text,255,"Hey %s%s",prefix[a],suffix[b]);
    return 0x7a30bbc4;
}

// @func 0x0013c300
bool sub_013c300(Unk_DMenuItem* item,I32 msg)
{
    bool value=sub_0a298a0(item,msg);
    if (msg==4) {
        if (auto p=Unk_ProcessFromHandle(g_1579d40.m_pRec,g_1579d40.m_id)) {
            if (value) sub_00c2d80(p);
            else sub_00969a0(p);
        }
    }
    return value;
}
// Single ret.

// @func 0x0013c3b0
void sub_013c3b0() {}

// @func 0x0013c3c0
I32 sub_013c3c0(NdInteractControl* ic,const void*,Unk_ProcessHandleRec* rec,U32 id)
{
    if (Unk_ProcessFromHandle(rec,id)) {
        if (ic->sub_07ae640()) return 1;
    }
    return -1;
}
void sub_013c4f0(Unk_Npc*);

// @func 0x0013c450
void sub_013c450(NdInteractControl* ic,Process* obj)
{
    auto n=sub_013a870(obj);
    RECON_ASSERT(n,"pSelf",ELLIE_FILE,"Update",0x382);
    ic->vf_00(obj);
    sub_07e8f60((NdGameObject*)n);
    sub_013c4f0(n);
}
bool sub_013c710(const Unk_Vec4*,Process*);
void sub_013c780(Unk_Vec4*,Unk_Npc*);

// @func 0x0013c4f0
void sub_013c4f0(Unk_Npc* n)
{
    auto ic=interaction171(n);
    if (!ic->sub_07ac430()) return;
    for (int i=0;i<2;i++) {
        auto player=slot<Process*>(at<void*>(&g_1524a70,0),0x60,i);
        if (player) {
            Unk_Vec4 sphere;
            sub_013c780(&sphere,n);
            if (sub_013c710(&sphere,player)) {
                sub_07ace70((Process*)n,i);
                slot<void>(ic,0x100,(Process*)n,player->m_pHandle,player->field_8c);
                continue;
            }
        }
        sub_07ad060((Process*)n,i);
    }
}
// Single ret.

// @func 0x0013c700
void sub_013c700() {}

// @func 0x0013c710
bool sub_013c710(const Unk_Vec4* sphere,Process* p)
{
    if (!p) return false;
    auto delta=at<BoundFrame>(p,0xd0).GetLocatorWs().m_pos.m-sphere->m;
    return UnkV_Dot3(delta,delta)[0]<sphere->m[3]*sphere->m[3];
}

// @func 0x0013c780
void sub_013c780(Unk_Vec4* sphere,Unk_Npc* n)
{
    auto ic=slot<NdInteractControl*>(n,0x1e8);
    auto def=(void*)ic->sub_07ac430();
    auto loc=at<BoundFrame>(n,0xd0).GetLocatorWs();
    if (!at<U8>(def,0x38)) {
        auto pos=ic->vf_78((Process*)n,nullptr,0,0);
        loc.m_pos.m=_mm_blend_ps(pos.m,loc.m_pos.m,2);
    }
    float y=at<float>(def,0x30);
    auto offset=_mm_setr_ps(at<float>(def,0x2c),y,at<float>(def,0x34),y);
    sphere->m=loc.m_pos.m+UnkQ_Rotate(loc.m_rot.m,offset);
    sphere->m[3]=at<float>(def,0x20);
}
// Single ret.

// @func 0x0013c890
void sub_013c890() {}

// @func 0x0013c8a0
U32 sub_013c8a0(Unk_Npc* n)
{
    U32 base=sub_00be8d0(n);
    if (at<I32>(&g_156aad0,0x10)<0) return base;
    struct List { I32 count; U32* data; };
    const U32 ids[]={0xecf46f98,0x9e9df399,0x1ffd08d4};
    for (U32 id:ids) {
        auto row=(void*)LookupPointer(id);
        auto list=at<List*>(row,0x18);
        for (I32 i=0;i<list->count;i++) {
            if (base!=list->data[i]) continue;
            auto replacements=at<List*>(row,0x28);
            I32 selected=at<I32>(&g_156aad0,0x10);
            return selected<replacements->count?replacements->data[selected]:base;
        }
    }
    return base;
}

// @func 0x0013c970
void sub_013c970(NdInteractControl* ic) {sub_013add0(ic); ::operator delete(ic);}

// @func 0x0013c990
NdInteractControl* sub_013c990(Unk_Npc* n) {return interaction171(n);}

// @func 0x0013c9a0
U32 sub_013c9a0(Unk_Npc*) {return 0x14fef648;}

// @func 0x0013c9b0
U32 sub_013c9b0(Unk_Npc*) {return 2;}

// @func 0x0013c9c0
U32 sub_013c9c0(Unk_Npc*) {return 1;}

// @func 0x0013c9d0
float sub_013c9d0(Unk_Npc*) {return .13f;}

// @func 0x0013c9e0
float sub_013c9e0(Unk_Npc*) {return .13f;}

// @func 0x0013c9f0
U32 sub_013c9f0(Unk_Npc* n)
{
    return sub_0108c90(slot<const char*>(n,0xa80),"character","ellie");
}

// @func 0x0013ca20
U32 sub_013ca20(Character* n) {return sub_0094720(n)|0x1000;}

// @func 0x0013ca30
U32 sub_013ca30(Unk_Npc*) {return 0x7980935d;}

// @func 0x0013ca40
U32 sub_013ca40(Unk_Npc*) {return 0x7980935d;}

// @func 0x0013ca50
U32 sub_013ca50(Unk_Npc*) {return 0x7980935d;}

// @func 0x0013ca60
float sub_013ca60(Unk_Npc*) {return .96484f;}

// @func 0x0013ca70
void sub_013ca70(Unk_ProcessStateObj* s) {s->Unk_ProcessStateObj::~Unk_ProcessStateObj();}

// @func 0x0013ca80
void sub_013ca80(Unk_ProcessStateObj* s) {sub_013ca70(s); ::operator delete(s);}


// @func 0x0013caa0
void sub_013caa0(Unk_ProcessStateObj* s)
{
    sub_0131a00(s);
    auto p=s->m_pOwner;
    I32 age=p->field_b0->m_frame-at<I32>(p,0x4570);
    U16& flags=at<U16>(p,0x2f0);
    flags=(flags&~0x100)|(age<75?0x100:0);
    bool value=sub_00c3870((Character*)p);
    at<U32>(sub_08681a0((Character*)p),0x38)=value;
}

// @func 0x0013cb10
void sub_013cb10(Unk_ProcessStateObj* s) {s->Unk_ProcessStateObj::~Unk_ProcessStateObj();}

// @func 0x0013cb20
void sub_013cb20(Unk_ProcessStateObj* s) {sub_013cb10(s); ::operator delete(s);}

// @func 0x0013cb40
void sub_013cb40(Unk_ProcessStateObj* s)
{
    auto n=(Character*)s->m_pOwner;
    sub_07e9990();
    sub_08691d0(n,"",0,"");
    if (at<U8>(n,0x4574)) {
        // Q14: the slot is loaded before its argument [V 0x13cb77]
        auto fn=at<void(*)(Character*,Process*)>(*(void**)n,0xc8);
        fn(n,at<Process*>(&g_1769bb0,0xf8));
    }
    at<I32>(s,0x18)=10;
}

// @func 0x0013cba0
void sub_013cba0(Unk_ProcessStateObj* s)
{
    auto n=(Character*)s->m_pOwner;
    if (auto rag=(Rag962*)sub_07c01e0(n)) {
        sub_09429d0(rag,0,.2f);
        at<U8>(rag,0x271)=1;
        sub_0940810(rag,true);
        at<U8>(rag,0x278)=1;
        sub_08da760(rag,1);
        at<U8>(rag,0xb9)=0;
        at<U8>(rag,0xb3)=1;
        for (U32 i=0;i<sub_08d2850(rag);i++) sub_0945680(rag,i,0);
    }
    if (!(at<U8>(n,0x40)&4)) {
        sub_07bff10(n);
        sub_0869210(n,"",0,"");
        // Q14: the slot is loaded before its argument [V 0x13cc6a]
        auto fn=at<void(*)(Character*,Process*)>(*(void**)n,0xc8);
        fn(n,at<Process*>(&g_1769bb0,0xc8));
    }
}

// @func 0x0013cc90
void sub_013cc90(Unk_ProcessStateObj* s)
{
    auto n=(Character*)s->m_pOwner;
    sub_0131a00(s);
    auto rag=(Rag962*)sub_07c01e0(n);
    auto& delay=at<I32>(s,0x18);
    if (delay && !--delay) {
        sub_07bfbe0(.6f,n,false,0);
        if (rag) {
            sub_0940f60(rag,false);
            sub_09429d0(rag,!at<U8>(n,0x4574)?0x116ce44f:0x8522767a,.2f);   // Q14: negated form gives the image's branch sense [V 0x13cd01]
            at<U8>(rag,0x271)=0;
            sub_0940810(rag,!at<U8>(n,0x4574));
            at<U8>(rag,0x278)=at<U8>(n,0x4574);
            sub_08da760(rag,0);
            if (!at<U8>(n,0x4576)) {
                at<U8>(rag,0xb9)=1;
                at<U8>(rag,0xb3)=0;
            }
            if (at<U8>(n,0x4575)) sub_08d4b90(rag,8);
            bool separate=at<U8>(n,0x4574);
            auto body=at<Composite939*>(GetPlayer(0),0x210);
            if (separate) {
                const U32 ids[]={0x5c11c590,0xb5afab6e};
                for (auto id:ids) {
                    U32 index=sub_091e340(body,id);
                    if (index!=0xffffffff)
                        sub_0940550(rag,*(Body962**)(at<U8*>(body,0x48)+(U64)index*0x120+0x40));
                }
            } else {
                U32 index=sub_091e340(body,0xb5afab6e);
                RECON_ASSERT(index!=0xffffffff,"bodyIndex != CompositeBody::kInvalidBodyIndex",ELLIE_FILE,"Update",0x2dc);
                auto bodies=at<Composite939*>(GetPlayer(0),0x210);
                sub_0940a60(rag,(const RigidBody*)(at<U8*>(bodies,0x48)+(U64)index*0x120));
                if (!at<U8>(n,0x4575)) sub_08d4b90(rag,13);
            }
        }
    }
    sub_0945890(rag);
    if (!at<U8>(n,0x4574))
        ((NdLocatableObject*)n)->sub_07cdd90(at<BoundFrame>(GetPlayer(0),0xd0).GetLocatorWs());
}

// @func 0x0013ced0
Unk_FactSetResult sub_013ced0(FactDictionary* dict,const FactEntry* value)
{
    I32 index=dict->LowerBound(value->m_key);
    if ((U64)index<dict->m_count && dict->m_entries[index].m_key==value->m_key)
        return {dict->m_entries+dict->m_count,false};
    if (dict->m_count>=dict->m_capacity) {
        RECON_ASSERTF(false,"kEnableCapacityAsserts == 0","../../shared/src\\corelib/containers/map-array.h",
                      "Add",0x122,"exceeded MapArray capacity of %u",(U32)dict->m_capacity);
        return {dict->m_entries+dict->m_count,false};
    }
    auto entries=dict->m_entries;
    for (I32 i=(I32)dict->m_count;i>index;i--) {
        entries[i].m_key=entries[i-1].m_key;
        entries[i].m_value=entries[i-1].m_value;
    }
    entries[index].m_key=value->m_key;
    entries[index].m_value=value->m_value;
    ++dict->m_count;
    return {dict->m_entries+index,true};
}

// @func 0x0013d040
void sub_013d040()
{
    g_1579480=0;
    g_1579d40.m_pRec=nullptr;   // the pointer and id only, not the padding [V 0x13d06a]
    g_1579d40.m_id=0;
    g_1579484[0]=0xc5b45caf;
    g_1579484[1]=0x75710c12;
    static const char type[]="Ellie";
    U32 id=StringToStringId(type,true);
    sub_0beb8e0(&g_1579d50,(void*)type,id,sub_013a7d0,0x80000,StringToStringId("Human",true));
    __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_1579d50,g_1520448);
    sub_001b9a0(&g_1579de0,type,"Active",sub_013c1e0,StringToStringId("Active",true),6);
    sub_001b9a0(&g_1579e00,type,"Unconscious",sub_013c220,StringToStringId("Unconscious",true),6);
}
static struct Init171 { Init171() {sub_013d040();} } init171;
