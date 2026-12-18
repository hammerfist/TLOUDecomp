// data-loading.cpp
//
// TU 779, 14 functions, 0x7a5060 .. 0x7a6609.  Reconstructed by recon-level.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/level/data-loading.cpp
//
// Start-up and shutdown of the data-loading systems (file system, prefetcher, loading
// heap, package manager, name cache, load registry, level manager), the package
// resource-item login / logout callbacks handed to the package manager, and two
// programmer console commands (loadpackage / unloadpackage).
//
#include "unk/level.h"
#include "unk/msg.h"
#include "unk/ndlib-io.h"
#include "unk/ndlib-memory.h"
#include "unk/corelib-memory.h"
#include "../../corelib/memory/allocator-heap.h"

inline void* operator new(size_t, void* p) throw() { return p; }

// ---- provisional declarations (package-mgr.cpp, loadingheap.cpp, texture-mgr.cpp,
// material-table code; roles [I] from these call sites) ----
struct Unk_ResItem;                 // package resource item: +0x18 tag id, +0x1c type id [V]
struct Unk_PkgCallbackDesc          // passed to sub_0a50e30 [V layout]
{
    U32   m_allocContext;           // +0x00 size of context 0x4f
    U32   pad_04;
    U32 (*m_pGetFrame0)();          // +0x08 sub_07a5dc0
    U32 (*m_pGetFrame1)();          // +0x10 sub_07a5de0
    void* m_pFrameCounter;          // +0x18 g_1524a70.field_18 + 0x30
    void (*m_pOnPackage)(void*);    // +0x20 sub_07a5170
};
typedef U64  (*Unk_LoginTexFn)(void*, void*);
typedef void*(*Unk_PkgItemFn)(void*, void*);
// Package manager API (RequestPackage, sub_0a577b0, sub_0a57fd0, sub_0a57820, sub_0a58310,
// ReloadPackage, sub_0a580e0, Unk_Package::sub_0a5c4f0): unk/ndlib-io.h D.5 / D.8.
void   sub_0a50e30(Unk_PackageMgr* mgr, const Unk_PkgCallbackDesc* pDesc);  // init [I]
void   sub_0a50990(void* p, void* pPackage);
extern void* g_1754d60;
void   sub_0a4fc00(Unk_LoadingHeap* heap, U32 size0, U32 size1, const Unk_AllocContext* ctx0, U32 size2,
                   U32 size3, const Unk_AllocContext* ctx2);                 // init [I]
void   sub_0a5b5d0(Unk_PkgItemFn texLogout, Unk_PkgItemFn login, Unk_PkgItemFn logout);
extern U8 g_1820740[];               // texture manager (texture-mgr.cpp) [I]
U64    sub_0b06490(void* texMgr, void* a, void* list);
void*  sub_0c81090(size_t size, U32 align);
void   sub_0afdd40(Unk_MaterialTable* t, void* data);
bool   sub_0afdd50(Unk_MaterialTable* t, const char* name);
void   LoginMaterialTable(Unk_MaterialTable* t, U32 a);                     // 0xafefd0
static void*  PackageLoginResItem(void* pPackage, Unk_ResItem* pItem);
static void*  sub_07a5b90(void* pPackage, Unk_ResItem* pItem);
static U64    sub_07a5610(void* a, void* pList);
static U32    sub_07a5dc0();
static U32    sub_07a5de0();
static void   sub_07a5170(void* pPackage);
struct Unk_LoadRegistry;
void   sub_0792f20(Unk_LoadRegistry* r);
void   sub_0792f50(Unk_LoadRegistry* r, I32 maxLevels, I32 maxActors);
void   sub_0793060(Unk_LoadRegistry* r);
struct Unk_LevelMgrConfig { I32 field_00, field_04, field_08, field_0c, field_10, field_14; };   // level-mgr.cpp
void   sub_079eea0(Unk_LevelMgr* p, const Unk_LevelMgrConfig* pConfig);
void   sub_079f420(Unk_LevelMgr* p);

// Start-up configuration passed to sub_07a5190.  [V offsets]
struct Unk_DataLoadingConfig
{
    Unk_FsHookFn m_fsHook;      // +0x00 file system hook
    U32 field_08;               // +0x08 -> g_1524a70+0xb8 (pak number in paths)
    U32 field_0c;               // +0x0c -> g_1524a70+0xb0 (actor pak number)
    U32 field_10;               // +0x10 -> g_1524a70+0xbc (suffix of "ingame" packages)
    U32 field_14;               // +0x14 -> g_1524a70+0xc0
    I32 m_nameCacheEntries;     // +0x18
    I32 m_maxLevelWants;        // +0x1c
    I32 m_maxActorWants;        // +0x20
    I32 field_24;               // +0x24 level manager config +0x00 (+0x08 = this / 4)
    I32 field_28;               // +0x28 level manager config +0x04
    I32 field_2c;               // +0x2c level manager config +0x0c
    I32 field_30;               // +0x30 level manager config +0x10
    I32 field_34;               // +0x34 level manager config +0x14
    U16 field_38;               // +0x38 low byte: file system flag, also prefetcher; > 0xff: second flag
};

static inline U8* G(U32 off) { return (U8*)&g_1524a70 + off; }

// @func 0x007a5060
// $cmd::loadpackage: requests packages argv[1..argc-1], then warns that the command is
// for programmers only.
static void sub_07a5060(int argc, const char** argv)
{
    for (int i = 1; i < argc; ++i)
        RequestPackage(&g_1754d68, argv[i], 0);
    sub_0c84e70(3, "The loadpackage command is only for the use of programmers to test package loading, do not use it\n");
}

// @func 0x007a50e0
// $cmd::unloadpackage: releases packages argv[1..argc-1] that exist; prints the same
// warning (the loadpackage text, as compiled).
static void sub_07a50e0(int argc, const char** argv)
{
    for (int i = 1; i < argc; ++i) {
        void* pPackage = sub_0a577b0(&g_1754d68, argv[i]);
        if (pPackage != NULL)
            sub_0a57fd0(&g_1754d68, (Unk_Package*)pPackage);
    }
    sub_0c84e70(3, "The loadpackage command is only for the use of programmers to test package loading, do not use it\n");
}

// @func 0x007a5170
// Package-manager callback: forwards a package to the object at g_1754d60 when set.
void sub_07a5170(void* pPackage)
{
    if (g_1754d60 != NULL)
        sub_0a50990(g_1754d60, pPackage);
}

// @func 0x007a5190
// Start-up of data loading: g_1524a70 pak numbers, file system, prefetcher, loading
// heap (contexts 0x43/0x44 and 0x97/0x98; 0x97 only when game byte +0x2e7e is set),
// package item callbacks, package manager, then in heap 0x48 the name cache
// (g_1524a70.field_50; its size also stored in game object +0x2f68) and in heap 0x45
// the load registry (g_1524a70+0x40) and the level manager (g_1524a70.field_48).
void sub_07a5190(const Unk_DataLoadingConfig* pCfg)
{
    *(U32*)G(0xb0) = pCfg->field_0c;
    *(U32*)G(0xb8) = pCfg->field_08;
    *(U32*)G(0xbc) = pCfg->field_10;
    *(U32*)G(0xc0) = pCfg->field_14;
    sub_0a59e90(&g_1743038, (U8)pCfg->field_38 != 0, pCfg->field_38 > 0xff, pCfg->field_08, pCfg->field_0c,
                pCfg->field_14, pCfg->m_fsHook);
    sub_0a4b690(&g_1525260, &g_1743038, &g_1754d68, (const char*)Unk_GetGameIface() + 0x1998,
                (U8)pCfg->field_38);

    U32 size43 = (U32)sub_0c7d010(0x43);
    U32 size44 = (U32)sub_0c7d010(0x44);
    Unk_AllocContext ctx43;
    sub_0c7d090(&ctx43, 0x43);
    U32 size97 = 0;
    if (((const U8*)Unk_GetGameIface())[0x2e7e] != 0)
        size97 = (U32)sub_0c7d010(0x97);
    U32 size98 = (U32)sub_0c7d010(0x98);
    Unk_AllocContext ctx97;
    sub_0c7d090(&ctx97, 0x97);
    Unk_AllocContext c43 = ctx43, c97 = ctx97;
    sub_0a4fc00(&g_1754c10, size43, size44, &c43, size97, size98, &c97);
    sub_0a5b5d0((Unk_PkgItemFn)sub_07a5610, (Unk_PkgItemFn)PackageLoginResItem, (Unk_PkgItemFn)sub_07a5b90);

    Unk_PkgCallbackDesc desc;
    desc.m_allocContext = (U32)sub_0c7d010(0x4f);
    desc.m_pGetFrame0 = sub_07a5dc0;
    desc.m_pGetFrame1 = sub_07a5de0;
    desc.m_pFrameCounter = (U8*)g_1524a70.field_18 + 0x30;
    desc.m_pOnPackage = sub_07a5170;
    sub_0a50e30(&g_1754d68, &desc);

    {
        void* mem = sub_0c7cf50(0x48, "", 0, "");
        U64 size = sub_0c7d010(0x48);
        AllocatorHeap heap(NULL);
        heap.sub_0c7ec20(mem, size);
        PushAllocator((Unk_Allocator*)&heap, "", 0, "");
        Unk_StringCache* pCache = new Unk_StringCache();
        pCache->sub_0bfd9e0(pCfg->m_nameCacheEntries, (I32)size - 0x68, "", 0, "");
        g_1524a70.field_50 = pCache;
        *(I32*)((U8*)Unk_GetGameIface() + 0x2f68) = pCache->m_cacheSize;
        PopAllocator();
    }
    {
        void* mem = sub_0c7cf50(0x45, "", 0, "");
        U64 size = sub_0c7d010(0x45);
        AllocatorHeap heap(NULL);
        heap.sub_0c7ec20(mem, size);
        PushAllocator((Unk_Allocator*)&heap, "", 0, "");
        Unk_LoadRegistry* pReg = (Unk_LoadRegistry*)operator new(0x50);
        sub_0792f20(pReg);
        sub_0792f50(pReg, pCfg->m_maxLevelWants, pCfg->m_maxActorWants);
        *(Unk_LoadRegistry**)G(0x40) = pReg;

        // Inlined level-manager constructor.  [V stores]
        U8* m = (U8*)operator new(0x85270);
        memset(m + 0x08, 0, 0x68);   // +0x08 .. +0x70
        new (m + 0xd0) StringIdSelection();
        for (U32 i = 0; i < 0x100; ++i)            // background data blocks: self-linked headers
            *(U8**)(m + 0x110 + i * 0x808) = m + 0x118 + i * 0x808;
        memset(m + 0x80910, 0, 0x20);
        for (U32 i = 0; i < 0x100; ++i)            // mini background data blocks
            *(U8**)(m + 0x80930 + i * 0x48) = m + 0x80938 + i * 0x48;
        memset(m + 0x85130, 0, 0x20);
        *(U32*)(m + 0x8515c) = 0;
        new (m + 0x85160) AllocatorHeap(NULL);
        *(U64*)m = 0;
        *(U32*)(m + 0x78) = 0;
        *(U32*)(m + 0x100) = 0;
        *(U32*)(m + 0x104) = 0;
        *(U16*)(m + 0x85260) = 0;
        *(U64*)(m + 0x90) = 0;
        *(U64*)(m + 0x98) = 0;
        *(U32*)(m + 0xa0) = 0;
        *(U64*)(m + 0xa8) = 0;
        *(U64*)(m + 0xb0) = 0;
        *(U64*)(m + 0xb8) = 0;
        *(U64*)(m + 0xc0) = 0;
        *(U8*)(m + 0xc8) = 0;
        *(U64*)(m + 0x85150) = 0;
        *(U64*)(m + 0x85158) = 0;
        memset(m + 0x85263, 0, 8);
        Unk_LevelMgrConfig cfg;
        cfg.field_00 = pCfg->field_24;
        cfg.field_04 = pCfg->field_28;
        cfg.field_08 = pCfg->field_24 / 4;
        cfg.field_0c = pCfg->field_2c;
        cfg.field_10 = pCfg->field_30;
        cfg.field_14 = pCfg->field_34;
        sub_079eea0((Unk_LevelMgr*)m, &cfg);
        g_1524a70.field_48 = (Unk_LevelMgr*)m;
        PopAllocator();
    }
}

// @func 0x007a5610
// Package texture callback: forwards a non-NULL item list to the texture manager.
U64 sub_07a5610(void* a, void* pList)
{
    // Q14: the NULL path returns the list pointer itself (mov rax, rsi before the test).
    U64 r = (U64)pList;
    if (pList != NULL)
        r = sub_0b06490(g_1820740, a, pList);
    return r;
}

// @func 0x007a5dc0
// Frame number (g_1524a70.field_18 +0x130).
U32 sub_07a5dc0()
{
    return *(const U32*)((const U8*)g_1524a70.field_18 + 0x130);
}

// @func 0x007a5de0
// Identical to sub_07a5dc0 (second callback slot).
U32 sub_07a5de0()
{
    return *(const U32*)((const U8*)g_1524a70.field_18 + 0x130);
}

// @func 0x007a5e00
// Shutdown, the reverse of sub_07a5190.
void sub_07a5e00()
{
    sub_079f420(g_1524a70.field_48);
    U8* m = (U8*)g_1524a70.field_48;
    if (m != NULL) {
        ((AllocatorHeap*)(m + 0x85160))->AllocatorHeap::~AllocatorHeap();
        operator delete(m);
    }
    g_1524a70.field_48 = NULL;
    Unk_LoadRegistry* pReg = *(Unk_LoadRegistry**)G(0x40);
    sub_0793060(pReg);
    pReg = *(Unk_LoadRegistry**)G(0x40);
    if (pReg != NULL)
        operator delete(pReg);
    *(Unk_LoadRegistry**)G(0x40) = NULL;
    g_1524a70.field_50->sub_0bfd990();
    delete g_1524a70.field_50;
    g_1524a70.field_50 = NULL;
    sub_0a57820(&g_1754d68);
    sub_0a4ba50(&g_1525260);
    sub_0a5a400(&g_1743038);
    sub_0a43220();
}

// @func 0x007a5eb0
// Loads the material table of package `name` (item type 0x563c97e7): reloads it when
// the package is in state 0xb, else loads it now; NULL on failure.
Unk_MaterialTable* sub_07a5eb0(const char* name)
{
    void* pPackage;
    if (sub_0a58310(&g_1754d68, name) == 0xb) {
        pPackage = sub_0a577b0(&g_1754d68, name);
        if (pPackage == NULL || !ReloadPackage(&g_1754d68, (Unk_Package*)pPackage))
            return NULL;
    } else {
        pPackage = sub_0a580e0(&g_1754d68, name, 0);
        if (pPackage == NULL)
            return NULL;
    }
    U8* pItem = (U8*)((Unk_Package*)pPackage)->sub_0a5c4f0(0x563c97e7);
    if (pItem == NULL)
        return NULL;
    Unk_MaterialTable* t = (Unk_MaterialTable*)sub_0c81090(0x30, 0x10);
    *(U8*)t = 0;                         // INFERRED: byte store [V]
    t->count = 0;
    t->entries = NULL;
    *(U64*)((U8*)t + 0x10) = 0;
    *(U64*)((U8*)t + 0x18) = 0;
    sub_0afdd40(t, pItem + 0x20);
    while (!sub_0afdd50(t, name)) {
    }
    LoginMaterialTable(t, *(const U32*)((const U8*)pPackage + 0xc0));
    return t;
}

// @func 0x007a6020
// Resource item type id -> item kind (0 = unknown).  The ids are string ids of the
// item type names (texts UNRESOLVED).
I32 sub_07a6020(StringId32 type)
{
    switch (type) {
    case 0xc605ed73u: return 1;
    case 0xa584ae42u: return 2;
    case 0x45d07c95u: return 3;
    case 0xe6698315u: return 4;
    case 0xcc12811du: return 5;
    case 0xf908aab8u: return 6;
    case 0x00427ad8u: return 7;
    case 0x82336813u: return 8;
    case 0x5cca4e9du: return 9;
    case 0x8f4e9f90u: return 10;
    case 0xcbb26dc9u: return 11;
    case 0x4b60b220u: return 12;
    case 0x1911be80u: return 13;
    case 0xc2a8d382u: return 14;
    case 0x7706beccu: return 15;
    case 0x9d7ce4feu: return 16;
    case 0xc91d610cu: return 17;
    case 0xaca040dcu: return 18;
    case 0xdb154d4au: return 19;
    case 0x563c97e7u: return 20;
    case 0x0d87a770u: return 21;
    case 0x710fd62bu: return 22;
    case 0x6ee91502u: return 23;
    case 0x63aa33dbu: return 24;
    case 0xe83d6718u: return 25;
    case 0xd97f2c44u: return 26;
    case 0x98ee0347u: return 27;
    case 0x628b8ad6u: return 28;
    case 0xe621d592u: return 29;
    case 0x24a461acu: return 30;
    case 0x4019c3b7u: return 31;
    case 0xa0c08245u: return 32;
    case 0x215902efu: return 33;
    case 0x02a60b56u: return 34;
    case 0xe278888du: return 35;
    case 0x47ccb7bfu: return 36;
    case 0x84778f1fu: return 37;
    case 0xd35d68ceu: return 38;
    case 0x82f0faddu: return 39;
    case 0xbee196dfu: return 40;
    case 0x6e0c22d6u: return 41;
    case 0x6d1fbc6eu: return 42;
    case 0xbe7079a4u: return 43;
    case 0x858a3754u: return 44;
    case 0xdd7f3f25u: return 46;
    case 0x4c7fa496u: return 47;
    case 0x97e2fd35u: return 48;
    case 0x87c01b86u: return 49;
    case 0x0dc1f1a5u: return 50;
    case 0xd435290du: return 51;
    case 0x97b3c09au: return 52;
    case 0x66651d19u: return 53;
    case 0x4d3bdd98u: return 54;
    case 0xbec48e36u: return 55;
    case 0xd03c19fcu: return 58;
    case 0x7358a490u: return 59;
    case 0x413c824fu: return 60;
    case 0x9aa1dbecu: return 61;
    case 0xe1b4938du: return 62;
    case 0xe089d843u: return 63;
    }
    return 0;
}

// @func 0x007a65a0
// Three-way compare of two U32 (qsort-style: -1 / 0 / 1).
static int sub_07a65a0(const U32* a, const U32* b)
{
    if (*a > *b)
        return 1;
    return *a < *b ? -1 : 0;
}

// ---- static initialiser: console command registrars (bytes 0x16443c0 / 0x16443c1) ----
struct Unk_CmdRegistrar_7a65c0 {
    Unk_CmdRegistrar_7a65c0(const char* name, void (*handler)(int, const char**))
    {
        sub_09ada40(this, name, (Unk_CmdHandler)handler, NULL, true);
    }
};

// @func 0x007a65c0 sym=_GLOBAL__sub_I_data_loading.cpp
static Unk_CmdRegistrar_7a65c0 g_16443c0("loadpackage", sub_07a5060);
static Unk_CmdRegistrar_7a65c0 g_16443c1("unloadpackage", sub_07a50e0);


#include "unk/anim-layer.h"
#include "unk/ndlib-water.h"
#include <stdlib.h>

struct Unk_AnimStreamBuffer;
struct Unk_NameTable;
struct Unk_179f608;
struct Unk_TexDictMgr;
struct Unk_TexDict;
struct Unk_Cutscene;
struct Unk_AnimSkelInfo;
extern Unk_TexDictMgr g_17aaa40;
extern Unk_179f608 g_179f608;
bool LoginResItem(Level*,I32,void*,void**);
bool LogoutResItem(Level*,I32,void*,void**);
void LoginCutscene(Unk_Cutscene*);
void sub_075cf10(Unk_Cutscene*);
void sub_09b9a10(Unk_AnimStreamBuffer*);
void sub_09b9ca0(Unk_AnimStreamBuffer*);
void RegisterTable(Unk_NameTable*);
void RemoveTable(Unk_NameTable*);
void sub_0aaf250(Unk_179f608*,const void*);
void sub_0aaf260(Unk_179f608*,const void*);
void Login(Unk_TexDictMgr*,Unk_Package*,Unk_TexDict*);
void Logout(Unk_TexDictMgr*,Unk_TexDict*);
void sub_09f46a0(void*,void*);
void LoginArtGroup(Unk_AnimArtGroup*,U32);
void sub_09d7700(Unk_AnimArtGroup*);
Unk_AnimSkelInfo* sub_09d13b0(U32);
void LoginSkeleton(Unk_ArtSkel*,const char*);
void sub_09d1890(Unk_ArtSkel*,const char*);
void LoginRagdoll(const void*,const char*);
bool HavokLoginRagdoll(void*,const char*);
void sub_08eb220(const void*);
void sub_08f99c0(void*,const char*);
void* sub_0c810b0(size_t,U32);

struct ArtList779 {
    const char* name;
    I32 count;
    U32 id;
    Unk_AnimArtGroup* groups;
};
template<class T> static T& at779(void* p,int n) {return *(T*)((U8*)p+n);}
static void groups779(Unk_ResItem* item,int mode,U32 skeleton=0) {
    for (I32 i=0;i<at779<I32>(item,0x24);++i) {
        auto& list=at779<ArtList779*>(item,0x30)[i];
        if (!mode) list.id=StringToStringId(list.name,true);
        for (I32 j=0;j<list.count;++j) {
            auto g=list.groups+j;
            if (mode>0) LoginArtGroup(g,skeleton);
            else if (mode<0) sub_09d7700(g);
            else {
                // Compact the named entries and sort the resulting lookup table.
                I32 count=0;
                for (I32 k=0;k<g->m_numEntries;++k)
                    if (U32(g->m_pEntries[k].m_00)) ++count;
                auto entries=count?(Unk_AnimArtGroupEntry*)sub_0c810b0(count*16,8):nullptr;
                at779<I32>(g,0)=count;
                at779<Unk_AnimArtGroupEntry*>(g,8)=entries;
                int next=0;
                for (I32 k=0;k<g->m_numEntries;++k) {
                    auto& src=g->m_pEntries[k];
                    if (U32(src.m_00)) entries[next++]={U32(src.m_00),src.m_ppItem};
                }
                qsort(entries,next,16,(int(*)(const void*,const void*))sub_07a65a0);
            }
        }
    }
}
// The package callbacks are used for their side effects. Keep the existing
// pointer-returning declarations for the registration table.

// @func 0x007a5630
void* PackageLoginResItem(void* package,Unk_ResItem* item) {
    auto pkg=(Unk_Package*)package;
    int type=sub_07a6020(item->field_1c);
    auto owner=(Level*)pkg->field_028;
    if (owner && LoginResItem(owner,type,pkg,(void**)item)) return nullptr;
    void* data=item+1;
    auto counts=(U16*)pkg->field_030;
    auto name=pkg->field_040;
    switch (type) {
    case 5:
        RECON_ASSERT(false,"false",".\\gamelib/level/data-loading.cpp","PackageLoginResItem",0x145);
        break;
    case 10: pkg->field_018=(Unk_PkgHashTable*)item; break;
    case 15: LoginCutscene((Unk_Cutscene*)item); break;
    case 16: groups779(item,0); break;
    case 39:
        sub_0c84610(6);
        sub_0c84a70("Got unknown tag '%s'\n",(const char*)item->field_00);
        break;
    case 42:
        at779<char*>(item,0x38)=name;
        if (auto art=pkg->sub_0a5c560(0x9d7ce4fe)) groups779(art,1,at779<U32>(item,0x40));
        if (counts) ++counts[0];
        break;
    case 43: {
        auto art=pkg->sub_0a5c560(0x9d7ce4fe);
        auto rag=at779<void*>(item,0x48);
        if (rag) {
            RECON_ASSERT(at779<I32>(item,32)>=9,"pArtItemSkel->m_versionNumber >= 9",
                         ".\\gamelib/level/data-loading.cpp","PackageLoginResItem",0x12a);
            if (sub_09d13b0(at779<U32>(item,0x50))) LoginRagdoll(rag,name);
            else LoginSkeleton((Unk_ArtSkel*)item,name);
            HavokLoginRagdoll(rag,(const char*)art->field_00);
            if (counts) ++counts[4];
        } else LoginSkeleton((Unk_ArtSkel*)item,name);
        if (counts) ++counts[1];
        break;
    }
    case 51: sub_09b9a10((Unk_AnimStreamBuffer*)data); break;
    case 52: RegisterTable((Unk_NameTable*)data); break;
    case 54: sub_0aaf250(&g_179f608,data); break;
    case 62: Login(&g_17aaa40,pkg,(Unk_TexDict*)data); break;
    }
    return nullptr;
}

// @func 0x007a5b90
void* sub_07a5b90(void* package,Unk_ResItem* item) {
    auto pkg=(Unk_Package*)package;
    int type=sub_07a6020(item->field_1c);
    auto owner=(Level*)pkg->field_028;
    if (owner && LogoutResItem(owner,type,pkg,(void**)item)) return nullptr;
    void* data=item+1;
    switch (type) {
    case 10: pkg->field_018=nullptr; break;
    case 15: sub_075cf10((Unk_Cutscene*)item); break;
    case 16: groups779(pkg->sub_0a5c560(0x9d7ce4fe),-1); break;
    case 37: g_waterMgr.sub_0c17a80((Unk_WaterPack*)data); break;
    case 43:
        if (auto rag=at779<void*>(item,0x48)) {
            sub_08eb220(rag);
            auto art=pkg->sub_0a5c560(0x9d7ce4fe);
            sub_08f99c0(rag,(const char*)art->field_00);
        }
        sub_09d1890((Unk_ArtSkel*)item,pkg->field_040);
        break;
    case 51: sub_09b9ca0((Unk_AnimStreamBuffer*)data); break;
    case 52: RemoveTable((Unk_NameTable*)data); break;
    case 54: sub_0aaf260(&g_179f608,data); break;
    case 55: sub_09f46a0(data,pkg->field_040); break;
    case 62: Logout(&g_17aaa40,(Unk_TexDict*)data); break;
    }
    return nullptr;
}
