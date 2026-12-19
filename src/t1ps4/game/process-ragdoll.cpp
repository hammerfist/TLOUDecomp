// ProcessRagdoll (TU 53). Lifecycle, wake and physics callbacks.
// Offset views and event semantics inferred from the PS4 game call sites.
#include "unk/assert.h"
#include "unk/ndphys.h"
#include "unk/ndlib-util.h"
#include "unk/game-object.h"
#include "unk/process.h"
#include "unk/nd-interactable.h"
#include "unk/render.h"

#include "unk/game-ai.h"
#include "unk/anim-layer.h"
#include "unk/gamelib-script.h"
#include "unk/game-net.h"

#define RAG_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/process-ragdoll.cpp"
void* operator new(size_t);
void operator delete(void*) noexcept;
inline void* operator new(size_t, void* p) noexcept { return p; }

template<class T> static inline T& Field53(void* p, ptrdiff_t offset)
{
    return *(T*)((U8*)p + offset);
}
template<class T> static inline const T& Field53(const void* p, ptrdiff_t offset)
{
    return *(const T*)((const U8*)p + offset);
}
template<class T> static inline T Slot53(void* p, U32 offset)
{
    return Field53<T>(Field53<void*>(p, 0), offset);
}

class ProcessRagdoll : public NdProcessRagdoll
{
public:
    class Active;
    virtual ~ProcessRagdoll();
    virtual void vf_58();
    virtual void vf_10(I64 delta, uintptr_t lo, uintptr_t hi);
    virtual I32 vf_60(Unk_ProcessSpawnInfo*);
    virtual void vf_78(Unk_Event*);
    virtual void vf_158();
    virtual U32 vf_280();
    virtual void vf_350();
    virtual void vf_378(U64);
    virtual void vf_470(U64);
    virtual U32 vf_4e8();
    virtual U32 vf_8c8(U64);
    virtual U64 vf_660(U64);
    virtual U32 vf_80();
    virtual U64 vf_1e8();
    virtual U32 vf_260();
    virtual bool vf_498();
    virtual void vf_650();
    virtual bool vf_6d0();
    virtual U64 vf_780();
    virtual U64 vf_788();
    virtual U32 vf_928();
    virtual U32 vf_930();
    U32 vf_5d8(U64) override;
    U32 vf_5e0(U64,U64) override;
    U8 pad_609[0x6f];
    Unk_NpcInteractControl control;
    U8 pad_6f0[16];
    Unk_ProcessHandle children[32];
};
static_assert(sizeof(ProcessRagdoll) == 0x900, "factory size");
static_assert(sizeof(Unk_NpcInteractControl) == 0x78, "embedded control size");

Unk_TypeRecord g_1569448;
I32 g_156943c;

// @func 0x00044c40
void* ProcessRagdoll_Factory(void*, void* p)
{
    if (!p) p = operator new(sizeof(ProcessRagdoll));
    auto self = new (p) ProcessRagdoll;
    Field53<Unk_ProcessHandle>(self, 0x620) = {};
    Field53<U32>(self, 0x6f8) = 0;
    for (auto& h : self->children) h = {};
    return self;
}

// @func 0x00044f60
ProcessRagdoll* sub_0044f60(Process* p)
{
    return p && Unk_TypeRecordIsA(p->field_38, &g_1569448) ? (ProcessRagdoll*)p : nullptr;
}

// @func 0x00044fa0
const ProcessRagdoll* sub_0044fa0(const Process* p)
{
    return p && Unk_TypeRecordIsA(p->field_38, &g_1569448) ? (const ProcessRagdoll*)p : nullptr;
}

// @func 0x000473c0 sym=_ZN14ProcessRagdollD0Ev
// @func 0x00047290 sym=_ZN14ProcessRagdollD1Ev
ProcessRagdoll::~ProcessRagdoll()
{
    auto& h = Field53<Unk_ProcessHandle>(this, 0x620);
    if (h.m_pRec && h.m_id && h.m_pRec->m_pProcess && h.m_pRec->m_pProcess->field_8c == h.m_id)
        sub_0a7f5c0(h.m_pRec, h.m_id);
    for (auto& c : children)
        if (auto process = Unk_ProcessFromHandle(c)) sub_0a7f5b0(process);
    if (auto p = Field53<void*>(this, 0x640)) operator delete(p);
    --g_156943c;
}

// @func 0x00049500
U64 ProcessRagdoll::vf_660(U64)
{
    // Hidden vector return buffer in rdi, as for NpcStandIn.
    *(Unk_Vec4*)this = _mm_setzero_ps();
    return (U64)this;
}

// @func 0x00046ad0
void ProcessRagdoll::vf_10(I64 delta, uintptr_t lo, uintptr_t hi)
{
    auto fix = [&](U32 offset) {
        auto& address = Field53<uintptr_t>(this, offset);
        if (address && address >= lo && address < hi) address += delta;
    };
    fix(0x640);
    Slot53<void(*)(void*, I64, uintptr_t, uintptr_t)>(&control, 0x18)(&control, delta, lo, hi);
    uintptr_t& address = Field53<uintptr_t>(this, 0x648);
    if (address < hi && address >= lo && address) address += delta;
    NdProcessRagdoll::vf_10(delta, lo, hi);
}

// @func 0x00046b60
U32 ProcessRagdoll::vf_280() { return Field53<U8>(this, 0x650); }

// @func 0x00048a00
U32 ProcessRagdoll::vf_4e8() { return Field53<U32>(this, 0x614); }

// @func 0x000473e0
void ProcessRagdoll::vf_470(U64 out)
{
    Field53<U8>((void*)out, 0) = 0;
    const U64 defaults = 0x62dab96642c80000ull;
    __builtin_memcpy((U8*)out + 4, &defaults, sizeof(defaults));
}

void sub_0046bb0(ProcessRagdoll*);

// @func 0x000471a0
void ProcessRagdoll::vf_378(U64 data)
{
    auto info = Field53<void*>((void*)data, 0x28);
    if (info) {
        auto& h = Field53<Unk_ProcessHandle>(info, 0x438);
        if (auto source = Unk_ProcessFromHandle(h)) {
            auto a = (Unk_AttachSystem*)sub_07e05f0(this);
            auto b = (Unk_AttachSystem*)sub_07e3df0((NdGameObject*)source);
            if (a && b) {
                sub_0a05120(a, b);
                sub_0a051c0(a, (Unk_AnimData*)sub_07dea90(this));
                return;
            }
        }
    }
    sub_0046bb0(this);
}

bool sub_0c74440(const Unk_Vec4&, const Unk_Vec4&, const Unk_Vec4&);

// @func 0x00047a90
Unk_Vec4 sub_0047a90(Process* p)
{
    return *(const Unk_Vec4*)sub_0acf4e0(sub_07e0050(p));
}

// @func 0x00047ac0
bool sub_0047ac0(Process* p)
{
    auto sphere = sub_0047a90(p);
    return sub_0aaa8a0((Unk_RenderCamera*)sub_0aa82a0(0), (const Unk_Vec4f*)&sphere);
}

// @func 0x00047b00
bool sub_0047b00(ProcessRagdoll* self)
{
    if (!IsRagdollPhysicalized(self))
        Slot53<void(*)(ProcessRagdoll*, bool)>(self, 0x938)(self, true);
    FadeOutRagdollPower(.2f, self);
    return false;
}

// @func 0x00047b40
bool sub_0047b40(ProcessRagdoll* self)
{
    if (IsRagdollPhysicalized(self)) sub_07bff10(self);
    return true;
}

// @func 0x00048800
bool WalkWakeRagdollsOnLine(ProcessRagdoll* self, const Unk_Vec4* work)
{
    if (Field53<U32>(self, 0x30) == 0xf790f48c) {
        RECON_ASSERT(work, "pWork", RAG_FILE, "WalkWakeRagdollsOnLine", 0x580);
        if (!IsRagdollPhysicalized(self) && sub_0c74440(sub_0047a90(self), work[0], work[1]) && sub_0047ac0(self))
            self->vf_390(3);
    }
    return true;
}

// @func 0x00046300
// No caller in the image: every use is inlined (vf_8c8, vf_78, vf_60), the out-of-line copy is kept.
const void* GetCharacterCollisionT1(ProcessRagdoll* self)
{
    const void* pCharacterCollision = NULL;
    if (self->vf_260()) {
        auto id = sub_0be8610(self->vf_260(), "-collision-settings*", true);
        pCharacterCollision = LookupPointerOrDefault(id, nullptr);
    }
    if (pCharacterCollision == NULL) {
        pCharacterCollision = LookupPointer(0xa6ae26a2);
        RECON_ASSERT(pCharacterCollision != NULL, "pCharacterCollision != NULL", RAG_FILE, "GetCharacterCollisionT1", 0x5e6);
    }
    return pCharacterCollision;
}

// @func 0x000488e0
U32 ProcessRagdoll::vf_8c8(U64 entity)
{
    if (!entity) return 0;
    auto rag = sub_07c01e0(this);
    if (!rag) return 0;
    auto settings = GetCharacterCollisionT1(this);
    if (!settings) return 0;
    auto joint = sub_08d5b20(rag, GetBodyIndex(rag, (Unk_HkRigidBody*)entity));
    auto entries = Field53<const U8*>(settings, 8);
    for (U32 i = 0; i < Field53<U32>(settings, 0); ++i) {
        auto entry = entries + i * 0x40;
        if (Field53<U32>(entry, 0x34) == joint) return Field53<U32>(entry, 0x30);
    }
    return 0;
}

class Unk_BodyManager {
public:
    bool sub_00d9be0(Process*);
    bool TryToStoreBody(Process*);
    void sub_00d9ec0(Process*);
    void sub_00d9dd0(Process*);
};
extern Unk_BodyManager g_1575558;
void sub_01acf40(void*);
void sub_00cfe80(Unk_NpcManager*, U32, bool);

static bool Store53(ProcessRagdoll* self)
{
    auto data = Field53<void*>(self, 0x210);
    if (!data) return false;
    auto bodies = Field53<void**>(data, 0x78);
    if (!bodies || !Field53<U32>(data, 0x2c) || !*bodies || Field53<U32>(*bodies, 0x7c) != 3) return false;
    if (Field53<bool>(self, 0x609)) {
        g_1575558.sub_00d9be0(self);
    } else {
        g_1575558.TryToStoreBody(self);
        Field53<bool>(self, 0x609) = true;
    }
    return true;
}

// @func 0x00046a60
void sub_0046a60(ProcessRagdoll* self)
{
    if (!Store53(self)) Field53<bool>(self, 0x609) = true;
}

// @func 0x00046950
void ProcessRagdoll::vf_158()
{
    control.sub_02ccff0();
    Store53(this);
    if (auto component = Field53<void*>(this, 0x648)) sub_01acf40(component);
    if (auto spawner = (void*)vf_138()) Field53<U8>(spawner, 0x50) |= 4;
    {
        Unk_NpcManagerAccessB access;
        sub_00cfe80(access.m_pMgr, Field53<U32>(this, 0xa8), false);
    }
    Character::vf_158();
}

bool sub_07b7de0(NdProcessRagdoll*);
void sub_07b7e10(NdProcessRagdoll*);
bool sub_0048a10(const Unk_NetAttack*, ProcessRagdoll*);
bool sub_0048f00(const Unk_NetAttack*, ProcessRagdoll*, const void*);
void sub_0037250(Character*, Unk_NetAttack*, bool, bool);

// @func 0x000475b0
bool sub_00475b0(const Unk_NetAttack* info, ProcessRagdoll* self, const void* settings)
{
    U32 kind = Field53<U32>(info, 0xa4);   // Q14: kind 2 is tested first here; the compiler then emits the 0 test first, as the image does
    if (kind == 2)
        return sub_0048a10(info, self);
    if (kind == 0)
        return sub_0048f00(info, self, settings);
    return false;
}

// @func 0x00047400
void ProcessRagdoll::vf_78(Unk_Event* event)
{
    switch (Field53<U32>(event, 0)) {
    case 0x0539335e:
        if (Slot53<bool(*)(void*)>(g_156a488, 0x38)(g_156a488)) break;
        if (sub_07b7de0(this)) sub_07b7e10(this);
        Character::vf_78(event);
        if (vf_780()) {
            if (auto settings = GetCharacterCollisionT1(this)) sub_00475b0(sub_003dd90(event), this, settings);
        }
        if (auto info = sub_003dd90(event)) sub_0037250(this, info, false, true);
        return;
    case 0xb7b676e6:
        if (sub_07b7de0(this)) sub_07b7e10(this);
        break;
    case 0x97e9aa6a:
        sub_00a75b0(this);
        break;
    }
    Character::vf_78(event);
}

// @func 0x000475e0
void sub_00475e0(ProcessRagdoll* self, bool)
{
    if (auto handler = sub_0c86ae0()) {
        auto format = sub_0c86ad0();
        handler("false", RAG_FILE, "PhysicalizeRagdoll", "", 0x361,
                format ? format("ProcessRagdoll::PhysicalizeRagdoll is unsupported! (%s)", self->vf_30()) : "");
    }
    RECON_TRAP();
}

#include "unk/facts.h"
#include "unk/camera.h"
#include <stdio.h>
extern U8 g_1565d90[];
class Unk_SpeakerSelector;
void sub_001da70(void*, U32, Character*, bool, float, float) __asm__("_ZN17NpcAndNearestAllyC2EjP9Characterbff");
void sub_00173a0(void*, U32, Unk_SpeakerSelector*, const FactDictionary*, void*);
bool sub_07c0820(Character*);

// @func 0x00047660
void ProcessRagdoll::vf_350()
{
    Character::vf_350();
    auto origin = Field53<__m128>(g_172db10, 0);
    if (auto player = GetPlayer(0)) origin = Field53<BoundFrame>(player, 0xd0).GetLocatorWs().m_pos.m;
    auto delta = sub_0047a90(this).m - origin;
    float d2 = _mm_cvtss_f32(_mm_dp_ps(delta, delta, 0x71));
    Field53<float>(this, 0x638) = d2 >= 1.17549435e-38f ? __builtin_sqrtf(d2) : 0.f;
    if (sub_0649970() == 3 && g_1526220 > .9f && !Field53<bool>(this, 0x651) && !Field53<bool>(this, 0x652)) {
        Field53<bool>(this, 0x652) = true;
        auto src = (Process*)sub_07c99c0(g_1645d10, Field53<U32>(this, 0x3b8));
        Unk_BoxedValue fact = {U64(src && Unk_TypeRecordIsA(src->field_38, &g_15790d0)), 0, 1};
        FactEntry entries[16];
        FactDictionary facts = {entries, 16, 0};
        FactEntry key(0x9401b11a, fact);
        sub_0007480(&facts, &key);
        if (!Field53<bool>(this, 0x653)) {
            alignas(16) U8 selector[32];
            sub_001da70(selector, 0, nullptr, false, 10.f, 3.f);
            sub_00173a0(g_1565d90, 0x3aa82c5f, (Unk_SpeakerSelector*)selector, &facts, nullptr);
        }
    }
    char text[384];
    if (g_15761d0[0xf0]) {
        sprintf(text, "Priority %d", Field53<I32>(this, 0x634));
        sub_0047a90(this);
        if (IsRagdollPhysicalized(this)) sub_07c0820(this);
        sub_0047a90(this);
    }
    if (Field53<float>(sub_0acf4e0(sub_07e0050(this)), 0xc) > 2.5f) sub_0a7f5b0(this);
    if (g_15761d0[0x2e]) {
        snprintf(text, 256, "%s (ProcessRagdoll)", vf_30());
        Field53<BoundFrame>(this, 0xd0).GetLocatorWs();
    }
}

// @func 0x000494a0
U32 Character::vf_4d0() { return Field53<U32>(this, 0x574); }

// @func 0x000494b0
void Character::vf_4d8(U64 id) { Field53<U32>(this, 0x574) = U32(id); }

extern Unk_TypeRecord g_16456c0, g_156ab30;
class NdParticleTracker {
public:
    void sub_07c36a0(Process*);
};

static Process* Resolve53(void* obj, U32 offset)
{
    auto& h = Field53<Unk_ProcessHandle>(obj, offset);
    return Unk_ProcessFromHandle(h);
}

static void Adopt53(Process* p, Process* owner)
{
    Slot53<void(*)(Process*, Process*)>(p, 0xc8)(p, owner);
}

// @func 0x000460d0
void sub_00460d0(ProcessRagdoll* self, Process* source)
{
    if (!source) return;
    for (auto p = sub_0a7dd00(source); p;) {
        auto next = sub_0a7dd20(p);
        if (Unk_TypeRecordIsA(p->field_38, &g_16456c0)) {
            ((NdParticleTracker*)p)->sub_07c36a0(self);
            Adopt53(p, self);
        }
        p = next;
    }
    auto tree = Field53<Process*>(&g_1769bb0, 0x110);
    if (!tree) return;
    for (auto p = sub_0a7dd00(tree); p;) {
        auto next = sub_0a7dd20(p);
        if (Unk_TypeRecordIsA(p->field_38, &g_16456c0) && Resolve53(p, 0xd0) == source)
            ((NdParticleTracker*)p)->sub_07c36a0(self);
        p = next;
    }
}

#include "unk/level.h"
class Unk_PropControl {
public:
    Process* sub_07a9990(I32) const;
    void sub_07aa040(Process*);
};
struct Unk_NdGameObject;
void sub_0bee180(Unk_NdGameObject*);
void sub_01ac420(void*, ProcessRagdoll*, void*);
void sub_09f6870(void*, void*);
void sub_021a810(void*, Process*, Process*);
void sub_068d5e0(Process*, Process*);
I32 sub_0a35f40(U8*, I32);
void InheritCapsuleAmbientOccluderEnabledFrom(IDrawControl*, const IDrawControl*);
void sub_07b7a60(NdProcessRagdoll*, const void*);

static void Attach53(ProcessRagdoll* self, Character* source, Character* npc)
{
    if (auto props = Field53<Unk_PropControl*>(npc, 0xf28)) {
        U32 count = 0;
        for (I32 i = Field53<I32>(props, 0x38) - 1; i >= 0; --i) {
            auto child = (NdAttachableObject*)props->sub_07a9990(i);
            if (!child) continue;
            props->sub_07aa040(child);
            child->sub_07d47f0(self, Field53<U8>(child, 0x544));
            auto& handle = self->children[count++];
            handle.m_pRec = Field53<Unk_ProcessHandleRec*>(child, 0x78);
            handle.m_id = child->field_8c;
            if (count == 32) break;
        }
    }
    auto spawner = (void*)source->vf_138();
    if (spawner && Resolve53(spawner, 0x30) == source) {
        auto& handle = Field53<Unk_ProcessHandle>(spawner, 0x30);
        handle.m_pRec = Field53<Unk_ProcessHandleRec*>(self, 0x78);
        handle.m_id = self->field_8c;
    }
    {
        Unk_NpcManagerAccess access;
        I32 count = Field53<I32>(access.m_pMgr, 0);
        for (I32 i = 0; i < count; ++i) {
            auto p = sub_00c9250(access.m_pMgr, i);
            auto settings = p ? Field53<void*>(p, 0xf40) : nullptr;
            if (settings) sub_021a810(settings, source, self);
        }
    }
    if (Field53<U64>(source, 0xcd0) & (1ull << 52)) {
        Field53<bool>(self, 0x6f0) = true;
        sub_00a75b0(self);
    }
    U32 id = source->vf_4d0();
    if (id != ~0u) {
        self->vf_4d8(id);
        sub_0a35f40(g_172e520, self->vf_4d0());
    }
    if (Field53<U32>(source, 0x190)) {
        self->vf_3c0(Field53<U32>(source, 0x190), Field53<U32>(source, 0x194));
        self->vf_3c8((U64)source);
    }
    self->control.sub_02ccf30(self, source);
    sub_068d5e0(source, self);
}

static void Probe53(ProcessRagdoll* self)
{
    auto loc = Field53<BoundFrame>(self, 0xd0).GetLocatorWs();
    Unk_Vec4 start, direction;
    start.m = loc.m_pos.m + _mm_set_ps(2, 0, 2, 0);
    direction.m = _mm_set_ps(-5, 0, -5, 0);
    Unk_ProbeResult result = {};
    result.m_t = -1;
    sub_0923d00("", 0, "");
    alignas(16) U8 filter[0x30] = {};
    Field53<U32>(filter, 0) = 0x1000fa;
    Field53<void*>(filter, 0x10) = Field53<void*>(self, 0x78);
    Field53<U32>(filter, 0x18) = self->field_8c;
    if (_SimpleProbe(&start, &direction, &result, filter, .25f, false, 0, 0.f) >= 0)
        self->vf_1a8((U64)result.m_hBody.m_pBody);
}

static void TransferTarget53(Unk_Targetable* dst, Character* source, ProcessRagdoll* self)
{
    auto src = (Unk_Targetable*)sub_07e27b0(source);
    for (U32 i = 0; i < 15; ++i)
        __builtin_memcpy(dst->m_spots + i, src->m_spots + i, 0x22);
    __builtin_memcpy((U8*)dst + 0x2d0, (U8*)src + 0x2d0, 0x18);
    __builtin_memcpy((U8*)dst + 0x2f0, (U8*)src + 0x2f0, 0x29);
    dst->m_hOwner.m_pRec = Field53<Unk_ProcessHandleRec*>(self, 0x78);
    dst->m_hOwner.m_id = self->field_8c;
}

// @func 0x00044fe0
I32 ProcessRagdoll::vf_60(Unk_ProcessSpawnInfo* spawn)
{
    ++g_156943c;
    Field53<bool>(this, 0x609) = false;
    Field53<void*>(this, 0x640) = nullptr;
    auto data = Field53<U8*>(spawn, 0x28);
    alignas(16) U8 defaults[0x460] = {};
    Field53<__m128>(defaults, 0) = Field53<__m128>(defaults, 0x10) = _mm_set_ps(1,0,0,0);
    Field53<bool>(defaults, 0x434) = sub_0062a30();
    for (U32 i = 0; i < 32; ++i) Field53<Locator>(defaults, 0x20 + 32*i).m_rot.m = _mm_set_ps(1,0,0,0);
    Field53<I32>(defaults, 0x45c) = -1;
    if (!data) {
        data = defaults;
        auto spawner = Field53<EntitySpawner*>(spawn, 0x58);
        Field53<U32>(data, 0x424) = ((Unk_SpawnInfo_14ed1f0*)spawn)->sub_0a6ecc0(0);
        if (spawner) sub_07cdd90(sub_0795d20(spawner));
    }
    Field53<bool>(this, 0x652) = false;
    Field53<U32>(this, 0x60c) = Field53<U32>(data, 0x424);
    Field53<U32>(this, 0x610) = Field53<U32>(data, 0x428);
    Field53<U32>(this, 0x618) = 0;
    Field53<U32>(this, 0x6f8) = 0xc0000000;
    Field53<void*>(this, 0x648) = nullptr;
    Field53<float>(this, 0x638) = __FLT_MAX__;
    Field53<U32>(this, 0x634) = Field53<U32>(data, 0x45c);
    Field53<U8>(this, 0x609) = data[0x459];
    Field53<U8>(this, 0x630) = 0;
    Field53<U32>(this, 0x614) = Field53<U32>(data, 0x430);
    Field53<U8>(this, 0x6f0) = data[0x435];
    Field53<U32>(this, 0x6f4) = Field53<U32>(data, 0x42c);
    Field53<U8>(this, 0x650) = data[0x421];
    vf_3b8(data[0x434]);
    auto source = (Character*)Resolve53(data, 0x438);
    auto npc = (Character*)Resolve53(data, 0x438);
    sub_00460d0(this, source);
    if (source) {
        for (auto p = sub_0a7dd00(source); p;) {
            auto next = sub_0a7dd20(p);
            if (Unk_TypeRecordIsA(p->field_38, &g_156ab30)) Adopt53(p, this);
            p = next;
        }
        Field53<bool>(this, 0x653) = Unk_TypeRecordIsA(source->field_38, &g_15790d0);
        Field53<U32>(this, 0x3b8) = 0;
        auto& info = Field53<U8*>(source, 0xec8);
        RECON_ASSERT(info, "m_pSpawnInfo", ".\\game/ai/agent/npc.h", "GetSpawnInfo", 0x301);
        Field53<void*>(spawn, 0x88) = info + 0x98;
        Field53<U32>(this, 0x614) = source->vf_4e8();
        Field53<U32>(this, 0x618) = source->vf_2c0(nullptr);
        Field53<U32>(this, 0x6f4) = Field53<U32>(source, 0x4384);
        auto component = operator new(0x640);
        sub_01ac420(component, this, (void*)source->vf_788());
        Field53<void*>(this, 0x648) = component;
        Field53<U32>(this, 0x3b8) = Field53<U32>(source, 0x3b8);
        U32 value = Field53<U32>(source, 0x4388);
        if (value != 0x70000000) Field53<U32>(this, 0x6f8) = value;
    } else {
        Field53<bool>(this, 0x653) = false;
        Field53<U32>(this, 0x3b8) = 0;
        Field53<U32>(this, 0x618) = NdGameObject::vf_2c0(nullptr);
    }
    if (!Field53<U32>(this, 0x618)) {
        sub_0a7f5b0(this);
        return 0xcf60000;
    }
    auto fail = [&](I32 code) {
        if (source) sub_0a7f5b0(source);
        sub_0a7f5b0(this);
        return code;
    };
    I32 result = NdProcessRagdoll::vf_60(spawn);
    if (result > 0) return fail(result);
    auto cache = sub_09f88d0(sub_07dcc00(this));
    auto object = Field53<void*>(this, 0x3e8);
    Slot53<void(*)(void*, I32)>(object, 0x50)(object, 0);
    auto target = new Unk_Targetable(this);
    sub_07e27a0(this, target);
    auto draw = (IDrawControl*)sub_07e0050(this);
    auto& previous = Field53<Unk_14e87b8*>(data, 0x448);
    const void* initial = nullptr;
    if (source) {
        vf_3b8(Field53<U8>(source, 0x178));
        sub_0a6ef30(this, source->vf_30());
        sub_0a802f0(this, Field53<U32>(source, 0xa8));
        vf_1b0((U64)source + 0xd0);
        InheritCapsuleAmbientOccluderEnabledFrom(draw, (IDrawControl*)sub_07e0050(source));
        TransferTarget53(target, source, this);
        if (previous) {
            auto saved = sub_0921b30(Field53<Unk_CompositeBodyData*>(source, 0x210));
            U16 n = Field53<U16>(Field53<void*>(cache, 0), 0xe);
            __builtin_memcpy(Field53<void*>(cache, 8), Field53<void*>(saved, 8), n * 48ull);
            initial = Field53<void*>(saved, 0);
        } else {
            sub_09f6870(sub_09f88d0(sub_07dcc00(source)), cache);
        }
        Attach53(this, source, npc);
    } else {
        Probe53(this);
    }
    sub_07e0830(this, 3);
    alignas(16) U8 params[0x80] = {};
    Field53<float>(params, 0x50) = 1.f;
    Field53<float>(params, 0x54) = -1.f;
    params[0x58] = params[0x59] = params[0x5b] = params[0x70] = 1;
    if (!previous) {
        Field53<U32>(params, 0x10) = 2;
        Field53<const void*>(params, 0x48) = GetCharacterCollisionT1(this);
    }
    vf_380((U64)params);
    auto composite = Field53<Unk_CompositeBodyData*>(this, 0x210);
    if (!composite) return fail(0xcf60005);
    if (previous) {
        Field53<U8>(composite, 0) |= 2;
        sub_091e3a0(composite, previous);
        auto jointed = Field53<Unk_14e87b8**>(composite, 0x78)[0];
        Field53<U16>(jointed->vf_28(), 0x26c) = 0x101;
    }
    sub_07b7a60(this, initial);
    CreateRagdollPoseNode(this);
    if (U32 id = Field53<U32>(data, 0x450)) {
        if (auto level = sub_079f680((Unk_LevelMgr*)g_1524a70.field_48, id)) sub_0a7f3f0(this, level);
    }
    auto& anim = Field53<U32>(data, 0x454);
    if (!anim) {
        anim = Slot53<U32(*)(void*, U32, U32*)>(spawn, 0x20)(spawn, 0x711d8d5b, &anim);
        bool no = false;
        data[0x458] = Slot53<bool(*)(void*, U32, bool*)>(spawn, 8)(spawn, 0xe130a0cf, &no);
    }
    sub_0ad0930(draw, 0x4000000);
    sub_0ad09c0(draw, 0x200);
    sub_0ad0930(draw, 0x48000);
    auto list = Field53<Unk_14e87b8**>(composite, 0x78);
    auto jointed = list && Field53<U32>(composite, 0x2c) ? list[0] : nullptr;
    auto rag = jointed->vf_28();
    if (!rag) return fail(0xcf60005);
    Field53<bool>(this, 0x651) = !source || (Field53<U64>(source, 0xcd0) & (1ull << 61));
    if (source && (sub_07b7cd0(this, anim, data[0x458]) || !previous)) {
        sub_091c500(composite, 2);
        sub_091dd60(composite, 9);
        for (U32 i = 0; i < Field53<U32>(composite, 0x10); ++i) {
            auto body = (RigidBody*)(Field53<U8*>(composite, 0x48) + i * 0x120);
            if (sub_0907650(body) == 0x19d64d2a || !(Field53<U8>(body, 0xad) & 0xe0))
                sub_0908d70(body, 0);
        }
    } else {
        sub_091c500(composite, 3);
        sub_0940f60(rag, false);
        sub_0942a60(rag, 0.f);
        sub_0943db0(rag, false);
        if (!previous) sub_08d2f20(jointed, (const Locator*)(data + 0x20), 32);
    }
    if (auto animData = sub_07dea90(this)) Field53<U8>(animData, 0) |= 4;
    if (source) sub_0a7f5b0(source);
    {
        Unk_NpcManagerAccessB access;
        sub_00cfe80(access.m_pMgr, Field53<U32>(this, 0xa8), true);
    }
    sub_0bee180((Unk_NdGameObject*)this);
    return result;
}

class ProcessRagdoll::Active : public Unk_ProcessStateObj
{
public:
    virtual ~Active();
    virtual void Enter();
    virtual void Exit();
    virtual void Update();
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* record, void*);
};
Unk_StateRecord g_15694f0;

// @func 0x00047b70
Unk_ProcessStateObj* ProcessRagdoll::Active::StateFactory(const Unk_StateRecord* record, void*)
{
    auto state = new Active;
    state->m_pRecord = record;
    return state;
}

// @func 0x00047ba0
void ProcessRagdoll::vf_58()
{
    sub_0a802a0(this, &g_15694f0);
}

// @func 0x00047bb0
Process* sub_0047bb0(void* data, U32 id)
{
    Locator loc;
    loc.m_pos.m = Field53<__m128>(data, 0x10);
    loc.m_rot.m = Field53<__m128>(data, 0);
    Unk_SpawnInfo_14ed1f0 info(0xf790f48c, Field53<Process*>(&g_1769bb0, 0xc8), &loc, data);
    Field53<U32>(&info, 0x64) = id;
    return sub_0a80bb0(&info, nullptr);
}

// @func 0x00049a60 sym=_ZN14ProcessRagdoll6ActiveD0Ev
// @func 0x00049a50 sym=_ZN14ProcessRagdoll6ActiveD1Ev
ProcessRagdoll::Active::~Active() {}

// @func 0x00049a80
void ProcessRagdoll::Active::Enter() { sub_07e9990(); }

// @func 0x00049a90
void ProcessRagdoll::Active::Exit() {}


class CoordinatorManager;
CoordinatorManager* sub_0201500();
void sub_01f7340(CoordinatorManager*, U32, const Unk_Vec4*) __asm__("_Z11sub_01f7340P20Unk_SearchCoordGroupjPK8Unk_Vec4");
Locator GetBodyLocator(void*, I32);

// @func 0x00049aa0
void ProcessRagdoll::Active::Update()
{
    auto self = (ProcessRagdoll*)m_pOwner;
    self->vf_7a0();
    // The height is taken as a splatted vector lane (vbroadcastss) [V 0x49ad0].
    if (_mm_cvtss_f32(UnkV_Splat1(sub_0047a90(self).m)) < -200.f) {
        Field53<bool>(self, 0x609) = true;
        g_1575558.sub_00d9dd0(self);
        sub_0a7f5a0(self);
    }
    if (auto anim = sub_07dcc00(self)) {
        auto layer = sub_09f9d20(anim, 0x711d8d5b);
        auto instance = layer ? sub_09b5ef0(layer) : nullptr;
        if (instance && sub_09e0140(instance) >= 1.f && !Field53<bool>(self, 0x630))
            sub_07b7e10(self);
    }
    if (auto component = Field53<void*>(self, 0x648)) ((Dismemberment*)component)->sub_01ac840();
    auto manager = sub_0201500();
    if (Slot53<bool(*)(CoordinatorManager*, U32)>(manager, 0x40)(manager, Field53<U32>(self, 0xa8))) {
        Locator loc = Field53<BoundFrame>(self, 0xd0).GetLocatorWs();   // Q14: named local, gives the original stack slots
        auto pos = loc.m_pos;
        if (sub_07c01e0(self) && sub_08d4bb0(sub_07c01e0(self), 0))
            pos = GetBodyLocator(sub_07c01e0(self), 0).m_pos;
        sub_01f7340(manager, Field53<U32>(self, 0xa8), &pos);
    }
    sub_07e99a0((U8*)this);
    self->control.vf_20(self);
}

I32 g_156942c, g_1569430, g_1569434, g_1569438, g_1569444;
extern void* vt_1478898[];
struct Register53 { void** table; U64 a, b; };
Register53 g_15694d8;

// @func 0x00049c10 sym=_GLOBAL__sub_I_process_ragdoll.cpp
static void RegisterTypes()
{
    g_156942c = 0;
    g_1569430 = 150;
    g_1569434 = g_1569438 = 300;
    g_1569444 = 0;
    static const char name[] = "ProcessRagdoll";
    auto id = StringToStringId(name, true);
    sub_0beb8e0(&g_1569448, (void*)name, id, ProcessRagdoll_Factory, 0x3e800,
                StringToStringId("NdProcessRagdoll", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_1569448, g_1520448);
    g_15694d8 = {vt_1478898 + 2, 0, 0};
    sub_001b9a0(&g_15694f0, name, "Active", ProcessRagdoll::Active::StateFactory, StringToStringId("Active", true), 6);
}
static struct Unk_Init53 { Unk_Init53() { RegisterTypes(); } } s_init53;

#include <math.h>

// @func 0x00046bb0
void sub_0046bb0(ProcessRagdoll* self)
{
    auto system = (Unk_AttachSystem*)sub_07e05f0(self);
    if (!system) return;
    sub_0a04e30(system, 27);
    Unk_AttachPointSpec root(0x19d64d2a, 0);
    sub_0a05200(system, &root);
    auto attach = [&](U32 joint, U32 point) {
        Unk_AttachPointSpec spec(point, sub_07e00e0(self, joint));
        sub_0a05200(system, &spec);
    };
    auto shifted = [&](U32 joint, U32 point) {
        Locator offset;
        offset.m_pos.m = _mm_set_ps(0, .07f, 0, 0);
        offset.m_rot.m = _mm_set_ps(1, 0, 0, 0);
        Unk_AttachPointSpec spec(point, sub_07e00e0(self, joint), offset);
        sub_0a05200(system, &spec);
    };
    shifted(0x12249e7c, 0x9c4fb3b0);
    shifted(0x1f67b8a5, 0xc41df4de);
    attach(0xb5afab6e, 0x4f62cd9d);
    attach(0xabe8fb6b, 0x5994133b);
    I32 index = sub_07e00e0(self, 0xaf29e6dc);
    float s = sinf(.91629785f), c = cosf(.91629785f);
    auto q = _mm_set_ps(c, 0, 0, s);
    auto sq = _mm_dp_ps(q, q, 0xff);
    auto inv = _mm_rsqrt_ps(sq);
    Locator offset;
    offset.m_pos.m = _mm_setzero_ps();
    offset.m_rot.m = q * (inv + inv * _mm_set1_ps(.5f) * (_mm_set1_ps(1) - inv * inv * sq));
    Unk_AttachPointSpec rotated(0x8e1d5eef, index, offset);
    sub_0a05200(system, &rotated);
    attach(0x5c11c590, 0x1ec37151);
    attach(0x756e4e81, 0x879756d8);
    attach(0x43cd3726, 0x3411880a);
    attach(0x56f87b24, 0xf23d57ff);
    attach(0x64819adf, 0xc7ccd918);
    attach(0x57f325c7, 0xf336091c);
    attach(0x658ac43c, 0xc6c787fb);
    attach(0x0d9c305d, 0x7141cb0e);
    attach(0x6051b77f, 0xc2c715dc);
    attach(0x9ac23022, 0xce0d66d3);
    attach(0xaf33bec5, 0xbed82340);
    attach(0xf273a70c, 0x56b68bd7);
    attach(0xc00a46f7, 0x63470530);
    attach(0x05fc3888, 0x61a48e01);
    attach(0xa7479ec2, 0xe446a2ce);
    attach(0x12249e7c, 0xb1cfbb99);
    attach(0x12249e7c, 0x9d7786d1);
    attach(0x1f67b8a5, 0xcc286738);
    attach(0xaf29e6dc, 0x00ad047a);
    attach(0xa26ac005, 0x5bd59e0a);
}


// @func 0x000493f0
I32 sub_00493f0(const void* a,const void* b)
{
    float delta=Field53<float>(a,4)-Field53<float>(b,4);
    return delta==0?0:delta>0?1:-1;
}
I32 sub_0047c40(char*,U32);
// Vtable at 0x1478898. The non-reporting callbacks are single ret instructions.

// @func 0x000499e0
void sub_00499e0() {}

// @func 0x000499f0
void sub_00499f0() {}

// @func 0x00049a00
void sub_0049a00() {}

// @func 0x00049a10
bool sub_0049a10() { return false; }

// @func 0x00049a20
I32 sub_0049a20(void*,char* text,U32 size) { return sub_0047c40(text,size); }

// @func 0x00049a30
void sub_0049a30() {}

// @func 0x00049a40
void sub_0049a40() {}


// @func 0x00046280
void sub_0046280(Process* owner,Process* source)
{
    if (!source) return;
    for (auto p=sub_0a7dd00(source);p;) {
        auto next=sub_0a7dd20(p);
        if (Unk_TypeRecordIsA(p->field_38,&g_156ab30)) Adopt53(p,owner);
        p=next;
    }
}

void sub_09f8ad0(void*,U32);
void sub_09f8d00(void*);
void sub_09f8e20(void*);

// @func 0x00046b70
U32 ProcessRagdoll::vf_5d8(U64 arg)
{
    auto anim=(void*)arg;
    sub_09f8ad0(anim,1);
    sub_09f8d00(anim);
    sub_09f8d00(anim);
    sub_09f8e20(anim);
    return 0;
}

// @func 0x00047c40
I32 sub_0047c40(char* text,U32 size)
{
    char* cur=text;
    char* end=text+size;
    Unk_NpcManagerAccess access;
    U32 npcs=0,count=Field53<U32>(access.m_pMgr,0);
    for (U32 i=0;i<count;++i) {
        auto p=(Character*)sub_00c9250(access.m_pMgr,i);
        if (p && sub_07dcc00(p)) npcs+=IsRagdollPhysicalized(p);
    }
    U32 total=npcs+g_156943c;
    cur+=snprintf(cur,size,"Num Npc Ragdolls:    %u\n",npcs);
    cur+=snprintf(cur,cur<end?end-cur:0,"Num ProcessRagdolls: %d\n",g_156943c);
    cur+=snprintf(cur,cur<end?end-cur:0,"TOTAL RAGDOLLS:      %u\n",total);
    return I32(cur-text);
}
struct Unk_RagChoice { Unk_ProcessHandle handle; float score; };

// Keeps the ragdoll with the highest +0x638 score.  Inlined into sub_0048320 and sub_00486a0;
// the second reaches it without repeating the type test [V 0x486ea].  INFERRED: shared helper.
static inline void ConsiderRagdoll(Process* p,Unk_RagChoice* choice)
{
    if (Field53<float>(p,0x638)>choice->score) {
        choice->score=Field53<float>(p,0x638);
        Unk_ProcessHandleRec* rec=p->m_pHandle;
        U32 id=p->field_8c;
        choice->handle.m_pRec=rec;
        choice->handle.m_id=id;
    }
}

// @func 0x00048320
bool sub_0048320(Process* p,void* data)
{
    if (Field53<U32>(p,0x30)==0xf790f48c)
        ConsiderRagdoll(p,(Unk_RagChoice*)data);
    return true;
}
U8 sub_0062b50(I32);

// @func 0x00048350
Process* sub_0048350(bool offscreenOnly)
{
    auto camera=(Unk_RenderCamera*)sub_0aa82a0(0);
    Unk_NpcManagerAccess access;
    U32 count=Field53<U32>(access.m_pMgr,0);
    Process* best=nullptr;
    float high=0;
    for (U32 i=0;i<count;++i) {
        auto p=(Character*)sub_00c9250(access.m_pMgr,i);
        if (!p || !sub_07dcc00(p) || !IsRagdollPhysicalized(p)) continue;
        if (g_1645f10.sub_07ce520(Field53<U8>(p,0x178),sub_0062b50(0))) continue;
        auto sphere=sub_0047a90(p);
        auto d=sphere.m-Field53<Unk_Vec4>(camera,0x230).m;
        bool visible=sub_0aaa8a0(camera,(const Unk_Vec4f*)&sphere);
        if (visible && offscreenOnly) continue;
        float dist2=d[2]*d[2]+(d[0]*d[0]+d[1]*d[1]);
        float score=visible?dist2:dist2*9.0f;
        if (score>=high) { high=score; best=p; }
    }
    return best;
}

// @func 0x000486a0
bool sub_00486a0(Process* p,void* data)
{
    if (Field53<U32>(p,0x30)==0xf790f48c) {
        auto sphere=sub_0047a90(p);
        if (!sub_0aaa8a0((Unk_RenderCamera*)sub_0aa82a0(0),(const Unk_Vec4f*)&sphere))
            ConsiderRagdoll(p,(Unk_RagChoice*)data);
    }
    return true;
}

// @func 0x00048740
bool sub_0048740(Process* p,void*)
{
    if (Field53<U32>(p,0x30)==0xf790f48c) sub_0046a60((ProcessRagdoll*)p);
    return true;
}

// @func 0x00048720
void sub_0048720()
{
    sub_0a7a750(&g_1769bb0,Field53<Process*>(&g_1769bb0,0xc8),sub_0048740,nullptr);
}

// @func 0x000487c0
void sub_00487c0(const Unk_Vec4& from,const Unk_Vec4& to)
{
    Unk_Vec4 line[]={from,to};
    sub_0a7a750(&g_1769bb0,Field53<Process*>(&g_1769bb0,0xc8),(Unk_ProcessWalkFn)WalkWakeRagdollsOnLine,line);
}
extern U32 g_15195d4,g_15195d8;
extern U8 g_15761d0[];
Unk_NpcManager* sub_00d5900();
U32 sub_00d2060(Unk_NpcManager*,Unk_ProcessHandle*);
const void* sub_00c6a30();
bool sub_0a73a90(const ProcessSnapshot*);
bool sub_0056a20(void*,U32);
void sub_0c84610(U32);
void sub_0c84640(const char*,...);
static bool remove53(bool offscreenOnly)
{
    Unk_RagChoice choice={};
    sub_0a7a750(&g_1769bb0,Field53<Process*>(&g_1769bb0,0xc8),
                offscreenOnly?sub_00486a0:sub_0048320,&choice);
    auto p=Unk_ProcessFromHandle(choice.handle);
    if (p) {
        Field53<bool>(p,0x609)=true;
        g_1575558.sub_00d9ec0(p);
    } else {
        p=sub_0048350(offscreenOnly);
        if (!p) return false;
        if (auto spawner=p->vf_138()) Field53<U8>((void*)spawner,0x50)|=4;
    }
    sub_0a7f5b0(p);
    return true;
}

// @func 0x00047da0
void sub_0047da0()
{
    auto camera=(Unk_RenderCamera*)sub_0aa82a0(0);
    Unk_ProcessHandle handles[8]={};
    U32 count=sub_00d2060(sub_00d5900(),handles),visible=0,npcs=0;
    for (U32 i=0;i<count;++i) {
        auto h=handles[i];
        Process* p=h.m_pRec && h.m_id?h.m_pRec->m_pProcess:nullptr;
        if (!p || p->field_8c!=h.m_id) continue;
        auto& snapshot=Field53<ProcessSnapshot*>(p,0x80);
        if (!snapshot || !sub_0a73a90(snapshot)) continue;
        U32 bit=Field53<U32>(sub_00c6a30(),0x14);
        if (!snapshot || !(Field53<U64*>(snapshot,8)[4+bit/64]&(U64(1)<<(bit%64)))) continue;
        if (!Field53<U8>(snapshot,0x128)) continue;
        if (!g_15dee08[0x32] && g_1645f10.sub_07ce520(Field53<U8>(snapshot,0x100),sub_0062b50(0))) continue;
        npcs+=(Field53<U8>(snapshot,0x129)>>5)&1;
        auto sphere=Field53<Unk_Vec4>(snapshot,0xd0);
        visible+=sub_0aaa8a0(camera,(const Unk_Vec4f*)&sphere);
    }
    U32 total=npcs+g_156943c;
    if (g_15761d0[0xe7]) {
        sub_0c84610(2); sub_0c84640("Num Visible Npcs:    %u\n",visible);
        sub_0c84610(2); sub_0c84640("Num Npc Ragdolls:    %u\n",npcs);
        sub_0c84610(2); sub_0c84640("Num ProcessRagdolls: %d\n",g_156943c);
        sub_0c84610(2); sub_0c84640("TOTAL RAGDOLLS:      %u\n",total);
        sub_0c84610(2); sub_0c84640("Soft Ragdoll Limit:  %u %s\n",g_15195d4,total>g_15195d4?"removing offscreen ragdolls":"");
        sub_0c84610(2); sub_0c84640("Hard Ragdoll Limit:  %u %s\n",g_15195d8,total>g_15195d8?"FORCING REMOVAL OF RAGDOLLS":"");
    }
    if (g_15195d4>g_15195d8-1) g_15195d4=g_15195d8-1;
    if (total<=g_15195d8 || sub_0056a20(g_156a488,2)) {
        if (total>g_15195d4) remove53(true);
    } else {
        while (total>g_15195d8 && remove53(false)) --total;
    }
}

#include "unk/msg.h"
#include <stdlib.h>
#include <string.h>
struct Unk_DmSet;

void sub_01ac740(const Unk_DmSet*,void*);
void sub_07de110(Process*,Unk_ProcessSpawnInfo*);
bool sub_07e4000(NdGameObject*,void*,U32,U32);
bool sub_07e42b0(NdGameObject*,U32,U32,const Unk_Vec4*);
void sub_0c84a70(const char*,...);

// @func 0x000463a0
U32 ProcessRagdoll::vf_5e0(U64 a,U64 b)
{
    auto self=this;
    auto spawn=(Unk_ProcessSpawnInfo*)a;
    auto set=(const Unk_DmSet*)b;
    auto source=(Character*)nullptr;
    if (spawn->field_28) {
        auto& h=Field53<Unk_ProcessHandle>(spawn->field_28,0x438);
        source=(Character*)Unk_ProcessFromHandle(h);
    }
    void* src=source?sub_07e0050(source):nullptr;
    if (!src) {
        U32 status=self->NdGameObject::vf_5e0(U64(spawn),U64(set));
        sub_01ac740(set,sub_07e0050(self));
        self->vf_288();
        sub_07de110(self,spawn);
        return status;
    }
    auto dst=(IDrawControl*)sub_07e0050(self);
    U32 capacity=Field53<U32>(dst,0x10),count=Field53<U32>(src,0x20);
    if (count>capacity) {
        sub_0c84610(6);
        sub_0c84a70("Too many meshes in source object! We only support %d in ragdoll\n",capacity);
        count=capacity;
    }
    I32* map=(I32*)__builtin_alloca(count*sizeof(I32));
    memset(map,0xff,count*sizeof(I32));
    I32 next=0;
    for (U32 i=0;i<count;++i) {
        auto from=Field53<U8*>(src,0x18)+i*0x210;
        if (!from[0x206]) {
            auto dm=(Dismemberment*)source->vf_788();
            if (!dm) continue;
            bool first=dm->sub_01af470(i) && !dm->sub_01ad050(i);
            bool second=dm->sub_01af490(i) && !dm->sub_01ad0f0(i);
            if (!(first || second) || !Field53<U32>(g_156a488,0x33e0) ||
                (g_15dee08[0x32] && !g_15dee08[0x4d2])) continue;
        }
        I32 status=sub_0acda50(dst,Field53<Unk_MeshRes*>(from,0x10));
        if (status>0) {
            sub_0c84610(3);
            sub_0c84640("!!! FAILED to spawn ragdoll '%s' - do you have too many foreground instances?\n",self->vf_30());
            return status;
        }
        auto to=Field53<U8*>(dst,0x18)+(Field53<U32>(dst,0x20)-1)*0x210;
        to[0x206]=from[0x206];
        for (int j=0;j<0x200;j+=0x20) {
            auto a=Field53<Unk_FgInstance*>(from,j);
            auto b=Field53<Unk_FgInstance*>(to,j);
            if (!a || !b || !Field53<U32>(a,0x2f0) || Field53<U32>(a,0x2f0)!=Field53<U32>(b,0x2f0)) continue;
            Field53<U32>(sub_0afb770(b),0xc0)=from[0x206];
            auto params=sub_0afb7f0(a);
            memcpy((U8*)sub_0afb770(b)+0xf0,params+0xf0,32);
            Field53<U8>(sub_0afb770(b),0)|=4;
        }
        map[i]=next++;
    }
    self->vf_288();
    for (U32 i=0;i<count;++i) if (map[i]!=-1) {
        for (U32 channel=0;channel<4;++channel) {
            Unk_Vec4 color;
            sub_07e4000(source,&color,i,channel);
            Unk_Vec4 copy=color;
            sub_07e42b0(self,map[i],channel,&copy);
        }
    }
    if (auto dm=Field53<Dismemberment*>(self,0x648)) dm->sub_01ac580(set,false);
    return 0;
}
bool sub_00a2a40(const void*);
const float* sub_004f2f0(const void*,Process*,const void*,bool);
U32 sub_08d2850(void*);
I32 sub_08d5cb0(void*,U32);
void* operator new[](size_t);
static float distSq53(__m128 v) { return v[2]*v[2]+(v[0]*v[0]+v[1]*v[1]); }
static float reciprocal53(float s)
{
    float r=_mm_cvtss_f32(_mm_rsqrt_ss(_mm_set_ss(s)));
    return r+0.5f*r*(1-r*r*s);
}

// @func 0x00048a10
bool sub_0048a10(const Unk_NetAttack* info,ProcessRagdoll* self)
{
    if (!info || !self || sub_00a2a40(info)) return false;
    auto body=sub_07c01e0(self);
    if (!body || Field53<U32>(body,0x7c)!=3) return false;
    auto dm=(Dismemberment*)self->vf_780();
    if (!dm) return false;
    auto sys=(Unk_AttachSystem*)sub_07e05f0(self);
    if (!sys) return false;
    auto origin=Field53<Unk_Vec4>(info,0xc0);
    U32 props[4];
    self->vf_470(U64(props));
    auto config=LookupPointer(Field53<U32>(info,0x87c));
    float radius=*sub_004f2f0(config,self,props,true)*0.25f;
    ScopedTempAllocator temp("",0,"");
    struct Point { U8 index; float distance; };
    U32 count=Field53<U32>(sys,4),used=0;
    Point* points=new Point[count];
    for (U32 i=0;i<count;++i) points[i].index=0xff;
    for (U32 i=0;i<count;++i) {
        auto spec=GetPointSpec(sys,U8(i));
        I32 joint=Field53<I32>(spec,0x24);
        for (U32 j=0;j<sub_08d2850(body);++j) {
            if (sub_08d5cb0(body,j)!=joint) continue;
            float sq=distSq53(origin.m-GetBodyLocator(body,j).m_pos.m);
            float distance=sq>=1.17549435e-38f?sq*reciprocal53(sq):0;
            if (radius>=distance) points[used++]={U8(i),distance};
            break;
        }
    }
    qsort(points,used,sizeof(Point),sub_00493f0);
    bool result=false;
    for (U32 i=0;i<used;++i) {
        U8 index=points[i].index;
        if (index==0xff) continue;
        auto spec=GetPointSpec(sys,index);
        auto delta=GetAttachPosition(sys,index).m-origin.m;
        float sq=distSq53(delta);
        Unk_DismembermentHit hit={};
        hit.m_limbId=Field53<U32>(spec,0x20);
        hit.m_kind=g_10ac890;
        auto dir=sq>1.e-30f?delta*_mm_set1_ps(reciprocal53(sq)):_mm_setr_ps(0,1,0,0);
        hit.m_impulse.m=dir*_mm_set1_ps(5.0f);
        hit.field_20=1;
        U32 id=hit.m_limbId;
        hit.field_21=id==0xbed82340 || id==0xc7ccd918 || id==0xce0d66d3 || id==0xf23d57ff;
        dm->sub_01ad100(&hit);
        result|=dm->sub_01adc90(&hit);
    }
    return result;
}
Process* sub_049c950(Process*);

// @func 0x00048f00
bool sub_0048f00(const Unk_NetAttack* info,ProcessRagdoll* self,const void* settings)
{
    if (!info || !self || !settings || Field53<U32>(info,0xa4)) return false;
    auto body=sub_07c01e0(self);
    if (!body || Field53<U32>(body,0x7c)!=3) return false;
    auto h=Field53<Unk_ProcessHandle>(info,8);
    if (auto player=sub_049c950(Unk_ProcessFromHandle(h))) {
        Unk_BoxedValue answer,args[4]={};
        sub_0becb20((BoxedValue*)args,{self->m_pHandle,self->field_8c});
        sub_0a71ca0(&answer,nullptr,0,0xca7454ab,player->m_pHandle,player->field_8c,args,args+1,args+2,args+3);
    }
    auto dm=(Dismemberment*)self->vf_780();
    if (!dm) return false;
    U32 id=Field53<U32>(info,0xa0);
    bool type3=Field53<U32>(info,0x8e0)==3;
    bool first=type3 || (Field53<U8>(info,0x9b4)&1);
    bool second=type3 || id==0x86745f61 || id==0xb7bfac29 || id==0xd78936b6 || id==0x737a2c05;
    bool result=false;
    for (U32 i=0;i<Field53<U32>(info,0xb4);++i) {
        auto entity=Field53<Unk_HkRigidBody*>(info,0x100+i*0x50);
        if (!entity || (Field53<U64>(entity,0x18)&3)!=2) continue;
        auto joint=sub_08d5b20(body,GetBodyIndex(body,entity));
        for (U32 j=0;j<Field53<U32>(settings,0);++j) {
            auto row=Field53<const U8*>(settings,8)+j*0x40;
            if (Field53<U32>(row,0x34)!=joint) continue;
            Unk_DismembermentHit hit={};
            hit.m_limbId=Field53<U32>(row,0x30);
            hit.m_impulse.m=_mm_setzero_ps();
            hit.field_20=hit.field_21=1;
            if (first) dm->sub_01ad100(&hit);
            if (second) {
                hit.m_kind=g_10ac890;
                hit.m_impulse.m=Field53<Unk_Vec4>(info,0xd0+i*0x50).m*_mm_set1_ps(5.0f);
                result|=dm->sub_01adc90(&hit);
            }
        }
    }
    return result;
}

// Default Character slots and ProcessRagdoll overrides, vtable address point 0x1477f58.

// @func 0x00049420
U32 ProcessRagdoll::vf_80() { return 0x80; }

// @func 0x00049430
U64 ProcessRagdoll::vf_1e8() { return U64(&control); }

// @func 0x00049440
U32 ProcessRagdoll::vf_260() { return Field53<U32>(this,0x60c); }

// @func 0x00049450
bool Character::vf_368() { return !vf_6c0(); }

// @func 0x00049470
U32 Character::vf_398() { return 0; }

// @func 0x00049480
bool Character::vf_480(U64 a1) { return false; }

// @func 0x00049490
bool ProcessRagdoll::vf_498() { return true; }

// @func 0x000494c0
void Character::vf_590() { NdGameObject::vf_590(); }

// @func 0x000494d0
bool Character::vf_620() { return true; }

// @func 0x000494e0
void ProcessRagdoll::vf_650() {}

// @func 0x000494f0
void Character::vf_658() {}

// @func 0x00049510
U32 Character::vf_668() { return 0; }

// @func 0x00049520
bool Character::vf_670() { return true; }

// @func 0x00049530
U32 Character::vf_678() { return 0; }

// @func 0x00049540
U32 Character::vf_680() { return 0; }

// @func 0x00049550
U32 Character::vf_688() { return 0; }

// @func 0x00049560
void Character::vf_698() {}

// @func 0x00049570
U64 Character::vf_6a8() { return 0; }

// @func 0x00049580
U32 Character::vf_6b0() { return 0; }

// @func 0x00049590
bool Character::vf_6c0() {
    auto p=Field53<void*>(this,0x3e8);
    return p && Slot53<bool(*)(void*)>(p,0x28)(p);
}

// @func 0x000495b0
bool Character::vf_6c8() { return (*(const U8*)&field_480&1)!=0; }   // byte load [V]

// @func 0x000495c0
bool ProcessRagdoll::vf_6d0() { return false; }

// @func 0x000495d0
float Character::vf_6e8() { return 1.0f; }

// @func 0x000495e0
void Character::vf_6f0(U64 a1) {}

// @func 0x000495f0
float Character::vf_6f8() { return 0.17f; }

// @func 0x00049600
float Character::vf_700() { return 0.1f; }

// @func 0x00049610
void* Character::vf_718() { return nullptr; }

// @func 0x00049620
void* Character::vf_720() { return nullptr; }

// @func 0x00049630
void* Character::vf_728() { return vf_720(); }

// @func 0x00049640
U32 Character::vf_730() { return 0; }

// @func 0x00049650
U32 Character::vf_738() { return vf_730(); }

// @func 0x00049660
bool Character::vf_740() { return vf_718()!=nullptr; }

// @func 0x00049680
bool Character::vf_748() { return vf_720()!=nullptr; }

// @func 0x000496a0
U32 Character::vf_750() { return 0; }

// @func 0x000496b0
U32 Character::vf_758() { return 0; }

// @func 0x000496c0
U32 Character::vf_760() { return 0; }

// @func 0x000496d0
Unk_Vec4 Character::vf_768() { return Unk_Vec4(_mm_setzero_ps()); }

// @func 0x000496e0
U64 ProcessRagdoll::vf_780() { return Field53<U64>(this,0x648); }

// @func 0x000496f0
U64 ProcessRagdoll::vf_788() { return Field53<U64>(this,0x648); }

// @func 0x00049700
U32 Character::vf_790() { return 6; }

// @func 0x00049710
U32 Character::vf_7a8() { return 0; }

// @func 0x00049720
U32 Character::vf_7b0() { return 0; }

// @func 0x00049730
U32 Character::vf_7b8() { return 0; }

// @func 0x00049740
Locator Character::vf_7c0() { Locator loc; loc.m_pos.m=_mm_setzero_ps(); loc.m_rot.m=_mm_setr_ps(0,0,0,1); return loc; }

// @func 0x00049760
void Character::vf_7c8() {}

// @func 0x00049770
Locator Character::vf_7d8() { Locator loc; loc.m_pos.m=_mm_setzero_ps(); loc.m_rot.m=_mm_setr_ps(0,0,0,1); return loc; }

// @func 0x00049790
void Character::vf_7e0(U64 a1) {}

// @func 0x000497a0
// Returns a struct through the hidden result pointer (rdi): only its first dword is stored.
Unk_Character_7e8Result Character::vf_7e8() { Unk_Character_7e8Result r; r.m_00=300000; return r; }

// @func 0x000497b0
U64 Character::vf_7f8() { return 0; }

// @func 0x000497c0
Unk_ProcessHandle Character::vf_800() { return {}; }

// @func 0x000497d0
U32 Character::vf_808() { return 0; }

// @func 0x000497e0
U32 Character::vf_810() { return 0; }

// @func 0x000497f0
U64 Character::vf_818() { return 0; }

// @func 0x00049800
U64 Character::vf_820() { return 0; }

// @func 0x00049810
Unk_ProcessHandle Character::vf_828() { return {}; }

// @func 0x00049820
Unk_ProcessHandle Character::vf_830() { return {}; }

// @func 0x00049830
U32 Character::vf_838() { return 0; }

// @func 0x00049840
void Character::vf_840(U64 a1) {
    U8& flags=Field53<U8>(this,0x494);
    flags=(U8(a1)<<5)|(flags&~0x20);   // Q14: operand order gives the original or-register order
}

// @func 0x00049860
bool Character::vf_848() { return (Field53<U8>(this,0x494)&0x20)!=0; }

// @func 0x00049870
U32 Character::vf_870() { return 0; }

// @func 0x00049880
U32 Character::vf_878() { return 0; }

// @func 0x00049890
U32 Character::vf_880() { return 0; }

// @func 0x000498a0
U32 Character::vf_888() { return 0; }

// @func 0x000498b0
Unk_Vec4 Character::vf_890() { return Unk_Vec4(_mm_setr_ps(0,1,0,0)); }

// @func 0x000498c0
bool Character::vf_8a0() { return true; }

// @func 0x000498d0
bool Character::vf_8a8() { return true; }

// @func 0x000498e0
float Character::vf_8b0() { return 0.0f; }

// @func 0x000498f0
U64 Character::vf_8b8() { return 0; }

// @func 0x00049900
void Character::vf_8c0() {}

// @func 0x00049910
U32 Character::vf_8d0() { return 0; }

// @func 0x00049920
void Character::vf_8d8() {}

// @func 0x00049930
void Character::vf_8e0(U64 a1, U64 a2) {}

// @func 0x00049940
U32 Character::vf_8e8() { return 0; }

// @func 0x00049950
U64 Character::vf_8f0() { return 0; }

// @func 0x00049960
U32 Character::vf_8f8() { return 0; }

// @func 0x00049970
U32 Character::vf_900() { return 0; }

// @func 0x00049980
U32 Character::vf_908() { return 0; }

// @func 0x00049990
U32 Character::vf_910() { return 0; }

// @func 0x000499a0
U32 Character::vf_918() { return 0; }

// @func 0x000499b0
float Character::vf_920() { return 0.5f; }

// @func 0x000499c0
U32 ProcessRagdoll::vf_928() { return Field53<U32>(this,0x610); }

// @func 0x000499d0
U32 ProcessRagdoll::vf_930() { return Field53<U32>(this,0x618); }
