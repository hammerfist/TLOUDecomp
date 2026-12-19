// TU 594 (no original path). [N] MeleeActionPackSimpleActor,
// MeleeActionPackProcessGameObject and DebrisAttachable, registration 0x5f8430.
// [V] The two action pack types keep the same node at +0x410 or +0x3b8.
// Reconstruction by player10.
#include "unk/process.h"
#include "unk/game-player.h"
#include "unk/game-object.h"
#include "unk/anim-layer.h"
#include "unk/ndphys.h"
#include "unk/startup.h"
#include "unk/msg.h"

void* operator new(size_t);
void* operator new[](size_t);
inline void* operator new(size_t, void* p) { return p; }
void* LookupPointerOrDefault(uint32_t, void*);
using Vec = Unk_Vec4;
using Handle = Unk_ProcessHandle;
using Spawn = Unk_ProcessSpawnInfo;
extern const uintptr_t vt_14c56e8[], vt_14c5d78[], vt_14c6a60[], vt_14c6d08[];
struct Unk_PackNode594
{
    Unk_PackNode594 *next, *prev;
    Handle owner;
    uint32_t id;
    bool enabled;
    uint8_t pad_25[3];
    Locator* local;
    Unk_PackNode594() : next(nullptr), prev(nullptr), id(0), local(nullptr)
    {
        owner.m_pRec = nullptr;
        owner.m_id = 0;
    }
    Process* object() const { return Unk_ProcessFromHandle(owner); }
};
using Node = Unk_PackNode594;
#include "unk/player-pack-search.h"
using Result = Unk_PackResult594;
static_assert(sizeof(Node) == 0x30 && sizeof(Result) == 0xa0, "pack strides");
struct Unk_PackLink594 { Node* next; Node* prev; };
extern Unk_PackLink594 g_15f8d60;
extern bool g_15f8d70;
extern uint32_t g_15f8eb8;
extern Handle g_15f8ec0[8];
extern Unk_StateRecord g_15f8f40;
void* sub_07e05f0(Process*);
int32_t sub_07e00e0(Process*, uint32_t);
int32_t sub_091c710(void*, int32_t);

template<class T> static inline T& at(const void* p, ptrdiff_t offset)
{
    return *(T*)((uint8_t*)p + offset);
}
template<class R, class... A> static inline R call(void* p, int off, A... args)
{
    return ((R(*)(void*, A...))at<const uintptr_t*>(p, 0)[off / 8])(p, args...);
}
static inline Locator relative(const Locator& parent, const Locator& world)
{
    return Locator(UnkQ_InvRotate(parent.m_rot.m, world.m_pos.m - parent.m_pos.m),
                   UnkQ_Mul(UnkQ_Conj(parent.m_rot.m), world.m_rot.m));
}
template<class T> static inline void relocate(T*& value, intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    char* q = (char*)value;
    if (q < (char*)hi && q >= (char*)lo && q)
        value = (T*)(q + delta);
}
static inline void initHandle(Handle& h, const Process* p)
{
    h.m_pRec = p ? p->m_pHandle : nullptr;
    h.m_id = p ? p->field_8c : 0;
}
static inline void unlinkNode(Node* node)
{
    node->next->prev = node->prev;
    node->prev->next = node->next;
}

// @func 0x005f44f0
NdSimpleObject* sub_05f44f0(void*, void* memory)
{
    if (!memory) memory = operator new(0x420);
    auto* p = new (memory) NdSimpleObject;
    at<const uintptr_t*>(p, 0) = vt_14c56e8 + 2;
    return p;
}

// @func 0x005f4550
NdGameObject* sub_05f4550(void*, void* memory)
{
    if (!memory) memory = operator new(0x3c0);
    auto* p = new (memory) NdGameObject;
    at<const uintptr_t*>(p, 0) = vt_14c5d78 + 2;
    return p;
}

// @func 0x005f4fd0
void sub_05f4fd0(Node* node)
{
    Node* head = g_15f8d60.next;
    node->prev = head->prev;
    node->next = head;
    head->prev = node;
    node->prev->next = node;
}

// @func 0x005f5000
void sub_05f5000(Node* node)
{
    unlinkNode(node);
    node->next = node->prev = nullptr;
}

// @func 0x005f5020
void sub_05f5020(Node* node, intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    if (node->next) relocate(node->next->prev, delta, lo, hi);
    if (node->prev) relocate(node->prev->next, delta, lo, hi);
    relocate(node->local, delta, lo, hi);
}

// @func 0x005f5080
BoundFrame sub_05f5080(Node* node) { return at<BoundFrame>(node->object(), 0xd0); }

// @func 0x005f4620
int sub_05f4620(Node* node, Process* owner, Spawn* spawn)
{
    node->enabled = true;
    node->owner = owner ? Handle{owner->m_pHandle, owner->field_8c} : Handle{};
    uint32_t fallback = 0;
    node->id = call<uint32_t>(spawn, 0x20, 0x548efa93u, &fallback);
    void* pack = LookupPointerOrDefault(node->id, nullptr);
    if (at<uint32_t>(owner, 0x30) == 0xd149e5ba) node->enabled = false;
    sub_05f4fd0(node);
    uint32_t count = 0;
    for (void* it = pack; it; it = at<void*>(it, 0x38)) ++count;
    node->local = new Locator[count];
    uint32_t i = 0;
    for (void* it = pack; it; it = at<void*>(it, 0x38)) {
        BoundFrame frame(at<BoundFrame>(node->object(), 0xd0));
        auto parent = at<BoundFrame>(owner, 0xd0).GetLocatorWs();
        node->local[i++] = relative(parent, frame.GetLocatorWs());
    }
    return 0;
}

// @func 0x005f49c0
uint32_t sub_05f49c0(Node* node, Vec sphere, Result* out, uint32_t capacity)
{
    void* pack = LookupPointerOrDefault(node->id, nullptr);
    auto& frame = at<BoundFrame>(node->object(), 0xd0);
    Locator parent = frame.GetLocatorWs();
    uint32_t count = 0;
    for (uint32_t i = 0; pack && count < capacity; ++i, pack = at<void*>(pack, 0x38)) {
        const auto& local = node->local[i];
        Locator world(UnkQ_Rotate(parent.m_rot.m, local.m_pos.m) + parent.m_pos.m,
                      UnkQ_Mul(parent.m_rot.m, local.m_rot.m));
        __m128 d = world.m_pos.m - sphere.m;
        if (UnkV_Dot3(d, d)[0] < sphere.m[3] * sphere.m[3]) {
            out[count].pack = pack;
            out[count].frame = BoundFrame(world, frame);
            out[count].owner = node->object();
            ++count;
        }
    }
    return count;
}

template<class T, int Offset> static inline int bindPack(T* p, Spawn* spawn)
{
    Node*& node = at<Node*>(p, Offset);
    node = nullptr;
    int status = p->T::vf_60(spawn);
    if (status <= 0) {
        node = new Node;
        sub_05f4620(node, (Process*)p, spawn);
        p->ChangeParentProcess(g_1769bb0.field_f8);
    }
    return status;
}
static inline void destroyNode(void* p, int offset)
{
    Node* node = at<Node*>(p, offset);
    if (node) {
        unlinkNode(node);
        delete node;
    }
}
static inline void destroySimple(NdSimpleObject* p)
{
    at<const uintptr_t*>(p, 0) = vt_14c56e8 + 2;
    destroyNode(p, 0x410);
    p->NdDrawableObject::~NdDrawableObject();
}
static inline void destroyGame(NdGameObject* p)
{
    at<const uintptr_t*>(p, 0) = vt_14c5d78 + 2;
    destroyNode(p, 0x3b8);
    p->NdGameObject::~NdGameObject();
}
static inline void relocateNode(Node*& node, intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    if (node) sub_05f5020(node, delta, lo, hi);
    relocate(node, delta, lo, hi);
}

// @func 0x005f4590
int sub_05f4590(NdSimpleObject* p, Spawn* info) { return bindPack<NdSimpleObject, 0x410>(p, info); }

// @func 0x005f48f0
void sub_05f48f0(NdSimpleObject* p) { destroySimple(p); }

// @func 0x005f4940
void sub_05f4940(NdSimpleObject* p) { destroySimple(p); operator delete(p); }

// @func 0x005f4990
uint32_t sub_05f4990(void* p, const Vec* sphere, Result* out, uint32_t max)
{
    auto* node = at<Node*>(p, 0x410);
    return node ? sub_05f49c0(node, *sphere, out, max) : 0;
}

// @func 0x005f4d50
void sub_05f4d50(NdSimpleObject* p, intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    relocateNode(at<Node*>(p, 0x410), delta, lo, hi);
    p->NdSimpleObject::vf_10(delta, lo, hi);
}

// @func 0x005f4de0
int sub_05f4de0(NdGameObject* p, Spawn* info) { return bindPack<NdGameObject, 0x3b8>(p, info); }

// @func 0x005f4e70
void sub_05f4e70(NdGameObject* p) { destroyGame(p); }

// @func 0x005f4ec0
void sub_05f4ec0(NdGameObject* p) { destroyGame(p); operator delete(p); }

// @func 0x005f4f10
uint32_t sub_05f4f10(void* p, const Vec* sphere, Result* out, uint32_t max)
{
    auto* node = at<Node*>(p, 0x3b8);
    return node ? sub_05f49c0(node, *sphere, out, max) : 0;
}

// @func 0x005f4f40
void sub_05f4f40(NdGameObject* p, intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    relocateNode(at<Node*>(p, 0x3b8), delta, lo, hi);
    p->NdGameObject::vf_10(delta, lo, hi);
}

// @func 0x005f5120
uint32_t sub_05f5120(Vec sphere, Result* out, uint32_t max)
{
    uint32_t count = 0;
    for (Node* n = g_15f8d60.next; count < max && n != (Node*)&g_15f8d60; n = n->next)
        count += sub_05f49c0(n, sphere, out + count, max - count);
    count += FindMeleeImprovWeaponHints(sphere, out + count, max - count);
    if (g_15f8d70) {
        sub_0c84610(2);
        sub_0c84640("NearbyActionPacks: %d\n", count);
    }
    return count;
}

// @func 0x005f81a0
void sub_05f81a0(Process* p)
{
    if (!g_15f8988[0x19]) return;
    Vec sphere = at<BoundFrame>(p, 0xd0).GetLocatorWs().m_pos;
    sphere.m[3] = at<float>(g_15f8988, 0x1c);
    Result nearby[64];
    uint32_t n = sub_05f5120(sphere, nearby, 64);
    for (uint32_t i = 0; i < n; ++i) nearby[i].frame.GetLocatorWs();
}

// [N] DebrisAttachable. The two paths at 0x5f74a0 use a skeletal body
// or a standalone body. Both cache joint transforms relative to that body.
struct Unk_DebrisJoint594
{
    Locator local;
    int32_t joint;
    uint8_t pad_24[12];
};
using Joint = Unk_DebrisJoint594;
static_assert(sizeof(Joint) == 0x30, "joint stride");

// @func 0x005f7430
Process* sub_05f7430(void*, void* memory)
{
    if (!memory) memory = operator new(0x1a0);
    Process* p = new (memory) Process;
    at<const uintptr_t*>(p, 0) = vt_14c6a60 + 2;
    at<Handle>(p, 0x138).m_pRec = nullptr;
    at<Handle>(p, 0x138).m_id = 0;
    at<Handle>(p, 0x150).m_pRec = nullptr;
    at<Handle>(p, 0x150).m_id = 0;
    at<uint8_t>(p, 0x160) = 0xff;
    return p;
}

// @func 0x005f7980
void sub_05f7980(Process* p, uint32_t count, const int32_t* indices, const Locator* parent)
{
    at<uint32_t>(p, 0x170) = count;
    auto& joints = at<Joint*>(p, 0x178);
    joints = new Joint[count];
    auto& h = at<Handle>(p, 0x138);
    auto* owner = (NdGameObject*)Unk_ProcessFromHandle(h);
    auto* cache = (Unk_AnimDataSub28*)sub_09f88d0(sub_07dcc00(owner));
    for (uint32_t i = 0; i < at<uint32_t>(p, 0x170); ++i) {
        auto* loc = (const Locator*)sub_09f6a80(cache, indices[i]);
        joints[i].joint = indices[i];
        joints[i].local = relative(*parent, *loc);
    }
}

// @func 0x005f7b90
void sub_05f7b90(Process* p)
{
    Handle& slot = g_15f8ec0[g_15f8eb8++];
    Handle handle;
    initHandle(handle, p);
    slot = handle;
}

// @func 0x005f74a0
int sub_05f74a0(Process* p, Spawn* spawn)
{
    at<bool>(p, 0x169) = false;
    at<int>(p, 0x16c) = 0;
    at<int>(p, 0x170) = 0;
    at<Joint*>(p, 0x178) = nullptr;
    auto& h = at<Handle>(p, 0x138);
    __builtin_memcpy(&h, at<void*>(spawn, 0x28), 0x29);
    Process* owner = Unk_ProcessFromHandle(h);
    void*& physics = at<void*>(owner, 0x210);
    void** bodies = at<void**>(physics, 0x78);
    void* skel = bodies && at<int>(physics, 0x2c) ? bodies[0] : nullptr;
    auto* attachment = (Unk_AttachSystem*)sub_07e05f0(owner);
    auto& point = at<uint32_t>(p, 0x148);
    int joint = GetPointSpec(attachment, point)->m_jointIndex;
    auto& index = at<uint32_t>(p, 0x130);
    auto& loc = at<Locator>(p, 0xf0);
    if (skel) {
        uint32_t i = 0;
        for (; i < sub_08d2850(skel); ++i) {
            if (sub_07e00e0(owner, sub_08d5b20(skel, i)) == joint) {
                index = i;
                break;
            }
        }
        if (i >= sub_08d2850(skel)) return 0x0cf10002;
        at<int>(p, 0x170) = 1;
        at<Joint*>(p, 0x178) = new Joint[1];
        loc = at<Locator>(at<void*>(skel, 0x58), index * 0x60);
        at<Locator>(p, 0x110) = loc;
        at<int>(p, 0x16c) = 1;
        Locator copy(loc);
        sub_05f7980(p, 1, &joint, &copy);
    } else {
        index = sub_091c710(physics, joint);
        if (index == ~0u) index = 0;
        auto body = [&]() { return &at<RigidBody>(at<void*>(physics, 0x48), index * 0x120); };
        loc = body()->m_loc;
        at<Locator>(p, 0x110) = loc;
        at<int>(p, 0x16c) = 2;
        uint32_t n = sub_0907d80(body());
        auto* indices = (int32_t*)__builtin_alloca(n * sizeof(int32_t));
        sub_0907de0(body(), indices);
        Locator copy(loc);
        sub_05f7980(p, n, indices, &copy);
        auto* rigid = body();
        at<uint32_t>(p, 0x180) = at<uint16_t>(rigid, 0xf0);
        sub_0909670(rigid, 13);
        sub_0909800(rigid, 0x100);
    }
    at<Locator>(p, 0xd0) = relative(GetLocator(sub_07e05f0(owner), point), loc);
    at<bool>(p, 0x168) = false;
    sub_05f7b90(p);
    return p->Process::vf_60(spawn);
}

// @func 0x005f7c00
void sub_05f7c00(Process* p)
{
    for (uint32_t i = 0; i < g_15f8eb8; ++i) {
        Handle& h = g_15f8ec0[i];
        if (Unk_ProcessFromHandle(h) == p) {
            Handle& last = g_15f8ec0[--g_15f8eb8];
            h.m_id = last.m_id;
            h.m_pRec = last.m_pRec;
            return;
        }
    }
}

// @func 0x005f7be0
void sub_05f7be0(Process* p)
{
    sub_05f7c00(p);
    p->Process::vf_158();
}

// @func 0x005f7d20
void sub_05f7d20(Process* p, intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    relocate(at<Joint*>(p, 0x178), delta, lo, hi);
    p->Process::vf_10(delta, lo, hi);
}

// @func 0x005f7d50
void sub_05f7d50(Process* p, Unk_Event* event)
{
    switch (at<uint32_t>(event, 0)) {
    case 0x98d727ce: at<uint16_t>(p, 0x168) = 0x101; break;
    case 0xdd6fcd47: at<bool>(p, 0x168) = true; break;
    }
    p->Process::vf_78(event);
}

// @func 0x005f8160
Unk_ProcessStateObj* sub_05f8160(const Unk_StateRecord* record, void*)
{
    auto* p = (Unk_ProcessStateObj*)operator new(0x18);
    at<const uintptr_t*>(p, 0) = vt_14c6d08 + 2;
    p->m_pRecord = record;
    return p;
}

// @func 0x005f8190
bool sub_05f8190(Process* p) { return sub_0a802a0(p, &g_15f8f40); }

// @func 0x005f83a0
void sub_05f83a0(Process* p) { p->Process::~Process(); }

// @func 0x005f83b0
void sub_05f83b0(Process* p)
{
    p->Process::~Process();
    operator delete(p);
}

// @func 0x005f83f0
void sub_05f83f0(Unk_ProcessStateObj* p) { p->Unk_ProcessStateObj::~Unk_ProcessStateObj(); }

// @func 0x005f8400
void sub_05f8400(Unk_ProcessStateObj* p)
{
    p->Unk_ProcessStateObj::~Unk_ProcessStateObj();
    operator delete(p);
}

// @func 0x005f8420
void sub_05f8420(Unk_ProcessStateObj*) {}

#include "unk/nd-interactable.h"
#include "unk/ndlib-util.h"
#include "unk/script.h"
#include "unk/spline.h"

extern const uintptr_t vt_14c63d0[], vt_14c6bf0[];
extern Unk_TypeRecord g_15f8c40, g_15f8cd0, g_15f8d78, g_15f8e28;
U32 sub_09fb8b0(void*);
I32 sub_07d9200(const Vec*, NdGameObject**, I32);
Process* sub_07d3b70(void*);
void sub_09dd4e0(const Unk_AnimDataSub28*, Unk_AnimJointSqt*, int32_t, const Locator*, const Locator*);
void sub_0f6b530(void*, const Vec*, const Vec*);
void sub_0fe1630(const Vec*, const Vec*, void*, float);

static inline Unk_AttachSystem* points594(Process* p)
{
    return (Unk_AttachSystem*)sub_07e05f0(p);
}
static inline void* skeleton594(void* physics)
{
    auto** bodies = at<void**>(physics, 0x78);
    return bodies && at<int>(physics, 0x2c) ? bodies[0] : nullptr;
}
static inline Process* resolve594(void* p, int off)
{
    auto& h = at<Handle>(p, off);
    return Unk_ProcessFromHandle(h);
}
// Q14: resolve594 through the handle overload; the call sites that use it read the handle as one value.
static inline Process* resolve594H(void* p, int off) { return Unk_ProcessFromHandle(at<Handle>(p, off)); }
static inline NdInteractControl* control594(void* p)
{
    return &at<NdInteractControl>(p, 0x4b0);
}

// The abstract base constructor is called before the derived vptr is installed.
void sub_07ada70(NdInteractControl*) __asm__("_ZN17NdInteractControlC2Ev");

// @func 0x005f5200
NdSimpleObject* sub_05f5200(void*, void* memory)
{
    if (!memory)
        memory = operator new(0x520);
    auto* p = new (memory) NdSimpleObject;
    at<const uintptr_t*>(p, 0) = vt_14c63d0 + 2;
    for (int i = 0; i < 8; ++i) {
        auto& handle = at<Handle>(p, 0x418 + i * 16);
        handle.m_pRec = nullptr;
        handle.m_id = 0;
    }
    auto* ctrl = control594(p);
    sub_07ada70(ctrl);
    at<const uintptr_t*>(ctrl, 0) = vt_14c6bf0 + 2;
    return p;
}

// @func 0x005f5480
void sub_05f5480(NdSimpleObject* p, Spawn* spawn)
{
    U32 jointCount = sub_09fb8b0(sub_07dcc00(p));
    auto* map = (const Unk_DcMap*)LookupPointer(0x17b00036);
    U32 name = StringToStringId(at<const char*>(at<void*>(spawn, 0x58), 0x48), true);
    auto* record = (void*)sub_0bc4820(map, name);
    if (record) {
        at<U32>(p, 0x4a8) = at<U32>(record, 0);
        sub_0a04e30(points594(p), at<U32>(record, 4));
        void* physics = at<void*>(p, 0x210);
        void* skel = skeleton594(physics);
        for (int i = 0; i < at<int>(record, 4); ++i) {
            void* src = (U8*)at<void*>(record, 8) + i * 0x30;
            Unk_AttachPointSpec spec;
            spec.m_offset.m_pos = _mm_blend_ps(at<Vec>(src, 0).m, _mm_setzero_ps(), 8);
            spec.m_offset.m_rot = at<Vec>(src, 0x10);
            spec.m_id = at<U32>(src, 0x20);
            spec.m_jointIndex = sub_07e00e0(p, spec.m_id);
            if (skel) {
                for (U32 j = 0; j < sub_08d2850(skel); ++j) {
                    if (sub_08d5b20(skel, j) == spec.m_id) {
                        sub_0a05200(points594(p), &spec);
                        break;
                    }
                }
            } else if (physics && sub_091c710(physics, spec.m_jointIndex) != -1) {
                sub_0a05200(points594(p), &spec);
            }
        }
        return;
    }
    U32 count = at<U32>(p, 0x40c);
    void* physics = at<void*>(p, 0x210);
    void* skel = count ? skeleton594(physics) : nullptr;
    sub_0a04e30(points594(p), count ? count : jointCount);
    for (U32 i = 0; i < (skel ? sub_08d2850(skel) : jointCount); ++i) {
        if (count && !skel && sub_091c710(physics, i) == -1)
            continue;
        Unk_AttachPointSpec spec;
        spec.m_offset = Locator(_mm_setzero_ps(), _mm_setr_ps(0, 0, 0, 1));
        spec.m_id = 0;
        spec.m_jointIndex = skel ? sub_07e00e0(p, sub_08d5b20(skel, i)) : i;
        sub_0a05200(points594(p), &spec);
    }
}

// @func 0x005f5320
int sub_05f5320(NdSimpleObject* p, Spawn* spawn)
{
    at<U32>(p, 0x410) = 0;
    at<bool>(p, 0x498) = false;
    auto& node = at<Node*>(p, 0x4a0);
    node = nullptr;
    at<U32>(p, 0x4a8) = 0;
    int status = p->NdSimpleObject::vf_60(spawn);
    if (status > 0)
        return status;
    call<void>(control594(p), 0xb0, p, spawn, 0, 0, 0);
    at<U32>(p, 0x40c) = 0;
    if (void* physics = at<void*>(p, 0x210)) {
        if (void* skel = skeleton594(physics))
            at<U32>(p, 0x40c) = sub_08d2850(skel);
        else if (at<U32>(physics, 0x10) && sub_0946fa0(at<Unk_RigidBodyData*>(physics, 0x48))) {
            at<bool>(p, 0x498) = true;
            at<U32>(p, 0x40c) = at<U32>(physics, 0x10);
        }
    }
    // Q14: the image keeps this default in an 8-byte stack slot; only the id is used.
    union { U32 m_id; U64 m_raw; } id;
    id.m_id = 0;
    if (call<int>(spawn, 0x20, 0x548efa93u, &id.m_id)) {
        node = new Node;
        sub_05f4620(node, p, spawn);
    }
    p->ChangeParentProcess(g_1769bb0.field_f8);
    sub_05f5480(p, spawn);
    return status;
}

// @func 0x005f5850
void sub_05f5850(NdSimpleObject* p, intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    p->NdSimpleObject::vf_10(delta, lo, hi);
    control594(p)->vf_18(delta, lo, hi);
    auto& node = at<Node*>(p, 0x4a0);
    if (node)
        sub_05f5020(node, delta, lo, hi);
    relocate(node, delta, lo, hi);
}

// @func 0x005f70a0
void sub_05f70a0(Process* p)
{
    Node* node = at<Node*>(p, 0x4a0);
    if (node) {
        unlinkNode(node);
        delete node;
    }
    at<Node*>(p, 0x4a0) = nullptr;
}

// @func 0x005f5920
void sub_05f5920(NdSimpleObject* p)
{
    at<const uintptr_t*>(p, 0) = vt_14c63d0 + 2;
    sub_05f70a0(p);
    control594(p)->NdInteractControl::~NdInteractControl();
    p->NdDrawableObject::~NdDrawableObject();
}

// @func 0x005f5980
void sub_05f5980(NdInteractControl* p) { p->NdInteractControl::~NdInteractControl(); }

// @func 0x005f5990
void sub_05f5990(NdSimpleObject* p)
{
    sub_05f5920(p);
    operator delete(p);
}

// @func 0x005f5a00
void sub_05f5a00() {}

// @func 0x005f8390
NdInteractControl* sub_05f8390(Process* p) { return control594(p); }

// @func 0x005f83d0
void sub_05f83d0(NdInteractControl* p)
{
    sub_05f5980(p);
    operator delete(p);
}

// @func 0x005f5a10
Locator sub_05f5a10(const Unk_CatmullRom* spline, const Locator& reference, const Vec& offset, Vec* out)
{
    Locator loc;
    if (sub_0785870(spline) == 2) {
        Vec start = sub_07855e0(spline, 1);
        Vec end = sub_07855e0(spline, 0);
        __m128 axis = end.m - start.m;
        loc.m_rot = sub_0c6e0b0(_mm_setr_ps(-axis[2], 0, axis[0], 0));
        __m128 shift = UnkQ_Rotate(loc.m_rot.m, offset.m);
        __m128 origin = start.m + shift;
        __m128 d = (end.m + shift) - origin;
        __m128 lengthSq = UnkV_Dot3(d, d);
        __m128 t = _mm_set_ss(__FLT_EPSILON__);
        if (!(lengthSq[0] < __FLT_EPSILON__)) {
            __m128 v = reference.m_pos.m - origin;
            t = UnkV_Dot3(d, v) * UnkV_RecipNR(lengthSq);
            t = _mm_min_ps(_mm_max_ps(t, _mm_setzero_ps()), _mm_set1_ps(1));
            *out = reference.m_pos.m - (v - d * t);
        }
        loc.m_pos = start.m + axis * t;
    } else {
        Vec point = reference.m_pos;
        float arc = sub_0788d20(spline, &point, nullptr) + offset.m[0];
        auto param = sub_0787200(spline, nullptr, arc);
        Vec aux, tangent;
        EvaluateLocal(spline, param.m_segment, param.m_t, &loc.m_pos, &aux, &tangent);
        loc.m_rot = sub_0c6e0b0(_mm_setr_ps(tangent.m[2], 0, -tangent.m[0], 0));
        *out = loc.m_pos.m + UnkQ_Rotate(loc.m_rot.m, offset.m);
    }
    return loc;
}

// @func 0x005f5e90
Locator sub_05f5e90(Process* p, U32 index)
{
    return GetLocator(sub_07e05f0(p), index);
}

// @func 0x005f5d00
void sub_05f5d00(Process* p, U32 point)
{
    static Vec offset(_mm_setr_ps(-0.563f, 1.044f, 0.071f, 1.044f));
    Locator loc = sub_05f5e90(p, point);
    Unk_CatmullRom* splines[32];
    float radius = UnkV_SafeSqrt(UnkV_Dot3(offset.m, offset.m))[0] + 0.3f;
    U32 count = sub_07827b0(&g_1643670, loc.m_pos, splines, 32, 0xf4ff4b0e, 0, radius);
    for (U32 i = 0; i < count; ++i) {
        Vec result;
        sub_05f5a10(splines[i], loc, offset, &result);
    }
}

// @func 0x005f7060
bool sub_05f7060(Process* p, U32 point)
{
    auto* spec = GetPointSpec(points594(p), point);
    void* physics = at<void*>(p, 0x210);
    return !physics || sub_091c710(physics, spec->m_jointIndex) != -1;
}

// @func 0x005f6180
float sub_05f6180(Process* p, const Locator& loc, U32* point, float radius)
{
    *point = 0;
    U32 count = points594(p)->m_pointCount;
    float best = __FLT_MAX__;
    for (U32 i = 0; i < count; ++i) {
        Vec pos = loc.m_pos;
        Locator joint = sub_05f5e90(p, i);
        if (!sub_05f7060(p, i))
            continue;
        __m128 d = joint.m_pos.m - pos.m;
        float distance = UnkV_SafeSqrt(UnkV_Dot3(d, d))[0];
        if (distance <= radius && best > distance) {
            best = distance;
            *point = i;
        }
    }
    return best;
}

// @func 0x005f5f10
NdGameObject* sub_05f5f10(const Locator& loc, U32* point, float radius)
{
    Vec sphere = loc.m_pos;
    sphere.m[3] = radius;
    NdGameObject* objects[16];
    int count = sub_07d9200(&sphere, objects, 16);
    NdGameObject* selected = nullptr;
    *point = 0;
    float best = __FLT_MAX__;
    for (int i = 0; i < count; ++i) {
        auto* p = objects[i];
        if (at<U32>(p, 0x30) != 0x129e4c10)
            continue;
        U32 index;
        float distance = sub_05f6180(p, loc, &index, radius);
        if (best > distance) {
            best = distance;
            *point = index;
            selected = p;
        }
    }
    return selected;
}

// @func 0x005f5ec0
bool sub_05f5ec0(const Locator& loc, U32 id, float radius)
{
    U32 point;
    auto* p = sub_05f5f10(loc, &point, radius);
    return p && at<U32>(p, 0x4a8) == id;
}

// @func 0x005f6300
void sub_05f6300(Process* p, Process* child)
{
    U32 index = at<U32>(p, 0x410)++;
    Handle& slot = at<Handle>(p, 0x418 + sizeof(Handle) * index);
    Handle handle;
    initHandle(handle, child);
    slot = handle;
}

static inline RigidBody* body594(Process* p, Process* owner)
{
    void* physics = at<void*>(owner, 0x210);
    return &at<RigidBody>(at<void*>(physics, 0x48), (U64)at<U32>(p, 0x130) * 0x120);
}

// @func 0x005f8060
void* sub_05f8060(Process* p)
{
    auto* obj = resolve594H(p, 0x138);
    if (!obj)
        return nullptr;
    switch (at<int>(p, 0x16c)) {
    case 1:
        return sub_08d4bb0(skeleton594(at<void*>(obj, 0x210)), at<U32>(p, 0x130));
    case 2:
        return at<void*>(body594(p, obj), 0x40);
    default:
        return nullptr;
    }
}

// @func 0x005f7e70
void sub_05f7e70(Process* p, const Locator& old, const Locator& next)
{
    auto* obj = resolve594(p, 0x138);
    if (!obj)
        return;
    void* target = sub_05f8060(p);
    Vec oldPos = old.m_pos, oldRot = old.m_rot;
    sub_0f6b530(target, &oldPos, &oldRot);
    Vec newPos = next.m_pos, newRot = next.m_rot;
    sub_0fe1630(&newPos, &newRot, target, at<float>(&g_16982c0, 0x59c));
    if (at<int>(p, 0x16c) != 2)
        return;
    sub_0909670(body594(p, obj), at<U32>(p, 0x180));
    if (at<U8>(p, 0x169) && sub_0946fa0((Unk_RigidBodyData*)body594(p, obj))) {
        Vec linear(_mm_setzero_ps()), angular(_mm_setzero_ps());
        sub_0947be0((Unk_RigidBodyData*)body594(p, obj), &linear, &angular, false, false, 10001.0f);
        sub_05f70a0(obj);
    }
}

static inline Locator combine594(const Locator& a, const Locator& b)
{
    return Locator(a.m_pos.m + UnkQ_Rotate(a.m_rot.m, b.m_pos.m), UnkQ_Mul(a.m_rot.m, b.m_rot.m));
}

// [I] 0x5f6dcb..0x5f6f9c: compose the joint transform in object space with the
// three rows stored in the skeleton, then write the resulting 3x4 matrix.
static inline void writePose594(void* data, int index, const Locator& joint, const __m128* rows)
{
    auto* out = at<__m128*>(data, 0x108) + index * 3;
    __m128 columns[4];
    for (int i = 0; i < 4; ++i) {
        __m128 v = _mm_setr_ps(rows[0][i], rows[1][i], rows[2][i], 0);
        columns[i] = UnkQ_Rotate(joint.m_rot.m, v);
    }
    columns[3] += joint.m_pos.m;
    for (int i = 0; i < 3; ++i)
        out[i] = _mm_setr_ps(columns[0][i], columns[1][i], columns[2][i], columns[3][i]);
}

// @func 0x005f6500
void sub_05f6500(Process* p, bool updateBody)
{
    auto* owner = (NdGameObject*)resolve594H(p, 0x138);
    auto* parent = resolve594(p, 0x150);
    auto& previous = at<Locator>(p, 0x110);
    if (!parent || !owner) {
        sub_05f7e70(p, Locator(previous), Locator(previous));
        sub_0a7f5b0(p);
        return;
    }
    auto& offset = at<Locator>(p, 0xd0);
    uint8_t point = at<uint8_t>(p, 0x160);
    Locator base;
    if (point != 0xff) {
        base = sub_05f5e90(parent, point);
    } else {
        __m128 inv = UnkQ_Conj(offset.m_rot.m);
        Locator inverse(UnkQ_Rotate(inv, _mm_setzero_ps() - offset.m_pos.m), inv);
        base = combine594(previous, inverse);
    }
    if (updateBody) {
        Locator current = combine594(base, offset);
        if (at<U8>(p, 0x168)) {
            sub_05f7e70(p, Locator(previous), current);
        } else {
            previous = current;
            Locator bind = at<Locator>(p, 0xf0);
            sub_0fe1630(&bind.m_pos, &bind.m_rot, sub_05f8060(p), at<float>(&g_16982c0, 0x59c));
        }
        return;
    }
    auto* cache = (Unk_AnimDataSub28*)sub_09f88d0(sub_07dcc00(owner));
    Locator body = combine594(base, offset);
    auto* data = at<void*>(sub_07dcc00(owner), 0x18);
    for (U32 i = 0; i < at<U32>(p, 0x170); ++i) {
        auto& joint = at<Joint*>(p, 0x178)[i];
        int index = joint.joint;
        Locator world = combine594(body, joint.local);
        auto* anim = at<void*>(sub_07dcc00(owner), 0x18);
        Locator root = owner->m_boundFrame.GetLocatorWs();
        Unk_AnimJointSqt sqt;
        if (at<U8>(anim, 2))
            sub_09dd2d0(cache, &sqt, index, &world, &root);
        else
            sub_09dd4e0(cache, &sqt, index, &world, &root);
        sub_09f7160(cache, index, (Unk_AnimJointXform*)&sqt);
        sub_09f6c30(cache, index, &world);
        auto* rows = sub_09f6910(cache) + index * 3;
        writePose594(data, index, relative(owner->m_boundFrame.GetLocatorWs(), world), rows);
    }
    if (at<U8>(p, 0x168))
        sub_0a7f5b0(p);
}

// @func 0x005f6340
void sub_05f6340(NdGameObject* p)
{
    p->NdGameObject::vf_348();
    auto& count = at<U32>(p, 0x410);
    for (U32 i = 0; i < count; ++i) {
        if (Process* child = resolve594(p, 0x418 + i * 16))
            sub_05f6500(child, false);
    }
    for (int i = count - 1; i >= 0; --i) {
        if (resolve594(p, 0x418 + i * 16))
            continue;
        auto& dest = at<Handle>(p, 0x418 + i * 16);
        auto& last = at<Handle>(p, 0x418 + 16 * --count);
        dest.m_id = last.m_id;
        dest.m_pRec = last.m_pRec;
    }
}

// @func 0x005f7d80
void sub_05f7d80()
{
    if (!g_15f8eb8)
        return;
    sub_08e3df0();
    for (U32 i = 0; i < g_15f8eb8; ++i) {
        Handle& h = g_15f8ec0[i];
        if (Process* child = Unk_ProcessFromHandle(h))
            sub_05f6500(child, true);
    }
    sub_08e40f0();
}

// @func 0x005f70e0
Process* sub_05f70e0(NdGameObject* p, Process* parent, const char* name, U32 point)
{
    if (at<U32>(p, 0x40c)) {
        struct Attachment {
            Handle owner;
            U32 index;
            U32 pad14;
            Handle parent;
            U8 slot;
        } data = {};
        data.owner.m_pRec = p->m_pHandle;
        data.owner.m_id = p->field_8c;
        data.index = point;
        if (parent) {
            data.parent.m_pRec = parent->m_pHandle;
            data.parent.m_id = parent->field_8c;
        }
        data.slot = name ? FindPointIndexById(points594(parent), StringToStringId(name, true)) : g_115ae20.m_value;
        Unk_SpawnInfo_14ed1f0 info(0x105e76ee, p, nullptr, &data);
        auto* child = sub_0a80bb0(&info, nullptr);
        if (child)
            sub_05f6300(p, child);
        return child;
    }
    if (!name)
        return nullptr;
    alignas(16) U8 params[0x80] = {};
    new (params) Locator(p->m_boundFrame.GetLocatorWs());
    at<U8>(params, 0x65) = g_115ae20.m_value;
    if (parent) {
        at<Unk_ProcessHandleRec*>(params, 0x40) = parent->m_pHandle;
        at<U32>(params, 0x48) = parent->field_8c;
    }
    at<U32>(params, 0x50) = call<U32>(p, 0x260);
    at<U32>(params, 0x58) = StringToStringId(name, true);
    at<U32>(params, 0x5c) = 0x19d64d2a;
    at<U8>(params, 0x60) = 1;
    new (params + 0x20) Locator(GetPointSpec(points594(p), point)->m_offset);
    auto* spawned = sub_07d3b70(params);
    Unk_BoxedValue args[4] = {}, ret;
    args[0].m_type = 12;
    sub_0becb40((void**)&args[0].m_value, params);
    args[1].m_type = 6;
    at<float>(args, 16) = 0.1f;
    sub_0a71ca0(&ret, nullptr, 0, 0x62a2de03, spawned ? spawned->m_pHandle : nullptr,
                spawned ? spawned->field_8c : 0, args, args + 1, args + 2, args + 3);
    at<U8>(call<void*>(p, 0x138), 0x50) |= 4;
    sub_0a7f5b0(p);
    return spawned;
}

static inline void register594(Unk_TypeRecord* record, const char* name, const char* parent, Unk_TypeCreateFn create)
{
    U32 id = StringToStringId(name, true);
    U32 parentId = StringToStringId(parent, true);
    sub_0beb8e0(record, (void*)name, id, create, 0x10000, parentId);
    __cxa_atexit((void(*)(void*))sub_0bebaa0, record, g_1520448);
}

// @func 0x005f8430 sym=_Z11sub_05f8430v
__attribute__((constructor)) void sub_05f8430()
{
    register594(&g_15f8c40, "MeleeActionPackSimpleActor", "NdSimpleObject", (Unk_TypeCreateFn)sub_05f44f0);
    register594(&g_15f8cd0, "MeleeActionPackProcessGameObject", "NdGameObject", (Unk_TypeCreateFn)sub_05f4550);
    g_15f8d60.next = g_15f8d60.prev = reinterpret_cast<Node*>(&g_15f8d60);
    register594(&g_15f8d78, "MeleeImprovWeapon", "NdSimpleObject", (Unk_TypeCreateFn)sub_05f5200);
    register594(&g_15f8e28, "DebrisAttachable", "Process", (Unk_TypeCreateFn)sub_05f7430);
    for (Handle& h : g_15f8ec0) {
        h.m_pRec = nullptr;
        h.m_id = 0;
    }
    sub_001b9a0(&g_15f8f40, "DebrisAttachable", "Active", sub_05f8160, StringToStringId("Active", true), 6);
}
