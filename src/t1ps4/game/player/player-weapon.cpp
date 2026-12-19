// t1ps4/src/game/player/player-weapon.cpp (TU 549).
// Player inventory and controller. Names, list views and virtual prototypes
// inferred from slot callers, the controller factory and save-state offsets.

// Additional reconstruction by player8.
#include "unk/player-tu0549-more.h"
#include "unk/game-net.h"
#include "unk/game-ai.h"
#include "unk/script.h"
#include <math.h>

using namespace PlayerItems;
extern void* vt_14be1f8[];
void* operator new(size_t);
void* operator new(size_t,void*);
void operator delete(void*) noexcept;
U32 sub_06c3fc0(U32);
I32 sub_0405600(void*,U32,I32);
I32 sub_0403fc0(U32,I32,I32);
namespace {
// Q14: skip empty item records before reading the process id. Passing both
// fields straight to resolve also loads the id on the empty-slot path.
Process* resolveItem(const Unk_ProcessHandle& h)
{
    return h.m_pRec ? resolve(h) : nullptr;
}

I32 inventoryIndex(const Unk_NetWeaponDef* def) { return at<I32>(def,0x14); }
template<class L> auto lookup(U32 id,L* list) -> decltype(&list->entries[0])
{
    auto* def = sub_06be9d0(id);
    if (!def) return nullptr;
    // Q14: the entry address is formed before the bounds test, as in the original's select; the
    // sign-extended index is compared as a 64-bit unsigned value.
    I64 index = inventoryIndex(def);
    auto* e = &list->entries[index];
    return U64(index) > 14 ? nullptr : e;
}
template<class L> auto owned(U32 id,L* list) -> decltype(&list->entries[0])
{
    auto* def = sub_06be9d0(id);
    // Q14: the bounds test is a select on the entry address; written as a plain test clang compares
    // with 15 instead of 14.
    auto* own = def ? (U64(I64(inventoryIndex(def))) > 14 ? nullptr : &list->entries[inventoryIndex(def)])
                    : nullptr;
    if (own) return at<bool>(own,0x28) ? own : nullptr;
    for (int i = 15; i < 18; ++i) {
        auto& e = list->entries[i];
        if (at<bool>(&e,0x28) && e.m_id == id) return &e;
    }
    return nullptr;
}
template<class L> auto byKind(U32 id,L* list) -> decltype(&list->entries[0])
{
    auto* def = sub_06be9d0(id);
    if (!def) return nullptr;
    if (id == 0x95578cb4) return &list->entries[17];
    I64 index = inventoryIndex(def);
    if (U64(index) < 15) return &list->entries[index];
    switch (def->m_slotKind) {
    case 2: return &list->entries[15];
    case 4: return &list->entries[16];
    case 6: return &list->entries[17];
    default: return nullptr;
    }
}
}

#include "unk/game-weapon.h"
#include "unk/anim-layer.h"
namespace {
// Member-wise entry copy [V 0x559920..0x55994a]: +0x00, +0x24, then +0x04 (32 bytes) and +0x28.
inline void copyEntry(Entry& dest, const Entry& source)
{
    auto* from = (void*)&source;
    at<U32>(&dest,0) = at<U32>(from,0);
    at<U32>(&dest,0x24) = at<U32>(from,0x24);
    memcpy(&at<U8>(&dest,4),&at<U8>(from,4),32);
    at<U64>(&dest,0x28) = at<U64>(from,0x28);
}

// A slot pointer of `c` typed as F.  Q14: calling it as vfn<F>(c,off)(c,args...) loads the slot
// before the arguments are read, as a C++ virtual call does; the slot helper reads them first.
template<class F> F* vfn(void* c,int offset)
{
    return reinterpret_cast<F*>((*static_cast<void***>(c))[offset/8]);
}
ProcessWeaponBase* selectedItem(Control* c)
{
    return static_cast<ProcessWeaponBase*>(item(c,at<I32>(c,0x134)));
}
bool validItem(Control* c,I32 index)
{
    auto& h = handle(c,index);
    return h.m_pRec && h.m_id && h.m_pRec->m_pProcess && h.m_pRec->m_pProcess->field_8c == h.m_id;
}
bool changeItem(Control* c,I32 index,bool flag = false)
{
    return slot<bool>(c,0x68,index,flag);
}
bool inAction(Unk_MoveAction* action,I32 id)
{
    return action && action->m_id == id && (action->m_state | 1) != 3;
}
// Q14: `direct` is a template argument so that each caller gets its own copy of the body, as the
// originals do (0x5526c0 and 0x552790 each hold the full body).
// The direct copy uses slot 0x178, which returns nothing, and leaves `result` alone.
template<bool direct>
inline void selectIndex(Control* c,I32 index,bool* result)
{
    if (direct) vfn<void(Control*,I32)>(c,0x178)(c,index);
    else *result = vfn<bool(Control*,I32,bool)>(c,0x68)(c,index,false);
}
template<bool direct>
inline bool trySelectById(Control* c,U32 id,bool* result)
{
    auto* def = sub_06be9d0(id);
    if (!def) return false;
    switch (def->m_slotKind) {
    case 0: case 1: {
        I32 index = vfn<I32(Control*,U32,bool)>(c,0x1e0)(c,id,true);
        if (!vfn<bool(Control*,I32,U32)>(c,0x440)(c,index,id)) return false;
        selectIndex<direct>(c,index,result);
        return true;
    }
    case 2: {
        auto* obj = vfn<Process*(Control*,I32)>(c,0x108)(c,4);
        if (!obj || sub_06c0f30(obj) != id) return false;
        selectIndex<direct>(c,4,result);
        return true;
    }
    case 3:
        *result = vfn<bool(Control*,U32,bool,bool)>(c,0x3e0)(c,id,direct,false);
        return true;
    default: return false;
    }
}
// `result` is written only when an item was found [V 0x552772..0x55277a]; the direct copy starts
// with true [V 0x5527a7].
template<bool direct>
bool selectById(Control* c,U32 id)
{
    bool result;
    if (direct) result = true;
    return trySelectById<direct>(c,id,&result) && result;
}
}

#include "unk/msg.h"
namespace {
// TU 549 action tables 0x14be6a8..0x14bec58 have the Unk_MoveAction slots.
// Most add a handle at +0x30 and a slot index at +0x40. Their plain destructors
// are each just ret and the deleting variants tail-call operator delete.
void* itemAnim(Character* p) { return at<void*>(p,0x10d0); }
Control* inventory(Character* p) { return at<Control*>(p,0x1088); }
float itemPhase(Character* p) { return slot<float>(itemAnim(p),0x28,0); }
Unk_ProcessHandle& target(Unk_MoveAction* a) { return at<Unk_ProcessHandle>(a,0x30); }
U32 itemIndex(Unk_MoveAction* a) { return at<U32>(a,0x40); }
// Body shared by the start functions of several actions [V 0x55d470 0x55e600 0x55e730].
inline void selectTargetItem(Unk_MoveAction* a,Character* p)
{
    if (auto* obj = resolve(target(a))) sub_04dfa60(p,obj,itemIndex(a));
}
void playItem(Character* p,U32 id,float time,float speed)
{
    slot<void>(itemAnim(p),8,id,time,speed);
}
// Q14: each event carries up to two typed payloads. Write only the
// 32-bit ID and optional blend, and clear the remaining boxes individually.
template<U32 Type, bool WithBlend = false>
static inline void sendTypedItemMessage(Unk_ProcessHandle h, U32 message, U32 value)
{
    auto* receiver = h.m_pRec;
    const U32 receiverId = h.m_id;
    Unk_BoxedValue param0, param1, param2, param3, reply;
    param0.m_type = Type;
    memcpy(&param0.m_value, &value, sizeof(value));
    if (WithBlend) {
        param1.m_type = 6;
        at<float>(&param1, 0) = .6f;
    } else {
        param1.m_type = 0;
        param1.m_value = 0;
    }
    param2.m_type = 0;
    param2.m_value = 0;
    param3.m_type = 0;
    param3.m_value = 0;
    sub_0a71ca0(&reply, nullptr, 0, message, receiver, receiverId,
                &param0, &param1, &param2, &param3);
}

void itemMessage(Unk_ProcessHandle h,U32 id)
{
    auto* rec = h.m_pRec;
    const U32 handleId = h.m_id;
    Unk_BoxedValue p0, p1, p2, p3;
    p3.m_type = p2.m_type = p1.m_type = p0.m_type = 0;
    p3.m_value = p2.m_value = p1.m_value = p0.m_value = 0;
    Unk_BoxedValue result;
    sub_0a71ca0(&result,nullptr,0,id,rec,handleId,&p0,&p1,&p2,&p3);
}
Unk_ProcessHandle itemHandle(Process* p)
{
    Unk_ProcessHandle h{};
    assign(h,p);
    return h;
}
U32 handId(bool alternate) { return alternate ? 0x61a48e01 : 0xe446a2ce; }
void* allocateBlock(PlayerMoveSequencer* seq)
{
    void* block = seq->m_blockHeap.sub_0c648e0();
    int64_t used = seq->m_blockHeap.field_38;
    // The original stores the high-water mark unconditionally (cmovge + store).
    seq->field_10 = int64_t(seq->field_10) > used ? seq->field_10 : used;
    if (!block) {
        sub_0c84610(6);
        sub_0c84a70("AllocMessage() - Out of memory in m_messageHeap.\n");
        // Q14: explicit null result; the original rematerialises it (xor) on this path.
        return nullptr;
    }
    return block;
}
}
extern void* vt_14bec48[];

#include "unk/camera.h"
#include "unk/render.h"
extern U8* const g_1512a10;
extern U8 g_15f769d;
void sub_0404e70(void*,U32,U32);
void sub_055ea10(Control*,I32,Process*);
void sub_055ecf0(Control*,I32);
void sub_055bd00(Control*,I32,bool);
void sub_055f170(Control*,I32);
bool sub_055f6e0(Control*);

namespace {
I32 playerFrame(Control* c) { return at<I32>(at<void*>(c->m_pOwner,0xb0),0x10); }
I32 screen(Control* c) { return at<I32>(c->m_pOwner,0x27d4); }
void* bag(Control* c) { return at<void*>(c->m_pOwner,0x11c0); }
// The item of the current slot (+0x90), through the +0x108 item lookup.
Process* currentItem(Control* c)
{
    return vfn<Process*(Control*,I32)>(c,0x108)(c,slot<I32>(c,0x90));
}
I32 quantity(Control* c,Process* obj)
{
    auto* list = bag(c);
    return vfn<I32(void*,U32)>(list,0xa8)(list,slot<U32>(obj,0x6b0));
}
CameraControl* itemCamera(I32 index)
{
    auto* cfg = (const Unk_CameraConfig*)g_158a9b0;
    return sub_028c7d0(index,&cfg);
}
I32 cycleFrom(Control* c,I32 index,bool flag)
{
    I32 previous = at<I32>(c,0x12c);
    changeItem(c,index,flag);
    if (previous != at<I32>(c,0x12c))
        if (auto* cam = itemCamera(0)) slot<void>(cam,0x328);
    return at<I32>(c,0x12c);
}
bool specialItem(Control* c)
{
    auto* obj = c->m_pOwner ? slot<Process*>(c->m_pOwner,0x720) : nullptr;
    return obj && sub_06c0f30(obj) == 0x95578cb4;
}
void setItemBlock(Control* c,U32 id)
{
    auto* seq = sub_049dc80(c->m_pOwner);
    auto* data = (bool*)allocateBlock(seq);
    if (data) *data = true;
    seq->sub_07f4500(id,data);
}
struct ItemTable { I32 count; const U32* ids; };
const ItemTable* itemTable(I32 index)
{
    U32 key = Unk_NetIsNetGame() ? (index > 0 ? 0x8152fdd8 : 0xa5534057)
                                : (index > 0 ? 0x41c3490e : 0x2dc22ab2);
    return static_cast<const ItemTable*>(LookupPointer(key));
}
U32 itemOffset(I32 index)
{
    return (index < 0 ? -U32(index) : U32(index))-1;
}
void initItemAction(Unk_MoveAction* a,void** table)
{
    // The links are stored after the action's own fields, as Unk_MoveAction(kLinkLast) does.
    a->m_state = 0;
    a->m_id = -1;
    a->m_flags = 0;
    a->m_pOwner = nullptr;
    a->m_pNext = a;
    a->m_pPrev = a;
    at<void**>(a,0) = table+2;
}
}

#include "unk/assert.h"
#include "unk/game-trophy.h"
#define PLAYER_ITEM_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/player-weapon.cpp"
extern U8 g_1565d90[];
extern ConversationHandle g_16207d0;
extern void* vt_14be708[];
extern void* vt_14be698[];
extern void* vt_14beaf8[];
extern void* vt_14beb68[];
extern void* vt_14bebd8[];
bool sub_03fcd30(void*);
namespace {
void itemAction(Unk_MoveAction* a,Unk_ProcessHandle h,I32 index,void** table)
{
    initItemAction(a,vt_14be708);
    target(a).m_pRec = h.m_pRec;
    target(a).m_id = h.m_id;
    at<I32>(a,0x40) = index;
    bool valid = h.m_pRec && h.m_id && h.m_pRec->m_pProcess && h.m_pRec->m_pProcess->field_8c == h.m_id;
    RECON_ASSERT(valid,"m_weapon.HandleValid()",PLAYER_ITEM_FILE,"PlayerWeaponAction",0xb7);
    at<void**>(a,0) = table+2;
}
struct PhasePair { I32 m_phase, m_previous; };   // copied as one qword [V 0x5562ab 0x55f2d5]
inline PhasePair phasePair(Control* c) { return at<PhasePair>(c,0x138); }
void phaseChange(Control* c,I32 phase)
{
    auto& current = at<I32>(c,0x138);
    if (current != phase) {
        at<I32>(c,0x13c) = current;
        current = phase;
        at<I32>(c,0x140) = playerFrame(c);
    }
}
void attachItem(NdAttachableObject* obj,NdGameObject* parent,U32 joint,const Locator& offset)
{
    obj->sub_07d47f0(parent,g_115ae20.m_value);
    obj->sub_07d47f0(parent,obj->sub_07d4ae0(joint).m_value);
    at<Locator>(obj,0x3f0) = offset;
}
}

#include "unk/state-script.h"
#include "unk/game-interactable.h"
void sub_0057e00(Unk_EffInfo*);
extern void* vt_14be8c8[];
extern void* vt_14bea88[];
namespace {
void itemEvent(U32 event)
{
    Unk_BoxedValue args[4]{};
    sub_0777390(&g_1642b90,event,args,args+1,args+2,args+3);
}
// Q14: the enter and exit paths each contain all three checks with
// consecutive source lines specific to that transition.
template<I32 line>
inline void checkMountedSlot(Control* c, const char* name)
{
    // Q14: the little-endian load at +0x130 covers both slots. Refresh
    // the upper word if the previous-weapon assertion handler ran.
    U64 slots;
    memcpy(&slots, (U8*)c + 0x130, sizeof(slots));
    const U32 previous = U32(slots);
    RECON_ASSERT(previous != 8, "m_prevWeapon != DC::kWeaponSlotTurret",
                 PLAYER_ITEM_FILE, name, line);
    const U32 selected = previous == 8 ? at<U32>(c, 0x134) : U32(slots >> 32);
    RECON_ASSERT(selected != 8, "m_selectedWeapon != DC::kWeaponSlotTurret",
                 PLAYER_ITEM_FILE, name, line + 1);
    RECON_ASSERT(at<I32>(c, 0x128) == 8, "m_currentWeapon == DC::kWeaponSlotTurret",
                 PLAYER_ITEM_FILE, name, line + 2);
}
}

I32 sub_07e00e0(Process*,StringId32);
void* sub_07e05f0(Process*);
extern I32 g_15202c0[];
namespace {
// Q14: `lookupIndex` is a template argument so that each caller gets its own copy of the body, as
// the originals do (0x553d60 and 0x558950 each hold the full body).
template<bool lookupIndex>
inline void drawAction(Control* c, Process* obj)
{
    if (auto* old = c->sub_07f4f20(1,false))
        sub_049dc80(c->m_pOwner)->RemovePlayerMoveAction(old,1);
    c->sub_07f4e80(1,true);
    c->CreateAction(3);
    auto* a = (Unk_MoveAction*)::operator new(0x48);
    auto h = itemHandle(obj);
    I32 index = lookupIndex ? slot<I32>(c,0xa0,obj) : slot<I32>(c,0x90);
    itemAction(a,h,index,vt_14be698);
    c->sub_07f4cd0(1,a);
    phaseChange(c,3);
}
void setItemValue(Control* c,U32 id,float value)
{
    auto* seq = sub_049dc80(c->m_pOwner);
    auto* data = (float*)allocateBlock(seq);
    if (data) *data = value;
    seq->sub_07f4500(id,data);
}
Process* giveItem(Control* c,U32 id)
{
    auto* obj = slot<Process*>(c,0x470,id);
    if (obj) itemMessage(itemHandle(obj),0xf749ecc6);
    else sub_0776d40(&g_1642b90,"Failed to Give Weapon %s\n","");
    return obj;
}
// Q14: `forward` is a template argument so that each caller gets its own copy of the body, as the
// originals do (0x558b60 and 0x558d50 each hold the full body).
template<bool forward>
bool cycleItem(Control* c)
{
    U32 id = at<U32>(c,0x200);
    I32 method = forward ? 0x108 : 0x110;
    if (!forward || !id || at<I32>(c,0x134)==5) id = slot<U32>(bag(c),method,id);
    if (at<bool>(c,0x204)) {
        if (id==0x31826fe5) id = slot<U32>(bag(c),method,id);
    } else {
        if (id==0xc316475b) id = slot<U32>(bag(c),method,id);
    }
    slot<void>(c,0x148,5);
    if (id==at<U32>(c,0x200) && (!forward || at<I32>(c,0x134)==5)) return false;
    at<U32>(c,0x200) = id;
    if (slot<I32>(bag(c),0xa8,id)>0) {
        if (auto* obj = giveItem(c,id)) {
            sub_055ea10(c,5,obj);
            slot<void>(at<void*>(c->m_pOwner,0x1090),0x48);
        }
    } else {
        at<I32>(c,0x130) = at<I32>(c,0x128);
        at<I32>(c,0x128) = at<I32>(c,0x134) = 5;
    }
    return true;
}
}

#include "unk/state-script.h"
#include "unk/ndlib-util.h"
namespace {
// Q14: `canFinish` is a template argument so that each caller gets its own copy of the body, as the
// originals do (0x560630 and 0x560f10 each hold the full body).
template<bool canFinish>
void itemEvent(Unk_MoveAction* a,Character* p,const void* event)
{
    auto* obj = resolve(target(a));
    if (!obj) return;
    auto id = [event](){ return sub_0a0c2a0(at<void*>(event,8)); };
    switch (id()) {
    case 0x7b732298:
        if (canFinish) {
            slot<void>(obj,0x6d8,p);
            at<bool>(a,0x45) = false;
        }
        break;
    case 0xe9b9a992: case 0xea149113: case 0x2d8d0581: case 0x441d9028:
    case 0x1b6bc2a9: case 0x2495aa28: case 0x4968500b: {
        U32 code = id();
        itemMessage(itemHandle(obj),code);
        break;
    }
    }
}
void animateItem(Process* obj,Unk_MoveAction* action,Unk_SsAnimateParams& params)
{
    auto sender = itemHandle(GetContextProcess());
    auto receiver = itemHandle(action ? resolve(target(action)) : obj);
    Unk_BoxedValue ret,args[4]{};
    args[0].m_type = 15;
    sub_0becb40(reinterpret_cast<void**>(&args[0]),&params);
    sub_0a71ca0(&ret,sender.m_pRec,sender.m_id,0x09a3f435,receiver.m_pRec,receiver.m_id,args,args+1,args+2,args+3);
}
void itemAnimFlags(Unk_SsAnimateParams& params,Character* p)
{
    U32& flags = at<U32>(&params,0x70);
    flags = (flags&~1u) | at<U8>(sub_09fa7b0(sub_07dcc00(p)),0x10a);
}
}

extern U8 g_15f769c;
extern void* vt_14be938[];
extern void* vt_14be858[];
extern void* vt_14be7e8[];
bool sub_0a09980(Unk_ArmIk*,void*,U32,U32,float,float);

#include "unk/nd-prop-spawn.h"
void* sub_07e05f0(Process*);
namespace {
// Q14: `caller` gives each caller its own copy of the body, as the originals have (0x55a080 and
// 0x55a860 each hold it).
template<U32 caller>
inline Process* resumeItem(Control* c)
{
    auto* obj = slot<Process*>(c,0x110);
    c->CreateAction(3);
    auto* a = (Unk_MoveAction*)::operator new(0x48);
    auto h = itemHandle(obj);
    itemAction(a,h,slot<I32>(c,0xa0,obj),vt_14be698);
    c->sub_07f4cd0(1,a);
    return obj;
}
struct PropTable {
    I32 count;
    const Locator* offsets;
    U32 anim, joint;
};
const PropTable* props(Control* c)
{
    U32 key = sub_049e590(c->m_pOwner) ?
        (sub_055bb60(c) ? 0x75ca4117 : 0x9d3ec934) : 0x3f4828d3;
    return (const PropTable*)LookupPointer(key);
}
Unk_ProcessHandle& propHandle(Control* c,U32 i) { return at<Unk_ProcessHandle*>(c,0x1d8)[i]; }
void attachProps(Control* c,NdGameObject* parent,const PropTable* table,U32 limit)
{
    for (U32 i=0; i<limit && i<at<U32>(c,0x1e0); ++i) {
        auto* obj = static_cast<NdAttachableObject*>(resolve(propHandle(c,i)));
        if (!obj) continue;
        obj->sub_07d47f0(parent,g_115ae20.m_value);
        auto* sys = (Unk_AttachSystem*)sub_07e05f0(parent);
        obj->sub_07d47f0(parent,FindPointIndexById(sys,table->joint));
        at<Locator>(obj,0x3f0) = table->offsets[i];
    }
}
}

extern U8 g_15f769a,g_15f769b;
struct Unk_NdMessageManager;
bool sub_0841560(Unk_NdMessageManager*,U32);

extern U8 g_164a780[];
bool sub_0835a10(void*,U32,U32);
extern U8* const g_1512d60;
#include "unk/simd-vec.h"
namespace {
// Local +Z in the player's world frame. The final unpack duplicates Y in W.
__m128 itemForward(Character* player)
{
    auto ws = at<BoundFrame>(player,0xd0).GetLocatorWs();
    __m128 q = ws.m_rot.m;
    float x = 2.f*(q[0]*q[2]+q[3]*q[1]);
    float y = 2.f*(q[1]*q[2]-q[3]*q[0]);
    float z = 1.f-2.f*(q[0]*q[0]+q[1]*q[1]);
    return _mm_setr_ps(x,y,z,y);
}
void releaseOldItem(Control* c,I32 index,ProcessWeaponBase* obj)
{
    auto h = itemHandle(obj);
    Unk_BoxedValue ret,args[4]{};
    sub_0a71ca0(&ret,nullptr,0,0xf713c7dc,h.m_pRec,h.m_id,args,args+1,args+2,args+3);
    if (sub_0a7f180(obj,0xc82fa912) && !at<U8>(&ret,0)) {
        auto dir = itemForward(c->m_pOwner);
        if (at<I32>(c,0x128)!=index) dir = -dir;
        dir += _mm_setr_ps(0,.5f,0,.5f);
        Unk_Vec4 velocity = dir*UnkV_RsqrtNR(UnkV_Dot3(dir,dir))*_mm_set1_ps(5.f);
        Unk_Vec4 zero = _mm_setzero_ps();
        obj->sub_07d6dc0(&velocity,&zero,false,false,.2f);
        itemMessage(itemHandle(obj),0x271af020);
    }
    sub_055ad90(c,index,nullptr);
}
void itemPickupPosition(Control* c,Process* obj,Unk_Vec4* position)
{
    auto dir = itemForward(c->m_pOwner);
    __m128 point = position->m;
    auto ws = at<BoundFrame>(c->m_pOwner,0xd0).GetLocatorWs();
    auto delta = point-(ws.m_pos.m-dir*_mm_set1_ps(.25f));
    auto distance = UnkV_SafeSqrt(UnkV_Dot3(delta,delta));
    if (!(UnkV_Dot3(dir,delta*UnkV_RecipNR(distance))[0]>0.f && distance[0]<1.5f)) return;
    auto h = itemHandle(obj);
    Unk_BoxedValue ret,args[4]{};
    args[0].m_type = 12;
    sub_0becb40(reinterpret_cast<void**>(args),position);
    args[1].m_type = 6;
    float t = (distance[0]-.8f)/.7f;
    at<float>(args+1,0) = (1.f-(t<0 ? 0.f : t>1 ? 1.f : t))*.2f;
    sub_0a71ca0(&ret,nullptr,0,0x62a2de03,h.m_pRec,h.m_id,args,args+1,args+2,args+3);
}
}
#include "unk/game-hud.h"

extern void* vt_14be778[];
extern void* vt_14be9a8[];
extern void* vt_14bea18[];

// @func 0x00054ea20
void sub_054ea20(PlayerItems::List* list)
{
    __builtin_memset(list,0,sizeof(*list));
    for (auto& e : list->entries) e.m_slot = -1;
}

// @func 0x00054eaf0
PlayerItems::Entry* sub_054eaf0(U32 id, PlayerItems::List* list)
{
    return lookup(id,list);
}

// @func 0x00054eb30
PlayerItems::Entry* sub_054eb30(I32 index, PlayerItems::List* list)
{
    return U32(index)>14 ? nullptr : &list->entries[index];
}

// @func 0x00054eb50
const PlayerItems::Entry* sub_054eb50(U32 id, const PlayerItems::List* list)
{
    return lookup(id,list);
}

// @func 0x00054eb90
const PlayerItems::Entry* sub_054eb90(I32 index, const PlayerItems::List* list)
{
    return U32(index)>14 ? nullptr : &list->entries[index];
}

// @func 0x00054ebb0
PlayerItems::Entry* sub_054ebb0(U32 id, PlayerItems::List* list)
{
    return owned(id,list);
}

// @func 0x00054ec40
const PlayerItems::Entry* sub_054ec40(U32 id, const PlayerItems::List* list)
{
    return owned(id,list);
}

// @func 0x00054ecd0
bool sub_054ecd0(U32 id, const PlayerItems::List* list)
{
    return owned(id,list) != nullptr;
}

// @func 0x00054ed60
void* sub_054ed60()
{
    auto* c = new (::operator new(0x590)) MoveActionController;
    at<void**>(c,0) = vt_14be1f8 + 2;
    for (I32 i = 0; i < 9; ++i) assign(handle(c,i),nullptr);
    sub_054ea20(&at<List>(c,0x210));
    for (I32 i = 0x128; i <= 0x134; i += 4) at<I32>(c,i) = -1;
    at<I32>(c,0x138) = 0;
    at<U64>(c,0x140) = 0;
    at<Unk_ProcessHandle*>(c,0x1d8) = nullptr;
    at<U32>(c,0x1e0) = 0;
    at<I32>(c,0x1e4) = 1;
    at<bool>(c,0x1e8) = at<bool>(c,0x1e9) = at<bool>(c,0x1ec) = false;
    at<__m128i>(c,0x1f0) = _mm_setr_epi32(0,0,0,2);
    at<U32>(c,0x200) = at<U32>(c,0x208) = 0;
    at<bool>(c,0x204) = at<bool>(c,0x588) = false;
    return c;
}

// @func 0x00054efc0
I32 sub_054efc0(const void* pList, I32 kind, Unk_54efc0Entry* out, I32 maxCount)
{
    if (maxCount <= 0) return 0;
    auto& entries = static_cast<const List*>(pList)->entries;
    switch (kind) {
    case 2: copyEntry(*out,entries[15]); return 1;
    case 4: copyEntry(*out,entries[16]); return 1;
    case 6: copyEntry(*out,entries[17]); return 1;
    case 0: case 1: break;
    default: return 0;
    }
    I32 count = 0;
    for (I32 i = 0; i < 15; ++i) {
        auto& e = entries[i];
        if (!at<bool>(&e,0x28) || !e.m_id) continue;
        auto* def = sub_06be9d0(e.m_id);
        if (!def || def->m_slotKind != kind) continue;
        copyEntry(out[count++],e);
        if (count >= maxCount) break;
    }
    return count;
}

// @func 0x00054f120
PlayerItems::Entry* sub_054f120(U32 id, PlayerItems::List* list)
{
    return byKind(id,list);
}

// @func 0x00054f1a0
const PlayerItems::Entry* sub_054f1a0(U32 id, const PlayerItems::List* list)
{
    return byKind(id,list);
}

// @func 0x00054f220
void sub_054f220(PlayerItems::Entry* entries)
{
    for (I32 i = 0; i < 15; ++i) {
        auto& e = entries[i];
        I32 kept = -1;
        if (active(e) && e.m_id) {
            I32 slot = e.m_slot;
            if (auto* def = sub_06be9d0(e.m_id)) {
                switch (def->m_slotKind) {
                case 0: kept = U32(slot) < 2 ? slot : -1; break;
                case 1: kept = (slot & ~1) == 2 ? slot - 2 : -1; break;
                }
            }
        }
        e.m_slot = kept;
    }
}

// @func 0x00054f2c0
void sub_054f2c0(PlayerItems::Entry* entries)
{
    for (I32 i = 0; i < 15; ++i) {
        auto& e = entries[i];
        I32 kept = -1;
        if (active(e) && e.m_id) {
            I32 slot = e.m_slot;
            auto* def = sub_06be9d0(e.m_id);
            if (def && def->m_slotKind == 0) kept = U32(slot) < 2 ? slot : -1;
        }
        e.m_slot = kept;
    }
}

// @func 0x00054f350
bool sub_054f350(U32 playerIndex, I32 ammo, I32 capacity, U32 id, I32* cost, I32* amount)
{
    auto* price = sub_0403a70(g_15dd368) && sub_06c3fc0(id) ? sub_039cea0(id,0) : nullptr;
    if (!price) {
        *cost = *amount = 0;
        return false;
    }
    I32 batch = at<I32>(price,0x18);
    I32 unit = at<I32>(price,0x1c);
    I32 rank = sub_0405600(g_15dd368,playerIndex,sub_0387820(playerIndex,id));
    I32 adjusted = sub_0403fc0(id,unit,rank);
    if (adjusted >= 0) unit = adjusted;
    I32 gap = capacity - ammo;
    if (gap > 0) {
        *amount = gap <= batch ? gap : batch;
        unit *= *amount;
    }
    float rate = g_151dbf8.sub_038d6a0(0x93469e9b,0,1.f,nullptr);
    *cost = I32(rate * float(unit));
    float steps = float(*cost)/5.f;
    *cost = 5 * I32(steps-floorf(steps) < .5f ? floorf(steps) : __builtin_ceilf(steps));
    if (gap <= 0) *amount = 0;
    return gap > 0;
}

// @func 0x00054f530
I32 sub_054f530(U32 index)
{
    if (index < 2) return 0;
    // Q14: the pair 2, 3 is tested with one mask, as in the original.
    if ((index & ~1u) == 2) return 1;
    else if (index == 4) return 2;
    else if (index == 7) return 4;
    return -1;
}

// @func 0x00054f570
void sub_054f570(PlayerItems::Control* c)
{
    c->MoveActionController::~MoveActionController();
}

// @func 0x00054f590
void sub_054f590(PlayerItems::Control* c)
{
    sub_054f570(c);
    ::operator delete(c);
}

// @func 0x00054f5c0
void sub_054f5c0(PlayerItems::Control* c, intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    auto& ptr = at<uintptr_t>(c,0x1d8);
    if (ptr && ptr >= lo && ptr < hi) ptr += delta;
    c->MoveActionController::vf_18(delta,lo,hi);
}

// @func 0x00054f5f0
void sub_054f5f0(PlayerItems::Control* c)
{
    c->MoveActionController::vf_20();
    slot<void>(at<void*>(c->m_pOwner,0x10d0),0x50,.6f);
    for (I32 i = 0; i < 9; ++i) {
        auto* obj = item(c,i);
        sub_055ad90(c,i,nullptr);
        sub_0a7f5b0(obj);
    }
    // Q14: Index the handle array at pointer width.
    for (size_t i = 0; i < at<U32>(c,0x1e0); ++i) {
        auto& h = at<Unk_ProcessHandle*>(c,0x1d8)[i];
        if (Unk_ProcessFromHandleUnchecked(h)) sub_0a7f5c0(h.m_pRec,h.m_id);
    }
}

// Handle whose constructor clears both words one by one [V 0x54f8c0].
struct EmptyHandle : Unk_ProcessHandle { EmptyHandle() { m_pRec = nullptr; m_id = 0; } };

// @func 0x00054f810
void sub_054f810(PlayerItems::Control* c, Character* p, const void* config)
{
    c->MoveActionController::vf_10(p,sub_049dc80(p));
    at<U32>(c,0x208) = at<U32>(config,0x370);
    slot<void>(c,0x40);
    auto* count = (const I32*)LookupPointer(sub_049e590(c->m_pOwner) ? 0x9d3ec934 : 0x3f4828d3);
    if (!count) {
        slot<void>(c,0x38,p,config);
        return;
    }
    const I64 n = *count;
    if (n > 0) {
        at<U32>(c,0x1e0) = 0;
        at<Unk_ProcessHandle*>(c,0x1d8) = new EmptyHandle[n];
    }
    slot<void>(c,0x38,p,config);
}

// @func 0x00054f900
void sub_054f900(PlayerItems::Control* c, Character* p, PlayerItems::List* list)
{
    at<U32>(c,0x200) = 0;
    at<I32>(c,0x134) = 5;
    for (I32 i=15; i<18; ++i) {
        auto& e = list->entries[i];
        if (!active(e)) continue;
        if (i==16) {
            Entry copy = e;
            copy.m_id = 0x6cc50261;
            slot<void>(c,0x478,&copy,true,true);
        } else slot<void>(c,0x478,&e,true,true);
    }
    for (I32 i=0; i<15; ++i) sub_055af40(c,&list->entries[i]);
    if (U32 id = slot<U32>(bag(c),0x100)) slot<void>(c,0x470,id);
    sub_055b170(c);
    auto& local = at<List>(c,0x210);
    if (auto* tracker = Unk_NetIsNetGame() ? sub_03f42e0(g_15d5d40,p) : nullptr) {
        Entry copy[15];
        __builtin_memcpy(copy,local.entries,sizeof(copy));
        for (auto& e : copy) {
            if (!active(e)) continue;
            I32 level = (signed char)sub_0389f90(tracker,e.m_id);
            auto* def = sub_06c2540(e.m_id);
            if (!def) continue;
            auto* obj = static_cast<ProcessWeaponBase*>(item(c,e.m_slot));
            for (I32 i=0; i<11; ++i) {
                I32 maximum = at<I32>(def,i*16);
                I32 n = level<maximum ? level : maximum;
                e.pad_08[i] = U8(n);
                if (obj) {
                    I32 bonus = at<I32>(sub_06bfbf0(obj),0xc)==1 ?
                        I32(floorf(sub_0389290(tracker,0xcfc91149,0.f,nullptr))) : 0;
                    obj->sub_06c23f0(i,(signed char)n,bonus);
                }
                if (i==10 && n>0) {
                    auto* rows = at<const void*>(def,0xa8);
                    I32 amount = at<I32>(at<const void*>(rows,n*32-16),8);
                    if (amount>0) sub_055b750(c,e.m_id,amount,true);
                }
            }
        }
    }
    for (I32 kind=0; kind<2; ++kind) {
        if (validItem(c,2*kind)) continue;
        Entry candidates[8];
        I32 count = sub_054efc0(&local,kind,candidates,8);
        for (I32 i=0; i<count; ++i) {
            if (active(candidates[i]) && candidates[i].m_slot<0) {
                slot<bool>(c,0x440,kind*2,candidates[i].m_id);
                sub_0776d40(&g_1642b90,kind ?
                    "No longgun assigned to slot even though we have longguns in our inventory: Replacing with %s\n" :
                    "No pistol assigned to slot even though we have pistols in our inventory: Replacing with %s\n","");
                break;
            }
        }
    }
    slot<void>(c,0x1c0);
    at<I32>(c,0x128) = -1;
    auto& selected = at<I32>(c,0x134);
    selected = list->flags;
    if (U32(selected)<=3) {
        if (auto* obj = item(c,selected))
            at<U32>(c,0x1f0) = at<U32>(c,0x1f4) = sub_06c0f30(obj);
        at<I32>(c,selected>1 ? 0x1fc : 0x1f8) = selected;
    }
    auto* obj = static_cast<ProcessWeaponBase*>(item(c,selected));
    if (obj && obj->sub_06c1630()) at<U32>(c,0x1f4) = sub_06c0f30(obj);
    slot<void>(c,0x488,selected);
    at<U16>(c,0x1ea) = 0;
    at<bool>(c,0x1ed) = false;
}

// @func 0x0005500a0
void sub_05500a0(PlayerItems::Control* c)
{
    List blank;
    sub_054ea20(&blank);
    sub_0559910(c,&blank);
}

// @func 0x000550280
void sub_0550280(PlayerItems::Control* c, U64 value, U32 mode)
{
    for (I32 i=0; i<7; ++i)
        if (auto* obj = item(c,i)) vfn<void(Process*,U64,U32)>(obj,0x298)(obj,value,mode);
    if (at<Unk_ProcessHandle*>(c,0x1d8)) {
        for (U64 i=0; i<at<U32>(c,0x1e0); ++i) {
            if (auto* obj = resolve(at<Unk_ProcessHandle*>(c,0x1d8)[i]))
                vfn<void(Process*,U64,U32)>(obj,0x298)(obj,value,mode);
        }
    }
}

// @func 0x0005504a0
bool sub_05504a0(PlayerItems::Control* c, I32 index)
{
    slot<void>(c,0x388,-1.f);
    at<I32>(c,0x134) = index;
    return true;
}

// @func 0x0005504d0
bool sub_05504d0(PlayerItems::Control* c, I32 index, bool flag)
{
    if (!item(c,index) || at<I32>(c,0x128)==index || !changeItem(c,index,flag)) return false;
    at<I32>(c,0x134) = index;
    return true;
}

// @func 0x000550530
bool sub_0550530(PlayerItems::Control* c, bool flag)
{
    return changeItem(c,at<I32>(c,0x134),flag);
}

// @func 0x000550550 sym=_Z11sub_0550550P20MoveActionControllerib
bool sub_0550550(PlayerItems::Control* c, I32 index, bool fast)
{
    // SwitchToWeapon. +0x128 holds -2 between scheduling the actions and
    // entering the destination phase. +0x130 preserves the last actual slot.
    auto& current = at<I32>(c,0x128);
    auto& destination = at<I32>(c,0x12c);
    auto& previous = at<I32>(c,0x130);
    auto& selected = at<I32>(c,0x134);
    auto& phase = at<I32>(c,0x138);
    RECON_ASSERT(index!=-2,"weapon != DC::kWeaponSlotSwitchingWeapons",PLAYER_ITEM_FILE,"SwitchToWeapon",0x87d);
    at<I32>(c,0x144) = playerFrame(c);
    if (current==index || !slot<bool>(c,0x448,index)) return false;
    bool prior = slot<Process*>(c,0x110) &&
                 vfn<bool(Control*,Process*)>(c,0x370)(c,slot<Process*>(c,0x110));
    if (c->sub_07f4f20(1,false)) sub_055c080(c);
    auto* seq = sub_049dc80(c->m_pOwner);
    auto* next = static_cast<ProcessWeaponBase*>(item(c,index));
    auto* old = slot<ProcessWeaponBase*>(c,0x110);
    if (!next && index!=-1) return false;
    if (auto* cam = itemCamera(screen(c))) slot<void>(cam,0x288,0);
    if (phase==11) slot<void>(c,0x480,1);
    if (old && (at<U8>(old,0x748)&0x10)) {
        slot<void>(c,0x238,old);
        phase = 0;
    }
    if (index==-1) {
        if (!phase) return false;
        sub_0017270(g_1565d90,0x29e4fc22,c->m_pOwner,nullptr,&g_16207d0,nullptr);
    }

    auto clear = [c,seq]() {
        if (auto* a = c->sub_07f4f20(1,false)) seq->RemovePlayerMoveAction(a,1);
        c->sub_07f4e80(1,true);
    };
    auto append = [c,next,&index](I32 actionId,void** table) {
        c->CreateAction(actionId);
        auto* a = (Unk_MoveAction*)::operator new(0x48);
        itemAction(a,itemHandle(next),index,table);
        c->sub_07f4cd0(1,a);
    };
    auto queueSwitch = [c,next,&index](Process* from,I32 fromIndex) {
        c->CreateAction(10);
        auto* a = (Unk_MoveAction*)::operator new(0x68);
        itemAction(a,itemHandle(next),index,vt_14be858);
        assign(at<Unk_ProcessHandle>(a,0x48),from);
        at<I32>(a,0x58) = fromIndex;
        c->sub_07f4cd0(1,a);
    };
    auto reset = [&]() {
        c->sub_07f4e80(1,true);
        slot<void>(itemAnim(c->m_pOwner),0x50,.6f);
        slot<void>(c,0x3b0,.2f);
        if (current!=-2) previous = current;
        current = -1;
        phaseChange(c,0);
    };
    switch (phase) {
    case 0:
        if (index==-1) return false;
        sub_0017270(g_1565d90,0x6cde0401,c->m_pOwner,nullptr,&g_16207d0,nullptr);
        if (slot<bool>(at<void*>(c->m_pOwner,0x1198),0x58)) c->sub_07f4e80(1,true);
        append(1,vt_14be778);
        append(2,vt_14be7e8);
        slot<void>(c,0x488,index);
        phaseChange(c,1);
        break;
    case 1: {
        if (index==destination) return false;
        if (index==-1) {
            reset();
            return true;
        }
        bool direct = slot<bool>(c,0x150,&destination,&index,fast);
        c->sub_07f4e80(1,true);
        if (direct) {
            if (old)
                if (auto* info = old->sub_06c05a0())
                    if (at<bool>(info,0x8c)) itemMessage(itemHandle(old),0xf57ba7ff);
            append(2,vt_14be7e8);
        } else {
            queueSwitch(old,destination);
            append(2,vt_14be7e8);
            RECON_ASSERT(destination!=-1,"m_destinationWeapon != DC::kWeaponSlotNoWeapon",PLAYER_ITEM_FILE,"SwitchToWeapon",0x900);
            phaseChange(c,9);
        }
        slot<void>(c,0x3b0,.2f);
        previous = destination;
        break;
    }
    case 2: case 3: {
        I32 from = phase==2 ? destination : current;
        if (index==from) return false;
        if (index==-1) sub_055cb60(c,old,slot<I32>(c,0x88),fast);
        else if (index>=0) sub_055cd40(c,old,from,next,index,fast);
        break;
    }
    case 4:
        if (index==-1 && fast) {
            RECON_ASSERT(current>=0,"m_currentWeapon >= DC::kWeaponSlotFirstWeapon",PLAYER_ITEM_FILE,"SwitchToWeapon",0x937);
            sub_055cb60(c,old,slot<I32>(c,0x88),true);
        } else {
            if (index<0 || index==current) return false;
            RECON_ASSERT(current>=0,"m_currentWeapon >= DC::kWeaponSlotFirstWeapon",PLAYER_ITEM_FILE,"SwitchToWeapon",0x93c);
            sub_055cd40(c,old,current,next,index,fast);
        }
        break;
    case 5:
        if (index<0 || index==current) return false;
        sub_055cd40(c,old,current,next,index,fast);
        sub_049dc80(c->m_pOwner)->sub_07f4680(0xc951040d);
        break;
    case 6: case 7:
        if (index==-1) {
            if (phase!=6 || !fast) return false;
            slot<void>(c,0x388,-1.f);
            return true;
        }
        if (index==previous) {
            clear();
            append(2,vt_14be9a8);
            phaseChange(c,2);
        } else {
            c->sub_07f4dd0(1,false);
            append(10,vt_14bea18);
            append(2,vt_14be7e8);
            phaseChange(c,9);
        }
        break;
    case 8:
        if (index==-1) {
            if (!fast) return false;
            slot<void>(c,0x278);
            return true;
        }
        if (index!=previous) {
            slot<void>(c,0x388,-1.f);
            return changeItem(c,index);
        }
        clear();
        append(1,vt_14be9a8);
        append(2,vt_14be7e8);
        phaseChange(c,1);
        break;
    case 9:
        if (index==-1) {
            if (c->sub_07f4f50(1,false)==9) {
                c->sub_07f4dd0(1,false);
                c->CreateAction(8);
                auto* a = (Unk_MoveAction*)::operator new(0x48);
                auto h = itemHandle(old);
                itemAction(a,h,slot<I32>(c,0xa0,old),vt_14bea88);
                c->sub_07f4cd0(1,a);
                phaseChange(c,fast ? 7 : 6);
            } else if (c->sub_07f4f50(1,false)==10) reset();
        } else {
            if (index==destination) return false;
            bool reverse = index==previous;
            Process* from = old;
            if (!reverse) {
                RECON_ASSERT(previous!=-1 && previous!=-2,"m_prevWeapon != DC::kWeaponSlotNoWeapon && m_prevWeapon != DC::kWeaponSlotSwitchingWeapons",PLAYER_ITEM_FILE,"SwitchToWeapon",0x9b9);
                from = item(c,previous);
                RECON_ASSERT(from,"pPrevWeaponProc",PLAYER_ITEM_FILE,"SwitchToWeapon",0x9bb);
            }
            if (c->sub_07f4f50(1,false)==9) {
                if (reverse) {
                    c->sub_07f4e80(1,true);
                    append(2,vt_14be9a8);
                    phaseChange(c,1);
                } else {
                    c->sub_07f4dd0(1,false);
                    queueSwitch(from,previous);
                    append(2,vt_14be7e8);
                }
            } else if (c->sub_07f4f50(1,false)==10) {
                c->sub_07f4e80(1,true);
                RECON_ASSERT(from,reverse ? "pCurrentWeaponProc" : "pPrevWeaponProc",PLAYER_ITEM_FILE,"SwitchToWeapon",reverse ? 0x9ae : 0x9cd);
                append(10,vt_14bea18);
                append(2,vt_14be7e8);
            }
        }
        break;
    default:
        RECON_ASSERT(false,"!\"Weapon controller encountered an invalid state!\"",PLAYER_ITEM_FILE,"SwitchToWeapon",0xa00);
    }

    if (index>=0) selected = index;
    else if (index==-1) at<bool>(c,0x1eb) = false;
    if (current!=-2) previous = current;
    current = -2;
    destination = index;
    RECON_ASSERT(destination!=-2,"m_destinationWeapon != DC::kWeaponSlotSwitchingWeapons",PLAYER_ITEM_FILE,"SwitchToWeapon",0xa15);
    sub_04e04b0(c->m_pOwner);
    slot<void>(at<void*>(c->m_pOwner,0x1090),0x48);
    slot<void>(at<void*>(c->m_pOwner,0x1098),0x108);
    at<bool>(c,0x1eb) = false;
    if (item(c,destination) && slot<bool>(c,0x370,item(c,destination)) && !prior) itemEvent(0x21921ed7);
    if (next) {
        if (index==5) at<U32>(c,0x200) = sub_06c0f30(next);
        else if (U32(index)<=3) {
            at<U32>(c,0x1f0) = sub_06c0f30(next);
            at<I32>(c,selected>1 ? 0x1fc : 0x1f8) = selected;
        }
        if (next->sub_06c1630()) at<U32>(c,0x1f4) = sub_06c0f30(next);
    }
    return true;
}

// @func 0x000552090
void sub_0552090(PlayerItems::Control* c, I32 index, I32 mode)
{
    auto available = [c]() {
        return slot<Process*>(c,0x110) && slot<bool>(c,0x370,slot<Process*>(c,0x110));
    };
    bool prior = available();
    auto& current = at<I32>(c,0x128);
    if (index!=current) {
        if (current!=-2) at<I32>(c,0x130) = current;
        current = at<I32>(c,0x12c) = at<I32>(c,0x134) = index;
        sub_04e04b0(c->m_pOwner);
        slot<void>(at<void*>(c->m_pOwner,0x1090),0x48);
        slot<void>(at<void*>(c->m_pOwner,0x1098),0x108);
        at<bool>(c,0x1eb) = false;
        slot<void>(c,0x1b0,at<I32>(c,0x130));
        phaseChange(c,index<0 ? 0 : 3);
    }
    slot<void>(c,0x480,mode);
    slot<void>(itemAnim(c->m_pOwner),0x50,.6f);
    if (at<I32>(c,0x138)==3) {
        auto* obj = item(c,current);
        WeaponSetWeaponOverlayBase(c->m_pOwner,obj);
    }
    if (available() && !prior) itemEvent(0x21921ed7);
}

// @func 0x0005522d0
void sub_05522d0(PlayerItems::Control* c, I32 mode)
{
    if (vfn<Process*(Control*,I32)>(c,0x108)(c,at<I32>(c,0x1f8)))
        vfn<void(Control*,I32,I32)>(c,0x70)(c,at<I32>(c,0x1f8),mode);
}

// @func 0x000552310
void sub_0552310(PlayerItems::Control* c, I32 mode)
{
    if (vfn<Process*(Control*,I32)>(c,0x108)(c,at<I32>(c,0x1fc)))
        vfn<void(Control*,I32,I32)>(c,0x70)(c,at<I32>(c,0x1fc),mode);
}

struct SlotPair { I32 current, next; };   // +0x128, +0x12c; names INFERRED
static inline bool usesNextSlot(PlayerItems::Control* c, SlotPair slots)   // passed by value: read as one qword [V 0x552359]
{
    return slots.current==-2 && slots.next!=-1 && item(c,slots.next);
}

// @func 0x000552350
I32 sub_0552350(PlayerItems::Control* c)
{
    if (usesNextSlot(c,at<SlotPair>(c,0x128)))
        return at<I32>(c,0x12c);
    return at<I32>(c,0x128);
}

// @func 0x0005523a0
I32 sub_05523a0(PlayerItems::Control* c)
{
    // Q14: Match the branch order at the return.
    I32 id = at<I32>(c,0x128);
    if (id == -2) id = at<I32>(c,0x130);
    return id;
}

// @func 0x0005523c0
I32 sub_05523c0(PlayerItems::Control* c)
{
    return at<I32>(c,0x134);
}

// @func 0x0005523d0
I32 sub_05523d0(PlayerItems::Control* c, Process* obj)
{
    if (obj)
        for (I32 i = 0; i < 9; ++i)
            if (resolveItem(handle(c,i))==obj) return i;
    return -3;
}

// @func 0x0005524c0
I32 sub_05524c0(PlayerItems::Control* c)
{
    if (validItem(c,0)) return 0;
    return validItem(c,1) ? 1 : -1;
}

// @func 0x000552520
I32 sub_0552520(PlayerItems::Control* c)
{
    if (validItem(c,2)) return 2;
    return validItem(c,3) ? 3 : -1;
}

// @func 0x000552580
bool sub_0552580(PlayerItems::Control* c)
{
    return slot<I32>(c,0xa8) != -1;
}

// @func 0x0005525a0
bool sub_05525a0(PlayerItems::Control* c)
{
    return slot<I32>(c,0xb0) != -1;
}

// @func 0x0005525c0
bool sub_05525c0(PlayerItems::Control* c)
{
    return slot<I32>(c,0x90)==2 || slot<I32>(c,0x90)==3;
}

// @func 0x000552600
bool sub_0552600(PlayerItems::Control* c)
{
    return slot<I32>(c,0x90)==4;
}

// @func 0x000552620
bool sub_0552620(PlayerItems::Control* c)
{
    return changeItem(c,at<I32>(c,0x1f8));
}

// @func 0x000552640
bool sub_0552640(PlayerItems::Control* c)
{
    return changeItem(c,at<I32>(c,0x1fc));
}

// @func 0x000552660
bool sub_0552660(PlayerItems::Control* c)
{
    auto* obj = selectedItem(c);
    return obj && sub_06c1220(obj) == 0;
}

// @func 0x000552690
bool sub_0552690(PlayerItems::Control* c)
{
    auto* obj = selectedItem(c);
    return obj && sub_06c1220(obj) == 1;
}

// @func 0x0005526c0
bool sub_05526c0(PlayerItems::Control* c, U32 id)
{
    return selectById<false>(c,id);
}

// @func 0x000552790
bool sub_0552790(PlayerItems::Control* c, U32 id)
{
    return selectById<true>(c,id);
}

// @func 0x000552870
Process* sub_0552870(PlayerItems::Control* c, I32 index)
{
    return U32(index)<=8 ? Unk_ProcessFromHandle(handle(c,index)) : nullptr;
}

// @func 0x000552910
Process* sub_0552910(PlayerItems::Control* c)
{
    // Q14: fetch the virtual item accessor before selecting the active slot.
    return vfn<Process*(Control*, I32)>(c, 0x108)(c, at<I32>(c, 0x128) == 8 ? 8 : at<U8>(c, 0x134));
}

// @func 0x000552940
Process* sub_0552940(PlayerItems::Control* c, U32 id)
{
    for (I32 i = 0; i < 9; ++i) {
        auto* obj = item(c,i);
        if (obj && sub_06c0f30(obj)==id) return obj;
    }
    return nullptr;
}

// @func 0x000552ad0
Process* sub_0552ad0(PlayerItems::Control* c)
{
    return item(c,at<I32>(c,0x130));
}

// @func 0x000552af0
I32 sub_0552af0(PlayerItems::Control* c)
{
    return at<I32>(c,0x1f8);
}

// @func 0x000552b00
void sub_0552b00(PlayerItems::Control* c, I32 index)
{
    at<I32>(c,0x1f8) = index;
}

// @func 0x000552b10
I32 sub_0552b10(PlayerItems::Control* c)
{
    return at<I32>(c,0x1fc);
}

// @func 0x000552b20
void sub_0552b20(PlayerItems::Control* c, I32 index)
{
    at<I32>(c,0x1fc) = index;
}

// @func 0x000552b30
void sub_0552b30(PlayerItems::Control* c, I32 index)
{
    auto* obj = item(c,index);
    if (!obj) return;
    slot<void>(c,0x388,-1.f);
    sub_055ad90(c,index,nullptr);
    sub_0a7f5b0(obj);
    if (index == 5) at<I32>(c,0x200) = 0;
    if (at<I32>(c,0x134)==index) {
        changeItem(c,-1);
        at<I32>(c,0x134) = -1;
    }
}

// Slots 0, 5 and 6, and 1 when asked for (masks 0x63 and 0x61 [V 0x552c0f 0x552c33]).
template<bool withSecond>
static inline bool isSideSlot(I32 index)
{
    bool result = false;
    switch (index) {
    case 0: case 5: case 6: result = true; break;
    case 1: result = withSecond; break;
    }
    return result;
}

// @func 0x000552bc0
bool sub_0552bc0(PlayerItems::Control* c, const I32* first, const I32* second, bool includeSecond)
{
    auto* a = vfn<Process*(Control*,I32)>(c,0x108)(c,*first);
    auto* b = vfn<Process*(Control*,I32)>(c,0x108)(c,*second);
    if (includeSecond) {
        switch (*first) {
        case 0: case 1: case 5: case 6: return isSideSlot<true>(*second);
        case 2: case 3:
            if (*second!=2 && *second!=3) return false;
            if (a && sub_06c11b0(a)==13) return false;
            return !b || sub_06c11b0(b)!=13;
        }
        return false;
    }
    switch (*first) {
    case 0: case 5: case 6: return isSideSlot<false>(*second);
    case 2: case 3:
        if (*second!=2 && *second!=3) return false;
        if (a && sub_06c11b0(a)==13) return false;
        return !b || sub_06c11b0(b)!=13;
    }
    return false;
}

// @func 0x000552ce0
U32 sub_0552ce0(PlayerItems::Control* c)
{
    return at<U32>(c,0x1f0);
}

// @func 0x000552cf0
I32 sub_0552cf0(PlayerItems::Control* c, bool firstPair)
{
    auto* prior = sub_06be9d0(at<U32>(c,0x1f0));
    I32 best = -1, bestScore = -1;
    const I32 last = firstPair ? 1 : 3;
    for (I32 i = 0; i <= last; ++i) {
        auto* obj = static_cast<ProcessWeaponBase*>(item(c,i));
        if (!obj || !obj->sub_06c1630()) continue;
        I32 score = prior && sub_06c1220(obj)==prior->m_slotKind ? 2 : 0;
        if (sub_06c0f30(obj)==at<U32>(c,0x1f0)) score |= 4;
        if (slot<I32>(obj,0x6b8)>0) score |= 9;
        else if (quantity(c,obj)>0) score |= 8;
        if (score > bestScore) {
            bestScore = score;
            best = i;
        }
    }
    return best;
}

// @func 0x000552f10
I32 sub_0552f10(PlayerItems::Control* c)
{
    auto* def = sub_06be9d0(at<U32>(c,0x1f4));
    if (def && def->m_slotKind==3 && slot<I32>(bag(c),0xa8,at<U32>(c,0x1f4))>0) {
        vfn<bool(Control*,U32,bool,bool)>(c,0x3e0)(c,at<U32>(c,0x1f4),false,false);
        return 5;
    }
    return slot<I32>(c,0x160,false);
}

// @func 0x000552f90
bool sub_0552f90(PlayerItems::Control* c, bool flag)
{
    if (at<bool>(c,0x1ea)) return false;
    I32 index = slot<I32>(c,0x160,flag);
    return index!=-3 && index!=at<I32>(c,0x128) && slot<bool>(c,0x58,index,true);
}

// @func 0x000552fe0
void sub_0552fe0(PlayerItems::Control* c, I32 index)
{
    if (U32(index)<=8) sub_055ea10(c,index,item(c,index));
}

// @func 0x000553020
void sub_0553020(PlayerItems::Control* c)
{
    slot<void>(c,0x178,at<I32>(c,0x1f8));
}

// @func 0x000553040
void sub_0553040(PlayerItems::Control* c)
{
    slot<void>(c,0x178,at<I32>(c,0x1fc));
}

// @func 0x000553060
void sub_0553060(PlayerItems::Control* c)
{
    auto* obj = static_cast<ProcessWeaponBase*>(currentItem(c));
    if (obj && !(at<U8>(obj,0x748)&0x10) &&
        (obj->sub_06c1390() || (obj->sub_06c10b0() && obj->sub_06c14d0()))) {
        if (at<I32>(c,0x128)==-2) {
            slot<void>(c,0x388,-1.f);
            slot<void>(c,0x178,at<I32>(c,0x130));
        }
    } else if (item(c,4)) {
        slot<void>(c,0x388,-1.f);
        slot<void>(c,0x178,4);
    }
}

// @func 0x000553140
I32 sub_0553140(PlayerItems::Control* c, bool flag)
{
    I32 i = at<I32>(c->m_pOwner,0x27a4);
    I32 next;
    switch (i) {
    case 3: next = 2; break;
    case 1: return 1;
    case 0: next = 1; break;
    default: next = 0; break;
    }
    return cycleFrom(c,next,flag);
}

// @func 0x0005531e0
I32 sub_05531e0(PlayerItems::Control* c, bool flag)
{
    I32 i = at<I32>(c->m_pOwner,0x27a4);
    I32 next;
    switch (i) {
    case 1: next = 0; break;
    case 3: return 3;
    case 2: next = 3; break;
    default: next = 2; break;
    }
    return cycleFrom(c,next,flag);
}

// @func 0x000553280
void sub_0553280(PlayerItems::Control* c)
{
    if (c->m_pOwner) {
        auto* obj = slot<Process*>(c->m_pOwner,0x720);
        if (obj && sub_06c0f30(obj)==0x95578cb4) return;
    }
    changeItem(c,-1);
}

// @func 0x0005532e0
void sub_05532e0(PlayerItems::Control* c, I32 index)
{
    sub_055ecf0(c,index);
}

// @func 0x0005532f0
void sub_05532f0(PlayerItems::Control* c)
{
    slot<void>(c,0x388,0.f);
}

// @func 0x000553300
void sub_0553300(PlayerItems::Control* c)
{
    for (I32 i = 0; i < 8; ++i) sub_055ecf0(c,i);
}

// @func 0x000553380
bool sub_0553380(PlayerItems::Control* c)
{
    return at<I32>(c,0x128)!=-1;
}

// @func 0x000553390
Process* sub_0553390(PlayerItems::Control* c)
{
    auto* obj = static_cast<ProcessWeaponBase*>(item(c,4));
    if (obj && at<U16>(obj,0x710)==0 && at<bool>(obj->sub_06c10b0(),0x28)) return obj;
    return nullptr;
}

// @func 0x0005533d0
Process* sub_05533d0(PlayerItems::Control* c)
{
    const U32 ids[] = {0x4419ee1d,0xed1ca185,0x8cf13d78};
    for (U32 id : ids) {
        auto* obj = slot<Process*>(c,0x118,id);
        if (obj && at<U16>(obj,0x710)) return obj;
    }
    return nullptr;
}

// @func 0x000553440
I32 sub_0553440(PlayerItems::Control* c, U32 id, bool replace)
{
    auto* def = sub_06be9d0(id);
    if (!def) return -1;
    I32 base = g_15202c0[def->m_slotKind];
    if (base!=0 && base!=2) return base;
    I32 best = replace && !Unk_NetIsNetGame() ? base : -1;
    I32 priority = 0;
    for (I32 i=base; i<base+2; ++i) {
        if (!slot<bool>(c,0x448,i)) continue;
        auto* obj = resolve(handle(c,i));
        I32 rank = 0;
        if (!obj) rank = 2;
        else if (sub_06c0f30(obj)==id) rank = 3;
        else if (replace && i==at<I32>(c,0x128)) rank = 1;
        if (rank>priority) {
            best = i;
            priority = rank;
        }
    }
    return best;
}

// @func 0x000553740
Process* sub_0553740(PlayerItems::Control* c, const PlayerItems::Entry* e, I32 index, bool notify)
{
    if (slot<Process*>(c,0x110)) slot<bool>(c,0x370,slot<Process*>(c,0x110));
    U32 id = e->m_id;
    auto* def = sub_06be9d0(id);
    if (!def) {
        sub_0c84610(6);
        sub_0c84a70("CreateWeaponProcess - no weapon-art-def for %s\n","");
        return nullptr;
    }
    auto* anim = sub_06bf180(id);
    if (!anim) {
        sub_0c84610(6);
        sub_0c84a70("CreateWeaponProcess - no player-weapon-art-def for %s\n","");
        return nullptr;
    }
    Unk_WeaponSpawnData data;
    data.m_78 = id;
    data.m_58 = handId(!at<bool>(anim,0));
    data.m_a4[0] = at<U32>(e,0x18);
    data.m_a4[1] = at<U32>(e,0x1c);
    auto* tracker = Unk_NetIsNetGame() ? sub_03f4800(g_15d5d40,c->m_pOwner) : nullptr;
    data.m_a4[2] = I32(tracker ? sub_0389290(tracker,0xa92deceb,0.f,nullptr) :
                                  slot<float>(bag(c),0x258,0xa92deceb,0.f));
    assign(at<Unk_ProcessHandle>(&data,0x40),c->m_pOwner);
    data.m_5c = at<U32>(anim,0x68);
    data.m_7c = e->m_ammo;
    data.m_89 = 1;
    data.m_a0 = at<U16>(e,0x14);
    __builtin_memcpy(&data.m_90,e->pad_08,11);
    data.m_a4[3] = at<U32>(e,0x24);
    auto* obj = static_cast<ProcessWeaponBase*>(sub_06be8f0(&data));
    if (obj) {
        if (id==0x6cc50261) {
            obj->ChangeParentProcess(g_1769bb0.field_f8);
            obj->sub_07d47f0(c->m_pOwner,g_115ae20.m_value);
            obj->sub_07d47f0(c->m_pOwner,obj->sub_07d4ae0(obj->sub_06c2040()).m_value);
            at<Locator>(obj,0x3f0) = obj->GetWeaponHolsterOffset();
            slot<void>(obj,0x668);
        }
        sub_055ad90(c,index,obj);
        I32 extra = slot<I32>(obj,0x6a8,data.m_7c,1.f);
        if (extra>0) {
            auto* list = bag(c);
            slot<void>(list,0x80,slot<U32>(obj,0x6b0),extra,true,false,false);
        }
        if (notify) slot<void>(obj,0x6d8,c->m_pOwner);
    } else {
        sub_0776d40(&g_1642b90,"Failed spawning weapon %s\n",at<const char*>(def,0x20));
        sub_055ad90(c,index,nullptr);
    }
    at<I32>(c,0x144) = playerFrame(c);
    return obj;
}

// @func 0x000553b80
bool sub_0553b80(PlayerItems::Control* c)
{
    return at<bool>(c,0x1ec) || sub_07be4e0(&at<Unk_PlayerJoypad>(c->m_pOwner,0x1cb0),0xe83a8507,false);
}

// @func 0x000553bb0
void sub_0553bb0(PlayerItems::Control* c, bool flag)
{
    I32 phase = at<I32>(c,0x138);
    switch (phase) {
    case 0:
        slot<bool>(c,0x60,true);
        break;
    case 3: case 5:
        c->sub_07f4e80(1,true);
        slot<void>(itemAnim(c->m_pOwner),0x50,.6f);
        if (phase==5 && slot<bool>(c,0x2c8) && flag) slot<void>(c,0x348,.2f);
        phaseChange(c,5);
        if (phase==5) sub_049dc80(c->m_pOwner)->sub_07f4680(0xc951040d);
        break;
    case 6: case 7: case 8:
        if (at<U32>(c,0x130)<=U32(-3)) changeItem(c,at<I32>(c,0x134));
        break;
    }
    at<bool>(c,0x1ec) = true;
    slot<void>(itemAnim(c->m_pOwner),0x60,true);
    at<I32>(c,0x144) = playerFrame(c);
}

// @func 0x000553d60
void sub_0553d60(PlayerItems::Control* c)
{
    auto* obj = slot<Process*>(c,0x110);
    I32 phase = at<I32>(c,0x138);
    if (obj) {
        if (phase==5) {
            drawAction<true>(c,obj);
        } else if (phase==11 || phase==4) {
            at<I32>(c,0x13c) = 3;
            setItemBlock(c,0xc951040d);
        }
    } else {
        slot<void>(c,0x388,-1.f);
    }
    at<bool>(c,0x1ec) = false;
    slot<void>(itemAnim(c->m_pOwner),0x60,false);
}

// @func 0x000553fc0
bool sub_0553fc0(PlayerItems::Control* c)
{
    return at<I32>(c,0x138)==5;
}

// @func 0x000553fd0 sym=_Z11sub_0553fd0P20MoveActionControllerP15Unk_54efc0EntryibbPKvbP8Unk_Vec4
bool sub_0553fd0(PlayerItems::Control* c, PlayerItems::Entry* data, I32 mode, bool replace, bool equip, const void* source, bool refresh, Unk_Vec4* position)
{
    if (!data || g_15f769d) return false;
    auto* def = sub_06be9d0(data->m_id);
    auto* info = sub_06bf230(data->m_id);
    if (!def || !info) return false;
    if (at<U32>(data,0x14)) slot<void>(bag(c),0x178,0xad62aa44,0);
    I32 index = slot<I32>(c,0x1e0,data->m_id,replace);
    auto* old = entry(c,data->m_id);
    bool fresh = !old || !active(*old) || old->m_id!=data->m_id || index==6;
    auto* list = slot<List*>(c,0x410);
    auto count = [list,def]() {
        Entry entries[8];
        return sub_054efc0(list,def->m_slotKind,entries,8);
    };
    I32 before = count();
    auto hud = [c]() { return (Unk_GameHud*)(g_1512a10+screen(c)*0x5f0); };
    auto message = [c](U32 id) {
        sub_0841560((Unk_NdMessageManager*)(g_1512d60+screen(c)*0x1d0),id);
    };
    auto tutorial = [&]() {
        ShowTutorialMessage(hud(),0x565d4b85,false,0);
        auto frame = [](){ return at<I32>(at<void*>(GetContextProcess(),0xb0),0x10); };
        at<I32>(&g_15198f8,0x2c) = frame();
        at<I32>(&g_15198f8,0x28) = frame();
    };
    auto notify = [&](I32 capacity) {
        message(0x87b5527a);
        sub_0611be0(hud(),data->m_id,data->m_ammo,0,capacity,4,source,5,-1,false);
    };
    if (index==-1) {
        if (!Unk_NetIsNetGame()) {
            sub_055b910(c,data,mode==1);
            if (fresh && !sub_049e590(c->m_pOwner) && U32(def->m_slotKind)<=1) {
                I32 after = count();
                if (before==1 && after>=2) tutorial();
            }
        }
        if (fresh && mode!=1 && U32(def->m_slotKind)<=1) notify(data->m_ammo);
        return false;
    }
    sub_055f050(c,data->m_id);
    auto* obj = static_cast<ProcessWeaponBase*>(item(inventory(c->m_pOwner),index));
    if (obj) sub_06c0f30(obj);
    auto add = [c](U32 id,I32 n){ slot<void>(bag(c),0x80,id,n,true,false,false); };
    if (index==5) {
        add(data->m_id,1);
        if (equip || slot<I32>(c,0x88)==5 || slot<I32>(c,0x88)==-1) {
            slot<bool>(c,0x3e0,data->m_id,true,false);
            item(c,5);
        }
        return true;
    }
    I32 amount = I32(data->m_ammo)<0 ? 0 : I32(data->m_ammo);
    if (obj && sub_06c0f30(obj)==data->m_id && index!=4) {
        if (U32 id = slot<U32>(obj,0x6b0)) {
            add(id,amount);
            if (refresh) slot<void>(obj,0x6d8,c->m_pOwner);
        }
        if (equip) changeItem(c,index,true);
        return true;
    }
    if (index==4 || fresh) {
        if (obj && ((index|2)==6 || Unk_NetIsNetGame())) releaseOldItem(c,index,obj);
        sub_055b910(c,data,true);
        slot<bool>(c,0x440,index,data->m_id);
        obj = static_cast<ProcessWeaponBase*>(item(c,index));
        if (!obj) {
            sub_0776d40(&g_1642b90,"Failed to Give Weapon %s\n","");
            return false;
        }
        if (U32(def->m_slotKind)<=1) {
            I32 after = count();
            if (before==1 && after>=2 && !sub_049e590(c->m_pOwner)) tutorial();
        }
    } else {
        auto* record = at<const void*>(info,0);
        U32 id = record ? at<U32>(record,0x70) : 0;
        if (id) {
            add(id,amount);
            if (equip) {
                I32 delta = I32(old->m_ammo)-amount;
                if (delta>0) add(id,delta);
                if (delta<0) slot<void>(bag(c),0x98,id,-delta);
                old->m_ammo = amount;
            }
        }
        slot<bool>(c,0x440,index,data->m_id);
        if (!equip) return true;
        obj = static_cast<ProcessWeaponBase*>(item(c,index));
        if (!obj) return false;
        sub_055ea10(c,index,obj);
    }
    itemPickupPosition(c,obj,position);
    if (sub_06c1510(obj)) {
        auto* seq = sub_049dc80(c->m_pOwner);
        auto h = itemHandle(obj);
        auto* dest = (Unk_ProcessHandle*)allocateBlock(seq);
        if (dest) {
            dest->m_pRec = h.m_pRec;
            dest->m_id = h.m_id;
        }
        seq->sub_07f4500(0xc4527b24,dest);
    }
    I32 stat = 0;
    sub_04f4990(g_0015eed78,&stat,0x7e3feb22);
    if (stat<=0) slot<void>(g_156a488,0x30);
    itemMessage(itemHandle(obj),0xf749ecc6);
    if (index!=7 && (slot<I32>(c,0x88)==index || slot<I32>(c,0x88)==-1)) sub_055ea10(c,index,obj);
    else {
        sub_055ecf0(c,index);
        if (!slot<Process*>(c,0x110)) {
            c->sub_07f4e80(1,true);
            phaseChange(c,0);
        }
    }
    slot<void>(at<void*>(c->m_pOwner,0x1090),0x48);
    if (fresh && obj && mode!=1 && U32(def->m_slotKind)<=1) notify(obj->sub_06c4880());
    bool unlock = false;
    switch (data->m_id) {
    case 0xb2a7bceb: case 0xc316475b: case 0x31826fe5: case 0x11a8d025:
        message(0x6d5e10c4);
        unlock = UnlockTutorialMessage(hud(),0x7e7b4549);
        if (data->m_id==0xb2a7bceb) unlock |= UnlockTutorialMessage(hud(),0xb2a7bceb);
        break;
    }
    if (data->m_id==0x18a76844 || data->m_id==0x2ce414c0)
        unlock |= UnlockTutorialMessage(hud(),data->m_id);
    if (unlock && !slot<bool>(g_156a488,0x50)) message(0x9251b270);
    return true;
}

// @func 0x000555190
void sub_0555190(PlayerItems::Control* c, bool clear)
{
    for (I32 i=0; i<7; ++i) slot<void>(c,0x148,i);
    if (clear) {
        List copy = *slot<List*>(c,0x410);
        for (I32 i=0; i<15; ++i) active(copy.entries[i]) = false;
        slot<void>(c,0x418,&copy);
    }
    at<I32>(c,0x134) = -1;
    at<I32>(c,0x128) = -1;
    at<I32>(c,0x130) = -1;
}

// @func 0x0005552f0
void sub_05552f0(PlayerItems::Control* c, Process* obj, bool clear)
{
    U32 id = obj ? sub_06c0f30(obj) : 0;
    for (I32 i=0; i<9; ++i)
        if (item(c,i)==obj) slot<void>(c,0x148,i);
    if (clear)
        if (auto* e = entry(c,id)) active(*e) = false;
}

// @func 0x0005554a0
void sub_05554a0(PlayerItems::Control* c)
{
    for (I32 i = 0; i < 7; ++i) slot<void>(c,0x230,i);
}

// @func 0x000555530
void sub_0555530(PlayerItems::Control* c, I32 index)
{
    sub_055bd00(c,index,true);
}

// @func 0x000555540
void sub_0555540(PlayerItems::Control* c, Process* obj)
{
    for (I32 i=0; i<9; ++i)
        if (item(c,i)==obj) sub_055bd00(c,i,true);
}

// @func 0x0005556c0
void sub_05556c0(PlayerItems::Control* c, PlayerItems::List* out)
{
    __builtin_memset(out,0,sizeof(*out));
    for (I32 i=0; i<15; ++i) copyEntry(out->entries[i],at<List>(c,0x210).entries[i]);
    sub_054f220(out->entries);
    const I32 indices[] = {4,7,6};
    for (I32 i=0; i<3; ++i) {
        auto& e = out->entries[15+i];
        auto* obj = item(c,indices[i]);
        if (obj) {
            active(e) = true;
            slot<void>(obj,0x6a0,&e);
            e.m_slot = indices[i];
        } else {
            active(e) = false;
        }
    }
}

// @func 0x0005558a0
bool sub_05558a0(PlayerItems::Control* c)
{
    return slot<Process*>(c,0x110)!=nullptr;
}

// @func 0x0005558c0
bool sub_05558c0(PlayerItems::Control* c)
{
    auto* obj = slot<Process*>(c,0x110);
    return !obj || (slot<I32>(obj,0x6b8)==0 && quantity(c,obj)==0);
}

// @func 0x000555930
bool sub_0555930(PlayerItems::Control* c)
{
    for (I32 i = 0; i < 9; ++i) {
        auto* obj = item(c,i);
        if (obj && sub_06c13d0(obj) && (slot<I32>(obj,0x6b8)>0 || quantity(c,obj))) return false;
    }
    return true;
}

// @func 0x0005559e0
bool sub_05559e0(PlayerItems::Control*)
{
    return false;
}

// @func 0x0005559f0
void sub_05559f0(PlayerItems::Control* c)
{
    if (specialItem(c) || (sub_0649970()!=1 && sub_0649970()!=0)) return;
    if (!slot<bool>(at<void*>(c->m_pOwner,0x1170),0x130) && slot<bool>(at<void*>(c->m_pOwner,0x1090),0x80))
        changeItem(c,-1);
}

// Slot +0x388 called through a table typed with its own signature.  Q14: unlike the untyped slot
// helper, this keeps the vtable load in its branch (the original reloads it in each branch rather
// than hoisting the common load above the test).
static inline void holsterCall(PlayerItems::Control* c, float value)
{
    using Fn = void (*)(PlayerItems::Control*, float);
    (*reinterpret_cast<Fn**>(c))[0x388 / 8](c, value);
}

// @func 0x000555a90
void sub_0555a90(PlayerItems::Control* c)
{
    if (specialItem(c)) return;
    if (at<I32>(c,0x128)>=0) {
        changeItem(c,-1,true);
        return;
    }
    I32 last = at<I32>(c,0x130);
    if (last>=2 && last<=4) {
        switch (at<I32>(c,0x138)) {
        case 6: case 7: case 9:
            holsterCall(c,-1.f);
            return;
        }
    }
    slot<void>(c,0x278);
}

// @func 0x000555b40 sym=_Z11sub_0555b40P20MoveActionController
void sub_0555b40(PlayerItems::Control* c)
{
    auto* obj = slot<Process*>(c,0x110);
    auto& current = at<I32>(c,0x128);
    auto& previous = at<I32>(c,0x130);
    auto resume = [c,obj]() {
        c->CreateAction(3);
        auto* a = (Unk_MoveAction*)::operator new(0x48);
        auto h = itemHandle(obj);
        itemAction(a,h,slot<I32>(c,0xa0,obj),vt_14be698);
        c->sub_07f4cd0(1,a);
        phaseChange(c,3);
    };
    auto clear = [c,&current,&previous](bool check) {
        slot<void>(itemAnim(c->m_pOwner),0x50,.6f);
        slot<void>(c,0x3b0,.2f);
        if (check) {
            RECON_ASSERT(current!=-1,"m_currentWeapon != DC::kWeaponSlotNoWeapon",PLAYER_ITEM_FILE,"QuickAbortAnims",0x139d);
        }
        if (current!=-2) previous = current;
        current = -1;
        phaseChange(c,0);
    };
    switch (at<I32>(c,0x138)) {
    case 0: case 3: case 5: return;
    case 1:
        changeItem(c,-1,true);
        return;
    case 2: case 4:
        c->sub_07f4e80(1,true);
        if (current==-2) current = at<I32>(c,0x12c);
        break;
    case 6: case 7: case 9: {
        RECON_ASSERT(previous!=-1 && previous!=-2,"m_prevWeapon != DC::kWeaponSlotNoWeapon && m_prevWeapon != DC::kWeaponSlotSwitchingWeapons",PLAYER_ITEM_FILE,"QuickAbortAnims",0x1395);
        I32 id = c->sub_07f4f50(1,false);
        c->sub_07f4e80(1,true);
        if (id==10) {
            clear(true);
            return;
        }
        current = previous;
        RECON_ASSERT(current!=-2,"m_currentWeapon != DC::kWeaponSlotSwitchingWeapons",PLAYER_ITEM_FILE,"QuickAbortAnims",0x13aa);
        at<I32>(c,0x134) = current;
        break;
    }
    case 8:
        c->sub_07f4e80(1,true);
        clear(false);
        return;
    case 11:
        slot<void>(c,0x480,at<I32>(c,0x1e4));
        c->sub_07f4e80(1,true);
        slot<void>(itemAnim(c->m_pOwner),0x50,.6f);
        resume();
        return;
    default:
        RECON_ASSERT(false,"0",PLAYER_ITEM_FILE,"QuickAbortAnims",0x13d8);
        return;
    }
    resume();
    slot<void>(c,0x348,.2f);
    at<bool>(c,0x1eb) = false;
}

// @func 0x000556080
void sub_0556080(PlayerItems::Control* c)
{
    if (slot<bool>(c,0x288)) holsterCall(c,-1.f);
    else slot<void>(c,0x278);
}

// @func 0x0005560d0
bool sub_05560d0(PlayerItems::Control* c)
{
    // Q14: Match the branch order at the return.
    if (at<I32>(c,0x138)==9 && c->sub_07f4f50(1,false)!=10) return true;
    return false;
}

// @func 0x000556100
bool sub_0556100(PlayerItems::Control* c, I32 mode)
{
    if (mode!=at<I32>(c,0x1e4)) sub_055f170(c,mode);
    return true;
}

// @func 0x000556120
bool sub_0556120(PlayerItems::Control* c, I32 mode)
{
    bool changed = at<I32>(c,0x1e4)!=mode;
    slot<void>(c,0x480,mode);
    return changed;
}

// @func 0x000556150
I32 sub_0556150(PlayerItems::Control* c)
{
    auto* obj = static_cast<ProcessWeaponBase*>(currentItem(c));
    auto* anim = obj ? obj->sub_06c05a0() : nullptr;
    if (anim && at<bool>(anim,0)) return I32(at<I32>(c,0x1e4) != 1);
    return at<I32>(c,0x1e4);
}

// @func 0x0005561b0
I32 sub_05561b0(PlayerItems::Control* c)
{
    return at<I32>(c,0x1e4);
}

// @func 0x0005561c0
bool sub_05561c0(PlayerItems::Control* c)
{
    bool flag = at<bool>(c,0x1e8);
    at<bool>(c,0x1e8) = false;
    return flag;
}

// @func 0x0005561d0
bool sub_05561d0(PlayerItems::Control* c)
{
    if (!slot<bool>(at<void*>(c->m_pOwner,0x1140),0x48)) return false;
    auto* obj = static_cast<ProcessWeaponBase*>(vfn<Process*(Control*,I32)>(c,0x108)(c,at<I32>(c,0x134)));
    return obj && obj->sub_06c1630();
}

// @func 0x000556220
bool sub_0556220(PlayerItems::Control* c)
{
    auto* obj = static_cast<ProcessWeaponBase*>(vfn<Process*(Control*,I32)>(c,0x108)(c,at<I32>(c,0x134)));
    return obj && obj->sub_06c16e0();
}

// @func 0x000556250
bool sub_0556250(PlayerItems::Control* c)
{
    auto* obj = slot<Process*>(c,0x110);
    U32 kind = obj ? sub_06c11b0(obj) : 0;
    if (at<U32>(c,0x128)>U32(-3) || slot<bool>(at<void*>(c->m_pOwner,0x1098),0x38)) return false;
    const PhasePair phases = phasePair(c);
    if (phases.m_phase!=5) return false;
    if (playerFrame(c)<at<I32>(c,0x140)+60 &&
        (phases.m_previous!=4 || (kind!=13 && !at<bool>(c,0x588)))) return false;
    if (slot<bool>(at<void*>(c->m_pOwner,0x1090),0x98)) return false;
    if (slot<bool>(at<void*>(c->m_pOwner,0x1090),0xc8)) {
        U32 state = sub_0a7f240(c->m_pOwner);
        if (state==0x8170e17c) return true;
        if (state==0xd69dcc37) return true;
        return false;
    }
    return obj && slot<bool>(obj,0x708);
}

// @func 0x000556370
bool sub_0556370(PlayerItems::Control* c)
{
    switch (at<U32>(c,0x138)) {
    case 2: case 3: case 5: case 11: {
        auto* obj = static_cast<ProcessWeaponBase*>(vfn<Process*(Control*,I32)>(c,0x108)(c,at<I32>(c,0x134)));
        return obj && obj->sub_06c14d0();
    }
    }
    return false;
}

// @func 0x0005563b0
bool sub_05563b0(PlayerItems::Control* c)
{
    bool busy = true;
    if (at<U32>(c,0x128) <= U32(-3) && !slot<bool>(c,0x2f8)) {
        switch (at<I32>(c,0x138)) {
        case 11:
        case 2:
            break;
        default:
            busy = false;
        }
    }
    return busy;
}

// @func 0x000556400
bool sub_0556400(PlayerItems::Control* c)
{
    auto* obj = slot<Process*>(c,0x110);
    if (!obj || !sub_06c1730(obj)) return false;
    return !sub_06c1850(obj) || (sub_06c1850(obj) && slot<I32>(obj,0x6f0)>0);
}

// @func 0x000556470
bool sub_0556470(PlayerItems::Control* c)
{
    auto* obj = slot<void*>(c,0x110);
    return obj && sub_06c1850(obj);
}

// @func 0x000556490
bool sub_0556490(PlayerItems::Control* c)
{
    return slot<bool>(at<void*>(c->m_pOwner,0x1090),0x30) || slot<bool>(at<void*>(c->m_pOwner,0x1098),0x38);
}

// @func 0x0005564d0
bool sub_05564d0(PlayerItems::Control* c)
{
    auto* a = c->sub_07f4f20(1,false);
    // Q14: Return true for the override flag or the active action, sharing the false path.
    if (at<bool>(c,0x1e9)) return true;
    if (a && a->m_id == 4 && (a->m_state | 1) != 3) return true;
    return false;
}

// @func 0x000556520
bool sub_0556520(PlayerItems::Control* c)
{
    auto* a = c->sub_07f4f20(1,false);
    // Q14: Return true for the override flag or the active action, sharing the false path.
    if (at<bool>(c,0x1e9)) return true;
    if (a && a->m_id == 12 && (a->m_state | 1) != 3) return true;
    return false;
}

// @func 0x000556570
bool sub_0556570(PlayerItems::Control* c)
{
    I32 phase = at<I32>(c,0x138);
    // Q14: Match the branch order at the return.
    if (phase!=4 && phase!=5 && phase!=12) return true;
    return false;
}

// @func 0x000556590
bool sub_0556590(PlayerItems::Control* c)
{
    // Q14: a switch, lowered to the original's bitmap test.
    switch (at<I32>(c,0x138)) {
    case -1: case 0: case 6: case 7: case 8:
        return false;
    default:
        return true;
    }
}

// @func 0x0005565b0
bool sub_05565b0(PlayerItems::Control* c)
{
    return at<I32>(c,0x128)==-2 && at<I32>(c,0x130)!=-1;
}

// @func 0x0005565d0
bool sub_05565d0(PlayerItems::Control* c, Process* obj)
{
    if (!obj || at<I32>(c,0x138)==4) return false;
    I32 count = slot<I32>(obj,0x6b8);
    if (count>=slot<I32>(obj,0x6c0)) return false;
    I32 index = at<I32>(c,0x128);
    if (index<0) {
        slot<bool>(c,0x60,false);
        at<bool>(c,0x1eb) = true;
        return false;
    }
    if (index>3 || ((!g_15f5110[0x39] || sub_037cd90()) && quantity(c,obj)<=0)) return false;
    if (auto* cam = itemCamera(screen(c)))
        vfn<void(CameraControl*,bool)>(cam,0x288)(cam,static_cast<ProcessWeaponBase*>(obj)->sub_06c65a0());
    bool changed = sub_055f6e0(c);
    at<bool>(c,0x1eb) = !changed;
    return changed;
}

// @func 0x000556710
bool sub_0556710(PlayerItems::Control* c)
{
    bool active = slot<bool>(c,0x2f8);
    auto* obj = slot<Process*>(c,0x110);
    if (active && obj && sub_06c0f40(obj) && at<bool>(sub_06c0f40(obj),8))
        setItemBlock(c,0x2541940e);
    return active;
}

// @func 0x0005567e0
void sub_05567e0(PlayerItems::Control* c)
{
    at<bool>(c,0x1eb) = false;
}

// @func 0x0005567f0
void sub_05567f0(PlayerItems::Control* c, Process* obj)
{
    RECON_ASSERT(obj,"pTurret",PLAYER_ITEM_FILE,"EnterTurret",0x1541);
    RECON_ASSERT(at<I32>(c,0x128)!=8,"m_currentWeapon != DC::kWeaponSlotTurret",PLAYER_ITEM_FILE,"EnterTurret",0x1543);
    slot<void>(c,0x388,-1.f);
    phaseChange(c,5);
    at<I32>(c,0x128) = 8;
    // Q14: snapshot both source handle fields before updating the slot.
    auto* rec = obj ? obj->m_pHandle : nullptr;
    const U32 id = obj ? obj->field_8c : 0;
    handle(c, 8).m_pRec = rec;
    handle(c, 8).m_id = id;
    I32 mode = g_15198f8.sub_00727f0();
    if (obj && !mode && slot<I32>(obj,0x6b8)<=0) slot<void>(obj,0x6a8,1,1.f);
    checkMountedSlot<0x1553>(c, "EnterTurret");
}

// @func 0x0005569f0
void sub_05569f0(PlayerItems::Control* c)
{
    phaseChange(c,0);
    checkMountedSlot<0x155c>(c, "ExitTurret");
    slot<void>(c,0x388,-1.f);
    at<I32>(c,0x128) = -1;
    at<I32>(c,0x130) = at<I32>(c,0x134);
    assign(handle(c,8),nullptr);
}

static inline bool isKind8Or9(U32 kind) { return kind==8 || kind==9; }
static inline bool isKind6Or7(U32 kind) { return kind==6 || kind==7; }

// @func 0x000556b30
void sub_0556b30(PlayerItems::Control* c, float blend)
{
    auto* obj = slot<Process*>(c,0x110);
    if (obj) {
        U32 kind = sub_06c11b0(obj);
        if (!isKind6Or7(kind) && !isKind8Or9(kind) &&
            ((kind!=1 && kind!=4) || sub_0a7f240(c->m_pOwner)==0x12d842c0 || sub_0a7f240(c->m_pOwner)==0x48c615d8)
            && sub_0a7f240(c->m_pOwner)!=0xd69dcc37) {
            sub_05610c0(c,itemHandle(obj),blend);
            return;
        }
    }
    slot<void>(c,0x3b0,blend);
}

// @func 0x000556c00
bool sub_0556c00(PlayerItems::Control* c)
{
    auto* obj = slot<ProcessWeaponBase*>(c,0x110);
    if (!obj || sub_06c11b0(obj)!=3) return false;
    if (at<I32>(c,0x138)!=5 && at<I32>(c,0x138)!=3) return false;
    if (auto* cam = itemCamera(screen(c))) vfn<void(void*,bool)>(cam,0x288)(cam,obj->sub_06c65a0());
    c->sub_07f4e80(1,true);
    c->CreateAction(12);
    auto* a = (Unk_MoveAction*)::operator new(0x48);
    auto h = itemHandle(obj);
    sub_05607a0(a,h,slot<I32>(c,0xa0,obj),true);
    c->sub_07f4cd0(1,a);
    if (at<I32>(c,0x138)!=4) {
        phaseChange(c,4);
        sub_0017270(g_1565d90,0xeb0a3526,c->m_pOwner,nullptr,&g_16207d0,nullptr);
    }
    at<bool>(c,0x588) = true;
    setItemValue(c,0x25d34c9c,1.f);
    setItemValue(c,0x5bc6aab7,.2f);
    return true;
}

// @func 0x000556e60
bool sub_0556e60(PlayerItems::Control* c)
{
    return inAction(c->sub_07f4f20(1,false),12) || slot<bool>(c,0x2f8);
}

// @func 0x000556ea0
I32 sub_0556ea0(PlayerItems::Control* c)
{
    return at<I32>(c,0x200);
}

// @func 0x000556eb0
bool sub_0556eb0(PlayerItems::Control* c, Process* obj)
{
    auto* info = obj ? sub_06c1070(obj) : nullptr;
    if (!info) return false;
    float start = slot<float>(obj,0x720,0);
    float elapsed = -(slot<float>(at<void*>(c->m_pOwner,0x1098),0xe8) - start);
    if (at<float>(info,4)>elapsed) return false;
    if (!slot<bool>(obj,0x6c8) && !at<bool>(c,0x1eb)) return false;
    if (at<I32>(c,0x128)<0 || (at<bool>(c,0x1eb) && at<I32>(c,0x138)==2)) return false;
    slot<bool>(obj,0x6c8);
    return slot<bool>(c,0x320,obj);
}

// @func 0x000556fb0
bool sub_0556fb0(PlayerItems::Control* c, Process* obj)
{
    if (at<I32>(c,0x128)==8) return false;
    I32 count = slot<I32>(obj,0x6b8);
    if (count>=slot<I32>(obj,0x6c0)) return false;
    if (g_15f5110[0x39] && !sub_037cd90()) return true;
    if (quantity(c,obj)>0) return true;
    return false;
}

// @func 0x000557050
bool sub_0557050(PlayerItems::Control* c, Process* obj)
{
    if (!slot<bool>(c,0x370,obj)) return false;
    vfn<void(Process*,Character*)>(obj,0x6d8)(obj,c->m_pOwner);
    at<bool>(c,0x1e9) = true;
    return true;
}

// @func 0x000557090
void sub_0557090(PlayerItems::Control* c)
{
    at<bool>(c,0x1e9) = false;
}

// @func 0x0005570a0
void sub_05570a0(PlayerItems::Control* c, float time)
{
    c->sub_07f4e80(1,false);
    c->sub_07f4e80(4,true);
    // The slot pointer is loaded before the duration is tested and the call is written once per
    // branch (merged into one call through a register).
    void* anim = itemAnim(c->m_pOwner);
    const auto play = reinterpret_cast<void (*)(void*, float)>((*static_cast<void***>(anim))[0x50 / 8]);
    if (time>=0.f) play(anim,time);
    else play(anim,.6f);
    slot<void>(c,0x1c0);
    auto& index = at<I32>(c,0x128);
    if (index!=-1) {
        if (index!=-2) at<I32>(c,0x130) = index;
        index = -1;
    }
    auto& phase = at<I32>(c,0x138);
    if (phase) {
        at<I32>(c,0x13c) = phase;
        phase = 0;
        at<I32>(c,0x140) = playerFrame(c);
    }
    slot<void>(c,0x3b0,.2f);
    at<I32>(c,0x1e4) = 1;
}

// @func 0x000557180
void sub_0557180(PlayerItems::Control* c)
{
    c->sub_07f4e80(1,true);
    c->sub_07f4e80(4,true);
    slot<void>(itemAnim(c->m_pOwner),0x50,.6f);
    I32 index = at<I32>(c,0x128);
    if (index==-2) index = at<I32>(c,0x12c);
    for (I32 i=0; i<7; ++i) {
        auto* obj = item(c,i);
        if (obj && at<U32>(obj,0x30)==0xea4a6c60) {
            index = i;
            break;
        }
    }
    for (I32 i=0; i<7; ++i) if (i!=index) sub_055ecf0(c,i);
    phaseChange(c,0);
    slot<void>(c,0x3b0,.2f);
    auto detach = [c](ProcessWeaponBase* obj,I32 i) {
        sub_055ad90(c,i,nullptr);
        if (!obj) return;
        Unk_Vec4 a = _mm_setzero_ps(), b = _mm_setzero_ps();
        obj->sub_07d6dc0(&a,&b,false,false,0.f);
        if (Unk_NetIsNetGame() &&
            !(sub_03fcd30(g_15d5d40) && sub_06c13d0(obj) && slot<I32>(obj,0x6b8)>0) &&
            !obj->sub_06c1390()) sub_0a7f5b0(obj);
    };
    if (Unk_NetIsNetGame()) {
        for (I32 i=0; i<7; ++i) {
            auto* obj = static_cast<ProcessWeaponBase*>(item(c,i));
            if (obj && sub_06c1070(obj) && at<bool>(sub_06c1070(obj),0x1c0)) detach(obj,i);
        }
    } else if (index>=0) detach(static_cast<ProcessWeaponBase*>(item(c,index)),index);
}

// @func 0x0005575f0
void sub_05575f0(PlayerItems::Control* c)
{
    auto& p = c->m_pOwner;
    auto& phase = at<I32>(c,0x138);
    auto& index = at<I32>(c,0x128);
    if (g_15f769a) {
        static const char* names[] = {
            "Invalid","Inactive","BeginDraw","CompleteDraw","WeaponOut","Reloading",
            "Aiming","BeginHolster","BeginHolsterFast","EndHolster","HolsterForSwitch",
            "HandForSwitch","SwitchWeaponHand","PumpShotgun","WeaponIk","WeaponIkPistol"
        };
        sub_0c84610(2);
        sub_0c84640("Weapon State: ");
        if (U32(phase)+1<16) {
            if (phase==5) sub_0c85090(2,slot<bool>(c,0x2c8) ? 0xffffffff : 0xff0000ff);
            sub_0c84610(2);
            sub_0c84640("%s\n",names[phase+1]);
            if (phase==5) sub_0c85090(2,0xffffffff);
        }
        auto* obj = slot<Process*>(p,0x720);
        sub_0c84610(2);
        if (obj) {
            sub_06c0f30(obj);
            auto n = slot<I32>(obj,0x6b8);
            sub_0c84640("%s: %d/%d\n","",n,slot<I32>(obj,0x6c0));
        } else sub_0c84640("<no weapon in hand>\n");
    }
    auto* anim = itemAnim(p);
    slot<void>(anim,0x60,slot<bool>(c,0x1f0));
    for (I32 i=0; i<4; ++i)
        if (auto* obj = item(c,i))
            if (auto* e = entry(c,sub_06c0f30(obj))) slot<void>(obj,0x6a0,e);
    slot<void>(itemAnim(p),0xa0);
    if (index>0 && index<=8) sub_04e04b0(p);
    auto* obj = slot<ProcessWeaponBase*>(p,0x718);
    if (sub_04e0520(p)!=at<U32>(c,0x1e4)) {
        sub_04e04f0(p,at<U32>(c,0x1e4));
        at<bool>(c,0x1e8) = true;
    }
    sub_04df180(p,obj ? obj->sub_06c4780() : 1.f);
    sub_04df490(p);
    if (g_15f769b) {
        auto* data = sub_09fa7b0(sub_07dcc00(p));
        sub_0c84610(2);
        sub_0c84640("WeaponIk: %.2f/%.2f\n",data->m_100,sub_04df450(p));
    }
    sub_055b170(c);
    if (!obj || !phase) WeaponSetWeaponOverlayBase(p,nullptr);
    if (!obj) {
        slot<void>(c,0x388,-1.f);
        return;
    }
    auto* action = c->sub_07f4f20(1,false);
    if (phase==5) {
        auto* selected = slot<Process*>(c,0x110);
        if (selected && sub_06c0f30(selected)==0x6c1ec28e)
            sub_0841560((Unk_NdMessageManager*)g_15ffd10,0xd09363a0);
    } else if (!phase && index==-2) index = -1;
    if (!sub_064c2b0()) at<I32>(c,0x144) = playerFrame(c);
    else if (phase==3 && sub_0a7f240(p)==0xf60bc7de &&
             playerFrame(c)-at<I32>(c,0x144)>=0xa8d && !slot<bool>(at<void*>(p,0x1198),0x58))
        slot<void>(c,0x1a8);
    if (!action) {
        if (phase==9) slot<void>(c,0x388,-1.f);
        if (phase==5) {
            playItem(p,0,.2f,1.f);
            sub_04e0470(p);
        }
    } else if (phase) {
        if (slot<I32>(bag(c),0xa8,0xc316475b)>0) at<bool>(c,0x204) = true;
        else if (slot<I32>(bag(c),0xa8,0x31826fe5)>0) at<bool>(c,0x204) = false;
        sub_055c080(c);
    }
}

// @func 0x000557c90
void sub_0557c90(PlayerItems::Control* c)
{
    auto hud = [c]() { return (Unk_GameHud*)(g_1512a10+screen(c)*0x5f0); };
    auto target = [c]() { return (Unk_TargetManager*)(g_1512a18+screen(c)*0x43a0); };
    hud()->sub_0af4740(16);
    I32 mode = target()->sub_04b90f0() ? 2 : target()->sub_04b91c0();
    sub_0610e20(hud(),mode,1.f,1.f,1.f);
}

// @func 0x000557d40
void sub_0557d40(PlayerItems::Control* c, bool hidden, bool alternate)
{
    U32 propEvent = 0x271af020;
    if (g_15f5110[0x179] || hidden) {
        propEvent = hidden && alternate ? 0x196ae292 : 0xf57ba7ff;
        for (I32 i=0; i<9; ++i) itemMessage(itemHandle(item(c,i)),propEvent);
    } else {
        for (I32 i=0; i<9; ++i) {
            auto* obj = static_cast<ProcessWeaponBase*>(item(c,i));
            if (!obj) continue;
            bool hide = false;
            if (obj!=slot<Process*>(c->m_pOwner,0x720)) {
                if (g_15f5110[0x17a] && i>=2 && i<=4) hide = true;
                else {
                    sub_06bfbf0(obj);
                    auto* info = obj->sub_06c05a0();
                    hide = info && at<bool>(info,0x8c);
                    if (i==7) {
                        auto* selected = item(c,at<I32>(c,0x128));
                        if (!hide) {
                            auto camera = sub_074dce0(sub_0748060(screen(c)),false);
                            U32 id = 0;
                            if (selected && camera.m_p==(const Unk_CameraConfig*)g_158a9b0 &&
                                sub_06c11b0(selected)!=13 && (!sub_06c1220(selected) || sub_06c1220(selected)==1) &&
                                !sub_0835a10(g_164a780,0x0c2f2eba,0x64b813ee)) id = at<U32>(info,0x34);
                            if (!id) id = info->m_30;
                            if (id) {
                                auto* layer = sub_09f9d20(sub_07dcc00(obj),0x7339d08c);
                                if (!layer || !sub_09b5ef0(layer) || at<U32>(sub_09b5ef0(layer),0x68)!=id) {
                                    Unk_SsAnimateParams params;
                                    at<U32>(&params,0) = id;
                                    at<float>(&params,0xc) = .2f;
                                    animateItem(obj,nullptr,params);
                                }
                            }
                        }
                    }
                }
            }
            itemMessage(itemHandle(obj),hide ? 0xf57ba7ff : alternate ? 0xb6907664 : 0x271af020);
        }
    }
    for (U32 i=0; i<at<U32>(c,0x1e0); ++i) itemMessage(propHandle(c,i),propEvent);
}

// @func 0x000558690
void sub_0558690(PlayerItems::Control* c, float blend)
{
    if (sub_04df450(c->m_pOwner)>.0001f) {
        sub_04df440(c->m_pOwner,0.f);
        sub_04df460(c->m_pOwner,blend);
    }
    setItemBlock(c,0x474e9a6b);
}

// @func 0x000558750
PlayerItems::ItemAttachment sub_0558750(PlayerItems::Control* c)
{
    ItemAttachment out;
    out.joint = -1;
    out.offset = Locator(_mm_setzero_ps(),_mm_setr_ps(0,0,0,1));
    out.hand = slot<I32>(c,0x2a0);
    auto* obj = static_cast<NdAttachableObject*>(currentItem(c));
    if (!obj || sub_06c1220(obj)==5) return out;
    // +0x544 is read as a byte [V 0x5587cf 0x5587ea].
    const U8 jointId = at<U8>(obj,0x544);
    if (jointId!=g_115ae20.m_value) {
        auto* system = (Unk_AttachSystem*)sub_07e05f0(c->m_pOwner);
        out.joint = GetPointSpec(system,at<U8>(obj,0x544))->m_jointIndex;
    }
    I32 index = sub_07e00e0(obj,0x06c47866);
    if (index>=0) {
        auto* joints = (Unk_AnimDataSub28*)sub_09f88d0(sub_07dcc00(obj));
        auto* root = sub_09f6a80(joints,0);
        auto* part = sub_09f6a80(joints,index);
        out.offset.m_pos.m = UnkQ_InvRotate(root[1].m,_mm_sub_ps(part[0].m,root[0].m));
        out.offset.m_rot.m = UnkQ_Mul(UnkQ_Conj(root[1].m),part[1].m);
    }
    return out;
}

// @func 0x000558950
void sub_0558950(PlayerItems::Control* c)
{
    I32 phase = at<I32>(c,0x138);
    if (phase>=6 && phase<=9) {
        slot<bool>(c,0x60,true);
        return;
    }
    if (auto* obj = currentItem(c)) drawAction<false>(c,obj);
}

// @func 0x000558b10
bool sub_0558b10(PlayerItems::Control* c)
{
    auto* a = c->sub_07f4f20(4,false);
    return a && a->m_id==13 && sub_04df470(c->m_pOwner)>0.f;
}

// @func 0x000558b60
bool sub_0558b60(PlayerItems::Control* c)
{
    return cycleItem<true>(c);
}

// @func 0x000558d50
bool sub_0558d50(PlayerItems::Control* c)
{
    return cycleItem<false>(c);
}

// @func 0x000558f30
bool sub_0558f30(PlayerItems::Control* c, U32 id, bool direct, bool flag)
{
    auto* obj = item(c,5);
    U32 prior = obj ? sub_06c0f30(obj) : 0;
    for (U32 i=0; i<at<U32>(g_15f5110,0x320); ++i)
        if ((&at<U32>(g_15f5110,0x300))[i]==id) return false;
    // Both paths end in their own copy of the selection [V 0x559079 0x5590a0].
    auto select = [&]() {
        if (direct) (*(void (***)(Control*,I32))c)[0x178/8](c,5);
        else (*(bool (***)(Control*,I32,bool))c)[0x68/8](c,5,flag);
        slot<void>(at<void*>(c->m_pOwner,0x1090),0x48);
        at<U32>(c,0x200) = id;
    };
    if (prior==id) {
        if (at<I32>(c,0x128)==5) return false;
        select();
    } else {
        if (slot<I32>(bag(c),0xa8,id)<=0) return true;
        slot<void>(c,0x148,5);
        if (!giveItem(c,id)) return true;
        select();
    }
    return true;
}

// @func 0x000559150
bool sub_0559150(PlayerItems::Control* c)
{
    return at<bool>(c,0x204);
}

// @func 0x000559160
bool sub_0559160(PlayerItems::Control* c, I32 index, bool flag)
{
    // The 1-based |index| is compared with the count signed (cmp ebx,[rcx]; jle), then indexed
    // sign-extended.
    I32 n = index < 0 ? -index : index;
    auto* table = itemTable(index);
    if (n <= 0 || !table || n > table->count) return false;
    --n;
    U32 id = table->ids[n];
    if (id!=0x7cc60e5d) return slot<bool>(c,0x3e0,id,flag,false);
    changeItem(c,6,flag);
    return true;
}

// @func 0x000559210
bool sub_0559210(PlayerItems::Control* c, I32 index)
{
    if (index==0) return false;
    auto* table = itemTable(index);
    if (!table) return false;
    for (U32 i = itemOffset(index); i<U32(table->count); ++i) {
        U32 id = table->ids[i];
        if (id==0x9d6d748c || id==0x7cc60e5d) return true;
        auto* list = bag(c);
        // Q14: fetch the bag query method before mapping the item id to its definition.
        if (vfn<bool(void*, void*)>(list, 0x140)(list, sub_045a0d0(id))) return true;
    }
    return false;
}

// @func 0x000559300
void sub_0559300(PlayerItems::Control* c, PlayerItems::Display* out)
{
    out->count = 0;
    out->selected = at<I32>(c,0x134);
    if (slot<bool>(at<void*>(c->m_pOwner,0x1138),0x68)) out->selected = -1;
    out->flags = at<I32>(c,0x1f0);
    out->first = at<I32>(c,0x1f8)==1;
    out->second = at<I32>(c,0x1fc)==3;
    __builtin_memset(out->slots,0,sizeof(out->slots));
    auto* tracker = sub_03f42e0(g_15d5d40,c->m_pOwner);
    for (I32 i=0; i<7; ++i) {
        auto* obj = item(c,i);
        if (!obj) continue;
        auto& s = out->slots[i];
        s.id = sub_06c0f30(obj);
        if (auto* melee = sub_06c93a0(obj)) {
            s.condition = slot<I32>(melee,0x740);
            s.kind = sub_06c97c0(melee);
            s.maximum = slot<I32>(melee,0x748);
            s.variant = sub_06c97d0(melee);
        } else {
            s.amount = slot<I32>(obj,0x6b8);
            s.capacity = slot<I32>(obj,0x6c0);
            s.total = slot<I32>(obj,0x6b8);
            s.total += quantity(c,obj);
        }
        s.flags = at<U16>(obj,0x710);
        s.enabled = false;
        s.level = tracker ? (signed char)sub_0389f90(tracker,s.id) : 0;
    }
    if (!out->slots[6].id) out->slots[6].id = 0x31826fe5;
}

// @func 0x000559630
void sub_0559630(PlayerItems::Control* c, PlayerItems::Display* out)
{
    out->count = 0;
    out->selected = -1;
    U32 skip = slot<bool>(c,0x3e8) ? 0x31826fe5 : 0xc316475b;
    auto* table = sub_0459fc0();
    if (!table) return;
    for (U32 i=0; i<at<U32>(table,0); ++i) {
        auto* record = at<const U8*>(table,8)+i*0x58;
        if (!slot<bool>(bag(c),0x140,record) || at<U32>(record,0)==skip) continue;
        auto& s = out->slots[out->count];
        s.id = at<U32>(record,0);
        I32 count = slot<I32>(bag(c),0xb0,i);
        I32 size = slot<I32>(bag(c),0xc0,s.id);
        s.total = (count+size-1)/size;
        s.enabled = slot<bool>(bag(c),0x118,s.id);
        s.capacity = size;
        s.amount = count%size;
        if (count>0 && !s.amount) s.amount = size;
        if (at<U32>(c,0x200)==s.id) out->selected = out->count;
        ++out->count;
    }
}

// @func 0x000559900
PlayerItems::List* sub_0559900(PlayerItems::Control* c)
{
    return &at<List>(c,0x210);
}

// @func 0x000559910
void sub_0559910(PlayerItems::Control* c, const PlayerItems::List* list)
{
    auto& dest = at<List>(c,0x210);
    dest.flags = list->flags;
    for (I32 i=0; i<15; ++i) copyEntry(dest.entries[i],list->entries[i]);
    copyEntry(dest.entries[15],list->entries[15]);
    copyEntry(dest.entries[16],list->entries[16]);
    copyEntry(dest.entries[17],list->entries[17]);
    // +0x364 is skipped by the assignment (padding before the 8-byte field).
    at<U64>(&dest,0x368) = at<const U64>((void*)list,0x368);
    at<U32>(&dest,0x370) = at<const U32>((void*)list,0x370);
    at<U32>(&dest,0x374) = at<const U32>((void*)list,0x374);
}

// @func 0x000559a30
PlayerItems::Entry* sub_0559a30(PlayerItems::Control* c, U32 id)
{
    return byKind(id,&at<List>(c,0x210));
}

// @func 0x000559ab0
const PlayerItems::Entry* sub_0559ab0(PlayerItems::Control* c, U32 id)
{
    return byKind(id,&at<List>(c,0x210));
}

// @func 0x000559b30
PlayerItems::Entry* sub_0559b30(PlayerItems::Control* c, U32 id)
{
    for (I32 i = 0; i < 15; ++i) {
        auto& e = at<List>(c,0x210).entries[i];
        auto* data = sub_06bf260(e.m_id);
        if (data && at<U32>(data,0x70)==id) return &e;
    }
    return nullptr;
}

// @func 0x000559b90
Process* sub_0559b90(PlayerItems::Control* c, U32 id)
{
    auto* e = slot<Entry*>(c,0x428,id);
    return e && active(*e) ? item(c,e->m_slot) : nullptr;
}

// @func 0x000559bd0
bool sub_0559bd0(PlayerItems::Control* c, I32 index, U32 id)
{
    auto* e = entry(c,id);
    if (!e || !active(*e)) return false;
    if (index==e->m_slot) return true;
    if (!slot<bool>(c,0x448,index)) {
        sub_0776d40(&g_1642b90,"Gun %s assigned to locked weapon slot\n","");
        return false;
    }
    auto* old = item(c,index);
    if (auto* obj = vfn<Process*(Control*,I32)>(c,0x108)(c,e->m_slot)) {
        sub_055ad90(c,e->m_slot,nullptr);
        sub_055ad90(c,index,obj);
    } else {
        I32 count = e->m_ammo;
        auto* created = slot<Process*>(c,0x1e8,e,index,false);
        if (!created) return false;
        if (count>0) slot<void>(created,0x6a8,count,1.f);
    }
    if (!Unk_NetIsNetGame()) sub_055ecf0(c,index);
    sub_0a7f5b0(old);
    return true;
}

// @func 0x000559d10
bool sub_0559d10(PlayerItems::Control* c, I32 index)
{
    if (at<U32>(g_15f5110,0x324) & (1u<<(index&31))) return false;
    if (Unk_NetIsNetGame()) return true;
    if (sub_0a7f180(c->m_pOwner,0x2fd87916)) return false;
    switch (index) {
    case 1: return g_151dbf8.sub_038d710(0x6d3f69a5,itemHandle(c->m_pOwner),0,nullptr)>0;
    case 3: return g_151dbf8.sub_038d710(0x656d9371,itemHandle(c->m_pOwner),0,nullptr)>0;
    }
    return true;
}

// @func 0x000559df0
void sub_0559df0(PlayerItems::Control* c, U32 id, I32 index, signed char level)
{
    auto* e = entry(c,id);
    if (!e || !active(*e)) return;
    e->pad_08[index] = level;
    // INFERRED: the item slot is read before its argument (vtable load first).
    auto getItem = (Process* (*)(PlayerItems::Control*,I32))(*(void***)c)[0x108/8];
    auto* obj = static_cast<ProcessWeaponBase*>(getItem(c,e->m_slot));
    if (!obj) return;
    I32 extra = 0;
    if (at<I32>(sub_06bfbf0(obj),0xc)==1)
        extra = g_151dbf8.sub_038d710(0xcfc91149,itemHandle(c->m_pOwner),0,nullptr);
    obj->sub_06c23f0(index,level,extra);
}

// @func 0x000559eb0
void sub_0559eb0(PlayerItems::Control* c, U32 id, I32 limit)
{
    auto* e = entry(c,id);
    auto* levels = sub_06c2540(id);
    if (!e) return;
    auto* obj = static_cast<ProcessWeaponBase*>(item(c,e->m_slot));
    if (!levels || !active(*e)) return;
    for (I32 i=0; i<11; ++i) {
        I32 maximum = at<I32>(levels,i*16);
        signed char value = maximum<=limit ? maximum : limit;
        e->pad_08[i] = value;
        if (obj) {
            I32 extra = 0;
            if (at<I32>(sub_06bfbf0(obj),0xc)==1)
                extra = g_151dbf8.sub_038d710(0xcfc91149,itemHandle(c->m_pOwner),0,nullptr);
            obj->sub_06c23f0(i,value,extra);
        }
    }
}

static inline void restoreSlot(PlayerItems::Control* c, SlotPair slots)   // read as one qword [V 0x55a0ea]
{
    if (slots.current==-2) at<I32>(c,0x128) = slots.next;
}

// @func 0x00055a080
void sub_055a080(PlayerItems::Control* c)
{
    if (at<I32>(c,0x138)!=2) return;
    slot<void>(itemAnim(c->m_pOwner),0x20,0.f,.2f);
    c->sub_07f4f20(1,false);
    sub_049dc80(c->m_pOwner)->ClearAllActions(1);
    restoreSlot(c,at<SlotPair>(c,0x128));
    auto* obj = resumeItem<0x55a080>(c);
    phaseChange(c,3);
    vfn<void(Control*,float)>(c,0x348)(c,sub_06c1220(obj)==0 ? .5f : .2f);
    setItemBlock(c,0x474e9a6b);
}

// @func 0x00055a2e0
void sub_055a2e0(PlayerItems::Control* c)
{
    const I32 indices[] = {4,2,3};
    for (auto index : indices) {
        auto* obj = item(c,index);
        if (!obj || resolve(at<Unk_ProcessHandle>(obj,0x3e0))!=c->m_pOwner)
            slot<void>(c,0x1b0,index);
    }
    slot<void>(c,0x1b0,7);
    auto* table = props(c);
    if (auto* parent = sub_055bc10(c))
        attachProps(c,static_cast<NdGameObject*>(parent),table,~0u);
    if (g_15f5110[0x2fc]) {
        auto h = itemHandle(c->m_pOwner);
        Unk_BoxedValue ret,args[4]{};
        args[0].m_type = 3;
        args[0].m_value = 0x5b2ee24c;
        args[1].m_type = 1;
        args[1].m_value = !sub_055bb60(c);
        sub_0a71ca0(&ret,nullptr,0,0x6262ca4e,h.m_pRec,h.m_id,args,args+1,args+2,args+3);
    }
}

// @func 0x00055a750
Process* sub_055a750(PlayerItems::Control* c, U32 id)
{
    ItemData e;   // +0x20 is not initialised [V 0x55a75c..0x55a780]
    e.m_ammo = U32(-1);
    memset(e.m_08,0,sizeof(e.m_08));
    e.m_18 = -1;
    e.m_1c = -1;
    e.m_24 = 0;
    e.m_id = id;
    return slot<Process*>(c,0x1e8,&e,5,true);
}

// @func 0x00055a7a0
Process* sub_055a7a0(PlayerItems::Control* c, PlayerItems::Entry* e)
{
    if (!e->m_id || g_151dbf8.sub_038d7c0(0x5c514121,e->m_id,itemHandle(c->m_pOwner),0,nullptr)) return nullptr;
    sub_055b910(c,e,true);
    I32 index = vfn<I32(Control*,U32,bool)>(c,0x1e0)(c,e->m_id,false);
    if (index==-1) return nullptr;
    vfn<bool(Control*,I32,U32)>(c,0x440)(c,index,e->m_id);
    return item(c,index);
}

// @func 0x00055a860
void sub_055a860(PlayerItems::Control* c, U32 value)
{
    at<U32>(c,0x1e4) = value;
    if (at<I32>(c,0x138)==11) {
        auto* a = c->sub_07f4f20(1,false);
        auto* seq = sub_049dc80(c->m_pOwner);
        if (!a) c->sub_07f4e80(1,false);
        else if (a->m_id==11) {
            seq->RemovePlayerMoveAction(a,1);
            if (at<I32>(c,0x13c)==3) resumeItem<0x55a860>(c);
        }
        if (at<I32>(c,0x138)!=at<I32>(c,0x13c)) {
            phaseChange(c,at<I32>(c,0x13c));
            if (at<I32>(c,0x138)==4)
                sub_0017270(g_1565d90,0xeb0a3526,c->m_pOwner,nullptr,&g_16207d0,nullptr);
        }
    }
    bool attach = true;
    if (at<I32>(c,0x138)==4) {
        auto* a = c->sub_07f4f20(1,false);
        if (a && (a->m_id|8)==12) attach = false;
    }
    auto* obj = static_cast<NdAttachableObject*>(item(c,at<I32>(c,0x128)));
    if (attach) {
        if (!obj) return;
        obj->sub_07d47f0(c->m_pOwner,g_115ae20.m_value);
        auto point = obj->sub_07d4ae0(handId(slot<I32>(c,0x2a0)==1)).m_value;
        obj->sub_07d47f0(c->m_pOwner,point);
        at<Locator>(obj,0x3f0) = Locator(_mm_setzero_ps(),_mm_setr_ps(0,0,0,1));
    } else if (sub_04e0520(c->m_pOwner)!=at<U32>(c,0x1e4)) {
        sub_04e04f0(c->m_pOwner,at<U32>(c,0x1e4));
        at<bool>(c,0x1e8) = true;
        slot<void>(itemAnim(c->m_pOwner),0x98,0.f);
        if (obj) itemMessage(itemHandle(obj),0x1b6bc2a9);
    }
    if (obj) itemMessage(itemHandle(obj),0x75457f95);
}

// @func 0x00055aca0
void sub_055aca0(PlayerItems::Control* c, I32 index)
{
    c->sub_07f4e80(4,true);
    c->CreateAction(13);
    auto* a = (Unk_MoveAction*)::operator new(0x100);
    auto* p = c->m_pOwner;
    auto* obj = item(c,index);
    initItemAction(a,vt_14bec48);
    assign(target(a),obj);
    at<U64>(a,0x40) = 0;
    at<U64>(a,0x48) = 0;
    auto* ik = new (&at<Unk_ArmIk>(a,0x50)) Unk_ArmIk;
    ik->sub_0a098f0(p);
    c->sub_07f4cd0(4,a);
}

// @func 0x00055ad90
void sub_055ad90(PlayerItems::Control* c, I32 index, Process* obj)
{
    auto& h = handle(c,index);
    if (U32(index) >= 4) {
        assign(h,obj);
        return;
    }
    if (auto* old = resolve(h)) {
        if (auto* e = entry(c,sub_06c0f30(old))) {
            e->m_slot = -1;
            slot<void>(old,0x6a0,e);
        }
    }
    assign(h,obj);
    if (obj) {
        if (auto* e = entry(c,sub_06c0f30(obj))) {
            active(*e) = true;
            slot<void>(obj,0x6a0,e);
            e->m_slot = index;
        }
    }
}

// @func 0x00055af40
void sub_055af40(PlayerItems::Control* c, PlayerItems::Entry* e)
{
    U32 id = e->m_id;
    if (!active(*e)) {
        if (!id) return;
        if (auto* dst = entry(c,id)) {
            dst->m_id = id;
            __builtin_memcpy(dst->pad_08,e->pad_08,12);
        } else {
            sub_0c84610(6);
            sub_0c84a70("Invalid weaponDefId %s\n","");
        }
        return;
    }
    if (!id) {
        RECON_ASSERT(id,"0",PLAYER_ITEM_FILE,"InitGun",0x56f);
        return;
    }
    if (Unk_NetIsNetGame())
        if (auto* tracker = sub_03f4800(g_15d5d40,c->m_pOwner))
            if (I32(floorf(sub_03893c0(tracker,0x5c514121,id,0.f,nullptr)))) return;
    ItemData copy = at<ItemData>(e,0);
    copy.m_id = id;
    sub_055b910(c,reinterpret_cast<Entry*>(&copy),true);   // reads only the ItemData part
    if (e->m_slot<0) return;
    auto* def = sub_06be9d0(id);
    if (!def) {
        sub_0776d40(&g_1642b90,"Gun %s has no weapon art def\n","");
        return;
    }
    I32 index = e->m_slot;
    if (def->m_slotKind) index += 2;
    if (!slot<bool>(c,0x448,index)) {
        sub_0776d40(&g_1642b90,"Gun %s assigned to locked weapon slot\n","");
        return;
    }
    if (index>=4) {
        RECON_ASSERTF(index<=3,"slot <= DC::kWeaponSlotLastGun",PLAYER_ITEM_FILE,"InitGun",0x590,"Invalid slot value for weapon %s","");
    }
    slot<bool>(c,0x440,index,id);
}

// @func 0x00055b170
void sub_055b170(PlayerItems::Control* c)
{
    if (!at<Unk_ProcessHandle*>(c,0x1d8)) return;
    auto* table = props(c);
    U32 wanted = slot<U32>(bag(c),0xa8,Unk_NetIsNetGame() ? 0x4b6cda71 : 0xc2402c3e);
    auto* parent = static_cast<NdGameObject*>(sub_055bc10(c));
    if (!parent) return;
    attachProps(c,parent,table,wanted);
    auto& count = at<U32>(c,0x1e0);
    if (wanted>count) {
        I32 end = I32(wanted)<table->count ? I32(wanted) : table->count;
        for (I32 i=I32(count); i<end; ++i) {
            alignas(16) U8 info[0x80]{};
            at<__m128>(info,0x10) = _mm_setr_ps(0,0,0,1);
            at<Locator>(info,0x20) = table->offsets[i];
            assign(at<Unk_ProcessHandle>(info,0x40),parent);
            at<U32>(info,0x50) = 0x4dc2bc5c;
            at<U32>(info,0x58) = table->joint;
            at<U32>(info,0x5c) = 0x19d64d2a;
            info[0x60] = info[0x64] = 1;
            info[0x65] = g_115ae20.m_value;
            auto* obj = sub_07d3b70(info);
            if (!obj) continue;
            itemMessage(itemHandle(obj),0xc77d26ae);
            if (table->anim) {
                Unk_SsAnimateParams params;
                at<U32>(&params,0) = table->anim;
                auto sender = itemHandle(GetContextProcess());
                auto h = itemHandle(obj);
                Unk_BoxedValue args[4]{};
                args[0].m_type = 15;
                sub_0becb40(reinterpret_cast<void**>(args),&params);
                sub_0a72150(sender.m_pRec,sender.m_id,&g_176fe00,0x09a3f435,h.m_pRec,h.m_id,args,args+1,args+2,args+3);
            }
            obj->ChangeParentProcess(g_1769bb0.field_108);
            assign(propHandle(c,i),obj);
        }
        count = end;
    } else {
        for (U32 i=wanted; i<count; ++i) {
            auto& h = propHandle(c,i);
            if (Unk_ProcessFromHandleNoMark(h.m_pRec,h.m_id)) {
                sub_0a7f5c0(h.m_pRec,h.m_id);
                assign(propHandle(c,i),nullptr);
            }
        }
        count = wanted;
    }
}

// @func 0x00055b750
void sub_055b750(PlayerItems::Control* c, U32 id, I32 count, bool replace)
{
    I32 index = slot<I32>(c,0x1e0,id,true);
    if (index==-1) return;
    auto* obj = item(c,index);
    if (obj) {
        U32 key;
        if (sub_06c0f30(obj)==id) {
            key = slot<U32>(obj,0x6b0);
            if (!key) return;
            count -= slot<I32>(obj,0x6b8);
            count -= slot<I32>(bag(c),0xa8,key);
        } else if (!replace) {
            key = sub_06c3fc0(id);
            if (!key || key!=slot<U32>(obj,0x6b0)) return;
            count -= slot<I32>(obj,0x6b8);
        } else {
            sub_055bd00(c,index,false);
            sub_0a7f5b0(obj);
            obj = nullptr;
        }
        if (obj) {
            if (count<=0) return;
            slot<void>(bag(c),0x80,key,count,true,false,false);
            slot<void>(obj,0x6d8,c->m_pOwner);
            return;
        }
    }
    Entry data{};
    data.m_id = id;
    data.m_ammo = count;
    at<I32>(&data,0x18) = at<I32>(&data,0x1c) = -1;
    slot<void>(c,0x478,&data,true,true);
}

// @func 0x00055b910
bool sub_055b910(PlayerItems::Control* c, PlayerItems::Entry* source, bool)
{
    auto* dest = entry(c,source->m_id);
    if (!dest) {
        sub_0c84610(6);
        sub_0c84a70("Invalid weaponDefId %s\n","");
        return false;
    }
    if (dest->m_id!=source->m_id) {
        active(*dest) = false;
        dest->m_slot = -1;
    } else if (active(*dest) && sub_06c1450(source->m_id)) {
        for (I32 off = 0x18; off <= 0x24; off += 12)
            if (at<I32>(source,off)>at<I32>(dest,off)) at<I32>(dest,off) = at<I32>(source,off);
        at<U32>(dest,0x14) |= at<U32>(source,0x14);
        if (I32(source->m_ammo)>0)
            if (auto* data = sub_06bf260(source->m_id))
                slot<void>(bag(c),0x80,at<U32>(data,0x70),source->m_ammo,true,false,false);
        return true;
    }
    signed char previous[11];
    __builtin_memcpy(previous,dest->pad_08,sizeof(previous));
    active(*dest) = true;
    __builtin_memcpy(dest,source,0x28);
    for (U32 i=0; i<11; ++i) {
        auto& next = at<signed char>(dest,8+i);
        if (next<previous[i]) next = previous[i];
    }
    if (sub_006ef60(g_156aed8,0) && at<I32>(g_156a488,0x2ec8) && !slot<bool>(g_156a488,0x50)) {
        if (dest->m_id==0xb7bfac29 && dest->pad_08[2]<1) dest->pad_08[2] = 1;
        if (dest->m_id==0xfc346332 && dest->pad_08[0]<1) dest->pad_08[0] = 1;
    }
    return true;
}

// @func 0x00055bb60
bool sub_055bb60(PlayerItems::Control* c)
{
    auto* obj = resolveItem(at<Unk_ProcessHandle>(c->m_pOwner,0xff8));
    return obj && !sub_0ad0560((IDrawControl*)sub_07e0050(obj),-1);
}

// @func 0x00055bc10
Process* sub_055bc10(PlayerItems::Control* c)
{
    auto* obj = resolve(at<Unk_ProcessHandle>(c->m_pOwner,0xff8));
    if (obj && !sub_0ad0560((IDrawControl*)sub_07e0050(obj),-1)) return obj;
    I32 index = sub_07a96d0(at<void*>(c->m_pOwner,0xfe0),2);
    return index==-1 ? obj : sub_07a9990(at<void*>(c->m_pOwner,0xfe0),index);
}

// @func 0x00055bd00
void sub_055bd00(PlayerItems::Control* c, I32 index, bool reset)
{
    if (at<U8>(c->m_pOwner,0x40)&4) return;
    auto* obj = static_cast<ProcessWeaponBase*>(item(c,index));
    if (!obj) return;
    itemMessage(itemHandle(obj),0x57867593);
    U32 id = sub_06c0f30(obj);
    sub_055ad90(c,index,nullptr);
    Unk_Vec4 a = _mm_setzero_ps(), b = _mm_setzero_ps();
    obj->sub_07d6dc0(&a,&b,false,false,0.f);
    if (Unk_NetIsNetGame() &&
        !(sub_03fcd30(g_15d5d40) && sub_06c13d0(obj) && slot<I32>(obj,0x6b8)>0) &&
        !obj->sub_06c1390()) sub_0a7f5b0(obj);
    if (auto* e = entry(c,id)) active(*e) = false;
    auto* selected = slot<Process*>(c,0x110);
    if (reset) slot<void>(c,0x388,-1.f);
    slot<void>(itemAnim(c->m_pOwner),0xb8,0);
    if (selected && index!=5 && selected==obj) {
        at<I32>(c,0x134) = 5;
        for (I32 i=0; i<9; ++i) {
            if (i!=index && item(c,i)) {
                at<I32>(c,0x134) = i;
                break;
            }
        }
    }
    if (at<I32>(c,0x130)==index) at<I32>(c,0x130) = -1;
    auto* list = bag(c);
    slot<void>(list,0x98,id,slot<I32>(obj,0x6b8));
}

// @func 0x00055c080 sym=_Z11sub_055c080P20MoveActionController
void sub_055c080(PlayerItems::Control* c)
{
    auto* a = c->sub_07f4f20(1,false);
    auto* obj = slot<Process*>(c,0x110);
    auto* seq = sub_049dc80(c->m_pOwner);
    sub_04e0470(c->m_pOwner);
    if (!obj) {
        slot<void>(c,0x388,-1.f);
        return;
    }
    auto& current = at<I32>(c,0x128);
    auto& phase = at<I32>(c,0x138);
    auto& previous = at<I32>(c,0x13c);
    RECON_ASSERT(at<I32>(c,0x130)!=-2,"m_prevWeapon != DC::kWeaponSlotSwitchingWeapons",PLAYER_ITEM_FILE,"UpdateState",0x102a);
    RECON_ASSERT(current==-1 || current==-2 || current==at<I32>(c,0x134),"m_currentWeapon == DC::kWeaponSlotNoWeapon || m_currentWeapon == DC::kWeaponSlotSwitchingWeapons || m_currentWeapon == m_selectedWeapon",PLAYER_ITEM_FILE,"UpdateState",0x102c);
    auto resume = [c,obj]() {
        c->CreateAction(3);
        auto* next = (Unk_MoveAction*)::operator new(0x48);
        auto h = itemHandle(obj);
        itemAction(next,h,slot<I32>(c,0xa0,obj),vt_14be698);
        c->sub_07f4cd0(1,next);
    };
    auto finished = [a]() { return (a->m_state|1)==3; };
    switch (phase) {
    case 0:
        slot<void>(c,0x3b0,.2f);
        return;
    case 1:
        RECON_ASSERT(a,"pAction",PLAYER_ITEM_FILE,"UpdateState",0x1034);
        if (a->m_id==2) {
            current = at<I32>(c,0x12c);
            sub_055d0f0(c,current);
            phaseChange(c,2);
        }
        slot<void>(c,0x3b0,.2f);
        return;
    case 2:
        slot<void>(c,0x3b0,.2f);
        RECON_ASSERT(a,"pAction",PLAYER_ITEM_FILE,"UpdateState",0x1043);
        if (a->m_id==2 && finished()) slot<void>(c,0x460);
        return;
    case 3:
        if (a->m_id==3 && finished()) {
            resume();
            setItemBlock(c,0x474e9a6b);
        }
        return;
    case 4: {
        RECON_ASSERT(a,"pAction",PLAYER_ITEM_FILE,"UpdateState",0x1058);
        if (sub_06c0f30(obj)==0x2be27d25 && slot<U32>(itemAnim(c->m_pOwner),0x78)==0x936e1aed &&
            itemPhase(c->m_pOwner)>.5f) slot<void>(c,0x348,.5f);
        if (sub_06c11b0(obj)==13 && itemPhase(c->m_pOwner)>.7f) slot<void>(c,0x348,.2f);
        else if (a->m_id!=12) slot<void>(c,0x3b0,.2f);
        I32 count = slot<I32>(obj,0x6b8);
        if (count==slot<I32>(obj,0x6c0) ||
            ((!g_15f5110[0x39] || sub_037cd90()) && !quantity(c,obj))) slot<void>(c,0x328);
        if ((a->m_id|8)!=12 || !finished()) return;
        seq->RemovePlayerMoveAction(a,1);
        slot<void>(c,0x348,slot<bool>(c,0x1f0) ? .2f : .5f);
        setItemBlock(c,0x474e9a6b);
        if (previous==3) resume();
        else if (slot<bool>(c,0x1f0)) slot<void>(itemAnim(c->m_pOwner),0x50,.4f);
        break;
    }
    case 6: case 7:
        slot<void>(c,0x3b0,.2f);
        RECON_ASSERT(a,"pAction",PLAYER_ITEM_FILE,"UpdateState",0x108b);
        if (a->m_id==8) phaseChange(c,8);
        return;
    case 8:
        slot<void>(c,0x3b0,.2f);
        RECON_ASSERT(a,"pAction",PLAYER_ITEM_FILE,"UpdateState",0x1094);
        if (a->m_id==8 && finished()) {
            seq->RemovePlayerMoveAction(a,1);
            current = -1;
            slot<void>(itemAnim(c->m_pOwner),0x50,.6f);
            phaseChange(c,0);
        }
        return;
    case 9:
        slot<void>(c,0x3b0,.2f);
        RECON_ASSERT(a,"pAction",PLAYER_ITEM_FILE,"UpdateState",0x10a1);
        if (a->m_id==2) {
            current = at<I32>(c,0x12c);
            sub_055d0f0(c,current);
            slot<void>(c,0x488,current);
            phaseChange(c,2);
        }
        return;
    case 11:
        RECON_ASSERT(a,"pAction",PLAYER_ITEM_FILE,"UpdateState",0x10ae);
        if (a->m_id!=11 || !finished()) return;
        seq->RemovePlayerMoveAction(a,1);
        if (previous==3) resume();
        break;
    default: return;
    }
    if (phase!=previous) {
        phaseChange(c,previous);
        if (phase==4) sub_0017270(g_1565d90,0xeb0a3526,c->m_pOwner,nullptr,&g_16207d0,nullptr);
    }
}

// @func 0x00055cb60
void sub_055cb60(PlayerItems::Control* c, Process* obj, I32 index, bool flag)
{
    at<bool>(c->m_pOwner,0x1e1c) = false;
    c->sub_07f4e80(1,true);
    if (at<U8>(obj,0x748)&0x10) {
        slot<void>(c,0x238,obj);
        return;
    }
    c->CreateAction(6);
    auto* a = (Unk_MoveAction*)::operator new(0x48);
    sub_055df50(a,itemHandle(obj),index);
    c->sub_07f4cd0(1,a);
    c->CreateAction(8);
    auto* b = (Unk_MoveAction*)::operator new(0x48);
    itemAction(b,itemHandle(obj),index,vt_14bea88);
    c->sub_07f4cd0(1,b);
    phaseChange(c,flag ? 7 : 6);
    slot<void>(c,0x3b0,.2f);
}

// @func 0x00055cd40
void sub_055cd40(PlayerItems::Control* c, Process* old, I32, Process* next, I32 dest, bool)
{
    c->sub_07f4e80(1,true);
    c->CreateAction(9);
    auto* a = (Unk_MoveAction*)::operator new(0x58);
    auto previous = itemHandle(old);
    auto index = slot<I32>(c,0xa0,old);
    itemAction(a,previous,index,vt_14be938);
    assign(at<Unk_ProcessHandle>(a,0x48),next);
    c->sub_07f4cd0(1,a);
    c->CreateAction(10);
    auto* b = (Unk_MoveAction*)::operator new(0x68);
    itemAction(b,itemHandle(next),dest,vt_14be858);
    assign(at<Unk_ProcessHandle>(b,0x48),old);
    at<I32>(b,0x58) = at<I32>(c,0x128);
    c->sub_07f4cd0(1,b);
    c->CreateAction(2);
    auto* d = (Unk_MoveAction*)::operator new(0x48);
    itemAction(d,itemHandle(next),dest,vt_14be7e8);
    c->sub_07f4cd0(1,d);
    phaseChange(c,9);
    slot<void>(c,0x3b0,.2f);
}

// @func 0x00055d0f0
void sub_055d0f0(PlayerItems::Control* c, I32 index)
{
    auto* obj = static_cast<NdAttachableObject*>(item(c,index));
    if (!obj) return;
    U32 joint = handId(slot<I32>(inventory(c->m_pOwner),0x2a0)!=0);
    attachItem(obj,c->m_pOwner,joint,Locator(_mm_setzero_ps(),_mm_setr_ps(0,0,0,1)));
    itemMessage(itemHandle(obj),0x3e1b51c0);
    slot<void>(itemAnim(c->m_pOwner),0xb0,index);
}

// @func 0x00055d250
void sub_055d250(Unk_MoveAction*)
{

}

// @func 0x00055d260
void sub_055d260(Unk_MoveAction* a)
{
    ::operator delete(a);
}

// @func 0x00055d270
void sub_055d270(Unk_MoveAction* a, Character* p)
{
    selectTargetItem(a,p);
    auto& h = target(a);
    if (h.m_pRec && h.m_id && h.m_pRec->m_pProcess && h.m_pRec->m_pProcess->field_8c == h.m_id) {
        U32 prior = slot<U32>(itemAnim(p),0x70);
        U32 oldMode = sub_04e0520(p);
        U32 next = sub_04df800(h.m_pRec,h.m_id,p,itemIndex(a));
        U32 newMode = slot<U32>(inventory(p),0x2a0);
        const bool blocked = slot<bool>(inventory(p),0x2b0);
        // Q14: the three tests are written in the reverse of the order the original makes them.
        if (oldMode == newMode && prior == next && !blocked) {
            slot<void>(itemAnim(p),0x10,prior,0.f,1.f);
        } else {
            float blend;
            if (prior==0x6e681313 || prior==0x20048625) {
                if (slot<bool>(inventory(p),0x1f0)) blend = .2f;
                else blend = .6f;
            } else if (prior==0) {
                blend = .6f;
            } else {
                blend = .2f;
            }
            playItem(p,next,blend,1.f);
        }
    }
    a->m_state = 3;
}

// @func 0x00055d430
void sub_055d430(Unk_MoveAction*, Character*)
{

}

// @func 0x00055d440
void sub_055d440(Unk_MoveAction* a, intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    a->Unk_MoveAction::sub_07f4930(delta,lo,hi);
}

// @func 0x00055d450
void sub_055d450(Unk_MoveAction*)
{

}

// @func 0x00055d460
void sub_055d460(Unk_MoveAction* a)
{
    ::operator delete(a);
}

// @func 0x00055d470
void sub_055d470(Unk_MoveAction* a, Character* p)
{
    selectTargetItem(a,p);
}

// @func 0x00055d510
void sub_055d510(Unk_MoveAction*, Character*)
{

}

// @func 0x00055d520
void sub_055d520(Unk_MoveAction*)
{

}

// @func 0x00055d530
void sub_055d530(Unk_MoveAction* a)
{
    ::operator delete(a);
}

// @func 0x00055d540
void sub_055d540(Unk_MoveAction* a, Character* p)
{
    // Q14: The target lookup is inlined before item playback.
    if (auto* obj = resolve(target(a))) sub_04dfa60(p,obj,itemIndex(a));
    playItem(p,0xc9ebffb9,.2f,-1.f);
}

// @func 0x00055d600
void sub_055d600(Unk_MoveAction* a, Character* p)
{
    bool fast = slot<bool>(inventory(p),0x1f0);
    float phase = itemPhase(p);
    if (phase > .9f || (fast && phase > .6f)) a->m_state = 3;
}

// @func 0x00055d660
void sub_055d660(Unk_MoveAction*)
{

}

// @func 0x00055d670
void sub_055d670(Unk_MoveAction* a)
{
    ::operator delete(a);
}

// @func 0x00055d680
void sub_055d680(Unk_MoveAction* a, Character* p)
{
    selectTargetItem(a,p);
    at<bool>(a,0x44) = false;
    at<bool>(a,0x45) = true;
    auto* obj = static_cast<ProcessWeaponBase*>(resolve(target(a)));
    auto* def = obj ? sub_06bfbf0(obj) : nullptr;
    WeaponSetWeaponOverlayBase(p,obj);
    WeaponSetWeaponOverlayDrawHolster(p,def,itemIndex(a));
    playItem(p,0xf248fdcc,.1f,-1.f);
    if (def) {
        at<bool>(a,0x44) = at<bool>(def,0x19);
        if (!at<bool>(def,0x70)) obj->sub_06c0730();
    }
    if (obj)
        if (auto* info = obj->sub_06c05a0())
            if (at<bool>(info,0x8c)) itemMessage(itemHandle(obj),0x271af020);
    slot<void>(at<void*>(p,0x1098),0xe0);
}

// @func 0x00055d920
void sub_055d920(Unk_MoveAction*, Character*)
{

}

// @func 0x00055d930
void sub_055d930(Unk_MoveAction* a, Character* p)
{
    float t = itemPhase(p);
    bool quick = slot<bool>(inventory(p),0x1f0);
    if (!at<bool>(a,0x45)) {
        bool transition = at<bool>(a,0x44);
        if (transition && !quick) {
            if (slot<U32>(itemAnim(p),0x70)==0x26973f70) {
                if (t>.9f) {
                    slot<void>(itemAnim(p),0x20,0.f,.2f);
                    a->m_state = 3;
                }
            } else if (t>.9f) {
                playItem(p,0x26973f70,.2f,-1.f);
            }
        } else if (t>.3f && quick) {
            if (transition) {
                Unk_EffInfo info;
                info.field_04 = 0x297d2f10;
                info.field_08 = 0xc0763a75;
                sub_0057e00(&info);
            }
            a->m_state = 3;
        } else {
            U32 i = itemIndex(a);
            switch (i) {
            case 0: case 1: case 5:
                if (t>.6f) a->m_state = 3;
                else if (t>.9f) a->m_state = 3;
                break;
            default:
                if (t>.6f && i==6) a->m_state = 3;
                else if (t>.9f) a->m_state = 3;
                break;
            }
        }
        if ((a->m_state|1)==3 && slot<U32>(itemAnim(p),0x70)==0xf248fdcc)
            vfn<void(void*,float,float)>(itemAnim(p),0x20)(itemAnim(p),0.f,quick ? .1f : .2f);
    }
    at<bool>(a,0x45) = false;
}

// @func 0x00055daf0
void sub_055daf0(Unk_MoveAction*)
{

}

// @func 0x00055db00
void sub_055db00(Unk_MoveAction* a)
{
    ::operator delete(a);
}

// @func 0x00055db10
void sub_055db10(Unk_MoveAction* a, Character* p)
{
    selectTargetItem(a,p);
    bool fast = slot<bool>(inventory(p),0x1f0);
    auto& prior = at<I32>(a,0x58);
    auto& next = at<I32>(a,0x40);
    if (slot<bool>(inventory(p),0x150,&prior,&next,fast)) {
        a->m_state = 3;
        return;
    }
    auto* prev = resolve(at<Unk_ProcessHandle>(a,0x48));
    auto* obj = resolve(target(a));
    if (prev) WeaponSetWeaponOverlayDrawHolster(p,sub_06bfbf0(prev),prior);
    playItem(p,0xe8f235f2,.2f,-1.f);
    at<I32>(a,0x5c) = 0;
    at<U16>(a,0x60) = 0;
    if (U32(prior)>6) return;
    if (0x63 & (1u<<prior)) {
        at<bool>(a,0x61) = next>=2 && next<=4;
        return;
    }
    if ((prior==2 || prior==3) && U32(next)<=6 &&
        ((0x73 & (1u<<next)) || (prev && sub_06c11b0(prev)==13) || (obj && sub_06c11b0(obj)==13)))
        at<bool>(a,0x61) = true;
    if (!g_15f5110[0x2fc] || (next&~1)==2) at<bool>(a,0x61) = true;
}

struct HolsterFlags { U8 m_60, m_61; };   // returned by value: read as one word [V 0x55ddfb]
static inline HolsterFlags holsterFlags(Unk_MoveAction* a) { return at<HolsterFlags>(a,0x60); }

// @func 0x00055ddd0
void sub_055ddd0(Unk_MoveAction* a, Character* p)
{
    bool quick = slot<bool>(inventory(p),0x1f0);
    I32 frame = at<I32>(a,0x5c);
    if (frame) {
        const HolsterFlags flags = holsterFlags(a);
        if (flags.m_60) {
            if ((quick && itemPhase(p)>=.6f) ||
                (slot<bool>(itemAnim(p),0x18) && slot<float>(itemAnim(p),0x38)>.99f) ||
                !slot<U32>(itemAnim(p),0x70)) a->m_state = 3;
        } else if (!flags.m_61 ? frame==1 : itemPhase(p)>=.6f) {
            if (auto* obj = resolve(target(a)))
                WeaponSetWeaponOverlayDrawHolster(p,sub_06bfbf0(obj),itemIndex(a));
            playItem(p,0xc9ebffb9,.2f,-1.f);
            at<bool>(a,0x60) = true;
        }
    }
    ++at<I32>(a,0x5c);
}

// @func 0x00055df50
void sub_055df50(Unk_MoveAction* a, Unk_ProcessHandle h, I32 index)
{
    itemAction(a,h,index,vt_14be8c8);
    at<bool>(a,0x44) = true;
    auto& stored = target(a);
    bool valid = stored.m_pRec && stored.m_id && stored.m_pRec->m_pProcess &&
                 stored.m_pRec->m_pProcess->field_8c == stored.m_id;
    RECON_ASSERT(valid,"m_weapon.HandleValid()",PLAYER_ITEM_FILE,"PlayerHolsterWeaponAction",0x15e);
}

// @func 0x00055e070
void sub_055e070(Unk_MoveAction*)
{

}

// @func 0x00055e080
void sub_055e080(Unk_MoveAction* a)
{
    ::operator delete(a);
}

// @func 0x00055e090
void sub_055e090(Unk_MoveAction* a, Character* p)
{
    // Q14: The target lookup is inlined before item playback.
    if (auto* obj = resolve(target(a))) sub_04dfa60(p,obj,itemIndex(a));
    playItem(p,0x4ed990b7,.3f,-1.f);
}

// @func 0x00055e150
void sub_055e150(Unk_MoveAction* a, Character* p)
{
    if (!at<bool>(a,0x44)) {
        bool fast = slot<bool>(inventory(p),0x1f0);
        float phase = itemPhase(p);
        if (double(phase) >= .9 || (fast && phase > .8f)) {
            a->m_state = 3;
            slot<void>(inventory(p),0x1b0,itemIndex(a));
        }
        if (auto* obj = resolve(target(a)))
            if (phase > .4f) sendTypedItemMessage<2>(itemHandle(obj), 0xb101e4f1, itemIndex(a));
    }
    at<bool>(a,0x44) = false;
}

// @func 0x00055e2f0
void sub_055e2f0(Unk_MoveAction*)
{

}

// @func 0x00055e300
void sub_055e300(Unk_MoveAction* a)
{
    ::operator delete(a);
}

// @func 0x00055e310
void sub_055e310(Unk_MoveAction* a, Character* p)
{
    // Q14: The target lookup is inlined before item playback.
    if (auto* obj = resolve(target(a))) sub_04dfa60(p,obj,itemIndex(a));
    playItem(p,0x4ed990b7,.2f,-1.f);
}

// @func 0x00055e3d0
void sub_055e3d0(Unk_MoveAction* a, Character* p)
{
    float t = itemPhase(p);
    bool fast = slot<bool>(inventory(p),0x1f0);
    if (t>.8f || (fast && t>.6f)) {
        a->m_state = 3;
        WeaponSetWeaponOverlayBase(p,Unk_ProcessFromHandle(at<Unk_ProcessHandle>(a,0x48)));
        slot<void>(inventory(p),0x1b0,itemIndex(a));
    }
    if (t>.4f)
        if (auto* obj = resolve(target(a))) itemMessage(itemHandle(obj),0xb101e4f1);
}

// @func 0x00055e5e0
void sub_055e5e0(Unk_MoveAction*)
{

}

// @func 0x00055e5f0
void sub_055e5f0(Unk_MoveAction* a)
{
    ::operator delete(a);
}

// @func 0x00055e600
void sub_055e600(Unk_MoveAction* a, Character* p)
{
    selectTargetItem(a,p);
    if (slot<U32>(itemAnim(p),0x70)==0x4ed990b7) {
        auto* control = itemAnim(p);
        (*(void (***)(void*))control)[0x58/8](control);
    } else {
        auto* control = itemAnim(p);
        (*(void (***)(void*,U32,float,float))control)[8/8](control,0xf248fdcc,0.f,-1.f);
    }
}

// @func 0x00055e6e0
void sub_055e6e0(Unk_MoveAction* a, Character* p)
{
    if (itemPhase(p) > .999f) a->m_state = 3;
}

// @func 0x00055e710
void sub_055e710(Unk_MoveAction*)
{

}

// @func 0x00055e720
void sub_055e720(Unk_MoveAction* a)
{
    ::operator delete(a);
}

// @func 0x00055e730
void sub_055e730(Unk_MoveAction* a, Character* p)
{
    selectTargetItem(a,p);
    WeaponSetWeaponOverlayDrawHolster(p,sub_06bfbf0(Unk_ProcessFromHandle(target(a))),itemIndex(a));
    slot<void>(itemAnim(p),0x50,.6f);
    playItem(p,0xc9ebffb9,.2f,-1.f);
}

// @func 0x00055e890
void sub_055e890(Unk_MoveAction* a, Character* p)
{
    if (itemPhase(p) == 1.f) a->m_state = 3;
}

// @func 0x00055e8d0
void sub_055e8d0(Unk_MoveAction*)
{

}

// @func 0x00055e8e0
void sub_055e8e0(Unk_MoveAction* a)
{
    ::operator delete(a);
}

// @func 0x00055e8f0
void sub_055e8f0(Unk_MoveAction* a, Character* p)
{
    // Q14: The target lookup is inlined before item playback.
    if (auto* obj = resolve(target(a))) sub_04dfa60(p,obj,itemIndex(a));
    playItem(p,0xe8f235f2,.4f,-1.f);
}

// @func 0x00055e9b0
void sub_055e9b0(Unk_MoveAction* a, Character* p)
{
    if (slot<bool>(inventory(p),0x1f0) || itemPhase(p) > .3f) {
        slot<void>(itemAnim(p),0x50,.6f);
        a->m_state = 3;
    }
}

// @func 0x00055ea10
void sub_055ea10(PlayerItems::Control* c, I32 index, Process* obj)
{
    if (!obj) return;
    slot<void>(c,0x1c0);
    at<I32>(c,0x144) = playerFrame(c);
    auto& current = at<I32>(c,0x128);
    if (current!=-2) at<I32>(c,0x130) = current;
    current = at<I32>(c,0x134) = index;
    sub_055d0f0(c,index);
    if (at<I32>(c,0x138)!=5) {
        if (!sub_0a7f180(c->m_pOwner,0xbc9990a7)) {
            c->sub_07f4e80(1,true);
            c->CreateAction(3);
            auto* a = (Unk_MoveAction*)::operator new(0x48);
            auto h = itemHandle(obj);
            itemAction(a,h,slot<I32>(c,0xa0,obj),vt_14be698);
            c->sub_07f4cd0(1,a);
        }
        phaseChange(c,3);
    }
    slot<void>(c,0x488,index);
    slot<void>(c,0x348,.2f);
    sub_04dfa60(c->m_pOwner,obj,index);
    U32 anim = sub_04df800(obj->m_pHandle,obj->field_8c,c->m_pOwner,index);
    if (sub_0a7f180(c->m_pOwner,0xbc9990a7)) {
        auto* control = itemAnim(c->m_pOwner);
        (*(void (***)(void*,float))control)[0x50/8](control,.6f);
    } else {
        auto* control = itemAnim(c->m_pOwner);
        (*(void (***)(void*,U32,float,float))control)[8/8](control,anim,0.f,1.f);
    }
    at<I32>(c,0x12c) = index;
    if (index==5) at<U32>(c,0x200) = sub_06c0f30(obj);
    else if (U32(index)<=3) {
        at<U32>(c,0x1f0) = sub_06c0f30(obj);
        I32 selected = at<I32>(c,0x134);
        if (selected<=1) at<I32>(c,0x1f8) = selected;
        else at<I32>(c,0x1fc) = selected;
    }
    if (static_cast<ProcessWeaponBase*>(obj)->sub_06c1630())
        at<U32>(c,0x1f4) = sub_06c0f30(obj);
}

// @func 0x00055ecf0
void sub_055ecf0(PlayerItems::Control* c, I32 index)
{
    auto* obj = static_cast<ProcessWeaponBase*>(item(c,index));
    at<bool>(c->m_pOwner,0x1e1c) = false;
    if (!obj) return;
    if (at<U8>(obj,0x748)&0x10) {
        slot<void>(c,0x238,obj);
        return;
    }
    const Unk_WeaponAnimInfo* info = nullptr;
    if (sub_055bb60(c)) {
        if (auto* def = sub_06bfbf0(obj))
            info = at<Unk_WeaponAnimInfo*>(def,g_15f5110[0x2fc] ? 0xc0 : 0xb8);
    }
    if (!info) info = obj->sub_06c05a0();
    if (info && at<bool>(info,0x8c)) itemMessage(itemHandle(obj),0xf57ba7ff);
    // The binary reads the locator offsets unconditionally after selecting a record.
    bool second = (index|2)==3;
    U32 joint = info ? (second ? info->m_3c : info->m_04) : 0;
    Locator offset = second ? info->m_holster2 : info->m_holster;
    NdGameObject* parent = c->m_pOwner;
    if (info && at<I32>(info,second ? 0x64 : 0x38)==1) {
        if (auto* prop = sub_055bc10(c)) {
            parent = static_cast<NdGameObject*>(prop);
            obj->ChangeParentProcess(g_1769bb0.field_108);
        }
    }
    attachItem(obj,parent,joint,offset);
    itemMessage(itemHandle(obj),0xb101e4f1);
    slot<void>(itemAnim(c->m_pOwner),0xa8,index);
}

// @func 0x00055f050
void sub_055f050(PlayerItems::Control* c, U32 id)
{
    if (!Unk_NetIsNetGame()) return;
    U32 player = screen(c);
    for (I32 i=0; i<I32(sub_0404e50(g_15dd368,player)); ++i) {
        auto* booster = sub_0403a80(g_15dd368,player,i,-1);
        if (!booster) continue;
        I32 level = GetInGameStoreBoosterLevelForSale(g_15dd368,player,i,-1);
        if (level<0) continue;
        auto* data = sub_0403800(g_15dd368,booster,level);
        if (!data) continue;
        auto* list = at<U8*>(data,0x10);
        // Q14: Use this loop form to match the index and address calculation.
        for (size_t j = 0; j < at<U32>(data,8); ++j) {
            if (at<U32>(list,j*12)!=0x47a25f2c || at<U32>(list,j*12+8)!=id) continue;
            g_15f769d = 1;
            sub_0404e70(g_15dd368,player,i);
            g_15f769d = 0;
            break;
        }
    }
}

static inline void enterPhase11(PlayerItems::Control* c, PhasePair phases)
{
    I32 phase = phases.m_phase;
    if (phase==11) return;
    if (phase==4) at<I32>(c,0x138) = phase = phases.m_previous;
    if (phase==2) at<I32>(c,0x138) = phase = 3;
    if (phase==11) return;
    at<I32>(c,0x13c) = phase;
    at<I32>(c,0x138) = 11;
    at<I32>(c,0x140) = playerFrame(c);
}

// @func 0x00055f170
void sub_055f170(PlayerItems::Control* c, I32 mode)
{
    at<I32>(c,0x1e4) = mode;
    auto* obj = vfn<Process*(Control*,I32)>(c,0x108)(c,at<I32>(c,0x128));
    if (!obj) return;
    auto* current = c->sub_07f4f20(1,true);
    if (current && current->m_pOwner!=c && (current->m_state|1)!=3) {
        slot<void>(c,0x480,mode);
        return;
    }
    c->sub_07f4e80(1,true);
    c->CreateAction(11);
    auto* a = (Unk_MoveAction*)::operator new(0x48);
    auto h = itemHandle(obj);
    I32 index = at<I32>(c,0x128);
    U8 hand = slot<I32>(c,0x2a0);
    itemAction(a,h,index,vt_14beaf8);
    at<U8>(a,0x44) = hand;
    at<bool>(a,0x45) = false;
    c->sub_07f4cd0(1,a);
    enterPhase11(c,at<PhasePair>(c,0x138));
}

// @func 0x00055f370
void sub_055f370(Unk_MoveAction*)
{

}

// @func 0x00055f380
void sub_055f380(Unk_MoveAction* a)
{
    ::operator delete(a);
}

// @func 0x00055f390
void sub_055f390(Unk_MoveAction* a, Character* p)
{
    // Q14: The target lookup is inlined before item playback.
    if (auto* obj = resolve(target(a))) sub_04dfa60(p,obj,itemIndex(a));
    playItem(p,0x8f740e13,.2f,-1.f);
}

// @func 0x00055f450
void sub_055f450(Unk_MoveAction* a, Character* p)
{
    sub_055f530(a,p);
}

// @func 0x00055f460
void sub_055f460(Unk_MoveAction* a, Character* p)
{
    if (at<bool>(a,0x45) && itemPhase(p) >= .7f) {
        slot<void>(itemAnim(p),0x48,1.f);
        a->m_state = 3;
    } else if (itemPhase(p) >= .95f) {
        slot<void>(itemAnim(p),0x48,1.f);
        sub_055f530(a,p);
        a->m_state = 3;
    }
}

// @func 0x00055f4f0
void sub_055f4f0(Unk_MoveAction* a, Character* p, const void* event)
{
    if (sub_0a0c2a0(at<void*>(event,8))==0x1b6bc2a9) sub_055f530(a,p);
}

// @func 0x00055f530
void sub_055f530(Unk_MoveAction* a, Character* p)
{
    if (at<bool>(a,0x45)) return;
    auto* obj = static_cast<NdAttachableObject*>(resolve(target(a)));
    if (!obj) return;
    U32 joint = handId(at<U8>(a,0x44)==1);
    obj->ChangeParentProcess(g_1769bb0.field_f8);
    obj->sub_07d47f0(p,g_115ae20.m_value);
    obj->sub_07d47f0(p,obj->sub_07d4ae0(joint).m_value);
    at<Unk_Vec4>(obj,0x3f0) = _mm_setzero_ps();
    at<Unk_Vec4>(obj,0x400) = _mm_setr_ps(0,0,0,1);
    itemMessage(itemHandle(obj),0x75457f95);
    at<bool>(a,0x45) = true;
}

// @func 0x00055f6e0
bool sub_055f6e0(PlayerItems::Control* c)
{
    U32 phase = at<U32>(c,0x138);
    if (phase>7 || !(0xec & (1u<<phase))) return false;
    c->sub_07f4e80(1,true);
    auto* obj = slot<Process*>(c,0x110);
    auto* info = obj ? sub_06c0f40(obj) : nullptr;
    if (!info) {
        phaseChange(c,0);
        return false;
    }
    c->CreateAction(4);
    bool extended = at<bool>(info,8);
    auto* a = (Unk_MoveAction*)::operator new(extended ? 0x50 : 0x48);
    auto h = itemHandle(obj);
    I32 index = slot<I32>(c,0xa0,obj);
    if (extended) itemAction(a,h,index,vt_14beb68);
    else sub_05607a0(a,h,index,false);
    c->sub_07f4cd0(1,a);
    if (at<I32>(c,0x138)!=4) {
        phaseChange(c,4);
        sub_0017270(g_1565d90,0xeb0a3526,c->m_pOwner,nullptr,&g_16207d0,nullptr);
    }
    at<bool>(c,0x588) = false;
    if (at<I32>(c,0x13c)!=5) at<I32>(c,0x13c) = 3;
    slot<void>(c,0x3b0,.2f);
    return true;
}

// @func 0x00055f970
void sub_055f970(Unk_MoveAction*)
{

}

// @func 0x00055f980
void sub_055f980(Unk_MoveAction* a)
{
    ::operator delete(a);
}

// @func 0x00055f990
void sub_055f990(Unk_MoveAction* a, Character* p)
{
    if (auto* obj = resolve(target(a))) sub_04dfa60(p,obj,itemIndex(a));
    auto* obj = static_cast<ProcessWeaponBase*>(resolve(target(a)));
    if (!obj) {
        a->m_state = 3;
        return;
    }
    playItem(p,0x20048625,.2f,-1.f);
    if (sub_06c0f40(obj)) {
        if (U32 id = obj->sub_06c5c90(slot<bool>(p,0x668))) {
            Unk_SsAnimateParams params;
            at<U32>(&params,0) = id;
            at<float>(&params,8) = obj->sub_06c4780();
            itemAnimFlags(params,p);
            animateItem(obj,nullptr,params);
        }
    }
    at<bool>(a,0x4e) = true;
    at<U16>(a,0x44) = 0x101;
    at<U16>(a,0x4c) = 0;
}

// @func 0x00055fc50
void sub_055fc50(Unk_MoveAction* a, Character* p)
{
    sub_049dc80(p)->sub_07f4680(0x2541940e);
    auto h = target(a);
    // Q14: select the default joint on zero before boxing its ID.
    U32 joint = slot<I32>(inventory(p), 0x2a0) == 0 ? handId(false) : handId(true);
    sendTypedItemMessage<3>(h, 0xd6ab6417, joint);
}

// @func 0x00055fd30
void sub_055fd30(Unk_MoveAction* a, Character* p)
{
    if (sub_049dc80(p)->sub_07f4490(0x2541940e)) {
        sub_049dc80(p)->sub_07f4680(0x2541940e);
        if (slot<U32>(itemAnim(p),0x78)==0x9b716335)
        {
            at<bool>(a,0x45) = true;
            at<bool>(a,0x4c) = true;
        }
    }
    if (sub_07be4e0(&at<Unk_PlayerJoypad>(p,0x1cb0),0xa0c81788,false)) {
        if (at<bool>(a,0x4e)) at<bool>(a,0x4e) = false;
        else at<bool>(a,0x4d) = true;
    }
    if (at<bool>(a,0x4c)) slot<void>(itemAnim(p),0x68,0x26523169,0x26523169,2);
}

// @func 0x00055fdf0 sym=_Z11sub_055fdf0P14Unk_MoveActionP9Character
void sub_055fdf0(Unk_MoveAction* a, Character* p)
{
    U32 phase = slot<U32>(itemAnim(p),0x78);
    float time = slot<float>(itemAnim(p),0x28,1);
    auto* obj = static_cast<ProcessWeaponBase*>(resolve(target(a)));
    if (!obj) {
        a->m_state = 3;
        return;
    }
    auto special = [p](){ return sub_06c0f30(slot<Process*>(inventory(p),0x110))==0xbae7bafd; };
    auto play = [p,obj](U32 id,bool adjust) {
        if (!id) return;
        Unk_SsAnimateParams params;
        at<U32>(&params,0) = id;
        at<float>(&params,8) = obj->sub_06c4780();
        auto& start = at<float>(&params,0x28);
        start = itemPhase(p);
        if (adjust) {
            auto* def = sub_06bfbf0(obj);
            if (def && at<U32>(def,0x10)==0xcfd36bc8)
                start = (float(slot<I32>(obj,0x6b8))+start)/6.f;
        }
        itemAnimFlags(params,p);
        animateItem(obj,nullptr,params);
        if (auto* control = sub_07dcc00(obj))
            if (auto* layer = sub_09f9d20(control,0x7339d08c))
                if (auto* inst = sub_09b5ef0(layer)) at<U8>(inst,0x99) |= 1;
    };
    if (phase==0x9b716335) {
        if (at<bool>(a,0x44)) {
            itemMessage(itemHandle(obj),0xc0e23ece);
            play(obj->sub_06c5e40(),true);
            at<bool>(a,0x44) = false;
        } else if (!(at<float>(a,0x48)>time)) {
            at<float>(a,0x48) = time;
            return;
        }
        if (special()) {
            if (!at<bool>(a,0x4d)) {
                at<bool>(a,0x45) = true;
                at<bool>(a,0x4c) = true;
            }
            slot<void>(obj,0x6d8,p);
        } else slot<void>(obj,0x6e0,p);
        at<bool>(a,0x4d) = false;
    } else if (phase==0x936e1aed) {
        if (at<bool>(a,0x4d) && special() && slot<I32>(obj,0x6b8)<=99) {
            at<bool>(a,0x4c) = false;
            at<bool>(a,0x45) = false;
            playItem(p,0x20048625,.2f,-1.f);
            if (sub_06c0f40(obj)) {
                if (U32 id = obj->sub_06c5c90(slot<bool>(p,0x668))) {
                    Unk_SsAnimateParams params;
                    at<U32>(&params,0) = id;
                    at<float>(&params,8) = obj->sub_06c4780();
                    itemAnimFlags(params,p);
                    animateItem(obj,nullptr,params);
                }
            }
            at<bool>(a,0x4d) = false;
        }
        if (at<bool>(a,0x45)) {
            itemMessage(itemHandle(obj),0xf9e8248c);
            play(obj->sub_06c5fc0(),false);
            slot<void>(at<U8*>(p,0x1080)+0x128,0xb0,0x82d4b74a,1,0,0);
            at<bool>(a,0x45) = false;
        }
        if (time>=.85f) {
            a->m_state = 3;
            return;
        }
    }
    at<float>(a,0x48) = time;
}

// @func 0x000560630
void sub_0560630(Unk_MoveAction* a, Character* p, const void* event)
{
    itemEvent<false>(a,p,event);
}

// @func 0x0005607a0
void sub_05607a0(Unk_MoveAction* a, Unk_ProcessHandle h, I32 index, bool flag)
{
    itemAction(a,h,index,vt_14bebd8);
    at<bool>(a,0x44) = flag;
    at<bool>(a,0x45) = false;
    at<bool>(a,0x46) = false;
    if (Unk_ProcessFromHandle(target(a)) && !at<bool>(a,0x44)) at<bool>(a,0x45) = true;
}

// @func 0x0005608d0
void sub_05608d0(Unk_MoveAction*)
{

}

// @func 0x0005608e0
void sub_05608e0(Unk_MoveAction* a)
{
    ::operator delete(a);
}

// @func 0x0005608f0
void sub_05608f0(Unk_MoveAction* a, Character* p)
{
    if (auto* obj = resolve(target(a))) sub_04dfa60(p,obj,itemIndex(a));
    sub_07dcc00(p);
    auto* obj = static_cast<ProcessWeaponBase*>(resolve(target(a)));
    if (!obj) {
        a->m_state = 3;
        return;
    }
    sub_06c0f40(obj);
    sub_06c11b0(obj);
    float speed = at<bool>(a,0x44) ? obj->sub_06c6140() : obj->sub_06c4780();
    U32 overlay = 0x6e681313;
    if (at<bool>(a,0x44)) {
        sub_04df1b0(p,speed);
        overlay = 0x8bdddbab;
    }
    playItem(p,overlay,.2f,.2f);
    slot<void>(at<void*>(p,0x1098),0xe0);
    U32 id = at<bool>(a,0x44) ? obj->sub_06c6280() : obj->sub_06c5c90(slot<bool>(p,0x668));
    if (!id) return;
    Unk_SsAnimateParams params;
    itemAnimFlags(params,p);
    at<float>(&params,8) = speed;
    at<U32>(&params,0) = sub_09f9960(sub_07dcc00(p),id).m_animId;
    animateItem(nullptr,a,params);
}

// @func 0x000560ca0
void sub_0560ca0(Unk_MoveAction* a, Character* p)
{
    auto h = target(a);
    // Q14: select the default joint on zero before boxing its ID.
    U32 joint = slot<I32>(inventory(p), 0x2a0) == 0 ? handId(false) : handId(true);
    sendTypedItemMessage<3, true>(h, 0xd6ab6417, joint);
}

struct ItemActionFlags { U8 m_44, m_45, m_46, m_47; };   // returned by value: read as one dword [V 0x560e9b]
static inline ItemActionFlags itemActionFlags(Unk_MoveAction* a) { return at<ItemActionFlags>(a,0x44); }

// @func 0x000560d50
void sub_0560d50(Unk_MoveAction* a, Character* p)
{
    auto* obj = resolve(target(a));
    if (!obj) {
        a->m_state = 3;
        return;
    }
    bool fast = slot<bool>(inventory(p),0x1f0);
    U32 kind = sub_06c11b0(obj);
    slot<void>(at<void*>(p,0x1098),0xe0);
    float threshold;
    if ((kind|1)==3) {
        threshold = .9f;
    } else {
        threshold = fast ? .85f : .7f;
        if (kind!=13) threshold = .95f;
    }
    if (at<bool>(a,0x44)) threshold = .9f;
    if (itemPhase(p)>=threshold && !at<bool>(a,0x45)) {
        a->m_state = 3;
        const ItemActionFlags flags = itemActionFlags(a);
        if (!flags.m_44 && !flags.m_46) {
            slot<void>(at<U8*>(p,0x1080)+0x128,0xb0,0x82d4b74a,1,0,0);
            at<bool>(a,0x46) = true;
        }
    }
    if (at<bool>(a,0x45) && itemPhase(p)>=threshold) {
        slot<void>(obj,0x6d8,p);
        at<bool>(a,0x45) = false;
    }
}

// @func 0x000560f10
void sub_0560f10(Unk_MoveAction* a, Character* p, const void* event)
{
    itemEvent<true>(a,p,event);
}

// @func 0x0005610c0
void sub_05610c0(PlayerItems::Control* c, Unk_ProcessHandle h, float blend)
{
    if (sub_04df450(c->m_pOwner) < .9999f) {
        sub_04df440(c->m_pOwner,1.f);
        sub_04df460(c->m_pOwner,blend);
    }
    auto* seq = sub_049dc80(c->m_pOwner);
    auto* block = static_cast<Unk_ProcessHandle*>(allocateBlock(seq));
    if (block) {
        block->m_pRec = h.m_pRec;
        block->m_id = h.m_id;
    }
    seq->sub_07f4500(0xc4527b24,block);
}

// @func 0x0005611a0
void sub_05611a0(Unk_MoveAction* a)
{
    at<void**>(a,0) = vt_14bec48+2;
    at<Unk_ArmIk>(a,0x50).Unk_ArmIk::~Unk_ArmIk();
}

// @func 0x0005611f0
void sub_05611f0(Unk_MoveAction* a)
{
    sub_05611a0(a);
    ::operator delete(a);
}

// @func 0x000561240
void sub_0561240(Unk_MoveAction* a, Character* p)
{
    if (g_15f769c) {
        a->m_state = 3;
        return;
    }
    auto block = [p](U32 id){ return sub_049dc80(p)->sub_07f4490(id); };
    auto remove = [p](U32 id){ sub_049dc80(p)->sub_07f4680(id); };
    auto& blend = at<float>(a,0x40);
    auto& goal = at<float>(a,0x44);
    auto& remaining = at<float>(a,0x48);
    if (auto* value = (float*)block(0x25d34c9c)) {
        float next = *value;
        auto* time = (const U32*)block(0x5bc6aab7);
        const U32 bits = time ? *time : 0;   // copied as a word [V 0x561292]
        goal = next;
        at<U32>(a,0x48) = bits;
        remove(0x25d34c9c);
        remove(0x5bc6aab7);
    }
    if (block(0x474e9a6b)) {
        if (goal>.0001f) {
            goal = 0.f;
            remaining = .2f;
        }
        remove(0x474e9a6b);
    }
    auto unit = [](float x){ float top = 1.f<x ? 1.f : x; return 0.f>top ? 0.f : top; };
    float delta = goal-blend;
    const float step = delta*unit(GetProcessDeltaTime()/remaining);
    blend = unit(blend+step);
    remaining -= GetProcessDeltaTime();
    if (remaining<0.f) remaining = 0.f;
    if (auto* h = (Unk_ProcessHandle*)block(0xc4527b24)) {
        auto* rec = h->m_pRec;
        const U32 handleId = h->m_id;
        target(a).m_pRec = rec;
        target(a).m_id = handleId;
        remove(0xc4527b24);
    }
    if (!Unk_ProcessFromHandle(target(a))) {
        a->m_state = 3;
        return;
    }
    float weight = sub_04df470(p);
    if (weight<.0001) {
        a->m_state = 3;
        return;
    }
    U32 id = slot<U32>(inventory(p),0x2a0);
    auto* ik = &at<Unk_ArmIk>(a,0x50);
    float time = slot<float>(p,0x1a0);
    sub_0a09980(ik,at<void*>(sub_07dcc00(p),0x18),id,0,time,weight);
}

// @func 0x0005614b0
void sub_05614b0(Unk_MoveAction* a, intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    a->Unk_MoveAction::sub_07f4930(delta,lo,hi);
    at<Unk_ArmIk>(a,0x50).Unk_ArmIk::sub_0a09930(delta,lo,hi);
}
