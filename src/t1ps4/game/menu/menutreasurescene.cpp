// t1ps4/src/game/menu/menutreasurescene.cpp (TU 375, 0x2fcc20..0x301345, 26 functions).
// Path: the assert file string 'c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/menu/
// menutreasurescene.cpp' (RegisterToFgDrawMgr 0x2fd150, 0x2fd2c1, 0x2fd2fd).
// Reconstruction by o55-gmenu-1.
//
// The menu "treasure scene": a 3D model (mesh 'lake-ellie-backpack-hud' by default) drawn in the
// menus through the foreground draw manager, with two render cameras, an animated rotation and a
// queue of 0x28-byte requests.  The object (0x1740 bytes, vtable vt_14a7f10, a script observer) is
// allocated, cleared and constructed inline by TU 382 (sub_031aff0 0x31b07b..0x31b1e3), which keeps
// it at +0x60 of the menu host g_158d680 and calls sub_02fcc20 to initialise it; most entry points
// are reached through one-line menu-host wrappers in TU 382 (0x31be40..0x31bff0).  The class has no
// type-registration record: Unk_14a7f10 (by vtable).  Names: RegisterToFgDrawMgr (assert function
// name), FgInstance::SetBones (inline of fg-instance.h emitted here, assert text).  Every other role
// is INFERRED.
//
#include "unk/sfx-process.h"
#include "unk/process.h"
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <math.h>

#include "unk/anim-layer.h"      // Unk_AnimData, Unk_AnimMgr, AllocateAnimData, sub_09cb420, sub_09f9460
#include "unk/assert.h"
#include "unk/camera.h"          // g_181a770
#include "unk/corelib-memory.h"  // operator new[](size, const Unk_AllocContext*)
#include "unk/game-cover.h"      // Unk_CoverList ('ListArray')
#include "unk/game-net.h"        // g_158d680, sub_03145e0, sub_031bfe0
#include "unk/foreground.h"      // g_17a8d00
#include "unk/gamelib-script.h"  // sub_079f6c0
#include "unk/level.h"           // Level, sub_079bb70
#include "unk/ndlib-io.h"        // g_179f820, g_1520720
#include "unk/ndlib-util.h"      // StringToStringId, sub_09b1e60, sub_09b1f00
#include "unk/render.h"          // FgInstance, SetupCamera, Unk_RenderCamera, Unk_ConstBuffer40
#include "unk/script.h"          // LookupPointer, sub_0bba720
#include "unk/simd-vec.h"
#include "unk/startup.h"         // PushAllocator, PopAllocator, g_156a480, g_1524a70, g_177f750
#include "../../../shared/corelib/memory/allocator-heap.h"   // AllocatorHeap

#define MENU_TREASURE_SCENE_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/menu/menutreasurescene.cpp"

// ---------------------------------------------------------------------------
// Script observer base (script-manager.cpp, TU 1372): the same file-local copy as
// gesture-util.cpp's and ai-process.cpp's (no shared declaration exists yet; see the report).
// ---------------------------------------------------------------------------
struct Unk_ScriptObserverArg
{
    uint32_t m_value;
    Unk_ScriptObserverArg() {}
    Unk_ScriptObserverArg(const Unk_ScriptObserverArg& o) : m_value(o.m_value) {}
};
class Unk_ScriptObserver
{
public:
    Unk_ScriptObserver(const char* file, uint32_t line, const char*, uint32_t key)
        : m_next(NULL), m_prev(NULL), m_key(key), m_file(file), m_line(line) {}
    virtual ~Unk_ScriptObserver() {}
    virtual void vf_10(uint32_t a, uint32_t b, uint32_t key, uint64_t d, uint64_t e,
                       Unk_ScriptObserverArg arg);
    virtual void vf_18(uint32_t a, uint32_t b, uint32_t key, uint64_t d, uint64_t e, uint64_t f,
                       uint64_t g, Unk_ScriptObserverArg arg);
    virtual void vf_20(uint32_t a, uint32_t b, uint32_t key, uint64_t d, Unk_ScriptObserverArg arg);
    virtual void vf_28(uint32_t a, Unk_ScriptObserverArg arg);
    virtual void vf_30(uint32_t a, Unk_ScriptObserverArg arg, I64 delta, uintptr_t lo, uintptr_t hi);
    virtual void vf_38(uint32_t a, Unk_ScriptObserverArg arg);

    Unk_ScriptObserver* m_next;    // +0x08
    Unk_ScriptObserver* m_prev;    // +0x10
    uint32_t            m_key;     // +0x18
    const char*         m_file;    // +0x20
    uint32_t            m_line;    // +0x28
};

// ---------------------------------------------------------------------------
// File-local views (no other reconstructed TU touches these yet).
// ---------------------------------------------------------------------------

// Settings block reached through LookupPointer(0x9353ed16) +0x5e8 (stored at +0x16b8 by
// sub_031bfe0).  Only the floats read here [V 0x2fe380..0x2fe5b1]; roles UNRESOLVED.
struct Unk_TreasureSceneSettings
{
    uint8_t pad_000[0x504];
    float m_504, m_508, m_50c;
    float   m_510;   // +0x510 [V 0x2fe38f]
    float   m_514;   // +0x514 [V 0x2fe3a7] divisor of the +0x1e4.. rates
    float   m_518;   // +0x518 [V 0x2fe5b1]
    float   m_51c;   // +0x51c [V 0x2fe577]
    float   pad_520;
    float   m_524;   // +0x524 [V 0x2fe3c3]
    float   m_528;   // +0x528 [V 0x2fe3bb]
    float m_52c, m_530, m_534, m_538, m_53c, m_540, m_544, m_548, m_54c;
};

// Queued request, 0x28 bytes (stride [V 0x2fdb07]); fields from sub_02fd9d0's arguments.
struct Unk_TreasureSceneItem
{
    const char* m_name;    // +0x00 [V 0x2fdb0b] non-empty string (TU 382 wrapper 0x31be40 tests it)
    bool        m_08;      // +0x08 [V]
    uint32_t    m_0c;      // +0x0c [V]
    uint32_t    m_10;      // +0x10 [V]
    float       m_14[4];   // +0x14 [V]
};

// Block at +0x260 (0x3c bytes: cleared with two overlapping 32-byte stores [V 0x2fcde0]).
struct Unk_TreasureScene260
{
    float   m_00;          // +0x00 [V] 1.0
    float   m_04;          // +0x04 [V] 1.0
    float   m_08;          // +0x08 [V] 1.0
    uint8_t pad_0c[0x0c];
    float   m_18;          // +0x18 [V] 0.0
    float   m_1c;          // +0x1c [V] -0.998752356
    float   m_20;          // +0x20 [V] 0.049937617 (with m_1c a unit vector)
    uint8_t pad_24[0x10];
    float   m_34;          // +0x34 [V] 10.0
    float   m_38;          // +0x38 [V] 1.0
};

// Object at +0x2a0 (0xa0 bytes cleared [V 0x2fce33..0x2fce53]) linked into the +0x340 list
// (sub_0a60830 writes its +0x88 / +0x90 links).
struct Unk_TreasureScene2a0
{
    uint8_t               pad_00[0x1c];
    uint32_t              m_1c;    // +0x1c [V] 1
    uint8_t               pad_20[0x28];
    Unk_TreasureScene260* m_48;    // +0x48 [V] &owner->m_260
    uint8_t               pad_50[0x50];
};

// Bone transform (0x30 bytes, rows of an identity 3x4) built for the instance [V 0x3010c2].
struct Unk_TreasureBone
{
    Unk_Vec4 m_row[3];
    Unk_TreasureBone()
    {
        m_row[0] = _mm_setr_ps(1.0f, 0.0f, 0.0f, 0.0f);
        m_row[1] = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
        m_row[2] = _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f);
    }
};

// Mesh resource fields read here (anim-layer.h's Unk_MeshRes declares only +0x00).
struct Unk_TreasureMeshRes
{
    uint8_t  pad_00[0x20];
    uint64_t m_prototypeId;   // +0x20 [N 'pArtItemGeo->m_prototypeId'] [V 0x2fd2e3]
    uint32_t m_skelId;        // +0x28 [V 0x2fcfb6] skeleton id for sub_09d13b0
};

// ---------------------------------------------------------------------------
// The scene object: vtable vt_14a7f10 (8 slots: 0x301330, 0x301340, 0x2de60, 0x17f00, 0x2de70,
// 0x2fcf30, 0x56680, 0x17f20; the base defaults live in other TUs), 0x1740 bytes [V 0x31b009].
// ---------------------------------------------------------------------------
class Unk_14a7f10 : public Unk_ScriptObserver
{
public:
    virtual ~Unk_14a7f10();
    virtual void vf_28(uint32_t a, Unk_ScriptObserverArg arg);

    void      sub_02fcc20();
    void      RegisterToFgDrawMgr(const char* pMeshName);
    void      sub_02fd3f0();
    Unk_Mat44 sub_02fd4c0() const;
    void      sub_02fd990();
    void      sub_02fd9d0(const char* pName, bool b, uint32_t c, uint32_t d,
                          float f0, float f1, float f2, float f3);
    void      sub_02fdb60(bool b);
    void      sub_02fdbb0();
    void      sub_02fdc90();
    void      sub_02fe380();
    void      sub_02fe450();
    void      sub_02fe540();
    void      sub_02fe590();
    void      sub_02fe5d0();
    bool      sub_0300680() const;
    void      sub_03006b0();
    void      sub_0300e70();
    bool      sub_0300f40() const;
    bool      sub_0300f50() const;
    void      sub_0300f60(void* pCtx);

    uint32_t                             pad_2c;     // +0x2c (base tail)
    uint32_t                             m_state;    // +0x30 [V] 0..4
    uint32_t                             pad_34;
    Unk_CoverList<Unk_TreasureSceneItem> m_list;     // +0x38 'ListArray' [N]
    const char*                          m_name;     // +0x48 [V] mesh / level name
    bool                                 m_50;       // +0x50 [V] selects camera m_13f0 over m_1160
    uint8_t                              pad_51[3];
    uint32_t                             m_54, m_58;
    float                                m_5c;       // +0x5c [V] degrees [I]
    float                                m_60;       // +0x60
    float                                m_64;       // +0x64
    float                                m_68;  // uniform scale [V 0x2fdf8a]
    uint32_t                             pad_6c;
    Unk_Mat44                            m_70;       // +0x70 [V] rotation (sub_02fdbb0)
    Unk_Mat44                            m_b0;       // +0xb0 [V]
    Unk_Mat44                            m_f0;       // +0xf0 [V]
    Unk_Mat44                            m_130;      // +0x130 [V]
    Unk_Mat44                            m_170;      // +0x170 [V]
    float                                m_1b0[6];   // +0x1b0 [V] sub_02fe380 / sub_02fe450
    float                                m_1c8, m_1cc;
    float                                m_1d0, m_1d4;
    float                                m_1d8, m_1dc;
    float                                m_1e0;      // +0x1e0 [V]
    float                                m_1e4;
    float                                m_1e8;
    float                                m_1ec;
    float                                m_1f0;
    float                                m_1f4;
    float                                m_1f8;
    float                                m_1fc;
    float                                m_200;
    float                                m_204;
    float                                m_208;
    float                                m_20c;
    float                                m_210;
    uint8_t                              pad_214[0x4c];
    Unk_TreasureScene260                 m_260;      // +0x260
    uint32_t                             pad_29c;
    Unk_TreasureScene2a0                 m_2a0;      // +0x2a0
    uint8_t                              m_340[0xe18];   // +0x340 list (sub_0a60780 / sub_0a60830)
    uint64_t                             m_1158;     // +0x1158 [V] memory bound to a temporary heap (4 bytes)
    Unk_RenderCamera                     m_1160;     // +0x1160 [V] SetupCamera
    uint8_t                              pad_cam0[0x290 - sizeof(Unk_RenderCamera)];
    Unk_RenderCamera                     m_13f0;     // +0x13f0 [V] SetupCamera
    uint8_t                              pad_cam1[0x290 - sizeof(Unk_RenderCamera)];
    float                                m_1680;     // +0x1680 [V] 1.0
    float                                m_1684;     // +0x1684 [V] 1.0
    int32_t                              m_1688;     // +0x1688 [V] start tick of the rotation [I]
    uint32_t                             pad_168c;
    Unk_AnimData*                        m_1690;     // +0x1690 'm_pAnimData' [N]
    FgInstance*                          m_1698;     // +0x1698 'm_pInstance' [N]
    uint8_t*                             m_16a0;     // +0x16a0 [V] 0x1800-byte heap buffer
    bool                                 m_16a8;     // +0x16a8 [V] instance hidden [I]
    uint8_t                              pad_16a9[3];
    int32_t                              m_16ac;     // +0x16ac [V] -1, 0, 1
    bool                                 m_16b0;     // +0x16b0 [V]
    uint8_t                              pad_16b1[7];
    Unk_TreasureSceneSettings*           m_16b8;     // +0x16b8 [V] (sub_031bfe0)
    Unk_ConstBuffer40                    m_16c0;     // +0x16c0 [V] (ctor 0xb62020 in TU 382)
    float                                m_1700;     // +0x1700 [V] 1.0
    uint32_t                             pad_1704;
    Unk_FgDrawResult                     m_1708;     // +0x1708 [V] sub_0ad39f0 result
    uint32_t                             pad_1724;
    int64_t                              m_1728;     // +0x1728 [V] frame number, -1 = none
    bool                                 m_1730;     // +0x1730 [V]
    uint8_t                              pad_1731[0xf];
};
static_assert(offsetof(Unk_14a7f10, m_state) == 0x30, "layout");
static_assert(offsetof(Unk_14a7f10, m_70) == 0x70, "layout");
static_assert(offsetof(Unk_14a7f10, m_260) == 0x260, "layout");
static_assert(offsetof(Unk_14a7f10, m_340) == 0x340, "layout");
static_assert(offsetof(Unk_14a7f10, m_1160) == 0x1160, "layout");
static_assert(offsetof(Unk_14a7f10, m_13f0) == 0x13f0, "layout");
static_assert(offsetof(Unk_14a7f10, m_1680) == 0x1680, "layout");
static_assert(offsetof(Unk_14a7f10, m_16c0) == 0x16c0, "layout");
static_assert(offsetof(Unk_14a7f10, m_1708) == 0x1708, "layout");
static_assert(offsetof(Unk_14a7f10, m_1730) == 0x1730, "layout");
static_assert(sizeof(Unk_14a7f10) == 0x1740, "size");

// u32 at +0x10 of the const buffer [V 0x2fd437].
static inline uint32_t TreasureCbIndex(const Unk_ConstBuffer40& cb)
{
    return *(const uint32_t*)&cb.m_data[0x10];
}

// float at g_179f820 +0x18 (ndlib-io.h's Unk_179f820 keeps it in pad_10) [V 0x2fcd2b, 0x2fd939];
// aspect ratio [I] (compared with 4/3 in sub_02fd4c0).
static inline float TreasureScreenAspect()
{
    return *(const float*)((const uint8_t*)&g_179f820 + 0x18);
}

// fg-instance.h inline GetNumBones (m_meshInstance) [V 0x3012a3].
static inline uint32_t TreasureNumBones(const FgInstance* pInst)
{
    return pInst->m_288 ? pInst->m_288->m_numBones : 0;
}

// Row-vector times matrix, the inlined product of every matrix multiply here [V 0x2fd4f0].
static inline __m128 TreasureMulRow(__m128 r, const Unk_Mat44& m)
{
    __m128 v = _mm_add_ps(_mm_mul_ps(m.row[0].m, UnkV_Splat0(r)), _mm_mul_ps(UnkV_Splat1(r), m.row[1].m));
    v = _mm_add_ps(_mm_mul_ps(UnkV_Splat2(r), m.row[2].m), v);
    return _mm_add_ps(_mm_mul_ps(UnkV_Splat3(r), m.row[3].m), v);
}
static inline Unk_Mat44 TreasureMul(const Unk_Mat44& a, const Unk_Mat44& b)
{
    Unk_Mat44 r;
    r.row[0] = TreasureMulRow(a.row[0].m, b);
    r.row[1] = TreasureMulRow(a.row[1].m, b);
    r.row[2] = TreasureMulRow(a.row[2].m, b);
    r.row[3] = TreasureMulRow(a.row[3].m, b);
    return r;
}

// Settings pointer: *(LookupPointer(0x9353ed16) +0x5e8) is a pointer to it [V 0x2fcc44].
static inline void* TreasureSettingsPtr()
{
    const uint8_t* p = (const uint8_t*)LookupPointer(0x9353ed16);
    return **(void* const* const*)(p + 0x5e8);
}

// @func 0x002fcc20
// Initialise (called once by TU 382 right after the inline constructor).
void Unk_14a7f10::sub_02fcc20()
{
    sub_0bba720(this);
    sub_031bfe0(g_158d680 + 0x10, TreasureSettingsPtr());

    m_1690 = NULL;
    m_1698 = NULL;
    m_16ac = -1;
    m_list.Alloc(4);
    m_name = "lake-ellie-backpack-hud";
    m_state = 0;
    m_1684 = 1.0f;
    m_1680 = 1.0f;
    m_70.row[0] = _mm_setr_ps(1.0f, 0.0f, 0.0f, 0.0f);
    m_70.row[1] = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
    m_70.row[2] = _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f);
    m_70.row[3] = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);

    {
        Unk_Vec4f pos = {{0.0f, 0.0f, -0.75f, 0.0f}};
        Unk_Vec4f dir = {{0.0f, 0.0f, 1.0f, 0.0f}};
        SetupCamera(&m_13f0, &pos, &dir, false, 0.1f, 100.0f, 1.0470928f, 1.0f / TreasureScreenAspect());
        sub_0aa8850(&m_13f0);
    }
    {
        // w holds y: INFERRED a three-component point whose unused lane the compiler filled.
        Unk_Vec4f pos = {{0.25f, 0.04f, -1.0f, 0.04f}};
        Unk_Vec4f dir = {{0.0f, 0.0f, 1.0f, 0.0f}};
        SetupCamera(&m_1160, &pos, &dir, false, 0.1f, 100.0f, 1.0470928f, 1.0f / TreasureScreenAspect());
        sub_0aa8850(&m_1160);
    }

    memset(&m_260, 0, sizeof(m_260));
    m_260.m_00 = 1.0f;
    m_260.m_04 = 1.0f;
    m_260.m_08 = 1.0f;
    m_260.m_38 = 1.0f;
    m_260.m_34 = 10.0f;
    m_260.m_18 = 0.0f;
    m_260.m_1c = -0.998752356f;
    m_260.m_20 = 0.049937617f;
    memset(&m_2a0, 0, sizeof(m_2a0));
    m_2a0.m_1c = 1;
    m_2a0.m_48 = &m_260;

    {
        AllocatorHeap heap;
        heap.sub_0c7ec20(&m_1158, 4);
        PushAllocator((Unk_Allocator*)&heap, "", 0, "");
        sub_0a60780(m_340);
        uint32_t out = 0;
        sub_0a60830(m_340, NULL, (Unk_BgLightTable*)&m_2a0, 0, NULL, &out);
        PopAllocator();
    }

    m_16a0 = new uint8_t[0x1800];
    sub_0b62040(&m_16c0, 1, 0x20);
    m_1700 = 1.0f;
    m_1728 = -1;
    m_1730 = false;
}

// @func 0x002fcf30
// Script observer slot +0x28: on module 0x863652c5 re-fetch the settings pointer.
void Unk_14a7f10::vf_28(uint32_t a, Unk_ScriptObserverArg)
{
    if (a == 0x863652c5)
        sub_031bfe0(g_158d680 + 0x10, TreasureSettingsPtr());
}

// @func 0x002fcf70
// A lone `ret`: no callers and no table references.  UNRESOLVED: owner and parameters.
void sub_02fcf70()
{
}

// @func 0x002fcf80
// Creates the anim data and the foreground instance of mesh pMeshName (after releasing the
// previous ones) inside the object's 0x1800-byte heap.
void Unk_14a7f10::RegisterToFgDrawMgr(const char* pMeshName)
{
    const Unk_TreasureMeshRes* pMesh = (const Unk_TreasureMeshRes*)sub_09cb420(StringToStringId(pMeshName, true));
    if (!pMesh) {
        sub_0c84610(6);
        sub_0c84a70("Mesh not found in artgroup %s!\n", pMeshName);
        return;
    }
    const Unk_AnimSkelInfo* pSkel = sub_09d13b0(pMesh->m_skelId);
    if (!pSkel) {
        sub_0c84610(6);
        sub_0c84a70("Skeleton for mesh %s not found!\n", pMeshName);
        return;
    }

    sub_02fd3f0();

    AllocatorHeap heap;
    heap.sub_0c7ec20(m_16a0, 0x1800);
    memset(m_16a0, 0, 0x1800);
    PushAllocator((Unk_Allocator*)&heap, "", 0, "");

    m_1690 = AllocateAnimData((Unk_AnimMgr*)g_172ad80, 1, NULL);
    RECON_ASSERT(m_1690, "m_pAnimData", MENU_TREASURE_SCENE_FILE, "RegisterToFgDrawMgr", 0xb3);

    Unk_Mat44 xform = sub_02fd4c0();
    m_1690->Init(pSkel, &xform, 2);
    // +0x70 / +0x80 of the anim data (anim-layer.h declares +0x70 inside pad_64) [V 0x2fd1eb]
    *(Unk_Vec4*)((uint8_t*)m_1690 + 0x70) = _mm_setr_ps(0.0f, 0.0f, 0.0f, 100.0f);
    m_1690->m_80 = 0;
    if (!m_1690->m_10) {
        void* pCtl = operator new(0x290);
        sub_09f85d0(pCtl);
        m_1690->m_10 = pCtl;
        sub_09f8630(pCtl, m_1690, m_1690->m_pSkelInfo, 10, 1);
        sub_09f8ad0(m_1690->m_10, 1);
        AnimLayer* pLayer = sub_09f9460(m_1690->m_10, 0x7339d08c, 1, 0);
        sub_09f5120(pLayer, 1.0f, 0.0f, 1);
    }

    Unk_FgGeometry* pGeo = (Unk_FgGeometry*)sub_09cb590((const Unk_MeshRes*)pMesh);
    m_1698 = AllocateInstance(&g_17a8d00, m_1690);
    RECON_ASSERT(m_1698, "m_pInstance", MENU_TREASURE_SCENE_FILE, "RegisterToFgDrawMgr", 0xc8);
    RECON_ASSERT(pMesh->m_prototypeId, "pArtItemGeo->m_prototypeId", MENU_TREASURE_SCENE_FILE,
                 "RegisterToFgDrawMgr", 0xca);
    sub_0afb220(m_1698, m_1690, pGeo, pMesh->m_prototypeId);
    m_1698->m_flags |= 0x1000;
    sub_0afb770(m_1698)->m_b0 = _mm_setr_ps(0.0f, 0.0f, 0.0f, 100000.0f);

    Unk_FgMaterialList* pList = pGeo->m_pMaterials;
    for (uint32_t i = 0; i < pList->m_numEntries; i++) {
        void* pMaterial = pList->m_pEntries[i].m_pMaterial;
        sub_0b6bf30(pMaterial, sub_0b3a610(), &m_16c0, TreasureCbIndex(m_16c0), 7);
    }
    m_16a8 = false;
    PopAllocator();
}

// @func 0x002fd3f0
// Releases the instance (and its materials' constant buffers) and the anim data.
void Unk_14a7f10::sub_02fd3f0()
{
    if (m_1698) {
        Unk_FgMaterialList* pList = m_1698->m_pGeo->m_pMaterials;
        for (uint32_t i = 0; i < pList->m_numEntries; i++)
            sub_0b6c010(pList->m_pEntries[i].m_pMaterial, &m_16c0, TreasureCbIndex(m_16c0));
        sub_0ac0cb0(&g_17a8d00, m_1698, m_1690, m_16a8);
        m_1698 = NULL;
    }
    if (m_1690) {
        sub_09ff1a0((Unk_AnimMgr*)g_172ad80, m_1690);
        m_1690 = NULL;
    }
}

// @func 0x002fd4c0
// Model transform: m_130 * m_170 * m_b0 * m_f0 * m_70 with the translation row replaced.
Unk_Mat44 Unk_14a7f10::sub_02fd4c0() const
{
    Unk_Mat44 m = TreasureMul(TreasureMul(TreasureMul(TreasureMul(m_130, m_170), m_b0), m_f0), m_70);

    float x, y;
    if (m_50) {
        x = m_1f4 - m_1680;
        y = m_1fc + m_1f8;
    } else {
        x = m_1684 + 2.28f;
        y = 0.75f;
    }
    if (m_16ac == 1) {
        if (!(__builtin_fabsf(TreasureScreenAspect() + -1.33333337f) < 9.99999975e-05f))
            x = 0.5f - x;
        y = -0.15f;
    } else if (m_16ac == 0) {
        y = 0.15f;
    }
    m.row[3] = _mm_setr_ps(x, y, 0.0f, 1.0f);
    return m;
}

// @func 0x002fd990
// Hides the instance (sub_0ac0e80, flag 2).
void Unk_14a7f10::sub_02fd990()
{
    if (m_1698) {
        sub_0ac0e80(&g_17a8d00, m_1698, m_1690);
        m_1698->m_flags |= 2;
    }
}

// @func 0x002fd9d0
// Queues a request; with b set the queue is first cut back to its first entry and the state
// becomes 3.  A full queue drops the request.
void Unk_14a7f10::sub_02fd9d0(const char* pName, bool b, uint32_t c, uint32_t d,
                              float f0, float f1, float f2, float f3)
{
    if (b && m_list.m_size != 0) {
        if (m_list.m_allocSize == 0)
            m_list.Alloc(1);
        m_list.m_size = 1;
        m_state = 3;
    }
    if (m_list.m_size != m_list.m_allocSize) {
        Unk_TreasureSceneItem item;
        item.m_name = pName;
        item.m_08 = b;
        item.m_0c = c;
        item.m_10 = d;
        item.m_14[0] = f0;
        item.m_14[1] = f1;
        item.m_14[2] = f2;
        item.m_14[3] = f3;
        m_list.PushBack(item);
    }
}

// @func 0x002fdb60
void Unk_14a7f10::sub_02fdb60(bool b)
{
    if (b) {
        if (m_list.m_allocSize == 0)
            m_list.Alloc(1);
        m_list.m_size = 1;
    }
    m_state = (uint32_t)b + 3;
}

// @func 0x002fdbb0
// m_70 = rotation about Y driven by the time since m_1688 (300 ticks per unit).
void Unk_14a7f10::sub_02fdbb0()
{
    float t = (float)(int32_t)(g_156a480->field_130 - m_1688) / -300.0f;
    float a = (t + t + 1.0f) * -6.28318548f / 9.0f + -3.14159274f;
    float c = _FSin(a, 1);
    float s = _FSin(a, 0);
    m_70.row[0] = _mm_setr_ps(c, 0.0f, -s, 0.0f);
    m_70.row[1] = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
    m_70.row[2] = _mm_setr_ps(s, 0.0f, c, 0.0f);
    m_70.row[3] = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
}

// @func 0x002fe380
void Unk_14a7f10::sub_02fe380()
{
    const Unk_TreasureSceneSettings* s = m_16b8;
    m_1e0 = s->m_510;
    float d = s->m_514;
    m_1e4 = (m_1e0 - m_1f0) / d;
    m_1e8 = (s->m_528 - s->m_524) / d;
    m_1ec = 0.0f;
    m_1b0[0] = 0.0174532924f * m_5c;
    m_1b0[1] = 0.0174532924f * m_60;
    m_1b0[2] = 0.0174532924f * m_64;
    m_1b0[3] = -m_1b0[0] / d;
    m_1b0[4] = -m_1b0[1] / d;
    m_1b0[5] = -m_1b0[2] / d;
}

// @func 0x002fe450
void Unk_14a7f10::sub_02fe450()
{
    m_1e0 = 1.0f;
    const Unk_TreasureSceneSettings* s = m_16b8;
    float d = s->m_514;
    m_1e4 = (1.0f - m_1f0) / d;
    m_1e8 = (s->m_524 - m_1f4) / d;
    m_1ec = -m_1f8 / d;
    m_1b0[0] = 0.0f;
    m_1b0[1] = 0.0f;
    m_1b0[2] = 0.0f;
    float r = _mm_cvtss_f32(UnkV_RecipNR(_mm_set1_ps(d)));
    m_1b0[3] = 0.0174532924f * m_5c * r;
    m_1b0[4] = 0.0174532924f * m_60 * r;
    m_1b0[5] = 0.0174532924f * m_64 * r;
}

// @func 0x002fe540
void Unk_14a7f10::sub_02fe540()
{
    float v = m_208;
    m_20c = (v == 0.0f) ? 3.14159274f : 6.28318548f;
    m_210 = (m_20c - v) / m_16b8->m_51c;
}

// @func 0x002fe590
void Unk_14a7f10::sub_02fe590()
{
    m_200 = 0.5f;
    m_204 = (0.5f - m_1fc) / m_16b8->m_518;
}

// @func 0x002fe5d0
void Unk_14a7f10::sub_02fe5d0()
{
    m_200 = -0.5f;
    m_204 = (-0.5f - m_1fc) / m_16b8->m_518;
}

// @func 0x00300680
// True when the frame recorded by sub_0300f60 has its +0x9d8 word clear.
bool Unk_14a7f10::sub_0300680() const
{
    if (m_1728 == -1)
        return false;
    uint8_t* p = (uint8_t*)sub_09b1e60(m_1728);
    if (!p)
        return false;
    return *(uint64_t*)(p + 0x9d8) == 0;
}

// @func 0x00300e70
// Hides the instance once, drops the first queued request, resets m_1680 / m_1684 and moves an
// active state to 4.
void Unk_14a7f10::sub_0300e70()
{
    if (!m_16a8) {
        sub_02fd990();
        m_16a8 = true;
    }
    uint32_t n = m_list.m_size;
    if (n != 0) {
        for (uint32_t i = 1; i < n; i++) {
            // The queue moves only the fields, skipping padding at +9 and +0x24.
            Unk_TreasureSceneItem& dst = m_list.m_pData[i - 1];
            const Unk_TreasureSceneItem& src = m_list.m_pData[i];
            dst.m_08 = src.m_08;
            dst.m_name = src.m_name;
            dst.m_0c = src.m_0c;
            dst.m_10 = src.m_10;
            __builtin_memcpy(dst.m_14, src.m_14, sizeof(dst.m_14));
        }
        m_list.m_size--;
    }
    m_1680 = 1.0f;
    m_1684 = 1.0f;
    if (m_state != 0)
        m_state = 4;
}

// @func 0x00300f40
bool Unk_14a7f10::sub_0300f40() const
{
    return m_state != 0;
}

// @func 0x00300f50
bool Unk_14a7f10::sub_0300f50() const
{
    return m_state == 1;
}

// @func 0x00300f60
// Per-frame draw: when the level m_name is loaded and nothing blocks it, gives the instance
// identity bones and the model transform and submits it with the selected camera.
void Unk_14a7f10::sub_0300f60(void* pCtx)
{
    memset(&m_1708, 0, sizeof(m_1708));
    if (m_state == 1 || m_state == 4)
        return;
    if (m_1730 || m_16b0 || !m_name)
        return;
    Level* pLevel = (Level*)sub_079f6c0(g_1524a70.field_48, StringToStringId(m_name, true));
    if (!pLevel || m_state == 0)
        return;
    if (!sub_079bb70(pLevel) || *(const uint16_t*)pLevel != 2)
        return;
    if (g_1520720->vtbl->slot_38(g_1520720)) {
        if (m_state == 1 || m_state == 2)
            m_state = 3;
        return;
    }
    if (sub_03145e0(g_158d680) || !m_1698)
        return;

    uint32_t numBones = TreasureNumBones(m_1698);
    Unk_AllocContext ctx;
    ctx.field_00 = 0x45;
    Unk_TreasureBone* pBones = new (&ctx) Unk_TreasureBone[numBones];
    m_1698->SetBones(pBones, numBones, false);
    sub_0afb770(m_1698)->m_xform = sub_02fd4c0();

    if (!m_50) {
        // w holds y: INFERRED a three-component point (see sub_02fcc20).
        Unk_Vec4f pos = {{0.17f, 0.01f, -4.5f, 0.01f}};
        Unk_Vec4f dir = {{0.0f, 0.0f, 1.0f, 0.0f}};
        SetupCamera(&m_1160, &pos, &dir, false, 0.1f, 100.0f, 1.0470928f, 1.0f / TreasureScreenAspect());
    }
    Unk_RenderCamera* pCam = m_50 ? &m_13f0 : &m_1160;
    // +0x271 / +0x272 [V 0x3011de, 0x3011ef] (merge: render.h names them m_271 / m_272 again)
    pCam->m_271 = 1;
    pCam->m_272 = *(const uint32_t*)(g_181a770 + 0x480) == 0;
    FgInstance* pInst = m_1698;
    m_1708 = sub_0ad39f0(pCtx, pCam, (uint8_t*)&g_177f750 + 0x18, &pInst, 1, m_1700, &m_16c0);
    m_1728 = *(int64_t*)sub_09b1f00();
}

// @func 0x00301260
// fg-instance.h inline, emitted here (also called by PrepareInstanceForRendering 0xac2490).
void FgInstance::SetBones(void* pBones, uint32_t numBones, bool b)
{
    sub_0afb770(this)->m_pBones = pBones;
    sub_0afb770(this)->m_numBones = numBones;
    sub_0afb770(this)->m_de = b;
    RECON_ASSERTF(TreasureNumBones(this) == numBones, "m_meshInstance.GetNumBones() == numBones",
                  "../../shared/src\\ndlib/render/interface/fg-instance.h", "SetBones", 0xaa,
                  "%d != %d", TreasureNumBones(this), numBones);
}

// @func 0x00301330 sym=_ZN11Unk_14a7f10D2Ev
// @func 0x00301340 sym=_ZN11Unk_14a7f10D0Ev
Unk_14a7f10::~Unk_14a7f10()
{
}


static void TreasureFrame(Unk_Mat44& m_70)
{
    const __m128 ew = _mm_setr_ps(0,0,0,1);
    const __m128 q = sub_0c6e230(_mm_setr_ps(0,-1,0,0),_mm_setr_ps(0,0,-1,0),true).m;
    const __m128 twice = q+q, square = q*twice;
    const __m128 yzx = _mm_permute_ps(q,9), zxy = _mm_permute_ps(q,0x12);
    const __m128 diag = _mm_set1_ps(1)-_mm_permute_ps(square,9)-_mm_permute_ps(square,0x12);
    const __m128 plus = zxy*twice + yzx*UnkV_Splat3(twice);
    const __m128 minus = yzx*twice - zxy*UnkV_Splat3(twice);
    const __m128 zero = _mm_setzero_ps();
    m_70.row[0] = _mm_blend_ps(_mm_blend_ps(_mm_blend_ps(plus,diag,1),minus,4),zero,8);
    m_70.row[1] = _mm_blend_ps(_mm_blend_ps(_mm_blend_ps(diag,minus,1),plus,4),zero,8);
    m_70.row[2] = _mm_blend_ps(_mm_blend_ps(_mm_blend_ps(minus,plus,1),diag,4),zero,8);
    m_70.row[3] = _mm_blend_ps(ew,m_70.row[3].m,7);

}

// @func 0x002fdc90
// [V] The preview model is scaled and rotated X, Y, Z in that order,
// then transformed by the frame built from the two negative axes.
void Unk_14a7f10::sub_02fdc90()
{
    const __m128 ex = _mm_setr_ps(1,0,0,0), ey = _mm_setr_ps(0,1,0,0);
    const __m128 ez = _mm_setr_ps(0,0,1,0), ew = _mm_setr_ps(0,0,0,1);
    auto rotateY = [&](float angle) {
        float c = _FSin(angle,1), s = _FSin(angle,0);
        Unk_Mat44 ry;
        ry.row[0] = _mm_setr_ps(c,0,-s,0);
        ry.row[1] = ey;
        ry.row[2] = _mm_setr_ps(s,0,c,0);
        ry.row[3] = ew;
        return ry;
    };
    m_70 = rotateY(3.14159274f);
    TreasureFrame(m_70);
    const float radians = 0.0174532924f;
    float cx = _FSin(m_5c*radians,1), sx = _FSin(m_5c*radians,0);
    Unk_Mat44 rx, rz, scale;
    rx.row[0] = ex;
    rx.row[1] = _mm_setr_ps(0,cx,sx,0);
    rx.row[2] = _mm_setr_ps(0,-sx,cx,0);
    rx.row[3] = ew;
    Unk_Mat44 ry = rotateY(m_60*radians);
    float cz = _FSin(m_64*radians,1), sz = _FSin(m_64*radians,0);
    rz.row[0] = _mm_setr_ps(cz,sz,0,0);
    rz.row[1] = _mm_setr_ps(-sz,cz,0,0);
    rz.row[2] = ez;
    rz.row[3] = ew;
    scale.row[0] = _mm_setr_ps(m_68,0,0,0);
    scale.row[1] = _mm_setr_ps(0,m_68,0,0);
    scale.row[2] = _mm_setr_ps(0,0,m_68,0);
    scale.row[3] = ew;
    m_70 = TreasureMul(TreasureMul(TreasureMul(TreasureMul(scale,rx),ry),rz),m_70);
}


// @func 0x003006b0
// Recycle a nonempty preview queue. The selected HUD entry is appended
// at the back, then the new front becomes the current request.
void Unk_14a7f10::sub_03006b0()
{
    sub_02fd3f0();
    for (uint32_t i = 1; i < m_list.m_size; ++i)
        m_list.m_pData[i-1] = m_list.m_pData[i];
    --m_list.m_size;
    sub_0794ab0(g_1524a70.field_40, m_name, false);

    const uint8_t* hud = (const uint8_t*)g_15ffd00->m_gameState;
    auto selected = [hud]() {
        const uint8_t* p = g_156abe0 + (int64_t)*(const int32_t*)(hud+0x1744)*0x21c0
                           + (int64_t)*(const int32_t*)(hud+0x1748)*0x48;
        return p + (sub_0626d10() ? 0xbb90 : 0x12d0);
    };
    Unk_TreasureSceneItem req;
    memcpy(req.m_14, selected()+0x10, 12);
    memcpy(req.m_14+3, selected()+0x1c, 4);
    memcpy(&req.m_name, selected(), sizeof(req.m_name));
    req.m_08 = true;
    req.m_0c = 0;
    req.m_10 = ~0u;
    m_list.PushBack(req);

    const auto& item = m_list.m_pData[0];
    m_name = item.m_name;
    m_50 = item.m_08;
    m_54 = item.m_0c;
    m_58 = item.m_10;
    m_5c = item.m_14[0];
    m_60 = item.m_14[1];
    m_64 = item.m_14[2];
    m_68 = item.m_14[3];
    m_f0.row[0] = _mm_setr_ps(m_68,0,0,0);
    m_f0.row[1] = _mm_setr_ps(0,m_68,0,0);
    m_f0.row[2] = _mm_setr_ps(0,0,m_68,0);
    m_f0.row[3] = _mm_setr_ps(0,0,0,1);

    auto rotateZ = [](float angle) {
        float c = _FSin(angle,1), s = _FSin(angle,0);
        Unk_Mat44 m;
        m.row[0] = _mm_setr_ps(c,s,0,0);
        m.row[1] = _mm_setr_ps(-s,c,0,0);
        m.row[2] = _mm_setr_ps(0,0,1,0);
        m.row[3] = _mm_setr_ps(0,0,0,1);
        return m;
    };
    if (m_1f0 == 1.0f) {
        const float k = 0.0174532924f;
        float cx = _FSin(m_5c*k,1), sx = _FSin(m_5c*k,0);
        float cy = _FSin(m_60*k,1), sy = _FSin(m_60*k,0);
        Unk_Mat44 x, y;
        x.row[0] = _mm_setr_ps(1,0,0,0);
        x.row[1] = _mm_setr_ps(0,cx,sx,0);
        x.row[2] = _mm_setr_ps(0,-sx,cx,0);
        x.row[3] = m_f0.row[3];
        y.row[0] = _mm_setr_ps(cy,0,-sy,0);
        y.row[1] = _mm_setr_ps(0,1,0,0);
        y.row[2] = _mm_setr_ps(sy,0,cy,0);
        y.row[3] = m_f0.row[3];
        m_170 = TreasureMul(TreasureMul(x,y), rotateZ(m_64*k));
    } else {
        m_170.row[0] = _mm_setr_ps(1,0,0,0);
        m_170.row[1] = _mm_setr_ps(0,1,0,0);
        m_170.row[2] = _mm_setr_ps(0,0,1,0);
        m_170.row[3] = m_f0.row[3];
    }
    m_208 = m_20c = m_210 = 0;
    m_130 = rotateZ(0);
    if (m_1f0 == m_16b8->m_510) {
        m_1d0 = m_1d4 = 0;
        m_1f4 = m_16b8->m_528;
        m_1f8 = 0;
    }
    m_16b0 = true;
}


static Unk_Mat44 TreasureScale(float f)
{
    Unk_Mat44 m;
    m.row[0] = _mm_setr_ps(f,0,0,0);
    m.row[1] = _mm_setr_ps(0,f,0,0);
    m.row[2] = _mm_setr_ps(0,0,f,0);
    m.row[3] = _mm_setr_ps(0,0,0,1);
    return m;
}

static Unk_Mat44 TreasureAxis(int axis, float angle)
{
    float c = _FSin(angle,1), s = _FSin(angle,0);
    Unk_Mat44 m = TreasureScale(1);
    if (axis == 0) {
        m.row[1] = _mm_setr_ps(0,c,s,0);
        m.row[2] = _mm_setr_ps(0,-s,c,0);
    } else if (axis == 1) {
        m.row[0] = _mm_setr_ps(c,0,-s,0);
        m.row[2] = _mm_setr_ps(s,0,c,0);
    } else {
        m.row[0] = _mm_setr_ps(c,s,0,0);
        m.row[1] = _mm_setr_ps(-s,c,0,0);
    }
    return m;
}

static Unk_Mat44 TreasureAngles(float x, float y, float z)
{
    auto rx = TreasureAxis(0,x);
    auto ry = TreasureAxis(1,y);
    auto rz = TreasureAxis(2,z);
    return TreasureMul(TreasureMul(rx,ry),rz);
}

static float TreasureClamp(float x, float lo, float hi)
{
    x = x > lo ? x : lo;
    return x < hi ? x : hi;
}

static float TreasureStick(float x, float dead)
{
    if (x < -dead) return TreasureClamp((x+1)/(1-dead),0,1)-1;
    if (x > dead) return TreasureClamp((x-dead)/(1-dead),0,1);
    return 0;
}

static void TreasureDecay(float& v, float drag)
{
    if (v > 0) v = v-drag > 0 ? v-drag : 0;
    else if (v < 0) v = v+drag < 0 ? v+drag : 0;
}

// @func 0x002fe610
// [V] Five states from the jump table at 0x10c9bd8. The two early
// exits for an outstanding frame also skip the actor load request.
void sub_02fe610(void* scene)
{
    auto& p = *static_cast<Unk_14a7f10*>(scene);
    auto readInput = [](const void* input, int offset) {
        float value;
        memcpy(&value,(const uint8_t*)input+offset,4);
        return value;
    };
    float dt = readInput(g_156a480,0x138);
    float ticks = (float)(int32_t)g_156a480->field_130;
    const float rad = 0.0174532924f;
    if (p.m_1730) {
        if (p.sub_0300680()) return;
        p.sub_03006b0();
        p.m_1730 = false;
    }
    auto loaded = [&]() {
        auto* mgr = g_1524a70.field_48;
        return sub_07a0260(mgr,StringToStringId(p.m_name,true));
    };
    switch (p.m_state) {
    case 0:
        sub_0794ab0(g_1524a70.field_40,p.m_name,false);
        if (!p.m_list.m_size) {
            p.m_name = "lake-ellie-backpack-hud";
        } else {
            const auto& item = p.m_list.m_pData[0];
            p.m_name = item.m_name;
            p.m_50 = item.m_08;
            p.m_54 = item.m_0c;
            p.m_58 = item.m_10;
            p.m_5c = item.m_14[0];
            p.m_60 = item.m_14[1];
            p.m_64 = item.m_14[2];
            p.m_68 = item.m_14[3];
            p.m_state = 1;
        }
        break;
    case 1: {
        if (!p.m_name || !loaded() || p.sub_0300680()) break;
        p.m_state = 2;
        p.m_70 = TreasureAxis(1,3.14159274f);
        p.m_1c8 = p.m_50 ? 0.f : 3.f;
        p.m_1cc = p.m_1d0 = p.m_1d4 = p.m_1d8 = p.m_1dc = 0;
        p.m_1f0 = 1;
        p.m_1f4 = p.m_16b8->m_524;
        p.m_1e0 = 1;
        p.m_1e4 = p.m_1e8 = p.m_1ec = 0;
        p.m_1b0[3] = p.m_1b0[4] = p.m_1b0[5] = 0;
        p.m_1f8 = p.m_1fc = p.m_200 = p.m_204 = p.m_208 = p.m_20c = p.m_210 = 0;
        p.m_130 = p.m_b0 = TreasureScale(1);
        p.m_1680 = 1;
        p.m_16b0 = false;
        TreasureFrame(p.m_70);
        p.m_170 = TreasureAngles(rad*p.m_5c,rad*p.m_60,rad*p.m_64);
        p.m_f0 = TreasureScale(p.m_68);
        p.m_1688 = g_156a480->field_130;
        p.m_16ac = p.m_58;
        p.RegisterToFgDrawMgr(p.m_name);
        alignas(16) uint8_t info[0x220];
        sub_07033f0(info,0xecccd00c,0);
        sub_0a80bb0((Unk_ProcessSpawnInfo*)info,nullptr);
        break;
    }
    case 2: {
        float time = ticks/300.f;
        if (!p.m_50) {
            TreasureFrame(p.m_70);
            p.m_1700 = 1;
            if (time > (float)(int32_t)((uint32_t)p.m_1688+1500)/300.f) p.m_state = 3;
            break;
        }
        auto* s = p.m_16b8;
        auto* input = g_156a480;
        float x = TreasureStick(readInput(input,0x838),s->m_52c);
        float y = TreasureStick(readInput(input,0x83c),s->m_52c);
        float speed = s->m_504, horizontal = rad*s->m_508, vertical = rad*s->m_50c;
        p.m_1c8 = TreasureClamp(p.m_1c8+x*speed,-speed,speed);
        float dx = dt*p.m_1c8;
        p.m_1d8 += dx;
        if (p.m_1d8 > horizontal) {
            dx -= p.m_1d8-horizontal;
            p.m_1d8 = horizontal;
        } else if (p.m_1d8 < -horizontal) {
            dx -= horizontal+p.m_1d8;
            p.m_1d8 = -horizontal;
        }
        float waveX = _FSin(time*.7f,1);
        p.m_1cc = TreasureClamp(p.m_1cc-y*speed,-speed,speed);
        float dy = dt*p.m_1cc;
        p.m_1dc -= dy;
        if (p.m_1dc > vertical) {
            dy += p.m_1dc-vertical;
            p.m_1dc = vertical;
        } else if (p.m_1dc < -vertical) {
            dy += vertical+p.m_1dc;
            p.m_1dc = -vertical;
        }
        float waveY = _FSin(time*.3f,1);
        if (p.m_210 > 0 && p.m_20c > p.m_208) {
            p.m_208 += dt*p.m_210;
            if (p.m_208 >= p.m_20c) {
                p.m_208 = p.m_20c == 6.28318548f ? 0.f : p.m_20c;
                p.m_210 = 0;
            }
            p.m_130 = TreasureAxis(2,-p.m_208);
        }
        s = p.m_16b8;
        TreasureDecay(p.m_1c8,dt*s->m_53c);
        TreasureDecay(p.m_1cc,dt*s->m_540);
        p.m_1680 += dt * -2.f;
        if (p.m_1680 < 0) p.m_1680 = 0;
        const uint8_t* hud = (const uint8_t*)g_15ffd00->m_gameState;
        p.m_1700 = hud[0x174d] ? s->m_54c : 1.f;
        if (p.m_1f0 == s->m_510) {
            const uint8_t* slot = g_156abe0 + (int64_t)*(const int32_t*)(hud+0x1744)*0x21c0
                                + (int64_t)*(const int32_t*)(hud+0x1748)*0x48;
            if (slot[sub_0626d10() ? 0xbbb8 : 0x12f8] && !hud[0x174d]) {
                s = p.m_16b8;
                float u = TreasureStick(readInput(input,0x830),s->m_52c);
                float v = TreasureStick(readInput(input,0x834),s->m_52c);
                float f = s->m_538;
                p.m_1d0 = TreasureClamp(p.m_1d0+u*f,-f,f);
                p.m_1f4 = TreasureClamp(p.m_1f4-p.m_1d0*dt,s->m_528-s->m_530,s->m_528+s->m_530);
                p.m_1d4 = TreasureClamp(p.m_1d4+v*f,-f,f);
                p.m_1f8 = TreasureClamp(p.m_1f8-p.m_1d4*dt,-s->m_534,s->m_534);
                TreasureDecay(p.m_1d0,dt*s->m_544);
                TreasureDecay(p.m_1d4,dt*s->m_548);
            }
        }
        bool up = p.m_1e4 > 0 && p.m_1e0 > p.m_1f0;
        if (up || (p.m_1e4 < 0 && p.m_1f0 > p.m_1e0)) {
            p.m_1f0 += dt*p.m_1e4;
            p.m_1f4 += dt*p.m_1e8;
            if (!up) p.m_1f8 += dt*p.m_1ec;
            for (int i=0;i<3;i++) p.m_1b0[i] += dt*p.m_1b0[i+3];
            if (up ? p.m_1f0 >= p.m_1e0 : p.m_1f0 <= p.m_1e0) {
                p.m_1f0 = p.m_1e0;
                p.m_1f4 = up ? p.m_16b8->m_528 : p.m_16b8->m_524;
                if (!up) p.m_1f8 = p.m_1ec = 0;
                p.m_1e4 = p.m_1e8 = 0;
                p.m_1b0[3] = p.m_1b0[4] = p.m_1b0[5] = 0;
                p.m_1d8 = p.m_1dc = 0;
            }
            p.m_170 = TreasureAngles(p.m_1b0[0],p.m_1b0[1],p.m_1b0[2]);
            p.m_b0 = TreasureScale(p.m_1f0);
            TreasureFrame(p.m_70);
        }
        auto ry = TreasureAxis(1,dt*(waveX*.015f)+dx);
        auto rx = TreasureAxis(0,dt*(waveY*.01f)+dy);
        p.m_70 = TreasureMul(p.m_70,TreasureMul(rx,ry));
        if (!p.m_16b0) {
            bool next = p.m_204 > 0 && p.m_200 > p.m_1fc;
            if (next || (p.m_204 < 0 && p.m_1fc > p.m_200)) {
                p.m_1fc += p.m_204*dt;
                if (next ? p.m_1fc >= p.m_200 : p.m_1fc <= p.m_200) {
                    if (p.m_200 == (next ? .5f : -.5f)) {
                        p.m_1fc = next ? -.5f : .5f;
                        if (next) p.m_200 = 0;
                        if (p.sub_0300680()) {
                            p.m_1730 = true;
                            return;
                        }
                        p.sub_03006b0();
                        p.m_1730 = false;
                    } else if (p.m_200 == 0) {
                        p.m_1fc = p.m_200;
                        p.m_204 = 0;
                    }
                }
            }
        }
        if (p.m_16b0 && loaded()) {
            p.RegisterToFgDrawMgr(p.m_name);
            p.m_16b0 = false;
        }
        break;
    }
    case 3:
        if (p.m_1684 >= 1.f) {
            p.m_1684 = 1.f;
            p.m_state = 4;
        }
        break;
    case 4:
        if (!p.sub_0300680()) {
            p.sub_02fd3f0();
            if (p.m_list.m_size) {
                for (uint32_t i=1;i<p.m_list.m_size;i++)
                    p.m_list.m_pData[i-1] = p.m_list.m_pData[i];
                --p.m_list.m_size;
            }
            p.m_state = 0;
        }
        break;
    }
    if (p.m_name) {
        auto* registry = g_1524a70.field_40;
        WantLoadInfo request(p.m_name);
        AddActorWantLoad(registry,&request);
    }
}
