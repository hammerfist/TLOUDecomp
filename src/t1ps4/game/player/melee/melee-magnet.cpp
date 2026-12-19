// TU 576 reconstruction by player9.
#include "unk/melee-magnet.h"

#define MAGNET_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/melee/melee-magnet.cpp"

namespace {
template<class T>
T& field(void* p, U32 offset)
{
    return *reinterpret_cast<T*>(static_cast<U8*>(p) + offset);
}
template<class T = void*>
T invoke(void* p, U32 offset)
{
    auto* fn = field<void*>(field<void*>(p, 0), offset);
    return reinterpret_cast<T (*)(void*)>(fn)(p);
}
template<class T>
void relocate(T*& ptr, I64 delta, uintptr_t lo, uintptr_t hi)
{
    char* q = reinterpret_cast<char*>(ptr);
    if (q < reinterpret_cast<char*>(hi) && q >= reinterpret_cast<char*>(lo) && q)
        ptr = reinterpret_cast<T*>(q + delta);
}
U64 frame()
{
    return field<U64>(g_156a480, 0x30);
}
// File-local view: per-mode records of 0x48 bytes, the frame word at +0x58 of the first one.
// The image indexes the record array with the selected mode (lea *9, *8), not a folded offset.
struct ModeRecord576 { I32 frame; U8 unk[0x44]; };   // UNRESOLVED: the rest of each record
I32 modeFrame()
{
    auto* clock = g_156a480;   // read before the mode test
    U32 mode = Unk_NetIsNetGame() ? 7 : 1;
    return (&field<ModeRecord576>(clock, 0x58))[mode].frame;
}
void setNpc(Unk_ProcessHandle& h, Process* npc)
{
    h.m_pRec = npc ? npc->m_pHandle : nullptr;
    h.m_id = npc ? npc->field_8c : 0;
}
Process* resolve(const Unk_ProcessHandle& h)
{
    return Unk_ProcessFromHandleNoMark(h.m_pRec, h.m_id);
}
}

// @func 0x005ae050
bool sub_05ae050(Process* npc)
{
    Unk_BoxedValue result, args[4] = {};
    sub_0a71ca0(&result, nullptr, 0, 0x6584ecf7, npc ? npc->m_pHandle : nullptr,
                npc ? npc->field_8c : 0, &args[0], &args[1], &args[2], &args[3]);
    return result.m_type && U8(result.m_value);
}

// @func 0x005ae100
void sub_05ae100(void* value)
{
    struct Access {
        Unk_NpcMgrLock* lock;
        U8 pad[0x18];
        Unk_NpcManager* mgr;
    } access;
    sub_00d5a50(&access);
    const U32 count = access.mgr->m_numNpc;
    for (U32 i = 0; i < count; ++i) {
        auto h = sub_00d1380(access.mgr, i);
        Unk_BoxedValue arg, empty[3] = {};
        arg.m_type = 9;
        sub_0becb40(reinterpret_cast<void**>(&arg), value);
        sub_0a72150(nullptr, 0, &g_176fe00, 0x8445aef4, h.m_pRec, h.m_id,
                    &arg, &empty[0], &empty[1], &empty[2]);
    }
    auto* lock = access.lock;
    __builtin_ia32_sfence();
    if (lock->m_owner == Unk_NpcMgrLockOwnerId() && --lock->m_count == 0)
        __sync_lock_test_and_set(&lock->m_owner, I64(0));
}

// @func 0x005ae250
void sub_05ae250(Unk_05b2d60* slot)
{
    setNpc(slot->npc, nullptr);
    slot->id = 0;
}

// @func 0x005aeca0
void sub_05aeca0(I32* stamp, Character* npc)
{
    void* action = invoke(npc, 0x7f8);
    if (action && sub_05d51c0(action) && sub_05d51c0(action) != npc)
        *stamp = modeFrame();
}

// @func 0x005aed20
void sub_05aed20(Unk_05b2d60* slot, Process* npc)
{
    if (npc) {
        // Both handle words are read before either is stored: built as a value, then copied.
        Unk_ProcessHandle value;
        value.m_pRec = npc->m_pHandle;
        value.m_id = npc->field_8c;
        slot->npc = value;
    }
}

// @func 0x005aed40
NpcSemaphore::NpcSemaphore(U32 key, U32 maxUsers)
{
    for (auto& h : storage)
        setNpc(h, nullptr);
    count = 0;
    capacity = maxUsers < 4 ? maxUsers : 4;
    holders = storage;
    id = key;
    limit = capacity;
    RECON_ASSERT(maxUsers <= 4, "maxUsers <= kMaxHolders", MAGNET_FILE, "NpcSemaphore", 0xef);
}

// @func 0x005aede0
void sub_05aede0(NpcSemaphore* self, I64 delta, uintptr_t lo, uintptr_t hi)
{
    relocate(self->holders, delta, lo, hi);
}

// @func 0x005aee00
bool sub_05aee00(NpcSemaphore* self, Process* npc)
{
    for (U32 i = 0; i < self->count; ++i)
        if (resolve(self->holders[i]) == npc)
            return true;
    if (self->count >= self->capacity)
        return false;
    RECON_ASSERTF(self->count < self->capacity, "m_size < m_allocSize",
                  "../../shared/src\\corelib/containers/list-array.h", "PushBack", 0xc4,
                  "ListArray: m_size(%u) met or exceeded m_allocSize(%u)", self->count, self->capacity);
    setNpc(self->holders[self->count++], npc);
    return true;
}

// @func 0x005aef90
bool sub_05aef90(NpcSemaphore* self, Process* npc)
{
    for (U32 i = 0; i < self->count; ++i) {
        auto& h = self->holders[i];
        if (resolve(h) == npc) {
            const auto& last = self->holders[self->count - 1];
            h.m_id = last.m_id;
            h.m_pRec = last.m_pRec;
            --self->count;
            return true;
        }
    }
    return false;
}

// @func 0x005af0a0
void sub_05af0a0(Unk_05af120* list, I64 delta, uintptr_t lo, uintptr_t hi)
{
    const U32 count = list->count;
    for (size_t i = 0; i < count; ++i) {
        auto** data = list->data;
        if (data[i])
            sub_05aede0(data[i], delta, lo, hi);
        relocate(data[i], delta, lo, hi);
    }
    relocate(list->data, delta, lo, hi);
}

// @func 0x005af120
NpcSemaphore* sub_05af120(const Unk_05af120* list, U32 id)
{
    // Q14: Walk the semaphore array with the end pointer as the loop bound.
    for (auto* entryIt = list->data; entryIt != list->data + list->count; ++entryIt)
        if ((*entryIt)->id == id)
            return (*entryIt);
    return nullptr;
}

// @func 0x005af170
void sub_05af170(Unk_05afd30* self)
{
    for (auto& slot : self->slots) {
        sub_05ae250(&slot);
        slot.frame = 0;
    }
    self->semaphores = {};
    self->field_110 = 0;
    for (auto& request : self->storage) {
        setNpc(request.npc, nullptr);
        request.result = nullptr;
    }
    self->count = self->capacity = 0;
    self->requests = nullptr;
    __sync_lock_test_and_set(&self->lock, I64(0));
    self->field_240 = 0;
    setNpc(self->owner, nullptr);
}

// @func 0x005af3d0
void sub_05af3d0(Unk_05afd30* self, Process* owner)
{
    setNpc(self->owner, owner);
    auto& list = self->semaphores;
    list.count = 0;
    list.capacity = 4;
    list.data = new NpcSemaphore*[4];
    const U32 keys[] = {0xfd2167a6, 0xa07fb4f7, 0xa6afe3e2};
    for (U32 key : keys) {
        auto* semaphore = new NpcSemaphore(key, 1);
        RECON_ASSERTF(list.count < list.capacity, "m_size < m_allocSize",
                      "../../shared/src\\corelib/containers/list-array.h", "PushBack", 0xc4,
                      "ListArray: m_size(%u) met or exceeded m_allocSize(%u)", list.count, list.capacity);
        list.data[list.count++] = semaphore;
    }
    self->field_110 = 0;
    self->frame = 0;
    self->count = 0;
    self->capacity = 8;
    self->requests = self->storage;
}

// @func 0x005af760
void sub_05af760(Unk_05afd30* self, Process* npc)
{
    RemoveNpc(self, npc);
    Unk_SpinLockAcquire(&self->lock);
    Unk_05b2fb0 request;
    sub_05b2fb0(&request, npc);
    RECON_ASSERTF(self->count < self->capacity, "m_size < m_allocSize",
                  "../../shared/src\\corelib/containers/list-array.h", "PushBack", 0xc4,
                  "ListArray: m_size(%u) met or exceeded m_allocSize(%u)", self->count, self->capacity);
    auto& dst = self->requests[self->count++];
    dst.npc.m_pRec = request.npc.m_pRec;
    dst.npc.m_id = request.npc.m_id;
    dst.result = nullptr;
    dst.frame = request.frame;
    Unk_SpinLockRelease(&self->lock);
}

// @func 0x005af8b0
void RemoveNpc(Unk_05afd30* self, Process* pNpc)
{
    Unk_SpinLockAcquire(&self->lock);
    RECON_ASSERT(pNpc, "pNpc", MAGNET_FILE, "RemoveNpc", 0x187);
    Unk_05b2fb0* found = nullptr;
    for (U32 i = 0; i < self->count; ++i) {
        auto& h = self->requests[i].npc;
        auto* pCurNpc = Unk_ProcessFromHandle(h.m_pRec, h.m_id);
        RECON_ASSERT(pCurNpc, "pCurNpc", MAGNET_FILE, "RemoveNpc", 0x18d);
        if (pCurNpc == pNpc)
            found = &self->requests[i];
    }
    if (found) {
        auto* result = found->result;
        for (U32 i = 0; i < self->semaphores.count; ++i) {
            auto* pSem = self->semaphores.data[i];
            RECON_ASSERT(pSem, "pSem", MAGNET_FILE, "RemoveNpc", 0x1a3);
            sub_05aef90(pSem, pNpc);
        }
        if (result && sub_05afd30(self))
            sub_0899850(result);
        found->result = nullptr;
        *found = self->requests[self->count - 1];
        --self->count;
    }
    Unk_SpinLockRelease(&self->lock);
}

// @func 0x005afc60
void sub_05afc60(Unk_05afd30* self)
{
    if (!self->count)
        return;
    auto* request = self->requests;
    while (request != self->requests + self->count) {
        auto& h = request->npc;
        if (h.m_pRec && h.m_id && h.m_pRec->m_pProcess && h.m_pRec->m_pProcess->field_8c == h.m_id) {
            ++request;
            continue;
        }
        if (request->result && sub_05afd30(self))
            sub_0899850(request->result);
        request->result = nullptr;
        *request = self->requests[self->count - 1];
        --self->count;
    }
}

// @func 0x005afd30
bool sub_05afd30(const Unk_05afd30* self)
{
    return frame() - self->frame < 2;
}

// @func 0x005afd50
void sub_05afd50(Unk_05afd30* self, I64 delta, uintptr_t lo, uintptr_t hi)
{
    sub_05af0a0(&self->semaphores, delta, lo, hi);
    const U32 count = self->count;
    for (U32 i = 0; i < count; ++i)
        relocate(self->requests[i].result, delta, lo, hi);
    relocate(self->requests, delta, lo, hi);
}

// @func 0x005b0290
void sub_05b0290(Unk_05afd30* self)
{
    if (frame() - self->frame != 1)
        return;
    const U32 count = self->count;
    for (U32 i = 0; i < count; ++i) {
        auto* result = self->requests[i].result;
        if (result && result->m_pCounter)
            sub_0899850(result);
    }
}

// @func 0x005b0bd0
U32 GetBehaviorListId(void* self, Process* npc)
{
    auto* settings = static_cast<U8*>(self) + 0x1030;
    if (!npc || !sub_0246d20(settings))
        return 0;
    const U32* ids = *sub_0246d20(settings);
    const U8 faction = field<U8>(npc, 0x178);
    if (faction == sub_0062a50())
        return ids[0];
    if (faction == sub_0062a60() || faction == sub_0062ac0() || faction == sub_0062ae0() ||
        faction == sub_0062ab0() || faction == sub_0062ad0())
        return ids[1];
    if (faction == sub_0062a70())
        return ids[2];
    if (faction == sub_0062a80() || sub_0bebb00(field<const void*>(npc, 0x38), 0x475cc7cb))
        return ids[3];
    if (faction == sub_0062a90() || faction == sub_0062b30())
        return ids[4];
    if (faction == sub_0062af0())
        return ids[5];
    if (faction == sub_0062b10() || faction == sub_0062b20()) {
        U32 bit = field<U32>(g_156feb0, 0x14);
        U64 word = field<U64>(field<void*>(npc, 0x38), 0x20 + (bit >> 6) * 8);
        return ids[(word >> (bit & 63)) & 1];
    }
    RECON_ASSERT(false, "false && \"Unknown faction id\"", MAGNET_FILE, "GetBehaviorListId", 0x5ac);
    return 0;
}

// @func 0x005b12c0
Unk_05b12c0 sub_05b12c0(Unk_05afd30* self, Process* npc)
{
    for (U32 i = 0; i < self->count; ++i) {
        auto* result = self->requests[i].result;
        if (result && sub_05afd30(self))
            sub_0899850(result);
        auto& h = self->requests[i].npc;
        if (Unk_ProcessFromHandle(h.m_pRec, h.m_id) != npc)
            continue;
        if (result && result->field_421 && result->m_count > 0 && result->m_count <= 64)
            return {reinterpret_cast<const Unk_PathWaypoints*>(result)->sub_08975f0(), 1};
        break;
    }
    return {0.0f, 0};
}

// @func 0x005b1b60
void* sub_05b1b60(Process* p)
{
    if (auto* player = sub_049c950(p))
        return invoke(field<void*>(player, 0x1170), 0x120);
    if (auto* net = sub_03aded0(p))
        return reinterpret_cast<U8*>(net) + 0xc7a0;
    if (auto* npc = sub_0095ba0(p)) {
        auto* owner = field<void*>(field<void*>(npc, 0x610), 8);
        auto* controller = invoke(field<void*>(owner, 0x18), 0xe0);
        return invoke(controller, 0xc8);
    }
    return nullptr;
}

// @func 0x005b27e0
Unk_ProcessFrames sub_05b27e0(const Unk_05afd30* self, U32 id)
{
    Unk_ProcessFrames time;
    time.m_value = 0;
    for (auto& slot : self->slots) {
        if (slot.id == id) {
            time.m_value = slot.frame;
            break;
        }
        if (!slot.id)
            break;
    }
    return time;
}

// @func 0x005b2880
bool sub_05b2880(Process* npc, Unk_PathFindResults* result, float distance)
{
    if (!(distance < 20.0f) || !field<U8>(result, 0x426))
        return false;
    auto& transform = field<BoundFrame>(npc, 0xd0);
    // INFERRED: position and rotation helpers; their inlined locators share one frame slot.
    auto positionWs = [](BoundFrame& bf) { return bf.GetLocatorWs().m_pos; };
    auto rotationWs = [](BoundFrame& bf) { return bf.GetLocatorWs().m_rot; };
    __m128 delta = _mm_sub_ps(result->m_points[1].m, positionWs(transform).m);
    // Q14: swapped-pair add order of the dot products.
    __m128 direction = UnkV_NormalizeOr(delta, UnkV_Dot3P(delta, delta), _mm_setzero_ps());
    __m128 q = rotationWs(transform).m;
    __m128 x = _mm_permute_ps(q, 0), y = _mm_permute_ps(q, 0x55);
    __m128 z = _mm_permute_ps(q, 0xaa), w = _mm_permute_ps(q, 0xff);
    __m128 fx = _mm_add_ps(_mm_mul_ps(x, z), _mm_mul_ps(w, y));
    __m128 fy = _mm_sub_ps(_mm_mul_ps(y, z), _mm_mul_ps(w, x));
    __m128 fz = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(_mm_mul_ps(x, x), _mm_mul_ps(y, y)));
    __m128 half = _mm_unpackhi_ps(_mm_unpackhi_ps(fx, fz), fy);
    __m128 forward = _mm_add_ps(_mm_add_ps(half, half), _mm_setr_ps(0, 0, 1, 0));
    if (_mm_movemask_ps(_mm_cmplt_ps(_mm_set1_ps(0.707f), UnkV_Dot3P(forward, direction))) == 15)
        return true;
    return false;
}

// @func 0x005b29f0
bool sub_05b29f0(Unk_05afd30* self, void* target)
{
    const U32 count = self->count;
    for (U32 i = 0; i < count; ++i) {
        auto& h = self->requests[i].npc;
        auto* npc = Unk_ProcessFromHandle(h.m_pRec, h.m_id);
        if (npc && invoke(npc, 0xb90) == target && sub_05ae050(npc))
            return false;
    }
    return true;
}

// @func 0x005b2bb0
bool sub_05b2bb0(Unk_05afd30* self, U32 id, Process* npc)
{
    // [V 0x5b2bf4] The acquisition result is returned; false only without a semaphore.
    if (auto* semaphore = sub_05af120(&self->semaphores, id))
        return sub_05aee00(semaphore, npc);
    return false;
}

// @func 0x005b2c00
bool sub_05b2c00(Unk_05afd30* self, U32 id, Process* npc)
{
    auto* semaphore = sub_05af120(&self->semaphores, id);
    return semaphore && sub_05aef90(semaphore, npc);
}

// @func 0x005b2d60
void sub_05b2d60(void* magnet, U32 id, Process* npc)
{
    auto* self = static_cast<Unk_05afd30*>(magnet);
    for (auto& slot : self->slots) {
        if (slot.id == id || !slot.id) {
            if (!slot.id)
                slot.id = id;
            setNpc(slot.npc, npc);
            slot.frame = modeFrame();
            return;
        }
    }
}

// @func 0x005b2ef0
U32 sub_05b2ef0(U32 listId, U32 id)
{
    if (!id)
        return 0;
    auto* list = static_cast<const Unk_05b2f50*>(LookupPointerOrDefault(listId, nullptr));
    if (list)
        for (I32 i = 0; i < list->count; ++i)
            if (list->data[i].id == id)
                return list->data[i].field_2c;
    return 0;
}

// @func 0x005b2f50
const Unk_05b2ef0* sub_05b2f50(void* self, Process* npc, U32 id)
{
    const U32 listId = GetBehaviorListId(self, npc);
    auto* list = static_cast<const Unk_05b2f50*>(LookupPointerOrDefault(listId, nullptr));
    if (list)
        for (I32 i = 0; i < list->count; ++i)
            if (list->data[i].id == id)
                return &list->data[i];
    return nullptr;
}

// @func 0x005b2fb0
void sub_05b2fb0(Unk_05b2fb0* request, Process* npc)
{
    setNpc(request->npc, npc);
    request->result = nullptr;
    request->frame = frame();
}

// TU 576 additions by player10. [V] Quick-return methods each comprise
// a single ret or a mov/xor followed by ret. No receiver accesses.
// @func 0x005ae270
bool sub_05ae270(void*, Process*) { return true; }

// @func 0x005ae6c0
bool sub_05ae6c0() { return false; }

// @func 0x005af090
void sub_05af090() {}

// @func 0x005af160
void sub_05af160() {}

// @func 0x005b2b90
bool sub_05b2b90() { return true; }

// @func 0x005b2ba0
bool sub_05b2ba0() { return true; }

// @func 0x005b2d50
void sub_05b2d50() {}

#include <math.h>
#include <float.h>
#include "unk/player-melee-action.h"
#include "unk/ndlib-util.h"
#include "unk/msg.h"

extern U64 g_15f7c50, g_15f7c58;
extern U8 g_1578598[];
void* sub_05ea400();
void* sub_00ac0e0(Process*);
bool sub_06c13d0(void*);
struct Unk_NavCharacter;
U32 sub_08671d0(Unk_NavCharacter*);
Locator sub_074a020(I32);
Unk_089faf0 sub_00c67e0(const NpcSnapshot*, const Locator&, const Unk_Vec4&, const Unk_Vec4&,
                        NavPolyHandle, NavPolyHandle);
void sub_05d2110(void*, const void*, const void*, const void*, void*);

namespace {
Unk_BoxedValue query576(Process* npc, U32 event, Unk_BoxedValue a = {}, Unk_BoxedValue b = {})
{
    Unk_BoxedValue result, empty[2] = {};
    sub_0a71ca0(&result, nullptr, 0, event, npc ? npc->m_pHandle : nullptr,
                npc ? npc->field_8c : 0, &a, &b, &empty[0], &empty[1]);
    return result;
}
U64 tick576() { return field<U64>(g_156a480, 0x28); }
Unk_Vec4 pos576(Process* ch) { return field<BoundFrame>(ch, 0xd0).GetLocatorWs().m_pos; }
float length576(__m128 v) { return UnkV_SafeSqrt(UnkV_Dot3(v, v))[0]; }
template<class T> const T& rule576(const Unk_05b2ef0* entry, U32 offset)
{
    return *reinterpret_cast<const T*>(reinterpret_cast<const U8*>(entry) + offset);
}
}

// @func 0x005ae6d0
bool sub_05ae6d0(Process* target, Process* npc)
{
    auto& timer = field<Unk_TickStamp>(npc, 0x44a0);
    if (g_1520301 && (g_15f7c50 == tick576() || !sub_05d20a0(&timer))) return false;
    auto reply = query576(npc, 0x6d4cc5bb);
    U32 list = GetBehaviorListId(npc, target);
    if (!reply.m_type) return false;
    U32 id = reply.m_value;
    U32 key = sub_05b2ef0(list, id);
    auto entry = sub_05b2f50(npc, target, id);
    if (entry) {
        auto delta = _mm_blend_ps(pos576(target).m - pos576(npc).m, _mm_setzero_ps(), 10);
        if (length576(delta) > rule576<float>(entry, 0x40)) return false;
    }
    auto pack = sub_05ec450(key, nullptr, nullptr);
    if (!pack) return false;
    g_15f7c50 = tick576();
    sub_05d20f0(&timer);
    Unk_Request598 request;
    request.player = (Character*)npc;
    request.target = target;
    auto pl = sub_049c950(target);
    request.other = sub_05ed0d0(npc, target);
    request.useOther = true;
    if (pl) {
        auto obj = field<void*>(pl, 0x1170);
        auto fn = field<void*>(field<void*>(obj, 0), 0x198);
        request.probe = ((Unk_MeleeProbeResult(*)(void*, Process*, Process*))fn)(obj, npc, target);
    }
    Unk_Action598 action;
    sub_05e98b0(&action, &request, pack);
    if (!action.record) return false;
    field<U32>(&action, 0xe8) = id;
    if (id) if (auto magnet = sub_05b1b60(request.target)) sub_05b2d60(magnet, id, npc);
    field<I32>(npc, 0x10bc) = modeFrame();
    sub_05dfc70(&action);
    if (!entry || !rule576<U8>(entry, 0x38)) sub_05ae100(target);
    return true;
}

// @func 0x005ae280
bool sub_05ae280(I32* stamp, Process* player)
{
    invoke<void>(field<void*>(player, 0x1170), 0x238);
    Unk_NpcManagerAccess access;
    U32 count = access.m_pMgr->m_numNpc;
    U64 groups[2] = {};
    for (U32 i = 0; i < count; ++i) {
        auto npc = sub_00c9250(access.m_pMgr, i);
        if (npc && g_1645f10.sub_07ce550(field<U8>(npc, 0x178), field<U8>(player, 0x178)))
            groups[sub_05ae050(npc) ? 0 : 1] |= U64(1) << (i & 63);
    }
    for (U64 mask : groups) {
        while (mask) {
            U32 i = __builtin_ctzll(mask);
            mask &= mask - 1;
            auto npc = sub_00c9250(access.m_pMgr, i);
            auto rater = sub_05ea400();
            auto fn = field<void*>(field<void*>(rater, 0), 0x10);
            float score = ((float(*)(void*, Process*, Process*))fn)(rater, npc, player);
            if (!(score < FLT_MAX)) continue;
            if (sub_05ae6d0(player, npc)) *stamp = modeFrame();
            if (g_1520301 && g_15f7c50 == tick576()) return false;
        }
    }
    return false;
}

static void* snapshot576(Process* npc)
{
    auto snapshot = field<ProcessSnapshot*>(npc, 0x80);
    if (!snapshot || !sub_0a73a90(snapshot)) return nullptr;
    auto type = sub_00c6a30();
    return snapshot && Unk_TypeRecordIsA(field<void*>(snapshot, 8), type) ? snapshot : nullptr;
}

// @func 0x005afe30
void sub_05afe30(Unk_05afd30* self, Process* target)
{
    for (auto& slot : self->slots) {
        auto npc = resolve(slot.npc);
        if (!npc) continue;
        auto snap = snapshot576(npc);
        RECON_ASSERT(snap, "pNpcSnapshot", MAGNET_FILE, "Update", 463);
        auto other = invoke<Unk_ProcessHandle>(snap, 0x10);
        if (!resolve(other) && field<U32>(snap, 0x6e4) != slot.id)
            setNpc(slot.npc, nullptr);
    }
    if (self->frame == frame()) return;
    auto dest = pos576(target);
    for (U32 i = 0; i < self->count; ++i) {
        auto& req = self->requests[i];
        if (frame() - self->frame <= 1 && req.result && field<U64>(req.result, 0x418))
            sub_0899850(req.result);
        req.result = nullptr;
        auto npc = resolve(req.npc);
        if (!npc) continue;
        auto snap = snapshot576(npc);
        if (!snap || (g_15f8988[0x64] && sub_05d20d0(&field<Unk_TickStamp>(snap, 0x740)) < -1))
            continue;
        auto& frame = field<BoundFrame>(snap, 0x60);
        auto parent = frame.GetParentSpace();
        auto origin = frame.m_loc.m_pos;
        auto loc = frame.GetParentSpace();
        Unk_Vec4 goal = UnkQ_InvRotate(loc->m_rot.m, dest.m - loc->m_pos.m);
        auto state = sub_00c67e0((NpcSnapshot*)snap, *parent, origin, goal,
                                 NavPolyHandle(nullptr), NavPolyHandle(nullptr));
        auto params = sub_0246d20(&field<U8>(snap, 0x6e8));
        if (!params) continue;
        field<U32>(&state, 0x1ec) = ((const U32*)params)[5];
        field<U32>(&state, 0x1e8) = ((const U32*)params)[6];
        field<U32>(&state, 0x284) = 0;
        auto& flags = field<U8>(&state, 0x282);
        flags = (flags & 0x95) | (g_15f8988[0x3d] << 3) | 0x60;
        req.result = BeginStaticPathFind((const Unk_StaticPathFindParams&)state, "", 0, "", 3);
    }
    self->frame = frame();
}


struct Unk_Pick576 {
    Process* npc;
    const Unk_05b2ef0* rule;
    float score;
    I32 index;
};

static bool ready576(Unk_05afd30* self, const Unk_05b2ef0* rule)
{
    if (!self) return true;
    I32 last = 0;
    for (auto& slot : self->slots) {
        if (slot.id == rule->id) { last = slot.frame; break; }
        if (!slot.id) break;
    }
    return modeFrame() - last >= I32(300 * rule576<float>(rule, 0x28));
}
static bool active576(Process* target)
{
    if (!invoke(target, 0x7f8)) return false;
    return (Process*)sub_05d51c0(invoke(target, 0x7f8)) == target;
}

// @func 0x005b15f0
Unk_Pick576 sub_05b15f0(const Unk_05b2f50* list, Process* npc, Process* target,
                        bool pathFlag, bool straight, Unk_05afd30* self, bool partial,
                        bool facing, float distance)
{
    Unk_Pick576 best = {nullptr, nullptr, -FLT_MAX, -1};
    Unk_ScriptValue args[6] = {};
    args[3].m_bool = sub_08671d0((Unk_NavCharacter*)npc) == 2;
    args[5].m_bool = active576(target);
    args[0].m_u32 = field<U32>(npc, 0xa8);
    args[1].m_u32 = field<U32>(target, 0xa8);
    args[2].m_bool = straight;
    args[4].m_float = distance;
    for (I32 i = 0; i < list->count; ++i) {
        auto rule = list->data + i;
        if (distance > rule576<float>(rule, 0x3c) ||
            (!pathFlag && rule576<U8>(rule, 0x44)) ||
            (partial && !rule576<U8>(rule, 0x45)) ||
            (!facing && rule576<U8>(rule, 0x46))) continue;
        if (Unk_TypeRecordIsA(field<void*>(npc, 0x38), g_1578598)) {
            auto memory = field<void*>(npc, 0xec0);
            if (memory) {
                Unk_ProcessHandle handle;
                setNpc(handle, invoke<Process*>(npc, 0xb90));
                if (sub_01ded80(memory, handle).m_value <= 900) continue;
            }
            auto pos = pos576(target);
            if (sub_021c6b0(field<void*>(npc, 0xf40), &pos)) continue;
            auto list = sub_07c4000();
            if (list->sub_07c4260(sub_074a020(0).m_pos)) continue;
        }
        if (!sub_05ec450(rule->field_2c, nullptr, nullptr)) {
            sub_0776d40(&g_1642b90, "Melee behavior '%s' referencing unknown attacklist '%s'\n", "", "");
            continue;
        }
        auto condition = rule576<const Unk_ScriptLambda*>(rule, 8);
        if (!condition || !ready576(self, rule)) continue;
        U8 saved = g_15f8988[0x20];
        g_15f8988[0x20] = 0;
        sub_0bbbb80(0);
        bool accept = EvalEx(condition, 6, args).m_i32 != 0;
        sub_0bbbb70();
        g_15f8988[0x20] = saved;
        if (!accept) continue;
        float score = rule576<I32>(rule, 0x1c) + distance * rule576<float>(rule, 0x20) +
                      distance * rule576<float>(rule, 0x24);
        if (sub_00ac0e0(npc) && field<U32>(sub_00ac0e0(npc), 0x78) == 0x751cc155) score += 100;
        if (!best.rule || score > best.score) best = {npc, rule, score, -1};
    }
    return best;
}

// @func 0x005b1490
const Unk_05b2ef0* sub_05b1490(const Unk_05b2f50* list, Process* npc, Process* target)
{
    auto from = pos576(npc);
    __m128 delta = pos576(target).m - from.m;
    // Q14: swapped-pair add order of the dot product.
    float distance = UnkV_SafeSqrt(UnkV_Dot3P(delta, delta))[0];
    // The pick is a named local: it reuses the locators' frame slot [V 0x5b15ad].
    auto pick = sub_05b15f0(list, npc, target, false, false, (Unk_05afd30*)sub_05b1b60(target),
                            false, true, distance);
    return pick.rule;
}

// @func 0x005b0d80
Unk_Pick576 sub_05b0d80(Unk_05afd30* self, Process* npc, U32 index, Process* target,
                        const Unk_05b2f50* list)
{
    Unk_Pick576 empty = {nullptr, nullptr, -FLT_MAX, -1};
    auto path = self->requests[index].result;
    if (path && sub_05afd30(self)) sub_0899850(path);
    if (invoke(npc, 0x7f8) || sub_009cde0((Character*)npc)) return empty;
    auto entity = sub_009c740((Character*)npc);
    if (!entity) return empty;
    auto& h = field<Unk_ProcessHandle>(entity, 0x38);
    if (Unk_ProcessFromHandle(h.m_pRec, h.m_id) != target) return empty;
    auto pos = pos576(target);
    auto predicted = sub_020b6c0(entity, sub_020cc60(entity));
    if (length576(pos.m - predicted.m) > 3) return empty;
    auto blocked = query576(npc, 0xa6542646);
    if (blocked.m_type && U8(blocked.m_value)) return empty;
    if (!invoke<bool>(npc, 0xd20) || !path || !path->field_421 ||
        path->m_count < 1 || path->m_count > 64) return empty;
    auto waypoints = reinterpret_cast<const Unk_PathWaypoints*>(path);
    float angle = acosf(waypoints->sub_0897370(FLT_MAX, 0)) * 57.29578f;
    bool facing = sub_05b2880(npc, path, angle);
    auto pick = sub_05b15f0(list, npc, target, field<U8>(path, 0x423), angle < 20, self,
                          path->field_410 != -1, facing, field<float>(path, 0x430));
    pick.index = index;
    return pick;
}

static Unk_BoxedValue box576(const void* ptr)
{
    Unk_BoxedValue v;
    v.m_type = 9;
    sub_0becb40((void**)&v, const_cast<void*>(ptr));
    return v;
}
static void notify576(Unk_05afd30* self, const Unk_Pick576& pick)
{
    auto rule = box576(pick.rule);
    auto result = box576(self->storage[pick.index].result);
    Unk_BoxedValue empty[2] = {};
    sub_0a72150(nullptr, 0, &g_176fe00, 0x0eca1cea, pick.npc->m_pHandle, pick.npc->field_8c,
                &rule, &result, &empty[0], &empty[1]);
}

// @func 0x005b0310
void sub_05b0310(Unk_05afd30* self, Process* target)
{
    if ((g_1520301 && g_15f7c58 == tick576()) ||
        (Unk_NetIsNetGame() && !sub_0418770(g_15dee08)) || !sub_05afd30(self)) return;
    Unk_ScopedProcessWriteLock lock("", 0, "");
    Unk_Pick576 best = {nullptr, nullptr, -FLT_MAX, -1};
    for (U32 i = 0; i < self->count; ++i) {
        auto& request = self->requests[i];
        if (request.result && sub_05afd30(self)) sub_0899850(request.result);
        auto npc = Unk_ProcessFromHandle(request.npc.m_pRec, request.npc.m_id);
        if (!npc || npc == target) continue;
        auto& stamp = field<Unk_TickStamp>(npc, 0x44a8);
        if (g_1520301 && !sub_05d20a0(&stamp)) continue;
        auto list = (const Unk_05b2f50*)LookupPointerOrDefault(GetBehaviorListId(npc, target), nullptr);
        if (!list) continue;
        auto pick = sub_05b0d80(self, npc, i, target, list);
        sub_05d20f0(&stamp);
        if (pick.npc && pick.rule && rule576<U8>(pick.rule, 0x38)) notify576(self, pick);
        else if (pick.score > best.score) best = pick;
        g_15f7c58 = tick576();
        if (g_1520301) break;
    }
    if (!best.npc) return;
    if (best.rule && rule576<U8>(best.rule, 0x38)) return notify576(self, best);
    Process* current = nullptr;
    U32 id = 0;
    for (U32 i = 0; i < self->count; ++i) {
        auto& h = self->requests[i].npc;
        auto npc = Unk_ProcessFromHandle(h.m_pRec, h.m_id);
        if (!npc || !sub_05ae050(npc)) continue;
        auto reply = query576(npc, 0x6d4cc5bb);
        if (reply.m_type) id = reply.m_value;
        current = npc;
    }
    if (current == best.npc && best.rule->id == id) return;
    if (current) {
        Unk_BoxedValue arg;
        Unk_ProcessHandle h;
        setNpc(h, best.npc);
        sub_0becb20((BoxedValue*)&arg, h);
        auto answer = query576(current, 0x39265039, arg, box576(best.rule));
        if (!answer.m_type || !U8(answer.m_value)) return;
    }
    sub_05ae100(target);
    notify576(self, best);
    self->field_110 = modeFrame();
}


// [V] Layout shared with the disabled job implementation in TU 585.
struct Unk_MeleeEvalSide
{
    U32 field_00, field_04, field_08, field_0c;
    U16 field_10, pad_12;
    U32 field_14, field_18, field_1c, field_20, field_24;
    U64 field_28;
    BoundFrame m_frame;
};
struct Unk_MeleeEvalParams
{
    Unk_MeleeEvalSide m_a, m_b;
    U32 field_120, field_124;
    U64 field_128;
    bool field_130;
    U8 pad_131[7];
    U64 field_138;
    U8* m_pBuffer;
    U8 field_148[0x40];
};
struct Unk_MeleeEvalJob;
void KickMeleeBehaviorEvalJob(Unk_MeleeEvalJob*, const Unk_MeleeEvalParams*);
void sub_05d2050();

// @func 0x005b2710
void sub_05b2710(Process* ch, Unk_MeleeEvalSide* out)
{
    out->field_00 = field<U32>(ch, 0xa8);
    out->field_04 = sub_0a7f240(ch);
    if (auto npc = sub_0095ba0(ch)) {
        out->field_08 = sub_00ac0e0((Process*)npc) ? field<U32>(sub_00ac0e0((Process*)npc), 0x78) : 0;
        out->field_14 = field<U32>(npc, 0x1038);
        field<bool>(out, 0x11) = sub_00b74e0(npc);
    }
    if (auto item = invoke(ch, 0x718)) {
        out->field_0c = sub_06c11b0(item);
        field<bool>(out, 0x10) = sub_06c13d0(item);
    }
    sub_05ed1d0(ch, &field<Unk_MeleeStatus>(out, 0x18));
    out->field_28 = invoke<U64>(ch, 0x818);
    out->m_frame = field<BoundFrame>(ch, 0xd0);
}

// @func 0x005b1bf0
Unk_Pick576 sub_05b1bf0(void* list, Process* npc, Process* target, bool, bool straight,
                        Unk_05afd30* self, float distance)
{
    struct Choice { const Unk_05b2ef0* rule; float score; U32 pad; };
    struct Input { U32 a, b; bool straight, flag; U16 pad; float distance; bool active; };
    Unk_MeleeEvalParams params = {};
    sub_05b2710(target, &params.m_b);
    sub_05b2710(npc, &params.m_a);
    sub_08671d0((Unk_NavCharacter*)npc);
    Input input = {params.m_a.field_00, params.m_b.field_00, straight, false, 0, distance, active576(target)};
    Choice choices[16] = {};
    for (auto& choice : choices) choice.score = FLT_MAX;
    sub_05d2110(list, &input, &params.m_b, &params.m_a, choices);
    {
        ScopedTempAllocator work("", 0, "");
        params.field_120 = input.a;
        params.field_124 = input.b;
        __builtin_memcpy(&params.field_128, &input.straight, 8);
        params.field_130 = input.active;
        params.field_138 = U64(list);
        auto job = (Unk_MeleeEvalJob*)new U8[0x290]();
        Choice gathered[16] = {};
        for (auto& choice : gathered) choice.score = FLT_MAX;
        auto buffer = &field<Choice>(job, 0x190);
        __builtin_memcpy(buffer, gathered, sizeof(gathered));
        KickMeleeBehaviorEvalJob(job, &params);
        // TU 585 Gather asserts unconditionally, with no writes to the output.
        sub_05d2050();
        bool passed = true;
        for (int i = 0; i < 16; ++i) {
            U32 a = field<U32>(&gathered[i], 8), b = field<U32>(&choices[i], 8);
            if ((a > b ? a - b : b - a) > 255 || gathered[i].rule != choices[i].rule) {
                passed = false;
                break;
            }
        }
        RECON_ASSERT(passed, "passed", MAGNET_FILE, "EvaluateBehaviorStartFuncs2", 0x37f);
    }
    Unk_Pick576 best = {npc, nullptr, -FLT_MAX, -1};
    for (auto& choice : choices) {
        if (!choice.rule) break;
        if ((!best.rule || choice.score > best.score) && ready576(self, choice.rule)) {
            best.rule = choice.rule;
            best.score = choice.score;
        }
    }
    return best;
}
