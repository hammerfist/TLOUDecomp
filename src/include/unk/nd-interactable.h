// NdInteractControl: the interactable component of a game object, and the DC types it
// reads.  NOT an original header: moved out of nd-interactable.cpp (TU 786) so that
// subclasses (npc-interactable.cpp, TU 357) can share the declaration.  Evidence and
// names: see nd-interactable.cpp.
#pragma once

#include <stddef.h>
#include <stdint.h>

#include "unk/process.h"
#include "unk/simd-vec.h"
#include "unk/script.h"   // sub_0bc4d50 (DC lookup)

class BoundFrame;          // unk/bound-frame.h (return type of vf_c0)

// DC interactable definition (module 0xf5d942ec).  Only the fields read here.  [V offsets]
struct Unk_InteractDef
{
    U32   field_00;
    I32   m_type;          // +0x04 [V] kind; see sub_07ac190
    float m_radius;        // +0x08 [V] written by interactable-set-interact-radius [I role]
    float field_0c;        // +0x0c [V] first view limit of IsWithinInteractionRadius (sub_07ac810)
    float field_10;        // +0x10 [V] second view limit (sub_07ac810)
    U8    field_14;        // +0x14 [V] region height taken from the interactor (GetInteractionRegion)
    U8    pad_15[0xb];
    float field_20;        // +0x20 [V] third value of vf_50
    float field_24;        // +0x24 [V] max camera angle (degrees) of vf_a0; +0x0c is the min
    U8    pad_28[4];
    float field_2c;        // +0x2c [V] region offset x (rotated by the object's locator)
    float field_30;        // +0x30 [V] region offset y (also copied to w)
    float field_34;        // +0x34 [V] region offset z
    U8    field_38;        // +0x38 [V] region centred on the object's locator
    U8    pad_39[0xb];
    U8    field_44;        // +0x44 [V] position from the object's locator rather than the draw control (interactable.cpp vf_78 0x2d31de; o55-gint-4)
    U8    pad_45[3];
    float field_48;        // +0x48 [V] interaction offset x, rotated by the chosen locator (0x2d2f47; o55-gint-4)
    float field_4c;        // +0x4c [V] offset y (also copied to w)
    float field_50;        // +0x50 [V] offset z
    U8    field_54;        // +0x54 [V]
    U8    field_55;        // +0x55 [V]
    U8    pad_56[2];
    float field_58;        // +0x58 [V]
    U8    pad_5c[0xc];
    float field_68;        // +0x68 [V] base cost of interactable.cpp vf_c8 (sub_0649970() <= 2) (0x2d2c8f; o55-gint-4)
    float field_6c;        // +0x6c [V] base cost when sub_0649970() > 2 (unsigned)
    float field_70;        // +0x70 [V] second lane of the vf_c8 result (0x2d2e09)
    U8    pad_74[8];
    U32   field_7c;        // +0x7c [V] vf_98 result when sub_07ad750 returns 1
    U32   field_80;        // +0x80 [V] vf_98 result otherwise
    U32   field_84;        // +0x84 [V] permanent HUD icon (interactable.cpp 0x2d2a01; o55-gint-2)
    U8    field_88;        // +0x88 [V] vf_c8 skips the camera visibility test when set (0x2d2e1c; o55-gint-4)
    U8    field_89;        // +0x89 [V]
    U8    pad_8a[0x16];
    float field_a0;        // +0xa0 [V] timeout in seconds (sub_07af280)
    U8    field_a4;        // +0xa4 [V] interaction point slides along the object's box (interactable.cpp vf_c0 0x2d23f2; o55-gint-3)
    U8    pad_a5[3];
    I32   field_a8;        // +0xa8 [V] box axis of that segment (0/1/2, else lane 3) (0x2d247e, 0x2d2729)
    float field_ac;        // +0xac [V] limit of the extents written to vf_c0's outputs (0x2d27b8)
    U8    pad_b0[0x14];
    I32   field_c4;        // +0xc4 [V] vf_c8 player condition: 2 fails when the player's +0x1138 slot +0x230 is true, 1 when it is false (0x2d2e46; o55-gint-4)
    float field_c8;        // +0xc8 [V] reveal time in seconds: ProcessPickup Init / SnapToGround / Reveal (0x2d7d11, 0x2d8e18; o55-gint-2)
    U32   field_cc;        // +0xcc [V] player stat id counted on interaction (interactable.cpp 0x2d21c2; o55-gint-2)
    U32   field_d0;        // +0xd0 [V] second stat id (0x2d224f); size 0xd4 [V] (copied whole by Init)
};

// Script lambda reference copied by interactable-set-override-interaction-lambda.  [V]
struct Unk_InteractLambda
{
    U64 field_00;
    U64 field_08;
    U32 field_10;
    U32 field_14;
    U32 field_18;
    U32 field_1c;
};

struct Unk_InteractRadii      // output of vf_50  [V]
{
    float m_a;   // -1.0 or -0.5
    float m_b;   // 2.5
    float m_c;   // definition +0x20, or 0
};

struct Unk_InteractAnimArgs;   // third argument of vf_10 (OnInteract), unk/game-interactable.h; NULL from interact-with

class NdInteractControl
{
public:
    NdInteractControl();                                             // 0x7ada70
    virtual void     vf_00(Process* pObj);                           // +0x00 0x7ae370 per-frame selection / focus edges
    virtual I32      vf_08(const void* a, Unk_ProcessHandleRec* pRec, U32 id);   // +0x08 0x7b0040 -1; GetAvailability forwards its arguments [I]
    virtual void     vf_10(Process* pObj, Process* pWho, const Unk_InteractAnimArgs* pArgs);     // +0x10 0x7ad6a0 empty (interact-with passes obj, who, NULL)
    virtual void     vf_18(intptr_t delta, uintptr_t lo, uintptr_t hi);   // +0x18 0x7ae340 relocate
    virtual void     vf_20(Process* pObj);                           // +0x20 0x7ae360 empty (npc-interactable forwards pObj to vf_00)
    virtual void     vf_28(Process* pObj, Process* pWho, bool a, bool b);  // +0x28 0x7ad5f0 empty (request-interact)
    virtual void     vf_30(Process* pObj, Process* pWho, U32 c);     // +0x30 0x7ad6b0 empty; args from carry-object-stand [V]; c: ecx passed on by process-pickup 0x2d98a0 (RequestNetInteract) [V] (width only; o55-gint-3)
    virtual void     vf_38(Process* pObj, U32 a, float b);           // +0x38 0x7ad6c0 empty; args from process-pickup 0x2d9a50 (OnNetInteract: rsi, edx, xmm0 passed on) [V] (o55-gint-3)
    virtual U32      vf_40();                                        // +0x40 0x7ad5d0 0
    virtual Unk_Vec4 vf_48(const void* a, const void* b, const float* p);   // +0x48 0x7ac220 splat p[2]
    virtual void     vf_50(Unk_InteractRadii* pOut, const void* a, const void* b, bool alt); // +0x50 0x7acda0
    virtual __m128   vf_58(const void* a, const void* b);            // +0x58 0x7ae8b0 (0,1,0,0); npc-interactable passes (a, b) on to vf_c8
    virtual void     vf_60(const void* a, const void* b, bool c, bool d);  // +0x60 0x7ad5e0 empty; npc-interactable: vf_b8(a, b, d, true, false); c: bool (movzx at process-pickup 0x2d942a / 0x2d948a; o55-gint-3)
    virtual U32      vf_68(const void* a, const void* b, const void* c, U32* pOut);   // +0x68 0x7ad5a0
    virtual U32      vf_70();                                        // +0x70 0x7ad5b0 0
    virtual Unk_Vec4 vf_78(Process* pObj, Unk_ProcessHandleRec* pWhoRec, U32 whoId, U32 c);   // +0x78 0x7aebb0 interaction position (sret)
    virtual Unk_Vec4 vf_80(const void* a, const Unk_Vec4* p);        // +0x80 0x7aeba0 *p
    virtual U32      vf_88();                                        // +0x88 0x7ad5c0 0
    virtual void     vf_90();                                        // +0x90 0x7ad6d0 empty
    virtual U32      vf_98(const void* a, Process* pWho);            // +0x98 0x7ad6e0
    virtual float    vf_a0(Process* pObj, Process* pWho);            // +0xa0 0x7aef70 camera-angle weight
    virtual U32      vf_a8(const void* a);                           // +0xa8 0x7ad890 0; a: the interactable (interactable.cpp 0x2d2062, 0x2d2aa6; item-pickup 0x2c1840 reads rsi) [V] (o55-gint-3)
    virtual U32      vf_b0(Process* pObj, const Unk_ProcessSpawnInfo* pInfo, StringId32 defId,
                           bool a, bool b);                          // +0xb0 0x7adb00 (not reconstructed; assert 'Init', '!m_initialized'); args from npc-interactable [V]
    virtual void     vf_b8(const void* a, const void* b, bool c, I32 d, bool e) = 0;    // +0xb8 no relocation in the image [I]; args from npc-interactable vf_60 [V]; d: I32 (conversation-piece 0x2e0bb6 passes the vf_08 result in r8d; 0x2d1c70 stores it as a dword; o55-gint-1)
    virtual BoundFrame vf_c0(const Unk_InteractDef* pDef, const void* a, const void* b,
                             Unk_Vec4* pOut0, Unk_Vec4* pOut1) = 0;   // +0xc0 no relocation in the image [I]; sret BoundFrame, args from interactable.cpp 0x2d1ce7 and 0x2d22f0 [V] (o55-gint-3)
    virtual __m128   vf_c8(const void* a, const void* b, bool c);    // +0xc8 0x7ae8c0 (not reconstructed); npc-interactable tail-calls it from vf_58 [V]; c: bool (only al tested in the override, 0x2d2e18; callers pass 1; o55-gint-4)
    virtual Unk_InteractDef* vf_d0();                                // +0xd0 0x3a6b0 (shared stub); Init stores its result as the custom definition
    virtual void     vf_d8(Unk_InteractDef* dst, const Unk_InteractDef* src); // +0xd8 0x3a6c0 copies fields, skipping padding
    virtual void     vf_e0(const void* a, Process* pWho);            // +0xe0 0x7ae660
    virtual bool     vf_e8();                                        // +0xe8 0x7ae650 trigger-only flag
    virtual ~NdInteractControl();                                    // +0xf0 D1 0x7adae0 (empty), +0xf8 D0 0x7adaf0

    const Unk_InteractDef* GetDef() const
    {
        return m_pDef ? m_pDef : (const Unk_InteractDef*)sub_0bc4d50(m_defId, 0xf5d942ec, NULL);
    }
    bool IsEnabled() const { return (m_flags & 0xd) == 1; }

    const Unk_InteractDef* sub_07ac430() const;
    bool  sub_07ac190() const;
    I32   sub_07ac1f0() const;
    bool  sub_07ace30() const;
    bool  sub_07ad8a0() const;
    bool  sub_07ae580() const;
    bool  sub_07ae5b0() const;
    void  sub_07ae5f0(StringId32 defId);
    bool  sub_07ae640() const;
    bool  sub_07af1e0() const;
    float sub_07af220() const;
    void  sub_07af250(bool enable, bool scripted);
    bool  sub_07af280() const;
    void  sub_07af2f0(float radius);
    I32   GetAvailability(const void* a, Unk_ProcessHandleRec* pRec, U32 id);   // 0x7ad750
    float sub_07ae710(Process* pObj, U32 screen, const Unk_Vec4* pFrom, const Unk_Vec4* pDir);   // 0x7ae710
    Unk_Vec4 GetInteractionRegion(Process* pInteractable, Process* pWho);   // 0x7ac230
    U32   Init(const NdInteractControl* pOther);   // 0x7ae120
    bool  IsWithinInteractionRadius(Process* pInteractable, Process* pWho); // 0x7acbd0

    StringId32             m_defId;      // +0x08 [V] DC definition id (override-interact-def)
    U32                    pad_0c;
    Unk_InteractDef*       m_pDef;       // +0x10 [V] custom definition (preferred when set)
    I32                    field_18;     // +0x18 [V] -1
    U32                    field_1c;     // +0x1c [V] 0
    I64                    m_selFrame;   // +0x20 [V] frame of the last selection (-1)
    I64                    field_28;     // +0x28 [V] frame stamp (-1)
    I32                    m_time;       // +0x30 [V] Clock tick stamp (sub_07af280)
    // +0x34 flag word [V]: 0x1 initialised [I], 0x4 disabled by code [I], 0x8 disabled by
    // script, 0x10 scripted unavailable, 0x20 trigger only, 0x80 partner enabled; the top
    // nibble survives the constructor.
    U16                    m_flags;      // +0x34
    U16                    pad_36;
    U32                    field_38;     // +0x38 [V] 0
    U32                    field_3c;     // +0x3c [V] 0
    U32                    field_40;     // +0x40 [V] 0
    U32                    pad_44;
    Unk_InteractLambda     m_lambda;     // +0x48 [V] override interaction lambda
};   // size 0x68 [V]: the constructor clears the lambda (+0x48..+0x67) with one ymm store

// interactable.cpp (TU 359, not reconstructed): the game-side interact control, base of the
// controls in melee-interactable.cpp and carry-object-stand.cpp (vtable slots +0x78, +0xb8,
// +0xc0, +0xc8, +0xe0, +0xe8 and a new +0x100) [V].
class Unk_GameInteractControl : public NdInteractControl
{
public:
    virtual ~Unk_GameInteractControl() {}   // inline [V: the subclasses' D1 tail-call NdInteractControl D1 0x7adae0]; emitted with the vtable in interactable.cpp: D1 0x2d3340, D0 0x2d3350
    virtual Unk_Vec4 vf_78(Process* pObj, Unk_ProcessHandleRec* pWhoRec, U32 whoId, U32 c);   // 0x2d2ef0
    virtual void     vf_b8(const void* a, const void* b, bool c, I32 d, bool e);               // 0x2d1c70
    virtual BoundFrame vf_c0(const Unk_InteractDef* pDef, const void* a, const void* b,
                             Unk_Vec4* pOut0, Unk_Vec4* pOut1);                           // 0x2d22f0
    virtual __m128   vf_c8(const void* a, const void* b, bool c);                             // 0x2d2b90
    virtual void     vf_e0(const void* a, Process* pWho);                                     // 0x2d20d0
    virtual bool     vf_e8();                                                                 // 0x2d1c50
    virtual void     vf_100(Process* pObj, Unk_ProcessHandleRec* pWhoRec, U32 whoId);        // 0x2d28b0 ActivatePermanentIcon [N] (arguments [V]: conversation-piece.cpp 0x2e09e8, 0x2e0f7f; abi rdi..ecx; o55-gint-1; void: rax not set on the early returns, o55-gint-2)
};

// nd-interactable.cpp (TU 786) free functions; same prototypes as the definitions.  Declared by
// o55-gint-1 for conversation-piece.cpp.  Roles [I]: focus enter / leave of a screen's player.
void sub_07ace70(Process* pObj, I32 screenIndex);
void sub_07ad060(Process* pObj, I32 screenIndex);
// Appended by o55-gply-16 for player-interact.cpp (TU 492).  0x7ad600 as its callers use it
// [V 0x4c8450, 0x4c8e89: rdi the interact control, rsi the object, rdx the player, ecx 0]: it
// calls slot +0x10 (vf_10(pObj, pWho, a), which receives the three arguments untouched) and then
// sends 0x34c6c9de to pObj. CAP passes an interaction record address in rcx [V 0x18caa6,
// 0x18d590], so the forwarding helper must retain the full register even for a zero argument.
void sub_07ad600(NdInteractControl* pIc, Process* pObj, Process* pWho, uintptr_t arg);   // 0x7ad600

// NPC control in TU357, embedded at +0x678 by ProcessRagdoll (TU53).
// Vtable 0x14a23a0 uses Unk_GameInteractControl vf_b8 and vf_c0 (0x2d1c70 / 0x2d22f0).
class Unk_NpcInteractControl : public Unk_GameInteractControl
{
public:
    virtual ~Unk_NpcInteractControl();
    virtual I32    vf_08(const void* a, Unk_ProcessHandleRec* pRec, U32 id);
    virtual void   vf_10(Process* pObj, Process* pWho, const Unk_InteractAnimArgs* pArgs);
    virtual void   vf_20(Process* pObj);
    virtual void   vf_28(Process* pObj, Process* pWho, bool a, bool b);
    virtual __m128 vf_58(const void* a, const void* b);
    virtual void   vf_60(const void* a, const void* b, bool c, bool d);
    virtual U32    vf_98(const void* a, Process* pWho);
    virtual U32    vf_a8(const void* a);

    U32  sub_02cce30(Process* pNpc);
    U32  sub_02ccf30(Process* pObj, Process* pSrcNpc);
    void sub_02ccff0();
    bool sub_02cd1a0(Process* pWho);

    U8  m_taken;       // +0x68 [V]
    U8  pad_69[3];
    U32 m_itemId;      // +0x6c [V]
    U32 m_itemCount;   // +0x70 [V]
    U32 pad_74;
};

// ---- play-1: settings object of nd-interactable.cpp (class defined there); weapon/process-weapon-base.cpp
// reads its byte +0x10 (debug switch [I]) [V 0x6c2f76]. ----
struct Unk_InteractSettings;
extern Unk_InteractSettings g_1644ad0;
// ---- end play-1 ----
// ---- play-6 (openable.cpp): the reference frame of an interaction, written to *pOut from pFrame
// [V abi rdi..rcx, 0x2bfbac]; not reconstructed; role [I]. ----
void sub_07ab9f0(BoundFrame* pOut, const BoundFrame* pFrame, Process* pObj, Process* pWho);
// ---- end play-6 ----
