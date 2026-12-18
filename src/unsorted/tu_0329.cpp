// EngineSoundTruck [N initialization diagnostic]. Fields inferred from 0x2844f0.
#include "unk/sfx-process.h"
#include <stddef.h>

void sub_0c84610(U32);
void sub_0c84a70(const char*,...);
extern U8 g_1588708,g_1588709;
struct Unk_GearCurve { float start,end,low,high,target; };
struct Unk_EngineConfig {
    const char* name;
    float initial;
    float params[33];
    U32 shiftSound;
    U32 sound[7],attach[3],count;
    Unk_GearCurve *up,*down;
    float at(int offset) const { return params[(offset-12)/4]; }
};
extern Unk_EngineConfig g_151a218;
struct Unk_EngineSound {
    void** table;
    Unk_ProcessHandle owner,voices[8];
    U8 enabled;
    float input,level;
    U8 first,flag,debug,manual;
    Unk_EngineConfig* config;
    float rpm;
    U32 state;
    float target;
    U32 gear;
    float bump,previous;
};
static_assert(offsetof(Unk_EngineSound,config)==0xa8,"engine layout");
static_assert(offsetof(Unk_EngineConfig,sound)==0x94,"sound ids");

static Unk_ProcessHandle engineHandle(Process* p)
{
    return {p?p->m_pHandle:nullptr,p?p->field_8c:0};
}
static void stopEngineVoice(Unk_ProcessHandle h)
{
    Unk_BoxedValue out,args[4]={};
    sub_0a71ca0(&out,nullptr,0,0xc3564d6e,h.m_pRec,h.m_id,args,args+1,args+2,args+3);
}
static Unk_ProcessHandle engineVoice(Unk_EngineSound* s,U32 sound,U32 attach)
{
    alignas(16) U8 storage[sizeof(Unk_SfxSpawnInfo)];
    auto* info=(Unk_SfxSpawnInfo*)storage;
    sub_0702e10(info,sound,s->owner,0,attach,3);
    return engineHandle(sub_0a80bb0(info,nullptr));
}


// @func 0x00283a70
void sub_0283a70(Unk_EngineSound* s,Process* p)
{
    const auto owner=engineHandle(p);
    s->owner.m_pRec=owner.m_pRec;
    s->owner.m_id=owner.m_id;
    s->level=0;
    s->debug=false;
    s->manual=false;
    s->first=true;
    s->flag=false;
    for (auto& h:s->voices) {
        h.m_pRec=nullptr;
        h.m_id=0;
    }
    s->enabled=true;
}

// @func 0x00283b40
void sub_0283b40(Unk_EngineSound* s)
{
    if (!s->enabled) return;
    for (auto& h:s->voices) {
        stopEngineVoice(h);
        h.m_pRec=nullptr;
        h.m_id=0;
    }
    s->enabled=false;
}

// @func 0x00283c20
void sub_0283c20(Unk_EngineSound* s,bool,bool reset)
{
    s->debug=g_1588708;
    s->manual=g_1588709;
    if (reset) {
        s->first=true;
        s->flag=false;
    }
}

// @func 0x00283c50
void sub_0283c50(Unk_EngineSound* s,float value) { s->input=value; }

// @func 0x00283c60
float sub_0283c60(Unk_EngineSound* s) { return s->level; }


// @func 0x00283c70
void sub_0283c70(Unk_EngineSound* s,Process* p)
{
    sub_0283a70(s,p);
    if (!s->config) {
        sub_0c84610(6);
        sub_0c84a70("ERROR: EngineSoundTruck failed initialization.\n");
        s->enabled=false;
        return;
    }
    s->rpm=s->config->initial;
    s->state=0;
    s->gear=0;
    s->bump=0;
    s->previous=0;
}

// @func 0x00283da0
void sub_0283da0(Unk_EngineSound* s)
{
    if (!s->enabled) return;
    auto* cfg=s->config;
    for (int i=0;i<7;i++) stopEngineVoice(s->voices[i]);
    for (int i=0;i<7;i++) {
        U32 sound=cfg->sound[i];
        U32 attach=cfg->attach[i==0?0:i<3?1:2];
        s->voices[i]=sound?engineVoice(s,sound,attach):Unk_ProcessHandle{};
    }
}

// @func 0x00285e80
bool sub_0285e80(Unk_EngineSound* s) { return s->state==0; }

// @func 0x00285e90
void sub_0285e90() {}

// @func 0x00285ea0
void sub_0285ea0(Unk_EngineSound* s,Process* p)
{
    s->config=&g_151a218;
    // Q14: Inline truck initialization after selecting its configuration.
    sub_0283a70(s,p);
    if (!s->config) {
        sub_0c84610(6);
        sub_0c84a70("ERROR: EngineSoundTruck failed initialization.\n");
        s->enabled=false;
        return;
    }
    s->rpm=s->config->initial;
    s->state=0;
    s->gear=0;
    s->bump=0;
    s->previous=0;
}

// @func 0x00285fb0
void sub_0285fb0() {}

// @func 0x00285fc0
bool sub_0285fc0() { return true; }

// @func 0x00285fd0
void sub_0285fd0() {}

#include "unk/startup.h"
#include <math.h>
float sub_0c6f700();
void sub_0c84640(const char*,...);
static void voiceParam(Unk_ProcessHandle h,U32 message,float value)
{
    Unk_BoxedValue out,args[4]={};
    args[0].m_type=6;
    __builtin_memcpy(&args[0].m_value,&value,4);
    sub_0a71ca0(&out,nullptr,0,message,h.m_pRec,h.m_id,args,args+1,args+2,args+3);
}
static float unit329(float x) { return x>0?(x<1?x:1):0; }
static float mix329(float a,float b,float t) { return (1-t)*a+t*b; }


// @func 0x002844f0
void sub_02844f0(Unk_EngineSound* s,float accel,float bump,bool braking,bool reset)
{
    if (!s->enabled) return;
    sub_0283c20(s,braking,reset);
    auto* frame=(U8*)g_156a480;
    if (s->manual) {
        accel=unit329(-*(float*)(frame+0x87c));
        bump=(frame[0x900]&16)?sub_0c6f700()*0.6f+0.4f:0;
        s->manual=false;
        reset=false;
        braking=false;
    }
    if (braking) s->previous*=0.1f;
    if (reset) {
        s->gear=0;
        s->state=3;
    }
    auto& c=*s->config;
    for (int i=0;i<7;i++) {
        if (!c.sound[i]) continue;
        auto h=s->voices[i];
        auto* p=Unk_ProcessFromHandle(h.m_pRec,h.m_id);
        if (!p) {
            ((void(*)(Unk_EngineSound*))s->table[2])(s);
            break;
        }
    }
    const float demand=s->previous*0.8f+unit329(accel)*0.2f;
    if (s->state==3) {
        s->level=demand;
        if (demand<0.05f || demand>=s->previous*1.1f) {
            s->state=0;
            U32 i=0;
            while (i<c.count && !(s->rpm>=c.up[i].low && s->rpm<=c.up[i].high)) ++i;
            s->gear=i<c.count?i:c.count-1;
            auto& g=c.up[s->gear];
            s->level=mix329(g.start,g.end,(s->rpm-g.low)/(g.high-g.low));
        }
    }
    s->previous=demand;
    bool rising=demand>s->level,falling=demand<s->level;
    bool nearDemand=s->level-demand<0.1f;
    auto transient=[&]() {
        auto voice=engineVoice(s,c.shiftSound,0);
        voiceParam(voice,0x019fe6d8,c.at(0x78)*s->input);
    };
    if (!s->state) {
        float rate=rising?c.at(0x5c):falling?c.at(0x60):0;
        s->level+=rate*fabsf(demand-s->level)*c.at(0x88) * *(float*)(frame+12)*30;
        if ((rising&&s->level>demand)||(falling&&s->level<demand)) s->level=demand;
        auto& g=(rising?c.up:c.down)[s->gear];
        if (rising?(s->level>=g.end&&s->gear<c.count):(s->gear&&s->level<=g.start)) {
            s->state=rising?2:1;
            s->gear+=rising?1:-1;
            s->target=g.target;
            transient();
        } else s->rpm=mix329(g.low,g.high,(s->level-g.start)/(g.end-g.start));
    }
    if (s->first) {
        if (!s->flag && s->level<0.25f) s->flag=true;
        if (s->flag&&rising) {
            transient();
            s->first=false;
            s->flag=false;
        }
    }
    float gain=c.at(nearDemand?0x64:0x68);
    if (s->state==1 || s->state==2) {
        bool down=s->state==1;
        s->rpm+=c.at(down?0x50:0x54);
        if (down?s->rpm>=s->target:s->rpm<=s->target) s->state=0;
        else gain=c.at(down?0x6c:0x70);
    } else if (s->state==3) {
        s->rpm+=c.at(0x58);
        if (s->rpm<c.at(12)) s->rpm=c.at(12);
        gain=c.at(0x74);
    }
    float pitch=logf(s->rpm/c.at(16))*1.442695f*1200;
    float pitches[]={pitch+c.at(0x2c),pitch,pitch+c.at(0x30),pitch+c.at(0x34)};
    auto fade=[&](int off) {
        return unit329((s->rpm-c.at(off))/(c.at(off+4)-c.at(off)));
    };
    float levels[4]={};
    levels[3]=fade(0x24);
    if (c.sound[3]) {
        levels[0]=1-fade(0x1c);
        levels[1]=s->rpm<c.at(0x20)?1-levels[0]:1-fade(0x20);
        levels[2]=s->rpm>=c.at(0x24)?1-levels[3]:s->rpm>=c.at(0x20)?1-levels[1]:0;
    } else {
        pitches[0]=0;
        levels[1]=1-fade(0x20);
        levels[2]=1-(s->rpm>=c.at(0x24)?levels[3]:levels[1]);
    }
    float tire=mix329(c.at(0x38),c.at(0x3c),fade(0x40));
    float tirePitch=mix329(c.at(0x48),c.at(0x4c),unit329(s->level));
    const float decayed=s->bump+c.at(0x84);
    s->bump=0.f>decayed ? 0.f : decayed;
    if (s->bump<bump) s->bump=1.f<bump ? 1.f : bump;
    float suspension=mix329(c.at(0x7c),c.at(0x80),unit329(s->bump));
    for (int i=0;i<4;i++) {
        voiceParam(s->voices[i+3],0x019fe6d8,levels[i]*gain*s->input);
        voiceParam(s->voices[i+3],0x98d1427e,pitches[i]);
    }
    voiceParam(s->voices[0],0x019fe6d8,tire*s->input);
    voiceParam(s->voices[0],0x98d1427e,tirePitch);
    voiceParam(s->voices[1],0x019fe6d8,suspension*s->input);
    voiceParam(s->voices[2],0x019fe6d8,unit329(s->level*c.at(0x8c))*s->input);
    if (s->debug) {
        sub_0c84610(2);
        sub_0c84640("%s Engine: inputs: accel=%.2f bump=%.2f\n"
                    "sim: gear=%u speed=%.2f rpm=%.2f curbump=%.2f\n"
                    "idle %.2f %.2f low %.2f %.2f mid %.2f %.2f high %.2f %.2f\n"
                    "tires %.2f %.2f suspension %.2f\n",c.name,demand,bump,s->gear,s->level,
                    s->rpm,s->bump,levels[0],pitches[0],levels[1],pitches[1],levels[2],
                    pitches[2],levels[3],pitches[3],tire,tirePitch,suspension);
        s->debug=false;
    }
}
