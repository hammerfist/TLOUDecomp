// TU 0. GameConfig (name from the error in main). The option handlers are
// organized by subject here. In the executable many share a common tail.
#include "unk/game-frame-state.h"
#include "unk/render.h"   // sub_0d0c320, the _Stod wrapper called at 0x808
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
extern "C" const short* _Getptoupper();   // [V 0xa00] two-byte entries
extern "C" unsigned long _Stoul(const char*,char**,int);   // [V 0x71b]
inline void* operator new(size_t,void* p) noexcept { return p; }
void* sub_0c81270(uint64_t,const Unk_AllocContext*,U32);
void sub_0056780(void*);
void sub_04186d0(void*);
void sub_0671e10();
void sub_08cfdf0(void*,bool);
void sub_0934c50(U32);
struct Unk_RenderOptions;
void sub_0aebea0(Unk_RenderOptions*,I32);
U32 StringToStringId(const char*,bool);
void sub_0c84610(U32);
void sub_0c84a70(const char*,...);
void sub_0c869b0(const char*,int);
const char* sub_0c86a30(int);
extern U8 g_158bf10[],g_1525c90[],g_1647990[],g_181a770[],g_1569370,g_1620584[];
extern U8 g_1526120[],g_15dee08[],g_16970f0[],g_151f734[],g_1642b90[];
extern U8 g_15f5110[],g_16e18f0[],g_1555f00,g_1555f01,g_1555f02,g_1555f03;
extern char g_1555e80[128];

namespace {
template<class T> T& cfg(int offset) { return *(T*)((U8*)g_156a488+offset); }
void copyOption(char* dest,size_t size,const char* src)
{
    strncpy(dest,src,size);
    dest[size-1]=0;
}
void configError(const char* arg)
{
    sub_0c84610(6);
    sub_0c84a70("Invalid or missing value for %s\n",arg);
    exit(1);
}
}

// @func 0x000000c0 sym=_Z10GameConfigiPPc
int GameConfig(int argc,char** argv)
{
    Unk_AllocContext context={5};
    void* data=sub_0c81270(0x3540,&context,0x4000);
    sub_0056780(data);
    g_156a488=(Unk_156a488_target*)data;
    static_assert(sizeof(Unk_GameFrameState)==0x1c90,"frame state allocation");
    auto* frame=new(sub_0c81270(0x1c90,&context,0x4000)) Unk_GameFrameState;
    g_156a480=(Unk_156a480_target*)frame;
    *(void**)&g_1524a70=data;
    *(void**)((U8*)&g_1524a70+8)=g_158bf10;
    *(void**)((U8*)&g_1524a70+0x18)=frame;
    const char* game="t1ps4";
    cfg<const char*>(0x110)=game;
    *(const char**)((U8*)&g_1524a70+0xd0)=game;
    auto flag=[](int offset)->U8& { return cfg<U8>(offset); };
    auto number=[](int offset)->I32& { return cfg<I32>(offset); };
    auto text=[](int offset) { return &cfg<char>(offset); };
    number(0x2f6c)=0x219b;
    number(0x2f70)=0x2198;
    flag(0x2e7e)=0;
    flag(0x2e92)=1;
    number(0x3224)=number(0x3248)=0;
    cfg<char*>(0x2e60)=argv[0];
    number(0x2e68)=argc;
    cfg<char**>(0x2e70)=argv;
    flag(0x331d)=0;
    g_1555f03=0;
    g_1525c90[1]=0;
    g_1525c90[2]=1;
    *(U32*)(g_1525c90+8)=0x800;
    g_1647990[1]=g_1647990[3]=0;
    const char *disc=nullptr,*prefix=nullptr,*local=nullptr,*global=nullptr,*repo=nullptr;
    bool forceMenu=false,explicitBin=false;
    for (int i=1;i<argc;i++) {
        if (argv[i]) printf("game argv[%d] = '%s'\n",i,argv[i]);
        else printf("game argv[%d] = null\n",i);
    }
    auto append=[](int count,int array,U32 limit,char* name) {
        U32& n=cfg<U32>(count);
        if (n<limit) cfg<char*>(array+8*n++)=name;
        else if (limit==32) {
            sub_0c84610(6);
            sub_0c84a70("Too many levels specified on command line! %s ignored!\n",name);
        }
    };
    for (int i=1;i<argc;i++) {
        char* arg=argv[i];
        if (!arg||!*arg) {
            printf("Ignoring %s arg %d\n",arg?"empty":"null",i);
            flag(0x34c5)=0;
            continue;
        }
        auto is=[&](const char* name){ return strcasecmp(arg,name)==0; };
        auto exact=[&](const char* name){ return strcmp(arg,name)==0; };
        auto next=[&](){ if (++i>=argc) configError(arg); return argv[i]; };
    auto integer=[&](){ return (I32)_Stoul(next(),nullptr,10); };
        if (is("level")) append(8,16,32,next());
        else if (exact("realuser")||exact("redisuser")) ++i;
        else if (is("actor")||is("a")) append(0x3224,0x3228,4,next());
        else if (is("extra")||is("e")) append(0x3248,0x3250,8,next());
        else if (is("animviewer")) {
            number(0x3224)=1;
            cfg<char*>(0x3228)=next();
            if (++i>=argc) {
                cfg<const char*>(0x3290)="*anim-viewer*";
                sub_0c84610(6);
                sub_0c84a70("No animactor specified, using *anim-viewer*\n");
                exit(1);
            }
            cfg<char*>(0x3290)=argv[i];
        }
        else if (is("assetprefix")) prefix=next();
        else if (is("noassetprefix")) prefix=nullptr;
        else if (is("loadanimstreams")) flag(0x2e7c)=1;
        else if (is("animusage")) g_1524d10[0xa8]=1;
        else if (is("local")) flag(0x2e20)=1;
        else if (is("texturestream")) flag(0x2e21)=1;
        else if (is("notexturestream")) flag(0x2e21)=0;
        else if (is("localroot")) cfg<char*>(0x2e18)=next();
        else if (is("igclog")||is("logigc")) g_1642b90[0x32]=1;
        else if (is("nofs")) g_1555f00=1;
        else if (is("fs")) g_1555f00=0;
        else if (is("preferlocalbinfiles")||is("localbinfiles")||is("globalbinfiles")) {
            number(0x2e38)=is("preferlocalbinfiles")?1:is("globalbinfiles")?2:0;
            explicitBin=true;
        }
        else if (is("nodiscsidfile")) flag(0x2e79)=1;
        else if (is("localsidfile")) flag(0x2e7a)=1;
        else if (is("nosidbase")) flag(0x2e7b)=1;
        else if (is("nop4")) g_1524a70.field_c8=0;
        else if (is("record")||is("replay")||is("replay-capture")) {
            flag(0x33fe)=is("record");
            flag(0x33ff)=!flag(0x33fe);
            if (is("replay-capture")) g_181a770[0xe3]=1;
        }
        else if (is("smoketest")||is("smoketestdebug")) {
            flag(0x2e9e)=flag(0x3400)=1;
            if (is("smoketestdebug")) g_1569370=1;
            g_1524a48[0]=0;
        }
        else if (is("autopause")) flag(0x33e7)=1;
        else if (is("player")||is("p")) {
            flag(0x33d8)=1;
            printf(" m_autoSpawnPlayer = true; \n ");
        }
        else if (is("notextures")||is("notex")) flag(0x33d9)=1;
        else if (is("viewermanyjointed")) g_1620584[0x10]=1;
        else if (is("nodebug")) flag(0x2e85)=1;
        else if (is("clearcache")) g_1555f02=1;
        else if (is("formatgamedata")) g_1555f01=1;
        else if (is("freetoplay")) flag(0x32d8)=1;
        else if (is("noparticles")) sub_08cfdf0(g_16970f0,false);
        else if (is("noaudio")) flag(0x33e5)=1;
        else if (is("speechwhitelist")) flag(0x2e78)=1;
        else if (is("novis")) g_1526120[0x77]=1;
        else if (is("match")) { flag(0x34c5)=1; g_15dee08[0x30]=0; }
        else if (is("lan")) g_15dee08[0x30]=1;
        else if (is("noactorload")) { flag(0x34e7)=0; flag(0x33e5)=1; }
        else if (is("hirez3d")) g_181a770[0x484]=1;
        else if (is("forceactorload")) flag(0x2e8f)=1;
        else if (is("shadowhi")) flag(0x33fc)=1;
        else if (is("leveloverflow")) flag(0x2e7e)=1;
        else if (is("emuledisc")) {
            flag(0x2e3e)=1;
            disc=next();
            copyOption(text(0x2e3f),32,disc);
        }
        else if (is("forcedevmenu")) forceMenu=true;
        else if (is("discname")||is("emuledemo")) disc=next();
        else if (is("nodemo")) disc=nullptr;
        else if (is("t2proto")) disc="t2proto";
        else if (is("splitscreen")) g_151f734[0xb4]=1;
        else if (is("friend")) {
            copyOption(text(0x3490),48,next());
            g_1524a48[0]=0;
        }
        else if (is("npid")) {
            const char* id=next();
            copyOption(text(0x33a8),48,id);
            sub_0c869b0(id,-1);
        }
        else if (is("port")) number(0x34c0)=integer();
        else if (is("netgame")) {
            number(0x34ec)=StringToStringId(next(),true);
            g_1524a48[0]=0;
        }
        else if (is("nettask")) {
            const char* task=next();
            if (!number(0x34ec)) configError(arg);
            number(0x34f0)=StringToStringId(task,true);
            g_1524a48[0]=0;
        }
        else if (is("waitfriend")) number(0x34f4)=integer();
        else if (is("forcefps")) cfg<float>(0x2ed8)=(float)sub_0d0c320(next());
        else if (is("localbranch")) local=next();
        else if (is("globalbranch")) global=next();
        else if (is("branch")) global=local=next();
        else if (is("task")||is("relaunch-last-task"))
            copyOption(g_1555e80,128,is("task")?next():"last-task");
        else if (is("nopathmap")) flag(0x2e80)=0;
        else if (is("pathmap")) flag(0x2e80)=1;
        else if (is("help")||is("h")) {
            // Abbreviated diagnostic. The original points at a long help resource.
            printf("Invoke as t1ps4 <levelname>\n");
            exit(0);
        }
        else if (is("nocheat")) flag(0x34cc)=1;
        else if (is("allowcheat")) flag(0x34cd)=1;
        else if (is("nocodeversion")) sub_04186d0(g_15dee08);
        else if (is("enablestatposting")) flag(0x32d9)=1;
        else if (is("psnstatuser")) flag(0x32da)=1;
        else if (is("fakediscboot")) flag(0x34e4)=1;
        else if (is("noscaleform")) flag(0x2e9b)=1;
        else if (is("forcesku")) {
            const char* sku=next();
            int j=0;
            if (i<=14) {
                while (j<15 && sku[j] && sku[j]!='-') {
                    unsigned char c=(unsigned char)sku[j];
                    // 0x9f1..0xa09 bypasses the uppercase table for 0xff.
                    text(0x34b0)[j]=(char)(c==0xff ? c : _Getptoupper()[c]);
                    ++j;
                }
            }
            text(0x34b0)[j]=0;
        }
        else if (is("captureres")) {
            U32 res=integer();
            if (res>=3) configError(arg);
            *(U32*)(g_181a770+0x39c)=res;
        }
        else if (is("capture3d")||is("capture2d")||is("3d")) {
            sub_0aebea0((Unk_RenderOptions*)g_181a770,is("capture3d")?6:is("3d")?5:1);
            if (!is("3d")) g_181a770[0x6a2]=is("capture3d");
        }
        else if (is("highres-capture")) g_181a770[0x471]=1;
        else if (exact("debuglevelmem")||exact("debuggraphicsmem")||exact("debug")||exact("nodebugmem")) continue;
        else if (is("nosave")) g_1647990[0]=1;
        else if (is("forcesave")) g_1647990[0]=0;
        else if (exact("debuggraphics")) g_181a770[0x70e]=1;
        else if (exact("localrepo")) repo=next();
        else if (is("fakedisc")) { g_151f734[0x76]=1; g_151f734[0xf4]=1; }
        else if (exact("nodrivercheck")) flag(0x331f)=1;
        else if (exact("maxthreads")) number(0x3320)=integer();
        else if (exact("oldragdolls")) g_1525c90[1]=integer()==0;
        else if (exact("hkdet")) sub_0934c50(integer());
        else {
            append(8,16,32,arg);
            flag(0x34c5)=0;
        }
    }

    g_181a770[0x211]=1;
    number(0x2eec)=0;
    flag(0x2ef0)=0;
    if (disc) {
        number(0x2eec)=StringToStringId(disc,true);
        copyOption(text(0x2ef0),64,disc);
    }
    if (!strcmp(g_1b76710,"qabuild")) flag(0x331d)=1;
    else if (!strcmp(g_1b76710,"qaadmin")) copyOption(g_1b76710,32,"qabuild");
    const char* user=sub_0c86a30(1);
    cfg<const char*>(0x2f58)=user;
    flag(0x2e22)=0;
    if (prefix) copyOption(text(0x2e22),16,prefix);
    copyOption(text(0x1518),64,local?local:"ps4/t1ps4final");
    copyOption(text(0x1558),64,global?global:"ps4/main");
    // All path buffers here have a stride of 0x400. Bound the formatted output.
    const char* host="/host/Z:";
    const char* localRoot=cfg<char*>(0x2e18);
    bool hasUser=user&&*user;
    bool emulated=flag(0x2e3e);
    snprintf(text(0x25d8),1024,"%s/%s",host,game);
    if (hasUser&&localRoot&&*localRoot) snprintf(text(0x918),1024,"%s/%s",localRoot,game);
    else if (hasUser) snprintf(text(0x918),1024,"%s/%s/%s",host,user,game);
    else if (emulated) snprintf(text(0x918),1024,"%s/%s/disc/%s/app",host,game,text(0x2e3f));
    else strcpy(text(0x918),"/app0");
    if (emulated) snprintf(text(0xd18),1024,"%s/%s/disc/%s/app",host,game,text(0x2e3f));
    else if (hasUser) snprintf(text(0xd18),1024,"%s/%s",host,game);
    else strcpy(text(0xd18),"/app0");
    if (emulated||!hasUser) flag(0x2e3d)=1;
    snprintf(text(0x1998),1024,"%s/build/%s",text(0xd18),text(0x1558));
    if (g_1524a70.field_c8>0)
        snprintf(text(0x21d8),1024,"%s/publish1/bin-%d",text(0x1998),g_1524a70.field_c8);
    else snprintf(text(0x21d8),1024,"%s/bin",text(0x1998));
    if (flag(0x2e3d)) snprintf(text(0x1598),1024,"%s/build/%s",text(0x918),text(0x1558));
    else if (hasUser&&localRoot&&*localRoot)
        snprintf(text(0x1598),1024,"%s/%s/%s/build/%s",host,user,game,text(0x1d98));
    else snprintf(text(0x1598),1024,"%s/build/%s",text(0x918),text(0x1d98));
    snprintf(text(0x1dd8),1024,"%s/bin",text(0x1598));
    if (repo) snprintf(text(0x2a18),1024,"/host/%s/%s/%s/src",repo,text(0x29d8),game);
    else snprintf(text(0x2a18),1024,"/host/y:/%s/%s/src",text(0x29d8),game);

    if (flag(0x2e3d)) {
        flag(0x2e21)=1;
        if (!emulated) {
            puts("*** DISABLING ND FILE SERVER ON DISC ***");
            g_1555f00=1;
        }
        if (flag(0x2e3d)) {
            puts("*** DISABLING REDIS ON DISC ***");
            sub_0671e10();
            ((U8*)&g_153d930)[0x15]=1;
            if (flag(0x2e3d)&&!emulated) number(8)=0;
        }
    }
    *(I32*)((U8*)&g_179f820+0x1c)=2560;
    *(I32*)((U8*)&g_179f820+0x20)=1216;
    g_15f5110[0x1a8]=0;
    flag(0x2e87)=0;
    if (flag(0x2e3d)||emulated) number(0x2e38)=0;
    else if (!explicitBin&&flag(0x2e20)) number(0x2e38)=1;
    flag(0x2e85)=flag(0x2e3d)&&!forceMenu;
    flag(0x2e81)=!flag(0x2e85);
    using Query=bool(*)(void*);
    if (!flag(0x2e3d)&&!(*(Query**)data)[6](data)) flag(0x33e6)=0;
    if (flag(0x34e4)) flag(0x2e85)=flag(0x2e87)=1;
    g_16e18f0[2]=flag(0x2f7e);
    g_16e18f0[0x1a]=flag(0x2f7d)^1;
    g_16e18f0[0x1c]=1;
    return 0;
}
