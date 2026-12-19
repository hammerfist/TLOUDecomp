// shared/src/ndlib/render/util/screen-shot.cpp (TU 1350, 0xba1af0..0xba469b, 51 functions;
// all reconstructed here).  Reconstruction by render-1; 0xba1d30, 0xba2080, 0xba2290 and
// 0xba2d00 by render-30.  Path from the assert file string.
//
// The screen-shot controller ScreenShotAct (one instance, g_1a7b960) and its pixel buffer.
// Requests set a directory / file name and a "pending" flag:
//   * TakeAScreenShot      screenshot/shot_<time>, continuous_shot/<time>/<n>, or a script name
//   * sub_0ba3d00          cubemap/[tmp/] <face name> (PosX .. NegZ)
//   * sub_0ba3e50          videoshot/video_<time>_vNNN_hNNN
//   * sub_0ba40c0/4160     hi-res tiles (hirezN) and stereo eyes (left / right) under tmp
//   * sub_0ba4310          textureshot_<time>_<buffer name>
// RenderFrameJob then calls sub_0ba3070: the frame is read back from the GPU (sub_0ba2d00,
// not reconstructed) and written by sub_0ba31f0 ('DumpFrame') as raw, bmp, tga, png, jpg,
// "server" hand-off or OpenEXR half-float (DumpFloat16Image, inlined; double-buffered
// asynchronous writes of 256 KB).  sub_0ba3bf0 / sub_0ba3c80 run the stitch steps of the
// writers (hi-res tiles, stereo pairs).
//
// Also here: CameraControlScreenShot (a CameraControl subclass, 0x240 bytes, type record
// g_1a7ba10) and its configuration "kCameraScreenShot" (priority 4).
//
// Names with image evidence: TakeAScreenShot, DumpFrameRaw, AllocBuffer, DisposeBuffer
// (function-name strings); DumpFrame, DumpFloat16Image, Valid, PixelByteSize and the buffer
// field names (assert text); ScreenShotAct (writer messages); CameraControlScreenShot,
// kCameraScreenShot (registration strings).
//
// render-30: CameraControlScreenShot's Start (vf_188, with its out-of-line tail 0xba2080) aims
// at a point in front of the render camera and stores distance and angles; vf_1b8 places the
// camera for hi-res tile g_1a7b960.m_0c on a sphere around that point.  sub_0ba2d00 is the
// GPU read-back (copy-texture-to-buffer-ctxt).
// Types: unk/render.h (ScreenShotAct, Unk_ScreenShotBuffer), unk/camera.h.
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <math.h>
#include <time.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/startup.h"       // g_1524a70, PushAllocator, PopAllocator, sub_0c812c0, messages
#include "unk/msg.h"           // ScopedTempAllocator
#include "unk/corelib-memory.h"   // sub_0c7cfe0, sub_0c7e290, sub_0c81070
#include "unk/ndlib-io.h"      // Unk_FileSystem, sub_0a4ea40, settings setters
#include "unk/level.h"         // g_181a770
#include "unk/ndlib-util.h"    // StringToStringId
#include "unk/camera.h"
#include "unk/render.h"

void* operator new(size_t size);          // 0xc81010
void  operator delete(void* p) noexcept;  // 0xc81050
void* operator new[](size_t size);        // 0xc81030
inline void* operator new(size_t, void* p) noexcept { return p; }

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/util/screen-shot.cpp";

// @func 0x00ba1af0 sym=_ZL11sub_0ba1af0PcmPKcz
// @func 0x00ba1bb0 sym=_ZL11sub_0ba1bb0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0ba1af0, sub_0ba1bb0)

// ---------------------------------------------------------------------------
// Helpers for the settings block g_181a770 (offsets [V] at the uses below).
// ---------------------------------------------------------------------------
static inline int32_t SettingI32(uint32_t off) { return *(const int32_t*)(g_181a770 + off); }
static inline bool    SettingB(uint32_t off)   { return g_181a770[off] != 0; }

// Base directory strings inside the game interface object (+0x118 / +0x918 / +0x518 /
// +0xd18) [V 0xba24fa, 0xba2501, 0xba2cc0, 0xba2a7c].
static inline const char* GameIfaceString(uint32_t off)
{
    return (const char*)g_1524a70.field_00 + off;
}

// Bytes per pixel of formats 1..5 (.rodata 0x11865a0).
static const int32_t kPixelByteSize[5] = { 4, 4, 8, 16, 12 };

static inline int32_t PixelByteSizeOf(int32_t format)
{
    const int32_t index = (int32_t)((uint32_t)format - 1);
    if ((uint32_t)index > 4)
        return -1;
    return kPixelByteSize[index];
}

// Inlined 'buffer.Valid()' (out-of-line copy 0xba26e0).
static inline bool BufferValid(const Unk_ScreenShotBuffer& b)
{
    return b.m_format != 0 && b.m_width != 0 && b.m_height != 0 && b.m_stride != 0 &&
           b.m_pBuffer != NULL;
}

// Inlined pixel address (out-of-line copy 0xba2970).  The bounds tests accept x == width
// and y == height (jb, not jbe): kept as compiled.
static inline uint8_t* PixelAddress(const Unk_ScreenShotBuffer& b, uint32_t x, uint32_t y)
{
    if (b.m_pBuffer == NULL || b.m_width < x || b.m_height < y)
        return NULL;
    return b.m_pBuffer + (uint32_t)(b.m_stride * y) + (uint32_t)(PixelByteSizeOf(b.m_format) * x);
}

// @func 0x00ba1cd0
// "%04d%02d%02d_%02d%02d%02d" of the current UTC time.  Inlined into every caller in this TU.
void sub_0ba1cd0(char* pOut)
{
    time_t now;
    time(&now);
    const struct tm* t = gmtime(&now);
    sprintf(pOut, "%04d%02d%02d_%02d%02d%02d", t->tm_year + 1900, t->tm_mon + 1, t->tm_mday,
            t->tm_hour, t->tm_min, t->tm_sec);
}

// ---------------------------------------------------------------------------
// CameraControlScreenShot.  File-local: no other TU touches the class (its vtable 0x14f1f80
// and factory are referenced only from here).  Slots +0x188 (0xba1d30) and +0x1b8
// (0xba2290) override the parent (render-30).  The members start in the tail padding of
// CameraControl (+0x1cc) [V 0xba1dbf]; angles in radians.
// ---------------------------------------------------------------------------
class CameraControlScreenShot : public CameraControl
{
public:
    CameraControlScreenShot() {}                                        // inlined into the factory
    virtual ~CameraControlScreenShot();                                 // 0xba2400 / 0xba2410
    virtual Unk_CameraBlend vf_188(const Unk_CameraStartInfo& info);    // 0xba1d30
    virtual Unk_CameraLocation vf_1b8(const Unk_CameraLocation& loc);   // 0xba2290

    void sub_0ba2080();   // 0xba2080 (no callers; inlined into vf_188)

    float    m_1cc;   // +0x1cc [V] camera height (y of the render camera position)
    float    m_1d0;   // +0x1d0 [V] 2 pi / setting +0x12c
    float    m_1d4;   // +0x1d4 [V] asin angle, + pi when the z test fails
    float    m_1d8;   // +0x1d8 [V] horizontal distance to the target
    float    m_1dc;   // +0x1dc [V] yaw step per tile (setting +0x138 / +0x13c, degrees)
    float    m_1e0;   // +0x1e0 [V] pitch step per tile (setting +0x130 / +0x134, degrees)
    float    m_1e4;   // +0x1e4 [V] distance to the target
    U8       pad_1e8[8];
    Unk_Vec4 m_1f0;   // +0x1f0 [V] start angles (yaw, pitch - half the vertical range, 0, 0)
    Unk_Vec4 m_200;   // +0x200 [V] (yaw, pitch, 0, 0)
    Unk_Vec4 m_210;   // +0x210 [V] target
    float    m_220;   // +0x220 [V] target x, y, z again
    float    m_224;
    float    m_228;
    U8       pad_22c[0x240 - 0x22c];
};
static_assert(sizeof(CameraControlScreenShot) == 0x240, "CameraControlScreenShot size");

// Target of the render camera at setting +0x118 along its direction; distance and angles of
// the camera seen from it; the tile steps (shared tail of vf_188 and sub_0ba2080).  The five
// sin / cos results that are discarded are kept as calls (as compiled).
static inline void ScreenShotCam_Aim(CameraControlScreenShot* self)
{
    const Unk_RenderCamera* pCam = (const Unk_RenderCamera*)sub_0aa82a0(0);
    const __m128 pos = UnkR_Load(pCam->m_230);
    const __m128 target = _mm_add_ps(pos, _mm_mul_ps(_mm_set1_ps(*(const float*)(g_181a770 + 0x118)),
                                                     UnkR_Load(pCam->m_220)));
    const __m128 d = _mm_sub_ps(pos, target);
    self->m_210 = target;
    self->m_220 = _mm_cvtss_f32(target);
    self->m_224 = _mm_cvtss_f32(_mm_shuffle_ps(target, target, 0x55));
    self->m_228 = _mm_cvtss_f32(_mm_shuffle_ps(target, target, 0xaa));
    const __m128 sq = _mm_mul_ps(d, d);
    const __m128 pairs = _mm_add_ps(sq, _mm_permute_ps(sq, 0x39));
    // Q14: swapped-pair sum order (as UnkV_HSum3P) [V 0xba20f9].
    const __m128 lenSq = UnkV_Splat0(_mm_add_ps(_mm_permute_ps(sq, 0x4e), pairs));
    const __m128 r = UnkV_RsqrtNR(lenSq);
    self->m_1e4 = _mm_cvtss_f32(_mm_and_ps(_mm_mul_ps(lenSq, r), _mm_cmple_ps(_mm_set1_ps(1.17549435e-38f), lenSq)));
    const __m128 n = _mm_mul_ps(d, r);
    const float ny = _mm_cvtss_f32(_mm_movehdup_ps(n));
    const float yaw = atan2f(_mm_cvtss_f32(_mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(n), 1))), _mm_cvtss_f32(n));
    const float pitch = acosf(_mm_cvtss_f32(_mm_min_ss(_mm_max_ss(_mm_set_ss(ny), _mm_set_ss(-1.0f)), _mm_set_ss(1.0f))));
    self->m_200 = _mm_setr_ps(yaw, pitch, 0.0f, 0.0f);
    (void)cosf(yaw);
    (void)sinf(_mm_cvtss_f32(_mm_shuffle_ps(self->m_200.m, self->m_200.m, 0x55)));
    (void)cosf(_mm_cvtss_f32(_mm_shuffle_ps(self->m_200.m, self->m_200.m, 0x55)));
    (void)sinf(_mm_cvtss_f32(self->m_200.m));
    (void)sinf(_mm_cvtss_f32(_mm_shuffle_ps(self->m_200.m, self->m_200.m, 0x55)));
    const float range = *(const float*)(g_181a770 + 0x130);
    const float kDegToRad = 0.0174532924f;
    const __m128 a = self->m_200.m;
    const __m128 lowered = _mm_sub_ps(_mm_permute_ps(a, 0x55), _mm_set1_ps(range * 0.5f * kDegToRad));
    self->m_1f0 = _mm_blend_ps(a, lowered, 2);
    self->m_1dc = *(const float*)(g_181a770 + 0x138) / (float)SettingI32(0x13c) * kDegToRad;
    self->m_1e0 = range / (float)SettingI32(0x134) * kDegToRad;
    sub_0748060(self->m_screenIndex)->field_e8 |= 8;
    self->m_flags &= ~0x20000u;   // byte +0x42 &= ~2 [V 0xba206c]
}

// @func 0x00ba2400
// @func 0x00ba2410 sym=_ZN23CameraControlScreenShotD0Ev
CameraControlScreenShot::~CameraControlScreenShot()
{
}

// @func 0x00ba1d30
// Start: the base part, then the horizontal set-up (target at max(0.01, setting +0x118)),
// then ScreenShotCam_Aim.
Unk_CameraBlend CameraControlScreenShot::vf_188(const Unk_CameraStartInfo& info)
{
    Unk_CameraBlend blend = sub_0742b10(info);
    const float dist = _mm_cvtss_f32(_mm_max_ss(_mm_set_ss(0.01f), _mm_set_ss(*(const float*)(g_181a770 + 0x118))));
    const Unk_RenderCamera* pCam = (const Unk_RenderCamera*)sub_0aa82a0(0);
    const __m128 pos = UnkR_Load(pCam->m_230);
    const __m128 target = _mm_add_ps(pos, _mm_mul_ps(_mm_set1_ps(dist), UnkR_Load(pCam->m_220)));
    const __m128 d = _mm_sub_ps(target, pos);
    const float dz = _mm_cvtss_f32(_mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(d), 1)));
    const float dx = _mm_cvtss_f32(d);
    const float hDist = sqrtf(dx * dx + dz * dz);
    m_1d8 = hDist;
    m_1cc = _mm_cvtss_f32(_mm_shuffle_ps(pos, pos, 0x55));
    m_1d0 = 6.28318548f / (float)SettingI32(0x12c);
    const __m128 back = _mm_sub_ps(pos, target);
    m_1d4 = asinf(_mm_cvtss_f32(_mm_mul_ps(back, UnkV_RecipNR(_mm_set1_ps(hDist)))));
    const float tz = _mm_cvtss_f32(_mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(target), 1)));
    const float pz = _mm_cvtss_f32(_mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(pos), 1)));
    if (fabsf(cosf(m_1d4) * hDist + tz - pz) > 0.001f) {
        m_1d4 += 3.14159274f;
        (void)cosf(m_1d4);   // result unused (as compiled)
    }
    ScreenShotCam_Aim(this);
    return blend;
}

// @func 0x00ba2080
// Out-of-line copy of the tail of vf_188 (ScreenShotCam_Aim).
void CameraControlScreenShot::sub_0ba2080()
{
    ScreenShotCam_Aim(this);
}

// @func 0x00ba2290
// Location of tile g_1a7b960.m_0c (column = index % setting +0x13c, row = index / it): the
// yaw wrapped below 2 pi, a point on the sphere of radius m_1e4 around the target, looking
// at the target.  The `loc` argument is not read; the target's w lane repeats its y
// [V 0xba23d7].
Unk_CameraLocation CameraControlScreenShot::vf_1b8(const Unk_CameraLocation& loc)
{
    (void)loc;
    const uint32_t perRow = (uint32_t)SettingI32(0x13c);
    const uint32_t index = (uint32_t)g_1a7b960.m_0c;
    const __m128 start = m_1f0.m;
    float yaw = _mm_cvtss_f32(start) + (float)(int32_t)(index % perRow) * m_1dc;
    const float pitch = _mm_cvtss_f32(_mm_movehdup_ps(start)) + (float)(int32_t)(index / perRow) * m_1e0;
    while (yaw >= 6.28318548f)
        yaw += -6.28318548f;
    const float cy = cosf(yaw);
    const float a = sinf(pitch) * cy;
    const float cp = cosf(pitch);
    const float sy = sinf(yaw);
    const float b = sinf(pitch) * sy;
    const __m128 dir = _mm_setr_ps(a, cp, b, 0.0f);
    const Unk_Vec4 pos = _mm_add_ps(_mm_mul_ps(dir, _mm_set1_ps(m_1e4)), m_210.m);
    const Unk_CamPoint target = _mm_setr_ps(m_220, m_224, m_228, m_224);
    return Unk_CameraLocation(pos, target);
}

// @func 0x00ba2430 sym=_ZL35CameraControlScreenShot_TypeFactoryPvS_
// Name: DB 'CameraControlScreenShot::$TypeFactory' [string-evidence].
__attribute__((used)) static void* CameraControlScreenShot_TypeFactory(void* a, void* pMem)
{
    (void)a;
    if (pMem == NULL)
        pMem = operator new(0x240);
    return new (pMem) CameraControlScreenShot;
}

// ---------------------------------------------------------------------------
// ScreenShotAct
// ---------------------------------------------------------------------------

// @func 0x00ba2470 sym=_ZN13ScreenShotActC2Ev
// No caller; the same code is inlined into the static initialiser for g_1a7b960.
// +0x18..+0x1f are not initialised.
ScreenShotAct::ScreenShotAct()
    : m_00(-1), m_04(0), m_08(0), m_0c(0), m_10(false), m_11(false), m_12(false), m_13(false),
      m_14(0), m_20(NULL), m_pSnapshotPathName(NULL), m_30(NULL), m_38(NULL), m_40(NULL),
      m_48(NULL), m_50(NULL), m_58(NULL), m_60(NULL), m_68(NULL)
{
    for (int i = 0; i < 4; ++i)
        for (int j = 0; j < 4; ++j)
            m_70[i][j] = (i == j) ? 1.0f : 0.0f;
}

// @func 0x00ba24e0
const char* sub_0ba24e0()
{
    if (SettingB(0xe7))
        return GameIfaceString(0x118);
    return GameIfaceString(0x918);
}

// @func 0x00ba2510
void ScreenShotAct::sub_0ba2510(const int32_t* pId, uint32_t bufferSize)
{
    Unk_AllocContext context;
    context.field_00 = 0x36;
    PushAllocator(&context, "", 0, "");
    m_20                = new char[bufferSize];
    m_pSnapshotPathName = new char[bufferSize];
    m_40                = new char[bufferSize];
    m_48                = new char[bufferSize];
    m_50                = new char[bufferSize];
    m_30                = new char[bufferSize];
    m_38                = new char[bufferSize];
    m_58                = new char[bufferSize];
    m_60                = new char[bufferSize];
    m_68                = new char[bufferSize];
    m_1e = false;
    m_1c = false;
    m_1d = false;
    m_18 = 0;
    char stamp[256];
    sub_0ba1cd0(stamp);
    strcpy(g_1a7b960.m_60, stamp);   // the global instance, not `this` [V 0xba2625]
    m_00 = *pId;
    PopAllocator();
}

// @func 0x00ba2660
void ScreenShotAct::sub_0ba2660(const char* s)
{
    strcpy(m_60, s);
}

// ---------------------------------------------------------------------------
// Unk_ScreenShotBuffer
// ---------------------------------------------------------------------------

// @func 0x00ba2670
void sub_0ba2670(Unk_ScreenShotBuffer* pBuf)
{
    memset(pBuf, 0, 0x19);
}

// @func 0x00ba2680
void sub_0ba2680(Unk_ScreenShotBuffer* pBuf, uint8_t* pData, int32_t format, uint32_t width,
                 uint32_t height, uint32_t stride)
{
    pBuf->m_pBuffer = pData;
    pBuf->m_owned   = false;
    pBuf->m_format  = format;
    pBuf->m_width   = width;
    pBuf->m_height  = height;
    if (stride == 0)
        stride = PixelByteSizeOf(format) * width;
    pBuf->m_stride = stride;
}

// @func 0x00ba26c0
int32_t sub_0ba26c0(int32_t format)
{
    return PixelByteSizeOf(format);
}

// @func 0x00ba26e0
bool sub_0ba26e0(const Unk_ScreenShotBuffer* pBuf)
{
    return BufferValid(*pBuf);
}

// @func 0x00ba2710
void Unk_ScreenShotBuffer::AllocBuffer()
{
    if (m_owned)
    {
        RECON_ASSERT(false, "false", s_file, "AllocBuffer", 0x13e);
        return;
    }
    RECON_ASSERT(m_format != kScreenShotPixelFormatUndefined,
                 "m_format != kScreenShotPixelFormatUndefined", s_file, "AllocBuffer", 0x129);
    RECON_ASSERT(m_width != 0, "m_width != 0", s_file, "AllocBuffer", 0x12a);
    RECON_ASSERT(m_height != 0, "m_height != 0", s_file, "AllocBuffer", 0x12b);
    RECON_ASSERT(m_stride != 0, "m_stride != 0", s_file, "AllocBuffer", 0x12c);

    const int32_t size = (int32_t)(m_height * m_stride);
    Unk_AllocContext context;
    context.field_00 = 8;
    uint8_t* pNew = new (&context, 16) uint8_t[size];   // cmp -2 / cmovg: signed count clamp
    if (m_pBuffer != NULL)
        memcpy(pNew, m_pBuffer, size);
    m_pBuffer = pNew;
    m_owned   = true;
}

// @func 0x00ba28b0
void Unk_ScreenShotBuffer::DisposeBuffer()
{
    if (!m_owned)
        return;
    uint8_t* const pCharBuf = m_pBuffer;
    Unk_AllocContext context;   // Q14: one slot shared by both branches, as in the original frame
    if (pCharBuf != NULL)
    {
        sub_0c7cfe0("", 0, "");
        context.field_00 = 8;
        sub_0c7e290(&context);
        sub_0c81070(pCharBuf);
    }
    else
    {
        // The assert sits in the NULL branch; the allocator calls still run.
        RECON_ASSERT(pCharBuf != NULL, "pCharBuf != NULL", s_file, "DisposeBuffer", 0x148);
        sub_0c7cfe0("", 0, "");
        context.field_00 = 8;
        sub_0c7e290(&context);
    }
    m_pBuffer = NULL;
    m_owned   = false;
}

// @func 0x00ba2970
uint8_t* sub_0ba2970(const Unk_ScreenShotBuffer* pBuf, uint32_t x, uint32_t y)
{
    return PixelAddress(*pBuf, x, y);
}

// ---------------------------------------------------------------------------
// Requests
// ---------------------------------------------------------------------------

// @func 0x00ba29c0
void ScreenShotAct::sub_0ba29c0(const char* dir, const char* name)
{
    if (dir != NULL && m_38 != NULL)
        strcpy(m_38, dir);
    if (name != NULL && m_30 != NULL)
        strcpy(m_30, name);
}

// @func 0x00ba2a00
void ScreenShotAct::TakeAScreenShot(bool useScriptName)
{
    RECON_ASSERT(m_pSnapshotPathName != NULL, "m_pSnapshotPathName", s_file, "TakeAScreenShot", 0x16a);
    m_14 = SettingI32(0x100);
    if (useScriptName && (m_38 != NULL || m_30 != NULL))
    {
        sprintf(m_pSnapshotPathName, "%s/%s", GameIfaceString(0xd18), m_38);
        memcpy(m_20, m_30, strlen(m_30) + 1);
    }
    else if (SettingB(0xe1))
    {
        // Continuous shots: a new directory when the counter is 0.
        if (SettingI32(0x108) == 0)
        {
            char stamp[256];
            sub_0ba1cd0(stamp);
            sprintf(m_pSnapshotPathName, "%s/continuous_shot/%s", sub_0ba24e0(), stamp);
        }
        sprintf(m_20, "%06d", SettingI32(0x108));
    }
    else
    {
        sprintf(m_pSnapshotPathName, "%s/screenshot", sub_0ba24e0());
        char stamp[256];
        sub_0ba1cd0(stamp);
        sprintf(m_20, "shot_%s", stamp);
    }
    m_13 = true;
}

// @func 0x00ba2c30
void ScreenShotAct::sub_0ba2c30(const char* s)
{
    strcpy(m_40, s);
}

// @func 0x00ba2c40
void ScreenShotAct::sub_0ba2c40(bool first)
{
    if (sub_0aebc70((const Unk_RenderOptions*)g_181a770))
        return;
    // Q14: Keep a separate copy for each source string.
    if (first)
        strcpy(m_40, m_48);
    else
        strcpy(m_40, m_50);
}

// @func 0x00ba2c80
void ScreenShotAct::sub_0ba2c80(const char* s)
{
    strcpy(m_48, s);
}

// @func 0x00ba2c90
void ScreenShotAct::sub_0ba2c90(const char* s)
{
    strcpy(m_50, s);
}

// @func 0x00ba2ca0
void ScreenShotAct::sub_0ba2ca0(const char* s)
{
    strcpy(m_58, s);
}

// @func 0x00ba2cb0
void ScreenShotAct::sub_0ba2cb0()
{
    m_14 = 2;
    strcpy(m_pSnapshotPathName, GameIfaceString(0x518));
    strcpy(m_20, "SCREENSHOT");
    m_13 = true;
}

// ---------------------------------------------------------------------------
// Per-frame processing (RenderFrameJob)
// ---------------------------------------------------------------------------

// @func 0x00ba2d00
// Read colour target `renderTarget` back into *pOut on a private context
// 'copy-texture-to-buffer-ctxt': a multi-sampled source (byte +0x08 of its descriptor != 1)
// is first copied to a single-sampled texture; formats 2 / 6 / 0xa / 0x1c, 0x1d, 0x1e give
// pixel formats 4 / 5 / 3 / 2; a staging texture is copied, the context submitted and waited
// for (label), and the data finalised into a 16-aligned buffer of height * stride bytes.
// sub_0b32ac0 and sub_0b30850 are empty functions (their arguments are set up but not part of
// the declared prototypes, UNRESOLVED); sub_0b30560 likewise.
bool sub_0ba2d00(Unk_ScreenShotBuffer* pOut, uint32_t renderTarget)
{
    void* pSrcTex = ((Unk_RenderTargetMgr*)g_17a1290)->m_colors[renderTarget].m_texture;
    volatile int64_t label;
    __atomic_exchange_n(&label, 0, __ATOMIC_SEQ_CST);
    void* pStaging = NULL;
    Unk_AllocContext ctxCtx = { 0x32 };
    Unk_GfxContext* pCtx = sub_0b4ab00(0, (void*)"copy-texture-to-buffer-ctxt", 0xffffffff,
                                       (void*)*(uint64_t*)sub_09b1f00(), &ctxCtx);
    sub_0b2b930(pCtx, 0);
    Unk_GfxDevice* pDevice = (Unk_GfxDevice*)sub_0b3a610();
    sub_0b30560();   // (pCtx)
    bool ownsSrc = false;
    bool ok = false;
    if ((uint8_t)sub_0b3fa80(&pSrcTex)->m_08 != 1) {
        void* pSingle = NULL;
        uint64_t desc[2];
        memcpy(desc, sub_0b3fa80(&pSrcTex), sizeof(desc));
        Unk_AllocContext texCtx = { 0xd };
        desc[1] = (desc[1] & 0xffff000000000000ull) | 1;
        ((uint8_t*)desc)[5] = 1;
        if (!sub_0b3fae0(&pSingle, pDevice, &texCtx, desc, NULL, NULL)) {
            sub_0c84610(6);
            sub_0c84a70("Could not create single-sampled source texture\n");
            goto fail_ownsNone;
        }
        sub_0b32ac0();   // (pCtx, pSingle, pSrcTex, format word of desc)
        pSrcTex = pSingle;
        ownsSrc = true;
    }
    {
        uint32_t stride = (sub_0b3fa80(&pSrcTex)->m_width + 3) & 0x1fffc;
        const uint32_t height = sub_0b3fa80(&pSrcTex)->m_height;
        const uint32_t srcFormat = sub_0b3fa80(&pSrcTex)->m_format;
        int32_t format;
        if (srcFormat == 2) {
            stride <<= 4;
            format = 4;
        } else if (srcFormat == 6) {
            stride *= 12;
            format = 5;
        } else if (srcFormat == 0xa) {
            stride <<= 3;
            format = 3;
        } else if (srcFormat - 0x1c < 2 || srcFormat == 0x1e) {
            stride <<= 2;
            format = 2;
        } else {
            sub_0c84610(6);
            sub_0c84a70("Unknown source texture format %d!\n", sub_0b3fa80(&pSrcTex)->m_format);
            goto fail;
        }
        if (!CreateFeedbackTexture(&pStaging, pDevice, pSrcTex, sub_0b3fa80(&pSrcTex)->m_format)) {
            sub_0c84610(6);
            sub_0c84a70("Could not create staging texture\n");
            goto fail;
        }
        const uint32_t size = height * stride;
        Unk_AllocContext bufCtx = { 0xb };
        uint8_t* pData = (uint8_t*)sub_0c812c0(size, &bufCtx, 0x10);
        sub_0b2ff30(pCtx, pStaging, pSrcTex);
        sub_0b30850();   // (pCtx, pStaging, pData, size)
        sub_0b2bba0(pCtx, (void*)&label);
        sub_0b2ba90(pCtx, 0);
        sub_0b2bba0(pCtx, NULL);
        sub_0b3ac80(pCtx);
        sub_0b3d700(&label);
        FinalizeReadBack(&pStaging, pData, size);
        const uint32_t width = sub_0b3fa80(&pStaging)->m_width;
        const uint32_t outHeight = sub_0b3fa80(&pStaging)->m_height;
        if (stride == 0)
            stride = PixelByteSizeOf(format) * width;
        pOut->m_pBuffer = pData;
        pOut->m_format = format;
        pOut->m_width = width;
        pOut->m_height = outHeight;
        pOut->m_stride = stride;
        pOut->m_owned = false;
        pOut->AllocBuffer();
        ok = true;
        goto done;
    }
fail_ownsNone:
    ownsSrc = false;
fail:
    sub_0b2ba90(pCtx, 0);
    sub_0b2bba0(pCtx, NULL);
done:
    sub_0b3fbf0(&pStaging);
    if (ownsSrc)
        sub_0b3fbf0(&pSrcTex);
    return ok;
}

static inline uint64_t ReadTsc()
{
    return __builtin_ia32_rdtsc();
}

// @func 0x00ba3070
// The TSC reads have no uses (a compiled-out timing scope [I]); they are kept.
void ScreenShotAct::sub_0ba3070()
{
    Unk_ScreenShotBuffer buffer;
    sub_0ba2670(&buffer);
    if (m_13)
    {
        const uint32_t renderTarget = (m_14 == 5) ? 0xa4 : 0x6d;
        (void)ReadTsc();
        if (sub_0ba2d00(&buffer, renderTarget))
        {
            (void)ReadTsc();
            uint32_t srcX = 0, srcY = 0;
            Unk_ScreenShotSize size = { 0, 0 };
            if (SettingI32(0x39c) != 0)
            {
                // Centre quarter crop.
                srcX = buffer.m_width >> 2;
                srcY = buffer.m_height >> 2;
                size.m_w = buffer.m_width >> 1;
                size.m_h = buffer.m_height >> 1;
            }
            sub_0ba31f0(m_pSnapshotPathName, m_20, &buffer, srcX, srcY, size);
            (void)ReadTsc();
            m_13 = false;
        }
        else
        {
            sub_0c84610(6);
            sub_0c84a70("Error copying screenshot buffer!\n");
            m_13 = false;
        }
    }
    else if (m_11)
    {
        const uint32_t renderTarget = (SettingB(0x1fd) || m_10) ? 0x6e : 0x6f;
        if (sub_0ba2d00(&buffer, renderTarget))
        {
            Unk_ScreenShotSize size = { 0x200, 0x200 };
            sub_0ba31f0(m_pSnapshotPathName, m_20, &buffer, 0, 0, size);
        }
        else
        {
            sub_0c84610(6);
            sub_0c84a70("Error copying screenshot buffer!\n");
        }
        m_11 = false;
    }
    buffer.DisposeBuffer();
}

// @func 0x00ba31d0
bool ScreenShotAct::sub_0ba31d0() const
{
    return SettingI32(0x39c) != 0;
}

// Compression codes of the EXR writer by setting +0x708 (.rodata 0x11865c0).
static const int32_t kExrCompression[9] = { 1, 2, 4, 8, 0x10, 7, 0xf, 0x17, 0x77 };

// Inlined into sub_0ba31f0 (assert function name 'DumpFloat16Image').
static void DumpFloat16Image(const char* path, const Unk_ScreenShotBuffer& buffer, int32_t compression)
{
    RECON_ASSERT(BufferValid(buffer), "buffer.Valid()", s_file, "DumpFloat16Image", 0x1fc);
    RECON_ASSERT(buffer.m_format == 3, "buffer.PixelByteSize() == 8", s_file, "DumpFloat16Image", 0x1fd);

    int32_t fh;
    if (g_1524a70.field_28->sub_0a489b0(path, &fh, 0x241, 0) > 0)
        return;

    ScopedTempAllocator alloc("", 0, "");
    uint8_t* const pOut = new uint8_t[0x80000];
    const uint32_t headerSize = sub_0ba66e0(compression, buffer.m_width, buffer.m_height, pOut);
    g_1524a70.field_28->sub_0a48d30(fh, pOut, headerSize, 0);

    int32_t op = 0;
    if (buffer.m_height != 0)
    {
        // Two 256 KB halves: scan lines are encoded into one half while the other is written.
        const uint8_t* pRow = buffer.m_pBuffer;
        uint64_t rowOffset = 0;
        uint32_t half = 0;
        uint32_t pending = 0;
        for (uint32_t y = 0; y < buffer.m_height; ++y)
        {
            const uint32_t bytes =
                sub_0ba6a30(compression, y, buffer.m_width, pOut + half + pending, pRow, rowOffset);
            const uint32_t stride = buffer.m_stride;
            pending += bytes;
            if (pending + bytes * 4 > 0x40000)
            {
                if (op != 0)
                {
                    g_1524a70.field_28->sub_0a49590(op);
                    g_1524a70.field_28->ReleaseOp(op);
                    op = 0;
                }
                g_1524a70.field_28->WriteAsync(fh, pOut + half, pending, &op, 0);
                pending = 0;
                half = 0x40000 - half;
            }
            pRow += stride;
            rowOffset += stride;
        }
        if (op != 0)
        {
            g_1524a70.field_28->sub_0a49590(op);
            g_1524a70.field_28->ReleaseOp(op);
            op = 0;
        }
        if (pending != 0)
            g_1524a70.field_28->sub_0a48d30(fh, pOut + half, pending, 0);
    }
    g_1524a70.field_28->sub_0a48ab0(fh);
}

// @func 0x00ba31f0
// Assert function name 'DumpFrame' [N].
void ScreenShotAct::sub_0ba31f0(const char* dir, const char* name, const Unk_ScreenShotBuffer* pBuffer,
                                uint32_t srcX, uint32_t srcY, Unk_ScreenShotSize outputSize)
{
    const Unk_ScreenShotBuffer& buffer = *pBuffer;
    RECON_ASSERT(buffer.m_pBuffer != NULL, "buffer.m_pBuffer != NULL", s_file, "DumpFrame", 0x3dc);
    RECON_ASSERT(buffer.m_width != 0 && buffer.m_height != 0, "buffer.m_width != 0 && buffer.m_height != 0",
                 s_file, "DumpFrame", 0x3dd);
    if (outputSize.m_w == 0 || outputSize.m_h == 0)
    {
        outputSize.m_w = buffer.m_width;
        outputSize.m_h = buffer.m_height;
    }
    if (srcX != 0 || srcY != 0)
    {
        RECON_ASSERT(srcX + outputSize.m_w <= buffer.m_width, "srcX + outputSize.m_w <= buffer.m_width",
                     s_file, "DumpFrame", 0x3ea);
        RECON_ASSERT(srcY + outputSize.m_h <= buffer.m_height, "srcY + outputSize.m_h <= buffer.m_height",
                     s_file, "DumpFrame", 0x3eb);
    }

    if (SettingI32(0x39c) != 0 || sub_0aebc70((const Unk_RenderOptions*)g_181a770))
    {
        DumpFrameRaw(dir, name, pBuffer, srcX, srcY, outputSize);
        return;
    }
    if (m_11 && m_14 == 6)
    {
        DumpFrameRaw(dir, name, pBuffer, srcX, srcY, outputSize);
        return;
    }
    if (SettingB(0xe4))
    {
        DumpFrameJpegToTasker(pBuffer, srcX, srcY, outputSize);
        if (!SettingB(0x470))
            return;
    }

    switch (m_14)
    {
    case 1:
        if (!m_11)
        {
            DumpFrameTga(dir, name, pBuffer, srcX, srcY, outputSize);
            break;
        }
        // cube-map shots never use tga
        // fall through
    case 0:
        DumpFrameBmp(dir, name, pBuffer, srcX, srcY, outputSize);
        break;
    case 2:
        sub_0ba6dd0(dir, name, pBuffer, srcX, srcY, outputSize);
        break;
    case 3:
        if (SettingB(0xe2))
            sub_0ba6df0(dir, name, pBuffer, srcX, srcY, outputSize, 3);
        else
            DumpFrameJpeg(dir, name, pBuffer, srcX, srcY, outputSize);
        break;
    case 4:
        sub_0ba6df0(dir, name, pBuffer, srcX, srcY, outputSize, 4);
        break;
    case 5:
    {
        char path[260];
        sub_0ba3b80(path, dir, name, "exr");
        int32_t compression = 0;
        const int32_t mode = SettingI32(0x708);
        if ((uint64_t)(int64_t)mode <= 8)
            compression = kExrCompression[mode];
        if (SettingB(0xe2))
        {
            sub_0ba6df0(dir, name, pBuffer, srcX, srcY, outputSize, m_14);
            break;
        }
        DumpFloat16Image(path, buffer, compression);
        break;
    }
    }
}

// @func 0x00ba38d0
void ScreenShotAct::DumpFrameRaw(const char* dir, const char* name, const Unk_ScreenShotBuffer* pBuffer,
                                 uint32_t srcX, uint32_t srcY, Unk_ScreenShotSize outputSize)
{
    const Unk_ScreenShotBuffer& srcBuffer = *pBuffer;
    RECON_ASSERT(BufferValid(srcBuffer), "srcBuffer.Valid()", s_file, "DumpFrameRaw", 0x39c);
    if (sub_0a4ea40(dir) > 0)
    {
        sub_0c84610(6);
        sub_0c84a70("DumpFrameRaw() - Failed to create folder %s\n", dir);
        return;
    }

    char path[260];
    sprintf(path, "%s/%s.raw", dir, name);
    (void)ReadTsc();
    int32_t fh;
    if (g_1524a70.field_28->sub_0a489b0(path, &fh, 0x241, 0) > 0)
    {
        sub_0c84610(6);
        sub_0c84a70("DumpFrameRaw() - file '%s' can't be created\n", path);
        return;
    }

    // Bottom-up rows unless the output type is bmp (0) or the +0x39c mode is 2 or more.
    const uint8_t* pRow;
    int32_t step;
    if (m_14 != 0 && SettingI32(0x39c) < 2)
    {
        pRow = PixelAddress(srcBuffer, srcX, srcY + outputSize.m_h - 1);
        step = -(int32_t)srcBuffer.m_stride;
    }
    else
    {
        pRow = PixelAddress(srcBuffer, srcX, srcY);
        step = (int32_t)srcBuffer.m_stride;
    }
    for (uint32_t y = 0; y < outputSize.m_h; ++y)
    {
        g_1524a70.field_28->sub_0a48d30(fh, pRow, (uint32_t)(PixelByteSizeOf(srcBuffer.m_format) * outputSize.m_w), 0);
        pRow += step;
    }
    g_1524a70.field_28->sub_0a48ab0(fh);
}

// @func 0x00ba3b80
void ScreenShotAct::sub_0ba3b80(char* pOut, const char* dir, const char* name, const char* ext) const
{
    if (SettingB(0x470) && SettingI32(0x39c) == 0)
        sprintf(pOut, "%s.%s", m_40, ext);
    else
        sprintf(pOut, "%s/%s.%s", dir, name, ext);
}

// @func 0x00ba3bd0
void ScreenShotAct::sub_0ba3bd0(int32_t arg, bool flag)
{
    m_18 = arg;
    m_1c = flag;
    m_1d = true;
}

// @func 0x00ba3be0
void ScreenShotAct::sub_0ba3be0(bool flag)
{
    m_1c = flag;
    m_1e = true;
}

// @func 0x00ba3bf0
// Hi-res stitch: type 0 bmp, 2 png, 3 jpg; with +0x39c above 1 always bmp.
void ScreenShotAct::sub_0ba3bf0()
{
    if (!m_1d)
        return;
    int32_t type = m_14;
    if (SettingI32(0x39c) > 1)
        type = 0;
    (void)ReadTsc();
    switch (type) {
    case 0:
        sub_0bb80b0(m_18, m_1c);
        break;
    case 3:
        sub_0bb8cd0(m_18, m_1c);
        break;
    case 2:
        sub_0ba7cd0(m_18, m_1c);
        break;
    }
    m_1d = false;
}

// @func 0x00ba3c80
// Stereo stitch: type 0 bmp, 2 png, 3 jpg.
void ScreenShotAct::sub_0ba3c80()
{
    if (!m_1e)
        return;
    const int32_t type = m_14;
    (void)ReadTsc();
    switch (type) {   // Q14: cases written in reverse of the emitted compare order (3, 2, 0) [V]
    case 0:
        sub_0bb8710(m_1c);
        break;
    case 2:
        sub_0ba7cf0(m_1c);
        break;
    case 3:
        sub_0bb8cf0(m_1c);
        break;
    }
    m_1e = false;
}

// @func 0x00ba3ce0
void sub_0ba3ce0()
{
    sub_0a98360(g_178c78c);
}

// Cube face names (.data.rel.ro 0x14f1f50) and output type extensions (0x14f21f0).  Every
// access is lea-form, so they are declared extern (src/AGENTS.md); not defined here.
extern const char* const g_14f1f50[6];   // "PosX" "NegX" "PosY" "NegY" "PosZ" "NegZ"
extern const char* const g_14f21f0[7];   // "bmp" "tga" "png" "jpg" "server" "exr" "dds"

// @func 0x00ba3cf0
const char* sub_0ba3cf0(int32_t face)
{
    return g_14f1f50[face];
}

// @func 0x00ba3d00
void ScreenShotAct::sub_0ba3d00(int32_t face)
{
    if (face == 0)
    {
        sprintf(m_pSnapshotPathName, (m_14 == 6) ? "%s/cubemap/tmp" : "%s/cubemap", sub_0ba24e0());
        char stamp[256];
        sub_0ba1cd0(stamp);
        sprintf(m_68, "cubemap_%s", stamp);
    }
    else if (face < 0)
    {
        return;
    }
    m_08 = face;
    const char* const pFaceName = g_14f1f50[face];
    memcpy(m_20, pFaceName, strlen(pFaceName) + 1);
    m_11 = true;
}

// @func 0x00ba3e20
// Writes the global instance, not `this` (rdi is not read) [V 0xba3e34].
void ScreenShotAct::sub_0ba3e20(int32_t value)
{
    sub_0a98360(g_178c78c);
    g_1a7b960.m_0c = value;
}

// @func 0x00ba3e50
void ScreenShotAct::sub_0ba3e50(int32_t index, bool pending)
{
    if (index == 0)
    {
        sprintf(m_pSnapshotPathName, "%s/videoshot", sub_0ba24e0());
        char stamp[256];
        sub_0ba1cd0(stamp);
        sprintf(g_1a7bb30, "video_%s", stamp);
    }
    else if (index < 0)
    {
        return;
    }
    const int32_t perRow = SettingI32(0x13c);
    sprintf(m_20, "%s_v%03d_h%03d", g_1a7bb30, index / perRow, index % perRow);
    if (pending)
    {
        m_08 = index;
        m_12 = true;
    }
    else
    {
        sprintf(m_pSnapshotPathName, "%s/videoshot", sub_0ba24e0());
    }
}

// @func 0x00ba3fb0
// Tile matrix for hi-res shots: `count` tiles in a square grid (side sqrt(count)), tile
// `index`; a negative index restores the identity.
void ScreenShotAct::sub_0ba3fb0(int32_t count, int32_t index)
{
    if (index < 0)
    {
        for (int i = 0; i < 4; ++i)
            for (int j = 0; j < 4; ++j)
                m_70[i][j] = (i == j) ? 1.0f : 0.0f;
        return;
    }
    const uint32_t side = (uint32_t)(int64_t)sqrtf((float)count);
    const uint32_t row = (uint32_t)index / side;
    const uint32_t col = (uint32_t)index % side;
    const float fSide = (float)side;
    const float scale = fSide * 0.5f;
    const float inv = 1.0f / fSide;
    const float x = (inv + -1.0f) + (float)col * 2.0f / fSide;   // vaddss r, r: 2 * col
    const float y = (1.0f - inv) - (float)row * 2.0f / fSide;
    m_70[0][0] = scale; m_70[0][1] = 0.0f;  m_70[0][2] = 0.0f; m_70[0][3] = 0.0f;
    m_70[1][0] = 0.0f;  m_70[1][1] = scale; m_70[1][2] = 0.0f; m_70[1][3] = 0.0f;
    m_70[2][0] = 0.0f;  m_70[2][1] = 0.0f;  m_70[2][2] = 1.0f; m_70[2][3] = 0.0f;
    m_70[3][0] = x;     m_70[3][1] = y;     m_70[3][2] = 0.0f; m_70[3][3] = 1.0f;
    sub_0a98360(g_178c78c);
}

// @func 0x00ba40c0
void ScreenShotAct::sub_0ba40c0(int32_t index)
{
    if (index < 0)
        return;
    if (SettingB(0x470))
        sprintf(m_pSnapshotPathName, "%s/tmp/%s", m_58, m_60);
    else
        sprintf(m_pSnapshotPathName, "%s/screenshot/tmp", sub_0ba24e0());
    sprintf(m_20, "hirez%d", index);
    m_04 = index;
    m_13 = true;
}

// @func 0x00ba4160
void ScreenShotAct::sub_0ba4160(bool left)
{
    sprintf(m_pSnapshotPathName, "%s/tmp/%s", m_58, m_60);
    // Q14: Copy each side name in its own branch.
    if (left)
        strcpy(m_20, "left");
    else
        strcpy(m_20, "right");
    m_13 = true;
}

// Debug render settings per texture-shot mode (.rodata 0x11864a0, 8 x 16 bytes).
struct Unk_TextureShotSetting
{
    int32_t m_mode;      // written to g_1526120 +0x54
    float   m_value[3];  // written to g_1a85e50 +0x108c / +0x1090 / +0x1094
};

// @func 0x00ba41c0
// rdi (this) is not read.
void ScreenShotAct::sub_0ba41c0(int32_t mode)
{
    const Unk_TextureShotSetting settings[8] = {
        { 0x00, { 0.63f, 0.63f, 0.63f } },
        { 0x03, { 0.63f, 0.63f, 0.63f } },
        { 0x32, { 0.5f,  0.5f,  1.0f  } },
        { 0x14, { 0.0f,  0.0f,  0.0f  } },
        { 0x1c, { 0.0f,  0.0f,  0.0f  } },
        { 0x0b, { 1.0f,  1.0f,  1.0f  } },
        { 0x19, { 0.0f,  0.0f,  0.0f  } },
        { 0x18, { 1.0f,  1.0f,  1.0f  } },
    };
    const int32_t value = settings[mode].m_mode;
    const int32_t duration0 = 0;
    sub_0bca4f0(0x23199838, (int32_t*)(g_1526120 + 0x54), &value, 1000, &duration0, 1.0f);
    const int32_t duration1 = 0;
    sub_0bca690(0x23199838, (float*)(g_1a85e50 + 0x108c), &settings[mode].m_value[0], 1000, &duration1, 1.0f);
    const int32_t duration2 = 0;
    sub_0bca690(0x23199838, (float*)(g_1a85e50 + 0x1090), &settings[mode].m_value[1], 1000, &duration2, 1.0f);
    const int32_t duration3 = 0;
    sub_0bca690(0x23199838, (float*)(g_1a85e50 + 0x1094), &settings[mode].m_value[2], 1000, &duration3, 1.0f);
}

// @func 0x00ba4310
void ScreenShotAct::sub_0ba4310(int32_t index, bool pending)
{
    const char names[8][16] = { "All", "Diffuse", "Normal", "Spec", "Ambient", "AO", "Transp", "Shadow" };
    if (index == 0)
    {
        sprintf(m_pSnapshotPathName, "%s/textureshot", sub_0ba24e0());
        char stamp[256];
        sub_0ba1cd0(stamp);
        sprintf(g_1a7bb60, "textureshot_%s", stamp);
    }
    else if (index < 0)
    {
        return;
    }
    m_08 = index;
    sprintf(m_20, "%s_%s", g_1a7bb60, names[index]);
    sprintf(m_pSnapshotPathName, "%s/textureshot", sub_0ba24e0());
    m_13 = pending;
}

extern Unk_CameraConfig g_1a7bb00;   // "kCameraScreenShot", defined below

// @func 0x00ba4490
// Returns the camera (render-44: the caller in screen-shot-ctrl.cpp stores rax [V 0x60e9f5]).
CameraControl* sub_0ba4490()
{
    Unk_CameraManager* const pMgr = sub_0748060(0);
    pMgr->field_e8 |= 8;
    const Unk_CameraConfig* pConfig = &g_1a7bb00;
    Unk_CameraBlend blend;
    blend.m_time.m_value = 0;
    blend.m_curve = 2;
    return sub_0749c20(pMgr, &pConfig, &blend, NULL);
}

// @func 0x00ba44e0
const char* sub_0ba44e0(int32_t type)
{
    if ((uint32_t)type <= 6)
        return g_14f21f0[type];
    return "???";
}

// ===========================================================================
// Static initialiser (0xba4500): g_1a7b960, type "CameraControlScreenShot" (parent
// "CameraControl", 0x10000) and the configuration "kCameraScreenShot".
// ===========================================================================
ScreenShotAct g_1a7b960;
extern Unk_TypeRecord g_1a7ba10;   // type record "CameraControlScreenShot" [V 0xba45a3]

static const char kCameraControlScreenShotName[] = "CameraControlScreenShot";

// @func 0x00ba4500 sym=_GLOBAL__sub_I_screen_shot.cpp
static void RegisterCameraControlScreenShotType()
{
    StringId32 id = StringToStringId(kCameraControlScreenShotName, true);
    sub_0beb8e0(&g_1a7ba10, (void*)kCameraControlScreenShotName, id, CameraControlScreenShot_TypeFactory,
                0x10000, StringToStringId("CameraControl", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_1a7ba10, g_1520448);
}
static struct Unk_Init1350 { Unk_Init1350() { RegisterCameraControlScreenShotType(); } } s_init1350;

Unk_CameraStartInfo g_1a7baa0;
Unk_CameraConfig    g_1a7bb00("kCameraScreenShot", kCameraControlScreenShotName, &g_1a7baa0, 0x60,
                              Unk_CameraKind(5, 0xfffffff), Unk_CameraPriority(4));
