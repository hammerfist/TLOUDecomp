// TU 74. Developer menu. Message 6 loads configuration and 7 saves it.
#include "unk/game-object.h"
#include "unk/dmenu.h"
#include "unk/sfx-process.h"
#include "unk/startup.h"
#include "unk/level.h"
#include "unk/ndlib-util.h"
#include <stdio.h>
#include <string.h>
void sub_0723d40(Unk_1622210*);
void sub_0724920(Unk_1622210*);
I32 sub_070bab0(Unk_1622210*);
void sub_070d480(Unk_1622210*,I32,float);
void sub_0020db0();
void sub_0020fe0();
void sub_0021210();
void sub_0021440();
void sub_002f820(void*);
void sub_0a28a30(Unk_172e1b0*,I64);
void sub_0a28840(Unk_172e1b0*,double);
extern I32 g_1566040,g_1566044;
void sub_070b1f0(Unk_1622210*,I32);
void sub_070b220(Unk_1622210*,I32);
void sub_070b290(Unk_1622210*,I32);
void sub_070b2b0(Unk_1622210*,I32);
void sub_070b2d0(Unk_1622210*,I32);
const char* sub_070c0d0(Unk_1622210*,I32);
const char* sub_070c160(Unk_1622210*,I32);
const char* sub_070c180(Unk_1622210*,I32);
const char* sub_070c1a0(Unk_1622210*,I32);
const char* sub_070c230(Unk_1622210*,I32);
namespace {
template<class T> T& field74(void* p,int offset) { return *(T*)((U8*)p+offset); }
void changed(void* entry) { field74<bool>(field74<void*>(entry,0x30),0x88)=true; }
I32& audioField(int off) { return field74<I32>(&g_1622210,off); }
I32 audioChoice(int off) { return audioField(0x40)&1?audioField(off):0; }
bool updateInt(I32 msg,I32& value,bool save,bool signExtend=false)
{
    if (msg==6) {
        Unk_ParserNode* node=g_172e3b8;
        if (!sub_0be7470(node)) return false;
        value=I32(sub_0be7bb0(node));
    } else if (msg==7) {
        if (save) sub_0a28a30(&g_172e1b0,signExtend?I64(value):I64(U32(value)));
    } else if (msg!=0 && msg!=4) return false;
    return true;
}
I32 menuInt(void* entry,I32 msg,I32 value,I32& setting)
{
    I32 current=setting;
    value=msg==0?current:value;
    value=msg==7?current:value;
    if (updateInt(msg,value,true,true)) {
        setting=value;
        changed(entry);
    }
    return value;
}
bool choice(void* entry,I32 msg,int off,void (*set)(Unk_1622210*,I32))
{
    bool active=sub_07077d0(&g_1622210);
    I32 value=(msg==0 || msg==7)?audioChoice(off):field74<I32>(entry,0x48);
    if (updateInt(msg,value,active)) {
        if (active) set(&g_1622210,value);
        changed(entry);
    }
    return active && audioChoice(off)==value;
}
struct Display74 { char text[128]; U32 length; };
const char* label(void* entry,Display74& state,const char* fmt,const char* name)
{
    snprintf(state.text,128,fmt,name);
    state.text[127]=0;
    U32 length=strlen(state.text);
    if (length!=state.length) {
        state.length=length;
        changed(entry);
    }
    return state.text;
}
}

// @func 0x0006b120
void sub_006b120(U8* flags) { flags[0]=flags[1]=flags[2]=0; }

// @func 0x0006b130
bool sub_006b130(void*,I32 msg) { if (msg==4) sub_0723d40(&g_1622210); return true; }

// @func 0x0006b150
bool sub_006b150(void*,I32 msg) { if (msg==4) sub_0724920(&g_1622210); return true; }

// @func 0x0006b170
bool sub_006b170(void*,I32 msg)
{
    if (msg==4) {
        auto& music=field74<NdMusicManager*>(&g_1524a70,0x90);
        if (music->sub_0727c80()) music->sub_0727c60();
        if (sub_07077d0(&g_1622210)) sub_070bab0(&g_1622210);
    }
    return true;
}

// @func 0x0006b1d0
bool sub_006b1d0(void*,I32 msg) { if (msg==4) sub_0020db0(); return true; }

// @func 0x0006b1f0
bool sub_006b1f0(void*,I32 msg) { if (msg==4) sub_0020fe0(); return true; }

// @func 0x0006b210
bool sub_006b210(void*,I32 msg) { if (msg==4) sub_0021210(); return true; }

// @func 0x0006b230
bool sub_006b230(void*,I32 msg) { if (msg==4) sub_0021440(); return true; }

// @func 0x0006b250
I32 sub_006b250(void* e,I32 msg,I32 v) { return menuInt(e,msg,v,g_1566040); }

// @func 0x0006b2e0
I32 sub_006b2e0(void* e,I32 msg,I32 v) { return menuInt(e,msg,v,g_1566044); }

// @func 0x0006b370
bool sub_006b370(void* e,I32 msg) { return choice(e,msg,0x90,sub_070b1f0); }

// @func 0x0006b460
bool sub_006b460(void* e,I32 msg) { return choice(e,msg,0x94,sub_070b220); }

// @func 0x0006b550
bool sub_006b550(void* e,I32 msg) { return choice(e,msg,0x98,sub_070b290); }

// @func 0x0006b640
bool sub_006b640(void* e,I32 msg) { return choice(e,msg,0x9c,sub_070b2b0); }

// @func 0x0006b730
bool sub_006b730(void* e,I32 msg) { return choice(e,msg,0xa0,sub_070b2d0); }

// @func 0x0006b820
I32 sub_006b820(void* entry,I32 msg,I32 value)
{
    bool active=sub_07077d0(&g_1622210);
    I32 current=audioField(0x1c20);
    value=!msg?current:value;
    value=msg==7?current:value;
    if (updateInt(msg,value,true)) {
        if (active) audioField(0x1c20)=value;
        changed(entry);
    }
    return value;
}

// @func 0x0006b8d0
I32 sub_006b8d0(void* entry,I32 msg,I32 value,I32 fallback)
{
    bool active=sub_07077d0(&g_1622210);
    if (!msg || msg==7) value=active?audioChoice(0x98):fallback;
    if (updateInt(msg,value,true)) {
        if (active) sub_070b290(&g_1622210,value);
        changed(entry);
    }
    return value;
}

static Display74 g_156ac00, g_156ac90, g_156ad20, g_156adb0, g_156ae40;

// @func 0x0006b9a0
const char* sub_006b9a0(void* entry)
{
    return label(entry,g_156ac00,"Current device type: %s",sub_070c0d0(&g_1622210,audioField(0xa4)));
}

// @func 0x0006ba10
const char* sub_006ba10(void* entry)
{
    return label(entry,g_156ac90,"Current channels: %s",sub_070c160(&g_1622210,audioField(0xa8)));
}

// @func 0x0006ba80
const char* sub_006ba80(void* entry)
{
    return label(entry,g_156ad20,"Current center speaker: %s",sub_070c180(&g_1622210,audioField(0xac)));
}

// @func 0x0006baf0
const char* sub_006baf0(void* entry)
{
    return label(entry,g_156adb0,"Current dynamic range: %s",sub_070c1a0(&g_1622210,audioField(0xb0)));
}

// @func 0x0006bb60
const char* sub_006bb60(void* entry)
{
    return label(entry,g_156ae40,"Current controller speaker: %s",sub_070c230(&g_1622210,audioField(0xb4)));
}

// @func 0x0006bbd0
bool sub_006bbd0(void*,I32 msg) { if (msg==4) sub_002f820(g_1565d90); return true; }

// @func 0x0006bbf0
float sub_006bbf0(void* entry,I32 msg,float value,float fallback)
{
    auto arm=&g_1622210;
    bool active=sub_07077d0(arm);
    I32& category=*field74<I32*>(entry,0x50);
    if (msg==0 || msg==3 || msg==7) {
        value=active?sub_070d4b0(arm,category):fallback;
        if (msg==7) sub_0a28840(&g_172e1b0,value);
    } else {
        Unk_ParserNode* node=g_172e3b8;
        if (msg==6 && sub_0be7a40(node)) value=float(sub_0be7d00(node));
        else if (msg!=4) return value;
        if (active) {
            sub_070d480(arm,category,value);
            if (!category) {
                sub_070d480(arm,4,value);
                sub_070d480(arm,14,value);
            }
            if (category==3) sub_070d480(arm,5,value);
        }
    }
    return value;
}
#include "unk/corelib-memory.h"
#include <math.h>
bool sub_0014f90(void*);
extern U8 g_1622008[];
const void* sub_0bc4d50(U32,U32,const void*);
void sub_0a2b040(Unk_DMenuItem*,I32,I32);
void sub_0a2b0a0(Unk_DMenuItem*,I32,I32);

// @func 0x0006c120
bool sub_006c120(Unk_DMenuItem*,I32) { return false; }

// @func 0x0006c130
bool sub_006c130(Unk_DMenuItem*,I32) { return true; }

// @func 0x0006bdb0 sym=_Z11sub_006bdb0P9Unk_DMenu
void sub_006bdb0(Unk_DMenu* parent)
{
    struct SoundList { I32 count; const U32* ids; };
    auto add=[&](const char* name,const char* title,U32 key) {
        auto menu=(Unk_DMenu*)::operator new(0xb0);
        sub_0a2d900(menu,name,0,0);
        auto link=(Unk_DMenuItem*)::operator new(0xa0);
        sub_0a2cdc0(link,title,menu,nullptr,0);
        U32 module=field74<U32>(field74<void*>(&g_1524a70,0),0x2f84);
        auto list=(const SoundList*)sub_0bc4d50(key,module,nullptr);
        if (list) for (I32 i=0;i<list->count;++i) {
            U32 id=list->ids[i];
            if (id) {
                auto test=(Unk_DMenuItem*)::operator new(0xa0);
                sub_0a29930(test,"",sub_006c120,0,id);
                sub_0a2dcc0(menu,test);
            }
        }
        sub_0a2dcc0(parent,link);
    };
    add("Spawn Test Pad Sound","Spawn Test Pad Sound...",0x7ceac70c);
    add("Spawn Test Tone/ID Sound","Spawn Test Tone/ID Sound...",0x9c2ef4ff);
    add("Spawn Test 2D Stream Sound","Spawn Test 2D Stream Sound...",0xfbff174b);
    add("Spawn Test 3D Stream Sound","Spawn Test 3D Stream Sound...",0x2df57b32);
}

// @func 0x0006c140
I32 sub_006c140(void* entry,I32 msg,I32 mode)
{
    bool active=sub_0014f90(g_1565d90);
    // Mode from the two flags: 0 while +1 is clear, else 2 when +2 is set, else 1.
    if (!msg || msg==7) {
        bool on=g_1622008[1];
        I32 current=g_1622008[2]?2:1;
        mode=on?current:0;
    }
    if (updateInt(msg,mode,true,true)) {
        if (active) {
            g_1622008[1]=false;
            g_1622008[2]=false;
            switch (mode) {
            case 2:
                g_1622008[2]=true;
                // fall through
            case 1:
                g_1622008[1]=true;
                break;
            }
        }
        changed(entry);
    }
    return mode;
}

// @func 0x0006c220
Unk_DMenuItem* sub_006c220(const char* title,I32* value,I32 lo,I32 hi)
{
    auto item=(Unk_DMenuItem*)::operator new(0xc8);
    sub_0a2ae00(item,title,sub_0a29e90,6,"%u",value,0);
    sub_0a2b040(item,lo,hi);
    sub_0a2b0a0(item,10,1);
    return item;
}

// @func 0x0006c2b0
Unk_DMenuItem* sub_006c2b0(const char* title,float* value,const char* fmt,
                               float lo,float hi,float step,float fine)
{
    auto item=(Unk_DMenuItem*)::operator new(0xc8);
    sub_0a2b960(item,title,sub_0a2bbd0,8,fmt,value);
    sub_0a2bc70(item,lo,hi);
    sub_0a2bce0(item,step,fine);
    return item;
}

// @func 0x0006c340
void sub_006c340(Unk_DMenu* parent,const char* title,float* values,U32 n,float lo,float hi,float factor)
{
    auto menu=(Unk_DMenu*)::operator new(0xb0);
    sub_0a2d900(menu,title,0,0);
    float step=(fabsf(lo)>fabsf(hi)?fabsf(lo):fabsf(hi))*factor;
    for (U32 i=0;i<n;++i) {
        char label[2]={i<4?"XYZW"[i]:'?',0};
        auto item=(Unk_DMenuItem*)::operator new(0xc8);
        sub_0a2b960(item,label,sub_0a2bbd0,7,"%7.2f",values+i);
        sub_0a2bc70(item,lo,hi);
        sub_0a2bce0(item,step,step*0.1f);
        sub_0a2dcc0(menu,item);
    }
    auto link=(Unk_DMenuItem*)::operator new(0xa0);
    sub_0a2cdc0(link,title,menu,nullptr,0);
    sub_0a2dcc0(parent,link);
}

struct Unk_ProcessHandleOut { Unk_ProcessHandleRec* m_pRec; U32 m_id; U32 pad_0c; };
U32 sub_0a75ae0(StringIdSelection*,Unk_ProcessHandleOut*,U32);
U32 sub_0a75b90(StringIdSelection*,Unk_ProcessHandleOut*,U32);
Process* sub_0a6f450(Process*,Process*);
NdGameObject* sub_07dbfd0(Process*);
void sub_07e0100(NdGameObject*,bool);
void sub_07e7520(NdGameObject*);
void sub_07e7530(NdGameObject*,I32);
bool sub_0a73a90(const ProcessSnapshot*);
void* sub_0a73930();

// @func 0x0006c4a0
bool sub_006c4a0(void*,I32 msg)
{
    if (msg!=4) return true;
    Process* next=field74<Process*>(&g_1769bb0,0xa0);
    while (next) {
        Process* p=next;
        next=sub_0a6f450(p,nullptr);
        auto obj=sub_07dbfd0(p);
        if (!obj || (!obj->vf_138() && !field74<bool>(g_156a488,0x2e7d))) continue;
        auto selected=sub_0a73e90();
        auto rec=field74<Unk_ProcessHandleRec*>(obj,0x78);
        U32 id=field74<U32>(obj,0x8c);
        auto live=rec && id?field74<Process*>(rec,8):nullptr;
        if (live && field74<U32>(live,0x8c)==id) {
            auto& snap=field74<ProcessSnapshot*>(live,0x80);
            if (snap && sub_0a73a90(snap)) {
                U32 bit=field74<U32>(sub_0a73930(),0x14);
                ProcessSnapshot* current=snap;
                U64 mask=U64(1)<<(bit%64);
                if (current && (field74<U64*>(current,8)[4+bit/64]&mask) &&
                    selected->sub_0bead10(field74<U32>(current,0x20))) continue;
            }
        }
        sub_0a7f5b0(obj);
    }
    return true;
}
namespace {
template<class Action> bool selection74(I32 msg,bool objects,Action action)
{
    if (msg==4) {
        Unk_ProcessHandleOut handles[512];
        // Q14: Initialise the two handle fields in order, leaving padding alone.
        for (auto& h : handles) {
            h.m_pRec=nullptr;
            h.m_id=0;
        }
        auto sel=sub_0a73e90();
        U32 count=objects?sub_0a75b90(sel,handles,512):sub_0a75ae0(sel,handles,512);
        for (U32 i=0;i<count;++i)
            if (auto p=Unk_ProcessFromHandle(handles[i].m_pRec,handles[i].m_id)) action(p);
    }
    return true;
}
}

// @func 0x0006c5e0
bool sub_006c5e0(void*,I32 msg)
{
    return selection74(msg,false,[](Process* p) {
        if (auto spawner=p->vf_138()) field74<U8>((void*)spawner,0x50)|=4;
        sub_0a7f5b0(p);
    });
}

// @func 0x0006c720
bool sub_006c720(void*,I32 msg)
{
    return selection74(msg,true,[](Process* p) { sub_07e0100((NdGameObject*)p,true); });
}

// @func 0x0006c840
bool sub_006c840(void*,I32 msg)
{
    return selection74(msg,true,[](Process* p) { sub_07e0100((NdGameObject*)p,false); });
}

// @func 0x0006c960
bool sub_006c960(void*,I32 msg)
{
    return selection74(msg,true,[](Process* p) { sub_07e7520((NdGameObject*)p); });
}

// @func 0x0006ca80
bool sub_006ca80(void*,I32 msg)
{
    return selection74(msg,true,[](Process* p) { sub_07e7530((NdGameObject*)p,-1); });
}

// @func 0x0006cba0
bool sub_006cba0(void*,I32 msg)
{
    return selection74(msg,true,[](Process* p) { ((void(*)(Process*))(*(void***)p)[0x5a0/8])(p); });
}
#include "unk/assert.h"
#include "unk/text.h"
#include "unk/camera.h"
extern U8 g_1646234[],g_1526120[];
extern struct Unk_156a480_target* g_156a480;
extern float g_15204f8;
extern Unk_LanguageManager g_1a89630;
bool sub_079bb70(const Level*);
void sub_0c6c030(U64,U64);
void sub_0c6a810();
Unk_JobHandle* sub_0c6a5e0(const char*,U32,const char*,I64);

// @func 0x0006ccc0
Process* sub_006ccc0(const char* type,void* data)
{
    const float* eye=(const float*)g_172db10;
    float x=eye[4],y=eye[5],z=eye[6],w=eye[7];
    float side=x*z+w*y, up=y*z-w*x, depth=-(x*x+y*y);
    alignas(16) float pose[8]={eye[0]+4*side,eye[1]+4*up,eye[2]+2*(1+2*depth),eye[3]+4*up,x,y,z,w};
    Unk_SpawnInfo_14ed1f0 info(StringToStringId(type,true),field74<Process*>(&g_1769bb0,0xc0),pose);
    field74<void*>(&info,0x28)=data;
    return sub_0a80bb0(&info,nullptr);
}

// @func 0x0006cdc0
bool sub_006cdc0(void*,I32 msg)
{
    if (msg==4) sub_006ccc0("VehicleZodiac",nullptr);
    return true;
}

// @func 0x0006ced0
bool sub_006ced0(void* entry,I32 msg)
{
    bool& on=*field74<bool*>(entry,0x50);
    if (msg==4) {
        on=!on;
        g_1526120[0xa7]=g_1646234[0xf]|g_1646234[0x10];
    } else if (msg==7) sub_0a28a30(&g_172e1b0,on);
    else if (msg==6) {
        Unk_ParserNode* node=g_172e3b8;
        if (sub_0be7470(node)) on=sub_0be7bb0(node)!=0;
    }
    return on;
}

// @func 0x0006dca0
void sub_006dca0() {}

// @func 0x0006dcb0
bool sub_006dcb0(void*,I32 msg)
{
    if (msg!=4) return false;
    g_1a89630.sub_0bea0c0();
    return true;
}

// @func 0x0006dcd0
bool sub_006dcd0(void*,I32 msg)
{
    if (msg==4) {
        auto& manager=field74<void*>(&g_1524a70,0x48);
        auto end=[&]() { return field74<Level**>(manager,0x50)+field74<U32>(manager,0x48); };
        for (auto it=field74<Level**>(manager,0x50);it!=end();++it) {
            Level* level=*it;
            if (sub_079bb70(level) && (field74<U8>(level,0)&1)) continue;
        }
    }
    return false;
}

static void setRate74(float& rate,float value)
{
    rate=value;
    field74<float>(g_156a480,0x14)=300.0f/value;
    field74<float>(g_156a480,0x18)=rate;
    field74<float>(g_156a480,0x1c)=1.0f/field74<float>(g_156a480,0x18);
}

// @func 0x0006dde0
float sub_006dde0(void* entry,I32 msg,float value)
{
    float& rate=*field74<float*>(entry,0x50);
    switch (msg) {
    case 4:
        if (value>0) setRate74(rate,value);
        break;
    case 6: {
        Unk_ParserNode* node=g_172e3b8;
        if (sub_0be7a40(node)) setRate74(rate,float(sub_0be7d00(node)));
        break;
    }
    case 7:
        sub_0a28840(&g_172e1b0,rate);
        break;
    }
    return rate;
}

// @func 0x0006de80
bool sub_006de80(void*,I32 msg) { if (msg==4) sub_0c6c030(0,~U64(0)); return false; }

// @func 0x0006dea0
bool sub_006dea0() { return false; }

// @func 0x0006deb0
bool sub_006deb0(void*,I32 msg) { if (msg==4) sub_0c6a810(); return false; }

// @func 0x0006eb00
bool sub_006eb00(void* entry,I32 msg)
{
    U8& flags=field74<U8>(field74<void*>(entry,0x50),8);
    if (msg==4) flags^=2;
    return (flags&2)!=0;
}

// @func 0x0006eb20
bool sub_006eb20(void* entry,I32 msg)
{
    if (msg!=4) return false;
    static const float speeds[]={1,0.2f,0.5f,1.75f,0.02f};
    U64 index=field74<U64>(entry,0x50);
    field74<float>(g_156a480,0x24)=g_15204f8=index<5?speeds[index]:1.0f;
    return true;
}

// @func 0x0006ebf0
float sub_006ebf0(void*,I32 msg,float value)
{
    switch (msg) {
    case 4:
        field74<float>(g_156a480,0x24)=value;
        g_15204f8=value;
        break;
    case 0:
    case 3:
        return field74<float>(g_156a480,0x24);
    }
    return value;
}
// Each of these four entries is a single ret.

// @func 0x0006ec30
void sub_006ec30() {}

// @func 0x0006ec40
void sub_006ec40() {}

// @func 0x0006ec50
void sub_006ec50() {}

// @func 0x0006ec60
void sub_006ec60() {}

// @func 0x0006edb0
void sub_006edb0() { __builtin_trap(); }

// @func 0x0006ec70
bool sub_006ec70(void*,I32 msg)
{
    if (msg==4) { g_164ab38=1; sub_006edb0(); }
    return true;
}

// @func 0x0006ec90
bool ForceAssertFailFunc(void*,I32 msg)
{
    if (msg==4) {
        volatile int i=0,j=1;
        RECON_ASSERTF(i==j,"i == j","c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/devmenu.cpp",
                      "ForceAssertFailFunc",2111,"Assertion failure forced via the dev menu");
    }
    return true;
}

// @func 0x0006ed20
bool sub_006ed20() { return true; }

// @func 0x0006ed30
bool sub_006ed30(void*,I32 msg)
{
    if (msg==4) sub_0c6b090(sub_0c6a5e0("",0,"",1),0,0);
    return true;
}

// @func 0x0006ed60
bool sub_006ed60() { return true; }

// @func 0x0006ed70
bool sub_006ed70(void*,I32 msg) { if (msg==4) sub_006edb0(); return true; }

// @func 0x0006ed90
bool sub_006ed90(void*,I32 msg)
{
    if (msg==4) { g_164ab38=1; sub_0839690(); }
    return true;
}
#include "unk/anim-layer.h"
#include <stdarg.h>
I32 sub_07d8740(NdGameObject**,I32);
void sub_09b01a0(U32,const char*);
const char* sub_0a28cd0(const Unk_DMenuItem*);
void* sub_07dcc00(NdGameObject*);
U32 sub_0be8930(U32);
void* LookupPointerOrDefault(U32,void*);
Process* sub_0a75a60(StringIdSelection*);
namespace {
void appendName(char* text,const char* name)
{
    size_t len=strlen(text);
    if (len>=510) return;
    strncat(text,name,510-len);
    strcat(text," ");
}
Unk_DMenu* newMenu(const char* title)
{
    auto m=(Unk_DMenu*)::operator new(0xb0);
    sub_0a2d900(m,title,0,0);
    return m;
}
Unk_DMenuItem* item74(size_t bytes=0xa0) { return (Unk_DMenuItem*)::operator new(bytes); }
void linkMenu(Unk_DMenu* parent,const char* title,Unk_DMenu* child)
{
    auto it=item74();
    sub_0a2cdc0(it,title,child,nullptr,0);
    sub_0a2dcc0(parent,it);
}
Unk_AnimOverlays* overlays(NdGameObject* obj)
{
    if (!obj || !sub_07dcc00(obj) || !field74<void*>(sub_07dcc00(obj),0x48)) return nullptr;
    return field74<Unk_AnimOverlays*>(sub_07dcc00(obj),0x48);
}
}

// Q14: these callbacks send a fixed event to every selected process.
// Initialize just the record and ID in each handle, leaving padding alone.
template<U32 Message>
static bool sendSelection74(I32 msg)
{
    if (msg == 4) {
        Unk_ProcessHandleOut handles[512];
        for (auto& h : handles) {
            h.m_pRec = nullptr;
            h.m_id = 0;
        }
        auto* selection = sub_0a73e90();
        const U32 count = sub_0a75ae0(selection, handles, 512);
        for (U32 i = 0; i < count; ++i) {
            auto* p = Unk_ProcessFromHandle(handles[i].m_pRec, handles[i].m_id);
            if (!p)
                continue;
            // Q14: use four distinct argument slots followed by the reply.
            // Invalid arguments initialize just the type and payload.
            auto* receiver = p->m_pHandle;
            const U32 receiverId = p->field_8c;
            Unk_BoxedValue param0, param1, param2, param3, result;
            param0.m_type = 0;
            param0.m_value = 0;
            param1.m_type = 0;
            param1.m_value = 0;
            param2.m_type = 0;
            param2.m_value = 0;
            param3.m_type = 0;
            param3.m_value = 0;
            sub_0a71ca0(&result, nullptr, 0, Message, receiver, receiverId,
                        &param0, &param1, &param2, &param3);
        }
    }
    return true;
}

// @func 0x0006cf50
bool sub_006cf50(void*,I32 msg) { return sendSelection74<0xad4bb9d5>(msg); }

// @func 0x0006d130
bool sub_006d130(void*,I32 msg) { return sendSelection74<0xa51f87ea>(msg); }

// @func 0x0006d310
bool sub_006d310(void*,I32 msg) { return sendSelection74<0xc77d26ae>(msg); }

// @func 0x0006d4f0
bool sub_006d4f0(void*,I32 msg)
{
    if (msg==4) {
        NdGameObject* objects[1024];
        I32 count=sub_07d8740(objects,1024);
        for (I32 i = 0; i < count; ++i) {
            Process* p = objects[i];
            // Q14: use four distinct argument slots followed by the reply.
            // Invalid arguments initialize just the type and payload.
            auto* receiver = p ? p->m_pHandle : nullptr;
            const U32 receiverId = p ? p->field_8c : 0;
            Unk_BoxedValue param0, param1, param2, param3, result;
            param0.m_type = 0;
            param0.m_value = 0;
            param1.m_type = 0;
            param1.m_value = 0;
            param2.m_type = 0;
            param2.m_value = 0;
            param3.m_type = 0;
            param3.m_value = 0;
            sub_0a71ca0(&result, nullptr, 0, 0xad4bb9d5, receiver, receiverId,
                        &param0, &param1, &param2, &param3);
        }
    }
    return true;
}

// @func 0x0006d620
bool sub_006d620(void*,I32 msg)
{
    char names[512]={};
    char* level=nullptr;
    selection74(msg,true,[&](Process* p) {
        auto spawner=(EntitySpawner*)p->vf_138();
        if (!spawner) return;
        if (!level) level=field74<char*>(spawner,0x58);
        if (spawner->m_name) appendName(names,spawner->m_name);
    });
    if (level && names[0]) {
        char cmd[256];
        snprintf(cmd,255,"findInCharter %s %s",level+0x34,names);
        cmd[255]=0;
        sub_09b01a0(0,cmd);
    }
    return false;
}

// @func 0x0006d7f0
bool sub_006d7f0(void*,I32 msg)
{
    if (msg!=4) return false;
    char names[512]={};
    void* manager=field74<void*>(&g_1524a70,0x48);
    for (U32 i=0;i<field74<U32>(manager,0x48);++i) {
        char* level=field74<char**>(manager,0x50)[i];
        if (level && field74<I32>(level,0x30)==8) appendName(names,level+0x34);
    }
    if (!names[0]) return false;
    char cmd[512];
    snprintf(cmd,511,"loadLevelsInCharter %s",names);
    cmd[511]=0;
    sub_09b01a0(0,cmd);
    return true;
}

// @func 0x0006d8e0
bool sub_006d8e0(Unk_DMenuItem* entry,I32 msg)
{
    U32 user=sub_0be8910(field74<U64>(entry,0x50));
    NdGameObject* obj=sub_07dbfd0(sub_0a7a3d0(&g_1769bb0,user));
    if (!obj || !sub_07dcc00(obj) || !field74<void*>(sub_07dcc00(obj),0x48)) return false;
    auto o=field74<Unk_AnimOverlays*>(sub_07dcc00(obj),0x48);
    U32 set=StringToStringId(sub_0a28cd0(entry),true);
    if (msg==4 && o->sub_09ee180(set,false)) return true;
    return o->IsOverlaySet(set);
}

// @func 0x0006dc00
int sub_006dc00(char* dst,const char* fmt,...)
{
    va_list ap;
    va_start(ap,fmt);
    int n=vsnprintf(dst,256,fmt,ap);
    va_end(ap);
    return n;
}

// @func 0x0006d9a0
void sub_006d9a0(Unk_DMenu* menu)
{
    Unk_AllocContext ctx={8};
    PushAllocator(&ctx,"",0,"");
    sub_0a2da80(menu);
    auto obj=(NdGameObject*)sub_0a75a60(sub_0a73e90());
    auto o=overlays(obj);
    if (o && field74<U32>(o,0x18)) {
        U32 user=field74<U32>(obj,0xa8);
        U32 count=o->sub_09ee0a0();
        for (U32 i=0;i<count;++i) {
            // Retail string resolution supplies empty strings at 0x6da80.
            o->GetLayerName(i);
            char key[128],name[256],title[256];
            sprintf(key,"anim-overlay-%s-%s","","");
            auto list=(U32*)LookupPointerOrDefault(StringToStringId(key,true),nullptr);
            if (!list) continue;
            auto child=newMenu("");
            for (U32 j=0;j<*list;++j) {
                sprintf(name,"%s-%s",key,"");
                auto it=item74();
                sub_0a29930(it,name,sub_006d8e0,sub_0be8930(user),0);
                sub_0a2db80(child,it);
            }
            sub_006dc00(title,"%s...","");
            linkMenu(menu,title,child);
        }
    }
    PopAllocator();
}
extern U8 g_1757af1,g_1757af2,g_17543fc;
void sub_0a2f440(void*,const char*,U32,U32);
void sub_0a2f5e0(void*,Unk_DMenu*);
const char* sub_0c86a30(int);
Unk_DMenu* sub_08b47a0();
void sub_04013f0(Unk_DMenu*);
bool sub_08e4250();
void sub_0064bc0(Unk_DMenu*);
Unk_DMenu* sub_0009af0();
void sub_00309e0(void*);
void sub_001f620();

// @func 0x0006ded0
void sub_006ded0()
{
    Unk_AllocContext ctx={0x3b},sub={0x13};
    PushAllocator(&ctx,"",0,"");
    auto controller=::operator new(0x2d8);
    sub_0a2f440(controller,"Dev Menu",0,0);
    g_156abf0=controller;
    sub_0c86a30(0);
    auto root=newMenu("Dev Menu");
    PushAllocator(&sub,"",0,"");
    linkMenu(root,"Rendering...",sub_08b47a0());
    PopAllocator();
    PushAllocator(&sub,"",0,"");
    auto net=newMenu("Net Menu");
    sub_04013f0(net);
    linkMenu(root,"Net...",net);
    PopAllocator();
    sub_08e4250();
    auto gameplay=newMenu("Gameplay");
    sub_0064bc0(gameplay);
    linkMenu(root,"Gameplay...",gameplay);
    auto toggle=[](Unk_DMenu* m,const char* name,U64 data,Unk_DMenuCallback cb=sub_0a298a0) {
        auto it=item74();
        sub_0a29930(it,name,cb,data,0);
        sub_0a2dcc0(m,it);
    };
    auto separator=[](Unk_DMenu* m) {
        auto it=item74(0x90);
        sub_0a29510(it);
        sub_0a2dcc0(m,it);
    };
    auto levels=newMenu("Levels");
    toggle(levels,"Dump Want Load Changes",field74<U64>(&g_1524a70,0x40)+0x46);
    toggle(levels,"Show Package Status",U64(&g_1757af1));
    toggle(levels,"Show Package Memory Details",U64(&g_1757af2));
    toggle(levels,"  Show Prefetch Status",U64(&g_17543fc));
    linkMenu(root,"Levels...",levels);
    linkMenu(root,"Profile...",newMenu("Profile"));
    linkMenu(root,"Memory...",sub_0009af0());
    auto clockMenu=newMenu("Clock");
    toggle(clockMenu,"Draw Game Clock",U64(g_156a480)+0x90,(Unk_DMenuCallback)sub_006eb00);
    toggle(clockMenu,"Draw Real Clock",U64(g_156a480)+0x120,(Unk_DMenuCallback)sub_006eb00);
    separator(clockMenu);
    sub_00309e0(clockMenu);
    separator(clockMenu);
    auto slider=[&](const char* name,float* value,int width,const char* fmt,
                    float lo,float hi,float step,float fine,Unk_DMenuCallback cb=sub_0a2bbd0) {
        auto it=item74(0xc8);
        sub_0a2b960(it,name,cb,width,fmt,value);
        sub_0a2bc70(it,lo,hi);
        sub_0a2bce0(it,step,fine);
        if (cb==(Unk_DMenuCallback)sub_006ebf0) field74<U32>(it,0x80)=1;
        sub_0a2dcc0(clockMenu,it);
    };
    auto flag=[&](const char* name,bool* value) {
        auto it=item74();
        sub_0a29830(it,name,value);
        sub_0a2dcc0(clockMenu,it);
    };
    auto rate=[](int off) { return &field74<float>(g_156a480,off); };
    slider("Game clock multiplier:",rate(0x90),4,"%1.2f",.1f,20,.1f,.1f);
    slider("Camera clock multiplier:",rate(0x1b0),4,"%1.2f",.1f,2,.1f,.1f);
    slider("Master Clock Multiplier",rate(0x24),5,"%1.2f",.01f,10,.1f,.01f);
    slider("Master Sound Multiplier",&g_15204f8,5,"%1.2f",.01f,10,.1f,.01f);
    slider("Minimum Framerate",rate(0x20),5,"%.1f",1,60,10,1);
    slider("Target Framerate",rate(0x18),5,"%.1f",5,60,10,1,(Unk_DMenuCallback)sub_006dde0);
    auto& settings=field74<void*>(&g_1524a70,0);
    flag("Force Fixed Framerate",&field74<bool>(settings,0x2edc));
    slider("  Fixed Framerate",&field74<float>(settings,0x2ee0),5,"%.1f",1,120,10,1);
    toggle(clockMenu,"Snap to VSync",U64(g_156a480)+0x40);
    toggle(clockMenu,"Force Irregular Framerate",U64(g_156a480)+0x41);
    separator(clockMenu);
    auto speed=(Unk_DMenuCallback)sub_006eb20;
    toggle(clockMenu,"Slowest-Mo",4,speed);
    toggle(clockMenu,"Super Slo-Mo",1,speed);
    toggle(clockMenu,"Slo-Mo",2,speed);
    toggle(clockMenu,"Normal Speed",0,speed);
    toggle(clockMenu,"Fast-Mo",3,speed);
    slider("Speed",rate(0x24),5,"%.2f",.001f,99.99f,.1f,.01f,(Unk_DMenuCallback)sub_006ebf0);
    separator(clockMenu);
    flag("Preserve Manual Camera Speed",(bool*)(g_1524a48+3));
    linkMenu(root,"Clock...",clockMenu);
    sub_0a2f5e0(g_156abf0,root);
    sub_001f620();
    auto crash=newMenu("Crash");
    auto add=[&](const char* name,Unk_DMenuCallback fn) {
        auto it=item74();
        sub_0a2c830(it,name,fn,0,0);
        sub_0a2dcc0(crash,it);
    };
    add("Crash The Game",(Unk_DMenuCallback)sub_006ec70);
    add("Crash The Game (Assertion)",(Unk_DMenuCallback)ForceAssertFailFunc);
    add("Crash The Game (Recursion)",(Unk_DMenuCallback)sub_006ed20);
    add("Crash The Game (Deadlock)",(Unk_DMenuCallback)sub_006ed30);
    add("Crash The Game (Stack Overflow)",(Unk_DMenuCallback)sub_006ed60);
    separator(crash);
    add("Crash The Game (No Email)",(Unk_DMenuCallback)sub_006ed70);
    add("Call Crash Report Func",(Unk_DMenuCallback)sub_006ed90);
    linkMenu(root,"Crash...",crash);
    PopAllocator();
}
