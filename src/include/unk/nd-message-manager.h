// Shared provisional declarations for shared/src/gamelib/render/gui/nd-message-manager.cpp (TU 856)
// and the game's derived message manager (TU 607, src/unsorted/tu_0607.cpp).
// NOT an original header.  Owner: render-1.  Others may append; do not reorder.
//
// The types were file-local in nd-message-manager.cpp (render-43); they moved here unchanged when
// TU 607 needed the complete base class.  Evidence tags: [V] read/written as described, [N] name
// from image text, [I] inferred.
#ifndef UNK_ND_MESSAGE_MANAGER_H
#define UNK_ND_MESSAGE_MANAGER_H

#include <stddef.h>
#include <stdint.h>

#include "unk/process.h"   // I64

struct Unk_ScriptLambda;       // unk/script.h
struct Unk_ProcessHandleRec;   // unk/process.h
class BoundFrame;              // unk/bound-frame.h
struct Unk_HudTextParams;      // unk/ndlib-gui.h

// DC definition of a message (read only).
struct Unk_NdMessageDef
{
    uint32_t                m_id;        // +0x00 message id (hash-table key)
    uint32_t                m_04;        // +0x04 0 or 0xf114b39d tested by 0x843b10
    float                   m_08;        // +0x08 < 0: a replaced copy passes its time on [V 0x8417d1]
    float                   m_0c;        // +0x0c delay in seconds before showing (0x842457; pulse phase 0x843d3a)
    float                   m_10;        // +0x10 repeat period added to +0x08 (fmodf, 0x8424a0)
    int32_t                 m_14;        // +0x14 initial count (-1: unlimited) [V 0x844244]
    uint32_t                m_flags;     // +0x18 bits 0-1 / 4: clock; 2: in front; 0x20, 0x40, 0x80000,
                                         //       0x200000, 0x1000000 (see the users)
    uint8_t                 pad_1c[4];
    const Unk_ScriptLambda* m_20;        // +0x20 condition, called with the definition
    const Unk_ScriptLambda* m_28;        // +0x28 run when the message is hidden
    const Unk_ScriptLambda* m_30;        // +0x30 display condition, called with the definition (0x84268a)
    uint32_t                m_38;        // +0x38 m_9c value without an owner (0x8436f0)
    uint32_t                m_3c;        // +0x3c bits 0-2 select the layout mode (0x843b50)
    float                   m_40;        // +0x40 seconds before the dismiss test applies; -1: at once
    float                   m_44;        // +0x44 > 0: pulsing glyphs take the message alpha (0x843e83)
    uint32_t                m_48;        // +0x48 dismiss button (sub_0a44b40 on joypad 0)
    uint32_t                m_4c;        // +0x4c second dismiss button
};
static_assert(sizeof(Unk_NdMessageDef) == 0x50, "Unk_NdMessageDef size");

// One message (hash-table value, 0x40 bytes; whole copy at 0x844487).
struct Unk_NdMessage
{
    const Unk_NdMessageDef* m_pDef;      // +0x00
    uint32_t                m_flags;     // +0x08 bit 0: disabled, bit 1: hidden
    int32_t                 m_count;     // +0x0c remaining shows (-1: unlimited)
    uint64_t                m_10;        // +0x10
    uint32_t                m_18;        // +0x18
    uint32_t                m_1c;        // +0x1c
    Unk_ProcessHandleRec*   m_hOwner;    // +0x20 owner process handle {record, id} [V 0x841e4c]
    uint32_t                m_ownerId;   // +0x28
    uint8_t                 pad_2c[4];
    uint8_t                 m_30;        // +0x30 (zeroed by RegisterMessages)
    uint8_t                 pad_31[3];
    float                   m_34;        // +0x34 opacity [I] (0x843bc2)
    float                   m_38;        // +0x38 glyph alpha 0..1 (read as float at 0x843e8f)
    bool                    m_3c;        // +0x3c m_1c == 0x59e315d9
    uint8_t                 m_3d;        // +0x3d
    uint8_t                 m_3e;
    bool                    m_3f;        // +0x3f paused the game clocks
};
static_assert(sizeof(Unk_NdMessage) == 0x40, "Unk_NdMessage size");

// One displayed message (0x18 bytes; 0x14 of data).
struct Unk_NdMessageSlot
{
    Unk_NdMessage* m_pMsg;               // +0x00
    int32_t        m_frame;              // +0x08 clock frame when shown
    bool           m_done;               // +0x0c set when hidden
    float          m_time;              // +0x10

    // Inline default constructor (render-84): the four field stores, padding untouched, that the
    // manager constructor makes for each slot before the observer [V 0x840fc9..0x84102a].
    Unk_NdMessageSlot() : m_pMsg(NULL), m_frame(0), m_done(false), m_time(0.0f) {}
};


// Script observer base (script-manager.cpp, TU 1372).  File-local copy of the class that
// vox-action.cpp, vox-remap.cpp, task-graph-mgr.cpp and others declare locally.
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
    virtual void vf_10(uint32_t a, uint32_t b, uint32_t key, void* pSymbol, uint64_t e,
                       Unk_ScriptObserverArg arg);
    virtual void vf_18(uint32_t a, uint32_t b, uint32_t key, uint64_t d, uint64_t e, uint64_t f,
                       uint64_t g, Unk_ScriptObserverArg arg);
    virtual void vf_20(uint32_t a, uint32_t b, uint32_t key, void* pSymbol, Unk_ScriptObserverArg arg);
    virtual void vf_28(uint32_t a, Unk_ScriptObserverArg arg);
    virtual void vf_30(uint32_t a, Unk_ScriptObserverArg arg, I64 delta, uintptr_t lo, uintptr_t hi);
    virtual void vf_38(uint32_t a, Unk_ScriptObserverArg arg);

    Unk_ScriptObserver* m_next;    // +0x08
    Unk_ScriptObserver* m_prev;    // +0x10
    uint32_t            m_key;     // +0x18
    const char*         m_file;    // +0x20
    uint32_t            m_line;    // +0x28
};

// The manager's observer: vtable vt_14e4390 (8 slots: 0x844ed0, 0x844ee0, 0x8446b0, 0x17f00,
// 0x2de70, 0x17f10, 0x56680, 0x17f20), 0x30 bytes, key 0xa869c2ad.  Class name UNRESOLVED.
class Unk_NdMessageObserver : public Unk_ScriptObserver
{
public:
    Unk_NdMessageObserver();
    virtual ~Unk_NdMessageObserver();
    virtual void vf_10(uint32_t a, uint32_t b, uint32_t key, void* pSymbol, uint64_t e,
                       Unk_ScriptObserverArg arg);
    // UNRESOLVED: slot 6 is 0x56680, an empty function emitted in TU 60 (as in task-graph-mgr.cpp).
    virtual void vf_30(uint32_t a, Unk_ScriptObserverArg arg, I64 delta, uintptr_t lo, uintptr_t hi) {}
};

// The manager: vtable vt_14e43e0 (12 slots: 0x842e50, 0x844ef0, 0x844f00, 0x842b10, 0x843b50,
// 0x614780, 0x614790, 0x844f10, 0x844f20, 0x843ef0, 0x844f30, 0x844f40).  Parameters of slots
// that are not called here are UNRESOLVED.  Size at least 0x1c8 (constructor 0x840f90).
struct Unk_NdMessageManager
{
    Unk_NdMessageManager();   // 0x840f90 (render-84; the joypad +0xd0 through its constructor
                              // symbol); called by the TU 607 constructors [V 0x6133a9]
    virtual void vf_00(void* ctx, Unk_NdMessage* pMsg, float time);    // 0x842e50 draw
    virtual bool vf_08(Unk_NdMessage* pMsg);                           // 0x844ef0 may show
    virtual bool vf_10();                                              // 0x844f00
    virtual bool vf_18(uint32_t flags, BoundFrame* pTarget);           // 0x842b10 stick tests
    virtual void vf_20(Unk_HudTextParams* pOut, const Unk_NdMessage* pMsg, const char* text);   // 0x843b50 (text unused)
    virtual void vf_28(void* ctx, Unk_NdMessage* pMsg);                // 0x614780 (other TU) [V caller 0x8436bd]
    virtual void vf_30(void* ctx, Unk_NdMessage* pMsg);                // 0x614790 (other TU) [V caller 0x8436d7]
    virtual void vf_38(bool* pHideAll);                                // 0x844f10 [V caller 0x842215]
    virtual void vf_40();                                              // 0x844f20
    virtual bool vf_48(const Unk_NdMessage* pMsg);                     // 0x843ef0
    virtual void vf_50(const Unk_NdMessageDef* pDef, uint32_t slot);   // 0x844f30 dismissed [V caller 0x842601]
    virtual void vf_58(const Unk_NdMessageDef* pDef, uint32_t slot);   // 0x844f40 hidden

    Unk_NdMessageSlot     m_slots[4];    // +0x08
    Unk_NdMessageObserver m_observer;    // +0x68
    bool                  m_98;          // +0x98 the game clocks are paused
    uint8_t               m_99;
    uint8_t               m_9a;
    uint8_t               m_9b;          // +0x9b setting 0x4d93a099
    uint32_t              m_9c;
    uint32_t              m_a0;          // +0xa0..+0xa8 answers to event 0x947ae1a6 (0x8436f0)
    uint32_t              m_a4;
    uint32_t              m_a8;
    uint8_t               m_ac;
    uint8_t               pad_ad[3];
    uint32_t              m_b0;
    uint8_t               m_b4;
    uint8_t               pad_b5[3];
    float                 m_b8;          // +0xb8 -1.0 at construction
    float                 m_bc;
    float                 m_c0;          // +0xc0 0.3 each update (0x84225f); raw event answer (0x843ef0)
    uint8_t               pad_c4[0xc];
    uint8_t               m_joypad[0xe0];   // +0xd0 Unk_PlayerJoypad (incomplete type here)
    uint64_t              m_1b0;
    uint32_t              m_1b8;
    uint8_t               pad_1bc[4];
    uint32_t              m_1c0;
    bool                  m_1c4;
};


// ---- render-1: the game's derived manager (TU 607, src/unsorted/tu_0607.cpp) ----------------
// Vtable vt_14c7a58 (12 slots: 0x613400, 0x613ea0, 0x614720, 0x614260, 0x843b50 (base),
// 0x614780 (base), 0x614790 (base), 0x613fb0, 0x614000, 0x6143e0, 0x6133d0, 0x6133f0).  Two
// instances at g_15ffd10 and g_15ffd10 +0x1d0 [V 0x6147a0].  The two bytes at +0x1c5 / +0x1c6 lie
// in the base's tail padding (Itanium ABI reuse for a non-POD base) [V word store 0x6133bc].
// Class name UNRESOLVED.
struct Unk_14c7a58 : public Unk_NdMessageManager
{
    Unk_14c7a58();                                                     // 0x6133a0
    virtual void vf_00(void* ctx, Unk_NdMessage* pMsg, float time);    // 0x613400
    virtual bool vf_08(Unk_NdMessage* pMsg);                           // 0x613ea0
    virtual bool vf_10();                                              // 0x614720
    virtual bool vf_18(uint32_t flags, BoundFrame* pTarget);           // 0x614260
    virtual void vf_38(bool* pHideAll);                                // 0x613fb0
    virtual void vf_40();                                              // 0x614000
    virtual bool vf_48(const Unk_NdMessage* pMsg);                     // 0x6143e0
    virtual void vf_50(const Unk_NdMessageDef* pDef, uint32_t slot);   // 0x6133d0
    virtual void vf_58(const Unk_NdMessageDef* pDef, uint32_t slot);   // 0x6133f0

    uint8_t m_1c5;   // +0x1c5 set by $script::player-teach-combo [V 0x61476a]
    uint8_t m_1c6;   // +0x1c6 set by vf_58 for definitions with flag 0x40000000 [V 0x6133f6]
};

// TU 482 (not reconstructed), called by TU 607 with 0: false for an index above 1 [V 0x4aceae];
// the bool result is the hide-all answer of vf_38 [V 0x613fcb].  Role UNRESOLVED.
bool sub_04acea0(uint32_t index);   // 0x4acea0

// ---- render-61: base-class helpers of nd-message-manager.cpp called by TU 607 ----
// Same prototypes as the definitions in nd-message-manager.cpp (TU 856) [V calls 0x613455,
// 0x6134ef, 0x61351f, 0x613af5].
struct Clock;   // unk/process.h
Clock* sub_0841c50(Unk_NdMessageManager* self, const Unk_NdMessageDef* def);   // 0x841c50 clock of a definition
bool   sub_08436f0(Unk_NdMessageManager* self, Unk_NdMessage* pMsg);          // 0x8436f0 may show; display values
void*  sub_0843ae0(Unk_NdMessageManager* self, const Unk_NdMessageDef* def);   // 0x843ae0 engine joypad of a definition
bool   sub_0843b10(Unk_NdMessageManager* self, const Unk_NdMessageDef* def);   // 0x843b10 +0x04 is 0 or 0xf114b39d
// ---- end render-61 ----

// ---- render-74: callers in hud.cpp 0x60fd30 ----
int32_t sub_0844610(const Unk_NdMessageManager* self);   // 0x844610 slots in use (same as the definition)
// relro pointer to the per-screen message managers, 0x1d0 bytes apart [V 0x60fe2c..0x60fe3b].
extern uint8_t* const g_1512d60;
// ---- end render-74 ----

// ---- play-8 (player-inventory.cpp, TU 464) ----
// Callee of player-inventory.cpp (defined in nd-message-manager.cpp).
uint32_t sub_0842aa0(const Unk_NdMessageManager* self);   // 0x842aa0
// ---- end play-8 ----

#endif // UNK_ND_MESSAGE_MANAGER_H
