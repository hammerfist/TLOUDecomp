// Reconstruction of TU 3 (0xb700..0xdf05, 22 functions).
// Original path (string in the image):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/common/common-game-init.cpp
#include "unk/startup.h"

// @func 0x0000db90
// Name evidence: main prints 'GameInit() failed to initialize!' when this
// function returns > 0 (fourth step).  The name does not occur inside the
// function itself.
int GameInit(void)
{
    int32_t result;                 // [rsp+0x110]; written only by the jobs below

    // Runs sub_000bf00(&result) through the job system and (INFERRED) waits
    // for it: 'result' is read immediately afterwards.
    sub_0c6af50(&sub_000bf00, &result, 1, "", 0, "");
    if (result != 0)
        return result;

    sub_0790e80();

    Unk_JobHandle *handle1 = 0;     // [rsp+0xb8]
    Unk_JobDesc    desc1;           // [rsp+0xc0]
    desc1.field_00 = &sub_000db10;
    desc1.field_08 = (uint64_t)&result;
    desc1.field_10[0] = 0;
    desc1.field_10[1] = 0;
    desc1.field_10[2] = 0;
    desc1.field_10[3] = 0;
    desc1.field_10[4] = 0;
    desc1.field_38 = 0x10;
    g_17aaa20 = 1;
    sub_0c6ad30(&desc1, 1, &handle1, "", 0, "", 3, 0x3f);

    Unk_JobHandle *handle2 = 0;     // [rsp+0x38]
    Unk_JobDesc    desc2;           // [rsp+0x40]
    desc2.field_00 = &sub_000c880;
    desc2.field_08 = (uint64_t)&result;
    desc2.field_10[0] = 0;
    desc2.field_10[1] = 0;
    desc2.field_10[2] = 0;
    desc2.field_10[3] = 0;
    desc2.field_10[4] = 0;
    desc2.field_38 = 0x50;
    sub_0c6ad30(&desc2, 1, &handle2, "", 0, "", 3, 0x3f);

    sub_0c6b090(handle1, 0, 0);
    sub_0c6b090(handle2, 0, 0);

    sub_0a86c60(&g_177f750);
    sub_069f840(sub_0b3a610());
    sub_09b1f40(sub_09b1a60(0));

    g_17aaa20 = 0;
    g_17aaa21 = 1;
    g_156a488->field_2e9b = 1;
    g_1524a70.field_e0 = (void *)&sub_0002a80;
    return result;
}

// @func 0x0000ddb0
// Returns constant true ('mov al, 1; ret').  315 other functions share this
// code hash; original name UNRESOLVED.
bool sub_000ddb0(void)
{
    return true;
}

#include "unk/game-ai.h"
#include "unk/game-player.h"
#include "unk/level.h"
#include "unk/ndlib-io.h"
#include "unk/job.h"
#include <stdio.h>
Unk_TaskNode* sub_0835010(void*,StringId32);
extern void* g_1a7bc10[];
struct Unk_Font;
void sub_0ba5500(void*);
U32 sub_0ba56b0(Unk_Font*,const char*,bool);
void sub_0831420(Unk_TaskNode*);
void sub_0836c10(Unk_TaskNode*);
void sub_0c84610(U32);
void sub_0c84a70(const char*,...);
extern Unk_156a488_target* g_156a488;
extern "C" int sceSystemServiceHideSplashScreen();
bool sub_0a31b00(Unk_DMenuItem*,int);

// @func 0x0000b700
void sub_000b700() { if(g_1524a60) g_1524a60=false; }

// @func 0x0000b710
// The string goes to printf in rsi untouched, so it is the second argument; rdi is
// never read.  INFERRED: a callback with an unused first parameter (no callers or
// references are known).
void sub_000b710(void*, const char* disc) { printf("new disc %s\n",disc); }

// @func 0x0000b720
void sub_000b720() {
    auto load=[](unsigned i,const char* name) {
        if(!g_1a7bc10[i]) {
            Unk_AllocContext c={19};
            PushAllocator(&c,"",0,"");
            auto font=::operator new(0x30);
            sub_0ba5500(font);
            g_1a7bc10[i]=font;
            PopAllocator();
        }
        sub_0ba56b0((Unk_Font*)g_1a7bc10[i],name,false);
    };
    load(0,"test2.fnt");
    load(1,"game3.fnt");
    load(2,"symbol3.fnt");
    load(3,"japanese.fnt");
    load(6,"russian.fnt");
}

// @func 0x0000b8f0
void sub_000b8f0(int argc,const char** argv) {
    if(argc<2) return;
    auto task=sub_0835010(g_164a780,StringToStringId(argv[1],true));
    if(task) {
        sub_0836c10(task);
        sub_0831420(task);
    } else {
        sub_0c84610(6);
        sub_0c84a70("Couldn't find task node named '%s'!\n",argv[1]);
    }
}

// @func 0x0000b960
I32 sub_000b960() {return *(I32*)((U8*)g_156a480+0xa0);}

// @func 0x0000b980
I32 sub_000b980() {return *(I32*)((U8*)g_156a480+0x130);}

// @func 0x0000b9a0
int sub_000b9a0() {return sceSystemServiceHideSplashScreen();}

// @func 0x0000b9b0
Unk_DMenu* sub_000b9b0() {
    auto menu=(Unk_DMenu*)::operator new(0xb0);
    sub_0a2d900(menu,"Demo",0,0);
    auto toggle=[&](const char* label,U64 mask) {
        auto it=(Unk_DMenuItem*)::operator new(0xa0);
        sub_0a29930(it,label,sub_0a31b00,(U64)g_156a488+0x351c,mask);
        sub_0a2dcc0(menu,it);
    };
    toggle("Toggle E3 judges mode",4);
    toggle("Toggle E3 Fallon mode",32);
    return menu;
}
bool sub_003fea0(EntitySpawner*);
bool sub_003fcb0(EntitySpawner*);
bool sub_003ff30(EntitySpawner*);
bool sub_0069250(void*,U32);
void* sub_045a160(U32);
extern U8* g_156abe0;
template<class R,class... Args> static R invoke3(void* obj,int off,Args... args) {
    auto vt=*(void***)obj;
    return ((R(*)(void*,Args...))vt[off/8])(obj,args...);
}
static U32 kind3(EntitySpawner* p) { return *(U32*)((U8*)p+0x40); }
static const Unk_EntityDbTable* db3(EntitySpawner* p) { return *(const Unk_EntityDbTable**)((U8*)p+0x68); }
static U32 id3(const Unk_EntityDbTable* t,U32 key) {
    U32 def=0;
    auto v=sub_079ea80(t,key);
    return v?sub_079eba0(v,&def):0;
}
static const char* pickup3(EntitySpawner* s) {
    if(kind3(s)!=0x67a82b28) return nullptr;
    if(invoke3<bool>(g_1524a70.field_00,0x30)) return "TDEMO";
    const char* def=nullptr;
    auto v=sub_079ea80(db3(s),0xb45c9beb);
    auto id=StringToStringId(v?sub_079ebd0(v,&def):nullptr,true);
    if(!id) return "TNREC";
    return sub_0069250(g_156abe0,id)?"TPKUP":nullptr;
}
static bool recipeBlocked3(EntitySpawner* s) {
    auto id=id3(db3(s),0xa8866a1f);
    if(!id) return false;
    auto data=(U32*)sub_045a160(id);
    if(!data) return false;
    auto player=(U8*)GetPlayer(0);
    if(!player) return true;
    auto mgr=*(void**)(player+0x11c0);
    return !mgr || invoke3<bool>(mgr,0x180,*data);
}

// @func 0x0000ba70
const char* sub_000ba70(EntitySpawner* s) {
    auto reason=pickup3(s);
    if(!sub_003fea0(s)) reason="DIFFI";
    if(!sub_003fcb0(s)) reason="LWHLT";
    if(!sub_003ff30(s)) reason="MNATT";
    return recipeBlocked3(s)?"RECIP":reason;
}

// @func 0x0000bbf0
bool sub_000bbf0(EntitySpawner* s) {
    return sub_003fea0(s) && sub_003fcb0(s) && sub_003ff30(s) && !recipeBlocked3(s) && !pickup3(s);
}

// @func 0x0000bd40
bool sub_000bd40(EntitySpawner* s,U32 mask) {
    return !(mask&8) || kind3(s)!=0x67a82b28;
}
struct Unk_608f70;
extern Unk_608f70 g_15f9018;
extern U8 g_15d5d40[];
bool sub_03f6440(void*,EntitySpawner*);
void sub_0092a00(EntitySpawner*,U32);
void sub_04ccc00(EntitySpawner*);
void sub_0608fb0(Unk_608f70*,const U8*);
void sub_0609350(Unk_608f70*,U8*);
void sub_0811ca0(const void*);
void LogoutSpawner(Unk_NpcManager*,EntitySpawner*);

// @func 0x0000bd60
void sub_000bd60(EntitySpawner* s) {
    auto db=db3(s);
    if(g_1524a70.field_10[0x32] && !sub_03f6440(g_15d5d40,s)) ((U8*)s)[0x50]|=2;
    if(auto type=id3(db,0x7dbc3381)) sub_0092a00(s,type);
    if(id3(db,0x52e9b07c)) sub_04ccc00(s);
    I32 def=0;
    auto val=sub_079ea80(db,0x2530d471);
    if(val && sub_079eb40(val,&def)) sub_0608fb0(&g_15f9018,(U8*)s);
}

// @func 0x0000be40
void sub_000be40(EntitySpawner* s) {
    sub_0811ca0(s);
    Unk_NpcManagerAccessB access;
    LogoutSpawner(access.m_pMgr,s);
}

// @func 0x0000bec0
void sub_000bec0(U8* level) {
    g_15df3f0.UnregisterOwner(level);
    sub_0609350(&g_15f9018,level);
}

// @func 0x0000bef0
void sub_000bef0() {} // bare ret
struct Unk_GfxDevice;
extern U8 g_178c798[],g_1a75f30[];
void WaitForBinAvailability();
void WaitForDataAvailability();
void sub_0a985e0(void*);
void sub_0a985a0(void*,Unk_GfxDevice*);
void* sub_0b3a610();
bool sub_0b86960(U8*,Unk_GfxDevice*);

// @func 0x0000db10
void sub_000db10(uint64_t result) {
    Unk_AllocContext c={54};
    PushAllocator(&c,"",0,"");
    WaitForBinAvailability();
    sub_0a985e0(g_178c798);
    sub_0a985a0(g_178c798,(Unk_GfxDevice*)sub_0b3a610());
    WaitForDataAvailability();
    sub_0b86960(g_1a75f30,(Unk_GfxDevice*)sub_0b3a610());
    *(I32*)result=0;
    PopAllocator();
}
void sub_09b32e0();
void sub_0b04730(void*);
void sub_0bc1500();
void sub_0a5a410(Unk_FileSystem*);
using Arm725=struct Unk_1622210;
I32 sub_070bab0(Arm725*);
void sub_07a5e00();
extern U8 g_1820740[];
extern Arm725 g_1622210;


// @func 0x0000dd60
void sub_000dd60() {
    sub_09b32e0();
    sub_0b04730(g_1820740);
    invoke3<void>(g_1520720,8);
    sub_0bc1500();
    sub_0a5a410(&g_1743038);
    sub_070bab0(&g_1622210);
    sub_07a5e00();
}
struct Observer3 { void** vt; U64 data[2]; };
extern Observer3 g_1565aa0,g_1565ac0,g_1565ad8,g_1565af0,g_1565b08;
extern void *vt_149b2c8[],*vt_149b5d8[],*vt_149b670[],*vt_149b690[],*vt_149b5b8[];
extern U32 g_1565a28[4];
extern U8 g_1565a38,g_1565a39;
extern Unk_JobNameRecord g_1565a40,g_1565a58,g_1565a70;
void sub_0002570(Unk_JobNameRecord*,const char*,void(*)(U64));

// @func 0x0000ddc0
void sub_000ddc0() {
    g_1565a28[0]=0;
    g_1565a28[1]=150;
    g_1565a28[2]=g_1565a28[3]=300;
    g_1565aa0={vt_149b2c8+2,{}};
    g_1565ac0={vt_149b5d8+2,{}};
    g_1565ad8={vt_149b670+2,{}};
    g_1565af0={vt_149b690+2,{}};
    g_1565b08={vt_149b5b8+2,{}};
    sub_09ada40(&g_1565a38,"reloadfont",sub_000b720,nullptr,true);
    sub_09ada40(&g_1565a39,"task",(Unk_CmdHandler)sub_000b8f0,nullptr,true);
    sub_0002570(&g_1565a40,"GameSystemInitInternal",sub_000bf00);
    sub_0002570(&g_1565a58,"GameInitInternal",sub_000c880);
    sub_0002570(&g_1565a70,"PostShaderLoading",sub_000db10);
}
#include <string.h>
#include "unk/assert.h"
extern "C" {
int sceKernelStat(const char*,void*);
int sceKernelOpen(const char*,int,int);
I64 sceKernelRead(int,void*,U64);
int sceKernelClose(int);
int sceSystemServiceParamGetInt(int,int*);
int sceRemoteplayInitialize(void*,size_t);
int sceAppContentInitialize(void*,void*);
int sceAppContentAppParamGetInt(int,int*);
}
extern U8 g_15ff120[],g_15ffd10[],g_1566198[],g_158d680[],g_158aff8[];
extern U8 g_151f734[],g_151dc30[],g_15d1278[],g_1520050[],g_181a770[];
extern U8 g_1555f03,g_1555f02,g_1715200;
extern U8 interactable3[] __asm__("g_15198f8");
extern U8 settings3[] __asm__("g_1525030");

void sub_0061d60();
void Initialize(const Unk_1524a70*);
void sub_09e0940(U8*);
void sub_0c03cd0();
struct Unk_SaveDataInterface;
void sub_0809010(Unk_SaveDataInterface*,U32,U32);
extern void* vt_14d65c8[];
extern void (*g_1700570)(void*,U32);
void sub_0839740(void*,U32);
void sub_0009a00(U32);
void sub_09b1900();
void sub_0be8640();
void sub_09033a0();
void sub_06e2e60();
void sub_09b5cb0();
void sub_09d7090();
void sub_09d70b0(struct Unk_AnimTableListener*);
void sub_09cb260();
void sub_09cb280(struct Unk_MeshTableListener*);
void sub_09d1280();
void sub_09d12b0();
void sub_09d12d0(struct Unk_SkelTableListener*);
void sub_09f4150();
void sub_09f4170(struct Unk_MeshAoTableListener*);
void sub_0aff260();
void sub_075cd40();
void sub_09b8ce0();
void sub_0806070();
void sub_0be4470(U32,U32,U32,U32,U32);
struct HeapArena;
struct Unk_TextDb;
extern HeapArena g_1a89330;
extern Unk_TextDb g_1a89460,g_1a89390,g_1a893f8;
void sub_0be43f0(HeapArena*,size_t);
void sub_0be44a0(Unk_TextDb*,void*,U8*,HeapArena*);
void InitPlatform();
void sub_0ab0680(struct Unk_179f820*);
extern Unk_179f820 g_179f820;
void sub_037eee0(void*);
extern U8 g_1598730[];
void sub_0289bf0(struct Unk_ViewList*);
extern Unk_ViewList g_1588bd0;
void sub_09b0150();
void code3(void*,const char*) __asm__("_ZN14Unk_NdGameInfo11sub_09b0e80EPKc");
U8* product3(void*) __asm__("_ZN14Unk_NdGameInfo11sub_09b0ec0Ev");
void sub_0bcc9b0();
void sub_07a5190(const struct Unk_DataLoadingConfig*);
void sub_0790030();
void sub_0a511a0(Unk_PackageMgr*,struct Unk_PackageMgrListener*);
bool sub_09b32f0();
static U8* game3() { return (U8*)g_156a488; }
static void configure3() {
    Unk_1524a70 cfg;
    auto put=[&](size_t off,const void* p){memcpy((U8*)&cfg+off,&p,8);};
    put(0,game3());
    put(8,g_158bf10);
    put(0x10,g_15dee08);
    put(0x18,g_156a480);
    put(0x20,&g_1568970);
    put(0x28,&g_1743038);
    put(0x30,&g_1525260);
    put(0x38,&g_1754d68);
    put(0x58,nullptr);
    put(0x60,g_15ff120);
    put(0x68,g_15ff120+0x5f0);
    put(0x78,g_15ffd10);
    put(0x80,g_15ffd10);
    put(0x88,g_15ffd10+0x1d0);
    put(0x90,g_1566198);
    put(0x98,g_158d680);
    put(0xa0,interactable3);
    put(0xa8,g_158aff8);
    const U32 limits[]={50,24,32,14,14,0x5acd,0x2bb180};
    memcpy((U8*)&cfg+0xb0,limits,sizeof(limits));
    put(0xd0,"t1ps4");
    *((U8*)&cfg+0xd8)=1;
    auto net=(void**)g_15dee08;
    net[1]=g_151f734;
    net[2]=g_15d5d40;
    net[3]=g_151dc30;
    net[4]=g_15d1278;
    net[5]=g_1520050;
    Initialize(&cfg);
}
static void disc3() {
    U8* g=game3();
    g[0x2e9c]=g[0x2e9d]=1;
    alignas(16) U8 stat[120]={};
    g[0x2e3c]=(!g[0x2e3d] || g[0x2e3e]) && sceKernelStat("/host/Z:/",stat)==0;
    if(!g[0x2e3d] || g[0x2e3e]) {
        memset(stat,0,sizeof(stat));
        sceKernelStat("/app0/sce_sys/param.sfo",stat);
        sceKernelStat("/app0/sce_sys/trophy/trophy00.trp",stat);
    }
    auto name=(char*)g+0x2ef0;
    if(!g[0x2e3d] || *name) return;
    memset(name,0,64);
    int fd=sceKernelOpen("/app0/discname.txt",0,0);
    if(fd>=0) {
        sceKernelRead(fd,name,63);
        sceKernelClose(fd);
    }
    if(!*name) return;
    for(int i=0;i<64;i++) if(!name[i] || name[i]=='\r' || name[i]=='\n') {name[i]=0;break;}
    *(U32*)(g+0x2eec)=*name?StringToStringId(name,true):0;
}
static void productInfo3() {
    auto g=game3();
    alignas(16) U8 param[32]={},boot[40]={};
    int id=0;
    int err=sceAppContentInitialize(param,boot);
    const char* path="c:/perforce/discbot02/t1ps4final-1.11/shared/src/common/common-game-init.cpp";
    RECON_ASSERT(!err,"ret == SCE_OK",path,"GameSystemInitInternal",0x58b);
    if(!err) {
        err=sceAppContentAppParamGetInt(1,&id);
        RECON_ASSERT(!err,"ret == SCE_OK",path,"GameSystemInitInternal",0x58f);
    }
    if(!err && !g[0x34b0] && id) {
        char code[32]={};
        snprintf(code,31,"CUSA%05d",id);
        printf("titleId : [%s]\n",code);
        code3(g,code);
    } else {
        *(U32*)(g+0x34e0)=9;
        code3(g,g[0x34b0]?(char*)g+0x34b0:"CUSA00552");
        snprintf((char*)g+0x3324,128,"The Last of Us%c%c%c Remastered",0xe2,0x84,0xa2);
        g[0x33a3]=0;
    }
    g[0x31d0]=(*(U32*)(product3(g)+0x1b4)|4)==4;
}

// @func 0x0000bf00
void sub_000bf00(uint64_t result) {
    Unk_AllocContext c={5};
    PushAllocator(&c,"",0,"");
    g_1a89ce8.StartUp();
    sub_0061d60();
    configure3();
    ((U8*)&g_1769bb0)[13]=0;
    sub_09e0940(g_1524d10);
    disc3();
    auto r=g_181a770;
    *(U32*)(r+0x7b8)=1;
    r[0xd7]=r[0x6ea]=0;
    r[0x7cd]=r[0x6eb]=r[0x6ec]=r[0x3b0]=1;
    if(g_1555f03) sub_0c03cd0();
    static void** saveVtable=vt_14d65c8+2;
    sub_0809010((Unk_SaveDataInterface*)&saveVtable,8,2);
    g_1700570=sub_0839740;
    sub_0009a00(sub_0c7d010(3));
    sub_09b1900();
    sub_0be8640();
    sub_09033a0();
    sub_06e2e60();
    sub_09b5cb0();
    sub_09d7090();
    sub_09d70b0((Unk_AnimTableListener*)&g_1565aa0);
    sub_09cb260();
    sub_09cb280((Unk_MeshTableListener*)&g_1565ac0);
    sub_09d1280();
    sub_09d12b0();
    sub_09d12d0((Unk_SkelTableListener*)&g_1565ad8);
    sub_09f4150();
    sub_09f4170((Unk_MeshAoTableListener*)&g_1565b08);
    sub_0aff260();
    sub_075cd40();
    sub_09b8ce0();
    sub_0806070();
    sub_0be4470(0x669b8ea8,0x5879aefb,0x9d59ec8a,0x38e8ba93,0x20ae4825);
    PushAllocator(&c,"",0,"");
    sub_0be43f0(&g_1a89330,sub_0c7d010(116));
    PopAllocator();
    sub_0be44a0(&g_1a89460,&g_1743038,game3(),&g_1a89330);
    sub_0be44a0(&g_1a89390,&g_1743038,game3(),&g_1a89330);
    sub_0be44a0(&g_1a893f8,&g_1743038,game3(),&g_1a89330);
    g_1715200=r[0x6e6]=0;
    *(float*)(r+0x24)=2.5f;
    const int enabled[]={0x20f,0x210,0x213,0x214,0x215,0x20e,0x218,0x170,0x194,0x195,0x212,0x20d,0x21c};
    for(int off:enabled) r[off]=1;
    r[0x219]=r[0x21a]=r[0x21b]=r[0x42f]=r[0x216]=settings3[0x25]=0;
    InitPlatform();
    sub_0ab0680(&g_179f820);
    sub_037eee0(g_1598730);
    if(!game3()[0x2e3d]) {
        sub_0289bf0(&g_1588bd0);
        sub_09b0150();
    }
    sceSystemServiceParamGetInt(1,(int*)(game3()+0x2ed0));
    sceSystemServiceParamGetInt(2,(int*)(game3()+0x3404));
    sceSystemServiceParamGetInt(3,(int*)(game3()+0x3408));
    PushAllocator(&c,"",0,"");
    sceRemoteplayInitialize(::operator new[](0x1800),0x1800);
    PopAllocator();
    productInfo3();
    sub_0bcc9b0();
    struct { void(*notify)(); U32 sizes[12]; U8 archive,flag; } load={
        sub_000dd60,{32,50,14,14,0x32c8,128,256,96,320,0x6a4,0xa04,0x300},game3()[0x2e3d],g_1555f02
    };
    sub_07a5190((const Unk_DataLoadingConfig*)&load);
    sub_0790030();
    sub_0a511a0(&g_1754d68,(Unk_PackageMgrListener*)&g_1565af0);
    *(U32*)result=sub_09b32f0()?0xcf10003:0;
    PopAllocator();
}
// Startup touches objects owned by many other TUs. Use opaque storage and the
// observed C++ symbols where their concrete classes are private to the owner.
extern U8 obj_151dbf8[] __asm__("g_151dbf8");
extern U8 obj_1520860[] __asm__("g_1520860");
extern U8 obj_1524870[] __asm__("g_1524870");
extern U8 obj_1525f88[] __asm__("g_1525f88");
extern U8 obj_1526120[] __asm__("g_1526120");
extern U8 obj_1555e80[] __asm__("g_1555e80");
extern U8 obj_15686f0[] __asm__("g_15686f0");
extern U8 obj_156abf0[] __asm__("g_156abf0");
extern U8 obj_156aed8[] __asm__("g_156aed8");
extern U8 obj_1575558[] __asm__("g_1575558");
extern U8 obj_1575e50[] __asm__("g_1575e50");
extern U8 obj_158a5d0[] __asm__("g_158a5d0");
extern U8 obj_15c1f80[] __asm__("g_15c1f80");
extern U8 obj_15dd3b0[] __asm__("g_15dd3b0");
extern U8 obj_15e1f70[] __asm__("g_15e1f70");
extern U8 obj_15eed78[] __asm__("g_15eed78");
extern U8 obj_15f8988[] __asm__("g_15f8988");
extern U8 obj_1600280[] __asm__("g_1600280");
extern U8 obj_1600368[] __asm__("g_1600368");
extern U8 obj_1608c60[] __asm__("g_1608c60");
extern U8 obj_162a420[] __asm__("g_162a420");
extern U8 obj_1642b90[] __asm__("g_1642b90");
extern U8 obj_1643670[] __asm__("g_1643670");
extern U8 obj_1644c78[] __asm__("g_1644c78");
extern U8 obj_1645f10[] __asm__("g_1645f10");
extern U8 obj_1647420[] __asm__("g_1647420");
extern U8 obj_16477d0[] __asm__("g_16477d0");
extern U8 obj_1678cb0[] __asm__("g_1678cb0");
extern U8 obj_167b450[] __asm__("g_167b450");
extern U8 obj_167b580[] __asm__("g_167b580");
extern U8 obj_1693eb0[] __asm__("g_1693eb0");
extern U8 obj_16970f0[] __asm__("g_16970f0");
extern U8 obj_16982c0[] __asm__("g_16982c0");
extern U8 obj_16d8fa8[] __asm__("g_16d8fa8");
extern U8 obj_16d8fb0[] __asm__("g_16d8fb0");
extern U8 obj_16e45e0[] __asm__("g_16e45e0");
extern U8 obj_16e5ee8[] __asm__("g_16e5ee8");
extern U8 obj_16e6300[] __asm__("g_16e6300");
extern U8 obj_16f77b8[] __asm__("g_16f77b8");
extern U8 obj_16f7c68[] __asm__("g_16f7c68");
extern U8 obj_1715210[] __asm__("g_1715210");
extern U8 obj_1721c50[] __asm__("g_1721c50");
extern U8 obj_172ad80[] __asm__("g_172ad80");
extern U8 obj_172e1a0[] __asm__("g_172e1a0");
extern U8 obj_178c858[] __asm__("g_178c858");
extern U8 obj_179ca70[] __asm__("g_179ca70");
extern U8 obj_17a8d00[] __asm__("g_17a8d00");
extern U8 obj_17aaa40[] __asm__("g_17aaa40");
extern U8 obj_181dc20[] __asm__("g_181dc20");
extern U8 obj_1961b70[] __asm__("g_1961b70");
extern U8 obj_1a53a70[] __asm__("g_1a53a70");
extern U8 obj_1a7b050[] __asm__("g_1a7b050");
extern U8 obj_1a7b940[] __asm__("g_1a7b940");
extern U8 obj_1a89630[] __asm__("g_1a89630");
extern U8 obj_1a926b0[] __asm__("g_1a926b0");
extern U8 obj_1aa4950[] __asm__("g_1aa4950");
struct CoordinatorManager;
struct Unk_DMenu;
void sub_0010f40();
void sub_001fb80();
void sub_0040450();
void sub_00404c0();
void sub_004ae90();
void sub_006ded0();
void sub_006f040();
void sub_006f180();
void sub_008aa50();
void sub_01973f0();
CoordinatorManager* sub_0201500();
void sub_027eb30();
void sub_02b87b0();
void sub_037dc50();
void sub_03a59d0();
void sub_03b96c0();
void sub_0459fa0();
void sub_04a1af0();
void sub_0522ed0();
void sub_05edf60();
void sub_0648840();
void sub_0649b90();
void sub_064f610();
void sub_06512f0();
void sub_06517a0();
void sub_06daea0();
void sub_06ed500();
void sub_0706080();
void sub_0735db0();
void sub_07471e0();
void sub_0754ef0();
void sub_077bba0();
void sub_0790e80();
void sub_0790ee0();
void sub_07b4420();
void sub_07b7f40();
void sub_0849f50();
void sub_084b600();
void sub_08eb340();
void sub_08eb8a0();
bool sub_098f1c0();
void sub_09adb30();
void sub_09d1aa0();
void sub_09eec00();
void sub_0a16670();
void sub_0a3e7d0();
int sub_0a4d0e0();
void sub_0a73e00();
void sub_0aa4890();
void sub_0bc25c0();
void sub_0bc7560();
void sub_0bdfeb0();
void sub_0be0320();
uint32_t sub_0c6f800();
void SpawnSubmitDoneKeepAliveThread();
void sub_0b04680(void*);
struct Unk_LoadedTexture;
Unk_LoadedTexture* sub_0b02b30(void*,Unk_GfxDevice*,const void*,U32,U32,U32,U32,U32,U32,U32,U32,bool);
void loadIcons3(void*) __asm__("_ZN15Unk_IconManager11sub_0992650Ev");
void sub_0aa5680(void*);
void WaitForCoreAvailability();
void language3(void*,void*) __asm__("_ZN19Unk_LanguageManager11sub_0be9cc0EP20Unk_LanguageSettings");
void sub_05d2770(U8*);
void sub_0bac100(float,float,float);
void sub_0781f10(void*);
int gameData3(void*,const char*) __asm__("_ZN12Unk_GameData4InitEPKc");
char* sub_0809680(struct Unk_GameData*);
char* sub_0057170(void*,const char*);
void sub_0a723c0(U8*,U64);
void listStartup3() __asm__("_ZN15ProcessListNode7StartUpEv");
void sub_0bc00b0(U8*,void*);
void sub_0bc0870();
void sub_0bbec90(void*);
void entitlements3(void*) __asm__("_ZN16Unk_Entitlements11sub_09ab730Ev");
void CacheFilenames(Unk_LevelMgr*,const char*);
void LoadLevelDefs(Unk_LevelMgr*);
void InitFactionMgr();
void sub_089af50(struct Unk_NavMeshMgr*);
void coordinator3(void*) __asm__("_ZN18CoordinatorManager11sub_0201510Ev");
void sub_07755f0(struct Unk_SsManager*);
void clearActive3() __asm__("_ZN21InteractableActiveSet5ClearEv");
void* sub_0c81190(size_t,const Unk_AllocContext*);
void sub_0067fa0(void*);
void sub_0068100(void*);
Process* sub_0061ca0(U32);
Unk_ProcessHandle sub_0061c50(U32);
void sub_0895aa0(struct Unk_ActionPackMgr*);
void navBlock3(void*) __asm__("_ZN13NavBlockerMgr11sub_0887810Ev");
void navNodes3(void*) __asm__("_ZN18Unk_NavPathNodeMgr11sub_08aa8a0Ev");
void HavokInit();
void compute3(void*) __asm__("_ZN19Unk_ComputeQueueMgr4InitEv");
bool sub_01d18a0(U32,const Unk_Vec4*,Process*,U8);
void sub_03d9050(Process*,U32,const Unk_Vec4&,float);
void VoxInitialize();
void sub_01d0bb0(U32,const Unk_Vec4*,Process*,I32,float);
void sub_0021a90(U32,U32,U32);
I32 sub_0708360(Arm725*,const void*);
I32 factions3(void*,U32,I32) __asm__("_ZN11Unk_156619811sub_001bec0Eji");
U32 spline3(void*) __asm__("_ZN18AudioSplineManager11sub_072bf30Ev");
void splineEnd3(void*) __asm__("_ZN18AudioSplineManager11sub_072d100Ev");
bool sub_0a5a950(struct Unk_MouseState*);
void* sub_0c81270(U64,const Unk_AllocContext*,U32);
void sub_0b20e40(struct Unk_LutTableMgr*);
void sub_0b20eb0(Unk_LutTableMgr*);
void sub_0ac8280(struct Unk_TexDictMgr*);
void sub_08c5200(struct Unk_ParticleMgr*);
void sub_0b9a8a0(U8*);
void sub_0af1510(struct Unk_181dc20*);
using Clock3=U32(*)(Arm725*);
void sub_070d3b0(Arm725*,Clock3,Clock3,I32);
I32 sub_006edc0(void*);
bool HttpInit_Step0();
int sub_098e550(struct Unk_16e5ee8*,int);
void* sub_04187b0(void*);
int facebook3(void*,void*) __asm__("_ZN12Unk_Facebook11sub_098b0a0EPv");
// Tail transfer to 0x9ad230, whose status is tested by this caller.
int cryptStatus3() __asm__("_Z11sub_0997a30v");
void trophy3(void*) __asm__("_ZN13Unk_TrophyMgr11sub_0030be0Ev");
void sub_03a5cc0(struct PlayerData*,bool);
void sub_09feb80(struct Unk_AnimMgr*);
void sub_027cce0(void*,void**,void*,U32,struct Unk_PluginCmdBlock*,void*);
using AnimCmd3=void(*)(void*,void*,void*,U32,void*);
void sub_09fec00(Unk_AnimMgr*,AnimCmd3);
void fg3(void*,U32) __asm__("_ZN13Unk_FgDrawMgr4InitEj");
void sub_0c100a0(struct WaterTracks*);
void listen3(void*) __asm__("_ZN14Unk_ListenMode11sub_0a9d0c0Ev");
void sub_0ba1730(struct Unk_Letterbox*);
void save3(void*) __asm__("_ZN11SaveManager4InitEv");
void sub_04f43a0(void*);
void sub_0841110(struct Unk_NdMessageManager*);
void buffs3(void*) __asm__("_ZN18Unk_NetBuffManager4InitEv");
void sub_0405da0(void*);
void targets3(void*,int) __asm__("_ZN17Unk_TargetManager4InitEi");
void sub_0672830(struct Unk_ProbeHistory*,I32);
void sub_0030500();
void sub_0308570(void*);
void sub_0837b80(bool);
void sub_0747ff0(struct Unk_149c610*);
Unk_ProcessHandle sub_049c760(I32);
Unk_DMenu* sub_08302a0();
void sub_0831610(bool);
void sub_0831870();
void sub_0c823f0(U32);
void menu3(void*) __asm__("_ZN11Unk_15689705vf_18Ev");
void AddActorWantLoad(Unk_LoadRegistry*,const WantLoadInfo*);
void* LookupPointerOrDefault(U32,void*);
void sub_0794210(Unk_LoadRegistry*,const Unk_WantLoadList*);
void sub_07a0610(Unk_LevelMgr*,bool);
void sub_0bcb9e0(I32*,const I32*);
void bodies3(void*) __asm__("_ZN15Unk_BodyManager4InitEv");
void sub_08441f0(Unk_NdMessageManager*,bool);
void* productEnd3(void*) __asm__("_ZN14Unk_NdGameInfo11sub_09b0ed0Ev");
void UpdateScriptMenu();
void characters3(U32) __asm__("_ZN20Unk_CharacterManager4InitEj");
void potential3(U32) __asm__("_ZN20Unk_PotentialTargets4InitEj");
void sub_00c9630(Unk_NpcManager*);
void sub_00fcd60(void*);
void sub_0c727d0(struct Unk_GradientNoise2D*);
void sub_084f190(struct Unk_ExposureMapMgr*);
bool alignCache3(void*,U16,U16) __asm__("_ZN18Unk_AnimAlignCache11sub_09d4920Ett");
bool curveCache3(void*,U32,U32) __asm__("_ZN14Unk_CurveCache11sub_07b1070Ejj");
void sub_0bee090(U32,U32);
void taskListener3(void*) __asm__("_ZN18Unk_TaskerListener14StartListeningEv");
void sub_0bcb980(U8*,const U8*);
void sub_0bcbaa0(float*,const float*);
Unk_TaskNode* sub_0834db0(void*,U32,U32);
void sub_0878ae0(void*);
void sub_00304f0();
void sub_001cff0();
void sub_02f0430(void*);
extern bool g_1565a98,g_1565a99;
static void bootTexture3() {
    SpawnSubmitDoneKeepAliveThread();
    sub_0b04680(g_1820740);
    auto data=(U8*)::operator new[](0x100000);
    char path[3072];
    snprintf(path,sizeof(path),"%s/boot1/coin-3d.dds",(char*)game3()+0x1998);
    I32 fh;
    auto& fs=g_1743038;
    if(fs.sub_0a489b0(path,&fh,0,0)<=0) {
        I64 read;
        fs.sub_0a49690(fh,128,0,nullptr);
        fs.sub_0a48c00(fh,data,0x100000,&read,0,0);
        fs.sub_0a48ab0(fh);
        *(void**)(obj_1525f88+8)=sub_0b02b30(g_1820740,(Unk_GfxDevice*)sub_0b3a610(),
            data,0x80000,4096,256,1,1,0x47,0,1,true);
    }
    ::operator delete[](data);
    loadIcons3(obj_16e6300);
    sub_0aa5680(obj_179ca70);
    g_1565a98=true;
}
static void fonts3() {
    WaitForDataAvailability();
    const char* names[]={"test2.fnt","main.fnt","symbol3.fnt","japanese.fnt","korean.fnt","chinese.fnt","russian.fnt"};
    for(int i=0;i<7;i++) {
        if(!g_1a7bc10[i]) {
            Unk_AllocContext c={19};
            PushAllocator(&c,"",0,"");
            auto font=::operator new(0x30);
            sub_0ba5500(font);
            g_1a7bc10[i]=font;
            PopAllocator();
        }
        sub_0ba56b0((Unk_Font*)g_1a7bc10[i],names[i],false);
    }
    WaitForCoreAvailability();
    language3(obj_1a89630,game3());
}
static bool data3() {
    sub_04a1af0();
    sub_0bc7560();
    sub_0735db0();
    sub_05d2770(obj_15f8988);
    sub_004ae90();
    auto video=(U32*)&g_179f820;
    sub_0bac100(video[2],video[3],*(float*)(video+4));
    sub_0781f10(obj_1643670);
    auto data=(Unk_GameData*)obj_1647420;
    if(gameData3(data,nullptr)<0 && game3()[0x2e3d]) {
        sub_09b32e0();
        return false;
    }
    sub_0057170(game3(),sub_0809680(data));
    snprintf((char*)game3()+0x118,0x400,"%s",sub_0809680(data));
    return true;
}
static void processes3() {
    sub_0a723c0((U8*)::operator new[](8192),8192);
    listStartup3();
    sub_0bc00b0(game3(),&g_1743038);
    sub_0bc0870();
    sub_0bbec90(&g_1525260);
    entitlements3(obj_16f7c68);
    auto levels=g_1524a70.field_48;
    CacheFilenames(levels,"paks.txt");
    CacheFilenames(levels,"banks.txt");
    LoadLevelDefs(levels);
    sub_0a3e7d0();
    sub_07b4420();
    sub_09eec00();
    InitFactionMgr();
    sub_0648840();
    sub_064f610();
    sub_089af50(*(Unk_NavMeshMgr**)obj_1520860);
    sub_06daea0();
    coordinator3(sub_0201500());
    sub_07755f0((Unk_SsManager*)obj_1642b90);
    clearActive3();
    sub_0849f50();
    sub_0522ed0();
    sub_05edf60();
    Unk_AllocContext c={19};
    auto p=(U8*)sub_0c81190(0x16580,&c);
    sub_0067fa0(p);
    g_156abe0=p;
    sub_0068100(p);
    sub_008aa50();
    sub_006f040();
    sub_0459fa0();
    sub_037dc50();
    sub_084b600();
    Unk_SpawnerHooks hooks;
    sub_0795680(&hooks);
    hooks.m_pBirthBlockReason=(decltype(hooks.m_pBirthBlockReason))sub_000ba70;
    hooks.m_pCanSpawn=(decltype(hooks.m_pCanSpawn))sub_000bbf0;
    hooks.field_10=(void*)sub_000bd40;
    hooks.m_pOnInit=sub_000bd60;
    hooks.m_pOnKill=sub_000be40;
    hooks.m_pHook28=(decltype(hooks.m_pHook28))sub_000bec0;
    sub_0795690(&hooks);
    Unk_ProcessMgrInitParams params;
    params.m_lookup=sub_0061ca0;
    params.m_lookupHandle=sub_0061c50;
    params.m_maxProcesses=2048;
    sub_0a761d0(&g_1769a10);
    g_1769bb0.Init(&params);
    sub_0a73e00();
    sub_06ed500();
    sub_08eb340();
    sub_077bba0();
    sub_0895aa0((Unk_ActionPackMgr*)obj_167b580);
    navBlock3(obj_167b450);
    navNodes3(obj_1693eb0);
}
static void world3() {
    sub_02b87b0();
    HavokInit();
    compute3(obj_1a53a70);
    sub_08eb8a0();
    *(float*)(obj_16982c0+0x62c)=0.7f;
    *(decltype(&sub_01d18a0)*)obj_16d8fa8=sub_01d18a0;
    *(decltype(&sub_03d9050)*)obj_16d8fb0=sub_03d9050;
    sub_07b7f40();
    VoxInitialize();
    sub_0649b90();
    sub_0bc25c0();
}
static void devices3() {
    if(game3()[0x33d9]) *(U32*)(obj_1526120+0x54)=1;
    if(!game3()[0x33e5]) {
        struct { void (*noise)(U32,const Unk_Vec4*,Process*,I32,float); decltype(&sub_0021a90) vox;
                 void (*begin)(); void (*end)(); U32 a,b; } params={
            sub_01d0bb0,sub_0021a90,sub_00304f0,sub_001cff0,24,27
        };
        sub_0708360(&g_1622210,&params);
        RECON_ASSERT(*obj_1645f10,"g_factionMgr.GetFactionCount() > 0","c:/perforce/discbot02/t1ps4final-1.11/shared/src/common/common-game-init.cpp","GameInitInternal",0x7cb);
        factions3(g_1566198,128,*obj_1645f10);
        sub_0706080();
        spline3(obj_162a420);
        splineEnd3(obj_162a420);
    }
    sub_001fb80();
    sub_0a4d0e0();
    sub_0a5a950((Unk_MouseState*)((U8*)g_156a480+0x348));
    Unk_AllocContext c={5};
    auto lut=(Unk_LutTableMgr*)sub_0c81270(0x500,&c,128);
    sub_0b20e40(lut);
    *(Unk_LutTableMgr**)obj_1961b70=lut;
    sub_0b20eb0(lut);
    sub_0ac8280((Unk_TexDictMgr*)obj_17aaa40);
    sub_0010f40();
    sub_08c5200((Unk_ParticleMgr*)obj_16970f0);
    sub_0b9a8a0(obj_1a7b050);
    sub_0af1510((Unk_181dc20*)obj_181dc20);
    invoke3<void>(g_1520720,0);
    invoke3<void>(g_156a480,16);
    if(!game3()[0x33e5]) sub_070d3b0(&g_1622210,(Clock3)sub_000b960,(Clock3)sub_000b980,300);
    sub_006edc0(obj_156aed8);
    HttpInit_Step0();
    invoke3<void>(*(void**)obj_1524870,0);
    sub_098f1c0();
    sub_098e550((Unk_16e5ee8*)obj_16e5ee8,128);
    facebook3(obj_16e45e0,sub_04187b0(g_15dee08));
    int err=cryptStatus3();
    if(err<0) printf("NetCryptInit() failed. ret = 0x%x\n",err);
    if(!invoke3<bool>(game3(),32)) trophy3(obj_15686f0);
    sub_03a59d0();
    sub_03a5cc0(*(PlayerData**)obj_15c1f80,false);
    sub_09adb30();
    sub_09feb80((Unk_AnimMgr*)obj_172ad80);
    sub_09fec00((Unk_AnimMgr*)obj_172ad80,(AnimCmd3)sub_027cce0);
    fg3(obj_17a8d00,0x1bff);
    sub_0c100a0((WaterTracks*)obj_1a926b0);
    sub_0040450();
    sub_00404c0();
    listen3(obj_178c858);
    sub_0bdfeb0();
    sub_0a16670();
    sub_0aa4890();
    sub_0ba1730((Unk_Letterbox*)obj_1a7b940);
    sub_06512f0();
    save3(obj_16477d0);
    sub_04f43a0(obj_15eed78);
    sub_0841110((Unk_NdMessageManager*)g_15ffd10);
    buffs3(obj_151dbf8);
    sub_0405da0(obj_15dd3b0);
    targets3(obj_15e1f70,0);
    targets3(obj_15e1f70+0x43a0,1);
    sub_0672830((Unk_ProbeHistory*)obj_1608c60,0);
    sub_0672830((Unk_ProbeHistory*)(obj_1608c60+0x2a10),1);
}
static void menus3() {
    Unk_AllocContext c={19};
    PushAllocator(&c,"",0,"");
    sub_0030500();
    sub_006ded0();
    sub_006f180();
    auto ui=(U8*)&g_1568970;
    *(void**)(ui+48)=*(void**)obj_156abf0;
    *(void**)(ui+40)=*(void**)obj_172e1a0;
    ui[11]=1;
    PopAllocator();
    sub_0308570(g_158d680);
    if(invoke3<bool>(game3(),0x30)) sub_0837b80(false);
    sub_07471e0();
    sub_0747ff0((Unk_149c610*)obj_158a5d0);
    sub_0be0320();
    if(*(I32*)(game3()+0x3224)>0) invoke3<void>(game3(),0xb0,0);
    if(game3()[0x33d8]) sub_049c760(0);
    sub_0754ef0();
    PushAllocator(&c,"",0,"");
    auto tasks=sub_08302a0();
    auto parent=*(Unk_DMenu**)(*(U8**)obj_156abf0+0x90);
    auto it=(Unk_DMenuItem*)::operator new(0xa0);
    sub_0a2cdc0(it,"Tasks...",tasks,nullptr,0);
    sub_0a2dcc0(parent,it);
    sub_0831610(true);
    sub_0831870();
    PopAllocator();
    sub_06517a0();
    ((U8*)g_1524a70.field_00)[0x2e9a]=1;
    while(*(volatile U8*)(obj_15686f0+0x48)) sub_0c823f0(30);
    menu3(ui);
}
static void preload3() {
    auto add=[](const char* name) {
        WantLoadInfo info(name);
        info.m_flags|=2;
        AddActorWantLoad(g_1524a70.field_40,&info);
    };
    for(int i=0;i<*(I32*)(game3()+0x3224);i++) add(((const char**)(game3()+0x3228))[i]);
    for(int i=0;i<*(I32*)(game3()+0x3248);i++) add(((const char**)(game3()+0x3250))[i]);
    if(game3()[0x2e3d] || game3()[0x34e7]) {
        struct Pair {const char* name; U64 other;};
        struct List { I32 count; Pair* entries; };
        auto list=(List*)LookupPointerOrDefault(0xf6dc1800,nullptr);
        if(list) for(int i=0;i<list->count;i++) add(list->entries[i].name);
    }
    auto g=(U8*)g_1524a70.field_00;
    if(*(U32*)(g+8)) {
        Unk_WantLoadList list;
        list.m_count=0;
        for(unsigned i=0;i<*(U32*)(g+8) && list.m_count<128;i++) {
            WantLoadInfo info(((const char**)(g+16))[i]);
            info.m_flags|=1;
            list.m_entries[list.m_count++]=info;
        }
        sub_0794210(g_1524a70.field_40,&list);
    }
    sub_07a0610(g_1524a70.field_48,false);
    I32 zero=0;
    sub_0bcb9e0((I32*)(obj_1526120+0x54),&zero);
    bodies3(obj_1575558);
    sub_08441f0((Unk_NdMessageManager*)g_15ffd10,true);
    sub_08441f0((Unk_NdMessageManager*)(g_15ffd10+0x1d0),true);
    g_1565a99=true;
    *obj_1715210=1;
    productEnd3(game3());
    UpdateScriptMenu();
    sub_03b96c0();
}
static void actors3() {
    auto g=game3();
    if(g[0x34c5] || g[0x3490] || *(U32*)(g+0x34ec) || *(U32*)(g+0x34f4) || g[0x33a8]) g[0x34c6]=1;
    characters3(32);
    potential3(16);
    {
        Unk_NpcManagerAccessC access;
        sub_00c9630(access.m_pMgr);
    }
    sub_00fcd60(obj_1575e50);
    sub_0c727d0((Unk_GradientNoise2D*)obj_1aa4950);
    sub_084f190((Unk_ExposureMapMgr*)obj_1678cb0);
    *(U32*)(obj_1600368+0x44)=0xf23a7ad1;
    *(U32*)obj_1600368=0;
    *(U32*)(obj_1600280+0x44)=0xe17860e6;
    *(U32*)obj_1600280=0;
    Unk_AllocContext c={43};
    PushAllocator(&c,"",0,"");
    alignCache3(obj_1721c50,256,3840);
    curveCache3(obj_1644c78,16,256);
    PopAllocator();
    sub_0bee090(sub_0c6f800(),0);
    if(!game3()[0x2e3d]) taskListener3(obj_16f77b8);
    U8 zero=0;
    sub_0bcb980(game3()+0x2e98,&zero);
    auto f=(float*)(g_181a770+32);
    *f=.24f;
    sub_0bcbaa0(f,f);
    sub_01973f0();
    sub_027eb30();
    char path[3072];
    snprintf(path,sizeof(path),"%s/bin.psarc",(char*)game3()+0x1998);
    PrefetchFile(&g_1525260,path,1,0,true);
    for(U8 n=(U8)__builtin_ia32_rdtsc();n;n--) sub_0c6f800();
    sub_0bc7560();
}
static void initialTask3() {
    auto g=game3();
    if(*(U32*)(g+8) || *(U32*)(g+0x3224)) return;
    Unk_TaskNode* task;
    auto name=(const char*)obj_1555e80;
    if(*name) {
        task=sub_0835010(g_164a780,StringToStringId(name,true));
        if(!task) {
            sub_0c84610(6);
            sub_0c84a70("Couldn't find task node named '%s'!\n",name);
        }
    } else {
        U32 id=invoke3<bool>(g,0x30)?0x9ba523bf:
            (g[0x2e3d] || (g[0x34e4] && !g[0x34e5]))?0xed857351:0xd006e7b5;
        task=sub_0834db0(g_164a780,0xf26a97ed,id);
    }
    if(task) sub_0836c10(task);
}

// @func 0x0000c880
void sub_000c880(uint64_t result) {
    Unk_AllocContext c={5};
    PushAllocator(&c,"",0,"");
    do {
        bootTexture3();
        if(sub_09b32f0()) break;
        fonts3();
        if(sub_09b32f0() || !data3() || sub_09b32f0()) break;
        processes3();
        if(sub_09b32f0()) break;
        world3();
        if(sub_09b32f0()) break;
        sub_09d1aa0();
        if(sub_09b32f0()) break;
        devices3();
        if(sub_09b32f0()) break;
        menus3();
        preload3();
        actors3();
        initialTask3();
        sub_0790ee0();
        sub_0878ae0(nullptr);
        sub_02f0430(g_158bf10);
        sceSystemServiceHideSplashScreen();
    } while(false);
    *(I32*)result=0;
    PopAllocator();
}
