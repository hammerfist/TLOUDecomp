// nd-vox-controller-base.cpp
//
// TU 731 (0x735ea0..0x7362e1, 48 functions).  Reconstruction by claude-opus.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/audio/nd-vox-controller-base.cpp
//
// Two things live here:
//   * VoxCallbackContext [N: "... while allocating a VoxCallbackContext!"]: a 0x40-byte
//     record allocated from the kAllocVoxRequest context (Alloc [N]) and chained through
//     +0x38; each one holds a callback, called by sub_0735fb0 when the request ends, and a
//     ConversationHandle.
//   * the base class of the vox (voice-over) controllers, vtable 0x14d8840: 42 slots,
//     all empty defaults here.  Its class name is not in the image (placeholder).
#include <stddef.h>
#include <stdint.h>

#include "unk/process.h"   // U8..U64
#include "unk/startup.h"   // Unk_AllocContext
#include "unk/assert.h"    // RECON_ASSERTF
#include <string.h>

void* sub_0c81190(size_t size, const Unk_AllocContext* context);   // operator new (size, context)
inline void* operator new(size_t, void* p) noexcept { return p; }

// gamelib/audio/conversation.cpp (TU 723).  16 bytes; zeroed when constructed.
class ConversationHandle
{
public:
    ConversationHandle() : field_00(0), field_08(0) {}
    ~ConversationHandle();   // 0x6fcbc0 [N]

    U64 field_00;   // +0x00 [V]
    U32 field_08;   // +0x08 [V]
};

extern uint8_t g_1622008[];   // +0x38: value stamped into each new context (UNRESOLVED role)

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/audio/nd-vox-controller-base.cpp";

class VoxCallbackContext;
typedef void (*Unk_VoxCallbackFn)(U32 a, bool b, VoxCallbackContext* pContext);

class VoxCallbackContext
{
public:
    // Q14: the zero stores are written as the two memsets the original compiler formed from
    // them (+0x00..+0x1b and +0x30..+0x3f, after m_conv); the build's -ffreestanding stops
    // clang from forming them itself.
    VoxCallbackContext()
    {
        memset(&field_00, 0, offsetof(VoxCallbackContext, pad_1c));   // field_00..field_18
        memset(&field_30, 0, 0x10);                                  // field_30, m_pNext
    }
    ~VoxCallbackContext()
    {
        field_00 = 0;
        m_fn = NULL;
        field_30 = 0;
        m_pNext = NULL;
    }

    static VoxCallbackContext* Alloc();
    void FireAndDestroyChain(U32 a, bool b);

    U64                 field_00;   // +0x00 [V] stamped from g_1622008+0x38 by Alloc
    Unk_VoxCallbackFn   m_fn;       // +0x08 [V]
    U64                 field_10;   // +0x10
    U32                 field_18;   // +0x18
    U32                 pad_1c;
    ConversationHandle  m_conv;     // +0x20 [V]
    U64                 field_30;   // +0x30
    VoxCallbackContext* m_pNext;    // +0x38 [V]
};

// Returned in rax:rdx by two slots (UNRESOLVED type).
struct Unk_VoxPair
{
    U64 a;
    U64 b;
};

// Base of the vox controllers (vtable 0x14d8840).  Slot signatures are placeholders:
// the defaults take no arguments they use, and no overrides were examined.
class Unk_VoxControllerBase
{
public:
    Unk_VoxControllerBase();
    virtual ~Unk_VoxControllerBase();   // +0x00 / +0x08
    virtual void        vf_10();   // +0x10
    virtual U32         vf_18();   // +0x18
    virtual void        vf_20();   // +0x20
    virtual void        vf_28();   // +0x28
    virtual void        vf_30();   // +0x30
    virtual Unk_VoxPair vf_38();   // +0x38
    virtual void        vf_40();   // +0x40
    virtual void        vf_48();   // +0x48
    virtual U32         vf_50();   // +0x50
    virtual void        vf_58();   // +0x58
    virtual U32         vf_60();   // +0x60
    virtual void        vf_68();   // +0x68
    virtual void        vf_70();   // +0x70
    virtual void        vf_78();   // +0x78
    virtual U32         vf_80();   // +0x80
    virtual U32         vf_88();   // +0x88
    virtual I32         vf_90();   // +0x90
    virtual I32         vf_98();   // +0x98
    virtual U32         vf_a0();   // +0xa0
    virtual Unk_VoxPair vf_a8();   // +0xa8
    virtual void        vf_b0();   // +0xb0
    virtual void        vf_b8();   // +0xb8
    virtual void        vf_c0();   // +0xc0
    virtual void        vf_c8();   // +0xc8
    virtual void        vf_d0();   // +0xd0
    virtual U32         vf_d8();   // +0xd8
    virtual U32         vf_e0();   // +0xe0
    virtual U32         vf_e8();   // +0xe8
    virtual U32         vf_f0();   // +0xf0
    virtual void        vf_f8();   // +0xf8
    virtual U32         vf_100();   // +0x100
    virtual U32         vf_108();   // +0x108
    virtual void        vf_110();   // +0x110
    virtual U32         vf_118();   // +0x118
    virtual U32         vf_120();   // +0x120
    virtual U32         vf_128();   // +0x128
    virtual float       vf_130();   // +0x130
    virtual void        vf_138();   // +0x138
    virtual U32         vf_140();   // +0x140
    virtual void        vf_148();   // +0x148
};

// @func 0x00735ea0
// Out-of-line copy of the constructor (no callers found).
void sub_0735ea0(VoxCallbackContext* p)
{
    new (p) VoxCallbackContext;
}

// @func 0x00735ed0
// Out-of-line copy of the destructor (no callers found).
void sub_0735ed0(VoxCallbackContext* p)
{
    p->~VoxCallbackContext();
}

// @func 0x00735ef0
VoxCallbackContext* VoxCallbackContext::Alloc()
{
    Unk_AllocContext ctx;
    ctx.field_00 = 0x41;   // kAllocVoxRequest [N]
    VoxCallbackContext* pContext = new (sub_0c81190(sizeof(VoxCallbackContext), &ctx)) VoxCallbackContext;
    RECON_ASSERTF(pContext, "pContext", s_file, "Alloc", 0x3a,
                  "Out of memory in kAllocVoxRequest while allocating a VoxCallbackContext!");
    // The stamp is stored only for a non-NULL context: the assert path skips it (0x735f47).
    if (pContext)
        pContext->field_00 = *(const U64*)(g_1622008 + 0x38);
    return pContext;
}

// @func 0x00735fb0
// INFERRED: call every context's callback and destroy the chain (memory belongs to the
// kAllocVoxRequest context; it is not freed here).
void VoxCallbackContext::FireAndDestroyChain(U32 a, bool b)
{
    VoxCallbackContext* p = this;
    do {
        if (p->m_fn)
            p->m_fn(a, b, p);
        VoxCallbackContext* pNext = p->m_pNext;
        p->~VoxCallbackContext();
        p = pNext;
    } while (p);
}

// @func 0x00736010
// Second out-of-line copy of the destructor (no callers found).
void sub_0736010(VoxCallbackContext* p)
{
    p->~VoxCallbackContext();
}

// @func 0x00736030
// Not in the vtable; no callers found.
void sub_0736030()
{
}

// @func 0x00736040 sym=_ZN21Unk_VoxControllerBaseC2Ev
// INFERRED constructor (vptr only; caller sub_0026640).
Unk_VoxControllerBase::Unk_VoxControllerBase()
{
}

// @func 0x00736050
void Unk_VoxControllerBase::vf_10()
{
}

// @func 0x00736070 sym=_ZN21Unk_VoxControllerBaseD0Ev

// @func 0x00736060 sym=_ZN21Unk_VoxControllerBaseD1Ev
Unk_VoxControllerBase::~Unk_VoxControllerBase()
{
}

// @func 0x00736080
U32 Unk_VoxControllerBase::vf_18()
{
    return 0;
}

// @func 0x00736090
void Unk_VoxControllerBase::vf_20()
{
}

// @func 0x007360a0
void Unk_VoxControllerBase::vf_28()
{
}

// @func 0x007360b0
void Unk_VoxControllerBase::vf_30()
{
}

// @func 0x007360c0
Unk_VoxPair Unk_VoxControllerBase::vf_38()
{
    Unk_VoxPair r = { 0, 0 };
    return r;
}

// @func 0x007360d0
void Unk_VoxControllerBase::vf_40()
{
}

// @func 0x007360e0
void Unk_VoxControllerBase::vf_48()
{
}

// @func 0x007360f0
U32 Unk_VoxControllerBase::vf_50()
{
    return 0;
}

// @func 0x00736100
void Unk_VoxControllerBase::vf_58()
{
}

// @func 0x00736110
U32 Unk_VoxControllerBase::vf_60()
{
    return 0;
}

// @func 0x00736120
U32 Unk_VoxControllerBase::vf_80()
{
    return 0;
}

// @func 0x00736130
U32 Unk_VoxControllerBase::vf_88()
{
    return 0;
}

// @func 0x00736140
I32 Unk_VoxControllerBase::vf_90()
{
    return -1;
}

// @func 0x00736150
I32 Unk_VoxControllerBase::vf_98()
{
    return -1;
}

// @func 0x00736160
U32 Unk_VoxControllerBase::vf_a0()
{
    return 0;
}

// @func 0x00736170
Unk_VoxPair Unk_VoxControllerBase::vf_a8()
{
    Unk_VoxPair r = { 0xffffffffu, 0 };
    return r;
}

// @func 0x00736180
void Unk_VoxControllerBase::vf_b0()
{
}

// @func 0x00736190
void Unk_VoxControllerBase::vf_b8()
{
}

// @func 0x007361a0
void Unk_VoxControllerBase::vf_c0()
{
}

// @func 0x007361b0
void Unk_VoxControllerBase::vf_c8()
{
}

// @func 0x007361c0
void Unk_VoxControllerBase::vf_d0()
{
}

// @func 0x007361d0
U32 Unk_VoxControllerBase::vf_d8()
{
    return 0;
}

// @func 0x007361e0
U32 Unk_VoxControllerBase::vf_e0()
{
    return 0;
}

// @func 0x007361f0
U32 Unk_VoxControllerBase::vf_e8()
{
    return 0;
}

// @func 0x00736200
U32 Unk_VoxControllerBase::vf_f0()
{
    return 0;
}

// @func 0x00736210
void Unk_VoxControllerBase::vf_f8()
{
}

// @func 0x00736220
U32 Unk_VoxControllerBase::vf_100()
{
    return 0;
}

// @func 0x00736230
U32 Unk_VoxControllerBase::vf_108()
{
    return 0;
}

// @func 0x00736240
void Unk_VoxControllerBase::vf_110()
{
}

// @func 0x00736250
U32 Unk_VoxControllerBase::vf_118()
{
    return 0;
}

// @func 0x00736260
U32 Unk_VoxControllerBase::vf_120()
{
    return 0;
}

// @func 0x00736270
U32 Unk_VoxControllerBase::vf_128()
{
    return 0;
}

// @func 0x00736280
U32 Unk_VoxControllerBase::vf_140()
{
    return 0;
}

// @func 0x00736290
void Unk_VoxControllerBase::vf_148()
{
}

// @func 0x007362a0
float Unk_VoxControllerBase::vf_130()
{
    return 0.0f;
}

// @func 0x007362b0
void Unk_VoxControllerBase::vf_138()
{
}

// @func 0x007362c0
void Unk_VoxControllerBase::vf_68()
{
}

// @func 0x007362d0
void Unk_VoxControllerBase::vf_70()
{
}

// @func 0x007362e0
void Unk_VoxControllerBase::vf_78()
{
}
