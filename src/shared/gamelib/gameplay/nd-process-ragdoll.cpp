// shared/src/gamelib/gameplay/nd-process-ragdoll.cpp (TU 793, 0x7b79b0..0x7b7f25, 11 functions).
// Reconstruction by recon-obj-c (Phase 3d).  Path from the assert strings.
//
// NdProcessRagdoll: abstract Character subclass (type record g_1645128, parent
// "Character", factory returns NULL) that owns a joint pose mask for a ragdoll layer and
// can play a one-shot animation on layer 0x711d8d5b before going limp.  Its vtable
// 0x14dce08 overrides only the destructors, vf_10 (relocate) and vf_60 (init).
//
// Name with image evidence: CreateRagdollPoseNode (assert function string, DB).  The
// constructor shared with Character (0x7be6f0) is Character::Character, see game-object.h.
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/assert.h"
#include "unk/game-object.h"

// 0x9f5120 (tu_1111), as declared in unk/anim-layer.h.
class AnimLayer;
void sub_09f5120(AnimLayer* pLayer, float target, float time, uint8_t mode);

void operator delete(void* p) noexcept;

#define ND_PROCESS_RAGDOLL_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/nd-process-ragdoll.cpp"

// ---------------------------------------------------------------------------
// External functions (signatures from the call sites; roles [I]).
// ---------------------------------------------------------------------------
void* sub_07dcc00(Process* p);                    // anim control (gamelib-script.h)
void* sub_07dea90(Process* p);
void* sub_09f88d0(void* pAnimControl);
void* GetSkeleton(void* pAnimControl);            // 0x9f8870 [DB name]
U32   sub_09bb180(void* p, U32 group);            // number of bits (joints) in a group [I]
void* sub_0c810b0(size_t size, uint32_t align);   // ndlib-util.h
void* sub_09fa290(void* pAnimControl, StringId32 layer, U32 a, U32 b, void* p);
void* sub_09f9460(void* pAnimControl, StringId32 layer, U32 a, U32 b);
void* sub_09fab70(void* pAnimControl, StringId32 layer);
void* sub_09f9d20(void* pAnimControl, StringId32 layer);
void  sub_09c6e90(AnimLayer* pLayer, float time, uint8_t mode);   // unk/anim-layer.h
void* sub_09b5ef0(void* pLayer);
void  sub_09e0380(void* pInst, U32 b);
void  sub_07bfbe0(float t, Character* self, bool b, U32 a2);   // character.cpp: go ragdoll
extern U8 g_1525c90[];
extern Unk_TypeRecord g_1645128;     // "NdProcessRagdoll"
extern U8 g_1520448[];

// Play parameters of sub_09e1050 (as in ss-animate-simple.cpp; 0x90 bytes). [V offsets]
struct Unk_SimplePlayParams
{
    U8         field_00;      // +0x00 2
    U8         pad_01[3];
    float      m_startPhase;  // +0x04
    float      m_fadeIn;      // +0x08
    float      m_speed;       // +0x0c
    float      field_10;      // +0x10
    U8         m_loopForced;  // +0x14
    U8         field_15;      // +0x15
    U8         field_16;
    U8         m_loop;        // +0x17
    U8         m_userApRef;   // +0x18
    U8         field_19;      // +0x19
    U8         field_1a;      // +0x1a
    U8         pad_1b[5];
    BoundFrame m_apRef;       // +0x20
    I32        m_startMode;   // +0x80
    float      field_84;      // +0x84 0.3
    U8         field_88;      // +0x88 2
    U8         field_89;
    U8         pad_8a[6];
};
bool sub_09e1050(void* pLayer, StringId32 animId, const Unk_SimplePlayParams* pParams);

// ===========================================================================

// @func 0x007b79b0 sym=_ZL28NdProcessRagdoll_TypeFactoryPvS_
// Name: DB 'NdProcessRagdoll::$TypeFactory' [string-evidence].  Abstract: returns NULL.
__attribute__((used)) static void* NdProcessRagdoll_TypeFactory(void* a, void* b)
{
    (void)a;
    (void)b;
    return NULL;
}

// @func 0x007b79c0
I32 NdProcessRagdoll::vf_60(Unk_ProcessSpawnInfo* pInfo)
{
    field_608 = 0;
    return Character::vf_60(pInfo);
}

// @func 0x007b79d0
void NdProcessRagdoll::vf_10(I64 delta, uintptr_t lo, uintptr_t hi)
{
    Character::vf_10(delta, lo, hi);
#define RELOC(p)                                                          \
    do {                                                                  \
        uintptr_t v_ = (uintptr_t)(p);                                    \
        if (v_ < hi && v_ >= lo && v_)                                    \
            *(uintptr_t*)&(p) = v_ + delta;                               \
    } while (0)
    RELOC(field_5e8);
    RELOC(field_5f0);
    RELOC(field_5f8);
#undef RELOC
}

// @func 0x007b7a60
// INFERRED: build the pose mask (16 bytes per joint group): a copy of pInit, or every
// group's joint bits set from the skeleton (sub_09bb180); groups past the animated ones
// are cleared.  Then add the ragdoll layer 0xb65365ad over the mask and fade it in.
void sub_07b7a60(NdProcessRagdoll* self, const void* pInit)
{
    void* ac = sub_07dcc00(self);
    U8* info = (U8*)sub_09f88d0(ac);
    self->field_600 = *(U32*)((U8*)GetSkeleton(ac) + 4);
    self->field_5f0 = *(void**)(info + 8);
    U8* desc = *(U8**)info;
    U64 numGroups = desc[0x18];
    U16 w = *(U16*)(desc + 0x16);
    U32 numAnimated = (U8)w;
    U64 bytes = numGroups << 4;
    U64* mask = (U64*)sub_0c810b0(bytes, 0x10);
    if (pInit) {
        memcpy(mask, pInit, bytes);
    } else {
        memset(mask, 0, bytes);
        for (U64 g = 0; (U32)g != numAnimated && numAnimated; g++) {
            U8* anim = (U8*)sub_07dea90(self);
            U32 n = sub_09bb180(*(void**)(anim + 0x20), (U32)g);
            for (U32 bit = 0; bit != n; bit++)
                mask[g * 2 + (bit >> 6)] |= 0x8000000000000000ull >> (bit & 63);
        }
    }
    self->field_5f8 = NULL;
    if (numAnimated < (U32)numGroups)
        memset(mask + (U64)(U8)w * 2, 0, ((U64)((U32)numGroups - 1 - (U8)w) << 4 & 0xffffffff0ull) + 0x10);
    self->field_5e8 = mask;
    void* layer = sub_09fa290(ac, 0xb65365ad, 1, 0x1f5, &self->field_5e8);
    if (layer)
        sub_09f5120((AnimLayer*)layer, 1.0f, 0.0f, true);
}

// @func 0x007b7c20
// Name: DB 'CreateRagdollPoseNode' [string-evidence: assert function name].
void CreateRagdollPoseNode(Character* self)
{
    if (g_1525c90[1])
        return;
    void* ac = sub_07dcc00(self);
    void* pRagdollLayer = sub_09fa290(ac, 0x4f0cff90, 1, 0x1f6, (U8*)self->field_210 + 0x98);
    RECON_ASSERT(pRagdollLayer, "pRagdollLayer", ND_PROCESS_RAGDOLL_FILE, "CreateRagdollPoseNode", 0x53);
    sub_09f5120((AnimLayer*)pRagdollLayer, 1.0f, 0.0f, true);
}

// @func 0x007b7cd0
// INFERRED: play animation `anim` on layer 0x711d8d5b (fade 0.3, no apRef) and pass b to
// the new instance; remembers b at +0x608.  False when nothing was started.
bool sub_07b7cd0(NdProcessRagdoll* self, StringId32 anim, bool b)
{
    if (anim == 0)
        return false;
    void* layer = sub_09f9460(sub_07dcc00(self), 0x711d8d5b, 1, 0x1f7);
    if (layer == NULL)
        return false;
    Unk_SimplePlayParams params;
    params.field_00 = 2;
    params.m_startPhase = 0.0f;
    params.m_fadeIn = 0.0f;
    params.m_speed = 1.0f;
    params.field_10 = 1.0f;
    params.field_1a = 0;
    *(U16*)&params.m_userApRef = 0;
    *(U32*)&params.m_loopForced = 0;
    params.m_startMode = 0;
    params.field_84 = 0.3f;
    *(U16*)&params.field_88 = 2;
    if (!sub_09e1050(layer, anim, &params))
        return false;
    sub_09f5120((AnimLayer*)layer, 1.0f, 0.0f, true);
    void* inst = sub_09b5ef0(layer);
    if (inst) {
        sub_09e0380(inst, b);
        self->field_608 = b;
    }
    return true;
}

// @func 0x007b7de0
// INFERRED: layer 0x711d8d5b exists.
bool sub_07b7de0(NdProcessRagdoll* self)
{
    void* ac = sub_07dcc00(self);
    if (ac == NULL)
        return false;
    return sub_09fab70(ac, 0x711d8d5b) != NULL;
}

// @func 0x007b7e10
// INFERRED: fade layer 0x711d8d5b out over 0.2 s and go ragdoll (blend 0.2).
void sub_07b7e10(NdProcessRagdoll* self)
{
    void* ac = sub_07dcc00(self);
    if (ac == NULL)
        return;
    void* layer = sub_09f9d20(ac, 0x711d8d5b);
    if (layer == NULL)
        return;
    sub_09c6e90((AnimLayer*)layer, 0.2f, 1);
    self->field_608 = 0;
    sub_07bfbe0(0.2f, self, true, 0);
}

// @func 0x007b7e80
NdProcessRagdoll::~NdProcessRagdoll()
{
}
// @func 0x007b7e90 sym=_ZN16NdProcessRagdollD0Ev
// (deleting destructor: operator delete)

// @func 0x007b7eb0 sym=_GLOBAL__sub_I_nd_process_ragdoll.cpp
// Static initialiser: type "NdProcessRagdoll" (parent "Character", 0x10000).
static void RegisterTypes()
{
    static const char kName[] = "NdProcessRagdoll";
    const StringId32 id = StringToStringId(kName, true);
    sub_0beb8e0(&g_1645128, (void*)kName, id, NdProcessRagdoll_TypeFactory, 0x10000,
                StringToStringId("Character", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_1645128, g_1520448);
}
static struct Unk_Init793 { Unk_Init793() { RegisterTypes(); } } s_init793;
