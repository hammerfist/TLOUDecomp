// TU 1122, ndlib/anim. Reconstruction by pending5. Names and types inferred unless noted.
#include "unk/nd-tu-statics.h"

// @func 0x00a07490 sym=_ZL11sub_0a07490PcmPKcz


// @func 0x00a07550 sym=_ZL11sub_0a07550PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a07490, sub_0a07550)
#include <string.h>
#include "unk/game-object.h"
#include "unk/anim-layer.h"
#include "unk/startup.h"

extern const uint32_t g_110e2b0[41]; // phoneme ids
void sub_0bedd70(const char*,...);
float GetProcessDeltaTime();
// File-local overlay, array lengths from smoothing and command generation loops.
struct Unk_PhonemeState {
    NdGameObject* owner;
    float weight[41],total;
    bool missing,warned;
    float velocity[41];
    uint64_t field_160;
    uint32_t skel,clip;
    Unk_9f99e0_Entry *neutral,*entries[41];
    uint32_t animStamp,skelStamp;
};
static_assert(sizeof(Unk_PhonemeState)==0x2c0,"phoneme state size");
static inline Unk_PhonemeState& state(Unk_14eb448* p) { return *(Unk_PhonemeState*)p->m_data; }

// @func 0x00a07670 sym=_ZN11Unk_14eb448C2EP7Process
Unk_14eb448::Unk_14eb448(Process* owner)
{
    auto& s=state(this);
    s.owner=(NdGameObject*)owner;
    s.warned=false;
    memset(s.weight,0,sizeof(s.weight));
    memset(s.velocity,0,0xAC);
    auto* entry=sub_09f99e0(sub_07dcc00(s.owner),0x8aad2b2f);
    s.missing=!entry || entry->m_skelId!=s.owner->vf_2c0(nullptr);
    s.total=1;
    memset(&s.skel,0,0x158);
    s.animStamp=s.skelStamp=~0u;
}

// @func 0x00a08110 sym=_ZN11Unk_14eb448D2Ev


// @func 0x00a08120 sym=_ZN11Unk_14eb448D0Ev
Unk_14eb448::~Unk_14eb448() {}

// @func 0x00a080d0
void sub_0a080d0() {} // single ret, signature unresolved

// @func 0x00a080e0
void Unk_14eb448::vf_28() {}

// @func 0x00a080f0
void Unk_14eb448::vf_40(int64_t delta,uintptr_t lo,uintptr_t hi)
{
    auto& s=state(this);
    auto addr=(uintptr_t)s.owner;
    if (addr && addr>=lo && addr<hi) s.owner=(NdGameObject*)(addr+delta);
}

// @func 0x00a07d10
float Unk_14eb448::vf_38() {return state(this).total;}
static inline void smooth(float& w,float& velocity,float target,float speed,float dt)
{
    float x=dt*speed;
    float decay=1/(1+x+x*(x*0.48f)+x*(x*(x*0.235f)));
    float diff=w-target;
    float step=(velocity+diff*speed)*dt;
    velocity=(velocity-step*speed)*decay;
    w=target+(diff+step)*decay;
}

// @func 0x00a077b0
void Unk_14eb448::vf_30()
{
    auto& s=state(this);
    if (s.missing) {
        if (!s.warned) {
            void* game=g_1524a70.field_00;
            if (((bool (*)(void*))(*(void***)game)[5])(game))
                sub_0bedd70("Couldn't find phoneme set for character %s, procedural vox won't play!\n",s.owner->vf_30());
            s.warned=true;
        }
        s.total=0;
        return;
    }
    void* voice=(void*)s.owner->vf_370();
    struct Sample {uint32_t id;uint8_t index[6],strength[6];};
    auto sample=((Sample (*)(void*))(*(void***)voice)[0xa8/8])(voice);
    float dt=GetProcessDeltaTime();
    float total=0;
    for (unsigned i=0;i<41;++i) {
        bool found=false;
        if (sample.id!=~0u) {
            for (int j=0;j<6;++j) {
                if (sample.index[j] && sample.index[j]==i) {
                    smooth(s.weight[i],s.velocity[i],sample.strength[j]/100.0f,100,dt);
                    found=true;
                }
            }
        }
        if (!found) smooth(s.weight[i],s.velocity[i],0,30,dt);
        total+=s.weight[i];
    }
    s.total=total>0 ? (total<1 ? total : 1) : 0;
}

// @func 0x00a07ba0
void sub_0a07ba0(Unk_14eb448* p,const Unk_9f99e0_Entry* base)
{
    auto& s=state(p);
    if (!base || !base->field_28) {
        memset(&s.neutral,0,0x150);
        return;
    }
    // Argument extends the entry prefix with a skeleton id at +0x50.
    uint32_t skel=*(const uint32_t*)((const uint8_t*)base+0x50);
    uint32_t clip=base->field_28->field_04;
    if (s.animStamp==g_1724d04 && s.skelStamp==g_1721c04 && skel==s.skel && clip==s.clip) return;
    s.skel=skel;
    s.clip=clip;
    s.neutral=sub_09d7100(skel,clip,0x63f925fb,false);
    for (int i=0;i<41;++i) s.entries[i]=sub_09d7100(skel,clip,g_110e2b0[i],false);
    s.animStamp=g_1724d04;
    s.skelStamp=g_1721c04;
}
static inline void issue(Unk_AnimCmdList* list,Unk_9f99e0_Entry* anim,uint32_t slot)
{
    uint32_t* p=list->m_pWords+list->m_numWords;
    if (anim) {
        AnimCmdHeader(p,0,8,5);
        *(uintptr_t*)(p+1)=(uintptr_t)anim;
        p[3]=slot;
        p[4]=0;
        list->m_numWords+=5;
    } else {
        AnimCmdHeader(p,0,11,2);
        p[1]=slot;
        list->m_numWords+=2;
    }
    if (slot>list->m_maxInstance) list->m_maxInstance=slot;
}

// @func 0x00a07d20
void Unk_14eb448::vf_10(Unk_AnimCmdList* list,const Unk_9f99e0_Entry* base,void*,uint32_t slot)
{
    auto& s=state(this);
    s.field_160=0;
    float total=0;
    for (float w:s.weight) total+=w;
    if (total<1) total=1;
    float mix[41],remaining=1;
    for (int i=40;i>=0;--i) {
        mix[i]=0;
        if (remaining>0.01f) {
            float normalized=s.weight[i]/total;
            float f=normalized/remaining;
            remaining*=1-normalized;
            mix[i]=f<1 ? f : 1;
        }
    }
    sub_07dcc00(s.owner);
    auto* clip=base->field_28;
    sub_0a07ba0(this,base);
    bool valid=s.neutral && clip && s.neutral->field_28 && s.neutral->field_28->field_04==clip->field_04;
    issue(list,valid ? s.neutral : nullptr,slot);
    for (unsigned i=0;i<41;++i) {
        if (!(mix[i]>0.01f) || !s.entries[i] || s.entries[i]->field_28->field_04!=clip->field_04) continue;
        issue(list,s.entries[i],slot+1);
        auto* p=list->m_pWords+list->m_numWords;
        AnimCmdHeader(p,0,9,6);
        p[1]=slot;
        p[2]=slot+1;
        p[3]=slot;
        p[4]=1;
        memcpy(p+5,mix+i,4);
        list->m_numWords+=6;
        if (slot>list->m_maxInstance) list->m_maxInstance=slot;
    }
}
