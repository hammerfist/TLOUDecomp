// shared/src/common/common-drawscript-init.cpp (TU 6, 0x10e50..0x1116e, 6 functions).
// Reconstruction by opus55-nav-1.  Path from the assert strings.
//
// Start-up / shutdown glue for the render manager and the always-loaded packages: brings up
// the render manager's platform layer (g_177f750, named g_renderMgr by the assert text),
// registers want-load entries for the particle, misc-fx and hud packages with login
// callbacks, and finishes the remaining subsystem start-up.
//
// Names with image evidence: InitPlatform (assert function name), g_renderMgr (assert text).
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/level.h"     // WantLoadInfo, g_1524a70
#include "unk/render.h"    // sub_0b49eb0, sub_0b965d0, sub_0b95fc0

#define COMMON_DRAWSCRIPT_INIT_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/common/common-drawscript-init.cpp"

// g_177f750 (Unk_177f750, unk/startup.h) is g_renderMgr.
bool sub_0a86a90(Unk_177f750* pMgr);              // g_renderMgr.InitPlatform()
bool sub_0a86c10(Unk_177f750* pMgr);              // g_renderMgr.InitPlatform2()
void sub_0a86ef0(Unk_177f750* pMgr);              // INFERRED: platform shutdown

void sub_0794650(Unk_LoadRegistry* r, const WantLoadInfo* pInfo);   // register a want-load entry
void  sub_07a0610(Unk_LevelMgr* p, bool quick);
bool  sub_09b32f0(void);
void  sub_08b2c60(void* p);
extern U8 g_16942e0[];

// Package login callbacks' targets.
extern U8 g_16970f0[];
extern U8 g_172e520[];
extern U8 g_1a999a0[];
extern U8 g_1a94480[];
void sub_08cfd80(void* pMgr, void* pPackage, int flags);
void sub_0a33eb0(void* pMgr, void* pPackage, int flags);
void sub_0c18770(void* pMgr, void* pPackage, bool second);
void sub_0c13e00(void* pMgr, void* pPackage);

class Unk_PackageListener
{
public:
    virtual void OnLogin(void* pPackage);    // slot 0
};
extern Unk_PackageListener* g_173f590;

class Unk_HudLoader
{
public:
    struct Slots {
        void* pad_00[2];
        void (*Load)(Unk_HudLoader*, void*); // +0x10
    };
    const Slots* slots;
    void Load(void* data) { slots->Load(this, data); }
};
extern Unk_HudLoader g_15ff120;              // two loaders: +0 and +0x5f0
void* LookupPointerOrDefault(uint32_t id, void* def);   // 0xbc4cb0
void  sub_0c823f0(uint32_t ms);                         // Thread::SleepMs

// @func 0x00010e50
// Name: DB-free; 'InitPlatform' [string-evidence: assert function name, expression 'ret',
// messages 'g_renderMgr.InitPlatform() failed!' / 'g_renderMgr.InitPlatform2() failed!'].
void InitPlatform()
{
    sub_0b49eb0();
    bool ret = sub_0a86a90(&g_177f750);
    RECON_ASSERTF(ret, "ret", COMMON_DRAWSCRIPT_INIT_FILE, "InitPlatform", 0x26,
                  "g_renderMgr.InitPlatform() failed!");
    ret = sub_0a86c10(&g_177f750);
    RECON_ASSERTF(ret, "ret", COMMON_DRAWSCRIPT_INIT_FILE, "InitPlatform", 0x29,
                  "g_renderMgr.InitPlatform2() failed!");
}

// @func 0x00010f30
// INFERRED: platform shutdown of the render manager (called from GameCloseInternal).
void sub_0010f30()
{
    sub_0a86ef0(&g_177f750);
}

// @func 0x00011070
// Login callback of the 'particle' and 'particle-shrub' packages.
static void sub_0011070(void* pPackage)
{
    sub_08cfd80(g_16970f0, pPackage, 0);
}

// @func 0x00011090
// Login callback of the 'misc-fx' package.
static void sub_0011090(void* pPackage)
{
    sub_0a33eb0(g_172e520, pPackage, 0);
    sub_0c18770(g_1a999a0, pPackage, false);
    sub_0c13e00(g_1a94480, pPackage);
    g_173f590->OnLogin(pPackage);
}

// @func 0x000110f0
// Login callback of the 'hud' package: waits until the script pointer 0x9353ed16 exists,
// then hands the package's +0x178 data to both loaders.
static void sub_00110f0(void* pPackage)
{
    if (!pPackage)
        return;
    while (!LookupPointerOrDefault(0x9353ed16, NULL))
        sub_0c823f0(1);
    void* pData = *(void**)((U8*)pPackage + 0x178);
    if (pData) {
        g_15ff120.Load(pData);
        Unk_HudLoader* pSecond = (Unk_HudLoader*)((U8*)&g_15ff120 + 0x5f0);
        pSecond->Load(*(void**)((U8*)pPackage + 0x178));
    }
}

static inline void Unk_AddWantLoad(const char* name, void (*fn)(void*))
{
    Unk_LoadRegistry* pRegistry = g_1524a70.field_40;
    WantLoadInfo info(name);
    info.m_flags = (info.m_flags & 0xf8) | 6;
    info.field_10 = (U64)fn;
    sub_0794650(pRegistry, &info);
}

// @func 0x00010f40
// INFERRED: game start-up: register the always-loaded packages, then finish start-up.
void sub_0010f40()
{
    Unk_AddWantLoad("particle", sub_0011070);
    Unk_AddWantLoad("particle-shrub", sub_0011070);
    Unk_AddWantLoad("misc-fx", sub_0011090);
    Unk_AddWantLoad("hud", sub_00110f0);
    sub_0b95fc0(sub_0b965d0());
    sub_07a0610(g_1524a70.field_48, false);
    if (!sub_09b32f0())
        sub_08b2c60(g_16942e0);
}
