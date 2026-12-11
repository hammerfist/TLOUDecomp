// fullscreen-effects.cpp
//
// TU 604 (0x6093c0..0x60e17e, 38 functions; 37 reconstructed here).  Reconstruction by render-49.
// Original path (unique-cpp-path-string; also the file argument of the particle spawn at 0x60a6ad
// and of the 'm_pSettings' assert in Flicker at 0x609d5d):
//   c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/render/fullscreen-effects.cpp
//
// Two kinds of object.
//  * Unk_14c78d8 (vtable 0x14c78d8, 7 slots, 0x660 bytes; g_15f9590[2], screens 0 / 1): a per-screen
//    effect object (screen index +0x63c, settings script pointer +0x08) with five 0xa0-byte particle
//    slots (BoundFrame, a direction, a particle reference; sub_060a370 / sub_060a610) and five 0x90-byte
//    BoundFrame records (sub_060be90).  Its update gate (slot +0x20), setter (slot +0x28), the frame
//    step (slot +0x30), the low-health overlay sub_060c760 and the curve sub_060ca20 are here.
//  * Three lists of full-screen HUD quads (vtables 0x14c7920 / 0x14c7970 / 0x14c7998, base 0x14c7948
//    with three pure slots, inlined constructor registering with the TU 614 singleton sub_061cda0).
//    Each holds two arrays (index 0 / 1: count at +0x08, items at +0x10); slot +0x00 resolves the
//    textures of every item from its DC record (LookupPointer) and registers its alpha setting(s),
//    slots +0x08 / +0x10 draw the items at 1280x720.  Lists, item tables and constructor-argument
//    arrays are built by the static initialiser 0x60dcd0.
// Names: all placeholders except Flicker (curated).  Roles INFERRED from the code unless marked.
//
// Flicker (0x609d00, vf_18) was added by render-50 after fixing the conflicting declarations: Character
// slot +0x718 now returns a pointer (unk/game-object.h), CameraControl slot +0x1f0 a bool
// (unk/camera.h), and 0x6c5070 / 0x6c5170 are declared in unk/render.h.  It calls sub_074fea0 and
// sub_074f8c0, but not sub_074fdc0 (see below).
// camera.h's comment on Unk_074fdc0Params ("Argument of sub_074fdc0 (Flicker, 0x609d00)") does not hold:
// sub_074fdc0's only caller is 0x50cb0 (two calls) [V xrefs], and Flicker does not call it.
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <x86intrin.h>

#include "unk/bound-frame.h"   // BoundFrame, Locator, Unk_Binding
#include "unk/camera.h"        // g_172db10, sub_028c6b0, Process
#include "unk/game-object.h"   // Unk_ParticleRef, g_16970f0, sub_08cffe0
#include "unk/game-ai.h"       // GetPlayer
#include "unk/game-interactable.h"   // g_15198f8 (difficulty)
#include "unk/game-net.h"      // g_151dbf8, sub_03eb190
#include "unk/game-player.h"   // g_15f5110
#include "unk/joint-modifiers.h"   // sub_0a74fc0
#include "unk/ndlib-fx.h"      // g_1a85e50
#include "unk/ndlib-io.h"      // sub_00fad40
#include "unk/process.h"       // Clock
#include "unk/render.h"        // HUD quads, sub_0af6720, sub_0bcbaa0, sub_0cd1360, g_1526220, g_181e640, g_15f90b8
#include "unk/script.h"        // LookupPointer
#include "unk/startup.h"       // g_156a488
#include "unk/state-script.h"  // Unk_ScriptPointer

#define UNK_AT(T, p, off) (*(T*)((U8*)(p) + (off)))
// Virtual call through a slot of an object whose header type declares no vtable. [I]
#define UNK_VCALL(R, obj, off, ...) \
    ((R(*)(void*, ##__VA_ARGS__))((*(void***)(obj))[(off) / 8]))

#define FSE_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/render/fullscreen-effects.cpp"

// ---------------------------------------------------------------------------------------------
// Per-screen effect object (vtable 0x14c78d8).
// ---------------------------------------------------------------------------------------------

// 0xa0-byte particle slot (five at +0x30) [V ctor 0x609530, 0x60a610].
struct Unk_14c78d8Slot
{
    BoundFrame      m_frame;     // +0x00
    bool            m_60;        // +0x60 [V] set (with m_6c / m_88) by sub_060a370
    U8              pad_61[3];
    float           m_64;        // +0x64 [V] argument a of sub_060b3b0
    U32             m_68;        // +0x68 [V] 0 at construction; clock frame stamp (sub_060b3b0)
    I32             m_6c;        // +0x6c [V] 0 at construction; clock frame stamp
    float           m_70;        // +0x70 [V] argument c of sub_060b3b0; 0 on reset (vf_10)
    U32             m_74;        // +0x74 [V] rolling index 0..3 (g_15f9588, sub_060b3b0)
    float           m_78;        // +0x78 [V] direction x (atan2f second argument)
    float           m_7c;        // +0x7c [V] direction y (atan2f first argument)
    float           m_80;        // +0x80 [V] argument b of sub_060b3b0
    U32             m_84;        // +0x84 [V] repeat count: +1 when 'repeat', else 0 (sub_060b3b0)
    float           m_88;        // +0x88 [V] 1 when player 'screen' exists, else 0 (sub_060a370)
    U8              pad_8c[4];
    Unk_ParticleRef m_90;        // +0x90 [V] spawned effect 0x80bd2b65 (0x10 bytes with padding)

    Unk_14c78d8Slot() : m_68(0), m_6c(0) {}
    void sub_060a610();
    // The return value is not used by the callers [abi: rax set+used]; it is the inc/and result.
    void sub_060b3b0(I32 screen, const BoundFrame* pFrame, bool repeat, float a, float b, float c,
                     bool flag);
};

// 0x90-byte block (five at +0x360) [V ctor 0x609530 (BoundFrame at +0x370 + 0x90 k, zero stores
// +0x3d0 / +0x3dc + 0x90 k), sub_060a1e0 (+0x3d8 / +0x3dc / +0x3e0 + 0x90 k)].  The five end at
// +0x630, the first scalar member.  sub_060be90 writes +0x00 and the BoundFrame at +0x10.
struct Unk_14c78d8Frame
{
    float      m_00;             // +0x00 [V] settings +0x44 (sub_060be90); lifetime in seconds (sub_060b7a0)
    U8         pad_04[0xc];
    BoundFrame m_frame;          // +0x10
    I32        m_70;             // +0x70 [V] 0 at construction; clock frame stamp (sub_060be90)
    U32        m_74;             // +0x74 [V] refresh count: 0 when added, +1 per refresh (sub_060be90)
    bool       m_78;             // +0x78 [V] set by sub_060a1e0
    U8         pad_79[3];
    I32        m_7c;             // +0x7c [V] 0 at construction; clock frame stamp
    float      m_80;             // +0x80 [V] settings +0x50; fade-out time in seconds (sub_060b7a0)
    U8         pad_84[0xc];

    Unk_14c78d8Frame() : m_70(0), m_7c(0) {}
};

class Unk_14c78d8
{
public:
    explicit Unk_14c78d8(I32 screen);
    virtual ~Unk_14c78d8();                       // +0x00 0x609520 / +0x08 0x609760 INFERRED: destructor pair
    virtual void vf_10();                         // +0x10 0x609770 reset
    virtual void vf_18(const struct Unk_FseSource* pSrc, BoundFrame* pDefault);   // +0x18 0x609d00 Flicker (curated name; rsi / rdx passed to sub_060a1e0)
    virtual void vf_20(BoundFrame* pFrame);       // +0x20 0x60a0e0
    virtual void vf_28(const U32* p);             // +0x28 0x60a190
    virtual void vf_30(float dt);                 // +0x30 0x60a1a0

    // Same-TU functions not reconstructed (prototypes from `abi`: rdi, plus rsi / xmm0 where read).
    void sub_060a1e0(const struct Unk_FseSource* pSrc, BoundFrame* pDefault);
    I32  sub_060a370(BoundFrame* pFrame);
    void sub_060a6f0();
    void sub_060b7a0();
    void sub_060be90(BoundFrame* pFrame);
    void sub_060c040(float dt);
    void sub_060c760();
    float sub_060ca20(float x);

    Unk_ScriptPointer m_08;      // +0x08 [V] settings script value (+0x54 float, seconds) read in vf_20
    U32               m_20;      // +0x20 [V] set by vf_28
    Unk_14c78d8Slot   m_030[5];  // +0x30
    U32               m_350;     // +0x350 [V] 0 at construction
    U8                pad_354[0xc];
    Unk_14c78d8Frame  m_360[5];  // +0x360
    I32               m_630;     // +0x630 [V] 0 at construction; count of m_360 entries used
    I32               m_634;     // +0x634 [V] clock frame stamp (set by 0x60a1e0)
    U32               m_638;     // +0x638
    I32               m_63c;     // +0x63c [V] screen index (constructor argument)
    bool              m_640;     // +0x640
    float             m_644;     // +0x644 [V] level eased towards the health target (sub_060c760)
    bool              m_648;     // +0x648
    I32               m_64c;     // +0x64c [V] clock frame stamp read by sub_060c760
    float             m_650;     // +0x650 [V] pulse level (sub_060c760); not set by the constructor
    U8                pad_654[0xc];   // INFERRED: size 0x660 from the array stride [V 0x60e14f]
};
static_assert(sizeof(BoundFrame) == 0x60, "BoundFrame");
static_assert(sizeof(Unk_14c78d8Slot) == 0xa0, "Unk_14c78d8Slot");
static_assert(offsetof(Unk_14c78d8, m_360) == 0x360, "Unk_14c78d8");
static_assert(sizeof(Unk_14c78d8Frame) == 0x90, "Unk_14c78d8Frame");
static_assert(offsetof(Unk_14c78d8, m_64c) == 0x64c, "Unk_14c78d8");
static_assert(sizeof(Unk_14c78d8) == 0x660, "Unk_14c78d8");

// @func 0x00609530 sym=_ZN11Unk_14c78d8C2Ei
// Constructor.  The script pointer is cleared (load count -1); every slot and block gets a default
// BoundFrame and zeroed counters.
Unk_14c78d8::Unk_14c78d8(I32 screen)
    : m_08{NULL, -1, 0, NULL}, m_20(0), m_350(0), m_630(0), m_634(0), m_638(0), m_63c(screen),
      m_640(false), m_644(0.0f), m_648(false), m_64c(0)
{
}

// @func 0x00609520 sym=_ZN11Unk_14c78d8D2Ev
// @func 0x00609760 sym=_ZN11Unk_14c78d8D0Ev
// Empty (bare ret); the deleting form tail-calls operator delete.  INFERRED: virtual destructor.
Unk_14c78d8::~Unk_14c78d8()
{
}

// @func 0x00609d00 sym=_ZN11Unk_14c78d85vf_18EPK13Unk_FseSourceP10BoundFrame
// Flicker [N assert function name].  Applies the camera settings 0x179bea87, updates the sources
// (sub_060a1e0), then, with a non-zero difficulty and g_15f5110 +0x331 set: while fewer than
// (settings +0x8c) seconds have passed since m_638 it shakes the screen (sub_074fea0, amplitude
// settings +0x80 times net buff 0x1e87dc81) once (settings +0x90) seconds have passed, when
// g_15f90b8 +4 is set and the camera is not 0x94d7772d; otherwise it starts the flicker animation
// 0x651f03fd (anim 0x5646b90b or 0x21e174e1 by sub_03eb190), scaled by the player's slot +0x718
// object for camera 0xd78aaa7, and restarts the m_638 timer.  m_64c gets the frame stamp unless it
// returned early (camera names 0x19d7b399 / 0x462fb37a, or the final-camera byte without the debug
// flag g_162d0aa).  Roles INFERRED.  [V]
void Unk_14c78d8::vf_18(const Unk_FseSource* pSrc, BoundFrame* pDefault)
{
    RECON_ASSERT(Unk_ScriptPointerGet(&m_08) != NULL, "m_pSettings", FSE_FILE, "Flicker", 0x518);
    float scale = 1.0f;
    sub_084b110(m_63c, 0x179bea87, false, 1.0f, -1.0f);
    if (!g_15f90b8.m_00[1])
        return;
    Process* pCam = sub_028c6b0(m_63c);
    bool special = false;
    if (pCam != NULL)
    {
        if (pCam->field_30 == 0x94d7772d)
            special = true;
        else if (pCam->field_30 == 0x19d7b399 || pCam->field_30 == 0x462fb37a)
            return;
    }
    sub_060a1e0(pSrc, pDefault);
    if (g_15198f8.sub_00727f0() != 0 && g_15f5110[0x331] != 0)
    {
        Clock* pClock = sub_0a74fc0();
        void* pSettings = sub_00fad40(&m_08);
        if (pClock->m_frame - (I32)m_638 < (I32)(UNK_AT(float, pSettings, 0x8c) * 300.0f))
        {
            pClock = sub_0a74fc0();
            pSettings = sub_00fad40(&m_08);
            if (pClock->m_frame - (I32)m_638 >= (I32)(UNK_AT(float, pSettings, 0x90) * 300.0f))
            {
                if (UNK_AT(U8, &g_172db10[m_63c], 0x2d0) && !g_162d0aa)
                    return;
                if ((g_15f90b8.m_00[4] & (U8)(special ^ 1)) != 0)
                {
                    Character* pPlayer = GetPlayer(m_63c);
                    const I32 screen = m_63c;
                    float amount = UNK_AT(float, sub_00fad40(&m_08), 0x80);
                    Unk_ProcessHandle h;
                    h.m_pRec = NULL;
                    h.m_id = 0;
                    if (pPlayer != NULL)
                    {
                        h.m_pRec = pPlayer->m_pHandle;
                        h.m_id = pPlayer->field_8c;
                    }
                    amount = g_151dbf8.sub_038d490(0x1e87dc81, h, 1.0f, NULL) * amount;
                    sub_074fea0(screen, amount, UNK_AT(float, sub_00fad40(&m_08), 0x84));
                }
            }
        }
        else
        {
            if (UNK_AT(U8, &g_172db10[m_63c], 0x2d0) && !g_162d0aa)
                return;
            Character* pPlayer = GetPlayer(m_63c);
            if (pPlayer != NULL)
            {
                void* pObj = pPlayer->vf_718();
                if (pCam != NULL && pObj != NULL && pCam->field_30 == 0xd78aaa7)
                {
                    if (((CameraControl*)pCam)->vf_1f0())
                        scale = sub_06c5170(pObj);
                    else
                        scale = sub_06c5070(pObj);
                }
            }
            if (!(special | (g_15f5110[0x72] != 0 && g_15f5110[0x71] != 0)))
            {
                const bool alt = sub_03eb190();
                const I32 screen = m_63c;
                const StringId32 anim = alt ? 0x5646b90b : 0x21e174e1;
                Unk_ProcessHandle h;
                h.m_pRec = NULL;
                h.m_id = 0;
                if (pPlayer != NULL)
                {
                    h.m_pRec = pPlayer->m_pHandle;
                    h.m_id = pPlayer->field_8c;
                }
                const float target = g_151dbf8.sub_038d490(0x1e87dc81, h, 1.0f, NULL) * scale;
                Unk_ProcessFrames fade;
                fade.m_value = 0;
                Unk_ProcessFrames hold;
                hold.m_value = 30;
                sub_074f8c0(screen, 0x651f03fd, 0x651f03fd, anim, fade, hold, target, 0.0f, 1.0f, false, true,
                            false);
            }
            m_638 = sub_0a74fc0()->m_frame;
        }
    }
    m_64c = sub_0a74fc0()->m_frame;
}

// @func 0x0060a0e0 sym=_ZN11Unk_14c78d85vf_20EP10BoundFrame
// Runs sub_060be90 when g_15f90b8[1] is set, the screen's final camera byte +0x2d0 is clear, the
// screen's process (sub_028c6b0) is absent or not one of two names, and at least (setting +0x54 x
// 300) clock ticks have passed since m_634.
void Unk_14c78d8::vf_20(BoundFrame* pFrame)
{
    if (!g_15f90b8.m_00[1])
        return;
    if (UNK_AT(U8, &g_172db10[m_63c], 0x2d0))
        return;
    Process* pProc = sub_028c6b0(m_63c);
    if (pProc != NULL && (pProc->field_30 == 0x19d7b399 || pProc->field_30 == 0x462fb37a))
        return;
    Clock* pClock = sub_0a74fc0();
    void* pSettings = sub_00fad40(&m_08);
    if (pClock->m_frame - m_634 < (I32)(UNK_AT(float, pSettings, 0x54) * 300.0f))
        return;
    sub_060be90(pFrame);
}

// @func 0x0060a190 sym=_ZN11Unk_14c78d85vf_28EPKj
void Unk_14c78d8::vf_28(const U32* p)
{
    m_20 = *p;
}

// @func 0x0060a1a0 sym=_ZN11Unk_14c78d85vf_30Ef
void Unk_14c78d8::vf_30(float dt)
{
    sub_060a6f0();
    sub_060b7a0();
    sub_060c040(dt);
    sub_060c760();
}

// Effect source as sub_060a1e0 reads it (caller: 0x609d00).  File-local overlay; roles INFERRED.
struct Unk_FseSource
{
    U8                pad_00[8];
    Unk_ProcessHandle m_08;      // +0x08 [V] process whose BoundFrame (+0xd0) is used for kind 1
    U8                pad_18[0x88];
    StringId32        m_a0;      // +0xa0 [V] 0xd5078efe: no particle spawn
    U32               m_a4;      // +0xa4 [V] kind 0..7 (switch)
};

// @func 0x0060a1e0 sym=_ZN11Unk_14c78d811sub_060a1e0EPK13Unk_FseSourceP10BoundFrame
// Stamps m_634 with the clock frame, picks a frame by kind (0: source +0x880, 1: the handle's process
// +0xd0 or pDefault, 2: source +0x890, 7: pDefault; 3..6 and others: none), adds / refreshes the slot
// for it and spawns its particle unless m_a0 is 0xd5078efe; then sub_060a6f0 and, when settings
// +0x4c is set, re-arms the m_630 used blocks.
// UNRESOLVED: source +0x880 and +0x890 are only 0x10 apart, so they cannot both be BoundFrames of
// one layout; the kinds probably use different source types.
void Unk_14c78d8::sub_060a1e0(const Unk_FseSource* pSrc, BoundFrame* pDefault)
{
    m_634 = sub_0a74fc0()->m_frame;
    BoundFrame* pFrame;
    switch (pSrc->m_a4) {
    case 0:
        pFrame = (BoundFrame*)((U8*)pSrc + 0x880);
        break;
    case 1: {
        Process* pProc = Unk_ProcessFromHandle(pSrc->m_08.m_pRec, pSrc->m_08.m_id);
        pFrame = pProc != NULL ? (BoundFrame*)((U8*)pProc + 0xd0) : pDefault;
        break;
    }
    case 2:
        pFrame = (BoundFrame*)((U8*)pSrc + 0x890);
        break;
    case 7:
        pFrame = pDefault;
        break;
    default:
        goto update;
    }
    {
        const I32 index = sub_060a370(pFrame);
        if (index >= 0 && pSrc->m_a0 != 0xd5078efe)
            m_030[index].sub_060a610();
    }
update:
    sub_060a6f0();
    if (UNK_AT(U8, sub_00fad40(&m_08), 0x4c) && m_630 > 0) {
        for (I32 i = 0; i < m_630; ++i) {
            const float value = UNK_AT(float, sub_00fad40(&m_08), 0x50);
            m_360[i].m_78 = true;
            m_360[i].m_7c = sub_0a74fc0()->m_frame;
            m_360[i].m_80 = value;
        }
    }
    m_648 = false;
}

// Settings read four times before each sub_060b3b0 call (+0x34, +0x38, +0x3c floats, +0x40 byte).
// @func 0x0060a370 sym=_ZN11Unk_14c78d811sub_060a370EP10BoundFrame
// Returns the slot of pFrame: an existing slot with the same binding whose world position is closer
// than 0.75 (refreshed with mode 1), else a new slot (mode 0, after arming every unarmed slot and
// sub_060b7a0); -1 when all five are used.
I32 Unk_14c78d8::sub_060a370(BoundFrame* pFrame)
{
    if (m_350 == 5)
        return -1;
    if (m_350 > 0) {
        for (I32 i = 0; i < m_350; ++i) {
            Unk_14c78d8Slot* pSlot = &m_030[i];
            if (*pFrame == pSlot->m_frame) {
                const __m128 a = pFrame->GetLocatorWs().m_pos.m;
                const __m128 b = pSlot->m_frame.GetLocatorWs().m_pos.m;
                const __m128 d = _mm_sub_ps(b, a);
                if (0.75f > _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(d, d)))) {
                    const I32 screen = m_63c;
                    const float fa = UNK_AT(float, sub_00fad40(&m_08), 0x34);
                    const float fb = UNK_AT(float, sub_00fad40(&m_08), 0x38);
                    const float fc = UNK_AT(float, sub_00fad40(&m_08), 0x3c);
                    const bool flag = UNK_AT(U8, sub_00fad40(&m_08), 0x40) != 0;
                    pSlot->sub_060b3b0(screen, pFrame, 1, fa, fb, fc, flag);
                    return i;
                }
            }
        }
        for (I32 i = 0; i < m_350; ++i) {
            Unk_14c78d8Slot* pSlot = &m_030[i];
            if (pSlot->m_60)
                continue;
            Character* pPlayer = GetPlayer(m_63c);
            float value = 0.0f;
            if (pPlayer != NULL) {
                // Original behaviour: the health fraction is fetched and discarded; 1 is stored.
                ((Unk_HealthIface*)UNK_AT(void*, pPlayer, 0x3e8))->vf_110();
                value = 1.0f;
            }
            pSlot->m_88 = value;
            pSlot->m_6c = sub_0a74fc0()->m_frame;
            pSlot->m_60 = true;
        }
    }
    const I32 n = m_350;
    m_350 = n + 1;
    Unk_14c78d8Slot* pSlot = &m_030[n];
    const I32 screen = m_63c;
    const float fa = UNK_AT(float, sub_00fad40(&m_08), 0x34);
    const float fb = UNK_AT(float, sub_00fad40(&m_08), 0x38);
    const float fc = UNK_AT(float, sub_00fad40(&m_08), 0x3c);
    const bool flag = UNK_AT(U8, sub_00fad40(&m_08), 0x40) != 0;
    pSlot->sub_060b3b0(screen, pFrame, 0, fa, fb, fc, flag);
    sub_060b7a0();
    return m_350 - 1;
}

// @func 0x0060be90 sym=_ZN11Unk_14c78d811sub_060be90EP10BoundFrame
// Records pFrame in m_360: an entry with the same binding whose world position is closer than 0.75
// is overwritten and its count incremented, else (when fewer than five are used) a new entry is
// appended with count 0.  Either way: m_00 = settings +0x44, the frame stamp, m_78 cleared.
void Unk_14c78d8::sub_060be90(BoundFrame* pFrame)
{
    if (m_630 == 5)
        return;
    I32 i = 0;
    if (m_630 > 0) {
        for (; i < m_630; ++i) {
            Unk_14c78d8Frame* pEntry = &m_360[i];
            if (*pFrame == pEntry->m_frame) {
                const __m128 a = pFrame->GetLocatorWs().m_pos.m;
                const __m128 b = pEntry->m_frame.GetLocatorWs().m_pos.m;
                const __m128 d = _mm_sub_ps(b, a);
                if (0.75f > _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(d, d)))) {
                    pEntry->m_00 = UNK_AT(float, sub_00fad40(&m_08), 0x44);
                    pEntry->m_frame = *pFrame;
                    pEntry->m_74++;
                    goto stamp;
                }
            }
        }
    }
    {
        const I32 n = m_630;
        m_630 = n + 1;
        i = n;
        m_360[i].m_00 = UNK_AT(float, sub_00fad40(&m_08), 0x44);
        m_360[i].m_frame = *pFrame;
        m_360[i].m_74 = 0;
    }
stamp:
    m_360[i].m_70 = sub_0a74fc0()->m_frame;
    m_360[i].m_78 = false;
}

// .data byte, 1 in the image; enables the curve of sub_060ca20 [V 0x60ca26].  No other reference.
bool g_1520310 = true;

static inline float Fse_Clamp01(float t)
{
    t = t > 0.0f ? t : 0.0f;
    return t < 1.0f ? t : 1.0f;
}

// @func 0x0060ca20 sym=_ZN11Unk_14c78d811sub_060ca20Ef
// Piecewise-linear curve through the six settings values +0xb0..+0xc4 at x = 0, 0.2, ..., 1 (the
// last segments are clamped); x unchanged when g_1520310 is clear.  The divisors are the image's
// constants (0.2, 0.2, 0.20000002, 0.19999999).
float Unk_14c78d8::sub_060ca20(float x)
{
    if (!g_1520310)
        return x;
    if (0.2f > x) {
        const U8* pA = (const U8*)sub_00fad40(&m_08);
        const float t = Fse_Clamp01(x / 0.2f);
        const float lo = (1.0f - t) * UNK_AT(float, pA, 0xb0);
        const U8* pB = (const U8*)sub_00fad40(&m_08);
        return t * UNK_AT(float, pB, 0xb4) + lo;
    }
    if (0.4f > x) {
        const U8* pA = (const U8*)sub_00fad40(&m_08);
        const float t = Fse_Clamp01((x + -0.2f) / 0.2f);
        const float lo = (1.0f - t) * UNK_AT(float, pA, 0xb4);
        const U8* pB = (const U8*)sub_00fad40(&m_08);
        return t * UNK_AT(float, pB, 0xb8) + lo;
    }
    if (0.6f > x) {
        const U8* pA = (const U8*)sub_00fad40(&m_08);
        const float t = Fse_Clamp01((x + -0.4f) / 0.200000018f);
        const float lo = (1.0f - t) * UNK_AT(float, pA, 0xb8);
        const U8* pB = (const U8*)sub_00fad40(&m_08);
        return t * UNK_AT(float, pB, 0xbc) + lo;
    }
    const U8* pA = (const U8*)sub_00fad40(&m_08);
    if (0.8f > x) {
        const float a = UNK_AT(float, pA, 0xbc);
        const U8* pB = (const U8*)sub_00fad40(&m_08);
        const float t = Fse_Clamp01((x + -0.6f) / 0.199999988f);
        return (1.0f - t) * a + t * UNK_AT(float, pB, 0xc0);
    }
    const float a = UNK_AT(float, pA, 0xc0);
    const U8* pB = (const U8*)sub_00fad40(&m_08);
    const float t = Fse_Clamp01((x + -0.8f) / 0.199999988f);
    return (1.0f - t) * a + t * UNK_AT(float, pB, 0xc4);
}

// @func 0x0060a610 sym=_ZN15Unk_14c78d8Slot11sub_060a610Ev
// Spawns effect 0x80bd2b65 at the origin, rotated about z by atan2(m_7c, m_78) + pi, unless
// g_15f5110 bytes +0x71 and +0x73 are both set.  Called by 0x60a1e0 with &m_030[i].
void Unk_14c78d8Slot::sub_060a610()
{
    if (g_15f5110[0x71] && g_15f5110[0x73])
        return;
    const float angle = atan2f(m_7c, m_78) + 3.14159274f;
    const Unk_Vec4 rot = sub_0cd1360(0.0f, 0.0f, angle, 0);
    const Locator loc(_mm_setzero_ps(), rot.m);
    const Unk_Binding binding;
    const BoundFrame frame(loc, binding);
    m_90 = sub_08cffe0(g_16970f0, &frame, 0x80bd2b65, NULL, 0, FSE_FILE, 0x2be);
}

// ---------------------------------------------------------------------------------------------
// Full-screen HUD quad lists (base vtable 0x14c7948).
// ---------------------------------------------------------------------------------------------

// Part record pointed to by Unk_FseHudRec (+0x48 / +0x50 / +0x60): first member a texture name
// [V 0x60cf63].  Roles of the floats from sub_060d6c0 / sub_060d1f0 (INFERRED).
struct Unk_FseHudPart
{
    const char* m_name;          // +0x00
    float       m_08;            // +0x08 [V 0x60d6d2] half width across the direction (sub_060d6c0)
    float       m_0c;            // +0x0c [V 0x60d6ef] half length along the direction (sub_060d6c0)
    float       m_10;            // +0x10 [V 0x60d712] inner offset at f3 = 0 (sub_060d6c0)
    float       m_14;            // +0x14 [V 0x60d717] inner offset at f3 = 1 (sub_060d6c0)
    U8          pad_18[0x10];
    float       m_28;            // +0x28 [V 0x60d218] inner half width; -1: full-screen sprite (sub_060d1f0)
    float       m_2c;            // +0x2c [V 0x60d231] outer half width (sub_060d1f0)
    float       m_30;            // +0x30 [V 0x60d247] inner distance (sub_060d1f0)
    float       m_34;            // +0x34 [V] colour r factor (times direction x)
    float       m_38;            // +0x38 [V] colour g factor (times direction y)
    float       m_3c;            // +0x3c [V] colour b factor (times 1 when *g_156a488 slot +0x48)
    float       m_40;            // +0x40 [V] alpha factor
};

// DC record (LookupPointer of the item id) of the 0x50- and 0x24-byte items.
struct Unk_FseHudRec
{
    Unk_HudVec2           m_00;  // +0x00 [V 0x60d36d] sprite position (sub_060d1f0, m_40 clear)
    Unk_HudVec2           m_08;  // +0x08 [V 0x60d37c] sprite size
    Unk_HudVec2           m_10;  // +0x10 [V 0x60d3dd] sprite direction
    float                 m_18[3];   // +0x18 [V 0x60d32c] colour when *g_156a488 slot +0x48 is false
    U8                    pad_24[4];
    float                 m_28[3];   // +0x28 [V 0x60d34f] colour when it is true
    U8                    pad_34[4];
    bool                  m_38;  // +0x38 [V] set: the item's own alpha is replaced by 1
    U8                    pad_39[3];
    float                 m_3c;  // +0x3c [V] alpha factor
    U8                    m_40;  // +0x40 [V] set: sub_060d1f0 draws a direction quad, else a sprite
    U8                    pad_41[7];
    const Unk_FseHudPart* m_48;  // +0x48
    const Unk_FseHudPart* m_50;  // +0x50
    U8                    pad_58[8];
    const Unk_FseHudPart* m_60;  // +0x60
};

// DC record of the 0x1c-byte items.
struct Unk_14c7920Rec
{
    const char* m_name;          // +0x00 texture name
    Unk_Vec4f   m_08;            // +0x08 colour at m_18 = 0
    Unk_Vec4f   m_18;            // +0x18 colour at m_18 = 1
};

// Same-TU quad builders (prototypes from `abi` and the call sites; defined at the end).
void sub_060d1f0(Unk_HudQuadState* pState, const Unk_FseHudRec* pRec, const Unk_FseHudPart* pPart,
                 Unk_HudTexRef ref, const Unk_HudVec2* pPos, float alpha);
void sub_060d6c0(Unk_HudQuadState* pState, const Unk_FseHudPart* pPart, Unk_HudTexRef ref, float alpha,
                 float x, float y, float f3, float f4, float f5);

// Draw setup shared by the item draws: no batch, no textures, clip to the full 1280x720 screen
// (the clip call comes after the m_14 test in sub_060cd50).
static inline void Fse_InitState(Unk_HudQuadState* pState)
{
    __builtin_memset(pState, 0, 0x10);
    sub_0af8800(&pState->m_textures, NULL, NULL, NULL, NULL);
}

// Alpha of a 0x50 / 0x24 item: (record override ? 1 : own alpha) x record factor x HUD alpha.
static inline float Fse_Alpha(const Unk_FseHudRec* pRec, float own)
{
    return (pRec->m_38 ? 1.0f : own) * (pRec->m_3c * g_1526220);
}

// Unk_14c7948 itself is declared in unk/render.h (TU 614 section, o55-gunk-5).  The list
// constructors inline its registration with the TU 614 singleton [V 0x6093e1]; this file-local
// helper base keeps that (merge: replaces render-50's file-local copy of the interface).
class Unk_14c7948Reg : public Unk_14c7948
{
public:
    Unk_14c7948Reg() { sub_061cda0()->vf_00(this); }
};

// 0x1c-byte item: colour-blended full-screen quad.
struct Unk_14c7920Item
{
    Unk_HudTexRef m_tex;         // +0x00
    StringId32    m_0c;          // +0x0c DC record id
    U32           m_10;          // +0x10 [V static initialiser] index of the item's array (0 / 1)
    float         m_14;          // +0x14 alpha (registered setting, default 0)
    float         m_18;          // +0x18 colour blend
    Unk_14c7920Item(StringId32 id, U32 index);
    void sub_060cd50();
};

class Unk_14c7920 : public Unk_14c7948Reg
{
public:
    Unk_14c7920(Unk_14c7920Item* const* ppItems, const U32* pCounts);
    virtual void vf_00(I32 i);
    virtual void vf_08(I32 i);
    virtual void vf_10(I32 i);

    U32              m_count[2];   // +0x08
    Unk_14c7920Item* m_items[2];   // +0x10
};

// @func 0x0060cc70 sym=_ZN11Unk_14c79205vf_00Ei
void Unk_14c7920::vf_00(I32 i)
{
    for (U32 k = 0; k < m_count[i]; ++k) {
        Unk_14c7920Item& item = m_items[i][k];
        const Unk_14c7920Rec* pRec = (const Unk_14c7920Rec*)LookupPointer(item.m_0c);
        item.m_tex = sub_0af6720(pRec->m_name, 0);
        const float zero = 0.0f;
        sub_0bcbaa0(&item.m_14, &zero);
    }
}

// @func 0x0060ccf0 sym=_ZN11Unk_14c79205vf_08Ei
void Unk_14c7920::vf_08(I32 i)
{
    for (U32 k = 0; k < m_count[i]; ++k)
        m_items[i][k].sub_060cd50();
}

// @func 0x0060cd40 sym=_ZN11Unk_14c79205vf_10Ei
void Unk_14c7920::vf_10(I32 i)
{
    (void)i;
}

// @func 0x0060cd50 sym=_ZN15Unk_14c7920Item11sub_060cd50Ev
// Full-screen quad (uv 0..1) in the record colour lerp(m_08, m_18, m_18 of the item), alpha m_14 x
// HUD alpha; nothing when m_14 is 0.
void Unk_14c7920Item::sub_060cd50()
{
    Unk_HudQuadState state;
    Fse_InitState(&state);
    if (m_14 == 0.0f)
        return;
    sub_0afa3f0(&state, 0, 0, 0x500, 0x2d0);
    const Unk_14c7920Rec* pRec = (const Unk_14c7920Rec*)LookupPointer(m_0c);
    const __m128 c0 = _mm_loadu_ps(pRec->m_08.m);
    const __m128 c1 = _mm_loadu_ps(pRec->m_18.m);
    __m128 color = _mm_add_ps(c0, _mm_mul_ps(_mm_sub_ps(c1, c0), _mm_set1_ps(m_18)));
    const __m128 alpha = _mm_set1_ps(m_14 * g_1526220);
    color = _mm_blend_ps(color, alpha, 8);   // w = alpha [V 0x60ce17]

    // Original behaviour: m_color1 and +0x14 of the four vertices are not written.
    Unk_HudVertex v[4];
    v[0].m_pos[0] = 0.0f;    v[0].m_pos[1] = 0.0f;   v[0].m_pos[2] = 0.0f;
    v[0].m_uv.x = 0.0f;      v[0].m_uv.y = 0.0f;     v[0].m_color0 = Unk_Vec4(color);
    v[1].m_pos[0] = 1280.0f; v[1].m_pos[1] = 0.0f;   v[1].m_pos[2] = 0.0f;
    v[1].m_uv.x = 1.0f;      v[1].m_uv.y = 0.0f;     v[1].m_color0 = Unk_Vec4(color);
    v[2].m_pos[0] = 1280.0f; v[2].m_pos[1] = 720.0f; v[2].m_pos[2] = 0.0f;
    v[2].m_uv.x = 1.0f;      v[2].m_uv.y = 1.0f;     v[2].m_color0 = Unk_Vec4(color);
    v[3].m_pos[0] = 0.0f;    v[3].m_pos[1] = 720.0f; v[3].m_pos[2] = 0.0f;
    v[3].m_uv.x = 0.0f;      v[3].m_uv.y = 1.0f;     v[3].m_color0 = Unk_Vec4(color);

    Unk_HudQuad quad;
    sub_0af7f30(&quad, &v[0], &v[1], &v[2], &v[3]);
    sub_0af9630(&state, m_tex, &quad);
    g_181e640 = false;
}

// 0x50-byte item: two parts drawn by sub_060d1f0 and sub_060d6c0.
struct Unk_14c7970Item
{
    Unk_HudTexRef m_00;          // +0x00 texture of record part +0x48
    Unk_HudTexRef m_0c;          // +0x0c texture of record part +0x50
    Unk_HudTexRef m_18;          // +0x18 texture of record part +0x60
    StringId32    m_24;          // +0x24 DC record id
    U32           m_28;          // +0x28 [V static initialiser] index of the item's array (0 / 1)
    Unk_HudVec2   m_2c;          // +0x2c
    Unk_HudVec2   m_34;          // +0x34
    float         m_3c;          // +0x3c alpha of the m_0c / m_00 draws (registered, default 0)
    float         m_40;          // +0x40 registered, default 0 (not read here)
    float         m_44;          // +0x44 alpha of the m_18 draw (registered, default 0)
    float         m_48;          // +0x48
    U32           m_4c;          // +0x4c
    Unk_14c7970Item(StringId32 id, U32 index);
    void sub_060d0b0();
    void sub_060da80();
};

class Unk_14c7970 : public Unk_14c7948Reg
{
public:
    Unk_14c7970(Unk_14c7970Item* const* ppItems, const U32* pCounts);
    virtual void vf_00(I32 i);
    virtual void vf_08(I32 i);
    virtual void vf_10(I32 i);

    U32              m_count[2];   // +0x08
    Unk_14c7970Item* m_items[2];   // +0x10
};

// @func 0x0060cf10 sym=_ZN11Unk_14c79705vf_00Ei
void Unk_14c7970::vf_00(I32 i)
{
    for (U32 k = 0; k < m_count[i]; ++k) {
        Unk_14c7970Item& item = m_items[i][k];
        const Unk_FseHudRec* pRec = (const Unk_FseHudRec*)LookupPointer(item.m_24);
        item.m_00 = sub_0af6720(pRec->m_48->m_name, 0);
        item.m_0c = sub_0af6720(pRec->m_50->m_name, 0);
        item.m_18 = sub_0af6720(pRec->m_60->m_name, 0);
        const float zero0 = 0.0f;
        sub_0bcbaa0(&item.m_3c, &zero0);
        const float zero1 = 0.0f;
        sub_0bcbaa0(&item.m_40, &zero1);
        const float zero2 = 0.0f;
        sub_0bcbaa0(&item.m_44, &zero2);
    }
}

// @func 0x0060d010 sym=_ZN11Unk_14c79705vf_08Ei
void Unk_14c7970::vf_08(I32 i)
{
    for (U32 k = 0; k < m_count[i]; ++k)
        m_items[i][k].sub_060d0b0();
}

// @func 0x0060d060 sym=_ZN11Unk_14c79705vf_10Ei
void Unk_14c7970::vf_10(I32 i)
{
    for (U32 k = 0; k < m_count[i]; ++k)
        m_items[i][k].sub_060da80();
}

// @func 0x0060d0b0 sym=_ZN15Unk_14c7970Item11sub_060d0b0Ev
// Part +0x60 with texture m_18 at m_34 (alpha m_44), then part +0x48 with texture m_00 (alpha m_3c),
// each only when its alpha is positive.
void Unk_14c7970Item::sub_060d0b0()
{
    Unk_HudQuadState state;
    Fse_InitState(&state);
    sub_0afa3f0(&state, 0, 0, 0x500, 0x2d0);
    const Unk_FseHudRec* pRec = (const Unk_FseHudRec*)LookupPointer(m_24);
    const float alpha0 = Fse_Alpha(pRec, m_44);
    if (alpha0 > 0.0f)
        sub_060d1f0(&state, pRec, pRec->m_60, m_18, &m_34, alpha0);
    const float alpha1 = Fse_Alpha(pRec, m_3c);
    if (alpha1 > 0.0f) {
        const float f4 = (float)m_4c * 0.25f;
        sub_060d6c0(&state, pRec->m_48, m_00, alpha1, m_2c.x, m_2c.y, m_48, f4, f4 + 0.25f);
    }
    g_181e640 = false;
}

// @func 0x0060da80 sym=_ZN15Unk_14c7970Item11sub_060da80Ev
// Part +0x50 with texture m_0c at m_2c (alpha m_3c) when positive.
void Unk_14c7970Item::sub_060da80()
{
    Unk_HudQuadState state;
    Fse_InitState(&state);
    sub_0afa3f0(&state, 0, 0, 0x500, 0x2d0);
    const Unk_FseHudRec* pRec = (const Unk_FseHudRec*)LookupPointer(m_24);
    const float alpha = Fse_Alpha(pRec, m_3c);
    if (alpha > 0.0f)
        sub_060d1f0(&state, pRec, pRec->m_50, m_0c, &m_2c, alpha);
    g_181e640 = false;
}

// 0x24-byte item: one part drawn by sub_060d6c0.
struct Unk_14c7998Item
{
    Unk_HudTexRef m_00;          // +0x00 texture of record part +0x48
    StringId32    m_0c;          // +0x0c DC record id
    U32           m_10;          // +0x10 [V static initialiser] index of the item's array (0 / 1)
    float         m_14;          // +0x14
    float         m_18;          // +0x18
    float         m_1c;          // +0x1c alpha (registered, default 0)
    float         m_20;          // +0x20
    Unk_14c7998Item(StringId32 id, U32 index);
    void sub_060dc10();
};

class Unk_14c7998 : public Unk_14c7948Reg
{
public:
    Unk_14c7998(Unk_14c7998Item* const* ppItems, const U32* pCounts);
    virtual void vf_00(I32 i);
    virtual void vf_08(I32 i);
    virtual void vf_10(I32 i);

    U32              m_count[2];   // +0x08
    Unk_14c7998Item* m_items[2];   // +0x10
};

// @func 0x0060db30 sym=_ZN11Unk_14c79985vf_00Ei
void Unk_14c7998::vf_00(I32 i)
{
    for (U32 k = 0; k < m_count[i]; ++k) {
        Unk_14c7998Item& item = m_items[i][k];
        const Unk_FseHudRec* pRec = (const Unk_FseHudRec*)LookupPointer(item.m_0c);
        item.m_00 = sub_0af6720(pRec->m_48->m_name, 0);
        const float zero = 0.0f;
        sub_0bcbaa0(&item.m_1c, &zero);
    }
}

// @func 0x0060dbb0 sym=_ZN11Unk_14c79985vf_08Ei
void Unk_14c7998::vf_08(I32 i)
{
    for (U32 k = 0; k < m_count[i]; ++k)
        m_items[i][k].sub_060dc10();
}

// @func 0x0060dc00 sym=_ZN11Unk_14c79985vf_10Ei
void Unk_14c7998::vf_10(I32 i)
{
    (void)i;
}

// @func 0x0060dc10 sym=_ZN15Unk_14c7998Item11sub_060dc10Ev
void Unk_14c7998Item::sub_060dc10()
{
    Unk_HudQuadState state;
    Fse_InitState(&state);
    sub_0afa3f0(&state, 0, 0, 0x500, 0x2d0);
    const Unk_FseHudRec* pRec = (const Unk_FseHudRec*)LookupPointer(m_0c);
    const float alpha = Fse_Alpha(pRec, m_1c);
    if (alpha > 0.0f)
        sub_060d6c0(&state, pRec->m_48, m_00, alpha, m_14, m_18, m_20, 0.0f, 1.0f);
    g_181e640 = false;
}

// ---------------------------------------------------------------------------------------------
// Constructors and static objects.
// ---------------------------------------------------------------------------------------------

// Texture reference before resolution: id 0, kind 0, index -1 [V 0x60dcd0 stores].
static inline void Fse_ClearTex(Unk_HudTexRef* pRef)
{
    pRef->m_words[0] = 0;
    pRef->m_words[1] = 0;
    pRef->m_index = 0xffffffff;
}

// @func 0x006093c0
// Two arrays: counts from pCounts[0 / 1], items from ppItems[0 / 1].
Unk_14c7920::Unk_14c7920(Unk_14c7920Item* const* ppItems, const U32* pCounts)
{
    m_count[0] = pCounts[0];
    m_items[0] = ppItems[0];
    m_count[1] = pCounts[1];
    m_items[1] = ppItems[1];
}

// @func 0x00609430
Unk_14c7970::Unk_14c7970(Unk_14c7970Item* const* ppItems, const U32* pCounts)
{
    m_count[0] = pCounts[0];
    m_items[0] = ppItems[0];
    m_count[1] = pCounts[1];
    m_items[1] = ppItems[1];
}

// @func 0x006094a0
Unk_14c7998::Unk_14c7998(Unk_14c7998Item* const* ppItems, const U32* pCounts)
{
    m_count[0] = pCounts[0];
    m_items[0] = ppItems[0];
    m_count[1] = pCounts[1];
    m_items[1] = ppItems[1];
}

// Item constructors, inlined in the static initialiser.  INFERRED: (id, array index) parameters;
// the fields they leave alone are not written by the initialiser either.
inline Unk_14c7920Item::Unk_14c7920Item(StringId32 id, U32 index)
{
    Fse_ClearTex(&m_tex);
    m_0c = id;
    m_10 = index;
    m_14 = 0.0f;
    m_18 = 0.0f;
}

inline Unk_14c7970Item::Unk_14c7970Item(StringId32 id, U32 index)
{
    Fse_ClearTex(&m_00);
    Fse_ClearTex(&m_0c);
    Fse_ClearTex(&m_18);
    m_24 = id;
    m_28 = index;
    m_3c = 0.0f;
    m_40 = 0.0f;
    m_44 = 0.0f;
    m_48 = 0.0f;
    m_4c = 0;
}

inline Unk_14c7998Item::Unk_14c7998Item(StringId32 id, U32 index)
{
    Fse_ClearTex(&m_00);
    m_0c = id;
    m_10 = index;
    m_1c = 0.0f;
    m_20 = 0.0f;
}

// One dword in .bss cleared by the static initialiser and stored with a rip-relative mov (internal
// linkage) [V 0x60dd27]; no other reference.  INFERRED: an object with a constructor.
struct Unk_15f9050
{
    U32 m_00;
    Unk_15f9050() : m_00(0) {}
};

// Static objects, in the order the static initialiser builds them.
// @func 0x0060dcd0 sym=_GLOBAL__sub_I_fullscreen_effects.cpp
// (static initialiser: g_15f9050, g_15f90b8, the three item tables, the three lists (each registers
// with the TU 614 singleton), both effect objects (screens 0 and 1), then __cxa_atexit of the array
// destructor.)
// @func 0x00609510 sym=__cxx_global_array_dtor
// (array destructor of g_15f9590: the destructor is empty, so a bare ret.)
static Unk_15f9050 g_15f9050;
Unk_15f90b8 g_15f90b8;
Unk_14c7970Item g_15f90c0[2][5] = {
    { Unk_14c7970Item(0xcd0fbe5a, 0), Unk_14c7970Item(0xcd0fbe5a, 0), Unk_14c7970Item(0xcd0fbe5a, 0),
      Unk_14c7970Item(0xcd0fbe5a, 0), Unk_14c7970Item(0xcd0fbe5a, 0) },
    { Unk_14c7970Item(0xcd0fbe5a, 1), Unk_14c7970Item(0xcd0fbe5a, 1), Unk_14c7970Item(0xcd0fbe5a, 1),
      Unk_14c7970Item(0xcd0fbe5a, 1), Unk_14c7970Item(0xcd0fbe5a, 1) },
};
Unk_14c7998Item g_15f93e0[2][5] = {
    { Unk_14c7998Item(0x183795f5, 0), Unk_14c7998Item(0x183795f5, 0), Unk_14c7998Item(0x183795f5, 0),
      Unk_14c7998Item(0x183795f5, 0), Unk_14c7998Item(0x183795f5, 0) },
    { Unk_14c7998Item(0x183795f5, 1), Unk_14c7998Item(0x183795f5, 1), Unk_14c7998Item(0x183795f5, 1),
      Unk_14c7998Item(0x183795f5, 1), Unk_14c7998Item(0x183795f5, 1) },
};
Unk_14c7920Item g_15f9550[2] = { Unk_14c7920Item(0xa3f38d67, 0), Unk_14c7920Item(0xa3f38d67, 1) };

// Constructor arguments (.data) [V 0x1520320..0x1520377].
Unk_14c7970Item* g_1520320[2] = { g_15f90c0[0], g_15f90c0[1] };
U32              g_1520330[2] = { 5, 5 };
Unk_14c7998Item* g_1520340[2] = { g_15f93e0[0], g_15f93e0[1] };
U32              g_1520350[2] = { 5, 5 };
Unk_14c7920Item* g_1520360[2] = { &g_15f9550[0], &g_15f9550[1] };
U32              g_1520370[2] = { 1, 1 };

Unk_14c7920 g_15f9058(g_1520360, g_1520370);
Unk_14c7970 g_15f9078(g_1520320, g_1520330);
Unk_14c7998 g_15f9098(g_1520340, g_1520350);
Unk_14c78d8 g_15f9590[2] = { Unk_14c78d8(0), Unk_14c78d8(1) };

static inline float Fse_Max(float a, float b) { return a > b ? a : b; }   // vmaxss a, b
static inline float Fse_Min(float a, float b) { return a < b ? a : b; }   // vminss a, b

// @func 0x0060c760 sym=_ZN11Unk_14c78d811sub_060c760Ev
// Low-health overlay of the screen's player: m_644 rises (2 per second) towards a target of up to
// 0.25 that grows as health (health controller slot +0xb0) falls from 50 to 20, falls at 'rate'
// (g_15f5110 +0x334, 0.5 when not positive) while m_648 is set, and at 2 per second above 49 health.
// It drives the alpha of g_15f9058's item for this screen; m_650 (a pulse from the m_64c stamp)
// drives the item's colour blend.  Both through timed settings 0xf6dbd3cd, priority 100.
void Unk_14c78d8::sub_060c760()
{
    Character* pPlayer = GetPlayer(m_63c);
    if (pPlayer == NULL)
        return;
    const I32 mode = sub_0649970();
    float rate = UNK_AT(float, g_15f5110, 0x334);
    if (mode == 3 && !(rate > 0.0f)) {
        rate = 0.5f;
    } else {
        m_648 = true;
        rate = 0.0f < rate ? rate : 0.5f;
    }
    const I32 health = ((Unk_HealthIface*)UNK_AT(void*, pPlayer, 0x3e8))->vf_b0();
    float t = ((float)health + -50.0f) / -30.0f;
    t = Fse_Min(Fse_Max(t, 0.0f), 1.0f);
    float target = t * 0.25f + (1.0f - t) * 0.0f;
    target = Fse_Min(Fse_Max(target, 0.0f), 0.25f);

    float level;
    if (health > 0x31) {
        level = Fse_Max(sub_0a74fc0()->m_deltaTime * -2.0f + m_644, 0.0f);
        m_644 = level;
    } else {
        const bool falling = m_648;
        const float dt = sub_0a74fc0()->m_deltaTime;
        if (falling) {
            level = Fse_Max(m_644 - dt * rate, 0.0f);
            m_644 = level;
        } else {
            level = Fse_Min((dt + dt) + m_644, target);
            m_644 = level;
        }
    }
    const float k = target > 0.001f ? (level / target) * 0.5f : 0.5f;
    float alpha = level + k * g_1600278;
    const I32 duration0 = 0;
    sub_0bca690(0xf6dbd3cd, &g_15f9058.m_items[m_63c]->m_14, &alpha, 100, &duration0, 1.0f);

    const float elapsed = (float)(sub_0a74fc0()->m_frame - m_64c) / 300.0f;
    if (elapsed > 0.6f) {
        m_650 = 0.0f;
    } else if (elapsed > 0.1f) {
        const float r = 0.6f - elapsed;
        m_650 = r + r;
    } else {
        const float prev = m_650;
        m_650 = Fse_Min(1.0f, sub_0a74fc0()->m_deltaTime / 0.05f + prev);
    }
    const I32 duration1 = 0;
    sub_0bca690(0xf6dbd3cd, &g_15f9058.m_items[m_63c]->m_18, &m_650, 100, &duration1, 1.0f);
}

// Registers a float with default 0 and adds a timed setting of 0 to it (priority 100, blend 1).
static inline void Fse_ResetSetting(StringId32 id, float* pValue)
{
    const float def = 0.0f;
    sub_0bcbaa0(pValue, &def);
    const float zero = 0.0f;
    const I32 duration = 0;
    sub_0bca690(id, pValue, &zero, 100, &duration, 1.0f);
}

// @func 0x00609770 sym=_ZN11Unk_14c78d85vf_10Ev
// Reset: looks the settings symbol 0xc33dfd56 up again, kills the five slot particles, clears the
// slots and records, and zeroes the screen's items of the three lists through settings
// 0x82da0078 (g_15f9078), 0x1e0e9165 (g_15f9098) and 0xf6dbd3cd (g_15f9058).
void Unk_14c78d8::vf_10()
{
    m_640 = true;
    Unk_ScriptPointer sp = { NULL, -1, 0xc33dfd56, NULL };
    sub_002e8f0(&sp);
    m_08 = sp;
    for (I32 i = 0; i < 5; ++i) {
        Unk_14c78d8Slot* pSlot = &m_030[i];
        pSlot->m_68 = 0;
        pSlot->m_6c = 0;
        pSlot->m_60 = true;
        pSlot->m_70 = 0;
        sub_08ce0a0(g_16970f0, &pSlot->m_90, true);
        pSlot->m_90.m_p = NULL;
        pSlot->m_90.m_gen = 0;
        Unk_14c7970Item* pItem = &g_15f9078.m_items[m_63c][i];
        const float def0 = 0.0f;
        sub_0bcbaa0(&pItem->m_3c, &def0);
        const float def1 = 0.0f;
        sub_0bcbaa0(&g_15f9078.m_items[m_63c][i].m_40, &def1);
        const float def2 = 0.0f;
        sub_0bcbaa0(&g_15f9078.m_items[m_63c][i].m_44, &def2);
        const float zero0 = 0.0f;
        const I32 duration0 = 0;
        sub_0bca690(0x82da0078, &g_15f9078.m_items[m_63c][i].m_3c, &zero0, 100, &duration0, 1.0f);
        const float zero1 = 0.0f;
        const I32 duration1 = 0;
        sub_0bca690(0x82da0078, &g_15f9078.m_items[m_63c][i].m_40, &zero1, 100, &duration1, 1.0f);
        const float zero2 = 0.0f;
        const I32 duration2 = 0;
        sub_0bca690(0x82da0078, &g_15f9078.m_items[m_63c][i].m_44, &zero2, 100, &duration2, 1.0f);
    }
    for (I32 i = 0; i < 5; ++i) {
        m_360[i].m_70 = 0;
        m_360[i].m_00 = 0;
        Fse_ResetSetting(0x1e0e9165, &g_15f9098.m_items[m_63c][i].m_1c);
    }
    m_350 = 0;
    m_630 = 0;
    m_638 = 0;
    Fse_ResetSetting(0xf6dbd3cd, &g_15f9058.m_items[m_63c]->m_14);
    Fse_ResetSetting(0xf6dbd3cd, &g_15f9058.m_items[m_63c]->m_18);
    g_1600278 = 0.0f;
    m_644 = 0.0f;
    m_648 = false;
    m_64c = 0;
    m_650 = 0.0f;
}

// Float of the per-screen block of g_1a85e50 (stride 0x1110) [V 0x60c2f5].
static inline float* Fse_ScreenFloat(I32 screen, U32 offset)
{
    return (float*)(g_1a85e50 + (I64)screen * 0x1110 + offset);
}

// Timed setting 0xafc66dc7, priority 100, duration 0.
static inline void Fse_Timed(float* pDst, const float* pValue, float blend)
{
    const I32 duration = 0;
    sub_0bca690(0xafc66dc7, pDst, pValue, 100, &duration, blend);
}

// @func 0x0060c040 sym=_ZN11Unk_14c78d811sub_060c040Ef
// Only with g_15f90b8 flag 5 and m_640.  Maps x through two settings ranges (+0x00..+0x04 and
// +0x08..+0x0c) to targets, eases two function-local statics towards them (rate 100 x frame time,
// clamped to 1) and, weighted by their squares, writes timed settings into the screen's block of
// g_1a85e50: +0xbe0..+0xbfc from settings +0x94..+0xa8, then +0xc88 from settings +0xac, +0xd7c
// from sub_060ca20, +0xc70..+0xc78 = 1 and +0xc7c..+0xc84 = 0.
void Unk_14c78d8::sub_060c040(float x)
{
    if (!g_15f90b8.m_00[5] || !m_640)
        return;
    const float a0 = UNK_AT(float, sub_00fad40(&m_08), 0x0);
    const float a1 = UNK_AT(float, sub_00fad40(&m_08), 0x4);
    float t0 = Fse_Min(Fse_Max((x - a0) / (a1 - a0), 0.0f), 1.0f);
    const float target0 = t0 + (1.0f - t0) * 0.0f;
    const float b0 = UNK_AT(float, sub_00fad40(&m_08), 0x8);
    const float b1 = UNK_AT(float, sub_00fad40(&m_08), 0xc);
    const float t1 = Fse_Min(Fse_Max((x - b0) / (b1 - b0), 0.0f), 1.0f);
    const float w1 = (1.0f - t1) * 0.0f;
    static float s_15fa250 = target0;
    const float target1 = t1 + w1;
    static float s_15fa260 = target1;

    const float prev0 = s_15fa250;
    float k = GetProcessDeltaTime() * 100.0f;
    k = !(k <= 1.0f) ? 1.0f : (0.0f <= k ? k : 0.0f);
    s_15fa250 = k * target0 + (1.0f - k) * prev0;
    const float prev1 = s_15fa260;
    float k1 = GetProcessDeltaTime() * 100.0f;
    k1 = !(k1 <= 1.0f) ? 1.0f : (0.0f <= k1 ? k1 : 0.0f);
    s_15fa260 = k1 * target1 + (1.0f - k1) * prev1;

    const float weight1 = s_15fa260 * s_15fa260;
    const float weight0 = s_15fa250 * s_15fa250;
    if (weight1 > 0.0f) {
        static const U32 kDst[6] = { 0xbe0, 0xbf0, 0xbe4, 0xbec, 0xbf4, 0xbfc };
        for (I32 i = 0; i < 6; ++i) {
            float* pDst = Fse_ScreenFloat(m_63c, kDst[i]);
            const float* pValue = (const float*)((const U8*)sub_00fad40(&m_08) + 0x94 + 4 * i);
            Fse_Timed(pDst, pValue, weight1);
        }
    }
    if (weight0 > 0.0f) {
        float* pDst = Fse_ScreenFloat(m_63c, 0xc88);
        const float* pValue = (const float*)((const U8*)sub_00fad40(&m_08) + 0xac);
        Fse_Timed(pDst, pValue, weight0);
        float value = sub_060ca20(weight0 * UNK_AT(float, sub_00fad40(&m_08), 0xac));
        if ((double)s_15fa250 > 0.01)
            value = value / weight0;
        Fse_Timed(Fse_ScreenFloat(m_63c, 0xd7c), &value, weight0);
        const float one0 = 1.0f;
        Fse_Timed(Fse_ScreenFloat(m_63c, 0xc70), &one0, weight0);
        const float one1 = 1.0f;
        Fse_Timed(Fse_ScreenFloat(m_63c, 0xc74), &one1, weight0);
        const float one2 = 1.0f;
        Fse_Timed(Fse_ScreenFloat(m_63c, 0xc78), &one2, weight0);
        const float zero0 = 0.0f;
        Fse_Timed(Fse_ScreenFloat(m_63c, 0xc84), &zero0, weight0);
        const float zero1 = 0.0f;
        Fse_Timed(Fse_ScreenFloat(m_63c, 0xc80), &zero1, weight0);
        const float zero2 = 0.0f;
        Fse_Timed(Fse_ScreenFloat(m_63c, 0xc7c), &zero2, weight0);
    }
}

// ---------------------------------------------------------------------------------------------
// 0x60b3b0: slot start.
// ---------------------------------------------------------------------------------------------

// TU 604 bss [V lea_bss 0x15f9588, 0x60b772]; rolling 0..3 counter shared by all slots.
U32 g_15f9588;

// Rotation-matrix axes of quaternion q = (x, y, z, w), as built inline at 0x60b45c / 0x60b61f.
// Lane 3 holds a by-product of the unpck sequence (ignored by the Dot3 users).
static inline __m128 Fse_QuatAxisX(float x, float y, float z, float w)
{
    return _mm_set_ps(2.0f * (x * y + w * z), 2.0f * (x * z - w * y), 2.0f * (x * y + w * z),
                      1.0f - 2.0f * (y * y + z * z));
}
static inline __m128 Fse_QuatAxisY(float x, float y, float z, float w)
{
    return _mm_set_ps(-2.0f * (x * x + z * z), 2.0f * (y * z + w * x), 1.0f - 2.0f * (x * x + z * z),
                      2.0f * (x * y - w * z));
}
static inline __m128 Fse_QuatAxisZ(float x, float y, float z, float w)
{
    return _mm_set_ps(2.0f * (y * z - w * x), 1.0f - 2.0f * (x * x + y * y), 2.0f * (y * z - w * x),
                      2.0f * (x * z + w * y));
}
static inline __m128 Fse_FlattenY(__m128 v)
{
    return _mm_blend_ps(v, _mm_setzero_ps(), 2);
}

// @func 0x0060b3b0 sym=_ZN15Unk_14c78d8Slot11sub_060b3b0EiPK10BoundFramebfffb
// Starts the slot at 'pFrame'.  Stores a / b / c, the frame, the repeat count and the start frame;
// if player 'screen' exists, m_78 / m_7c become the clamped dot products of the unit direction
// slot -> player with the camera's right and forward axes flattened onto the ground plane
// (INFERRED roles; the angle is consumed by sub_060a610).  With 'flag' the slot is armed the same
// way as in sub_060a370.  Finally takes the next value of the rolling counter g_15f9588.
void Unk_14c78d8Slot::sub_060b3b0(I32 screen, const BoundFrame* pFrame, bool repeat, float a,
                                  float b, float c, bool flag)
{
    m_64 = a;
    m_80 = b;
    m_70 = c;
    m_frame = *pFrame;
    m_84 = repeat ? m_84 + 1 : 0;
    m_68 = sub_0a74fc0()->m_frame;
    m_78 = 0.0f;
    m_7c = 0.0f;

    Character* pPlayer = GetPlayer(screen);
    if (pPlayer != NULL) {
        const __m128 playerPos = UNK_AT(BoundFrame, pPlayer, 0xd0).GetLocatorWs().m_pos.m;
        const __m128 eps = _mm_set1_ps(1e-30f);

        const __m128 q0 = g_172db10[screen].m_loc.m_rot.m;
        const float x0 = _mm_cvtss_f32(q0), y0 = _mm_cvtss_f32(UnkV_Splat1(q0));
        const float z0 = _mm_cvtss_f32(UnkV_Splat2(q0)), w0 = _mm_cvtss_f32(UnkV_Splat3(q0));
        // Forward: z axis without its y component; falls back to the (unflattened) y axis.
        const __m128 fwd = Fse_FlattenY(Fse_QuatAxisZ(x0, y0, z0, w0));
        const __m128 fwdN = UnkV_NormalizeOr(fwd, UnkV_Dot3(fwd, fwd), Fse_QuatAxisY(x0, y0, z0, w0));
        // Right: x axis without its y component; falls back to (0, 0, 1, 0).
        const __m128 right = Fse_FlattenY(Fse_QuatAxisX(x0, y0, z0, w0));
        const __m128 rightN = UnkV_NormalizeOr(right, UnkV_Dot3(right, right),
                                               _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));

        const __m128 slotPos = m_frame.GetLocatorWs().m_pos.m;
        // The quaternion is loaded again after the call.
        const __m128 q1 = g_172db10[screen].m_loc.m_rot.m;
        const float x1 = _mm_cvtss_f32(q1), y1 = _mm_cvtss_f32(UnkV_Splat1(q1));
        const float z1 = _mm_cvtss_f32(UnkV_Splat2(q1)), w1 = _mm_cvtss_f32(UnkV_Splat3(q1));
        // Not flattened (no y blend at 0x60b61a..0x60b6d6).
        const __m128 d = _mm_sub_ps(playerPos, slotPos);
        const __m128 dN = UnkV_NormalizeOr(d, UnkV_Dot3(d, d), Fse_QuatAxisY(x1, y1, z1, w1));

        const __m128 dotFwd = UnkV_HSum3(_mm_mul_ps(dN, fwdN));
        const __m128 dotRight = UnkV_HSum3(_mm_mul_ps(dN, rightN));
        __m128 dir = _mm_insert_ps(dotRight, dotFwd, 0x1c);   // (right, fwd, 0, 0)
        dir = _mm_max_ps(dir, _mm_setr_ps(-1.0f, -1.0f, 0.0f, 0.0f));
        dir = _mm_min_ps(dir, _mm_setr_ps(1.0f, 1.0f, 0.0f, 0.0f));
        _mm_storel_pi((__m64*)&m_78, dir);
    }

    m_60 = false;
    if (flag) {
        Character* pPlayer2 = GetPlayer(screen);
        float value = 0.0f;
        if (pPlayer2 != NULL) {
            // Original behaviour (as in sub_060a370): the result is fetched and discarded; 1 is stored.
            ((Unk_HealthIface*)UNK_AT(void*, pPlayer2, 0x3e8))->vf_110();
            value = 1.0f;
        }
        m_88 = value;
        m_6c = sub_0a74fc0()->m_frame;
        m_60 = true;
    }

    const U32 next = (g_15f9588 + 1) & 3;
    m_74 = next;
    g_15f9588 = next;
}

// ---------------------------------------------------------------------------------------------
// 0x60b7a0: record step.
// ---------------------------------------------------------------------------------------------

// True when record 'r' has run out: older than m_00 seconds, or (when m_78) fading for longer
// than m_80 seconds.  Ticks are 1/300 s.
static inline bool Fse_RecordExpired(const Unk_14c78d8Frame& r)
{
    if ((float)(sub_0a74fc0()->m_frame - r.m_70) / 300.0f > r.m_00)
        return true;
    return r.m_78 && (float)(sub_0a74fc0()->m_frame - r.m_7c) / 300.0f > r.m_80;
}

// @func 0x0060b7a0 sym=_ZN11Unk_14c78d811sub_060b7a0Ev
// Steps the m_360 records (nothing without player m_63c).  Expired records are removed by moving
// the last one into their place.  For each live record: a pulse (1 for the first half of its
// lifetime, then sin(pi t)), times 1 - fade when fading.  While positive it is set (timed setting
// 0x1e0e9165) as the alpha of the matching g_15f9098 item, whose m_14 / m_18 get the clamped dot
// products of the unit direction record -> player with the camera's flattened right / forward
// axes (as in Unk_14c78d8Slot::sub_060b3b0).  INFERRED role: hit-direction indicators.
void Unk_14c78d8::sub_060b7a0()
{
    if (GetPlayer(m_63c) == NULL)
        return;

    for (I32 i = 0; i < m_630; ++i) {
        if (!Fse_RecordExpired(m_360[i]))
            continue;
        Unk_14c78d8Frame& dst = m_360[i];
        const Unk_14c78d8Frame& src = m_360[m_630 - 1];
        dst.m_00 = src.m_00;
        dst.m_frame = src.m_frame;
        dst.m_70 = src.m_70;
        dst.m_78 = src.m_78;
        dst.m_74 = src.m_74;
        dst.m_7c = src.m_7c;
        dst.m_80 = src.m_80;
        --i;
        --m_630;
    }

    // Original behaviour: the player is fetched again without a NULL check.
    const __m128 playerPos = UNK_AT(BoundFrame, GetPlayer(m_63c), 0xd0).GetLocatorWs().m_pos.m;
    for (I32 i = 0; i < m_630; ++i) {
        Unk_14c78d8Frame& r = m_360[i];
        if (Fse_RecordExpired(r))
            continue;

        const float t = (float)(sub_0a74fc0()->m_frame - r.m_70) / 300.0f / r.m_00;
        const float tc = !(t <= 1.0f) ? 1.0f : (0.0f <= t ? t : 0.0f);
        float pulse = 1.0f;
        if (!(0.5f > tc))
            pulse = sinf(tc * 3.14159f);
        float value = pulse;
        if (r.m_78) {
            const float u = (float)(sub_0a74fc0()->m_frame - r.m_7c) / 300.0f / r.m_80;
            value = pulse * (!(u <= 1.0f) ? 0.0f : 1.0f - (0.0f <= u ? u : 0.0f));
        }
        if (!(value > 0.0f))
            continue;

        sub_00fad40(&m_08);   // Original behaviour: the settings are resolved and not used.
        const I32 screen = m_63c;
        Unk_14c7998Item* pItems = g_15f9098.m_items[screen];

        const __m128 q0 = g_172db10[screen].m_loc.m_rot.m;
        const float x0 = _mm_cvtss_f32(q0), y0 = _mm_cvtss_f32(UnkV_Splat1(q0));
        const float z0 = _mm_cvtss_f32(UnkV_Splat2(q0)), w0 = _mm_cvtss_f32(UnkV_Splat3(q0));
        const __m128 fwd = Fse_FlattenY(Fse_QuatAxisZ(x0, y0, z0, w0));
        const __m128 fwdN = UnkV_NormalizeOr(fwd, UnkV_Dot3(fwd, fwd), Fse_QuatAxisY(x0, y0, z0, w0));
        const __m128 right = Fse_FlattenY(Fse_QuatAxisX(x0, y0, z0, w0));
        const __m128 rightN = UnkV_NormalizeOr(right, UnkV_Dot3(right, right),
                                               _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));

        const __m128 recPos = r.m_frame.GetLocatorWs().m_pos.m;
        const __m128 q1 = g_172db10[screen].m_loc.m_rot.m;
        const float x1 = _mm_cvtss_f32(q1), y1 = _mm_cvtss_f32(UnkV_Splat1(q1));
        const float z1 = _mm_cvtss_f32(UnkV_Splat2(q1)), w1 = _mm_cvtss_f32(UnkV_Splat3(q1));
        const __m128 d = _mm_sub_ps(playerPos, recPos);
        const __m128 dN = UnkV_NormalizeOr(d, UnkV_Dot3(d, d), Fse_QuatAxisY(x1, y1, z1, w1));

        const __m128 dotFwd = UnkV_HSum3(_mm_mul_ps(dN, fwdN));
        const __m128 dotRight = UnkV_HSum3(_mm_mul_ps(dN, rightN));
        __m128 dir = _mm_insert_ps(dotRight, dotFwd, 0x1c);   // (right, fwd, 0, 0)
        dir = _mm_max_ps(dir, _mm_setr_ps(-1.0f, -1.0f, 0.0f, 0.0f));
        dir = _mm_min_ps(dir, _mm_setr_ps(1.0f, 1.0f, 0.0f, 0.0f));
        _mm_storel_pi((__m64*)&pItems[i].m_14, dir);

        const I32 duration = 0;
        sub_0bca690(0x1e0e9165, &g_15f9098.m_items[m_63c][i].m_1c, &value, 100, &duration, 1.0f);
        g_15f9098.m_items[m_63c][i].m_20 = 0.0f;
    }
}

// ---------------------------------------------------------------------------------------------
// 0x60d6c0: direction quad.
// ---------------------------------------------------------------------------------------------

// Screen position of a quad corner given in the -1..1 frame: x, y scaled about the centre of the
// 1280x720 screen; z = 0 (computed as v.z * 0 + 0).
static inline void Fse_CornerPos(Unk_HudVertex* pV, __m128 c)
{
    const __m128 half = _mm_setr_ps(640.0f, 360.0f, 0.0f, 0.0f);
    const __m128 xy = _mm_add_ps(_mm_mul_ps(c, half), half);
    pV->m_pos[0] = _mm_cvtss_f32(xy);
    pV->m_pos[1] = _mm_cvtss_f32(UnkV_Splat1(xy));
    pV->m_pos[2] = _mm_cvtss_f32(UnkV_Splat2(c)) * 0.0f + 0.0f;
}

// @func 0x0060d6c0 sym=_Z11sub_060d6c0P16Unk_HudQuadStatePK14Unk_FseHudPart13Unk_HudTexRefffffff
// Draws texture 'ref' as a quad pointing along (x, y) (x mirrored when byte +0x2ece of
// *g_156a488 is set): from lerp(m_10, m_14, f3) to that plus 2 m_0c along the unit direction,
// m_08 to either side; u runs f4 -> f5 across, v 0 -> 1 along.  One colour for all corners:
// (m_34 dx, m_38 dy, m_3c (1 when *g_156a488 slot +0x48 returns true, else 0), alpha m_40).
// The direction is normalised without a zero-length fallback.
void sub_060d6c0(Unk_HudQuadState* pState, const Unk_FseHudPart* pPart, Unk_HudTexRef ref, float alpha,
                 float x, float y, float f3, float f4, float f5)
{
    const float halfW = pPart->m_08;
    const float halfL = pPart->m_0c;
    const float inner = (1.0f - f3) * pPart->m_10 + f3 * pPart->m_14;
    __m128 dir = _mm_setr_ps(x, y, 0.0f, y);
    if (UNK_AT(U8, g_156a488, 0x2ece))
        dir = _mm_blend_ps(dir, _mm_set1_ps(0.0f - x), 1);
    const float a = alpha * pPart->m_40;
    const __m128 dirN = _mm_mul_ps(dir, UnkV_RsqrtNR(UnkV_Dot3(dir, dir)));
    const float dx = _mm_cvtss_f32(dirN);
    const float dy = _mm_cvtss_f32(UnkV_Splat1(dirN));
    const double b = UNK_VCALL(bool, g_156a488, 0x48)(g_156a488) ? 1.0 : 0.0;
    const float blue = (float)((double)pPart->m_3c * b);

    const float outer = (halfL + halfL) + inner;
    const __m128 side = _mm_mul_ps(_mm_set1_ps(halfW), _mm_setr_ps(dy, 0.0f - dx, 0.0f, 0.0f - dx));
    const __m128 in = _mm_mul_ps(_mm_set1_ps(inner), dirN);
    const __m128 out = _mm_mul_ps(_mm_set1_ps(outer), dirN);
    const __m128 color = _mm_setr_ps(pPart->m_34 * dx, pPart->m_38 * dy, blue, a);

    // Original behaviour: m_color1 and +0x14 of the four vertices are not written.
    Unk_HudVertex v[4];
    Fse_CornerPos(&v[0], _mm_sub_ps(in, side));
    v[0].m_uv.x = f4; v[0].m_uv.y = 0.0f; v[0].m_color0 = Unk_Vec4(color);
    Fse_CornerPos(&v[1], _mm_sub_ps(out, side));
    v[1].m_uv.x = f4; v[1].m_uv.y = 1.0f; v[1].m_color0 = Unk_Vec4(color);
    Fse_CornerPos(&v[2], _mm_add_ps(out, side));
    v[2].m_uv.x = f5; v[2].m_uv.y = 1.0f; v[2].m_color0 = Unk_Vec4(color);
    Fse_CornerPos(&v[3], _mm_add_ps(in, side));
    v[3].m_uv.x = f5; v[3].m_uv.y = 0.0f; v[3].m_color0 = Unk_Vec4(color);

    Unk_HudQuad quad;
    sub_0af7f30(&quad, &v[0], &v[1], &v[2], &v[3]);
    sub_0af9630(pState, ref, &quad);
}

// ---------------------------------------------------------------------------------------------
// 0x60d1f0: record quad / sprite.
// ---------------------------------------------------------------------------------------------

// (v.y, -v.x, 0, -v.x): v turned a quarter turn (lane 3 as built by the unpck sequence).
static inline __m128 Fse_Perp(__m128 v)
{
    const float x = _mm_cvtss_f32(v);
    return _mm_setr_ps(_mm_cvtss_f32(UnkV_Splat1(v)), 0.0f - x, 0.0f, 0.0f - x);
}

// Texcoord of a corner given in the -1..1 frame: (c + 1) / 2.
static inline Unk_HudVec2 Fse_CornerUv(__m128 c)
{
    const __m128 uv = _mm_mul_ps(_mm_add_ps(c, _mm_setr_ps(1.0f, 1.0f, 0.0f, 0.0f)),
                                 _mm_setr_ps(0.5f, 0.5f, 0.0f, 0.0f));
    Unk_HudVec2 r;
    r.x = _mm_cvtss_f32(uv);
    r.y = _mm_cvtss_f32(UnkV_Splat1(uv));
    return r;
}

// @func 0x0060d1f0 sym=_Z11sub_060d1f0P16Unk_HudQuadStatePK13Unk_FseHudRecPK14Unk_FseHudPart13Unk_HudTexRefPK11Unk_HudVec2f
// Record m_40 clear: a sprite of texture 'ref' at the record's position / size / direction with
// the record colour m_18 or m_28 (picked by *g_156a488 slot +0x48) and alpha 'alpha'.
// Record m_40 set: as sub_060d6c0, a quad along *pPos (x mirrored by byte +0x2ece of *g_156a488),
// in the -1..1 frame from m_30 along the direction (m_28 to either side, of that length) to
// sqrt 2 along it (m_2c to either side), texcoords mapped from the same frame; the part's m_28
// of exactly -1 instead draws a full-screen sprite in the part colour.  Both sprites are sent
// with a NULL batch (original behaviour, rdi = 0 at 0x60d3c6 / 0x60d66f).
void sub_060d1f0(Unk_HudQuadState* pState, const Unk_FseHudRec* pRec, const Unk_FseHudPart* pPart,
                 Unk_HudTexRef ref, const Unk_HudVec2* pPos, float alpha)
{
    if (!pRec->m_40) {
        Unk_Vec4f c0 = {{pRec->m_18[0], pRec->m_18[1], pRec->m_18[2], alpha}};
        Unk_Vec4f c1 = {{pRec->m_28[0], pRec->m_28[1], pRec->m_28[2], alpha}};
        const Unk_HudVec2 pos = pRec->m_00;
        const Unk_HudVec2 size = pRec->m_08;
        const Unk_Vec4f color = UNK_VCALL(bool, g_156a488, 0x48)(g_156a488) ? c1 : c0;
        const Unk_HudVec2 uv0 = {0.0f, 0.0f};
        const Unk_HudVec2 uv1 = {1.0f, 1.0f};
        sub_0af6c00(NULL, ref, &color, true, true, pos, size, pRec->m_10, uv0, uv1);
        return;
    }

    const float inW = pPart->m_28;
    const float outW = pPart->m_2c;
    const float dist = pPart->m_30;
    __m128 dir = _mm_setr_ps(pPos->x, pPos->y, 0.0f, pPos->y);
    if (UNK_AT(U8, g_156a488, 0x2ece))
        dir = _mm_blend_ps(dir, _mm_set1_ps(0.0f - pPos->x), 1);
    const float a = alpha * pPart->m_40;
    const __m128 dirN = _mm_mul_ps(dir, UnkV_RsqrtNR(UnkV_Dot3(dir, dir)));
    const float dx = _mm_cvtss_f32(dirN);
    const float dy = _mm_cvtss_f32(UnkV_Splat1(dirN));
    const float r = pPart->m_34;
    const float g = pPart->m_38;
    const double k = UNK_VCALL(bool, g_156a488, 0x48)(g_156a488) ? 1.0 : 0.0;
    const float blue = (float)((double)pPart->m_3c * k);

    if (inW == -1.0f) {
        Unk_Vec4f color = {{r * dx, g * dy, blue, a}};
        const Unk_HudVec2 pos = {0.0f, 0.0f};
        const Unk_HudVec2 size = {1280.0f, 720.0f};
        const Unk_HudVec2 up = {0.0f, 1.0f};
        const Unk_HudVec2 uv0 = {0.0f, 0.0f};
        const Unk_HudVec2 uv1 = {1.0f, 1.0f};
        sub_0af6c00(NULL, ref, &color, false, true, pos, size, up, uv0, uv1);
        return;
    }

    const __m128 near = _mm_mul_ps(_mm_set1_ps(dist), dirN);
    const __m128 far = _mm_mul_ps(dirN, _mm_set1_ps(1.41421354f));
    const __m128 nearSide = _mm_mul_ps(_mm_set1_ps(inW), Fse_Perp(near));
    const __m128 farSide = _mm_mul_ps(_mm_set1_ps(outW), Fse_Perp(far));
    const __m128 c[4] = {
        _mm_sub_ps(near, nearSide), _mm_sub_ps(far, farSide),
        _mm_add_ps(far, farSide), _mm_add_ps(near, nearSide),
    };
    const __m128 color = _mm_setr_ps(r * dx, g * dy, blue, a);

    // Original behaviour: m_color1 and +0x14 of the four vertices are not written.
    Unk_HudVertex v[4];
    for (I32 i = 0; i < 4; ++i) {
        Fse_CornerPos(&v[i], c[i]);
        v[i].m_uv = Fse_CornerUv(c[i]);
        v[i].m_color0 = Unk_Vec4(color);
    }
    Unk_HudQuad quad;
    sub_0af7f30(&quad, &v[0], &v[1], &v[2], &v[3]);
    sub_0af9630(pState, ref, &quad);
}

// ---------------------------------------------------------------------------------------------
// 0x60a6f0: slot step.
// ---------------------------------------------------------------------------------------------

// True when slot 's' of screen 'screen' has run out: past both m_64 and m_80 seconds since m_68,
// and then either (armed, m_60) past m_70 seconds since m_6c, or (not armed) the player is gone or
// at full health (vf_110 == 1).  Ticks are 1/300 s.
static bool Fse_SlotDead(I32 screen, const Unk_14c78d8Slot& s)
{
    const float e = (float)(I32)(sub_0a74fc0()->m_frame - s.m_68) / 300.0f;
    if (s.m_64 > e || s.m_80 > e)
        return false;
    if (s.m_60)
        return (float)(sub_0a74fc0()->m_frame - s.m_6c) / 300.0f > s.m_70;
    Character* pPlayer = GetPlayer(screen);
    if (pPlayer == NULL)
        return true;
    return ((Unk_HealthIface*)UNK_AT(void*, pPlayer, 0x3e8))->vf_110() == 1.0f;
}

// Clamped (right, forward) components of the unit direction from 'pos' to 'playerPos' in the
// camera frame of 'screen' (inlined twice in sub_060a6f0; same code as in sub_060b3b0).
static inline __m128 Fse_ScreenDir(I32 screen, __m128 playerPos, BoundFrame& frame)
{
    const __m128 q0 = g_172db10[screen].m_loc.m_rot.m;
    const float x0 = _mm_cvtss_f32(q0), y0 = _mm_cvtss_f32(UnkV_Splat1(q0));
    const float z0 = _mm_cvtss_f32(UnkV_Splat2(q0)), w0 = _mm_cvtss_f32(UnkV_Splat3(q0));
    const __m128 fwd = Fse_FlattenY(Fse_QuatAxisZ(x0, y0, z0, w0));
    const __m128 fwdN = UnkV_NormalizeOr(fwd, UnkV_Dot3(fwd, fwd), Fse_QuatAxisY(x0, y0, z0, w0));
    const __m128 right = Fse_FlattenY(Fse_QuatAxisX(x0, y0, z0, w0));
    const __m128 rightN = UnkV_NormalizeOr(right, UnkV_Dot3(right, right),
                                           _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));

    const __m128 pos = frame.GetLocatorWs().m_pos.m;
    const __m128 q1 = g_172db10[screen].m_loc.m_rot.m;
    const float x1 = _mm_cvtss_f32(q1), y1 = _mm_cvtss_f32(UnkV_Splat1(q1));
    const float z1 = _mm_cvtss_f32(UnkV_Splat2(q1)), w1 = _mm_cvtss_f32(UnkV_Splat3(q1));
    const __m128 d = _mm_sub_ps(playerPos, pos);
    const __m128 dN = UnkV_NormalizeOr(d, UnkV_Dot3(d, d), Fse_QuatAxisY(x1, y1, z1, w1));

    const __m128 dotFwd = UnkV_HSum3(_mm_mul_ps(dN, fwdN));
    const __m128 dotRight = UnkV_HSum3(_mm_mul_ps(dN, rightN));
    __m128 dir = _mm_insert_ps(dotRight, dotFwd, 0x1c);   // (right, fwd, 0, 0)
    dir = _mm_max_ps(dir, _mm_setr_ps(-1.0f, -1.0f, 0.0f, 0.0f));
    return _mm_min_ps(dir, _mm_setr_ps(1.0f, 1.0f, 0.0f, 0.0f));
}

// Clamp of an elapsed fraction as compiled here: above 1 (or NaN) gives 1, below 0 gives 0.
static inline float Fse_ClampFrac(float t)
{
    return !(t <= 1.0f) ? 1.0f : (0.0f <= t ? t : 0.0f);
}

// @func 0x0060a6f0 sym=_ZN11Unk_14c78d811sub_060a6f0Ev
// Steps the particle slots m_030 (nothing without player m_63c).  Dead slots (Fse_SlotDead) kill
// their particle and are replaced by the last slot.  For each live slot i, item i of g_15f9078:
//  * m_2c = screen direction of the slot (see Fse_ScreenDir); m_3c (timed 0x82da0078) = pulse over
//    m_64 seconds (1 for the first half, then sin(pi t)), skipped when that is not positive;
//    m_48 = clamp(m_84 / settings +0x58, 0, 1);
//  * m_2c again and m_40 (timed) = 1;
//  * m_44 (timed) = m_88 x pulse over m_70 seconds since m_6c when armed, else 1 when the player
//    exists, with m_34 = slot m_78 / m_7c; nothing when that is not positive;
//  * m_4c = slot m_74.
void Unk_14c78d8::sub_060a6f0()
{
    if (GetPlayer(m_63c) == NULL)
        return;

    for (I32 i = 0; i < m_350; ++i) {
        const I32 screen = m_63c;
        Unk_14c78d8Slot& dst = m_030[i];
        if (!Fse_SlotDead(screen, dst))
            continue;
        sub_08ce0a0(g_16970f0, &dst.m_90, true);
        dst.m_90.m_p = NULL;
        dst.m_90.m_gen = 0;
        const Unk_14c78d8Slot& src = m_030[m_350 - 1];
        dst.m_frame = src.m_frame;
        dst.m_60 = src.m_60;
        dst.m_64 = src.m_64;
        dst.m_68 = src.m_68;
        dst.m_6c = src.m_6c;
        dst.m_70 = src.m_70;
        dst.m_74 = src.m_74;
        dst.m_78 = src.m_78;
        dst.m_7c = src.m_7c;
        dst.m_80 = src.m_80;
        dst.m_84 = src.m_84;
        dst.m_88 = src.m_88;
        dst.m_90 = src.m_90;
        --i;
        --m_350;
    }

    // Original behaviour: the player is fetched again without a NULL check.
    const __m128 playerPos = UNK_AT(BoundFrame, GetPlayer(m_63c), 0xd0).GetLocatorWs().m_pos.m;
    for (I32 i = 0; i < m_350; ++i) {
        Unk_14c78d8Slot& slot = m_030[i];
        if (Fse_SlotDead(m_63c, slot))
            continue;

        // Pulse over m_64.
        const float t1 = Fse_ClampFrac((float)(I32)(sub_0a74fc0()->m_frame - slot.m_68) / 300.0f / slot.m_64);
        float pulse1 = 1.0f;
        bool show = true;
        if (!(0.5f > t1)) {
            pulse1 = sinf(t1 * 3.14159f);
            show = pulse1 > 0.0f;
        }
        if (show) {
            const float count = (float)slot.m_84;
            const float scale = 1.0f / UNK_AT(float, sub_00fad40(&m_08), 0x58) * count;
            const float scaleC = Fse_Max(Fse_Min(scale, 1.0f), 0.0f);
            const __m128 dir = Fse_ScreenDir(m_63c, playerPos, slot.m_frame);
            _mm_storel_pi((__m64*)&g_15f9078.m_items[m_63c][i].m_2c, dir);
            const I32 duration = 0;
            sub_0bca690(0x82da0078, &g_15f9078.m_items[m_63c][i].m_3c, &pulse1, 100, &duration, 1.0f);
            g_15f9078.m_items[m_63c][i].m_48 = scaleC;
        }

        // Pulse over m_80: computed (sinf called in the second half) and not used; 1 is set.
        {
            const float t2 = Fse_ClampFrac((float)(I32)(sub_0a74fc0()->m_frame - slot.m_68) / 300.0f / slot.m_80);
            if (!(0.5f > t2))
                sinf(t2 * 3.14159f);
            float one = 1.0f;
            const __m128 dir = Fse_ScreenDir(m_63c, playerPos, slot.m_frame);
            _mm_storel_pi((__m64*)&g_15f9078.m_items[m_63c][i].m_2c, dir);
            const I32 duration = 0;
            sub_0bca690(0x82da0078, &g_15f9078.m_items[m_63c][i].m_40, &one, 100, &duration, 1.0f);
        }

        float value3;
        bool set3;
        if (slot.m_60) {
            const float m88 = slot.m_88;
            const float t3 = Fse_ClampFrac((float)(sub_0a74fc0()->m_frame - slot.m_6c) / 300.0f / slot.m_70);
            // Original behaviour: the first half uses 0.5 (not 1 as in the m_64 pulse) [V 0x60b274].
            float pulse3 = 0.5f;
            if (!(0.5f > t3))
                pulse3 = sinf(t3 * 3.14159f);
            value3 = m88 * pulse3;
            set3 = value3 > 0.0f;
        } else {
            Character* pPlayer = GetPlayer(m_63c);
            if (pPlayer != NULL) {
                // Original behaviour: the health fraction is fetched and discarded.
                ((Unk_HealthIface*)UNK_AT(void*, pPlayer, 0x3e8))->vf_110();
                value3 = 1.0f;
                set3 = true;
            } else {
                value3 = 0.0f;
                set3 = false;
            }
        }
        if (set3) {
            Unk_HudVec2 dir3;
            dir3.x = slot.m_78;
            dir3.y = slot.m_7c;
            g_15f9078.m_items[m_63c][i].m_34 = dir3;
            const I32 duration = 0;
            sub_0bca690(0x82da0078, &g_15f9078.m_items[m_63c][i].m_44, &value3, 100, &duration, 1.0f);
        }
        g_15f9078.m_items[m_63c][i].m_4c = slot.m_74;
    }
}
