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
// message "No VS shader with name '%s'"].  The result is the signature slot.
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
    uint8_t   pad_100[0x100];
    // render-11 (TU 1240): +0x200..+0x288 and the constructor / IsValid from render-camera.cpp.
    Unk_Vec4f m_200;            // +0x200 right axis [I] [V 0xaab3c8, 0xaa9eb9]
    Unk_Vec4f m_210;            // +0x210 up axis [I] [V 0xaab377]
    Unk_Vec4f m_220;            // +0x220 direction (xyz used, w forced 0) [I] [V 0xb9814f] (o55-rnd-2)
    Unk_Vec4f m_230;            // +0x230 position (xyz used, w forced 1) [I] [V 0xb98187] (o55-rnd-2)
    float   m_240;              // +0x240 aspect (height / width in sub_0aad5b0) [I] [V 0xaad60b]
    float   m_244;              // +0x244 1 / tan(fov / 2); ortho: 1 / half width [I] [V 0xaab24b]
    float   m_248;              // +0x248 near distance [I] [V 0xad2860]
    float   m_24c;              // +0x24c far distance [I] [V 0xad2877]
    float   m_250;              // +0x250 FLT_MAX at construction, NaN-checked by IsValid [V 0xaadf87]
    float   m_254;              // +0x254 plane offset added to every plane w [I] [V 0xaa984a]
    uint8_t pad_258[8];
    Unk_Vec4f m_260;            // +0x260 (1, 1, 0, 0) at construction; read by sub_0aa8850 [V 0xaae105]
    uint8_t m_270;              // +0x270 orthographic [I] (selects m_220 over m_230: o55-rnd-2) [V 0xaa9ea8]
    uint8_t pad_271[2];         // +0x271 / +0x272 [V 0xaadfa2, 0xaa915f]
    uint8_t m_273;              // +0x273 [V 0xaadfa9]
    uint8_t m_274;              // +0x274 extra clip planes enabled [I] [V 0xad3464]
    uint8_t m_275;              // +0x275 [V 0xa62df9] cleared after sub_0aab3f0 (o55-ndfx-2)
    uint8_t m_276;              // +0x276 [V 0xaadfbe]
    uint8_t pad_277;
    float   m_278;              // +0x278 sub-rectangle bounds, -1 / -1 / 1 / 1 at construction [I] [V 0xaa9a10]
    float   m_27c;              // +0x27c
    float   m_280;              // +0x280
    float   m_284;              // +0x284
    uint8_t pad_288[8];         // size 0x290 (g_179daa0 stride) [V 0xaa82a2]

    // Constructor inlined in render-camera.cpp's static initialiser 0xaadf70 [V].
    Unk_RenderCamera()
    {
        m_250 = 3.40282347e+38f;
        m_254 = 0.0f;
        m_270 = 0;
        pad_271[0] = 0;
        m_273 = 0;
        m_274 = 0;
        m_275 = 1;
        m_276 = 0;
        m_278 = -1.0f;
        m_27c = -1.0f;
        m_280 = 1.0f;
        m_284 = 1.0f;
        m_260.m[0] = 1.0f;
        m_260.m[1] = 1.0f;
        m_260.m[2] = 0.0f;
        m_260.m[3] = 0.0f;
    }
    bool IsValid() const;       // 0xaaafd0 [N caller assert 'm_finalCamera.IsValid()' 0xa252fb]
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
void sub_0b2bba0(Unk_GfxContext* pCtx, void* pLabel);   // pLabel goes to sub_0b32d60 [V 0xb2bbba]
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

// ingame-shaders.cpp (TU 1233): look-up by name id in the shader library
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
    // (appended by o55-rnd-6)
    uint8_t pad_2f4[0x4a8 - 0x2f4];
    float   m_4a8;              // +0x4a8 [V 0xb8a3ec] pass 0xb8a3d0 runs when > 1e-4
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

// ingame-shaders.cpp (TU 1233): look-up by name.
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

// ndgi device context layout (TUs 1312 and 1316).  Appended by render-1.  Unk_GfxContext is kept
// incomplete in the shared headers; these files cast it to this view.  Only offsets the two TUs
// touch are declared.  +0x000 is the Gnmx graphics context (unk/gnmx.h), +0x2e8 the TU 1824 member.
struct Unk_NdgiDeviceContext
{
    // +0x000..+0x150: Gnmx graphics context members written by ndgi-orbis.cpp (TU 1311) [V 0xb2bba0].
    uint8_t  pad_0000[8];
    char*    field_0008;                         // +0x0008 set from +0x10 on close
    char*    field_0010;                         // +0x0010 [I] draw command write position
    uint8_t  pad_0018[0x70];
    char*    field_0088;                         // +0x0088 set from +0x90 on close
    char*    field_0090;                         // +0x0090 [I] constant command write position
    uint8_t  pad_0098[0x30];
    void*    field_00c8;                         // +0x00c8 buffer-full callback (CommandContextFullCallback)
    void*    field_00d0;                         // +0x00d0 its user data: the context itself
    uint8_t  pad_00d8[0x60];
    char*    field_0138;                         // +0x0138 set from +0x10 on close
    uint8_t  pad_0140[8];
    char*    field_0148;                         // +0x0148 set from +0x90 on close
    uint8_t  pad_0150[0x30c - 0x150];
    uint32_t field_030c;                         // +0x030c sub_0b28520 result [V 0xb32930]
    uint8_t  pad_0310[0x2590 - 0x310];
    uint8_t  field_2590[0x10];                   // +0x2590 compute resource table object (sub_0dd61e0 /
                                                 //         sub_0dd4910); size UNRESOLVED, only its address is used
    uint8_t  pad_25a0[0x3db8 - 0x25a0];
    uint8_t  field_3db8[0x10];                   // +0x3db8 pixel-shader resource table (0xb325c0); size UNRESOLVED
    uint8_t  pad_3dc8[0x55e0 - 0x3dc8];
    uint8_t  field_55e0[0x10];                   // +0x55e0 vertex-shader resource table (0xb32430); size UNRESOLVED
    uint8_t  pad_55f0[0xe6e8 - 0x55f0];
    uint8_t* field_e6e8;                         // +0xe6e8 shader of configuration 0 (byte +0x27 read) [V 0xb32e95]
    uint8_t* field_e6f0;                         // +0xe6f0 current pixel shader [V 0xb3267e]
    uint8_t* field_e6f8;                         // +0xe6f8 current compute shader [V 0xb2e94c]
    uint8_t* field_e700;                         // +0xe700 shader of configurations 0x45/0xad/0x145/0x1ad
    uint8_t  pad_e708[8];
    uint8_t* field_e710;                         // +0xe710 shader of configuration 0xb0
    uint8_t  pad_e718[0xe855 - 0xe718];
    uint8_t  field_e855;                         // +0xe855 passed to every dispatch [V 0xb30370]
    uint8_t  pad_e856[0xe878 - 0xe856];
    uint32_t field_e878;                         // +0xe878 0xd01ebeaf after init [V 0xb2b7b4]
    uint32_t field_e87c;                         // +0xe87c id given to init (or a running counter)
    void*    field_e880;                         // +0xe880 sub_0b3a800 / sub_0b3a810 result
    uint8_t  field_e888;                         // +0xe888 set / cleared by 0xb308e0 / 0xb308f0
    uint8_t  field_e889;                         // +0xe889 cleared by init
    uint8_t  field_e88a;                         // +0xe88a set when command buffers are attached
    uint8_t  m_closed;                           // +0xe88b [N '!m_closed']
    uint8_t  field_e88c;                         // +0xe88c set when init got no buffer size (Begin / End act then)
    uint8_t  field_e88d;                         // +0xe88d cleared by init and Begin
    uint8_t  pad_e88e[2];
    void*    field_e890;                         // +0xe890 second argument of init 0xb2f150
    uint64_t field_e898;                         // +0xe898 cleared by init
    uint8_t  pad_e8a0[8];
    float    field_e8a8[3];                      // +0xe8a8 viewport scale (0xb30060)
    float    field_e8b4[3];                      // +0xe8b4 viewport offset
    void*    field_e8c0;                         // +0xe8c0 passed to sub_0b43d00 (cached-device-context.cpp)
    uint32_t field_e8c8;                         // +0xe8c8 last value given to sub_0dfa680 by 0xb301c0
    uint8_t  pad_e8cc[0xc];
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

// The HUD draw queue (g_181db90): Unk_HudDrawQueue in unk/ndlib-gui.h (hud-draw-queue.cpp, TU 1286).
class Unk_HudDrawQueue;

// nd-hud.cpp (TU 1289), not reconstructed: texture reference (table, index) returned in two
// registers by sub_0af6800 and resolved by sub_0af6920 [V 0xaf9d24..0xaf9d2e].  INFERRED roles.
struct Unk_HudTexRef
{
    union {
        uint64_t m_table;   // packed id | kind << 32 in rax [V]; legacy field view used by menu callers
        uint32_t m_words[2];
    };
    uint32_t    m_index;
};
Unk_HudTexRef sub_0af6800(void* p);
void*         sub_0af6920(Unk_HudTexRef ref);

float sub_0ba1150(void);   // TU 1348 (no source path)

// hud-quad.cpp functions not reconstructed yet.
bool  sub_0af8810(void* pBatch, const Unk_HudTextures* pTextures, const Unk_Vec4f* pColor);
void  sub_0af8d40(void* pBatch, const Unk_HudQuad* pQuad, float a);
void  sub_0af9d60(Unk_HudDrawQueue* pQueue, const Unk_HudQuadItem* pItem);   // PushItem for quad items
void  sub_0af9ab0(Unk_HudQuadState* pState, bool a);

// ===========================================================================
// lighting/light-rendering-win.cpp (TU 1303).  Appended by render-1.
// Same prototypes as unk/ndlib-fx.h, which cannot be included together with this header.
// ===========================================================================
extern uint8_t g_1a79368[];   // screen-quad helper of sub_0b90ea0 [V]
void  sub_0abd6e0(uint8_t* pTargets, Unk_GfxContext* pCtx, uint32_t set, uint32_t slice, uint32_t mip,
                  bool useDefaultDepth);   // render-1: was (void* b, void* c, void* d) [V 0xabd6f4, 0xabd71a]
// sub_0b90ea0: declared in the post-shape-win.cpp section (o55-rnd-6).
// render-mgr.cpp (TU 1231), not reconstructed: binds samplers from g_179fb98 +0x18..+0x28.  [I]
void  sub_0a869f0(Unk_GfxContext* pCtx);
// render-camera.cpp (TU 1240), not reconstructed: &g_179daa0[index], 0x290-byte records
// [V 0xaa82a0]; light-rendering reads floats at +0x240 and +0x244.
// sub_0aa82a0: declared at the end of this header (returns void*).

// ---- render/ndgi/cached-device-context.cpp (TU 1316; appended by o55-rnd-5) ----
// The device context that render code passes around is the cached one: it keeps the last state
// set through it and skips redundant device calls while g_181a770[0x7b3] is set.  Class name
// UNRESOLVED (the file name suggests a cached device context); the device part below +0xe890
// belongs to ndgi-orbis-device-context.cpp (TU 1312) and is not laid out here.
// Size 0xf330, allocated with alignment 0x80 [V 0xb4ab21].  Member names [N] from the asserts.
struct Unk_AllocContext;   // unk/startup.h
enum
{
    kMaxConstantBuffers = 16,    // [N] 'startSlot + numBuffers <= kMaxConstantBuffers', value [V 0xb4b9e0]
    kMaxSamplerStates   = 16,    // [N] value [V 0xb4bd80]
    kMaxTextures        = 128,   // [N] value [V 0xb4c122]
};
struct Unk_GfxContext
{
    uint8_t  pad_0000[0xe890];
    void*    m_e890;                                         // +0xe890 [V 0xb4b348] Init argument
    uint8_t  pad_e898[0x28];
    void*    m_e8c0;                                         // +0xe8c0 [V 0xb4b341] passed to sub_0b43d00 per texture
    uint8_t  pad_e8c8[8];
    uint64_t m_e8d0;                                         // +0xe8d0 [V] only cleared
    void*    m_e8d8;                                         // +0xe8d8 [V] blend state (sub_0b4b840)
    float    m_e8e0[4];                                      // +0xe8e0 [V] blend factor
    void*    m_e8f0;                                         // +0xe8f0 [V] sub_0b4b920 state
    uint32_t m_e8f8;                                         // +0xe8f8 [V] sub_0b4b920 argument
    uint32_t m_e8fc;                                         // +0xe8fc [V] only cleared
    void*    m_e900;                                         // +0xe900 [V] sub_0b4b980 state
    void*    m_ahCurrentVsConstantBuffers[kMaxConstantBuffers];   // +0xe908 [N]
    void*    m_ahCurrentPsConstantBuffers[kMaxConstantBuffers];   // +0xe988 [N]
    void*    m_ahCurrentVsSamplerStates[kMaxSamplerStates];       // +0xea08 [N]
    void*    m_ahCurrentPsSamplerStates[kMaxSamplerStates];       // +0xea88 [N]
    void*    m_ahCurrentVsTextures[kMaxTextures];                 // +0xeb08 [N]
    void*    m_ahCurrentPsTextures[kMaxTextures];                 // +0xef08 [N]
    void*    m_f308;                                         // +0xf308 [V] vertex shader (sub_0b4c540)
    void*    m_f310;                                         // +0xf310 [V] pixel shader (sub_0b4c580)
    void*    m_f318;                                         // +0xf318 [V] sub_0b4c5c0
    uint64_t m_f320;                                         // +0xf320 [V] only cleared
    uint32_t m_f328;                                         // +0xf328 [V] Init argument
    uint32_t pad_f32c;
};

Unk_GfxContext* sub_0b4ab00(uint32_t a, void* b, uint32_t c, void* d, const Unk_AllocContext* pCtx);   // create [I]
void sub_0b4ae10(Unk_GfxContext* pCtx);                                                   // reset [I]
void sub_0b4b060(Unk_GfxContext* pCtx);                                                   // clear the cache [I]
void sub_0b4b2c0(Unk_GfxContext* pCtx, uint32_t a, void* b, uint32_t c, void* d, const Unk_AllocContext* pAllocCtx); // construct [I]
void sub_0b4b5b0(Unk_GfxContext* pCtx, uint32_t a, void* b, uint32_t c, void* d, const Unk_AllocContext* pAllocCtx); // init [I]
// pFactor: a pointer to four floats; ssr.cpp passes (1, 1, 1, 1) [V 0xb11f4e], NULL selects
// (1, 1, 1, 1).  p4 is tested as a 64-bit value and mask as a byte [V 0xb4b8b8, 0xb4b8ad]
// (o55-rnd-5: were uint32_t; callers pass 0 and 0xff).
void sub_0b4b840(Unk_GfxContext* pCtx, void* p, const float* pFactor, const void* p4, uint8_t mask);
void sub_0b4b920(Unk_GfxContext* pCtx, void* p, uint32_t a);
void sub_0b4b980(Unk_GfxContext* pCtx, void* p);
void SetPsConstantBuffers(Unk_GfxContext* pCtx, uint32_t slot, uint32_t count, void* const* ppBuffers);
void SetVsSamplers(Unk_GfxContext* pCtx, uint32_t slot, uint32_t count, void* const* ppSamplers);
void SetVsTextures(Unk_GfxContext* pCtx, uint32_t slot, uint32_t count, void* const* ppTextures);
void SetPsTextures(Unk_GfxContext* pCtx, uint32_t slot, uint32_t count, void* const* ppTextures);
bool sub_0b4c5c0(Unk_GfxContext* pCtx, void* p);   // true when p was already set and the cache is on

// The uncached device calls (ndgi-orbis-device-context.cpp TU 1312, ndgi-orbis.cpp TU 1311,
// ndgi-orbis-device.cpp TU 1313; not reconstructed).  Types from the cached wrappers.
void sub_0b2f150(Unk_GfxContext* pCtx, void* p);
bool sub_0b2b790(Unk_GfxContext* pCtx, uint32_t a, uint32_t b, void* c, uint32_t d, const Unk_AllocContext* pAllocCtx);   // returns success [V 0xb2b909] (render-1: was void)
void sub_0b2f730(Unk_GfxContext* pCtx, void* p, const float* pFactor, const void* p4, uint8_t mask);
void sub_0b2f7f0(Unk_GfxContext* pCtx, void* p, uint32_t a);
void sub_0b2ff00(Unk_GfxContext* pCtx, void* p);
void sub_0b31bb0(Unk_GfxContext* pCtx, uint32_t slot, uint32_t count, void* const* ppBuffers);    // Vs constant buffers
void sub_0b31c70(Unk_GfxContext* pCtx, uint32_t slot, uint32_t count, void* const* ppBuffers);    // Ps constant buffers
void sub_0b31f10(Unk_GfxContext* pCtx, uint32_t slot, uint32_t count, void* const* ppSamplers);   // Vs samplers
void sub_0b31f70(Unk_GfxContext* pCtx, uint32_t slot, uint32_t count, void* const* ppSamplers);   // Ps samplers
void sub_0b321b0(Unk_GfxContext* pCtx, uint32_t slot, uint32_t count, void* const* ppTextures);   // Vs textures
void sub_0b321d0(Unk_GfxContext* pCtx, uint32_t slot, uint32_t count, void* const* ppTextures);   // Ps textures
void sub_0b32430(Unk_GfxContext* pCtx, void* pVs);
void sub_0b325c0(Unk_GfxContext* pCtx, void* pPs);
void sub_0b43d00(void* const* ppTexture, void* p);

// ---- render/ndgi/frame-submission.cpp (TU 1315; appended by o55-rnd-5) ----
struct Unk_GnmQueue;   // unk/sce-gnm.h

// Frame parameter block (0xa20 bytes, ring of 32 at 0x1700c30, frame-params.cpp 0x9b2060) [V].
// The fields between m_000 and m_9d0 were filled in by o55-ndmisc-2 from frame-params.cpp
// (TU 1059): its inline constructor (static initialiser 0x9b2970) and the per-frame reset
// inlined in PrepareNewRenderFrame (0x9b1a60).  Offsets [V]; roles [I] unless noted.
struct Unk_SubmitEntry;

// Glyph batch of render/util/glyph.cpp (TU 1356; 0x10 bytes [V]).  Same declaration as the
// file-local one in glyph.cpp (appended by o55-ndmisc-2 for frame-params.cpp, which calls Init).
class Unk_GlyphBatch
{
public:
    void     Init(uint32_t maxGlyphs, uint32_t indexSlot);   // 0xba7f90
    uint32_t m_maxGlyphs;   // +0x00 [V]
    uint32_t m_count;       // +0x04 [V]
    uint32_t m_drawn;       // +0x08 [V]
    uint32_t m_indexSlot;   // +0x0c [V]
};

// Overlay of the two 0x48-byte members at +0x008 / +0x050: cleared by Clock::sub_0a74b60
// (clock.cpp, process.h) and five words zeroed by the inline constructor [V 0x9b2989].
// UNRESOLVED: the member type (Clock-sized and Clock-cleared, but Clock's constructors are
// out of line and are not called here).
struct Unk_FrameParamsClock
{
    uint8_t pad_00[0x10];
    int32_t m_10;               // +0x10 [V ctor]
    int32_t m_14;               // +0x14 [V ctor]
    uint8_t pad_18[4];
    int32_t m_1c;               // +0x1c [V ctor]
    uint8_t pad_20[0xc];
    int32_t m_2c;               // +0x2c [V ctor]
    int32_t m_30;               // +0x30 [V ctor]
    uint8_t pad_34[0x14];
};

struct Unk_FrameParams
{
    Unk_FrameParams();         // inline in frame-params.cpp (static initialiser 0x9b2970)
    void Reset();              // inline in frame-params.cpp (0x9b2970, 0x9b1a60) [I name]

    int64_t  m_000;            // +0x000 [V 0xb4a15d] frame number [I]
    Unk_FrameParamsClock m_008;   // +0x008 [V]
    Unk_FrameParamsClock m_050;   // +0x050 [V]
    uint8_t  pad_098[8];
    Unk_GfxContext*  m_0a0;    // +0x0a0 [V 0x9b1d08] 'MainDraw' context
    void*            m_0a8;    // +0x0a8 [V 0x9b1d15] sub_0b8fac0(&g_1a78788, frame)
    Unk_GfxContext** m_0b0;    // +0x0b0 [V 0x9b1dbe] 3 contexts ('MenuDrawCallThread0' x2, '2dDrawCallThread0')
    uint64_t m_0b8;            // +0x0b8 [V reset]
    uint64_t m_0c0;            // +0x0c0 [V reset]
    uint64_t m_0c8;            // +0x0c8 [V reset]
    uint8_t  pad_0d0[8];
    uint64_t m_0d8[4];         // +0x0d8 [V reset]
    uint8_t  pad_0f8[0x20];
    uint64_t m_118[3];         // +0x118 [V reset]
    uint64_t m_130[2];         // +0x130 [V reset]
    uint64_t m_140[3];         // +0x140 [V reset; ctor clears +0x148]
    float    m_158;            // +0x158 [V reset] -1.0
    uint8_t  pad_15c[4];
    uint64_t m_160;            // +0x160 [V reset]
    uint32_t m_168;            // +0x168 [V reset]
    uint8_t  m_16c;            // +0x16c [V reset] 1
    uint8_t  m_16d;            // +0x16d [V reset] 0
    uint8_t  pad_16e[0xa];
    uint64_t m_178;            // +0x178 [V reset]
    uint64_t m_180;            // +0x180 [V reset]
    uint64_t m_188;            // +0x188 [V reset]
    int64_t  m_190;            // +0x190 [V reset] -1
    uint32_t m_198;            // +0x198 [V reset]
    uint8_t  pad_19c[4];
    uint64_t m_1a0[2];         // +0x1a0 [V reset]
    uint64_t m_1b0;            // +0x1b0 [V reset]
    uint8_t  pad_1b8[0x188];
    uint32_t m_340;            // +0x340 [V ctor]
    uint8_t  pad_344[0xc];
    uint64_t m_350;            // +0x350 [V ctor] stored with xchg (atomic)
    uint8_t  pad_358[0x488];
    uint32_t m_7e0;            // +0x7e0 [V ctor]
    uint8_t  pad_7e4[0xc];
    uint64_t m_7f0;            // +0x7f0 [V ctor] stored with xchg (atomic)
    uint8_t  pad_7f8[8];
    uint64_t m_800;            // +0x800 [V ctor]
    uint8_t  pad_808[0x40];
    uint64_t m_848;            // +0x848 [V 0x9b1cea] allocator (context 0x31) slot +0xb0 result
    uint64_t m_850;            // +0x850 [V reset]
    uint64_t m_858;            // +0x858 [V reset]
    uint8_t  pad_860[0x14];
    float    m_874;            // +0x874 [V reset] 960.0
    float    m_878;            // +0x878 [V reset] 540.0
    uint8_t  pad_87c[4];
    uint8_t  m_880[0x19];      // +0x880 [V] 25 bytes cleared by ctor and reset
    uint8_t  pad_899[7];
    Unk_GlyphBatch m_8a0[4];   // +0x8a0 [V 0x9b1dc6..0x9b1e0b] Init(0x20000,0) (0x2000,1) (0x400,2) (0x1800,3)
    uint8_t  m_8e0;            // +0x8e0 [V reset]
    uint8_t  pad_8e1[7];
    uint64_t m_8e8[2];         // +0x8e8 [V reset]
    void*    m_8f8;            // +0x8f8 [V 0x9b1a31] sub_0b43f50 result, then sub_0b2d910(&m_8f8)
    uint8_t  pad_900[0xd0];
    uint64_t m_9d0;            // +0x9d0 [V 0xb49fa3] TSC after the flip was submitted
    uint64_t m_gfxEopTick;     // +0x9d8 [N] assert 'pNewFrameParams->m_gfxEopTick' (0x9b1ae9)
    uint64_t m_9e0;            // +0x9e0 [V 0x9b2118]
    uint64_t m_9e8;            // +0x9e8 [V reset]
    Unk_SubmitEntry* m_9f0;    // +0x9f0 [V 0x9b1e33] quarter of the submit-entry pool (frame & 3)
    uint64_t m_9f8;            // +0x9f8 [V reset]
    uint8_t* m_a00;            // +0xa00 [V 0x9b1e3b] quarter of the 3 MB block (frame & 3)
    uint64_t m_a08;            // +0xa08 [V reset]
    uint64_t m_a10;            // +0xa10 [V reset]
    uint8_t  pad_a18[8];
};

// ndgi callees of frame-params.cpp (TUs 1311 / 1313 / 1338, not reconstructed; appended by
// o55-ndmisc-2).  Prototypes from the call sites [V abi].
void* sub_0b43f50(void* pDevice);        // ndgi-orbis-device.cpp 'AllocateOrbisObject' (0x100 bytes, context 0x2e); the argument is not read
void  sub_0b2d910(void* ppObject);       // ndgi-orbis.cpp: clears the object *ppObject points to [I]
void  sub_0b3a820(void);                 // ndgi-orbis-device.cpp
void* sub_0b8fac0(void* pObj, int64_t frame);   // TU 1338
extern uint8_t g_1a78788[];              // object passed to sub_0b8fac0 [I]

// One command buffer submit of a request (0x50 bytes, stride [V 0xb4a6e2]).
struct Unk_SubmitEntry
{
    Unk_GnmQueue*    m_00;     // +0x00 [V] queue, or NULL for a graphics submit
    void*            m_08;     // +0x08 [V] draw command buffer
    void*            m_10;     // +0x10 [V] constant command buffer
    uint32_t         m_18;     // +0x18 [V] draw command buffer size (bytes)
    uint32_t         m_1c;     // +0x1c [V] constant command buffer size (bytes)
    int64_t*         m_20;     // +0x20 [V 0xb4a2f4] label compared with the frame number
    uint64_t         m_28;     // +0x28 [V] TSC at submit
    const char*      m_30;     // +0x30 [V 0xb4a41c] context name ('%s' of the timeout message)
    uint8_t          pad_38[0x18];
};

// A request queued for the submission thread (sub_0b49e50) [V PerformSubmissionThread].
struct Unk_SubmitRequest
{
    bool             m_00;     // +0x00 [V] submit and flip
    bool             m_01;     // +0x01 [V] submit the entries in batches
    uint8_t          pad_02[6];
    Unk_FrameParams* m_08;     // +0x08 [V]
    int64_t          m_10;     // +0x10 [V] entry count
    Unk_SubmitEntry* m_18;     // +0x18 [V] entries
    uint8_t          pad_20[8];
    void*            m_28;     // +0x28 [V] flip: draw command buffer
    void*            m_30;     // +0x30 [V] flip: constant command buffer
    uint32_t         m_38;     // +0x38 [V] flip: draw size
    uint32_t         m_3c;     // +0x3c [V] flip: constant size
    uint32_t         m_40;     // +0x40 [V] flip mode
    uint32_t         pad_44;
    uint32_t         m_48;     // +0x48 [V] video out handle
    uint32_t         pad_4c;
    uint32_t         m_50;     // +0x50 [V] display buffer index
    uint32_t         pad_54;
    int64_t          m_58;     // +0x58 [V] flip argument
};

void sub_0b49e50(Unk_SubmitRequest* pRequest);   // 0xb49e50 queue a request, wake the thread
void sub_0b49eb0();                              // 0xb49eb0 create mutex, condition, thread
void sub_0b4a740();                              // 0xb4a740 join the thread, destroy both
// Callees of frame-submission.cpp defined elsewhere:
bool sub_09b2060(int64_t frame);                 // frame-params.cpp (TU 1059) [I] frame done
bool sub_09b33b0();                              // TU 1062: waits while 0x17152a2 is set; true if it waited [V]
void sub_0abb870();                              // submit-done-keep-alive.cpp (TU 1251)
void sub_0b4f020(void* pDcb, uint32_t size);     // TU 1317 [I] failed-submit report

// ---- render/post/post-geometry.cpp (TU 1340; appended by o55-rnd-5) ----
// Edge of a post geometry mesh: two 11-bit vertex indices [V 0xb91933 bextr 11:11].
struct Unk_PostEdge
{
    uint32_t m_v0 : 11;
    uint32_t m_v1 : 11;
};
// Polygon: 3 or 4 edge references (12 bits: edge index | reversed << 11) and the side count,
// packed in 7 bytes [V 0xb919f8]; stride 8 [V 0xb92082].  The byte +7 is not touched here
// (its presence is what makes the bitfield run 7 bytes wide).
struct Unk_PostPolygon
{
    uint64_t m_e0 : 12;
    uint64_t m_e1 : 12;
    uint64_t m_numSides : 8;
    uint64_t m_e2 : 12;
    uint64_t m_e3 : 12;
    uint8_t  m_07;               // INFERRED
};
// A mesh (0x28 bytes, three at +0x00 / +0x28 / +0x50 of Unk_PostGeometry, stride [V 0xb93630]).
struct Unk_PostGeoMesh
{
    uint32_t m_numVertex;        // +0x00 [N 'm_numVertex' assert in CreateSphere]
    uint32_t m_numEdges;         // +0x04 [N 'm_numEdges']
    uint32_t m_numPolygons;      // +0x08 [N 'm_numPolygons']
    float    m_0c;               // +0x0c [V 0xb92033] 1.0 for the box
    void*    m_10;               // +0x10 [V] vertex buffer object (12 bytes per vertex)
    void*    m_18;               // +0x18 [V] edge buffer object (4 bytes per edge)
    void*    m_20;               // +0x20 [V] polygon buffer object (8 bytes per polygon)
};
struct Unk_PostGeoParams { float m[32]; };   // 0x80 bytes copied per item [V 0xb935d7] (contents UNRESOLVED)
// One queued geometry (0x70 bytes, operator new [V 0xb9353e]).
struct Unk_PostGeoItem
{
    Unk_PostGeoItem*   m_00;     // +0x00 [V] next (list head Unk_PostGeometry::m_e0)
    uint32_t           m_08;     // +0x08 [V] mesh index
    uint32_t           pad_0c;
    Unk_Mat44          m_10;     // +0x10 [V] transform (copied)
    uint32_t           m_50;     // +0x50 [V] vertex offset at add time
    uint32_t           m_54;     // +0x54 [V] index offset at add time
    uint32_t           m_58;     // +0x58 [V] item number
    float              m_5c;     // +0x5c [V]
    Unk_PostGeoParams* m_60;     // +0x60 [V] copy of the optional parameters, or NULL
    void*              m_68;     // +0x68 [V] NULL; passed to sub_0b30710 by 0xb93b70, written through by 0xb93730
};
// The post geometry set [I]: three meshes, three raw buffers, the item list and counters.
struct Unk_PostGeometry
{
    Unk_PostGeoMesh  m_meshes[3];   // +0x00 [V]
    uint8_t          pad_78[8];
    void*            m_80;          // +0x80 [V 0xb93c5b] first word of the vertex output buffer object
    uint8_t          pad_88[0x18];
    void*            m_a0;          // +0xa0 [V 0xb93c9b] first word of the index output buffer object
    uint8_t          pad_a8[0x18];
    void*            m_c0;          // +0xc0 [V 0xb93ccd] first word of the indirect-args buffer object
    uint8_t          pad_c8[0x18];
    Unk_PostGeoItem* m_e0;          // +0xe0 [V] item list
    uint32_t         m_numItems;    // +0xe8 [N 'm_numItems']
    uint32_t         m_vertexOffset;// +0xec [N 'm_vertexOffset']
    uint32_t         m_indiceOffset;// +0xf0 [N 'm_indiceOffset']
};
enum
{
    kMaxNumVertexOutput   = 0x10000,   // [N] value [V 0xb93642]
    kMaxNumTriangleOutput = 0x10000,   // [N] 'm_indiceOffset <= kMaxNumTriangleOutput * 3', 0x30000 [V 0xb93696]
    kMaxNumGeometryOutput = 0x400,     // [N] value [V 0xb936d0]
};
uint32_t FindEdge(uint32_t v0, uint32_t v1, const Unk_PostEdge* pEdges, uint32_t numEdges);   // 0xb91910
void sub_0b919d0(Unk_PostPolygon* pPoly, uint32_t numSides, uint32_t a, uint32_t b, uint32_t c, uint32_t d,
                 const Unk_PostEdge* pEdges, uint32_t numEdges);
void sub_0b91e30(Unk_PostGeoMesh* pMesh, void* pDesc, const float* pVertices, const Unk_PostEdge* pEdges,
                 const Unk_PostPolygon* pPolygons);   // 0xb91e30 create the three buffers; pDesc is the
                                                      // device passed on to sub_0b85680 [V] (o55-rnd-6)
void sub_0b91fa0(Unk_PostGeoMesh* pMesh, void* pDesc);   // 0xb91fa0 unit box
Unk_PostGeoItem* AddGeometry(Unk_PostGeometry* pGeo, uint32_t meshIndex, const Unk_Mat44* pMat,
                             const Unk_PostGeoParams* pParams, float f);   // 0xb93500
void sub_0b93b70(Unk_PostGeometry* pGeo, Unk_GfxContext* pCtx, const Unk_PostGeoItem* pItem);   // 0xb93b70 draw one item
// ndgi device calls used by 0xb93b70 (ndgi-orbis-device-context.cpp TU 1312; not reconstructed).
void sub_0b30710(Unk_GfxContext* pCtx, void* p);   // same prototype as movie-rendering.cpp's
void sub_0b32920(Unk_GfxContext* pCtx, uint32_t a);
void sub_0b302b0(Unk_GfxContext* pCtx, void* pArgsBuffer, uint32_t offset);   // indirect draw [I]

// ---- render/post/post-shape-win.cpp (TU 1339; appended by o55-rnd-6) ----
// Post-processing technique: vertex / pixel shader and a third word that 0xb91560 tests
// [V 0xb91670]; 0x18 bytes [V stride 0xb90d77].  Array at g_1a75f30 +0x7d0 [V 0xb90d7b].
struct Unk_PostTechnique
{
    void* m_vs;                 // +0x00 [V] sub_0b4c540
    void* m_ps;                 // +0x08 [V] sub_0b4c580
    void* m_10;                 // +0x10 [V 0xb91670] non-NULL selects sub_0b32920(ctx, 1)
};
// The shape set at g_1a79368 (declared U8[] in unk/ndlib-fx.h) [V 0xb90410]: vertex and
// index buffers of a few fixed shapes.  Vertices are 20 bytes (position, uv) unless noted.
struct Unk_PostShape
{
    void*    m_00;              // +0x00 [V] quad vertices, z = 0 (4)
    void*    m_08;              // +0x08 [V] quad triangle-list indices (6)
    void*    m_10;              // +0x10 [V] triangle vertices (3, covering [0, 2])
    void*    m_18;              // +0x18 [V] triangle indices (3)
    void*    m_20;              // +0x20 [V] quad vertices, z = 1 (4)
    void*    m_28;              // +0x28 [V] quad indices for primitive type 8 (4)
    void*    m_30;              // +0x30 [V] box vertices, 12 bytes (8)
    void*    m_38;              // +0x38 [V] box indices (36)
    void*    m_40;              // +0x40 [V] sphere vertices, 16 bytes
    void*    m_48;              // +0x48 [V] sphere indices
    uint32_t m_50;              // +0x50 [V] sphere index count
};
void      sub_0b90400(Unk_PostShape* p, Unk_GfxDevice* pDevice);   // 0xb90400 jumps to 0xb90410
void      sub_0b90410(Unk_PostShape* p, Unk_GfxDevice* pDevice);   // create the buffers
uint16_t* sub_0b90780(uint16_t* p, uint16_t a, uint16_t b, uint16_t c, uint16_t d);   // quad as two triangles
void      sub_0b907a0(Unk_PostShape* p, Unk_GfxDevice* pDevice, uint32_t* pNumVertices, uint32_t* pNumIndices);
void      sub_0b908c0(Unk_GfxContext* pCtx, uint8_t flipX, uint8_t flipY, float sx, float sy, float ox, float oy);
void      sub_0b90ab0(Unk_GfxContext* pCtx, const void* pView);
void      sub_0b90c10(Unk_PostShape* p, Unk_GfxContext* pCtx);
void      DrawQuadCore(void* pShape, Unk_GfxContext* pCtx, uint32_t technique, uint8_t unused, uint8_t alt);   // 0xb90d50
// sub_0b90ea0 and sub_0b90ca0: declared in unk/ndlib-fx.h.
void      sub_0b91110(void* pShape, Unk_GfxContext* pCtx, uint32_t technique, uint8_t flipX, uint8_t flipY,
                      float sx, float sy, float ox, float oy);
void      sub_0b91380(Unk_PostShape* p, Unk_GfxContext* pCtx, const Unk_PostTechnique* pTech);   // sphere
void      sub_0b91430(Unk_PostShape* p, Unk_GfxContext* pCtx, const Unk_PostTechnique* pTech,
                      const Unk_Mat44* pMat, void* pPsConstants);                                 // sphere
void      sub_0b91560(Unk_PostShape* p, Unk_GfxContext* pCtx, const Unk_PostTechnique* pTech,
                      const Unk_Mat44* pMat, const Unk_Vec4f* pPsData);                           // box
void      sub_0b916d0(Unk_PostShape* p);                                 // release m_00..m_38
// Callees in TUs without a known path (not reconstructed).  Prototypes from this TU's calls.
// TU 1314 (ndgi): create a vertex buffer (count * stride bytes; name 'VertexBuffer') and an
// index buffer (size in bytes; name 'IndexBuffer') [V 0xb49220, 0xb49360].
void* sub_0b49220(Unk_GfxDevice* pDevice, const Unk_AllocContext* pCtx, const void* pData, uint32_t count,
                  uint32_t stride, uint16_t a, uint32_t usage, uint32_t b);
void* sub_0b49360(Unk_GfxDevice* pDevice, const Unk_AllocContext* pCtx, const void* pData, uint32_t size,
                  uint16_t a, uint32_t usage, uint32_t format);
// TU 1261: sphere sizes ((rings - 1) * segments + 2 vertices, (rings - 1) * segments * 6
// indices) [V 0xac9ff0] and the sphere itself (calls _FSin).
void  sub_0ac9ff0(uint32_t rings, uint32_t segments, uint32_t* pNumVertices, uint32_t* pNumIndices);
void  sub_0aca010(uint32_t rings, uint32_t segments, Unk_Vec4f* pVertices, uint16_t* pIndices);
// TU 1351: constant buffer from a 4x4 matrix / one vector [I].
void* sub_0ba4cf0(Unk_GfxContext* pCtx, const Unk_Mat44* pMat);
void* sub_0ba4eb0(Unk_GfxContext* pCtx, const Unk_Vec4f* pData);

// ---- render/post/post-shading-win.cpp (TU 1336; appended by o55-rnd-6) ----
// GPU resource wrapper (0x30 bytes, operator new [V 0xb91e44]): texture, raw object, buffer,
// view and UAV handles and an optional heap slot.  movie-rendering.cpp keeps the same object
// file-local as Unk_GfxTexture (view at +0x18) [I same type].
struct Unk_PostBuffer
{
    // Inline (0xb91e5f clears +0x00..+0x27 before calling Init; +0x28 is left to Init).
    Unk_PostBuffer() : m_00(NULL), m_08(NULL), m_10(NULL), m_18(NULL), m_20(NULL) {}

    void*  m_00;                // +0x00 [V] texture (sub_0b3fae0; released by sub_0b3fbf0)
    void*  m_08;                // +0x08 [V] texture-like object (sub_0b402d0; released by sub_0b40420)
    void*  m_10;                // +0x10 [V] buffer (sub_0b497f0 / sub_0b496e0; released by sub_0b43570)
    void*  m_18;                // +0x18 [V] shader view (released by sub_0b41620)
    void*  m_20;                // +0x20 [V] UAV (released by sub_0b421e0)
    void** m_28;                // +0x28 [V] optional 8-byte heap slot (sub_0b49900)
};
void     sub_0b852b0(Unk_PostBuffer* p, uint32_t unused, bool withSlot);   // Init
uint32_t sub_0b85300(Unk_PostBuffer* p);                                   // size of the first resource present
void     sub_0b85340(Unk_PostBuffer* p, void* pData);
uint32_t sub_0b85350(Unk_PostBuffer* p, Unk_GfxDevice* pDevice, const Unk_AllocContext* pCtx, uint32_t width,
                     uint32_t height, uint32_t mips, uint32_t type, uint8_t uav, uint8_t flag);
void     sub_0b854f0(Unk_PostBuffer* p);                                   // release everything
uint32_t sub_0b85550(Unk_PostBuffer* p, Unk_GfxDevice* pDevice, const Unk_AllocContext* pCtx, uint16_t a,
                     uint32_t b, uint32_t c, uint32_t d, uint32_t type);
uint32_t sub_0b85680(Unk_PostBuffer* p, Unk_GfxDevice* pDevice, const Unk_AllocContext* pCtx, uint32_t size,
                     uint32_t a, uint32_t flags, uint8_t b, const void* pData);
uint32_t sub_0b85760(Unk_PostBuffer* p, Unk_GfxDevice* pDevice, const Unk_AllocContext* pCtx, uint32_t a,
                     uint32_t b, uint8_t uavArg, const void* pData);
void     sub_0b85830(Unk_PostBuffer* p);                                   // release, keep the heap slot
void**   sub_0b85890(Unk_PostBuffer* p, Unk_GfxContext* pCtx);
// The post-shading functions below take g_1a75f30 (render globals, U8[] in unk/ndlib-fx.h) as
// their first argument [V callers 0xa86c90, 0xa871d8, 0xa93acc, 0xa93df1]; offsets touched:
// +0x6e8 constant buffer of texel offsets, +0x7f8 texture.
bool  sub_0b858e0(uint8_t* pRender, Unk_GfxDevice* pDevice, uint32_t width, uint32_t height);   // not reconstructed
bool  sub_0b86e90(uint8_t* pRender, Unk_GfxDevice* pDevice, uint32_t width, uint32_t height);
void  sub_0b86fa0(uint8_t* pRender, Unk_GfxDevice* pDevice, uint32_t width, uint32_t height);
void  sub_0b87220(uint8_t* pRender, Unk_GfxContext* pCtx, const void* pView);   // floats +0x248/+0x24c read
void* sub_0b89680(uint8_t* pRender, Unk_GfxContext* pCtx, const Unk_RenderViewCtx* pView);   // not reconstructed
void  sub_0b8a3d0(uint8_t* pRender, Unk_GfxContext* pCtx, const Unk_RenderViewCtx* pView);
// ndgi resource calls (ndgi-orbis-device.cpp TU 1313, TU 1314, TU 1312; not reconstructed).
// Parameter lists from this TU's calls; roles [I].
uint64_t        sub_0b3df60(void** ppTex);   // render-9: 64-bit result (no zero-extension at 0xb09f05)
uint32_t        sub_0b3fe30(void** ppObj);
const uint32_t* sub_0b43550(void** ppBuf);
void            sub_0b3f960(void** ppTex, void* pData);
void            sub_0b3fbf0(void** ppTex);
void            sub_0b40420(void** ppObj);
void            sub_0b41620(void** ppView);
void            sub_0b421e0(void** ppUav);
// pDesc: two 64-bit words packed by the caller [V 0xb853f5..0xb85453].
uint32_t sub_0b3fae0(void** ppTex, Unk_GfxDevice* pDevice, const Unk_AllocContext* pCtx, const uint64_t* pDesc,
                     void* a, void* b);
uint32_t sub_0b402d0(void** ppObj, Unk_GfxDevice* pDevice, const Unk_AllocContext* pCtx, const uint64_t* pDesc,
                     void* a);
uint32_t sub_0b40af0(void** ppView, Unk_GfxDevice* pDevice, void* pTex, uint32_t mips, uint32_t a);
bool sub_0b419a0(void** ppUav, Unk_GfxDevice* pDevice, void* pTex, uint32_t mips);   // o55-ndgi-1: the six ndgi Create functions here return a bool in al [V 0xb41a3d, emu] (were uint32_t)
bool sub_0b410f0(void** ppView, Unk_GfxDevice* pDevice, void* pObj, uint32_t a, uint32_t b);
bool sub_0b41e70(void** ppUav, Unk_GfxDevice* pDevice, void* pObj, uint32_t a);
uint32_t sub_0b497f0(void** ppBuf, Unk_GfxDevice* pDevice, const Unk_AllocContext* pCtx, uint32_t size,
                     uint32_t a, uint32_t flags, uint8_t b, const void* pData);
uint32_t sub_0b496e0(void** ppBuf, Unk_GfxDevice* pDevice, const Unk_AllocContext* pCtx, uint32_t a,
                     uint32_t b, uint16_t c, const void* pData);
bool sub_0b43a10(void** ppView, Unk_GfxDevice* pDevice, void* pBuf, uint32_t a);
bool sub_0b423c0(void** ppUav, Unk_GfxDevice* pDevice, void* pBuf, uint8_t bCounter);   // byte flag: tested as r14b [V 0xb4246d], callers movzx a byte [V 0xb857b9] (was uint32_t a)
uint32_t sub_0b49900(void** ppSlot, Unk_GfxDevice* pDevice, const Unk_AllocContext* pCtx, void* pBuf);
void     sub_0b2ffa0(Unk_GfxContext* pCtx, void* pSlot, void* pBuf);
// ingame-shaders.cpp (TU 1233): an empty function [V 0xa9a820 is a lone `ret`].
void     sub_0a9a820(void* pLib);

// ---- appended by o55-ndfx-2 (ndlib/fx/wetfx.cpp, TU 1165) ----
// GPU buffer classes of render/ngen/buffers.cpp (TU 1321), which keeps an identical file-local
// copy (move it here when that file is next edited).  The 4-byte format has a user copy
// constructor, so it is passed through a temporary [V 0xa39f17]; the uint32_t constructor is
// INFERRED (the callers store the constant into the temporary, 0xa39cc4).
struct Unk_GpuFormat
{
    uint32_t m_value;
    explicit Unk_GpuFormat(uint32_t v) : m_value(v) {}
    Unk_GpuFormat(const Unk_GpuFormat& o) : m_value(o.m_value) {}
};
struct Unk_BufferView   { uint64_t m_00; };   // +0x08 read view (UNRESOLVED contents)
struct Unk_BufferRwView { uint64_t m_00; };   // +0x10 RW view
class Unk_Buffer
{
public:
    uint32_t Create(void* pDesc, Unk_GpuFormat fmt, uint64_t a, uint64_t b, uint64_t c, uint64_t d);
    uint32_t CreateRawBuffer(void* pDesc, Unk_GpuFormat fmt, uint32_t a, uint32_t b, uint32_t bindFlag,
                             uint8_t c, uint64_t d);
    uint32_t Create2(void* pDesc, Unk_GpuFormat fmt, uint64_t a, uint64_t b, uint64_t c,
                     uint32_t d, uint32_t viewFlags);
    uint32_t Create3(void* pDesc, Unk_GpuFormat fmt, uint64_t a, uint64_t b, uint64_t c,
                     uint32_t d, uint32_t e, uint32_t viewFlags);
    void     Destroy();

    void*          m_pMemory;   // +0x00
    Unk_BufferView m_view;      // +0x08
};
class Unk_RwBuffer : public Unk_Buffer
{
public:
    uint32_t Create(void* pDesc, Unk_GpuFormat fmt, uint64_t a, uint64_t b, uint64_t c,
                    uint8_t rwFlag, uint64_t d);   // 0xb561e0
    uint32_t CreateRawBuffer(void* pDesc, Unk_GpuFormat fmt, uint32_t a, uint32_t b, uint32_t bindFlag,
                             uint8_t c, uint64_t d);
    void     Destroy();

    Unk_BufferRwView m_rwView;  // +0x10
};
// ndgi-orbis.cpp (TU 1311): debug-name setters, both a lone `ret` in this build [V 0xb2db90,
// 0xb2ddd0]; called with a buffer (+0x00) and with its views (+0x08, +0x10).  Roles [I].
void sub_0b2db90(void* pObj, const char* name);
void sub_0b2ddd0(void* pView, const char* name);
// ndgi-orbis-device.cpp (TU 1313 / 1314).  The resource handles are passed through a local copy
// of the 8-byte view word [V 0xa3a410, 0xa3a28e].  Roles [I].
struct Unk_VSharp   { uint64_t m_00; uint64_t m_08; };   // returned in rax:rdx [V 0xa3a29d]
struct Unk_TSharp32 { uint32_t m[8]; };                  // returned through sret [V 0xb43c0b..0xb43c34]
Unk_VSharp   GetVSharp(const uint64_t* pView);           // 0xb41fe0 [N assert function name]
Unk_TSharp32 sub_0b43be0(const uint64_t* pTex);          // descriptor of a texture
uint64_t     sub_0b43830(void* const* ppGpu);            // GPU address of a constant-buffer block
void*        sub_0b43d40(const uint64_t* pView);         // CPU address of a buffer's memory
// Constant buffer of 'size' bytes (rounded to 16) named 'ConstantBuffer'; rsi is never read
// [V 0xb49500].  Returns the creation result byte.
bool         sub_0b49500(void* pBuf, void* pDevice, const uint32_t* pMemType, uint32_t size, uint16_t a,
                         const void* pInit);
// ndgi-orbis-device-context.cpp (TU 1312).  Roles [I].
void sub_0b31ad0(Unk_GfxContext* pCtx, const void* pData, uint32_t size);   // user data for the dispatch
void sub_0b30340(Unk_GfxContext* pCtx, uint32_t x, uint32_t y, uint32_t z, void** ppLabel);   // dispatch; *ppLabel = new label when non-NULL [V 0xb303cb]
void sub_0b2ecb0(Unk_GfxContext* pCtx, void* pLabel, uint32_t a);
// render-mgr.cpp (TU 1231): true when g_1a94480 says so (sub_0c144b0), else p != NULL and
// p+0x8b0 != 0.0f [V 0xa87b20].
bool sub_0a87b20(const void* p);
// TU 1412 (no path): fills a 0x290-byte block (see Unk_0c0f680Out in unk/ndlib-fx.h); rdi is
// passed on to sub_0c144b0 [V 0xc0f6d8].
void sub_0c0f680(void* pRain, void* pOut, void* a, const void* b);

// ===========================================================================
// ngen/json-dom.cpp (TU 1324; o55-rnd-8): DOM built from JSON_parser callbacks.  Used by
// ingame-shaders.cpp (0xa985e0) and json-mesh.cpp (ParseGeometryAlt 0xc294a0).
// Names [N] from assert text: m_type, kList, kMap, u_list, u_map, m_value, m_curr,
// m_lastMapElem, m_mapLevel.  Other names are placeholders.
// ===========================================================================
enum {
    kJsonDomNull      = 0,   // [V 0xb5a2d6] JSON_T_NULL
    kJsonDomInt       = 1,   // [V 0xb5a272] JSON_T_INTEGER, 32-bit value
    kJsonDomFloat     = 2,   // [V 0xb5a2a0] JSON_T_FLOAT, stored as float
    kJsonDomBool      = 3,   // [V 0xb5a032] JSON_T_TRUE / JSON_T_FALSE
    kJsonDomString    = 4,   // [V 0xb5a307] JSON_T_STRING
    kJsonDomList      = 5,   // [N kList] JSON_T_ARRAY_BEGIN
    kJsonDomMap       = 6,   // [N kMap] JSON_T_OBJECT_BEGIN
    kJsonDomUndefined = 7    // [V] type of g_1538380, the "not found" value
};
struct Unk_JsonDomList;
struct Unk_JsonDomMap;
struct Unk_JsonDomValue {            // 16 bytes, allocated with sub_0c81090(0x10, 8) [V 0xb5a012]
    int32_t m_type;                  // +0x00 [N]
    union {                          // +0x08
        int32_t          m_int;      // kJsonDomInt
        float            m_float;    // kJsonDomFloat
        bool             m_bool;     // kJsonDomBool
        char*            m_string;   // kJsonDomString, freed with operator delete[]
        Unk_JsonDomList* u_list;     // kJsonDomList [N]
        Unk_JsonDomMap*  u_map;      // kJsonDomMap [N]
    };
};
struct Unk_JsonDomListElem {         // 16 bytes, operator new [V 0xb59ef1]
    Unk_JsonDomValue*    m_value;    // +0x00 [N 'p->m_value']
    Unk_JsonDomListElem* m_08;       // +0x08 next
};
struct Unk_JsonDomMapElem {          // 0x18 bytes, sub_0c81090(0x18, 8) [V 0xb5a381]
    char*               m_00;        // +0x00 key (sub_0bfdd60 copy)
    Unk_JsonDomValue*   m_08;        // +0x08 value
    Unk_JsonDomMapElem* m_10;        // +0x10 next
};
struct Unk_JsonDomList {             // 0x18 bytes, operator new [V 0xb5a064]
    Unk_JsonDomValue*    m_00;       // +0x00 enclosing value (m_curr when opened)
    int32_t              m_08;       // +0x08 element count
    Unk_JsonDomListElem* m_10;       // +0x10 first element
};
struct Unk_JsonDomMap {              // 0x18 bytes, operator new [V 0xb5a14b]
    Unk_JsonDomValue*   m_00;        // +0x00 enclosing value
    int32_t             m_08;        // +0x08 element count
    Unk_JsonDomMapElem* m_10;        // +0x10 first element
};
extern Unk_JsonDomValue g_1538380;   // { kJsonDomUndefined } in json-dom.cpp's .data [V]

Unk_JsonDomValue*  sub_0b5a4a0(const char* path);   // parse a file; NULL on read or parse error
void               sub_0b5a680(Unk_JsonDomValue* v);   // Release [N]: frees the tree
Unk_JsonDomValue*  GetValueFromKey(const Unk_JsonDomValue* obj, const char* key);   // 0xb5a7e0 [N]
int32_t            sub_0b5a880(const Unk_JsonDomValue* v);   // element count, -1 if not a list/map
Unk_JsonDomValue*  sub_0b5a8a0(const Unk_JsonDomValue* v, const char* key);   // &g_1538380 if absent
Unk_JsonDomValue*  Elem(const Unk_JsonDomValue* v, int32_t index);   // 0xb5a910 [N]
int32_t            sub_0b5a990(const Unk_JsonDomValue* obj, const char* key, int32_t def);
bool               sub_0b5aa30(const Unk_JsonDomValue* obj, const char* key, bool def);
const char*        sub_0b5aad0(const Unk_JsonDomValue* obj, const char* key);

// ---- appended by o55-ndfx-2 (ndlib/lights/runtime-lights.cpp, TU 1193) ----
// render-camera.cpp (TU 1240), not reconstructed.  Roles [I].
void sub_0aa8850(Unk_RenderCamera* pCam);   // update (also 'update' in camera-final.cpp's notes)
// Set up a light camera from position / direction / up vectors (read through pointers) and
// four scalars; flag in r8b [V abi 0xaab3f0].
void sub_0aab3f0(Unk_RenderCamera* pCam, const Unk_Vec4f* pPos, const Unk_Vec4f* pDir, const Unk_Vec4f* pUp,
                 bool flag, float nearDist, float farDist, float a, float b);
// render-options.cpp (TU 1279): (*(U32*)p | 1) == 3 [V 0xaebb90].  Called with g_181a770.
bool sub_0aebb90(const void* pOptions);

// ===========================================================================
// ngen/vertex-stream.cpp (TU 1322).  Appended by render-1.  A vertex stream is a GPU buffer
// (Unk_Buffer, ngen/buffers.cpp) plus a packed header and up to four attribute definitions;
// a stream set holds 32 streams and builds the input-layout elements for a shader.
// Constants from assert text: kMaxAttrDefs 4, kMaxStride 0x1000, kMaxVertexes 0x10000,
// kMaxVertexStreams 32, kMaxVertexAttributes 16 [N].
struct Unk_VertexStreamDesc            // read by Init / BoundVertexStream / Create [V]
{
    uint16_t        m_numAttributes;   // +0x00 [N desc.GetNumAttributes()]
    uint16_t        m_stride;          // +0x02 [N desc.GetStride()]
    uint32_t        m_size;            // +0x04 bytes; GetNumVertexes() = m_size / m_stride [V 0xb567e3]
    const uint32_t* m_pAttrDefs;       // +0x08 packed attribute definitions [V 0xb568b0]
    void*           m_pData;           // +0x10 copied to the stream's +0x08 [V 0xb56860]
};

// A packed attribute definition (u32): byte 0 semantic, byte 1 signed byte offset, byte 2
// size in bytes, byte 3 format (0 = ndgi::kFormatUnknown) [V 0xb5755c, 0xb575ba, 0xb5666a].
struct Unk_VertexStream                // 0x30 bytes [V stride 0x30 at 0xb56fb8]
{
    uint32_t   m_numAttrDefs : 3;      // bits 0-2 [N m_numAttrDefs]
    uint32_t   m_ownsBuffer  : 1;      // bit 3: m_vtxBuf is released with the stream [I]
    uint32_t   m_stride      : 12;     // bits 4-15 [V 0xb56841]
    uint32_t   m_numVertexes : 16;     // bits 16-31 [V 0xb56856]
    uint32_t   m_04;
    void*      m_pData;                // +0x08 [V]
    uint32_t   m_attrDefs[4];          // +0x10 [V]
    Unk_Buffer m_vtxBuf;               // +0x20 [N m_vtxBuf]; IsValid(): both words non-zero

    // Inlined into the array allocation at 0xb56fb0 and the static initialiser 0xb57740.
    Unk_VertexStream() : m_numAttrDefs(0), m_ownsBuffer(0)
    {
        m_vtxBuf.m_pMemory = NULL;
        m_vtxBuf.m_view.m_00 = 0;
    }
};

// One input-layout element (0x28 bytes), built by LinkToShader and sub_0b57100.  Roles [I]:
// the order (name, index, ..., format, slot, offset, class, step rate) follows a D3D11-style
// element description, with one extra word at +0x0c taken from the shader attribute.
struct Unk_InputElementDesc
{
    const char* m_pSemanticName;       // +0x00 always "ATTR" [V]
    uint32_t    m_semanticIndex;       // +0x08 shader attribute +0x04
    uint32_t    m_0c;                  // +0x0c shader attribute +0x08
    uint32_t    m_format;              // +0x10 attribute-definition byte 3; 2 for the error stream
    uint32_t    m_inputSlot;           // +0x14 stream index
    uint32_t    m_byteOffset;          // +0x18 attribute-definition byte 1 (sign-extended)
    uint32_t    m_1c;                  // +0x1c
    uint32_t    m_20;                  // +0x20
};

// A shader input attribute (0x10 bytes) as LinkToShader reads it.
struct Unk_ShaderInputAttrib
{
    uint32_t m_00;
    uint32_t m_semantic;               // +0x04 compared with definition byte 0 [V 0xb5748f]
    uint32_t m_08;                     // +0x08 copied to the element's +0x0c [V 0xb574f0]
    uint32_t m_0c;
};

// Result of a semantic lookup (sub_0b572a0 / sub_0b57330) [V].
struct Unk_VertexAttribLookup
{
    uint32_t m_streamIndex;            // +0x00
    uint32_t m_attrDef;                // +0x04 [N found.m_attrDef]
    void*    m_pData;                  // +0x08 the stream's +0x08
    uint32_t m_stride;                 // +0x10
};

struct Unk_VertexStreamSet
{
    Unk_VertexStream     m_streams[32];      // +0x000
    int32_t              m_streamCount;      // +0x600 [N m_streamCount]
    int32_t              m_errorStreamIdx;   // +0x604 [N m_errorStreamIdx]
    Unk_InputElementDesc m_elements[16];     // +0x608
};

uint32_t sub_0b28580(uint32_t format);   // 0xb28580 GetFormatBitSize [N assert function name], ndgi-orbis.cpp
void sub_0b2dc30(void* pObj, const char* name);   // 0xb2dc30 debug-name setter, a lone `ret` (ndgi-orbis.cpp)
Unk_VertexStream* sub_0b56530(void);              // 0xb56530 the shared error stream (built once)
void BoundVertexStream(Unk_VertexStream* pStream, const Unk_Buffer* pBuffer,
                       const Unk_VertexStreamDesc* pDesc, bool ownsBuffer);              // 0xb56730
void sub_0b56dd0(Unk_VertexStream* pStream);      // 0xb56dd0 release
void CreateErrorStream(Unk_VertexStreamSet* pSet, void* pUnused, uint32_t numVertexes);   // 0xb56e00
bool sub_0b572a0(const Unk_VertexStreamSet* pSet, uint32_t semantic, Unk_VertexAttribLookup* pOut);
void LinkToShader(Unk_VertexStreamSet* pSet, const Unk_ShaderInputAttrib* pAttribs,
                  uint32_t numShaderAttribs, uint32_t unused);                         // 0xb573c0
// ngen/object-cache.cpp (TU 1323): the input-layout cache (pCache is g_1a51360).
void* RequestInputLayout(void* pCache, const Unk_InputElementDesc* pElements, uint32_t numElements,
                         void* a, void* b);                                            // 0xb57ef0

// ===========================================================================
// ngen/object-cache.cpp (TU 1323).  Appended by render-1.
// The GPU state-object cache (one instance, g_1a51360, declared as a byte array in
// unk/ndlib-fx.h; defined with this type in object-cache.cpp).  Five sections: input layouts,
// blend, depth-stencil, rasterizer and sampler states.  Each keeps a cuckoo hash table from the
// key hash to an index into its object array ("splash" table, inlined from ndlib/util/splash.h
// [N assert file '.\ndlib/util/splash.h', function 'Insert']), the array, the count and a
// reader/writer lock.  Limits from the asserts: 0x400 input layouts, 0x20 blend, 0x20
// depth-stencil, 0x10 rasterizer, 0x10 sampler states [V].  Layout [V: constructor 0xb57950].
// ===========================================================================
// Hash table with 1 << kBits buckets of four keys and four values.  A value equal to m_empty
// marks a free slot; keys start 0, values 0xffffffff [V 0xb57950].  Class name UNRESOLVED.
template <int kBits>
struct Unk_SplashTable
{
    struct Bucket
    {
        uint32_t m_keys[4];     // +0x00
        uint32_t m_values[4];   // +0x10
    };
    Bucket   m_buckets[1 << kBits];
    uint32_t m_count;           // +N*0x20 entries inserted
    uint32_t m_mul0;            // 0x9e3779b1
    uint32_t m_mul1;            // 0x811c9dc5
    uint32_t m_empty;           // 0xffffffff

    bool Insert(uint32_t key, uint32_t payload);   // 0xb582b0 / 0xb58960 / 0xb59460
};

// Reader/writer lock: bit 63 = writer, low bits = reader count.  0x90 bytes, of which only the
// first word is touched [V]; the rest is INFERRED padding.
struct Unk_ObjectCacheLock
{
    volatile int64_t m_word;    // +0x00
    uint8_t          m_pad[0x88];
};

template <int kBits>
struct Unk_ObjectCacheSection
{
    Unk_SplashTable<kBits> m_table;
    void**                 m_ppObjects;    // created objects, indexed by the table values
    uint32_t               m_numObjects;
    uint32_t               m_pad;
    Unk_ObjectCacheLock    m_lock;
};

// A sampler descriptor as returned by GetSSharp (four words, returned in rax:rdx) [V 0xb2a1f7].
struct Unk_SSharp
{
    uint32_t m_regs[4];
};

struct Unk_ObjectCache
{
    Unk_ObjectCache();                                      // 0xb57950

    Unk_ObjectCacheSection<8> m_inputLayouts;           // +0x0000 256 buckets
    Unk_ObjectCacheSection<3> m_blendStates;            // +0x20b0
    Unk_ObjectCacheSection<3> m_depthStencilStates;     // +0x2260
    Unk_ObjectCacheSection<2> m_rasterizerStates;       // +0x2410
    Unk_ObjectCacheSection<2> m_samplerStates;          // +0x2540
    Unk_SSharp*               m_pSamplerSharps;         // +0x2670 built by UpdateSamplers
    Unk_GfxDevice*            m_pDevice;                // +0x2678
};

void  sub_0b57c00(Unk_ObjectCache* pCache, Unk_GfxDevice* pDevice);   // 0xb57c00 allocate arrays
void  sub_0b57d50(Unk_ObjectCache* pCache);                           // 0xb57d50 release all
void* RequestDepthStencilState(void* pCache, bool a, bool b, uint32_t c, bool d, bool e, bool f,
                               uint32_t g, uint32_t h, uint32_t i, uint32_t j, uint32_t k,
                               uint32_t l, uint32_t m, uint32_t n);         // 0xb58c30
void* RequestRasterizerState(void* pCache, bool a, uint32_t b, bool c, bool d, bool e, bool f,
                             bool g);                                       // 0xb590b0
void* RequestSamplerState(void* pCache, uint32_t a, uint32_t b, uint32_t c, uint32_t d,
                          uint32_t e, float f0, float f1, float f2, uint32_t f,
                          const void* pBorderColor);                        // 0xb59720
void  UpdateSamplers(void* pCache, uint32_t b, float a);                    // 0xb59af0

// ndgi/ndgi-orbis.cpp (TU 1311) sampler helpers used by UpdateSamplers.
void       sub_0b2a0c0(void** ppSampler, float value);      // 0xb2a0c0 word 2 bits 0..13 = value * k [V]
void       sub_0b2a0f0(void** ppSampler, uint32_t value);   // 0xb2a0f0 [I]
Unk_SSharp GetSSharp(void** ppSampler);                     // 0xb2a1b0 [N assert function 'GetSSharp']

// ===========================================================================
// ngen/const-buffer-mgr.cpp (TU 1328).  Appended by render-1.
// Constant-buffer pools: each pool (scope Global, View, Material, Instance, InstanceFrame,
// SubInstance, LightEnv, VertexStream [N buffer names in RegisterCBufferInfo]) holds reference-
// counted constant buffers keyed by the 64-bit id of their layout description.
// ===========================================================================
// One variable of a constant-buffer layout (0x30 bytes) [V 0xb62ae0].
struct Unk_CBufferVar
{
    const char* m_pName;        // +0x00 matched against Unk_CBufferParam::m_pName
    uint8_t     m_08[8];
    const void* m_pDefault;     // +0x10 copied when no parameter matches
    uint8_t     m_18[4];
    int32_t     m_offset;       // +0x1c byte offset in the buffer
    int32_t     m_size;         // +0x20 bytes
    uint8_t     m_24[0xc];
};

// A constant-buffer layout description [V 0xb622f0, 0xb62760].
struct Unk_CBufferInfo
{
    uint32_t        m_keyLo;    // +0x00 the key (one qword)
    uint32_t        m_keyHi;    // +0x04 never 0 for a registered buffer
    uint8_t         m_08[4];
    uint32_t        m_size;     // +0x0c buffer bytes
    uint32_t        m_numVars;  // +0x10
    uint8_t         m_14[0xc];
    Unk_CBufferVar* m_pVars;    // +0x20
};

// Parameter value passed to sub_0b62760 (0x18 bytes) [V 0xb62b30].
struct Unk_CBufferParam
{
    const char* m_pName;        // +0x00
    const void* m_pData;        // +0x08
    int32_t     m_numDwords;    // +0x10 compared with the variable size / 4
    uint8_t     m_14[4];
};

// One pool slot (0x38 bytes).  m_keyHi == 0 marks a free slot [V].
struct Unk_CBufferEntry
{
    Unk_CBufferEntry() : m_pBuffer(NULL), m_08(NULL) {}   // [V 0xb620a0: 16 bytes cleared]

    void*                  m_pBuffer;    // +0x00 ndgi constant buffer (sub_0b49490)
    void*                  m_08;         // +0x08 GPU address from sub_0b436b0
    const Unk_CBufferInfo* m_pInfo;      // +0x10
    void*                  m_18;         // +0x18 RegisterCBufferInfo argument 5
    uint32_t               m_keyLo;      // +0x20
    uint32_t               m_keyHi;      // +0x24
    uint32_t               m_refCount;   // +0x28
    bool                   m_dirty;      // +0x2c contents must be rebuilt
    uint8_t                m_2d[3];
    uint32_t               m_30;         // +0x30 RegisterCBufferInfo argument 4
    uint8_t                m_34[4];
};

// A pool (0x40 bytes; arrays of them at g_1a74350 [V static initialiser 0xb65cb0]).
struct Unk_CBufferPool
{
    Unk_CBufferPool();                    // 0xb62020

    uint32_t          m_count;            // +0x00 slots in use (highest used + 1)
    uint32_t          m_capacity;         // +0x04
    Unk_CBufferEntry* m_pEntries;         // +0x08
    uint32_t          m_scope;            // +0x10 0..7
    uint8_t           m_14[0xc];
    volatile int64_t  m_lock;             // +0x20 reader/writer lock (bit 63 writer)
    uint8_t           m_28[8];
    bool              m_dirty;            // +0x30 some entry is dirty
    uint8_t           m_31[0xf];
};

// Sorted (key, count) array of 0x400 entries [V 0xb65840].
struct Unk_CBufferRefEntry
{
    uint64_t m_key;                       // +0x00 Unk_CBufferInfo key (lo | hi << 32)
    int32_t  m_count;                     // +0x08
    uint8_t  m_0c[4];
};
struct Unk_CBufferRefList
{
    Unk_CBufferRefEntry* m_pEntries;      // +0x00
    uint64_t             m_capacity;      // +0x08
    uint64_t             m_count;         // +0x10
};

// A list of pools [V 0xb65c60].
struct Unk_CBufferPoolList
{
    Unk_CBufferPool** m_ppPools;          // +0x00
    uint32_t          m_count;            // +0x08
};

// 16-byte aligned 64-bit counters reset with xchg [V 0xb62fcc].
struct Unk_CBufferCounter
{
    Unk_CBufferCounter() { __sync_lock_test_and_set(&m_value, (int64_t)0); }

    volatile int64_t m_value;
    int64_t          m_pad;
};
extern Unk_CBufferCounter g_1a756c0;   // registered constant-buffer bytes
extern Unk_CBufferCounter g_1a756d0;   // registered constant buffers
extern Unk_CBufferCounter g_1a756e0;   // 'Update' time (ticks)
extern Unk_CBufferCounter g_1a756f0;   // 'Prep4Draw'
extern Unk_CBufferCounter g_1a75710;   // 'Shader'
extern Unk_CBufferCounter g_1a75720;   // 'State'
extern Unk_CBufferCounter g_1a75a20;   // 'Render'
extern Unk_CBufferCounter g_1a75a30;   // 'DrawCall'
extern Unk_CBufferCounter g_1a75a40;   // 'ApplyTech'
extern Unk_CBufferCounter g_1a75a50;   // 'VBf'

bool  sub_0b61f00(uint32_t v);                                                 // 0xb61f00
void  CBufferScope(uint32_t* pScope, uint32_t nameId);                          // 0xb61f20
void  sub_0b62040(Unk_CBufferPool* pPool, uint32_t scope, uint32_t capacity);   // 0xb62040
void  sub_0b62100(Unk_CBufferPool* pPool);                                      // 0xb62100
void  sub_0b621b0(Unk_CBufferPool* pPool, intptr_t delta, char* pLo, char* pHi);   // 0xb621b0
void  sub_0b621d0(Unk_CBufferPool* pPool);                                      // 0xb621d0
void  sub_0b622a0(Unk_CBufferPool* pPool);                                      // 0xb622a0
void  RegisterCBufferInfo(Unk_CBufferPool* pPool, void* pDevice, const Unk_CBufferInfo* pInfo,
                          uint32_t a, void* b);                                 // 0xb622f0
void  sub_0b62550(Unk_CBufferPool* pPool, const Unk_CBufferInfo* pInfo);        // 0xb62550
void  sub_0b62660(Unk_CBufferPool* pPool, uint32_t keyHi, uint32_t keyLo, int32_t delta);   // 0xb62660
void  sub_0b62760(Unk_CBufferPool* pPool, Unk_GfxContext* pCtx, const Unk_CBufferParam* pParams,
                  uint32_t numParams, bool onlyDirty);                          // 0xb62760
void  sub_0b62e50(void);                                                        // 0xb62e50
void  sub_0b63aa0(Unk_CBufferPool* pPool, uint32_t keyHi);                      // 0xb63aa0
void  sub_0b63ae0(Unk_CBufferPool* pPool);                                      // 0xb63ae0
void  sub_0b65820(Unk_CBufferRefList* pList);                                   // 0xb65820
void  sub_0b65840(Unk_CBufferRefList* pList);                                   // 0xb65840
void  sub_0b658a0(Unk_CBufferRefList* pList, const Unk_CBufferInfo* pInfo);     // 0xb658a0
void  sub_0b659c0(Unk_CBufferRefList* pList, Unk_CBufferPool* pPool);           // 0xb659c0
void  sub_0b65c60(Unk_CBufferPoolList* pList);                                  // 0xb65c60

// ---------------------------------------------------------------------------------------------
// texture-dictionary-manager.cpp (TU 1260; render-1)
// Global g_17aaa40 (0x62040 bytes, built by the TU's static initializer 0xac9b90).  Every
// logged-in package with a texture dictionary owns one busy slot; texture entries are kept in
// two lookup buffers (m_numTextureEntries / m_entries / m_tables indexed by generation & 1):
// writers rebuild the other buffer, then bump m_dictionaryGeneration under m_generationLock.
// Member names in quotes come from assert text; the rest are by offset.
// ---------------------------------------------------------------------------------------------
#include "unk/hashtable.h"   // Unk_HashTable (multimap use, node value = texture index)

struct Unk_Package;          // unk/ndlib-io.h
struct Unk_JobHandle;        // unk/startup.h (job counter)

struct Unk_TexDictEntry                 // one texture of a dictionary (owned by the package data)
{
    uint32_t field_00;                  // +0x00 not accessed here
    uint32_t m_packageId;               // +0x04 [V] set by Login to Unk_Package::field_144
    uint64_t m_data;                    // +0x08 [V] Login adds Unk_Package::field_010 (relocation)
};

struct Unk_TexDict                      // dictionary header inside the package (Login arg 3)
{
    uint32_t           m_numEntries;    // +0x00 [V]
    uint32_t           pad_04;
    const uint32_t    *m_pIds;          // +0x08 [V] texture ids (hash keys)
    uint64_t           field_10;        // +0x10 not accessed here
    Unk_TexDictEntry **m_ppEntries;     // +0x18 [V]
};

struct Unk_TexDictSlot                  // 0x28 bytes, 'kMaxDictionaries' (30) of them
{
    Unk_TexDict  *m_pDict;              // +0x00 [V]
    Unk_Package  *m_pPackage;           // +0x08 [V]
    int32_t       m_fh;                 // +0x10 [V] OpenAsync file handle
    int32_t       m_openOp;             // +0x14 [V] OpenAsync op
    int32_t       m_closeOp;            // +0x18 [V] CloseAsync op
    uint32_t      m_firstEntry;         // +0x1c [V] first index in the lookup buffers
    uint32_t      m_numEntries;         // +0x20 [V]
    uint32_t      pad_24;
};

struct Unk_TexDictFindResult            // out argument of sub_0ac92a0
{
    Unk_Package      *m_pPackage;       // +0x00 [V]
    Unk_TexDictEntry *m_pEntry;         // +0x08 [V]
    int32_t           m_fh;             // +0x10 [V]
};

typedef Unk_HashTable<uint32_t, uint32_t> Unk_TexDictTable;

struct Unk_TexDictMgr
{
    Unk_SpinLock      m_lock;                     // +0x00000 [V] guards the slots
    Unk_TexDictSlot   m_slots[30];                // +0x00020 [V] 'kMaxDictionaries'
    uint32_t          m_numBusySlots;             // +0x004d0 [V] 'm_numBusySlots'
    uint32_t          m_dictionaryGeneration;     // +0x004d4 [V] 'm_dictionaryGeneration'
    uint32_t          field_4d8;                  // +0x004d8 zeroed by the constructor only
    uint32_t          m_numTextureEntries[2];     // +0x004dc [V] 'm_numTextureEntries'
    uint32_t          pad_4e4;
    Unk_TexDictEntry *m_entries[2][25000];        // +0x004e8 [V] 'kMaxTextureEntries' = 0x61a8
    Unk_TexDictTable  m_tables[2];                // +0x61f68 [V] texture id -> index (50000 nodes)
    float             m_addMs;                    // +0x61ff8 [V] AddDictionary time, whole call
    float             m_addWorkMs;                // +0x61ffc [V] AddDictionary time after the wait
    float             m_addMaxMs;                 // +0x62000 [V]
    float             m_addMaxWorkMs;             // +0x62004 [V] (see AddDictionary)
    float             m_removeMs;                 // +0x62008 [V]
    float             m_removeWorkMs;             // +0x6200c [V]
    float             m_removeMaxMs;              // +0x62010 [V]
    float             m_removeMaxWorkMs;          // +0x62014 [V]
    Unk_JobHandle    *m_pReaders;                 // +0x62018 [V] job counter of active lookups
    Unk_SpinLock      m_generationLock;           // +0x62020 [V]

    Unk_TexDictMgr();                             // static initializer 0xac9b90
};

extern Unk_TexDictMgr g_17aaa40;

void     sub_0ac8280(Unk_TexDictMgr *self);                                  // init (GameInitInternal)
void     Login(Unk_TexDictMgr *self, Unk_Package *pkg, Unk_TexDict *dict);   // 0xac8500
void     AddDictionary(Unk_TexDictMgr *self, Unk_TexDictSlot *slot);        // 0xac8730
void     Logout(Unk_TexDictMgr *self, Unk_TexDict *dict);                    // 0xac8ad0
void     RemoveDictionary(Unk_TexDictMgr *self, Unk_TexDictSlot *slot);     // 0xac8c60
bool     sub_0ac92a0(Unk_TexDictMgr *self, Unk_TexDictFindResult *out, uint32_t id);
bool     sub_0ac93a0(Unk_TexDictMgr *self, uint32_t packageId);
void     sub_0ac9440(Unk_TexDictMgr *self);                                  // wait for lookups
uint32_t sub_0ac94a0(Unk_TexDictMgr *self);                                  // generation
void     sub_0ac9520(Unk_TexDictMgr *self);                                  // generation++
uint32_t sub_0ac95a0(Unk_TexDictMgr *self);                                  // begin lookup
void     sub_0ac9630(Unk_TexDictMgr *self);                                  // end lookup
void     sub_0ac9650(Unk_TexDictMgr *self);                                  // copy lookup buffer
uint32_t UnGuardedGetNumEntries(Unk_TexDictMgr *self, uint32_t generation);
uint32_t UnGuardedFindTextureIndex(Unk_TexDictMgr *self, uint32_t id, uint32_t generation);
void     UnGuardedFindTextureIndexAndDictionary(Unk_TexDictMgr *self, uint32_t *pIndex,
                                                uint32_t *pPackageId, uint64_t *pData,
                                                uint32_t id, uint32_t generation);
Unk_TexDictTable::Iter sub_0ac9aa0(Unk_TexDictTable *table, uint32_t key, const uint32_t &value,
                                   int mode);                                // multimap Insert

// ===========================================================================
// lighting/post-lut.cpp (TU 1306), render-1.  Class name 'LutTableManager' [N] (its log messages);
// the C++ type keeps a placeholder name.  Field names marked [N] come from assert text.
// ===========================================================================
struct Unk_DcHashTable;   // unk/script.h (layout in script-manager.cpp)

// One loaded LUT: a 32x32x32 RGBA8 volume (kTotalLutSize = 0x20000 bytes [N]).
struct Unk_LutData                          // 0x20 bytes [V 0xb20c30]
{
    uint8_t* m_pMemory;    // +0x00 [V] staging slot from AllocateLutMemory, freed once the texture exists
    int64_t  m_size;       // +0x08 [V] bytes read (PreadAsync poll count)
    void*    m_view;       // +0x10 [V] texture view (sub_0b41010 / CreateDdsTextureFromMemory; released with sub_0b41620)
    void*    m_texture;    // +0x18 [V] texture (sub_0b3fe40; released with sub_0b40420)
};

struct Unk_LutEntry                         // 0x60 bytes [V stride, 8 entries at +0x100]
{
    int32_t     m_refCount;      // +0x00 [V] RequestLoadLut / RequestUnloadLut
    uint32_t    m_nameId;        // +0x04 [V] StringToStringId("<base path>/<name>")
    int32_t     m_status;        // +0x08 [N] 'currEntry.m_status == kFree'; values below
    bool        m_isDds;         // +0x0c [V] name contains ".dds"
    uint8_t     pad_0d[3];
    int32_t     m_fh;            // +0x10 [V] file handle
    int32_t     m_openOp;        // +0x14 [V] OpenAsync op
    int32_t     m_readOp;        // +0x18 [V] PreadAsync op
    int32_t     m_closeOp;       // +0x1c [V] CloseAsync op
    Unk_LutData m_data;          // +0x20
    float       m_boundsMin[4];  // +0x40 [V] parsed ",%f,..." values 0, 2, 4 (w = value 2)
    float       m_boundsMax[4];  // +0x50 [V] parsed values 1, 3, 5 (w = value 3)
};
// m_status: kFree [N] = 0; the others are [I] from the state machine in sub_0b212d0.
enum { kLutFree = 0, kLutOpening = 1, kLutReading = 2, kLutClosing = 3, kLutLoaded = 4, kLutFailed = 5 };

struct Unk_LutUnloadRequest                 // 8 bytes [V 0xb22311]
{
    int32_t m_framesLeft;   // +0x00 [V] 2 on request, unloads when it reaches 0
    int32_t m_entryIndex;   // +0x04 [V]
};

struct Unk_LutTableMgr                      // 0x4f8 bytes [I] (last field +0x4f0)
{
    char                 m_basePath[0x100];           // +0x000 [V] "%s/lut0" of the game data root
    Unk_LutEntry         m_entries[8];                // +0x100
    void*                m_defaultView;               // +0x400 [V] default-color-gray.dds (released with sub_0b41620)
    void*                m_defaultTexture;            // +0x408 [V] (released with sub_0b3fbf0)
    uint8_t*             m_allocatedPages[2];         // +0x410 [N] loading-heap pages, 4 LUT slots each
    bool                 m_pageUsage[2][4];           // +0x420 [N]
    Unk_LutUnloadRequest m_unloadRequests[0x18];      // +0x428 kMaxLutUnloadRequests [N] = 0x18 [V 0xb222d1]
    int32_t              m_numLutUnloadRequests;      // +0x4e8 [N]
    uint8_t              pad_4ec[4];
    const Unk_DcHashTable* m_pDcHashTable;            // +0x4f0 [N] *render-settings-lut-texture-filename-table*
};
extern Unk_LutTableMgr* g_1961b70;   // the LUT table manager (owner and allocation UNRESOLVED)

// The post-process LUT state used by the post pipeline (sub_0aae360 / sub_0aae4a0).  Type and
// size UNRESOLVED; fields are the offsets this TU touches.
struct Unk_PostLut
{
    void*    m_lutA;          // +0x00 [V] blend source A (view)
    void*    m_lutB;          // +0x08 [V] blend source B (view)
    float    m_blend;         // +0x10 [V] -1 = no blend; else the weight of B
    uint32_t m_14;            // +0x14 [V] only cleared (sub_0b20a00)
    void*    m_current;       // +0x18 [V] LUT view used this frame
    void*    m_blendedView;   // +0x20 [V] view of the blend target
    void*    m_blendedUav;    // +0x28 [V] UAV of the blend target
    void*    m_defaultView;   // +0x30 [V] identity LUT made by sub_0b1f970
    void*    m_cbAlloc;       // +0x38 [V] constant buffer allocator (sub_0b49490)
};

// ndgi-orbis-device.cpp (TU 1313), not reconstructed.  pDesc: two 64-bit words packed by the
// caller (same convention as sub_0b3fae0); pInit: {data, row pitch, slice pitch} [I].
void* sub_0b3fe40(Unk_GfxDevice* pDevice, const uint32_t* pMemType, const uint64_t* pDesc, const void* pInit);
void* sub_0b41010(Unk_GfxDevice* pDevice, void* pTexture, uint32_t format);   // texture view [I]
void* sub_0b418c0(Unk_GfxDevice* pDevice, void* pTexture, uint32_t format);   // texture UAV [I]
// interface/texture-mgr-base.cpp (TU 1295), render-1.  The texture manager object (g_1820740;
// 'TextureMgr' in the DDS error text [N]) is a file-local type there (Unk_TexMgr); other TUs pass it
// as void*.  A loaded-texture slot, 0x68 bytes [V stride 0xb0016c]; 0x2000 slots
// ('kMaxLoadedTextures' [N], 0xb0101c).
struct Unk_LoadedTexture
{
    union {
        void*    m_texture;      // +0x00 [V] 2D texture
        uint64_t m_highMip;      // +0x00 name used by texture-streamer.cpp [N 'hasHighMip' I]
    };
    void*    m_volume;           // +0x08 [V] volume texture (CreateDdsTextureFromMemory's last output)
    void*    m_view;             // +0x10 [V]
    char*    m_fileName;         // +0x18 [N 'tt->m_fileName'] sub_0b3aa30: always NULL in this build
    void*    m_20;               // +0x20 [V] released with sub_0b3aa40 / sub_0c81070
    uint64_t m_28;               // +0x28 [V] zeroed by the loaders
    uint32_t m_30;               // +0x30 [V] zeroed by the loaders
    uint32_t m_34;               // +0x34 [V] printed by DumpCsvStats
    uint32_t m_38;               // +0x38 [V] value of m_uid in the manager's sorted table (FinalizeLoad)
    union {
        uint32_t m_uid;          // +0x3c [N 'pTexture->m_uid']; ~0 when the slot is released
        uint32_t m_3c;           // +0x3c name used by texture-streamer.cpp
    };
    int32_t  m_refCount : 31;    // +0x40 [N 'pLoadedTexture->m_refCount'] signed 31-bit field [V 0xb00b20]
    uint32_t m_inTable : 1;      // +0x40 bit 31 [V]: m_uid is in the manager's uid hash table
    uint32_t m_44;               // +0x44 [V texture-streamer.cpp] cleared before UnguardedUnlink
    bool     m_loaded;           // +0x48 [V] set by FinalizeLoad
    uint8_t  pad_49[7];
    uint64_t m_50;               // +0x50 [V texture-mgr.cpp] file offset of the streamed part (sub_0ac92a0 m_pInfo->m_offset)
    uint32_t m_58;               // +0x58 [V] selects the m_volume bit set
    uint32_t m_5c;               // +0x5c [V] incremented each time the slot is reused (AddTexture)
    uint32_t m_60;               // +0x60 [V] copied by AddTexture
    uint8_t  pad_64[4];          // not copied by AddTexture
};
typedef Unk_LoadedTexture Unk_TexMgrResult;   // earlier name (post-lut.cpp)

// One mip of one slice, as filled by CreateSubResDescription [V 0xb01b1f].
struct Unk_SubResDesc
{
    const void* m_data;          // +0x00
    uint32_t    m_rowPitch;      // +0x08
    uint32_t    m_slicePitch;    // +0x0c
};

// texture-mgr-base.cpp functions.  pTexMgr: the manager (g_1820740).
void        sub_0aff510(void* pTexMgr);   // constructor
void        sub_0aff700(void* pTexMgr);   // Init
Unk_LoadedTexture* AddTexture(void* pTexMgr, const Unk_LoadedTexture* pTexture);
uint32_t    sub_0b00320(const void* pTexMgr, uint32_t uid);
void        FinalizeLoad(void* pTexMgr, Unk_LoadedTexture* pTexture);
Unk_LoadedTexture* LoadDebugTexture(void* pTexMgr, Unk_GfxDevice* pDevice, const char* name, bool mips,
                                    uint32_t format);
Unk_LoadedTexture* sub_0b00650(void* pTexMgr, const char* name);
Unk_LoadedTexture* sub_0b00810(void* pTexMgr, Unk_GfxDevice* pDevice, const char* name, bool mips, uint32_t format);
Unk_LoadedTexture* sub_0b00920(void* pTexMgr, Unk_GfxDevice* pDevice, const uint32_t* pMemType, const char* name,
                               bool srgb);
void        sub_0b00ad0(void* pTexMgr, Unk_LoadedTexture* pTexture);
void        sub_0b00b50(void* pTexMgr, Unk_LoadedTexture* pTexture);
void        UnguardedTryAddReference(void* pTexMgr, Unk_LoadedTexture* pTexture);
int32_t     sub_0b00c80(void* pTexMgr, Unk_LoadedTexture* pTexture);
int32_t     UnguardedUnlink(void* pTexMgr, Unk_LoadedTexture* pTexture);
void        QueueTextureRelease(void* pTexMgr, Unk_LoadedTexture* pTexture, uint32_t frame);
Unk_LoadedTexture* GetTexture(void* pTexMgr, uint32_t textureIndex);
void        sub_0b01070(void* pTexMgr, void* pTexture, uint32_t frame);
void        UnguardedQueueMap2DRelease(void* pTexMgr, void* pTexture, uint32_t frame);
void        sub_0b011f0(void* pTexMgr);
void        UnguardedProcessTextureReleaseQueue(void* pTexMgr);
void        sub_0b01410(void* pTexMgr);
void        sub_0b014f0(void* pTexMgr);
Unk_LoadedTexture* FindTextureById(void* pTexMgr, uint32_t uid, bool addReference);
uint32_t    sub_0b01920(Unk_GfxDevice* pDevice, void** ppView, const uint32_t* pMemType, const void* pData,
                        uint32_t height, uint32_t width, uint32_t numMips, uint32_t format);
uint32_t    CreateSubResDescription(Unk_SubResDesc* pOut, uint32_t numSlices, uint32_t numMips, uint32_t width,
                                    uint32_t height, uint32_t format, const void* pData, uint32_t dataSize);
// pData: a whole DDS file.  Returns the view creation's result.  The out pointers may be NULL.
bool  CreateDdsTextureFromMemory(Unk_GfxDevice* pDevice, void** ppView, const uint32_t* pMemType,
                                 const void* pData, int64_t size, uint32_t viewFormat, uint32_t* pOutFormat,
                                 uint32_t* pOutWidth, uint32_t* pOutHeight, void** ppTexture, void** ppVolume,
                                 bool srgb);   // [N]
// Load a DDS file (allocation context 0x2e).  render-1: parameter 6 was declared const Unk_AllocContext*.
bool  sub_0b01ff0(Unk_GfxDevice* pDevice, void** ppView, const uint32_t* pMemType, const char* path,
                  uint32_t* pOutFormat, uint32_t* pOutWidth, uint32_t* pOutHeight, void** ppTexture,
                  void** ppVolume);
Unk_LoadedTexture* sub_0b020e0(void* pTexMgr, Unk_GfxDevice* pDevice, const uint32_t* pMemType,
                               const void* pData, int64_t size, const char* name, void* p6, bool srgb);
void        DumpStats(void* pTexMgr);
Unk_LoadedTexture* sub_0b02b30(void* pTexMgr, Unk_GfxDevice* pDevice, const void* pData, uint32_t dataSize,
                               uint32_t width, uint32_t height, uint32_t numMips, uint32_t numSlices,
                               uint32_t format, uint32_t a9, uint32_t a10, bool srgb);
// TU 1297 (path unknown, src/unsorted/tu_1297.cpp): slot constructor and release [V 0xb04330, 0xb04370].
void        sub_0b04330(Unk_LoadedTexture* pTexture);
void        sub_0b04370(Unk_LoadedTexture* pTexture);
void        sub_0b04350(Unk_LoadedTexture* pTexture);   // drop the reference of an unregistered texture
// ndgi-orbis-device.cpp (TU 1313): debug-name copy (returns NULL) and free (empty) in this build.
char*       sub_0b3aa30(const char* name, const Unk_AllocContext* pCtx);
void        sub_0b3aa40(void* p);
void        sub_0b43d20(void** ppView, int16_t index);   // ndgi-orbis-device.cpp; int16_t: tail call into sub_0b2dea0(int16_t) without extension [V 0xb43d23] (was int32_t)

// post-lut.cpp prototypes.
void        sub_0b1f970(Unk_PostLut* self);
void        CreateDefaultLut(Unk_PostLut* self, uint8_t* pLut);
void        sub_0b1fcf0(void);
void        sub_0b1fd00(Unk_PostLut* self, Unk_GfxContext* pCtx, void* pLutA, void* pLutB, float blend);
void        UpdateLutTextureHashTable(Unk_LutTableMgr* self);
const Unk_DcHashTable* sub_0b1fe90(const Unk_LutTableMgr* self);
const char* sub_0b1fea0(const Unk_LutTableMgr* self, const Unk_DcHashTable* pTable, uint32_t id);
uint32_t    sub_0b1fed0(const Unk_LutTableMgr* self, const Unk_DcHashTable* pTable, const char* name);
void        sub_0b1ff40(Unk_PostLut* self, const void* pSettings);
Unk_LutData* sub_0b20310(Unk_LutTableMgr* self, uint32_t nameId);
void        ForceLoadLutSync(Unk_LutTableMgr* self, const char* name);
void        sub_0b209c0(Unk_PostLut* self, const void* pSettings);
void        sub_0b20a00(Unk_PostLut* self);
void        sub_0b20a20(Unk_LutData* self);
uint8_t*    AllocateLutMemory(Unk_LutTableMgr* self);
void        sub_0b20c30(Unk_LutData* self);
void        FreeLutMemory(Unk_LutTableMgr* self, uint8_t* address);
void        sub_0b20e40(Unk_LutTableMgr* self);
void        sub_0b20ea0(void);
void        sub_0b20eb0(Unk_LutTableMgr* self);
void        sub_0b210e0(Unk_LutTableMgr* self, Unk_LutEntry* pEntry);
void        sub_0b21150(Unk_LutTableMgr* self);
void        sub_0b21230(Unk_LutTableMgr* self, Unk_LutEntry* pEntry);
void        sub_0b212d0(Unk_LutTableMgr* self);
void        sub_0b214d0(Unk_LutTableMgr* self, Unk_LutEntry* pEntry);
void        sub_0b21570(Unk_LutTableMgr* self, Unk_LutEntry* pEntry);
void        ProcessClosing(Unk_LutTableMgr* self, Unk_LutEntry* pEntry);
bool        sub_0b21780(const char* name, char* pOutName, float* pBoundsMin, float* pBoundsMax);
void        RequestLoadLut(Unk_LutTableMgr* self, const char* name);
int32_t     sub_0b21cb0(const Unk_LutTableMgr* self);
void        sub_0b21d30(uint8_t* pLut);
void        RequestUnloadLut(Unk_LutTableMgr* self, const char* name);
void        sub_0b22340(Unk_LutTableMgr* self);
bool        sub_0b22480(Unk_LutTableMgr* self, const char* name);
bool        sub_0b225d0(Unk_LutTableMgr* self, const char* name);

// ===========================================================================
// render-target-mgr.cpp (TU 1253), render-1.  The manager is g_17a1290, 'g_renderTargetMgr' [N]
// (assert text quoted in unk/ndlib-fx.h); its full layout is below.  Unk_RtTarget /
// Unk_RtTargetSet in unk/ndlib-fx.h are partial views of Unk_RtColorTarget / Unk_RtSet.
// ===========================================================================
// ndgi-orbis-device.cpp (TU 1313): descriptor of a texture handle [V 0xabc17f, 0xabd4f1].
struct Unk_NdgiTexDesc
{
    uint16_t m_width;    // +0x00 [V]
    uint16_t m_height;   // +0x02 [V]
    uint8_t  pad_04[2];
    uint16_t m_format;   // +0x06 [V texture-mgr.cpp 0xb0558d] view format of the texture
    uint64_t m_08;       // +0x08 [V] byte 0 / byte 1 copied by sub_0abd350; bits 16..31 == 5 selects
                         //       allocation context 0x34; bit 63 tested by sub_0abeb80
};

struct Unk_RtColorTarget                    // 0x58 bytes [V stride 0xabcc6e, clear 0xabc66e]
{
    void*            m_texture;      // +0x00 [V] (sub_0b3fae0; released with sub_0b3fbf0)
    void*            m_view;         // +0x08 [V] (sub_0b40af0; released with sub_0b41620)
    void**           m_views;        // +0x10 [V] per slice/mip views (sub_0b40c20)
    Unk_AllocContext m_viewsCtx;     // +0x18 [V]
    uint8_t          pad_1c[4];
    void**           m_surfaces;     // +0x20 [V] per slice/mip render surfaces (sub_0b42b60; released with sub_0b42bb0)
    Unk_AllocContext m_surfacesCtx;  // +0x28 [V]
    uint8_t          pad_2c[4];
    void*            m_uav;          // +0x30 [V] (sub_0b419a0; released with sub_0b421e0)
    void**           m_uavs;         // +0x38 [V] per slice/mip UAVs (sub_0b41a50)
    Unk_AllocContext m_uavsCtx;      // +0x40 [V]
    uint16_t         m_numSlices;    // +0x44 [V] at least 1
    uint16_t         m_width;        // +0x46 [V]
    uint16_t         m_height;       // +0x48 [V]
    uint16_t         m_numMips;      // +0x4a [V] at least 1; index = slice * m_numMips + mip
    uint16_t         m_4c;           // +0x4c [V] creation argument
    uint16_t         m_4e;           // +0x4e [V] creation argument
    bool             m_wholeArray;   // +0x50 [V] one surface per mip covering every slice
    bool             m_created;      // +0x51 [V]
    uint8_t          pad_52[6];
};

struct Unk_RtDepthTarget                    // 0x60 bytes [V stride 0xabcfd5, clear 0xabcc1e]
{
    void*            m_texture;      // +0x00 [V] depth (sub_0b3fae0)
    void*            m_stencil;      // +0x08 [V] stencil (sub_0b3fae0 last argument); may equal m_texture
    void**           m_surfaces;     // +0x10 [V] per slice/mip depth surfaces (sub_0b42c70; released with sub_0b43050)
    Unk_AllocContext m_surfacesCtx;  // +0x18 [V]
    uint8_t          pad_1c[4];
    void*            m_views[2];     // +0x20 [V] per buffer usage: depth, stencil (kNumBufferTypes [N] = 2)
    void**           m_depthViews;   // +0x30 [V] per slice/mip depth views
    Unk_AllocContext m_depthViewsCtx;// +0x38 [V]
    uint8_t          pad_3c[4];
    void*            m_uav;          // +0x40 [V]
    uint8_t          pad_48[4];
    uint16_t         m_numSlices;    // +0x4c [V]
    uint16_t         m_width;        // +0x4e [V]
    uint16_t         m_height;       // +0x50 [V]
    uint16_t         m_numMips;      // +0x52 [V]
    uint16_t         m_54;           // +0x54 [V]
    uint16_t         m_56;           // +0x56 [V]
    bool             m_wholeArray;   // +0x58 [V]
    bool             m_aliased;      // +0x59 [V] textures borrowed from another target (sub_0abd350): not released
    bool             m_created;      // +0x5a [V]
    uint8_t          pad_5b[5];
};

struct Unk_RtSet                            // 0x50 bytes [V stride 0xabd736]
{
    uint32_t           m_count;          // +0x00 [V] colour targets bound
    uint8_t            pad_04[4];
    Unk_RtColorTarget* m_targets[8];     // +0x08 [V]
    Unk_RtDepthTarget* m_depth;          // +0x48 [V]
};

struct Unk_RenderTargetMgr                  // at least 0x7a60 bytes [I]
{
    Unk_RtColorTarget m_colors[182];     // +0x0000 [V 0xabeeed]
    Unk_RtDepthTarget m_depths[26];      // +0x3e90 [V 0xabeef6..0xabf022]
    Unk_RtSet         m_sets[159];       // +0x4850
    void**            m_7a00;            // +0x7a00 [V] 3 back-buffer surfaces (sub_0abdcb0 indexes by frame % 3)
    void**            m_7a08;            // +0x7a08 [V] 3 surfaces (alternative of m_7a00)
    void**            m_7a10;            // +0x7a10 [V] 3
    void**            m_7a18;            // +0x7a18 [V] 3
    void**            m_7a20;            // +0x7a20 [V] 1: default depth surface of sub_0abd6e0
    void**            m_7a28;            // +0x7a28 [V] 3
    void**            m_7a30;            // +0x7a30 [V] 3
    void**            m_7a38;            // +0x7a38 [V] 3
    uint8_t           pad_7a40[0x1c];
    uint32_t          m_7a5c;            // +0x7a5c [V] cleared by sub_0abe100
};

// g_179f820 (display size, +0x08 / +0x0c [V 0xabdcdd]): Unk_179f820 in unk/ndlib-io.h.

// ndgi (TUs 1311-1316), not reconstructed.  Roles [I]; parameter widths from the callers.
const Unk_NdgiTexDesc* sub_0b3fa80(void* const* ppTex);
uint32_t sub_0b40c20(void** ppView, Unk_GfxDevice* pDevice, void* pTex, uint32_t a, uint32_t slice,
                     uint32_t mip, uint32_t a6);
uint32_t sub_0b41a50(void** ppUav, Unk_GfxDevice* pDevice, void* pTex, uint32_t a, uint32_t slice, uint32_t mip);
bool sub_0b42b60(void** ppSurface, Unk_GfxDevice* pDevice, const Unk_AllocContext* pCtx, void* pTex,
                     uint32_t format, uint32_t mip, uint32_t firstSlice, uint32_t numSlices);
uint32_t sub_0b42c70(void** ppSurface, Unk_GfxDevice* pDevice, const Unk_AllocContext* pCtx, void* pTex,
                     void* const* ppStencil, uint32_t format, uint32_t a6, uint32_t mip, uint32_t firstSlice,
                     uint32_t numSlices, void* const* ppSource);
void     sub_0b42bb0(void** ppSurface);    // release a colour surface
void     sub_0b43050(void** ppSurface);    // release a depth surface
void     sub_0b2f840(Unk_GfxContext* pCtx, uint32_t count, void* const* ppSurfaces, void* const* ppDepth,
                     int32_t slice);       // set render targets
void     sub_0b2fdf0(Unk_GfxContext* pCtx, uint32_t count, void* const* ppSurfaces, void* const* ppDepth,
                     uint32_t a, uint32_t b, void* p6, void* p7);   // set render targets and RW buffers
void     sub_0b30060(Unk_GfxContext* pCtx, float x, float y, float w, float h, float zMin, float zMax);   // viewport
void     sub_0b31230(Unk_GfxContext* pCtx, void* const* ppDepth);
void     sub_0b312a0(Unk_GfxContext* pCtx, void* const* ppDepth);
void     sub_0b313d0(Unk_GfxContext* pCtx);

// render-target-mgr.cpp prototypes (sub_0abd6e0, sub_0abdd50, sub_0abeb80: unk/ndlib-fx.h; the
// first two are also above in this header).
void     sub_0abc160(Unk_RtColorTarget* t, Unk_GfxDevice* pDevice, uint32_t a);
void     sub_0abc2a0(Unk_RtColorTarget* t, Unk_GfxDevice* pDevice, uint32_t a);
void     sub_0abc3e0(Unk_RtColorTarget* t, const Unk_AllocContext* pCtx, uint32_t numSlices, uint32_t numMips);
void     sub_0abc470(Unk_RtColorTarget* t);
void     sub_0abc590(Unk_RtColorTarget* t);
void     sub_0abc660(Unk_RtColorTarget* t);
void     CreateTexture(Unk_RtDepthTarget* t, Unk_GfxDevice* pDevice, int32_t bufferUsage, uint32_t a);
void     sub_0abc8a0(Unk_RtDepthTarget* t, Unk_GfxDevice* pDevice, uint32_t a);
void     sub_0abc8e0(Unk_RtDepthTarget* t, const Unk_AllocContext* pCtx, uint32_t numSlices, uint32_t numMips);
void     sub_0abc970(Unk_RtDepthTarget* t, bool releaseTextures);
void     sub_0abca80(Unk_RtDepthTarget* t);
void     sub_0abcb20(Unk_RtDepthTarget* t, Unk_GfxContext* pCtx, uint32_t slice, uint32_t mip);
void     sub_0abcc10(Unk_RtDepthTarget* t);
uint32_t sub_0abcc40(Unk_RenderTargetMgr* self, Unk_GfxDevice* pDevice, const Unk_AllocContext* pCtx, uint32_t index,
                     uint32_t width, uint32_t height, uint32_t numMips, uint32_t numSlices, uint32_t a20,
                     uint32_t format, uint32_t a30, uint32_t a38, uint32_t a40, uint32_t type, uint32_t a50,
                     bool wholeArray);
uint32_t sub_0abcfa0(Unk_RenderTargetMgr* self, Unk_GfxDevice* pDevice, const Unk_AllocContext* pCtx, uint32_t index,
                     uint32_t width, uint32_t height, uint32_t numMips, uint32_t numSlices, uint32_t a20,
                     uint32_t format, uint32_t a30, uint32_t a38, uint32_t a40, uint32_t type, uint32_t a50,
                     bool wholeArray);
void     sub_0abd350(Unk_RenderTargetMgr* self, Unk_GfxDevice* pDevice, const Unk_AllocContext* pCtx,
                     uint32_t dstIndex, uint32_t srcIndex, uint32_t format, uint32_t a6);
void     sub_0abd6a0(Unk_RenderTargetMgr* self, Unk_GfxContext* pCtx, uint32_t count);
const char* sub_0abd910(const Unk_RenderTargetMgr* self);
void     sub_0abd920(Unk_RenderTargetMgr* self, Unk_GfxContext* pCtx, uint32_t set, uint32_t mip);
void     sub_0abdad0(Unk_RenderTargetMgr* self, Unk_GfxContext* pCtx, uint32_t set, uint32_t a, uint32_t b,
                     void* p6, void* p7, uint32_t slice, uint32_t mip);
void     sub_0abdcb0(Unk_RenderTargetMgr* self, Unk_GfxContext* pCtx, uint32_t unused, bool alternate);
void     sub_0abdef0(Unk_RenderTargetMgr* self, Unk_GfxContext* pCtx, uint32_t depthIndex, uint32_t bufferUsage);
void     sub_0abe000(Unk_RenderTargetMgr* self, Unk_GfxContext* pCtx, uint32_t colorIndex);
void     sub_0abe100(Unk_RenderTargetMgr* self);
void     sub_0abe110(Unk_RenderTargetMgr* self);
void     sub_0abe240(Unk_RenderTargetMgr* self, Unk_GfxContext* pCtx, uint32_t a, uint32_t b);
void     sub_0abe250(Unk_GfxContext* pCtx, uint32_t a, uint32_t b);                // not reconstructed
void     sub_0abe470(Unk_RenderTargetMgr* self, Unk_GfxContext* pCtx, uint32_t a, uint32_t b);
void     sub_0abe480(Unk_GfxContext* pCtx, uint32_t a, uint32_t b);                // not reconstructed
void     sub_0abe6b0(Unk_RenderTargetMgr* self, Unk_GfxContext* pCtx, uint32_t a, uint32_t b);
void     sub_0abe6f0(Unk_GfxContext* pCtx, uint32_t a, uint32_t b, uint32_t c);    // not reconstructed
void     sub_0abe8f0(Unk_RenderTargetMgr* self, Unk_GfxContext* pCtx, uint32_t a, uint32_t b);
void     sub_0abe910(Unk_GfxContext* pCtx, uint32_t a, uint32_t b, uint32_t c);    // not reconstructed
void     sub_0abeb20(Unk_RenderTargetMgr* self, Unk_GfxContext* pCtx, uint32_t a, uint32_t b);
void     sub_0abeb60(Unk_RenderTargetMgr* self, Unk_GfxContext* pCtx, uint32_t a, uint32_t b);
void     sub_0abed80(Unk_RenderTargetMgr* self, Unk_GfxContext* pCtx, uint32_t colorIndex, uint32_t slice, uint32_t mip);
void     sub_0abeed0(Unk_RenderTargetMgr* self);
uint32_t sub_0ac0580(const Unk_RenderTargetMgr* self);

// ---- ingame-shaders.cpp (TU 1233, render-1) ----
// The shader library g_178c798 (layout file-local in ingame-shaders.cpp): vertex, pixel, geometry
// and compute groups; the look-ups return a pointer to the 8-byte shader slot, or NULL.
void   sub_0a98550(void);                                   // load all groups with sub_0b3a610()'s device
void   sub_0a985a0(void* pLib, Unk_GfxDevice* pDevice);     // load all groups
void   LoadShaderBinary(uint64_t job);                      // 0xa99090 job entry [N job-name record]
void   sub_0a99400(void* pLib, Unk_GfxDevice* pDevice);     // load the vertex shaders
void   sub_0a99680(void* pLib, Unk_GfxDevice* pDevice);     // load the pixel shaders
void   sub_0a998f0(void* pLib, Unk_GfxDevice* pDevice);     // load the compute shaders
void   sub_0a99b60(void* pLib, Unk_GfxDevice* pDevice);     // load the geometry shaders
void** sub_0a9a160(void* pLib, const char* name);   // [N assert function 'GetGsShaderByName']
void** sub_0a9a290(void* pLib, const char* name);   // [N assert function 'GetCsShaderByName']
void** sub_0a9a470(void* pLib, uint32_t nameId);    // [N assert function 'GetVsSignatureByNameId']
void** sub_0a9a5d0(void* pLib, uint32_t nameId);    // [N assert function 'GetGsShaderByNameId']
void** sub_0a9a680(void* pLib, uint32_t nameId);    // [N assert function 'GetCsShaderByNameId']
void** sub_0a9a730(void* pLib, uint64_t key);       // vertex-shader slot by shader key
void** sub_0a9a780(void* pLib, uint64_t key);       // pixel-shader slot by shader key
void** sub_0a9a7d0(void* pLib, uint64_t key);       // compute-shader slot by shader key
void   sub_0a9a830(void* pLib);                     // release every shader and table
void   sub_0a9a980(void);                           // static initialiser
// ndgi shader objects (not reconstructed): release a slot, and create one from bytecode
// (device, memory type, slot, data, size, debug name) [V 0xa99275..0xa993c6].  INFERRED: the
// results are not read by ingame-shaders.cpp, so they are declared void.
void   sub_0b2a9b0(void** ppShader);   // vertex
void   sub_0b2aee0(void** ppShader);   // pixel
void   sub_0b2b220(void** ppShader);   // geometry
void   sub_0b2b630(void** ppShader);   // compute
void   sub_0b2d880(void** ppSignature);
void   sub_0b2d850(void** ppSignature, const void* pData, uint64_t size);
void   sub_0b3d9e0(Unk_GfxDevice* pDevice, const uint32_t* pMemType, void** ppShader, const void* pData,
                   uint64_t size, const char* name);   // vertex
void   sub_0b3d9b0(Unk_GfxDevice* pDevice, const uint32_t* pMemType, void** ppShader, const void* pData,
                   uint64_t size, const char* name);   // pixel
void   sub_0b3da10(Unk_GfxDevice* pDevice, const uint32_t* pMemType, void** ppShader, const void* pData,
                   uint64_t size, const char* name);   // compute
void   sub_0b3da40(Unk_GfxDevice* pDevice, const uint32_t* pMemType, void** ppShader, const void* pData,
                   uint64_t size, const char* name);   // geometry
// ---- render/interface/texture-streamer.cpp (TU 1299; appended by o55-rnd-7) ----
// Texture manager g_1820740 (uint8_t[] in unk/ndlib-io.h; texture-mgr.cpp TU 1298, texture-mgr-base.cpp
// TU 1295, header code texture-mgr.h / texture-mgr-base.h).  Offsets used by TU 1299 [V]:
//   +0x000000 spin lock (InitializeHighMip 0xb0cb25)
//   +0x000498 uint64_t[] high-mip bits     [N 'hasHighMipBit' 0xb0cb74]
//   +0x000898 uint64_t[] high-mip requests [N 'hasHighMipRequest' 0xb0cb81]
//   +0x001098 uint64_t[0x80] bits OR-ed in under the lock at +0x14a0 (UpdateStreamingState) [V]
//   +0x0014c0 Unk_LoadedTexture m_textures[kMaxLoadedTextures] [N 'm_textures', 0xb0cab8]
//   +0x1015b0 / +0x1015b8 uint64_t pair compared before a streaming allocation [V 0xb0be3d] [I role]
//   +0x109c14 uint32_t read at an UNSCALED texture index (see texture-streamer.cpp) [V 0xb0be2c]
// Unk_LoadedTexture: declared with texture-mgr-base.cpp (TU 1295) above; the names this TU uses
// (m_highMip at +0x00, m_3c, m_44, m_5c) are kept there as aliases.
enum { kMaxLoadedTextures = 0x2000 };   // [N] value from GetTexture's assert bound [V 0xb0101c]
// GetTexture (0xb01010), sub_0b00c80 and UnguardedUnlink (0xb00cf0): texture-mgr-base.cpp section above.
// 0xb09dd0 (TU 1298): texture memory statistics; the outputs are byte counts / counters [I].
void sub_0b09dd0(uint8_t* pMgr, uint64_t* pMissing, uint64_t* pVisibleMissing, uint64_t* pPotential,
                 uint64_t* pCurrent, uint64_t* pResident, uint64_t* pRecent, int64_t frames,
                 uint64_t* pNoStreamingMemory);

// texture-dictionary-manager.cpp (TU 1260): file location of a texture's streamed part.
struct Unk_TexFileInfo {
    uint8_t  pad_00[8];
    uint64_t m_offset;                // +0x08 [V 0xb0b961] file offset
    uint32_t m_size;                  // +0x10 [V 0xb0b8dc] bytes to stream
};
struct Unk_TexFileDesc {              // 0x18 bytes, filled by sub_0ac92a0 [V 0xb0bdc5]
    uint8_t*         m_pPackage;      // +0x00 [V] +0x144 copied into the stream slot [I]
    Unk_TexFileInfo* m_pInfo;         // +0x08 [V]
    int32_t          m_fh;            // +0x10 [V] file handle for PreadAsync
    int32_t          m_14;            // +0x14 [V] -1 before the call
};
// g_17aaa40 and sub_0ac92a0: texture-dictionary-manager.cpp section above (Unk_TexDictMgr; the
// out argument Unk_TexDictFindResult is the same 0x18-byte object as Unk_TexFileDesc).

// TU 1361 (no path): debug text at (x, y) with scale; variadic (al = vector count) [V 0xbade4e].
void sub_0bade40(Unk_WindowContext* pWin, uint32_t color, const char* fmt, float x, float y,
                 float scaleX, float scaleY, ...);   // roles of the four floats [I]

// One streaming slot (0x88 bytes, 64 per streamer) [V constructor 0xb0b0f0].
struct Unk_StreamTexture {
    int32_t            m_ops[8];      // +0x00 [V] PreadAsync ops, ring indexed by m_issued & 7
    uint32_t           m_sizes[8];    // +0x20 [V] bytes of each op
    Unk_LoadedTexture* m_loadedTexture;   // +0x40 [N 'streamTexture->m_loadedTexture']
    Unk_TexFileInfo*   m_pInfo;       // +0x48 [V]
    uint32_t           m_state;       // +0x50 [V] 0 free; 1..5 (switch in UpdateStreamingState)
    uint32_t           pad_54;
    uint64_t           m_58;          // +0x58 [V] copy of m_pInfo->m_offset
    uint32_t           m_bytesIssued; // +0x60 [V] bytes requested so far
    uint32_t           pad_64;
    uint8_t*           m_pBuffer;     // +0x68 [V] streaming buffer (allocator slot +0x50)
    uint64_t           m_70;          // +0x70 [V]
    uint8_t            m_78;          // +0x78 [V]
    uint8_t            pad_79[3];
    uint32_t           m_7c;          // +0x7c [V] package +0x144
    int32_t            m_fh;          // +0x80 [V]
    uint8_t            m_issued;      // +0x84 [V] reads issued (wrapping counter)
    uint8_t            m_completed;   // +0x85 [V] reads completed
    uint8_t            pad_86[2];

    Unk_StreamTexture() : m_pBuffer(NULL), m_70(0), m_78(0), m_issued(0), m_completed(0) {}
};

// One queued request (0x10 bytes); sorted by sub_0b0d020 [V].
struct Unk_StreamRequest {
    int64_t  m_key;                   // +0x00 [V] signed difference compared [I role]
    uint32_t m_08;                    // +0x08 [V] unsigned compare
    uint32_t m_index : 13;            // +0x0c [V] & 0x1fff -> GetTexture
    uint32_t m_generation : 18;       // +0x0c [V] bextr 13,18 vs Unk_LoadedTexture::m_5c
    uint32_t m_flag : 1;              // +0x0c [V] bit 31 [I role]
};

// The texture streamer (class name from the file name only: placeholder).  Single global
// instance g_1937528 built by the TU's static initialiser [V 0xb0d180].
class Unk_TextureStreamer {
public:
    Unk_TextureStreamer();                                   // 0xb0b0e0
    void sub_0b0b250(Unk_WindowContext* pWin);               // 0xb0b250 statistics display [I]
    void sub_0b0b9f0(uint64_t frame, int64_t* pBytesInFlight, const int32_t* pFreeSlots,
                     uint64_t numFreeSlots);                 // 0xb0b9f0 start queued requests [I]
    void UpdateStreamingState();                             // 0xb0bee0 [N] (not reconstructed)
    void sub_0b0cc00(Unk_StreamRequest** ppOut, uint32_t* pMaxRequests, uint32_t* pC,
                     uint64_t* pD);                          // 0xb0cc00 request buffer [I]
    void AddRequests(uint32_t numTextures);                  // 0xb0ccd0 [N]
    void AddPresortedRequests(uint32_t numTextures);         // 0xb0d080 [N]
    void sub_0b0d100();                                      // 0xb0d100 drop all queued requests [I]

    uint32_t GetMaxRequests() const                          // [N 'maxRequests'] inline [V 0xb0d08a]
    {
        return (uint32_t)(m_begin - m_end) + (uint32_t)((0x2000 - m_begin) >> 1);
    }

    Unk_StreamTexture  m_streams[64];      // +0x00000 [V]
    uint8_t            field_2200[0xf0];   // +0x02200 [V] zeroed by the constructor only
    uint64_t           m_end;              // +0x022f0 [V] one past the last queued request
    uint64_t           m_begin;            // +0x022f8 [V] first queued request
    uint64_t           m_allocFailures;    // +0x02300 [V] consecutive failed allocations
    Unk_StreamRequest  m_requests[0x2000]; // +0x02308 [V]
    uint64_t           m_failedBytes;      // +0x22308 [V]
    uint64_t           m_bytesInFlight;    // +0x22310 [V 0xb0ca79]
};
extern Unk_TextureStreamer g_1937528;

// ===========================================================================
// ngen/geo-group.cpp (TU 1320; o55-rnd-8): material, mesh and mesh-instance groups of a
// geometry (callers 0xafac50 / 0xafad80 / 0xb031a0 / 0xb03df0 / 0xa9c740).  Names [N]:
// GetBoundMaterial, m_numMaterialInstances, m_numMeshInstances (assert text; geo-group.h is
// the inline header).  Element types live in material.cpp (TU 1329), mesh.cpp and
// const-buffer-mgr.cpp (TU 1328); only what geo-group.cpp touches is declared.
// ===========================================================================
// 0x20-byte element of Unk_GeoMaterialGroup::m_08; constructor 0xb68e20 (+0x10 = 0) [V].
struct Unk_NgenMatInst {
    Unk_NgenMatInst();               // 0xb68e20
    // Fields typed by render-4 (material.cpp) [V 0xb68fc4, 0xb68e56, 0xb68e66, 0xb68e7c].
    struct Unk_GeoMatSrc*             m_00;   // +0x00 source record
    const struct Unk_NgenStringTable* m_08;   // +0x08 string table
    uint32_t                          m_10;   // +0x10 technique count
    uint8_t                           pad_14[4];
    struct Unk_NgenTechnique**        m_18;   // +0x18 techniques (new[])
};
// Pair of string-table indices read as one 32-bit word [V 0xb5536d].
struct Unk_NgenStrPair { uint16_t m_00; uint16_t m_02; };
struct Unk_NgenMatParamDesc { uint8_t pad_00[0x98]; const Unk_NgenStrPair* m_98; };   // [V 0xb55366]
// Material pass (render-4, material.cpp): +0x00 / +0x04 texture counts, +0x08 vertex and +0x10 pixel
// bindings, +0x18 blend state [V 0xb6abc0].  m_20 is the pass's Unk_NgenTechnique, so
// Unk_NgenMatParamDesc is a view of Unk_NgenTechnique (+0x98 = technique description).
struct Unk_NgenMatParam     { uint32_t m_00; uint32_t m_04; struct Unk_NgenBindings* m_08;
                              struct Unk_NgenBindings* m_10; void* m_18;
                              const Unk_NgenMatParamDesc* m_20; };   // [V 0xb55354]
// 0x70-byte material (material.cpp); constructor 0xb6b730 [V].
struct Unk_NgenMaterial {
    Unk_NgenMaterial();              // 0xb6b730
    uint32_t           m_00;         // +0x00 parameter count [V 0xb55306]
    uint8_t            pad_04[4];
    Unk_NgenMatParam** m_08;         // +0x08 parameters (NULL entries skipped) [V 0xb55314]
    // Typed by render-4 (material.cpp) [V 0xb6b730, 0xb6bdd0, 0xb6bea0, 0xb6bdf0].
    struct Unk_NgenMatParamSet** m_10;   // +0x10
    uint8_t            pad_18[8];
    Unk_CBufferPool    m_20;         // +0x20 constant buffers of the material (scope 2)
    bool               m_60;         // +0x60 owns the passes (delete on release)
    uint8_t            m_61;
    uint8_t            pad_62[2];
    uint32_t           m_64;
    uint32_t           m_68;
    uint8_t            pad_6c[4];
};
// String table: u16 count, entries from +0x08 [V 0xb55358, 0xb5537e].
struct Unk_NgenStringTable {
    uint16_t    m_00;
    uint8_t     pad_02[6];
    const char* m_08[1];
};
struct Unk_GeoMaterialGroup {        // [V 0xb54a50, 0xb54af0]
    int32_t              m_00;       // +0x00 m_numMaterialInstances [N]
    uint8_t              pad_04[4];
    Unk_NgenMatInst*     m_08;       // +0x08 new[] (operator delete[] only when m_20)
    Unk_NgenMaterial*    m_10;       // +0x10 new[]
    Unk_NgenStringTable* m_18;       // +0x18 from the build arguments (+0x28) [V 0xb54e4c]
    bool                 m_20;       // +0x20
};
// Source record of a material (0x48 bytes) and its texture slots (0x28 bytes) [V 0xb54bf0].
struct Unk_GeoTexSlot   { uint8_t pad_00[0x18]; int32_t m_18; uint8_t pad_1c[4]; uint32_t m_20; uint8_t pad_24[4]; };
struct Unk_GeoMatSrc    { uint8_t pad_00[8]; const char* m_08 /* effect name [V 0xb69100] */; uint8_t pad_10[8];
                          void* m_18; uint8_t pad_20[8]; Unk_GeoTexSlot* m_28;
                          uint8_t pad_30[8]; uint32_t m_38; uint8_t pad_3c[0xc]; };
struct Unk_GeoTexture   { uint8_t pad_00[8]; uint32_t m_08; uint8_t pad_0c[0x1c]; };   // 0x28 bytes
struct Unk_GeoMatSource {            // [V 0xb54b0b, 0xb54c3f, 0xb54bf0]
    uint8_t         pad_00[0x40];
    Unk_GeoTexture* m_40;
    int32_t         m_48;            // material count
    uint8_t         pad_4c[4];
    Unk_GeoMatSrc*  m_50;
};
struct Unk_GeoBuildArgs { uint8_t pad_00[0x28]; Unk_NgenStringTable* m_28; };   // [V 0xb54e4c]

// 0x270-byte mesh (mesh.cpp); the inline constructor clears what is declared [V 0xb55220].
struct Unk_NgenMesh270 {
    Unk_NgenMesh270()
        : m_00(0), m_04(0), m_20(0), m_248(0), m_250(NULL), m_258(false), m_260(NULL)
    {
        m_10[0] = m_10[1] = 0;
        m_28[0] = m_28[1] = m_28[2] = m_28[3] = 0;
    }
    int32_t  m_00;
    int32_t  m_04;                   // [V 0xb55625] added to the running offset
    uint8_t  pad_08[8];
    uint64_t m_10[2];
    int32_t  m_20;
    uint8_t  pad_24[4];
    uint64_t m_28[4];
    uint8_t  pad_48[0x200];
    int32_t  m_248;
    uint8_t  pad_24c[4];
    void*    m_250;
    bool     m_258;
    uint8_t  pad_259[7];
    void*    m_260;
    uint8_t  pad_268[8];
};
struct Unk_GeoMeshSrcRec { uint8_t pad_00[0x50]; int32_t m_50; uint8_t pad_54[0x34]; };   // 0x88 [V]
struct Unk_GeoMeshSource { uint8_t pad_00[8]; int32_t m_08; uint8_t pad_0c[4]; Unk_GeoMeshSrcRec* m_10; };
struct Unk_GeoMeshGroup {            // [V 0xb55140, 0xb55150]
    int32_t          m_00;
    uint8_t          pad_04[4];
    Unk_NgenMesh270* m_08;
};

// Mesh object (mesh.cpp), vtable 0x14f1e50, 0x1f0 bytes; secondary base at +0x140.  The same
// object is declared file-locally in particle-draw-reg.cpp (Unk_ParticleMesh).  [V 0xb557d6]
struct Unk_ConstBuffer40 { Unk_ConstBuffer40(); uint8_t m_data[0x40]; };   // ctor 0xb62020
class Unk_NgenMeshPrimary {
public:
    Unk_NgenMeshPrimary() : m_c8(NULL), m_d0(NULL) {}
    virtual ~Unk_NgenMeshPrimary();
    uint8_t pad_08[8];
    Unk_Vec4f m_10[4];               // +0x10 local transform rows [V 0xb77c40, 0xb77e70] (render-3)
    Unk_Vec4f m_50[4];               // +0x50 transform rows [V 0xb7653c] (render-3)
    Unk_Vec4f m_90;                  // +0x90 bounding box min [V 0xb76520, 0xb779f4]
    Unk_Vec4f m_a0;                  // +0xa0 bounding box max
    uint32_t m_b0;                   // +0xb0 flags: 1 transform changed, 8 / 0x10 / 0x40 deformer kinds;
                                     // read as u8 / u16 / u32 [V 0xb77d30, 0xb799de]
    uint8_t pad_b4[0x14];
    void*   m_c8;
    void*   m_d0;                    // +0xd0 constant buffer (sub_0b43570 in 0xb7701e)
    struct Unk_NgenMeshArrays* m_d8; // +0xd8 type file-local to mesh.cpp [V 0xb763cc, 0xb77b2e]
    struct Unk_NgenBlendWeights* m_e0;   // +0xe0 blend weights; type file-local to mesh.cpp [V 0xb6eea5]
    struct Unk_NgenMeshE8* m_e8;     // +0xe8 [V 0xb55b8d] ->m_50 > 0 tested
    struct Unk_NgenMeshF0* m_f0;     // +0xf0 type file-local to mesh.cpp [V 0xb76495]
    struct Unk_NgenMeshF8* m_f8;     // +0xf8 type file-local to mesh.cpp [V 0xb76479]
    uint8_t pad_100[0x18];
    void*   m_118;                   // +0x118 0x330-byte block [V 0xb55900]
    uint8_t pad_120[0x20];
};
// Bone buffers of a mesh object (mesh.cpp, render-3) [V 0xb759c0, 0xb764f0, 0xb76380].
struct Unk_NgenMeshE8 {
    Unk_Buffer m_00;      // 'bone-buffer' / 'bone-texture'
    Unk_Buffer m_10;      // 'prev-bone-buffer' / 'prev-bone-texture'
    Unk_Buffer m_20;      // 'prev-delta-buffer' / 'prev-delta-texture'
    void*      m_30;
    uint64_t   m_38;
    void*      m_40;
    void*      m_48;
    int32_t    m_50;      // bone count
    uint32_t   m_54;
    uint32_t   m_58;
    bool       m_5c;
    bool       m_5d;
    uint8_t    pad_5e[2];
};
class Unk_NgenMeshSecondary {
public:
    virtual ~Unk_NgenMeshSecondary();
    virtual void vf_10();
};
class Unk_NgenMesh : public Unk_NgenMeshPrimary, public Unk_NgenMeshSecondary {
public:
    virtual ~Unk_NgenMesh();
    virtual void vf_10();
    uint8_t           pad_148[8];
    int32_t           m_150;     // +0x150 sub-mesh count [V 0xb76615]
    uint8_t           pad_154[4];
    struct Unk_NgenSubMesh* m_158;   // +0x158 0x390-byte sub-meshes; type file-local to mesh.cpp [V 0xb76676]
    Unk_ConstBuffer40 m_160;
    Unk_ConstBuffer40 m_1a0;
    uint8_t           pad_1e0[0x10];
};
struct Unk_Vec16 { uint64_t m_00; uint64_t m_08; };
struct Unk_NgenMeshBlock330 { uint8_t pad_000[0x2a0]; Unk_Vec16 m_2a0[9]; };   // copy of g_1a79d60
extern Unk_NgenMeshBlock330 g_1a79d60;
struct Unk_GeoInstParam { int32_t m_00; uint8_t pad_04[0xc]; Unk_Vec16 m_10; };   // 0x20 [V 0xb558d0]
struct Unk_GeoInstRec {              // [V 0xb557b8, 0xb55882]
    uint8_t           pad_00[0x10];
    int32_t           m_10;          // geometry index, < 0 none
    uint8_t           pad_14[0x14];
    uint32_t          m_28;          // parameter count
    uint8_t           pad_2c[0x24];
    Unk_GeoInstParam* m_50;
};
struct Unk_GeoInstSource {           // [V 0xb556f7]
    uint8_t          pad_00[0x20];
    void**           m_20;           // geometries
    int32_t          m_28;           // record count
    uint8_t          pad_2c[4];
    Unk_GeoInstRec** m_30;
};
struct Unk_GeoMeshInstGroup {        // [V 0xb556c0, 0xb556d0]
    void*          m_00;
    int32_t        m_08;             // m_numMeshInstances [N]
    uint8_t        pad_0c[4];
    Unk_NgenMesh** m_10;
};
// Page table of mesh pointers (corelib/containers/page-table.h, inlined): 16 pages of 0x800.
struct Unk_NgenMeshPageTable {       // [V 0xb55c03..0xb55c97]
    uint32_t       m_allocCtx;
    uint8_t        pad_04[4];
    uint64_t       m_count;
    int32_t        m_pageCount[16];
    Unk_NgenMesh** m_pages[16];
};
struct Unk_GeoKeyedPtr { uint8_t pad_00[8]; void* m_08; };   // a4 of 0xb556d0 / a5 of 0xb559f0 [V]

void sub_0b54a50(Unk_GeoMaterialGroup* g);
void sub_0b54af0(Unk_GeoMaterialGroup* g, void* unused, bool flag, Unk_GeoMatSource* src, const char* pkgName,
                 bool jobFlag, Unk_GeoBuildArgs* args);
void sub_0b54e70(Unk_GeoMaterialGroup* g);
void sub_0b54ec0(Unk_GeoMaterialGroup* g);
void sub_0b55140(Unk_GeoMeshGroup* g);
void sub_0b55150(Unk_GeoMeshGroup* g, void* a1, Unk_GeoMeshSource* src, const char* name,
                 Unk_GeoMaterialGroup* mats, void* a5);
void sub_0b55660(Unk_GeoMeshGroup* g);
void sub_0b556c0(Unk_GeoMeshInstGroup* g);
void sub_0b556d0(Unk_GeoMeshInstGroup* g, void* pDevice, Unk_GeoInstSource* src, const char* name,
                 Unk_GeoKeyedPtr* a4, void* a5, void* a6);
void sub_0b55940(Unk_GeoMeshInstGroup* g, int32_t count);
Unk_NgenMesh* sub_0b559f0(Unk_GeoMeshInstGroup* g, void* pDevice, void* pGeo, Unk_GeoInstRec* rec,
                          Unk_GeoInstSource* src, Unk_GeoKeyedPtr* a5, void* a6);
void sub_0b55a80(Unk_GeoMeshInstGroup* g, uint32_t start, uint32_t end);
void UpdateRootTransform(Unk_GeoMeshInstGroup* g, const void* xform, uint32_t start, uint32_t end);   // 0xb55ad0 [N]
void sub_0b55b60(Unk_GeoMeshInstGroup* g, uint32_t start, uint32_t end);
void sub_0b55bc0(Unk_GeoMeshInstGroup* g, Unk_NgenMeshPageTable* table, void* a2, void* a3);
void sub_0b55cd0(Unk_GeoMeshInstGroup* g, void* a1, void* a2, void* a3, void* a4, void* a5, int32_t a6,
                 int32_t a7, void* a8, void* a9);
void sub_0b55d60(Unk_GeoMeshInstGroup* g);

// Callees of geo-group.cpp in other TUs.  Roles [I]; argument widths from the call sites.
// FindTextureById (0xb016f0): texture-mgr-base.cpp section above.
// const-buffer-mgr.cpp (TU 1328): 0x18-byte object, constructor 0xb65820 (clears it) [V].
struct Unk_NgenCbSet { Unk_NgenCbSet(); uint64_t m_00[3]; };
void sub_0b65840(Unk_NgenCbSet* p);
void sub_0b65a10(Unk_NgenCbSet* p);
void sub_0b65a70(void* pMgr, Unk_NgenCbSet* p);   // pMgr = &g_1a75690
struct Unk_1a75690;               // defined in const-buffer-mgr.cpp (TU 1328)
extern Unk_1a75690 g_1a75690;
// material.cpp (TU 1329)
void sub_0b68fb0(Unk_NgenMatInst* p, bool a, bool flag, Unk_GeoMatSrc* rec, Unk_GeoMatSource* src,
                 Unk_GeoBuildArgs* args);
void sub_0b6b770(Unk_NgenMaterial* m, void* pDevice, int32_t a, Unk_NgenMatInst* inst, bool flag,
                 Unk_GeoBuildArgs* args, Unk_GeoMatSrc* rec);
void sub_0b69220(Unk_NgenMatInst* p, bool flag);
void sub_0b6c070(Unk_NgenMaterial* m, Unk_NgenCbSet* cb);
void sub_0b6bfb0(Unk_NgenMaterial* m);
void sub_0b6bdf0(Unk_NgenMaterial* m);
// mesh.cpp
void sub_0b6fe30(Unk_NgenMesh270* mesh, void* a1, Unk_GeoMeshSrcRec* rec, Unk_NgenMaterial* mat,
                 Unk_NgenStringTable* table, void* a5, int32_t flag, int64_t offset);
void sub_0b71230(Unk_NgenMesh270* mesh);
void sub_0b76570(Unk_NgenMesh* mesh, void* pDevice, const char* name, void* pGeo, Unk_GeoInstRec* rec,
                 Unk_GeoInstSource* src, void* a6, void* a7, void* a8, void* a9, int32_t a10, int32_t a11,
                 int32_t a12);
void sub_0b76f10(Unk_NgenMesh* mesh);
void sub_0b776c0(Unk_NgenMesh* mesh, void* a2, void* a3);
void sub_0b77b80(Unk_NgenMesh* mesh);
void sub_0b77c40(Unk_NgenMesh* mesh, const void* xform);
void sub_0b77d60(Unk_NgenMesh* mesh);
void sub_0b79a20(Unk_NgenMesh* mesh, void* a1, void* a2, void* a3, void* a4, void* a5, int32_t a6, int32_t a7,
                 void* a8, void* a9);

// ===========================================================================
// ngen/geometry-desc.cpp (TU 1326; o55-rnd-8): the geometry description (binary version 16
// layout, after PrepareBinary).  Unk_GeoMatSource / Unk_GeoMeshSource / Unk_GeoInstSource
// above are partial views of this same object as geo-group.cpp reads it (same offsets).
// Names [N]: textureMapIndex, PrepareBinary, ResolveReferences (assert text).
// ===========================================================================
struct Unk_GeoNameRef {              // 16 bytes: a name and the index it resolves to [V 0xb60706]
    const char* m_00;
    int32_t     m_08;
    uint8_t     pad_0c[4];
};
struct Unk_GeoBoxPoint { float m[4]; };   // bounds corner, written from (+-1e6, 1) constants [V]
struct Unk_GeoDescMesh {             // section A, 0x88 bytes [V 0xb5fc70, 0xb6055f]
    uint8_t     pad_00[8];
    const char* m_08;                // name
    uint8_t     pad_10[0xc];
    int32_t     m_1c;                // vertex count [V 0xb6d646, 0xb6fe7b] (render-3)
    uint8_t     pad_20[4];
    int32_t     m_24;                // vertex stream count [V 0xb6d5e4] (render-3)
    uint8_t     pad_28[8];
    const Unk_VertexStreamDesc* m_30;   // vertex streams, 0x18 bytes each [V 0xb6d5ed, 0xb6ffa1] (render-3)
    uint8_t     pad_38[0x10];
    const char* m_48;                // material instance name
    int32_t     m_50;                // -> index into section E
    uint8_t     pad_54[0xc];
    const uint32_t* m_60;            // word 1 read by 0xb6d9b0 (render-3)
    uint8_t     pad_68[0x18];
    const struct Unk_GeoMeshSkinRef* m_80;   // [V 0xb6f446, 0xb7004b] (render-3)
};
struct Unk_GeoDescGeom {             // section B (version 16), 0x78 bytes [V 0xb60dc0]
    int32_t         m_00;            // 3
    uint32_t        m_04;            // reference count
    uint32_t        m_08;
    uint8_t         pad_0c[4];
    const char*     m_10;            // name
    Unk_GeoNameRef* m_18;            // references -> section A index
    uint64_t        m_20[2];
    uint32_t        m_30;
    uint32_t        m_34;
    uint64_t        m_38;
    uint32_t        m_40;
    uint8_t         pad_44[4];
    uint64_t        m_48;
    uint64_t        m_50[4];         // cleared by the version-16 conversion
    uint64_t        m_70;
};
struct Unk_GeoDescInstSub {          // 0x50 bytes [V 0xb60d70]
    Unk_GeoNameRef  m_00;            // -> section A index
    uint32_t        m_10;
    uint8_t         pad_14[4];
    uint64_t        m_18;
    uint64_t        m_20;
    uint8_t         m_28;
    uint8_t         m_29;
    uint8_t         pad_2a[2];
    uint32_t        m_2c;
    Unk_GeoBoxPoint m_30;            // (1e6, 1e6, 1e6, 1)
    Unk_GeoBoxPoint m_40;            // (-1e6, -1e6, -1e6, 1)
};
struct Unk_GeoDescInst {             // section C (version 14+), 0xc0 bytes [V 0xb60cc0]
    int32_t             m_00;        // 3
    uint32_t            m_04;
    Unk_GeoNameRef      m_08;        // -> section B index
    uint32_t            m_18;
    uint16_t            m_1c;
    uint8_t             m_1e;
    uint8_t             pad_1f;
    uint32_t            m_20;        // sub-entry count
    uint16_t            m_24;
    uint16_t            m_26;
    uint32_t            m_28;        // cleared (parameter count, see Unk_GeoInstRec)
    uint8_t             pad_2c[4];
    Unk_GeoDescInstSub* m_30;
    uint64_t            m_38[3];
    uint64_t            m_50;        // cleared (parameter array)
    uint8_t             pad_58[8];
    Unk_GeoBoxPoint     m_60;
    Unk_GeoBoxPoint     m_70;
    uint64_t            m_80[8];
};
struct Unk_GeoDescTexture { const char* m_00; uint8_t pad_08[0x20]; };   // section D, 0x28 bytes
struct Unk_GeoDescTexSlot {          // 0x28 bytes [V 0xb609a6]
    uint8_t     pad_00[0x10];
    const char* m_10;                // texture name
    int32_t     m_18;                // textureMapIndex [N] -> section D index
    uint8_t     pad_1c[0xc];
};
struct Unk_GeoDescMatInst {          // section E, 0x48 bytes [V 0xb60951]
    const char*         m_00;        // name
    uint8_t             pad_08[0x20];
    Unk_GeoDescTexSlot* m_28;
    uint8_t             pad_30[8];
    uint32_t            m_38;        // slot count
    uint8_t             pad_3c[0xc];
};
struct Unk_GeometryDesc {            // 0x68 bytes; the constructor clears +0x04.. [V 0xb60442]
    Unk_GeometryDesc()
        : m_04(0), m_08(0), m_10(NULL), m_18(0), m_20(NULL), m_28(0), m_30(NULL), m_38(0), m_40(NULL),
          m_48(0), m_50(NULL), m_58(0), m_60(NULL) {}
    int32_t              m_00;       // binary version (12..16)
    uint32_t             m_04;
    int32_t              m_08;
    uint8_t              pad_0c[4];
    Unk_GeoDescMesh*     m_10;
    int32_t              m_18;
    uint8_t              pad_1c[4];
    Unk_GeoDescGeom**    m_20;
    int32_t              m_28;
    uint8_t              pad_2c[4];
    Unk_GeoDescInst**    m_30;
    int32_t              m_38;
    uint8_t              pad_3c[4];
    Unk_GeoDescTexture*  m_40;
    int32_t              m_48;
    uint8_t              pad_4c[4];
    Unk_GeoDescMatInst*  m_50;
    int32_t              m_58;       // added in version 13 (cleared by the upgrade)
    uint8_t              pad_5c[4];
    void*                m_60;
};
// INFERRED: inline string equality inlined into geo-group.cpp and geometry-desc.cpp (original
// helper and header unknown).  The compiled loop stops at the first mismatch or terminator and
// returns the last comparison [V 0xb5fdd0, 0xb55700].
inline bool Unk_NgenStrEq(const char* a, const char* b)
{
    for (;; a++, b++) {
        bool eq = (*a == *b);
        if (*a == 0 || *b == 0 || !eq)
            return eq;
    }
}
// Sorted (string id -> index) table filled from one section, searched by lower bound [V 0xb5fbe0].
struct Unk_GeoIdMapEntry {
    Unk_GeoIdMapEntry() : m_04(0) {}
    uint32_t m_00;                   // StringToStringId(name, true)
    int32_t  m_04;                   // section index
};
struct Unk_GeoIdMap {
    Unk_GeoIdMapEntry* m_00;
    uint64_t           m_08;         // capacity
    uint64_t           m_10;         // count
};

void              sub_0b5fbe0(const Unk_GeometryDesc* d, Unk_GeoIdMap* map);   // section A names
int32_t           sub_0b5fd20(const Unk_GeometryDesc* d, const char* name, const Unk_GeoIdMap* map);
int32_t           sub_0b5fdb0(const Unk_GeometryDesc* d, const char* name);   // section A index or -1
void              sub_0b5fe50(const Unk_GeometryDesc* d, Unk_GeoIdMap* map);   // section B names
int32_t           sub_0b5ff80(const Unk_GeometryDesc* d, const char* name, const Unk_GeoIdMap* map);
int32_t           sub_0b60010(const Unk_GeometryDesc* d, const char* name);   // section B index or -1
void              sub_0b600a0(const Unk_GeometryDesc* d, Unk_GeoIdMap* map);   // section E names
int32_t           sub_0b601d0(const Unk_GeometryDesc* d, const char* name, const Unk_GeoIdMap* map);
void              sub_0b60260(const Unk_GeometryDesc* d, Unk_GeoIdMap* map);   // section D names
int32_t           sub_0b60390(const Unk_GeometryDesc* d, const char* name, const Unk_GeoIdMap* map);
Unk_GeometryDesc* sub_0b60420(const char* path);
void              ResolveReferences(Unk_GeometryDesc* d);   // 0xb604e0 [N]
int32_t           sub_0b60b00(const Unk_GeometryDesc* d, const char* name);   // section B index or -1
Unk_GeoDescGeom*  sub_0b60b90(const Unk_GeometryDesc* d, const char* name);   // section B entry or NULL
void              PrepareBinary(Unk_GeometryDesc** ppDesc);   // 0xb615b0 [N]
// json-mesh.cpp (TU 1442).  UNRESOLVED: the first argument is an uninitialised 16-byte local of
// the caller [V 0xb6043b].
bool ParseGeometry(void* pCtx, const char* path, Unk_GeometryDesc* desc);   // 0xc29750 [N]

// ---- render/interface/bg-geometry.cpp (TU 1296; appended by o55-rnd-7) ----
// Background geometry of a level: material, mesh and mesh-instance groups built by the
// CreateBackgroundJob job [N job name], plus per-geometry collections (0xe8 bytes each,
// mesh-gpu-inst.cpp code).  Class name placeholder; offsets [V] from TU 1296.
struct Unk_BgCollection { uint8_t m_data[0xe8]; };   // [V stride 0xb03eb2]; layout in CreateCollections
struct Unk_BgGeometry {
    Unk_GeometryDesc*      m_00;   // +0x00 [V 0xb030ed] geometry description (PrepareBinary(&m_00) 0xb03225)
    Unk_GeoMeshGroup*      m_08;   // +0x08 [V 0xb03201] new 0x10
    Unk_GeoMeshInstGroup*  m_10;   // +0x10 [V 0xb031ec] new 0x18
    Unk_GeoMaterialGroup*  m_18;   // +0x18 [V 0xb0321e] new 0x28
    Unk_GeoBuildArgs*      m_20;   // +0x20 [V 0xb030f0]
    int32_t                m_28;   // +0x28 [V] instances with a visible part (m_e8->m_50 > 0) [I]
    int32_t                m_2c;   // +0x2c [V] of those, flag 0x10 at mesh +0xb0
    int32_t                m_30;   // +0x30 [V] of those, flag 0x08 at mesh +0xb0
    int32_t                m_34;   // +0x34 [V] of those, mesh +0xd8 set
    const char*            m_38;   // +0x38 [V] name
    bool                   m_40;   // +0x40 [V] package +0x148
    uint8_t                pad_41[3];
    uint32_t               m_44;   // +0x44 [V] id, also stored at each instance +0xb8 [I]
    int32_t                m_48;   // +0x48 [V] collection count
    uint8_t                pad_4c[4];
    Unk_BgCollection*      m_50;   // +0x50 [V] operator new[] of m_48 * 0xe8
    uint8_t*               m_58;   // +0x58 [V] level package (+0x148 byte, +0x28 -> +0x465 bit 0)
    struct Unk_JobHandle*  m_60;   // +0x60 [V] CreateBackgroundJob counter
};
void CreateBackgroundJob(uint64_t pGeometry);   // 0xb030c0 [N job name]
void sub_0b031a0(Unk_BgGeometry* self);         // 0xb031a0 job body
void sub_0b033b0(Unk_BgGeometry* self);         // 0xb033b0 CreateCollections [N] (not reconstructed)
extern uint8_t g_1820738;                       // [V 0xb0317e] when set, wait for the job at once [I]
// mesh-gpu-inst.cpp (TU 1319), geometry-desc.cpp (TU 1326), material-table.cpp (TU 1294),
// post-lut.cpp (TU 1306): callees of TU 1296, not reconstructed.  Roles [I].
void  sub_0b54100(Unk_BgCollection* c);         // per-collection cleanup
void  sub_0b533c0(Unk_BgCollection* c);
void  sub_0b534b0(Unk_BgCollection* c, void* a1, void* a2, void* a3, void* a4, void* a5, int32_t a6,
                  int32_t a7, void* a8, void* p, void* a9);
void  sub_0afe130(Unk_GeoBuildArgs* pArgs, Unk_GeoMaterialGroup* mats, uint32_t a);
// sub_0b20310 and g_1961b70 (Unk_LutTableMgr): post-lut.cpp section above.

// render-camera.cpp (TU 1240) 0xaa82a0: &g_179daa0[index] (0x290-byte render cameras, read as
// Unk_RenderCamera by dynamic-light-game-interface.cpp).  Return type kept void* to match the
// local declarations in nd-game-object.cpp / nd-interactable.cpp (appended by o55-ndfx-3).
void* sub_0aa82a0(uint32_t index);

// render-camera.cpp (TU 1240) 0xaad640, not reconstructed: projects the world point *pPos with the
// camera's matrix (+0xc0..+0xf0) to screen pixels (*pX, *pY; g_179f820 +0x08 / +0x0c); returns
// false without writing them when the projected z is negative [V] (appended by o55-gint-3).
struct Unk_Vec4;
bool sub_0aad640(const void* pCam, float* pX, float* pY, const Unk_Vec4* pPos);
// ---- ndgi/ndgi-orbis.cpp (TU 1311, render-1) ----
uint32_t    GetFormat(uint32_t format);             // 0xb282a0 [N] Gnm DataFormat of an ndgi format
uint32_t    GetBitSize(uint32_t format);            // 0xb28300 [N assert function 'GetBitSize']
const char* GetFormatString(uint32_t format);       // 0xb28610 [N]
uint32_t    sub_0b28360(int32_t blend);   // ndgi blend multiplier -> Gnm
uint32_t    sub_0b28370(int32_t gnm);     // Gnm blend multiplier -> ndgi
uint32_t    sub_0b28380(int32_t func);    // ndgi blend function -> Gnm
uint32_t    sub_0b28390(int32_t gnm);     // Gnm blend function -> ndgi
uint32_t    sub_0b283a0(uint32_t value);  // identity
uint32_t    sub_0b283b0(uint32_t value);  // identity
uint32_t    sub_0b283c0(int32_t func);    // compare function -> Gnm
uint32_t    sub_0b283d0(int32_t mode);    // address mode -> Gnm
bool        sub_0b283e0(uint32_t filter, uint32_t* pA, uint32_t* pB, uint32_t* pC, bool* pCompare);
uint32_t    sub_0b28510(uint32_t value);  // value < 4 ? value : 0
uint32_t    sub_0b28540(int32_t index);   // table 0x11773b0, 6 entries, else 0
// 64-byte record, 32 of them [V 0xb28560]; the initialiser 0xb2d720 points the three members
// at consecutive 8-byte slots of one 0x300-byte allocation.  Role UNRESOLVED.
struct Unk_1972cd0
{
    uint8_t  pad_00[0x18];
    uint8_t* m_18;
    uint8_t* m_20;
    uint8_t* m_28;
    uint8_t  pad_30[0x10];
};
extern Unk_1972cd0 g_1972cd0[32];
Unk_1972cd0* sub_0b28560(uint32_t index);   // &g_1972cd0[index & 31]
bool        sub_0b28670(void);            // sub_0e091d0() == 1
bool        IsGpuDebuggerPrxLoaded(void); // 0xb28690 [N]
void        sub_0b28d20(uint32_t value);  // set the counter g_19734d4
uint32_t    sub_0b28d30(void);            // post-increment it
void        sub_0b28d40(void* p);         // constructors of three objects (layouts UNRESOLVED)
void        sub_0b28d60(void* p);
void        sub_0b29030(void* p);
bool        sub_0b2a220(void** ppOut);    // default blend state
uint32_t    sub_0b2a380(void** ppBlend);
uint32_t    sub_0b2a390(void** ppBlend);
uint32_t    sub_0b2a3b0(void** ppBlend);
uint32_t    sub_0b2a3d0(void** ppBlend);
uint32_t    sub_0b2a3f0(void** ppBlend);  // write mask
bool        sub_0b2a640(void** ppOut, Unk_GfxDevice* pDevice, const void* pElements, uint32_t count);   // input layout
uint32_t    sub_0b2a750(void** ppLayout); // element count
void*       sub_0b2aa80(void** ppShader); // vertex shader +0x18
bool        sub_0b2aa90(void** ppShader);
bool        sub_0b2aab0(void** ppShader);
uint8_t     sub_0b2ab00(void** ppShader);
void*       sub_0b2af80(void** ppShader); // pixel shader +0x0d
bool        sub_0b2af90(void** ppShader);
bool        sub_0b2afb0(void** ppShader);
uint8_t     sub_0b2b000(void** ppShader);
void        sub_0b27450(void);            // static initialiser of the format table
// ndgi-orbis-device.cpp (TU 1313), not reconstructed: the ndgi object pool g_1961d20 and its
// typed allocators (names from the DB, [N]) and frees [V call sites in ndgi-orbis.cpp].
// Only the members ndgi-orbis.cpp reads: a table of 16-byte entries and its count [V 0xb2de20].
struct Unk_NdgiObjectPool
{
    uint8_t  pad_000[0x1a0];
    uint8_t* m_1a0;      // +0x1a0 first 16-byte entry
    uint8_t  pad_1a8[0x20];
    uint64_t m_1c8;      // +0x1c8 entry count
};
extern Unk_NdgiObjectPool g_1961d20;
void* AllocateBlendState(void* pPool, uint32_t count);          // 0xb37260
void  sub_0b374a0(void* pPool, void* p);                         // free blend state
void* AllocateDepthStencilState(void* pPool, uint32_t count);   // 0xb37630
void  sub_0b37870(void* pPool, void* p);
void* AllocateRasterizerState(void* pPool, uint32_t count);     // 0xb37a00
void  sub_0b37c40(void* pPool, void* p);
void* AllocateInputLayout(void* pPool, uint32_t count);         // 0xb36e90
void  sub_0b370d0(void* pPool, void* p);
void* AllocateSamplerState(void* pPool, uint32_t count);        // 0xb37dd0
void  sub_0b38010(void* pPool, void* p);
void  sub_0b383b0(void* pPool, void* pGnmShader, uint32_t count);
void  sub_0b38220(void* pPool, void* pVertexShader, uint32_t count);
void  sub_0b382f0(void* pPool, void* pPixelShader, uint32_t count);

// ---- ndgi/ndgi-orbis.cpp (TU 1311, render-1) batch 2 ----
// The command buffer pair handed out by ndgi-orbis-device.cpp (TU 1313) [V 0xb2b9d1: 0x40 bytes,
// kNumCommandBuffers = 2 from the inline GetCommandBuffer of ndgi/ndgi.h].
struct Unk_NdgiCommandBuffer
{
    char*    m_dcbBegin;   // +0x00
    char*    m_dcbCur;     // +0x08
    char*    m_dcbEnd;     // +0x10
    char*    m_ccbBegin;   // +0x18
    char*    m_ccbCur;     // +0x20
    char*    m_ccbEnd;     // +0x28
    uint32_t m_dcbMax;     // +0x30 high-water mark in bytes
    uint32_t m_ccbMax;     // +0x34
    bool     m_bInUse;     // +0x38 [N 'cmdBuf.m_bInUse == false']
    uint8_t  pad_39[7];
};
Unk_NdgiCommandBuffer* sub_0b3a8e0(void);                     // TU 1313
void*  sub_0b3a800(int32_t index);                           // TU 1313
void*  sub_0b3a810(int32_t id);                              // TU 1313
void   sub_0b32d60(Unk_GfxContext* pCtx, void* pLabel, uint64_t value);   // TU 1312 [V 0xb32d60]
void*  sub_0b384d0(void* pPool, uint32_t count);              // TU 1313: compute shader object
void   sub_0b38550(void* pPool, void* p, uint32_t count);
void*  sub_0b38400(void* pPool, uint32_t count);              // geometry shader object
void   sub_0b38480(void* pPool, void* p, uint32_t count);
void*  AllocateOrbisMemoryBuffer(void* pPool, uint32_t size, uint32_t align, uint32_t count);   // 0xb38340 [N]
void*  sub_0b387b0(void* pPool, uint32_t count);
void   sub_0b38820(void* pPool, void* p, uint32_t count);
void   sub_0b38950(void* pPool, void* p, uint32_t count);
void   sub_0b389a0(void* pPool, void* p, uint32_t count);
void   sub_0b39880(void* pPool, void* p);
// TU 1311, not reconstructed.
void   sub_0b29070(void* p);
void   sub_0b2c6d0(void** ppCompute, uint64_t dst, uint64_t src, uint32_t dwords, bool b);   // [I] call sites
extern uint8_t g_1973690[];
// Per-object side table indexed through g_1961d20's entries [V 0xb2de20].
struct Unk_1973990
{
    uint32_t* m_data;      // +0x00
    uint8_t   pad_08[8];
    int16_t   m_10[0x20001];   // +0x10 slot per entry, [0] for objects outside the pool;
                               // 0x40002 bytes set to 0xff by the static initialiser [V 0xb2e4b1]
};
extern Unk_1973990 g_1973990;
struct Unk_1a392d0         // [V 0xb2d826]; owner and layout UNRESOLVED
{
    uint8_t          pad_00000[0x18000];
    volatile int32_t m_18000;
    uint8_t          pad_18004[0xc];
    uint32_t         m_18010;
};
extern Unk_1a392d0 g_1a392d0;
// TU 1311 functions with callers elsewhere.
bool   sub_0b2b050(void** ppOut, Unk_GfxDevice* pDevice, const Unk_AllocContext* pAllocCtx, const void* pData);   // geometry shader
bool   sub_0b2b3d0(void** ppOut, Unk_GfxDevice* pDevice, const Unk_AllocContext* pAllocCtx, const void* pData,
                   uint64_t a, const char* name);                                                             // compute shader
bool   CommandContextFullCallback(void* a, void* b, uint32_t c, void* pUserData);     // 0xb2b6d0 [N]
void   sub_0b2b930(Unk_GfxContext* pCtx, uint32_t iCommandBuffer);   // Begin [N assert function]
void   sub_0b2ba90(Unk_GfxContext* pCtx, uint32_t iCommandBuffer);   // End [N assert function]
void   SetCsShader(void** ppCompute, void** ppShader);              // 0xb2bef0 [N]
void   SetCsSrt(void** ppCompute, const void* pData, uint32_t size);  // 0xb2c390 [N]
void   sub_0b2c120(void** ppCompute, uint32_t start, uint32_t count, const void* const* ppDescs);
void   sub_0b2c1f0(void** ppCompute, uint32_t start, uint32_t count, const void* const* ppDescs);
void   sub_0b2c2c0(void** ppCompute, uint32_t start, uint32_t count, const void* const* ppDescs);
void   sub_0b2c400(void** ppCompute, uint32_t x, uint32_t y, uint32_t z, uint32_t** ppLabel);   // dispatch
void   sub_0b2c540(void** ppCompute, uint32_t x, uint32_t y, uint32_t z, uint32_t* pLabel);
void   sub_0b2c5f0(void** ppCompute, void* pLabel);
void   sub_0b2c610(void** ppCompute, void* pLabel, uint32_t value);
void   Map(void** ppQueue, uint32_t pipe, uint32_t queue, uint32_t mode);       // 0xb2d350 [N]
void   Submit(void** ppQueue, void** ppCompute);                               // 0xb2d4f0 [N]
void   sub_0b2dba0(void** pp);
void   sub_0b2dbc0(void** pp);
void   sub_0b2dc50(void** pp, void* p);
void   sub_0b2dc70(void** pp, void* p);
void   sub_0b2dd70(void* p, const char* name);
void   sub_0b2dde0(void** pp);

// ---- ndgi/ndgi-orbis-device-context.cpp (TU 1312, render-1) batch 2 ----
void     sub_0b32e20(Unk_GfxContext* pCtx, uint32_t a, uint32_t b);   // tail of the indirect draw [I]
void*    sub_0b3aa50(int32_t index);                                  // TU 1313 [I]
void     sub_0b2ff30(Unk_GfxContext* pCtx, void* hA, void* hB);       // GPU copy, texture to texture [I]
void     sub_0b30010(void* pCmd, const uint32_t* pBuffer, uint32_t offset, const int32_t* p);
void     sub_0b30230(Unk_GfxContext* pCtx, uint32_t a, uint32_t b, uint32_t c);
void     sub_0b302f0(Unk_GfxContext* pCtx, uint32_t a, uint32_t b);   // draw [I]
void*    AllocJobSignalEntry(void* pPool, void* a, uint32_t b);       // 0xb29cd0 (TU 1311) [I]
void     sub_0b2ea40(Unk_GfxContext* pCtx, void* a, void* b, uint32_t width, uint32_t rows, bool c);  // [I]
// Destination of a GPU read-back (0xb307d0); also the argument of RunUserReadBackCallback, whose
// first word is the function it calls.
struct Unk_NdgiReadBackDst
{
    void   (*m_fn)(Unk_NdgiReadBackDst*);   // +0x00 [I] from RunUserReadBackCallback
    void*    m_08;                          // +0x08 memcpy destination [V 0xb30765]
    uint32_t m_10;                          // +0x10 byte count [V 0xb30769]
};
void     sub_0b307d0(Unk_GfxContext* pCtx, void* pBuffer, Unk_NdgiReadBackDst* pDst);   // queue a read-back
void     MemSetCompute(Unk_GfxContext* pCtx, uint64_t addr, const void* pPattern, uint32_t count);  // 0xb2ecd0 [I]
void     sub_0b2ee70(Unk_GfxContext* pCtx, void* pDst, void* p, uint32_t count);   // [I]
uint32_t sub_0b43d90(const uint64_t* pView);   // buffer size [I]
void     BeginQuery(Unk_GfxContext* pCtx, void* hQuery);   // 0xb32950
void     EndQuery(Unk_GfxContext* pCtx, void* hQuery);     // 0xb329d0
bool     sub_0b2b040(void** ppShader);   // 0xb2b040 (TU 1311)
void*    sub_0b3a700(void);              // TU 1313 [I] result handed to sub_0dd5fb0
void*    sub_0b3a7e0(void);              // TU 1313 [I]
void*    sub_0b3a7f0(void);              // TU 1313 [I]
// ndgi-orbis.cpp (TU 1311) wrappers, render-1 batch 4, and their TU 1313 targets.
void     sub_0b2c630(void** ppCompute, const char* name);   // push debug marker
void     sub_0b2c640(void** ppCompute);                     // pop debug marker
void     sub_0b2d1e0(void** ppCompute, void** ppArg);       // thunk to EnqueueContext
void     sub_0b2de00(void);
void     sub_0b2de10(void);
void     sub_0b2ded0(uint32_t* pData, uint64_t count);
void     sub_0b28dd0(void* p, Unk_GfxContext* pCtx);         // Add (assert text) [I]
bool     sub_0b2d600(void* p, uint32_t sizeA, uint32_t sizeB);
void     sub_0b2cfa0(void** ppCompute, uint32_t kind);         // Close (assert text) [I]
struct Unk_JobHandle;
Unk_JobHandle* sub_0c6a5e0(const char* file, uint32_t line, const char* func, int64_t initialValue);   // job-system.cpp
// Kernel event queue (libkernel imports, sdk-known by NID); event records are 0x20 bytes [V 0xb295f9].
typedef void* SceKernelEqueue;
struct SceKernelEvent { uint8_t m_data[0x20]; };
extern "C" {
int32_t  sceKernelWaitEqueue(SceKernelEqueue eq, SceKernelEvent* ev, int32_t num, int32_t* out, uint32_t* timeoutUs);
int32_t  sceKernelGetEventFilter(const SceKernelEvent* ev);
int32_t  sceKernelDeleteEqueue(SceKernelEqueue eq);
uint64_t sceKernelGetEventData(const SceKernelEvent* ev);
void*    sceKernelGetEventUserData(const SceKernelEvent* ev);
uint64_t sceKernelGetEventId(const SceKernelEvent* ev);
int32_t  sceKernelCreateEqueue(SceKernelEqueue* pEq, const char* name);
}
void     sub_0c6a820(Unk_JobHandle* counter, int64_t newValue);   // job-system.cpp: counter changed
int32_t  sub_0e08e70(SceKernelEqueue eq, uint32_t eventId, void* pUserData);   // tail of sceGnmAddEqEvent (Gnm)
void     sub_103af00(void);                                      // kernel-exception-handling-ps4.cpp
int32_t  sub_0e08e80(SceKernelEqueue eq, uint32_t eventId);     // tail of sceGnmDeleteEqEvent (Gnm)
void     sub_0b29690(void* p);                                   // delete the event queues
void     sub_103af10(void);                                      // empty (kernel-exception-handling-ps4.cpp)
bool     sub_0b2a760(void** ppOut, Unk_GfxDevice* pDevice, const Unk_AllocContext* pAllocCtx, const void* pData,
                     uint64_t a, const char* name);   // vertex shader Create (TU 1311)
void*    sub_0b381a0(void* pPool, uint32_t a);       // vertex-shader object (TU 1313)
bool     patchShaderEnableInterpolationAtSample(void** ppOut, Unk_GfxDevice* pDevice, const Unk_AllocContext* pAllocCtx,
                                                const void* pData, uint64_t a, const char* name,
                                                bool bPatchDepth);   // 0xb2ab40 pixel shader Create (TU 1311)
void*    sub_0b38270(void* pPool, uint32_t a);       // pixel-shader object (TU 1313)
void     FinalizeReadBack(void** ppTex, void* pDst, uint32_t bufferSize);   // 0xb40620 [N] (TU 1313)
struct Unk_NdgiDevicePools;
void     sub_0b34710(Unk_NdgiDevicePools* pPools);   // Unk_NdgiDevicePools constructor (TU 1313), called
                                                     // from TU 1311's static initialiser
void     sub_0a854b0(void* p, uint32_t a, const char* name);   // TU 1227: p+8 = name,
                                                     // p+0 = sub_0a82870(sub_0a81b60(), a)
void     ProcessGpuEvent(void* pArg, SceKernelEvent* pEvent);   // 0xb29920 (TU 1311) [N]
void*    sub_0b29420(void* pArg);                                // GPU event thread entry
struct Unk_Mutex;
struct Unk_ConditionVariable;
extern Unk_Mutex             g_1a391b0;   // [V 0xb29606] taken around the broadcast
extern Unk_ConditionVariable g_1a391d0;   // [V 0xb2961a] broadcast after each event batch
void     sub_0b3d630(void** ppCompute, void** ppArg);       // EnqueueContext (assert text) [I]
struct Unk_NdgiDevicePools;
void     sub_0b3a530(Unk_NdgiDevicePools* pPools);
void     sub_0b3a590(Unk_NdgiDevicePools* pPools);
void     sub_0b301b0(Unk_GfxContext* pCtx, uint16_t a, uint32_t b, uint16_t c, uint32_t d);
void     sub_0b32af0(Unk_GfxContext* pCtx, void* p);
void     sub_0b32b50(Unk_GfxContext* pCtx, uint32_t a);
void     sub_0b32de0(Unk_GfxContext* pCtx);
// 0xb2f1b0: one "prepared-vertex-stream" buffer per element of a vertex layout ({u32 count; elements
// of 0x28 bytes at +8}), stored at ppOut[element +0x0c].  Arguments 3 and 6 are not read.
void     PrepareVertexStreams(void** ppOut, const void* hLayout, void* a3, void* const* ppBuf,
                              const uint32_t* pStrides, void* a6, const uint32_t* pOffsets, uint32_t count);

// ---- ngen/material.cpp (TU 1329, render-4) ----
// Shader infos, techniques, draw bindings and the pixel-shader cache of ngen/material.cpp.
// Names [N] come from assert text in material.cpp; everything else is a placeholder by offset.
// Unk_NgenMatInst (0x20, geo-group section above) is: +0x00 Unk_GeoMatSrc*, +0x08 string
// table, +0x10 technique count, +0x18 Unk_NgenTechnique** [V 0xb68e30, 0xb68fb0, 0xb69220].

// Parameter record reached through Unk_NgenMatParamDesc::m_98 (geo-group.cpp reads its first
// word as Unk_NgenStrPair) [V 0xb661f0, 0xb66220, 0xb66290, 0xb68260].
struct Unk_NgenParamDesc
{
    uint16_t    m_00;        // +0x00 string-table index of the name
    uint16_t    m_02;        // +0x02 string-table index
    uint16_t    m_04;        // +0x04 string-table index (semantic [I])
    uint8_t     pad_06[2];
    const void* m_08;        // +0x08 default value: hex text, or raw bytes
    uint8_t     pad_10[8];
    uint32_t    m_18;        // +0x18 default value bytes ('sizeDefaultValue' [N])
};
// Two names of a parameter, built by sub_0b661f0 / sub_0b66220 (16 bytes) [V].
struct Unk_NgenParamName
{
    const char* m_00;        // +0x00 looked up in g_14f11e0
    const char* m_08;        // +0x08 fallback name
};
// Name table searched case-insensitively (0x83 entries of 16 bytes, .data.rel.ro) [V 0xb65fe0].
struct Unk_NgenSemanticEntry
{
    const char* m_pName;
    uint32_t    m_id;
    uint32_t    pad_0c;
};
extern const Unk_NgenSemanticEntry g_14f11e0[0x83];

// Sampler description, 0x3c bytes [V 0xb69520].
struct Unk_NgenSamplerDesc
{
    uint32_t m_00;
    int32_t  m_04;           // -1: no sampler
    uint32_t m_08;           // RequestSamplerState a; 6 or 7 adds the render-option bias (+0x378)
    uint32_t m_0c;
    uint32_t m_10;
    uint32_t m_14;
    uint32_t m_18;
    float    m_1c;
    float    m_20;
    uint32_t m_24;
    float    m_28;
    uint8_t  m_2c[0x10];     // passed by address (border colour [I])
};
struct Unk_NgenTexObj { uint8_t pad_00[0x10]; void* m_10; };   // [V 0xb694e2]
// Texture slot of a shader info (16 bytes) [V 0xb694c0, 0xb68da0].
struct Unk_NgenTexEntry
{
    uint32_t        m_type;  // 1: texture object in m_08
    uint8_t         pad_04[4];
    Unk_NgenTexObj* m_08;
};
// Per-scope constant-buffer view (0x18 bytes) indexed by Unk_CBufferInfo +0x08 [V 0xb69690].
struct Unk_NgenCbView
{
    uint32_t                m_count;
    uint8_t                 pad_04[4];
    const Unk_CBufferEntry* m_pEntries;
    uint8_t                 pad_10[8];
};

// Shader info, 0x90 bytes; constructor 0xb666e0 clears it [V 0xb682f0, 0xb67ce0, 0xb69470].
struct Unk_NgenShaderInfo
{
    Unk_NgenShaderInfo();                          // 0xb666e0

    const void*             m_00;                  // +0x00 shader binary
    uint32_t                m_08;                  // +0x08 binary bytes
    uint32_t                m_0c;                  // +0x0c constant-buffer slots
    uint8_t                 pad_10[4];
    uint32_t                m_14;                  // +0x14 samplers (m_68)
    uint32_t                m_18;                  // +0x18 textures (m_70)
    uint32_t                m_1c;                  // +0x1c texture bindings (m_78)
    uint32_t                m_20;                  // +0x20 sampler bindings (m_80)
    uint8_t                 pad_24[8];
    uint32_t                m_2c;                  // +0x2c first constant-buffer slot
    uint32_t                m_30;                  // +0x30 base of the m_60 slots (source side)
    uint32_t                m_34;                  // +0x34 first sampler slot
    uint32_t                m_38;                  // +0x38 first texture slot
    uint32_t                m_3c;                  // +0x3c constant-buffer infos (m_numConstantBufferInfos [N])
    const Unk_CBufferInfo** m_40;                  // +0x40 m_aConstantBufferInfo [N]
    uint32_t*               m_48;                  // +0x48 slot of each info
    uint32_t                m_50;                  // +0x50
    uint8_t                 pad_54[4];
    const Unk_CBufferInfo** m_58;                  // +0x58 (type 3 entries used)
    uint32_t*               m_60;                  // +0x60
    Unk_NgenSamplerDesc*    m_68;                  // +0x68
    Unk_NgenTexEntry*       m_70;                  // +0x70
    uint32_t*               m_78;                  // +0x78 packed bindings (texIndex 0..7, hwIndex 8..14, type 15..16)
    uint32_t*               m_80;                  // +0x80 packed bindings
    void*                   m_88;                  // +0x88 passed to sub_0b6c4e0
};

// One shader of a technique description (0x38 bytes) [V 0xb683d5].
struct Unk_NgenShaderDesc
{
    uint8_t     pad_00[0x28];
    const void* m_28;        // +0x28 binary, patched after a .blob load
    uint32_t    m_30;        // +0x30 binary bytes
    uint8_t     pad_34[4];
};
// Technique description, 0xd0 bytes [V 0xb68e87, 0xb685fb].
struct Unk_NgenTechniqueDesc
{
    uint16_t           m_00;        // +0x00 string-table index
    uint16_t           m_02;        // +0x02 string-table index
    uint16_t           m_04;        // +0x04 string-table index [V 0xb6826c]
    uint8_t            pad_06[0xa];
    const void*        m_10;        // pTechInfo->m_pAttribs [N] (8-byte records, +4 m_semanticIndex)
    int32_t            m_18;
    bool               m_1c;
    uint8_t            pad_1d[7];
    uint8_t            m_24;
    uint8_t            m_25;
    uint8_t            pad_26[2];
    uint32_t           m_28[4];
    uint32_t           m_38[7];
    bool               m_54;        // passed unconverted as bool [V 0xb6add9]
    bool               m_55;
    uint8_t            pad_56[2];
    uint32_t           m_58;
    uint8_t            pad_5c[4];
    Unk_NgenShaderDesc m_60;        // +0x60 vertex shader
    Unk_NgenShaderDesc m_98;        // +0x98 pixel shader
};
// Effect returned by sub_0afeee0 [V 0xb68e5a].
struct Unk_NgenEffect
{
    Unk_NgenTechniqueDesc* m_00;
    uint32_t               m_08;    // technique count
};

// Technique, 0xa0 bytes (m_ppInfo[iTechnique] [N]) [V 0xb68ecf, 0xb682f0, 0xb687a0].
struct Unk_NgenTechnique
{
    Unk_NgenShaderInfo*          m_00;    // +0x00 vertex shader info
    Unk_NgenShaderInfo*          m_08;    // +0x08 pixel shader info
    uint32_t                     m_10;
    uint8_t                      pad_14[4];
    const void*                  m_18;
    Unk_VsSignature              m_20;    // +0x20 sub_0b2d850 / sub_0b2d880
    void*                        m_28;    // sub_0b43fc0
    uint64_t                     m_30;    // sub_0b43fd0
    uint8_t                      m_38;
    uint8_t                      m_39;
    uint8_t                      pad_3a[2];
    uint32_t                     m_3c[4];
    uint32_t                     m_4c[7];
    bool                         m_68;   // depth-stencil a/b [V 0xb6add9]
    bool                         m_69;
    uint8_t                      pad_6a[2];
    uint32_t                     m_6c;
    uint32_t                     m_70;    // 2 when desc->m_1c, else 0
    bool                         m_74;
    uint8_t                      pad_75[3];
    Unk_FileData                 m_78;    // vertex .blob
    Unk_FileData                 m_88;    // pixel .blob
    const Unk_NgenTechniqueDesc* m_98;
};

// Draw bindings of one shader (AllocateBuffers) [V 0xb69300, 0xb6a090].
struct Unk_NgenBindings
{
    uint32_t            m_00;                  // +0x00 first constant-buffer slot
    uint32_t            m_numConstantBuffers;  // +0x04 [N]
    void**              m_phSamplers;          // +0x08 [N]
    uint32_t            m_10;                  // +0x10 first sampler slot
    uint32_t            m_numSamplers;         // +0x14 [N]
    void**              m_phTextures;          // +0x18 [N]
    uint32_t            m_20;                  // +0x20 first texture slot
    uint32_t            m_numTextures;         // +0x24 [N]
    Unk_NgenShaderInfo* m_28;
    void**              m_30;                  // pixel shader from g_1a75700 (pixel bindings only)
    bool                m_38;                  // sub_0b2af90(&m_30)
    uint8_t             pad_39[3];
    uint32_t            m_3c;                  // sub_0b2b000(&m_30)
};

// Shader cache g_1a75700: side 0 pixel shaders, side 1 vertex shaders, 0x470 bytes each
// [V 0xb69bf0, 0xb69cd0, 0xb6c4e0, 0xb6cc30].  The get functions inline a pool from
// '.\ndlib/render/ngen/shader-pool.h' ('CreateShader', 'clearIndex < kMaxShaders', kMaxShaders
// 0x2000); the two sides use byte-identical copies of Unk_HashTable::Insert (0xb6c840, 0xb6cf90),
// so the original pool is a template instantiated twice.  One struct is used here for both.
struct Unk_NgenShaderCacheEntry
{
    Unk_NgenShaderCacheEntry() : m_08(NULL) {}   // [V 0xb69d00]
    uint32_t m_00;      // key: hash of the shader binary [V 0xb6c7e2]
    uint32_t m_04;      // reference count [V 0xb6c6d0]
    void*    m_08;      // shader; the get functions return &m_08
};
struct Unk_NgenShaderCacheSide
{
    volatile int64_t                m_lock;      // +0x000 cleared with xchg
    uint64_t                        m_08;
    uint64_t                        m_10;        // +0x010
    uint64_t                        m_18;
    uint64_t                        m_20[0x80];  // +0x020 used-slot bitmap of m_468 [V 0xb6c720]
    Unk_HashTable<uint32_t, Unk_NgenShaderCacheEntry*> m_table;   // +0x420 0x2000 nodes, u32 key [V 0xb6c5a0]
    Unk_NgenShaderCacheEntry*       m_468;       // +0x468 new[0x2000]
};
struct Unk_NgenShaderCache
{
    Unk_NgenShaderCacheSide m_sides[2];
};
extern Unk_NgenShaderCache* g_1a75700;

// material.cpp functions used by other TUs or by later batches.
void        sub_0b68d80(const Unk_NgenTechnique* t, void** out);   // 0xb68d80 type-1 texture objects
void        sub_0b69470(Unk_NgenBindings* b, void* pDevice, Unk_NgenShaderInfo* info, void* a3);
void        PrepareConstants(Unk_NgenBindings* b, Unk_GfxContext* pCtx, const Unk_NgenCbView* views,
                             void** out);                                     // 0xb695c0
void        sub_0b69bf0(void);                                                // 0xb69bf0 creates g_1a75700
void*       sub_0b666d0(const Unk_NgenShaderInfo* info, uint32_t index);      // 0xb666d0
// Not reconstructed yet (material.cpp).
bool        sub_0b66700(Unk_NgenShaderInfo* info, const Unk_NgenStringTable* table,
                        Unk_NgenShaderDesc* desc, Unk_GeoMatSrc* rec, Unk_GeoMatSource* src, bool flag,
                        int32_t a6, const char* name);   // 0xb66700 'Initialize' [N]; return unused
void**      sub_0b6c4e0(Unk_NgenShaderCacheSide* cache, void* pDevice, const void* binary, uint32_t size,
                        void* a4, void* a5);             // 0xb6c4e0 pixel shader (side 0)
void        sub_0b6c9c0(Unk_NgenShaderCacheSide* cache, void** shader);   // 0xb6c9c0 release (side 0)
void**      sub_0b6cc30(Unk_NgenShaderCacheSide* cache, void* pDevice, const void* binary, uint32_t size,
                        void* a4, void* a5);             // 0xb6cc30 vertex shader (side 1)
void        sub_0b6d110(Unk_NgenShaderCacheSide* cache, void** shader);   // 0xb6d110 release (side 1)
struct Unk_NgenRuntimeTex;
void        sub_0b6a460(Unk_NgenBindings* b, Unk_GfxContext* pCtx, const Unk_NgenCbView* views,
                        void* const* texA, void* const* texB, Unk_NgenRuntimeTex* const* pRuntime,
                        void* streams);                  // 0xb6a460 vertex 'Apply' [N]
void        sub_0b6a7b0(Unk_NgenBindings* b, Unk_GfxContext* pCtx, const Unk_NgenCbView* views,
                        void* const* texA, void* const* texB, Unk_NgenRuntimeTex* const* pRuntime,
                        void* vertexBuffers, const Unk_NgenTechnique* pTechInfo);   // 0xb6a7b0 'Apply' [N]
// Draw-state overrides (0x38 bytes); default instance g_1a75730, set up by the static initialiser
// 0xb6d380 (not reconstructed: its 32-byte constant is not decoded) [V 0xb6ad50, 0xb6d380].
struct Unk_NgenDrawState
{
    uint8_t  m_00;           // depth-stencil d (tested != 0) (0)
    bool     m_01;           // depth-stencil e (0xff in the initialiser)
    bool     m_02;           // depth-stencil f (0xff in the initialiser)
    uint8_t  m_03;           // sub_0b4b920 argument (0xff)
    uint32_t m_04[8];        // depth-stencil arguments
    uint8_t  m_24;           // rasterizer flags (1, 1, 1, 0)
    uint8_t  m_25;
    uint8_t  m_26;
    uint8_t  m_27;           // override m_28 for the technique's +0x70
    uint32_t m_28;
    bool     m_2c;           // override m_30 for the technique's +0x6c
    uint8_t  pad_2d[3];
    uint32_t m_30;
    uint8_t  m_34;           // override m_35 for the technique's +0x68
    bool     m_35;
    uint8_t  m_36;           // override m_37 for the technique's +0x69
    bool     m_37;
};
extern Unk_NgenDrawState g_1a75730;
// Parameter set reached through Unk_NgenMaterial::m_10 [V 0xb6bdd0, 0xb6be80, 0xb6bea0].
struct Unk_NgenMatParamSet
{
    void*                   m_00;
    uint8_t                 pad_08[0x10];
    void*                   m_18;
    const Unk_CBufferParam* m_20;
    uint8_t                 pad_28[0xc];
    uint32_t                m_34;
};
void sub_0b6bea0(void* pMaterial, void* pCtx, bool onlyDirty);   // 0xb6bea0 (same prototype as particle-draw-env.cpp)
// Runtime texture record (0x20 bytes) reached through sub_0b69730's sixth argument [V 0xb698b8].
struct Unk_NgenRuntimeTex
{
    uint8_t pad_00[8];
    void*   m_08;
    uint8_t pad_10[0x10];
};
// Callees in other TUs.
Unk_NgenEffect* sub_0afeee0(Unk_GeoBuildArgs* args, const char* name);   // 0xafeee0 (material-table.cpp)
void sub_0b31980(Unk_GfxContext* pCtx, void* const* cbs, uint32_t numCbs, void* const* textures,
                 uint32_t numTextures, void* samplers, uint32_t a6);       // 0xb31980 (TU 1312) [I]
void sub_0b31930(Unk_GfxContext* pCtx, void* const* cbs, uint32_t numCbs, void* const* textures,
                 uint32_t numTextures, void* const* a5, uint32_t a6, void* samplers,
                 uint32_t a8);                                            // 0xb31930 (TU 1312) [I]
struct Unk_CBufferRegistry;   // defined in const-buffer-mgr.cpp (TU 1328)
extern Unk_CBufferRegistry g_1a53ad0;
void* sub_0b64580(Unk_CBufferRegistry* registry, const Unk_CBufferInfo* info);   // 0xb64580 (TU 1328); result unused [I]
extern void* g_1a39230;       // fallback texture [I]

// ---- ndgi/ndgi-orbis-device.cpp (TU 1313, render-2) ----
// Base GPU address handed to the Texture2d pool's memory tracker [V 0xb35966]; owner UNRESOLVED.
extern uint64_t g_19b3a50;
extern uint8_t  g_19b3a00[];   // passed to sub_0b398a0 by sub_0b39880 [V 0xb39883]; layout UNRESOLVED
// TU 1313 globals (0x1a38da0..) [V accessors 0xb3a5f0..0xb3a940].
extern void*    g_1a38da0;     // object whose first qword is the pool set (sub_0b3ae10 creates it)
extern void*    g_1a38da8;     // returned by sub_0b3a610
extern uint32_t g_1a38db0;     // video-out handle (sceVideoOutAdjustColor_ argument)
extern void*    g_1a38db8;     // 0xc0 bytes, context 0x2e, created by sub_0b3a700
extern void*    g_1a38dc0;     // 0x16800000 bytes, context 0xf, created by sub_0b3a740
extern void*    g_1a38dc8;     // 0x3a8000 bytes, context 0xf, created by sub_0b3a790
extern uint8_t  g_1a38dd0[0x10];
extern uint8_t  g_1a38de0[0x10];
extern void*    g_1a38df0[2];  // indexed by sub_0b3a800
extern void*    g_1a38e00[2];  // indexed by sub_0b3a810, filled by sub_0b3a820
// Per-worker-thread command buffer pair [N 'cmdBuf0' / 'cmdBuf1', 'threadIndex < ndjob::kMaxWorkerThreads'].
struct Unk_NdgiThreadContext
{
    Unk_NdgiCommandBuffer m_cmdBuf[2];   // +0x00 / +0x40
};
extern Unk_NdgiThreadContext g_1a38e80[6];   // ndjob::kMaxWorkerThreads = 6 [V 0xb3a889]
Unk_NdgiThreadContext* GetThreadContext(uint64_t threadIndex);   // 0xb3a880 [N]
uint64_t sub_0c69540(void);    // corelib/job (job-system.cpp): current worker-thread index
// libSceVideoOut imports (nid-hash names) used by sub_0b3a670.
struct SceVideoOutColorSettings { float gamma[3]; uint32_t reserved; };   // 0x10 bytes [V 0xb3a68a]
int32_t sceVideoOutColorSettingsSetGamma_(SceVideoOutColorSettings* p, float gamma, uint32_t size);
int32_t sceVideoOutAdjustColor_(int32_t handle, const SceVideoOutColorSettings* p, uint32_t size);
extern uint32_t* g_1a39180;   // array indexed by sub_0b3aa50 [V 0xb3aa57]
// Pool set and Buffer element: defined (file-local layouts) in ndgi-orbis-device.cpp.
struct Unk_NdgiDevicePools;
struct Unk_NdgiBufferObj;
Unk_NdgiBufferObj* AddBuffer(Unk_NdgiDevicePools* pPools, const Unk_NdgiBufferObj* pDesc, uint32_t bPooled);   // 0xb36a20 [N]
// More libSceVideoOut imports (nid-hash names) used by TU 1313.
struct SceVideoOutDeviceCapabilityInfo { uint64_t capability; };   // 8 bytes [V 0xb3cc15]; bit 7 of byte 0 read
struct SceVideoOutResolutionStatus     // only the first two fields are read [V 0xb3cd0a]
{
    uint32_t fullWidth;
    uint32_t fullHeight;
    uint8_t  pad_08[0x28];             // INFERRED: size from the 0x30-byte stack slot
};
int32_t sceVideoOutOpen(int32_t userId, int32_t busType, int32_t index, const void* param);
int32_t sceVideoOutSetFlipRate(int32_t handle, int32_t rate);
int32_t sceVideoOutGetDeviceCapabilityInfo_(int32_t handle, SceVideoOutDeviceCapabilityInfo* p, uint32_t size);
int32_t sceVideoOutGetResolutionStatus(int32_t handle, SceVideoOutResolutionStatus* p);
// Callees of TU 1313 in ndgi-orbis.cpp (TU 1311) and corelib thread-ps4.cpp (TU 1518); argument
// registers from abi, roles UNRESOLVED.
void  sub_0b28a30(void* p, uint32_t a);
void  sub_0b28f30(void* p);
void  sub_0b28810(void);
void  sub_0c823c0(void* p);
extern void*   g_1a39198;      // first argument of sub_0b28a30 [V 0xb3d6a4]
extern uint8_t g_19734e0[];    // argument of sub_0b28f30 [V 0xb3d6ba]
extern uint64_t g_1a391f0[4];
// Same prototypes as the definitions in ndgi-orbis-device-context.cpp (TU 1312) and ndgi-orbis.cpp
// (TU 1311); called from TU 1313 (sub_0b437d0 / sub_0b437f0).
void sub_0b305d0(Unk_GfxContext* pCtx, void* pBuffer, uint64_t dst, uint32_t size);
void sub_0b2ce70(void** ppCompute, void* hBuffer, uint64_t src, uint32_t size);  // GPU texture memory counters, decremented on release (+0x00 default, +0x10 flag 0x20, +0x18 flag 0x40) [V 0xb3fd2c]

// ---- gui/nd-hud.cpp (TU 1289, render-8) ----
// HUD base class Unk_NdHud (vtable vt_14f06e0, 17 slots; +0x38 / +0x40 are __cxa_pure_virtual) and
// the base class of its elements Unk_NdHudManagedElement (vt_14f0778, 9 slots; +0x10 / +0x18 pure).  The
// subclasses are in game TUs (their constructors 0x60f630.. call 0xaf3bd0).  Class names are
// placeholders; ReadConfigFile, SetDisplayWindowAspect and SetBlankWindowAspect are assert text [N].
// Methods without a name keep their address.  Element slots +0x20..+0x38 point to empty functions
// 0x615d00..0x615d30 and hud slot +0x50 to 0x612f40 (TUs 606 / 608; probably folded empties) [V].
struct Unk_MaterialTable;
struct Unk_HudTextParams;   // unk/ndlib-gui.h
// INFERRED: this element class has a separate vtable/layout from the game HUD
// Unk_NdHudElement (vt_14c7b28), which is declared in the later game HUD section.
class Unk_NdHudManagedElement
{
public:
    virtual ~Unk_NdHudManagedElement();               // +0x00 0xaf7d20 (empty); D0 0xaf7d30
    virtual void vf_10() = 0;                  // +0x10 called by Unk_NdHud::sub_0af3d10
    virtual void vf_18(void* p) = 0;           // +0x18 called by Unk_NdHud::sub_0af4250
    virtual void vf_20(void* p);               // +0x20 0x615d00 empty; called by sub_0af4360
    virtual void vf_28(void* p);               // +0x28 0x615d10 empty; called by sub_0af3fb0
    virtual void vf_30(void* p);               // +0x30 0x615d20 empty; called by sub_0af40e0
    virtual void vf_38();                      // +0x38 0x615d30 empty; called by sub_0af3e20
    virtual bool sub_0af46e0();                // +0x40 0xaf46e0 active test [I]

    uint32_t m_08;   // +0x08 [V] id / mask bits tested against Unk_NdHud::m_08; -1 = always
    int32_t  m_0c;   // +0x0c [V] 1 after sub_0af4740, 0 after the update loops
    int32_t  m_10;   // +0x10 [V] copy of m_0c taken after each element call
    int32_t  m_14;   // +0x14 [V]
    int32_t  m_18;   // +0x18 [V] frame stamp (g_1524a70.field_18->field_90.m_frame)
};

class Unk_NdHud
{
public:
    explicit Unk_NdHud(uint32_t screen);                  // 0xaf3bd0
    virtual ~Unk_NdHud();                                 // +0x00 0xaf3c60 (empty); D0 0xaf3c70
    virtual void sub_0af3c80(Unk_MaterialTable* pTable);  // +0x10 init
    virtual void ReadConfigFile();                        // +0x18 0xaf47a0 [N]
    virtual void sub_0af3d10();                           // +0x20
    virtual void sub_0af3f90(void* p);                    // +0x28
    virtual void sub_0af3e20();                           // +0x30
    virtual void vf_38() = 0;                             // +0x38
    virtual void vf_40() = 0;                             // +0x40
    virtual void sub_0af7d40();                           // +0x48 empty
    virtual void vf_50();                                 // +0x50 0x612f40 (empty, outside this TU)
    virtual void sub_0af3ef0();                           // +0x58
    virtual void sub_0af3fb0(void* p);                    // +0x60
    virtual void sub_0af4250(void* p, uint32_t b);        // +0x68 (b not read here)
    virtual void sub_0af40e0(void* p, uint32_t b);        // +0x70 (b not read here)
    virtual void sub_0af4360(void* p);                    // +0x78
    virtual void sub_0af4350();                           // +0x80 empty

    bool sub_0af4030(Unk_NdHudManagedElement* pElem);            // element visible and active [I]
    void sub_0af4060(void* p, uint32_t b, uint32_t c);    // caller passes 0, 0, 0 [V 0x593d]
    void sub_0af41e0(void* p, uint32_t b, uint32_t c);    // caller passes 0, 0, 0 [V 0x5953]
    void SetDisplayWindowAspect(Unk_WindowContext* pWin, bool a, uint32_t b, uint32_t c, float f);  // 0xaf43e0
    void SetDisplayWindowAspect(Unk_WindowContext* pWin, __m128 v);                                // 0xaf44d0
    void SetBlankWindowAspect(Unk_WindowContext* pWin, bool a, uint32_t b, uint32_t c);            // 0xaf45b0
    bool sub_0af4690(uint32_t id);
    void sub_0af4740(uint32_t id);

    uint32_t           m_08;          // +0x008 [V] visible mask
    uint32_t           m_0c;          // +0x00c [V] mask of the previous frame [I]
    uint8_t            m_10;          // +0x010 [V] four byte settings registered by sub_0af3c80
    uint8_t            m_11;
    uint8_t            m_12;
    uint8_t            m_13;
    uint8_t            m_14;          // +0x014 [V] 1 (enabled [I])
    uint8_t            m_15;          // +0x015 [V] 0
    uint8_t            pad_16[2];
    uint32_t           m_18;          // +0x018 [V] -1; masks m_08 with m_1c
    uint32_t           m_1c;          // +0x01c [V] -1
    uint8_t            m_20;          // +0x020 [V] 1
    uint8_t            m_21;          // +0x021 [V] initialised (set by sub_0af3c80)
    uint8_t            m_22;          // +0x022 [V] cleared by sub_0af3ef0
    uint8_t            pad_23[5];
    Unk_MaterialTable* m_28;          // +0x028 [V] 'GetMaterialTable()' asserts it [N]
    void*              m_30;          // +0x030 [V] level 0x4240ef2e +0x178 when loaded
    void*              m_38;          // +0x038 [V] level 0xd006e7b5 +0x178 when loaded
    uint32_t           m_40;          // +0x040 [V] elements in m_48
    uint32_t           pad_44;
    Unk_NdHudManagedElement*  m_48[23];      // +0x048 [V] (cleared 0x48..0xff)
    uint32_t           m_100;         // +0x100 [V] -1; mask that resets element m_0c
    uint32_t           m_104;         // +0x104 [V] elements in m_108
    Unk_NdHudManagedElement*  m_108[128];    // +0x108 [V] may hold NULL (memset 0x404 from +0x104)
    uint32_t           m_508;         // +0x508 [V] screen index into the render manager
};

// Text box drawn by the nd-hud text functions [V 0xaf48c0, 0xaf5f40, 0xaf6200, 0xaf6470].
struct Unk_NdHudTextBox
{
    float    m_x, m_y;       // +0x00 added to the offset argument
    float    m_w, m_h;       // +0x08
    uint32_t m_align;        // +0x10 1..4 select alignment flags [I]
    float    m_scale;        // +0x14 copied to the text scale x and y [I]
    float    m_18;           // +0x18 copied to Unk_HudTextParams +0x2c
    float    m_color[4];     // +0x1c r, g, b, a in 0..1 (multiplied by 255)
    bool     m_2c;           // +0x2c flags 0x10 / 0x14
    bool     m_2d;           // +0x2d
    bool     m_2e;           // +0x2e blink [I]
    bool     m_2f;           // +0x2f flag 8
};
struct Unk_NdHudRect4 { float m_x, m_y, m_w, m_h; };   // sub_0af3ea0 [V]
bool sub_0af3ea0(const Unk_NdHudRect4* a, const Unk_NdHudRect4* b);

// Material reference (12 bytes, returned in rax:edx): id, table kind (0 = level table g_1524a70
// +0x60 -> +0x28, 1 = global +0x30, 2 = +0x38), index or -1 [V 0xaf54e0, 0xaf6800, 0xaf6920].
// Unk_HudTexRef (hud-quad section above) is this type: render-8 changed its first member from a
// pointer to the two words, which travel in rax the same way.
Unk_HudTexRef sub_0af54e0(uint32_t id, uint32_t kind);
Unk_HudTexRef sub_0af6720(const char* name, uint32_t kind);
void sub_0af4de0(void);

// Callees declared for nd-hud.cpp.
void  sub_0af87e0(void);                                            // hud-quad.cpp (TU 1290), empty
void  sub_0bcbaa0(float* addr, const float* defaultValue);          // settings.cpp (TU 1377) float default
extern float g_1526220;                                             // [V] HUD alpha scale, default 1.0
// TU 1241 (empty functions): window aspect setters on the render manager screen +0x20 object.
void  sub_0aae320(void* p, __m128 v, float f);
void  sub_0aae330(void* p, bool a, uint32_t b, uint32_t c, float f);
void  sub_0aae340(void* p, bool a, uint32_t b, uint32_t c);
void  sub_0baeca0(const Unk_HudTextParams* pParams, const char* text);   // TU 1361 (via relro 0x1513038)
// nd-hud.cpp text functions (called from game TUs).  sub_0af5010 / sub_0af5570 are not
// reconstructed; their prototype is that of sub_0af48c0 (same prologue and callers) [V].
void sub_0af48c0(bool alt, const Unk_NdHudTextBox* pBox, const Unk_HudVec2* pOffset, float alpha,
                 const char* fmt, ...);
void sub_0af5010(bool alt, const Unk_NdHudTextBox* pBox, const Unk_HudVec2* pOffset, float alpha,
                 const char* fmt, ...);
void sub_0af5570(bool alt, const Unk_NdHudTextBox* pBox, const Unk_HudVec2* pOffset, float alpha,
                 const char* fmt, ...);
bool sub_0af4df0(const Unk_NdHudTextBox* pBox, const Unk_HudVec2* pOffset, const char* fmt, ...);
void sub_0af5c70(const Unk_NdHudTextBox* pBox, const Unk_HudVec2* pOffset, float alpha, const char* fmt, ...);
void sub_0af5d60(const Unk_NdHudTextBox* pBox, const Unk_HudVec2* pOffset, float alpha, const char* fmt, ...);
void sub_0af5e50(const Unk_NdHudTextBox* pBox, const Unk_HudVec2* pOffset, float alpha, const char* fmt, ...);
void sub_0af5f40(const Unk_NdHudTextBox* pBox, const Unk_HudVec2* pOffset, float alpha, const char* fmt, ...);
void sub_0af6200(const Unk_NdHudTextBox* pBox, const Unk_HudVec2* pOffset, float alpha, float scale,
                 const char* fmt, ...);
void sub_0af6470(const Unk_NdHudTextBox* pBox, const Unk_HudVec2* pOffset, const Unk_Vec4f* pTint,
                 float scale, const char* fmt, ...);
// Cached material reference read by sub_0af6800 (the hud-quad callers pass it as void*) [V 0xaf6811].
struct Unk_NdHudMatCache
{
    uint32_t m_00;     // id used when m_08 is 0
    uint32_t m_04;     // 0x4240ef2e selects the global table (kind 1)
    uint32_t m_08;     // resolved id (written from m_00)
    int32_t  m_0c;     // cached index; negative = not resolved yet
};
// Interpolated records (sub_0af7bd0 / sub_0af7cb0): pairs lerped as (1 - t) a + t b, the colour as
// a + t (b - a) [V].  What they hold is UNRESOLVED.
struct Unk_NdHudLerp40 { Unk_HudVec2 m_pairs[6]; Unk_Vec4f m_color; };   // 0x40 bytes
struct Unk_NdHudLerp20 { Unk_HudVec2 m_pairs[2]; Unk_Vec4f m_color; };   // 0x20 bytes
Unk_NdHudTextBox sub_0af7a70(const Unk_NdHudTextBox* a, const Unk_NdHudTextBox* b, float t);
Unk_NdHudRect4   sub_0af7b00(const Unk_NdHudRect4* a, const Unk_NdHudRect4* b, float t);
Unk_HudRect      sub_0af7b40(const Unk_HudRect* a, const Unk_HudRect* b, float t);
Unk_NdHudLerp40  sub_0af7bd0(const Unk_NdHudLerp40* a, const Unk_NdHudLerp40* b, float t);
Unk_NdHudLerp20  sub_0af7cb0(const Unk_NdHudLerp20* a, const Unk_NdHudLerp20* b, float t);
Unk_HudVec2      sub_0af7220(uint32_t index, const Unk_Vec4f* pPoint);
#include <stdarg.h>
void sub_0af71a0(Unk_WindowContext* pWin, uint32_t a, const char* fmt, float x, float y, float c,
                 float d, ...);
// TU 1361: va_list form of the debug text printer sub_0bada70 (unk/ndlib-gui.h) [V abi 0xbad000].
void sub_0bad000(Unk_WindowContext* pWin, uint32_t a, uint32_t b, const char* fmt, va_list args,
                 float x, float y, float c, float d);

// ---- background.cpp (TU 1234, render-10) ----
// Background object of a level (Unk_Background, 0x160 bytes [V AllocateBackground 0x79cdd0]),
// the background manager that publishes it to the renderer (g_179fe00, declared as a byte array
// in ndlib-fx.h; this is its layout) and BgGeometryPrimitiveProxy.  Offsets [V] from TU 1234
// unless noted.  vis-probe.cpp's Unk_VisBackground (above) is a view of the same object
// (+0x90 / +0xb0 / +0xf8 / +0x108 / +0x11c / +0x120 agree).
struct Unk_BgLightTable {                 // object at Unk_Background +0xd8 [V 0xa9b28b]
    uint8_t  pad_00[0x10];
    uint32_t m_10 : 24;                   // five 24-bit counts summed by AddBackground [V]
    uint32_t m_10hi : 8;
    uint32_t m_14 : 24;
    uint32_t m_14hi : 8;
    uint32_t m_18 : 24;
    uint32_t m_18hi : 8;
    uint32_t m_1c : 24;
    uint32_t m_1chi : 8;
    uint32_t m_20 : 24;
    uint32_t m_20hi : 8;
};
// Flag word, game copy at +0x11c (GetMutableFlags [N background.h]) and render copy at +0x120;
// copied as one dword [V 0xa9b000].  Bit roles [I] from the code that sets them.
struct Unk_BgFlags {
    uint16_t m_b0 : 1;
    uint16_t m_b1 : 1;    // cleared by sub_0a9ace0; required by AddDrawables / sub_0a9b870
    uint16_t m_b2 : 1;    // excludes the background in AddDrawables / sub_0a9b870 / sub_0a9b980
    uint16_t m_b3 : 1;    // result of sub_0a9b870
    uint16_t m_b4 : 1;    // login flag 0x40
    uint16_t m_b5 : 1;    // login flag 0x80
    uint16_t m_b6 : 1;    // UpdateTransform builds a Y rotation instead of using the locator
    uint16_t m_b7 : 1;    // login flag 0x1 or name contains "-wide"
    uint16_t m_b8 : 1;    // login flag 0x20
    uint16_t m_b9 : 1;    // SetupVisibility result
    uint16_t m_b10 : 1;   // set by SetupVisibility
    uint16_t m_b11 : 1;   // SetupVisibility: frozen result valid
    uint16_t m_b12 : 1;   // SetupVisibility: frozen result
    uint16_t m_b13 : 1;   // set with m_b11
    uint16_t m_b14 : 2;
    uint16_t pad_hi;
};
struct Unk_BgGeometry;
struct Unk_CubemapSet;
struct Unk_VisInfo;
struct Unk_Background {
    Unk_Vec4f        m_000[4];   // +0x000 render transform rows (UpdateTransform)
    Unk_Vec4f        m_040[4];   // +0x040 previous rows
    bool             m_080;      // +0x080 rows changed this frame
    uint8_t          pad_081[0xf];
    Unk_Vec4f        m_090;      // +0x090 position, game frame (SetPos [N background.h])
    Unk_Vec4f        m_0a0;      // +0x0a0 rotation quaternion, game frame
    Unk_Vec4f        m_0b0;      // +0x0b0 position, render frame
    Unk_Vec4f        m_0c0;      // +0x0c0 rotation quaternion, render frame
    void*            m_0d0;      // +0x0d0 material table (sub_0a9ace0)
    Unk_BgLightTable* m_0d8;     // +0x0d8
    Unk_CubemapSet*  m_0e0;      // +0x0e0 (0x60b0 bytes, sub_0a9af20)
    uint8_t          pad_0e8[8];
    Unk_BgGeometry*  m_pBgGeometry;   // +0x0f0 [N assert 'm_pBgGeometry']
    Unk_VisInfo*     m_0f8;      // +0x0f8 GetVisInfo() [N vis-probe.cpp]
    uint32_t         m_100;      // +0x100 id (sub_0a9ace0)
    uint8_t          pad_104[4];
    const char*      m_108;      // +0x108 name
    void*            m_110;      // +0x110 Level (sub_0a9ace0)
    uint32_t         m_118;      // +0x118 slot in the manager; 0xfacebeef when constructed
    Unk_BgFlags      m_11c;      // +0x11c game-frame flags
    Unk_BgFlags      m_120;      // +0x120 render-frame flags
    uint8_t          pad_124[4];
    uint32_t         m_128;      // +0x128 cleared by sub_0a9abc0
    uint8_t          pad_12c[4];
    uint64_t         m_130;      // +0x130 cleared by sub_0a9abc0
    uint8_t          pad_138[0x10];
    uint32_t         m_148;      // +0x148 passed to sub_0b03740 (sub_0a9ba10)
    uint8_t          pad_14c[4];
    uint64_t         m_150;      // +0x150 cleared by sub_0a9abc0
    uint8_t          pad_158[8];
};
// Queued add / remove, 0x18 bytes [V 0xa9b2e3].
struct Unk_BgPending {
    Unk_Background* m_bg;        // +0x00
    uint32_t*       m_08;        // +0x08 new[] array sized from the light table (add only)
    bool            m_add;       // +0x10
    uint8_t         pad_11[7];
};
struct Unk_BackgroundMgr {
    Unk_Background*    m_bgs[0x30];              // +0x000 kMaxBackgrounds [N] = 0x30
    uint32_t           m_numBackgrounds;         // +0x180
    uint8_t            pad_184[0xc];
    volatile int64_t   m_190;                    // +0x190 reader count; top bit = writer
    uint8_t            pad_198[8];
    Unk_BgPending      m_pending[0x30];          // +0x1a0
    uint32_t           m_numPendingBackgrounds;  // +0x620 [N assert]
    uint8_t            pad_624[0xc];
    volatile int64_t   m_630;                    // +0x630 spin lock (unk/memory.h idiom)
    uint8_t            pad_638[0x18];
    // +0x650: light object passed to sub_0a60830 / sub_0a60c20; the code takes its address
    // from g_179fe00 itself, not from `this` [V 0xa9b640].
};
// 0x60-byte bounds record {min, max, 4x4 rows} and the 0x20-byte box {min, max}: the same
// layouts as tu_1498.cpp's file-local Unk_XformBox / Unk_Aabb1498.  Returned through memory.
struct Unk_BgXformBox { Unk_Vec4f m_min; Unk_Vec4f m_max; Unk_Vec4f m_rows[4]; };
struct Unk_BgAabb     { Unk_Vec4f m_min; Unk_Vec4f m_max; };
// Bounding sphere (centre xyz, radius w).  Returned through memory [V 0xa9bf5f], so the type
// is not trivially copyable: INFERRED user-provided copy constructor.
struct Unk_BgSphere {
    Unk_BgSphere() {}
    Unk_BgSphere(const Unk_BgSphere& o) : m_v(o.m_v) {}
    Unk_Vec4f m_v;
};
// Segment for slot +0x68: end = m_00 + m_10 * m_20 [V 0xa9c3cc].
struct Unk_BgRay { Unk_Vec4f m_00; Unk_Vec4f m_10; Unk_Vec4f m_20; };

// Primitive proxy of a background's geometry, 0x10 bytes, vtable 0x14ef0b0 (16 slots)
// [N class name: constructor's function string 'BgGeometryPrimitiveProxy'].  new'd by
// LoginResItem (0x79cab9).  Slot roles [I].
class BgGeometryPrimitiveProxy {
public:
    BgGeometryPrimitiveProxy(Unk_Background* pBg);                          // 0xa9ba40
    virtual ~BgGeometryPrimitiveProxy();                                    // 0xa9cdb0 / 0xa9cdc0
    virtual int32_t      sub_0a9baa0() const;                               // +0x10 mesh instance count
    virtual bool         sub_0a9bab0(int32_t iMesh) const;                  // +0x18 mesh flag bit 3
    virtual int32_t      sub_0a9bc60(int32_t iMesh) const;                  // +0x20 sub-mesh count
    virtual const char*  sub_0a9bb50() const;                               // +0x28 geometry name
    virtual const char*  sub_0a9bb60(int32_t iMesh, int32_t iSub) const;    // +0x30 sub-mesh name
    virtual Unk_BgAabb     sub_0a9bd10(int32_t iMesh) const;                // +0x38
    virtual Unk_BgXformBox sub_0a9bdd0(int32_t iMesh) const;                // +0x40
    virtual Unk_BgSphere   sub_0a9be70(int32_t iMesh) const;                // +0x48
    virtual Unk_BgAabb     sub_0a9bf80(int32_t iMesh, int32_t iSub) const;  // +0x50
    virtual Unk_BgXformBox sub_0a9c0c0(int32_t iMesh, int32_t iSub) const;  // +0x58
    virtual Unk_BgSphere   sub_0a9c1f0(int32_t iMesh, int32_t iSub) const;  // +0x60
    virtual bool sub_0a9c380(int32_t iMesh, int32_t iSub, const Unk_BgRay* pRay,
                             Unk_Vec4f* pEnter) const;                      // +0x68
    virtual bool sub_0a9c410(int32_t iMesh, int32_t iSub, const Unk_Vec4f* pPos) const;   // +0x70
    virtual void sub_0a9c480(int32_t iMesh, int32_t iSub) const;            // +0x78 debug

    Unk_BgGeometry* m_pBgGeometry;   // +0x08 [N assert 'm_pBgGeometry']
};

void        sub_0a9abc0(Unk_Background* pBg);                           // initialiser
void        sub_0a9acb0(Unk_Background* pBg);                           // allocate the Unk_BgGeometry
void        sub_0a9ace0(Unk_Background* pBg, uint32_t id, const char* name, void* pMatTable,
                        void* pLevel, const uint32_t* pFlags);
void        CreateGeometry(Unk_Background* pBg, Unk_GeometryDesc* pSource, Unk_GeoBuildArgs* pArgs,
                           const char* name, uint8_t* pPackage);         // 0xa9adb0 [N]
void        LoginInstances(Unk_Background* pBg);                        // 0xa9ae40 [N]
bool        HasCreatedGeometry(Unk_Background* pBg);                    // 0xa9aea0 [N]
void        sub_0a9af00(Unk_Background* pBg);
void        sub_0a9af20(Unk_Background* pBg);
void        sub_0a9afc0(Unk_Background* pBg);
void        sub_0a9b000(Unk_Background* pBg);                           // game -> render copy
void        SetupVisibility(Unk_Background* pBg, void* pA, void* pUnused, const void* pC);   // 0xa9b030 [N]
void        AddBackground(Unk_BackgroundMgr* pMgr, Unk_Background* pBg);        // 0xa9b1f0 [N]
void        RemoveBackground(Unk_BackgroundMgr* pMgr, Unk_Background* pBg);     // 0xa9b330 [N]
void        sub_0a9b420(Unk_BackgroundMgr* pDst, Unk_BackgroundMgr* pSrc);
void        UpdateBackgroundsForRendering(Unk_BackgroundMgr* pMgr);             // 0xa9b5a0 [N]
bool        sub_0a9b870(const Unk_Background* pBg, int32_t mode);
bool        sub_0a9b960(const Unk_Background* pBg);
int32_t     sub_0a9b980(const Unk_Background* pBg);
void        sub_0a9ba10(Unk_Background* pBg);
void        sub_0a9ba30(Unk_Background* pBg);
void        UpdateTransform(Unk_Background* pBg, const Unk_Vec4f* pPos, float angleDeg,
                            float height);                              // 0xa9c510 [N]
void        sub_0a9c740(Unk_Background* pBg, uint32_t start, uint32_t end);
void        sub_0a9c7e0(Unk_Background* pBg, Unk_NgenMeshPageTable* table, void* a2, void* a3);
void        AddDrawables(Unk_Background* pBg, void* a1, void* a2, void* a3, void* a4, void* a5,
                         int32_t a6, int32_t a7, void* a8, void* a9);    // 0xa9c7f0 [N]
bool        sub_0a9c8d0(const Unk_Background* pBg, const Unk_Vec4f* pPos);
void        DebugDrawVisCell(Unk_Background* pBg, const Unk_Vec4f* pPos, void* pUnused,
                             int32_t cell);                             // 0xa9c9b0 [N]

// bg-geometry.cpp (TU 1296) functions defined there without a shared declaration; these copy
// the definitions' signatures.  sub_0b03860 is not reconstructed (argument roles [I]).
void    sub_0b03090(Unk_BgGeometry* self);
void    sub_0b030d0(Unk_BgGeometry* self, Unk_GeometryDesc* pSource, Unk_GeoBuildArgs* pArgs,
                    const char* name, uint8_t* pPackage);
void    sub_0b03740(Unk_BgGeometry* self, uint32_t id);
bool    sub_0b03820(Unk_BgGeometry* self);
void    sub_0b03860(Unk_BgGeometry* self, Unk_Background* pBg);
void    sub_0b03df0(Unk_BgGeometry* self);
void    sub_0b03f50(Unk_BgGeometry* self, void* a1, void* a2, void* a3, void* a4, void* a5, int32_t a6,
                    int32_t a7, void* a8, void* a9);
int32_t sub_0b04100(const Unk_BgGeometry* self);
void    sub_0b04110(Unk_BgGeometry* self, Unk_NgenMeshPageTable* table, void* a2, void* a3);
// Other callees of TU 1234, not reconstructed.  Roles [I]; widths from the call sites.
bool sub_0ae1b00(const Unk_VisInfo* pVisInfo, const Unk_Vec4f* pLocalPos);   // TU 1275
Unk_BgXformBox sub_0b76520(const Unk_NgenMesh* pMesh);   // mesh.cpp (TU 1330): {+0x90, +0xa0, +0x50..+0x80}
Unk_BgXformBox sub_0b75930(const void* pSubMesh, const Unk_Vec4f* pRows);   // mesh.cpp: {+0x300, +0x310, rows}
Unk_BgAabb     sub_0c73f30(const Unk_BgXformBox* pBox);  // tu_1498.cpp (defined with references)
bool           sub_0c6dbb0(const Unk_BgAabb* pBox, const Unk_Vec4f* pStart, const Unk_Vec4f* pEnd,
                           Unk_Vec4f* pEnter, Unk_Vec4f* pExit);   // tu_1483.cpp (references)
void sub_0a60830(void* pLights, Unk_Background* pBg, Unk_BgLightTable* pTable, uint32_t a3,
                 uint32_t* pArray, uint32_t* pValue);            // TU 1190
void sub_0a60c20(void* pLights, Unk_BgLightTable* pTable);      // TU 1190
extern uint8_t g_1a75a11;   // when set, sub_0a9c740 does nothing [V 0xa9c75a]
extern uint8_t g_1a7b050;   // when set, sub_0a9c740 calls sub_0b55a80 [V 0xa9c766]

// ---- render-camera.cpp (TU 1240, render-11) ----
// Unk_RenderCamera layout, constructor and IsValid: in the view-frustum section near the top.
// Roles [I] unless stated.  Unk_Vec4 return = hidden sret (unk/simd-vec.h).
extern Unk_RenderCamera g_179daa0[2];   // current cameras [V 0xaa82a9]
extern Unk_RenderCamera g_179dfc0[2];   // previous frame's cameras [V 0xaa82e9]
extern Unk_RenderCamera g_179e560;      // [V 0xaac1e0]
Unk_RenderCamera* sub_0aa82c0(uint32_t index);   // &g_179daa0[index] (second copy of sub_0aa82a0)
Unk_RenderCamera* sub_0aa82e0(uint32_t index);   // &g_179dfc0[index]
void     sub_0aa8300(uint32_t index, const Unk_RenderCamera* pCam);   // previous = current, current = *pCam
uint32_t sub_0aa9ea0(const Unk_RenderCamera* pCam, Unk_Vec4f* pPlanes, const Unk_Vec4f* pOrigin,
                     const Unk_Vec4f* pCullDir);   // side planes relative to *pOrigin, culled by direction
void     sub_0aaa4a0(const Unk_RenderCamera* pCam, Unk_Vec4f* pCorners, const Unk_Vec4f* pOrigin,
                     float nearDist, float farDist);   // 8 corners relative to *pOrigin
bool     sub_0aaa8a0(const Unk_RenderCamera* pCam, const Unk_Vec4f* pSphere);   // sphere visible
float    sub_0aaaa40(const Unk_RenderCamera* pCam, const Unk_Vec4f* pPoint);    // min plane distance
bool     sub_0aaab90(const Unk_RenderCamera* pCam, const Unk_Vec4f* pA, const Unk_Vec4f* pB);   // segment visible
bool     sub_0aaae10(const Unk_RenderCamera* pCam, const Unk_Vec4f* pPoint);    // point inside
Unk_Vec4 sub_0aaaf30(const Unk_RenderCamera* pCam, const Unk_Vec4f* pPoint);    // angle to view dir, degrees
void     SetupCamera(Unk_RenderCamera* pCam, const Unk_Vec4f* pPos, const Unk_Vec4f* pDir, bool ortho,
                     float nearDist, float farDist, float fov, float aspect);   // 0xaab190 [N]
void     sub_0aac110(const Unk_RenderCamera* pCam, float* pX, float* pY, const Unk_Vec4f* pPoint);   // clip x,y / |w|
bool     sub_0aad640(const Unk_RenderCamera* pCam, float* pX, float* pY, const Unk_Vec4f* pPoint);   // to pixels
bool     sub_0aad820(const Unk_RenderCamera* pCam, float* pX, float* pY, const Unk_Vec4f* pPoint);   // to 1280x720
void     sub_0aadb50(const Unk_RenderCamera* pCam, float* pOrigin, float* pDir, float sx, float sy);  // 1280x720 to ray
void     sub_0aad460(Unk_RenderCamera* pCam, int32_t face, const Unk_Vec4f* pPos, float nearDist,
                     float farDist);   // cube-map face camera
void     sub_0aad5b0(Unk_RenderCamera* pCam);   // default camera (camera-final.cpp Init)

// ---- interface/texture-mgr.cpp (TU 1298, render-9) ----
// The texture manager object g_1820740 (declared uint8_t[] in unk/ndlib-io.h; defined and constructed
// by texture-mgr.cpp).  'TextureMgr' [N] (DDS error text).  The base part (+0x000000 .. +0x1015b0) is
// texture-mgr-base.cpp's (its file-local Unk_TexMgr has the same offsets); the rest belongs to
// texture-mgr.cpp.  This view declares only offsets that TU 1298 touches [V].
struct Unk_StreamingState;   // unk/ndlib-io.h
struct Unk_Package;          // unk/ndlib-io.h

struct Unk_TexMgrCmd;        // texture-mgr.cpp (file-local): 0x30-byte loading command
struct Unk_TexMgrTimeStat    // 0x18 bytes, milliseconds [V 0xb09cc7..0xb09dab]
{
    float    m_min;          // +0x00 FLT_MAX at construction
    float    m_max;          // +0x04
    float    m_avg;          // +0x08 m_sum / m_count
    uint32_t m_count;        // +0x0c
    double   m_sum;          // +0x10
};

struct Unk_TextureMgr
{
    Unk_SpinLock       m_accessLock;          // +0x000000 [N texture-mgr-base.cpp 'm_accessLock']
    Unk_SpinLock       m_cmdLock;             // +0x000020 [V] guards the command queue (base 'm_20')
    uint8_t            pad_40[0x58];
    uint64_t           m_used[0x80];          // +0x000098 [V] slot in use
    uint64_t           m_has2d[0x80];         // +0x000498 [V] m_texture (high mip) set
    uint64_t           m_hasVolume[0x80];     // +0x000898 [V] high mip requested (texture-streamer.cpp)
    uint64_t           m_c98[0x80];           // +0x000c98 [V] high mip to drop at the next render update
    uint64_t           m_1098[0x80];          // +0x001098 [V] views to refresh (under m_14a0)
    uint8_t            pad_1498[8];
    Unk_SpinLock       m_14a0;                // +0x0014a0 [V] guards m_1098
    Unk_LoadedTexture  m_textures[0x2000];    // +0x0014c0 [N 'm_textures'] (kMaxLoadedTextures)
    uint32_t           m_d14c0;               // +0x0d14c0 [V] number of textures with a requested high mip
    uint8_t            pad_d14c4[4];
    Unk_JobHandle*     m_d14c8;               // +0x0d14c8 [V] job counter of the item end jobs
    uint8_t            pad_d14d0[0x1015b0 - 0xd14d0];
    // --- texture-mgr.cpp part ---
    uint64_t           m_freeMemory;          // +0x1015b0 [V] allocator 0xe slot +0x98 (free bytes) [I]
    uint64_t           m_1015b8;              // +0x1015b8 [V] 0x2000000 (compared with m_freeMemory)
    Unk_JobHandle*     m_pUpdateCounter;      // +0x1015c0 [N 'm_pUpdateCounter']
    uint32_t           m_1015c8;              // +0x1015c8 [V] cleared by Init
    uint8_t            pad_1015cc[4];
    int32_t            m_cmdHead;             // +0x1015d0 [V] command ring queue
    int32_t            m_cmdTail;             // +0x1015d4 [V]
    int32_t            m_cmdCount;            // +0x1015d8 [V]
    uint8_t            pad_1015dc[4];
    Unk_TexMgrCmd*     m_cmdData;             // +0x1015e0 [V] = m_cmdStorage
    int32_t            m_cmdCapacity;         // +0x1015e8 [V] 0x20
    uint8_t            pad_1015ec[4];
    uint8_t            m_cmdStorage[0x20][0x30];   // +0x1015f0 [V]
    uint8_t            m_101bf0[0x8002];      // +0x101bf0 [V] cleared by Init only
    uint8_t            pad_109bf2[6];
    uint64_t           m_109bf8[3];           // +0x109bf8 [V] cleared by Init only
    uint32_t           m_109c10;              // +0x109c10 not accessed
    uint32_t           m_lastFrame[0x2000];   // +0x109c14 [V] last frame each slot was used (sub_0b06470)
    uint64_t           m_recent[0x80];        // +0x111c18 [V] slots used in the last frames (sub_0b06a90)
    uint16_t           m_order[0x2000];       // +0x112018 [V] slot order, recent first (sub_0b06a90)
    uint64_t           m_numOrder;            // +0x116018 [V]
    uint32_t           m_failedSize;          // +0x116020 [V] size of the last failed allocation
    int32_t            m_failCountdown;       // +0x116024 [V] 10 after a failure, then counted down
    int32_t            m_116028;              // +0x116028 [V] countdown set to 5 (Update0) [I]
    int32_t            m_11602c;              // +0x11602c [V] -1 after Init
    Unk_TexMgrTimeStat m_lockedTime;          // +0x116030 [V] sub_0b099d0: time inside the lock
    Unk_TexMgrTimeStat m_totalTime;           // +0x116048 [V] sub_0b099d0: whole call
    uint32_t           m_updateMode;          // +0x116060 [V] 0 / 1 / other: Update0 / Update1 / Update2
    uint8_t            pad_116064[0xc];

    bool     ConsumeData(Unk_Package* pPackage, void* pTextureItem, uint32_t offset, const uint8_t* pData,
                         uint32_t length, bool allowFailure);           // 0xb04f80 [N]
    uint64_t Unload(void* a, const void* pList);                        // 0xb06490 [N]
};
static_assert(sizeof(Unk_TextureMgr) == 0x116070, "Unk_TextureMgr size [I]");

// texture-mgr.cpp functions.  pTexMgr: g_1820740.
int32_t  sub_0b04590(int32_t format, uint8_t variant);     // texture format -> ndgi format
void     sub_0b04680(void* pTexMgr);                        // Init
void     sub_0b04730(void* pTexMgr);                        // shutdown (allocator 8)
void     sub_0b04770(void* pTexMgr, const Unk_TexMgrCmd* pCmd);
uint64_t sub_0b0a0e0(const void* pTexMgr);                  // number of requested high mips
bool     sub_0b0a0a0(const void* pTexMgr);
bool     sub_0b0a0b0(const void* pTexMgr);
int32_t  sub_0b0a110(const void* pTexMgr);
void     sub_0b063c0(void* pTexMgr, void* pTextureItem);   // kick TextureMgrItemEndJob
void     sub_0b06470(void* pTexMgr, const Unk_LoadedTexture* pTexture, int32_t frame);
void     sub_0b06970(void* pTexMgr, uint64_t frame);
void     sub_0b06a90(void* pTexMgr, uint32_t frame);
void     sub_0b06f40(void* pTexMgr, int64_t frame);
void     sub_0b067e0(void* pTexMgr);                        // run queued loading commands
void     sub_0b099d0(void* pTexMgr, uint32_t generation);
void     sub_0b0a120(void* pTexMgr);                        // render-frame update
void     sub_0b0a8e0(void* pTexMgr);
void     KickUpdate(void* pTexMgr, const Unk_StreamingState* pState);   // [N]
void     WaitUpdate(void* pTexMgr);                                     // [N]
void     TextureMgrItemEndJob(uint64_t pTextureItem);                    // job entry [N]
void     TextureMgrUpdateJob(uint64_t pState);                           // job entry [N]
void     TextureMgrUpdatePackageLoadingJob(uint64_t arg);                // job entry [N]
void     CreateTextureWithSizeLimit(void** ppOut, uint32_t sizeLimit, const Unk_LoadedTexture* pTexture,
                                    uint32_t textureType, int32_t format, int32_t variant, uint32_t numMips,
                                    uint32_t numArrays, uint32_t width, uint32_t height, uint32_t size);  // [N]
void     CreatePreTiledTexture(void** ppOut, const Unk_LoadedTexture* pTexture, uint32_t textureType,
                               int32_t format, int32_t variant, uint32_t numMips, uint32_t numArrays,
                               uint32_t width, uint32_t height, uint32_t size);                          // [N]
// Not reconstructed (released): the three update variants selected by m_updateMode.
void     sub_0b07090(void* pTexMgr, const Unk_StreamingState* pState);   // Update0 [I]
void     sub_0b07a90(void* pTexMgr, const Unk_StreamingState* pState);   // 'Update1' [N assert]
void     Update2(void* pTexMgr, const Unk_StreamingState* pState);       // [N]

// Callees of TU 1298 in other TUs, not reconstructed.  Roles [I]; widths from the call sites.
uint32_t sub_0b3f920(void** ppTex, Unk_GfxDevice* pDevice, const Unk_AllocContext* pCtx, const void* pData,
                     uint32_t size, const uint64_t* pDesc);              // ndgi: pre-tiled texture
int64_t  sub_0b346a0(void);                                              // ndgi: free texture memory
uint32_t sub_0b43cc0(void* const* ppView);                               // ndgi: number of mips
void     sub_0b43c50(void* const* ppView, uint32_t firstMip, uint32_t numMips);   // ndgi: mip range
uint64_t sub_0b43d10(void* const* ppView);                               // ndgi: last frame used
void     sub_0b43d30(void* pArray, uint64_t count);                      // ndgi (tail of sub_0b2ded0); uint64_t: passed on unextended [V 0xb43d30] (was uint32_t)
bool     UpdateMap(void** ppView, void* pTexture);                       // 0xb40bb0 [N]; bool in al [V 0xb40c0b] (was void, render-1)
// animated-texture-streamer.cpp (object g_1959840).
extern uint8_t g_1959840[];
void     sub_0b0e260(void* pStreamer);
uint64_t sub_0b0ef00(void* pStreamer, void* a, const void* pList);

// ---- render-mgr.cpp (TU 1231, render-6) ----
// The render manager g_177f750 ('g_renderMgr' [N: assert messages of InitPlatform in
// common-drawscript-init.cpp]).  Its functions take the manager in rdi; several never read it.
// Declared in unk/startup.h as an incomplete type; only the members the code touches are here.
struct Unk_179f820;           // unk/ndlib-io.h
struct Unk_CBufferRegistry;   // const-buffer-mgr.cpp (TU 1328)
struct Unk_1a75690;           // const-buffer-mgr.cpp (TU 1328)
struct Unk_WindowContext;     // window-context.cpp section above
struct Unk_177f750
{
    uint64_t m_00;            // +0x00 [V 0xa86aee] result of sub_0b3ae70; passed to InitSwapChain
    void*    m_08;            // +0x08 [V 0xa86e59] cleared by sub_0a86c60
    uint8_t  pad_10[8];
    uint8_t  m_18[0x38];      // +0x18 view context 0 (Unk_RenderViewCtx; +0x08 per-view block,
                              //       +0x28 view data = g_1773bf0) [V 0xa86c25, 0xa87567]
    uint8_t  m_50[0x38];      // +0x50 view context 1 (+0x28 = g_1773bf0 + 0x5db0) [V 0xa86c33]
    uint32_t m_88;            // +0x88 [V 0xa6120e god-ray-emitter.cpp] number of screens [I]
    uint8_t  pad_8c[4];
    void*    m_90;            // +0x90 [V 0xa86e61] cleared by sub_0a86c60
};
extern uint8_t g_1773bf0[];   // two 0x5db0-byte view data blocks [V 0xa86c1e; cleared by 0xa97ac0]

bool     sub_0a86a90(Unk_177f750* pMgr);           // InitPlatform() of g_renderMgr [N caller's assert]
bool     sub_0a86c10(Unk_177f750* pMgr);           // InitPlatform2() [N caller's assert]
// sub_0a86c60: declared in unk/startup.h.
void     sub_0a86e80(Unk_177f750* pMgr);           // releases what sub_0a86c60 created; rdi unread [V]
void     sub_0a86ef0(Unk_177f750* pMgr);           // releases what sub_0a86c10 / 0xa86c60 created; rdi unread
uint32_t sub_0a86f60(const Unk_177f750* pMgr);     // rdi unread [V]
bool     sub_0a86fd0(const Unk_177f750* pMgr, uint32_t flags);   // rdi unread [V]
void     sub_0a86a40(Unk_GfxContext* pCtx);        // stage-0 copy of sub_0a869f0
void     sub_0a87560(Unk_177f750* pMgr);
void     sub_0a87d90(Unk_GfxContext* pCtx, const Unk_RenderViewCtx* pView);   // caller 0xab49a0
void     sub_0a87f40(Unk_GfxContext* pCtx);                                  // caller 0xab49a0
void     sub_0a97520(Unk_177f750* pMgr);
void     sub_0a97640(void);
extern float g_178b800;       // frames per second over the last half second [I] [V 0xa9778f]

// Callees of render-mgr.cpp without another declaration.  Argument roles [I] unless stated;
// "unread" means the callee never reads that register [V].
// ndgi (TU 1313, not reconstructed).
void*    sub_0b3ae10(void);                                  // creates *g_1a38da0 on first use [V]
uint64_t sub_0b3ae70(void* p, void* pOut, uint8_t flag);     // arguments unread; returns 0 [V]
bool     sub_0b3ae90(uint8_t flag, void* p);                 // arguments unread [V]
// 0xb3cd30 (name: database); only ecx is read before the first call [V].
bool     InitSwapChain(uint32_t a, uint32_t width, uint32_t height, uint32_t c, uint64_t h);
void     sub_0b49990(Unk_GfxDevice* pDevice);
void     sub_0b49ac0(Unk_GfxDevice* pDevice);
void     sub_0b49c00(Unk_GfxDevice* pDevice);
uint32_t sub_0b3aa60(void);
void*    sub_0b3dab0(uint32_t index);                        // argument unread [V]
void     sub_0b3d6d0(void);
// Other render TUs.
void     sub_0ab0600(Unk_179f820* p, uint32_t mode);         // TU 1245
bool     sub_0abf090(Unk_RenderTargetMgr* self, Unk_GfxDevice* pDevice);   // render-target-mgr.cpp
void     sub_0b63be0(Unk_CBufferRegistry* pRegistry);        // const-buffer-mgr.cpp (same as its definition)
void     sub_0b64bd0(Unk_1a75690* p);
void     sub_0aae360(void);
void     sub_0abb130(Unk_RenderViewCtx* pView);              // TU 1250
void     sub_0abb640(Unk_RenderViewCtx* pView);              // TU 1250
void     sub_0b8f4f0(uint8_t* p, Unk_GfxDevice* pDevice);    // p = g_1a78788
void     sub_0b8fed0(uint8_t* p);
void     sub_0b889a0(uint8_t* p);                            // p = g_1a75f30
void     sub_0bb9090(Unk_1a7c208* p, Unk_GfxDevice* pDevice);
void     sub_0bb95b0(Unk_1a7c208* p);
extern uint8_t g_1a793c0[];
void     sub_0b933c0(uint8_t* p, Unk_GfxDevice* pDevice);
void     sub_0ba6310(uint8_t* p);                            // p = g_1a7bc48
extern uint8_t g_1a7b858[];
void     sub_0ba0c60(uint8_t* p);
void     sub_0ba0eb0(uint8_t* p);                            // argument unread [V]
void     sub_0ba0d70(uint8_t* p);                            // empty [V]
extern uint8_t g_180cba8[];
void     sub_0add4b0(uint8_t* p, Unk_GfxDevice* pDevice);    // empty [V]
extern uint8_t g_179f5d0[];
void     sub_0aae6e0(uint8_t* p, Unk_GfxDevice* pDevice);
void     sub_0c135a0(uint8_t* p, Unk_GfxDevice* pDevice);    // p = g_1a94480
bool     sub_0c144b0(const uint8_t* p);                      // p = g_1a94480
extern uint8_t g_1a94480[];                                  // same type as unk/movie.h
// probetree-weight-control.cpp (TU 1307) keeps this class file-local; the two members called
// here, with the same names and layout (proposal: move the class here).
class Unk_ProbeTreeWeightControlMgr
{
public:
    void Reset();             // 0xb22900
    void Init();              // 0xb22970
    void* m_pEntries;         // +0x00
};
extern void* g_1961b78;       // the Unk_ProbeTreeWeightControlMgr (same type as nd-game-object.cpp)
extern void* g_1961cd8;       // the Unk_AmbientShadows object, 0x2190 bytes (same type as nd-game-object.cpp)
extern uint8_t g_1959c20[];
void     sub_0b0f7b0(uint8_t* p, Unk_GfxDevice* pDevice);
extern uint8_t g_1a7c1f8[];
void     sub_0bb65a0(uint8_t* p, Unk_GfxDevice* pDevice, uint32_t a, uint32_t b, float f);
void     sub_0bb6670(uint8_t* p);
void     sub_0b22c30(uint8_t* p, Unk_GfxDevice* pDevice);    // p = g_1961b80
void     sub_0b22cb0(uint8_t* p);
extern Unk_Ssr g_1959cb0;
extern Unk_AmbientProbeCacheMgr g_1959d90;
extern uint8_t g_1959d60[];
void     sub_0b1d2e0(uint8_t* p, Unk_GfxDevice* pDevice);
// 8-byte object behind g_179faf8 (operator new, first word cleared) [V 0xa86dfa].
struct Unk_179faf8
{
    uint64_t m_00;
};
extern Unk_179faf8* g_179faf8;
void     sub_0ab18c0(Unk_179faf8* p);
void     sub_0ab1a00(Unk_179faf8* p);
void     sub_0ba4880(void);
void*    sub_0a81b60(void);                                  // the profiler (as profile-cpu.cpp)
void     sub_0a82130(void* p);                               // empty [V]
bool     sub_0bcfea0(uint32_t a);
extern uint8_t g_1a53a60[];
void     sub_0b5b750(uint8_t* p, Unk_GfxDevice* pDevice);    // rdi unread [V]
extern uint8_t g_15260e8[];
uint32_t sub_0ae52d0(const uint8_t* p);
uint32_t sub_0acb3b0(void);
extern uint8_t g_16970f0[];   // particle manager (same type as unk/game-object.h)
void     sub_08cd470(uint8_t* pMgr, Unk_GfxContext* pCtx, uint32_t a, void* b, void* c, uint32_t d,
                     uint32_t e);
void     sub_08cd550(uint8_t* pMgr);
extern uint8_t g_180cbc0[];
void     sub_0ae0920(uint8_t* p, bool flag);
extern uint8_t g_178b820[];
void     sub_0b84d00(uint8_t* p, Unk_WindowContext* pWin, float x0, float y0, float x1, float y1);   // empty [V]
// ndgi-orbis-device-context.cpp (TU 1312): same prototypes as the definitions there.
void     sub_0b30a70(Unk_GfxContext* pCtx, void* const* ppTarget, uint32_t, uint32_t, bool flag);
void     sub_0b32c90(Unk_GfxContext* pCtx, uint32_t a);
void     sub_0b32cf0(Unk_GfxContext* pCtx);
// Render-job callees (render-6, batch 2).  Argument roles [I]; widths from abi and the callers.
struct Unk_0a65ea0Obj;        // unk/ndlib-fx.h
void*    sub_0abb3d0(const Unk_RenderViewCtx* pView);   // view data + 0x5a90 [V] (TU 1250)
const Unk_0a65ea0Obj* sub_0abb420(const Unk_RenderViewCtx* pView);   // view data + 0x4d10 [V]
void     sub_0a9ed50(uint8_t* pListenMode, Unk_GfxContext* pCtx, Unk_GfxContext* pCtx2, void* a,
                     const void* pFrame, void* b, void* c, void* d, void* e, void* f, void* g, void* h,
                     uint32_t i);                               // listen-mode.cpp; 7 stack words [V abi]
void     sub_0acb840(Unk_GfxContext* pCtx, Unk_GfxContext* pCtx2, Unk_RenderViewCtx* pView, void* a,
                     void* b, void* c, void* d, void* e, void* f, void* g, void* h, uint8_t* pBg,
                     const void* pFrame);                       // motion blur; 7 stack words [V abi]
void     sub_0b5c050(uint8_t* p, Unk_GfxContext* pCtx, Unk_GfxContext* pCtx2, const void* pFrame,
                     void* a);                                  // rdi unread [V]
void     sub_0b1dd40(uint8_t* p, Unk_GfxContext* pCtx, Unk_RenderViewCtx* pView, const void* pFrame);
void     sub_0b159a0(Unk_GfxContext* pCtx, Unk_RenderViewCtx* pView, void* unused, const void* pFrame);   // rdx unread [V]
void     sub_0b10a10(uint8_t* p, Unk_GfxContext* pCtx);       // p = g_1959c20
void     sub_0b10b40(uint8_t* p, Unk_GfxContext* pCtx, void* a, const void* b);
void     sub_0b314a0(Unk_GfxContext* pCtx, void* const* ppA, void* const* ppB);   // both dereferenced [V]
// TU 1250 (render-view, not reconstructed): rdi is never read; rcx and r8 are 32-bit; 15 stack
// eightbytes [V abi 0xab33a0].  Widths of the stack words from the one caller (0xa8d82f).
void     sub_0ab33a0(Unk_179faf8* p, Unk_GfxContext* pCtx, void* a, uint32_t b, uint32_t c,
                     const Unk_RenderCamera* pCam, void* s0, void* s1, void* s2, void* s3, void* s4,
                     void* s5, void* s6, void* s7, void* s8, void* s9, uint32_t s10, void* s11,
                     void* s12, void* s13, uint32_t s14);
// Render-job callees (render-6, part 2).  Roles [I]; widths from abi and the callers.
void     sub_0b30fa0(Unk_GfxContext* pCtx, void* const* ppSurfaces, uint32_t a, uint32_t b, uint32_t count,
                     float value);                              // clear depth [I]
void     sub_0b311e0(Unk_GfxContext* pCtx, uint32_t a);
void     sub_0b32b60(Unk_GfxContext* pCtx, uint32_t a);
void     sub_0b10480(uint8_t* p, Unk_GfxContext* pCtx, void* a);     // p = g_1959c20
void     sub_0b0ff40(uint8_t* p, Unk_GfxContext* pCtx);              // rdi unread [V]
void     sub_0b10060(uint8_t* p, Unk_GfxContext* pCtx, Unk_RenderViewCtx* pView, const void* pLight);   // rdx unread [V]
void     sub_0b10320(uint8_t* p, Unk_GfxContext* pCtx, float unused);   // the caller loads xmm0; the callee never reads it [V]
void     sub_0b8a7b0(uint8_t* pRender, Unk_GfxContext* pCtx, Unk_RenderViewCtx* pView, void* a);   // g_1a75f30
void     sub_0b9f2a0(uint8_t* p, Unk_GfxContext* pCtx, void* a, const Unk_Mat44* pUnused, Unk_RenderViewCtx* pView,
                     uint8_t* pFrame);                          // p = &g_1a7b050; rcx never read [V]
void     sub_0ab4c80(Unk_179faf8* p, Unk_GfxContext* pCtx, Unk_RenderViewCtx* pView, void* a);   // rdi unread [V]
void     sub_0b26550(Unk_AmbientShadows* p, Unk_GfxContext* pCtx, const void* pFrame, const void* a);   // g_1961cd8
// TU 1342 (path unknown): viewport constants of a scene view.  Roles [I].
void     sub_0b95580(Unk_ViewportConsts* p, const Unk_RenderCamera* pCam, const void* a, const void* b);
void     sub_0b95b50(Unk_ViewportConsts* p, const float* pSize);     // width, height
// scene-view.cpp (TU 1246): 'Initialize' [N assert function name, 0xab11b2]; not reconstructed.
// rsi 32-bit; the callee reads three stack words, render-mgr.cpp passes four [V abi 0xab1140].
void     sub_0ab1140(Unk_SceneView* p, uint32_t kind, const Unk_RenderCamera* pCam, void* a,
                     const Unk_RenderViewCtx* pView, float f, void* b, const Unk_Vec4f* pVec, void* c,
                     void* d, uint32_t e);
// TU 1412: rdi and rsi are never read; writes a vector and a float (50.0 by default) [V 0xc0f630].
void     sub_0c0f630(uint8_t* p, uint32_t unused, Unk_Vec4f* pOut, float* pOutF);
// KickOffRenderJob's view providers: 0x40-byte entries, 0x4c of them ('kNumViewProviders' [N]).
extern uint8_t* g_1512a60;
// job-system.cpp (TU 1513 area): waits on / releases a job counter [I]; rdx 32-bit [V abi].
void     sub_0c6b160(void* pCounter, uint64_t a, uint32_t b);
// TU 1275 area (shadow outline), not reconstructed: name from the database; roles [I].
void     CreateOutlinePolygon(const Unk_Vec4f* pPoints, int32_t* pCount, void* pOut, float scale);   // 0xadf840
void     sub_0b9f550(uint8_t* p, Unk_GfxContext* pCtx, uint32_t cascade, uint32_t count);   // p = &g_1a7b050
// .data.rel.ro pointer used by $cmd::loadcameralens as the base of the settings targets it parses
// into (the same offsets are then applied on g_1a85e50 directly) [V 0xa88c9b].
extern uint8_t* g_1512ac8;

// ---- draw-control.cpp (TU 1266, render-7) ----
// Draw control of a game object (NdGameObject +0x148).  Class name IDrawControl [N]: message
// 'IDrawControl::GetActiveLodList(): Ran out of room in instance buffer!' (0xacf4b1).  Older
// callers declare the functions with void* (unk/game-object.h, local externs); those keep their
// void* prototypes.  nd-game-object.cpp (Unk_GoDrawControl) and look-utils.cpp read the same
// layout.  Field names [N] come from assert text in draw-control.cpp.
struct Unk_FgInstance;           // unk/foreground.h
struct Unk_AnimData;             // unk/anim-layer.h
struct Unk_MeshRes;              // unk/anim-layer.h (art item geometry)
struct Unk_LevelMgr;             // unk/level.h

// One LOD of a mesh, 0x20 bytes (RemoveMesh copies 0x1c of them per LOD) [V 0xace742].
struct Unk_DrawControlLod
{
    Unk_FgInstance* m_pInstance;        // +0x00 [N '!lod.m_pInstance']
    Unk_FgInstance* m_pFreedInstance;   // +0x08 [N 'lod.m_pFreedInstance'] detached by NotifyMeshUnloaded
    Unk_MeshRes*    m_pGeo;             // +0x10 [V] mesh-table geometry, reference counted (sub_09cb760/7b0)
    uint32_t        m_meshId;           // +0x18 [V] string id looked up by sub_09cb420 in Relink

    // Clears the three pointers, not m_meshId [V 0xacd7eb].
    Unk_DrawControlLod() : m_pInstance(NULL), m_pFreedInstance(NULL), m_pGeo(NULL) {}
};

// One mesh, 0x210 bytes.  The constructor clears the three LOD pointers, +0x205, +0x206 and
// +0x208 only [V 0xacd7d0].
struct Unk_DrawControlMesh
{
    Unk_DrawControlLod m_lods[16];       // +0x000; m_lods[0].m_meshId is the mesh id searched by id
    uint32_t           m_200;            // +0x200 RGBA8 colour (look-utils.cpp)
    uint8_t            m_204;            // +0x204 colour enabled (look-utils.cpp)
    uint8_t            m_availableLods;  // +0x205 [N 'mesh.m_availableLods > 0']
    uint8_t            m_visMask;        // +0x206 [V] one bit per view (HideMesh / ShowMesh)
    uint8_t            pad_207;
    uint32_t           m_flags;          // +0x208 [V] bit 0 tested by GetActiveLodList [I role]

    Unk_DrawControlMesh() : m_availableLods(0), m_visMask(0), m_flags(0) {}
};

// Ambient-occluder info of a mesh (TU 1109 table; type name UNRESOLVED).  Only the fields
// draw-control.cpp reads [V 0xad1817..0xad1882].
struct Unk_MeshAoInfo
{
    uint8_t  pad_00[4];
    uint16_t m_numCubemap;   // +0x04 [V] entries of m_18 (0x60 bytes each; key at +0x48) [I role]
    uint16_t m_numVolume;    // +0x06 [V] entries of m_20 (0x30 bytes each; key at +0x10) [I role]
    uint8_t  pad_08[0x10];
    uint8_t* m_18;           // +0x18 [V]
    uint8_t* m_20;           // +0x20 [V]
};
// 0x28-byte record of the TU 1109 table returned by sub_09f41c0 [V 0x9f4330].
struct Unk_MeshAoRecord
{
    Unk_MeshAoInfo* m_pInfo;      // +0x00 [V] key searched by sub_09f4330
    uint8_t         pad_08[0x18];
    int32_t         m_refCount;   // +0x20 [V] +1 in InitMeshAmbientOccluders, -1 in sub_09f4330
    uint32_t        pad_24;
};

struct IDrawControl
{
    bool                    m_00;            // +0x00 [V] false in the ctor; GetActiveLodList returns 0
                                             //       while it is clear and g_1526120[0x70] is set
    Unk_AnimData*           m_pAnimData;     // +0x08 [V] passed to the Unk_FgDrawMgr calls
    uint32_t                m_maxMeshes;     // +0x10 [V] capacity of m_pMeshes
    Unk_DrawControlMesh*    m_pMeshes;       // +0x18 [V]
    uint32_t                m_numMeshes;     // +0x20 [V] GetNumMeshes() [N assert 'meshIndex < GetNumMeshes()']
    uint8_t                 m_visMask;       // +0x24 [V] view bits of this control (0xff)
    uint8_t                 m_parentVisMask; // +0x25 [V] view bits inherited from another control (0xff)
    uint32_t                m_flags;         // +0x28 [V] bit 0 disabled from the main view, bit 1 hidden,
                                             //       bit 2 forces LOD 0 for meshes with flag bit 0 [I roles]
    Unk_GoAmbientOccluders* m_pAmbientOccluders;               // +0x30 [N assert text]
    Unk_MeshAoInfo*         m_ambientOccluderInfos[8];          // +0x38 [V] kMaxAmbientOccludersAttached = 8 [N/V 0xad13aa]
    uint32_t                m_numAmbientOccluderInfosAttached;  // +0x78 [N]
};

// draw-control.cpp definitions used by other TUs (game-object.h already declares sub_0acf4e0,
// sub_0ad0930, sub_0ad09c0, sub_0acf840, sub_0acfc90, sub_0ad11e0, sub_0ad1250, sub_0ad2400 and
// sub_0ad2480 with void* and is not repeated here).
void     sub_0acd760(IDrawControl* pDc, Unk_AnimData* pAnimData, uint32_t maxMeshes);   // 0xacd760 constructor [I]
void     sub_0acd990(void* pDrawControl);                                               // 0xacd990 destructor [I]
void     RemoveMesh(IDrawControl* pDc, Unk_MeshRes* pGeo, bool unused);                  // 0xace5e0 [N]
void     NotifyMeshUnloaded(IDrawControl* pDc, Unk_MeshRes* pGeo);                      // 0xaceac0 [N]
void     Relink(IDrawControl* pDc);                                                     // 0xacedb0 [N]
uint32_t GetActiveLodList(void* pDrawControl, int32_t view, const Unk_Vec4* pPos,
                          Unk_FgInstance** ppOut, uint32_t maxOut);                    // 0xacf0d0 [N message]
void     sub_0acf560(IDrawControl* pDc, int64_t delta, uintptr_t lo, uintptr_t hi);     // 0xacf560 relocate
Unk_DrawControlMesh* sub_0acf660(void* pDrawControl, uint32_t meshId);                  // 0xacf660 mesh by id or NULL
int32_t  sub_0acf6b0(const IDrawControl* pDc, uint32_t meshId);                         // 0xacf6b0 mesh index or -1
void     sub_0acf9a0(void* pDrawControl, uint32_t meshId, int32_t view);                // 0xacf9a0 hide meshes by id
void     sub_0acfe00(void* pDrawControl, uint32_t meshId, int32_t view);                // 0xacfe00 show meshes by id
void     sub_0ad0350(void* pDrawControl, int32_t view);                                 // 0xad0350 hide the control in a view
void     sub_0ad0450(void* pDrawControl, int32_t view);                                 // 0xad0450 show the control in a view
void     sub_0ad0e30(void* pDrawControl, const Unk_Vec4* pSphere);                      // 0xad0e30 set bounding sphere
void     AttachMeshAmbientOccluders(IDrawControl* pDc, Unk_MeshAoRecord* pRecord);      // 0xad1360 [N] (not reconstructed)

// Callees in other TUs (declared here for draw-control.cpp; prototypes from `abi` and the calls).
extern uint8_t g_180cbc0[];   // TU 1274 object passed to sub_0ae07d0 / sub_0ae06b0 [V 0xacebaf]
extern uint8_t g_180cbb0[];   // TU 1274 third argument of sub_0ae06b0 [V 0xacf01a]
void  sub_0ae07d0(void* p, Unk_FgInstance* pInst);                              // TU 1274 [I] unregister
void  sub_0ae06b0(void* p, Unk_FgInstance* pInst, void* pB, uint32_t c);       // TU 1274 [I] register
// fg-instance.cpp (TU 1293)
struct Unk_FgInstanceParams
{
    uint8_t  pad_00[0xc0];
    uint32_t m_visMask;   // +0xc0 [V 0xacf81a] view bits of the instance
};
Unk_FgInstanceParams* sub_0afb770(Unk_FgInstance* pInst);                       // 0xafb770
void  sub_0afb700(Unk_FgInstance* pInst, int64_t delta, uintptr_t lo, uintptr_t hi);   // 0xafb700 relocate [I]
void  sub_0afb220(Unk_FgInstance* pInst, Unk_AnimData* pAnimData, void* pMeshData,
                  uint64_t prototypeId);                                         // 0xafb220 set up [I]
bool  sub_0afc910(Unk_FgInstance* pInst);                                       // 0xafc910
void  AllocateShaderInstanceParams(Unk_FgInstance* pInst);                      // 0xafb640 [N]
void  sub_0afca80(Unk_FgInstance* pInst, uint32_t a);                           // 0xafca80
// listen-mode.cpp (TU 1235); the first argument (g_178c858) is not read [V abi].
void  SetInstanceVisibility(void* pListenMode, Unk_FgInstance* pInst, bool visible);   // 0xa9f290 [N]
// TU 1109 mesh ambient-occluder table.
Unk_MeshAoRecord* sub_09f41c0(uint32_t meshId);      // 0x9f41c0
Unk_MeshAoInfo*   sub_09f4270(uint32_t geoId);       // 0x9f4270
void              sub_09f4330(Unk_MeshAoInfo* pInfo); // 0x9f4330 reference count -1
// nd-game-object.cpp (TU 818); same prototypes as the definitions there.
void  sub_07eaad0(Unk_GoAmbientOccluders* ao);                                  // 0x7eaad0 init (0x90 bytes)
void  sub_07eacc0(Unk_GoAmbientOccluders* ao, uint32_t a);                      // 0x7eacc0 register lists [I]
void  sub_07ead60(Unk_GoAmbientOccluders* ao);                                  // 0x7ead60 unregister lists [I]
void  sub_07eadf0(Unk_GoAmbientOccluders* ao, void* pKey);                      // 0x7eadf0
void  sub_07eaf30(Unk_GoAmbientOccluders* ao, void* pKey);                      // 0x7eaf30
void  sub_07eb060(Unk_GoAmbientOccluders* ao, uint32_t n, uint32_t nc, uint32_t nv);   // 0x7eb060
// level-mgr.cpp (TU 776); same prototype as the definition.
bool  sub_07a0260(const Unk_LevelMgr* p, uint32_t id);                         // 0x7a0260
// g_1961cd8 (ambient-shadow manager) is declared above as void*.
// LOD tuning globals read by GetActiveLodList [V 0xacf0e7..0xacf440].
extern float   g_1526068;   // 1.0  } product = LOD distance scale
extern float   g_152606c;   // 1.0  }
extern float   g_1526070;   // 1.0  }
extern int32_t g_1526074;   // -1: mesh index whose instances keep instance flag bit 0 clear
extern int32_t g_1526060;   // -1: forced LOD index
extern int32_t g_180cb90;   // LOD index offset
extern float   g_180cb94;   // LOD distance bias

// ---- ngen/mesh.cpp (TU 1330, render-3) ----
// Mesh deformers (skinning, blend shapes, shape stream, recompute normals, wind).  The sub-mesh
// and deformer types are file-local to mesh.cpp.  Roles [I] unless noted.
// Record at Unk_GeoDescMesh::m_80 (u32, u32, 32 bytes) copied by 0xb6f440 [V].
struct Unk_GeoMeshSkinRef { uint32_t m_00; uint32_t m_04; uint64_t m_08[4]; };
// Per-frame deformer statistics, 0x28 bytes, pairs (dispatches, vertices) printed by
// sub_0b6ea40 as 'Wrinkles', 'Blends', 'Skinning', 'MeshNrm', 'Wind' [N format strings].
struct Unk_MeshDeformStats {
    int32_t m_00, m_04;   // wrinkles
    int32_t m_08, m_0c;   // blends
    int32_t m_10, m_14;   // skinning
    int32_t m_18, m_1c;   // recompute normals
    int32_t m_20, m_24;   // wind
};
extern Unk_MeshDeformStats g_1a75768;
extern bool     g_1a75a13;    // print the statistics; also read by sub_08b4ac0
extern uint32_t g_15383c0;    // .data 0x136; clamped by sub_0b6eb10, also used by sub_08b4ac0 / 0xb771e0
extern uint8_t  g_15383c4;    // .data 1; recompute-normals constant (also sub_08b4ac0)
extern uint8_t  g_15383c5;    // .data 1; recompute-normals constant (also sub_08b4ac0)
void sub_0b6ea40(const Unk_MeshDeformStats* pStats);   // caller sub_0a95470
void sub_0b6eb10();                                    // caller sub_08b4ac0
void sub_0b6eb30(void** ppCompute);                    // caller sub_0ab5090
void sub_0b6f400(void** ppCompute, int32_t kernel, int32_t mode);   // caller sub_0ab5090
// Callees in other TUs.
// ndgi-orbis-device.cpp (TU 1313): buffer handles are pointers to an object whose +0x08 points
// to the 16-byte V# [V 0xb43b18].
Unk_VSharp sub_0b43b10(const uint64_t* pView);                       // V# of a buffer view
Unk_VSharp sub_0b43b60(const uint64_t* pView, uint32_t offset, uint32_t stride, uint32_t format,
                       uint32_t numElements);                        // typed V# at an offset
void       sub_0b43850(const uint64_t* pBuffer, const void* pGpuAddr, uint32_t size);   // set base address; size not read
void       sub_0b43870(void** ppBuffer);                             // new memory (context 0x33 / 0x45) for the buffer
// ndgi-orbis.cpp (TU 1311): debug marker before a label wait [I] (tail call into Gnm).
void       sub_0b2c650(void** ppCompute, const char* name);
// vertex-stream.cpp (TU 1322), same prototypes as the definitions.
void       sub_0b56ae0(Unk_VertexStream* pStream, const Unk_Buffer* pBuffer, uint8_t semantic,
                       uint32_t numVertexes, uint32_t format, bool ownsBuffer, void* pData);
void       sub_0b56d20(Unk_VertexStream* pStream, const Unk_VertexStream* pSrc, bool takeOwnership);
extern uint64_t g_1a39248;    // default buffer view for unused blend-shape slots [V 0xb6ec40]
// Part 2 callees (same prototypes as the definitions in the named files).
// vertex-stream.cpp (TU 1322):
void       sub_0b56630(Unk_VertexStream* pStream, void* pDevice, uint8_t semantic, uint16_t numVertexes,
                       uint32_t format, void* pData, uint32_t a, uint32_t b);
void       sub_0b56b70(Unk_VertexStream* pStream, void* pDevice, const Unk_VertexStreamDesc* pDesc,
                       uint32_t a, uint32_t b);
// material.cpp (TU 1329, render-4):
void       sub_0b6b250(Unk_NgenMatParam* pass, void* pDevice, Unk_CBufferPool* pPool, uint32_t scope, uint32_t a);
void       UnregisterConstantBuffers(Unk_NgenMatParam* pass, Unk_CBufferPool* pPool, uint32_t scope);
// ndgi-orbis-device.cpp (TU 1313) [V 0xb438f0, 0xb43900]:
bool       sub_0b438f0(void* const* ppBuffer);                       // *ppBuffer != NULL
Unk_VSharp sub_0b43900(const uint64_t* pBuffer, uint32_t offset, uint32_t stride, uint32_t format,
                       uint32_t numElements);                        // typed V# of a buffer at an offset
extern bool g_1a75a12;        // disables the sub-mesh bounding-box upload (0xb74410)
// material.cpp (TU 1329), not reconstructed: fills a sub-mesh's 32 pass pointers from a material
// (clears 0x100 bytes at rdi first) [V 0xb6c101].  Return value not used by 0xb75980.
void       sub_0b6c0e0(Unk_NgenMatParam** pPasses, uint32_t a, Unk_NgenMaterial* pMat, void* p);

// ---- ngen/meshraycaster.cpp (TU 1325, render-4) ----
// MeshRayCaster facade g_1a53a60: its functions take the object in rdi but never read it; they
// work on the implementation the TU keeps in g_1a53a10 [V 0xb5c050, 0xb5ccf0].
void sub_0b5c030(uint8_t* p);                       // 0xb5c030 empty (caller GameCloseInternal)
void sub_0b5ccf0(uint8_t* p);                       // 0xb5ccf0 drain finished GPU casts (caller GameFramePreRenderUpdate)
uint32_t sub_0b5ce20(uint8_t* p);                   // 0xb5ce20 requests queued in the five queues (no callers)
// Request queue push (7 callers).  Same types as the local declaration in
// character-leg-raycaster.cpp; 'layers' is the queue index (0..4) and the 8th argument points to
// 0x90 bytes copied into the request [V 0xb5cb94].
typedef void (*Unk_CastCallback)(void* pResult, void* pUser);
void sub_0b5c9f0(void* pQueue, const Unk_Vec4* pStart, const Unk_Vec4* pEnd, uint32_t a, uint32_t b,
                 uint32_t layers, Unk_CastCallback cb, void* pUser);
void sub_0ac5d70();                                 // foreground.cpp (TU 1258), same prototype as the definition

// ---- interactive-background.cpp (TU 1236, render-11) ----
// Interactive background manager (plants that react to the player, billboards).  One instance,
// 0xf240 bytes, allocated with memory context 0x36 by sub_0aa4890 [V 0xaa489a] and kept in
// g_179ca28.  Type name UNRESOLVED; offsets [V] from TU 1236, roles [I].
struct Unk_DMenu;       // unk/level.h
struct Unk_DMenuItem;   // unk/level.h
struct Unk_JobHandle;   // unk/startup.h
// Element of the instance list at +0x110 (0x80 bytes) [V copy 0xaa44d0..0xaa4569].
struct Unk_IbgInstance
{
    Unk_Vec4        m_000[7];   // +0x00 copied member-wise; contents UNRESOLVED
    Unk_Background* m_pBg;      // +0x70 owning level background [V key compared at 0xaa44b9]
};
// Element of the list at +0x4120 (0xd0 bytes, singly linked through m_next) [V 0xaa45bf..0xaa46a7].
struct Unk_IbgBillboard
{
    Unk_Vec4        m_000[6];   // +0x00
    uint64_t        m_060[4];   // +0x60 copied as one 32-byte block (POD)
    Unk_Vec4        m_080[3];   // +0x80
    Unk_Background* m_pBg;      // +0xb0 owning level background [V 0xaa45a9]
    int32_t         m_next;     // +0xb8 index of the next element, -1 = end [V 0xaa46e3]
    int32_t         m_0bc;      // +0xbc
    int32_t         m_0c0;      // +0xc0
};
// Element of the prototype arrays of a level (0x110 bytes) [V 0xaa4746..0xaa474f].
struct Unk_IbgPrototype
{
    uint8_t  pad_00[0x08];
    void*    m_pMesh;           // +0x08 ngen mesh (sub_0b764f0 reads +0xe8) [I]
    uint8_t  pad_10[0x08];
    void*    m_018;             // +0x18 passed to sub_0b764f0
    uint8_t  pad_20[0x94 - 0x20];
    uint32_t m_094;             // +0x94 passed to sub_0b764f0 (unused by it)
    uint8_t  pad_98[0x110 - 0x98];
};
// Per-level data registered by LoginLevel (slot table at +0xabe0) [V 0xaa440b, 0xaa4740..].
struct Unk_IbgLevelData
{
    Unk_Background*   m_pBg;            // +0x00 [V key compared at 0xaa440b]
    Unk_IbgPrototype* m_pPrototypesA;   // +0x08 count m_numA
    Unk_IbgPrototype* m_pPrototypesB;   // +0x10 count m_numB
    uint32_t          m_numA;           // +0x18
    uint32_t          m_numB;           // +0x1c
};
// Queued script event (sub_0aa04c0 queues, sub_0aa0570 broadcasts) [V].
struct Unk_IbgEventRequest
{
    Unk_Vec4f m_pos;            // +0x00
    int32_t   m_type;           // +0x10 1 or 2
    uint8_t   pad_14[0x0c];
};
struct Unk_InteractiveBg
{
    Unk_Vec4f           m_000[16];          // +0x0000 list filled by sub_0aa0490 (at most 16) [V]
    uint32_t            m_num000;           // +0x0100
    uint8_t             pad_104[0x0c];
    Unk_IbgInstance     m_instances[128];   // +0x0110
    uint32_t            m_numInstances;     // +0x4110
    int32_t             m_firstBillboard;   // +0x4114 head of the m_billboards chain, -1 = none
    uint8_t             pad_4118[0x08];
    Unk_IbgBillboard    m_billboards[128];  // +0x4120
    uint32_t            m_numBillboards;    // +0xa920
    bool                m_enable;           // +0xa924 'Enable Interactive Bg' [N menu]
    bool                m_enableBillboard;  // +0xa925 'Enable Billboard' [N menu]
    bool                m_billboardJob;     // +0xa926 'Billboard SPU job ' [N menu]
    bool                m_overwriteSettings;// +0xa927 'Overwrite Settings' [N menu]
    int32_t             m_speedAccel;       // +0xa928 'Speed Acceleration' (15)
    int32_t             m_speedDamping;     // +0xa92c 'Speed Damping' (2)
    int32_t             m_speedAccelTouch;  // +0xa930 'Speed Acceleration Touching' (16)
    int32_t             m_speedDampingTouch;// +0xa934 'Speed Damping Touching' (2)
    bool                m_debugDraw;        // +0xa938 'DebugDraw ' [N menu]
    bool                m_debugDrawBb;      // +0xa939 'DebugDraw Billboards' [N menu]
    bool                m_animatePlantsJob; // +0xa93a 'AnimatePlants SPU job ' (sub_0aa3300)
    uint8_t             pad_a93b[0x05];
    uint64_t            m_a940;             // +0xa940 cleared by the constructor only
    Unk_JobHandle*      m_pJobCounter;      // +0xa948 counter of the two frame jobs
    Unk_RenderCamera    m_camera;           // +0xa950 copy of the frame camera (job argument)
    Unk_IbgLevelData*   m_levels[48];       // +0xabe0 slots, used ones flagged in m_usedLevels
    uint64_t            m_usedLevels;       // +0xad60 bit set (48 bits)
    uint8_t             pad_ad68[0x08];
    Unk_IbgEventRequest m_events[16];       // +0xad70
    int32_t             m_numEvents;        // +0xaf70
    uint8_t             pad_af74[0x0c];
    volatile int64_t    m_eventLock;        // +0xaf80 spin lock guarding m_events (0 free, -1 held)
    uint8_t             pad_af88[0x08];
    uint64_t            m_af90;             // +0xaf90 cleared by the constructor only
    uint8_t             pad_af98[0x08];
    volatile int64_t    m_rwLock;           // +0xafa0 reader count, bit 63 = writer
    uint8_t             pad_afa8[0x08];
    int32_t             m_numLevels;        // +0xafb0
    uint8_t             pad_afb4[0x0c];
    Unk_Background      m_backgrounds[48];  // +0xafc0 initialised with sub_0a9abc0
    uint8_t             pad_f1c0[0x80];     // +0xf1c0 not touched by TU 1236
    Unk_InteractiveBg();                    // 0xaa00e0
};
extern Unk_InteractiveBg* g_179ca28;
void            sub_0aa0440(Unk_InteractiveBg* p);                              // reset lists
void            sub_0aa0490(Unk_InteractiveBg* p, const Unk_Vec4f* pV);         // append to m_000
void            sub_0aa04c0(Unk_InteractiveBg* p, int32_t type, const Unk_Vec4f* pPos);   // queue event
void            sub_0aa0570(Unk_InteractiveBg* p);                              // broadcast queued events
void            sub_0aa0800(Unk_InteractiveBg* p);                              // not reconstructed
void            sub_0aa0ff0(Unk_InteractiveBg* p);                              // not reconstructed
void            sub_0aa24e0(Unk_InteractiveBg* p, const Unk_RenderCamera* pCam);   // not reconstructed
void            sub_0aa22e0(Unk_Mat44* pOut, const Unk_Vec4f* pDir, const Unk_Vec4f* pUp, bool keepDir);
void            InteractiveBackgroundJob(uint64_t arg);                         // 0xaa2ea0 [N job name]
void            InteractiveBackgroundBillboardsJob(uint64_t arg);               // 0xaa2f00 [N job name]
void            sub_0aa2f20(Unk_InteractiveBg* p, const Unk_RenderCamera* pCam);   // kick the frame jobs
void            sub_0aa32a0(Unk_InteractiveBg* p);                              // wait for them
Unk_DMenu*      sub_0aa3360(Unk_InteractiveBg* p);                              // debug menu
bool            sub_0aa3300(Unk_DMenuItem* pItem, int32_t msg);                 // menu callback
void            LoginLevel(Unk_InteractiveBg* p, Unk_Background* pBg);          // 0xaa3710 [N], not reconstructed
void            sub_0aa43b0(Unk_InteractiveBg* p, Unk_Background* pBg);         // logout level
void            sub_0aa47f0(Unk_Background* pBg);    // g_179ca28 wrappers (level.cpp calls 0xaa47f0 / 0xaa4810)
void            sub_0aa4810(Unk_Background* pBg);
void            sub_0aa4830();
void            sub_0aa4840();
void            sub_0aa4870(const Unk_RenderCamera* pCam);
void            sub_0aa4890();                       // create g_179ca28 (GameInitInternal)
Unk_DMenu*      sub_0aa4910();
void            sub_0aa4930(const Unk_Vec4f* pV);
// Callees in other TUs, declared here for TU 1236.
void sub_0b764f0(void* pMesh, void* pValue, uint32_t unused, bool flag);   // ngen/mesh.cpp: stores into *(pMesh + 0xe8) [V]
void sub_0a2b040(Unk_DMenuItem* pItem, int32_t lo, int32_t hi);   // nd-dmenu.cpp: int range (as in ss-menu.cpp's local copy)
void sub_0a2b0a0(Unk_DMenuItem* pItem, int32_t a, int32_t b);    // nd-dmenu.cpp: +0xb4 = max(a,b), +0xb0 = min(a,b) [V]
struct Unk_172e1b0;
void sub_0a28a30(Unk_172e1b0* pOut, int64_t value);   // nd-dmenu.cpp: writes '"<path>" = %ld' [V]

// ---- particle/ngen/particle-renderer.cpp (TU 1333, render-7) ----
// The particle renderer (class Unk_ParticleRenderer, unk/particle-ngen.h, as seen by DrawStage).
// Its functions are free functions taking the object first; the full field view
// (Unk_PartRendererView) is file-local to particle-renderer.cpp.  Names with image evidence:
// UpdateRender, DrawSetup, UpdateStaticJobData (DB), DrawPass, AssertGameJobsNotRunning,
// AssertRenderJobsNotRunning (assert __FUNCTION__ strings).
class Unk_ParticleRenderer;
struct Unk_EnvSource;          // TU 1250 (no path), see particle-ngen.h
struct Unk_EnvXform;           // particle-ngen.h (DrawEnvParams::m_pXform)
struct Unk_PartDrawOut;        // particle-ngen.h
struct Unk_MaterialTable;
struct Unk_PartRenderInput;    // input block of UpdateRender (file-local view)
struct Unk_PartPassCtx;        // context of the callback 0xb81f30 (file-local view)
struct Unk_PartPassOut;        // 0xc0-byte draw-output record (file-local view)
void      sub_0b7f780(Unk_ParticleRenderer* pThis);                                     // construct (inline ctor body)
void      sub_0b7f800(Unk_ParticleRenderer* pThis);                                     // init: buffers, pools
void      sub_0b7fb50(Unk_ParticleRenderer* pThis);                                     // shutdown
void      sub_0b7fda0(Unk_ParticleRenderer* pThis, void* pDevice, void* pMaterial);    // bind the 8 cbuffer pools
void      sub_0b7fec0(Unk_ParticleRenderer* pThis, void* pDevice, Unk_MaterialTable* pTable);
void      sub_0b7ff60(Unk_ParticleRenderer* pThis, void* pMaterial);                   // unbind the 8 pools
void      sub_0b80030(Unk_ParticleRenderer* pThis, Unk_MaterialTable* pTable);
void      UpdateStaticJobData(Unk_ParticleRenderer* pThis, uint64_t numViews, Unk_EnvSource** ppSources,
                              Unk_PartRenderInput* pInput);                             // 0xb801a0, not reconstructed
bool      sub_0b80eb0(Unk_ParticleRenderer* pThis, bool skip);
void      UpdateRender(Unk_ParticleRenderer* pThis, Unk_PartRenderInput* pInput, uint64_t numViews,
                       Unk_EnvSource** ppSources);                                      // 0xb80ef0
void      sub_0b810f0(Unk_ParticleRenderer* pThis, const Unk_EnvXform* pXform);
void      DrawSetup(Unk_ParticleRenderer* pThis, int32_t view);                         // 0xb81150
void      sub_0b81260(Unk_ParticleRenderer* pThis);                                     // wait for the render jobs
void      DrawPass(Unk_ParticleRenderer* pThis, void* pArg1, uint32_t view, Unk_PartDrawOut* pOut, void* pArg3,
                   uint8_t pass, uint32_t base);                                        // 0xb81430
void      AssertGameJobsNotRunning(Unk_ParticleRenderer* pThis);                        // 0xb81500
void      AssertRenderJobsNotRunning(Unk_ParticleRenderer* pThis);                      // 0xb81740
void      sub_0b81f30(Unk_PartPassCtx* pCtx, void* pArg1, void* pArg2, void* pArg3, const Unk_PartPassOut* pOut,
                      void* pArg5);                                                     // callback (pointer at 0x14f1f40)
void      sub_0b82070(Unk_ParticleRenderer* pThis);                                     // free the job counters
void      sub_0b82320(Unk_ParticleRenderer* pThis);
void      sub_0b82380(Unk_ParticleRenderer* pThis);                                     // staging-memory stats
void*     sub_0b823e0(Unk_ParticleRenderer* pThis);
void*     sub_0b82400(Unk_ParticleRenderer* pThis);
uint64_t* sub_0b82420(void);                                                            // new 0x80-byte draw record
void      sub_0b82460(uint64_t* pData);                                                 // delete it
void      sub_0b824f0(uint64_t* pData);                                                 // release its mesh
// Callees in other TUs.
void*     sub_0abb410(Unk_EnvSource* pSrc);   // TU 1250: returns pSrc->+0x28 + 0xc0 [V 0xabb410]
void*     sub_0b3a610(void);                  // ndgi-orbis-device.cpp: returns the device [I] (as in particle-draw-reg.cpp)

// ---- particle/particle-eval.cpp (TU 1332, render-4) ----
// TU 1584 (not reconstructed): rotation quaternion from Euler angles, returned through sret
// [V 0xb7b828: rdi = result, xmm0..2 = x, y, z, esi = order].  Same prototype as the second local
// declaration in nd-script-funcs.cpp.
Unk_Vec4 sub_0cd1360(float x, float y, float z, int order);

// ---- interface/animated-texture-streamer.cpp (TU 1300, render-8) ----
// The animated texture streamer: the object g_1959840 (declared above as a byte array in the
// texture-mgr.cpp section; its static initialiser 0xb0f560 is the inlined constructor 0xb0d6e0).
// It streams the frames of up to two textures ('animTextureStreamingInfo', 2 of them [N msg
// "Couldn't allocate new animTextureStreamingInfo - we support only %d!"]) from
// '<data root>/animtex0/<file>' into LoadingHeap pages, and swaps the 2D texture of the playing
// Unk_LoadedTexture to the current frame.  Playback requests for a texture that is already
// playing are buffered ('BufferedPlaybackCommand' [N assert], 2 of them) and started once the
// old stream has been closed.  Names [N] come from assert/message texts; layouts [V].
struct Unk_AnimTexStreamingInfo                // 0xf0 bytes [V stride 0xb0da74]
{
    uint8_t*           m_pages[3];             // +0x00 LoadingHeap pages ('kMaxNumAllocatedPages' [N] = 3)
    uint8_t*           m_frames[15];           // +0x18 frame buffers inside the pages
    int32_t            m_displayFrame;         // +0x90 frames shown
    int32_t            m_readFrame;            // +0x94 frames read (1 at start)
    float              m_time;                 // +0x98 time since the last frame
    float              m_frameTime;            // +0x9c 1 / (fps + 0.001)
    uint32_t           m_readOffset;           // +0xa0 file offset of the next read
    uint32_t           m_lastReadNumFrames;    // +0xa4 [N 'streamingInfo.m_lastReadNumFrames']
    uint32_t           m_fileSize;             // +0xa8 frame size * number of frames
    uint32_t           m_numFrames;            // +0xac frames per loop (1 when 0 was given)
    uint32_t           m_b0;                   // +0xb0 frame size (not read in this TU)
    uint32_t           m_frameSize;            // +0xb4 frame size (CreateSubResDescription)
    uint32_t           m_width;                // +0xb8
    uint32_t           m_height;               // +0xbc
    uint32_t           m_numMips;              // +0xc0
    uint32_t           m_frameSizeAligned;     // +0xc4 [N local 'frameSizeAligned'] 128-byte aligned
    uint32_t           m_nameId;               // +0xc8 StringToStringId of the name; sent with the messages
    int32_t            m_fh;                   // +0xcc file handle (OpenAsync)
    int32_t            m_op;                   // +0xd0 pending FIOS op
    uint32_t           m_state;                // +0xd4 0 opening, 1 stop requested, 2 closing, 3 idle, 4 reading [I]
    Unk_LoadedTexture* m_texture;              // +0xd8 texture being animated
    void*              m_pendingTexture;       // +0xe0 2D texture of the next frame (zeroed by the constructor)
    bool               m_inUse;                // +0xe8
    uint8_t            pad_e9[7];
};

struct Unk_AnimTexCommand                      // 0x98 bytes, 'BufferedPlaybackCommand' [N]
{
    char     m_fileName[0x80];                 // +0x00 'kMaxFilenameLength' [N] = 0x80 [V 0xb0ee4e]
    uint32_t m_nameId;                         // +0x80
    uint32_t m_numFrames;                      // +0x84
    float    m_fps;                            // +0x88
    uint32_t m_textureUid;                     // +0x8c Unk_LoadedTexture::m_uid
    uint32_t m_width;                          // +0x90
    uint32_t m_height;                         // +0x94
};

struct Unk_AnimTexMsg                          // 0xc bytes, state-script broadcast queued by sub_0b0e1c0
{
    uint32_t m_msg;                            // +0x00 0x3a8c19ec (loop wrapped) / 0xc9924c1b (frame shown)
    uint32_t m_arg0;                           // +0x04 boxed as type 3 (name id)
    uint32_t m_arg1;                           // +0x08 boxed as type 2
};

class Unk_AnimTexStreamer                      // 0x3d8 bytes [V]
{
public:
    Unk_AnimTexStreamer();                                                   // 0xb0d6e0
    int32_t  sub_0b0d9e0();                                                  // allocate a streaming info (index or -1)
    void     sub_0b0da60(uint32_t index);                                    // free a streaming info
    bool     sub_0b0db70(Unk_AnimTexStreamingInfo* pInfo);                   // open/close states; false when finished
    void     UpdateReading(Unk_AnimTexStreamingInfo* pInfo);                 // 0xb0dca0 [N]
    void     sub_0b0dec0(Unk_AnimTexStreamingInfo* pInfo, float dt);         // advance the shown frame
    void     sub_0b0e1c0(uint32_t msg, uint32_t arg0, uint32_t arg1);        // queue a message
    void     sub_0b0e360(Unk_LoadedTexture* pTexture);                       // thunk to StopPlaybackNoLock
    void     StopPlaybackNoLock(Unk_LoadedTexture* pTexture);                // 0xb0e370 [N]
    void     sub_0b0e4b0();                                                  // broadcast the queued messages
    void     sub_0b0e5b0();                                                  // start the buffered commands
    bool     sub_0b0e7d0(const Unk_LoadedTexture* pTexture) const;           // texture is playing
    void     StartPlaybackInternal(Unk_LoadedTexture* pTexture, const char* path, uint32_t nameId,
                                   uint32_t width, uint32_t height, float fps, uint32_t numFrames);   // 0xb0e810 [N]
    void     StartPlayback(Unk_LoadedTexture* pTexture, const char* path, const char* name, uint32_t width,
                           uint32_t height, float fps, uint32_t numFrames);  // 0xb0eca0 [N]
    void     sub_0b0efc0();                                                  // per-frame update (texture-mgr.cpp)

    Unk_AnimTexMsg           m_msgs[8];        // +0x000
    int32_t                  m_numMsgs;        // +0x060
    uint8_t                  pad_64[0xc];
    Unk_SpinLock             m_msgLock;        // +0x070 guards m_msgs
    Unk_SpinLock             m_lock;           // +0x090 guards the streaming infos
    Unk_AnimTexStreamingInfo m_infos[2];       // +0x0b0
    int32_t                  m_active[2];      // +0x290 indices of the infos in use
    uint32_t                 m_numActive;      // +0x298
    uint32_t                 m_minBufferedFrames;   // +0x29c 2
    bool                     m_2a0;            // +0x2a0 true until the frame ring was full once [I]
    uint8_t                  pad_2a1[3];
    Unk_AnimTexCommand       m_cmds[2];        // +0x2a4
    uint32_t                 m_numCmds;        // +0x3d4
};
static_assert(sizeof(Unk_AnimTexStreamer) == 0x3d8, "Unk_AnimTexStreamer size");

// Free functions of the TU (sub_0b0e260 and sub_0b0ef00 are declared in the texture-mgr.cpp
// section above with a void* streamer).
void               PrefetchAnimTextures();                                   // 0xb0d750 [N]
Unk_LoadedTexture* FindTextureFromMaterial(uint32_t materialId);             // 0xb0f0e0 [N assert]
void               sub_0b0f370(const char* name, uint32_t width, uint32_t height, uint32_t numFrames,
                               uint32_t materialId, int32_t slot, float fps);   // script start-playback-on-material-texture
void               sub_0b0f4b0(uint32_t materialId, int32_t slot);          // script stop-playback-on-material-texture
// Callee in material.cpp (TU 1329), not reconstructed: number of type-1 texture slots of a
// technique (the count sub_0b68d80 fills) [I].
int32_t            sub_0b68830(const Unk_NgenTechnique* t);

// ---- ngen/mesh-gpu-inst.cpp (TU 1319, render-9) ----
// GPU-instanced sub-meshes of a background collection.  The collection is the 0xe8-byte
// Unk_BgCollection of the bg-geometry.cpp section (declared there as an opaque blob); its fields as
// this TU reads them are in Unk_MeshInstGroup below.  Names in comments come from the assert texts
// [N]; type names are placeholders.
struct Ndgi_VertexLayout;   // file-local view in ndgi-orbis-device-context.cpp (TU 1312)
struct Unk_InstancedSubMesh;

// ndlib/render/ngen/structured-buffer.h (inlined header, assert file '.\ndlib/render/ngen/
// structured-buffer.h'), 0x20 bytes [V 0xb52080].
struct Unk_StructuredBuffer {
    void*    m_hBuffer;    // +0x00 [N m_hBuffer] sub_0b49580 'StructuredBuffer'
    void*    m_hTexture;   // +0x08 [N m_hTexture] view of m_hBuffer (sub_0b43970)
    uint64_t m_stride;     // +0x10 [V] element bytes [I]
    uint64_t m_count;      // +0x18 [V] elements [I]
};
// One m_bufs[] entry of an instance-buffer info: an array of structured buffers, 0x10 bytes
// [V 0xb54360, 0xb52e95 'm_aStructuredBuffer.size() > 0'].
struct Unk_InstStructuredBufferArray {
    Unk_StructuredBuffer* m_data;   // +0x00
    uint32_t              m_size;   // +0x08 [N m_aStructuredBuffer.size()] (jne test: unsigned [I])
    uint8_t               pad_0c[4];
};
// m_aInstanceBufferInfo[techId] [N], 0x20 bytes: m_bufs[kVsInfo = 0] and m_bufs[1] [I].
struct Unk_InstanceBufferInfo {
    Unk_InstStructuredBufferArray m_bufs[2];
};
// The 32 instance-buffer infos at Unk_InstancedSubMesh +0x250; constructor 0xb54360 [V].
struct Unk_InstanceBufferTable {
    Unk_InstanceBufferTable();   // 0xb54360
    Unk_InstanceBufferInfo m_a[32];
};

// One instanced sub-mesh, 0x6f0 bytes [V stride 0xb54132, 0xb53650].  Constructor 0xb50530.
struct Unk_InstancedSubMesh {
    Unk_InstancedSubMesh();   // 0xb50530

    uint32_t                m_magic;          // +0x000 [N m_magic] 0xdeadbeef when valid
    uint32_t                m_04;             // +0x004 0
    uint32_t                m_numIndexes;     // +0x008 [I] index count of the draw
    uint32_t                m_vertexesPerInstance;   // +0x00c [N g_vertexesPerInstance constant]
    int32_t                 m_instanceBase;   // +0x010 -1; mask bit index base [I] (0xb531e3)
    uint8_t                 pad_14[4];
    void*                   m_indexBuffer;    // +0x018 sub_0b43570 / sub_0b2f670 (format 0x39)
    int32_t                 m_numStreams;     // +0x020 vertex streams
    uint8_t                 pad_24[4];
    Unk_VertexStream*       m_streams;        // +0x028 operator new[] array
    Unk_NgenMaterial*       m_pMaterial;      // +0x030 [V sub_0b6bea0, +0x20 pool]
    Unk_NgenMatParam*       m_passes[32];     // +0x038 per technique [V 0xb6b3c0 / 0xb6b250 callers]
    void*                   m_layouts[32];    // +0x138 vertex layouts (sub_0b2a6f0 release)
    uint64_t                m_techMask[1];    // +0x238 technique bit set (0xb52470)
    bool                    m_240;            // +0x240 selects the shadow techniques [I]
    uint8_t                 pad_241[3];
    int32_t                 m_244;            // +0x244 <= 0 required by 0xb52470 [I]
    int32_t                 m_lod;            // +0x248 -1; clamped to 3 in the sort key [I]
    uint8_t                 pad_24c[4];
    Unk_InstanceBufferTable m_aInstanceBufferInfo;   // +0x250 [N]
    void*                   m_hIndexBuf;      // +0x650 per-draw instance index buffer [I]
    void*                   m_hIndexTex;      // +0x658 its view, bound as texture 7 [V 0xb52f02]
    Unk_CBufferPool         m_cbScope3;       // +0x660 constant buffers, scope 3
    Unk_CBufferPool         m_cbScope5;       // +0x6a0 constant buffers, scope 5
    uint8_t                 pad_6e0[0x10];

    void Render(Unk_GfxContext* pCtx, uint32_t statSlot, uint32_t techId, Unk_NgenCbView* views,
                void* const* texA, void** textures, int32_t numInstances,
                const Unk_NgenDrawState* pState);                                    // 0xb52e50
    void AddDrawable(struct Unk_DrawItemTable* pList, void* unused2, int32_t pass, void* unused4,
                     void* unused5, void* unused6, void* pPool6, void* textures, void* pState);   // 0xb524a0
};
static_assert(sizeof(Unk_InstancedSubMesh) == 0x6f0, "Unk_InstancedSubMesh size");

// Unk_BgCollection as this TU reads it (0xe8 bytes) [V 0xb533c0, 0xb534b0, 0xb54100].
struct Unk_MeshInstGroup {
    void*                 m_00;
    int32_t               m_numMeshes;            // +0x08
    uint8_t               pad_0c[4];
    Unk_NgenMesh**        m_meshes;               // +0x10
    int32_t               m_perViewCount[15];     // +0x18
    uint8_t               pad_54[4];
    Unk_NgenMesh**        m_perView[15];          // +0x58 (operator delete[] in 0xb54100)
    uint8_t               pad_d0[8];
    Unk_InstancedSubMesh* m_paInstancedSubMesh;   // +0xd8 [N]
    int32_t               m_numInstancedSubMeshes;   // +0xe0 [N]
    bool                  m_perViewDirty;         // +0xe4 [N]
    uint8_t               pad_e5[3];
};
static_assert(sizeof(Unk_MeshInstGroup) == sizeof(Unk_BgCollection), "Unk_MeshInstGroup size");

// Draw list entry (0x10) and its page table (corelib/containers/page-table.h inlined [N assert
// file]): 16 pages of 0x400 entries [V 0xb525a1..0xb52680].
struct Unk_DrawItem { uint64_t m_key; void* m_pDrawable; };
struct Unk_DrawItemTable {
    uint32_t      m_allocCtx;
    uint8_t       pad_04[4];
    uint64_t      m_count;
    int32_t       m_pageCount[16];
    Unk_DrawItem* m_pages[16];
};

// The drawable added per technique by AddDrawable, 0x48 bytes; vtable 0x14f0d98 has one slot
// (Render 0xb53260) [V 0xb52769].
class Unk_InstancedSubMeshDrawable {
public:
    virtual void Render(Unk_GfxContext* pCtx, uint32_t statSlot, uint32_t techId, Unk_NgenCbView* views,
                        void* const* texA);   // 0xb53260
    Unk_InstancedSubMesh*    m_pInstancedSubMesh;   // +0x08 [N]
    int32_t                  m_numInstances;        // +0x10 0 when created [I] (set by UpdateConstants)
    uint8_t                  pad_14[4];
    Unk_CBufferPool*         m_pPool2;   // +0x18 &material->m_20 -> views[2]
    Unk_CBufferPool*         m_pPool3;   // +0x20 &m_cbScope3   -> views[3]
    Unk_CBufferPool*         m_pPool6;   // +0x28 caller's pool  -> views[6]
    Unk_CBufferPool*         m_pPool5;   // +0x30 &m_cbScope5   -> views[5]
    void**                   m_textures; // +0x38
    const Unk_NgenDrawState* m_pState;   // +0x40
};

// Job that runs UpdateConstants for the draw-list range [m_start, m_end), 0x30 bytes; vtable
// 0x14f0db0: ~ (0xb54300), deleting ~ (0xb54310), Execute (0xb54320) [V 0xb536ad].
class Unk_MeshInstConstJob {
public:
    virtual ~Unk_MeshInstConstJob();
    virtual void Execute(void* a, void* b);
    Unk_MeshInstGroup* m_pGroup;   // +0x08
    void*              m_10;       // +0x10 AddDrawables argument 8
    void*              m_18;       // +0x18 AddDrawables argument 5
    Unk_DrawItemTable* m_pItems;   // +0x20
    int32_t            m_start;    // +0x28 draw-list count before the instanced sub-meshes
    int32_t            m_end;      // +0x2c draw-list count after
};
// Page table of jobs: 8 pages of 0x800 pointers [V 0xb536d1..0xb5375c].
struct Unk_MeshInstJobTable {
    uint32_t               m_allocCtx;
    uint8_t                pad_04[4];
    uint64_t               m_count;
    int32_t                m_pageCount[8];
    Unk_MeshInstConstJob** m_pages[8];
};

void sub_0b52080(Unk_StructuredBuffer* self, void* pDevice, const uint32_t* pMemType,
                 uint64_t stride, uint64_t count, uint16_t a, const void* pInit);   // Create [N assert function]
void sub_0b52150(Unk_InstancedSubMesh* self, void* pDevice, Unk_CBufferPool* pPool, uint32_t scope,
                 uint32_t a);
void sub_0b521c0(Unk_InstancedSubMesh* self, Unk_CBufferPool* pPool, uint32_t scope);
void sub_0b52210(Unk_InstancedSubMesh* self);   // release everything
bool sub_0b52470(const Unk_InstancedSubMesh* self, int32_t techId);
void sub_0b52c20(Unk_InstancedSubMesh* self, Unk_GfxContext* pCtx, void* a2, const int32_t* pIndexes,
                 int32_t count);
// Per-instance entry read by sub_0b53160, 8 bytes [V 0xb531d0..0xb531db].
struct Unk_MeshInstEntry { bool m_visible; uint8_t pad_01[3]; int32_t m_index; };
void sub_0b53160(Unk_InstancedSubMeshDrawable* pDrawable, Unk_GfxContext* pCtx, void* a2,
                 const Unk_MeshInstEntry* pEntries, int32_t count, const uint32_t* pMask);
// Not reconstructed (DB names [N assert function strings]); parameter lists from the calls [V], types [I].
bool UpdateInstanceStructuredBuffers(Unk_InstancedSubMesh* self, Unk_GfxContext* pCtx, uint32_t techId,
                                     void* a2, const int32_t* pIndexes, int32_t count);   // 0xb527f0
void UpdateConstants(Unk_MeshInstGroup* pGroup, void* a, void* b, void* a5, void* a8,
                     Unk_DrawItemTable* pItems, int32_t start, int32_t end);               // 0xb538d0
// Callees in other TUs.  Same prototypes as the definitions where these exist.
void sub_0b2f3d0(Unk_GfxContext* pCtx, const Ndgi_VertexLayout* pLayout, void*, void*, void* const* ppBuf,
                 const uint32_t* pStrides, void*, const uint32_t* pOffsets, uint32_t count);   // TU 1312
bool sub_0b6af60(Unk_NgenMatParam* pass, Unk_GfxContext* pCtx, const Unk_NgenCbView* views, void* const* texA,
                 void* const* texB, Unk_NgenRuntimeTex* const* pRuntime, const Unk_NgenDrawState* state,
                 void* streams, void* a8, void** textures, const void* p4, void* blend);   // material.cpp
void sub_0b6b250(Unk_NgenMatParam* pass, void* pDevice, Unk_CBufferPool* pPool, uint32_t scope,
                 uint32_t a);                                                          // material.cpp
void UnregisterConstantBuffers(Unk_NgenMatParam* pass, Unk_CBufferPool* pPool, uint32_t scope);   // 0xb6b3c0
bool    sub_0b799c0(Unk_NgenMesh* mesh, uint32_t view);   // mesh.cpp (TU 1330): mesh drawn in view [I]
int32_t sub_0acb3d0(void);                                // TU 1263: technique offset of pass 8 [I]
// Draw statistics: g_1a9d720 holds 4 blocks of 0xa30 bytes and the current block index at +0x28c0
// (reached through the relro slot 0x1512b48); one 0x60-byte entry per stat slot [V 0xb52f51].
extern uint8_t g_1a9d720[];
extern bool    g_1aa0100;   // statistics enabled [I]

// ---- listen-mode.cpp (TU 1235, render-10) ----
// Listen mode.  The object lives in g_178c858 (declared uint8_t[] above for its older users; the
// TU's static initialiser constructs an Unk_ListenMode there, inlined constructor 0xa9fdda).
// Layout from the constructor 0xa9d040, the settings loader 0xa9d0c0 and the users below.
// Original class name UNRESOLVED.  Details: docs/subsystems/ndlib-render.md.
#include "unk/process-handle.h"   // Unk_ProcessHandle
struct Unk_FgInstance;            // unk/foreground.h
struct Unk_GfxContext;
struct Unk_RenderViewCtx;
struct Unk_ParticleRef;           // unk/game-object.h

// Instance list filled through sub_0acd190: count + pointers, 0x4008 bytes [V stride 0x4008,
// count reset by 0xacd193, append in 0xa9fda0].  INFERRED: capacity 0x800 from the stride.
struct Unk_FgInstanceList
{
    uint32_t        m_count;          // +0x0000 [V]
    uint32_t        pad_04;
    Unk_FgInstance* m_items[0x800];   // +0x0008 [V]
};
// Filter interface called by sub_0acd190 (TU 1265) through vtable slot 0 with
// (pOut, rdx, rcx, r8) forwarded [V 0xacd199..0xacd1a5].  Name and argument roles [I].
class Unk_FgInstanceFilter
{
public:
    virtual void Filter(Unk_FgInstanceList* pOut, uint32_t a, uint32_t b, const Unk_Vec4f* pPos) = 0;
};
// TU 1265: pOut->m_count = 0, then pFilter->Filter(pOut, a, b, pPos) (tail call) [V].
void sub_0acd190(Unk_FgInstanceList* pOut, Unk_FgInstanceFilter* pFilter, uint32_t a, uint32_t b,
                 const Unk_Vec4f* pPos);

// One screen's listen-mode settings, 0x68 bytes.  Copied whole from the settings lookup
// 0x24655172 (0xa9d0c0) and by sub_0a9d8c0.  Only touched offsets are named; roles [I]:
// +0x00..+0x0c are two distance ranges (0xa9f130), the rest are values pushed as process
// settings by ListenModeSettingsController (0xa9f600).
struct Unk_ListenModeSettings
{
    float   m_00;          // +0x00 [V] range A end   (0xa9f130 !second; max with m_08 in 0xa9d8f0)
    float   m_04;          // +0x04 [V] range A start (0xa9f130 !second; 0xa9f0f0)
    float   m_08;          // +0x08 [V] range B end   (0xa9f130 second)
    float   m_0c;          // +0x0c [V] range B start (0xa9f130 second)
    float   m_10;          // +0x10 [V] -> setting +0xc88
    uint8_t pad_14[4];
    float   m_18;          // +0x18 [V] -> setting +0xdd8
    float   m_1c;          // +0x1c [V] -> +0xddc
    float   m_20;          // +0x20 [V] -> +0xde0
    float   m_24;          // +0x24 [V] -> +0xde4
    float   m_28;          // +0x28 [V] -> +0xde8
    float   m_2c;          // +0x2c [V] -> +0xcc8
    float   m_30;          // +0x30 [V] scaled, -> +0xccc
    float   m_34;          // +0x34 [V] -> +0xce0
    float   m_38;          // +0x38 [V] -> +0xce4
    float   m_3c;          // +0x3c [V] -> +0xce8
    float   m_40;          // +0x40 [V] -> +0xcec
    float   m_44;          // +0x44 [V] -> +0xcf0
    float   m_48;          // +0x48 [V] -> +0xcf4
    float   m_4c;          // +0x4c [V] -> +0xcf8
    float   m_50;          // +0x50 [V] -> +0xcfc
    float   m_54;          // +0x54 [V] -> +0x108
    uint8_t pad_58[0x10];
};

class Unk_ListenMode   // 0x10120 bytes
{
public:
    bool                   m_enabled[2];    // +0x00000 [V] per screen; render-frame copy at sub_09b1f00() +0x174
    uint8_t                pad_002[2];
    float                  m_fade[2];       // +0x00004 [V] 1.0 at init; written by the controller (+0xc8)
    Unk_ListenModeSettings m_settings[2];   // +0x0000c [V]
    uint8_t                pad_0dc[4];
    Unk_FgInstanceList     m_lists[2];      // +0x000e0 [V] filter results (filter flag 0)
    Unk_FgInstanceList     m_lists2[2];     // +0x080f0 [V] filter results (filter flag 1)
    Unk_ProcessHandle      m_controllers[2];// +0x10100 [V] ListenModeSettingsController per screen

    Unk_ListenMode();                                                        // 0xa9d040
    void sub_0a9d0c0();                                                      // 0xa9d0c0 load settings 0x24655172 (GameInitInternal)
    void Enable(uint32_t screen);                                            // 0xa9d180 [N]
    void SetListenModeRenderSettings(uint32_t screenIndex);                  // 0xa9d210 [N]
    void Disable(uint32_t screen);                                           // 0xa9d430 [N]
    void UnsetListenModeRenderSettings(uint32_t screenIndex);                // 0xa9d4b0 [N]
    bool sub_0a9d5e0(uint32_t screen) const;                                 // 0xa9d5e0 enabled flag (game or render copy)
    void DisableInternal(uint32_t screen);                                   // 0xa9d630 [N]
    Unk_ParticleRef sub_0a9d6a0(const Unk_Vec4& pos, const Unk_Vec4& rot,
                                const uint32_t* pEffect);                    // 0xa9d6a0 spawn an effect when enabled
    void sub_0a9d8c0(const Unk_ListenModeSettings* pSettings, uint32_t screen); // 0xa9d8c0
    void sub_0a9d8f0(const Unk_FgInstanceList* pCandidates, const Unk_RenderViewCtx* pView,
                     uint32_t screen);                                       // 0xa9d8f0 fill m_lists / m_lists2
    void sub_0a9d9d0(const Unk_FgInstanceList* pCandidates, const Unk_RenderViewCtx* pView,
                     uint32_t screen);                                       // 0xa9d9d0 same, when enabled for rendering
    void sub_0a9dac0(Unk_GfxContext* pCtx, void* a2, void* a3, const uint8_t* pFrame, void* a5,
                     void* s0, void* s1, void* s2, void* s3, void* s4, void* s5, void* s6,
                     uint32_t screen);                                       // 0xa9dac0 render passes
    Unk_Vec4 sub_0a9f0f0() const;                                            // 0xa9f0f0 (sret)
    Unk_Vec4 sub_0a9f130(uint32_t screen, bool second) const;                // 0xa9f130 (sret)
};
// Free functions of the TU (the first argument, g_178c858, is not read) [V abi].
void SetInstanceMaxDistanceMultiplier(void* pListenMode, Unk_FgInstance* pInst, float mult);  // 0xa9f1f0 [N]
// TU 1235 functions not reconstructed (render passes); prototypes from `abi` and the callers.
void sub_0a9db50(Unk_ListenMode* pThis, Unk_GfxContext* pCtx, void* a2, void* a3, const uint8_t* pFrame,
                 void* a5, void* s0, void* s1, void* s2, void* s3, void* s4, void* s5, uint32_t screen);
void sub_0a9e830(Unk_ListenMode* pUnused, Unk_GfxContext* pCtx, void* a2, void* pUnused3, void* a4,
                 void* a5);   // rdi and rcx not read [V abi]

// Callees in other TUs used by listen-mode.cpp; prototypes from `abi` and the calls.
// fg-instance.cpp (TU 1293): same getter form as sub_0afb770 (game copy, or the per-frame copy in
// a render-frame job; 'GetMeshInstanceData' assert line 0xbf).  +0xb0 bounding sphere [V 0xa9fcc3].
const uint8_t* sub_0afb7f0(Unk_FgInstance* pInst);                                // 0xafb7f0
Unk_Vec4       sub_0afc2e0(Unk_FgInstance* pInst);                                // 0xafc2e0 (sret) roles [I]
// render-view (TU 1250): returns pView +0x28; the caller reads U32 +0x50 [V 0xabb190].
const uint8_t* sub_0abb190(const Unk_RenderViewCtx* pView);                       // 0xabb190
// settings.cpp (TU 1377) 'AddProcessSetting' [N assert function string]: two 4-byte copies of one
// template; 0xbca0d0 gets int values, 0xbca190 float values here.  Priority <= 0x7d00 [V].
void sub_0bca0d0(int32_t* addr, const int32_t* value, uint32_t priority, void* pOwner, float blend);
void sub_0bca190(float* addr, const float* value, uint32_t priority, void* pOwner, float blend);
// arm.cpp (TU 725): two channels (index 0/1, signed), five floats stored at +0x1088 + index * 0xe0.
struct Unk_1622210;   // unk/sfx-process.h
void sub_070dad0(Unk_1622210* pArm, int32_t index, float a, float b, float c, float d, float e);
extern uint8_t g_1629fa8[];   // same declaration as unk/common-audio.h; floats +0x94..+0xa4 read here
// nd-effect-control.cpp (TU 794): builds the 0x1b0-byte effect request (same prototype as the
// local one in nd-drawable-object.cpp).
void sub_07b8050(void* p);

// ---- appended by o55-gmenu-1 (t1ps4 menu/menutreasurescene.cpp, TU 375) ----
// fg-draw-mgr.cpp (TU 1254), fg-instance.cpp (TU 1293), material.cpp (TU 1329),
// const-buffer-mgr.cpp (TU 1328), render-camera.cpp (TU 1240) and 0xad39f0 (TU 1269):
// not reconstructed.  Prototypes [V abi]; roles [I].
struct Unk_AnimData;   // unk/anim-layer.h
// g_17a8d00 is declared as Unk_FgDrawMgr in unk/foreground.h.
// Material list of a geometry: u16 count at +0x02, 0x28-byte entries whose first word is the
// material [V 0x2fd419..0x2fd445].
struct Unk_FgMaterialEntry { void* m_pMaterial; uint8_t pad_08[0x20]; };
struct Unk_FgMaterialList  { uint16_t m_00; uint16_t m_numEntries; uint32_t pad_04; Unk_FgMaterialEntry* m_pEntries; };
// Geometry record: anim-layer.h's sub_09cb590 result, and FgInstance +0x190 [V 0x2fd35f, 0x2fd40e].
struct Unk_FgGeometry { uint8_t pad_00[0x18]; Unk_FgMaterialList* m_pMaterials; };
// Object at FgInstance +0x288 ('m_meshInstance.GetNumBones()' [N], u32 at +0x50 [V 0x3012af]).
struct Unk_FgMeshInstance { uint8_t pad_00[0x50]; uint32_t m_numBones; };
// Per-instance data returned by sub_0afb770 [V 0x30127f..0x30129a, 0x2fd357, 0x301122].
struct Unk_FgInstanceData
{
    uint8_t   pad_00[0x10];
    Unk_Mat44 m_xform;       // +0x10 [V 0x301122] [I role]
    uint8_t   pad_50[0x60];
    Unk_Vec4  m_b0;          // +0xb0 [V 0x2fd357]
    uint8_t   pad_c0[0x10];
    uint32_t  m_numBones;    // +0xd0 [V 0x30128e] (SetBones)
    uint8_t   pad_d4[0xa];
    bool      m_de;          // +0xde [V 0x30129a] (SetBones)
    uint8_t   pad_df[0x31];
    void*     m_pBones;      // +0x110 [V 0x30127f] (SetBones)
};
// FgInstance [N: class name in assert text 'FgInstance::kHasPmInstanceParameters'; inline
// SetBones from '../../shared/src\ndlib/render/interface/fg-instance.h'].
struct FgInstance
{
    void SetBones(void* pBones, uint32_t numBones, bool b);   // 0x301260 (copy emitted in TU 375)

    uint8_t             pad_000[0x190];
    Unk_FgGeometry*     m_pGeo;          // +0x190 [V 0x2fd40e]
    uint32_t            m_flags;         // +0x198 [V] |= 2 (0x2fd9bf), |= 0x1000 (0x2fd340)
    uint8_t             pad_19c[0xec];
    Unk_FgMeshInstance* m_288;           // +0x288 [V 0x3012a3] 'm_meshInstance' [N]; NULL => 0 bones
};
// 0x1c-byte result of sub_0ad39f0 (sret), copied whole [V 0x30121d].
struct Unk_FgDrawResult { uint32_t m[7]; };

FgInstance*         AllocateInstance(void* pMgr, Unk_AnimData* pAnim);                  // 0xac0940 [N curated]
void                sub_0ac0cb0(void* pMgr, FgInstance* pInst, Unk_AnimData* pAnim, bool b);   // 0xac0cb0 [I] release
void                sub_0ac0e80(void* pMgr, FgInstance* pInst, Unk_AnimData* pAnim);    // 0xac0e80
void                sub_0afb220(FgInstance* pInst, Unk_AnimData* pAnim, Unk_FgGeometry* pGeo, uint64_t prototypeId);   // 0xafb220
Unk_FgInstanceData* sub_0afb770(FgInstance* pInst);                                     // 0xafb770
void                sub_0b62040(Unk_ConstBuffer40* pCb, uint32_t a, uint32_t b);        // 0xb62040
void                sub_0b6c010(void* pMaterial, Unk_ConstBuffer40* pCb, uint32_t c);   // 0xb6c010
void                sub_0b6bf30(void* pMaterial, void* p, Unk_ConstBuffer40* pCb, uint32_t c, uint32_t d);   // 0xb6bf30
void                SetupCamera(Unk_RenderCamera* pCam, const Unk_Vec4f* pPos, const Unk_Vec4f* pDir, bool b,
                                float nearDist, float farDist, float fov, float aspect);   // 0xaab190 [N curated]
// rsi and rcx are never read by the callee [V abi]; ppInstances points to `count` instances.
Unk_FgDrawResult    sub_0ad39f0(void* a1, Unk_RenderCamera* pCam, void* a3, FgInstance* const* ppInstances,
                                uint32_t count, float f, Unk_ConstBuffer40* pCb);           // 0xad39f0
// TU 1190 (no path; callers include UpdateBackgroundsForRendering), not reconstructed.
// sub_0a60780 clears a 0xe18-byte list (16 bytes at +0, 0xe00 bytes at +0x18) [V 0xa60780];
// sub_0a60830 links pObj (+0x88 / +0x90 links) into head 0 or 1 (kind) of the list [V 0xa60830].
void                sub_0a60780(void* pList);                                          // 0xa60780
void                sub_0a60830(void* pList, void* a, void* pObj, uint32_t kind, void* b, int32_t* pOut);   // 0xa60830

// render-camera.cpp (TU 1240) 0xaaae10, not reconstructed: bool test of the world point *pPos against
// the camera's planes (vmovmskps loop over plane entries) [V abi: rdi camera, rsi point, al result]; role
// [I] point inside the view.  Called by interactable.cpp vf_c8 (appended by o55-gint-4).
bool sub_0aaae10(const void* pCam, const Unk_Vec4* pPos);

// ===========================================================================
// gui/nd-hud.cpp (TU 1289) and gui/hud-quad.cpp (TU 1290) entry points used by the game HUD
// elements (t1ps4/src/game/render/gui/).  Appended by o55-ghud-1.
// ===========================================================================
// hud-quad.cpp (reconstructed there; same prototypes).
void sub_0af8000(Unk_HudQuad* pQuad, const Unk_HudVec2* p0, const Unk_HudVec2* p1,
                 const Unk_Vec4f* top, const Unk_Vec4f* bottom, const Unk_HudVec2* uv0,
                 const Unk_HudVec2* uv1, const Unk_Vec4f* color1);                    // 0xaf8000
void sub_0af8800(Unk_HudTextures* t, void* tex0, void* tex1, void* tex2, void* tex3);   // 0xaf8800
void sub_0af9630(Unk_HudQuadState* pState, Unk_HudTexRef ref, const Unk_HudQuad* pQuad);   // 0xaf9630
// nd-hud.cpp, not reconstructed.  sub_0af54e0(id, flag) returns a texture reference in
// (rax, edx): rax = id | flag << 32 (flag forced to 1 when the first lookup fails), edx = an
// index from sub_0afe0f0 or -1 [V 0xaf54e0].  Unk_HudTexRef carries it (m_table holds the
// packed id, not a pointer here).  Roles INFERRED.
Unk_HudTexRef sub_0af54e0(uint32_t id, uint32_t flag);                                 // 0xaf54e0
// Variadic text draw: (pBatch == NULL, text style (0x30 bytes, +0x08 float, +0x10 u32,
// +0x2c byte read), position, format, alpha, ...) [V 0xaf48c0: xmm0 named, xmm1..7 and
// r8/r9 spilled to the va area].  Roles INFERRED.
struct Unk_HudTextStyle { uint8_t m[0x30]; };
void sub_0af48c0(bool noBatch, const Unk_HudTextStyle* pStyle, const Unk_HudVec2* pPos,
                 const char* fmt, float alpha, ...);                                   // 0xaf48c0
// Marks the HUD elements whose +0x08 word equals `mask` as changed (+0x0c = 1, +0x18 = frame
// unless +0x10 == 1) after or-ing the mask into pHud +0x08 [V 0xaf4740].  Roles INFERRED.
void sub_0af4740(void* pHud, uint32_t mask);                                           // 0xaf4740
// HUD element base: 0x40 bytes [V ctors 0x6169f0, 0x63cdd0 store +0x08..+0x1f and +0x30];
// nine vtable slots [V vtable 0x14c7b28].  Slots 4, 5, 7 are empty bodies in TU 608 (0x615d00,
// 0x615d10, 0x615d30), slot 8 is 0xaf46e0 (bool).  Name INFERRED from nd-hud.cpp.
class Unk_NdHudElement
{
public:
    Unk_NdHudElement() { m_1c = 0; }   // INFERRED: the shared part of the inlined ctors
    virtual ~Unk_NdHudElement() {}
    virtual void vf_10();
    virtual void Draw(void* pBatch);   // slot 3 ('Draw' assert function name in 0x615d50)
    virtual void vf_20();
    virtual void vf_28();
    virtual void vf_30();
    virtual void vf_38();
    virtual bool vf_40();              // 0xaf46e0

    uint32_t  m_08;   // +0x08 [V] element mask compared by sub_0af4740 / -1 tested by 0xaf46e0
    uint32_t  m_0c;   // +0x0c [V] set to 1 by sub_0af4740
    uint32_t  m_10;   // +0x10 [V]
    uint32_t  m_14;   // +0x14 [V]
    int32_t   m_18;   // +0x18 [V] frame (sub_0af4740)
    uint32_t  m_1c;   // +0x1c [V] 0
    uint8_t   pad_20[0x10];
    Unk_Vec4f m_30;   // +0x30 [V] {1, 1, 1, 1} in both ctors
};
// Display-wide HUD alpha [I] (.data float read by the HUD element draws, 0x615d84).
extern float g_1526220;

// ===========================================================================
// Used by t1ps4/src/game/render/screen-shot-ctrl.cpp (TU 605).  Appended by o55-ghud-1.
// ===========================================================================
// The cubemap set being captured [V 0x60ecd3, 0x60f03f: count +0, entries +8 stride 0x18].
extern Unk_CubemapSet* g_17aaa28;
// Screen-shot state block in .bss: +0x00 i32 current cube face (-1 when none) [V 0x60edcd,
// 0x60ed67]; +0x2a0 a 16-byte position [V 0x60f316].  Roles INFERRED.
extern uint8_t g_17aa770[];
// cubemap-set.cpp (TU 1259), not reconstructed: called with the set and sub_0b3a610() when a
// cubemap capture ends [V 0x60ece6].  Role INFERRED.
void sub_0ac6fc0(Unk_CubemapSet* pSet, void* pDevice);   // 0xac6fc0

// Appended by o55-gply-12 (player/player-move-mode.cpp, TU 468): listen-mode.cpp (TU 1235), not
// reconstructed; called on g_178c858 with 0 [V 0x476465, 0x4764ca].  Second argument 32-bit [V abi].
void sub_0a9d180(void* pListenMode, uint32_t a);   // 0xa9d180
void Disable(void* pListenMode, uint32_t a);       // 0xa9d430 [N DB name]

// ===========================================================================
// TU 614 (path-less, src/unsorted/tu_0614.cpp, 0x61cc80..0x61cea8).  Appended by o55-gunk-5.
// ===========================================================================
// Listener interface of Unk_14c7ce0: abstract base, vtable 0x14c7948 (three slots, no
// destructor slot) [V relptrs 0x14c7930..0x14c7940 of the derived vtable 0x14c7920].  Its inlined
// constructor in fullscreen-effects.cpp registers the object with sub_061cda0()->vf_00(this)
// [V 0x6093e1].  The int argument is sign-extended by the listener [V 0x60cc81].  Roles INFERRED.
class Unk_14c7948
{
public:
    virtual void vf_00(int32_t a) = 0;   // +0x00 called by Unk_14c7ce0::vf_08
    virtual void vf_08(int32_t a) = 0;   // +0x08 called by Unk_14c7ce0::vf_10
    virtual void vf_10(int32_t a) = 0;   // +0x10 called by Unk_14c7ce0::vf_18
};
// Fixed list of up to 32 listeners, vtable 0x14c7ce0 (four slots, no destructor) [V 0x61cdbe].
// The single instance is the function-local static of sub_061cda0 at 0x1600118 (0x110 bytes:
// its guard follows at 0x1600228).  Add does not check the bound [V 0x61cc80].
class Unk_14c7ce0
{
public:
    Unk_14c7ce0() : m_count(0) {}             // [V 0x61cdd7: only +0x08 stored]
    virtual void vf_00(Unk_14c7948* p);       // +0x00 0x61cc80 append
    virtual void vf_08(int32_t a);            // +0x08 0x61cc90 every listener's vf_00(a)
    virtual void vf_10(int32_t a);            // +0x10 0x61cce0 vf_08(a), unless g_1524a70 +0x08 says so
    virtual void vf_18(int32_t a);            // +0x18 0x61cd40 vf_10(a), same test

    uint32_t     m_count;                     // +0x08 [V]
    Unk_14c7948* m_items[32];                 // +0x10 [V] (bound from the guard address)
};
Unk_14c7ce0* sub_061cda0();                   // 0x61cda0 instance getter (hud.cpp, fullscreen-effects.cpp)
// HUD element created by hud.cpp [V 0x611fc9: new(0x40) then the constructor], vtable 0x14c7c88
// (nine slots; +0x20..+0x40 are the base's 0x615d00..0x615d30 / 0xaf46e0).  Draw only calls
// sub_061cda0()->vf_10(0).  Role INFERRED.
class Unk_14c7c88 : public Unk_NdHudElement
{
public:
    Unk_14c7c88();                            // 0x61ce50
    virtual ~Unk_14c7c88();                   // 0x61ce80; D0 0x61ce90
    virtual void vf_10();                     // 0x61cea0
    virtual void Draw(void* pBatch);          // 0x61cdf0
};

// ---- ndgi-orbis-device.cpp (TU 1313, o55-ndgi-1) ----
// Side table of g_1973990 (definitions in ndgi-orbis.cpp, TU 1311), called through handles.
void     sub_0b2de20(const void* p, uint32_t value);
uint32_t sub_0b2de60(const void* p);
void     sub_0b2dea0(const void* p, int16_t slot);

#endif // UNK_RENDER_H
