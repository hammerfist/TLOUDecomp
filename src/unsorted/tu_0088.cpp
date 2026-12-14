// Reconstruction of TU 88 (0x77680..0x779b2, 3 functions).
// No source-path string is attributed to this TU.
// GameCloseInternal job and registration added by lead.

#include "unk/startup.h"

// @func 0x000778d0
// Name evidence: main prints 'GameClose() returned failure!' when this
// function returns > 0 (sixth step).  The name does not occur inside the
// function.
int GameClose(void)
{
    int32_t result;                  // [rsp+0xa8]; written only by the job (via its argument)

    Unk_JobHandle *handle = 0;       // [rsp+0x38]
    Unk_JobDesc    desc;             // [rsp+0x40]
    desc.field_00 = &sub_0077680;
    desc.field_08 = (uint64_t)&result;
    desc.field_10[0] = 0;
    desc.field_10[1] = 0;
    desc.field_10[2] = 0;
    desc.field_10[3] = 0;
    desc.field_10[4] = 0;
    desc.field_38 = 0;
    sub_0c6ad30(&desc, 1, &handle, "", 0, "", 3, 0x3f);   // "" literal at 0x10931fd
    sub_0c6b090(handle, 0, 0);

    sub_0c6a0f0();
    sub_0c80490();
    return result;
}

// The remaining class definitions are local to their translation units.
// Bind their shutdown methods by symbol to avoid defining conflicting classes.
#include "unk/job.h"
struct Unk_ProcessMgr;
struct ProcessCriticalSection;
struct Unk_SsManager;
struct Unk_NavMeshMgr;
struct Unk_TextDb;
struct Unk_AnimMgr;
struct Unk_FileSystem;
struct Unk_LutTableMgr;
struct Unk_177f750;
class PlayerData;
class CoordinatorManager;
extern uint8_t g_158bf10[],g_16477d0[],g_15686f0[],g_16970f0[],g_1a999a0[],g_172e520[],g_16fa920[];
extern uint8_t g_162bc41[],g_1566198[],g_162a420[],g_1622210[],g_164a780[],g_1a53a60[],g_1820740[];
extern Unk_ProcessMgr g_1769bb0;
extern Unk_SsManager g_1642b90;
extern Unk_NavMeshMgr* g_1520860;
extern Unk_TextDb g_1a89460,g_1a893f8,g_1a89390;
extern Unk_FileSystem g_1743038;
extern Unk_AnimMgr g_172ad80;
extern ProcessCriticalSection g_1769a10;
extern Unk_LutTableMgr* g_1961b70;
extern PlayerData* g_15c1f80;
extern Unk_177f750 g_177f750;
extern void* g_1520720;
extern void* g_1524870;
void sub_02f0a80(void*);
void sub_0a79bb0(Unk_ProcessMgr*);
void sub_03b4b70();
void sub_0809c60(void*) __asm__("_ZN11SaveManager8ShutdownEv");
void sub_0030de0(void*) __asm__("_ZN13Unk_TrophyMgr11sub_0030de0Ev");
void sub_09ba470();
void sub_027ebe0();
void sub_07ac170();
void sub_07758f0(Unk_SsManager*);
void sub_089af60(Unk_NavMeshMgr*);
void sub_0be4c90(Unk_TextDb*);
void sub_0a5a410(Unk_FileSystem*);
void sub_09febf0(Unk_AnimMgr*);
void sub_0be0370(bool);
void sub_0bdff10();
void sub_0a73e80();
void sub_07473a0();
void sub_0a79d90(Unk_ProcessMgr*);
void sub_0a76210(ProcessCriticalSection*);
CoordinatorManager* sub_0201500();
void sub_0201540(CoordinatorManager*) __asm__("_ZN18CoordinatorManager11sub_0201540Ev");
void sub_08cd630(void*);
void sub_0b21150(Unk_LutTableMgr*);
void sub_0c180c0(void*) __asm__("_ZN12Unk_WaterMgr11sub_0c180c0Ev");
void sub_0a34860(uint8_t*);
void sub_09adb40(void*);
void sub_03a5d10(PlayerData*);
void sub_0bc1500();
bool sub_098f1d0();
uint32_t sub_072d5e0(void*) __asm__("_ZN8AudioTty8ShutdownEv");
uint32_t sub_0727c60(void*) __asm__("_ZN14NdMusicManager11sub_0727c60Ev");
uint32_t sub_072bf80(void*) __asm__("_ZN18AudioSplineManager11sub_072bf80Ev");
uint32_t sub_070bab0(void*) __asm__("_Z11sub_070bab0P11Unk_1622210");
void sub_0a5aa20();
int sub_0a4d100();
void sub_09b4770(void*) __asm__("_ZN16Unk_NdFrameState11sub_09b4770Ev");
void sub_0010f30();
void sub_08348b0(void*);
void sub_0a6e350() __asm__("_ZN15ProcessListNode11sub_0a6e350Ev");
void HavokClose(bool);
void sub_0b5c030(uint8_t*);
void sub_0b04730(void*);
void sub_07a5e00();
void sub_0a86e80(Unk_177f750*);
void sub_09b5cd0();
void sub_0be8650();
uint32_t sub_0997a60();
void sub_00098f0();
void sub_0671e10();
extern "C" int sceRemoteplayTerminate();
void ShutdownNetwork();
void sub_0878af0(void*);
uint32_t g_156cc58,g_156cc5c,g_156cc60,g_156cc64;
Unk_JobNameRecord g_156cc68;


// @func 0x00077680
void sub_0077680(uint64_t result)
{
    sub_02f0a80(g_158bf10);
    g_17152a0=1;
    sub_0a79bb0(&g_1769bb0);
    sub_03b4b70();
    sub_0809c60(g_16477d0);
    sub_0030de0(g_15686f0);
    sub_09ba470();
    sub_027ebe0();
    sub_07ac170();
    sub_07758f0(&g_1642b90);
    sub_089af60(g_1520860);
    sub_0be4c90(&g_1a89460);
    sub_0be4c90(&g_1a893f8);
    sub_0be4c90(&g_1a89390);
    sub_0a5a410(&g_1743038);
    sub_09febf0(&g_172ad80);
    sub_0be0370(false);
    sub_0bdff10();
    sub_0a73e80();
    sub_07473a0();
    sub_0a79d90(&g_1769bb0);
    sub_0a76210(&g_1769a10);
    sub_0201540(sub_0201500());
    sub_08cd630(g_16970f0);
    if (g_1961b70) {
        sub_0b21150(g_1961b70);
        g_1961b70=nullptr;
    }
    sub_0c180c0(g_1a999a0);
    sub_0a34860(g_172e520);
    using Virtual=void(*)(void*);
    (*(Virtual**)g_1520720)[1](g_1520720);
    sub_09adb40(g_16fa920);
    if (g_15c1f80) sub_03a5d10(g_15c1f80);
    sub_0bc1500();
    sub_098f1d0();
    sub_072d5e0(g_162bc41);
    sub_0727c60(g_1566198);
    sub_072bf80(g_162a420);
    sub_070bab0(g_1622210);
    sub_0a5aa20();
    sub_0a4d100();
    sub_09b4770(g_156a480);
    sub_0010f30();
    sub_08348b0(g_164a780);
    sub_0a6e350();
    HavokClose(true);
    sub_0b5c030(g_1a53a60);
    sub_0b04730(g_1820740);
    sub_07a5e00();
    sub_0a86e80(&g_177f750);
    if (g_1715200) g_1715200=0;
    sub_09b5cd0();
    sub_0be8650();
    sub_0997a60();
    sub_00098f0();
    sub_0671e10();
    (*(Virtual**)g_1524870)[2](g_1524870);
    sceRemoteplayTerminate();
    ShutdownNetwork();
    sub_0878af0(nullptr); // empty callee, no argument prepared
    *(int32_t*)result=0;
}

// @func 0x00077970
void sub_0077970()
{
    g_156cc58=0;
    g_156cc5c=150;
    g_156cc60=g_156cc64=300;
    sub_0002570(&g_156cc68,"GameCloseInternal",sub_0077680);
}
