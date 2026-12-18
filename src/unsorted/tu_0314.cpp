// Original path absent. game/anim from string-content
// TU 314, 0x02794f0..0x027b5c7, 41 pending functions. Reconstructed by pending9.
// INFERRED field roles, external prototypes and class layouts unless noted.
#include "unk/anim-gesture-manager.h"

struct Params313 {
    Unk_SsGroupInstance* group;
    I32 index;
    U32 kind;
    Process* target;
    I32 priority;
    bool mirror,loop;
    U16 flags;
    float duration,phase,fadeIn,fadeOut,stop;
    U32 field34;
    U8* status;
};
struct Manager314 {
    void** vt;
    Character* owner;
    U8 chains[2][80];
    bool valid[2];
    void* slots[3];
    alignas(16) U8 aim[128];
    bool first,second;
    void* control() {return sub_07dcc00((NdGameObject*)owner);}
};
static_assert(sizeof(Manager314)==0x160,"manager size");

// @func 0x00279ac0
Unk_GestureDefHolder* sub_0279ac0(void* control,I32 index) {
    // index zero-extended (mov ebx,esi), scaled in 64 bits
    U64 slot=(U32)index;  // Q14: widened before the call (register order)
    return (Unk_GestureDefHolder*)((U8*)sub_09f9630(control)+0x12c+slot*0x88);
}

// @func 0x00279af0
Unk_GestureDefHolder* sub_0279af0(void* control,I32 index) {
    U64 slot=(U32)index;  // Q14: widened before the call, as in sub_0279ac0
    return (Unk_GestureDefHolder*)((U8*)sub_09f9630(control)+0x1c0+slot*0x88);
}

// @func 0x002799d0
void sub_02799d0(Manager314* p,Character* owner) {
    p->vt=vt_149b3d8+2;
    p->owner=owner;
    for (auto& chain:p->chains) {
        at<void**>(chain,0)=vt_14eb838+2;
        at<I32>(chain,16)=0;
    }
    at<I32>(p->aim,0)=-1;
    at<U32>(p->aim,16)=0;
    p->aim[0x50]=0;
    at<Unk_Vec4>(p->aim,0x60).m=_mm_setzero_ps();
    at<Unk_Vec4>(p->aim,0x70).m=_mm_setr_ps(0,0,0,1);
    p->first=p->second=false;
    auto lookup=at<U32>(owner,0x30)==0xa5a63e9b?sub_0279ac0:sub_0279af0;
    p->slots[0]=sub_027ba40(0,lookup);
    p->slots[1]=sub_0277eb0(1,lookup);
    p->slots[2]=sub_027fb90();
    vf<void>(p->slots[2],0xb0,owner);
}

// @func 0x002794f0
void* sub_02794f0(Character* owner) {
    auto p=new Manager314;
    sub_02799d0(p,owner);
    return p;
}

// @func 0x002795f0
void sub_02795f0(Unk_WindowContext* ctx) {
    if (!g_15761d0[0x253]) return;
    auto& left=at<I32>(&g_179f820,0x3c);
    auto& bottom=at<I32>(&g_179f820,0x48);
    sub_0badd90(ctx,left+15,bottom-195,0xffe0e0e0,"%s","Legend:");
    auto row=[&](I32 offset,U32 color,const char* text) {
        I32 x=left,y=bottom+offset;
        sub_0ac50e0(ctx,color,x+15,y,x+40,y+25);
        sub_0ac55d0(ctx,0xff000000,x+15,y,x+40,y+25);
        sub_0badd90(ctx,x+50,(2*y+7)/2,0xffe0e0e0,"%s",text);
    };
    row(-170,0xff0000ff,"Spring");
    row(-140,0xffffffff,"Feedback");
    row(-110,0xff00ffff,"Align");
    row(-80,0xffff0000,"Aim Proxy");
}

// @func 0x00279930
void sub_0279930(Manager314* p,void* control) {
    for (auto slot:p->slots) vf<void>(slot,0x18,control);
}

// @func 0x00279980
void sub_0279980(Manager314* p,void* control) {
    for (auto slot:p->slots) vf<void>(slot,0x20,control);
}

// @func 0x00279b20
void sub_0279b20(Manager314* p) {
    p->vt=vt_149b3d8+2;
    destroyIk314(p->chains[1]);
    destroyIk314(p->chains[0]);
}

// @func 0x00279b60
void sub_0279b60(Manager314* p) {sub_0279b20(p); operator delete(p);}
static NdGameObject* resolve314(void* record) {
    auto& h=at<Unk_ProcessHandle>(record,0xa0);
    return sub_07dbfd0(Unk_ProcessFromHandle(h.m_pRec,h.m_id));
}

// @func 0x00279ce0
void sub_0279ce0(void* context,Unk_AnimCmdList* list,void*,void*,U32 index,U32 a,U32 b) {
    if (a || b) return;
    auto owner=resolve314(at<void*>(context,0x40));
    auto p=vf<void*>(owner,0x2d0);
    if (!p) return;
    bool first=vf<bool>(p,0xb0);
    bool second=vf<bool>(p,0xb8);
    if (!first && !second) return;
    auto chain=vf<U8*>(p,first?0xd8:0xd0);
    if (!chain) {
        sub_0c84610(2);
        sub_0c84640("!!!!!!! Error, actor %s has bad ik-chain setup, probably the joint chain crosses groups!  Talk to a programmer!\n",
            vf<const char*>(owner,0x30));
        return;
    }
    auto output=vf<U8*>(p,0xc0);
    at<U32>(output,0)=at<U32>(chain,0x14);
    memcpy(output+0x10,chain+0x10,64);
    auto off=list->m_numWords;
    auto words=list->m_pWords;
    AnimCmdHeader(words,off,0x16,10);
    words[off+1]=0xd229dc93;
    words[off+2]=0;
    words[off+4]=index;
    // Word 5 is padding in the source payload. Two 64-bit addresses follow.
    words[off+5]=0;
    U8* aux=output+0x50;
    memcpy(words+off+6,&output,8);
    memcpy(words+off+8,&aux,8);
    list->m_numWords=off+10;
}

// @func 0x00279ba0
void sub_0279ba0(Manager314* p) {
    if (auto control=p->control()) {
        auto layer=sub_09fad80(control);
        if (auto record=at<void*>(control,0x18)) {
            auto owner=resolve314(record);
            p->valid[0]=initIk314(p->chains[0],0x5fc3888,sub_07dea90((Process*)p->owner));
            p->valid[1]=initIk314(p->chains[1],0x12249e7c,sub_07dea90((Process*)p->owner));
            if (owner && layer) at<decltype(&sub_0279ce0)>(layer,0x518)=sub_0279ce0;
            return;
        }
    }
    p->valid[0]=p->valid[1]=false;
}

// @func 0x00279ed0
void sub_0279ed0(Manager314* p,I64 delta,U64 low,U64 high) {
    auto move=[&](void* ptr)->void* {
        U64 addr=(U64)ptr;
        return addr && addr>=low && addr<high?(void*)(addr+delta):ptr;
    };
    p->owner=(Character*)move(p->owner);
    for (auto& slot:p->slots) if (slot) {
        vf<void>(slot,0x10,delta,low,high);
        slot=move(slot);
    }
}

// @func 0x00279fc0
U64 sub_0279fc0(Manager314* p,Unk_Event* event) {
    // Packed handled byte, success byte and optional id in the high word.
    auto args=event->m_params;
    int count=event->m_numParams;
    switch (event->m_message) {
    case 0x9f2d0a3e: return 1|(U64(vf<U32>(p,0x58,1))<<32);
    case 0xaa50bed3: return 1|((vf<U8>(p,0x40)&1)<<8);
    case 0x3e7eff58: {
        auto control=p->control();
        return 1|((control?vf<U8>(p->slots[1],0x40,control)&1:0)<<8);
    }
    case 0x7761e302:
        if (count!=1) return 1;
        vf<void>(p,0x98,U32(args[0].m_value));
        return 0x101;
    case 0x89a73df: {
        if (count!=1) return 1;
        Params313 params={nullptr,0,0,nullptr,10,false,false,0,-1,0,-1,-1,-1,0,nullptr};
        Unk_Vec4 origin;
        origin.m=_mm_setzero_ps();
        return 1|((vf<U8>(p,0x38,U32(args[0].m_value),&origin,&params)&1)<<8);
    }
    case 0x3afef5ef: case 0x1f300d49: {
        if (count!=3) return 1;
        bool object=event->m_message==0x3afef5ef;
        void* target=(void*)args[1].m_value;
        if (object) {
            target=sub_07cd6c0(Unk_ProcessFromHandle((Unk_ProcessHandleRec*)args[1].m_value,args[1].m_extra));
            if (!target) return 1;
        }
        auto params=(Params313*)Unk_AsBoxed(args+2)->GetPointer();
        auto result=vf<U8>(p,object?0x30:0x38,U32(args[0].m_value),target,params);
        if (params && params->status) *params->status=result;
        return 1|((result&1)<<8);
    }
    default: return 0;
    }
}

I32 sub_027a310(void*,U32,const char**);
static U8 play314(Manager314* p,U32 id,void* target,Params313* params,int method) {
    I32 priority=params?params->priority:3;
    I32 minimum=sub_027a310(p,id,nullptr);
    if (minimum!=-1 && priority<minimum) return 2;
    auto control=p->control();
    if (!control) return 0;
    auto current=sub_027ec80(vf<U32>(p,0x58,1));
    int index=current && at<U32>((void*)current,0x80)==0x6cc50261?2:1;
    return vf<U8>(p->slots[index],method,id,target,control,params);
}

// @func 0x0027ab30
U8 sub_027ab30(Manager314* p,U32 id,Process* target,Params313* params) {
    return play314(p,id,target,params,0x28);
}

// @func 0x0027ac00
U8 sub_027ac00(Manager314* p,U32 id,Unk_Vec4* target,Params313* params) {
    return play314(p,id,target,params,0x30);
}

// @func 0x0027acd0
bool sub_027acd0(Manager314* p) {return vf<bool>(p,0x48,1,(Params313*)nullptr);}

// @func 0x0027ace0
bool sub_027ace0(Manager314* p,U32 i,Params313* params) {
    auto control=p->control();
    // Q14: Share the false return between a missing control and a failed slot check.
    if (!control || !vf<bool>(p->slots[i],0x38,control,params)) return false;
    return true;
}

// @func 0x0027af60
float sub_027af60(Manager314* p) {
    return p->control()?1-vf<float>(p->slots[1],0x98,0x5b3c7c02):1;
}

// @func 0x0027ad40
void sub_027ad40(Manager314* p) {
    auto control=p->control();
    float weight=sub_027af60(p);
    auto slot=p->slots[1];
    auto id=vf<U32>(slot,0x60,control);
    const char* reason=nullptr;
    auto minimum=sub_027a310(p,id,&reason);
    if (minimum!=-1) {
        auto priority=vf<I32>(slot,0x90);
        if (priority!=-1 && priority<minimum) {
            auto def=sub_027ec80(id);
            float fade=def?at<float>((void*)def,0x90):-1;
            Params313 args={nullptr,0,0,nullptr,3,false,false,0,-1,0,-1,-1,fade>=0?fade:.2f,0,nullptr};
            vf<bool>(p,0x48,1,&args);
        }
    }
    for (auto item:p->slots) {
        vf<void>(item,0x58,weight);
        if (control) vf<void>(item,0xa0,control,p->owner);
    }
    p->first=vf<bool>(p,0xf8);
    p->second=vf<bool>(p,0x100);
}

// @func 0x0027afb0
void sub_027afb0(Manager314* p,Unk_AnimStateInstance* inst) {
    auto slot=p->slots[0];
    auto owner=p->owner;
    auto aim=vf<Unk_GestureAim*>(p,0xc0);
    vf<void>(slot,0xa8,inst,owner,aim);
}

// @func 0x0027b000
bool sub_027b000(Manager314* p,U32 i) {
    auto c=p->control();
    return c && vf<U32>(p->slots[i],0x60,c);
}

// @func 0x0027b040
bool sub_027b040(Manager314* p) {
    if (auto c=p->control()) for (auto slot:p->slots) {
        if (auto def=sub_027ec80(vf<U32>(slot,0x60,c))) {
            U32 kind=at<U32>((void*)def,0x80);
            if (kind!=0xa399fa92 && kind!=0xe83a8507 && def->m_entries[0].m_animB!=0x298449e7) return true;
        }
    }
    return false;
}

// @func 0x0027b120
I32 sub_027b120(Manager314* p,U32 id) {
    if (auto c=p->control()) for (int i=0;i<3;++i) if (vf<U32>(p->slots[i],0x60,c)==id) return i;
    return -1;
}

// @func 0x0027b1b0
I32 sub_027b1b0(Manager314* p,U32 id) {
    for (int i=0;i<3;++i) if (vf<U32>(p->slots[i],0x68)==id) return i;
    return -1;
}

// @func 0x0027b210
float sub_027b210(Manager314* p) {
    return p->control()?1-vf<float>(p->slots[1],0x98,0xe14bb062u):1;
}

// @func 0x0027b260
void sub_027b260(Manager314* p,U32 id) {
    U32 ids[2]={};   // the pair is zeroed as a whole before the id is stored
    ids[0]=id;
    vf<void>(p,0xa0,ids);
}

// @func 0x0027b290
void sub_027b290(Manager314* p,const U32* ids) {
    if (auto c=p->control()) vf<void>(p->slots[0],0x50,ids,p->owner,c);
}
// Q14: Specialize on the constant argument to inline the helper.
template<U32 type>
static bool active314(Manager314* p) {
    if (auto c=p->control()) for (auto slot:p->slots)
        if (auto def=sub_027ec80(vf<U32>(slot,0x60,c))) if (at<U32>((void*)def,0x80)==type) return true;
    return false;
}

// @func 0x0027b2d0
bool sub_027b2d0(Manager314* p) {return p->first;}

// @func 0x0027b2e0
// Q14: Specialize the helper on the constant argument for inlining.
bool sub_027b2e0(Manager314* p) {return active314<0xe83a8507>(p);}

// @func 0x0027b390
bool sub_027b390(Manager314* p) {return p->second;}

// @func 0x0027b3a0
// Q14: Specialize the helper on the constant argument for inlining.
bool sub_027b3a0(Manager314* p) {return active314<0xa399fa92>(p);}

// @func 0x0027b450
U32 sub_027b450(Manager314* p,U32 i) {
    auto control=p->control();
    return control?vf<U32>(p->slots[i],0x60,control):0;
}

// @func 0x0027b490
bool sub_027b490(Manager314* p,U32 i,I32 priority) {return vf<bool>(p->slots[i],0x88,priority);}

// @func 0x0027b4b0
bool sub_027b4b0(Manager314* p,U32 i,const Unk_Vec4& target) {
    // Q14: Read the virtual method before fetching the owner.
    auto* slot = p->slots[i];
    using Method = bool (*)(void*, const Unk_Vec4*, Character*);
    auto method = (*reinterpret_cast<Method**>(slot))[0x78 / sizeof(Method)];
    return method(slot, &target, p->owner);
}

// @func 0x0027b4e0
float sub_027b4e0(Manager314* p,U32 i) {
    if (p->owner) if (auto c=p->control()) return vf<float>(p->slots[i],0x80,c);
    return -1;
}

// @func 0x0027b530
U32 sub_027b530(Manager314* p) {
    auto c=p->control();
    return c?vf<U32>(p->slots[0],0x70,c):0;
}

// @func 0x0027b570
Unk_GestureAim* sub_027b570(Manager314* p) {return (Unk_GestureAim*)p->aim;}

// @func 0x0027b580
const Unk_GestureAim* sub_027b580(const Manager314* p) {return (const Unk_GestureAim*)p->aim;}

// @func 0x0027b590
void* sub_027b590(Manager314* p) {return p->valid[1]?p->chains[1]:nullptr;}

// @func 0x0027b5b0
void* sub_027b5b0(Manager314* p) {return p->valid[0]?p->chains[0]:nullptr;}

namespace {
struct GestureCheck { void* handle; U32 generation; };
I32 priorityReason(const char** reason,const char* text,I32 value=8)
{
    if(reason) *reason=text;
    return value;
}
}
// @func 0x0027a310
I32 sub_027a310(void* p,U32 id,const char** reason)
{
    Process* owner=at<Process*>(p,8);
    if(!owner || sub_0bebb00(at<Unk_TypeRecord*>(owner,0x38),0x72294e11) ||
       sub_0bebb00(at<Unk_TypeRecord*>(owner,0x38),0x14b9c02)) return -1;
    void* anim=sub_07dcc00((NdGameObject*)owner);
    if(!anim) return -1;
    if(void* c=sub_07be670(owner)) {
        GestureCheck ref=vf<GestureCheck>(c,0x800);
        if(ref.handle && ref.generation) {
            void* obj=at<void*>(ref.handle,8);
            if(obj && at<U32>(obj,0x8c)==ref.generation)
                return priorityReason(reason,"character is in melee",0x7fffffff);
        }
    }
    if(auto c=sub_0095be0(owner)) {
        auto type=vf<const char*>(c,0xa80);
        if((!__builtin_strcmp(type,"thug") || !__builtin_strcmp(type,"military")) &&
           !sub_08682a0((const Unk_NavCharacter*)c)) {
            void* ctrl=at<void*>(c,0x610);
            void* locomotion=ctrl?vf<void*>(ctrl,0x38):nullptr;
            if(!locomotion || vf<U32>(locomotion,0x108)-1u>=2) {
                static const U32 excluded[]={
                    0x5d2424dc,0x85510166,0xa2a8fae2,0xdd679d05,0xc07520cf,0x3daee117,
                    0x1a571a93,0x65987d74,0x788ac0be,0x0e07dccd,0xcee86081,0xfc91817a,
                    0x379b613e,0x2c3b883d,0xecd43471,0xdeadd58a,0x15a735ce,0xe13b9a71,
                    0x40f01a71,0x2d3d9d53,0x0acaa310,0x80a8e87e,0xf1cf4349,0x0afb98eb};
                U32 kind=sub_07e1a90((NdGameObject*)c);
                for(U32 entry:excluded) if(entry==kind) return -1;
            }
        }
    }
    auto def=(const U8*)sub_027ec80(id);
    if(id && !def) {
        Unk_AnimTrack track;
        track.Clear();
        track.Set(id);
        def=(const U8*)sub_027ec80(sub_027ecc0(track,anim).m_20);
    }
    auto base=(const U8*)sub_027ec80(vf<U32>(at<void*>(p,0xb8),0x70,anim));
    bool allow=base && (at<U32>((void*)base,0x80)==0xa399fa92 ||
                       (def && at<U32>((void*)base,0x80)==0xe83a8507 && def[0x97]));
    bool special=def && at<U32>((void*)def,0x80)==0x6cc50261;
    if(!allow) {
        auto c=sub_0095be0(owner);
        auto other=sub_049c990(owner);
        if(c) {
            if(auto layer=sub_09fade0(anim)) {
                auto inst=sub_09fbd30((Unk_AnimStateLayer*)layer);
                allow=inst && inst->sub_09e2b40()==0xe14e9f86;
            }
            if(!allow) {
                if(auto ctrl=at<void*>(c,0x610)) {
                    void* obj=at<void*>(at<void*>(ctrl,8),0x78);
                    allow=obj && vf<bool>(obj,0xb8);
                }
            }
        }
        if(!allow && !(other && sub_0a7f240(other)==0x2fd87916) && !special)
            return priorityReason(reason,"no look-at in base layer");
    }
    bool running=special || (def && def[0x96]);
    if(auto player=sub_049c950(owner)) {
        if(sub_0a7f180(player,0xf60bc7de)) {
            void* mode=(U8*)player+0x2528;
            auto settings=sub_0472b10(mode);
            if(vf<bool>(player,0x958))
                if(auto alt=gestureMovement(mode,sub_0472ec0(mode))) settings=alt;
            if(settings && !settings[0xd0] &&
               (!(sub_0472f10((Unk_PlayerMoveMode*)mode) && running)))
                return priorityReason(reason,"current player move settings do not have :enable-gestures #t");
        }
        switch(sub_0a7f240(player)) {
        case 0x2fd87916: case 0x5abc2b77: case 0xf60bc7de: case 0x25d76468: break;
        default: return priorityReason(reason,"Player State does not permit gestures");
        }
        if(auto held=at<void*>(player,0x1088)) {
            if(vf<bool>(held,0xd0) && (!def || !def[0x99]))
                return priorityReason(reason,"player has melee weapon in hands");
            if(vf<bool>(held,0xc8) && (!def || !def[0x98]))
                return priorityReason(reason,"player has two-handed weapon in hands");
        }
    } else if(auto c=sub_0095ba0(owner)) {
        void* ctrl=at<void*>(c,0x610);
        void* move=ctrl?vf<void*>(ctrl,0x38):nullptr;
        if(!move) return -1;
        U32 speed=vf<U32>(move,0x108);
        bool a=vf<bool>(move,0x138), b=vf<bool>(move,0x140);
        if(speed-1u<2 && !a && !b && !running)
            return priorityReason(reason,"character is running");
        auto layer=(void*)sub_09fab70(anim,0x1c72996e);
        if(layer && vf<float>(layer,8)>.9f && at<U32>(layer,0x84) && !running)
            return priorityReason(reason,"character is going up or down stairs");
    }
    return -1;
}
