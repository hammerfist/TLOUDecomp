// Provisional declarations for the ndlib camera area (shared/src/ndlib/camera/:
// camera-location.cpp TU 1154; camera-final.cpp TU 1153 keeps file-local types so far).
// NOT an original header.  Owner: o55-ndmisc-1.
// Evidence tags: [V] offset/role read from the machine code (address given), [N] name from image
// text, [I] inferred.
#ifndef UNK_CAMERA_H
#define UNK_CAMERA_H

#include <stddef.h>
#include <stdint.h>

#include "unk/simd-vec.h"
#include "unk/bound-frame.h"   // Locator

// Camera settings block (.data 0x1525030, nd-script-funcs.cpp).  Same layout as the file-local
// view in camera-final.cpp, which reads +0x40.
struct Unk_1525030
{
    uint8_t pad_00[0x10];
    float   field_10;         // +0x10 [V 0xa25ebd] fov blended in by field_38 [I]
    uint8_t pad_14[0x38 - 0x14];
    float   field_38;         // +0x38 [V 0xa25eaf] weight of field_10 against a location's fov
    uint8_t pad_3c[0x40 - 0x3c];
    float   m_defaultFov;     // +0x40 [V camera-final.cpp] 70.0
};
extern Unk_1525030 g_1525030;

// A point, as opposed to a direction.  INFERRED: the constructors 0xa257a0 (position, direction)
// and 0xa25980 (position, look-at point) take the same registers, so the original types of the
// two second parameters must differ.
struct Unk_CamPoint : public Unk_Vec4
{
    Unk_CamPoint() {}
    Unk_CamPoint(__m128 v) : Unk_Vec4(v) {}
};

// A camera location: locator, optional look-at target, optional extra vector (+0x30), field
// of view and two more per-location values whose negative value means "use the default"
// (g_181a770 +0x6b4 / +0x6bc).  0x50 bytes [V: every constructor writes +0x00..+0x4c].
// Class name INFERRED from the camera-location.cpp function names (CameraLocationBlend...).
class Unk_CameraLocation
{
public:
    Unk_CameraLocation();                                                           // 0xa256b0
    explicit Unk_CameraLocation(const Locator& loc);                                // 0xa25710
    Unk_CameraLocation(const Unk_Vec4& pos, const Unk_Vec4& dir);                   // 0xa257a0
    Unk_CameraLocation(const Unk_Vec4& pos, const Unk_Vec4& dir, const Unk_Vec4& up);   // 0xa258c0
    Unk_CameraLocation(const Unk_Vec4& pos, const Unk_CamPoint& target);           // 0xa25980
    Unk_CameraLocation(const Unk_Vec4& pos, const Unk_Vec4& dir, float fov, float f44, float f48);   // 0xa25a60
    Unk_CameraLocation(const Unk_Vec4& pos, const Unk_Vec4& dir, float fov);        // 0xa25b20
    Unk_CameraLocation(const Locator& loc, float fov);                              // 0xa25be0
    Unk_CameraLocation(const Locator& loc, float fov, float f44, float f48);        // 0xa25c70
    Unk_CameraLocation(const Locator& loc, const Unk_Vec4& target, float fov, float f44, float f48);   // 0xa25cf0
    Unk_CameraLocation(const Locator& loc, const Unk_Vec4& target, float fov);      // 0xa25d80
    Unk_CameraLocation(const Locator& loc, const Unk_Vec4& target);                 // 0xa25e10

    void  SetLocator(const Unk_Vec4& pos, const Unk_Vec4& dir, const Unk_Vec4& up); // 0xa25870
    float GetFov() const;                                                           // 0xa25ea0
    float Get44() const;                                                            // 0xa25ed0
    float Get48() const;                                                            // 0xa25f00
    void  Set30(const Unk_Vec4& v);                                                 // 0xa25f30

    Locator  m_loc;             // +0x00 [V] rotation normalised by the constructors
    Unk_Vec4 m_target;          // +0x20 [V] look-at point when m_hasTarget [I]
    Unk_Vec4 m_30;              // +0x30 [V] valid when m_has30 (0xa25f30)
    float    m_fov;             // +0x40 [V] 75.0 by default
    float    m_44;              // +0x44 [V] -1 = default (g_181a770 +0x6b4)
    float    m_48;              // +0x48 [V] -1 = default (g_181a770 +0x6bc)
    uint8_t  m_hasTarget : 1;   // +0x4c bit 0 [V]
    uint8_t  m_has30     : 1;   // +0x4c bit 1 [V]
};

float sub_0a25670(float v);   // 0xa25670 v, or the g_181a770 +0x6b4 default when v < 0
float sub_0a25690(float v);   // 0xa25690 v, or the g_181a770 +0x6bc default when v < 0

// Blends used by BlendLocation (0x74a8e0).  [N] function names from the assert strings.
Unk_CameraLocation CameraLocationBlend(const Unk_CameraLocation& a, const Unk_CameraLocation& b, float t);
Unk_CameraLocation CameraLocationBlendCircular(const Unk_CameraLocation& a, const Unk_CameraLocation& b,
                                               float t, bool flag);
Unk_CameraLocation CameraLocationBlendPivot(const Unk_CameraLocation& a, const Unk_CameraLocation& b,
                                            float unused, float t);

// ===========================================================================
// gamelib camera (shared/src/gamelib/camera/: camera-control.cpp TU 739, camera-fixed.cpp
// TU 737).  Section owner: o55-gcam-1.  Other agents may append.
// Class names from the type-registration records ("CameraControl" parent "Process",
// "CameraControlFixed") and the DB destructor/factory names [N].
// ===========================================================================
#include "unk/process.h"   // Process, Unk_ProcessFrames, Unk_SpawnInfo_14ed1f0, Unk_ProcessHandle
#include "unk/startup.h"   // g_1524a70

class EntitySpawner;
struct Unk_EntityDbTable;

// Blend description returned by Start (vf_188) and stored at CameraControl +0x128 / +0x1c4:
// a duration in clock ticks (1/300 s) and a curve kind (1, 2 cubic g_153bdd8; 3 delayed cubic;
// other: step).  Returned through sret, so not trivially copyable [V 0x742b10].
struct Unk_CameraBlend
{
    Unk_ProcessFrames m_time;    // +0x0 [V] ticks
    I32               m_curve;   // +0x4 [V] 1..3, named by sub_0746ed0 [I]

    Unk_CameraBlend() { m_time.m_value = 0; m_curve = 0; }   // [V 0x74272f] qword 0 [I] form
};

// Process handle member with a clearing default constructor (CameraControl ctor stores
// NULL / 0 before the location constructor runs). [I]
struct Unk_CameraHandle : public Unk_ProcessHandle
{
    Unk_CameraHandle() { m_pRec = NULL; m_id = 0; }
};
const char* sub_0746ed0(const I32* pCurve);   // 0x746ed0 (camera-manager.cpp) curve name, NULL when > 3
extern float g_153bdd8[4];                    // cubic coefficients of the blend curve (b^3, b^2, b, 1) [V 0x7438a9]

extern const float g_115de80;          // .rodata 0x115de80: "no value" marker for float settings [V]

// Start request (the default one is g_1637870, "kCameraNone").  0x60 bytes: the config record
// gives the size [V 0x743b73].  Roles [I] unless noted.
struct Unk_CameraStartInfo
{
    U32               m_kind;          // +0x00 [V] packed kind (sub_0a26d30 stores the config's +0x1c)
    StringId32        m_spawnerId;     // +0x04 [V] copied to CameraControl +0xc8 (0x742b10)
    StringId32        m_dcSettingsId;  // +0x08 [V] 0: the camera's default (vf_258)
    float             m_fov;           // +0x0c [V] g_115de80 = unset (0x73c629)
    float             field_10;        // +0x10 [V] -1; used when > 0
    float             field_14;        // +0x14 [V] -1; used when >= 0
    bool              field_18;        // +0x18 [V] set: never reuse a running camera (0x742c9e)
    bool              field_19;        // +0x19 [V]
    U8                pad_1a[6];
    Locator           m_loc;           // +0x20 [V] used when field_50 (0x73c3e4)
    Unk_ProcessHandle m_hTarget;       // +0x40 [V] process handle
    bool              field_50;        // +0x50 [V] use m_loc
    // +0x51.. tail padding, reused by the subclasses (Unk_CameraFixedStartInfo) [V: the
    // kCameraNone constructor stores one byte at +0x50, the fixed one a dword]

    Unk_CameraStartInfo()              // inlined into the static initialiser [V 0x743b0b]
        : m_kind(0), m_spawnerId(0), m_dcSettingsId(0), m_fov(g_115de80), field_10(-1.0f),
          field_14(-1.0f), field_18(false), field_19(false)
    {
        m_hTarget.m_pRec = NULL;
        m_hTarget.m_id = 0;
        field_50 = false;
    }
};

// Values from the TU 331 header-inline helpers (emitted out of line in TU 331, called here).
struct Unk_CameraKind                  // 4-bit class | 28-bit index [V 0x286840]
{
    U32 m_value;
    Unk_CameraKind(U32 hi, U32 lo);    // 0x286840
};
struct Unk_CameraPriority              // [V 0x286850] stores its argument
{
    I32 m_value;
    Unk_CameraPriority(I32 v);         // 0x286850
};
// Camera configuration record ("kCameraNone" g_16378d0): name, class id, default start info.
// Constructor 0x286860 (TU 331) then registers it (0xa26d30, TU 1155: writes m_kind into
// the start info, keeps the largest m_size in g_172e0d0).  Destructor 0xa26d50 is empty.
struct Unk_CameraConfig
{
    const char*          m_name;       // +0x00 [V] "kCameraNone"
    StringId32           m_classId;    // +0x08 [V] SID("CameraControl")
    U32                  pad_0c;
    Unk_CameraStartInfo* m_pDefault;   // +0x10 [V]
    U32                  m_size;       // +0x18 [V] 0x60
    Unk_CameraKind       m_kind;       // +0x1c [V]
    Unk_CameraPriority   m_priority;   // +0x20 [V]
    U32                  pad_24;

    Unk_CameraConfig(const char* name, const char* className, Unk_CameraStartInfo* pDefault, U32 size,
                     Unk_CameraKind kind, Unk_CameraPriority priority);   // 0x286860
    ~Unk_CameraConfig();                                                  // 0xa26d50
};

// Settings read from DC and from the spawner's properties (0x7429b0).  The DC record is copied
// over it first (0x73c6d0); subclasses append (CameraControlFixed: 0x70 bytes).
struct Unk_CameraSettings
{
    Locator  m_loc;       // +0x00 [V] spawner locator (sub_0795d20)
    Unk_Vec4 field_20;    // +0x20 [V] key 0xc0eb4216
    Unk_Vec4 field_30;    // +0x30 [V] key 0xeffa69c5
    U8       pad_40[8];
    float    m_fov;       // +0x48 [V] key 0x6fbd6d25; fov when the start info has none (0x73c637)
    float    field_4c;    // +0x4c [V] key 0xe911398f
    float    field_50;    // +0x50 [V] key 0x32b461db
    U8       pad_54[0xc];
};

// Spawn info of a camera process: the 0x90-byte spawn info plus the screen index. [I]
struct Unk_CameraSpawnInfo : public Unk_SpawnInfo_14ed1f0
{
    U32 m_screenIndex;    // +0x90 [V 0x74282b] [N 'm_screenIndex < kNumScreens']
};

// Data of the game interface object (g_1524a70.field_00) at +0x3200 read by Start. [V 0x742b27]
struct Unk_CameraUpOverride
{
    StringId32 m_spawnerId;   // +0x3200 spawner whose up axis the cameras blend to [I]
    float      m_blend;       // +0x3204 blend factor [I]
    bool       m_useVector;   // +0x3208
    U8         pad_3209[7];
    Unk_Vec4   m_vector;      // +0x3210 up vector used instead when m_useVector [I]
};
static inline const Unk_CameraUpOverride* Unk_GetCameraUpOverride()
{
    return (const Unk_CameraUpOverride*)((const char*)g_1524a70.field_00 + 0x3200);
}

// Final cameras of the screens (camera-final.cpp, 0x2e0 bytes each; first member a Locator). [V]
struct Unk_CameraFinalView
{
    Locator m_loc;
    U8      pad_20[0x10];
    float   m_fov;    // +0x30 [V camera-final.cpp; read by 0x73c686]
    U8      pad_34[0x2e0 - 0x34];
};
extern Unk_CameraFinalView g_172db10[];

// CameraControl (vtable vt_14d95b0, 75 slots, data 0x1d0; abstract: $TypeFactory returns NULL).
class CameraControl : public Process
{
public:
    CameraControl();                                                   // 0x7426b0
    virtual ~CameraControl();                                          // 0x742790 / 0x7427b0
    virtual void vf_10(I64 delta, uintptr_t lo, uintptr_t hi);         // 0x7427f0
    virtual void vf_58();                                              // 0x7426a0 request "Active"
    virtual I32  vf_60(Unk_ProcessSpawnInfo* pInfo);                   // 0x742810 [N assert function 'Init']

    virtual bool vf_180() { return false; }                            // +0x180 0x286990 true: photo-mode camera [I]
    virtual Unk_CameraBlend vf_188(const Unk_CameraStartInfo& info) = 0;   // +0x188 start (Fixed 0x73c330)
    virtual bool vf_190(const Unk_CameraStartInfo& info);              // +0x190 0x742b70 may this camera serve the request [I]
    virtual Unk_CameraLocation vf_198(const Unk_CameraLocation& loc);  // +0x198 0x7431f0
    virtual void vf_1a0() {}                                           // +0x1a0 0x2869a0
    virtual void vf_1a8(const Unk_CameraLocation&) {}                   // +0x1a8 0x2871a0
    virtual void vf_1b0() {}                                           // +0x1b0 0x2869b0
    virtual Unk_CameraLocation vf_1b8(const Unk_CameraLocation& loc) = 0;  // +0x1b8 (Fixed 0x73cab0) signature [I]
    virtual void vf_1c0();                                             // +0x1c0 0x7432e0
    virtual void vf_1c8(const Unk_ProcessFrames& time, I32 curve);     // +0x1c8 0x7432f0 blend out [I]
    virtual void vf_1d0() {}                                           // +0x1d0 0x2871b0
    virtual I32  vf_1d8() { return 0; }                                // +0x1d8 0x2869c0 return type UNRESOLVED
    virtual void vf_1e0(Process* pTarget);                             // +0x1e0 0x7439c0
    virtual bool vf_1e8() { return true; }                             // +0x1e8 0x2869d0
    virtual bool vf_1f0() { return false; }                            // +0x1f0 0x2869e0; bool: only al is tested (Flicker 0x609fd7; render-50, was I32)
    virtual float vf_1f8() { return field_134; }                       // +0x1f8 0x2869f0
    virtual bool vf_200() { return false; }                            // +0x200 0x2871c0; bool: the CameraControlFollow override 0x286a00 returns al = 1 (o55-gply-23, was I32)
    virtual bool vf_208() { return false; }                            // +0x208 0x286a10; bool: the CameraLookAround override 0x28b840 returns al = its bool (was I32)
    virtual bool vf_210();                                             // +0x210 0x743230 target lost [I]
    virtual bool vf_218() { return true; }                             // +0x218 0x286a20
    virtual I32  vf_220() { return 0; }                                // +0x220 0x286a30 return type UNRESOLVED
    virtual void vf_228();                                             // +0x228 0x743360 debug line
    virtual void vf_230();                                             // +0x230 0x743570 empty
    virtual bool vf_238() { return true; }                             // +0x238 0x286a40 use the up override [I]
    virtual Unk_Vec4 vf_240(bool useVector);                           // +0x240 0x742d10 up axis [I]
    virtual float vf_248() { return -1.0f; }                           // +0x248 0x286a50 blend speed, < 0 = timed [I]
    virtual bool vf_250() { return false; }                            // +0x250 0x286a60 bool: override 0x741950 returns al = 1 (o55-gcam-3)

    bool            sub_0742800() const;                           // 0x742800 flag bit 1
    void            sub_07429b0(Unk_CameraSettings* pOut, const EntitySpawner* pSpawner);   // 0x7429b0
    Unk_CameraBlend sub_0742b10(const Unk_CameraStartInfo& info);  // 0x742b10 base part of vf_188 [I]
    void            sub_0743010(const Unk_Vec4* pPos, Locator* pInverse, Locator* pOut);   // 0x743010 (no callers)
    const char*     sub_0743580() const;                           // 0x743580 spawner name ("" in this build) [I]
    void            sub_07435a0(float scale);                      // 0x7435a0 blend update (RunCameras)

    class Active;

    union Flags
    {
        U32 m_all;
        struct
        {
            U32 b0 : 1;   // 0x01 [V] set by vf_1c0
            U32 b1 : 1;   // 0x02 [V] use clock field_1b0 instead of field_90
            U32 b2 : 1;
            U32 b3 : 1;   // 0x08 [V] has a target (0x73c590); with !b6 vf_210 checks it
            U32 b4 : 1;   // 0x10 [V] blend-out requested (vf_1c8), started by sub_07435a0
            U32 b5 : 1;   // 0x20 [V] set by Fixed's start
            U32 b6 : 1;   // 0x40 [V] start info field_51
            U32 b7 : 1;   // 0x80 [V] target is not the screen's player (vf_1e0)
        };
    };
    union Flags110
    {
        U32 m_all;
        struct
        {
            U32 b0 : 1;   // 0x01 [V] blending out (use field_1c4)
        };
    };

    StringId32         field_c8;           // +0x0c8 [V] start info m_spawnerId
    U32                pad_cc;
    Unk_CameraHandle   field_d0;           // +0x0d0 [V] target process
    U32                pad_e0;
    StringId32         field_e4;           // +0x0e4 [V] 0 after Init; settings id shown by vf_228 [I]
    Flags              field_e8;           // +0x0e8 [V]
    I32                field_ec;           // +0x0ec [V] serial number (static counter), 0 when destroyed
    U32                m_screenIndex;      // +0x0f0 [N assert 'm_screenIndex < kNumScreens']
    StringId32         field_f4;           // +0x0f4 [V] Unk_CameraUpOverride copy
    float              field_f8;           // +0x0f8 [V]
    bool               field_fc;           // +0x0fc [V]
    U8                 pad_fd[3];
    Unk_Vec4           field_100;          // +0x100 [V]
    Flags110           field_110;          // +0x110 [V]
    U32                pad_114;
    const Unk_CameraConfig* field_118;     // +0x118 [V] &g_16378d0 by default
    I32                field_120;          // +0x120 [V] sort key (sub_07432d0)
    I32                field_124;          // +0x124 [V]
    Unk_CameraBlend    field_128;          // +0x128 [V] blend in
    float              field_130;          // +0x130 [V] blend weight
    float              field_134;          // +0x134 [V] field_130 * scale
    I32                field_138;          // +0x138 [V] start tick
    I32                field_13c;          // +0x13c [V] end tick of the blend out, 0 = none
    Unk_CameraLocation field_140;          // +0x140 [V]
    Unk_Vec4           field_190;          // +0x190 [V] FLT_MAX after Init
    Unk_Vec4           field_1a0;          // +0x1a0 [V]
    Unk_Vec4           field_1b0;          // +0x1b0 [V]
    float              field_1c0;          // +0x1c0 [V] blend position when vf_248() >= 0
    Unk_CameraBlend    field_1c4;          // +0x1c4 [V] blend out (vf_1c8)
};

// CameraControl::Active (vtable 0x14d9818) is defined in camera-control.cpp.

bool sub_07432c0(const Process* p);                                  // 0x7432c0 type id 0x90870002 [I]
I32  sub_07432d0(const CameraControl* a, const CameraControl* b);    // 0x7432d0 sort by field_120

extern Unk_TypeRecord      g_16377e0;   // type record "CameraControl"
extern Unk_StateRecord     g_16378f8;   // CameraControl "Active"
extern Unk_CameraConfig    g_16378d0;   // "kCameraNone"
extern Unk_CameraStartInfo g_1637870;   // its default start info

// ---- camera-fixed.cpp (TU 737) ----
Locator sub_074a020(I32 screen);   // 0x74a020 camera-manager.cpp: locator of a screen's camera
                                   //   (also declared in nd-interactable.cpp)
extern U8 g_181a770[];             // settings block: +0x6ac / +0x6b0 defaults copied by Fixed start [V]

// camera-manager.cpp (TU 741), called by screen-shot.cpp (render-1).  Class name UNRESOLVED;
// only the byte the caller touches is declared.
struct Unk_CameraManager
{
    U8 pad_00[0xe8];
    U8 field_e8;                   // +0xe8 [V 0xba44a6] bit 3 set before a screen-shot camera request
};
Unk_CameraManager* sub_0748060(I32 screen);   // 0x748060 manager of a screen [I]
// 0x749c20: request a camera configuration.  Roles [I]: rsi points at the config pointer,
// rdx at an 8-byte {ticks, curve} pair (0, 2 from 0xba4490), rcx a start info (NULL there).
// Returns the camera (rax of ReapPersistentCameraRequests, which returns r12 [V 0x74e767]); was
// declared void, fixed by render-44: 0xba4490 passes it on and screen-shot-ctrl.cpp stores it
// and calls CameraControl slots +0x1c8 / +0x1c0 on it [V 0x60e9f5, 0x60eca6].
CameraControl* sub_0749c20(Unk_CameraManager* self, const Unk_CameraConfig* const* ppConfig,
                 const Unk_CameraBlend* pBlend, const Unk_CameraStartInfo* pInfo);

// Start request of CameraControlFixed ("kCameraFixed" g_162d140, "kCameraFixedOverride" g_162d1d0).
struct Unk_CameraFixedStartInfo : public Unk_CameraStartInfo
{
    bool field_51;   // +0x51 [V] copied to CameraControl flag bit 6
    bool field_52;   // +0x52 [V] start at the screen's current camera locator
    bool field_53;   // +0x53 [V] copied to CameraControlFixed +0x2e0

    Unk_CameraFixedStartInfo() : field_51(false), field_52(false), field_53(false) {}
};

// Settings of CameraControlFixed (DC record 0x70 bytes, copied whole by 0x73c6d0).
struct Unk_CameraFixedSettings : public Unk_CameraSettings
{
    U32 field_60;    // +0x60 [V] property 0x7d338c69 == 0; copied to CameraControlFixed +0x240
    U8  pad_64[0xc];
};

// Member at +0x1d0 of the fixed, animated and spline cameras.  Constructor 0x73ac40 (out-of-line
// copy in TU 737, called by five other factories, inlined into the fixed one).  [V] offsets.
struct Unk_Camera1d0
{
    Unk_Vec4 field_00;   // +0x00 [V] 0
    Unk_Vec4 field_10;   // +0x10 [V] 0
    bool     field_20;   // +0x20 [V] true
    U8       pad_21[0x1f];
    float    field_40;   // +0x40 [V] -1
    float    field_44;   // +0x44 [V] -1
    U32      field_48;   // +0x48 [V] 0; spawn info field_80 (0x73c300)
    U8       pad_4c[0x14];
    U32      field_60;   // +0x60 [V] 0
    U8       pad_64[0xc];

    Unk_Camera1d0();   // 0x73ac40 (camera-fixed.cpp)
};

// NdGameObject slot +0x418 returns a rigid body (0x7e5470: rax = table + index * 0x120); unk/
// game-object.h declares it as returning U32.  Called through the vtable with the right type. [V]
typedef const RigidBody* (*Unk_GetBodyFn)(Process* pObj, U64 index);
static inline const RigidBody* Unk_GetObjectBody(Process* pObj, U64 index)
{
    return (*(Unk_GetBodyFn* const*)pObj)[0x418 / 8](pObj, index);
}

// CameraControlFixed (vtable 0x14d8de0, 76 slots; 0x300 bytes from the factory 0x73abb0).
class CameraControlFixed : public CameraControl
{
public:
    CameraControlFixed() {}                                            // inlined into the factory
    virtual ~CameraControlFixed();                                     // 0x73d170 / 0x73d180
    virtual void vf_10(I64 delta, uintptr_t lo, uintptr_t hi);         // 0x73ca60
    virtual I32  vf_60(Unk_ProcessSpawnInfo* pInfo);                   // 0x73c300
    virtual Unk_CameraBlend vf_188(const Unk_CameraStartInfo& info);   // 0x73c330
    virtual Unk_CameraLocation vf_198(const Unk_CameraLocation& loc);  // 0x73ca10
    virtual Unk_CameraLocation vf_1b8(const Unk_CameraLocation& loc);  // 0x73cab0 (not reconstructed)
    virtual StringId32 vf_258();                                       // +0x258 0x73c320 default DC settings id

    EntitySpawner* sub_073c6d0(Unk_CameraFixedSettings* pOut, StringId32 dcId, StringId32 spawnerId);
    // 0x73c6d0 [N assert function 'ReadSettingsFromDcAndSpawner', file '.\gamelib/camera/camera-control.h']
    void sub_073c860(const Locator& locWs, float fov, float f2bc, float f2b8);       // 0x73c860
    void sub_073c8f0(const BoundFrame& frame, float fov, float f2bc, float f2b8);    // 0x73c8f0
    void sub_073c960(Unk_CameraFixedSettings* pOut, const EntitySpawner* pSpawner); // 0x73c960
    void sub_073ca70(float a, float b, float c, float d, float e, float f, float g); // 0x73ca70

    Unk_Camera1d0 field_1d0;     // +0x1d0 [V]
    bool          field_240;     // +0x240 [V]
    U8            pad_241[0xf];
    BoundFrame    field_250;     // +0x250 [V] camera frame
    U8            pad_2b0[4];    // +0x2b0 not touched by this TU
    float         field_2b4;     // +0x2b4 [V] fov
    float         field_2b8;     // +0x2b8 [V]
    float         field_2bc;     // +0x2bc [V]
    float         field_2c0[7];  // +0x2c0 [V] 0x73ca70; [0] = -1 at start
    float         field_2dc;     // +0x2dc [V] property 0x27aca821 (default 1)
    bool          field_2e0;     // +0x2e0 [V] start info field_53
};

extern Unk_TypeRecord           g_162d0b0;   // type record "CameraControlFixed"
extern Unk_CameraFixedStartInfo g_162d140;   // "kCameraFixed" start info
extern Unk_CameraConfig         g_162d1a0;   // "kCameraFixed" (priority 2)
extern Unk_CameraFixedStartInfo g_162d1d0;   // "kCameraFixedOverride" start info
extern Unk_CameraConfig         g_162d230;   // "kCameraFixedOverride" (priority 3)

// ===========================================================================
// camera-shake.cpp (TU 742).  Section owner: o55-gcam-2.  Other agents may append.
// Per-screen lists of camera additives (2 screens): two lists of 5 procedural shakes
// (vt_14d9d60, 0x28 bytes) and one of 50 animated additives (vt_14d9da0, 0x50 bytes), plus one
// TU 735 object per screen.  Class names are placeholders (no registration record); the vtables
// have no destructor slots.  Times are clock ticks (1/300 s, g_1524a70.field_18->field_90).
// ===========================================================================
struct Unk_9f99e0_Entry;

// 32-bit tick / id members with their own assignment: the array-element copies in sub_074f570
// copy each of them separately from the plain members around them [V 0x74f69c, 0x74f7c5].
struct Unk_CameraShakeU32
{
    U32 m_value;
    Unk_CameraShakeU32() {}
    Unk_CameraShakeU32(U32 v) : m_value(v) {}
    Unk_CameraShakeU32& operator=(const Unk_CameraShakeU32& o) { m_value = o.m_value; return *this; }
    operator U32() const { return m_value; }
};
struct Unk_CameraShakeTicks
{
    I32 m_value;
    Unk_CameraShakeTicks(I32 v) : m_value(v) {}
    Unk_CameraShakeTicks& operator=(const Unk_CameraShakeTicks& o) { m_value = o.m_value; return *this; }
    operator I32() const { return m_value; }
};

// Procedural shake (vtable 0x14d9d60, 6 slots).  Constructor inlined into the static
// initialiser 0x751ca0 [V: +0x08 / +0x0c cleared].
class Unk_14d9d60
{
public:
    Unk_14d9d60() : m_startTime(0), m_duration(0) {}
    virtual Locator vf_00(const Locator& loc, float blend);         // 0x7507c0 apply
    virtual float   vf_08(const float& value, float x);              // 0x750d10 returns value
    virtual bool    vf_10();                                          // 0x750d20 expired
    virtual void    vf_18();                                          // 0x750d40 empty
    virtual bool    vf_20();                                          // 0x750d50 false
    virtual void    vf_28(Unk_ProcessFrames duration, float freq, float amplitude);   // 0x750d60 start

    Unk_CameraShakeTicks m_startTime;   // +0x08 [V] clock tick at start
    Unk_CameraShakeTicks m_duration;    // +0x0c [V] ticks
    float m_phase[3];    // +0x10 [V] random phases 0..2pi
    float m_freq;        // +0x1c [V]
    float m_amplitude;   // +0x20 [V]
};

// Animated additive (vtable 0x14d9da0, 8 slots).  Constructor inlined into the static
// initialiser [V: +0x2c..+0x3f cleared].
class Unk_14d9da0
{
public:
    Unk_14d9da0() : m_startTime(0), m_endTime(0), m_fadeIn(0), m_fadeOut(0), m_vel(0.0f) {}
    virtual Locator vf_00(const Locator& loc, float blend);         // 0x750df0 apply
    virtual float   vf_08(const float& value, float x);              // 0x751340 returns value
    virtual bool    vf_10();                                          // 0x751350 finished
    virtual void    vf_18();                                          // 0x7513e0 -> sub_0751c00
    virtual bool    vf_20();                                          // 0x7513f0 m_4c
    virtual void    Init(StringId32 id, StringId32 nameId, StringId32 animId, Unk_ProcessFrames fade,
                         Unk_ProcessFrames hold, float target, float f48, float speed, bool b4c,
                         bool b28);                                   // 0x751400 [N assert function 'Init']
    virtual void    vf_30(float phase);                               // 0x751590
    virtual void    vf_38(Unk_ProcessFrames fade);                    // 0x7515a0 end earlier

    Locator sub_07515d0() const;   // 0x7515d0 channel locator at the current phase
    Locator sub_07518f0() const;   // 0x7518f0 same at phase 0
    void    sub_0751c00();         // 0x751c00 advance the phase

    Unk_CameraShakeU32 m_id;      // +0x08 [V] lookup key of the callers
    Unk_CameraShakeU32 m_animId;  // +0x0c [V]
    Unk_CameraShakeU32 m_nameId;  // +0x10 [V] collected by GetArrayOfNameIds [N]
    Unk_CameraShakeU32 field_14;  // +0x14 [V] first sub_09d7100 argument (art-group item +0x50)
    Unk_CameraShakeU32 field_18;  // +0x18 [V] second sub_09d7100 argument (art-group item +0x28 -> +4)
    float      m_phase;       // +0x1c [V] 0..1
    float      m_speed;       // +0x20 [V] phase rate factor
    float      m_blend;       // +0x24 [V]
    bool       field_28;      // +0x28 [V] removable by sub_074fbc0
    Unk_CameraShakeTicks m_startTime;   // +0x2c [V]
    Unk_CameraShakeTicks m_endTime;     // +0x30 [V]
    Unk_CameraShakeTicks m_fadeIn;      // +0x34 [V] ticks
    Unk_CameraShakeTicks m_fadeOut;     // +0x38 [V] ticks
    float      m_vel;         // +0x3c [V] spring velocity of m_value
    float      m_value;       // +0x40 [V] spring value, follows m_target
    float      m_target;      // +0x44 [V]
    float      field_48;      // +0x48 [V] lower bound of the blend scale
    bool       field_4c;      // +0x4c [V] returned by vf_20
};

// TU 735 (gamelib/camera, unsorted; not reconstructed): per-screen object, 0x19c bytes [V: array
// stride 0x19c at 0x1639e60, constructor 0x738ee0 writes up to +0x18b].
struct Unk_Vec2f { float x, y; };   // passed packed in xmm0 [V 0x56ddca]
struct Unk_1639e60
{
    U32 m_data[0x19c / 4];

    Unk_1639e60();                                                  // 0x738ee0
    void    sub_0738840();                                          // 0x738840 clears the count at +0x180
    void    sub_0738850();                                          // 0x738850 update
    Locator sub_0738aa0(Locator loc, float blend, bool flag);       // 0x738aa0
    void    sub_0738e60(Unk_Vec2f v, float a, float b);             // 0x738e60 add (at most 16)
};

// Object at +0x1f4 of the fixed / animated / spline cameras (Unk_Camera1d0 +0x24) whose
// methods apply the additives; `this` is never read. [V 0x73a857]  INFERRED: empty class.
struct Unk_Camera1f4
{
    Locator sub_0750280(I32 screen, const Unk_Vec4& pos, const Unk_Vec4& target, const Unk_Vec4& up,
                        float blend, bool all);                     // 0x750280
    Locator sub_0750310(I32 screen, Locator loc, float blend, bool all);   // 0x750310
    float   sub_0750650(I32 screen, float value, float x);          // 0x750650
};

// Argument of sub_074fdc0 (Flicker, 0x609d00). [V offsets]
struct Unk_074fdc0Params
{
    StringId32 m_id;   // +0x00
    float      field_04;
    float      field_08;   // upper end of the input range
    float      field_0c;
    float      field_10;   // lower end of the input range
};

extern U8          g_162d0aa;          // 'Allow Manual Camera Shake' debug flag (owner TU UNRESOLVED)
extern float       g_153be28[4];       // curve coefficients (entry 5 of the table at g_153bdd8)

// TU 860 (gamelib, unsorted): rumble by settings id [N 'Unknown rumble settings: %s'].
void sub_084b110(I32 pad, StringId32 settingsId, bool flag, float a, float b);   // 0x84b110

void sub_074f560();
void sub_074f570(I32 screen);
void sub_074f850(I32 screen);
void sub_074f8a0(I32 pad);
void sub_074f8c0(I32 screen, StringId32 id, StringId32 nameId, StringId32 animId, Unk_ProcessFrames fade,
                 Unk_ProcessFrames hold, float target, float f48, float speed, bool b4c, bool restart,
                 bool b28);
void sub_074fa70(I32 screen, StringId32 id, Unk_ProcessFrames fade);
void GetArrayOfNameIds(StringId32* pOut, I32 maxNameIds, I32* pCount);
void sub_074fbc0(I32 screen, const StringId32* pIds, I32 count);
void sub_074fc80(I32 screen);
void sub_074fcf0();
void sub_074fd00(I32 screen, float target);
void sub_074fd60(I32 screen, Unk_ProcessFrames duration, float freq, float amplitude);
void sub_074fdc0(I32 screen, const Unk_074fdc0Params* p, float x);
void sub_074fea0(I32 screen, float target, float seconds);
void sub_0750200(I32 screen, StringId32 id, float phase);
void sub_07507a0(I32 screen, Unk_Vec2f v, float a, float b);

// ===========================================================================
// camera-animated.cpp (TU 738).  Section owner: o55-gcam-3.  Other agents may append.
// Cameras driven by a camera channel of an object's animation: CameraControlAnimated
// ("CameraControlAnimated", parent "CameraControl") and CameraControlAnimatedOverride.  Every
// frame the objects that play camera animations register a source (Unk_CameraAnimSource) in the
// per-screen TU 734 object g_1635820; the per-screen list g_162d4c0 collects the evaluated camera
// channels of the frame (AddAnimation, [N 'kMaxOneFrameCameraAnimations'], 50 entries).
// Types from '.\gamelib/camera/camera-animation-handle.h' (assert file of GetSource) are here too.
// ===========================================================================
#include "unk/anim-layer.h"   // Unk_AnimXform, Unk_AnimStateInstance(Track), AnimLayer

// Source of a camera animation (0x30 bytes): the record SendCameraUpdate (0x75fb20) fills, as
// Unk_CameraAnimUpdate there.  Entry constructor inlined in 0x2b7ae0 [V]: +0x00..+0x1c = 0,
// +0x20 = 1, +0x28 = -1, +0x2c = 0 (+0x10 not set).  Compared field by field by GetSource
// (0x741fb0) and 0x7370a0.
struct Unk_CameraAnimSource
{
    Unk_ProcessHandleRec* m_pRec;   // +0x00 [V] object handle
    U32  m_pid;                     // +0x08 [V]
    U32  pad_0c;
    U32  m_layerId;                 // +0x10 [V] AnimLayer m_20
    U32  m_instanceId;              // +0x14 [V] Unk_AnimStateInstance +0x164
    bool field_18;                  // +0x18 [V] GetSource matches only when clear
    U8   pad_19[3];
    U32  field_1c;                  // +0x1c [V] GetSource matches only when 1
    bool field_20;                  // +0x20 [V]
    U8   pad_21[7];
    I32  field_28;                  // +0x28 [V]
    U32  field_2c;                  // +0x2c [V] key of 0x73e860
};

// At most 16 sources plus a count (0x308 bytes).  Constructor 0x2b7ae0 (TU 345 copy); at
// CameraControlAnimated +0x350 and at the start of Unk_1635820.  [V]
struct Unk_CameraAnimSourceList
{
    Unk_CameraAnimSource m_sources[16];      // +0x000
    I32                  m_numAnimations;    // +0x300 [N 'i < m_numAnimations' in GetSource]
    bool                 field_304;          // +0x304 [V 0x737083] overflow warned

    Unk_CameraAnimSourceList();                                         // 0x2b7ae0 (TU 345)
    void sub_0737000(const Unk_CameraAnimSource* p);                    // 0x737000 add (warns when full)
    void sub_07370a0(const Unk_CameraAnimSource* p);                    // 0x7370a0 match / remove [I]
    bool sub_0737140(const Unk_CameraAnimSourceList* pOther) const;     // 0x737140 compare [I]
};

class CameraControlAnimated;

// Per-screen object of TU 734 (not reconstructed): 0x418 bytes; constructor 0x737930 builds the
// source list and a fixed array (count +0x308, capacity 16 at +0x30c, pointer +0x310 to storage
// +0x318).  The array destructor 0x73d4e0 clears +0x308 of both screens. [V]
struct Unk_1635820
{
    Unk_CameraAnimSourceList m_list;        // +0x000
    I32                      field_308;     // +0x308 [V] count
    U8                       pad_30c[0x418 - 0x30c];

    Unk_1635820();                                                      // 0x737930
    ~Unk_1635820()
    {
        // Preserve the two explicit count resets in the global array teardown (0x73d4e0).
        static_cast<volatile Unk_1635820*>(this)->field_308 = 0;
    }
    void sub_0737650(CameraControlAnimated* pCamera);                   // 0x737650 (camera start)
    void sub_0737720(CameraControlAnimated* pCamera);                   // 0x737720 (camera killed)
    void sub_07377b0(const Unk_CameraAnimSource* p);                    // 0x7377b0 (0x73d790)
};
// g_1635820[2] (0x1635820) and g_162d4c0[2] (0x162d4c0) are internal to camera-animated.cpp (lea access).

// Optional depth-of-field style block: five floats, the first < 0 meaning "unset". [V 0x741030
// lerps [0..3] as a vector and [4] alone when both [0] >= 0]  Role [I].
struct Unk_CameraAnimDof
{
    float v[5];
};
// +0x104 of the anim params (0x18 bytes, constructor 0x73f690). [V]
struct Unk_CameraAnimDofParam
{
    Unk_CameraAnimDof m_dof;     // +0x00 [V] -1, 0, 0, 0, 0
    bool              m_valid;   // +0x14 [V]

    Unk_CameraAnimDofParam();    // 0x73f690
};

// Evaluated camera channel of one animation (0x140 bytes; built by 0x736ea0, copied whole by
// AddAnimation).  Reset 0x73f6b0 gives the defaults.  [V] offsets; roles [I].
struct Unk_CameraAnimParams
{
    BoundFrame m_frame0;          // +0x000 [V] camera locator
    BoundFrame m_frame1;          // +0x060 [V] second frame (used when field_101)
    float      m_fov;             // +0x0c0 [V] -> CameraControlAnimated +0x290
    U32        field_c4;
    U32        field_c8;          // (+0xcc padding: not copied [V 0x73d660])
    Unk_Vec4   m_scale;           // +0x0d0 [V] (1,1,1,1)
    Unk_Vec4   m_rot;             // +0x0e0 [V] (0,0,0,1)
    Unk_Vec4   m_trans;           // +0x0f0 [V] 0
    bool       field_100;         // +0x100 [V] valid (0x741d70, 0x740ed0)
    bool       field_101;         // +0x101 [V] m_frame1 valid
    U8         pad_102[2];
    Unk_CameraAnimDofParam field_104;   // +0x104 [V]
    U32        field_11c;         // +0x11c [V] compared with CameraControlAnimated +0x2c4
    U32        field_120;         // +0x120
    U32        field_124;         // +0x124
    float      field_128;         // +0x128 [V] -1
    U32        field_12c;         // +0x12c [V] != 0 -> frame +0xc8
    float      field_130;         // +0x130 [V] -1; -> frame +0xc4
    float      field_134;         // +0x134 [V] 1
    float      field_138;         // +0x138 [V] 1; -> frame +0xe0

    Unk_CameraAnimParams();       // 0x741bd0 (INFERRED: inline in the original; TU 734 inlines it)
    void Reset();                 // 0x73f6b0 [I name]
};
Unk_CameraAnimParams sub_0736ea0(const Unk_CameraAnimSource* pSrc, U32 a);   // 0x736ea0 (TU 734)

// One frame's camera animation: params plus two caller values (0x150 bytes). [V 0x73d620]
struct Unk_CameraAnimEntry
{
    Unk_CameraAnimParams m_params;   // +0x000
    U32                  field_140;  // +0x140 [V] AddAnimation arg 2
    U32                  field_144;  // +0x144 [V] AddAnimation arg 3
};
// Per-screen list of the frame's camera animations (0x41b0 bytes).  [V]
struct Unk_CameraAnimList
{
    Unk_CameraAnimEntry m_entries[50];       // +0x0000 [N kMaxOneFrameCameraAnimations] (assert at 50)
    I32                 m_numAnimations;     // +0x41a0 [N 'm_numAnimations']

    Unk_CameraAnimList();                                                 // 0x741960
    void AddAnimation(Unk_CameraAnimParams anim, U32 a, U32 b);           // 0x73d620 [N assert function]
};

// Camera state copied from the params (0xe4 bytes, aligned 0xf0).  At CameraControlAnimated
// +0x1d0.  Default constructor 0x741890; built from params by 0x73e900. [V]
struct Unk_CameraAnimFrame
{
    BoundFrame        m_frame0;    // +0x00 [V]
    BoundFrame        m_frame1;    // +0x60 [V]
    float             m_fov;       // +0xc0 [V] params m_fov
    float             field_c4;    // +0xc4 [V] FLT_MAX; params +0x130
    bool              field_c8;    // +0xc8 [V] params +0x12c != 0
    bool              field_c9;    // +0xc9 [V] params +0x101 (m_frame1 valid)
    U8                pad_ca[2];
    Unk_CameraAnimDof field_cc;    // +0xcc [V] [0] = -1 when unset
    float             field_e0;    // +0xe0 [V] 1; params +0x138

    Unk_CameraAnimFrame();                                     // 0x741890
};
Unk_CameraAnimFrame sub_073e900(const Unk_CameraAnimParams& p);   // 0x73e900 frame from params
Unk_CameraAnimFrame sub_0741030(const Unk_CameraAnimFrame& a, const Unk_CameraAnimFrame& b, float t);   // 0x741030 blend

// Result of the frame visitor: frame plus a valid flag and one more byte. [V 0x741d10]
struct Unk_CameraAnimFrameResult
{
    Unk_CameraAnimFrame m_frame;   // +0x00
    bool                m_valid;   // +0xf0 [V]
    bool                field_f1;  // +0xf1 [V]

    Unk_CameraAnimFrameResult() : m_valid(false), field_f1(false) {}   // [V 0x741d10]
};
// Result of the transform visitor. [V 0x7420b0]
struct Unk_CameraAnimXformResult
{
    Unk_AnimXform m_xf;      // +0x00 scale (1), rotation (0,0,0,1), translation (0)
    bool          m_valid;   // +0x30 [V]
};

// Visitors over the instances of a state layer (vtables 0x14d9540 and 0x14d9578, 5 slots:
// D1, D0, default result, leaf, blend).  The base layout is INFERRED from the two vtables and
// the walkers 0x73e9f0 / 0x7421b0 that call slots +0x18 / +0x20.
class Unk_CameraAnimFrameVisitor
{
public:
    virtual ~Unk_CameraAnimFrameVisitor() {}
    virtual Unk_CameraAnimFrameResult vf_10() = 0;
    virtual bool vf_18(const Unk_AnimStateInstance* pInst, Unk_CameraAnimFrameResult* pOut) = 0;
    virtual Unk_CameraAnimFrameResult vf_20(const Unk_CameraAnimFrameResult& a,
                                            const Unk_CameraAnimFrameResult& b, float f0, float f1,
                                            float f2) = 0;
};
class Unk_CameraAnimXformVisitor
{
public:
    virtual ~Unk_CameraAnimXformVisitor() {}
    virtual Unk_CameraAnimXformResult vf_10() = 0;
    virtual bool vf_18(const Unk_AnimStateInstance* pInst, Unk_CameraAnimXformResult* pOut) = 0;
    virtual Unk_CameraAnimXformResult vf_20(const Unk_CameraAnimXformResult& a,
                                            const Unk_CameraAnimXformResult& b, float f0, float f1,
                                            float f2) = 0;
};

Unk_CameraAnimFrameResult sub_073e9f0(Unk_CameraAnimFrameVisitor* pVisitor, const Unk_AnimStateLayer* pLayer,
                                      const Unk_CameraAnimFrameResult& init);                 // 0x73e9f0
Unk_CameraAnimFrameResult sub_07421b0(Unk_CameraAnimFrameVisitor* pVisitor,
                                      const Unk_AnimStateInstanceTrack* pTrack,
                                      Unk_CameraAnimFrameResult init);                        // 0x7421b0

// Channel accumulator (0x44 bytes, constructor 0x73f5f0). [V 0x73f7b0]
struct Unk_CameraChannelResult
{
    Unk_AnimXform m_xf;          // +0x00 [V]
    U32           m_count;       // +0x30 [V] channels found (unsigned compare at 0x742140)
    U32           m_id;          // +0x34 [V] instance sub_09e2b40 of the first one
    float         field_38;      // +0x38 [V] -1
    I32           field_3c;      // +0x3c [V] summed
    float         field_40;      // +0x40 [V] -1

    Unk_CameraChannelResult();   // 0x73f5f0
};
// Channel query (0x58 bytes, constructor 0x73f5b0). [V offsets]
struct Unk_CameraChannelQuery;
typedef I32  (*Unk_CameraChannelModeFn)(Unk_CameraChannelQuery* pQuery, U32 id);
typedef bool (*Unk_CameraChannelFilterFn)(Unk_CameraChannelQuery* pQuery, Unk_CameraChannelResult* pResult, U32 id);
struct Unk_CameraChannelQuery
{
    Unk_Vec4                  field_00;   // +0x00 [V] 0
    Unk_Vec4                  field_10;   // +0x10 [V] (0,0,0,1)
    U64                       field_20;   // +0x20 [V] 0
    U64                       field_28;   // +0x28 [V] 0
    U64                       field_30;   // +0x30 [V] 0
    U32                       field_38;   // +0x38 [V] channel id passed to 0x73f920 [I]
    bool                      field_3c;   // +0x3c [V]
    bool                      field_3d;   // +0x3d [V] 1; read by 0x742100
    U8                        pad_3e[2];
    Unk_CameraChannelFilterFn field_40;   // +0x40 [V]
    Unk_CameraChannelModeFn   field_48;   // +0x48 [V] mode; 2 without it
    U64                       field_50;   // +0x50 [V] 0

    Unk_CameraChannelQuery();   // 0x73f5b0
};
struct Unk_073f920Ctx
{
    const Unk_AnimStateInstance* m_pInst;   // +0x00 [V]
    U64                          field_08;  // +0x08 [V] 0
};
bool sub_073f920(Unk_073f920Ctx* pCtx, U32 channel, Unk_CameraChannelQuery* pQuery, bool flag,
                 Unk_CameraChannelResult* pOut, I32 mode);                                    // 0x73f920
bool sub_073f7b0(const Unk_AnimStateInstance* pInst, Unk_CameraChannelQuery* pQuery,
                 Unk_CameraAnimXformResult* pOut, Unk_CameraChannelResult* pAccum);            // 0x73f7b0

// Iterator over the camera channels of an anim control (0x98 bytes).  Reset 0x73f630; Next
// 0x740520 (not reconstructed). [V offsets]
struct Unk_CameraAnimIterator
{
    BoundFrame m_frame;        // +0x00 [V] object frame
    void*      m_pAnimControl; // +0x60 [V]
    U32        field_68;
    U32        field_6c;
    U32        field_70;
    U32        field_74;
    I32        m_index;        // +0x78 [V] counted by 0x7414f0
    U32        field_7c;
    U64        field_80;
    U64        field_88;
    U64        field_90;

    Unk_CameraAnimIterator() { Reset(); }   // inlined in 0x7414f0 [V]
    void Reset();                           // 0x73f630
    bool sub_0740520(Unk_CameraAnimParams* pOut);   // 0x740520 next (not reconstructed)
};

// Start request of the animated cameras ("kCameraAnimated" g_162d2f0, "kCameraAnimatedOverride"
// g_162d420); the config records give 0x70 bytes. [V 0x742415]
struct Unk_CameraAnimatedStartInfo : public Unk_CameraStartInfo
{
    U32                             field_54;   // +0x54 [V] -> camera +0x2c4
    U32                             field_58;   // +0x58 [V] -> camera +0x2cc
    bool                            field_5c;   // +0x5c [V] -> camera +0x2d9
    bool                            field_5d;   // +0x5d [V] -> camera +0x2da
    U8                              pad_5e[2];
    float                           field_60;   // +0x60 [V] 1 -> camera +0x2d0
    bool                            field_64;   // +0x64 [V] -> camera +0x2d8
    bool                            field_65;   // +0x65 [V] -> camera +0x2db
    U8                              pad_66[2];
    const Unk_CameraAnimSourceList* field_68;   // +0x68 [V] compared by vf_190

    Unk_CameraAnimatedStartInfo()
        : field_54(0), field_58(0), field_5c(false), field_5d(false), field_60(1.0f), field_64(false),
          field_65(false), field_68(NULL)
    {
    }
};

// CameraControlAnimated (vtable 0x14d9050, 77 slots; 0x660 bytes from the factory 0x73d390).
class CameraControlAnimated : public CameraControl
{
public:
    CameraControlAnimated() {}                                                // inlined into the factories
    virtual ~CameraControlAnimated() {}                                      // 0x7418e0 / 0x7418f0
    virtual I32  vf_60(Unk_ProcessSpawnInfo* pInfo);                          // 0x73e1a0
    virtual void vf_158();                                                    // 0x73e1c0 OnKillProcess
    virtual Unk_CameraBlend vf_188(const Unk_CameraStartInfo& info);          // 0x73dee0
    virtual bool vf_190(const Unk_CameraStartInfo& info);                     // 0x73e200
    virtual void vf_1b0();                                                    // 0x73e290 (not reconstructed)
    virtual Unk_CameraLocation vf_1b8(const Unk_CameraLocation& loc);         // 0x73eca0 (not reconstructed) signature [I]
    virtual bool vf_1e8() { return false; }                                   // +0x1e8 0x2b7ad0 (TU 345 copy)
    virtual void vf_258(const Unk_CameraAnimParams& p);                       // +0x258 0x740f30
    virtual void vf_260(const Unk_CameraAnimFrame& frame);                    // +0x260 0x7413a0

    void sub_0740ed0(const Unk_CameraAnimParams& p, I32 priority, U32 id);    // 0x740ed0 offer params
    void sub_0740f80(const Unk_CameraAnimSource* p);                          // 0x740f80
    Unk_CameraAnimatedStartInfo sub_0740f90() const;                          // 0x740f90 start info of the current state

    Unk_CameraAnimFrame      m_frame;       // +0x1d0 [V]
    I32                      field_2c0;     // +0x2c0 [V] -1 at start; highest priority accepted
    StringId32               field_2c4;     // +0x2c4 [V] start info field_54
    U32                      pad_2c8;
    U32                      field_2cc;     // +0x2cc [V] start info field_58 (0: any)
    float                    field_2d0;     // +0x2d0 [V] start info field_60
    float                    field_2d4;     // +0x2d4 [V] FLT_MAX at start
    bool                     field_2d8;     // +0x2d8 [V] start info field_64
    bool                     field_2d9;     // +0x2d9 [V] start info field_5c
    bool                     field_2da;     // +0x2da [V] start info field_5d
    bool                     field_2db;     // +0x2db [V] start info field_65
    U8                       pad_2dc[4];
    Unk_Camera1d0            field_2e0;     // +0x2e0 [V] (field_48 at +0x328 = spawn info field_80)
    Unk_CameraAnimSourceList field_350;     // +0x350 [V]
};

class CameraControlAnimatedOverride : public CameraControlAnimated
{
public:
    CameraControlAnimatedOverride() {}
    virtual ~CameraControlAnimatedOverride();                                 // 0x741910 / 0x741920
    virtual bool vf_218();                                                    // 0x741940 false
    virtual bool vf_250();                                                    // 0x741950 true
};

extern Unk_TypeRecord              g_162d260;   // type record "CameraControlAnimated"
extern Unk_CameraAnimatedStartInfo g_162d2f0;   // "kCameraAnimated" start info
extern Unk_CameraConfig            g_162d360;   // "kCameraAnimated" (priority 2)
extern Unk_TypeRecord              g_162d388;   // type record "CameraControlAnimatedOverride"
extern Unk_CameraAnimatedStartInfo g_162d420;   // "kCameraAnimatedOverride" start info
extern Unk_CameraConfig            g_162d490;   // "kCameraAnimatedOverride" (priority 3)
extern I32                         g_1520554;   // .data: only this camera id is accepted, -1 = any [V] (owner TU UNRESOLVED)

void sub_073d500(I32 screen);                                                // 0x73d500 clear the frame's lists (RunCameras)
void sub_073d540(Unk_CameraAnimParams anim, U32 a, U32 b, I32 screen);       // 0x73d540
void sub_073d790(I32 screen, const Unk_CameraAnimSource* p);                 // 0x73d790 (SendCameraUpdate and others)
void sub_073d840(void* pAnimControl, BoundFrame* pFrame);                    // 0x73d840 (not reconstructed)
void sub_073e860(U32 key, Unk_CameraAnimSourceList* pOut, U32 screen);       // 0x73e860
float sub_07404a0(const Unk_Vec4& v);                                        // 0x7404a0 fov from a lens value
void sub_07414f0(void* pAnimControl, BoundFrame* pFrame, U32 cam, U32 b, I32 screen);   // 0x7414f0

// Light updates collected for "ndi_lightN" (0x7413f0, from light-update.cpp TU 911): 0xb8-byte
// record, same layout as the file-local Unk_LightUpdate of light-update.cpp.
struct Unk_LightUpdate
{
    char  m_name[0x80];     // +0x00
    float m_values[11];     // +0x80
    float m_angles[3];      // +0xac
};
void sub_07413f0(U32 index, const Unk_LightUpdate* pUpdate);                 // 0x7413f0

// Appended by o55-gply-1 (bow-aim-control.cpp): TU 860, same TU as sub_084b110; also declared
// file-locally by nd-script-funcs.cpp.  Stops the rumble settingsId on pad [I].
void sub_084b350(I32 pad, StringId32 settingsId);   // 0x84b350

// camera-interface.cpp (TU 337, not reconstructed): a process by index (argument forwarded to
// 0x748060; 0 passed by character-util.cpp).  Result used as a Process (handle +0x78 / id +0x8c)
// [V 0x37b92].  Appended by o55-gply-3.
Process* sub_028c6b0(U32 index);   // 0x28c6b0

// t1ps4 game/camera/tracking-spline.cpp (TU 344).  Appended by o55-gmisc-1.  A path of up to
// kMaxNumPoints (256) points kept in a ring buffer, followed by a critically damped spring
// (0x2b5d80).  Member of the camera-zoom2.cpp camera (TU 340, 0x29d970 calls 0x2b5a40, AddPoint,
// 0x2b5d80).  The class name is UNRESOLVED.  Offsets [V 0x2b5a40..0x2b5d80], roles [I].
struct Unk_02b5a40
{
    int32_t  m_numPoints;      // +0x0000 [N 'm_numPoints <= kMaxNumPoints']
    int32_t  m_start;          // +0x0004 ring index of the oldest point
    uint8_t  pad_08[8];
    Unk_Vec4 m_points[0x100];  // +0x0010 kMaxNumPoints [N] = 0x100 [V assert 0x2b5b36]
    Unk_Vec4 m_pos;            // +0x1010 current position on the path
    int32_t  m_id;             // +0x1020 serial from a static counter (0x2b5a53)
    uint8_t  pad_1024[0xc];
    Unk_Vec4 m_vel;            // +0x1030 spring velocity (0x2b5f5f)

    void     sub_02b5a40(const Unk_Vec4& pos);       // reset at pos
    void     AddPoint(const Unk_Vec4& p);            // 0x2b5a70 [string-evidence]
    Unk_Vec4 sub_02b5b80() const;                    // path length (splatted)
    void     sub_02b5d40(const Unk_Vec4& offset);    // translate everything
    Unk_Vec4 sub_02b5d80(float dt, float omega);     // advance m_pos along the path, return it
};

// camera-manager.cpp (TU 741) GetPtr 0x747420 [N string-evidence, lead]: asserts
// 'index >= 0 && index < kNumScreens', returns the screen's manager process (access hooks) or NULL.
// Appended by o55-ghud-2 (tu_0377.cpp only tests the result).
Unk_CameraManager* GetPtr(I32 index);

// camera-interface.cpp (TU 337, not reconstructed); appended by o55-gmac-1 for
// player-move-scripted.cpp.  Forwards to camera-manager.cpp's Get(index) (0x748060) and then to
// 0x749c20 with (*pCamera, the 8 bytes at pParams, p).  rdx is never read [V abi 0x28c780].
// Roles UNRESOLVED.
void sub_028c780(U32 index, void* const* pCamera, U32 unused, const uint64_t* pParams, void* p);   // 0x28c780
// Object (.bss) whose address player-move-scripted.cpp passes as *pCamera [V 0x520a0d].
extern uint8_t g_158ad80[];

// camera-manager.cpp (TU 741).  Appended by o55-gbeh-5 (behavior-scavenge.cpp): a sphere (pPos,
// radius) tested against a screen's camera (sub_0748060) [V abi 0x748160]; role [I] on screen.
// nd-script-funcs.cpp keeps a private two-argument declaration (proposal: use this one).
bool sub_0748160(I32 screen, const Unk_Vec4* pPos, float radius);

// camera-manager.cpp (TU 741) 0x74a110, not reconstructed; appended by o55-glib-2 (nd-actor-viewer.cpp
// 0x6f8333 passes a manager, a Locator and 1).  [V abi: rdi, rsi, dl]; role UNRESOLVED.
void sub_074a110(Unk_CameraManager* pMgr, const Locator* pLoc, bool a);

// Appended by o55-gply-19 for player/player-throw-object.cpp (TU 487).
// camera-interface.cpp (TU 337) 0x28c7d0, not reconstructed (58 callers): sub_074dd20 of the
// screen's manager (sub_0748060) with a copy of *ppConfig [V 0x28c7d0].  INFERRED: a camera of
// that configuration (same pointer-to-config convention as sub_0749c20); TU 487 compares the
// result's +0x30 (Process::field_30) with 0x32b86952 and writes a float at +0x208.
CameraControl* sub_028c7d0(I32 screen, const Unk_CameraConfig* const* ppConfig);   // 0x28c7d0
// bss object passed by address to sub_028c7d0 (20+ users, e.g. 0x487190, 0x4c0060).  Type
// INFERRED (camera configuration, as the argument of sub_028c7d0).
extern Unk_CameraConfig g_158a780;

// ===========================================================================
// t1ps4 game/camera/camera-interface.cpp (TU 337).  Appended by o55-gply-21.  Other agents may
// append.  Per-screen camera helpers called by the game and its script functions, and the
// game's camera interface object (g_158a5d0, vtable vt_149c610) that camera-manager.cpp
// calls through the pointer g_1637a70 (set by sub_0747ff0 from GameInitInternal 0xd45b).
// ===========================================================================

// Configuration reference returned through sret by 0x74dce0, so not trivially copyable [V].
// The `const Unk_CameraConfig* const*` parameters above (sub_0749c20, sub_028c7d0) are the
// same object at the ABI level.  INFERRED type.
struct Unk_CameraConfigRef
{
    const Unk_CameraConfig* m_p;
    Unk_CameraConfigRef(const Unk_CameraConfig* p) : m_p(p) {}
    Unk_CameraConfigRef(const Unk_CameraConfigRef& o) : m_p(o.m_p) {}
};

// Node of the manager's camera list (Unk_CameraManager +0xc8 points at the sentinel; walked
// forward by 0x28bce0, backward by 0x748420).  [V]
struct Unk_CameraListNode
{
    Unk_CameraListNode* m_pNext;     // +0x00 [V]
    Unk_CameraListNode* m_pPrev;     // +0x08 [V 0x748438]
    Unk_ProcessHandle   m_hCamera;   // +0x10 [V] camera process
};

// Camera request (persistent request list Unk_CameraManager +0x2c0, current request at manager
// +0x1e0).  Only the offsets camera-interface.cpp reads.  Name INFERRED.
struct Unk_CameraRequest
{
    U8                      pad_00[0x10];
    const Unk_CameraConfig* m_pConfig;   // +0x10 [V 0x28be84, 0x28bf5a]
    U8                      pad_18[0x28];
    U32                     field_40;    // +0x40 [V 0x28bf43] packed kind: class in bits 28..31
    U8                      pad_44[0x54];
    bool                    field_98;    // +0x98 [V 0x28bec9]
};

// Per-screen state of camera-interface.cpp (g_158a370[2], stride 0x50 [V]).  Roles from the
// script functions that call the accessors [I].
struct Unk_CameraScreenState
{
    Locator  field_00;   // +0x00 [V 0x28c910] stored by camera-store-locator
    Unk_Vec4 field_20;   // +0x20 [V 0x28ca10] aim override point
    Unk_Vec4 field_30;   // +0x30 [V 0x28ca40] aim override direction
    I32      field_40;   // +0x40 [V] aim override: 0 none, 1 point, 2 direction
    U32      field_44;   // +0x44 [V 0x28c6f0] setting (camera-set-default-follow)
    U32      field_48;   // +0x48 [V 0x28c080] last value of field_44 applied
    bool     field_4c;   // +0x4c [V 0x28c960] restore the stored locator

    // Inlined into the static initialiser 0x28d6a0 [V 0x28d853..0x28d8b8]: identity locator,
    // field_30 = +z, +0x40..+0x4c cleared.
    Unk_CameraScreenState()
        : field_00(_mm_setzero_ps(), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f)), field_20(_mm_setzero_ps()),
          field_30(_mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f)), field_40(0), field_44(0), field_48(0),
          field_4c(false)
    {
    }
};

// Ray of a screen's camera (sret, 0x20 bytes) returned by 0x28cdd0:
// 0x28cd40 adds the two vectors.  INFERRED layout and roles.
struct Unk_CameraRay
{
    Unk_Vec4 m_pos;
    Unk_Vec4 m_dir;
};
Unk_CameraRay sub_028cdd0(U32 screen);   // 0x28cdd0

// Game camera interface (vtable vt_149c610, 7 slots; object g_158a5d0 with a water detector
// at +0x10, initialised by 0x28d6a0).  Class name UNRESOLVED.
class Unk_149c610
{
public:
    Unk_149c610();   // inline in camera-interface.cpp (static initialiser 0x28d6a0; o55-gply-23)
    virtual void vf_00(Unk_CameraManager* pMgr);                                    // 0x28d640 empty
    virtual void vf_08(Unk_CameraManager* pMgr);                                    // 0x28d650 empty
    virtual void vf_10(Unk_CameraManager* pMgr);                                    // 0x28c080
    virtual Unk_CameraLocation vf_18(const Unk_CameraManager* pMgr,
                                     const Unk_CameraLocation& loc);                // 0x28c110 AdjustToWaterSurface
    virtual Unk_CameraLocation vf_20(const Unk_CameraManager* pMgr,
                                     const Unk_CameraLocation& loc);                // 0x28d660
    virtual bool vf_28(Unk_CameraManager* pMgr, Unk_CameraRequest* pReq, bool flag);   // 0x28be60
    virtual bool vf_30(Unk_CameraManager* pMgr, const Unk_CameraRequest* pReq,
                       const Unk_CameraRequest* pCurrent);                          // 0x28bf30

    U8 pad_08[8];
    U8 field_10[0x90];   // +0x10 Unk_WaterDetector (sub_0948730 at 0x28d8d8); size [I]
    float field_a0;       // +0xa0 [V 0x28c596] previous view height relative to water
    bool field_a4;        // +0xa4 [V 0x28c5e5] keep view below surface [I]
};
extern Unk_149c610 g_158a5d0;

extern Unk_TypeRecord   g_158ac90;   // type record "CameraControlFollow" (camera-follow.cpp)
extern Unk_TypeRecord   g_158a688;   // type record "CameraControlStrafe" (camera-strafe.cpp)
extern Unk_TypeRecord   g_158a9d8;   // type record "ICameraControlZoom" (camera-zoom2.cpp)
extern Unk_TypeRecord   g_163a2c8;   // type record "CameraControlPivot" (TU 744)
extern Unk_TypeRecord   g_1637938;   // type record "CameraControlSpline" (TU 740)
extern Unk_CameraConfig g_158a5a0;   // "kCameraCheat" (this TU)
extern Unk_CameraConfig g_158a270;   // "kCameraContextualLook" (TU 336)
extern Unk_CameraConfig g_158afd0;   // "kCameraSwim" (TU 346)
extern Unk_CameraConfig g_1588800;   // "kCameraKnockedDown" (TU 331)
// "kCameraFollow" (camera-follow.cpp) is g_158ad80 above, declared U8[] by player-move-scripted.

// camera-manager.cpp (TU 741), not reconstructed.  [V abi]; roles [I].
CameraControl* sub_0748420(Unk_CameraManager* pMgr, bool flag);                 // 0x748420 current camera
void sub_07470f0(Unk_CameraRequest* pReq, Unk_CameraConfigRef config,
                 const Unk_CameraStartInfo* pInfo);                              // 0x7470f0 restart a request
Unk_CameraConfigRef sub_074dce0(Unk_CameraManager* pMgr, bool flag);            // 0x74dce0 config of sub_0748420 or kCameraNone
CameraControl* sub_074dd20(Unk_CameraManager* pMgr, Unk_CameraConfigRef config);   // 0x74dd20 camera by config
CameraControl* sub_074de20(Unk_CameraManager* pMgr, StringId32 id);              // 0x74de20 camera by Process +0x30
bool sub_074ebf0(Unk_CameraManager* pMgr, StringId32 id);                        // 0x74ebf0 flag request (+0x39)
bool sub_074ec40(Unk_CameraManager* pMgr, StringId32 id, Unk_CameraBlend blend); // 0x74ec40 clear request (+0x38), reap
void sub_074ec90(Unk_CameraManager* pMgr, Unk_CameraBlend blend);                // 0x74ec90 clear all requests, reap
void sub_074dab0(Unk_CameraManager* pMgr);                                       // 0x74dab0 free the request list

// camera-interface.cpp (TU 337) functions besides sub_028c6b0 / sub_028c780 / sub_028c7d0 above.
bool      sub_028bb20(const CameraControl* pCam);
bool      sub_028bba0(const Unk_CameraConfigRef& config);
bool      sub_028bc20(const Process* p);
bool      sub_028bce0(U32 screen);
U32       sub_028c6d0(U32 screen);
void      sub_028c6f0(U32 screen, U32 value, I32 priority);
CameraControl* sub_028c800(U32 screen, StringId32 id);
void      sub_028c820(U32 screen, StringId32 id);
void      sub_028c840(U32 screen, StringId32 id);
void      sub_028c870(U32 screen, StringId32 id, float seconds);
void      sub_028c8c0(U32 screen);
void      sub_028c8f0(U32 screen);
void      sub_028c910(U32 screen);
void      sub_028c960(U32 screen);
bool      sub_028c980(U32 screen, Locator* pOut);
void      sub_028c9c0(U32 screen, const Locator* pLoc);
const Locator* sub_028c9f0(U32 screen);
void      sub_028ca10(U32 screen, const Unk_Vec4* pPoint);
void      sub_028ca40(U32 screen, float a, float b);
void      sub_028cbe0(U32 screen);
bool      sub_028cc00(U32 screen, Unk_Vec4* pOut);
Unk_Vec2f sub_028cc30(U32 screen);
Unk_Vec2f sub_028cd40(U32 screen);
U32       sub_028d5d0(U32 id, Process* pPlayer);

// ===========================================================================
// t1ps4 game/camera/camera-follow.cpp (TU 342).  Appended by o55-gply-22.  Other agents may
// append.  CameraControlFollow ("CameraControlFollow", parent "CameraControl"; vtable 0x149ce88,
// 105 slots; 0x8740 bytes from the factory 0x2a82c0).  Subclasses CameraControlKnockedDown,
// CameraControlStick(T1) share the size.  Slots defined inline in a header are emitted in
// TU 331 (0x286a70..0x286ad0).
// ===========================================================================
class EntitySpawner;
struct Unk_CastJob;          // unk/ndphys.h
struct Unk_ProbeFilter28;    // unk/ndphys.h
struct Unk_Event;            // unk/process.h

// Configurations compared by CameraControlFollow's start (0x2a8520) through relro pointers
// 0x1512d48 / 0x1512d58.  Names UNRESOLVED.  g_158a9b0 keeps the type player-script.cpp gives it.
extern uint8_t          g_158a9b0[];
extern Unk_CameraConfig g_158a1c0;

// Start info of the follow camera: the base start info plus a float at +0x54 (tail padding of
// the base; the static initialiser 0x2b5510 stores -1 there for "kCameraFollow").  [V 0x2a8577]
struct Unk_CameraFollowStartInfo : public Unk_CameraStartInfo
{
    float field_54;   // +0x54 [V] passed in xmm0 to CameraStartInternal

    // Inlined into the static initialisers 0x286ae0 / 0x28d6a0 (o55-gply-23): the base
    // constructor's stores, then +0x54 = -1 [V 0x286bae, 0x28d7d5].
    Unk_CameraFollowStartInfo() : field_54(-1.0f) {}
};

// Settings record of the follow camera (DC record 0x190 bytes, copied whole by 0x2ad1c0; held
// at CameraControlFollow +0x8150).  Only the offsets the reconstructed code reads.  [V]
struct Unk_CameraFollowSettings : public Unk_CameraSettings
{
    U8    pad_60[0x124 - 0x60];
    float field_124[9];   // +0x124 [V 0x2a9efe] copied to CameraControlFollow +0x82e0 (tension mode > 1)
    float field_148[9];   // +0x148 [V 0x2a9e93] copied to CameraControlFollow +0x82e0 (tension mode <= 1)
    U8    pad_16c[0x17c - 0x16c];
    float field_17c;      // +0x17c [V 0x2aa384] spring target
    float field_180;      // +0x180 [V 0x2aa37d] spring target (moving or tension mode >= 2)
    float field_184;      // +0x184 [V 0x2ad194] scale of the up vector stored at +0x8320
    U8    pad_188[0x190 - 0x188];
};

// Member at CameraControlFollow +0x8440 (camera-follow TU 746 code, no path).  Constructor
// 0x753e50: +0x00 / +0x08 cleared, +0x110 = 1, +0x114 qword 0.  Size 0x120 INFERRED (next
// touched offset of the camera is +0x8564).  Name UNRESOLVED.
struct Unk_Camera8440
{
    void* field_00;   // +0x00 [V 0x753ef0] relocated pointer
    void* field_08;   // +0x08 [V 0x753ef0] relocated pointer
    U8    pad_10[0x100];
    float field_110;  // +0x110 [V] 1.0
    U32   field_114;  // +0x114 [V] 0
    U32   field_118;  // +0x118 [V] 0
    U32   pad_11c;

    Unk_Camera8440();                                         // 0x753e50
    void     sub_0753ef0(I64 delta, uintptr_t lo, uintptr_t hi);   // 0x753ef0 relocate +0x00 / +0x08
    void     sub_0753eb0();                                   // 0x753eb0 (when field_00 is set)
    Unk_Vec4 sub_0754a00(float t) const;                     // 0x754a00 curve value at t (x, y used) [I]
};

// Sphere cast job member (havok-collision-cast.cpp TU 958): constructor sub_0936f00, destructor
// sub_0927c10.  Both are defined inline in camera-follow.cpp (melee-probes.cpp pattern).  [V]
struct Unk_CameraCastJob
{
    alignas(16) U8 m_job[0xd0];
    Unk_CameraCastJob();
    ~Unk_CameraCastJob();
};

// 200 simple probes (ndphys Unk_SimpleProbe, 0xa0 bytes each) at CameraControlFollow +0x450:
// the constructor loop of 0x2a8300 initialises the result part of each [V 0x2a8390].  The
// constructor is defined inline in camera-follow.cpp.  Wrapper type INFERRED.
struct Unk_CameraFollowProbes
{
    alignas(16) U8 m_data[200 * 0xa0];
    Unk_CameraFollowProbes();
};

class CameraControlFollow : public CameraControl
{
public:
    CameraControlFollow();                                              // 0x2a8300
    virtual ~CameraControlFollow();                                     // 0x2b5480 / 0x2b54c0
    virtual void vf_10(I64 delta, uintptr_t lo, uintptr_t hi);          // 0x2aa2e0
    virtual void vf_78(Unk_Event* pEvent);                              // 0x2b5410
    virtual Unk_CameraBlend vf_188(const Unk_CameraStartInfo& info);    // 0x2a8520
    virtual bool vf_190(const Unk_CameraStartInfo& info);               // 0x2a84c0
    virtual void vf_1a8(const Unk_CameraLocation&);                     // +0x1a8 0x2b37e0 [I] TU 342 call sites
    virtual Unk_CameraLocation vf_1b8(const Unk_CameraLocation& loc);   // +0x1b8 0x2b29b0 [I]
    virtual void vf_1d0();                                              // +0x1d0 0x2ae840
    virtual bool vf_200();                                              // +0x200 0x286a00 returns true (TU 331; o55-gply-23)

    virtual bool vf_258();                                              // +0x258 0x286a70 returns field_8628 (TU 331)
    virtual void vf_260(Unk_CameraFollowSettings* pOut, const EntitySpawner* pSpawner);   // +0x260 0x2ad2e0 (this unused) [V abi]
    virtual void MaintainTargetPoint(Unk_Vec4 point);                   // +0x268 0x2abbc0 [N]; return type UNRESOLVED
    virtual Unk_Vec4 vf_270();                                          // +0x270 0x2ab950
    virtual float vf_278();                                             // +0x278 0x2b2920
    virtual bool vf_280();                                              // +0x280 0x286a80 returns true (TU 331)
    virtual Unk_ProbeFilter28 vf_288();                                 // +0x288 0x2b2730 probe filter
    virtual Unk_Vec4 vf_290();                                          // +0x290 0x2a87b0 up axis (0, 1, 0)
    virtual void vf_298(const Unk_Vec4& v);                             // +0x298 0x286a90 +0x86c0 = v, +0x86b1 = 1 (TU 331)
    virtual void vf_2a0(const Unk_Vec4& v);                             // +0x2a0 0x2ad5e0
    virtual void CameraStartInternal(Process* pTarget, StringId32 spawnerId, const Locator* pLoc,
                                     bool b8, bool b9, float f);        // +0x2a8 0x2a87c0 [N]; roles [I]
    virtual StringId32 vf_2b0();                                        // +0x2b0 0x2ace70 default DC settings id
    virtual void vf_2b8();                                              // +0x2b8 0x2ad060 reads the settings
    virtual float vf_2c0();                                             // +0x2c0 0x2aa440
    virtual Unk_Vec4 vf_2c8(const Unk_Vec4&);                           // +0x2c8 0x2aa450 [I] TU 342 call sites
    virtual bool vf_2d0();                                              // +0x2d0 0x2b21b0
    virtual void vf_2d8(bool,const Unk_CameraLocation*,Unk_Vec4*,Unk_Vec4*,float);  // +0x2d8 0x2ae2f0 [I] TU 342 call sites
    virtual float vf_2e0();                                             // +0x2e0 0x2b2760 [I abi]
    virtual float vf_2e8();                                             // +0x2e8 0x2ace60 0.22
    virtual Unk_Vec4 vf_2f0();                                          // +0x2f0 0x2ab800
    virtual Unk_Vec4 vf_2f8();                                          // +0x2f8 0x2ab8b0
    virtual Unk_Vec4 vf_300();                                          // +0x300 0x2ab7c0
    virtual Unk_Vec4 vf_308(const Unk_Vec4& v);                         // +0x308 0x286ab0 returns v (TU 331)
    virtual bool vf_310();                                              // +0x310 0x2b28d0
    virtual bool vf_318(Unk_Vec4*,void*,const Unk_Vec4*,bool,const Unk_Vec4*,const Unk_CameraLocation*,float);  // +0x318 0x2ad600 [I] TU 342 call sites
    virtual void vf_320(void*,Unk_Vec4*,const Unk_Vec4*,const Unk_Vec4*,bool,bool,void*,float*,const Unk_Vec4*);  // +0x320 0x2b1780 [I] TU 342 call sites
    virtual void vf_328(void*, Unk_Vec4*, const Unk_Vec4*, const Unk_Vec4*, bool, bool, void*, float*, const Unk_Vec4*); // +0x328 0x2b1850 [I call 0x2b2aa5]
    virtual float vf_330();                                             // +0x330 0x2af500
    virtual void vf_338();                                              // +0x338 0x286ac0 empty (TU 331)
    virtual const Unk_CameraFollowSettings* vf_340();                   // +0x340 0x286ad0 &g_1589be0 (TU 331)

    float    sub_02a99c0();                                             // 0x2a99c0
    void     sub_02a9e80();                                             // 0x2a9e80
    Unk_Vec4 sub_02a9f70(const Unk_Vec4& base, const Unk_Vec4& dir, float t, float scale);   // 0x2a9f70
    void     sub_02aa2b0(Process* pTarget, const Locator* pLoc);       // 0x2aa2b0
    void     sub_02aa320();                                             // 0x2aa320
    EntitySpawner* sub_02ad1c0(Unk_CameraFollowSettings* pOut, StringId32 dcId, StringId32 spawnerId);
    // 0x2ad1c0 [N assert function 'ReadSettingsFromDcAndSpawner', file '../../shared/src\gamelib/camera/camera-control.h']
    bool     sub_02b1340();                                             // 0x2b1340 [V abi: this only, al]

    Unk_Vec4          field_1d0;        // +0x1d0 [V 0x2a833f] 0
    Unk_Vec4          field_1e0;        // +0x1e0 0
    Unk_Vec4          field_1f0;        // +0x1f0 0
    Unk_Vec4          field_200;        // +0x200 0; dotted with the up axis (0x2b293c)
    Unk_Vec4          field_210;        // +0x210 0
    Unk_Vec4          field_220;        // +0x220 0
    Unk_Vec4          field_230;        // +0x230 0
    U8                pad_240[0x20];
    Unk_Vec4          field_260;        // +0x260 0
    Unk_Vec4          field_270;        // +0x270 0
    U8                pad_280[0x10];
    Unk_Vec4          field_290;        // +0x290 0
    Unk_Vec4          field_2a0;        // +0x2a0 0
    Unk_Vec4          field_2b0;        // +0x2b0 0
    Unk_Vec4          field_2c0;        // +0x2c0 0
    float             field_2d0;        // +0x2d0 0
    float             field_2d4;        // +0x2d4 0; returned by vf_330
    float             field_2d8;        // +0x2d8 0
    float             field_2dc;        // +0x2dc 0
    U8                pad_2e0[0x20];
    Unk_CameraCastJob m_job300;         // +0x300 [V] sphere cast job; valid test in vf_310
    Unk_CameraLocation field_3d0;       // +0x3d0 [V 0x2a836c]
    U32               pad_420;
    U32               field_424[8];     // +0x424 [V 0x2a837e] 0 (one 32-byte store; types UNRESOLVED)
    U32               pad_444[3];
    Unk_CameraFollowProbes field_450;   // +0x450 [V] 200 simple probes
    Unk_CameraFollowSettings field_8150;       // +0x8150 [V 0x2ad078] settings (sub_02ad1c0)
    float             field_82e0[9];    // +0x82e0 [V 0x2a9e80] values selected by the tension mode
    U8                pad_8304[0x8320 - 0x8304];
    Unk_Vec4          field_8320;       // +0x8320 [V 0x2ad1a2] up axis * settings field_184
    Unk_Vec4          field_8330;       // +0x8330 [V] 0
    U8                pad_8340[0x10];
    U32               field_8350;       // +0x8350 [V] 0
    U32               pad_8354;
    float             field_8358;       // +0x8358 [V 0x2aa420] spring velocity [I], 0
    float             field_835c;       // +0x835c [V 0x2aa429] spring value [I]
    Unk_CameraCastJob m_job8360;        // +0x8360 [V] sphere cast job
    U8                pad_8430[0x10];
    Unk_Camera8440    field_8440;       // +0x8440 [V]
    U8                pad_8560[4];
    float             field_8564;       // +0x8564 [V 0x2aa2b3] passed to CameraStartInternal
    U8                pad_8568[0x8584 - 0x8568];
    U32               field_8584;       // +0x8584 [V] 0
    U32               field_8588;       // +0x8588 [V] 0
    U8                pad_858c[0x85c0 - 0x858c];
    bool              field_85c0;       // +0x85c0 [V 0x2ad5ec] set by vf_2a0
    U8                pad_85c1[0xf];
    Unk_Vec4          field_85d0;       // +0x85d0 [V 0x2ad5e4] vf_2a0
    U8                pad_85e0[8];
    U32               field_85e8;       // +0x85e8 [V] 0
    U32               field_85ec;       // +0x85ec [V 0x2ae850] 0; g_156a480 +0x1c0 (vf_1d0)
    U32               field_85f0;       // +0x85f0 [V] 0
    U32               field_85f4;       // +0x85f4 [V] 0
    U32               field_85f8;       // +0x85f8 [V] 0
    U8                pad_85fc[0x8624 - 0x85fc];
    U32               field_8624;       // +0x8624 [V] 0
    bool              field_8628;       // +0x8628 [V 0x2acece] (vf_258)
    U8                pad_8629[0x8634 - 0x8629];
    U32               field_8634;       // +0x8634 [V] 0
    U8                pad_8638[0x8688 - 0x8638];
    U32               field_8688;       // +0x8688 [V] 0
    U8                pad_868c[0x86b1 - 0x868c];
    bool              field_86b1;       // +0x86b1 [V] false (vf_298)
    U8                pad_86b2[0x86c0 - 0x86b2];
    Unk_Vec4          field_86c0;       // +0x86c0 [V 0x286a94] set by vf_298 (o55-gply-23)
    Unk_Vec4          field_86d0;       // +0x86d0 [V 0x2ab931] vf_2f8
    Unk_Vec4          field_86e0;       // +0x86e0 [V 0x2ab88a] vf_2f0
    bool              field_86f0;       // +0x86f0 [V 0x2a876a] set by vf_188
    U8                pad_86f1[0x86fc - 0x86f1];
    U32               field_86fc;       // +0x86fc [V] 0
    U32               field_8700;       // +0x8700 [V] 0
    U8                pad_8704;
    bool              field_8705;       // +0x8705 [V 0x2af510] cleared with +0x8706 by one word store
    bool              field_8706;       // +0x8706 [V]
    U8                pad_8707;
    U32               field_8708;       // +0x8708 [V] 0
    U32               pad_870c;
    U32               field_8710;       // +0x8710 [V] 0
    U32               pad_8714;
    U32               field_8718;       // +0x8718 [V] 0
    U32               pad_871c;
    U32               field_8720;       // +0x8720 [V] 0
    bool              field_8724;       // +0x8724 [V] false; true: vf_188 keeps the start ticks
    bool              field_8725;       // +0x8725 [V] true; passed to CameraStartInternal by sub_02aa2b0
    U8                pad_8726[0x8740 - 0x8726];
};

// ===========================================================================
// Subclasses of CameraControlFollow.  Appended by o55-gply-23.  Other agents may append.
// Class names and parents from the type-registration records [N]; none adds data (factories
// allocate 0x8740 bytes and only replace the vtable after the CameraControlFollow constructor).
// ===========================================================================

// Settings record returned by CameraControlFollow::vf_340 (.bss 0x1589be0; owner TU UNRESOLVED).
// Type INFERRED from the slot's declared return type.
extern Unk_CameraFollowSettings g_1589be0;

// TU 1155 (gamelib/camera, not reconstructed): registers a configuration (stores m_kind into
// its default start info, keeps the largest m_size in .bss 0x172e0d0).  Tail-called by the
// Unk_CameraConfig constructor 0x286860.  [V abi: rdi only]
void sub_0a26d30(Unk_CameraConfig* pConfig);   // 0xa26d30
// Also TU 1155 (tu_1155.cpp, o55-weap-1): text of a packed kind, '<class>:<index>' (index in hex
// above 0xfff) in a 0x20-byte buffer from allocator context 0xb [V 0xa26c80; caller 0x74b285];
// the largest registered configuration size [V 0xa26d60].
char* sub_0a26c80(const Unk_CameraKind* pKind);   // 0xa26c80
U32   sub_0a26d60(void);                          // 0xa26d60

// TU 331 (unsorted): CameraControlKnockedDown (vtable 0x149b910; parent "CameraControlFollow";
// type record .bss 0x1588710, configuration "kCameraKnockedDown" g_1588800).
class CameraControlKnockedDown : public CameraControlFollow
{
public:
    virtual ~CameraControlKnockedDown();                                // 0x286900 / 0x286940
    virtual Unk_CameraBlend vf_188(const Unk_CameraStartInfo& info);    // +0x188 0x2868d0
    virtual StringId32 vf_2b0();                                        // +0x2b0 0x2868c0
};

// CameraControlStick (vtable 0x149d1e0, parent "CameraControlFollow") and CameraControlStickT1
// (vtable 0x149d538, parent "CameraControlStick").  Registered by camera-interface.cpp (TU 337:
// factories 0x28baa0 / 0x28bae0, type records .bss 0x158a420 / 0x158a4b0, configuration
// "kCameraCheat" g_158a5a0); the overrides are in TU 343 (unsorted, not reconstructed).
// Signatures of the overrides are those of the CameraControlFollow slots.
class CameraControlStick : public CameraControlFollow
{
public:
    virtual ~CameraControlStick();                                      // 0x2b5920 / 0x2b5960
    virtual Unk_CameraBlend vf_188(const Unk_CameraStartInfo& info);    // +0x188 0x2b5660
    virtual StringId32 vf_2b0();                                        // +0x2b0 0x2b5650
    virtual Unk_Vec4 vf_2f0();                                          // +0x2f0 0x2b5810
    virtual Unk_Vec4 vf_2f8();                                          // +0x2f8 0x2b58d0
    virtual Unk_Vec4 vf_300();                                          // +0x300 0x2b57d0
    virtual bool vf_310();                                              // +0x310 0x2b56a0
    virtual void vf_320(void*,Unk_Vec4*,const Unk_Vec4*,const Unk_Vec4*,bool,bool,void*,float*,const Unk_Vec4*);  // +0x320 0x2b5690 [I] TU 342 call sites
    virtual void vf_328(void*, Unk_Vec4*, const Unk_Vec4*, const Unk_Vec4*, bool, bool, void*, float*, const Unk_Vec4*); // +0x328 0x2b56c0 [I call 0x2b2aa5]
};

class CameraControlStickT1 : public CameraControlStick
{
public:
    virtual ~CameraControlStickT1();                                    // 0x2b59b0 / 0x2b59f0
    virtual StringId32 vf_2b0();                                        // +0x2b0 0x2b5910
};

// ---- play-1: relro pointer to a camera configuration (see g_158a9b0 above), compared with
// CameraControl +0x118 by weapon/process-weapon-base.cpp 0x6c1acf [V]. ----
extern const Unk_CameraConfig* const g_1512d48;
// ---- end play-1 ----

// ---- play-8 (player-inventory.cpp, TU 464) ----
// Animated camera of the inventory (player-inventory.cpp 0x460240), passed by address.
extern Unk_CameraConfig g_158aeb0;
// ---- end play-8 ----

// [I] Camera request from the multiplayer menu at 0x37214d.
bool sub_074e7d0(Unk_CameraManager*, Unk_CameraConfigRef, U32, const Unk_CameraBlend*, const Unk_CameraStartInfo*);

// ---- opus-night: TU 973 ----
// 0x955a80 (TU 973, called by camera-manager.cpp 0x74bfd0 / 0x74efb0 for each list node): true
// when the node's camera is gone, faded out, or its vf_210 says so.  Role INFERRED.
bool sub_0955a80(Unk_CameraListNode* pNode);   // 0x955a80
// ---- end opus-night ----

#endif // UNK_CAMERA_H
