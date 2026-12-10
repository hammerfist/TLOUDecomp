// Shared provisional declarations for shared/src/ndlib/render/ core files: render-globals.cpp
// (TU 1249), view-frustum.cpp (TU 1267), frustum-corners.cpp (TU 1273), vis-probe.cpp
// (TU 1271), scene-view.cpp (TU 1246), and the ndgi / ingame-shaders callees they use.
// NOT an original header.  Owner: o55-rnd-1.  Others may append; do not reorder.
//
// Evidence tags: [V] read/written as described (address given), [N] name from image text
// (assert text, function-name strings), [I] inferred.
//
// Note: this header holds the one declaration of g_179fb98 (full layout proven by its owning
// TU, render-globals.cpp); unk/ndlib-fx.h includes it.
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
    Unk_Mat44 m_000;            // +0x000 matrix [I role] [V 0xac7a23, read transposed] (o55-rnd-4)
    Unk_Mat44 m_040;            // +0x040 matrix [I role: world to view] [V 0xac6348] (o55-rnd-4)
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

// cached-device-context.cpp (TU 1316).  The only declaration (unk/ndlib-fx.h includes this header).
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
    Unk_Vec4f          m_00;    // +0x00 passed by reference as the position of sub_0c26ea0 [V 0xc25d5a] (o55-rnd-3)
    uint8_t            pad_10[8];
    Unk_LightEnvState* m_18;    // +0x18 flags at +0x30 read [V 0xb254fb] (type [I])
    uint8_t            pad_20[8];
    uint32_t           m_28;    // +0x28 index into Unk_ForegroundLightEnvParams::m_28 [V 0xc25d38] (o55-rnd-3)
    uint32_t           m_2c;    // +0x2c passed on to sub_0c26ea0 [V 0xc25d3c] (o55-rnd-3)
    uint8_t            pad_30[8];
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

// ===========================================================================
// lighting/foreground-light-env.cpp (TU 1439), o55-rnd-3.  Type names are placeholders.
// ===========================================================================

// Parameter block built by sub_0b24d30 (0xc0 bytes, allocated with sub_0c81190) and read by
// CreateForegroundLightEnvsList / CreateLightEnvUpdateJob [V 0xb24d68..0xb24ec8].
struct Unk_ForegroundLightEnvParams
{
    const uint8_t*   m_00;      // +0x00 u32 at +0x28 tested == 0 [V 0xc25df6]
    const uint8_t*   m_08;      // +0x08 byte at +0x61 tested != 0 [V 0xc25ded]
    Unk_LightEnvRec* m_10;      // +0x10 records, 0x40 stride [V 0xc25d17]
    uint32_t         m_18;      // +0x18 [V 0xc25d41] (from mgr +0x4010 [V 0xb24d88])
    uint8_t          pad_1c[4];
    void*            m_20;      // +0x20 [V 0xc25d46] (mgr +0x4040 [V 0xb24d81])
    Unk_Vec4f*       m_28;      // +0x28 16-byte elements indexed by Unk_LightEnvRec::m_28 [V 0xc25d5d]
    uint8_t          pad_30[0x70 - 0x30];
    float            m_70;      // +0x70 [V 0xc25d4b]
};

// Job argument, 0x20 bytes per job [V 0xc25eed..0xc25f1f].
struct Unk_ForegroundLightEnvJob
{
    Unk_ForegroundLightEnvParams* m_00;   // +0x00
    Unk_LightBlend*               m_08;   // +0x08
    uint32_t                      m_10;   // +0x10 first record
    uint32_t                      m_14;   // +0x14 end record (exclusive)
    struct Unk_JobHandle*         m_18;   // +0x18 written by sub_0c6ad30
};

// 0xc23c80, 8268 bytes, not reconstructed.  Return value unused by its callers.
void sub_0c23c80(Unk_LightEnvRec* pRec, Unk_ForegroundLightEnvParams* pParams, Unk_LightBlend* pBlend,
                 uint32_t n, float f);
void sub_0c23870(const float* pIn, float (*pOut)[9]);
void CreateLightEnvUpdateJob(uint64_t arg);                                                // 0xc25cd0 [N]
void CreateForegroundLightEnvsList(uint32_t count, Unk_ForegroundLightEnvParams* pParams); // 0xc25dc0 [N]

// ===========================================================================
// lighting/ssr.cpp (TU 1302), o55-rnd-3.  Type names are placeholders.
// ===========================================================================

// ingame-shaders.cpp (TU 1233), not reconstructed: look-up by name id in the shader library
// g_178c798; the result points at an 8-byte slot of the library's table (+0x20).
void** sub_0a9a3c0(void* pLib, uint32_t nameId);   // 0xa9a3c0 [N assert function 'GetVsShaderByNameId']
void** sub_0a9a520(void* pLib, uint32_t nameId);   // 0xa9a520 [N assert function 'GetPsShaderByNameId']

// ndgi (TUs 1313 / 1314), not reconstructed.  sub_0b49490 never reads rdi; it rounds size up
// to 16 and names the object 'ConstantBuffer' [V 0xb494d7].
void* sub_0b49490(void* pDevice, const uint32_t* pMemType, uint32_t size, uint16_t a, const void* pInit);
void  sub_0b43570(void** ppBuffer);   // 0xb43570 release a constant buffer [I]

// Shader pair, 0x18 bytes [V 0xb11081..0xb11089].
struct Unk_SsrPass
{
    void** m_vs;                // +0x00 from sub_0a9a3c0
    void** m_ps;                // +0x08 from sub_0a9a520
    void*  m_10;                // +0x10 0 [V]
};

// SSR render object at g_1959cb0 [V 0xa86ddc], 0x98 bytes touched.
struct Unk_Ssr
{
    void*       m_cb;           // +0x00 constant buffer, 0x140 bytes [V 0xb1105e]
    Unk_SsrPass m_pass[6];      // +0x08 [V]
};

// Settings block g_1a88070 (owning TU UNRESOLVED): SSR tuning values edited by the debug
// menu of sub_0b11180 [N menu item text].  Only the touched offsets are declared.
struct Unk_1a88070
{
    uint8_t  pad_000[0x188];
    uint32_t m_188;             // +0x188 [V 0xac7d0a, through Unk_RenderViewCtx::m_10] (o55-rnd-4)
    uint8_t  pad_18c[0x29c - 0x18c];
    float   m_29c;              // 'Screen Edge Fadeout'
    float   m_2a0;              // 'Depth Compare Threshold Scale'
    float   m_2a4;              // 'Max Reflected Roughness'
    float   m_2a8;              // 'Roughness Fadeout Scale'
    float   m_2ac;              // 'Direction Fadeout Scale'
    float   m_2b0;              // 'Max Depth Difference'
    float   m_2b4;              // 'Near Fade-in Start'
    float   m_2b8;              // 'Near Fade-in Length'
    float   m_2bc;              // 'Far Fade-out Start'
    float   m_2c0;              // 'Far Fade-out Length'
    float   m_2c4;              // 'Trace Start Step Size'
    float   m_2c8;              // 'Trace Step Multiplier'
    int32_t m_2cc;              // 'Max Steps'
    int32_t m_2d0;              // 'Num Binary Steps'
    float   m_2d4;              // 'Roughness Blur Scale'
    float   m_2d8;              // 'Roughness Blur Power'
    // (appended by o55-rnd-4; read by UpdateConstBuffer 0xb11ae0 through Unk_RenderViewCtx::m_10)
    uint8_t pad_2dc[0x2ec - 0x2dc];
    float   m_2ec;
    float   m_2f0;
};
extern Unk_1a88070 g_1a88070;

struct Unk_DMenu;
void sub_0b11020(Unk_Ssr* pSsr, void* pDevice);
void sub_0b11180(void* pUnused, Unk_DMenu* pParent);
void sub_0b11770(Unk_Ssr* pSsr);
// (o55-rnd-4)
struct Unk_RenderViewCtx;   // defined with sub_0abb180 below
void UpdateConstBuffer(Unk_Ssr* pSsr, Unk_GfxContext* pCtx, const Unk_RenderViewCtx* pView);   // 0xb11780 [N]
void sub_0b11e90(Unk_Ssr* pSsr, Unk_GfxContext* pCtx);

// ===========================================================================
// lighting/ambient-probe-cache-mgr.cpp (TU 1305), o55-rnd-3.  Type names are placeholders.
// ===========================================================================

// Cached ambient cube, 0x10 bytes [V 0x4000-byte array of 0x400, swapped as 16 bytes 0xb1efcb].
struct Unk_AmbientCube
{
    uint64_t m_key;     // +0x00 quantised position key; bit 63 flag, bit 0 cleared for hashing [V 0xb1f598]
    uint8_t  pad_08[2];
    uint8_t  m_0a;      // +0x0a age: incremented each sub_0b1ee90 pass, entry freed at 2 [V 0xb1eed9]
    uint8_t  m_0b;      // +0x0b 3 for entries 0..0x37f, 4 for 0x380..0x3ff [V 0xb1ee18]
    uint8_t  pad_0c[4];
};

// Hash table slot, 10 bytes [V stride 0xa, 0xb1ec42]; 0x620 slots.
struct __attribute__((packed)) Unk_AmbientHashSlot
{
    uint64_t m_subHash; // +0x00 [N 'm_subHash'] 1 = kAmbientCubeInvalidHash [N, V 0xb1ed90]
    uint16_t m_id;      // +0x08 cube index, 0xffff empty [V]
};

// Ambient probe cache manager at g_1959d90 [V 0xa86c48].
struct Unk_AmbientProbeCacheMgr
{
    Unk_AmbientCube*     m_cubes;       // +0x0000 [V 0xb1edeb]
    uint8_t              pad_0008[0x4010 - 0x8];
    uint64_t             m_used[16];    // +0x4010 1024-bit in-use mask [V 0xb1ee2d]
    uint32_t             m_4090;        // +0x4090 next free cube below 0x380 after compaction [V 0xb1f131]
    uint8_t              pad_4094[4];
    Unk_AmbientHashSlot* m_pHashTable;  // +0x4098 [N assert text] [V 0xb1ee52]
};

void     sub_0b1eaa0(Unk_Vec4f* pOut, const Unk_Vec4f* pSh);
void     sub_0b1eb40(Unk_Vec4f* pOut, const Unk_Vec4f* pDir, const Unk_Vec4f* pCoef);
uint32_t sub_0b1ec00(const Unk_AmbientProbeCacheMgr* pMgr, uint64_t key);
void     AddIdToHashTable(Unk_AmbientProbeCacheMgr* pMgr, uint64_t key, uint16_t id);   // 0xb1eca0 [N]
void     sub_0b1ed80(Unk_AmbientProbeCacheMgr* pMgr);
void     sub_0b1edb0(Unk_AmbientProbeCacheMgr* pMgr);
void     sub_0b1ee90(Unk_AmbientProbeCacheMgr* pMgr);
// 0xb1f270 (first clear bit of a 16-qword array) is declared in unk/job.h.
bool     sub_0b1f3f0(Unk_AmbientProbeCacheMgr* pMgr, void* pUnused, const Unk_Vec4f* pPos,
                     Unk_AmbientCube** ppOut, bool alloc);

// ===========================================================================
// lighting/ambient-shadows.cpp (TU 1310), o55-rnd-3.  Type names are placeholders.
// ===========================================================================

// ingame-shaders.cpp (TU 1233), not reconstructed: look-up by name.
void** sub_0a99dd0(void* pLib, const char* name);   // 0xa99dd0 [N assert function 'GetVsShaderByName']
void** sub_0a9a030(void* pLib, const char* name);   // 0xa9a030 [N assert function 'GetPsShaderByName']

// ndgi (TUs 1313 / 1314), not reconstructed.  The device argument (rdi) is never read.
// 16-byte texture description read by CreateTextureMap2d; field split [I], values [V 0xb25da9].
struct Unk_TextureDesc2d
{
    uint16_t m_00;              // 0x200 (width [I])
    uint16_t m_02;              // 0x80 (height [I])
    uint8_t  m_04;              // 1
    uint8_t  m_05;              // 1
    uint8_t  m_06;              // 0x3d (format [I])
    uint8_t  m_07;
    uint32_t m_08;              // 0x10001
    uint32_t m_0c;              // 8
};
struct Unk_TextureInitData
{
    const void* m_data;         // +0x00
    uint64_t    m_08;           // +0x08 0x200 (row pitch [I])
};
extern uint8_t g_1528300[];     // initial texel data (0xff bytes) [V 0xb25dc7]
void* CreateTextureMap2d(void* pDevice, const uint32_t* pMemType, const Unk_TextureDesc2d* pDesc,
                         const Unk_TextureInitData* pInit, void** ppSecond);   // 0xb3e2d0 [N]
void* sub_0b406c0(void* pDevice, void* pTexture, uint32_t format);            // 0xb406c0 view [I]
void* sub_0b49580(void* pDevice, const uint32_t* pMemType, uint32_t stride, uint32_t count, uint16_t a,
                  const void* pInit);                                           // 0xb49580 'StructuredBuffer'
void  sub_0b3fbf0(void** ppTexture);   // 0xb3fbf0 release texture [I]
void  sub_0b41620(void** ppView);      // 0xb41620 release view [I]

struct Unk_GoAmbientOccluders;   // nd-game-object.cpp (file-local type)

// Ambient shadow manager (constructor 0xb25970, set-up 0xb25d90), 0x218c bytes touched.
struct Unk_AmbientShadows
{
    volatile int64_t m_lock;             // +0x0000 spin lock (unk/memory.h idiom) [V 0xb25a3d]
    uint8_t          pad_0008[8];
    uint64_t         m_010;              // +0x0010 0 [V 0xb25979]
    uint8_t          pad_0018[0xa0 - 0x18];
    uint8_t          m_0a0;              // +0x00a0 [V]
    uint8_t          pad_00a1[7];
    uint64_t         m_0a8[2];           // +0x00a8 [V]
    uint8_t          pad_00b8[8];
    uint64_t         m_0c0;              // +0x00c0 [V]
    uint8_t          pad_00c8[0x100 - 0xc8];
    uint8_t          m_100;              // +0x0100 [V]
    uint8_t          pad_0101[7];
    uint64_t         m_108[2];           // +0x0108 [V]
    uint8_t          pad_0118[8];
    uint64_t         m_120;              // +0x0120 [V]
    uint8_t          pad_0128[0x160 - 0x128];
    Unk_GoAmbientOccluders** m_occluders;        // +0x0160 at most 0x40 [V 0xb25a63]
    uint32_t         m_numOccluders;             // +0x0168
    uint8_t          pad_016c[0x180 - 0x16c];
    void**           m_volumeOccluders;          // +0x0180 at most 0x40 [V 0xb25c83]
    uint32_t         m_numVolumeOccluders;       // +0x0188
    uint8_t          pad_018c[4];
    void*            m_190;                      // +0x0190 freed by sub_0b26180 [V]
    uint8_t          pad_0198[0x1c1 - 0x198];
    bool             m_showOccluders;            // +0x01c1 [N menu 'Show Ambient Occluders']
    bool             m_showInfluenceRadius;      // +0x01c2 [N menu 'Show Occluder Influence Radius']
    uint8_t          pad_01c3[0x1dc - 0x1c3];
    float            m_bilateralWeight;          // +0x01dc 1.0 [N menu 'Shadow Bilateral Weight']
    float            m_bilateralOffset;          // +0x01e0 0 [N menu 'Shadow Bilateral Offset']
    uint8_t          pad_01e4;
    bool             m_blurShadows;              // +0x01e5 false [N menu 'Blur Shadows']
    bool             m_bilateralUpsampling;      // +0x01e6 true [N menu 'Use Bilateral Upsampling']
    uint8_t          pad_01e7[9];
    void**           m_vs;                       // +0x01f0 'AmbientShadowVolume_VS'
    void**           m_ps;                       // +0x01f8 'AmbientShadowVolume_PS'
    void*            m_200;                      // +0x0200 0
    void*            m_texture;                  // +0x0208 CreateTextureMap2d
    void*            m_210;                      // +0x0210 view of m_texture
    void*            m_218;                      // +0x0218 structured buffer 0x40 x 0x200
    void*            m_220;                      // +0x0220 [V zeroed only]
    void*            m_228;                      // +0x0228 released with sub_0b41620
    void*            m_230;                      // +0x0230 constant buffer 0x80
    void*            m_238;                      // +0x0238 [V zeroed only]
    void*            m_240;                      // +0x0240 constant buffer 0x80
    int64_t          m_zombieFrame[500];         // +0x0248 frame number of each zombie list
    Unk_GoAmbientOccluders* m_zombieLists[500];  // +0x11e8
    int32_t          m_numZombiePointerLists;    // +0x2188 [N assert text] < kMaxNumZombieOccluderPointers (500)
};

void  sub_0b25970(Unk_AmbientShadows* p);
void  sub_0b25a00(void);
void  sub_0b25a10(Unk_AmbientShadows* p, Unk_GoAmbientOccluders* pList, uint32_t unused);
void  sub_0b25ad0(Unk_AmbientShadows* p, Unk_GoAmbientOccluders* pList);
void  AddCubemapAmbientOccludersList(Unk_AmbientShadows* p, void* pList);       // 0xb25b70 [N]
void  RemoveCubemapAmbientOccludersList(Unk_AmbientShadows* p, void* pList);    // 0xb25bd0 [N]
void  sub_0b25c30(Unk_AmbientShadows* p, void* pList, uint32_t unused);
void  sub_0b25cf0(Unk_AmbientShadows* p, void* pList);
void  sub_0b25d90(Unk_AmbientShadows* p, void* pDevice);
void  sub_0b25f50(Unk_AmbientShadows* p, Unk_DMenu* pParent);
void  sub_0b26180(Unk_AmbientShadows* p);
void* sub_0b26200(const Unk_AmbientShadows* p);
void* sub_0b26210(const Unk_AmbientShadows* p);
void  AddOccludersListToZombieList(Unk_AmbientShadows* p, Unk_GoAmbientOccluders* pList);   // 0xb27020 [N]
void  sub_0b27100(Unk_AmbientShadows* p);
void  sub_0b27240(Unk_AmbientShadows* p);
// (o55-rnd-4)
// Occluder lists read by sub_0b26220 [V 0xb2627e]; type and roles [I].  Elements are 0x40 bytes.
struct Unk_AmbientOccluderGpu
{
    Unk_Vec4f m[4];
};
struct Unk_AmbientOccluderList
{
    const Unk_AmbientOccluderGpu* m_data;   // +0x00
    uint32_t                      m_count;  // +0x08
};
struct Unk_AmbientOccluderLists
{
    uint8_t                         pad_000[0x100];
    const Unk_AmbientOccluderList** m_lists;   // +0x100
    uint8_t                         pad_108[0x830 - 0x108];
    uint64_t                        m_count;   // +0x830
};
void sub_0b26220(Unk_AmbientShadows* p, Unk_GfxContext* pCtx, const Unk_AmbientOccluderLists* pLists,
                 const Unk_RenderCamera* pCam);
void sub_0b26960(const Unk_AmbientShadows* p, Unk_GfxContext* pCtx);
// ndgi (TUs 1312-1316), not reconstructed.  Same prototypes as movie-rendering.cpp's local ones
// where that file declares the callee.  Roles [I].
void* sub_0b43970(void* pDevice, void* pBuffer, uint32_t unused);   // view of a buffer (only rsi read) [V]
void  sub_0b30860(Unk_GfxContext* pCtx);
void  sub_0b30870(Unk_GfxContext* pCtx);
void  sub_0b327b0(Unk_GfxContext* pCtx, void* pShader);                          // compute shader
void  sub_0b32210(Unk_GfxContext* pCtx, uint32_t slot, uint32_t count, void* const* ppViews);
void  sub_0b32030(Unk_GfxContext* pCtx, uint32_t slot, uint32_t count, const void* pSamplers);
void  sub_0b32230(Unk_GfxContext* pCtx, uint32_t slot, uint32_t count, void* const* ppUavs);
void  sub_0b322f0(Unk_GfxContext* pCtx, uint32_t slot, uint32_t count, void* const* ppUavs,
                  const void* pCounts);                                          // r8 read as 64 bits [V]
void  sub_0b31df0(Unk_GfxContext* pCtx, uint32_t slot, uint32_t count, void* const* ppBuffers);
void  sub_0b30400(Unk_GfxContext* pCtx, uint32_t x, uint32_t y, uint32_t z, void* p);   // dispatch
extern void* g_180cb98;   // passed to sub_0b30400 by sub_0b26960 [V 0xb26aa0]

// ===========================================================================
// cubemap-set.cpp (TU 1259), o55-rnd-3.  Type names are placeholders.
// ===========================================================================

void sub_0b04350(void* pRes);   // 0xb04350 (TU 1297) release unless +0x40 < 0 or +0x3c != 0 [V]

// Cubemap entry, 0x18 bytes [V stride 0xac6f82].
// Cubemap resource [I]: only +0x10 is read (bound as a pixel-shader texture, 0xac7ef2) [V].
struct Unk_CubemapRes
{
    uint8_t pad_00[0x10];
    void*   m_10;               // +0x10 texture [I]
};

struct Unk_CubemapEntry
{
    Unk_CubemapRes* m_res;      // +0x00 released by sub_0b04350; +0x10 read by 0xac7fe7
    void*      m_cb;            // +0x08 constant buffer (sub_0b43570)
    Unk_Vec4f* m_pos;           // +0x10 16-byte vector copied by 0xac7fde
};

// Draw resources of the cubemap pass, 0x48 bytes [V 0xac62f0; size from the next member at
// +0x6098 of Unk_CubemapSet] (o55-rnd-4).  Roles [I].
struct Unk_CubemapDraw
{
    void*    m_00;              // +0x00 vertex-shader constant allocator (sub_0b436b0)
    void*    m_08;              // +0x08 pixel-shader constant allocator (sub_0b436b0)
    void*    m_10;              // +0x10 vertex buffer (sub_0b2f490, stride 0xc)
    void*    m_18[4];           // +0x18 index buffers, indexed by 3 - lod (sub_0b2f670)
    uint32_t m_38[4];           // +0x38 index counts, indexed by 3 - lod (sub_0b301c0)
};
// Vertex / pixel shader pair (sub_0b4c540 / sub_0b4c580) [V 0xac666d].
struct Unk_ShaderPair
{
    void* m_vs;
    void* m_ps;
};

// Cubemap set [I one object; offsets from this TU only].
struct Unk_CubemapSet
{
    uint32_t         m_numCubemaps;           // +0x0000 [N assert 'm_numCubemaps == 0']
    uint8_t          pad_0004[4];
    Unk_CubemapEntry m_entries[0x400];        // +0x0008 [I count: 0x6008 - 8 = 0x400 * 0x18]
    uint32_t         m_6008;                  // +0x6008 [V 0xac7d6b]
    uint8_t          pad_600c[4];
    void*            m_6010;                  // +0x6010 buffer (sub_0b43570) [V 0xac6839]
    void*            m_6018;                  // +0x6018 buffer (sub_0b43570) [V 0xac6845]
    // (appended by o55-rnd-4)
    uint8_t          pad_6020[0x30];
    Unk_CubemapDraw  m_6050;                  // +0x6050 passed to sub_0ac62f0 [V 0xac7efe]
    Unk_ShaderPair   m_6098;                  // +0x6098 passed to sub_0ac62f0 [V 0xac7f0a]
};

// Element of the page table filled by sub_0ac7de0, 0x18 bytes [V 0xac7e9e].
struct Unk_CubemapRef
{
    Unk_CubemapSet* m_set;      // +0x00
    uint32_t        m_index;    // +0x08
    uint8_t         pad_0c[4];
    void*           m_10;       // +0x10
};
// Page table (inlined from corelib/containers/page-table.h [N assert file]): 8 pages of 0x100
// elements, allocated on demand with alignment 0x10 [V 0xac7e10..0xac7ea7].
struct Unk_CubemapRefTable
{
    uint32_t        m_allocCtx;   // +0x00 allocation context id
    uint8_t         pad_04[4];
    uint64_t        m_count;      // +0x08
    int32_t         m_pageCount[8];  // +0x10
    Unk_CubemapRef* m_pages[8];   // +0x30
};

// Seven buffers released by sub_0ac62a0 [V].
struct Unk_0ac62a0
{
    void* m_00;
    void* m_08;
    void* m_10;
    void* m_18;
    void* m_20;
    void* m_28;
    void* m_30;
};

// Source / destination of the copy in sub_0ac5f60 [V 0xac5f60].
struct Unk_0ac5f60Block { Unk_Vec4f m[11]; };
struct Unk_0ac5f60Src
{
    Unk_0ac5f60Block m_00;
    uint32_t         m_b0;
    uint32_t         m_b4;
    uint64_t         m_b8;
};
struct Unk_0ac5f60Dst
{
    Unk_0ac5f60Block m_00;
    uint32_t         m_b0;
    uint32_t         m_b4;
    uint32_t         m_b8;      // 0
    uint8_t          pad_bc[4];
    uint64_t         m_c0;
};

void sub_0ac5f60(Unk_0ac5f60Dst* pDst, const Unk_0ac5f60Src* pSrc);
void sub_0ac62a0(Unk_0ac62a0* p);
void sub_0ac6830(Unk_CubemapSet* pSet);
void sub_0ac6f60(Unk_CubemapSet* pSet);
// Not reconstructed (1862 / 1145 bytes); argument roles UNRESOLVED.
void sub_0ac70f0(Unk_CubemapSet* pSet, void* a, void* b, void* c, Unk_CubemapEntry* pEntry);
void sub_0ac78c0(Unk_CubemapSet* pSet, void* a, void* b, void* c);
void sub_0ac7840(void);
void sub_0ac7850(Unk_CubemapSet* pSet, void* a, void* b, void* c);
void sub_0ac7de0(Unk_CubemapSet* pSet, void* a, Unk_CubemapRefTable* pTable);
// (o55-rnd-4)
struct Unk_RenderViewCtx;   // defined below
void sub_0ac62f0(Unk_CubemapDraw* pDraw, Unk_GfxContext* pCtx, const Unk_RenderViewCtx* pView, uint32_t lod,
                 const Unk_Vec4f* pPos, float scale, const Unk_ShaderPair* pShaders,
                 int32_t numTextures, void* const* ppTextures, const void* pData, uint32_t dataSize);
void sub_0ac7d40(Unk_CubemapSet* pSet, void* a, void* b, void* c);
void sub_0ac7d90(Unk_CubemapSet* pSet, Unk_GfxContext* pCtx);
void sub_0ac7ed0(Unk_CubemapSet* pSet, Unk_GfxContext* pCtx, const Unk_RenderViewCtx* pView,
                 const Unk_CubemapEntry* pEntry, float scale);
void sub_0ac7f80(Unk_CubemapSet* pSet, Unk_GfxContext* pCtx, const Unk_RenderViewCtx* pView);

// ---- render callees used by cubemap-set.cpp / ssr.cpp / ambient-shadows.cpp (o55-rnd-4).
// Not reconstructed; argument roles [I] unless stated.
// TU 1250 (path unknown): returns p->+0x28->+0x28 [V 0xabb180]; 53 callers.  The result is
// read as a render camera (+0x40 / +0x80 matrices, +0x230 position) [I].
// View context passed to sub_0abb180 by cubemap-set.cpp and ssr.cpp [I one type].  Its +0x10
// points to an object read at the offsets of the SSR settings g_1a88070 (+0x29c..+0x2d8, the
// same fields in the same order) [I same type].
struct Unk_RenderViewCtx
{
    uint8_t      pad_00[0x10];
    Unk_1a88070* m_10;          // +0x10 [V 0xac7d0a, 0xb117cb]
};
const Unk_RenderCamera* sub_0abb180(const Unk_RenderViewCtx* pView);
// ndgi device context (TUs 1312-1316).
void sub_0b2f670(Unk_GfxContext* pCtx, void* pIndexBuffer, uint32_t format, uint32_t offset);  // bind index buffer [I]
void sub_0b2f710(Unk_GfxContext* pCtx, uint32_t primType);                                     // primitive type [I]
void sub_0b301c0(Unk_GfxContext* pCtx, uint32_t count, uint32_t a, uint32_t b);                // indexed draw [I]
void sub_0b32740(Unk_GfxContext* pCtx, void* p);                                               // reads only rsi [V]
void sub_0b4c540(Unk_GfxContext* pCtx, void* pVs);                                             // set vertex shader [I]
void sub_0b4c580(Unk_GfxContext* pCtx, void* pPs);                                             // set pixel shader [I]
void SetPsSamplers(Unk_GfxContext* pCtx, uint32_t slot, uint32_t count, void* const* ppSamplers);   // 0xb4bf30

// ---- render/interface/texture-map.cpp (TU 1291): texture wrapper, for the TUs that embed it
// (icon-manager.cpp, TU 1023; appended by o55-ndnet-6).  texture-map.cpp defines the methods
// against an identical file-local class of the same name; proposal: have it include this.
// The inline constructor is [V] at 0x994e70 (icon-manager.cpp clears +0x00, +0x08 and the
// byte +0x10 of every embedded wrapper).  Release (0xafa960) is called as the free function
// below because every caller passes esi = 1 that the body never reads (see unk/ndlib-fx.h,
// which holds the same prototype).
class Unk_TextureMap
{
public:
    Unk_TextureMap() : m_pTexture(NULL), m_pView(NULL), m_valid(false) {}   // INFERRED (inline)
    void Create(const void* pSrc);                                          // 0xafa800
    void CreateFromRGBA8(uint32_t width, uint32_t height, uint32_t depth, uint32_t format,
                         const void* pPixels);                              // 0xafa870
    bool CreateFromPreset(uint32_t index);                                  // 0xafa930

    void*    m_pTexture;   // +0x00 [V]
    void*    m_pView;      // +0x08 [V]
    bool     m_valid;      // +0x10 [V]
    uint32_t m_width;      // +0x14 [V]
    uint32_t m_height;     // +0x18 [V]
    uint32_t m_format;     // +0x1c [V]
};
void sub_0afa960(void* pTex, uint32_t a);   // 0xafa960 Unk_TextureMap::Release (same as ndlib-fx.h)
// ndgi/frame-submission.cpp (TU 1315) and its callees.  Appended by render-1.
// ===========================================================================

// GPU ring buffer embedded at +0x18 of Unk_GpuQueue.  Same offsets read by the
// frame-submission writer (0xb4a780) and the SDK submit at 0xdd0420 [V].
struct Unk_GpuRing
{
    uint32_t* m_pBase;          // +0x00 [V 0xb4a7d0]
    uint32_t* m_pEnd;           // +0x08 [V] reset to m_pBase + m_sizeInDwords on wrap
    uint32_t* m_pCur;           // +0x10 [V] write pointer
    uint8_t   pad_18[0x20];
    uint32_t  m_sizeInDwords;   // +0x38 [V 0xb4a83c]
};

// The queue a submit entry may target instead of the graphics ring.  Opaque in
// ngen/compute-queue-mgr.cpp (Unk_ComputeQueue); identity of the two not proven.
struct Unk_GpuQueue
{
    uint8_t                  pad_00[8];
    uint32_t                 m_vqueueId;     // +0x08 [V 0xb4a5d2] passed to the DingDong thunk
    uint8_t                  pad_0c[4];
    const volatile uint32_t* m_pReadOffset;  // +0x10 [V 0xb4a5d5] GPU read offset in dwords [I]
    Unk_GpuRing              m_ring;         // +0x18 [V]
};

// One command buffer submit, 0x50 bytes (stride at 0xb4a256 / 0xb4a6e2) [V].
struct Unk_FrameSubmitEntry
{
    Unk_GpuQueue*            m_pQueue;       // +0x00 NULL = graphics ring [V 0xb4a26f]
    void*                    m_dcbAddr;      // +0x08 [V]
    void*                    m_ccbAddr;      // +0x10 [V]
    uint32_t                 m_dcbSize;      // +0x18 bytes [V]
    uint32_t                 m_ccbSize;      // +0x1c bytes [V]
    const volatile uint64_t* m_pLabel;       // +0x20 completion label, compared with the frame number [V 0xb4a2eb]
    uint64_t                 m_submitTsc;    // +0x28 rdtsc at submit [V 0xb4a26a]
    const char*              m_pName;        // +0x30 context name ("Context '%s' ...") [V 0xb4a41c]
    uint8_t                  pad_38[0x18];
};

// Frame record a request points to [V].
struct Unk_FrameSubmitFrame
{
    int64_t  m_frameNumber;     // +0x000 [I] compared with labels, waited on minus 3
    uint8_t  pad_008[0x9c8];
    uint64_t m_flipTsc;         // +0x9d0 rdtsc after a flip submit [V 0xb49fa3]
};

// A request queued to the submission thread by sub_0b49e50 [V].
struct Unk_FrameSubmitRequest
{
    bool                  m_flip;             // +0x00 [V 0xb4a18b] submit-and-flip
    bool                  m_batch;            // +0x01 [V 0xb4a22d] batch entries per queue
    uint8_t               pad_02[6];
    Unk_FrameSubmitFrame* m_pFrame;           // +0x08 [V]
    int64_t               m_numEntries;       // +0x10 [V]
    Unk_FrameSubmitEntry* m_pEntries;         // +0x18 [V]
    uint8_t               pad_20[8];
    void*                 m_dcbAddr;          // +0x28 flip arguments [V 0xb4a1a7]
    void*                 m_ccbAddr;          // +0x30
    uint32_t              m_dcbSize;          // +0x38
    uint32_t              m_ccbSize;          // +0x3c
    uint32_t              m_flipMode;         // +0x40
    uint8_t               pad_44[4];
    uint32_t              m_videoOutHandle;   // +0x48
    uint8_t               pad_4c[4];
    uint32_t              m_displayBufferIndex; // +0x50
    uint8_t               pad_54[4];
    int64_t               m_flipArg;          // +0x58
};

// frame-submission.cpp (TU 1315)
void sub_0b49e50(Unk_FrameSubmitRequest* pRequest);   // 0xb49e50 queue a request (callers 0xb28810, 0xb28a30)
void sub_0b49eb0();                                   // 0xb49eb0 create the queue and the thread [I]
void sub_0b4a740();                                   // 0xb4a740 join the thread, destroy the queue [I]

// Callees in other Naughty Dog TUs (no header of their own yet).
bool sub_09b2060(int64_t frameNumber);                // 0x9b2060 frame-params.cpp (TU 1059) [I]
bool sub_09b33b0();                                   // 0x9b33b0 TU 1062 [I]
void sub_0abb870();                                   // 0xabb870 submit-done-keep-alive.cpp (TU 1251)
void sub_0b4f020(void* pCmd, uint32_t sizeInBytes);   // 0xb4f020 TU 1317, called on submit failure / timeout [I]

// Gnm (SDK, not reconstructed).  Thunks in TU 1850 tail-call the libSceGnmDriver
// imports named in the comments; argument order as the import [nid-hash import names].
int sub_0e08e30(uint32_t count, void** dcbAddrs, uint32_t* dcbSizes, void** ccbAddrs,
                uint32_t* ccbSizes);                                // 0xe08e30 -> sceGnmSubmitCommandBuffers
int sub_0e08e50(uint32_t count, void** dcbAddrs, uint32_t* dcbSizes, void** ccbAddrs,
                uint32_t* ccbSizes, uint32_t videoOutHandle, uint32_t displayBufferIndex,
                uint32_t flipMode, int64_t flipArg);               // 0xe08e50 -> sceGnmSubmitAndFlipCommandBuffers
int sub_0e08f50(uint32_t vqueueId, uint32_t nextOffsetInDwords);   // 0xe08f50 -> sceGnmDingDong
// TU 1823 / 1853 (Gnm).  Roles [I] from use.
int  sub_0dd0420(Unk_GpuQueue* pQueue, uint32_t count, void** addrs, uint32_t* sizes);   // 0xdd0420 queue submit: 0 or 0x80000001
void sub_0e0cab0(Unk_GpuRing* pRing, void* addr, uint32_t sizeInDwords);   // 0xe0cab0 write an indirect-buffer call [I]
void sub_0e0ce20(Unk_GpuRing* pRing, uint32_t numDwords);                   // 0xe0ce20 pad to the ring end [I]

// ===========================================================================
// ngen/shader-pool.cpp (TU 1443).  Appended by render-1.
// ===========================================================================

// Trailer at the end of a shader's code ("OrbShdr" in the low 7 bytes of m_signature:
// assert 'kShaderBinaryInfoSignatureMask' / 'kShaderBinaryInfoSignatureU64' [N]).
struct Unk_ShaderBinaryInfo
{
    uint64_t m_signature;   // +0x00 [N] low 56 bits 0x7264685362724f
    uint32_t m_08;          // +0x08 [V 0xc3bb11] bits 10.. = code length in dwords [I]
};

// Header / code view filled by the SDK parser 0xddce60 (TU 1832) [V].
struct Unk_ShaderCodeView
{
    const uint32_t* m_pHeader;   // +0x00 source +0x34; low 23 bits of [0] = code bytes [V]
    uint32_t*       m_pCode;     // +0x08 [V]
    uint32_t        m_10;        // +0x10 [V 0xddce87]
};
void sub_0ddce60(Unk_ShaderCodeView* pOut, void* pShader);   // 0xddce60 (SDK, TU 1832) [V]

void PatchGradientAdjust(void* pShader);   // 0xc3ba30 [N] (callers 0xb6c4e0, 0xb6cc30)

// Render-target block (render-globals area).  Same declaration as unk/ndlib-fx.h, which
// cannot be included together with this header (g_179fb98 is declared differently there).
// Byte view: +0x1a6 / +0x1a8 U16 current width / height [V 0xc3ba4d, 0xc3ba69].
extern uint8_t g_17a1290[];

// ===========================================================================
// util/screen-shot.cpp (TU 1350) and its writers (screen-shot-tga/bmp/jpeg/png/exr,
// TUs 1355-1368).  Appended by render-1.
// ===========================================================================

// Pixel buffer of a screen shot.  Field names from assert text ('buffer.m_pBuffer',
// 'm_format != kScreenShotPixelFormatUndefined', 'm_width', 'm_height', 'm_stride') [N].
// Formats 1..5 have 4, 4, 8, 16, 12 bytes per pixel (table 0x11865a0) [V]; 0 is
// kScreenShotPixelFormatUndefined [N].  0x19 bytes are cleared by 0xba2670 [V].
struct Unk_ScreenShotBuffer
{
    uint8_t* m_pBuffer;   // +0x00 [N]
    int32_t  m_format;    // +0x08 [N]
    uint32_t m_width;     // +0x0c [N]
    uint32_t m_height;    // +0x10 [N]
    uint32_t m_stride;    // +0x14 [N] bytes per row
    bool     m_owned;     // +0x18 [V] set by AllocBuffer, freed by DisposeBuffer [I name]

    void AllocBuffer();    // 0xba2710 [N]
    void DisposeBuffer();  // 0xba28b0 [N]
};
enum { kScreenShotPixelFormatUndefined = 0 };   // [N assert text]

void     sub_0ba2670(Unk_ScreenShotBuffer* pBuf);                        // 0xba2670 clear
void     sub_0ba2680(Unk_ScreenShotBuffer* pBuf, uint8_t* pData, int32_t format, uint32_t width,
                     uint32_t height, uint32_t stride);                  // 0xba2680 wrap (stride 0: packed)
int32_t  sub_0ba26c0(int32_t format);                                    // 0xba26c0 bytes per pixel, -1 unknown
bool     sub_0ba26e0(const Unk_ScreenShotBuffer* pBuf);                  // 0xba26e0 'Valid()' [N assert text]
uint8_t* sub_0ba2970(const Unk_ScreenShotBuffer* pBuf, uint32_t x, uint32_t y);   // 0xba2970 pixel address

// Output rectangle size ('outputSize.m_w', 'outputSize.m_h' [N]); passed by value.
struct Unk_ScreenShotSize
{
    uint32_t m_w;   // +0x0 [N]
    uint32_t m_h;   // +0x4 [N]
};

// Screen-shot controller.  Class name from the writers' messages
// ('ScreenShotAct::StitchHiResScreenShotPng(): Not implemented yet!' etc.), printed by
// functions that take this object as `this` [N].  One instance, g_1a7b960 (0xb0 bytes:
// the type record g_1a7ba10 follows).  The ten string buffers are allocated by
// sub_0ba2510 with the same size [V].
struct ScreenShotAct
{
    int32_t  m_00;                  // +0x00 [V] -1 by default; *arg of sub_0ba2510
    int32_t  m_04;                  // +0x04 [V] hi-res tile index (sub_0ba40c0)
    int32_t  m_08;                  // +0x08 [V] cube face / video / texture index
    int32_t  m_0c;                  // +0x0c [V] sub_0ba3e20
    bool     m_10;                  // +0x10 [V] cube-map source choice (sub_0ba3070)
    bool     m_11;                  // +0x11 [V] cube-map shot pending
    bool     m_12;                  // +0x12 [V] video shot pending
    bool     m_13;                  // +0x13 [V] screen shot pending
    int32_t  m_14;                  // +0x14 [V] output type: 0 bmp, 1 tga, 2 png, 3 jpg, 4 server,
                                    //            5 exr, 6 cube-map raw (names table 0x14f21f0)
    int32_t  m_18;                  // +0x18 [V] stitch argument (sub_0ba3bd0)
    bool     m_1c;                  // +0x1c [V]
    bool     m_1d;                  // +0x1d [V] hi-res stitch pending
    bool     m_1e;                  // +0x1e [V] stereo stitch pending
    char*    m_20;                  // +0x20 [V] file name
    char*    m_pSnapshotPathName;   // +0x28 [N assert 'm_pSnapshotPathName'] directory
    char*    m_30;                  // +0x30 [V] script file name (sub_0ba29c0)
    char*    m_38;                  // +0x38 [V] script directory (sub_0ba29c0)
    char*    m_40;                  // +0x40 [V] full output path override
    char*    m_48;                  // +0x48 [V]
    char*    m_50;                  // +0x50 [V]
    char*    m_58;                  // +0x58 [V] tmp base directory
    char*    m_60;                  // +0x60 [V] tmp sub directory (time stamp)
    char*    m_68;                  // +0x68 [V] cube-map base name
    float    m_70[4][4];            // +0x70 [V] tile matrix, identity by default

    ScreenShotAct();                                                      // 0xba2470
    void sub_0ba2510(const int32_t* pId, uint32_t bufferSize);            // 0xba2510 allocate buffers
    void sub_0ba2660(const char* s);                                      // 0xba2660
    void sub_0ba29c0(const char* dir, const char* name);                  // 0xba29c0 ($script::take-screenshot)
    void TakeAScreenShot(bool useScriptName);                             // 0xba2a00 [N]
    void sub_0ba2c30(const char* s);                                      // 0xba2c30
    void sub_0ba2c40(bool first);                                         // 0xba2c40
    void sub_0ba2c80(const char* s);                                      // 0xba2c80
    void sub_0ba2c90(const char* s);                                      // 0xba2c90
    void sub_0ba2ca0(const char* s);                                      // 0xba2ca0
    void sub_0ba2cb0();                                                   // 0xba2cb0
    void sub_0ba3070();                                                   // 0xba3070 (RenderFrameJob)
    void sub_0ba31f0(const char* dir, const char* name, const Unk_ScreenShotBuffer* pBuffer,
                     uint32_t srcX, uint32_t srcY, Unk_ScreenShotSize outputSize);   // 0xba31f0 'DumpFrame' [N assert]
    void DumpFrameRaw(const char* dir, const char* name, const Unk_ScreenShotBuffer* pBuffer,
                      uint32_t srcX, uint32_t srcY, Unk_ScreenShotSize outputSize);  // 0xba38d0 [N]
    void sub_0ba3b80(char* pOut, const char* dir, const char* name, const char* ext) const;   // 0xba3b80
    void sub_0ba3bd0(int32_t arg, bool flag);                             // 0xba3bd0
    void sub_0ba3be0(bool flag);                                          // 0xba3be0
    void sub_0ba3bf0();                                                   // 0xba3bf0 (RenderFrameJob)
    void sub_0ba3c80();                                                   // 0xba3c80 (RenderFrameJob)
    void sub_0ba3d00(int32_t face);                                       // 0xba3d00 cube-map face
    void sub_0ba3e20(int32_t value);                                      // 0xba3e20
    bool sub_0ba31d0() const;   // 0xba31d0 g_181a770 +0x39c != 0 (rdi passed, not read; callers ignore it)
    void sub_0ba3e50(int32_t index, bool pending);                        // 0xba3e50 video shot
    void sub_0ba3fb0(int32_t count, int32_t index);                       // 0xba3fb0 tile matrix
    void sub_0ba40c0(int32_t index);                                      // 0xba40c0 hi-res tile
    void sub_0ba4160(bool left);                                          // 0xba4160 stereo eye
    void sub_0ba41c0(int32_t mode);                                       // 0xba41c0 debug render settings
    void sub_0ba4310(int32_t index, bool pending);                        // 0xba4310 texture shot

    // Writers in other TUs (not reconstructed); same argument list as sub_0ba31f0.
    void DumpFrameTga(const char* dir, const char* name, const Unk_ScreenShotBuffer* pBuffer,
                      uint32_t srcX, uint32_t srcY, Unk_ScreenShotSize outputSize);  // 0xba86c0 [N] TU 1357
    void DumpFrameBmp(const char* dir, const char* name, const Unk_ScreenShotBuffer* pBuffer,
                      uint32_t srcX, uint32_t srcY, Unk_ScreenShotSize outputSize);  // 0xbb7a60 [N] TU 1367
    void DumpFrameJpeg(const char* dir, const char* name, const Unk_ScreenShotBuffer* pBuffer,
                       uint32_t srcX, uint32_t srcY, Unk_ScreenShotSize outputSize); // 0xbb8910 [N] TU 1368
    void DumpFrameJpegToTasker(const Unk_ScreenShotBuffer* pBuffer, uint32_t srcX, uint32_t srcY,
                               Unk_ScreenShotSize outputSize);                       // 0xbb8b60 [N] TU 1368
    void sub_0ba6dd0(const char* dir, const char* name, const Unk_ScreenShotBuffer* pBuffer,
                     uint32_t srcX, uint32_t srcY, Unk_ScreenShotSize outputSize);   // 0xba6dd0 png (TU 1355)
    void sub_0bb80b0(int32_t arg, bool flag);   // 0xbb80b0 stitch hi-res bmp (TU 1367)
    void sub_0ba7cd0(int32_t arg, bool flag);   // 0xba7cd0 'StitchHiResScreenShotPng' (TU 1355) [N msg]
    void sub_0bb8cd0(int32_t arg, bool flag);   // 0xbb8cd0 stitch hi-res jpeg (TU 1368)
    void sub_0bb8710(bool flag);                // 0xbb8710 'StitchStereo3dScreenShotBmp' (TU 1367) [N msg]
    void sub_0ba7cf0(bool flag);                // 0xba7cf0 stereo png (TU 1355)
    void sub_0bb8cf0(bool flag);                // 0xbb8cf0 stereo jpeg (TU 1368)
};
extern ScreenShotAct g_1a7b960;   // the controller [V 0xba450f]

bool     sub_0ba2d00(Unk_ScreenShotBuffer* pOut, uint32_t renderTarget);   // 0xba2d00 GPU read-back into pOut
const char* sub_0ba24e0();                    // 0xba24e0 screen-shot base directory
void     sub_0ba1cd0(char* pOut);             // 0xba1cd0 "YYYYMMDD_hhmmss" (UTC)
void     sub_0ba3ce0();                       // 0xba3ce0
const char* sub_0ba3cf0(int32_t face);        // 0xba3cf0 cube face name (PosX ... NegZ)
const char* sub_0ba44e0(int32_t type);        // 0xba44e0 output type extension, '???' when > 6
void     sub_0ba4490();                       // 0xba4490 request the screen-shot camera

// Out-of-line helpers of the writers (0xba66e0 / 0xba6a30 in TU 1354, 0xba6df0 in TU 1355),
// called by sub_0ba31f0.  Roles [I].
void     sub_0ba6df0(const char* dir, const char* name, const Unk_ScreenShotBuffer* pBuffer,
                     uint32_t srcX, uint32_t srcY, Unk_ScreenShotSize outputSize,
                     int32_t type);           // 0xba6df0 hand-off of a frame (type 3 jpg, 4 server, 5 exr)
uint32_t sub_0ba66e0(int32_t compression, uint32_t width, uint32_t height, uint8_t* pOut);   // 0xba66e0 EXR header, returns bytes
uint32_t sub_0ba6a30(int32_t compression, uint32_t y, uint32_t width, uint8_t* pOut,
                     const uint8_t* pRow, uint64_t rowOffset);   // 0xba6a30 EXR scan line, returns bytes

struct Unk_RenderOptions;   // below (render-options.cpp section)
bool     sub_0aebc70(const Unk_RenderOptions* pOptions);   // 0xaebc70 render-options.cpp (TU 1279): mode 6 && +0x6a2
void     sub_0a98360(void* p);                   // 0xa98360 TU 1232: empty function
extern uint8_t g_178c78c[];                      // passed to sub_0a98360 [V]
extern uint8_t g_1a85e50[];                      // settings targets: floats +0x108c..+0x1094 [V 0xba4254]
extern char    g_1a7bb30[];                      // video shot base name [V 0xba3f06]
extern char    g_1a7bb60[];                      // texture shot base name [V 0xba43fc]

// TU 1457 (path unknown): wrappers of the SDK JPEG encoder (sceJpegEnc*), used by
// screen-shot-jpeg.cpp.  0xc508c0 reads neither outW nor outH (r9, first stack slot) [V abi].
uint32_t sub_0c508b0(uint32_t width, uint32_t height);   // 0xc508b0 width * height * 4
bool     sub_0c508c0(uint32_t width, uint32_t height, uint32_t stride, const uint8_t* pData,
                     int32_t mode, uint32_t outW, uint32_t outH, uint8_t* pOut,
                     uint32_t* pSize);   // 0xc508c0 encode (mode 2: RGBA [I]); *pSize in: capacity, out: bytes

// ngen/json-dom.cpp (TU 1324).  Appended by render-1.  A DOM built from the callbacks of
// the JSON_parser library (TU 1172, unk/ndlib-io.h).  'm_type', 'kList', 'kMap', 'u_list',
// 'u_map' and the list element's 'm_value' are assert text; other fields are by offset.
enum Unk_JsonDomType
{
    kJsonDomType0 = 0,   // null (also the node's initial type)
    kJsonDomType1 = 1,   // integer (int32, truncated from the parser's long long)
    kJsonDomType2 = 2,   // float (converted from double)
    kJsonDomType3 = 3,   // bool
    kJsonDomType4 = 4,   // string (copied with sub_0bfdd60)
    kList         = 5,
    kMap          = 6,
    kJsonDomType7 = 7,   // type of the static fallback node g_1538380 [V .data]
};
struct Unk_JsonDomNode;
struct Unk_JsonDomListElem       // 0x10, operator new
{
    Unk_JsonDomNode*     m_value;    // +0x00
    Unk_JsonDomListElem* field_08;   // +0x08 next
};
struct Unk_JsonDomList           // 0x18, operator new
{
    Unk_JsonDomNode*     field_00;   // +0x00 parent (the builder's m_curr when opened)
    int32_t              field_08;   // +0x08 element count
    Unk_JsonDomListElem* field_10;   // +0x10 first element
};
struct Unk_JsonDomMapElem        // 0x18, sub_0c81090(0x18, 8)
{
    char*               field_00;    // +0x00 key
    Unk_JsonDomNode*    field_08;    // +0x08 value
    Unk_JsonDomMapElem* field_10;    // +0x10 next
};
struct Unk_JsonDomMap            // 0x18, operator new; same layout as Unk_JsonDomList
{
    Unk_JsonDomNode*    field_00;    // +0x00 parent
    int32_t             field_08;    // +0x08 element count
    Unk_JsonDomMapElem* field_10;    // +0x10 first element
};
struct Unk_JsonDomNode           // 0x10, sub_0c81090(0x10, 8)
{
    int32_t m_type;                  // +0x00 Unk_JsonDomType
    union {
        int32_t          u_08_int;
        float            u_08_float;
        bool             u_08_bool;
        char*            u_08_string;
        Unk_JsonDomList* u_list;
        Unk_JsonDomMap*  u_map;
    };                               // +0x08
};
extern Unk_JsonDomNode g_1538380;    // fallback node returned by Elem and sub_0b5a8a0 ({7, 0})

Unk_JsonDomNode*       sub_0b5a4a0(const char* path);   // 0xb5a4a0 load a file and parse it; NULL on failure
void                   sub_0b5a680(Unk_JsonDomNode* node);   // 0xb5a680 'Release' (recursive)
void                   sub_0b5a790(const Unk_JsonDomNode* node);
const Unk_JsonDomNode* GetValueFromKey(const Unk_JsonDomNode* obj, const char* key);   // 0xb5a7e0
int32_t                sub_0b5a880(const Unk_JsonDomNode* node);   // 0xb5a880 count, -1 if not a container
const Unk_JsonDomNode* sub_0b5a8a0(const Unk_JsonDomNode* obj, const char* key);   // 0xb5a8a0
const Unk_JsonDomNode* Elem(const Unk_JsonDomNode* list, int32_t index);   // 0xb5a910
int32_t                sub_0b5a990(const Unk_JsonDomNode* obj, const char* key, int32_t def);
bool                   sub_0b5aa30(const Unk_JsonDomNode* obj, const char* key, bool def);
const char*            sub_0b5aad0(const Unk_JsonDomNode* obj, const char* key);

// TU 1433 (path unknown): whole-file load through g_1743038 into an allocator-context-5
// buffer (callers: LoadShaderBinary, json-dom.cpp and others).  Roles from the code [V].
struct Unk_FileData
{
    uint8_t* m_00;   // +0x00 data (new[]), NULL when empty
    uint64_t m_08;   // +0x08 size in bytes
};
bool sub_0c1ed20(Unk_FileData* pOut, const char* path);   // 0xc1ed20 open, fstat, read, close
void sub_0c1ecf0(Unk_FileData* pData);                    // 0xc1ecf0 free (sub_0c81070) and clear

// texture/tga-reader.cpp (TU 1346).  Appended by render-1.
// Texture creation: Unk_TextureDesc2d, Unk_TextureInitData and CreateTextureMap2d are declared in
// the ambient-shadows section above (o55-rnd-3).  The init data's m_08 holds two 32-bit words
// here (row bytes, image bytes) [V tga-reader].
void     sub_0b2dbb0(uint64_t* pTexture, const char* name);   // 0xb2dbb0 empty (debug name)

struct Unk_TgaReadHeader                // the 18-byte TGA file header [V]
{
    uint8_t  field_00;              // +0x00 id length
    uint8_t  m_colorMapType;        // +0x01 assert text
    uint8_t  field_02;              // +0x02 image type (2/10 RGB, 3/11 grey, +8 RLE)
    uint8_t  pad_03[9];
    uint16_t field_0c;              // +0x0c width
    uint16_t field_0e;              // +0x0e height
    uint8_t  m_bits;                // +0x10 assert text
    uint8_t  field_11;              // +0x11 descriptor (bit 5: top-left origin)
};
bool     sub_0b9f8d0(uint32_t** ppPixels, uint32_t* pWidth, uint32_t* pHeight,
                     const Unk_TgaReadHeader* header);   // 0xb9f8d0 'UnpackTarga'
uint32_t sub_0ba0200(int32_t size);                  // 0xba0200 'MipsBySize'
uint64_t sub_0ba0320(void* pDevice, const char* path, bool mips, uint32_t* pFileSize);   // 0xba0320 load a .tga

// dev/render-options.cpp (TU 1279).  Appended by render-1.  The render debug options; the one
// instance is g_181a770 (declared elsewhere as a byte array; constructor 0xaeaf10, called
// from the static initialiser 0xaebfd0, not reconstructed).  Only the fields the reconstructed
// accessors touch are declared.  'm_subPixelIdx' and 'kMaxNumHirezCapturePass' (64) are assert text.
struct Unk_RenderOptions
{
    int32_t  field_000;              // +0x000 mode 1..6 (meaning UNRESOLVED; read by $script::is-3d?)
    int32_t  field_004;              // +0x004
    int32_t  field_008;              // +0x008
    uint8_t  pad_00c[0xe5 - 0x0c];
    uint8_t  field_0e5;              // +0x0e5
    uint8_t  pad_0e6[0x24c - 0xe6];
    float    field_24c;              // +0x24c field of view in degrees [I]
    float    field_250;              // +0x250 tan(field_24c / 2)
    uint8_t  pad_254[0x414 - 0x254];
    int32_t  field_414;              // +0x414
    uint8_t  pad_418[0x470 - 0x418];
    uint8_t  field_470;              // +0x470
    uint8_t  pad_471[0x48c - 0x471];
    int32_t  field_48c;              // +0x48c hi-res capture tiles per side, n: (2n - 1)^2 + 1 passes
    int32_t  m_subPixelIdx;          // +0x490
    uint8_t  pad_494[4];
    int64_t  field_498[64];          // +0x498 frame number of each capture pass (0 = not started)
    uint8_t  pad_698[0x69e - 0x698];
    uint8_t  field_69e;              // +0x69e
    uint8_t  field_69f;              // +0x69f
    uint8_t  pad_6a0[2];
    uint8_t  field_6a2;              // +0x6a2
    uint8_t  pad_6a3[0x7b3 - 0x6a3];
    bool     field_7b3;              // +0x7b3 cached-device-context.cpp: skip redundant state sets (loaded as a bool [V 0xb4c55d])
};
void     sub_0aebad0(Unk_RenderOptions* p, float degrees);   // 0xaebad0
void     sub_0aebb10(Unk_RenderOptions* p);                  // 0xaebb10
bool     sub_0aebb50(const Unk_RenderOptions* p);            // 0xaebb50 mode 3
bool     sub_0aebb60(const Unk_RenderOptions* p);            // 0xaebb60 mode 2
bool     sub_0aebb70(const Unk_RenderOptions* p);            // 0xaebb70 mode 2, 4 or 5
bool     sub_0aebb90(const Unk_RenderOptions* p);            // 0xaebb90 mode 2 or 3
bool     sub_0aebba0(const Unk_RenderOptions* p);            // 0xaebba0 mode 4 or 5
bool     sub_0aebbb0(const Unk_RenderOptions* p);            // 0xaebbb0 mode 5
bool     sub_0aebbc0(const Unk_RenderOptions* p);            // 0xaebbc0
bool     sub_0aebbf0(const Unk_RenderOptions* p);            // 0xaebbf0 mode 4
bool     sub_0aebc00(const Unk_RenderOptions* p);            // 0xaebc00
bool     sub_0aebc30(const Unk_RenderOptions* p);            // 0xaebc30 mode 1 or 6
bool     sub_0aebc50(const Unk_RenderOptions* p);            // 0xaebc50 mode 1, 3 or 6
bool     sub_0aebc90(const Unk_RenderOptions* p);            // 0xaebc90 mode 6
int32_t* sub_0aebca0(Unk_RenderOptions* p);                  // 0xaebca0 &field_004
int32_t* sub_0aebcb0(Unk_RenderOptions* p);                  // 0xaebcb0 &field_008
int32_t  sub_0aebcc0(const Unk_RenderOptions* p);            // 0xaebcc0 field_000
int32_t  sub_0aebcd0(const Unk_RenderOptions* p);            // 0xaebcd0 number of hi-res capture passes
int32_t  sub_0aebce0(const Unk_RenderOptions* p, int32_t n); // 0xaebce0 the same for n (p not read)
bool     IsHiresCaptureFrameDone(const Unk_RenderOptions* p, uint32_t frame);   // 0xaebcf0
Unk_Vec4 GetCameraScaleOffset(Unk_RenderOptions* p);         // 0xaebd70 (scale, scale, offset x, offset y)
void     sub_0aebea0(Unk_RenderOptions* p, int32_t value);   // 0xaebea0 field_008 = value
void     sub_0aebeb0(Unk_RenderOptions* p);                  // 0xaebeb0 choose the mode from field_004 / field_008
int32_t  sub_0aebf30(const Unk_RenderOptions* p);            // 0xaebf30
void     sub_0aebf50(Unk_RenderOptions* p, bool on);         // 0xaebf50

// TU 1245 (path unknown): returns true (body 'mov al, 1').  rdi = &g_179f820.
struct Unk_179f820;
bool     sub_0ab0670(const Unk_179f820* p);   // 0xab0670

// util/exr-image.cpp (TU 1362).  Appended by render-1.  The OpenEXR writer behind the cutscene
// capture screenshots (CutsceneCaptureRenderSaveScreenshotBufferToDisk).  Layout from the
// constructor 0xbaf650 (stores +0x00..+0x37), the destructor 0xbaf670 and the adders.
struct Unk_AllocContext;
struct Unk_ExrAttribute            // 0x28 bytes [V: stride of both arrays]
{
    const char* m_name;            // +0x00 sorted with strcmp (0xbaf7b0)
    const char* m_type;            // +0x08 EXR type name ("string", ...)
    const void* m_data;            // +0x10 owned copy unless (m_flags & 1)
    uint64_t    m_size;            // +0x18
    uint32_t    m_flags;           // +0x20 bit 0: data not owned
    uint8_t     pad_24[4];
};
struct Unk_ExrChannel              // 0x28 bytes; only +0x18 (freed by the destructor) is known
{
    uint8_t     pad_00[0x18];
    void*       field_18;          // +0x18
    uint8_t     pad_20[8];
};
struct Unk_ExrImage
{
    uint32_t          m_context;   // +0x00 allocator context of every owned buffer
    uint8_t           pad_04[4];
    Unk_ExrChannel*   field_08;    // +0x08 channels
    uint64_t          field_10;    // +0x10 channel count
    Unk_ExrAttribute* field_18;    // +0x18 attributes (capacity 64)
    uint64_t          field_20;    // +0x20 attribute count
    uint32_t          field_28;    // +0x28 width [I]
    uint8_t           pad_2c[4];
    uint32_t          field_30;    // +0x30 height [I]
    uint8_t           pad_34[4];
};
void     sub_0baf650(Unk_ExrImage* p, const Unk_AllocContext* context);   // 0xbaf650 constructor
void     sub_0baf670(Unk_ExrImage* p);                                    // 0xbaf670 destructor
int      sub_0baf7b0(const void* a, const void* b);                       // 0xbaf7b0 attribute name compare
bool     sub_0bb06d0(Unk_ExrImage* p, const char* name, const char* type, const void* data,
                     uint64_t size, uint32_t flags);                      // 0xbb06d0 add attribute
bool     sub_0bb0760(Unk_ExrImage* p, const char* name, const char* value);   // 0xbb0760 add "string" attribute
// 0xbb0800 (not reconstructed): add a channel covering (x0, y0)..(x1, y1).  Parameter types from
// the register use of its one caller 0xbb0f30. INFERRED.
bool     sub_0bb0800(Unk_ExrImage* p, const char* name, uint32_t x0, uint32_t y0, uint32_t x1,
                     uint32_t y1, const void* data, int32_t type, uint64_t xStride, uint64_t yStride);
bool     sub_0bb0f30(Unk_ExrImage* p, const char* name, const void* data, int32_t type,
                     uint64_t xStride, uint64_t yStride);                 // 0xbb0f30 whole-image channel

// ndgi/cached-device-context.cpp (TU 1316).  Appended by render-1.  Redundant-state filters in
// front of the ndgi-orbis-device-context.cpp setters (TU 1312): each remembers the last value in
// the context and skips the device call when g_181a770 +0x7b3 is set and nothing changed.
// SetVsConstantBuffers is declared above.
void     SetPsConstantBuffers(Unk_GfxContext* pCtx, uint32_t slot, uint32_t count, void* const* ppBuffers);   // 0xb4bb90
void     SetVsSamplers(Unk_GfxContext* pCtx, uint32_t slot, uint32_t count, void* const* ppSamplers);          // 0xb4bd60
void     SetPsSamplers(Unk_GfxContext* pCtx, uint32_t slot, uint32_t count, void* const* ppSamplers);          // 0xb4bf30
void     SetVsTextures(Unk_GfxContext* pCtx, uint32_t slot, uint32_t count, void* const* ppTextures);          // 0xb4c100
void     SetPsTextures(Unk_GfxContext* pCtx, uint32_t slot, uint32_t count, void* const* ppTextures);          // 0xb4c320
// Blend state: pBlendFactor NULL means (1, 1, 1, 1); the cache is bypassed unless
// targetMask == 0xff and pMask == NULL.  targetMask: render targets 0..7 that take the state's
// control word; pMask (NULL = all bits) is ANDed with the state's second word (0xb2f730).
void     sub_0b4b840(Unk_GfxContext* pCtx, void* pBlendState, const float* pBlendFactor, const uint32_t* pMask,
                     uint8_t targetMask);                                                   // 0xb4b840
void     sub_0b4b920(Unk_GfxContext* pCtx, void* pDepthState, uint32_t stencilRef);   // 0xb4b920 [I]
void     sub_0b4b980(Unk_GfxContext* pCtx, void* pRasterState);                       // 0xb4b980 [I]
void     sub_0b4c540(Unk_GfxContext* pCtx, void* p);                                  // 0xb4c540
void     sub_0b4c580(Unk_GfxContext* pCtx, void* p);                                  // 0xb4c580
bool     sub_0b4c5c0(Unk_GfxContext* pCtx, void* p);   // 0xb4c5c0 stores p; true if unchanged and caching on

// ndgi-orbis-device-context.cpp (TU 1312) and ndgi-orbis-device.cpp (TU 1313), not
// reconstructed.  Argument types from the cached wrappers above; roles UNRESOLVED.
void     sub_0b2f730(Unk_GfxContext* pCtx, void* pBlendState, const float* pBlendFactor, const uint32_t* pMask,
                     uint8_t targetMask);
void     sub_0b2f7f0(Unk_GfxContext* pCtx, void* pDepthState, uint32_t stencilRef);
void     sub_0b2ff00(Unk_GfxContext* pCtx, void* pRasterState);
void     sub_0b31bb0(Unk_GfxContext* pCtx, uint32_t slot, uint32_t count, void* const* pp);   // VS constant buffers
void     sub_0b31c70(Unk_GfxContext* pCtx, uint32_t slot, uint32_t count, void* const* pp);   // PS constant buffers
void     sub_0b31f10(Unk_GfxContext* pCtx, uint32_t slot, uint32_t count, void* const* pp);   // VS samplers
void     sub_0b31f70(Unk_GfxContext* pCtx, uint32_t slot, uint32_t count, void* const* pp);   // PS samplers
void     sub_0b321b0(Unk_GfxContext* pCtx, uint32_t slot, uint32_t count, void* const* pp);   // VS textures
void     sub_0b321d0(Unk_GfxContext* pCtx, uint32_t slot, uint32_t count, void* const* pp);   // PS textures
void     sub_0b32430(Unk_GfxContext* pCtx, void* p);
void     sub_0b325c0(Unk_GfxContext* pCtx, void* p);
void     sub_0b43d00(void* const* ppTexture, void* p);   // TU 1313: sub_0b2de20(*ppTexture, p)

// ndgi device context layout (TUs 1312 and 1316).  Appended by render-1.  Unk_GfxContext is kept
// incomplete in the shared headers; these files cast it to this view.  Only offsets the two TUs
// touch are declared.  +0x000 is the Gnmx graphics context (unk/gnmx.h), +0x2e8 the TU 1824 member.
struct Unk_NdgiDeviceContext
{
    uint8_t  pad_0000[0x30c];
    uint32_t field_030c;                         // +0x030c sub_0b28520 result [V 0xb32930]
    uint8_t  pad_0310[0xe888 - 0x310];
    uint8_t  field_e888;                         // +0xe888 set / cleared by 0xb308e0 / 0xb308f0
    uint8_t  pad_e889[0xe8c0 - 0xe889];
    void*    field_e8c0;                         // +0xe8c0 passed to sub_0b43d00 (cached-device-context.cpp)
    uint8_t  pad_e8c8[0x10];
    // Cached state (cached-device-context.cpp).  Array names from assert text.
    void*    field_e8d8;                         // +0xe8d8 blend state
    float    field_e8e0[4];                      // +0xe8e0 blend factor
    void*    field_e8f0;                         // +0xe8f0 depth state [I]
    uint32_t field_e8f8;                         // +0xe8f8 stencil reference [I]
    uint8_t  pad_e8fc[4];
    void*    field_e900;                         // +0xe900 raster state [I]
    void*    m_ahCurrentVsConstantBuffers[16];   // +0xe908
    void*    m_ahCurrentPsConstantBuffers[16];   // +0xe988
    void*    m_ahCurrentVsSamplerStates[16];     // +0xea08
    void*    m_ahCurrentPsSamplerStates[16];     // +0xea88
    void*    m_ahCurrentVsTextures[128];         // +0xeb08
    void*    m_ahCurrentPsTextures[128];         // +0xef08
    void*    field_f308;                         // +0xf308
    void*    field_f310;                         // +0xf310
    void*    field_f318;                         // +0xf318
};

// ndgi-orbis-device-context.cpp (TU 1312).  Appended by render-1 (the declarations of
// sub_0b2f730 .. sub_0b325c0 above belong to it as well).  Roles UNRESOLVED unless noted.
extern void* g_19b39b0;   // six pointer slots with a setter and a getter each [V 0xb2e6b0..0xb2e760]
extern void* g_19b39b8;
extern void* g_19b39c0;
extern void* g_19b39c8;
extern void* g_19b39d0;
extern void* g_19b39d8;
void   sub_0b2e6b0(void* p);   void* sub_0b2e710(void);
void   sub_0b2e6c0(void* p);   void* sub_0b2e720(void);
void   sub_0b2e6d0(void* p);   void* sub_0b2e730(void);
void   sub_0b2e6e0(void* p);   void* sub_0b2e740(void);
void   sub_0b2e6f0(void* p);   void* sub_0b2e750(void);
void   sub_0b2e700(void* p);   void* sub_0b2e760(void);
// 0xb2e770 (not reconstructed): arguments 2 and 3 are 64-bit and swap roles between callers.
void   sub_0b2e770(Unk_GfxContext* pCtx, uint64_t a, uint64_t b, uint32_t dwords, bool c);
void   sub_0b2ea30(Unk_GfxContext* pCtx, uint64_t a, uint64_t b, uint32_t dwords, bool c);
void   sub_0b2ec50(Unk_GfxContext* pCtx, uint32_t value);
void   sub_0b2ec70(Unk_GfxContext* pCtx, void* p, uint32_t value);
void   sub_0b2ecb0(Unk_GfxContext* pCtx, void* p, uint32_t value);
void   sub_0b2f3b0(Unk_GfxContext* pCtx, void* p, uint32_t count);
void   sub_0b2f710(Unk_GfxContext* pCtx, uint32_t index);
void   sub_0b2fd00(Unk_GfxContext* pCtx);
void   sub_0b30570(Unk_GfxContext* pCtx);
void   sub_0b30580(Unk_GfxContext* pCtx);
void   sub_0b30590(Unk_GfxContext* pCtx);
void   sub_0b305b0(Unk_GfxContext* pCtx, uint32_t value);
void   sub_0b306d0(Unk_GfxContext* pCtx, void* p, uint64_t value);
void   sub_0b306f0(Unk_GfxContext* pCtx, void* p);
void   sub_0b30710(Unk_GfxContext* pCtx, void* p);
void   RunUserReadBackCallback(uint64_t arg);   // 0xb30730 job entry: calls the function at *arg with arg
void   sub_0b30880(Unk_GfxContext* pCtx);
void   sub_0b308e0(Unk_GfxContext* pCtx);
void   sub_0b308f0(Unk_GfxContext* pCtx);
void   sub_0b31160(Unk_GfxContext* pCtx);
void   sub_0b31190(Unk_GfxContext* pCtx);
void   sub_0b311a0(Unk_GfxContext* pCtx, void* p, uint32_t value);
void   sub_0b31470(Unk_GfxContext* pCtx);
void   sub_0b31a70(Unk_GfxContext* pCtx, void* p, uint32_t bytes);   // stage 2
void   sub_0b31a90(Unk_GfxContext* pCtx, void* p, uint32_t bytes);   // stage 1
void   sub_0b31ab0(Unk_GfxContext* pCtx, void* p, uint32_t bytes);   // stage 3
void   sub_0b31ad0(Unk_GfxContext* pCtx, void* p, uint32_t bytes);   // stage 0
// 0xb32090 / 0xb2fbd0 (not reconstructed): per-stage slot setters.
void   sub_0b32090(Unk_GfxContext* pCtx, uint32_t stage, uint32_t slot, uint32_t count, void* const* pp);
void   sub_0b2fbd0(Unk_GfxContext* pCtx, uint32_t stage, uint32_t slot, uint32_t count, void* const* pp);
void   sub_0b321f0(Unk_GfxContext* pCtx, uint32_t slot, uint32_t count, void* const* pp);   // stage 3
void   sub_0b32210(Unk_GfxContext* pCtx, uint32_t slot, uint32_t count, void* const* pp);   // stage 0
void   sub_0b323f0(Unk_GfxContext* pCtx, uint32_t slot, uint32_t count, void* const* pp);   // stage 1
void   sub_0b32410(Unk_GfxContext* pCtx, uint32_t slot, uint32_t count, void* const* pp);   // stage 0
void   sub_0b32920(Unk_GfxContext* pCtx, uint32_t index);
uint64_t sub_0b32ab0(Unk_GfxContext* pCtx, const uint64_t* p);   // *p (pCtx not read)
// Per-stage constant buffer / sampler setters (stage-specific copies 0xb31bb0.. / 0xb31f10..
// are declared above as VS / PS; 3 and 0 here).
void   sub_0b31af0(Unk_GfxContext* pCtx, uint32_t stage, uint32_t slot, uint32_t count, void* const* pp);
void   sub_0b31d30(Unk_GfxContext* pCtx, uint32_t slot, uint32_t count, void* const* pp);   // stage 3
void   sub_0b31df0(Unk_GfxContext* pCtx, uint32_t slot, uint32_t count, void* const* pp);   // stage 0
void   sub_0b31eb0(Unk_GfxContext* pCtx, uint32_t stage, uint32_t slot, uint32_t count, void* const* pp);
void   sub_0b31fd0(Unk_GfxContext* pCtx, uint32_t slot, uint32_t count, void* const* pp);   // stage 3
void   sub_0b32030(Unk_GfxContext* pCtx, uint32_t slot, uint32_t count, void* const* pp);   // stage 0
// ndgi-orbis-device.cpp (TU 1313): the descriptor of a buffer handle, (*ph) + 0x10 [V 0xb43550].
struct Unk_NdgiBufferDesc
{
    uint8_t  pad_00[8];
    uint64_t field_08;   // +0x08 low 16 bits: type; bit 63: m_bUniqueDynamicSingleFrameCopy (assert text)
};
Unk_NdgiBufferDesc* sub_0b43550(void* const* ph);
void   sub_0b32d40(Unk_GfxContext* pCtx);
void   sub_0b32d50(Unk_GfxContext* pCtx);
void   sub_0b32df0(Unk_GfxContext* pCtx);
struct Unk_JobNameRecord;                 // unk/job.h
extern Unk_JobNameRecord g_19b39e0;       // job-name record of RunUserReadBackCallback
void   sub_0b32ef0(void);                 // 0xb32ef0 static initialiser: registers it
void   sub_0b2f480(void);   // empty functions; signatures UNRESOLVED
void   sub_0b30560(void);
void   sub_0b30850(void);
void   sub_0b30860(void);
void   sub_0b30870(void);
void   sub_0b32ac0(void);
// ndgi-orbis.cpp (TU 1311) and ndgi-orbis-device.cpp (TU 1313), not reconstructed.
uint32_t sub_0b284f0(int32_t index);   // table 0x1177340, 17 entries; int 0x41 out of range [V]
uint32_t sub_0b28520(int32_t index);   // table 0x1177390, 5 entries [V]
uint32_t sub_0b3a660(void);            // returns the u32 at 0x1a38db0 [V]
uint32_t sub_0b3a620(void);            // frame number (sub_09b1f00) % 3 [V]

// interface/material-table.cpp (TU 1294).  Appended by render-1.  Unk_MaterialTable itself is in
// unk/ndlib-util.h (count +0x02, 0x28-byte entries +0x08 with a pointer at +0x00 and the id at +0x08).
struct Unk_MaterialTable;
struct Unk_TextureCollection           // 0x10 bytes [V 0xafdc10 stride]
{
    uint32_t m_technique;              // +0x00 compared with techniqueIndex [V]
    uint32_t m_numTextures;            // +0x04 (assert text)
    void**   m_textures;               // +0x08
};
// The texture collections of a material table.  INFERRED: the same 0x30-byte object as
// Unk_MaterialTable (data-loading.cpp allocates 0x30 bytes; 0xafeeb0 fills +0x10..+0x2f).
struct Unk_TextureCollectionSet
{
    uint8_t                pad_00[0x18];
    int32_t                m_numTextureCollections;   // +0x18 (assert text)
    uint8_t                pad_1c[4];
    Unk_TextureCollection* field_20;                  // +0x20
};
struct Unk_MaterialTableCopy           // 0x20 bytes copied by 0xafdd20 [V]
{
    uint32_t field_00;
    uint8_t  pad_04[4];
    uint64_t field_08;
    uint64_t field_10;
    uint64_t field_18;
};
struct Unk_MaterialListNode            // intrusive list node; head g_1820708 (file-static in material-table.cpp; +0x00 vtable vt_14f07c0)
{
    void*                 field_00;
    Unk_MaterialListNode* field_08;    // +0x08 previous [I]
    Unk_MaterialListNode* field_10;    // +0x10 next [I]
};
struct Unk_MasterMaterialEntry         // 0x10 bytes; table g_181e700 (0x200 entries to 0x1820700)
{
    void*    field_00;
    uint32_t field_08;                 // +0x08 key
    uint8_t  pad_0c[4];
};
extern Unk_MasterMaterialEntry g_181e700[];
extern uint32_t                g_1820700;    // entries in use
void     sub_0afd9b0(Unk_TextureCollectionSet* p);                                    // 0xafd9b0 free collections
void*    sub_0afda20(void* const* p);                                                 // 0xafda20
uint32_t sub_0afda50(const uint32_t* const* p);                                       // 0xafda50
uint32_t GetNumTexturesByIndex(const Unk_TextureCollectionSet* p, uint32_t techniqueIndex);   // 0xafdbb0
void*    GetTextureByIndex(const Unk_TextureCollectionSet* p, uint32_t techniqueIndex, uint32_t textureIndex);   // 0xafdc40
void     sub_0afdd20(Unk_MaterialTableCopy* dst, const Unk_MaterialTableCopy* src);  // 0xafdd20
void     sub_0afdd40(Unk_MaterialTable* t, void* data);                               // 0xafdd40 (data not read)
bool     sub_0afdd50(Unk_MaterialTable* t, const char* name);                         // 0xafdd50 returns true
uint32_t sub_0afe0f0(Unk_MaterialTable* table, uint32_t id);                          // 0xafe0f0 index or 0xffffffff
void     sub_0afe8a0(Unk_MaterialTable* t, void* a, uint32_t b);                      // 0xafe8a0
void     sub_0afedd0(Unk_MaterialTable* t, void* a, void* b, uint32_t c, uint32_t d); // 0xafedd0
void     sub_0afee40(Unk_MaterialTable* t, void* a, uint32_t b);                      // 0xafee40
void     sub_0afe910(Unk_MaterialTableCopy* p);                                       // 0xafe910 (not reconstructed)
void     sub_0afeeb0(Unk_MaterialTable* t, const Unk_MaterialTableCopy* src);         // 0xafeeb0
void*    sub_0aff1c0(uint32_t key);                                                   // 0xaff1c0 master table lookup
void     sub_0aff200(void (*fn)(void* p, void* arg), void* arg);                      // 0xaff200 for each master entry
void     sub_0aff260(void);                                                           // 0xaff260 list init
void     sub_0aff280(Unk_MaterialListNode* node);                                     // 0xaff280 append
void     sub_0aff2b0(Unk_MaterialListNode* node);                                     // 0xaff2b0 unlink
bool     sub_0afefb0(void);                                                           // 0xafefb0 returns true
void     sub_0afefc0(void);   // empty; signatures UNRESOLVED
void     sub_0aff1a0(void);
void     sub_0aff1b0(void);
void     sub_0aff2d0(void);
void     sub_0aff2e0(void);
// ngen/material.cpp (TU 1329), not reconstructed.
void     sub_0b6bec0(void* p, void* a, uint32_t b);
void     sub_0b6bf30(void* p, void* a, void* b, uint32_t c, uint32_t d);
void     sub_0b6c010(void* p, void* a, uint32_t b);

void   sub_0b26540(void);
// ndgi-orbis-device.cpp (TU 1313), not reconstructed: release a device object in place.
void   sub_0b3fbf0(void* pp);
void   sub_0b41620(void* pp);
void   sub_0b43570(void* pp);

// ===========================================================================
// post/post-shape-win.cpp (TU 1339).  Appended by render-1.
// ===========================================================================

// Post-shape geometry: vertex / index buffers created by sub_0b90410 [V 0xb904b6..0xb90767,
// 0xb90875, 0xb908ad] and released by sub_0b916d0.  Per-buffer roles from the vertex data
// (unit quad, full-screen triangle, quad at z = 1, cube, 10 x 10 sphere) [I].
struct Unk_PostShapes
{
    void*    m_quadVb;           // +0x00 4 vertices, stride 0x14 (x y z u v)
    void*    m_quadIb;           // +0x08 6 indices
    void*    m_triangleVb;       // +0x10 3 vertices, stride 0x14
    void*    m_quad2Ib;          // +0x18 3 indices {0, 1, 2}
    void*    m_quad2Vb;          // +0x20 4 vertices, stride 0x14, z = 1
    void*    m_stripIb;          // +0x28 4 indices {0, 1, 3, 2}
    void*    m_cubeVb;           // +0x30 8 vertices, stride 0xc
    void*    m_cubeIb;           // +0x38 36 indices
    void*    m_sphereVb;         // +0x40 stride 0x10
    void*    m_sphereIb;         // +0x48
    uint32_t m_sphereNumIndices; // +0x50
};

// TU 1314 (no source path; strings "VertexBuffer" / "IndexBuffer").  Argument roles from the
// packing into the descriptor words [V 0xb49231..0xb4927a, 0xb49369..0xb493af]; UNRESOLVED
// beyond that.
void* sub_0b49220(Unk_GfxDevice* pDev, const uint32_t* pUsage, const void* pData, uint32_t count,
                  uint32_t stride, uint16_t a, int32_t b, uint32_t c);         // vertex buffer
void* sub_0b49360(Unk_GfxDevice* pDev, const uint32_t* pUsage, const void* pData, uint32_t size,
                  uint16_t a, int32_t b, uint32_t c);                          // index buffer

// TU 1261 (no source path): sphere vertex / index counts and generation [I from the caller].
void sub_0ac9ff0(uint32_t a, uint32_t b, uint32_t* pNumVerts, uint32_t* pNumIndices);
void sub_0aca010(uint32_t a, uint32_t b, __m128* pVerts, uint16_t* pIndices);

// ndgi-orbis-device-context.cpp (TU 1312), not reconstructed.
void sub_0b2f670(Unk_GfxContext* pCtx, void* pIndexBuffer, uint32_t a, uint32_t b);   // bind index buffer [I]
void sub_0b301c0(Unk_GfxContext* pCtx, uint32_t count, uint32_t a, uint32_t b);       // indexed draw [I]
void sub_0b32740(Unk_GfxContext* pCtx, void* pShader);   // GS shader: asserts when non-NULL [N]

// TU 1351 (no source path): constant buffers holding a 4x4 matrix / one vector [V size 0x40 / 0x10].
// By value: the callers build a copy and pass its address (non-trivial Unk_Vec4 copies) [V 0xb915f5].
void* sub_0ba4cf0(Unk_GfxContext* pCtx, Unk_Mat44 mat);
void* sub_0ba4eb0(Unk_GfxContext* pCtx, Unk_Vec4 vec);

// Post-shading technique, 0x18-byte entries of the array at g_1a75f30+0x7d0 [V 0xb90d77].
struct Unk_PostTechnique
{
    void* m_vs;     // +0x00 bound with sub_0b4c540
    void* m_ps;     // +0x08 bound with sub_0b4c580
    void* m_10;     // +0x10 non-NULL selects sub_0b32920(ctx, 1) [V 0xb91670]
};

// Render globals.  Same declarations as unk/ndlib-fx.h, which cannot be included together with
// this header.  Offsets used by TU 1339: +0x508 / +0x518 constant allocators, +0x7d0 the
// post-shading technique array (0x18-byte entries) [V 0xb908f7, 0xb90ad5, 0xb90d7b].
extern uint8_t g_1a75f30[];
void* sub_0b436b0(void** pAlloc, uint32_t size, void** ppGpu);
void  sub_0b437d0(void** pAlloc, Unk_GfxContext* pCtx, void* p, uint32_t size);

// ===========================================================================
// gui/hud-quad.cpp (TU 1290).  Appended by render-1.
// ===========================================================================

// Two floats copied as one 8-byte unit [V 0xaf8032].  Same shape as unk/camera.h's Unk_Vec2f,
// kept separate so this header does not include camera.h.
struct Unk_HudVec2
{
    float x, y;
};

// HUD vertex, 0x40 bytes.  The first 0x1c bytes are copied as one block and the two vectors
// separately [V 0xaf7f30], so the vectors are the non-trivial Unk_Vec4.  Roles from the quad
// builders: position (z = 0), texcoord; +0x14 is not written by them [V 0xaf8000].
struct Unk_HudVertex
{
    float     m_pos[3];          // +0x00
    Unk_HudVec2 m_uv;              // +0x0c
    float     m_14[2];           // +0x14
    Unk_Vec4  m_color0;          // +0x20 per-corner colour [I]
    Unk_Vec4  m_color1;          // +0x30 same value on all four corners [V 0xaf8000]
};

struct Unk_HudQuad               // 0x110 bytes (0x104 used)
{
    Unk_HudVertex m_verts[4];    // +0x000 corners in order (x0,y0) (x1,y0) (x1,y1) (x0,y1)
    uint32_t      m_100;         // +0x100 0 from every builder
};

// Screen rectangle used by sub_0af8100: size, position, texcoord corners [V 0xaf8100].
struct Unk_HudRect
{
    float     m_w, m_h;          // +0x00
    float     m_x, m_y;          // +0x08
    Unk_HudVec2 m_uv0;             // +0x10
    Unk_HudVec2 m_uv1;             // +0x18
};

struct Unk_HudTextures           // four texture handles (0x20 bytes) [V 0xaf8800]
{
    void* m_tex[4];
};

// Quad drawing state: an open batch (or NULL) and the current textures [V 0xaf9841..0xaf9851].
struct Unk_HudQuadState
{
    void*           m_batch;     // +0x00
    uint8_t         pad_08[8];
    Unk_HudTextures m_textures;  // +0x10
};

// HUD draw-queue items (list node, type word, payload) [V 0xaf992a, 0xaf9704].
struct Unk_HudListNode
{
    Unk_HudListNode* m_next;
    Unk_HudListNode* m_prev;
};
struct Unk_HudTexturesItem       // type 0x3039, 0x50 bytes
{
    Unk_HudListNode m_link;      // +0x00
    uint32_t        m_type;      // +0x10
    uint32_t        pad_14;
    Unk_HudTextures m_textures;  // +0x18
    bool            m_hasColor;  // +0x38
    uint8_t         pad_39[7];
    Unk_Vec4f       m_color;     // +0x40
};
struct Unk_HudQuadItem           // type 0x303a
{
    Unk_HudListNode m_link;      // +0x000
    uint32_t        m_type;      // +0x010
    uint32_t        pad_14[3];
    Unk_HudQuad     m_quad;      // +0x020
    float           m_130;       // +0x130 from sub_0ba1150
};

// HudDrawQueue: declared in the hud-draw-queue section below (g_181db90).
class HudDrawQueue;

// nd-hud.cpp (TU 1289), not reconstructed: texture reference (table, index) returned in two
// registers by sub_0af6800 and resolved by sub_0af6920 [V 0xaf9d24..0xaf9d2e].  INFERRED roles.
struct Unk_HudTexRef
{
    const void* m_table;
    uint32_t    m_index;
};
Unk_HudTexRef sub_0af6800(void* p);
void*         sub_0af6920(Unk_HudTexRef ref);

float sub_0ba1150(void);   // TU 1348 (no source path)

// hud-quad.cpp functions not reconstructed yet.
bool  sub_0af8810(void* pBatch, const Unk_HudTextures* pTextures, const Unk_Vec4f* pColor);
void  sub_0af8d40(void* pBatch, const Unk_HudQuad* pQuad, float a);
void  sub_0af9d60(HudDrawQueue* pQueue, const Unk_HudQuadItem* pItem);   // PushItem for quad items
void  sub_0af9ab0(Unk_HudQuadState* pState, bool a);

// ===========================================================================
// gui/hud-draw-queue.cpp (TU 1286).  Appended by render-1.
// ===========================================================================
#include "unk/memory.h"   // HeapArena (leaf header: stddef/stdint only)

// HudDrawQueue [N: 'HudDrawQueue is out of space', 'Unknown HudDrawQueue::Item encountered'].
// Items are allocated from the queue's arena and appended to a circular list with a sentinel
// node by the inline PushItem (hud-draw-queue.h, line 0xcc) [V 0xaf0db0, 0xaf98b5].  Size 0x90.
struct Unk_HudDrawList               // returned by value [V 0xaf1200]; 0x19 bytes cleared
{
    Unk_HudListNode* m_first;        // +0x00
    Unk_HudListNode* m_08;           // +0x08 queue m_80
    Unk_HudListNode* m_10;           // +0x10 queue m_88
    bool             m_18;           // +0x18 only cleared
};

class HudDrawQueue
{
public:
    HudDrawQueue();                                 // 0xaf0960
    void sub_0af09a0(void* mem, uint32_t size);     // set the arena's block (INFERRED: Init)
    void sub_0af0db0();                             // push a type 0x3043 item, remember it in m_80
    void sub_0af0e90();                             // push a type 0x3044 item, remember it in m_88
    Unk_HudDrawList sub_0af1200();                  // detach the list
    void sub_0af1240();                             // empty the list and the arena (INFERRED: Reset)

    bool             m_00;           // +0x00 [V 0xaf0960]
    uint8_t          pad_01[0xf];
    HeapArena        m_arena;        // +0x10
    Unk_HudListNode  m_list;         // +0x70 sentinel: m_next first item, m_prev last item
    Unk_HudListNode* m_80;           // +0x80
    Unk_HudListNode* m_88;           // +0x88
};
extern HudDrawQueue g_181db90;       // defined in hud-draw-queue.cpp

// Draw (assert function name 'Draw' [N]): walks the items from pFirst and draws each through
// the batch.  Not reconstructed.
void sub_0af0f70(void* pBatch, Unk_HudListNode* pFirst);

// ===========================================================================
// lighting/light-rendering-win.cpp (TU 1303).  Appended by render-1.
// Same prototypes as unk/ndlib-fx.h, which cannot be included together with this header.
// ===========================================================================
extern uint8_t g_1a79368[];   // screen-quad helper of sub_0b90ea0 [V]
void  sub_0abd6e0(uint8_t* pTargets, Unk_GfxContext* pCtx, uint32_t set, void* b, void* c, void* d);
void  sub_0b90ea0(void* pQuad, Unk_GfxContext* pCtx, uint32_t a, uint32_t b, uint32_t c,
                  float x0, float y0, float x1, float y1);   // post-shape-win.cpp
// render-mgr.cpp (TU 1231), not reconstructed: binds samplers from g_179fb98 +0x18..+0x28.  [I]
void  sub_0a869f0(Unk_GfxContext* pCtx);
// render-camera.cpp (TU 1240), not reconstructed: &g_179daa0[index], 0x290-byte records
// [V 0xaa82a0]; light-rendering reads floats at +0x240 and +0x244.
const uint8_t* sub_0aa82a0(uint32_t index);

#endif // UNK_RENDER_H
