// TU 595. No original source path. [N] ProcessPlayerGrapple, derived from
// ProcessCharacterSync, registration at 0x5fa960. Reconstruction by player10.
// [V] participant handles at 0x3e8 and 0x3f8 overlap the unknown tail bytes of
// the reconstructed base class. The animation-state save block starts at 0x40c.
#include "unk/process.h"
#include "unk/game-player.h"
#include "unk/game-object.h"
#include "unk/game-ai.h"
#include "unk/anim-layer.h"
#include "unk/joint-modifiers.h"
#include "unk/leg-ik.h"
#include "unk/ndlib-util.h"
#include "unk/startup.h"
#include "unk/msg.h"
#include "unk/assert.h"

using Sync = ProcessCharacterSync;
using Handle = Unk_ProcessHandle;
using Instance = Unk_AnimStateInstance;
using Layer = Unk_AnimStateLayer;
using State = Unk_ProcessStateObj;
void* operator new(size_t);
void* operator new[](size_t);
inline void* operator new(size_t, void* p) { return p; }
void* LookupPointerOrDefault(uint32_t, void*);
void* sub_07dea90(Process*);
Character* sub_00ed3e0(Process*);
void sub_00e9850(void*, Process*);
void sub_00c0830(Character*, bool);
void sub_0428870(Character*, bool, bool);
void* sub_09f9630(void*);
extern const uintptr_t vt_14c6d50[], vt_14c73d0[], vt_14c7418[];
extern uint8_t g_151f734[];
uint32_t g_15f8f60;
Unk_TypeRecord g_15f8f68;
Unk_StateRecord g_15f8ff8;
template<class T> static inline T& at(const void* p, ptrdiff_t offset)
{
    return *(T*)((uint8_t*)p + offset);
}
template<class R, class... A> static inline R call(void* p, int off, A... args)
{
    return ((R(*)(void*, A...))at<const uintptr_t*>(p, 0)[off / 8])(p, args...);
}
static inline Handle handle(Process* o)
{
    return o ? Handle{o->m_pHandle, o->field_8c, 0} : Handle{};
}
static inline Process* resolve(Sync* p, int off)
{
    // The handle is read in memory: the id only after the record test (0x5f8ade).
    const Handle& h = at<Handle>(p, off);
    if (h.m_pRec == nullptr || h.m_id == 0) return nullptr;
    Process* o = h.m_pRec->m_pProcess;
    if (o == nullptr || o->field_8c != h.m_id) return nullptr;
    if (g_177157b | g_177157c) CheckProcessAccessConflict(o);
    if (g_177157d) RecordProcessAccess(o, "", 0, "");
    __builtin_ia32_lfence();
    o->field_46 = 1;
    __builtin_ia32_sfence();
    return o;
}
static inline Process* player(Sync* p) { return resolve(p, 0x3e8); }
static inline Process* other(Sync* p) { return resolve(p, 0x3f8); }
static inline void* control(Process* p) { return sub_07dcc00((NdGameObject*)p); }
static inline Layer* layer(Process* p) { return sub_09fad80(control(p)); }
static inline Unk_AnimTable* table(Process* p) { return (Unk_AnimTable*)sub_09f9640(control(p)); }
static inline Unk_AnimData* animData(Process* p) { return (Unk_AnimData*)sub_07dea90(p); }
static inline void notify(Process* p, uint32_t msg)
{
    Unk_BoxedValue out, args[4] = {};
    sub_0a71ca0(&out, nullptr, 0, msg, p->m_pHandle, p->field_8c, args, args+1, args+2, args+3);
}
static inline void enqueue(Process* p)
{
    auto& lock = at<uint64_t>(g_172ad80, 0x2a30);
    uint64_t tries = 1;
    while (lock != 0 || !__sync_bool_compare_and_swap(&lock, 0, ~0ull)) {
        if (tries >= 10001) sub_0c823f0(1);
        _mm_pause();
        ++tries;
    }
    _mm_lfence();
    uint32_t index = at<uint32_t>(g_172ad80, 0x2a0c)++;
    auto& entry = at<Handle>(g_172ad80, 0x2018 + 0x50 * (size_t)index);
    entry.m_pRec = p ? p->m_pHandle : nullptr;
    entry.m_id = p ? p->field_8c : 0;
    _mm_sfence();
    __atomic_exchange_n(&lock, 0, __ATOMIC_SEQ_CST);
}

// @func 0x005f8690
void* sub_05f8690(void*, void* memory)
{
    if (!memory) memory = operator new(0x420);
    auto* p = new (memory) Sync;
    at<const uintptr_t*>(p, 0) = vt_14c6d50 + 2;
    at<Handle>(p, 0x3e8).m_pRec = nullptr;
    at<Handle>(p, 0x3e8).m_id = 0;
    at<Handle>(p, 0x3f8).m_pRec = nullptr;
    at<Handle>(p, 0x3f8).m_id = 0;
    at<uint16_t>(p, 0x410) = 0;
    return p;
}

// @func 0x005f90f0
void* sub_05f90f0(Sync* p) { return LookupPointerOrDefault(at<uint32_t>(p, 0x408), nullptr); }

// @func 0x005f8a50
void sub_05f8a50(Sync* p, Process* actor)
{
    if (sub_05f90f0(p)) {
        auto* t = table(actor);
        sub_09d7e70(t, 0x3d7634d6);
        PushRemap(t, 0x3d7634d6, at<uint32_t>(sub_05f90f0(p), 0));
    }
}

// @func 0x005f8730
int sub_05f8730(Sync* p, Unk_ProcessSpawnInfo* spawn)
{
    int status = p->Sync::vf_60(spawn);
    if (status > 0) return status;
    void* data = at<void*>(spawn, 0x28);
    auto*& target = at<Process*>(data, 0);
    auto*& actor = at<Process*>(data, 8);
    auto* npc = sub_0095ba0(target);
    auto* simple = sub_00ed3e0(target);
    p->AddCharacter((NdGameObject*)actor);
    p->AddCharacter((NdGameObject*)target);
    at<Handle>(p, 0x3e8) = handle(actor);
    at<Handle>(p, 0x3f8) = handle(target);
    at<uint32_t>(p, 0x408) = at<uint32_t>(data, 16);
    if (npc) {
        auto* m = at<void*>(at<void*>(at<void*>(npc, 0x610), 8), 0x18);
        call<void>(call<void*>(m, 0xe0), 0xa8, p);
    } else if (simple) {
        sub_00e9850(sub_00eda50((Process*)simple), p);
    }
    sub_05f8a50(p, actor);
    sub_05f8a50(p, target);
    if (npc) call<void>(call<void*>(at<void*>(npc, 0x610), 0x40), 0xf8);
    call<void>(at<void*>(actor, 0x1088), 0x200);
    sub_09ce110(layer(target), 0xff);
    sub_091dd60(at<void*>(target, 0x210), 7);
    if (npc) {
        sub_00c0830(npc, true);
        if (g_15dee08[0x32]) sub_0428870(npc, true, true);
    } else if (simple) {
        at<uint8_t>(simple, 0x3ba) |= 1;
    }
    enqueue(p);
    return status;
}

// @func 0x005fa460
void sub_05fa460(uint8_t* state, Unk_AnimData* data)
{
    state[0] = data->GetStateA(0);
    state[1] = data->GetStateA(1);
    state[4] = 0;
    state[5] = 1;
}

// @func 0x005fa570
void sub_05fa570(uint8_t* state, Unk_AnimData* data)
{
    if (state[5]) {
        state[2] = data->GetStateB(0);
        state[3] = data->GetStateB(1);
    }
}

// @func 0x005fa4a0
void sub_05fa4a0(Sync* p)
{
    if (Process* target = other(p)) sub_05fa570(&at<uint8_t>(p, 0x40c), animData(target));
}

// @func 0x005f9c60
void sub_05f9c60(Sync* p)
{
    if (Process* target = other(p)) {
        sub_05fa460(&at<uint8_t>(p, 0x40c), animData(target));
        animData(target)->SetStateA(0, 1);
        animData(target)->SetStateB(0, 3);
        animData(target)->SetStateA(1, 2);
        animData(target)->SetStateB(1, 5);
    }
}

// @func 0x005f9da0
void sub_05f9da0(Sync* p)
{
    if (Process* target = other(p)) {
        auto* simple = sub_09f9d20(control(target), 0x7668dbb7);
        if (simple) sub_09c6e90((AnimLayer*)simple, 1, 0.2f);
    }
}

// @func 0x005f8f40
void sub_05f8f40(Sync*, Process* actor) { sub_09d7e70(table(actor), 0x3d7634d6); }

// @func 0x005f8b70
void sub_05f8b70(Sync* p)
{
    if (Process* target = other(p)) {
        if (g_151f734[0x22]) {
            sub_0c84ff0(22, 1);
            sub_0c84ff0(22, 0);
        }
        notify(target, 0x08d420e7);
        sub_05f8f40(p, target);
        sub_05fa4a0(p);
        sub_05f9da0(p);
        auto* npc = sub_0095ba0(target);
        auto* simple = sub_00ed3e0(target);
        if (!(npc ? call<bool>(npc, 0x6c0) : simple && at<int16_t>(simple, 0x3b8) < 0)) {
            sub_091dd60(at<void*>(target, 0x210), 6);
            Layer* dst = layer(target);
            Unk_AnimFadeParams params;
            params.m_a0 = 0;
            params.m_a4 = params.m_a8 = 0.2f;
            params.m_c8 = 1;
            params.m_hasApRef = params.m_c9_9 = 0;
            sub_09cd0d0(dst, 0x5d2424dc, &params);
        }
        if (npc) {
            sub_00c0830(npc, false);
            if (g_15dee08[0x32]) sub_0428870(npc, false, false);
        } else if (simple) {
            at<uint8_t>(simple, 0x3ba) &= ~1;
        }
    }
    at<Handle>(p, 0x3f8) = {};
}

// @func 0x005f8ac0
void sub_05f8ac0(Sync* p, Process* actor)
{
    if (other(p) == actor && actor) sub_05f8b70(p);
    sub_0a7f5b0(p);
}

// @func 0x005f8e60
void sub_05f8e60(Sync* p)
{
    auto& h = at<Handle>(p, 0x3f8);
    if (h.m_pRec && h.m_id && h.m_pRec->m_pProcess && h.m_pRec->m_pProcess->field_8c == h.m_id)
        sub_05f8b70(p);
    if (auto* actor = player(p)) sub_05f8f40(p, actor);
    p->Sync::vf_158();
}

// @func 0x005f8f70
BoundFrame sub_05f8f70(Sync* p)
{
    auto* actor = player(p);
    BoundFrame out;
    sub_09ce530(layer(actor), &out);
    return out;
}

// @func 0x005f9030
bool sub_05f9030(Sync* p) { return at<uint8_t>(sub_09fbdb0(layer(player(p))), 0x68) & 8; }

// @func 0x005f90e0
void sub_05f90e0(Sync* p) { p->Sync::vf_648(); }

// @func 0x005f9100
void sub_05f9100(Sync*) {}

// @func 0x005f9900
void sub_05f9900(Sync* p) { p->Sync::vf_658(); }

// @func 0x005f9e60
State* sub_05f9e60(const Unk_StateRecord* record, void*)
{
    auto* p = (State*)operator new(0x18);
    at<const uintptr_t*>(p, 0) = vt_14c73d0 + 2;
    p->m_pRecord = record;
    return p;
}

// @func 0x005f9e90
bool sub_05f9e90(Sync* p) { return sub_0a802a0(p, &g_15f8ff8); }

// @func 0x005f9ea0
int sub_05f9ea0(Sync*) { return 24; }

// @func 0x005f9eb0
void sub_05f9eb0(Sync*) {}

// @func 0x005fa5b0
void sub_05fa5b0(Sync* p) { p->NdGameObject::~NdGameObject(); }

// @func 0x005fa5c0
void sub_05fa5c0(Sync* p)
{
    p->NdGameObject::~NdGameObject();
    operator delete(p);
}

// @func 0x005fa5e0
void sub_05fa5e0(State* p) { p->State::~State(); }

// @func 0x005fa5f0
void sub_05fa5f0(State* p)
{
    p->State::~State();
    operator delete(p);
}

// @func 0x005fa610
void sub_05fa610(State*) {}

// @func 0x005fa620
void sub_05fa620(Sync::Active* state)
{
    state->Sync::Active::Update();
    enqueue(state->m_pOwner);
}

// @func 0x005f9150
void sub_05f9150(Sync* p)
{
    if (at<uint8_t>(p, 0x40) & 4) return;
    Process* target = other(p);
    Process* actor = player(p);
    if (!actor || !target) {
        sub_0a7f5b0(p);
        return;
    }
    sub_09fbd50(layer(other(p)))->sub_09e2e50();
    sub_09fbd50(layer(player(p)))->sub_09e2e50();
    if (!at<bool>(p, 0x411)) sub_05f9c60(p);
    notify(target, 0x12426a6b);
    sub_09ce110(layer(target), 0xff);
    for (int i = 0; ; ++i) {
        auto* req = sub_09cd620(layer(actor), i);
        if (!req) break;
        if (req->m_id == 0x00ffffff || req->m_dd != 8) continue;
        uint32_t name = at<uint32_t>(req, 0xe0);
        if (!name) continue;
        if (req->m_dc == 4) {
            Layer* dst = layer(target);
            Unk_AnimFadeParams params;
            auto& src = req->m_params;
            params.m_a0 = src.m_a0;
            params.m_a4 = src.m_a4;
            params.m_a8 = src.m_a8;
            params.m_c8 = src.m_c8;
            params.m_c9_2 = src.m_c9_2;
            params.m_c9_3 = src.m_c9_3;
            params.m_apRef = src.m_apRef;
            params.m_hasApRef = 1;
            params.m_c9_9 = 0;
            sub_09cd0d0(dst, name, &params);
        } else if (req->m_dc == 2) {
            sub_05f8f70(p);
            sub_09cd8e0(layer(target), name, req->m_de & 1 ? nullptr : &req->m_params.m_apRef, -1.0f);
        }
    }

    auto* a = sub_09f9630(control(actor));
    auto* b = sub_09fa7b0(control(actor));
    auto* c = sub_09fa7a0(control(actor));
    auto* ta = sub_09f9630(control(target));
    auto* tb = sub_09fa7b0(control(target));
    auto* tc = sub_09fa7a0(control(target));
    at<uint32_t>(a, 0xc8) = at<uint32_t>(a, 0x78);
    at<uint32_t>(a, 0xcc) = at<uint32_t>(a, 0x90);
    at<uint64_t>(a, 0xd0) = at<uint64_t>(b, 0x120);
    __builtin_memcpy(&at<uint8_t>(ta, 0x184), &at<uint8_t>(a, 0xb0), 0x34);
    at<uint32_t>(tb, 4) = at<uint32_t>(b, 4);
    at<uint32_t>(tc, 4) = at<uint32_t>(c, 0x90);
    at<uint32_t>(ta, 0x24c) = at<uint32_t>(a, 0x1b8);
    at<uint32_t>(ta, 0x248) = at<uint32_t>(a, 0x1b4);

    auto* dst = sub_09f9d20(control(target), 0x7668dbb7);
    auto* src = sub_09f9d20(control(actor), 0x7668dbb7);
    if (src) {
        if (!dst) {
            void* ctrl = control(target);
            control(target);
            dst = (Unk_AnimSimpleLayer*)sub_09f9460(ctrl, 0x7668dbb7, 2, 15);
            Unk_AnimSimplePlayParams params;
            sub_09e1050(dst, 0xd1d284ac, &params);
        }
        sub_09f5190((AnimLayer*)dst, call<float>(src, 8));
    } else if (dst) {
        sub_05f9da0(p);
    }
}

// @func 0x005f9110
// step is 32-bit: kept in ebx and passed on zero-extended (mov esi, ebx at 0x5f9138).
void sub_05f9110(Sync* p, uint32_t step, uint32_t bucket)
{
    if (step == 4 && bucket == 1) sub_05f9150(p);
    sub_057de20(p, step, bucket);
}

// [V] Non-const overload of GetModifier at 0xa0d160.
void* sub_0a0d160(void*, int) __asm__("_ZN18Unk_JointModifiers11GetModifierEi");
static inline void* modifier(void* mods) { return sub_0a0d160(mods, 1); }

// @func 0x005f9910
void sub_05f9910(Sync* p)
{
    p->Sync::vf_650();
    auto* target = other(p);
    auto* npc = sub_0095ba0(target);
    auto* simple = sub_00ed3e0(target);
    if (!target) return;
    Unk_LegIkHeightsResult targetIk;
    if (auto* mods = call<void*>(target, 0x308)) targetIk = call<Unk_LegIkHeightsResult>(modifier(mods), 0x88);
    auto* actor = player(p);
    auto& controller = at<void*>(actor, 0x10b0);
    auto actorIk = call<Unk_LegIkHeightsResult>(controller, 0xf0);
    bool disabled = npc ? call<bool>(npc, 0x6c0) : simple && at<int16_t>(simple, 0x3b8) < 0;
    if (disabled || !actorIk.m_valid) return;
    auto offset = [&]() { return npc ? at<float>(npc, 0x6a4) : simple ? at<float>(simple, 0x794) : 0.0f; };
    if (!targetIk.m_valid) {
        call<void>(controller, 0xe8, offset());
        return;
    }
    auto x = sub_07f1860(actorIk.m_heights);
    auto y = sub_07f1860(targetIk.m_heights);
    float dy = offset();
    float average = (x.m_8 + (y.m_8 + dy)) * 0.5f;
    float ceiling = y.m_0 + dy < x.m_0 ? y.m_0 + dy : x.m_0;
    float floor = y.m_4 + dy > x.m_4 ? y.m_4 + dy : x.m_4;
    float level = average > floor ? average : floor;
    level = level < ceiling ? level : ceiling;
    call<void>(controller, 0xe8, level);
    call<void>(modifier(call<void*>(target, 0x308)), 0x90, level - dy);
    Locator actorLoc, targetLoc;
    sub_09ce590(layer(actor), &actorLoc);
    sub_09ce590(layer(target), &targetLoc);
}

struct Unk_InstanceList595
{
    uint32_t count, capacity;
    Instance** items;
    explicit Unk_InstanceList595(uint32_t n) : count(0), capacity(n), items(n ? new Instance*[n] : nullptr) {}
};
struct Unk_Visitor595
{
    const uintptr_t* vtable;
    Unk_InstanceList595* list;
};

// @func 0x005fa870
void sub_05fa870(Unk_Visitor595*) {}

// @func 0x005fa880
void sub_05fa880(Unk_Visitor595* p) { operator delete(p); }

// @func 0x005fa890
int sub_05fa890(Unk_Visitor595*) { return 0; }

// @func 0x005fa8a0
bool sub_05fa8a0(Unk_Visitor595* p, Instance* instance, int* value)
{
    auto* list = p->list;
    RECON_ASSERTF(list->count < list->capacity, "m_size < m_allocSize",
                  "../../shared/src\\corelib/containers/list-array.h", "PushBack", 196,
                  "ListArray: m_size(%u) met or exceeded m_allocSize(%u)", list->count, list->capacity);
    list->items[list->count++] = instance;
    *value = 0;
    return true;
}

// @func 0x005fa950
int sub_05fa950(Unk_Visitor595*) { return 0; }

// @func 0x005fa6e0
int sub_05fa6e0(Unk_Visitor595* visitor, Layer* state, int initial)
{
    if (!state) return initial;
    uint32_t n = at<uint32_t>(state, 0x4c0);
    int combined = initial;
    for (uint32_t i = 0; i < n; ++i) {
        auto* track = at<Unk_AnimStateInstanceTrack**>(state, 0x4b8)[n - i - 1];
        if (!track) continue;
        int local = initial;
        for (int j = track->m_numInstances - 1, k = 0; j >= 0; --j, ++k) {
            Instance* instance = track->sub_09b7380(j);
            int value;
            if (!instance || !call<bool>(visitor, 0x18, instance, &value)) continue;
            float a = k ? instance->m_148 : 1;
            float b = k ? instance->m_154 : 1;
            local = call<int>(visitor, 0x20, &local, &value, b < a ? b : a, a, b);
        }
        float a = 1, b = 1, c = 1;
        if (i) {
            a = track->sub_09b7760();
            b = track->sub_09b7790();
            c = track->sub_09b77c0();
        }
        combined = call<int>(visitor, 0x20, &combined, &local, a, b, c);
    }
    return combined;
}

static inline bool compatible(uint32_t id)
{
    switch (id) {
    case 0x8ca02c5f: case 0x9032d901: case 0x92bde9cd: case 0x147ec71f:
    case 0x24e2bedc: case 0x35882f97: case 0x9851444b: case 0xb326f4ff:
    case 0xe1410598: case 0x3dcd9f90: case 0x7c770f58: case 0x46193678: return true;
    default: return false;
    }
}

// @func 0x005f9ec0
void sub_05f9ec0(Sync* p)
{
    Process* target = other(p);
    Process* actor = player(p);
    if (!actor || !target) return;
    auto& origin = at<BoundFrame>(actor, 0xd0);
    BoundFrame ref(origin);
    uint32_t key = 0xeb87513f;
    Layer* src = layer(actor);
    Layer* dst = layer(target);
    uint32_t n = sub_09fbc70(src), m = sub_09fbc70(dst);
    ScopedTempAllocator temp("", 0, "");
    Unk_InstanceList595 first(n), second(m);
    Unk_Visitor595 visitor = {vt_14c7418 + 2, &first};
    sub_05fa6e0(&visitor, src, 0);
    visitor.list = &second;
    sub_05fa6e0(&visitor, dst, 0);
    for (uint32_t i = 0; i < n && i < m; ++i) {
        Instance* from = first.items[i];
        Instance* to = second.items[i];
        uint32_t b = to->sub_09e2b40();
        uint32_t a = from->sub_09e2b40();
        if (a != b && !(compatible(a) && compatible(b))) continue;
        alignas(16) Unk_AnimEvalResult result;
        if (!from->sub_09b6a50(&key, 1, &result, false, nullptr, false)) continue;
        Locator base = origin.GetLocatorWs();
        Locator loc(UnkQ_Rotate(base.m_rot.m, at<__m128>(&result, 0x20)) + base.m_pos.m,
                    UnkQ_Mul(base.m_rot.m, at<__m128>(&result, 0x10)));
        ref.SetLocatorWs(loc);
        ref.GetLocatorWs();
        to->sub_09e2cc0(ref);
    }
}

// @func 0x005fa440
void sub_05fa440(Sync* p, Unk_Event* event)
{
    if (at<uint32_t>(event, 0) == 0x226084b1) sub_05f9ec0(p);
    else p->NdGameObject::vf_78(event);
}

// @func 0x005fa960 sym=_Z11sub_05fa960v
__attribute__((constructor)) void sub_05fa960()
{
    g_15f8f60 = 0;
    static const char name[] = "ProcessPlayerGrapple";
    uint32_t id = StringToStringId(name, true);
    sub_0beb8e0(&g_15f8f68, (void*)name, id, sub_05f8690, 0x10000, StringToStringId("ProcessCharacterSync", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_15f8f68, g_1520448);
    sub_001b9a0(&g_15f8ff8, name, "Active", sub_05f9e60, StringToStringId("Active", true), 4);
}
