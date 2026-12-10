// Shared provisional declarations for shared/src/ndlib/render/ core files: render-globals.cpp
// (TU 1249), view-frustum.cpp (TU 1267), frustum-corners.cpp (TU 1273), vis-probe.cpp
// (TU 1271), scene-view.cpp (TU 1246), and the ndgi / ingame-shaders callees they use.
// NOT an original header.  Owner: o55-rnd-1.  Others may append; do not reorder.
//
// Evidence tags: [V] read/written as described (address given), [N] name from image text
// (assert text, function-name strings), [I] inferred.
//
// Note: movie-rendering.cpp (TU 1255) has a file-local partial view of Unk_179fb98 and
// unk/ndlib-fx.h declares g_179fb98 as U8[]; this header holds the full layout proven by
// its owning TU (render-globals.cpp).  Unifying those views is left to their owners.
#ifndef UNK_RENDER_H
#define UNK_RENDER_H

#include <stddef.h>
#include <stdint.h>

#include "unk/simd-vec.h"

// ===========================================================================
// ndgi device layer (TUs 1311 ndgi-orbis.cpp, 1313 ndgi-orbis-device.cpp; not reconstructed)
// ===========================================================================

struct Unk_GfxDevice;       // device object passed to the ndgi create functions [I]

// Vertex element description, 0x28 bytes (stride of the stack arrays built in 0xab8bb0) [V].
// Roles of the seven words UNRESOLVED (semantic index / format / offset style values).
struct Unk_VertexElemDesc
{
    const char* m_name;     // +0x00 always "ATTR" in render-globals.cpp [V]
    uint32_t    m_08;
    uint32_t    m_0c;
    uint32_t    m_10;
    uint32_t    m_14;
    uint32_t    m_18;
    uint32_t    m_1c;
    uint32_t    m_20;
};

// Vertex-shader signature returned by sub_0a99f00; only +0x00 is tested [V 0xab8b2f].
struct Unk_VsSignature
{
    void* m_00;
};

// State-object create functions: each allocates an object, stores it through ppOut and
// returns success.  The device argument (rsi) is never read by the callees [V].
// Argument roles are UNRESOLVED; the names are placeholders by register order.
bool sub_0b29e50(void** ppOut, Unk_GfxDevice* pDevice, uint32_t a, uint32_t b, uint32_t c,
                 uint32_t d, float f0, float f1, float f2, uint32_t e, uint32_t f,
                 const void* g);                                      // 0xb29e50 sampler [I]
bool sub_0b2a260(void** ppOut, Unk_GfxDevice* pDevice, uint32_t a, uint32_t b, uint32_t c,
                 uint32_t d, uint32_t e, uint32_t f, uint32_t g, uint32_t h,
                 uint32_t mask);                                      // 0xb2a260 blend [I]
bool sub_0b2a400(void** ppOut, Unk_GfxDevice* pDevice, uint32_t a, uint32_t b, uint32_t c,
                 uint32_t d, uint32_t e, uint32_t f, uint32_t g, uint32_t h, uint32_t i,
                 uint32_t j, uint32_t k, uint32_t l, uint32_t m,
                 uint32_t n);                                         // 0xb2a400 depth-stencil [I]
bool sub_0b2a550(void** ppOut, Unk_GfxDevice* pDevice, uint32_t a, uint32_t b, uint32_t c,
                 uint32_t d, float f0, float f1, uint32_t e, uint32_t f, uint32_t g,
                 uint32_t h);                                         // 0xb2a550 rasterizer [I]
void  sub_0b2a090(void** pp);   // 0xb2a090 release sampler [I]
void  sub_0b2a350(void** pp);   // 0xb2a350 release blend state [I]
void  sub_0b2a520(void** pp);   // 0xb2a520 release depth-stencil state [I]
void  sub_0b2a610(void** pp);   // 0xb2a610 release rasterizer state [I]
void  sub_0b2a6f0(void** pp);   // 0xb2a6f0 release vertex layout [I]
void  sub_0b2d8b0(void** pp);   // 0xb2d8b0 release object from sub_0b43ee0 [I]

void*    sub_0b43ee0(Unk_GfxDevice* pDevice, uint32_t kind);  // 0xb43ee0 (callee reads no args) [V]
void*    sub_0b43fc0(Unk_VsSignature* pSig);                  // 0xb43fc0 returns 0 [V]
uint64_t sub_0b43fd0(Unk_VsSignature* pSig);                  // 0xb43fd0 returns 0 [V]
void*    sub_0b43fe0(Unk_GfxDevice* pDevice, const Unk_VertexElemDesc* pDesc, uint32_t count,
                     void* pCode, uint64_t codeSize);          // 0xb43fe0 vertex layout [I]

// ingame-shaders.cpp (TU 1233): look-up by name [N assert function 'GetVsSignatureByName',
// message "No VS shader with name '%s'"]; not reconstructed here.
extern uint8_t g_178c798[];   // shader library passed to sub_0a99f00 [V 0xab98d9]
Unk_VsSignature* sub_0a99f00(void* pLib, const char* name);  // 0xa99f00

// ===========================================================================
// render-globals.cpp (TU 1249): global render-state block g_179fb98, 0x240 bytes
// [V: static initialiser 0xabaf10 clears 0x240 bytes].
// ===========================================================================
struct Unk_179fb98
{
    Unk_179fb98();                        // inline in render-globals.cpp

    bool Init(Unk_GfxDevice* pDevice);    // 0xab8bb0 [N assert function 'Init']
    void sub_0abac30();                   // 0xabac30 releases the objects created by Init

    void* m_000[9];             // +0x000 samplers (sub_0b29e50) [V]
    void* m_048[2][3][2][2];    // +0x048 rasterizer states (sub_0b2a550) [V]
    void* m_108[5];             // +0x108 copies of m_048 entries [V 0xab9173]
    void* m_130[14];            // +0x130 blend states (sub_0b2a260) [V]
    void* m_1a0[6];             // +0x1a0 depth-stencil states (sub_0b2a400) [V]
    void* m_1d0[13];            // +0x1d0 vertex layouts (sub_0b43fe0) [V]
    void* m_238;                // +0x238 object from sub_0b43ee0 [V]
};
extern Unk_179fb98 g_179fb98;

// 0xab8b10 [N assert function 'CreateVertexLayoutFromDesc', expression 'hResult.Valid()']
void* CreateVertexLayoutFromDesc(Unk_GfxDevice* pDevice, Unk_VsSignature* pSig,
                                 const Unk_VertexElemDesc* pDesc, uint32_t count);

// ===========================================================================
// Vector helpers shared by view-frustum.cpp and frustum-corners.cpp.  The original vector
// library is UNRESOLVED; each helper reproduces an instruction sequence seen in the image.
// ===========================================================================

// Four floats with 4-byte alignment: every load / store of these is vmovups [V 0xad2950].
struct Unk_Vec4f
{
    float m[4];
};

static inline __m128 UnkR_Load(const Unk_Vec4f& v) { return _mm_loadu_ps(v.m); }
static inline void   UnkR_Store(Unk_Vec4f& v, __m128 x) { _mm_storeu_ps(v.m, x); }

// Three floats into lanes 0..2; the compiler fills the unused w lane with y (vinsertps 0x30,
// 0xad27c7).  INFERRED: lane 3 is never used.
static inline __m128 UnkR_Load3(const float* p)
{
    return _mm_setr_ps(p[0], p[1], p[2], p[1]);
}

// a x b: t = a * yzx(b) - yzx(a) * b, w cleared, then yzx(t) (vpermilps 9 / 0xc9) [V 0xad2bcd].
static inline __m128 UnkR_Cross(__m128 a, __m128 b)
{
    __m128 t = _mm_sub_ps(_mm_mul_ps(a, _mm_permute_ps(b, 9)), _mm_mul_ps(_mm_permute_ps(a, 9), b));
    t = _mm_blend_ps(t, _mm_setzero_ps(), 8);
    return _mm_permute_ps(t, 0xc9);
}

// v * rsqrt(|v|^2) with one Newton step, no zero-length guard [V 0xad27cd].
static inline __m128 UnkR_Normalize(__m128 v)
{
    return _mm_mul_ps(v, UnkV_RsqrtNR(UnkV_Dot3(v, v)));
}

// Plane through p0, p1, p2: n = normalize((p1 - p0) x (p2 - p1)) with w = 0, d = -(p0 . n)
// in w [V 0xad2bc1..0xad2c5c, 0xad2e54..0xad2eec].
static inline __m128 UnkR_MakePlane(__m128 p0, __m128 p1, __m128 p2)
{
    __m128 n = UnkR_Normalize(UnkR_Cross(_mm_sub_ps(p1, p0), _mm_sub_ps(p2, p1)));
    n = _mm_blend_ps(n, _mm_setzero_ps(), 8);
    __m128 d = _mm_sub_ps(_mm_setzero_ps(), UnkV_Dot3(p0, n));
    return _mm_blend_ps(n, d, 8);
}

// ===========================================================================
// view-frustum.cpp (TU 1267)
// ===========================================================================

// Up to 36 planes [N assert 'pViewFrustum->m_numPlanes < 36'].  Capacity INFERRED from it.
struct Unk_ViewFrustum
{
    uint32_t  m_numPlanes;      // +0x00 [N]
    uint8_t   pad_04[0xc];
    Unk_Vec4f m_planes[36];     // +0x10 [V 0xad26e8]
};

// render-camera.cpp (TU 1240) object; only the fields used by these TUs.
struct Unk_RenderCamera
{
    uint8_t   pad_000[0x80];
    Unk_Mat44 m_080;            // +0x080 projection [I]; row 2 / row 3 z read [V 0xaddb6f]
    Unk_Mat44 m_0c0;            // +0x0c0 matrix inverted to unproject corners [I] [V 0xaddb8b]
    uint8_t   pad_100[0x120];
    Unk_Vec4f m_220;            // +0x220 direction (xyz used, w forced 0) [I] [V 0xb9814f] (o55-rnd-2)
    Unk_Vec4f m_230;            // +0x230 position (xyz used, w forced 1) [I] [V 0xb98187] (o55-rnd-2)
    uint8_t   pad_240[8];
    float   m_248;              // +0x248 near distance [I] [V 0xad2860]
    float   m_24c;              // +0x24c far distance [I] [V 0xad2877]
    uint8_t pad_250[0x20];
    uint8_t m_270;              // +0x270 selects m_220 (directional) over m_230 [I] [V 0xb98142] (o55-rnd-2)
    uint8_t pad_271[3];
    uint8_t m_274;              // +0x274 extra clip planes enabled [I] [V 0xad3464]
};

// Object holding the sun direction (float[3] at +0x20) [V 0xad2790].  Type UNRESOLVED.
struct Unk_SunLightInfo
{
    uint8_t pad_00[0x20];
    float   m_dir[3];           // +0x20
};

// Settings passed to MakeLocalShadowViewFrustum as the 4th argument [V 0xad3337].
struct Unk_LocalShadowInfo
{
    uint8_t pad_000[0xf8];
    float   m_0f8;
    uint8_t pad_0fc[0x3d0 - 0xfc];
    float   m_3d0;
};

// render-camera.cpp (TU 1240), not reconstructed.  Roles [I].
uint32_t sub_0aa9e70(const Unk_RenderCamera* pCam, Unk_Vec4f* pPlanes, const void* p);  // side planes, returns count
bool     sub_0aa97e0(const Unk_RenderCamera* pCam, Unk_Vec4f* pPlane, float dist);       // far plane [I]
void     sub_0aa9900(const Unk_RenderCamera* pCam, Unk_Vec4f* pPlane, float dist);       // near plane [I]
uint32_t sub_0aa9a10(const Unk_RenderCamera* pCam, Unk_Vec4f* pPlanes);                  // extra planes, returns count
void     sub_0aaa6a0(const Unk_RenderCamera* pCam, Unk_Vec4f* pCorners, float nearDist, float farDist); // 8 corners [I]
// shadowing/shadow-frustum.cpp (TU 1344), not reconstructed.
bool     sub_0b98b60(Unk_ViewFrustum* pVF, const Unk_RenderCamera* pCam, void* pWork, uint32_t a);

bool MakeMainViewFrustum(Unk_ViewFrustum* pViewFrustum, const Unk_RenderCamera* pCam, float farDist);
bool MakeSunShadowViewFrustum(Unk_ViewFrustum* pViewFrustum, const Unk_RenderCamera* pMainCam,
                              const Unk_RenderCamera* pCam, const Unk_SunLightInfo* pLight);
void sub_0ad2930(Unk_ViewFrustum* pViewFrustum, const Unk_Vec4f* pCorners, const Unk_Vec4f* pPlanes,
                 const Unk_Vec4f* pDir);
bool MakeRainShadowViewFrustum(Unk_ViewFrustum* pViewFrustum, const Unk_RenderCamera* pMainCam,
                               const Unk_RenderCamera* pCam, const Unk_Vec4f* pDir);
bool MakeCutsceneSunShadowViewFrustum(Unk_ViewFrustum* pViewFrustum, const void* pUnused,
                                      const Unk_Vec4f* pCorners, const Unk_SunLightInfo* pLight);
bool MakeLocalShadowViewFrustum(Unk_ViewFrustum* pViewFrustum, const Unk_RenderCamera* pCam,
                                const Unk_RenderCamera* pRangeCam, const Unk_LocalShadowInfo* pInfo);
bool MakeReflectionViewFrustum(Unk_ViewFrustum* pViewFrustum, const Unk_RenderCamera* pCam,
                               const Unk_Vec4f* pPlane);
bool sub_0ad34d0(Unk_ViewFrustum* pViewFrustum, const Unk_Vec4f* pBox);

// ===========================================================================
// frustum-corners.cpp (TU 1273)
// ===========================================================================
void     sub_0addb30();
void     sub_0addb40(Unk_Vec4f* pCorners, const Unk_RenderCamera* pCam, float nearDist, float farDist);
Unk_Vec4 sub_0ade240(Unk_Vec4 plane, Unk_Vec4 point, Unk_Vec4 dir);

// ===========================================================================
// vis-probe.cpp (TU 1271)
// ===========================================================================
struct Locator;   // unk/bound-frame.h

// Render debug options block (data 0x1526120); bytes tested by Decode [V 0xadc7eb..0xadcaa9].
extern uint8_t g_1526120[];

// Visibility region record, stride 0x48 [V 0xadc687].
struct Unk_VisRegion
{
    uint8_t  pad_00[4];
    uint32_t m_04;              // +0x04 priority: regions below the best one are skipped [V]
    uint8_t  pad_08[8];
    void*    m_10;              // +0x10 must be non-null [V 0xadc6af]
    uint8_t  pad_18[0x30];
};

// Block returned by sub_0ae1c10; +0x10 is the bit source for sub_0c01d00 [V 0xadc71c].
struct Unk_VisBlock
{
    uint8_t pad_00[0x10];
    void*   m_10;
};

struct Unk_VisInfo28
{
    uint8_t   pad_00[8];
    uint32_t* m_08;             // +0x08 precomputed bits used by Decode mode 1 [V 0xadc899]
};

// Visibility data of a background [N 'pBackground->GetVisInfo()->m_dictionarySize'].
struct Unk_VisInfo
{
    uint32_t        m_00;               // +0x00 must be 9 [V 0xadc7e1] (version [I])
    uint32_t        m_04;               // +0x04 region count [V]
    Unk_VisRegion*  m_08;               // +0x08 regions [V]
    uint32_t        m_10;               // +0x10 words of visibility bits [V]
    uint32_t        m_dictionarySize;   // +0x14 [N]
    void*           m_18;               // +0x18 dictionary (U32 entries) [V 0xadc724]
    uint8_t         pad_20[8];
    Unk_VisInfo28*  m_28;               // +0x28 [V]
};

// Background passed to Probe [N 'pBackground'].  Possibly the same object as level.h's
// Unk_LevelFrame (locators at +0x90 / +0xb0), UNRESOLVED.
struct Unk_VisBackground
{
    uint8_t      pad_000[0x90];
    uint8_t      m_loc90[0x20];         // +0x090 Locator (this frame) [V 0xadcc6f]
    uint8_t      m_locB0[0x20];         // +0x0b0 Locator (render frame) [V 0xadcc68]
    uint8_t      pad_0d0[0x28];
    Unk_VisInfo* m_pVisInfo;            // +0x0f8 GetVisInfo() [N] [V 0xadcbd7]
    uint8_t      pad_100[8];
    const char*  m_name;                // +0x108 level name in the assert message [V]
    uint8_t      pad_110[0xc];
    uint16_t     m_11c;                 // +0x11c flags (this frame) [V]
    uint8_t      pad_11e[2];
    uint16_t     m_120;                 // +0x120 flags (render frame) [V]
};

struct Unk_VisProbe
{
    void Decode(int mode, const Unk_VisInfo* pVisInfo, const Locator* pLoc, const Unk_Vec4f* pPos,
                bool flag);                                                       // 0xadc7b0 [N]
    void sub_0adc630(const Unk_VisInfo* pVisInfo, const Unk_Vec4f* pLocalPos);    // 0xadc630
    void Probe(const Unk_VisBackground* pBackground, int mode, const Unk_Vec4f* pPos);  // 0xadcb10 [N]

    uint8_t   pad_00[0xc];
    uint32_t  m_found    : 1;   // +0x0c bit 0 [V 0xadc792]
    uint32_t  m_0c_1     : 1;   // +0x0c bit 1 [V 0xadc7d2]
    uint32_t  m_numWords : 30;  // +0x0c bits 2.. [V 0xadc8a5]
    uint8_t   m_10[0x10];       // +0x10 passed to sub_0ae1c10 [V 0xadc6c3]
    uint32_t* m_20;             // +0x20 visibility bits [V]
};

// TU 1275 / TU 1402 (paths unknown), not reconstructed.  Roles [I].
bool          sub_0ae1a50(const Unk_VisRegion* pRegion, const Unk_Vec4f* pPos);   // region contains point
Unk_VisBlock* sub_0ae1c10(const Unk_VisRegion* pRegion, const Unk_Vec4f* pPos, Unk_VisProbe* pProbe,
                          void* pProbe10);
void          sub_0c01d00(uint32_t* pDst, void* pSrc, void* pDictFirst, void* pDictLast);
void          sub_0add2c0();

// 0x20-byte parameter block filled by sub_0adc2b0 for CreateVisBits [V 0xab10f3].
struct Unk_VisProbeParams
{
    uint8_t m_00[0x20];
};
// vis-probe.cpp, not reconstructed: sub_0adc2b0 (0xadc2b0), CreateVisBits (0xadcce0)
// [N assert function name 'CreateVisBits'; members m_paVisProbe, m_paFrozenProbe].
void sub_0adc2b0(Unk_VisProbeParams* pOut, void* pA, void* pB, const void* pC);
struct Unk_VisBitsSet
{
    void CreateVisBits(uint32_t mode, const Unk_VisProbeParams* pParams, bool flag);   // 0xadcce0
};

// ===========================================================================
// scene-view.cpp (TU 1246)
// ===========================================================================

// Constants block of a scene view [N 'm_pViewportConsts'].
struct Unk_ViewportConsts
{
    uint8_t   pad_000[0x2e0];
    Unk_Vec4f m_2e0;            // +0x2e0 reflection plane (SetReflectionPlane) [V]
    Unk_Vec4f m_2f0[4];         // +0x2f0 reflection info (SetReflectionInfo) [V 0xab0e29..0xab0e69]
    Unk_Vec4f m_330;            // +0x330 interactive bump position [V]
    Unk_Vec4f m_340;            // +0x340 interactive light position [V]
};

struct Unk_SceneView
{
    void SetInteractiveBumpPos(const Unk_Vec4f* pPos);              // 0xab0b60 [N]
    void SetInteractiveLightPos(const Unk_Vec4f* pPos);             // 0xab0bc0 [N]
    void SetReflectionPlane(const Unk_Vec4f* pPlane);               // 0xab0c20 [N]
    void CopyReflectionInfo(const Unk_SceneView* pOther);           // 0xab0fe0 [N]
    void sub_0ab10c0(const uint8_t* pCtx, int unused, const void* pExtra);   // 0xab10c0

    uint8_t             pad_00[8];
    Unk_VisBitsSet      m_08;                // +0x08 [V 0xab111e]
    uint8_t             pad_09[0x20 - 0x09];
    Unk_SceneView*      m_20;                // +0x20 source view, or NULL for this one [V]
    void*               m_28;                // +0x28 [V]
    Unk_ViewportConsts* m_pViewportConsts;   // +0x30 [N]
    uint8_t             pad_38[0x18];
    uint32_t            m_50;                // +0x50 view kind (1, 3, 4 tested) [V]
};

struct Unk_ab10b0
{
    uint8_t m_00;
};
uint32_t sub_0ab1090();
void     sub_0ab10a0();
void     sub_0ab10b0(Unk_ab10b0* p);
void     sub_0ab14c0();
void     sub_0ab14d0();

// ===========================================================================
// shading/parameter-lookup.cpp (TU 1343), o55-rnd-2
// ===========================================================================

// Static link record, stride 0x20 [V 0xb95fe0]; array s_meshShaderLink [N assert text].
struct Unk_MeshShaderLink
{
    const char* m_name;         // +0x00 hashed when non-null [V 0xb9600b]
    uint32_t    m_id;           // +0x08 key source when m_name is null [V 0xb96020]
    uint32_t    m_blockType;    // +0x0c [N] (6 tested)
    uint32_t    m_offset;       // +0x10 [N]
    uint8_t     pad_14[8];
    uint32_t    m_1c;           // +0x1c 3 terminates the table [V 0xb96000]
};
extern Unk_MeshShaderLink g_1538450[0x1ac];   // s_meshShaderLink [N] (data, 0x1ac entries)

// Cuckoo hash table from ndlib/util/splash.h [N assert file/function 'Insert'];
// class name is a placeholder.  122 buckets [V bucket = (U64)(seed*key)*122 >> 32].
struct Unk_SplashBucket
{
    uint32_t m_keys[4];         // +0x00 [V]
    uint32_t m_values[4];       // +0x10 payloads, m_invalid when free [V]
};
struct Unk_Splash
{
    Unk_Splash();
    uint32_t Lookup(uint32_t key) const;                // inline in splash.h
    bool     Insert(uint32_t key, uint32_t payload);    // 0xb962f0 [N]

    Unk_SplashBucket m_buckets[122];    // +0x000
    uint32_t         m_count;           // +0xf40 [V 0xb965a8]
    uint32_t         m_seed0;           // +0xf44 0x9e3779b1 [V]
    uint32_t         m_seed1;           // +0xf48 0x811c9dc5 [V]
    uint32_t         m_invalid;         // +0xf4c 0xffffffff [V]
};

// Global 0x1a7a090, 0xf60 bytes [V static initialiser 0xb965e0].
struct Unk_1a7a090
{
    Unk_1a7a090() : m_initialized(false) {}                 // inline (static initialiser 0xb965e0)
    void                      InsertKeys();                 // 0xb95fe0 [N]
    const Unk_MeshShaderLink* Find(uint32_t key) const;     // 0xb961e0 [N]

    bool       m_initialized;   // +0x00 set by sub_0b95fc0 [V 0xb95fce]
    uint8_t    pad_01[0xf];
    Unk_Splash m_table;         // +0x10
};
extern Unk_1a7a090 g_1a7a090;

uint32_t     sub_0b95fa0(uint32_t id, const char* name);   // link key [V]
void         sub_0b95fc0(Unk_1a7a090* p);                   // InsertKeys + set initialised
Unk_1a7a090* sub_0b965d0();                                 // returns &g_1a7a090

// ===========================================================================
// shadowing/shadow-frustum.cpp (TU 1344), o55-rnd-2.  Convex hull of a shadow volume
// clipped by planes.  Type names are placeholders; [N] names come from assert text in
// CullByGivenClipPlane ('m_pFace[iFace]->m_allocateIdx').
// ===========================================================================

// Polygon: vertex count, pool slot, vertex indices closed by repeating the first one.
// 0x20 bytes [V pool stride, 0xb983d4].
struct Unk_ShadowFace
{
    uint16_t m_count;           // +0x00 [V]
    uint16_t m_allocateIdx;     // +0x02 [N] pool slot (bit in the allocation mask)
    uint16_t m_idx[14];         // +0x04 [V] m_idx[m_count] repeats m_idx[0]
};

// Face list of a hull [V 0xb981f0, 0xb98220].
struct Unk_ShadowHull
{
    uint32_t        m_numFaces;     // +0x00 [V]
    uint8_t         pad_04[4];
    Unk_ShadowFace* m_pFace[12];    // +0x08 [N] m_pFace
    Unk_ShadowFace* m_68;           // +0x68 face pool, 12 slots indexed by m_allocateIdx [V 0xb983cb]
};

struct Unk_ShadowEdge
{
    uint16_t m_a;               // +0x00 [V]
    uint16_t m_b;               // +0x02 [V]
    uint16_t m_used;            // +0x04 [V]
    uint16_t pad_06;
};

// Endpoints of the edge a clip vertex was created on [V 0xb97fdc].
struct Unk_ShadowSplit
{
    uint16_t m_a;
    uint16_t m_b;
};

// Vertex buffer and cut-edge list used while clipping [V 0xb97c50, 0xb98220].  The 0x18 edge
// capacity is the limit tested in sub_0b97c50; the size of the split table is INFERRED from
// the 0x100-vertex limit.
struct Unk_ShadowClipCtx
{
    uint32_t        m_numEdges;         // +0x000 [V]
    uint32_t        m_numVerts;         // +0x004 [V]
    uint32_t        m_firstNewVert;     // +0x008 vertices from here on were created by clipping [V]
    uint8_t         pad_0c[4];
    Unk_Vec4f*      m_verts;            // +0x010 xyz, w = signed distance to the clip plane [V]
    Unk_ShadowEdge  m_edges[0x18];      // +0x018 [V]
    uint8_t         pad_d8[0x410 - 0xd8];
    Unk_ShadowSplit m_splits[0x100];    // +0x410 indexed by vertex - m_firstNewVert [V]
};

// Edge list built from a hull by sub_0b98a50 (capacity 0x80 there) [V].
struct Unk_ShadowEdgeList
{
    uint32_t       m_count;     // +0x00 [V]
    uint8_t        pad_04[0x14];
    Unk_ShadowEdge m_edges[0x80];   // +0x18 [V]
};

// Four floats, 4-byte aligned (stored with vmovups) and returned through a hidden pointer, so
// not trivially copyable [V 0xb97740].  UNRESOLVED: original vector class (same shape as
// ailib.h's Unk_GridVec).
struct Unk_Vec4u
{
    float m[4];
    Unk_Vec4u() {}
    Unk_Vec4u(__m128 v) { _mm_storeu_ps(m, v); }
    Unk_Vec4u(const Unk_Vec4u& o) { _mm_storeu_ps(m, _mm_loadu_ps(o.m)); }
    Unk_Vec4u& operator=(const Unk_Vec4u& o) { _mm_storeu_ps(m, _mm_loadu_ps(o.m)); return *this; }
    __m128 Get() const { return _mm_loadu_ps(m); }
};

Unk_Vec4u sub_0b97730(uint32_t count, const uint16_t* pIdx, const Unk_Vec4f* pVerts);  // polygon plane
void     sub_0b979d0(Unk_ShadowFace* pFace, uint16_t a, uint16_t b, uint16_t c, uint16_t d);
void     sub_0b979f0(Unk_ShadowFace* pFace, const Unk_Vec4f* pPlane, Unk_ShadowClipCtx* pCtx);
void     sub_0b97c20(const void* pUnused, uint16_t* pList, uint32_t* pCount, uint16_t value,
                     uint32_t capacity);
void     sub_0b97c50(Unk_ShadowFace* pFace, const Unk_Vec4f* pPlane, Unk_ShadowClipCtx* pCtx);
bool     sub_0b98120(const Unk_ShadowFace* pFace, const Unk_RenderCamera* pCam,
                     const Unk_Vec4f* pVerts);
void     sub_0b981f0(Unk_ShadowHull* pHull, Unk_ShadowFace* pPool);
void     sub_0b98200(Unk_ShadowHull* pHull, Unk_ShadowFace* pFace, uint16_t allocateIdx);
void     CullByGivenClipPlane(Unk_ShadowHull* pHull, const Unk_Vec4f* pPlane,
                              Unk_ShadowClipCtx* pCtx);                       // 0xb98220 [N]
void     sub_0b98430(Unk_ShadowHull* pHull, const Unk_RenderCamera* pCam, const Unk_Vec4f* pVerts);
void     sub_0b98550(Unk_ShadowHull* pHull);
void     sub_0b98a50(const Unk_ShadowHull* pHull, const void* pUnused, Unk_ShadowEdgeList* pList);

// listen-mode.cpp (TU 1235), declared by o55-caudio-2 for vox-process.cpp (0x1b93d): spawn an
// effect on a process; returns a particle reference (rax:edx).  Arguments by pointer [V]; roles [I].
struct Unk_ParticleRef;   // unk/game-object.h
class Process;            // unk/process.h
extern uint8_t g_178c858[];
Unk_ParticleRef sub_0a9d7d0(void* pListenMode, Process* p, const uint32_t* pA, const uint32_t* pB);

// ===========================================================================
// window-context.cpp (TU 1257), o55-rnd-2.  Immediate-mode 2D drawing into a window
// context (lines, rectangles, quads, pentagon markers) in 1280x720 screen space.
// ===========================================================================
struct Unk_GfxContext;   // ndgi device context (same incomplete type as unk/ndlib-fx.h)

// Dynamic vertex/index stream from ndlib/render/post/dynamic-stream-mgr.h [N assert texts
// m_pBufferStart, m_pCurrent, m_bufferSize].  0x28 bytes INFERRED from the stride of the
// frame's stream array (offsets 0x28 * k in the WindowContext constructor).
struct Unk_DynamicStream
{
    uint8_t  pad_00[8];
    void*    m_08;              // +0x08 buffer bound as the vertex stream [V 0xac4ec5]
    uint8_t* m_pBufferStart;    // +0x10 [N]
    uint8_t* m_pCurrent;        // +0x18 [N]
    uint32_t m_bufferSize;      // +0x20 [N]
    uint8_t  pad_24[4];
};

// Window context [N class name: constructor __FUNCTION__ 'WindowContext'], 0x58 bytes [V].
struct Unk_WindowContext
{
    Unk_WindowContext(uint32_t type, Unk_GfxContext* pCtx);   // 0xac4b90
    ~Unk_WindowContext();                                     // 0xac4d90 (empty)
    void* GetGlyphBuffer(int32_t fontIndex);                  // 0xac4de0 [N]; this not read

    uint32_t           m_type;  // +0x00 WindowContextType [N assert message]; -1 when disabled
    uint8_t            pad_04[4];
    Unk_GfxContext*    m_08;    // +0x08 device context [V]
    Unk_DynamicStream* m_10;    // +0x10 vertex stream [V 0xac4f8a]
    Unk_DynamicStream* m_18;    // +0x18 [V] role UNRESOLVED
    Unk_DynamicStream* m_20;    // +0x20 frame stream 3 [V]
    Unk_DynamicStream* m_28;    // +0x28 frame stream 9 [V]
    Unk_DynamicStream* m_30;    // +0x30 frame stream 10 [V]
    Unk_DynamicStream* m_38;    // +0x38 frame stream 11 [V]
    Unk_DynamicStream* m_40;    // +0x40 frame stream 12 [V]
    uint32_t           m_48;    // +0x48 [V] 0, or -1 when disabled
    uint8_t            pad_4c[4];
    void*              m_50;    // +0x50 [V] cleared
};

// Vertex of the 2D primitives, 0x10 bytes [V 0xac4f3b].
struct Unk_WindowVertex
{
    float    m_x;
    float    m_y;
    float    m_z;               // always 0 [I float]
    uint32_t m_color;
};

// Shader library (TU 1369, path unknown) [V]: +0x58 table of 0x18-byte entries, +0x70 buffer.
struct Unk_1a7c208
{
    uint8_t pad_00[0x58];
    uint8_t* m_58;              // [V 0xbb8ef0]
    uint8_t pad_60[0x10];
    void*   m_70;               // [V 0xba4db2]
};
extern Unk_1a7c208 g_1a7c208;
void* sub_0bb8ef0(Unk_1a7c208* pLib, uint32_t index);                // 0xbb8ef0 entry or NULL [V]

// TU 1351 (path unknown) window-context drawing helpers, not reconstructed.  Roles [I].
void     sub_0ba4920(Unk_WindowContext* pWin, uint32_t mode);               // render states
void     sub_0ba4980(Unk_WindowContext* pWin, void* pShaders);              // bind shaders
void     sub_0ba49b0(Unk_WindowContext* pWin, uint32_t prim, uint32_t count, uint32_t firstIndex,
                     uint32_t baseVertex);                                  // indexed draw
void     sub_0ba49f0(Unk_WindowContext* pWin, uint32_t prim, uint32_t count, uint32_t first);   // draw
void     sub_0ba4a30(Unk_WindowContext* pWin, uint32_t a, uint32_t b);
uint32_t sub_0ba4a80(Unk_WindowContext* pWin, uint32_t count, uint32_t* pOutCount,
                     uint16_t** ppOut, uint32_t a);                         // index allocation
void*    sub_0ba4d80(Unk_GfxContext* pCtx, const Unk_Vec4f* pData);         // constant buffer

// ndgi (TUs 1311 / 1312 / 1313), not reconstructed.  Argument roles UNRESOLVED.
void sub_0b2bba0(Unk_GfxContext* pCtx, uint32_t a);
void sub_0b3ac80(Unk_GfxContext* pCtx);
void sub_0b2f490(Unk_GfxContext* pCtx, void* pLayout, uint32_t a, void* pBuffer, uint32_t stride,
                 uint32_t offset, uint32_t b, uint32_t c);                  // bind vertex stream [I]

// cached-device-context.cpp (TU 1316).  Identical to the declaration in unk/ndlib-fx.h, which
// cannot be included together with this header (it declares g_179fb98 as U8[]).
void SetVsConstantBuffers(Unk_GfxContext* pCtx, uint32_t slot, uint32_t count, void* const* ppBuffers);

uint32_t sub_0ac4f80(Unk_WindowContext* pWin, void** ppOut, uint32_t count);
void     sub_0ac4da0();
void     sub_0ac4db0(Unk_WindowContext* pWin);
void     sub_0ac4e40(Unk_WindowContext* pWin, uint32_t color, float x0, float y0, float x1, float y1);
void     sub_0ac5250(Unk_WindowContext* pWin, uint32_t color, float x0, float y0, float x1, float y1,
                     float yTip);
void     sub_0ac5440(Unk_WindowContext* pWin, uint32_t color, float x0, float y0, float x1, float y1,
                     float x2, float y2, float x3, float y3);
void     sub_0ac55d0(Unk_WindowContext* pWin, uint32_t color, float x0, float y0, float x1, float y1);
void     sub_0ac57c0(Unk_WindowContext* pWin, uint32_t color, float x0, float y0, float x1, float y1,
                     float yTip);

// ===========================================================================
// lighting/lightenv-funcs.cpp (TU 1440), o55-rnd-2.  Type names are placeholders.
// ===========================================================================

// Point light record, 0x30 bytes [V stride 0xc26cad].
struct Unk_PointLightRec
{
    Unk_Vec4f m_color;          // +0x00 rgb, w intensity [I] [V 0xc26b94]
    Unk_Vec4f m_pos;            // +0x10 position [V 0xc26b98]
    uint8_t   pad_20[0xc];
    uint32_t  m_flags;          // +0x2c bit 0 / bit 1 select the falloff terms [V 0xc26c1d]
};

// Spot light record, 0x40 bytes [V stride 0xc26e23].
struct Unk_SpotLightRec
{
    Unk_Vec4f m_color;          // +0x00 [V]
    Unk_Vec4f m_pos;            // +0x10 [V]
    uint8_t   pad_20[8];
    float     m_28;             // +0x28 [V 0xc26b1d] role UNRESOLVED
    uint32_t  m_flags;          // +0x2c [V 0xc26d8e]
    Unk_Vec4f m_30;             // +0x30 [V 0xc26b2f] direction [I]
};

// Light lists scanned by sub_0c26b40 [V].
struct Unk_LightLists
{
    uint8_t            pad_00[0x30];
    uint32_t           m_numPoint;  // +0x30
    uint8_t            pad_34[4];
    Unk_PointLightRec* m_point;     // +0x38
    uint32_t           m_numSpot;   // +0x40
    uint8_t            pad_44[4];
    Unk_SpotLightRec*  m_spot;      // +0x48
};

// Packed dominant light written by the functions below: three vectors [V 0xc26ac0].
struct Unk_PackedLight
{
    Unk_Vec4f m_00;             // color * intensity, w = position w
    Unk_Vec4f m_10;             // position xyz, w = 0 (point) or m_28 (spot)
    Unk_Vec4f m_20;             // (0, 0, 1, 0) for point lights, m_30 for spot lights
};

// Weighted blend of one light into a capacity-1 accumulator [V 0xc26260].
struct Unk_LightBlend
{
    Unk_Vec4f m_a[1];           // +0x00
    Unk_Vec4f m_b[1];           // +0x10 w = accumulated weight
    int32_t   m_count;          // +0x20 [V signed compare 0xc26284]
};

// Object with light-env flags at +0x30 and four vectors at +0x680 [V 0xc26e50].
struct Unk_LightEnvState
{
    uint8_t   pad_000[0x30];
    uint32_t  m_30;             // flags: bits 24-25 tested, bits 26-29 cleared [V]
    uint8_t   pad_034[0x680 - 0x34];
    Unk_Vec4f m_680;
    Unk_Vec4f m_690;
    Unk_Vec4f m_6a0;
    Unk_Vec4f m_6b0;
};

// lightenv-funcs.cpp, not reconstructed (3192 bytes).  Parameter roles UNRESOLVED.
void BlendLightProbe(void* a, void* b, const Unk_Vec4f* pPos, uint32_t c, void* d, void* e, float f,
                     uint32_t g, void* h);   // 0xc26ef0 [N assert function name]

void sub_0c26260(const Unk_Vec4f* pLight, Unk_LightBlend* pBlend);
void sub_0c26ac0(Unk_PackedLight* pOut, const Unk_PointLightRec* pLight);
void sub_0c26b00(Unk_PackedLight* pOut, const Unk_SpotLightRec* pLight);
void sub_0c26b40(const Unk_Vec4f* pSphere, const Unk_LightLists* pLists, Unk_PackedLight* pOut,
                 float best, float limit);
void sub_0c26e40(Unk_LightEnvState* p);
void sub_0c26e50(Unk_LightEnvState* p, const void* pUnused1, const void* pUnused2, const Unk_Vec4f* pSrc);
void sub_0c26ea0(void* a, uint32_t c, void* d, void* e, uint32_t g, const Unk_Vec4f& pos, float f,
                 uint32_t unused, void* h, void* b);

// ===========================================================================
// lighting/lightenv-mgr.cpp (TU 1309), o55-rnd-2.  Type names are placeholders.
// ===========================================================================

// Head direction record, 0x20 bytes [V copy 0xb24d03].
struct Unk_HeadDirectionInfo
{
    Unk_Vec4f m_00;
    Unk_Vec4f m_10;
};

// Light-env record, 0x40 bytes [V stride 0xb254ed].
struct Unk_LightEnvRec
{
    uint8_t            pad_00[0x18];
    Unk_LightEnvState* m_18;    // +0x18 flags at +0x30 read [V 0xb254fb] (type [I])
    uint8_t            pad_20[0x18];
    uint32_t           m_38;    // +0x38 >= 0x30000000 selects the record [V 0xb254f1]
    uint8_t            pad_3c[4];
};

// Light-env manager [I one object: all offsets come from functions of this TU].
struct Unk_LightEnvMgr
{
    void AddHeadInfoToList(const Unk_HeadDirectionInfo* pInfo);   // 0xb24cb0 [N]

    uint64_t              m_00;                     // +0x0000 [V 0xb22eb0]
    uint8_t               pad_08[8];
    Unk_HeadDirectionInfo m_headInfo[0x200];        // +0x0010 [N kNumHeadDirectionInfo = 0x200]
    uint8_t               pad_4010[4];
    uint32_t              m_numHeadDirectionInfo;   // +0x4014 [N]
    uint8_t               pad_4018[4];
    uint32_t              m_401c[2];                // +0x401c record counts [V]
    uint8_t               pad_4024[4];
    Unk_LightEnvRec*      m_4028[2];                // +0x4028 record arrays [V]
    uint8_t               pad_4038[0x4c40 - 0x4038];
    float                 m_4c40;                   // +0x4c40 [V] -1 after reset
    uint32_t              m_4c44;                   // +0x4c44 [V]
};

// Light probe query, 0x18 bytes [V 0xb25750]; 4 slots [N kMaxLightProbeQueries].
struct Unk_LightProbeQuery
{
    float    m_pos[3];
    uint8_t  pad_0c[4];
    uint64_t m_10;
};
// Light probe result, 0x30 bytes [V 0xb256bf].
struct Unk_LightProbeResult
{
    Unk_Vec4f m_00;
    Unk_Vec4f m_10;
    Unk_Vec4f m_20;
};
extern Unk_LightProbeQuery  g_1961b90[4];
extern Unk_LightProbeResult g_1961bf0[4];
extern uint32_t             g_1961cb0;      // s_numLightProbeQueries [N assert text]
extern uint32_t             g_1961cb4;      // s_numLightProbeResults [N assert text]
extern uint8_t              g_1694450;      // debug flag tested by sub_0b25490 [V]

// lightenv-mgr.cpp, not reconstructed.  Parameter roles UNRESOLVED.
void CollectLightTreeNodeInfoStructure(Unk_LightEnvMgr* pMgr, void* a, uint32_t b);   // 0xb251f0 [N]

void                 sub_0b22eb0(Unk_LightEnvMgr* pMgr);
void                 sub_0b22ed0(Unk_LightEnvMgr* pMgr);
void                 sub_0b22f00(Unk_LightEnvMgr* pMgr, uint32_t index);
void                 sub_0b24c90(Unk_LightEnvMgr* pMgr);
uint32_t             sub_0b24ca0(const Unk_LightEnvMgr* pMgr);
void                 sub_0b25490(Unk_LightEnvMgr* pMgr, void* a, uint32_t b);
void                 sub_0b25560(Unk_LightEnvMgr* pMgr);
void                 sub_0b25620();
Unk_LightProbeResult GetProbeQueryResult(int32_t index);    // 0xb25630 [N]
void                 AddProbeQuery(const Unk_Vec4f* pPos);  // 0xb256f0 [N]
uint32_t             sub_0b25780();

#endif // UNK_RENDER_H
