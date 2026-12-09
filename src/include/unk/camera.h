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
          field_14(-1.0f), field_18(false), field_19(false), field_50(false)
    {
        m_hTarget.m_pRec = NULL;
        m_hTarget.m_id = 0;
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
    virtual void vf_1a8() {}                                           // +0x1a8 0x2871a0
    virtual void vf_1b0() {}                                           // +0x1b0 0x2869b0
    virtual Unk_CameraLocation vf_1b8(const Unk_CameraLocation& loc) = 0;  // +0x1b8 (Fixed 0x73cab0) signature [I]
    virtual void vf_1c0();                                             // +0x1c0 0x7432e0
    virtual void vf_1c8(const Unk_ProcessFrames& time, I32 curve);     // +0x1c8 0x7432f0 blend out [I]
    virtual void vf_1d0() {}                                           // +0x1d0 0x2871b0
    virtual I32  vf_1d8() { return 0; }                                // +0x1d8 0x2869c0 return type UNRESOLVED
    virtual void vf_1e0(Process* pTarget);                             // +0x1e0 0x7439c0
    virtual bool vf_1e8() { return true; }                             // +0x1e8 0x2869d0
    virtual I32  vf_1f0() { return 0; }                                // +0x1f0 0x2869e0 return type UNRESOLVED
    virtual float vf_1f8() { return field_134; }                       // +0x1f8 0x2869f0
    virtual I32  vf_200() { return 0; }                                // +0x200 0x2871c0 return type UNRESOLVED
    virtual I32  vf_208() { return 0; }                                // +0x208 0x286a10 return type UNRESOLVED
    virtual bool vf_210();                                             // +0x210 0x743230 target lost [I]
    virtual bool vf_218() { return true; }                             // +0x218 0x286a20
    virtual I32  vf_220() { return 0; }                                // +0x220 0x286a30 return type UNRESOLVED
    virtual void vf_228();                                             // +0x228 0x743360 debug line
    virtual void vf_230();                                             // +0x230 0x743570 empty
    virtual bool vf_238() { return true; }                             // +0x238 0x286a40 use the up override [I]
    virtual Unk_Vec4 vf_240(bool useVector);                           // +0x240 0x742d10 up axis [I]
    virtual float vf_248() { return -1.0f; }                           // +0x248 0x286a50 blend speed, < 0 = timed [I]
    virtual I32  vf_250() { return 0; }                                // +0x250 0x286a60 return type UNRESOLVED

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

    I32   m_startTime;   // +0x08 [V] clock tick at start
    I32   m_duration;    // +0x0c [V] ticks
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

    StringId32 m_id;          // +0x08 [V] lookup key of the callers
    StringId32 m_animId;      // +0x0c [V]
    StringId32 m_nameId;      // +0x10 [V] collected by GetArrayOfNameIds [N]
    U32        field_14;      // +0x14 [V] first sub_09d7100 argument (art-group item +0x50)
    U32        field_18;      // +0x18 [V] second sub_09d7100 argument (art-group item +0x28 -> +4)
    float      m_phase;       // +0x1c [V] 0..1
    float      m_speed;       // +0x20 [V] phase rate factor
    float      m_blend;       // +0x24 [V]
    bool       field_28;      // +0x28 [V] removable by sub_074fbc0
    I32        m_startTime;   // +0x2c [V]
    I32        m_endTime;     // +0x30 [V]
    I32        m_fadeIn;      // +0x34 [V] ticks
    I32        m_fadeOut;     // +0x38 [V] ticks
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

extern Unk_14d9d60 g_1637be0[2][5];
extern StringId32  g_1637d70;          // rumble settings id 0x1673844e
extern Unk_14d9d60 g_1637d80[2][5];
extern Unk_14d9da0 g_1637f10[2][50];
extern StringId32  g_1639e50;          // rumble settings id 0xb6f7f708
extern Unk_1639e60 g_1639e60[2];
extern I32         g_163a198[2];       // count of g_1637d80
extern I32         g_163a1a0[2];       // count of g_1637be0
extern I32         g_163a1a8[2];       // count of g_1637f10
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

#endif // UNK_CAMERA_H
