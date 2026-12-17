#pragma once
#include "unk/game-net.h"
#include "unk/assert.h"
#include "unk/startup.h"

extern float g_15c2b34;
extern I32 g_15c2b30,g_15c2b3c,g_15c2b40,g_15c23d8,g_151dc1c;
extern U32 g_15c23dc;
extern U8 g_15c23e0,g_15c23e1,g_15c2df0,g_15c2e40;
extern U8 g_156aed8[],g_15c24d0[],g_1512a58[];
extern struct Unk_TextDb g_1a892c0;
extern struct Unk_NetReservations g_15c2b44;
extern Unk_ProcessHandle g_164a9c8;
extern Unk_BitStream* g_15c2e38;
extern Unk_BitStream g_15c2e00;
struct Unk_ProductConfig* sub_09b0ec0(Unk_GameIface*) __asm__("_ZN14Unk_NdGameInfo11sub_09b0ec0Ev");
bool sub_006ef60(void*,I32);
bool sub_03fb080(void*);
U32 sub_03170c0(const void*);
void sub_03c2af0(I32);
bool sub_0309890(void*,U32,U32,U32,U32,U32,U32);
void sub_0c84ff0(U32,I32);
void sub_09a1f00(void*);
void sub_09a1f10(void*);
void sub_09a1f20(void*);
bool sub_038cf20(Unk_NetReservations*,U32,const char*);
void sub_0438e00(U32);
bool sub_038b710();
void sub_03f2e20(void*);
I32 sub_0995a80(void*,const U8*);
int sub_0995990(void*);   // returns 0 (xor eax,eax)
void sub_0c7dc10();
void sub_0c823c0(void*);
namespace Unk_Flow {
template<class T> inline T& at(void* p,size_t offset)
{
    return *(T*)((U8*)p+offset);
}
template<class R,class... Args> inline R slot(void* p,U32 offset,Args... args)
{
    return Unk_NetVSlot<R(*)(void*,Args...)>(p,offset)(p,args...);
}
inline I32 frame() { return at<I32>(g_156a480,0x130); }
inline void pulse(U32 channel=22)
{
    sub_0c84ff0(channel,1);
    sub_0c84ff0(channel,0);
}
struct ThreadDesc {
    U64 stack;
    I32 priority,mask,field10;
    char name[32];
};
}
struct Unk_FlowThread { U64 data[2]; };
Unk_FlowThread CreateThread(Unk_Flow::ThreadDesc*,void*(*)(void*),void*);

extern U8 g_15c23ec,g_15c3822,g_15c2449,g_151dc18,g_15c2b39,g_15d1a18,g_15c2460;
extern U8 g_164a780[],g_1a926a8[],g_15c31a0[];
extern char g_15c3218[];
extern U32 g_15c319c,g_15c245c,g_15c2458;
extern float g_15c2480;
void sub_03bbcc0(void*,I32);
void sub_006ee60(void*,I32);
void sub_03be920();
void sub_03be9e0();
void sub_03c0e60();
struct Unk_NetPlayerData;
I32 sub_03a6a30();
void sub_0409e30();
void sub_03170e0(void*,U32);
void sub_03be490();
void sub_03bdd60(U32,bool*);
void* sub_0834f10(void*);
void* sub_0832b60(void*,U32,U32);
void sub_03c0f40();
void sub_03bf210();
void sub_037c130(U32,const void*,U32);
void sub_0317350(void*,U32);
void sub_03be5f0();
void sub_037fde0(void*);
void sub_0c0e250(void*,void*);
void sub_037ae10(void*);
void sub_0c0eb10(void*);
void sub_0c0e3f0(void*,void*);
void sub_03be780();
void sub_03a5e30(void*);
void sub_037fb70(void*);
void sub_0399b70(void*);
void sub_03b43d0(const I32*);
void sub_03b4490();
void sub_03b5b90();
void sub_03b6540(I32);
void sub_03b71c0(const I32*);
void sub_03b7f30(I32);
void sub_03b93b0(const I32*);

#include "unk/render.h"
void* sub_0c0d2f0(void*,I32);
struct Unk_TextureMap;
Unk_TextureMap* GetFriendIconTexture(const void*,bool*);
void* sub_0409f00(void*);
void sub_0c84610(U32);
void sub_0c84640(const char*,...);
void sub_0ac4b90(void*,I32,I32);
void sub_0ac4d90(void*);
void sub_09aa170(void*,void*);
extern U8 g_15c2618[],g_16477d0[],g_15c23f4,g_15c23f5,g_151c024;
extern void* g_1590218;
bool sub_0809cf0(void*);
bool sub_080ad00(void*);
void sub_0309a00(void*,U32,U32);
bool sub_0c0ea00(void*);
bool sub_0c0eae0(void*,bool);
bool sub_0c0e8f0(void*);
bool sub_0c0e9d0(void*,bool);
void sub_0317b20(void*,U32,void(*)(const I32*),void*);
void sub_0370df0(void*);
void sub_03c8190(void*);
void sub_03c10f0();
void sub_03c11e0();
void sub_03c1210();
I32 sub_0416c20(void*,I32);
I32 sub_0314900(void*,I32,I32,I32);
void sub_0c82720(Unk_FlowThread*);
bool sub_0c82090(void*);
void sub_03182f0(void*,U32,U32);
void sub_030fa70(void*,void*,I32);
extern U8 g_15c31d0[],g_15c34f8[],g_15c31f4[],g_16786d0[],g_15c2484;
namespace Unk_Matchmaking { struct Entry; struct Group; }
Unk_Matchmaking::Entry* sub_03c8410(Unk_Matchmaking::Group*,const char*);
void sub_0394d90(void*,I32);
void sub_03bbc30(U64*,I32,bool);
int sub_0995920(void*);   // returns 0 (xor eax,eax)
void sub_084bb00(void*);
bool sub_0c0e5f0(void*);
bool sub_0c0e3c0(void*,bool);
bool sub_0410770();
void sub_09a98a0(void*);
extern U32 g_15c23d0,g_15c23d4,g_15c2a98,g_15c3180[],g_15c2490[];
extern Unk_BitStream g_15c2e20;
namespace Unk_Flow {
inline void promptOnce(U32 mask,U32 id)
{
    U32 flags = at<U32>(sub_03a6f50(g_15c1f80),0x808);
    if (!(flags&mask)) {
        at<U32>(sub_03a6f50(g_15c1f80),0x808) = flags|mask;
        sub_0309890(g_158d680,id,0xc6467f2d,0,0,0,0);
    }
}
inline void startDialogThread(const char* name,void*(*worker)(void*))
{
    ThreadDesc desc = {0x10000,0x2bb,-1,0,{}};
    __builtin_strcpy(desc.name,name);
    g_15c2449 = 1;
    auto thread = CreateThread(&desc,worker,nullptr);
    sub_0c82720(&thread);
}
inline bool socialBusy()
{
    return sub_0c82090((U8*)&g_16e45e0+0x1d0);
}
inline void toggleMute(void* conn)
{
    auto* voice = slot<Unk_9a3a00*>(conn,0x60);
    voice->sub_09a3bb0(!slot<Unk_9a3a00*>(conn,0x60)->sub_09a3bf0());
}
}

extern U8 g_15c3370,g_15c2613,g_15d1a01,g_15d1a02,g_15c23f6,g_15c323c,g_15c323d;
extern char g_15c3380[];
extern I32 g_1590210,g_15d1a04,g_15d1a08,g_15d1a0c,g_15d1a10,g_15d1a14;
bool sub_0418010(void*);
bool sub_0418030(void*);
I32 sub_0418000(void*,const char*);
void sub_03e71a0();
void sub_03eab30(void*,U32);
void sub_03eace0(void*,U32);
void sub_03eac00(void*);
bool sub_0c0d570(const void*);
bool sub_0c0d950(void*);
U8* sub_0c0d520(void*);
bool sub_0c0d940(const void*);
bool sub_0399720(void*);
void sub_0394d40(void*);
bool sub_039c0e0(void*);
bool sub_03b7d60(U32);
namespace Unk_Flow {
inline void* profile() { return sub_03a6f50(g_15c1f80); }
inline void* selectedPlayer()
{
    return (U8*)g_15c1f80 + 0xf170ULL*at<U32>(g_158d680,0x2890);
}
struct alignas(16) Options {
    U8 data[80];
    explicit Options(U32 id=0) { sub_03182f0(data,0,id); }
    void add(U64 option)
    {
        I32& count = at<I32>(data,8);
        if (count<=7) {
            __builtin_memcpy(data+12+count*8,&option,8);
            ++count;
        }
    }
    void show() { sub_030fa70(g_158d680,data,1); }
};
}

extern struct Unk_TrophyMgr g_15686f0;
extern U8 g_15c2418,g_15c2448;
extern I32 g_159b680,g_15c2408;
void sub_03bdb70(U32);
void sub_03bdca0(U32);
void sub_03bdce0(U32,bool*);
void sub_03bde40(U32);
void sub_039c580(void*);
void* sub_039bbb0(void*);
bool sub_0396380(void*,I32);
void sub_039c2a0(void*);
void* sub_0309370(const void*);

#include "unk/level.h"
#include "unk/text.h"
extern U64 g_15c31c8;
extern I32 g_15d1a28;
extern U8 g_15c2610;
extern HeapArena g_1a89260;
extern Unk_FileSystem g_1743038;
U8* sub_0c0d7f0(void*,void*,U64);
void sub_031c0a0(void*,I32);
void sub_03bbfd0();
void sub_03c8da0();
void sub_0380520(void*,I32);
void sub_03e7e10(void*,I32);
void sub_037fb90(void*,I32);
void sub_03e79b0(void*,I32);
void sub_0435490(I32);
void sub_037fcb0(void*);
void sub_03e9ef0(void*);
void sub_03e98c0(void*);
void sub_0372fd0(void*);
struct Unk_0399560Story;
const Unk_0399560Story* sub_0399690(void*,int);
void sub_03b90f0();
void sub_0c823f0(U32);
extern "C" int sceNpCommerceHidePsStoreIcon();
extern "C" int sceNpCommerceShowPsStoreIcon(I32);

namespace Unk_Flow {
inline void showFriend(U8* entry,I32 limit)
{
    __builtin_memcpy(g_15c31a0,entry+1,36);
    Options menu(0xecc3219d);
    if (!sub_0c0d570(entry) && !sub_0418450(g_15dee08)) {
        if (sub_0c0d950(entry) && sub_0c0d520(entry) && !sub_0c0d520(entry)[7] &&
            (I32(g_151c030.sub_09a0910())<limit || sub_0c0d520(entry)[4]!=2) && sub_0c0d520(entry)[4]!=1)
            menu.add(0x0ace8463b1600ce3ULL);
        if (sub_0c0d940(entry))
            menu.add(0x45a9c65b4a555973ULL);
    }
    menu.add(0x3fe6f70e4040b706ULL);
    menu.show();
}
}

#define NET_FLOW_PATH "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/net/flow.cpp"
extern float g_15c23e4,g_15c23e8;
extern U8 g_16f77e0[];
void* sub_00fad40(Unk_ScriptPointer*);
Unk_ProductConfig* sub_09b0ed0(Unk_GameIface*) __asm__("_ZN14Unk_NdGameInfo11sub_09b0ed0Ev");
I32 sub_03fb380(void*);
float sub_03d0bf0(void*);
float sub_03cb4f0(void*);
void sub_09ab0a0(void*);
void sub_0c84a70(const char*,...);
extern "C" int snprintf(char*,size_t,const char*,...);
extern "C" size_t strlcat(char*,const char*,size_t);
extern "C" char* strtok_r(char*,const char*,char**);
extern "C" int puts(const char*);
namespace Unk_Flow {
inline float seconds()
{
    U64 ticks = __builtin_ia32_rdtsc()-g_1b76778;
    U64 freq = g_153d958;
    return float(ticks/freq)+float(ticks%freq)/float(freq);
}
struct Endpoint {
    const char* host;
    U32 port;
};
inline Endpoint& service(size_t offset)
{
    void* def = sub_00fad40(&g_15247e8);
    return *at<Endpoint*>(at<void*>(def,offset),8);
}
struct MatchCounters {
    float time;
    I32 f,h,a,c,p,r,j,d,s,n,e;
};
}

I32 sub_09aa420(void*,void*,U32,Unk_NetAddress*);
I32 sub_09a9f10(void*,const void*,U32,const Unk_NetAddress*,U32);
void sub_09a9d60(void*);
void sub_09ac500(void*,const void*,size_t,void*,U32*);
void sub_09ac3f0(void*,const void*,size_t,void*,U32*);
extern "C" void qsort(void*,size_t,size_t,I32(*)(const void*,const void*));
namespace Unk_Flow {
struct ClockSample {
    U64 pad;
    I32 delay,offset;
};
inline Unk_NetEventConnection* events(void* p)
{
    return slot<Unk_NetEventConnection*>(p,0x58);
}
inline Unk_9a3a00* voice(void* p) { return slot<Unk_9a3a00*>(p,0x60); }
inline void silenceIfNeeded(void* p)
{
    if (g_15dee08[0x4ac] && voice(p)->field_00!=0)
        voice(p)->sub_09a3c00(0);
}
inline I32 sendPacket(U8* data,U32 size,const Unk_NetAddress* dest)
{
    return sub_09a9f10(g_15c2618,data,size,dest,0);
}
}
extern Unk_Flow::ClockSample g_15c2ab0[];

extern U8 g_15c2a91,g_15c2a92;
extern float g_15c2a94,g_151dc14,g_15c23f0;
extern Unk_NetUpdateHandler* g_1598288[];
extern I64 g_15982d8;
void sub_0a74b70(void*,U32*,I32);
void sub_03e9390(void*);
void sub_03a6da0(Unk_NetPlayerData*);
void sub_037ae60(Unk_NetSession*);
void sub_0411eb0(void*);
void sub_03fe0e0(void*);
void sub_037fe20(void*);
void sub_03c1a00();
void sub_03eb630(void*);
void sub_03bda30(void*);
void sub_03d8a70();
void sub_09aa790(void*);
void sub_09aa920(void*);
void sub_03b1de0();
void sub_031e340(char*,I32,I32);
extern "C" int sprintf(char*,const char*,...);

#include "unk/ndlib-io.h"
#include "unk/net-menu-host.h"
extern U8 g_1565b20,g_15c3390,g_15c3391,g_15c3392,g_15c2b38,g_15eed78[];
extern U32 g_1518510[],g_15195d4,g_15195d8;
extern I32 g_15c24b0;
extern U8 *g_15c2df8,*g_15c2e18;
const void* LookupPointer(U32);
const void* LookupPointerOrDefault(U32,const void*);
const void* LookupPointerInModule(U32,U32);
void ProcessModuleArray(const void*,bool);
bool sub_078dba0(const char*);
bool sub_078dcf0(const char*);
void sub_0036060(void*);
void sub_0034290(void*);
bool sub_03b4770(U8,bool);
void sub_03a6060(Unk_NetPlayerData*,bool);
void sub_03e7390(void*);
void sub_03a4450();
U32 sub_0c6f800();
void sub_0411e10(void*);
void sub_0411430(void*);
void* sub_03ba350(void*);
extern "C" int sceNetCtlGetNatInfo(void*);
void sub_0809d40(void*);
void sub_03a5de0(Unk_NetPlayerData*);
void sub_0411de0(void*);
void sub_037f160(void*);
I32 sub_04169e0(void*);
void sub_03c9a40(void*);
void sub_037ad90(void*);
void sub_0c7cfe0(const char*,U32,const char*);
void sub_0c7e290(const Unk_AllocContext*);
void sub_09a9d10(void*);
void sub_0c0c320(void*);
void sub_0310640(void*);
void sub_0022c70(void*,I32);
void sub_00228c0(I32);
void sub_07948b0(Unk_LoadRegistry*,U32,I32);
void sub_03e9f10(void*);
void sub_0372ee0(void*);
void sub_0be0370(I32);
void sub_0be01c0();
void sub_03ec790(void*);
void sub_0411570(void*);
void sub_04f6a50(void*);
void sub_0bbddb0(bool);
bool sub_0bc0080();
namespace Unk_Flow {
inline void applyConfig(U32 offset)
{
    auto* config = (void*)LookupPointerOrDefault(0xfe014fd2,nullptr);
    if (!config)
        return;
    auto* items = at<U8*>(config,0);
    for (I32 i=0; i<at<I32>(config,8); ++i)
        at<U32>(items,48*i) = at<U32>(items,48*i+offset);
}
inline void pump()
{
    sceNpCheckCallback();
    sub_0c823f0(1);
}
inline void deallocContext()
{
    sub_0c7cfe0("",0,"");
    Unk_AllocContext context = {20};
    sub_0c7e290(&context);
}
inline void reportOffline(U32 message,U32 action=0xe1e040aa)
{
    sub_0309890(g_158d680,message,0xc6467f2d,0,0,0,action);
}
}

void sub_03d9990(U32);
void sub_0411ed0(void*);
void sub_039e340();
void sub_03bed90();


#include "unk/ndlib-gui.h"
extern U8 g_1598150,g_15dd210[];
const char* sub_0c83020(Unk_NetAddress*);
bool sub_0314600(void*);
void sub_0400700(void*);
void sub_0400af0(void*,Unk_WindowContext*);
const void* sub_0383e70(Unk_NetPlayerTracker*);
void* sub_079f6c0(const Unk_LevelMgr*,StringId32);
void sub_079e6f0(void*);

namespace Unk_Flow {
using MenuHandler = void(*)(void*);
}
void sub_0317ea0(void*,U32,Unk_Flow::MenuHandler,U32);
void sub_0317f40(void*,U32,Unk_Flow::MenuHandler,U32);
void sub_0416150(const struct Unk_LobbyDialogResult*);
void sub_0416170(struct Unk_LobbyDialogResult*);
void sub_03c8060(void*);
void sub_03c8290(void*);
extern U8 g_15c3828[];
void sub_03c9030(void*);
void sub_0394ce0(void*);
void sub_0418180();

I32 sub_0416b30(void*);
void sub_03d7510(U32,bool,I32,I32);
float sub_0c6f700();
bool sub_03f6e60(void*);
void sub_03f3790(void*,I32);
extern U8 g_1598079;
void sub_03a4460(const char*,U64 (*)(I32),I32);
extern float g_15c2dec;
void sub_03d7450(U32);
namespace Unk_Flow {
inline bool disconnected(Unk_NetSessionMember* member)
{
    if (!member || g_151c030.sub_09a0490(at<U32>(member,0xe8)))
        return false;
    auto* conn = slot<void*>(g_1524840,0x48,member->field_f0);
    return !conn || slot<bool>(conn,0x38) || events(conn)->sub_09973e0(20);
}
}

#include "unk/hash.h"
#include "unk/state-script.h"
#include "unk/corelib-memory.h"
extern U8 g_16f12f8[];
extern char g_15c2510[],g_15c2590[];
void sub_0022be0(void*,I32);
struct Unk_DMenu;
void sub_04013f0(Unk_DMenu*);
void* sub_0a5c960(const void*,U32);
void sub_03ebdc0(void*);
void sub_037fdd0(void*);
void sub_04f69d0(void*);
void sub_0c823e0(U32);
void sub_0402c00(void*);
void sub_0c0bfa0(void*,I32,I32,Unk_NetSession*);
void sub_037ad40(Unk_NetSession*);
I32 sub_09a9b10(void*,U16,I32);
I32 sub_09a9910(void*,U16);
void sub_0794ab0(Unk_LoadRegistry*,const char*,I32);
I32 sub_03bbc10(U64*);
I32 sub_0400290(U32*);
const char* sub_09a2f60(void*,U32);
void sub_03c9080(U8*);
bool sub_03a6a40(Unk_NetPlayerData*);
I32 sub_04165e0(void*);
I32 sub_0104b20(I32,I32);
bool sub_0056a20(void*,U32);
I32 sub_037d3c0(const char*,const char*,const char*,void*);
void sub_03e8590(void*);
extern "C" int rand();
extern "C" int printf(const char*,...);
extern "C" unsigned long _Stoul(const char*,char**,int);
namespace Unk_Flow {
inline U32 animChecksum()
{
    U32 hash = 0x811c9dc5;
    for (U32 i=0; i<8; ++i) {
        for (U32 j=0; j<3; ++j) {
            void* art = GetAnimArtGroup(j,i);
            if (!art)
                continue;
            auto* table = at<void*>(at<void*>(art,0x30),0x10);
            for (U32 k=0; k<at<U32>(table,0); ++k) {
                auto* item = (U8*)sub_0a5c960(table,k);
                if (StringToStringId(at<const char*>(item,8),true)!=0x6d1fbc6e)
                    continue;
                hash = sub_0c685b0(at<const char*>(item,0),hash);
                hash = sub_0c68580(item+0x40,4,hash);
                hash = sub_0c68580(at<U8*>(item,0x28)+0x22,2,hash);
            }
        }
    }
    if (at<U8>(g_156a488,0x34c5))
        hash = sub_0c685b0("AutoMatchmaking",hash);
    return hash;
}
inline void setConfig(U32 id)
{
    Unk_ScriptPointer temp = {nullptr,-1,id,nullptr};
    sub_002e8f0(&temp);
    g_15247e8 = temp;
}
inline U32 configureService(U8* ticket)
{
    auto* info = g_15dee08;
    if (at<U8>(g_156a488,0x2e3d)) {
        U32 error;
        if (!slot<bool>(g_1524870,0x40,&error)) {
            bool allowed = (at<U8>(sub_09b0ec0(g_1524a70.field_00),0x1cc)&8) && !error && sub_03b42a0();
            if (!allowed) {
                if (!error)
                    return 0x304cd9aa;
                U32 bit = error+0x7faafffa;
                if (bit<=10 && ((1u<<bit)&0x53))
                    return 0x61a3662e;
                if (bit<=10 && ((1u<<bit)&0x780))
                    return 0x7c04a885;
                return bit==5 ? 0x817e4e50 : 0x88a082af;
            }
        }
    }
    if (slot<I32>(g_1524870,0x60,ticket)<0)
        return 0x23961ac3;
    slot<void>(g_1524870,0x20);
    __builtin_memcpy(info+0x68,ticket,0x88);
    if (info[0x4e1])
        sub_0c823e0(300);

    bool beta = slot<bool>(g_156a488,0x20);
    U32 variant = at<U32>(info,0x4a0);
    auto* label = (char*)g_15c24d0;
    if (beta)
        __builtin_strcpy(label,variant<=7 ? "u3.beta.dev" : "u3.beta.prod");
    else
        __builtin_strcpy(label,variant<=7 ? "t1ps4.final.dev" : "t1ps4.final.prod");
    __builtin_strcpy(at<char*>(g_1512a58,0)+0x218,label);
    if (slot<bool>(g_156a488,0x20))
        __builtin_strcpy(g_15c2510,"http://d2i3taxxse9z6x.cloudfront.net");
    else
        sprintf(g_15c2510,"http://%s.naughtydog.com",label);
    __builtin_strcpy((char*)info+0x398,g_15c2510);
    pulse();
    sprintf(g_15c2510,"http://%s.s3.amazonaws.com",label);
    __builtin_strcpy((char*)info+0x298,g_15c2510);
    pulse();

    const char* file = slot<bool>(g_156a488,0x20) ? "net10-beta.bin" : "net10.bin";
    if (g_151f734[0xf4] || (at<U8>(g_156a488,0x2e3d) && !info[0x30] && !sub_0056a20(g_156a488,0x2000))) {
        sub_0bbe3d0(0x4240ef2e,false);
        while (sub_0bbe9d0(0x4240ef2e))
            sub_0c823f0(1);
        if (sub_037d3c0(at<char*>(g_1512a58,0)+0x298,".",file,nullptr)<0)
            return 0x532bb304;
        char path[256];
        sprintf(path,"%s/%s",sub_0809680(&g_1647420),file);
        if (sub_037d270(path)<0)
            return 0x532bb304;
    }
    sub_0418850(info);
    sub_03e8590(g_15d38c0);
    setConfig(at<U32>(info,0x4a0)<8 ? 0x9bd038ac : 0x1d38f2f9);
    at<U32>(info,0x158) = at<U32>(sub_00fad40(&g_15247e8),0x4c);
    info[0x4c4] = 1;
    Unk_9a7fb0 socket;
    auto& endpoint = service(0xe8);
    bool ok = false;
    if (!socket.sub_09a8900(endpoint.host,endpoint.port,"ticket-server")) {
        U32 size = __builtin_strlen((char*)ticket);
        ticket[0] = U8(size>>8);
        ticket[1] = U8(size);
        if (socket.sub_09a8f60(ticket,size+2)==I32(size+2)) {
            U8 response[16];
            ok = socket.sub_09a8fb0(response)>=0;
        }
    }
    socket.sub_09a82f0();
    if (!ok)
        return 0x73610ca9;
    U32 lang = at<U32>(&g_1a89630,0x6ac);
    sprintf(g_15c2590,"%s/languages/%s",g_15c2510,at<const char*>(&g_1a89630,0x38+64*lang));
    __builtin_strcpy(at<char*>(g_1512a58,0)+0x318,g_15c2590);
    return 0;
}
inline void initAnalytics(const char* user)
{
    Unk_9a7fb0 socket;
    const char* host = "www.google-analytics.com";
    if (socket.sub_09a8460(host,80,false,false))
        return;
    char query[256] = {},request[256] = {};
    U32 stamp = U32(sub_09a27e0(0));
    U32 hash = StringToStringId(user,true);
    I32 nonce = sub_0104b20(0,0x7fffffff);
    auto* sku = (const char*)sub_09b0ed0((Unk_GameIface*)g_156a488);
    sprintf(query,"utmwv=5.2.5&utmac=UA-27465290-1&utmn=%i&utmp=%s&utmipc=%s&utmcc=__utma=1.%d.%d.%d.%d.%i;+",
            nonce,"netinit",sku,hash,stamp,stamp,stamp,at<I32>(profile(),0x1be4));
    sprintf(request,"GET /__utm.gif?%s HTTP/1.0\r\nHost: %s\r\nConnection: close\r\n\r\n\r\n",query,host);
    socket.sub_09a8640(request,__builtin_strlen(request),true);
    socket.sub_09a82f0();
}
inline void fetchReport(const char* user)
{
    Unk_9a7fb0 socket;
    auto& endpoint = service(0xe0);
    if (socket.sub_09a8900(endpoint.host,endpoint.port,"report-server"))
        return;
    auto* reasons = (void*)LookupPointer(0xffac56f2);
    char text[257];
    sprintf(text,"is-banned %s\n",user);
    socket.sub_09a8f60(text,__builtin_strlen(text));
    I32 size = socket.sub_09a8fb0(text);
    if (size>0) {
        text[size] = 0;
        sub_0c84610(6);
        sub_0c84a70("ban response: '%s'\n",text);
        char* next;
        if (text[0]=='+') {
            if (char* number = strtok_r(text+1," \n",&next)) {
                U32 value = U32(_Stoul(number,nullptr,10));
                if (char* reason = strtok_r(nullptr," \n",&next)) {
                    for (I32 i=0; i<at<I32>(reasons,0); ++i) {
                        auto* name = at<const char*>(at<void*>(reasons,8),16*i+8);
                        if (!__builtin_strcmp(name,reason)) {
                            at<I32>(g_15dee08,0x4d4) = i;
                            at<U32>(g_15dee08,0x4d8) = value;
                        }
                    }
                }
            }
        }
    }
    socket.sub_09a82f0();
}
}
