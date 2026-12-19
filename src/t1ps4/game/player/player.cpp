// t1ps4/src/game/player/player.cpp (TU 482, assertion path [V]).
// Reconstruction by player6 and player9. Field offsets and virtual slots [V], roles [I].
#include <stdio.h>
#include "unk/player-additional.h"
#include "unk/ndlib-io.h"
#include "unk/gamelib-script.h"
#include "unk/script.h"
#include "unk/assert.h"
#include <math.h>
// Character is the known base of the player. Its tail is not yet fully typed.

namespace {
template<class T> inline T& at(void* p, size_t offset)
{
    return *reinterpret_cast<T*>(static_cast<U8*>(p) + offset);
}
template<class T> inline const T& at(const void* p, size_t offset)
{
    return *reinterpret_cast<const T*>(static_cast<const U8*>(p) + offset);
}
template<class R, class... A> inline R slot(void* p, size_t offset, A... args)
{
    using F = R (*)(void*, A...);
    return reinterpret_cast<F>((*static_cast<void***>(p))[offset / 8])(p, args...);
}
// The slot pointer itself, for calls whose vector argument is copied only after the slot has been
// loaded (the original passes it by value as a class object, through a hidden reference).
template<class F> inline F slotFn(void* p, size_t offset)
{
    return reinterpret_cast<F>((*static_cast<void***>(p))[offset / 8]);
}
inline bool isType(const void* record, const void* type)
{
    U64 bit = static_cast<const Unk_TypeRecord*>(type)->m_index;
    return (static_cast<const Unk_TypeRecord*>(record)->m_parents[bit >> 6] >> (bit & 63)) & 1;
}
inline U32 frame(const Process* p) { return at<U32>(p->field_b0, 0x10); }
inline Process* playerAt(I32 index)
{
    if (U32(index) > 1)
        return NULL;
    const auto& handle = g_15e19a0[index];
    return Unk_ProcessFromHandle(handle.m_pRec, handle.m_id);
}
}

Unk_ProcessHandle g_15e19a0[2];
alignas(8) U8 g_15e19e0[sizeof(Unk_TypeRecord)];
Unk_StateRecord g_15e1a70;
U8 g_15e1a91;

// @func 0x049c630
Character* GetPlayer(I32 index)
{
    return static_cast<Character*>(playerAt(index));
}

// Player::$TypeFactory [N]
// @func 0x049c8e0
void* sub_049c8e0(void*, void* storage)
{
    Character* p = static_cast<Character*>(storage ? storage : operator new(0x2e40));
    sub_049ce70(p);
    return p;
}

// Player::Active::$StateFactory [N]
// @func 0x049c910
Unk_ProcessStateObj* sub_049c910(const Unk_StateRecord* record, void*)
{
    void* state = operator new(0x18);
    at<void**>(state, 0) = vt_14be150 + 2;
    at<const Unk_StateRecord*>(state, 0x10) = record;
    return static_cast<Unk_ProcessStateObj*>(state);
}

// @func 0x049c940
bool sub_049c940(Process* p)
{
    return sub_0a802a0(p, &g_15e1a70);
}

// @func 0x049c950
Process* sub_049c950(Process* p)
{
    return p && isType(p->field_38, g_15e19e0) ? p : NULL;
}

// @func 0x049c990
Process* sub_049c990(Process* p)
{
    return p && isType(p->field_38, g_15e19e0) ? p : NULL;
}

// @func 0x04aac60
const NdGameObjectSnapshot* sub_04aac60(I32 index)
{
    if (U32(index) > 1)
        return NULL;
    const auto& handle = g_15e19a0[index];
    if (!handle.m_pRec || !handle.m_id)
        return NULL;
    Process* p = handle.m_pRec->m_pProcess;
    if (!p || p->field_8c != handle.m_id || !p->field_80 ||
        !sub_0a73a90((ProcessSnapshot*)p->field_80))
        return NULL;
    void* type = sub_04d6c80();
    auto* snapshot = (ProcessSnapshot*)p->field_80;
    return isType(snapshot->m_pTypeRecord, type) ? (const NdGameObjectSnapshot*)snapshot : NULL;
}

// @func 0x04a0d90
void* sub_04a0d90(Character* p)
{
    auto* layer = sub_09fa100(sub_07dcc00(p), 0x7339d08c);
    const auto* snapshot = layer ? sub_09fbd70(layer) : NULL;
    // Q14: typed local; the cast after the call keeps it out of tail position, as in the original.
    const U32* info = snapshot ? at<const U32*>(snapshot, 0x58) : NULL;
    if (!info)
        info = static_cast<const U32*>(LookupPointer(0x3534aa56));
    return const_cast<U32*>(info);
}

// @func 0x04a0dd0
const void* sub_04a0dd0(Character* p, U32 stateId)
{
    auto* fallback = sub_04a0d80();
    auto* layer = sub_09fa100(sub_07dcc00(p), 0x7339d08c);
    auto* snapshot = layer ? (stateId ? sub_09fbe80(layer, stateId) : sub_09fbdb0(layer)) : NULL;
    const void* info = snapshot ? at<const void*>(snapshot, 0x58) : NULL;
    const void* value = at<const void*>(info ? info : fallback, 0x50);
    return value ? value : at<const void*>(fallback, 0x50);
}

namespace {
template<class T> inline T stateMember(Character* p, size_t offset)
{
    T value = at<T>(sub_04a0d90(p), offset);
    return value ? value : at<T>(sub_04a0d80(), offset);
}
}

// @func 0x049dc80
PlayerMoveSequencer* sub_049dc80(Character* p)
{
    return at<PlayerMoveSequencer*>(p, 0x1e28);
}

// @func 0x049e0a0
void* sub_049e0a0(Character* p)
{
    void* object = at<void*>(p, 0x1080);
    return object ? &at<U8>(object, 0x128) : g_1520548;
}

// @func 0x049e4d0
I32 sub_049e4d0(Character* p)
{
    return 1800;
}

// @func 0x049e590
bool sub_049e590(Process* p)
{
    return static_cast<NdGameObject*>(p)->vf_270() == 0x2a1b252c;
}

// @func 0x049e790
void* sub_049e790(Character* p)
{
    return slot<void*>(at<void*>(p, 0x10b0), 0xd0);
}

// @func 0x049e7a0
void* sub_049e7a0(Character* p)
{
    return slot<void*>(at<void*>(p, 0x10b0), 0xd0);
}

// @func 0x049e860
I32 sub_049e860(Character* p)
{
    return sub_0a7f180(p, 0xd69dcc37);
}

// @func 0x049e880
Unk_PlayerSixFloats sub_049e880(Character* p)
{
    return {{0.3f, 0, 0.3f, 0, 0.3f, 1.0f}};
}

// @func 0x049fbe0
void sub_049fbe0(Character* p)
{
    at<void*>(p, 0x1c30) = NULL;
}

// @func 0x049fbf0
Unk_Vec4 sub_049fbf0(Character* p, const Unk_Vec4& v)
{
    return v;
}

// @func 0x04a0870
bool sub_04a0870(Process* p)
{
    void* object = at<void*>(p, 0x1180);
    return object && slot<bool>(object, 0x80);
}

// @func 0x04a0890
const Unk_PlayerMoveSettings* sub_04a0890(Character* p)
{
    return stateMember<const Unk_PlayerMoveSettings*>(p, 0x68);
}

// @func 0x04a0d30
bool sub_04a0d30(Character* p)
{
    return at<I32>(sub_09fa7a0(sub_07dcc00(p)), 0x20) == 1;
}

// @func 0x04a0d50
void sub_04a0d50(Character* p, bool b)
{
    void* layer = sub_09fa7a0(sub_07dcc00(p));
    // Q14: the flag is widened at the store (the original keeps the raw argument until then).
    at<I32>(layer, 0x20) = b ? 1 : 0;
}

// @func 0x04a0d80
const Unk_PlayerStateInfo* sub_04a0d80()
{
    return static_cast<const Unk_PlayerStateInfo*>(LookupPointer(0x3534aa56));
}

// @func 0x04a0e50
const Unk_JumpPhase* sub_04a0e50(Character* p)
{
    return stateMember<const Unk_JumpPhase*>(p, 0x70);
}

// @func 0x04a0eb0
const U8* sub_04a0eb0(Character* p)
{
    return stateMember<const U8*>(p, 0x60);
}

// @func 0x04a0f10
const U8* sub_04a0f10(Character* p)
{
    return stateMember<const U8*>(p, 0x58);
}

// @func 0x04a0f70
void* sub_04a0f70(Character* p)
{
    return stateMember<void*>(p, 0x80);
}

// @func 0x04a0fd0
const U8* sub_04a0fd0(Character* p)
{
    return stateMember<const U8*>(p, 0x78);
}

// @func 0x04a1030
U32 sub_04a1030(Character* p)
{
    return 0xcde4b742;
}

// @func 0x04a1140
void* sub_04a1140(Character* p)
{
    void* object = at<void*>(p, 0x1148);
    return object ? slot<void*>(object, 0x50) : NULL;
}

// @func 0x04a1460
void sub_04a1460(Character* p, Process* target)
{
    at<U32>(p, 0x136c) = 0;
    Unk_ProcessHandleRec* rec = NULL;
    U32 id = 0;
    if (target) {
        rec = target->m_pHandle;
        id = target->field_8c;
    }
    at<Unk_ProcessHandleRec*>(p, 0x1228) = rec;
    at<U32>(p, 0x1230) = id;
}

// @func 0x04a14d0
float sub_04a14d0(float t)
{
    return (1.0f - t) * 2.5f + t * 4.5f;
}

// @func 0x04a1a50
void sub_04a1a50(Character* p)
{
    sub_04a1740(p);
    operator delete(p);
}

// @func 0x04a1a70
void* sub_04a1a70(void*, void* storage)
{
    return storage ? storage : operator new(0x240);
}

// @func 0x04a1a90
void* sub_04a1a90(void*, void* storage)
{
    return storage ? storage : operator new(0xa0);
}

// @func 0x04a1ab0
void* sub_04a1ab0(void*, void* storage)
{
    return storage ? storage : operator new(0x360);
}

// @func 0x04a1ad0
float sub_04a1ad0(Character* p)
{
    return Unk_NetIsNetGame() ? 100000.0f : 5.6f;
}

// @func 0x04a40a0
bool sub_04a40a0(Character* p)
{
    return p->vf_260() == 0x8f101c32 || p->vf_260() == 0x049353c2;
}

// @func 0x04a40e0
bool sub_04a40e0(Character* p)
{
    return p->vf_270() == 0xcb9a8a3d;
}

// @func 0x04a4100
bool sub_04a4100(Character* p)
{
    return p->vf_270() == 0xbd3be73a;
}

// @func 0x04a4940
void sub_04a4940(Character* p)
{
    at<Locator>(p, 0x2e10) = at<BoundFrame>(p, 0xd0).GetLocatorWs();
}

// @func 0x04a49f0
PlayerSnapshot* sub_04a49f0(Process* p)
{
    return sub_04d6c60(p);
}

// @func 0x04a4b20
bool sub_04a4b20(Character* p)
{
    return sub_07be490(&at<Unk_PlayerJoypad>(p, 0x1cb0), 0) == 1.0f;
}

// @func 0x04a4b50
void sub_04a4b50(Character* p, I32 value)
{
    slot<void>(at<void*>(p, 0x2788), 0x98, !Unk_NetIsNetGame() ? value : 0);
}

// @func 0x04a4b80
void sub_04a4b80(Character* p)
{
    at<U32>(p, 0x1068) = frame(p);
}

// @func 0x04a4ba0
bool sub_04a4ba0(Character* p)
{
    return I32(frame(p) - at<U32>(p, 0x1068)) < 150;
}

// @func 0x04a4bc0
void sub_04a4bc0(Character* p, float value)
{
    at<float>(p, 0x13c0) = value;
}

// @func 0x04a4bd0
float sub_04a4bd0(Character* p)
{
    return at<float>(p, 0x13c0);
}

// @func 0x04a4be0
void sub_04a4be0(Character* p, const U32* elapsed)
{
    at<U32>(p, 0x1898) = frame(p) - *elapsed;
}

// @func 0x04a4c00
U32* sub_04a4c00(U32* out, Character* p)
{
    *out = frame(p) - at<U32>(p, 0x1898);
    return out;
}

// @func 0x04a4ce0
void sub_04a4ce0(Character* p, U64 value)
{
    p->NdLocatableObject::vf_1a8(value);
}

// @func 0x04a4cf0
bool sub_04a4cf0(Character* p, const void* state)
{
    return sub_0a7f240(p) == 0x4f875693 ? at<U32>(state, 0x18) == 0xa6a64bf5 : p->Process::vf_160(state);
}

// @func 0x04a4d30
Unk_Vec4 sub_04a4d30(Character* p)
{
    return sub_07f9960(&at<U8>(p, 0x1e30));
}

// @func 0x04a4d80
bool sub_04a4d80(Character* p)
{
    return !sub_0a7f180(p, 0x1d5fb978) && at<U8>(p, 0x1f95);
}

// @func 0x04a4db0
bool sub_04a4db0(Character* p)
{
    return !sub_0a7f180(p, 0x1d5fb978) && at<float>(p, 0x121c) < 0.95f;
}

// @func 0x04a4e60
void sub_04a4e60(Character* p, const U32* value)
{
    at<U32>(p, 0x1484) = *value;
}

// @func 0x04a4f90
bool sub_04a4f90(Character* p)
{
    return sub_07be4e0(&at<Unk_PlayerJoypad>(p, 0x1cb0), 0xa399fa92, false);
}

// @func 0x04a5120
bool sub_04a5120(Character* p)
{
    return true;
}

// @func 0x04a5130
bool sub_04a5130(Character* p)
{
    Locator loc = at<BoundFrame>(p, 0xd0).GetLocatorWs();
    Unk_04a4fb0Out result;
    return sub_04a4fb0(&result, &loc.m_pos);
}

// @func 0x04a5160
bool sub_04a5160(Character* p)
{
    Locator loc = at<BoundFrame>(p, 0xd0).GetLocatorWs();
    Unk_04a4fb0Out result;
    return sub_04a4fb0(&result, &loc.m_pos) && result.m_2c;
}

// @func 0x04a5690
bool sub_04a5690(Character* p)
{
    return false;
}

// @func 0x04a5ad0
float sub_04a5ad0(bool a, bool b)
{
    auto* values = static_cast<const float*>(LookupPointer(0x8b0111c2));
    // Q14: the original selects the element address, then loads once.
    return *(a ? (b ? &values[3] : &values[1]) : (b ? &values[2] : &values[0]));
}

// @func 0x04a6bb0
bool sub_04a6bb0(Unk_AnimStateInstance* self, Unk_AnimStateLayer*, void* visitor)
{
    slot<void>(visitor, 0x28, self);
    return true;
}

// @func 0x04a7c00
I32 sub_04a7c00(const void* a, const void* b)
{
    float x = at<float>(a, 8), y = at<float>(b, 8);
    return x < y ? -1 : x > y ? 1 : 0;
}

// @func 0x04a9c50
void sub_04a9c50(float* out)
{
    out[0] = 0;
    out[1] = 0;
    out[2] = 0;
    out[3] = -1;
}

// @func 0x04aac00
Unk_ProcessHandle sub_04aac00(I32 index)
{
    // Q14: result local (not the ternary) gives the original's register choice.
    Unk_ProcessHandle h = {};
    if (U32(index) <= 1)
        h = g_15e19a0[index];
    return h;
}

// @func 0x04aac30
Unk_ProcessHandle sub_04aac30(I32 index)
{
    return U32(index) <= 1 ? g_15e19a0[index] : Unk_ProcessHandle{};
}

// @func 0x04ab020
Process* sub_04ab020(I32 index)
{
    return playerAt(index);
}

// @func 0x04ab0c0
NdGameObject* sub_04ab0c0(I32 index)
{
    return static_cast<NdGameObject*>(playerAt(index));
}

// @func 0x04ab160
Unk_ProcessHandle sub_04ab160(I32 index)
{
    // Q14: result local (not the ternary) gives the original's register choice.
    Unk_ProcessHandle h = {};
    if (U32(index) <= 1)
        h = g_15e19a0[index];
    return h;
}

// @func 0x04ab190
Process* sub_04ab190()
{
    return NULL;
}

// @func 0x04ab1a0
void* sub_04ab1a0()
{
    return NULL;
}

// @func 0x04ab1b0
void* sub_04ab1b0()
{
    return NULL;
}

// @func 0x04ab1c0
void* sub_04ab1c0()
{
    return NULL;
}

// @func 0x04ad130
bool sub_04ad130(U32 index)
{
    return !Unk_NetIsNetGame() && sub_04acea0(index);
}

// @func 0x04ad270
void sub_04ad270(void* self, void*, const Unk_Vec4& v)
{
    at<Unk_Vec4>(self, 0x60) = v;
    at<U8>(self, 0x70) = 1;
}

// @func 0x04ad280
void sub_04ad280(void* self)
{
    at<U8>(self, 0x70) = 0;
}

// @func 0x04ad290
Locator sub_04ad290(Character* p)
{
    return at<Unk_NdPlayerCollision>(p, 0x1e30).sub_07fb320(false);
}

// @func 0x04ad4d0
void sub_04ad4d0(Character* p, Process* target)
{
    // Both handle words are read before either is stored: built as a value, then copied.
    Unk_ProcessHandle handle;
    handle.m_pRec = target->m_pHandle;
    handle.m_id = target->field_8c;
    at<Unk_ProcessHandle>(p, 0x1840) = handle;
}

// @func 0x04ad660
bool sub_04ad660(Character* p)
{
    return slot<bool>(at<void*>(p, 0x1138), 0x118);
}

// @func 0x04ad670
bool sub_04ad670(Character* p)
{
    return sub_0a7f180(p, 0x25d76468) || sub_0a7f180(p, 0x8772b249);
}

// @func 0x04ad6a0
bool sub_04ad6a0(Character* p)
{
    return sub_0a7f180(p, 0x8772b249);
}

// @func 0x04add10
bool sub_04add10(Character* p)
{
    return !Unk_NetIsNetGame() && !slot<bool>(at<void*>(p, 0x1170), 0x1e8);
}

// @func 0x04add40
bool sub_04add40(const Process* p)
{
    U32 id = sub_0a7f240(p);
    return id == 0xb713a9fd || id == 0xe1939f43 || id == 0xf60bc7de || id == 0x12d842c0;
}

// @func 0x04add80
void* sub_04add80(Character* p)
{
    return slot<void*>(at<void*>(p, 0x11a0), 0x40);
}

// @func 0x04add90
bool sub_04add90(Character* p)
{
    return slot<bool>(at<void*>(p, 0x11a8), 0x80);
}

// @func 0x04ae4f0
bool sub_04ae4f0(Character* p)
{
    return sub_0a7f180(p, 0x25e31bdb) || sub_0a7f180(p, 0xbc9990a7);
}

// @func 0x04af130
void* sub_04af130(Process* p)
{
    return slot<void*>(at<void*>(p, 0x1180), 0x88);
}

// @func 0x04af140
bool sub_04af140(Character* p)
{
    return sub_0a7f180(p, 0xb713a9fd) || slot<bool>(at<void*>(p, 0x1138), 0xc8, 3.4028235e38f);
}

// @func 0x04af180
bool sub_04af180(Character* p)
{
    return !slot<bool>(p, 0x968) && (at<U8>(p, 0x2f1) & 1);
}

// @func 0x04af1b0
bool sub_04af1b0(Character* p)
{
    void* object = at<void*>(p, 0x1138);
    return object && slot<bool>(object, 0x68);
}

// @func 0x04af1d0
bool sub_04af1d0(Character* p)
{
    void* object = at<void*>(p, 0x1138);
    return object && slot<bool>(object, 0x70);
}

// @func 0x04af1f0
bool sub_04af1f0(Character* p)
{
    void* object = at<void*>(p, 0x1138);
    return object && slot<bool>(object, 0x78);
}

// @func 0x04af210
bool sub_04af210(Character* p)
{
    void* object = at<void*>(p, 0x1138);
    return object && slot<bool>(object, 0x1f8);
}

// @func 0x04af230
bool sub_04af230(Character* p)
{
    return sub_0a7f180(p, 0x6bbf0e20);
}

// @func 0x04af240
bool sub_04af240(Character* p)
{
    void* object = at<void*>(p, 0x1138);
    return object && slot<bool>(object, 0x298);
}

// @func 0x04af2b0
bool sub_04af2b0(Character* p)
{
    void* object = at<void*>(p, 0x11a8);
    return object && slot<bool>(object, 0xa0);
}

// @func 0x04af2d0
bool sub_04af2d0(Character* p)
{
    void* object = at<void*>(p, 0x11a8);
    return object && slot<bool>(object, 0xd0);
}

// @func 0x04af2f0
bool sub_04af2f0(Character* p)
{
    void* object = at<void*>(p, 0x11a8);
    return object && slot<bool>(object, 0xe0);
}

// @func 0x04af310
Unk_NetPlayerTracker* sub_04af310(Character* p)
{
    return Unk_NetIsNetGame() ? GetMeNetPlayerTracker(g_15d5d40, at<U32>(p, 0x27d4)) : NULL;
}

// @func 0x04b0050
U32 sub_04b0050(const char* name)
{
    return sub_0be8610(0x634ee4de, name, true);
}

// @func 0x04b0070
U32 sub_04b0070(const char* name, const void* suffix)
{
    // The 64-byte buffer sits 8-aligned at rbp-0x48 [V 0x4b0079]: a plain char array would be
    // 16-aligned, so it is the member of a small object.  UNRESOLVED: that object's type.
    struct { char m_text[64]; } buffer;
    sub_0007af0(buffer.m_text, "%s-%s", name, static_cast<const char*>(suffix));
    return sub_0be8610(0x634ee4de, buffer.m_text, true);
}

// @func 0x04b0510
bool sub_04b0510(Character* p)
{
    // [V] 0x53572c tests AL after this state query.
    return slot<bool>(sub_0a7dd80(p), 0x70);
}

// @func 0x04b0530
const void* sub_04b0530()
{
    return LookupPointer(0xacb550ac);
}

// @func 0x04b0540
bool sub_04b0540(Character* p, int)
{
    return slot<bool>(at<void*>(p, 0x1170), 0xf0);
}

// @func 0x04b0550
void sub_04b0550(Character* p)
{
    sub_0473160(&at<U8>(p, 0x2528), false, false);
    slot<void>(at<void*>(p, 0x1170), 0x188);
}

// @func 0x04b0620
bool sub_04b0620(Character* p)
{
    return true;
}

// @func 0x04b06f0
bool sub_04b06f0(Character* p)
{
    return sub_09cd8b0(sub_09fad80(sub_07dcc00(p))) == 0x41c84248;
}

// @func 0x04b0720
bool sub_04b0720(Character* p)
{
    return g_15e1a91 || sub_0472b10(&at<U8>(p, 0x2528))[0x88];
}

// @func 0x04b07a0
bool sub_04b07a0(Character* p)
{
    return sub_0a7f180(p, 0x48c615d8);
}

// @func 0x04b0b80
void sub_04b0b80(Character* p)
{
    slot<void>(p, 0xa50);
}

// @func 0x04b1590
void sub_04b1590(Character* p)
{
    slot<void>(p, 0xac0);
}

// @func 0x04b16d0
bool sub_04b16d0(Character* p, void* arg)
{
    return sub_0a7f180(p, 0xf60bc7de) && slot<bool>(at<void*>(p, 0x1190), 0x78, arg);
}

// @func 0x04b1710
I32 sub_04b1710(Character* p)
{
    return at<I32>(p, 0x27d4) != 0;
}

// @func 0x04b28e0
float sub_04b28e0(I32 angle, I32 fullCircle)
{
    // Q14: the scale is computed first, as in the original.
    float scale = 6.2831855f / float(fullCircle / 2);
    return float(angle / 2) * scale;
}

// @func 0x04b2a80
void* sub_04b2a80(Character* p)
{
    return at<void*>(p, 0x22b0);
}

// @func 0x04b2a90
bool sub_04b2a90(Character* p)
{
    const I32* stamp = &at<I32>(p, 0x2dc8);
    return !(float(*stamp) / 300.0f > 0.0f) || sub_0a750e0(stamp);
}

// @func 0x04b2ac0
void sub_04b2ac0(Character* p, const I32* ticks)
{
    sub_0a75080(&at<I32>(p, 0x2dc8), float(*ticks) / 300.0f);
}

// @func 0x04b2ae0
void sub_04b2ae0(Character* p)
{
    at<I32>(p, 0x2dc8) = 0;
}

// @func 0x04b2af0
const U8* sub_04b2af0(Character* p)
{
    return at<const U8*>(LookupPointer(0x9353ed16), 0x6c0);
}

// @func 0x04b2df0
bool sub_04b2df0(Character* p)
{
    void* state = sub_0a7dd80(p);
    return state && slot<bool>(state, 0x90);
}

// @func 0x04b3430
Locator sub_04b3430(Character* p)
{
    return at<Locator>(p, 0x2e10);
}

// @func 0x04b3460
void sub_04b3460(Character* p)
{
    at<U32>(p, 0x2df4) = frame(p);
}

// @func 0x04b34e0
void* sub_04b34e0(Character* p)
{
    return at<void*>(p, 0x2788);
}

// @func 0x04b34f0
I32 sub_04b34f0(Character* p)
{
    return 1;
}

// @func 0x04b3500
void* sub_04b3500(Character* p)
{
    return at<void*>(p, 0x10b0);
}

// @func 0x04b3510
void* sub_04b3510(Character* p)
{
    return at<void*>(p, 0x1fa0);
}

// @func 0x04b3520
I32 sub_04b3520(Character* p)
{
    return 5;
}

// @func 0x04b3530
Locator sub_04b3530(Process* p)
{
    return sub_044cfb0(p)->GetLocatorWs();
}

// @func 0x04b3560
bool sub_04b3560(Process* p)
{
    return sub_05edbe0(p);
}

// @func 0x04b3570
void sub_04b3570(void* self)
{
    slot<void>(self, 0x70);
}

// @func 0x04b3870
void sub_04b3870(void* self)
{
    operator delete(self);
}

namespace {
const char kPlayerFile[] = "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/player.cpp";
inline Unk_ProcessHandle handleOf(Process* p)
{
    return p ? Unk_ProcessHandle{p->m_pHandle, p->field_8c} : Unk_ProcessHandle{};
}
}

// @func 0x049dc90
const Unk_PlayerCharacterSettings* sub_049dc90(const Process* p)
{
    U32 id = at<U32>(p, 0x27d0);
    const void* settings = LookupPointerInModule(id ? id : 0x234be76d, 0x280ed690);
    RECON_ASSERTF(settings, "pSettings", kPlayerFile, "GetPlayerCharacterSettings", 0x1a6f,
                  "Could not find PlayerCharacterSettings with ID %s", "");
    return static_cast<const Unk_PlayerCharacterSettings*>(settings);
}

// @func 0x04aaab0
void OnScriptBind(Character* p)
{
    auto& count = at<I32>(p, 0x173c);
    RECON_ASSERT(count >= 0, "m_scriptBindCount >= 0", kPlayerFile, "OnScriptBind", 0x1340);
    ++count;
}

// @func 0x04aab10
void OnScriptUnbind(Character* p)
{
    auto& count = at<I32>(p, 0x173c);
    RECON_ASSERT(count > 0, "m_scriptBindCount > 0", kPlayerFile, "OnScriptUnbind", 0x1346);
    if (count == 1) {
        at<SsAnimate*>(p, 0x1110)->sub_075f160(0.2f);
        at<SsAnimate*>(p, 0x1110)->sub_075dd30(false);
        at<Unk_ProcessHandleRec*>(p, 0x12e8) = NULL;
        at<U32>(p, 0x12f0) = 0;
        at<U8>(p, 0x12f8) = g_115ae20.m_value;
        at<I32>(p, 0x12fc) = -1;
        at<U8>(p, 0x12e0) = 0;
        _mm_storeu_ps(&at<float>(p, 0x1308), _mm_setzero_ps());
        slot<void>(&at<U8>(p, 0x12c0), 8, p);
    }
    if (count > 0)
        --count;
}

// @func 0x04a1600
void sub_04a1600(Character* p)
{
    auto& bound = at<BoundFrame>(p, 0xd0);
    if (g_1520230) {
        Unk_Vec4 pos = bound.GetLocatorWs().m_pos;
        float x = _mm_cvtss_f32(pos.m);
        if (x == x) {
            void* regions = sub_07e29c0(p);
            bool enabled = slot<bool>(p, 0x6c0);
            sub_07fe830(regions, &at<U8>(p, 0x1350), &pos, p, enabled, 0.0f, 0.01f);
        }
        if (g_15e19c5 || (g_1646234[0x15] &&
            sub_001b080(sub_0a73e90(), p->m_pHandle, p->field_8c))) {
            auto* regions = static_cast<Unk_07fde00*>(sub_07e29c0(p));
            sub_07fe1b0(regions, at<U32>(&g_1524a70, 0xe0), 0);
        }
        if (g_15e19c6)
            sub_0804600(g_1647396, (const float*)&pos);
    }
    at<Unk_Vec4>(p, 0x1350) = bound.GetLocatorWs().m_pos;
}

// @func 0x04a5190
Unk_Vec4 sub_04a5190(const Unk_04a4fb0Out* result)
{
    Process* object;
    if (result->m_00) {
        auto& handle = at<Unk_ProcessHandle>(result->m_00, 0x30);
        object = Unk_ProcessFromHandle(handle.m_pRec, handle.m_id);
        if (!object || !isType(object->field_38, g_1646278))
            return sub_0795d20(static_cast<EntitySpawner*>(result->m_00)).m_pos;
    } else {
        object = static_cast<Process*>(result->m_08);
        if (!object || !isType(object->field_38, g_1646278))
            return _mm_setzero_ps();
    }
    return slot<Locator>(const_cast<NdGameObject*>(sub_07dc010(object)), 0x258, 0xb7483642u).m_pos;
}

namespace {
// The slot may return a different object after the first query. Keep both calls.
// INFERRED: a has-target test and a target getter; the original calls the controller's +0x40 slot
// once in the test and again in the getter.
inline bool hasTarget(Character* p)
{
    void* ctrl = at<void*>(p, 0x11a0);
    return ctrl && slot<void*>(ctrl, 0x40);
}

inline void* currentTarget(Character* p)
{
    return slot<void*>(at<void*>(p, 0x11a0), 0x40);
}

inline bool updateCollisionStamp(Character* p)
{
    if (!sub_07f9950(&at<Unk_NdPlayerCollision>(p, 0x1e30))) {
        slot<void>(p, 0xa60);
        if (!at<I32>(p, 0x13ec))
            at<I32>(p, 0x13ec) = at<I32>(sub_0a74fc0(), 0x10);
        return true;
    }
    at<I32>(p, 0x13ec) = 0;
    return false;
}

inline const U8* lookupEntry(U32 id, U32 key, U32 stride)
{
    auto* list = sub_0bc4d50(key, 0x6ab9d2d4, NULL);
    // Q14: result local plus break, as the original's search loop.
    const U8* result = NULL;
    U32 count = at<U32>(list, 0);
    if (count) {
        auto* entry = at<const U8*>(list, 8);
        for (U32 i = 0; i < count; ++i, entry += stride) {
            if (at<U32>(entry, 0) == id) {
                result = entry;
                break;
            }
        }
    }
    return result;
}
}

// @func 0x049fbb0
Unk_Vec4 sub_049fbb0(Character* p)
{
    return slot<Unk_Vec4>(at<void*>(p, 0x1138), 0x300);
}

// @func 0x04a1410
bool sub_04a1410(Process* p, const void*, U32 id)
{
    if (id && g_151dbf8.sub_038d7c0(0x5c514121, id, handleOf(p), 0, NULL) != 0)
        return false;
    return true;
}

// @func 0x04a1500
void sub_04a1500(Character* p)
{
    auto& value = at<U32>(p, 0x2dcc);
    if (value != g_15204e0) {
        sub_06df7b0(g_16155a0, p, value);
        value = g_15204e0;
    }
    p->Character::vf_150();
}

// @func 0x04a15f0
void sub_04a15f0(Character* p)
{
    sub_04a1600(p);
}

// @func 0x04a4a00
I32 sub_04a4a00(Character* p, Unk_ProcessSpawnInfo* info)
{
    I32 status = p->Character::vf_68(info);
    if (status <= 0)
        at<U32>(p, 0x2dcc) = sub_06df500(g_16155a0, p, 0.4f, 1.0f);
    return status;
}

// @func 0x04a4df0
float sub_04a4df0(Character* p)
{
    const void* settings = LookupPointer(at<U32>(p, 0x13ac));
    I32 elapsed = I32(frame(p) - at<U32>(p, 0x1480));
    float t = (float(elapsed) / 300.0f) / at<float>(settings, 0x28);
    t = t > 0.0f ? t : 0.0f;
    t = t < 1.0f ? t : 1.0f;
    return 1.0f - ((1.0f - t) * at<float>(settings, 0x2c) + t * 0.0f);
}

// @func 0x04a52d0
Unk_Vec4 sub_04a52d0(Character* p)
{
    Locator loc = at<BoundFrame>(p, 0xd0).GetLocatorWs();
    Unk_04a4fb0Out result;
    return sub_04a4fb0(&result, &loc.m_pos) ? sub_04a5190(&result) : Unk_Vec4(_mm_setzero_ps());
}

// @func 0x04a5320
bool sub_04a5320(I32 index)
{
    const auto* config = (const Unk_CameraConfig*)g_158a9b0;
    return sub_028c7d0(index, &config) != NULL;
}

// @func 0x04a5350
bool sub_04a5350(I32 index)
{
    return playerAt(index) && sub_04a5320(index);
}

// @func 0x04a5420
bool sub_04a5420(Character* p)
{
    return sub_04a5350(at<I32>(p, 0x27d4));
}

// @func 0x04a5620
U32 sub_04a5620(Character* p)
{
    const Unk_ParamEntry* tag = NULL;
    Unk_Vec4 pos = at<BoundFrame>(p, 0xd0).GetLocatorWs().m_pos;
    return sub_07ff760(g_1647396, &tag, 1, &pos, 0xcde4b742, 0xcf0671aa, 0.1f)
        ? at<U32>(tag, 8) : 0;
}

namespace {
// A 4-byte frame count that sits in an 8-byte stack slot (returned through a pointer).
template <typename T>
struct FrameSlot {
    T value;
    U32 unk; // UNRESOLVED: second word never written or read
};
}

// @func 0x04a59d0
I32* sub_04a59d0(I32* out, Character* p)
{
    I32 a = I32(at<U32>(sub_0a74fc0(), 0x10) - at<U32>(p, 0x1060));
    auto* clock = sub_0a74fc0();
    FrameSlot<U32> stamp;
    void* ctrl = at<void*>(p, 0x3e8);
    using Query = U32* (*)(U32*, void*);
    at<Query>(*static_cast<void***>(ctrl), 0x80)(&stamp.value, ctrl);
    I32 b = I32(at<U32>(clock, 0x10) - stamp.value);
    *out = a <= b ? a : b;
    return out;
}

// @func 0x04a5b10
bool sub_04a5b10(Character* p)
{
    if (g_15f5110[0x204] || !(sub_0a7f180(p, 0xf60bc7de) || sub_0a7f180(p, 0x02dda514)))
        return false;
    void* object = at<void*>(p, 0x1190);
    return object && slot<bool>(object, 0x30);
}

// @func 0x04a5b70
bool sub_04a5b70(Character* p)
{
    if (!slot<bool>(p, 0x950))
        return false;
    void* object = at<void*>(p, 0x2640);
    return object && slot<I32>(object, 0x18) == 10;
}

// @func 0x04a64e0
bool sub_04a64e0(Character* p)
{
    if (hasTarget(p) && slot<bool>(currentTarget(p), 0x3e0))
        return true;
    return false;
}

// @func 0x04a6530
bool sub_04a6530(Character* p)
{
    if (hasTarget(p) && slot<bool>(currentTarget(p), 0x3e8))
        return true;
    return false;
}

// @func 0x04a6580
bool sub_04a6580(Character* p)
{
    // Q14: sign test of the 16-bit flags word (bit 15), as the original's js.
    if (hasTarget(p) && at<I16>(currentTarget(p), 0x518) < 0)
        return true;
    return false;
}

// @func 0x04a65d0
bool sub_04a65d0(Character* p)
{
    if (hasTarget(p) && (at<U8>(currentTarget(p), 0x519) & 2))
        return true;
    return false;
}

// @func 0x04a6620
void sub_04a6620(Character* p, void* target)
{
    slot<void>(at<void*>(p, 0x11a0), 0x38, target, true);
    slot<void>(p, 0xad8);
}

// @func 0x04a6750
void sub_04a6750(Character* p, U32 stat)
{
    if (!at<U8>(p, 0x1850))
        sub_04f4bd0(g_0015eed78, I32(I64(double(GetProcessDeltaTime()) * 1000.0)), stat, 0);
}

// @func 0x04a67a0
void sub_04a67a0(Character* p, U32 stat, float value)
{
    if (!at<U8>(p, 0x1850))
        sub_04f4bd0(g_0015eed78, I32(I64(double(value) * 1000.0)), stat, 0);
}

// @func 0x04a9c70
bool sub_04a9c70(Character* p)
{
    return updateCollisionStamp(p);
}

// @func 0x04a9cd0
bool sub_04a9cd0(const Unk_Vec4* pos)
{
    float x, y;
    return sub_0aad640(sub_0aa82a0(0), &x, &y, pos);
}

// @func 0x04ab770
U32 sub_04ab770(const void* object)
{
    U32 fallback = g_15e196c;
    if (!object)
        return fallback;
    U32 id = StringToStringId(at<const char*>(object, 0x48), true);
    return id ? id : fallback;
}

// @func 0x04ab7a0
U32 sub_04ab7a0(U32 id)
{
    void* record = sub_0bee120(id);
    if (id == 0x8f101c32 || id == 0x049353c2)
        return 0;
    if (record && at<U32>(record, 4) == 0x2a1b252c)
        return 1;
    return 0;
}

// @func 0x04ad6b0
void sub_04ad6b0(Character* p, float a, float b)
{
    at<U8>(p, 0x1894) = 1;
    at<float>(p, 0x1870) = a;
    at<float>(p, 0x1890) = b;
    at<Unk_Vec4>(p, 0x1880) = sub_01a5a10(p, false);
}

// @func 0x04aefd0
bool sub_04aefd0(Character* p)
{
    U32 id = sub_0a7f240(p);
    return id == 0xa4e760f7 || id == 0xa7eb9162 || id == 0xf34dd4be ||
           id == 0xf60bc7de || id == 0x5abc2b77 || id == 0x7a74751a;
}

// @func 0x04af020
bool sub_04af020(Character* p)
{
    if (!sub_0a7f180(p, 0x5ec9a3e7))
        return false;
    void* object = at<void*>(p, 0x10c8);
    void* target = object ? slot<void*>(object, 0x158) : NULL;
    return target && slot<bool>(target, 0xc8);
}

// @func 0x04af070
Process* sub_04af070(Character* p)
{
    if (!sub_0a7f180(p, 0xd69dcc37))
        return NULL;
    void* object = at<void*>(p, 0x10a0);
    RigidBody* body = object ? at<RigidBodyHandle>(object, 0x148).ToBody() : NULL;
    return body ? sub_0a6c2d0(body) : NULL;
}

// @func 0x04af260
bool sub_04af260(Character* p)
{
    void* object = at<void*>(p, 0x11a8);
    return (object && slot<bool>(object, 0x98)) || slot<bool>(p, 0xb80) || (at<U8>(p, 0x1401) & 1);
}

// @func 0x04a4980
bool sub_04a4980(Character* p)
{
    void* ctrl = at<void*>(p, 0xfe0);
    Process* prop = sub_07a9990_prop(ctrl, sub_07a96d0_index(ctrl, 2));
    U32 id = sub_04b0050(prop ? "backpack-on" : "backpack-off");
    return at<Unk_AnimOverlays*>(sub_07dcc00(p), 0x48)->sub_09ee180(id, false);
}

// @func 0x04b0750
bool sub_04b0750(Character* p)
{
    auto* mode = &at<Unk_PlayerMoveMode>(p, 0x2528);
    return sub_0a7f180(p, 0xf60bc7de) && !sub_0473060(mode) && !sub_04730a0(mode);
}

// @func 0x04b0a50
bool sub_04b0a50(Character* p, const Unk_Vec4& v, float scale)
{
    if (!(scale > 0.0f))
        return false;
    void* target = at<void*>(p, 0x1150);
    // INFERRED: the virtual is loaded before the argument copy is made.
    auto fn = (bool (*)(void*, Unk_Vec4*))(*(void***)target)[0x30 / 8];
    Unk_Vec4 copy = v;
    if (!fn(target, &copy))
        return false;
    slot<void>(p, 0xa80);
    return true;
}

// @func 0x04b0ab0
bool sub_04b0ab0(Character* p)
{
    return updateCollisionStamp(p);
}

// @func 0x04b0b10
bool sub_04b0b10(Character* p, bool enabled, float value)
{
    if (enabled) {
        if (!(value >= 0.01f) && slot<bool>(at<void*>(p, 0x1138), 0x1b0) && !g_15f5110[0xd0])
            return false;
    } else if (!g_15f5110[0xd0]) {
        return false;
    }
    slot<void>(p, 0xa50);
    return true;
}

// @func 0x04b0b90
bool sub_04b0b90(Character* p, bool force)
{
    void* ctrl = at<void*>(p, 0x1138);
    if (!ctrl || (!force && !slot<bool>(ctrl, 0xc8, 3.4028235e38f)))
        return false;
    slot<void>(at<void*>(p, 0x1138), 0xb8);
    slot<void>(p, 0xa50);
    return true;
}

// @func 0x04b0d60
bool sub_04b0d60(Character* p, float value)
{
    if (!sub_07be4e0(&at<Unk_PlayerJoypad>(p, 0x1cb0), 0xeadb6903, false) ||
        !slot<bool>(at<void*>(p, 0x1168), 0x30, value))
        return false;
    slot<void>(p, 0xa88);
    return true;
}

// @func 0x04b0e60
bool sub_04b0e60(Character* p, const Unk_Vec4& v, float value)
{
    void* aim = at<void*>(p, 0x10c8);
    const auto request = slotFn<bool (*)(void*, Unk_Vec4*, float)>(aim, 0x50);
    Unk_Vec4 copy = v;
    if (!request(aim, &copy, value))
        return false;
    slot<void>(p, 0xa48);
    return true;
}

// @func 0x04b0eb0
bool sub_04b0eb0(Character* p)
{
    if (g_15f5110[0x177] || !sub_04ad700(p))
        return false;
    slot<void>(p, 0xa90);
    return true;
}

// @func 0x04b0f00
void sub_04b0f00(Character* p)
{
    U32& stamp = at<U32>(p, 0x1e10);
    if (stamp != at<U64>(g_156a480, 0x28)) {
        sub_074bb90(sub_0748060(at<I32>(p, 0x27d4)));
        stamp = at<U32>(g_156a480, 0x28);
    }
}

// @func 0x04b14c0
bool sub_04b14c0(Character* p)
{
    if (sub_04a5810(p) || sub_04a65d0(p))
        return false;
    bool mode = sub_0473060(&at<U8>(p, 0x2528));
    return sub_07be4e0(&at<Unk_PlayerJoypad>(p, 0x1cb0), 0x90e7b79c, false) != mode;
}

// @func 0x04b1540
void sub_04b1540(Character* p)
{
    slot<void>(p, 0xb98);
    slot<void>(p, 0xb30);
    if (at<U8>(p, 0x5f0) & 2)
        slot<void>(p, 0xab8);
    else
        slot<void>(p, 0xac0);
}

// @func 0x04b15a0
void* sub_04b15a0(Character* p)
{
    void* result = operator new(0x20);
    at<void**>(result, 0) = vt_14ba208 + 2;
    at<Unk_Vec4>(result, 0x10) = at<BoundFrame>(p, 0xd0).GetLocatorWs().m_pos;
    return result;
}

// @func 0x04b19a0
const U8* sub_04b19a0(U32 id)
{
    return lookupEntry(id, 0x4ec5c957, 0x18);
}

// @func 0x04b19f0
const U8* sub_04b19f0(U32 id)
{
    return lookupEntry(id, 0x21b30dc9, 0x14);
}

// @func 0x04b1c80
float sub_04b1c80(Character* p)
{
    return sub_0a7f180(p, 0x48c615d8)
        ? g_151dbf8.sub_038d490(0xe242e56b, handleOf(p), 1.0f, NULL) : 1.0f;
}

// @func 0x04b2a30
void sub_04b2a30(Character* p)
{
    if (!Unk_NetIsNetGame()) {
        sub_07eb2a0(p, true);
        Unk_Vec4 zero(_mm_setzero_ps());
        sub_07deaa0(p, &zero);
    }
}

// @func 0x04b2b10
const U8* sub_04b2b10(Character* p, const U8* settings, U32 id, U32 state)
{
    auto* list = at<const void*>(settings, 0xa0);
    U32 count = at<U32>(list, 0);
    for (U32 i = 0; i != count; ++i) {
        auto* entry = at<const U8*>(list, 8) + i * 0x1c;
        U32 key = at<U32>(entry, 0);
        if (key == id || (state == 0x66bbea7a && key + 1 == id))
            return entry;
    }
    return NULL;
}

// @func 0x04b2b90
void sub_04b2b90(Character* p, bool b)
{
    U16& flags = at<U16>(p, 0x1400);
    // Q14: operand order of the or gives the original's register choice.
    flags = (U16(b) << 10) | (flags & 0xfbff);
    at<U32>(p, 0x1404) = 0;
    at<U32>(p, 0x1408) = 0;
}

// @func 0x04b2da0
bool sub_04b2da0(Character* p)
{
    const U8* settings = sub_04b2af0(p);
    float x = at<float>(p, 0x1414);
    return x >= at<float>(settings, 0x90) && x <= at<float>(settings, 0x98);
}

// @func 0x04b3490
float sub_04b3490(Process* pickup, Character* player)
{
    Locator a = at<BoundFrame>(pickup, 0xd0).GetLocatorWs();
    Locator b = at<BoundFrame>(player, 0xd0).GetLocatorWs();
    return _mm_cvtss_f32(UnkV_Splat1(a.m_pos.m)) - _mm_cvtss_f32(UnkV_Splat1(b.m_pos.m));
}

// @func 0x04b3880
Locator sub_04b3880(const void* self, const Unk_Vec4& direction)
{
    Unk_Vec4 rotation = sub_0c6e0b0(direction);
    return Locator(at<Unk_Vec4>(self, 0x10).m, rotation.m);
}

namespace {
inline __m128 forwardOf(__m128 q)
{
    __m128 x = UnkV_Splat0(q), y = UnkV_Splat1(q);
    __m128 z = UnkV_Splat2(q), w = UnkV_Splat3(q);
    __m128 a = _mm_add_ps(_mm_mul_ps(x, z), _mm_mul_ps(w, y));
    __m128 b = _mm_sub_ps(_mm_mul_ps(y, z), _mm_mul_ps(w, x));
    __m128 c = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(_mm_mul_ps(x, x), _mm_mul_ps(y, y)));
    __m128 v = _mm_unpackhi_ps(_mm_unpackhi_ps(a, c), b);
    __m128 dir = _mm_add_ps(_mm_add_ps(v, v), _mm_setr_ps(0, 0, 1, 0));
    return dir;
}
}

// @func 0x049e7b0
void sub_049e7b0(Character* p, I32 kind, float* out)
{
    if (kind == 1) {
        __m128 q = p->m_boundFrame.GetLocatorWs().m_rot.m;
        _mm_storeu_ps(out, forwardOf(q));
        out[4] = 2.2f;
    }
}

// @func 0x04a1540
void sub_04a1540(Character* p)
{
    sub_0380bf0(p);
    auto& value = at<U32>(p, 0x2dcc);
    if (value != g_15204e0) {
        sub_06df7b0(g_16155a0, p, value);
        value = g_15204e0;
    }
    if (auto* object = at<void*>(p, 0x1110))
        slot<void>(object, 0x28);
    if (auto* object = at<void*>(p, 0x1170))
        slot<void>(object, 0xb0);
    if (auto* object = at<void*>(p, 0x1080))
        slot<void>(&at<U8>(object, 0x128), 0x10);
    slot<void>(p, 0x9c0, true);
    slot<void>(p, 0x9c0, false);
    sub_046a570(p);
}

// @func 0x04a9a80
void sub_04a9a80(Character* p)
{
    auto& start = at<U32>(p, 0x2df4);
    if (start == 0xc0000000)
        return;
    U32 now = frame(p);
    I32 id = at<I32>(p, 0x574);
    auto& previous = at<U32>(p, 0x2df8);
    if (id != -1) {
        I32 step = at<I32>(p, 0x2dfc);
        I32 elapsed = I32(now - start);
        if (elapsed / step != I32(previous - start) / step) {
            I32 delay = at<I32>(p, 0x2e00);
            I32 end = I32(U32(delay) + at<U32>(p, 0x2e04));
            if (elapsed > delay && elapsed < end)
                sub_0a36310(g_172e520, id);
            else if (elapsed >= end) {
                sub_0a362e0(g_172e520, id);
                start = 0xc0000000;
            }
        }
    }
    previous = now;
}

// @func 0x04ad210
void sub_04ad210(void* self)
{
    at<void**>(self, 0) = vt_14ba180 + 2;
    _mm_storeu_ps(&at<float>(self, 0x10), _mm_setzero_ps());
    at<U8>(self, 0x20) = 0;
    at<Unk_ProcessHandleRec*>(self, 0x28) = NULL;
    at<U32>(self, 0x30) = 0;
    at<U8>(self, 0x38) = 0xff;
    at<I32>(self, 0x3c) = -1;
    at<U32>(self, 0x40) = 0;
    _mm_storeu_ps(&at<float>(self, 0x48), _mm_setzero_ps());
    at<U8>(self, 0x70) = 0;
}

// @func 0x04aeeb0
const U8* sub_04aeeb0(Character* p)
{
    U32 id = p->vf_260();
    U32 type = at<U32>(p, 0x30);
    if ((type == 0xf2c86c22 || type == 0xa5a63e9b) && (at<U8>(p, 0x5f0) & 1)) {
        U32 index = at<U8>(p, 0x700);
        const void* list = sub_03e8220(g_15d38c0);
        return at<const U8*>(at<const void*>(list, 8), index * 0x70 + 0x60);
    }
    const void* list = LookupPointerOrDefault(0x74bfa7d0, NULL);
    if (list) {
        for (U32 i = 0; i < at<U32>(list, 0); ++i) {
            auto* entry = at<const U8*>(list, 8) + i * 0x20;
            if (at<U32>(entry, 8) == id)
                return entry;
        }
    }
    return NULL;
}

// @func 0x04aee00
const void* sub_04aee00(Character* p)
{
    const U8* entry = sub_04aeeb0(p);
    const void* fx = entry ? sub_0933eb0(at<U32>(entry, 0x1c)) : NULL;
    return fx ? fx : p->Character::vf_3a8();
}

// @func 0x04b1720
bool sub_04b1720(Character*, U32 id, float value)
{
    auto* list = sub_0bc4d50(0xc432dea3, 0x6ab9d2d4, NULL);
    for (I32 i = 0; i < at<I32>(list, 0); ++i) {
        auto* entry = at<const U8*>(list, 8) + i * 12;
        if (at<U32>(entry, 0) == id && value >= at<float>(entry, 4) && value <= at<float>(entry, 8))
            return true;
    }
    return false;
}

// @func 0x04a4c20
float sub_04a4c20(Character* p)
{
    float value = p->vf_1a0();
    return value * at<float>(sub_049dc90(p), 8);
}

// @func 0x04a5a40
bool sub_04a5a40(Character* p)
{
    const void* settings = LookupPointer(0xbc6ec1e8);
    FrameSlot<I32> elapsed;
    sub_04a59d0(&elapsed.value, p);
    return !at<U8>(p, 0x1e1c) || float(elapsed.value) / 300.0f > at<float>(settings, 8);
}

// @func 0x04a5bb0
bool sub_04a5bb0(Character* p)
{
    if (!at<U32>(at<void*>(&g_1524a70, 0x78), 0x9c)) {
        g_15f5110[0x137] = 0;
        return false;
    }
    auto* pad = &at<Unk_PlayerJoypad>(p, 0x1cb0);
    if (sub_07be4e0(pad, 0x2ee96703, false))
        g_15f5110[0x137] = 1;
    if (sub_07be4e0(pad, 0x89335b6e, false))
        g_15f5110[0x137] = 0;
    return sub_04a4e70(p);
}

// @func 0x04a6bd0
void sub_04a6bd0(Character* p)
{
    sub_074b300(sub_0748060(at<I32>(p, 0x27d4)));
}

// @func 0x04a6bf0
void sub_04a6bf0(Character* p)
{
    sub_006aaf0(at<void*>(p, 0x1868));
}

// @func 0x04a6da0
Unk_Vec4 sub_04a6da0(Character* p)
{
    __m128 v = at<Unk_Vec4>(p, 0x1e90).m;
    return UnkQ_InvRotate(p->m_boundFrame.GetParentSpace()->m_rot.m, v);
}

// @func 0x04a7500
Process* sub_04a7500(Character* p)
{
    const auto& handle = at<Unk_ProcessHandle>(p, 0x1840);
    return Unk_ProcessFromHandle(handle.m_pRec, handle.m_id);
}

// @func 0x04ab1d0
bool sub_04ab1d0(U32 screen)
{
    Process* p = playerAt(screen);
    return p && at<U8>(p, 0x1850);
}

// @func 0x04acfe0
bool sub_04acfe0(U32 screen)
{
    return !playerAt(screen) || sub_04acea0(screen);
}

// @func 0x04ad080
bool sub_04ad080(U32 screen)
{
    return playerAt(screen) && sub_04acea0(screen);
}

// @func 0x04ad150
bool sub_04ad150(U32 screen)
{
    return screen <= 1 && !Unk_NetIsNetGame() && playerAt(screen) && sub_04acea0(screen);
}

// @func 0x04ad4f0
void sub_04ad4f0(Character* p)
{
    if (auto* rope = sub_04a7500(p))
        sub_07ccbe0(static_cast<ProcessPhysRope*>(rope));
    at<Unk_ProcessHandleRec*>(p, 0x1840) = NULL;
    at<U32>(p, 0x1848) = 0;
}

// @func 0x04aece0
bool sub_04aece0(Character* p)
{
    auto handle = handleOf(p);
    Unk_BoxedValue out, args[4] = {};
    sub_0a71ca0(&out, NULL, 0, 0x1614c3fb, handle.m_pRec, handle.m_id,
                &args[0], &args[1], &args[2], &args[3]);
    return out.m_type && U8(out.m_value);
}

// @func 0x04aed90
bool sub_04aed90(Character* p)
{
    return sub_0a7f180(p, 0xbc9990a7) && slot<void*>(p, 0x7f8) &&
           sub_05d51e0(slot<void*>(p, 0x7f8)) && sub_05d51e0(slot<void*>(p, 0x7f8)) != p;
}

// @func 0x04af0c0
bool sub_04af0c0(Character* p)
{
    Process* owner = sub_04af070(p);
    return (owner && at<U32>(owner, 0x30) == 0x310f465e && slot<bool>(owner, 0x3e0)) ||
           (at<U8>(p, 0x1400) & 0x60);
}

// @func 0x04b0580
void sub_04b0580(Character* p)
{
    void* object = at<void*>(p, 0x1e08);
    at<U32>(object, 0x24) = 0;
    at<U8>(object, 0x28) = 0;
    if (sub_08e4250() && !g_15f5110[0x11d]) {
        object = at<void*>(p, 0x1e08);
        Unk_Vec4 pos = p->m_boundFrame.GetLocatorWs().m_pos;
        Unk_Vec4 size(_mm_set1_ps(10.0f));
        sub_06e3d60(object, &pos, &size);
    };
}

// @func 0x04b0610
void sub_04b0610(Character* p)
{
    sub_00375a0(p);
}

// @func 0x04b0630
bool sub_04b0630(Character* p)
{
    if (sub_0a7f180(p, 0x2fd87916))
        return false;
    __m128 v = slot<Unk_Vec4>(p, 0x660).m;
    // Q14: swapped-pair add order of the dot product.
    float length = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3P(v, v)));
    return !(at<float>(LookupPointer(0x6d3f5032), 0) > length);
}

// @func 0x04b2370
bool sub_04b2370(Character* p, U32 index)
{
    return sub_046dd60(p, index);
}

// @func 0x04b2560
Unk_Vec4 sub_04b2560(I32 angle, I32 fullCircle)
{
    float a = sub_04b28e0(angle, fullCircle);
    float x = sinf(a);
    return _mm_setr_ps(x, 0, cosf(a), 0);
}

// @func 0x04b2e10
void sub_04b2e10(Character* p)
{
    sub_0032620(&at<U8>(p, 0x2dd0), handleOf(p));
}

// @func 0x04b3390
bool sub_04b3390(Character* p, float* out)
{
    if (!sub_0a7f180(p, 0x5ec9a3e7))
        return false;
    auto* ctrl = at<void*>(p, 0x10c8);
    void* target = ctrl ? slot<void*>(ctrl, 0x158) : NULL;
    Locator loc;
    if (!target || !slot<bool>(target, 0xc8) || !slot<bool>(target, 0xd0, &loc))
        return false;
    *out = _mm_cvtss_f32(UnkV_Splat1(loc.m_pos.m)) + 0.9f;
    return true;
}

// @func 0x049c6d0
void sub_049c6d0(I32 screen)
{
    if (slot<bool>(g_156a488, 0x50))
        sub_06522c0();
    auto& h = g_15e19a0[screen];
    sub_0a7f5c0(h.m_pRec, h.m_id);
    if (!g_17152a0) {
        Locator view = sub_074a020(screen);
        sub_074a110(sub_0748060(screen), &view, false);
        if (!screen)
            sub_06522c0();
    }
}

// $cmd::player [N] command table handler.
// @func 0x049c530
void sub_049c530()
{
    if (playerAt(0))
        sub_049c6d0(0);
    else
        sub_049c760(0);
}

namespace {
inline Unk_BoxedValue query(Unk_ProcessHandle h, U32 msg)
{
    Unk_BoxedValue out, args[4] = {};
    sub_0a71ca0(&out, NULL, 0, msg, h.m_pRec, h.m_id,
                &args[0], &args[1], &args[2], &args[3]);
    return out;
}
}

namespace {
inline __m128 clampLookAt(Character* p, __m128 pos)
{
    if (at<U32>(sub_04a0d90(p), 0x2c) == 1) {
        bool half = sub_0472b10(&at<U8>(p, 0x2528))[0x88] != 0;
        auto* instance = sub_09fbd50(sub_09fad80(sub_07dcc00(p)));
        if (at<U8>(instance, 0xf8) & 8) {
            auto& frame = const_cast<BoundFrame&>(instance->sub_09e2d40());
            __m128 height = _mm_sub_ps(UnkV_Splat1(frame.GetLocatorWs().m_pos.m),
                                      _mm_set1_ps(half ? 0.5f : 1.0f));
            __m128 delta = _mm_sub_ps(pos, p->m_boundFrame.GetLocatorWs().m_pos.m);
            __m128 y = _mm_min_ps(_mm_add_ps(UnkV_Splat1(delta), height), UnkV_Splat1(pos));
            pos = _mm_blend_ps(pos, y, 2);
        }
    }
    return pos;
}
}

// @func 0x049f910
Unk_Vec4 sub_049f910(Character* p)
{
    __m128 pos = _mm_add_ps(p->m_boundFrame.GetLocatorWs().m_pos.m, at<Unk_Vec4>(p, 0x1c40).m);
    return clampLookAt(p, pos);
}

// @func 0x049f830
Unk_Vec4 sub_049f830(Character* p)
{
    if (sub_0a7dd80(p)) {
        auto result = query(handleOf(p), 0x2df88f67);
        if (result.m_type == 10)
            return _mm_loadu_ps(reinterpret_cast<const float*>(result.m_value));
    }
    return sub_049f910(p);
}

// @func 0x049fa60
Unk_Vec4 GetIdealAlignFromHeels(Character* p)
{
    auto* joints = static_cast<const Unk_AnimDataSub28*>(sub_09f88d0(sub_07dcc00(p)));
    I32 left = sub_07e00e0(p, 0xd4d0e3f2);
    RECON_ASSERT(left >= 0, "lHeel >= 0", kPlayerFile, "GetIdealAlignFromHeels", 0x4c8);
    I32 right = sub_07e00e0(p, 0xe1216d15);
    RECON_ASSERT(right >= 0, "rHeel >= 0", kPlayerFile, "GetIdealAlignFromHeels", 0x4ca);
    __m128 a = sub_09f6a80(joints, U32(left))->m;
    __m128 b = sub_09f6a80(joints, U32(right))->m;
    __m128 center = _mm_mul_ps(_mm_add_ps(a, b), UnkV_RecipNR(_mm_set1_ps(2.0f)));
    // INFERRED: integer-domain blend (vpblendw 0xf3): the position with the centre's y.
    return _mm_castsi128_ps(_mm_blend_epi16(_mm_castps_si128(center),
                                            _mm_castps_si128(p->m_boundFrame.GetLocatorWs().m_pos.m), 0xf3));
}

// @func 0x04a4e70
bool sub_04a4e70(Character* p)
{
    if (sub_04a4f90(p))
        return true;
    const auto& h = at<Unk_ProcessHandle>(g_15f5110, 0x198);
    if (h.m_pRec && h.m_id && h.m_pRec->m_pProcess && h.m_pRec->m_pProcess->field_8c == h.m_id) {
        auto result = query(h, 0x6a5be17f);
        if (result.m_type && U8(result.m_value))
            return true;
    }
    auto* sender = sub_0777300(&g_1642b90);
    return sender && (at<U8>(sender, 0x1c0) & 0x20);
}

// @func 0x04a5810
bool sub_04a5810(Character* p)
{
    if (sub_04a64e0(p) || sub_04a6530(p))
        return true;
    auto& ctrl = at<void*>(p, 0x11a0);
    return ctrl && (slot<bool>(ctrl, 0xa8) || slot<bool>(ctrl, 0xd0) ||
                    slot<bool>(ctrl, 0x160) || slot<bool>(ctrl, 0x158));
}

// @func 0x04a5900
void sub_04a5900(Character* p)
{
    U32 state = sub_0a7f240(p);
    if (state == 0xe1939f43 || state == 0xb713a9fd) {
        __m128 v = slot<Unk_Vec4>(p, 0x660).m;
        // Q14: swapped-pair add order of the dot product.
        if (_mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3P(v, v))) > 2.0f)
            return;
    }
    if (at<I32>(p, 0x1204) > at<I32>(p, 0x1200))
        at<U32>(p, 0x1200) = frame(p);
}

// @func 0x04b1890
void* sub_04b1890(U32 id, bool a, bool b)
{
    auto* table = sub_0bc4d50(0x281f1827, 0x6ab9d2d4, NULL);
    for (U32 i = 0; i != at<U32>(table, 0); ++i) {
        auto* entry = at<U8*>(table, 8) + i * 0x18;
        if (at<U32>(entry, 0) == id && ((a && entry[4]) || (b && entry[5])))
            return entry;
    }
    return NULL;
}

// @func 0x04b17a0
void* sub_04b17a0(const void* pack, bool a, bool b)
{
    U32 id = pack ? at<U32>(pack, 0x194) : 0;
    return sub_04b1890(id ? id : 0x5338a43c, a, b);
}

// @func 0x04b2910
float GetAngleRadFromVec(const Unk_Vec4& v)
{
    __m128 x = UnkV_Dot3(v.m, _mm_set_ss(1.0f));
    x = _mm_max_ps(_mm_min_ps(x, _mm_set1_ps(1.0f)), _mm_set1_ps(-1.0f));
    float angle = acosf(_mm_cvtss_f32(x));
    RECON_ASSERT(__builtin_isfinite(angle), "IsFinite(angleRad)", kPlayerFile, "GetAngleRadFromVec", 0x1fa9);
    float result = _mm_cvtss_f32(UnkV_Splat2(v.m)) >= 0 ? angle : 6.2831855f - angle;
    RECON_ASSERT(__builtin_isfinite(result), "IsFinite(result)", kPlayerFile, "GetAngleRadFromVec", 0x1faf);
    return result;
}

// @func 0x04a1200
Process* sub_04a1200(Character* p)
{
    if (I32(frame(p) - at<U32>(p, 0x11ec)) > 39)
        return NULL;
    const auto& h = at<Unk_ProcessHandle>(p, 0x11f0);
    return Unk_ProcessFromHandle(h.m_pRec, h.m_id);
}

// @func 0x04a4120
void sub_04a4120(Character* p)
{
    auto* settings = sub_049dc90(p);
    slot<void>(at<void*>(p, 0x2788), 0x98, Unk_NetIsNetGame() ? 0 : at<I32>(settings, 0));
}

// @func 0x04a4d50
bool sub_04a4d50(Character* p, const void* object)
{
    return g_15198f8.sub_00727f0() || !at<U8>(object, 0x148);
}

// @func 0x04aad00
bool sub_04aad00(I32 index, BoundFrame* out)
{
    const auto* snapshot = sub_04aac60(index);
    if (!out || !snapshot)
        return false;
    *out = at<BoundFrame>(snapshot, 0x60);
    return true;
}

// @func 0x04acea0
bool sub_04acea0(U32 index)
{
    return playerAt(index) && slot<bool>(playerAt(index), 0x6c0);
}

// @func 0x04b2e40
bool sub_04b2e40(Character* p)
{
    if (!sub_0a7f180(p, 0x8934fe7e))
        return false;
    auto result = query(handleOf(p), 0xeafe981e);
    return sub_0becf20(Unk_AsBoxed(&result), false);
}

// @func 0x04a1040
void sub_04a1040(Character* p)
{
    auto& groups = at<void**>(p, 0x2770);
    groups = NULL;
    if (Unk_NetIsNetGame()) {
        groups = new void*[8];
        for (U32 i = 0; i != 8; ++i) {
            void* group = GetAnimArtGroup(0, i);
            groups[i] = group;
        }
    }
}

// @func 0x04a4fb0
bool sub_04a4fb0(Unk_04a4fb0Out* out, const Unk_Vec4*)
{
    out->m_00 = out->m_08 = out->m_10 = out->m_18 = out->m_20 = NULL;
    out->m_28 = -1;
    out->m_2c = 0;
    auto& config = at<void*>(&g_1524a70, 0x78);
    auto& levels = at<Unk_LevelMgr*>(&g_1524a70, 0x48);
    if (U32 id = at<U32>(config, 0x9c)) {
        auto* object = sub_0a7a3d0(&g_1769bb0, id);
        out->m_08 = object;
        if (!object || !isType(object->field_38, g_1646278))
            out->m_00 = sub_07a0730(levels, id);
        out->m_2c = 1;
        if (U32 a = at<U32>(config, 0xa0))
            out->m_10 = sub_0a7a3d0(&g_1769bb0, a);
        if (U32 b = at<U32>(config, 0xa4))
            out->m_18 = sub_0a7a3d0(&g_1769bb0, b);
        if (U32 c = at<U32>(config, 0xa8))
            out->m_20 = sub_0a7a3d0(&g_1769bb0, c);
        return true;
    }
    auto* sender = sub_0777300(&g_1642b90);
    if (!sender)
        return false;
    if (U32 id = sub_0769800(sender)) {
        out->m_08 = sub_0a7a3d0(&g_1769bb0, id);
        out->m_2c = sub_0769810(sender);
        return true;
    }
    if (U32 id = sub_07697f0(sender)) {
        out->m_00 = sub_07a0730(levels, id);
        return true;
    }
    return false;
}

// @func 0x04a6650
void sub_04a6650(Character* p)
{
    __m128 q = p->m_boundFrame.GetLocatorWs().m_rot.m;
    __m128 squared = UnkV_Dot4(q, q);
    __m128 length = UnkV_SafeSqrt(squared);
    if ((_mm_cvtsi128_si32(_mm_castps_si128(length)) & 0xfffffff8u) != 0x3f800000)
        p->sub_07cded0(_mm_mul_ps(q, UnkV_RsqrtNR(squared)));
    slot<void>(p, 0xba8);
    Unk_Mat33 rotation;
    sub_0c73850(&rotation, p->m_boundFrame.GetLocatorWs().m_rot);
    at<Unk_Mat33>(p, 0x1378) = rotation;
}

// @func 0x04a7b00
void sub_04a7b00(Character* p, NdGameObject* const* objects, U32 count)
{
    auto* camera = static_cast<Unk_RenderCamera*>(sub_0aa82a0(0));
    auto& used = at<U8>(p, 0x2d44);
    used = 0;
    for (U32 i = 0; i < count && used < 8; ++i) {
        NdGameObject* object = objects[i];
        if (!isType(object->field_38, g_158b498))
            continue;
        Unk_Vec4 sphere = sub_07dcbe0(object);
        if (sub_0aaa8a0(camera, reinterpret_cast<const Unk_Vec4f*>(&sphere))) {
            auto& h = at<Unk_ProcessHandle>(p, 0x2d48 + 16 * used++);
            h.m_pRec = object->m_pHandle;
            h.m_id = object->field_8c;
        }
    }
}

// @func 0x04a8720
void sub_04a8720(Character* p)
{
    U32 next = sub_09cd890(sub_09fad80(sub_07dcc00(p)));
    auto& last = at<U32>(p, 0x2d40);
    bool from = last == 0x41c84248 && (next == 0xd923ebe9 || next == 0x9c07ca40);
    bool to = next == 0x41c84248 && (last == 0xd923ebe9 || last == 0x9c07ca40);
    if ((from || to) && sub_0472b50(&at<Unk_PlayerMoveMode>(p, 0x2528)) == 0xe8ff988b)
        sub_0017270(g_1565d90, from ? 0x935ecbe0 : 0xa32a11fd, p, NULL, &g_16207d0, NULL);
    last = next;
}

namespace {
const size_t kSettingsOffsets[] = {0xcc8, 0xce0, 0xce4, 0xce8, 0xcec, 0xcf0, 0xcf4, 0xcf8, 0xcfc};

inline void applySettings(Character* p, const float* values)
{
    for (size_t i = 0; i != 9; ++i) {
        size_t base = size_t(at<U32>(p, 0x27d4)) * 0x1110;
        sub_0bca190(&at<float>(g_1a85e50, base + kSettingsOffsets[i]),
                    values + i, 0x66, p, at<float>(p, 0x13f0));
    }
}
}

// @func 0x04aa590
void sub_04aa590(Character* p)
{
    const float values[] = {0.2f, 1, 0, 0, 0.8f, 0.86f, 1.2f, 4, 5};
    applySettings(p, values);
}

// @func 0x04aa790
void sub_04aa790(Character* p)
{
    const float values[] = {0, 0, 0, 0, 0, 0, 0, 50, 50};
    applySettings(p, values);
}

// @func 0x04aa990
void sub_04aa990(Character* p)
{
    for (size_t offset : kSettingsOffsets)
        sub_0bcac50(g_1a85e50 + size_t(at<U32>(p, 0x27d4)) * 0x1110 + offset, p);
}

// @func 0x04b07b0
float sub_04b07b0(Character* p)
{
    float value = at<float>(sub_09f9630(sub_07dcc00(p)), 0x78);
    const auto* mode = sub_0472b10(&at<U8>(p, 0x2528));
    float low = at<float>(mode, 0x24);
    float high = at<float>(mode, 0x28);
    if (auto* settings = g_15198f8.sub_0072830()) {
        float f = at<float>(settings, 0x4c);
        high = f * at<float>(mode, 0x28) + (1.0f - f) * at<float>(mode, 0x24);
    }
    float start = at<float>(mode, 0x0c);
    float t = (value - start) / (at<float>(mode, 0x10) - start);
    t = t > 0 ? t : 0;
    t = t < 1 ? t : 1;
    float result = high * t + low * (1.0f - t);
    float minimum = low < high ? low : high;
    float maximum = low > high ? low : high;
    result = result > minimum ? result : minimum;
    return result < maximum ? result : maximum;
}

// @func 0x04b1ce0
bool sub_04b1ce0(U32 a, U32 b, I32 kind)
{
    auto* record = sub_0403a80(g_15dd368, a, b, -1);
    if (!record)
        return false;
    I32 index = sub_0402f60(g_15dd368, a, b) + 1;
    I32 last = at<I32>(record, 8) - 1;
    if (index > last)
        index = last;
    if (index < 0 || U32(kind) > 1)
        return false;
    auto* level = at<const U8*>(record, 0x10) + 0x28 * index;
    for (I32 i = 0; i < at<I32>(level, 8); ++i) {
        U32 id = at<U32>(at<const void*>(level, 0x10), 12 * i);
        if (id == (kind ? 0x4c433cea : 0xf31d0f58))
            return true;
    }
    return false;
}

// @func 0x04b2bc0
void sub_04b2bc0(Character* p, U32 state, U32 id)
{
    // Function-local static at 0x15e1990 (guard 0x15e1998).
    static volatile U32 stamp = 0xc0000000;
    stamp = frame(p);
    auto& current = at<U32>(p, 0x1404);
    auto& previous = at<U32>(p, 0x1408);
    auto& key = at<U32>(p, 0x140c);
    current = state;
    key = id;
    const U8* settings = sub_04b2af0(p);
    const U8* entry = sub_04b2b10(p, settings, key, current);
    auto& value = at<float>(p, 0x1414);
    auto& result = at<U32>(p, 0x1410);
    if (current == 0x66bbea7a) {
        // This second search checks key+1 as well as key. The image has no end test.
        auto* row = at<const U8*>(at<const void*>(settings, 0xa0), 8);
        while (at<U32>(row, 0) != key && at<U32>(row, 0) != key + 1)
            row += 0x1c;
        result = at<U32>(row, 0x0c);
    } else if (current == 0x13c16119) {
        result = 0;
    } else if (current == 0xa03a6362) {
        if (!id) {
            result = at<U32>(entry, 0x0c);
            if (!previous)
                value = at<float>(settings, 0x9c);
        } else if (at<float>(settings, 0x90) + 0.01f >= value) {
            result = at<U32>(entry, 0x10);
        }
    }
    previous = current;
}

namespace {
inline float wrapDegrees(float degrees)
{
    float angle = fmodf(degrees, 360.0f);
    if (angle < -180.0f)
        return angle + 360.0f;
    if (angle > 180.0f)
        return angle - 360.0f;
    return angle;
}

inline float yaw(__m128 v)
{
    return wrapDegrees(atan2f(_mm_cvtss_f32(v), _mm_cvtss_f32(UnkV_Splat2(v))) * 57.29578f);
}

inline float rotationYaw(__m128 q)
{
    return yaw(forwardOf(q));
}
}

// @func 0x04b1a40
void sub_04b1a40(void* self, const Unk_Vec4& rotation)
{
    float before = rotationYaw(at<Unk_Vec4>(self, 0).m);
    float after = rotationYaw(rotation.m);
    float dt = GetProcessDeltaTime();
    at<float>(self, 0x10) = dt > 0 ? wrapDegrees(after - before) / dt : 0;
    at<Unk_Vec4>(self, 0) = rotation;
}

// @func 0x04a9420
void sub_04a9420(Character* p)
{
    Unk_Vec4 rotation = at<Unk_Vec4>(p, 0x120);
    sub_04b1a40(&at<U8>(p, 0x2ae0), rotation);
}

// @func 0x04b1db0
void sub_04b1db0(U32 screen, I32 kind, bool enabled)
{
    if (!sub_0403a70(g_15dd368) || U32(kind) > 1)
        return;
    I32 count = sub_0404e50(g_15dd368, screen);
    for (I32 i = 0; i < count; ++i)
        if (sub_04b1ce0(screen, i, kind))
            sub_0403d90(g_15dd368, screen, i, enabled);
}

// @func 0x04b1f70
void sub_04b1f70(U32 screen, I32 kind)
{
    if (!sub_0403a70(g_15dd368) || U32(kind) > 1)
        return;
    I32 count = sub_0404e50(g_15dd368, screen);
    for (I32 i = 0; i < count; ++i)
        if (sub_04b1ce0(screen, i, kind))
            sub_0404a60(g_15dd368, screen, i);
}

// @func 0x04b2130
void sub_04b2130(Character* p, void* arg, I32 index, bool flag)
{
    U8* entry = slot<U8*>(p, 0x8f0) + index * 0x18;
    void* item = at<void*>(entry, 0);
    if (!item)
        return;
    if (Unk_NetIsNetGame() && at<U32>(entry, 8) < at<U32>(item, 0x24))
        sub_04b1db0(at<U32>(p, 0x27d4), 1, true);
    sub_046d040(p, arg, index, flag);
}

// @func 0x04b21c0
void sub_04b21c0(Character* p, void* object, I32 index)
{
    sub_0439650(&at<U8>(object, 0xd0), index);
    if (U32(index) < 2)
        at<U32>(at<void*>(g_15ff120, 0x568), 0x11a0 + index * 4) = at<U32>(g_156a480, 0xa0);
    I32 kind = sub_046dbd0(p, index);
    if (!Unk_NetIsNetGame()) {
        slot<void>(p, 0x9c0, kind);
        return;
    }
    sub_04b1f70(at<U32>(p, 0x27d4), kind);
    if (index == 1)
        sub_04b1db0(at<U32>(p, 0x27d4), 1, true);
}

// @func 0x04b2290
bool sub_04b2290(Character* p, I32 index)
{
    if (!sub_046dbf0(p, index))
        return false;
    if (Unk_NetIsNetGame()) {
        void* a = sub_046ba30(p, 0);
        void* b = sub_046ba30(p, 1);
        auto full = [p](void* entry, I32 index) {
            void* data = entry ? at<void*>(entry, 0x48) : NULL;
            if (!data)
                return false;
            I32 limit = at<I32>(data, 0x24);
            return limit == I32(slot<float>(p, 0x9c8, index));
        };
        bool first = full(a, 0);
        if (full(b, 1) && first)
            sub_04b1db0(at<U32>(p, 0x27d4), 1, false);
    }
    return true;
}

// @func 0x04b2380
void Unk_14ba1a0::sub_04b2380(const Unk_Vec4& pos)
{
    auto* job = reinterpret_cast<Unk_CastJob*>(m_job);
    if (sub_0935fa0(job))
        sub_0935fc0(job);
    sub_0935c70(job, m_count, 1, 0x801, 7, NULL, 0);
    __m128 offset = _mm_setr_ps(0, m_e4, 0, m_e4);
    Unk_Vec4 start = _mm_add_ps(offset, pos.m);
    __m128 down = _mm_mul_ps(_mm_set1_ps(m_e8), _mm_setr_ps(0, -1, 0, 0));
    __m128 scale = _mm_set1_ps(m_ec);
    for (U32 i = 0; i < U32(m_count); i += 2) {
        __m128 direction = sub_04b2560(i, m_count).m;
        Unk_Vec4 corner = _mm_add_ps(_mm_mul_ps(_mm_add_ps(direction, offset), scale), pos.m);
        sub_0935fd0(job, i, &start, &corner);
        Unk_Vec4 end = _mm_add_ps(down, corner.m);
        sub_0935fd0(job, i + 1, &corner, &end);
    }
    Unk_ProcessHandle ignore = {};
    sub_0936160(job, 0x10001a, 0, &ignore);
    sub_0935e50(job, "", 0, "", 0);
}

// @func 0x04b25e0 sym=_ZN11Unk_14ba1a011sub_04b25e0Eb
bool sub_04b25e0_direction(Unk_14ba1a0* self, const Unk_Vec4* direction)
{
    auto* job = reinterpret_cast<Unk_CastJob*>(self->m_job);
    if (!sub_0935fa0(job))
        return true;
    sub_0927f80(job);
    float heading = direction ? yaw(direction->m) : 0;
    bool supported = true;
    for (U32 i = 0; i < U32(self->m_count); i += 2) {
        if (sub_0936800(job, i, 0))
            continue;
        if (sub_0936800(job, i + 1, 0)) {
            auto normal = sub_0936ab0(job, i + 1, 0);
            float y = _mm_cvtss_f32(UnkV_Splat1(normal.m));
            if (!(y < 0.75f) && !(sub_0936970(job, i + 1, 0) & 0x600000))
                continue;
        }
        if (direction) {
            float angle = wrapDegrees(sub_04b28e0(i + 1, self->m_count) * 57.29578f);
            if (__builtin_fabsf(wrapDegrees(angle - heading)) > 90.0f)
                continue;
        }
        supported = false;
    }
    sub_0935fc0(job);
    return supported;
}

// @func 0x04a9d00
void sub_04a9d00(Character* p)
{
    auto* job = &at<Unk_CastJob>(p, 0x1760);
    if (!sub_0935fa0(job))
        return;
    sub_0927f80(job);
    if (sub_09367e0(job, 0)) {
        auto point = sub_0936a50(job, 0, 0);
        auto normal = sub_0936ab0(job, 0, 0);
        auto end = sub_09366d0(job, 0);
        // Q14: swapped-pair add order of the dot product.
        float depth = 0.0f - _mm_cvtss_f32(UnkV_HSum3P(_mm_mul_ps(_mm_sub_ps(end.m, point.m), normal.m)));
        auto pos = sub_07f9220(&at<Unk_NdPlayerCollision>(p, 0x1e30),
                               Unk_Vec4(_mm_mul_ps(normal.m, _mm_set1_ps(depth))), true, false);
        p->sub_07cde20(pos);
    }
    sub_0935fc0(job);
}

// @func 0x04aea40
void sub_04aea40(Character* p, const Unk_Vec4* from, const Unk_Vec4* delta, const float* radius)
{
    auto* job = &at<Unk_CastJob>(p, 0x1ae0);
    sub_0937230(job);
    sub_0936fc0(job, 1, 1, 0x800, 0, NULL, 0);
    Unk_Vec4 to = _mm_add_ps(from->m, delta->m);
    sub_0937240(job, 0, from, &to);
    sub_09372b0(job, 0, *radius);
    Unk_ProcessHandle ignore;
    ignore.m_pRec = NULL;
    ignore.m_id = 0;
    sub_09373f0(job, 0, 0xc2, 0, &ignore);
    sub_09370e0(job, "", 0, "", 0);
}

// @func 0x04ad590
Unk_Vec4 sub_04ad590(NdGameObject* object, const Unk_Vec4* point)
{
    float x, y;
    if (sub_0aad640(sub_0aa82a0(0), &x, &y, point) &&
        x >= 0 && x <= float(at<I32>(&g_179f820, 8)) &&
        y >= 0 && y <= float(at<I32>(&g_179f820, 12)))
        return slot<Locator>(object, 0x258, 0x3664cf97u).m_pos;
    void* system = sub_07e3df0(object);
    return GetLocator(system, FindAttachPoint(object, 0x4f62cd9d)).m_pos;
}

// Each of these distinct entry points is exactly one instruction (C3).
// Their unused original parameters cannot be determined from the bodies.
// @func 0x04ae760
void sub_04ae760() {}

// @func 0x04b1c40
void sub_04b1c40() {}

// @func 0x04b1c50
void sub_04b1c50() {}

// @func 0x04b1c60
void sub_04b1c60() {}

// @func 0x04b1c70
void sub_04b1c70() {}

// @func 0x04b3480
void sub_04b3480() {}

// @func 0x04b3850
void sub_04b3850() {}

// @func 0x04b3860
void sub_04b3860() {}

// @func 0x049e4e0
U32 sub_049e4e0(Character* p, U64 a1, U64 a2)
{
    // 0x49e4ed forwards both incoming arguments to the base implementation.
    U32 result = sub_0468ee0(p, a1, a2);
    auto* draw = static_cast<IDrawControl*>(sub_07e0050(p));
    if (draw && !at<U32>(&g_156aad0, 0x18) && !Unk_NetIsNetGame() && sub_049e590(p) &&
        sub_07a0260(at<const Unk_LevelMgr*>(&g_1524a70, 0x48), 0x402472ac)) {
        sub_0acda50(draw, sub_09cb420(0x402472ac));
        sub_0ad0930(draw, 0x8200);
        sub_0ad0930(draw, 0x800);
    }
    return result;
}

// @func 0x049e5b0
I32 SetupCollision(Character* p)
{
    auto* config = LookupPointer(Unk_NetIsNetGame() ? 0xcc7f36e6 : 0x8e44e12c);
    RECON_ASSERT(config, "pCharacterCollision != 0", kPlayerFile, "SetupCollision", 0x3a8);
    Unk_CompositeBodyDesc desc = {};
    desc.field_50 = 1.0f;
    desc.field_54 = -1.0f;
    desc.field_5b = 1;
    desc.field_60 = _mm_setzero_ps();
    desc.field_70 = 1;
    desc.m_pOwner = p;
    desc.m_count = at<U32>(config, 0);
    desc.field_10 = 2;
    desc.m_pPhysFxSet = slot<void*>(p, 0x3a8);
    desc.m_pSrcB = const_cast<void*>(config);
    FindClothPrototypes(p, &desc);
    if (desc.m_numCloths) {
        void* cloth = LookupPointerOrDefault(0xb742b1a7, NULL);
        for (U32 i = 0; i != desc.m_numCloths; ++i)
            desc.m_pClothInst[i] = cloth;
    }
    p->vf_380(reinterpret_cast<U64>(&desc));
    auto* body = at<Unk_CompositeBodyData*>(p, 0x210);
    if (body) {
        sub_091dc40(body, 0xcde4b742);
        sub_091dd60(body, 5);
        sub_091e040(body, 13);
        sub_091e0f0(body, true);
        sub_091c500(body, 2);
        U32 count = at<U32>(body, 0x2c);
        if (count) {
            void** parts = at<void**>(body, 0x78);
            at<U8>(parts[0], 0xac) = 1;
            if (count >= 2) {
                at<U8>(parts[1], 0xab) = 1;
                at<float>(parts[1], 0x8c) = 0.15f;
            }
        }
    }
    return 0;
}

// @func 0x049ec70
Unk_Vec4 GetCameraLookAtPoint(Character* p)
{
    if (!sub_0a7dd80(p))
        return GetDefaultCameraLookAtPoint(p);
    auto value = query(handleOf(p), 0x9e2c1d8f);
    Unk_Vec4 result = value.m_type == 10
        ? Unk_Vec4(_mm_loadu_ps(reinterpret_cast<const float*>(value.m_value)))
        : GetDefaultCameraLookAtPoint(p);
    __m128 v = _mm_permute_ps(result.m, 0xa4);
    __m128 mask = _mm_castsi128_ps(_mm_set1_epi32(0x7f800000));
    RECON_ASSERT(!_mm_movemask_ps(_mm_cmpeq_ps(_mm_and_ps(v, mask), mask)),
                 "IsFinite(res)", kPlayerFile, "GetCameraLookAtPoint", 0x4a3);
    return result;
}

// @func 0x04a0ac0
Unk_Vec4 sub_04a0ac0(Character* p)
{
    bool second = at<U8>(p, 0x1330) != 0;
    if (second || at<U8>(p, 0x12b0)) {
        const auto* parent = p->m_boundFrame.GetParentSpace();
        __m128 pos = at<Unk_Vec4>(p, second ? 0x1320 : 0x12a0).m;
        return UnkQ_InvRotate(parent->m_rot.m, _mm_sub_ps(pos, parent->m_pos.m));
    }
    __m128 q = at<Unk_Vec4>(p, 0x120).m;
    __m128 dir = forwardOf(q);
    return _mm_add_ps(_mm_mul_ps(dir, _mm_set1_ps(10000.0f)), at<Unk_Vec4>(p, 0x110).m);
}

// @func 0x04a4a50
bool sub_04a4a50(Character* p)
{
    if (!sub_046ca80(p))
        return false;
    if (at<void*>(p, 0xf88)) {
        auto* dict = &at<FactDictionary>(p, 0xf80);
        bool flag = sub_049e590(p);
        if (at<U8>(g_156a488, 0x331e)) {
            auto* fact = sub_077c4c0(g_1643645, 0xc0d3b6f8, dict);
            if (fact && sub_0becf20(Unk_AsBoxed(fact), false))
                flag = true;
        }
        Unk_BoxedValue value = {U64(flag), 0, 1};
        FactEntry entry(0xd7ee9f67, value);
        sub_0007480(dict, &entry);
    }
    return true;
}

// @func 0x04a6c00
void PreUpdateCameraAnimation(Character* p)
{
    auto* layer = sub_09fad80(sub_07dcc00(p));
    auto* instance = sub_09fbd50(layer);
    BoundFrame ref;
    U32 id = at<U32>(instance, 0x108);
    float phase = instance->sub_09e2e50();
    bool flag = (at<U8>(instance, 0x12c) & 1) != 0;
    sub_09ce530(layer, &ref);
    auto* action = slot<Process*>(at<void*>(p, 0x1170), 0x1a0);
    if (action) {
        if (void* info = sub_05d5290(action, p)) {
            if (auto* request = sub_09cd640(layer, slot<U32>(info, 0xc0))) {
                phase = request->m_params.m_a0;
                id = at<U32>(info, 0x100);
                ref = request->m_params.m_apRef;
                flag = at<U32>(sub_09f9630(sub_07dcc00(p)), 0xf8) != 0;
            }
        }
    }
    bool changed = sub_006a8a0(at<void*>(p, 0x1868), id, ref, flag, phase);
    RECON_ASSERT(!action || !changed, "false", kPlayerFile, "PreUpdateCameraAnimation", 0xf3e);
}

// @func 0x04a5430
bool sub_04a5430(Character* p, const Unk_Vec4& sphere)
{
    I32 index = at<I32>(p, 0x27d4);
    auto* camera = sub_0aa82a0(index);
    Unk_Vec4 from = at<Unk_Vec4>(camera, 0x230);
    __m128 range = _mm_set1_ps(at<float>(camera, 0x24c));
    Unk_Vec4 to = _mm_add_ps(from.m, _mm_mul_ps(range, at<Unk_Vec4>(camera, 0x220).m));
    if (!sub_04a5350(index))
        return false;
    if (sub_0c74440(sphere, from, to))
        return true;
    __m128 delta = _mm_sub_ps(from.m, sub_074a020(index).m_pos.m);
    __m128 direction = UnkV_NormalizeOr(delta, UnkV_Dot3(delta, delta), _mm_setr_ps(0, 0, 1, 0));
    __m128 forward = forwardOf(sub_074a020(index).m_rot.m);
    return _mm_cvtss_f32(UnkV_Dot3(forward, direction)) > cosf(0.52359879f);
}

// @func 0x04a7960
void sub_04a7960(Character* p, const Unk_Vec4& pos)
{
    NdGameObject* objects[128];
    Unk_Vec4 sphere = _mm_blend_ps(pos.m, _mm_set1_ps(15), 8);
    I32 count = sub_07d9200(&sphere, objects, 128);
    if (U32(count) >= 128) {
        sub_0c84610(2);
        sub_0c84640("! Warning: Found the maximum number of game objects when updating interactables (%d) some items may not respond !\n", count);
    }
    sub_04a7590(p, objects, count);
    for (I32 i = 0; i < count; ++i) {
        if (void* object = slot<void*>(objects[i], 0x1e8))
            slot<void>(object, 0x20, objects[i]);
    }
    sub_04a7b00(p, objects, count);
}

// @func 0x04a9450
void sub_04a9450(Character* p)
{
    auto& active = at<U8>(p, 0x1894);
    if (!active)
        return;
    auto notify = [&active](U32 message) {
        active = 0;
        Unk_BoxedValue args[4] = {};
        sub_0777390(&g_1642b90, message, &args[0], &args[1], &args[2], &args[3]);
    };
    float dt = GetProcessDeltaTime();
    auto& remaining = at<float>(p, 0x1890);
    remaining -= dt;
    if (remaining <= 0)
        notify(0x9ebe1a10);
    auto pos = sub_01a5a10(p, false);
    __m128 delta = _mm_sub_ps(at<Unk_Vec4>(p, 0x1880).m, pos.m);
    float threshold = at<float>(p, 0x1870);
    if (_mm_cvtss_f32(UnkV_Dot3(delta, delta)) > threshold * threshold)
        notify(0x02246218);
}

// @func 0x04a98c0
void sub_04a98c0(NdGameObject* p)
{
    auto sphere = sub_07dcbe0(p);
    UnkR_Store(g_1568880, sphere.m);
    UnkR_Store(g_15688a0, _mm_setzero_ps());
    if (sub_0b25780()) {
        auto result = GetProbeQueryResult(0);
        __m128 dir = _mm_sub_ps(_mm_setzero_ps(), UnkR_Load(result.m_10));
        __m128 clamp = _mm_min_ps(_mm_max_ps(dir, _mm_set1_ps(-0.5f)), _mm_set1_ps(0.5f));
        __m128 squares = _mm_mul_ps(clamp, clamp);
        float sum = _mm_cvtss_f32(_mm_add_ps(UnkV_Splat2(squares), squares));
        float y = -__builtin_sqrtf(sum > 1.0f ? 0.0f : 1.0f - sum);
        dir = _mm_blend_ps(_mm_blend_ps(dir, clamp, 5), _mm_set1_ps(y), 2);
        __m128 smoothed = _mm_add_ps(_mm_mul_ps(UnkR_Load(g_1568890), _mm_set1_ps(0.95f)),
                                     _mm_mul_ps(dir, _mm_set1_ps(0.05f)));
        UnkR_Store(g_1568890, smoothed);
        __m128 unit = UnkV_NormalizeOr(smoothed, UnkV_Dot3(smoothed, smoothed), _mm_setr_ps(0, -1, 0, 0));
        __m128 shift = _mm_mul_ps(UnkV_Splat3(sphere.m), _mm_add_ps(unit, unit));
        UnkR_Store(g_1568880, _mm_sub_ps(UnkR_Load(g_1568880), shift));
        __m128 sumLight = _mm_add_ps(UnkR_Load(result.m_00), UnkR_Load(result.m_20));
        UnkR_Store(g_15688a0, _mm_mul_ps(sumLight, _mm_set1_ps(5.0f)));
    }
    sub_0b25620();
    Unk_Vec4f queryPosition;
    UnkR_Store(queryPosition, sphere.m);
    AddProbeQuery(&queryPosition);
}

// @func 0x04ab280
bool sub_04ab280(const void* type)
{
    auto& dependencies = at<const void*>(type, 0x20);
    for (U32 i = 0; i < at<U32>(dependencies, 0); ++i) {
        U32 dependency = at<const U32*>(dependencies, 8)[i];
        for (I32 variant = 0; variant < 2; ++variant) {
            auto& index = at<I32>(&g_156aad0, variant ? 0x14 : 0x0c);
            if (index < 0 || sub_0810ac0().m_value == g_1647ac4.m_value)
                continue;
            const void* settings = LookupPointer(variant ? 0xecf46f98 : 0x9cb6ad64);
            for (size_t offset = 0x30; offset <= 0x40; offset += 0x10) {
                const void* list = at<const void*>(settings, offset);
                for (I32 j = 0; j < at<I32>(list, 0); ++j) {
                    if (at<const U32*>(list, 8)[j] != dependency)
                        continue;
                    const void* options = at<const void*>(settings, offset + 8);
                    if (index >= at<I32>(options, 0))
                        return false;
                    U32 id = at<U32>(at<const void*>(options, 8), 0x10 * index + 8);
                    return sub_07a0260(at<const Unk_LevelMgr*>(&g_1524a70, 0x48), id);
                }
            }
        }
    }
    return true;
}

// @func 0x049e8a0
void sub_049e8a0(Character* p)
{
    if (g_15f5110[0x69]) {
        float percent = slot<float>(at<void*>(p, 0x3e8), 0x108) * 100.0f;
        I32 health = slot<I32>(at<void*>(p, 0x3e8), 0xb0);
        sub_0c84610(2);
        sub_0c84640("Health %d (%.2f percent)\n", health, double(percent));
    }
    if (g_15e19cb) {
        sub_0c84610(2);
        sub_0c84640("In state %s\n", sub_0a7f210(p));
    }
    if (g_15f5110[0x20c]) {
        // String pointer table 0x14ba220.
        static const char* const names[] = {
            "None", "Cover", "PeekFromCover", "BlindFireFromCover", "Roll", "Run",
            "AimMove", "Standing", "Melee", "Swarmed", "OnTurret", "Edge", "<unknown>",
            "InAir", "Swim", "Evade", "Sprint", "HitReaction", "<unknown>", "Block",
            "Rail", "Heal", "Down"
        };
        sub_0c84610(2);
        U32 index = at<U32>(p, 0x5a0);
        sub_0c84640("Vulnerability %s\n", index <= 22 ? names[index] : "<unknown>");
    }
    if (g_15e19cc) {
        auto* mode = &at<Unk_PlayerMoveMode>(p, 0x2528);
        sub_0472b50(mode);
        sub_0472ec0(mode);
        sub_0472860(mode);
        sub_0c84610(2);
        sub_0c84640("MOVE MODE: %s (Walk: %s, Run: %s)\n", "", "", "");
    }
    if (g_15e19cd)
        at<Unk_AnimOverlays*>(sub_07dcc00(p), 0x48)->sub_09eec20();
    if (g_15f8988[0x23]) {
        slot<void*>(at<void*>(p, 0x1170), 0x1b8);
        sub_05c1ee0();
    }
}

// @func 0x04a08f0
Locator sub_04a08f0(Character* p)
{
    __m128 rot = p->m_boundFrame.GetLocatorWs().m_rot.m;
    rot = _mm_blend_ps(_mm_setzero_ps(), rot, 0xa);
    rot = UnkV_NormalizeOr(rot, UnkV_Dot4(rot, rot), _mm_setr_ps(0, 0, 0, 1));
    Unk_Vec4 position;
    if (slot<bool>(p, 0xb48)) {
        position = GetIdealAlignFromHeels(p);
    } else if (slot<bool>(p, 0xb70) || slot<bool>(p, 0xb78)) {
        position = sub_049fbb0(p);
    } else if (slot<bool>(p, 0xb50)) {
        auto ref = slot<Unk_Vec4>(at<void*>(p, 0x1138), 0x138);
        position = at<Unk_Vec4>(p, 0x1c80);
        float y = _mm_cvtss_f32(UnkV_Splat1(ref.m));
        if (_mm_cvtss_f32(UnkV_Splat1(position.m)) - y < -1.3f)
            position = _mm_blend_ps(position.m, _mm_set1_ps(y - 1.3f), 2);
    } else if (((at<U8>(p, 0x1400) & 0x80) && at<void*>(p, 0x1138)) ||
               (slot<bool>(p, 0x968) && at<void*>(p, 0x1138))) {
        position = sub_049fbb0(p);
    } else {
        position = at<Unk_Vec4>(p, 0x1c80);
    }
    return Locator(position.m, rot);
}

// @func 0x04aadd0
Character* sub_04aadd0(const Unk_Vec4& point)
{
    float best = 3.4028235e38f;
    Character* nearest = NULL;
    for (I32 i = 0; i != 2; ++i) {
        Character* p = GetPlayer(i);
        if (!p)
            continue;
        __m128 delta = _mm_sub_ps(p->m_boundFrame.GetLocatorWs().m_pos.m, point.m);
        // Q14: swapped-pair add order of the dot product.
        float distance = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3P(delta, delta)));
        if (distance < best) {
            nearest = p;
            best = distance;
        }
    }
    return nearest;
}

// @func 0x04ad2c0
void sub_04ad2c0(Character* p)
{
    auto& stamp = at<U32>(p, 0x19a4);
    if (!stamp)
        stamp = frame(p);
    U32 anim = sub_09cd890(sub_09fad80(sub_07dcc00(p)));
    const U32 states[] = {
        0xe1939f43, 0x5ec9a3e7, 0xfa711f68, 0x6a3a8c4c,
        0x25d76468, 0x12d842c0, 0xa81ac044, 0x77adc34f
    };
    bool active = false;
    for (U32 state : states)
        active |= sub_0a7f180(p, state);
    if (!active || anim == 0x8b75ebb2 || anim == 0xfca72ff9 ||
        anim == 0x5b51a191 || anim == 0x5ee5c94c)
        stamp = frame(p);
    if (!(at<Unk_NdPlayerCollision>(p, 0x1e30).sub_07fb470() > 0.1f)) {
        stamp = frame(p);
    } else if (I32(frame(p) - stamp) >= 60) {
        query(handleOf(p), 0xc8887624);
        slot<void>(at<void*>(p, 0x10e8), 0x50, true);
    }
}

// @func 0x04ae3b0
bool sub_04ae3b0(Character* p, const Unk_FeatureEdgeRef* edge)
{
    auto normal = edge->GetWallNormal(_mm_setr_ps(0, 1, 0, 0));
    __m128 forward = forwardOf(p->m_boundFrame.GetLocatorWs().m_rot.m);
    auto input = sub_07be3d0(&at<Unk_PlayerJoypad>(p, 0x1cb0), 0);
    if (_mm_cvtss_f32(UnkV_Dot3(input.m, forward)) < 0)
        return true;
    float dot = _mm_cvtss_f32(UnkV_Dot3(input.m, normal.m));
    return cosf(at<float>(&g_15e19d0, 0) * 0.5f * 0.017453292f) > dot;
}

// @func 0x04ae530
bool sub_04ae530(Character* p, NdGameObject* target)
{
    if (I32(frame(p) - at<U32>(p, 0x5b0)) > 599)
        return false;
    // Q14: every dot product here uses the swapped-pair add order.
    auto horizontal = [](__m128 v) {
        v = _mm_blend_ps(v, _mm_setzero_ps(), 2);
        return UnkV_NormalizeOr(v, UnkV_Dot3P(v, v), _mm_set_ss(1.0f));
    };
    __m128 axis = horizontal(_mm_sub_ps(at<Unk_Vec4>(p, 0x5d0).m, at<Unk_Vec4>(p, 0x5c0).m));
    // INFERRED: a position helper; its inlined temporaries share one frame slot.
    auto positionWs = [](BoundFrame& bf) { return bf.GetLocatorWs().m_pos; };
    auto pos = positionWs(target->m_boundFrame);
    __m128 delta = _mm_sub_ps(pos.m, positionWs(p->m_boundFrame).m);
    float d = _mm_cvtss_f32(UnkV_Dot3P(horizontal(delta), axis));
    d = d > -1 ? d : -1;
    float angle = acosf(d < 1 ? d : 1);
    if (__builtin_fabsf(angle * 57.29578f) > 30 &&
        _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3P(delta, delta))) > 5)
        return true;
    return false;
}

// @func 0x04aeb10
void sub_04aeb10(Character* p)
{
    auto* job = &at<Unk_CastJob>(p, 0x1ae0);
    if (!sub_0937210(job))
        return;
    sub_0927f80(job);
    for (U32 i = 0; i < at<U32>(p, 0x1b30); ++i) {
        auto start = sub_09376d0(job, i);
        auto end = sub_09376f0(job, i);
        Unk_Vec4 delta = _mm_sub_ps(end.m, start.m);
        if (!i && g_15761d0[0x7b])
            sub_0937710(job, 0);
        if (!sub_09377f0(job, i))
            continue;
        auto hit = sub_0937b40(job, i, 0);
        auto* object = Unk_ProcessFromHandle(static_cast<Unk_ProcessHandleRec*>(hit.m_rec), hit.m_pid);
        if (object) {
            if (isType(object->field_38, g_156feb0))
                slot<void>(object, 0xc88, p, &start, &delta, false);
        } else if (!i && g_15761d0[0x7b]) {
            sub_0937a60(job, 0, 0);
        }
    }
    sub_0937230(job);
}

// @func 0x04b0890
void sub_04b0890()
{
    for (I32 i = 0; i != 2; ++i)
        if (playerAt(i))
            sub_04b0580(GetPlayer(i));
}

// Component teardown. The exact order matters as deleting destructors may
// access other entries, so clear each field only after its callback returns.
// @func 0x049dd20
void sub_049dd20(Character* p)
{
    const U16 offsets[] = {
        0x1078, 0x1088, 0x10a8, 0x10a0, 0x1080, 0x10c8, 0x10b0, 0x10b8,
        0x10c0, 0x1170, 0x10d8, 0x10e8, 0x1100, 0x1138, 0x1140, 0x1148,
        0x1158, 0x10e0, 0x10f0, 0x10f8, 0x1150, 0x1160, 0x1168, 0x1180,
        0x1090, 0x1108, 0x1098, 0x1188, 0x1190, 0x11c0
    };
    for (U16 offset : offsets) {
        auto& object = at<void*>(p, offset);
        if (object) {
            slot<void>(object, 8);
            object = NULL;
        }
    }
}

U32 g_15e1958, g_15e195c, g_15e1960, g_15e1964, g_15e1968, g_15e196c;
U8 g_15e19c4, g_15e19c5, g_15e19c6, g_15e19cb, g_15e19cc, g_15e19cd;
U32 g_15e19d0;
U8 g_15e19d6;
Unk_TypeRecord g_15e1a98, g_15e1b28, g_15e1bb8;

// @func 0x04a1af0
void sub_04a1af0()
{
    auto flag = [](size_t offset, U8 value = 0) {
        sub_0bcb980(g_15f5110 + offset, &value);
    };
    auto scalar = [](size_t offset, float value) {
        sub_0bcbaa0(&at<float>(g_15f5110, offset), &value);
    };
    auto integer = [](size_t offset, I32 value) {
        sub_0bcba40(&at<I32>(g_15f5110, offset), &value);
    };
    auto clear = [](U8* base, size_t offset) {
        const U32 zero = 0;
        sub_0bcbce0(&at<U32>(base, offset), &zero);
    };
    const U8 zero = 0;
    flag(0x39);
    sub_0bcb980(&g_15f7860, &zero);
    flag(0xdd);
    sub_0bcb980(&g_15e19c4, &zero);
    flag(0x6c);
    flag(0x11c);
    flag(0x11a);
    flag(0x11e);
    flag(0x99);
    flag(0x11d);
    flag(0x11b);
    flag(0x118);
    flag(0x4d);
    flag(0x4d); // registered twice in the image
    flag(0x128);
    flag(0x177);
    flag(0x120);
    flag(0x61, 1);
    scalar(0x124, 0.1f);
    flag(0xc8);
    scalar(0xcc, 0);
    scalar(0x144, Unk_NetIsNetGame() ? 100000.0f : 5.6f);
    flag(0x11f);
    flag(0x115);
    flag(0x117);
    flag(0x119);
    flag(0x129);
    flag(2);
    flag(3);
    flag(0xd0);
    integer(0xd4, 2);
    flag(0xc0);
    integer(0x110, 0);
    flag(0x114, 1);
    clear(g_15f5110, 0x14c);
    flag(0x179);
    flag(0x17a);
    flag(0x4f);
    clear(g_15f5110, 0x184);
    scalar(0x12c, 1.0f);
    flag(0x116);
    flag(0x173);
    clear(g_15f5110, 0x148);
    flag(0x171);
    flag(0x135);
    scalar(0x40, 0.15f);
    flag(0xb8);
    flag(0xb9);
    flag(0x176);
    flag(0xb6);
    flag(0xb7);
    flag(0x45, 1);
    flag(0x3d);
    clear(g_15f5110, 0x188);
    flag(0x17b);
    flag(0x136);
    flag(0x178);
    flag(0xd8);
    flag(0x16e);
    flag(0x13d);
    flag(0x16f);
    flag(0xb5, 1);
    scalar(0x104, 30);
    flag(0x18f);
    flag(0x190);
    flag(0x191);
    scalar(0x130, 1);
    flag(0x1fa);
    clear(g_15f5110, 0x1fc);
    flag(0x211);
    clear(g_15f5110, 0x228);
    flag(0x2e0);
    flag(0x2e1);
    flag(0x22c);
    flag(0x2e2);
    flag(0x2f5);
    clear(g_15f5110, 0x328);
    clear(g_15f8988, 0x48);
    clear(g_15f8988, 0x4c);
    clear(g_15f8988, 0x50);
    clear(g_15f8988, 0x54);
    clear(g_15f5110, 0x2e4);
    scalar(0x2e8, 0);
    flag(0x2ec);
    flag(0x2f1);
    scalar(0x2f8, -1);
    flag(0x2fe);
    flag(0x332);
    flag(0x333, 1);
    flag(0x334);
    flag(0x2f3);
}

// @func 0x04b38c0
void sub_04b38c0()
{
    auto registerType = [](Unk_TypeRecord* record, const char* name, const char* base,
                           Unk_TypeCreateFn factory, I64 size) {
        U32 id = StringToStringId(name, true);
        U32 parent = StringToStringId(base, true);
        sub_0beb8e0(record, const_cast<char*>(name), id, factory, size, parent);
        __cxa_atexit(reinterpret_cast<void (*)(void*)>(sub_0bebaa0), record, g_1520448);
    };
    g_15e1958 = 0;
    g_15e195c = 150;
    g_15e1960 = 300;
    g_15e1964 = 300;
    g_15e1968 = 0x78d9050b;
    for (auto& handle : g_15e19a0) {
        handle.m_pRec = nullptr;
        handle.m_id = 0;
    }
    sub_09ada40(&g_15e19d6, "player", sub_049c530, NULL, true);
    registerType(reinterpret_cast<Unk_TypeRecord*>(g_15e19e0), "Player", "PlayerBase",
                 sub_049c8e0, 0x27d000);
    sub_001b9a0(&g_15e1a70, "Player", "Active", sub_049c910, StringToStringId("Active", true), 6);
    g_15e196c = 0x578b1316;
    registerType(&g_15e1a98, "AnimPlayerInfo", "AnimActorInfo", sub_04a1a70, 0x240);
    registerType(&g_15e1b28, "AnimPlayerInstanceInfo", "AnimInstanceInfo", sub_04a1a90, 0xa0);
    registerType(&g_15e1bb8, "AnimPlayerTopInfo", "AnimTopInfo", sub_04a1ab0, 0x360);
}

// Player::~Player [N]. Keep the component notifications, released handles,
// job destruction and base teardown in the observed order.
// @func 0x04a1740
void sub_04a1740(Character* p)
{
    at<const uintptr_t*>(p, 0) = vt_14b95b0 + 2;
    sub_0547dd0(p, false);
    sub_0548240(p, false);
    sub_0736440();
    at<Unk_ListenMode>(g_178c858, 0).Disable(0);
    if (void* object = at<void*>(p, 0x1088))
        slot<void>(object, 0x20);
    if (!(at<U8>(p, 0x40) & 2)) {
        sub_07fe060(static_cast<Unk_07fde00*>(sub_07e29c0(p)), NULL);
        if (void* object = at<void*>(p, 0x10c8))
            slot<void>(object, 0x20);
        auto& handle = at<Unk_ProcessHandle>(g_15f5110, 8);
        if (auto* object = Unk_ProcessFromHandle(handle.m_pRec, handle.m_id))
            sub_0a7f5b0(object);
        auto kill = [](const Unk_ProcessHandle& h) {
            if (h.m_pRec && h.m_id && h.m_pRec->m_pProcess && h.m_pRec->m_pProcess->field_8c == h.m_id)
                sub_0a7f5c0(h.m_pRec, h.m_id);
        };
        kill(at<Unk_ProcessHandle>(g_15f3600, 0x40));
        kill(at<Unk_ProcessHandle>(g_15f5110, 0x18));
        kill(at<Unk_ProcessHandle>(g_15f3600, 0x120));
    }
    if (void* object = at<void*>(p, 0x1080))
        slot<void>(object, 0x20);
    auto remove = [p](size_t offset) {
        auto& blocker = at<Unk_NavBlocker*>(p, offset);
        if (blocker) {
            sub_0887c50_remove(reinterpret_cast<NavBlockerMgr*>(&g_167b450), p, blocker);
            blocker = NULL;
        }
    };
    remove(0x2778);
    remove(0x6d8);
    if (void* object = at<void*>(p, 0x2788))
        slot<void>(object, 0xf0);
    at<void*>(p, 0x2788) = NULL;
    if (void* object = at<void*>(p, 0x27c0)) {
        slot<void>(object, 0x18);
        at<void*>(p, 0x27c0) = NULL;
    }
    sub_0610df0(&at<Unk_GameHud>(g_15ff120, size_t(at<U32>(p, 0x27d4)) * 0x5f0));
    at<U8>(&g_15198f8, 0x5c) = 0;
    sub_049dd20(p);
    sub_0a4d280(at<I32>(p, 0x27d4), true);
    auto destroyJob = [p](size_t offset) { sub_0927c10(&at<Unk_CastJob>(p, offset)); };
    destroyJob(0x2c70);
    sub_0c7ea10_destroy(&at<U8>(p, 0x29d0));
    destroyJob(0x27e0);
    destroyJob(0x26a0);
    sub_0472e10_destroy(&at<Unk_PlayerMoveMode>(p, 0x2528));
    at<Unk_NdPlayerCollision>(p, 0x1e30).Unk_NdPlayerCollision::~Unk_NdPlayerCollision();
    destroyJob(0x1ae0);
    at<const uintptr_t*>(p, 0x19b0) = vt_14c43b0 + 2;
    destroyJob(0x19d0);
    destroyJob(0x1760);
    destroyJob(0x1650);
    destroyJob(0x1570);
    destroyJob(0x1490);
    sub_0468de0(p);
}

namespace {
inline U32 channel(float value)
{
    value = value > 0 ? value : 0;
    value = value < 1 ? value : 1;
    return U32(value * 255);
}

inline void drawMeter(Unk_WindowContext* win, U32 color, float top, float bottom,
                      float insideTop, float insideBottom, float right)
{
    const float left = 45.000179f, end = 545.00256f;
    sub_0ac4e40(win, color, left, top, end, top);
    sub_0ac4e40(win, color, left, bottom, end, bottom);
    sub_0ac4e40(win, color, left, top, left, bottom);
    sub_0ac4e40(win, color, end, top, end, bottom);
    sub_0ac50e0(win, color, 45.001381f, insideTop, right, insideBottom);
}
}

// @func 0x04b00b0
void sub_04b00b0(Character* p, Unk_WindowContext* win)
{
    if (!g_15f5110[0x68])
        return;
    float fraction = slot<float>(at<void*>(p, 0x3e8), 0x108);
    fraction = 1 < fraction ? 1 : fraction;
    fraction = 0 > fraction ? 0 : fraction;
    float end = fraction * 500 + 45.001381f;
    float red = 1 - fraction;
    float scale = red > fraction ? red : fraction;
    sub_0ba9d50(win);
    U32 color = 0xff000000 | channel(red / scale) | (channel(fraction / scale) << 8);
    drawMeter(win, color, 25, 50.003998f, 25.002001f, 50.001999f, end);
    if (slot<bool>(at<void*>(p, 0x1198), 0x58)) {
        float secondary = slot<float>(at<void*>(p, 0x1198), 0x60);
        drawMeter(win, 0xff00ffff, 55, 80.003998f, 55.001999f, 80.001999f,
                  secondary * 500 + 45.001381f);
    }
}

// @func 0x04b0370
void sub_04b0370(Character* p, Unk_WindowContext* win, const float* color, float offset)
{
    if (g_15f5110[0x255])
        return;
    sub_0ba9d50(win);
    I32 base = at<I32>(&g_179f820, 12) - 50;
    U32 width = at<U32>(&g_179f820, 8);
    float fraction = slot<float>(at<void*>(p, 0x3e8), 0x190);
    if (fraction < 1) {
        float x = (float(width) - 100) * 0.5f;
        float y = float(base) + offset;
        sub_0ac55d0(win, 0xffffffff, x, y, x + 100, y + 15);
        float fill = fraction * 100;
        U32 packed = channel(color[0]) | (channel(color[1]) << 8) |
                     (channel(color[2]) << 16) | (channel(color[3]) << 24);
        sub_0ac50e0(win, packed, x + 1, y + 1, x + (fill < 1 ? 1 : fill), y + 15);
    }
}

// @func 0x04b3580
void sub_04b3580(void* self, U32 id, float value)
{
    float delta = value - at<float>(self, 8);
    I32 previous = at<I32>(self, 12);
    I32 direction = __builtin_fabsf(delta) < 0.0001f ? 0 : delta < 0 ? -1 : 1;
    FactEntry entries[16];
    FactDictionary facts = {entries, 16, 0};
    Unk_BoxedValue key = {id, 0, 3};
    FactEntry first(0xb01c028e, key);
    sub_0007480(&facts, &first);
    Unk_BoxedValue amount = {0, 0, 6};
    at<float>(&amount, 0) = value;
    FactEntry second(0x22dfce54, amount);
    sub_0007480(&facts, &second);
    if (direction == 0 && previous == -1)
        sub_0016fc0(g_1565d90, 0x9591c0e1, &facts, &g_16207d0, NULL);
    if (direction == 1 && previous != 1)
        sub_0016fc0(g_1565d90, 0xdac31532, &facts, &g_16207d0, NULL);
    at<float>(self, 8) = value;
    at<I32>(self, 12) = direction;
}

// @func 0x049ea30
void sub_049ea30(Character* p)
{
    auto rot = p->m_boundFrame.GetLocatorWs().m_rot;
    RECON_ASSERT(sub_0c6e5d0(rot), "IsNormal(GetRotation())", kPlayerFile, "UpdatePostAnim", 0x446);
    if (at<I32>(p, 0x1d0) != -1)
        sub_07e4700(&at<Unk_GoParamRequest>(p, 0x1a0), p);
    auto* layer = sub_09fa100(sub_07dcc00(p), 0x7339d08c);
    Locator reference = p->m_boundFrame.GetLocatorWs();
    Locator delta;
    U64 scratch;
    sub_04cfeb0(&scratch, p, layer, reference, &delta, p->vf_1a0());
    __m128 r = delta.m_rot.m;
    r = _mm_mul_ps(r, UnkV_RsqrtNR(UnkV_Dot4(r, r)));

    // Expand the world quaternion into basis vectors. Keep the two
    // subtractions separate to match the diagonal terms in the image.
    __m128 q = p->m_boundFrame.GetLocatorWs().m_rot.m;
    __m128 twice = _mm_add_ps(q, q);
    __m128 yzx = _mm_permute_ps(q, 9);
    __m128 zxy = _mm_permute_ps(q, 0x12);
    __m128 squares = _mm_mul_ps(q, twice);
    __m128 diagonal = _mm_sub_ps(_mm_sub_ps(_mm_set1_ps(1), _mm_permute_ps(squares, 9)),
                                 _mm_permute_ps(squares, 0x12));
    __m128 a = _mm_add_ps(_mm_mul_ps(zxy, twice), _mm_mul_ps(yzx, UnkV_Splat3(twice)));
    __m128 b = _mm_sub_ps(_mm_mul_ps(yzx, twice), _mm_mul_ps(zxy, UnkV_Splat3(twice)));
    __m128 zero = _mm_setzero_ps();
    __m128 x = _mm_blend_ps(_mm_blend_ps(a, diagonal, 1), b, 4);
    __m128 y = _mm_blend_ps(_mm_blend_ps(diagonal, b, 1), a, 4);
    __m128 z = _mm_blend_ps(_mm_blend_ps(b, a, 1), diagonal, 4);
    __m128 v = delta.m_pos.m;
    __m128 xy = _mm_add_ps(_mm_mul_ps(UnkV_Splat0(v), _mm_blend_ps(x, zero, 8)),
                           _mm_mul_ps(UnkV_Splat1(v), _mm_blend_ps(y, zero, 8)));
    at<Unk_Vec4>(p, 0x1ea0) = _mm_add_ps(_mm_mul_ps(UnkV_Splat2(v), _mm_blend_ps(z, zero, 8)), xy);
    at<Unk_Vec4>(p, 0x1eb0) = r;
    UpdateCameraStateShakes(p);
    sub_0548510(p);
}

// @func 0x04a41e0
void sub_04a41e0(Character* p, float dt)
{
    auto* info = sub_09f9630(sub_07dcc00(p));
    if (!info)
        return;
    Locator loc = p->m_boundFrame.GetLocatorWs();
    void* attachments = sub_07e05f0(p);
    Unk_AttachIndex point(0xff);
    sub_0a053b0(attachments, &point, 0x63470530);
    auto first = GetLocator(attachments, point).m_pos;
    sub_0a053b0(attachments, &point, 0x56b68bd7);
    auto second = GetLocator(attachments, point).m_pos;
    Unk_Vec4 a = UnkQ_InvRotate(loc.m_rot.m, _mm_sub_ps(second.m, loc.m_pos.m));
    Unk_Vec4 b = UnkQ_InvRotate(loc.m_rot.m, _mm_sub_ps(first.m, loc.m_pos.m));
    __m128 rotation = p->m_boundFrame.GetLocatorWs().m_rot.m;
    Unk_Vec4 c = UnkQ_InvRotate(rotation, slot<Unk_Vec4>(p, 0x890).m);
    sub_09e7760(&at<Unk_9e7760_State>(p, 0x2b10), &a, &b, &c, &at<Unk_9e7760_Out>(info, 0x20), dt);
}

// @func 0x04a95c0
void sub_04a95c0(Character* p)
{
    Unk_AttachIndex point(0xff);
    sub_0a053b0(sub_07e05f0(p), &point, 0xc6c787fb);
    auto first = GetLocator(sub_07e05f0(p), point).m_pos;
    sub_0a053b0(sub_07e05f0(p), &point, 0xf336091c);
    auto second = GetLocator(sub_07e05f0(p), point).m_pos;
    auto& frame = p->m_boundFrame;
    __m128 a = _mm_sub_ps(first.m, frame.GetLocatorWs().m_pos.m);
    __m128 b = _mm_sub_ps(second.m, frame.GetLocatorWs().m_pos.m);
    __m128 forward = forwardOf(frame.GetLocatorWs().m_rot.m);
    forward = _mm_blend_ps(forward, _mm_setzero_ps(), 2);
    forward = UnkV_NormalizeOr(forward, UnkV_Dot3(forward, forward), _mm_setr_ps(0, 0, 1, 0));
    bool useSecond = _mm_cvtss_f32(UnkV_Dot3(forward, a)) < _mm_cvtss_f32(UnkV_Dot3(forward, b));
    Unk_Vec4 to = _mm_add_ps(_mm_mul_ps(forward, _mm_set1_ps(0.5f)), useSecond ? second.m : first.m);
    Unk_Vec4 from = _mm_add_ps(frame.GetLocatorWs().m_pos.m, _mm_setr_ps(0, 1, 0, 1));
    auto* job = &at<Unk_CastJob>(p, 0x1760);
    if (sub_0935fa0(job))
        sub_0935fc0(job);
    sub_0935c70(job, 1, 1, 0, 7, NULL, 0);
    Unk_ProcessHandle ignore = {};
    sub_0936160(job, 0x10009a, 0, &ignore);
    sub_0935fd0(job, 0, &from, &to);
    sub_0935e50(job, "", 0, "", 1);
}

// @func 0x04ae770
void sub_04ae770(Character* p, const Unk_FeatureEdgeRef* edge)
{
    if (!sub_04ae3b0(p, edge))
        return;
    __m128 velocity = at<Unk_Vec4>(p, 0x1e90).m;
    __m128 normal = edge->GetWallNormal(_mm_setr_ps(0, 1, 0, 0)).m;
    __m128 speed = UnkV_Dot3(velocity, normal);
    if (_mm_cvtss_f32(speed) > 0) {
        Unk_Vec4 slide = _mm_sub_ps(velocity, _mm_mul_ps(normal, speed));
        SetVelocity(&at<Unk_NdPlayerCollision>(p, 0x1e30), slide);
    }
    auto vertex = edge->GetVert0();
    __m128 delta = _mm_sub_ps(vertex.m, p->m_boundFrame.GetLocatorWs().m_pos.m);
    __m128 distance = UnkV_Dot3(delta, normal);
    float threshold = at<float>(LookupPointer(0x39c6d27d), 0);
    if (_mm_cvtss_f32(distance) >= 0 && _mm_cvtss_f32(distance) < threshold) {
        __m128 depth = _mm_sub_ps(_mm_set1_ps(threshold), distance);
        __m128 direction = _mm_sub_ps(_mm_setzero_ps(), normal);
        __m128 shift = _mm_mul_ps(_mm_mul_ps(depth, direction), _mm_set1_ps(0.1f));
        p->sub_07cde20(_mm_add_ps(shift, p->m_boundFrame.GetLocatorWs().m_pos.m));
    }
}

// @func 0x049c9d0
bool sub_049c9d0(I32 screen, const Unk_Vec4& point, Unk_Vec4& direction)
{
    Unk_Vec4 copy = point;
    if (sub_0748160(screen, &copy, 0.0f))
        return true;
    if (!playerAt(screen))
        return false;
    auto unit = [](__m128 v) {
        return UnkV_NormalizeOr(v, UnkV_Dot3(v, v), _mm_setr_ps(0, 0, 1, 0));
    };
    direction = _mm_blend_ps(direction.m, _mm_setzero_ps(), 2);
    __m128 axis = forwardOf(sub_074a020(screen).m_rot.m);
    axis = _mm_blend_ps(axis, _mm_setzero_ps(), 2);
    direction = unit(direction.m);
    axis = unit(axis);
    float dot = _mm_cvtss_f32(UnkV_Dot3(direction.m, axis));
    auto pos = GetPlayer(screen)->m_boundFrame.GetLocatorWs().m_pos;
    __m128 forward = forwardOf(sub_074a020(screen).m_rot.m);
    float t = 1.0f - dot * dot;
    t = t > 0 ? t : 0;
    t = t < 1 ? t : 1;
    float distance = t * 2.5f + (1 - t) * 1.75f;
    __m128 origin = _mm_sub_ps(pos.m, _mm_mul_ps(_mm_set1_ps(distance), forward));
    sub_074a020(screen);
    __m128 delta = _mm_blend_ps(_mm_sub_ps(point.m, origin), _mm_setzero_ps(), 2);
    return _mm_cvtss_f32(UnkV_Dot3(unit(delta), axis)) > 0;
}

// @func 0x04adda0
float sub_04adda0(Character* p, const Unk_FeatureEdgeHit* hit, const Unk_Vec4& pos, Locator* out)
{
    const float reject = 3.4028235e38f;
    const auto& edge = hit->m_ref;
    if (!(edge.GetFlags() & 2))
        return reject;
    float height = _mm_cvtss_f32(UnkV_Splat1(hit->m_point.m)) - _mm_cvtss_f32(UnkV_Splat1(pos.m));
    float tolerance = 0.1f * p->vf_1a0();
    if (!(height <= tolerance && height >= -tolerance))
        return reject;
    __m128 delta = _mm_blend_ps(_mm_sub_ps(hit->m_point.m, pos.m), _mm_setzero_ps(), 0xa);
    __m128 d2 = UnkV_Dot3(delta, delta);
    Unk_Vec4 direction = _mm_mul_ps(delta, UnkV_RsqrtNR(d2));
    auto input = sub_07be3d0(&at<Unk_PlayerJoypad>(p, 0x1cb0), 0);
    float angle = g_1520231 ? 1.5533431f : at<float>(LookupPointer(0xefc285ff), 0) * 0.017453292f;
    Unk_Vec4 up = _mm_setr_ps(0, 1, 0, 0);
    auto normal = edge.GetWallNormal(up);
    if (cosf(angle) > _mm_cvtss_f32(UnkV_Dot3(input.m, normal.m)))
        return reject;
    if (!g_1520231) {
        __m128 a = _mm_mul_ps(input.m, _mm_set_ss(1));
        __m128 b = _mm_mul_ps(_mm_permute_ps(input.m, 9), up.m);
        Unk_Vec4 plane = _mm_permute_ps(_mm_sub_ps(a, b), 9);
        auto first = edge.GetVert0();
        auto second = edge.GetVert1();
        float t = _mm_cvtss_f32(sub_0924c90(pos, plane, first, second, NULL, NULL).m);
        if (t > 1 || t < 0)
            return reject;
    }
    float range = at<float>(LookupPointer(0x39c6d27d), 0);
    float distance = _mm_cvtss_f32(UnkV_SafeSqrt(d2));
    if (distance > p->vf_1a0() * range)
        return reject;
    out->m_pos = hit->m_point;
    out->m_rot = sub_0c6e230(direction, up, true);
    return distance;
}

// @func 0x04ae100
void sub_04ae100(Character* p)
{
    ScopedTempAllocator temp("", 0, "");
    struct EdgeHits {
        U32 count;
        U32 capacity;
        Unk_FeatureEdgeHit* items;
    };
    __m128 center = p->m_boundFrame.GetLocatorWs().m_pos.m;
    Unk_FeatureSphere sphere = {_mm_blend_ps(center, _mm_set1_ps(3), 8), _mm_setzero_ps()};
    EdgeHits* hits = new EdgeHits;
    hits->count = 0;
    hits->capacity = 512;
    hits->items = static_cast<Unk_FeatureEdgeHit*>(operator new[](512 * sizeof(Unk_FeatureEdgeHit)));
    Unk_Vec4 up = _mm_setr_ps(0, 1, 0, 0);
    Unk_Vec4 limit = _mm_set1_ps(0.707f);
    sub_06e4890(&sphere, &hits->count, at<void*>(p, 0x1e08), &up, &limit, 0.3f);
    void* probe = &at<U8>(p, 0x19b0);
    sub_05a8920(probe, hits->count < 10 ? hits->count : 10);
    auto pos = p->m_boundFrame.GetLocatorWs().m_pos;
    for (U32 i = 0; i < hits->count; ++i) {
        Locator loc;
        float score = sub_04adda0(p, hits->items + i, pos, &loc);
        if (!(score < 3.4028235e38f))
            continue;
        Unk_JumpProbeEntry entry;
        auto& hit = hits->items[i];
        entry.m_edge = Unk_FeatureEdgeRef(hit.m_ref.m_handle.ToBody(), hit.m_ref.m_pSrcEdge);
        entry.m_20 = hit.m_point;
        entry.m_score = score;
        auto* body = hits->items[i].m_ref.m_handle.ToBody();
        if (body && !sub_0a6c2d0(body))
            body = NULL;
        entry.m_frame.sub_0a7c150(Unk_Binding(body));
        entry.m_frame.SetLocatorWs(loc);
        sub_05a8990(probe, &entry);
    }
    sub_05a8940(probe, p->vf_1a0());
    at<U8>(p, 0x1ad0) = 1;
}

// SetupAnimControl [N]
// @func 0x049e0c0
I32 sub_049e0c0(Character* p, void* control)
{
    I32 status = sub_09f8fa0(control, 0xe94543da);
    if (status > 0)
        return status;
    auto* info = sub_09f9630(control);
    at<U32>(info, 0x14) = slot<U32>(p, 0x2c0, 0);
    at<U32>(sub_09f9630(control), 0x70) = at<U32>(p, 0x27d4);
    AllocateOverlays(control, 0x427a8238, false);
    auto* sets = static_cast<const U32*>(LookupPointer(0x620d6dd4));
    auto* count = static_cast<const I32*>(LookupPointer(0x2e82d63a));
    if (*count > 0) {
        auto* overlays = at<Unk_AnimOverlays*>(control, 0x48);
        for (I32 i = 0; i < *count; ++i)
            overlays->sub_09ee180(sets[i], false);
    }
    sub_0471b30_init(&at<Unk_PlayerMoveMode>(p, 0x2528), p, (at<U16>(p, 0x1400) & 4) != 0);
    if (at<U8>(p, 0x1400) & 4)
        at<float>(p, 0x1c30) = -0.5f;

    auto& heap = at<Unk_SnapshotNodeHeap*>(p, 0x2e30);
    void* memory = operator new[](0x180000);
    heap = new Unk_SnapshotNodeHeap;
    heap->Init(memory, 0x180000, 0x400, 0xa5a63e9b);
    U32 ids[] = {0x76655cc5, 0xeb87513f};
    Unk_AnimStateLayerParams main;
    sub_09f8590(&main);
    main.m_priority = 14;
    main.m_08 = 5;
    main.m_0c = 7;
    main.m_20 = reinterpret_cast<U64>(heap);
    at<U32*>(&main, 0x28) = ids;
    at<U32>(&main, 0x30) = 2;
    main.m_2e[6] = main.m_2e[7] = main.m_36 = 1;
    sub_09f8b50(control, 0x7339d08c, &main);
    for (I32 i = 0; i < 6; ++i)
        sub_09f8ad0(control, 3);
    sub_09f8f30(control);

    auto& gestures = at<void*>(p, 0x2788);
    RECON_ASSERTF(gestures, "m_pGestureController", kPlayerFile, "SetupAnimControl", 0x365,
                  "Gesture Controller must be created by the time we execute Player::SetupAnimControl");
    slot<void>(gestures, 8, control);
    sub_09f8f30(control);
    Unk_AnimStateLayerParams extra;
    sub_09f8590(&extra);
    extra.m_08 = 1;
    extra.m_0c = 3;
    extra.m_20 = reinterpret_cast<U64>(heap);
    for (I32 i = 0; i < 21; ++i)
        sub_09f8b50(control, 0, &extra);
    sub_09f8e20(control);
    sub_09f8d00(control);
    sub_09f8ad0(control, 2);
    sub_09f8ad0(control, 2);
    status = sub_09f9160(control, 0);
    if (status <= 0) {
        auto* layer = sub_09fad80(control);
        at<Unk_PlayerLayerCallback>(layer, 0x508) = sub_0a1bc10;
        at<Unk_PlayerLayerCallback>(layer, 0x510) = sub_0a1bc60;
    }
    return status;
}

// @func 0x04a4420
void sub_04a4420(Character* p, bool useTracker)
{
    U32 id = Unk_NetIsNetGame() ? 0x33f91628 : 0x24655172;
    {
        Unk_NpcManagerAccess access;
        auto* mgr = access.m_pMgr;
        if (mgr->m_numNpc == 1 && sub_00c9250(mgr, 0) &&
            at<U8>(GetCombatParams(static_cast<Character*>(sub_00c9250(mgr, 0))), 0x17))
            id = 0xce53bd03;
        else if (at<U32>(p, 0x2de8))
            id = at<U32>(p, 0x2de8);
    }
    auto* config = static_cast<Unk_ListenModeSettings*>(LookupPointerOrDefault(id, NULL));
    if (!config) {
        sub_0c84610(6);
        sub_0c84a70("Coundn't find listen mode settings %s\n", "");
        return;
    }
    auto settings = *config;
    bool modified;
    float range;
    auto* tracker = useTracker && Unk_NetIsNetGame() ? sub_03f42e0(g_15d5d40, p) : NULL;
    if (tracker) {
        modified = sub_0381fb0(tracker, 0x1410c6bd, NULL);
        range = sub_0389290(tracker, 0x1410c6bd, 0, NULL);
    } else if (useTracker) {
        modified = g_151dbf8.sub_038d380(0x1410c6bd, handleOf(p), NULL);
        range = g_151dbf8.sub_038d490(0x1410c6bd, handleOf(p), 0, NULL);
    } else {
        modified = slot<float>(at<void*>(p, 0x11c0), 0x260, 0x1410c6bdu) != 0;
        range = slot<float>(at<void*>(p, 0x11c0), 0x258, 0x1410c6bdu, 0.0f);
    }
    if (modified || slot<bool>(g_156a488, 0x50)) {
        if (slot<bool>(g_156a488, 0x50))
            range = 100;
        settings.m_04 *= range / settings.m_00;
        settings.m_00 = range;
    }
    auto& listen = at<Unk_ListenMode>(g_178c858, 0);
    listen.sub_0a9d8c0(&settings, at<U32>(p, 0x27d4));
    if (!at<U8>(config, 0x58))
        return;
    auto& amount = at<float>(p, 0x2784);
    size_t index = at<U32>(p, 0x27d4);
    at<float>(at<void*>(g_15ff120, index * 0x5f0 + 0x568), 0x11d0) = amount;
    bool draining = listen.sub_0a9d5e0(0);
    float rate = at<float>(config, draining ? 0x5c : 0x60);
    tracker = useTracker && Unk_NetIsNetGame() ? sub_03f42e0(g_15d5d40, p) : NULL;
    U32 buff = draining ? 0x37a661e6 : 0xbc97c973;
    if (tracker)
        rate *= sub_0389290(tracker, draining ? buff : 0x670ff5ea, 1, NULL);
    else if (useTracker)
        rate *= g_151dbf8.sub_038d490(buff, handleOf(p), 1, NULL);
    else
        rate *= slot<float>(at<void*>(p, 0x11c0), 0x258, buff, 1.0f);
    float step = GetProcessDeltaTime() * rate;
    step = step > 0 ? step : 0;
    float delta = (draining ? 0.0f : 1.0f) - amount;
    if (delta < 0)
        amount += delta > -step ? delta : -step;
    else
        amount += delta < step ? delta : step;
    amount = amount > 0 ? amount : 0;
    amount = amount < 0.999f ? amount : 0.999f;
}

// @func 0x04a67d0
void sub_04a67d0(Character* p)
{
    sub_049dc80(p)->sub_07f3f20(1);
    if (void* state = sub_0a7dd80(p))
        slot<void>(state, 0x38);
    sub_0469750(p);
    slot<void>(p, 0xba0);
    sub_049dc80(p)->sub_07f3f20(2);
    sub_049dc80(p)->sub_07f4470();
    slot<void>(p, 0xbb0);
    if (auto* control = sub_07dcc00(p)) {
        if (auto* layer = sub_09fad80(control))
            sub_09fe4c0(layer, sub_04a6bb0, at<void*>(p, 0x2788));
    }
    auto* snapshot = sub_09fbdb0(sub_09fa100(sub_07dcc00(p), 0x7339d08c));
    if (auto* info = at<void*>(snapshot, 0x58)) {
        switch (at<U32>(info, 8)) {
        case 1: {
            auto* instance = sub_09fbd50(sub_09fa100(sub_07dcc00(p), 0x7339d08c));
            const void* data = sub_09e2d20(instance);
            void* control = sub_09fa7a0(sub_07dcc00(p));
            bool flag = at<U32>(data, 0x20) != 0;
            if (flag == (at<U32>(control, 0x20) == 1))
                sub_04a0d50(p, !flag);
            break;
        }
        case 2: sub_04a0d50(p, true); break;
        case 3: sub_04a0d50(p, false); break;
        }
    }
    slot<void>(p, 0x7a0);
    sub_054b530(p);
    if (g_15f7678)
        p->m_boundFrame.GetLocatorWs();
    if (g_15f7681) {
        p->m_boundFrame.GetLocatorWs();
        auto* pad = &at<Unk_PlayerJoypad>(p, 0x1cb0);
        sub_07be3d0(pad, 0);
        sub_07be450(pad, 0);
        p->m_boundFrame.GetLocatorWs();
        Locator orientation;
        sub_07be280(&orientation, pad);
    }
    slot<void>(at<void*>(p, 0x1100), 0x38);
    if (!Unk_NetIsNetGame() || at<U32>(g_15d5d40, 0x57a8) == 3) {
        float value = slot<float>(at<void*>(p, 0x3e8), 0x110);
        value = value <= 1 ? (value >= 0 ? value : 0) : 1;
        slot<void>(g_1520380[at<U32>(p, 0x27d4)], 0x30, value);
    }
    sub_0549970(p);
    sub_05479d0(p);
    sub_0547ea0(p);
    sub_054b870(p);
    slot<void>(at<void*>(p, 0x1078), 0x40);
    slot<void>(at<void*>(p, 0x1138), 0x40);
    sub_054b660(p);
    slot<void>(&at<Unk_NdPlayerCollision>(p, 0x1e30), 0x98);
    if (g_15f90b8.m_00[6])
        sub_054b880(p);
    sub_054b900(p);
    sub_054b940(p);
    if (g_15f7801)
        sub_057f610(p);
    slot<void>(p, 0xb98);
    sub_04a6bd0(p);
    sub_04a6bf0(p);
    for (size_t offset = 0x1110; offset <= 0x1130; offset += 8)
        if (auto* anim = at<SsAnimate*>(p, offset))
            anim->sub_075f690(0);
    slot<void>(at<void*>(p, 0x1090), 0xa8);
    if (g_15f5110[0x250])
        slot<void>(at<void*>(p, 0x11c0), 0x158);
}

namespace {
Locator playerView(I32 screen)
{
    Locator view = sub_044cfb0(playerAt(screen))->GetLocatorWs();
    __m128 axis = forwardOf(view.m_rot.m);
    view.m_pos = _mm_add_ps(_mm_mul_ps(axis, _mm_set1_ps(-2)), view.m_pos.m);
    __m128 horizontal = _mm_mul_ps(axis, _mm_setr_ps(1, 0, 1, 0));
    horizontal = UnkV_NormalizeOr(horizontal, UnkV_Dot3(horizontal, horizontal), _mm_setr_ps(0, 1, 0, 0));
    view.m_rot = sub_0c6e0b0(horizontal);
    return view;
}

void setView(Unk_RenderCamera& camera, const Locator& view)
{
    __m128 q = view.m_rot.m;
    __m128 x = UnkV_Splat0(q), y = UnkV_Splat1(q);
    __m128 z = UnkV_Splat2(q), w = UnkV_Splat3(q);
    __m128 wx = _mm_mul_ps(w, x), wy = _mm_mul_ps(w, y), wz = _mm_mul_ps(w, z);
    __m128 xy = _mm_mul_ps(x, y), xz = _mm_mul_ps(x, z), yz = _mm_mul_ps(y, z);
    __m128 q2 = _mm_mul_ps(q, q);
    __m128 a = _mm_add_ps(UnkV_Splat1(q2), UnkV_Splat2(q2));
    __m128 b = _mm_add_ps(UnkV_Splat0(q2), UnkV_Splat2(q2));
    __m128 right = _mm_unpackhi_ps(_mm_sub_ps(_mm_setzero_ps(), a), _mm_sub_ps(xz, wy));
    right = _mm_unpackhi_ps(right, _mm_add_ps(xy, wz));
    __m128 up = _mm_unpackhi_ps(_mm_sub_ps(xy, wz), _mm_add_ps(yz, wx));
    up = _mm_unpackhi_ps(up, _mm_sub_ps(_mm_setzero_ps(), b));
    UnkR_Store(camera.m_230, view.m_pos.m);
    UnkR_Store(camera.m_200, _mm_add_ps(_mm_add_ps(right, right), _mm_set_ss(1)));
    UnkR_Store(camera.m_210, _mm_add_ps(_mm_add_ps(up, up), _mm_setr_ps(0, 1, 0, 0)));
    UnkR_Store(camera.m_220, forwardOf(q));
}
}

// @func 0x04af780
Unk_RenderCamera sub_04af780(I32 screen, bool adjust)
{
    Unk_RenderCamera camera = *static_cast<const Unk_RenderCamera*>(sub_0aa82a0(screen));
    if (playerAt(screen) && !g_15f5110[0x44]) {
        Locator motion = GetPlayer(screen)->m_boundFrame.sub_0a7c430();
        __m128 translation = _mm_blend_ps(motion.m_pos.m, _mm_set1_ps(1), 8);
        UnkR_Store(camera.m_230, _mm_add_ps(translation, UnkR_Load(camera.m_230)));
        UnkR_Store(camera.m_200, UnkQ_Rotate(motion.m_rot.m, UnkR_Load(camera.m_200)));
        UnkR_Store(camera.m_210, UnkQ_Rotate(motion.m_rot.m, UnkR_Load(camera.m_210)));
        UnkR_Store(camera.m_220, UnkQ_Rotate(motion.m_rot.m, UnkR_Load(camera.m_220)));
        sub_0aa8850(&camera);
    }
    if (adjust) {
        if (g_15f5110[0x190]) {
            setView(camera, playerView(screen));
        } else {
            auto pos = sub_044cfb0(playerAt(screen))->GetLocatorWs().m_pos;
            float x, y;
            if (sub_0aad640(&camera, &x, &y, &pos))
                return camera;
            __m128 shift = _mm_mul_ps(UnkR_Load(camera.m_220), _mm_set1_ps(-0.5f));
            UnkR_Store(camera.m_230, _mm_add_ps(shift, UnkR_Load(camera.m_230)));
        }
        sub_0aa8850(&camera);
    }
    return camera;
}

// @func 0x04af340
Locator sub_04af340(I32 screen, bool adjust)
{
    Locator view = sub_074a020(screen);
    if (playerAt(screen) && !g_15f5110[0x44]) {
        Locator motion = GetPlayer(screen)->m_boundFrame.sub_0a7c430();
        __m128 translation = _mm_blend_ps(motion.m_pos.m, _mm_set1_ps(1), 8);
        view.m_pos = _mm_add_ps(translation, view.m_pos.m);
        __m128 q = UnkQ_Mul(view.m_rot.m, motion.m_rot.m);
        view.m_rot = _mm_mul_ps(q, UnkV_RsqrtNR(UnkV_Dot4(q, q)));
    }
    if (adjust) {
        if (g_15f5110[0x190])
            return playerView(screen);
        view.m_pos = UnkR_Load(sub_04af780(screen, true).m_230);
    }
    return view;
}

// SpawnPlayer [I, failure logs]. Players and cameras have separate spawners.
// +0x4a0/+0x4c0 in the saved state hold an optional placement override.
// @func 0x04ab7e0
Unk_ProcessHandle sub_04ab7e0(I32 screen, const void* request, const void* saved)
{
    auto* player = sub_07a0730(Unk_GetLevelMgr(), at<StringId32>(request, 0));
    auto* camera = sub_07a0730(Unk_GetLevelMgr(), at<StringId32>(request, 0x18));
    StringId32 artGroup = g_15e196c;
    if (!player) {
        sub_0776d40(&g_1642b90, "SpawnPlayer - Failed to find player spawner %s\n", "");
        Locator pos = sub_074a020(screen);
        Locator view = sub_074a020(screen);
        return sub_04ab440(screen, &pos, &view, artGroup, &at<U8>(saved, 8),
                           &at<U8>(saved, 0x380), NULL, NULL, -1, false, at<I32>(saved, 0));
    }
    if (U32 id = sub_0be85e0(player->m_artGroup, true))
        artGroup = id;
    if (!camera || (saved && at<U8>(saved, 0x4c0))) {
        Locator pos = sub_0795d20(player);
        if (saved && at<U8>(saved, 0x4c0))
            pos = at<Locator>(saved, 0x4a0);
        __m128 offset = _mm_setr_ps(-0.75f, 1.3f, -1.f, 1.3f);
        Locator view(_mm_add_ps(pos.m_pos.m, UnkQ_Rotate(pos.m_rot.m, offset)), pos.m_rot.m);
        if (!camera)
            sub_0776d40(&g_1642b90, "SpawnPlayer - Failed to find camera spawner %s\n", "");
        bool flag = at<U8>(saved, 0x4c0) && at<U8>(saved, 0x4c1);
        return sub_04ab440(screen, &pos, &view, artGroup, &at<U8>(saved, 8),
                           &at<U8>(saved, 0x380), player->m_pParent, NULL, -1, flag, at<I32>(saved, 0));
    }
    if (!sub_0795990(player, 0xa5a63e9b) || !sub_0795990(camera, 0xa5a63e9b)) {
        sub_0c84610(2);
        sub_0c84640("Waiting for player parent collision to exist.\n");
        return {};
    }
    Process* parent = sub_07960d0(player);
    bool ready = true;
    if (U32 id = at<U32>(request, 8)) {
        auto* process = sub_0a7a3d0(&g_1769bb0, id);
        ready = process && sub_0a7dda0(process) > 1;
    }
    if (U32 id = at<U32>(request, 0xc)) {
        Level* level = sub_079f680(Unk_GetLevelMgr(), id);
        if (!level || !sub_079a090(level))
            return {};
    }
    if (!ready || (parent && sub_0a7dda0(parent) < 2))
        return {};
    Locator pos = sub_0795d20(player);
    Locator view = sub_0795d20(camera);
    auto h = sub_04ab440(screen, &pos, &view, artGroup, &at<U8>(saved, 8),
                        &at<U8>(saved, 0x380), player->m_pParent, NULL, -1,
                        (at<U32>(request, 0x3c) & 0x800) != 0, at<I32>(saved, 0));
    Process* spawned = Unk_ProcessFromHandle(h.m_pRec, h.m_id);
    if (spawned)
        at<U8>(spawned, 0x183c) = 1;
    if (at<U8>(request, 0x3c) & 0x20) {
        U32 id = at<U32>(request, 4);
        Unk_BoxedValue out, key = {id ? id : at<U32>(request, 0), 0, 3}, args[3] = {};
        sub_0a71ca0(&out, NULL, 0, 0x791956b2, h.m_pRec, h.m_id, &key, &args[0], &args[1], &args[2]);
    }
    U8 setting = 1;
    I32 duration = 150;
    sub_0bca420(0x4330e22d, g_15f5110 + 0x11b, &setting, 101, &duration, 1.f);
    if (spawned) {
        at<U8>(spawned, 0x183c) = 0;
        if (parent && isType(parent->field_38, g_1601758)) {
            bool flag = false;
            if (sub_0bebb00(static_cast<const void*>(parent->field_38), 0x3cce6c94)) {
                auto* a = sub_079ea80(player->m_pProps, 0xdf76fa23);
                auto* b = sub_079ea80(player->m_pProps, 0xa1d2a184);
                flag = !a && b;
            }
            if (slot<bool>(at<void*>(spawned, 0x1180), 0x50, parent, flag))
                slot<void>(spawned, 0xab0);
        }
    }
    return h;
}

// Merge the flags and retain the larger signed counters in each lane.
// @func 0x04ac2d0
void sub_04ac2d0(void* dest, const void* src)
{
    at<U32>(dest, 0x14) |= at<U32>(src, 0x14);
    __m128i* a = reinterpret_cast<__m128i*>(&at<U8>(dest, 0x18));
    const __m128i* b = reinterpret_cast<const __m128i*>(&at<U8>(src, 0x18));
    _mm_storeu_si128(a, _mm_max_epi32(_mm_loadu_si128(a), _mm_loadu_si128(b)));
    for (U32 i = 8; i <= 0x12; ++i) {
        int8_t& n = at<int8_t>(dest, i);
        if (n < at<int8_t>(src, i))
            n = at<int8_t>(src, i);
    }
}

namespace {
struct OpenableCandidate {
    NdGameObject* object;
    float distance;
    U32 pad;
};

// Inlined bigsort.h::QuickSort. Preserve the pivot and tie handling because
// even a different order among equidistant objects can change the first eight.
inline void sortOpenables(OpenableCandidate* items, I32 count)
{
    ScopedTempAllocator temp("", 0, "");
    I32 bufferSize = count * sizeof(*items);
    auto* stack = static_cast<I32*>(operator new[](bufferSize));
    I32 depth = 0, lo = 0, hi = count - 1;
    auto exchange = [&](I32 a, I32 b) {
        OpenableCandidate tmp = items[a];
        items[a] = items[b];
        items[b] = tmp;
    };
    for (;;) {
        if (hi - lo < 7) {
            for (I32 i = lo + 1; i <= hi; ++i) {
                OpenableCandidate key = items[i];
                I32 j = i;
                while (j > 0 && items[j - 1].distance > key.distance) {
                    items[j] = items[j - 1];
                    --j;
                }
                items[j] = key;
            }
            if (!depth)
                return;
            hi = stack[depth--];
            lo = stack[depth--];
            continue;
        }
        exchange((hi + lo) >> 1, lo + 1);
        if (items[lo].distance > items[hi].distance)
            exchange(lo, hi);
        if (items[lo + 1].distance > items[hi].distance)
            exchange(lo + 1, hi);
        if (items[lo].distance > items[lo + 1].distance)
            exchange(lo, lo + 1);
        I32 i = lo + 1, j = hi;
        OpenableCandidate pivot = items[i];
        for (;;) {
            do { ++i; } while (i <= j && items[i].distance < pivot.distance);
            do { --j; } while (j >= i && items[j].distance > pivot.distance);
            if (j < i)
                break;
            exchange(i, j);
        }
        items[lo + 1] = items[j];
        items[j] = pivot;
        depth += 2;
        RECON_ASSERT(depth <= bufferSize, "jstack <= (I32)bufferSize",
                     "../../shared/src\\corelib/util/bigsort.h", "QuickSort", 0x4f);
        if (hi - i + 1 >= j - lo) {
            stack[depth] = hi;
            stack[depth - 1] = i;
            hi = j - 1;
        } else {
            stack[depth] = j - 1;
            stack[depth - 1] = lo;
            lo = i;
        }
    }
}
}

// Finish last frame's openable-object tests, then probe the eight nearest.
// @func 0x04a7c30
void sub_04a7c30(Character* p, NdGameObject** objects, U32 count)
{
    auto* visible = &at<Unk_ProcessHandle>(p, 0x2b70);
    auto* pending = &at<Unk_ProcessHandle>(p, 0x2bf0);
    auto* job = &at<Unk_CastJob>(p, 0x2c70);
    for (U32 i = 0; i < 8; ++i) {
        visible[i].m_pRec = NULL;
        visible[i].m_id = 0;
    }
    if (sub_0937210(job)) {
        sub_0927f80(job);
        U32 accepted = 0;
        for (I32 i = 0; accepted < 8; ++i) {
            auto& h = pending[i];
            if (!h.m_pRec || !h.m_id || !h.m_pRec->m_pProcess ||
                h.m_pRec->m_pProcess->field_8c != h.m_id)
                break;
            if (!sub_09377f0(job, i)) {
                visible[accepted].m_pRec = h.m_pRec;
                visible[accepted++].m_id = h.m_id;
            }
        }
    }
    for (U32 i = 0; i < 8; ++i) {
        pending[i].m_pRec = NULL;
        pending[i].m_id = 0;
    }
    if (!objects || !count)
        return;
    ScopedTempAllocator temp("", 0, "");
    auto* items = static_cast<OpenableCandidate*>(operator new[](sizeof(OpenableCandidate) * count));
    __m128 origin = p->m_boundFrame.GetLocatorWs().m_pos.m;
    U32 n = 0;
    for (U32 i = 0; i < count; ++i) {
        NdGameObject* obj = objects[i];
        if (!obj || !isType(obj->field_38, &g_158b648))
            continue;
        items[n].object = obj;
        __m128 delta = _mm_sub_ps(obj->m_boundFrame.GetLocatorWs().m_pos.m, origin);
        items[n++].distance = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(delta, delta)));
    }
    if (n >= 2)
        sortOpenables(items, n);
    if (n > 8)
        n = 8;
    __m128 lift = _mm_setr_ps(0, .75f, 0, .75f);
    Unk_Vec4 start = {_mm_add_ps(origin, lift)};
    sub_0936fc0(job, n, 1, 0, 7, NULL, 0);
    Unk_ProcessHandle ignore = {};
    sub_09372e0(job, 0x10001a, 0, &ignore);
    for (U32 i = 0; i < n; ++i) {
        auto* obj = items[i].object;
        Locator loc = obj->m_boundFrame.GetLocatorWs();
        __m128 pos = loc.m_pos.m, q = loc.m_rot.m;
        __m128 dir = forwardOf(q);
        if (sub_0056a20(g_156a488, 0x400) && at<U32>(obj, 0xa8) == 0xeda7cc62) {
            __m128 x = UnkV_Splat0(q), y = UnkV_Splat1(q);
            __m128 z = UnkV_Splat2(q), w = UnkV_Splat3(q);
            __m128 a = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(_mm_mul_ps(y, y), _mm_mul_ps(z, z)));
            __m128 b = _mm_sub_ps(_mm_mul_ps(x, z), _mm_mul_ps(w, y));
            __m128 c = _mm_add_ps(_mm_mul_ps(x, y), _mm_mul_ps(w, z));
            __m128 right = _mm_unpackhi_ps(_mm_unpackhi_ps(a, b), c);
            right = _mm_add_ps(_mm_add_ps(right, right), _mm_set_ss(1));
            pos = _mm_add_ps(pos, _mm_mul_ps(right, _mm_set1_ps(-.5f)));
        }
        __m128 side = UnkV_Dot3(dir, _mm_sub_ps(origin, pos));
        __m128 sign = _mm_or_ps(_mm_and_ps(_mm_cmpge_ps(side, _mm_setzero_ps()), _mm_set1_ps(1)),
                               _mm_and_ps(_mm_cmplt_ps(side, _mm_setzero_ps()), _mm_set1_ps(-1)));
        __m128 offset = _mm_mul_ps(_mm_mul_ps(dir, sign), _mm_set1_ps(.9f));
        Unk_Vec4 end = {_mm_add_ps(_mm_add_ps(pos, offset), lift)};
        sub_0937240(job, i, &start, &end);
        sub_09372b0(job, i, .5f);
        auto h = handleOf(items[i].object);
        pending[i].m_pRec = h.m_pRec;
        pending[i].m_id = h.m_id;
    }
    sub_09370e0(job, "", 0, "", 0);
}

// @func 0x04acc10
Character* NetSpawnPlayer(I32 index, StringId32 name, const Locator* initial,
                          const Locator* camera, I32 a, I32 b, I32 team,
                          const Unk_PlayerNetAppearance* appearance, U64 context,
                          const void* saved)
{
    auto* tracker = GetMeNetPlayerTracker(g_15d5d40, index);
    RECON_ASSERT(tracker, "pTracker", kPlayerFile, "NetSpawnPlayer", 0x16be);
    Locator pos = *initial;
    Unk_SpawnInfo_14ed1f0 info(0xa5a63e9b, g_1769bb0.field_d0);
    info.field_20 = &pos;
    info.field_70 = context;
    info.field_58 = NULL;
    info.field_60 = name;
    alignas(8) U8 state[0x378], stats[0x104];
    sub_04ac950(index, state, stats, saved, a, b);
    alignas(32) U8 args[0x60] = {};
    at<I32>(args, 0x54) = -1;
    at<void*>(args, 0x40) = state;
    at<void*>(args, 0x48) = stats;
    at<U8>(args, 0x5c) = 1;
    Locator view = *camera;
    at<Locator*>(args, 0x38) = &view;
    at<I32>(args, 0x58) = index;
    at<U32>(args, 0x50) = sub_0389890(tracker);
    at<U8>(args, 0x30) = 1;
    if (appearance)
        at<Unk_PlayerNetAppearance>(args, 0) = *appearance;
    else {
        I32 id = sub_03e8170(g_15d38c0, index, team);
        at<Unk_PlayerNetAppearance>(args, 0) = sub_03e9fd0(g_15d38c0, index, id, team);
    }
    info.field_28 = args;
    auto* p = static_cast<Character*>(sub_0a80bb0(&info, NULL));
    if (p) {
        at<U8>(p, 0x1850) = 1;
        g_15e19a0[index].m_pRec = p->m_pHandle;
        g_15e19a0[index].m_id = p->field_8c;
    }
    return p;
}

// @func 0x04b0f50
void sub_04b0f50(Character* p)
{
    auto* mode = &at<Unk_PlayerMoveMode>(p, 0x2528);
    if (!Unk_NetIsNetGame() &&
        (g_15198f8.sub_00727f0() > 3 || !at<U32>(g_156a488, 0x2ebc))) {
        sub_04730b0(mode, false);
        return;
    }
    bool allowed = sub_0a7f180(p, 0x06074763) || sub_0a7f180(p, 0x238d86ff) ||
                   sub_0a7f180(p, 0xbc9990a7) || sub_0a7f180(p, 0xf60bc7de) ||
                   sub_0a7f180(p, 0xd69dcc37);
    auto& controller = at<void*>(p, 0x11a0);
    auto& movement = at<void*>(p, 0x1138);
    auto& last = at<U32>(&g_15198f8, 0x20);
    if (sub_04a5810(p) ||
        (controller && slot<void*>(controller, 0x40) &&
         at<int16_t>(slot<void*>(controller, 0x40), 0x518) < 0) ||
        slot<bool>(p, 0x3d8) || slot<bool>(p, 0xb68) || !allowed ||
        g_151dbf8.sub_038d380(0x170f8b64, handleOf(p), NULL) ||
        at<MoveActionController*>(p, 0x1170)->sub_07f4f20(0, false) ||
        slot<bool>(p, 0x750) || slot<bool>(p, 0x6c0) ||
        slot<bool>(movement, 0x118) || slot<bool>(movement, 0x78) ||
        (Unk_NetIsNetGame() && slot<bool>(p, 0x950))) {
        if (sub_04730a0(mode))
            last = frame(GetContextProcess());
        sub_04730b0(mode, false);
        return;
    }
    auto* pad = &at<Unk_PlayerJoypad>(p, 0x1cb0);
    float& value = at<float>(p, 0x2784);
    if (sub_04730a0(mode)) {
        last = frame(GetContextProcess());
        if (!sub_0473030(mode))
            sub_0a4d160(at<I32>(p, 0x27d4), 64, 64, 64, 3);
        if (!sub_07be4e0(pad, 0x9dd0f896, false) || sub_0474040(mode) || value <= 0.f)
            sub_04730b0(mode, false);
        return;
    }
    auto* settings = LookupPointerOrDefault(Unk_NetIsNetGame() ? 0x33f91628 : 0x24655172, NULL);
    if (!settings)
        return;
    if (I32(frame(p)) > I32(last + 180000)) {
        Unk_NpcManagerAccess access;
        U32 count = at<U32>(access.m_pMgr, 0);
        for (U32 i = 0; i < count; ++i) {
            auto* npc = static_cast<NdGameObject*>(sub_00c9250(access.m_pMgr, i));
            if (!npc || (at<U8>(npc, 0x494) & 2))
                continue;
            __m128 other = npc->m_boundFrame.GetLocatorWs().m_pos.m;
            __m128 delta = _mm_sub_ps(other, p->m_boundFrame.GetLocatorWs().m_pos.m);
            __m128 square = _mm_mul_ps(delta, delta);
            if (!(_mm_cvtss_f32(_mm_add_ss(square, UnkV_Splat2(square))) < 225.f))
                continue;
            auto* entity = GetEntityAssociatedWithGameObject(at<void*>(npc, 0xf40), handleOf(p));
            if (!entity || I32(frame(p)) > I32(at<U32>(entity, 0x154) + 9000)) {
                last = frame(GetContextProcess());
                sub_0841560(reinterpret_cast<Unk_NdMessageManager*>(g_15ffd10), 0x9c2b2a86);
                break;
            }
        }
    }
    if (value > at<float>(settings, 0x64)) {
        if (sub_07be4e0(pad, 0x9dd0f896, false)) {
            last = frame(GetContextProcess());
            sub_04730b0(mode, true);
        }
    } else if (sub_07be4e0(pad, 0xc60c992d, false)) {
        size_t index = at<U32>(p, 0x27d4);
        at<U32>(at<void*>(g_15ff120, index * 0x5f0 + 0x568), 0x11c0) = at<U32>(g_156a480, 0xa0);
    }
}

namespace {
inline float cameraDecay(float x)
{
    return 1.f / (1.f + x + x * (.48f * x) + x * (x * (.235f * x)));
}

inline float dampScalar(float& current, float& velocity, float target, float rate, float dt)
{
    float decay = cameraDecay(rate * dt);
    float delta = current - target;
    float step = dt * (velocity + rate * delta);
    velocity = decay * (velocity - rate * step);
    current = target + decay * (delta + step);
    return current;
}

inline __m128 dampVector(Unk_Vec4& current, Unk_Vec4& velocity, __m128 target, float rate, float dt)
{
    __m128 decay = _mm_set1_ps(cameraDecay(rate * dt));
    __m128 k = _mm_set1_ps(rate);
    __m128 delta = _mm_sub_ps(current.m, target);
    __m128 step = _mm_mul_ps(_mm_set1_ps(dt), _mm_add_ps(velocity.m, _mm_mul_ps(delta, k)));
    velocity.m = _mm_mul_ps(decay, _mm_sub_ps(velocity.m, _mm_mul_ps(step, k)));
    current.m = _mm_add_ps(target, _mm_mul_ps(decay, _mm_add_ps(delta, step)));
    return current.m;
}
}

// @func 0x049edc0
Unk_Vec4 GetDefaultCameraLookAtPoint(Character* p)
{
    float dt = GetProcessDeltaTime();
    p->m_boundFrame.GetLocatorWs();
    bool flag = slot<bool>(p, 0x3d8);
    bool heels = slot<bool>(p, 0xb48);
    slot<bool>(p, 0xb50);
    auto& movement = at<void*>(p, 0x1138);
    __m128 pos;
    if (heels || at<int8_t>(p, 0x1400) < 0)
        pos = GetIdealAlignFromHeels(p).m;
    else if (slot<bool>(p, 0xb40) || slot<bool>(p, 0xb70) ||
             slot<bool>(p, 0xb78) || slot<bool>(p, 0xb60))
        pos = slot<Unk_Vec4>(movement, 0x300).m;
    else
        pos = p->m_boundFrame.GetLocatorWs().m_pos.m;
    auto* component = at<void*>(p, 0x10b0);
    if (component && g_15206d1) {
        float offset = dampScalar(at<float>(p, 0x27c8), at<float>(p, 0x27cc),
                                  slot<float>(component, 0xe0), 2.f, dt);
        pos = _mm_blend_ps(pos, _mm_add_ps(pos, _mm_set1_ps(offset)), 2);
    }
    auto* job = &at<Unk_CastJob>(p, 0x26a0);
    Unk_Vec4 from = _mm_add_ps(pos, _mm_setr_ps(0, .7f, 0, .7f));
    Unk_Vec4 direction = _mm_setr_ps(0, -1.5f, 0, -1.5f);
    if (sub_0937210(job)) {
        sub_0923d00("", 0, "");
        sub_0924400(job, direction, NULL);
    }
    sub_0936fc0(job, 1, 1, 0, 7, NULL, 0);
    Unk_ProbeFilter28 filter = {};
    filter.m_layers = flag ? 0x10001a : 0x10001e;
    sub_0923d00("", 0, "");
    sub_0924380(job, &from, &direction, &filter, .2f);
    float height = 0;
    if (slot<bool>(p, 0xb58))
        height = -.4f;
    else if ((!flag || heels) && !slot<bool>(p, 0xb70) && !slot<bool>(p, 0xb78))
        height = 1.3f;
    pos = _mm_blend_ps(pos, _mm_add_ps(pos, _mm_set1_ps(height)), 2);
    if ((heels || at<int8_t>(p, 0x1400) < 0) && slot<bool>(movement, 0x128)) {
        __m128 floor = slot<Unk_Vec4>(movement, 0x138).m;
        if (_mm_movemask_ps(_mm_cmplt_ps(UnkV_Splat1(pos), UnkV_Splat1(floor))) == 15)
            pos = _mm_blend_ps(pos, floor, 2);
    }
    bool offsetView = sub_0a7f180(p, 0x1d5fb978);
    __m128 target = _mm_setzero_ps();
    if (offsetView) {
        auto frame = slot<BoundFrame>(at<void*>(p, 0x1150), 0x88);
        auto dir = forwardOf(frame.GetLocatorWs().m_rot.m);
        target = _mm_sub_ps(target, _mm_mul_ps(dir, _mm_set1_ps(.4f)));
    }
    pos = _mm_add_ps(pos, dampVector(at<Unk_Vec4>(p, 0x1c60), at<Unk_Vec4>(p, 0x1c70),
                                     target, offsetView ? 5.f : 10.f, dt));
    target = _mm_setzero_ps();
    if (sub_0a7f180(p, 0xbc9990a7)) {
        Process* action = slot<Process*>(at<void*>(p, 0x1170), 0x1a0);
        const U8* record = action ? sub_05d4110(action) : NULL;
        if (record && (record[0x1b] & 2)) {
            void* attachments = sub_07e05f0(p);
            auto point = GetLocator(attachments, FindAttachPoint(p, 0x4f62cd9d));
            target = _mm_sub_ps(_mm_add_ps(point.m_pos.m, _mm_setr_ps(-0.f, -.5f, -0.f, -.5f)),
                                _mm_add_ps(pos, at<Unk_Vec4>(p, 0x1c40).m));
        }
    }
    pos = _mm_add_ps(pos, dampVector(at<Unk_Vec4>(p, 0x1c40), at<Unk_Vec4>(p, 0x1c50),
                                     target, 10.f, dt));
    bool low = sub_0472b10(&at<U8>(p, 0x2528))[0x88] || sub_0a7f180(p, 0x9a3985af) ||
               sub_0a7f180(p, 0x492861a1) || g_15e1a91;
    float rate = sub_0a7f180(p, 0x9a3985af) ? 30.f : g_1520234;
    float offset = dampScalar(at<float>(p, 0x1c30), at<float>(p, 0x1c34), low ? -.5f : 0.f, rate, dt);
    pos = clampLookAt(p, _mm_add_ps(pos, _mm_setr_ps(0, offset, 0, offset)));
    __m128 v = _mm_permute_ps(pos, 0xa4);
    __m128 mask = _mm_castsi128_ps(_mm_set1_epi32(0x7f800000));
    RECON_ASSERT(!_mm_movemask_ps(_mm_cmpeq_ps(_mm_and_ps(v, mask), mask)),
                 "IsFinite(lookAt)", kPlayerFile, "GetDefaultCameraLookAtPoint", 0x574);
    return pos;
}

// @func 0x049fc00
void UpdateFocus(Character* p)
{
    auto look = slot<Unk_Vec4>(p, 0xb88);
    Locator correction = at<Unk_NdPlayerCollision>(p, 0x1e30).sub_07fb320(false);
    auto focus = slot<Unk_Vec4>(p, 0xb90);
    auto& flags = at<U32>(p, 0x144);
    auto& current = at<Unk_Vec4>(p, 0x1bf0);
    auto& velocity = at<Unk_Vec4>(p, 0x1c00);
    auto& previous = at<Unk_Vec4>(p, 0x1c10);
    auto& other = at<Unk_Vec4>(p, 0x1c80);
    auto& otherVelocity = at<Unk_Vec4>(p, 0x1c90);
    auto& height = at<float>(p, 0x1be0);
    auto& verticalRate = at<float>(p, 0x1c20);
    auto& horizontalRate = at<float>(p, 0x1c28);
    auto& otherHeight = at<float>(p, 0x1ca0);
    const __m128 up = _mm_setr_ps(0, 1, 0, 0);
    auto y = [&](const Unk_Vec4& v) { return _mm_cvtss_f32(UnkV_Dot3(v.m, up)); };
    auto flat = [&](const Unk_Vec4& v) {
        return _mm_sub_ps(v.m, _mm_mul_ps(UnkV_Dot3(v.m, up), up));
    };
    auto reset = [&](float vertical, float horizontal) {
        current = look;
        previous = look;
        height = y(look);
        at<float>(p, 0x1be4) = 0;
        velocity.m = _mm_setzero_ps();
        verticalRate = vertical;
        at<float>(p, 0x1c24) = 0;
        horizontalRate = horizontal;
        at<float>(p, 0x1c2c) = 0;
        other = focus;
        otherHeight = y(focus);
        otherVelocity.m = _mm_setzero_ps();
        at<float>(p, 0x1ca4) = 0;
    };
    if (!(flags & 1) || (!sub_0a7f280(p) && p->vf_b0().m_value < 60)) {
        at<Unk_Vec4>(p, 0x1bc0) = look;
        reset(10, 100);
        flags |= 1;
    } else {
        __m128 delta = correction.m_pos.m;
        previous.m = _mm_add_ps(delta, previous.m);
        current.m = _mm_add_ps(delta, current.m);
        height += _mm_cvtss_f32(UnkV_Splat1(delta));
        other.m = _mm_add_ps(delta, other.m);
        otherHeight += _mm_cvtss_f32(UnkV_Splat1(delta));
    }
    float dy = __builtin_fabsf(y(look) - height);
    bool fast = slot<bool>(p, 0x950);
    auto clamp = [](float f) { return f > 0 ? (f > 1 ? 1.f : f) : 0.f; };
    float speed = 10;
    if (!sub_0a7f180(p, 0xb713a9fd)) {
        float t = clamp((dy - 1.f) / 3.f);
        speed = fast ? 20.f : t * 20.f + (1.f - t) * 5.f;
        if (sub_0a7f180(p, 0x25d76468))
            speed = 10;
    }
    if (slot<bool>(p, 0xb58))
        speed = 3;
    auto* controller = at<void*>(p, 0x1180);
    if (controller && slot<bool>(controller, 0x80))
        speed = 3;
    bool slow = sub_0a7f180(p, 0xb1b36a3c);
    if (slot<bool>(p, 0xb48) || slow)
        speed = 3;
    bool scale = sub_0a7f180(p, 0x5ec9a3e7);
    if (!scale && sub_0a7f180(p, 0xf60bc7de) && sub_0a7f1b0(p, 0x5ec9a3e7)) {
        auto* params = at<const void*>(sub_04a0d90(p), 0x68);
        if (!params)
            params = at<const void*>(LookupPointer(0x3534aa56), 0x68);
        scale = !at<U8>(params, 0x30);
    }
    if (scale)
        speed *= slot<float>(at<void*>(p, 0x10c8), 0x1a8);
    float targetVertical = speed * 4.f;
    dampScalar(verticalRate, at<float>(p, 0x1c24), targetVertical,
               verticalRate > targetVertical ? 100.f : 10.f, GetProcessDeltaTime());
    if (verticalRate < 0)
        verticalRate = 0;
    dampScalar(height, at<float>(p, 0x1be4), y(look), verticalRate, GetProcessDeltaTime());
    __m128 horizontal = flat(look);
    current.m = flat(current);
    dampScalar(otherHeight, at<float>(p, 0x1ca4), y(focus), verticalRate, GetProcessDeltaTime());
    other.m = flat(other);
    __m128 delta = _mm_sub_ps(current.m, horizontal);
    float distance = _mm_cvtss_f32(UnkV_SafeSqrt(_mm_add_ps(_mm_set1_ps(dy * dy), UnkV_Dot3(delta, delta))));
    float dt = at<float>(g_156a480, 0xa8);
    const float snap = 3.4028235e38f;
    float speedXZ = 100.f;
    if (!sub_0a7f180(p, 0xf60bc7de) && !sub_0a7f180(p, 0x5abc2b77) &&
        at<U32>(sub_04a0d90(p), 0x2c) != 1)
        speedXZ = 10.f;
    if (slot<bool>(p, 0x950))
        speedXZ = 500.f;
    else {
        auto* camera = sub_0748060(0);
        if (at<U8>(camera, 0x113) || at<U8>(camera, 0x114) || at<U8>(camera, 0x112) ||
            sub_074a4f0(sub_0748060(0)))
            speedXZ = snap;
    }
    float mix = clamp(g_158a684 * g_158a684);
    float targetHorizontal = mix * 500.f + speedXZ * (1.f - mix);
    if (distance > 6 && targetHorizontal != snap)
        reset(targetVertical, targetHorizontal);
    else if (targetHorizontal == snap) {
        current.m = horizontal;
        other = focus;
        velocity.m = _mm_setzero_ps();
        otherVelocity.m = _mm_setzero_ps();
        at<float>(p, 0x1c2c) = 0;
    } else {
        dampScalar(horizontalRate, at<float>(p, 0x1c2c), targetHorizontal, 10, GetProcessDeltaTime());
        if (horizontalRate < 0)
            horizontalRate = 0;
        if (sub_0a7f180(p, 0xb6f222a0))
            horizontalRate = 10;
        dampVector(current, velocity, horizontal, horizontalRate, dt);
        dampVector(other, otherVelocity, focus.m, horizontalRate, dt);
    }
    __m128 result = _mm_add_ps(flat(current), _mm_mul_ps(_mm_set1_ps(height), up));
    other.m = _mm_add_ps(_mm_mul_ps(_mm_set1_ps(otherHeight), up), flat(other));
    RECON_ASSERT(_mm_movemask_ps(_mm_cmpeq_ps(UnkV_Splat0(current.m), UnkV_Splat0(current.m))) == 15,
                 "m_lookAt.X() == m_lookAt.X()", kPlayerFile, "UpdateFocus", 0x665);
    at<Unk_Vec4>(p, 0xfa0).m = result;
}

// Movement controller request selection. +0x10 and +0x20 are direction
// outputs [I], +0x50 is the float forwarded to the chosen action [V].
// @func 0x04ad700
bool sub_04ad700(Character* p)
{
    auto& controller = at<void*>(p, 0x1170);
    bool allow = !Unk_NetIsNetGame() && !slot<bool>(controller, 0x1e8);
    auto view = sub_074a020(at<I32>(p, 0x27d4));
    __m128 flat = _mm_blend_ps(forwardOf(view.m_rot.m), _mm_setzero_ps(), 0xa);
    __m128 fallback = forwardOf(p->m_boundFrame.GetLocatorWs().m_rot.m);
    alignas(16) U8 request[0x60] = {};
    auto& id = at<U32>(request, 0);
    auto& direction = at<Unk_Vec4>(request, 0x20);
    auto& flag = at<U8>(request, 0x30);
    auto& weight = at<float>(request, 0x50);
    id = 0x36423f26;
    direction.m = UnkV_NormalizeOr(flat, UnkV_Dot3(flat, flat), fallback);
    flag = 1;
    auto& interaction = at<void*>(p, 0x11a0);
    float input = at<float>(p, 0x28b4);
    float threshold = at<float>(p, 0x28bc);
    if ((interaction && slot<void*>(interaction, 0x40) &&
         at<int16_t>(slot<void*>(interaction, 0x40), 0x518) < 0) ||
        sub_0a7f180(p, 0x2fd87916) || sub_0a7f180(p, 0x9a3985af) || !(input > threshold))
        return slot<bool>(controller, 0xf0);
    StringId32 spawner = at<U32>(g_15f5110, 0x2e4);
    if (spawner && !g_15f5110[0x2ec] && sub_07a0730(Unk_GetLevelMgr(), spawner))
        return false;
    auto& state = at<void*>(p, 0x2640);
    if (state && slot<I32>(state, 0x18) == 14) {
        Unk_Vec4 dir = forwardOf(p->m_boundFrame.GetLocatorWs().m_rot.m);
        if (slot<bool>(controller, 0x30, &dir, 0x1ebddf1e, false, 1.f))
            return true;
    }
    bool alternate = slot<bool>(p, 0x950) && state && slot<I32>(state, 0x18) == 10;
    id = 0x187bb094;
    flag = 0;
    if (slot<bool>(controller, 0x150, request)) {
        I32 result = slot<I32>(controller, 0x70, request);
        if (result == 2 || result == 1)
            return result == 2;
        if (!sub_0472b10(&at<U8>(p, 0x2528))[0xce])
            slot<void>(at<void*>(p, 0x1088), 0x190);
        bool hasInteraction = slot<void*>(interaction, 0x40) != NULL;
        U32 action = hasInteraction ? slot<U32>(interaction, 0xe8)
                                    : (alternate ? 0xc7a5a705 : 0x7595906b);
        if (slot<bool>(controller, 0x30, &at<Unk_Vec4>(request, 0x10), action,
                       hasInteraction || allow, weight))
            return true;
    }
    id = 0xbafc218b;
    if (slot<bool>(controller, 0x150, request) &&
        slot<bool>(controller, 0x30, &direction, 0xed7b0bf9, true, weight))
        return true;
    id = 0xeba1df44;
    flag = 1;
    if (slot<bool>(controller, 0x150, request) && slot<bool>(controller, 0x278))
        return true;
    const auto& handle = at<Unk_ProcessHandle>(p, 0x1f60);
    auto* npc = sub_0095ba0(Unk_ProcessFromHandle(handle.m_pRec, handle.m_id));
    if (npc && slot<bool>(controller, 0x60, npc))
        return true;
    return slot<bool>(controller, 0xf0);
}

// Additional TU 482 functions. The current item can be a transient slot-8 override.
namespace {
inline void* playerSlots(void* player) { return at<void*>(player, 0x1088); }
inline void* equipped(void* player, I32 i)
{
    return slot<void*>(playerSlots(player), 0x108, i);
}
}

// [V] Network loadout has fifteen ordinary slots and three following records.
// +0x28 marks an active selection, +0x2c its index within a slot kind.
namespace {
struct Unk_PlayerLoadoutSlot {
    U32 id;
    I32 count;
    signed char levels[11];
    U8 pad_13;
    U32 field_14;
    I32 field_18;
    U8 pad_1c[8];
    U32 field_24;
    U8 active;
    U8 pad_29[3];
    I32 index;
};
static_assert(sizeof(Unk_PlayerLoadoutSlot) == 0x30, "slot size");
}

namespace {
inline Unk_GameHud* playerHud(Character* p)
{
    return &at<Unk_GameHud>(g_1512a10, size_t(at<U32>(p, 0x27d4)) * 0x5f0);
}
}

namespace {
// [V] Truncated half, flushing small magnitudes to zero and saturating at infinity.
inline void storeNavPosition(Unk_NavQuad906* block, __m128 pos)
{
    U32 bits[4];
    __builtin_memcpy(bits, &pos, sizeof(bits));
    for (U32 i = 0; i < 3; ++i) {
        U32 exponent = (bits[i] >> 23) & 255;
        U32 magnitude = exponent <= 112 ? 0 : exponent > 142 ? 0x7c00 :
                        ((exponent - 112) << 10) | ((bits[i] >> 13) & 0x3ff);
        at<U16>(block, 2 * i) = U16(((bits[i] >> 16) & 0x8000) | magnitude);
    }
}
inline void updatePlayerBlocker(Character* p, Unk_NavQuad906* block)
{
    auto& screen = at<U32>(p, 0x27d4);
    void* agent = at<void*>(p, 0x260);
    Unk_NavMesh* mesh = nullptr;
    if (agent && !at<U8>(&g_172db10[screen], 0x2d0) && g_15761d0[0x16e])
        mesh = sub_08990d0(&at<Unk_NavMeshHandle>(agent, 0x10));
    sub_08990b0(&at<Unk_NavMeshHandle>(block, 0x10), mesh);
    if (!mesh)
        return;
    auto& base = at<Locator>(mesh, 0x80);
    __m128 rotation = base.m_rot.m;
    __m128 delta = _mm_sub_ps(g_172db10[screen].m_loc.m_pos.m, base.m_pos.m);
    auto mask = [&]() { return at<U16>(block, 0x23) & 0x1200; };
    if (sub_0a7f180(p, 0xfa711f68)) {
        if (mask() != 0x1000)
            sub_08a8c70(block, 5, mesh);
        auto local = [&](const Unk_Vec4& v) {
            return UnkQ_InvRotate(base.m_rot.m, _mm_sub_ps(v.m, base.m_pos.m));
        };
        __m128 origin = local(p->m_boundFrame.GetLocatorWs().m_pos);
        __m128 eye = local(g_172db10[screen].m_loc.m_pos);
        storeNavPosition(block, origin);
        __m128 offset = _mm_blend_ps(_mm_sub_ps(eye, origin), _mm_setzero_ps(), 0xa);
        __m128 dir = UnkV_NormalizeOr(offset, UnkV_Dot3(offset, offset), _mm_setzero_ps());
        __m128 side = _mm_setr_ps(-dir[2], 0, dir[0], 0);
        __m128 width = _mm_set1_ps(0.35f);
        __m128 end = _mm_add_ps(offset, _mm_mul_ps(dir, width));
        __m128 edge = _mm_mul_ps(side, width);
        Unk_Vec4 points[4] = {_mm_sub_ps(_mm_setzero_ps(), side), side,
                              _mm_add_ps(end, edge), _mm_sub_ps(end, edge)};
        sub_08a8d20(block, points);
    } else if (mask() != 0x1200) {
        sub_08a8c70(block, 2, mesh);
    }
    if (at<U8>(block, 0x24) & 2) {
        at<float>(block, 0x28) = 0.45f;
        storeNavPosition(block, UnkQ_InvRotate(rotation, delta));
    }
}
}

// @func 0x0049c760
Unk_ProcessHandle sub_049c760(I32 screen)
{
    Locator pos = sub_074a020(screen);
    pos.m_pos.m = _mm_add_ps(pos.m_pos.m, _mm_setr_ps(0, -1, 0, -1));
    Locator view = sub_074a020(screen);
    view.m_pos.m = _mm_sub_ps(view.m_pos.m, UnkQ_Rotate(view.m_rot.m, _mm_setr_ps(0, 0, 1, 0)));
    U32 look = g_15e196c;
    if (auto* type = sub_0bee120(look)) {
        auto& deps = at<const void*>(type, 0x20);
        for (U32 i = 0; i < at<U32>(deps, 0); ++i) {
            if (!sub_07a0260(at<const Unk_LevelMgr*>(&g_1524a70, 0x48), at<const U32*>(deps, 8)[i])) {
                sub_0c84610(6);
                sub_0c84a70("Player dependent actor '%s not loaded -- cannot spawn player!\n", "");
                return {};
            }
        }
    }
    return sub_04ab440(screen, &pos, &view, look, sub_06bedd0(0xa4ddded4), nullptr,
                       nullptr, nullptr, -1, false, -1);
}

// @func 0x0049ce70
void sub_049ce70(Character* p)
{
    sub_04677c0(p);
    at<const uintptr_t*>(p, 0) = vt_14b95b0 + 2;
    auto field = [&](size_t offset) { return reinterpret_cast<U8*>(p) + offset; };
    auto clear = [&](size_t offset, size_t length) { __builtin_memset(field(offset), 0, length); };
    auto resetHandle = [&](size_t offset) {
        auto& h = at<Unk_ProcessHandle>(p, offset);
        h.m_pRec = nullptr;
        h.m_id = 0;
    };
    clear(0x101c, 20);
    sub_076e9c0(&at<Unk_SsAction>(p, 0x1038));
    clear(0x1060, 13);
    clear(0x1078, 0x98);
    clear(0x1138, 0xb0);
    clear(0x11ec, 16);
    clear(0x1200, 12);
    at<U32>(p, 0x1210) = at<U32>(p, 0x1218) = 0;
    resetHandle(0x1228);
    for (size_t base = 0x1240; base < 0x1340; base += 0x80) {
        at<void**>(p, base) = vt_14ba180 + 2;
        clear(base + 0x10, 17);
        resetHandle(base + 0x28);
        at<U8>(p, base + 0x38) = g_115ae20.m_value;
        at<I32>(p, base + 0x3c) = -1;
        at<U32>(p, base + 0x40) = 0;
        clear(base + 0x48, 16);
        at<U8>(p, base + 0x70) = 0;
    }
    at<U32>(p, 0x1340) = at<U32>(p, 0x1360) = at<U32>(p, 0x1368) = 0;
    at<U32>(p, 0x13b4) = at<U32>(p, 0x13bc) = 0;
    resetHandle(0x13c8);
    resetHandle(0x13d8);
    at<U64>(p, 0x13e8) = 0;
    at<U32>(p, 0x13f8) = 0;
    at<U16>(p, 0x1400) = (at<U16>(p, 0x1400) & 0xf807) | 0x200;
    clear(0x140c, 24);
    at<U32>(p, 0x1460) = at<U32>(p, 0x1468) = at<U32>(p, 0x146c) = 0;
    sub_07edb40(field(0x1478));
    at<U64>(p, 0x1480) = 0;
    for (size_t i = 0; i < 3; ++i)
        sub_0936f00(&at<Unk_CastJob>(p, 0x1490 + i * 0xe0));
    at<U32>(p, 0x1738) = at<U32>(p, 0x1740) = 0;
    resetHandle(0x1748);
    sub_0935bc0(&at<Unk_CastJob>(p, 0x1760));
    clear(0x1830, 12);
    resetHandle(0x1840);
    resetHandle(0x1858);
    at<U64>(p, 0x1868) = 0;
    at<U32>(p, 0x1898) = 0;
    sub_04d4e60(field(0x18a0));
    at<Unk_NetPredictor>(p, 0x1920).sub_0999950();
    resetHandle(0x1980);
    resetHandle(0x1990);
    at<U32>(p, 0x19a4) = 0;
    sub_05a7d50(field(0x19b0));
    at<U8>(p, 0x1ad0) = 0;
    at<U32>(p, 0x1ad4) = 0;
    sub_0936f00(&at<Unk_CastJob>(p, 0x1ae0));
    at<U32>(p, 0x1be4) = 0;
    clear(0x1c00, 16);
    at<U32>(p, 0x1c24) = at<U32>(p, 0x1c2c) = at<U32>(p, 0x1c34) = 0;
    clear(0x1c50, 16);
    clear(0x1c70, 16);
    clear(0x1c90, 16);
    at<U32>(p, 0x1ca4) = 0;
    sub_051eaa0(field(0x1cb0));
    at<U32>(p, 0x1e00) = 0;
    at<U8>(p, 0x1e18) = 0;
    sub_0566440(field(0x1e20));
    new (field(0x1e30)) Unk_14b8110;
    sub_076e9c0(&at<Unk_SsAction>(p, 0x22d0));
    at<U32>(p, 0x22f8) = 2;
    at<U32>(p, 0x2480) = 0;
    new (field(0x2490)) BoundFrame;
    new (field(0x24f0)) Unk_FeatureEdgeRef;
    at<U32>(p, 0x2520) = 0;
    sub_0471aa0(field(0x2528));
    sub_0936f00(&at<Unk_CastJob>(p, 0x26a0));
    at<U64>(p, 0x2778) = at<U64>(p, 0x2788) = 0;
    at<U32>(p, 0x2790) = at<U32>(p, 0x27b0) = at<U32>(p, 0x27b4) = 0;
    clear(0x27bc, 24);
    sub_057eb70(field(0x27e0));
    sub_0c7e9d0(&at<Unk_Allocator>(p, 0x29d0), nullptr);
    at<U64>(p, 0x2ad0) = 0;
    at<Unk_Vec4>(p, 0x2ae0).m = _mm_setr_ps(0, 0, 0, 1);
    at<U32>(p, 0x2af0) = 0;
    at<float>(p, 0x2b00) = -2.0f;
    sub_09e7720(&at<Unk_9e7760_State>(p, 0x2b10));
    for (size_t i = 0; i < 16; ++i)
        resetHandle(0x2b70 + 16 * i);
    sub_0936f00(&at<Unk_CastJob>(p, 0x2c70));
    clear(0x2d40, 5);
    for (size_t i = 0; i < 8; ++i)
        resetHandle(0x2d48 + 16 * i);
    at<U32>(p, 0x2dc8) = 0;
    at<I32>(p, 0x2dcc) = -1;
    sub_00325d0(field(0x2dd0));
    clear(0x2de0, 6);
    at<U32>(p, 0x2de8) = at<U32>(p, 0x2dec) = 0;
    at<float>(p, 0x2df0) = 0.2f;
    at<float>(p, 0x2df4) = at<float>(p, 0x2df8) = -2.0f;
    at<U32>(p, 0x2dfc) = 150;
    at<U32>(p, 0x2e00) = at<U32>(p, 0x2e04) = 18000;
    at<U64>(p, 0x2e30) = 0;
    clear(0x1110, 40);
    at<U32>(p, 0x13c) = 40;
    at<U32>(p, 0x27cc) = 0;
    clear(0x1c60, 32);
}

// @func 0x0049d6b0
void sub_049d6b0(Character* p, const void* args)
{
    auto init = [&](size_t offset, void* ctrl) {
        at<void*>(p, offset) = ctrl;
        slot<void>(ctrl, 0x10, p, at<void*>(p, 0x1e28));
    };
    init(0x1078, sub_0541b90(at<I32>(p, 0x27d4)));
    at<void*>(p, 0x11c0) = sub_0459a50();
    slot<void>(at<void*>(p, 0x11c0), 0x30, p, at<void*>(args, 0x48));
    init(0x10f8, sub_04c7b70());
    at<void*>(p, 0x1088) = sub_054ed60();
    slot<void>(at<void*>(p, 0x1088), 0x30, p, at<void*>(args, 0x40));
    init(0x1108, sub_057be70());
    init(0x1090, sub_0510da0());
    init(0x1098, sub_04d2e30());
    init(0x10a8, sub_0566990());
    init(0x10a0, sub_044c820());
    init(0x1080, sub_04ba080());
    slot<void>(&at<U8>(at<void*>(p, 0x1080), 0x128), 0x28, handleOf(p), 0);
    init(0x10c8, sub_059e3f0());
    at<void*>(p, 0x10b0) = sub_07eef50();
    slot<void>(at<void*>(p, 0x10b0), 0x10, p, g_15f5110[0x2f4]);
    at<void*>(p, 0x10b8) = sub_0066cb0();
    slot<void>(at<void*>(p, 0x10b8), 0x10, p);
    at<void*>(p, 0x10c0) = sub_005e810();
    slot<void>(at<void*>(p, 0x10c0), 0x10, p);
    init(0x1170, sub_05fc550());
    init(0x1178, sub_05bc210());
    init(0x10d8, sub_04c1320());
    init(0x10e8, sub_04d8380());
    init(0x1100, sub_053f5f0());
    init(0x1138, sub_0479070());
    init(0x1140, sub_04486e0());
    init(0x10e0, sub_046f190());
    if (at<U8>(sub_049dc90(p), 4))
        init(0x10f0, sub_0521580());
    init(0x1150, sub_0455860());
    init(0x1160, sub_05424b0());
    init(0x1168, sub_0489fe0());
    init(0x1180, sub_04c98f0());
    init(0x11a0, sub_043d980());
    init(0x11a8, sub_04c6d60());
    init(0x11b0, sub_04ba6b0());
    init(0x1188, sub_04d7360());
    init(0x1190, sub_051fb30());
    init(0x1198, sub_0444e80());
    init(0x11b8, sub_04c8870());
    init(0x11c8, sub_04d0130());
    init(0x11d0, sub_0544630());
    init(0x11d8, sub_0514bb0());
    init(0x11e0, sub_04399a0());
    if (Unk_NetIsNetGame()) {
        init(0x1148, sub_04db7b0());
        init(0x1158, sub_04db8b0());
    }
}

// @func 0x004a0c00
void sub_04a0c00(Character* p, void* out, U64 value)
{
    auto* item = (Process*)equipped(p, 7);
    if (item && g_15f5110[0x58]) {
        Unk_BoxedValue empty = {}, result;
        sub_0a71ca0(&result, nullptr, 0, 0xb1e5fa22, item->m_pHandle, item->field_8c,
                    &empty, &empty, &empty, &empty);
        if (result.m_type && U8(result.m_value)) {
            at<U64>(out, 0x28) = 0x41c800003e860a92ull;
            at<Locator>(out, 0) = g_172db10[at<U32>(p, 0x27d4)].m_loc;
            at<U64>(out, 0x20) = value;
            return;
        }
    }
    sub_046a640(p, out, value);
}

// @func 0x004a1160
void* sub_04a1160(Character* p)
{
    if (void* item = equipped(p, 8))
        return item;
    return slot<void*>(playerSlots(p), 0x110);
}

// @func 0x004a11a0
void* sub_04a11a0(Character* p)
{
    if (void* item = equipped(p, 8))
        return item;
    void* slots = playerSlots(p);
    // The slot +0x108 pointer is loaded before slot +0x90 is called.
    const auto get = slotFn<void* (*)(void*, I32)>(slots, 0x108);
    return get(slots, slot<I32>(slots, 0x90));
}

// @func 0x004a12a0
void* sub_04a12a0(Character* p, I32 index)
{
    return equipped(p, index);
}

// @func 0x004a12c0
I32 sub_04a12c0(Character* p)
{
    void* item = slot<void*>(p, 0x718);
    return item ? sub_06c1220(item) : -1;
}

// @func 0x004a12f0
U32 sub_04a12f0(Character* p)
{
    void* item = slot<void*>(p, 0x718);
    return item ? sub_06c11b0(item) : 0;
}

// @func 0x004a1310
void* sub_04a1310(Character* p)
{
    void* item = slot<void*>(p, 0x718);
    return item ? sub_06c1070(item) : nullptr;
}

// @func 0x004a1330
bool sub_04a1330(Process* p, U32 id, U32)
{
    void* item = slot<void*>(playerSlots(p), 0x118, id);
    return item && sub_06c1220(item) != 2;
}

// @func 0x004a1360
bool sub_04a1360(Process* p, U32 id)
{
    if (id && g_151dbf8.sub_038d7c0(0x5c514121, id, Unk_NetHandleOf(p), 0, nullptr))
        return false;
    if (U32 type = sub_06c3fc0(id))
        id = type;
    return !slot<bool>(at<void*>(p, 0x11c0), 0xe8, id);
}

// @func 0x004a13f0
bool sub_04a13f0(Character* p)
{
    return !slot<bool>(at<void*>(p, 0x11c0), 0xf0, 0);
}

// @func 0x004a1490
void sub_04a1490(Character* p, I32 mode)
{
    void* slots = playerSlots(p);
    if (mode) {
        if (slots)
            slot<void>(slots, 0x68, -1, mode == 1);
    } else if (slots) {
        slot<void>(slots, 0x388, 0.0f);
    }
}

// @func 0x004a2350
I32 sub_04a2350(Character* p, Unk_ProcessSpawnInfo* info)
{
    float defaultValue = Unk_NetIsNetGame() ? 100000.0f : 5.6f;
    sub_0bcbaa0(&at<float>(g_15f5110, 0x144), &defaultValue);
    const U32 unset = 0xc0000000;
    at<U32>(p, 0x11ec) = unset;
    at<Unk_ProcessHandle>(p, 0x11f0) = {};
    at<U32>(p, 0x490) = 4;
    at<float>(p, 0x2784) = 1.0f;
    auto* scale = ::operator new(16);
    at<void**>(scale, 0) = vt_14ba1b8 + 2;
    at<float>(scale, 8) = 1.0f;
    at<U32>(scale, 12) = 0;
    at<void*>(p, 0x27c0) = scale;
    at<U32>(p, 0x2dcc) = g_15204e0;
    at<U32>(p, 0x1210) = at<U32>(p, 0x1898) = at<U32>(p, 0x1068) = unset;
    at<U8>(p, 0x13a9) = at<U8>(p, 0x1e24) = at<U8>(p, 0x1e1c) = 0;
    at<U32>(p, 0x1204) = at<U32>(p, 0x1200) = at<U32>(p, 0x1e00) = 0;
    at<U32>(p, 0x1ad4) = at<U32>(p, 0x1e10) = 0;
    at<U32>(p, 0x2df4) = at<U32>(p, 0x2df8) = unset;
    at<U32>(p, 0x2dfc) = 180;
    at<U32>(p, 0x2e00) = 18000;
    at<U32>(p, 0x2e04) = 36000;
    at<U32>(p, 0x2790) = 0;
    __builtin_memset(&at<U8>(p, 0x2468), 0, 24);
    at<I32>(p, 0x2798) = at<I32>(p, 0x27a4) = -3;
    at<I32>(p, 0x279c) = at<I32>(p, 0x27a8) = 0;
    at<I32>(p, 0x27ac) = -1;
    at<I32>(p, 0x27b0) = at<I32>(p, 0x27b8) = 0;
    auto* args = at<void*>(info, 0x28);
    at<U32>(p, 0x19a4) = at<U32>(p, 0x1bb0) = 0;
    at<U8>(p, 0x19a0) = at<U8>(p, 0x120c) = 0;
    at<U32>(p, 0x1364) = at<U32>(p, 0x1368) = 0;
    at<U32>(p, 0x1c30) = at<U32>(p, 0x1c34) = 0;
    __builtin_memset(&at<U8>(p, 0x1c40), 0, 32);
    at<U32>(p, 0x1020) = at<U32>(sub_0a74fc0(), 0x10);
    at<U32>(p, 0x1024) = at<U32>(p, 0x1028) = at<U32>(p, 0x102c) = unset;
    auto& flags = at<U16>(p, 0x1400);
    flags = (flags & ~4) | ((at<U8>(args, 0x5c) & 1) << 2);
    at<U32>(p, 0x13ac) = at<U32>(args, 0x50);
    auto& screen = at<U32>(p, 0x27d4);
    screen = at<U32>(args, 0x58);
    at<U8>(p, 0x1344) = 0;
    at<U32>(p, 0x1460) = 0;
    sub_07be240(0.3f, 1, &at<Unk_PlayerJoypad>(p, 0x1cb0), screen ? 3 : 2, screen);
    sub_074dc40(sub_0748060(screen), g_15e19d5);
    g_15e19d5 = 0;
    at<void*>(p, 0xb0) = &at<U8>(g_156a480, 0x90);
    at<U32>(p, 0x2794) = 0;
    sub_07c1f20(p, 0);
    slot<void>(p, 0x3b8, sub_0062a50());
    at<U8>(p, 0x42) |= 2;
    p->sub_07cdd90(*at<const Locator*>(info, 0x20));
    auto& sequencer = at<PlayerMoveSequencer*>(p, 0x1e28);
    sequencer = new PlayerMoveSequencer;
    at<float>(p, 0x121c) = 1;
    at<U32>(p, 0x1218) = 0;
    at<U32>(p, 0x2520) = unset;
    at<void*>(p, 0x2788) = sub_02794f0(p);
    I32 status = static_cast<PlayerBase*>(p)->PlayerBase::vf_60(info);
    if (status > 0)
        return status;
    if (auto* object = sub_07dea90(p))
        at<U32>(object, 0x178) = 1;
    at<U32>(p, 0x144) = (at<U32>(p, 0x144) & ~0x1000000) | (Unk_NetIsNetGame() ? 0 : 0x1000000);
    g_15f5110[0x2fc] = slot<U32>(p, 0x270) == 0x2a1b252c;
    g_15f5110[0x2fd] = slot<U32>(p, 0x260) == 0x8f101c32 || slot<U32>(p, 0x260) == 0x049353c2;
    at<U8>(p, 0x42) |= 4;
    Unk_AnimFadeParams fade;
    alignas(16) U8 storage[sizeof(BoundFrame)];
    auto* blank = reinterpret_cast<BoundFrame*>(storage);
    sub_0a7b8e0(blank);
    fade.m_apRef = *blank;
    fade.m_a0 = fade.m_a4 = fade.m_a8 = 0;
    fade.m_c8 = 1;
    fade.m_hasApRef = 0;
    auto* source = static_cast<Unk_AnimTreeKeySource*>(sub_09fa7c0(sub_07dcc00(p)));
    U32 key = at<U32>(sub_09fa7c0(sub_07dcc00(p)), 0x98);
    auto* record = sub_09b4c20(source, key);
    sub_09fd450(sub_09fad80(sub_07dcc00(p)), record, &fade);
    at<Unk_ProcessHandle>(p, 0x22d0) = handleOf(p);
    sub_076e9f0(&at<Unk_SsAction>(p, 0x22d0));
    sequencer->sub_07f34f0(p, 5, 16, 0x500, 16);
    sequencer->sub_07f4480(3, 3);
    sub_07e0830(p, 3);
    sub_07e27a0(p, new Unk_Targetable(p));
    auto* spots = static_cast<Unk_Targetable*>(sub_07e27b0(p));
    const U32 ids[] = {0x4f62cd9d, 0x9c4fb3b0, 0x1ec37151, 0xf23d57ff,
                       0xc7ccd918, 0xce0d66d3, 0xbed82340};
    for (U32 i = 0; i < 7; ++i) {
        Unk_TargetSpot spot;
        spot.m_attachIdx = FindAttachPoint(p, ids[i]);
        spots->AddSpot(i, spot);
    }
    at<Unk_14b8110>(p, 0x1e30).Unk_14b8110::vf_100(p);
    const auto* collision = LookupPointer(Unk_NetIsNetGame() ? 0xcc7f36e6 : 0x8e44e12c);
    RECON_ASSERT(collision, "pCharacterCollision != 0", kPlayerFile, "Init", 0x931);
    at<const void*>(p, 0x22b0) = collision;
    if (auto* block = sub_08879e0(&g_167b450, p, 2, 0)) {
        at<U8>(block, 0x20) = sub_0062a50();
        at<U32>(block, 0x18) = p->field_8c;
        at<U32>(block, 0x23) |= 0x18000;
        SetNavBlocker(p, block);
    }
    if (auto* block = sub_08879e0(&g_167b450, p, 2, 0)) {
        sub_08990b0(&at<Unk_NavMeshHandle>(block, 0x10), nullptr);
        at<void*>(p, 0x2778) = block;
    }
    if (auto* block = sub_08879e0(&g_167b450, p, 5, 0)) {
        at<U8>(block, 0x20) = sub_0062a50();
        at<U32>(block, 0x18) = p->field_8c;
        at<U8>(block, 0x25) &= ~1;
        sub_08990b0(&at<Unk_NavMeshHandle>(block, 0x10), nullptr);
        at<void*>(p, 0x6d8) = block;
    }
    slot<void>(p, 0x930);
    sub_07bec40(p, 0);
    at<U16>(p, 0x1018) = 1;
    slot<void>(p, 0xb98);
    at<Unk_Vec4>(p, 0xfb0) = at<Unk_Vec4>(p, 0xfa0);
    sub_04a1040(p);
    slot<void>(p, 0x198, 1.0f);
    at<U32>(p, 0x27d0) = slot<U32>(p, 0x270) == 0x2a1b252c ? 0x26665a1d :
                          slot<U32>(p, 0x270) == 0xcb9a8a3d ? 0x031e3475 :
                          slot<U32>(p, 0x270) == 0xbd3be73a ? 0x982ba0de : 0x234be76d;
    auto* settings = sub_049dc90(p);
    for (U32 i = 0; i < 3; ++i)
        at<U32>(p, 0x22bc + 4*i) = at<U32>(settings, 0xc + 4*i);
    if (U32 overlay = at<U32>(sub_049dc90(p), 0x28))
        at<Unk_AnimOverlays*>(sub_07dcc00(p), 0x48)->sub_09ee180(overlay, false);
    auto& controller = at<void*>(p, 0x10d0);
    controller = at<U8>(sub_049dc90(p), 5) ? sub_049aef0() : sub_049af60();
    bool enable = slot<U32>(p, 0x270) != 0x2a1b252c && !Unk_NetIsNetGame();
    slot<void>(controller, 0, sub_07dcc00(p), p, enable);
    sub_049d6b0(p, args);
    if (U32 value = at<U32>(p, 0x728))
        slot<void>(&at<U8>(at<void*>(p, 0x1080), 0x128), 0x40, value);
    sub_0a802f0(p, 0xcde4b742);
    slot<void>(p, 0x3b8, sub_0062a50());
    at<U32>(p, 0x13e8) = at<U32>(p, 0x1074) = at<U32>(p, 0x136c) = 0;
    at<Unk_ProcessHandle>(p, 0x1228) = {};
    at<U32>(p, 0x146c) = at<U32>(p, 0x173c) = 0;
    g_158a9a4[screen] = 0;
    at<U8>(p, 0x1370) = 1;
    at<U8>(p, 0x1371) = at<U8>(p, 0x1372) = 0;
    at<U32>(p, 0x1374) = at<U32>(p, 0x13b0) = at<U32>(p, 0x13b4) = 0;
    at<U8>(p, 0x13b8) = 0;
    at<U32>(p, 0x13bc) = at<U32>(p, 0x1208) = 0;
    at<Unk_ProcessHandle>(p, 0x13c8) = {};
    at<Unk_ProcessHandle>(p, 0x13d8) = {};
    at<U32>(p, 0x13f0) = at<U32>(p, 0x13f4) = 0;
    at<U64>(p, 0x1480) = 0;
    at<U32>(p, 0x1740) = at<U32>(p, 0x2480) = 0;
    at<U8>(p, 0x13a8) = 0;
    at<U32>(p, 0x13a4) = 0;
    at<U32>(p, 0x1064) = frame(p);
    at<U32>(p, 0x1360) = 0;
    Unk_Mat33 rotation;
    sub_0c73850(&rotation, at<const Locator*>(info, 0x20)->m_rot);
    at<Unk_Mat33>(p, 0x1378) = rotation;
    at<U32>(p, 0x27bc) = unset;
    at<Unk_Vec4>(p, 0x1350) = p->m_boundFrame.GetLocatorWs().m_pos;
    at<float>(p, 0x1070) = p->m_boundFrame.GetLocatorWs().m_pos.m[1];
    auto* region = static_cast<Unk_07fde00*>(::operator new(0x40));
    sub_07fde00(region, slot<U32>(p, 0x460), true);
    sub_07dea80(p, static_cast<void*>(region));

    // Place the player on the ground, retaining the horizontal heading.
    Unk_Vec4 start = _mm_add_ps(p->m_boundFrame.GetLocatorWs().m_pos.m, _mm_setr_ps(0, .75f, 0, .75f));
    __m128 end = _mm_add_ps(start.m, _mm_setr_ps(0, -1, 0, -1));
    sub_0923d00("", 0, "");
    Unk_Vec4 dir = _mm_sub_ps(end, start.m);
    Unk_ProbeFilter28 filter = {};
    filter.m_layers = 0x10001a;
    float t = _SimpleProbe(&start, &dir, nullptr, &filter, .5f, false, 0, 0);
    if (t >= 0) {
        __m128 hit = _mm_add_ps(start.m, _mm_mul_ps(_mm_set1_ps(t), _mm_sub_ps(end, start.m)));
        p->sub_07cde20(_mm_add_ps(hit, _mm_setr_ps(0, -.5f, 0, -.5f)));
    }
    auto forward = [&]() {
        return UnkQ_Rotate(p->m_boundFrame.GetLocatorWs().m_rot.m, _mm_setr_ps(0, 0, 1, 0));
    };
    __m128 flat = _mm_blend_ps(forward(), _mm_setzero_ps(), 2);
    Unk_Vec4 heading = UnkV_NormalizeOr(flat, UnkV_Dot3(flat, flat), _mm_setr_ps(1, 0, 0, 0));
    p->sub_07cded0(sub_0c6e230(heading, _mm_setr_ps(0, 1, 0, 0), true));
    at<U32>(p, 0x101c) = at<U32>(p, 0x13f8) = at<U32>(p, 0x13ec) = 0;

    // The network tracker and the local inventory expose the same three modifiers.
    const void* defaults = LookupPointer(at<U32>(p, 0x13ac));
    alignas(16) U8 health[0x50] = {};
    at<I32>(health, 8) = 1;
    at<I32>(health, 0x14) = at<I32>(defaults, 0);
    auto* tracker = Unk_NetIsNetGame() ? sub_03f42e0(g_15d5d40, p) : nullptr;
    auto modifier = [&](U32 id, float base) {
        return tracker ? sub_0389290(tracker, id, base, nullptr)
                       : slot<float>(at<void*>(p, 0x11c0), 0x258, id, base);
    };
    at<I32>(health, 0x18) = I32(__builtin_floorf(modifier(0x98b1c268, 0.0f)));
    at<float>(health, 0x34) = at<float>(defaults, 0x44) * modifier(0x774d2d72, 1);
    at<float>(health, 0x38) = at<float>(defaults, 0x40) * modifier(0x6a01517b, 1);
    I32 maximum = at<I32>(health, 0x14) + at<I32>(health, 0x18);
    at<I32>(health, 4) = maximum;
    at<I32>(health, 0xc) = at<I32>(args, 0x54) == -1 ? maximum : at<I32>(args, 0x54);
    health[0] = g_15198f8.sub_00727f0() == 0;
    at<float>(health, 0x30) = float(at<I32>(defaults, 0x3c));
    at<U32>(health, 0x24) = at<U32>(defaults, 0x38);
    at<U32>(health, 0x2c) = at<U32>(defaults, 0x34);
    at<U32>(health, 0x28) = at<U32>(defaults, 0x30);
    at<U32>(health, 0x3c) = at<U32>(defaults, 0x48);
    at<U32>(health, 0x40) = at<U32>(defaults, 0x4c);
    at<I32>(health, 0x10) = Unk_NetIsNetGame() ? maximum : at<I32>(defaults, 4);
    slot<void>(at<void*>(p, 0x3e8), 0x10, health);
    sub_0610870(playerHud(p), true);
    at<Unk_TargetManager>(g_1512a18, size_t(screen) * 0x43a0).sub_04b4350();
    at<U32>(p, 0x13e8) = at<U32>(p, 0x1074) = at<U32>(p, 0x1060) = 0;
    at<U8>(p, 0x1850) = 0;
    slot<void>(p, 0x3c0, slot<U32>(p, 0x270) == 0x2a1b252c ? 0xd0e4932a : 0x0bd07594, 0x2e137874);
    auto* fullBody = new Unk_14b89f8(p);
    at<Unk_14b89f8*>(p, 0x1110) = fullBody;
    slot<void>(static_cast<MoveActionController*>(fullBody), 0x10, p, sequencer);
    at<Unk_14b8960*>(p, 0x1118) = new Unk_14b8960(p, 0x090b11af);
    at<Unk_14b8960*>(p, 0x1120) = new Unk_14b8960(p, 0x0dca0c18);
    if (slot<bool>(g_156a488, 0x50))
        at<Unk_14b8960*>(p, 0x1128) = new Unk_14b8960(p, 0x00892ac1);
    at<U32>(p, 0x1280) = 0;
    at<U32>(p, 0x1300) = 1;
    at<U32>(p, 0x1340) = unset;
    const auto* view = at<const Locator*>(args, 0x38);
    Locator camera = view ? *view : sub_074a020(screen);
    sub_028c9c0(screen, &camera);
    auto* bodies = new Unk_FeatureBodyList;
    bodies->m_size = bodies->m_maxSize = 0;
    bodies->field_28 = 0;
    bodies->m_pHandles = nullptr;
    at<Unk_FeatureBodyList*>(p, 0x1e08) = bodies;
    sub_06e3960(bodies, Unk_NetIsNetGame() ? 256 : 512);
    slot<void>(g_1520380[screen], 0x10);
    at<Unk_Vec4>(p, 0x1450).m = forward();
    at<Unk_Vec4>(p, 0x1430).m = forward();
    at<U8>(p, 0x1440) = 0;
    at<U64>(p, 0x1730) = 0xbf800000;
    sub_0a35b40(g_172e520, 0, 0, false);
    auto pos = p->m_boundFrame.GetLocatorWs().m_pos;
    sub_0736b40(screen, reinterpret_cast<const float*>(&pos));
    at<float>(p, 0x1870) = 0;
    at<Unk_Vec4>(p, 0x1880).m = _mm_setzero_ps();
    at<U8>(p, 0x1894) = 0;
    sub_04d4ed0(&at<U8>(p, 0x18a0));
    sub_0a34730(g_172e520, 0, true, false);
    Unk_Vec4 bounds = _mm_setr_ps(-85, 85, 45, -15);
    slot<void>(p, 0x770, &bounds);
    const U32 playerIds[] = {0xcde4b742, 0x5275a270};
    sub_0a802f0(p, playerIds[screen]);
    auto& anim = at<void*>(p, 0x2788);
    slot<void>(anim, 0x10, sub_07dcc00(p));
    settings = sub_049dc90(p);
    slot<void>(anim, 0x98, Unk_NetIsNetGame() ? 0 : at<U32>(settings, 0));
    at<Unk_NetPredictor>(p, 0x1920).sub_0999970();
    g_15f5110[0x174] = 0;
    U8 disabled = 0, enabled = 1;
    I32 zero = 0;
    U32 none = 0;
    sub_0bcb980(g_15f5110 + 0x175, &disabled);
    sub_0bca420(0x92950534, g_15f5110 + 0x175, &disabled, 100, &zero, 1);
    sub_0bcb980(g_15f5110 + 0x2ff, &enabled);
    sub_0bcba40(&at<I32>(g_15f5110, 0x320), &zero);
    sub_0bcba40(&at<I32>(g_15f5110, 0x324), &zero);
    sub_0bcbce0(&at<U32>(g_15f5110, 0x32c), &none);
    sub_0bcbce0(&at<U32>(g_15f5110, 0x33c), &none);
    sub_07e27c0(p, true);

    // Register in both animation lists under the manager lock.
    auto* lock = &at<int64_t>(g_172ad80, 0x2a30);
    Unk_SpinLockAcquire(lock);
    U32 index = at<U32>(g_172ad80, 0x2a0c)++;
    at<Unk_ProcessHandle>(g_172ad80, 0x2018 + 0x50 * index) = handleOf(p);
    index = at<U32>(g_172ad80, 0x2a10)++;
    at<Unk_ProcessHandle>(g_172ad80, 0x2028 + 0x50 * index) = handleOf(p);
    Unk_SpinLockRelease(lock);
    auto* probe = static_cast<PlayerProbe::State*>(::operator new(0x1d0));
    sub_04ee370(probe, p, screen);
    at<PlayerProbe::State*>(p, 0x1868) = probe;
    sub_0566820(&at<U8>(p, 0x1e20), p);
    at<U8>(p, 0x2780) = 0;
    sub_05a7dc0(&at<U8>(p, 0x19b0), at<float>(LookupPointer(0xcb42b14b), 0));
    sub_02995d0(screen);
    at<U32>(p, 0x11e8) = 0;
    status = static_cast<PlayerBase*>(p)->sub_046c8f0();
    at<Unk_Vec4>(p, 0x2ae0) = at<Unk_Vec4>(p, 0x120);
    at<U32>(p, 0x2af0) = 0;
    sub_04a41e0(p, 0);
    slot<void>(anim, 0);
    sub_04a4420(p, true);
    if (at<U8>(sub_049dc90(p), 0x24))
        at<U16>(at<void*>(sub_07dea90(p), 0x20), 0x20) = 0;
    at<Locator>(p, 0x2e10) = p->m_boundFrame.GetLocatorWs();
    g_15e19a0[screen] = handleOf(p);
    sub_04a1600(p);
    sub_04a4980(p);
    sub_0610df0(playerHud(p));
    float factor = at<float>(sub_049dc90(p), 0x10);
    at<float>(p, 0x28bc) = factor * at<float>(sub_049dc90(p), 8);
    if (at<I32>(p, 0x574) == -1)
        at<I32>(p, 0x574) = sub_0a35f40(g_172e520, -1);
    if (at<U32>(&g_15198f8, 0x28) == unset)
        at<U32>(&g_15198f8, 0x28) = frame(GetContextProcess());
    return status;
}

// @func 0x004a55e0
bool sub_04a55e0(Character* p)
{
    void* item = slot<void*>(p, 0x718);
    return item ? sub_06c13d0(item) : false;
}

// @func 0x004a5600
bool sub_04a5600(Character* p)
{
    void* item = slot<void*>(p, 0x720);
    return item ? sub_06c13d0(item) : false;
}

// @func 0x004a56a0
bool sub_04a56a0(Character* p)
{
    if (g_15f5110[2])
        return true;
    g_15f5110[0x139] = 1;
    sub_09fa7a0(sub_07dcc00(p));
    I32 value = 0;
    sub_04f4990(g_15eed78, &value, 0xabd1d0c8);
    auto* pad = &at<Unk_PlayerJoypad>(p, 0x1cb0);
    if (sub_07be4e0(pad, 0x152af70, false) && playerSlots(p) && slot<bool>(playerSlots(p), 0x2f8))
        slot<void>(playerSlots(p), 0x328);
    slot<void*>(playerSlots(p), 0x110);
    if (sub_04a5810(p) || slot<bool>(p, 0x3d8) || slot<bool>(p, 0xb68))
        return false;
    U32 id = at<U32>(g_15f5110, 0x2e4);
    if (id && !g_15f5110[0x2ec] && sub_07a0730(g_1524a70.field_48, id))
        return false;
    return sub_07be4e0(pad, 0xe83a8507, false) && slot<bool>(playerSlots(p), 0x2b8)
        && slot<bool>(at<void*>(p, 0x10a8), 0x88);
}

// @func 0x004a5c40
bool sub_04a5c40(Character* p, I32 index)
{
    if (slot<I32>(playerSlots(p), 0x88) == index) {
        slot<void>(playerSlots(p), 0x1a8);
        return true;
    }
    return slot<bool>(playerSlots(p), 0x58, index, 0);
}

// @func 0x004a5c90 sym=_Z11sub_04a5c90P9Characterb
bool sub_04a5c90_result(Character* p, bool allowNext)
{
    if ((!at<float>(at<void*>(&g_1524a70, 0x18), 0x60) && !at<U8>(&g_1568970, 0x1a)) ||
        g_15f5110[0xb8])
        return false;
    auto* action = at<MoveActionController*>(p, 0x11c0)->sub_07f4f20(1, false);
    if ((action && (at<U32>(action, 0x18) | 1) != 3) || sub_04a5810(p) ||
        slot<bool>(p, 0x3d8) || slot<bool>(p, 0xb68))
        return false;
    auto pressed = [&](U32 id) {
        return sub_07be4e0(&at<Unk_PlayerJoypad>(p, 0x1cb0), id, false);
    };
    auto sound = [&](bool next) {
        alignas(16) U8 info[0x220];
        auto* sfx = reinterpret_cast<Unk_SfxSpawnInfo*>(info);
        sub_0702e10(sfx, next ? 0x1a920368 : 0x9658bf3a, handleOf(p), 0, 0x658ac43c, 3);
        sub_0a80bb0(sfx, nullptr);
    };
    auto now = []() { return at<U32>(sub_0a74fc0(), 0x10); };
    auto& stamp = at<U32>(p, 0x2790);
    auto& current = at<I32>(p, 0x2798);
    auto& offset = at<I32>(p, 0x279c);
    auto& selected = at<I32>(p, 0x27a4);
    auto& delta = at<I32>(p, 0x27a8);
    bool alt = pressed(0xe83a8507);
    const auto* hud = g_15ff120 + size_t(at<U32>(p, 0x27d4)) * 0x5f0;
    bool blocked = hud[0x10] || hud[0x11];
    bool busy = slot<bool>(at<void*>(p, 0x1178), 0x58);
    slot<void*>(p, 0x720);
    at<I32>(p, 0x27ac) = -1;
    bool previous = pressed(0x2ac6eb47) && !blocked;
    if (previous || (pressed(0x8bb01e6f) && !blocked && allowNext &&
                     !sub_0a7f180(p, 0x06074763) && g_15f5110[0x2ff])) {
        if (previous || !busy) {
            sound(!previous);
            current = selected = slot<I32>(playerSlots(p), previous ? 0x198 : 0x1a0, alt);
            if (current >= 0)
                stamp = now();
            if (previous || current != 6)
                offset = delta = 0;
        }
    } else {
        bool left = pressed(0x09de40d4) && !blocked && !sub_0a7f180(p, 0x06074763);
        if (left || (pressed(0xdefdec3a) && !blocked && !sub_0a7f180(p, 0x06074763))) {
            if (busy) {
                stamp = now();
            } else {
                I32 next = offset + (left ? -1 : 1);
                if (left && next < -3)
                    next = -3;
                if (!left && next > 3)
                    next = 3;
                if (!next)
                    next = left ? -1 : 1;
                if (slot<bool>(playerSlots(p), 0x3f8, next)) {
                    delta = offset = next;
                    slot<void>(playerSlots(p), 0x3f0, next, 0);
                }
                sound(!left);
                if (delta)
                    stamp = now();
                current = selected = -3;
            }
        } else {
            if (stamp && I32(now() - stamp) >= 450) {
                if (current >= 0) {
                    current = selected = -3;
                    stamp = 0;
                } else if (offset) {
                    offset = delta = 0;
                    stamp = 0;
                }
            }
            if (pressed(0x0152af70)) {
                auto* item = slot<ProcessWeaponBase*>(playerSlots(p), 0x110);
                I32 target = -1;
                if (!item)
                    target = slot<I32>(playerSlots(p), 0x168);
                else if (!item->sub_06c1630()) {
                    if (sub_06c0f30(item) == 0x9d6d748c)
                        target = slot<I32>(playerSlots(p), 0x160, 0);
                    else if (sub_06c0f30(item) != 0x95578cb4)
                        target = slot<I32>(playerSlots(p), 0x168);
                }
                if (target >= 0) {
                    if (slot<I32>(playerSlots(p), 0x90) != -1)
                        slot<void>(playerSlots(p), 0x1b8);
                    bool changed = slot<bool>(playerSlots(p), 0x58, target, 1);
                    sub_04a62c0(p);
                    if (changed) {
                        sub_04f4bd0(g_15eed78, 1, 0x7e3feb22, 0);
                        alignas(16) U8 info[0x220];
                        sub_07033f0(info, g_15e1968, 0);
                        sub_0a80bb0(reinterpret_cast<Unk_SfxSpawnInfo*>(info), nullptr);
                    }
                    return changed;
                }
            }
        }
    }
    sub_04a62c0(p);
    return false;
}

// @func 0x004a62c0
void sub_04a62c0(Character* p)
{
    if (!sub_07be4e0(&at<Unk_PlayerJoypad>(p, 0x1cb0), 0xbb30340, false))
        return;
    auto* item = static_cast<Process*>(equipped(p, 7));
    if (!item)
        return;
    Unk_BoxedValue result = query(handleOf(item), 0xb1e5fa22);
    if (result.m_type)
        query(handleOf(item), U8(result.m_value) ? 0xd935c371 : 0xf94e2f06);
}

// @func 0x004a6e40
void sub_04a6e40(Character* p)
{
    if (auto* state = sub_0a7dd80(p))
        slot<void>(state, 0x40);
    p->Character::vf_348();
    auto validate = [&]() {
        if (g_1524d10[0x50])
            ValidateJointCache(at<void*>(sub_07dcc00(p), 0x18));
    };
    validate();
    at<PlayerMoveSequencer*>(p, 0x1e28)->sub_07f3f20(3);
    auto pos = at<Unk_NdPlayerCollision>(p, 0x1e30).sub_07fb320(false).m_pos;
    {
        ScopedTempAllocator temp("", 0, "");
        auto& controller = at<void*>(p, 0x10b0);
        slot<void>(controller, 0x30);
        slot<void>(controller, 0x90, 0.2f);
        at<U8>(p, 0x1f96) = slot<bool>(controller, 0xa8);
        slot<void>(controller, 0x20, &pos, at<void*>(p, 0x1fa0));
        slot<void>(controller, 0x38);
        if (auto* ctrl = at<void*>(p, 0x11a8))
            slot<void>(ctrl, 0x58);
        if (auto* ctrl = at<void*>(p, 0x1148))
            slot<void>(ctrl, 0x58);
    }
    slot<void>(at<void*>(p, 0x10b8), 0x18);
    float amount = at<float>(sub_0472b10(&at<U8>(p, 0x2528)), 0x68);
    void* item = slot<void*>(playerSlots(p), 0x110);
    bool active = item && slot<bool>(playerSlots(p), 0x310);
    if (active && sub_06c1070(item) && sub_06c1510(item))
        amount = -1;
    if (auto* other = Unk_ProcessFromHandle(g_1579d40.m_pRec, g_1579d40.m_id)) {
        __m128 there = at<BoundFrame>(other, 0xd0).GetLocatorWs().m_pos.m;
        __m128 delta = _mm_sub_ps(there, p->m_boundFrame.GetLocatorWs().m_pos.m);
        __m128 d2 = UnkV_Dot3(delta, delta);
        __m128 z = _mm_setr_ps(0, 0, 1, 0);
        __m128 dir = UnkV_NormalizeOr(delta, d2, z);
        __m128 velocity = at<Unk_Vec4>(p, 0x230).m;
        __m128 travel = UnkV_NormalizeOr(velocity, UnkV_Dot3(velocity, velocity), _mm_setzero_ps());
        __m128 forward = UnkQ_Rotate(p->m_boundFrame.GetLocatorWs().m_rot.m, z);
        if (UnkV_Dot3(dir, travel)[0] > 0.7f && UnkV_SafeSqrt(d2)[0] < 3.0f &&
            UnkV_Dot3(dir, forward)[0] > 0.7f)
            amount = -1;
    }
    slot<void>(at<void*>(p, 0x10c0), 0x18, active, amount);
    validate();
    auto& handle = at<Unk_ProcessHandle>(p, 0x1840);
    if (auto* rope = Unk_ProcessFromHandle(handle.m_pRec, handle.m_id)) {
        auto* layer = sub_09fa100(sub_07dcc00(p), 0x7339d08c);
        Locator a = sub_09ce820(layer, 0x919a8ba9, nullptr, nullptr, nullptr);
        Locator b = sub_09ce820(layer, 0x53695abf, nullptr, nullptr, nullptr);
        auto world = [&](const Locator& joint) {
            Locator base = p->m_boundFrame.GetLocatorWs();
            return Unk_Vec4(_mm_add_ps(base.m_pos.m, UnkQ_Rotate(base.m_rot.m, joint.m_pos.m)));
        };
        Unk_Vec4 left = world(a), right = world(b);
        sub_07ccb40(static_cast<ProcessPhysRope*>(rope), p, &left, &right, true);
    }
    sub_051fb50();
}

// @func 0x004a7590
void sub_04a7590(Character* p, NdGameObject** objects, I32 count)
{
    U32 screen = at<U32>(p, 0x27d4);
    bool showObjects = Unk_NetIsNetGame() && g_151dbf8.sub_038d380(0x2ae9c66c, handleOf(p), nullptr);
    bool showSpecial = Unk_NetIsNetGame() && g_151dbf8.sub_038d380(0x7d58dffb, handleOf(p), nullptr);
    if (count <= 0)
        return;
    auto* hud = &at<Unk_GameHud>(g_1512a10, size_t(screen) * 0x5f0);
    for (I32 i = 0; i < count; ++i) {
        U32 type = at<U32>(objects[i], 0x30);
        bool special = type == 0x5904944a;
        bool pickup = special || type == 0x262e333b;
        if (!pickup && type != 0x9df97f47 && type != 0x7b10e2e3)
            continue;
        if (isType(at<void*>(objects[i], 0x38), &g_1645f30)) {
            if (!sub_0a7f180(objects[i], 0xff44a856))
                continue;
        } else if (pickup && sub_0a7f180(objects[i], 0x8eb432dc)) {
            continue;
        }
        if (special) {
            if (!showSpecial)
                continue;
        } else {
            if (pickup) {
                auto* def = sub_06be9d0(at<U32>(objects[i], 0x500));
                if (def && U32(def->m_slotKind) - 3 < 2)
                    continue;
            } else {
                auto* item = sub_06be870(objects[i]);
                if (item && (at<U8>(item, 0x748) & 0x10))
                    continue;
            }
            objects[i]->m_boundFrame.GetLocatorWs();
            if (!showObjects)
                continue;
        }
        Unk_Vec4 pos = objects[i]->m_boundFrame.GetLocatorWs().m_pos;
        sub_06127e0(hud, &pos, nullptr, 1.0f);
    }
}

// @func 0x004a87e0
void sub_04a87e0(Character* p)
{
    sub_05ecfe0(p);
    sub_04a8720(p);
    p->Character::vf_350();
    sub_04a7960(p, p->m_boundFrame.GetLocatorWs().m_pos);
    if (auto* block = at<Unk_NavQuad906*>(p, 0x2778))
        updatePlayerBlocker(p, block);
    auto& h = at<Unk_ProcessHandle>(p, 0x22e0);
    if (Unk_ProcessFromHandle(h.m_pRec, h.m_id) && (at<U8>(p, 0x22f4) & 2)) {
        if (playerSlots(p) && slot<I32>(playerSlots(p), 0x88) == -1)
            sub_076ec60(&at<Unk_SsAction>(p, 0x22d0));
        else
            sub_04a1490(p, at<I32>(p, 0x22f8));
    }
    float dt = GetProcessDeltaTime();
    if (dt > 0)
        sub_07c2650(dt);
    sub_04b1a40(&at<U8>(p, 0x2ae0), at<Unk_Vec4>(p, 0x120));
    at<U8>(p, 0x42) |= 0x40;
    if (sub_00fd1b0(g_1575e50) || g_1575e50[0xb]) {
        auto& id = at<U32>(p, 0x2dcc);
        if (!sub_06dfbe0(g_16155a0, p, id, 0.4f, 1.0f))
            id = sub_06df500(g_16155a0, p, 0.4f, 1.0f);
    }
    slot<void>(p, 0xb30);
    sub_04a9450(p);
    if (auto* state = sub_0a7dd80(p))
        slot<void>(state, 0x48);
    Locator loc = p->m_boundFrame.GetLocatorWs();
    U32 stamp = frame(p);
    sub_0999990(&at<Unk_NetPredictor>(p, 0x1920), &loc, &stamp);
    sub_0477840(p);
    auto pos = p->m_boundFrame.GetLocatorWs().m_pos;
    sub_07760c0(&g_1642b90, &pos);
    sub_04a95c0(p);
    if (sub_0a7f180(p, 0x12d842c0) || sub_0a7f180(p, 0xb67442a2))
        slot<void>(at<void*>(p, 0x10a8), 0xb0);
    if (!(at<U8>(p, 0x40) & 4))
        slot<void>(at<void*>(p, 0x1170), 0x108);
    auto& ctrl = at<void*>(p, 0x1180);
    if (ctrl && slot<bool>(ctrl, 0x80))
        slot<void>(ctrl, 0x60);
    sub_04a98c0(p);
    sub_04e0540(p);
    if (g_15e19cf)
        sub_07e83e0();
    at<Unk_Vec4>(p, 0x2290) = at<Unk_Vec4>(p, 0x1e90);
    sub_04a4420(p, false);
    sub_04a9a80(p);
}

// @func 0x004a9b30
void sub_04a9b30(Character* p)
{
    void* item = slot<void*>(playerSlots(p), 0x110);
    auto* config = (const Unk_CameraConfig*)g_158a9b0;
    auto& result = at<Unk_Vec4>(p, 0xfb0);
    if (sub_028c7d0(at<I32>(p, 0x27d4), &config)
        && (!item || !sub_06c1220(item) || sub_06c1220(item) == 1)) {
        Locator camera = sub_074a020(at<I32>(p, 0x27d4));
        auto delta = at<Unk_NdPlayerCollision>(p, 0x1e30).sub_07fb320(false);
        result.m = _mm_add_ps(_mm_blend_ps(delta.m_pos.m, _mm_set1_ps(1), 8), camera.m_pos.m);
    } else if (at<void*>(p, 0x1180) && slot<bool>(at<void*>(p, 0x1180), 0x80)) {
        result = at<Unk_Vec4>(p, 0xfa0);
    } else {
        // The slot +0xb90 pointer is loaded once, before the test; each branch calls it.
        const bool low = slot<bool>(p, 0x668);
        const auto position = slotFn<Unk_Vec4 (*)(void*)>(p, 0xb90);
        if (!low)
            result.m = _mm_add_ps(position(p).m, _mm_setr_ps(0, 1.4f, 0, 1.4f));
        else
            result.m = _mm_add_ps(position(p).m, _mm_setr_ps(0, 0.9f, 0, 0.9f));
    }
}

// @func 0x004a9df0
void sub_04a9df0(Character* p, void* entry)
{
    auto param = [&](U32 id) { return sub_0a0c330(at<void*>(entry, 8), id); };
    if (sub_0a0c2a0(at<void*>(entry, 8)) == 0xee6fd824) {
        if (void* item = slot<void*>(p, 0x720)) {
            auto* low = param(0x2bd36e26);
            if (low && slot<U32>(item, 0x6b8) < U32(sub_09d4610(low)))
                return;
            auto* high = param(0xbe1f2905);
            if (high && slot<U32>(item, 0x6b8) > U32(sub_09d4610(high)))
                return;
        }
    }
    static_cast<PlayerBase*>(p)->PlayerBase::vf_2f8(reinterpret_cast<U64>(entry));
    switch (sub_0a0c2a0(at<void*>(entry, 8))) {
    case 0xfd3d8ddd:
        slot<void>(at<void*>(p, 0x1140), 0x68);
        break;
    case 0x8d4b3dc9: {
        Unk_Vec4 pos = p->m_boundFrame.GetLocatorWs().m_pos;
        sub_01d0bb0(0xe58266d4, &pos, p, 0, 1.0f);
        break;
    }
    case 0xb0efc004:
        if (auto* item = slot<void*>(p, 0x720))
            slot<void>(playerSlots(p), 0x238, item);
        return;
    case 0x9c6dafe4: {
        auto from = handleOf(GetContextProcess());
        auto to = handleOf(p);
        Unk_BoxedValue out, args[4] = {};
        sub_0a71ca0(&out, from.m_pRec, from.m_id, 0x6f437411, to.m_pRec, to.m_id,
                    &args[0], &args[1], &args[2], &args[3]);
        to = handleOf(p);
        Unk_BoxedValue other[4] = {{0x41200000, 0, 6}};
        sub_0a71ca0(&out, nullptr, 0, 0x60683ccb, to.m_pRec, to.m_id,
                    &other[0], &other[1], &other[2], &other[3]);
        break;
    }
    case 0xe9b9a992:
    case 0xea149113:
    case 0x7b732298:
    case 0x1b6bc2a9:
    case 0x2495aa28:
    case 0x4968500b:
    case 0x2d8d0581:
    case 0x441d9028:
        if (auto* action = at<MoveActionController*>(p, 0x1088)->sub_07f4f20(1, false))
            slot<void>(action, 0x58, p, entry);
        return;
    case 0x67e185d8:
        RECON_ASSERTF(false, "false", kPlayerFile, "HandleTriggeredEffect", 0x12b4,
                      "'rulebook-effect' is deprecated -- please use 'dialog-effect'");
        break;
    case 0x73813f32:
        p->NdGameObject::vf_2f8(reinterpret_cast<U64>(entry));
        break;
    case 0x861f7f79:
        if (auto* arg = param(0x89e96364)) {
            if (U32 id = sub_09d4640(arg)) {
                Unk_BoxedValue args[4] = {{at<U32>(p, 0xa8), 0, 3}};
                sub_0777390(&g_1642b90, id, &args[0], &args[1], &args[2], &args[3]);
            }
        }
        break;
    case 0x998e2428:
        if (auto* item = slot<ProcessWeaponBase*>(p, 0x720)) {
            item->sub_06c3bf0();
            slot<void>(playerSlots(p), 0x238, item);
            item->sub_06c3d50(p->m_boundFrame.GetLocatorWs(), false, Unk_Vec4(_mm_setzero_ps()), 0);
        }
        return;
    case 0x64e30aa2:
        if (at<U8>(at<void*>(&g_1524a70, 0), 0x2ea9))
            return;
        sub_00179e0(g_1565d90, p, entry);
        break;
    case 0x9f893922:
        if (at<U8>(at<void*>(&g_1524a70, 0), 0x2ea9))
            return;
        // fall through
    default: {
        auto* arg = param(0x89e96364);
        if (sub_0057d20(arg ? sub_09d4640(arg) : 0)) {
            auto* other = sub_05d51e0(slot<void*>(p, 0x7f8));
            if (other && Unk_TypeRecordIsA(other->field_38, g_156feb0) &&
                slot<I32>(at<void*>(other, 0x3e8), 0x128, 0) == 2)
                return;
        }
        break;
    }
    }
    alignas(16) U8 effect[0x1b0];
    sub_07b8050(effect);
    void* control = at<void*>(p, 0x160);
    bool first = slot<bool>(p, 0x3d0);
    bool second = slot<bool>(p, 0x878);
    bool third = slot<bool>(p, 0x808);
    slot<void>(control, 0x38, effect, entry, p, &at<U64>(p, 0x2468), &at<U64>(p, 0x2478),
               &at<U64>(p, 0x2470), p, first, second, third, 0);
    at<Unk_ProcessHandle>(effect, 0x30) = slot<Unk_ProcessHandle>(p, 0x830);
    if (sub_0a0c330(at<void*>(effect, 0x180), 0x8165ef26))
        slot<void>(at<void*>(p, 0x160), 0x48, p, effect);
    else
        slot<void>(at<void*>(p, 0x160), 0x40, effect);
}

// @func 0x004ab440
Unk_ProcessHandle sub_04ab440(I32 screen, const Locator* pos, const Locator* view,
                               StringId32 artGroup, const void* loadout, const void* other,
                               EntitySpawner* spawner, void*, I32 index, bool flag, I32 value)
{
    Unk_SpawnInfo_14ed1f0 info(0xa5a63e9b, g_1769bb0.field_d0);
    info.field_20 = const_cast<Locator*>(pos);
    info.field_58 = nullptr;
    info.field_70 = reinterpret_cast<U64>(spawner);
    info.field_60 = sub_0467890(artGroup);
    alignas(32) U8 args[0x60] = {};
    Locator camera = *view;
    at<Locator*>(args, 0x38) = &camera;
    at<U32>(args, 0x50) = 0xc4189fb4;
    at<I32>(args, 0x54) = -1;
    at<I32>(args, 0x58) = screen;
    args[0x5c] = flag;
    if (auto* task = sub_0835960(&g_164a780_obj, false)) {
        I32 difficulty = g_15198f8.sub_00727f0();
        const void* list = at<const void*>(task, 0xf8);
        if (list && at<I32>(list, 0) > 0 && U32(difficulty) <= 5) {
            auto* entry = at<const I32*>(list, 8);
            for (I32 i = 0; entry && i < at<I32>(list, 0); ++i, entry += 2) {
                if (entry[0] == 6 || difficulty > entry[0])
                    continue;
                if (at<I32>(&g_15198f8, 8) >= entry[1])
                    value = at<I32>(LookupPointer(at<U32>(args, 0x50)), 0);
                break;
            }
        }
    }
    const auto* settings = g_15198f8.sub_0072830();
    if (sub_0072e80(&g_15198f8) > 0 && value < at<I32>(settings, 0x10))
        value = at<I32>(settings, 0x10);
    at<I32>(args, 0x54) = value < at<I32>(settings, 0) ? at<I32>(settings, 0) : value;
    at<const void*>(args, 0x40) = loadout ? loadout : sub_06bedd0(0xa8870a8b);
    at<const void*>(args, 0x48) = other;
    args[0x30] = (args[0x30] & ~1) | (index >= 0);
    if (index >= 0)
        sub_03e8200(args, g_15d38c0, sub_03e9f30(g_15d38c0), -1);
    if (auto* type = sub_0bee120(info.field_60)) {
        if (!sub_04ab280(type)) {
            sub_0776d40(&g_1642b90, "Not all dependencies of player look '%s' could be loaded.\n"
                        "FALLING BACK to default player look '%s'! (See User7 TTY for details.)\n", "", "");
            sub_0056c10(g_156a488);
        }
    }
    if (!g_15e19d5)
        sub_074a110(sub_0748060(screen), view, false);
    sub_0be03b0();
    info.field_28 = args;
    auto* spawned = sub_0a80bb0(&info, nullptr);
    if (spawned)
        g_15e19a0[screen] = Unk_NetHandleOf(spawned);
    return Unk_NetHandleOf(spawned);
}

// @func 0x004abe20
Unk_ProcessHandle sub_04abe20(const Locator* pos, const void* custom, U32 first, U32 second, U32 screen)
{
    sub_0c84ff0(0x16, 1);
    sub_0c84ff0(0x16, 0);
    Unk_SpawnInfo_14ed1f0 info(0xa5a63e9b, g_1769bb0.field_d0);
    info.field_20 = const_cast<Locator*>(pos);
    info.field_58 = nullptr;
    info.field_70 = 0;
    info.field_60 = 0xc07ec033;
    alignas(32) U8 args[0x60] = {};
    Locator view(_mm_setzero_ps(), _mm_setr_ps(0, 0, 0, 1));
    at<Locator*>(args, 0x38) = &view;
    at<const void*>(args, 0x40) = sub_06bedd0(0xa8870a8b);
    at<U32>(args, 0x50) = 0xc4189fb4;
    at<I32>(args, 0x54) = -1;
    at<U32>(args, 0x58) = screen;
    __builtin_memcpy(args, custom, 0x28);
    at<U32>(args, 0x28) = first;
    at<U32>(args, 0x2c) = second;
    args[0x30] = 3;
    info.field_28 = args;
    auto* spawned = sub_0a80bb0(&info, nullptr);
    g_15e19a0[screen] = Unk_NetHandleOf(spawned);
    return Unk_NetHandleOf(spawned);
}

// @func 0x004ac000
void NetAppyLoadoutStartingAmmo(I32 screen, void* state, void* backpack)
{
    RECON_ASSERT(backpack, "pBackpackItems", kPlayerFile, "NetAppyLoadoutStartingAmmo", 0x15b8);
    const void* table = LookupPointer(0x9e0542bd);
    auto* items = static_cast<U16*>(backpack);
    for (I32 i = 0; i < 2; ++i) {
        U32 id = GetNetWeaponLoadoutSelection(screen, i, -1).m_weaponId;
        auto* def = id ? sub_06be9d0(id) : nullptr;
        if (!def || at<U32>(def, 0x14) >= 15)
            continue;
        auto& selection = at<Unk_PlayerLoadoutSlot>(state, 4 + 0x30 * at<U32>(def, 0x14));
        if (!selection.active)
            continue;
        U32 item = sub_06c3fc0(id);
        if (!item)
            continue;
        I32 index = sub_045a070(item);
        if (index == -1)
            continue;
        RECON_ASSERT(U32(index) < 56, "iAmmoInvItem >= 0 && iAmmoInvItem < kMaxInventoryItems",
                     kPlayerFile, "NetAppyLoadoutStartingAmmo", 0x15dc);
        I32 minimum = 0;
        for (I32 j = 0; j < at<I32>(table, 0); ++j) {
            const auto* entry = at<const U8*>(table, 8) + j * 0x28;
            if (at<U32>(entry, 0) == id) {
                minimum = at<I32>(entry, 4);
                break;
            }
        }
        float scale = 1.0f;
        if (at<I32>(def, 0xc) == 1)
            scale = g_151dbf8.sub_038d6a0(0xf5db1cd4, 0, 1.0f, nullptr);
        scale *= g_151dbf8.sub_038d6a0(0x56581df7, screen, 1.0f, nullptr);
        if (scale != 1.0f) {
            I32 scaled = I32(__builtin_ceilf(minimum * scale));
            minimum = minimum + 1 > scaled ? minimum + 1 : scaled;
        }
        Unk_WeaponUpgrades upgrades = {};
        __builtin_memcpy(upgrades.m_levels, selection.levels, 11);
        I32 limit = sub_06c47a0(id, &upgrades);
        if (limit < 0)
            limit = 0;
        I32 total = items[index] + selection.count;
        sub_06c3fc0(id);
        if (total < minimum)
            total = minimum;
        selection.count = total < limit ? total : limit;
        items[index] = U16(total - selection.count);
    }
}

// @func 0x004ac3b0
void sub_04ac3b0(I32 screen, void* state, void* backpack, bool resetChanged)
{
    auto* slots = &at<Unk_PlayerLoadoutSlot>(state, 4);
    for (I32 i = 0; i < 15; ++i) {
        slots[i].active = 0;
        slots[i].index = 0;
    }
    if (sub_03ed940(g_15d5d40) == 3 ||
        ((sub_03ed940(g_15d5d40) == 2 || sub_03ed940(g_15d5d40) == 4) && !slots[15].field_14))
        slots[15].active = 0;
    I32 counts[2] = {};
    for (I32 i = 0; i < 2; ++i) {
        auto entry = GetNetWeaponLoadoutSelection(screen, i, -1);
        U32 id = entry.m_weaponId;
        auto* def = id ? sub_06be9d0(id) : nullptr;
        if (!def || at<U32>(def, 0x14) >= 15)
            continue;
        auto& slot = slots[at<U32>(def, 0x14)];
        if (U32(def->m_slotKind) < 2)
            slot.index = counts[def->m_slotKind]++;
        slot.active = 1;
        if (resetChanged && sub_06c3fc0(slot.id) != sub_06c3fc0(id))
            slot.count = 0;
        slot.id = id;
        slot.field_24 = at<U32>(&entry, 0x24);
    }
    U32 extra;
    I32 n = sub_038ad30(screen, &extra, 1);
    for (I32 i = 0; i < n; ++i) {
        auto* def = extra ? sub_06be9d0(extra) : nullptr;
        if (!def)
            continue;
        I32 kind = def->m_slotKind;
        if (kind == 2) {
            if (slots[15].id != extra) {
                slots[15] = {};
                slots[15].field_18 = -1;
            }
            slots[15].active = 1;
            slots[15].id = extra;
            continue;
        }
        U32 index = at<U32>(def, 0x14);
        if (index >= 15 || slots[index].active)
            continue;
        if (U32(kind) < 2) {
            if (counts[kind] >= 2)
                continue;
            slots[index].index = counts[kind]++;
        }
        slots[index].active = 1;
        slots[index].id = extra;
    }
    NetAppyLoadoutStartingAmmo(screen, state, backpack);
}

// @func 0x004ac950
void sub_04ac950(I32 screen, void* state, void* stats, const void* saved, I32 a, I32 b)
{
    alignas(16) U8 defaults[0x560];
    sub_0650350(defaults);
    sub_06503d0(defaults);
    sub_06508b0(defaults, a);
    sub_0650970(defaults, b);
    __builtin_memcpy(stats, defaults + 0x380, 0x104);
    if (saved) {
        for (I32 i = 0; i < 56; ++i) {
            U16 value = at<U16>(saved, 0x380 + i * 2);
            if (value > at<U16>(stats, i * 2))
                at<U16>(stats, i * 2) = value;
        }
        __builtin_memcpy(state, static_cast<const U8*>(saved) + 8, 0x364);
        __builtin_memcpy(static_cast<U8*>(state) + 0x368, static_cast<const U8*>(saved) + 0x370, 16);
    } else {
        __builtin_memset(state, 0, 0x378);
    }
    sub_04ac3b0(screen, state, stats, false);
}

// @func 0x004aef60
void sub_04aef60(Character* p)
{
    InitForSetModel(p);
    at<U8>(&g_17a8d00, 0x1980) = 1;
    slot<void>(at<void*>(p, 0x1188), 0x70);
    I32 index = slot<I32>(playerSlots(p), 0x88);
    slot<void>(playerSlots(p), 0x1c0);
    slot<void>(playerSlots(p), 0x178, index);
}

// @func 0x004b0bf0
bool sub_04b0bf0(Character* p)
{
    if ((at<U8>(p, 0x22f4) & 2) &&
        Unk_ProcessFromHandle(at<Unk_ProcessHandleRec*>(p, 0x22e0), at<U32>(p, 0x22e8)))
        return false;
    if (!sub_04a56a0(p))
        return false;
    if (!slot<void*>(p, 0x720)) {
        slot<void>(playerSlots(p), 0x60, 1);
        return false;
    }
    void* item = slot<void*>(p, 0x718);
    if (item && sub_06c11b0(item) == 13) {
        if (!g_15f5110[0x39] || sub_037cd90()) {
            auto* inventory = at<void*>(p, 0x11c0);
            U32 id = slot<U32>(item, 0x6b0);
            if (slot<I32>(inventory, 0xa8, id) <= 0 && slot<I32>(item, 0x6b8) <= 0)
                return false;
        }
        slot<void>(p, 0xa28);
    } else {
        slot<void>(p, 0xa18);
    }
    return true;
}

// @func 0x004b0dc0
bool sub_04b0dc0(Character* p, const Unk_Vec4& direction, float scale)
{
    if (!slot<bool>(at<void*>(p, 0x10c8), 0x1c8))
        return false;
    void* aim = at<void*>(p, 0x10c8);
    const auto request = slotFn<bool (*)(void*, Unk_Vec4*, float)>(aim, 0x30);
    Unk_Vec4 copy = direction;
    if (!request(aim, &copy, scale))
        return false;
    if (!slot<bool>(at<void*>(p, 0x10c8), 0xe8))
        slot<void>(playerSlots(p), 0x270);
    slot<void>(p, 0xa48);
    return true;
}

// @func 0x004b15f0
void sub_04b15f0(Character* p, U32 id, float weight, float speed)
{
    p->NdGameObject::vf_580(id, weight, speed);
    if (auto* props = at<void*>(p, 0xfe0)) {
        U32 count = at<U32>(props, 0x38);
        for (U32 i = 0; i < count; ++i)
            if (auto* child = sub_07a9990_prop(at<void*>(p, 0xfe0), i))
                slot<void>(child, 0x580, id, weight, speed);
    }
    if (playerSlots(p)) {
        for (I32 i = 0; i < 9; ++i)
            if (void* item = equipped(p, i))
                slot<void>(item, 0x580, id, weight, speed);
    }
}

// @func 0x004b2f10
void sub_04b2f10(Character* p)
{
    auto& timer = at<float>(p, 0x2de0);
    auto& visible = at<U8>(p, 0x2de4);
    auto& pending = at<U8>(p, 0x2de5);
    auto& requested = at<U8>(&g_15198f8, 0x5c);
    bool forced = requested;
    auto clear = [&]() {
        if (visible) {
            timer = 0;
            visible = 0;
            sub_0610df0(playerHud(p));
        }
    };
    if (forced && I32(frame(p)) > at<I32>(&g_15198f8, 0x30)) {
        requested = 0;
        clear();
    }
    I32 difficulty = g_15198f8.sub_00727f0();
    auto& controller = at<void*>(p, 0x1180);
    if (difficulty > 2 || slot<bool>(p, 0x6c0) || (controller && slot<bool>(controller, 0x80)) ||
        slot<bool>(p, 0x3d8) || slot<bool>(p, 0x6c8) || Unk_NetIsNetGame() ||
        (!forced && at<U8>(&g_15198f8, 0x5d)) || !at<I32>(g_156a488, 0x2eb0)) {
        clear();
        return;
    }
    const auto* settings = at<const void*>(LookupPointer(0x9353ed16), 0x730);
    void* health = at<void*>(p, 0x3e8);
    float ratio = health ? slot<float>(health, 0x108) : 1.0f;
    auto& inventory = at<void*>(p, 0x11c0);
    I32 count = sub_0089540(slot<const Unk_InvStore*>(inventory, 0x1a0), 0x21056c8b);
    if (timer < 0 && (ratio > at<float>(settings, 8) || forced || (count > 0 && pending)))
        timer = 0;
    I32 seen = 0;
    sub_04f4990(g_15eed78, &seen, 0xc5b50f90);
    if (visible) {
        if (forced)
            return;
        size_t index = at<U32>(p, 0x27d4);
        if (!at<float>(at<void*>(g_15ff120, index * 0x5f0 + 0x568), 0x1180) &&
            !sub_0844610(&at<Unk_NdMessageManager>(g_1512d60, index * 0x1d0)))
            timer += GetProcessDeltaTime();
        if (ratio > at<float>(settings, 8) || (difficulty == 2 && timer > at<float>(settings, 0x18))) {
            timer = -1;
            visible = 0;
            sub_0610df0(playerHud(p));
            at<float>(&g_15198f8, 0x54) = 0;
            requested = 0;
        }
        if (pending && count > 0 && !slot<bool>(p, 0x6c8)) {
            timer = 0;
            pending = 0;
            sub_0610dc0(playerHud(p), true);
        }
        return;
    }
    if (!forced && !(timer >= 0 && ratio <= at<float>(settings, 8) &&
        at<float>(&g_15198f8, 0x54) / 60.0f > at<float>(settings, 0x188)))
        return;
    if (count > 0 || slot<bool>(inventory, 0x118, 0x21056c8b))
        timer += GetProcessDeltaTime();
    if (!forced && seen && !(timer > at<float>(settings, difficulty == 2 ? 0x14 : 0x10)))
        return;
    timer = 0;
    if (count > 0 || slot<bool>(inventory, 0x118, 0x21056c8b)) {
        sub_0610dc0(playerHud(p), count > 0);
        visible = 1;
        pending = count <= 0;
    }
}

// @func 0x004b3450
void sub_04b3450(Character* p, Unk_GoParamRequest* request, U32 id)
{
    // [V] slot +0x48 (0x550280) forwards the request and its ID to each object's +0x298.
    slot<void>(playerSlots(p), 0x48, request, id);
}
