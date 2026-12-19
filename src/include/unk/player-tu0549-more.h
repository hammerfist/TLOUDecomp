#pragma once
#include "unk/game-object.h"
#include "unk/game-player.h"
#include "unk/gamelib-player.h"
#include "unk/process-handle.h"
namespace PlayerItems {
using Entry = Unk_54efc0Entry;
using Control = MoveActionController;
// First 0x28 bytes of an Entry, also built and copied on its own [V 0x55a754 0x55afb8].
struct ItemData {
    U32 m_id;        // +0x00
    U32 m_ammo;      // +0x04
    U8  m_08[16];    // +0x08
    I32 m_18, m_1c;
    U32 m_20;
    I32 m_24;
};
static_assert(sizeof(ItemData)==0x28,"item data size");
struct List {
    U32 flags;
    Entry entries[18];
    U8 tail[0x14];
};
static_assert(sizeof(List)==0x378,"inventory init span");
static_assert(sizeof(Entry)==0x30,"inventory stride");
template<class T> inline T& at(void* p, ptrdiff_t off)
{
    return *reinterpret_cast<T*>(static_cast<U8*>(p)+off);
}
template<class T> inline const T& at(const void* p, ptrdiff_t off)
{
    return *reinterpret_cast<const T*>(static_cast<const U8*>(p)+off);
}
template<class R, class... A> inline R slot(void* p, int offset, A... args)
{
    using Method = R (*)(void*, A...);
    return at<Method>(at<void*>(p,0),offset)(p,args...);
}
inline Unk_ProcessHandle& handle(Control* c,I32 i)
{
    return at<Unk_ProcessHandle>((U8*)c+16*ptrdiff_t(i),0x148);   // sign-extended, then scaled [V 0x552881]
}
inline Process* resolve(const Unk_ProcessHandle& h)
{
    return Unk_ProcessFromHandle(h.m_pRec,h.m_id);
}
inline void assign(Unk_ProcessHandle& h,Process* obj)
{
    h.m_pRec = obj ? obj->m_pHandle : nullptr;
    h.m_id = obj ? obj->field_8c : 0;
}
inline Entry* entry(Control* c,U32 id) { return slot<Entry*>(c,0x420,id); }
inline Process* item(Control* c,I32 index) { return slot<Process*>(c,0x108,index); }
inline bool& active(Entry& e) { return at<bool>(&e,0x28); }
}
namespace PlayerItems {
struct ItemAttachment {
    U8 hand;
    I32 joint;
    Locator offset;
};
static_assert(offsetof(ItemAttachment,offset)==0x10,"attachment locator");
}

namespace PlayerItems {
// Compact interface snapshot, distinct from the 0x30-byte inventory entry.
struct SlotState {
    U32 id;
    I32 amount, total, capacity, flags;
    bool enabled;
    U8 pad[3];
    I32 condition;
    U32 kind;
    I32 maximum, variant, level;
};
struct Display {
    SlotState slots[16];
    I32 count, selected, flags;
    bool first, second;
};
static_assert(sizeof(SlotState)==0x2c,"display stride");
}
void sub_054ea20(PlayerItems::List* list);
bool sub_054ecd0(U32 id, const PlayerItems::List* list);
void* sub_054ed60();
I32 sub_054efc0(const void* pList, I32 kind, Unk_54efc0Entry* out, I32 maxCount);
void sub_054f220(PlayerItems::Entry* entries);
void sub_054f2c0(PlayerItems::Entry* entries);
bool sub_054f350(U32 playerIndex, I32 ammo, I32 capacity, U32 id, I32* cost, I32* amount);
I32 sub_054f530(U32 index);
void sub_054f570(PlayerItems::Control* c);
void sub_054f590(PlayerItems::Control* c);
void sub_054f5c0(PlayerItems::Control* c, intptr_t delta, uintptr_t lo, uintptr_t hi);
void sub_054f5f0(PlayerItems::Control* c);
void sub_054f810(PlayerItems::Control* c, Character* p, const void* config);
void sub_054f900(PlayerItems::Control* c, Character* p, PlayerItems::List* list);
void sub_05500a0(PlayerItems::Control* c);
void sub_0550280(PlayerItems::Control* c, U64 value, U32 mode);
bool sub_05504a0(PlayerItems::Control* c, I32 index);
bool sub_05504d0(PlayerItems::Control* c, I32 index, bool flag);
bool sub_0550530(PlayerItems::Control* c, bool flag);
bool sub_0550550(PlayerItems::Control* c, I32 index, bool fast);
void sub_0552090(PlayerItems::Control* c, I32 index, I32 mode);
void sub_05522d0(PlayerItems::Control* c, I32 mode);
void sub_0552310(PlayerItems::Control* c, I32 mode);
I32 sub_0552350(PlayerItems::Control* c);
I32 sub_05523a0(PlayerItems::Control* c);
I32 sub_05523c0(PlayerItems::Control* c);
I32 sub_05523d0(PlayerItems::Control* c, Process* obj);
I32 sub_05524c0(PlayerItems::Control* c);
I32 sub_0552520(PlayerItems::Control* c);
bool sub_0552580(PlayerItems::Control* c);
bool sub_05525a0(PlayerItems::Control* c);
bool sub_05525c0(PlayerItems::Control* c);
bool sub_0552600(PlayerItems::Control* c);
bool sub_0552620(PlayerItems::Control* c);
bool sub_0552640(PlayerItems::Control* c);
bool sub_0552660(PlayerItems::Control* c);
bool sub_0552690(PlayerItems::Control* c);
bool sub_05526c0(PlayerItems::Control* c, U32 id);
bool sub_0552790(PlayerItems::Control* c, U32 id);
Process* sub_0552870(PlayerItems::Control* c, I32 index);
Process* sub_0552910(PlayerItems::Control* c);
Process* sub_0552940(PlayerItems::Control* c, U32 id);
Process* sub_0552ad0(PlayerItems::Control* c);
I32 sub_0552af0(PlayerItems::Control* c);
void sub_0552b00(PlayerItems::Control* c, I32 index);
I32 sub_0552b10(PlayerItems::Control* c);
void sub_0552b20(PlayerItems::Control* c, I32 index);
void sub_0552b30(PlayerItems::Control* c, I32 index);
bool sub_0552bc0(PlayerItems::Control* c, const I32* first, const I32* second, bool includeSecond);
U32 sub_0552ce0(PlayerItems::Control* c);
I32 sub_0552cf0(PlayerItems::Control* c, bool firstPair);
I32 sub_0552f10(PlayerItems::Control* c);
bool sub_0552f90(PlayerItems::Control* c, bool flag);
void sub_0552fe0(PlayerItems::Control* c, I32 index);
void sub_0553020(PlayerItems::Control* c);
void sub_0553040(PlayerItems::Control* c);
void sub_0553060(PlayerItems::Control* c);
I32 sub_0553140(PlayerItems::Control* c, bool flag);
I32 sub_05531e0(PlayerItems::Control* c, bool flag);
void sub_0553280(PlayerItems::Control* c);
void sub_05532e0(PlayerItems::Control* c, I32 index);
void sub_05532f0(PlayerItems::Control* c);
void sub_0553300(PlayerItems::Control* c);
bool sub_0553380(PlayerItems::Control* c);
Process* sub_0553390(PlayerItems::Control* c);
Process* sub_05533d0(PlayerItems::Control* c);
I32 sub_0553440(PlayerItems::Control* c, U32 id, bool replace);
Process* sub_0553740(PlayerItems::Control* c, const PlayerItems::Entry* e, I32 index, bool notify);
bool sub_0553b80(PlayerItems::Control* c);
void sub_0553bb0(PlayerItems::Control* c, bool flag);
void sub_0553d60(PlayerItems::Control* c);
bool sub_0553fc0(PlayerItems::Control* c);
bool sub_0553fd0(PlayerItems::Control* c, PlayerItems::Entry* data, I32 mode, bool replace, bool equip, const void* source, bool refresh, Unk_Vec4* position);
void sub_0555190(PlayerItems::Control* c, bool clear);
void sub_05552f0(PlayerItems::Control* c, Process* obj, bool clear);
void sub_05554a0(PlayerItems::Control* c);
void sub_0555530(PlayerItems::Control* c, I32 index);
void sub_0555540(PlayerItems::Control* c, Process* obj);
void sub_05556c0(PlayerItems::Control* c, PlayerItems::List* out);
bool sub_05558a0(PlayerItems::Control* c);
bool sub_05558c0(PlayerItems::Control* c);
bool sub_0555930(PlayerItems::Control* c);
bool sub_05559e0(PlayerItems::Control*);
void sub_05559f0(PlayerItems::Control* c);
void sub_0555a90(PlayerItems::Control* c);
void sub_0555b40(PlayerItems::Control* c);
void sub_0556080(PlayerItems::Control* c);
bool sub_05560d0(PlayerItems::Control* c);
bool sub_0556100(PlayerItems::Control* c, I32 mode);
bool sub_0556120(PlayerItems::Control* c, I32 mode);
I32 sub_0556150(PlayerItems::Control* c);
I32 sub_05561b0(PlayerItems::Control* c);
bool sub_05561c0(PlayerItems::Control* c);
bool sub_05561d0(PlayerItems::Control* c);
bool sub_0556220(PlayerItems::Control* c);
bool sub_0556250(PlayerItems::Control* c);
bool sub_0556370(PlayerItems::Control* c);
bool sub_05563b0(PlayerItems::Control* c);
bool sub_0556400(PlayerItems::Control* c);
bool sub_0556470(PlayerItems::Control* c);
bool sub_0556490(PlayerItems::Control* c);
bool sub_05564d0(PlayerItems::Control* c);
bool sub_0556520(PlayerItems::Control* c);
bool sub_0556570(PlayerItems::Control* c);
bool sub_0556590(PlayerItems::Control* c);
bool sub_05565b0(PlayerItems::Control* c);
bool sub_05565d0(PlayerItems::Control* c, Process* obj);
bool sub_0556710(PlayerItems::Control* c);
void sub_05567e0(PlayerItems::Control* c);
void sub_05567f0(PlayerItems::Control* c, Process* obj);
void sub_05569f0(PlayerItems::Control* c);
void sub_0556b30(PlayerItems::Control* c, float blend);
bool sub_0556c00(PlayerItems::Control* c);
bool sub_0556e60(PlayerItems::Control* c);
I32 sub_0556ea0(PlayerItems::Control* c);
bool sub_0556eb0(PlayerItems::Control* c, Process* obj);
bool sub_0556fb0(PlayerItems::Control* c, Process* obj);
bool sub_0557050(PlayerItems::Control* c, Process* obj);
void sub_0557090(PlayerItems::Control* c);
void sub_05570a0(PlayerItems::Control* c, float time);
void sub_0557180(PlayerItems::Control* c);
void sub_05575f0(PlayerItems::Control* c);
void sub_0557c90(PlayerItems::Control* c);
void sub_0557d40(PlayerItems::Control* c, bool hidden, bool alternate);
void sub_0558690(PlayerItems::Control* c, float blend);
void sub_0558950(PlayerItems::Control* c);
bool sub_0558b10(PlayerItems::Control* c);
bool sub_0558b60(PlayerItems::Control* c);
bool sub_0558d50(PlayerItems::Control* c);
bool sub_0558f30(PlayerItems::Control* c, U32 id, bool direct, bool flag);
bool sub_0559150(PlayerItems::Control* c);
bool sub_0559160(PlayerItems::Control* c, I32 index, bool flag);
bool sub_0559210(PlayerItems::Control* c, I32 index);
void sub_0559300(PlayerItems::Control* c, PlayerItems::Display* out);
void sub_0559630(PlayerItems::Control* c, PlayerItems::Display* out);
void sub_0559910(PlayerItems::Control* c, const PlayerItems::List* list);
Process* sub_0559b90(PlayerItems::Control* c, U32 id);
bool sub_0559bd0(PlayerItems::Control* c, I32 index, U32 id);
bool sub_0559d10(PlayerItems::Control* c, I32 index);
void sub_0559df0(PlayerItems::Control* c, U32 id, I32 index, signed char level);
void sub_0559eb0(PlayerItems::Control* c, U32 id, I32 limit);
void sub_055a080(PlayerItems::Control* c);
void sub_055a2e0(PlayerItems::Control* c);
Process* sub_055a750(PlayerItems::Control* c, U32 id);
Process* sub_055a7a0(PlayerItems::Control* c, PlayerItems::Entry* e);
void sub_055a860(PlayerItems::Control* c, U32 value);
void sub_055aca0(PlayerItems::Control* c, I32 index);
void sub_055ad90(PlayerItems::Control* c, I32 index, Process* obj);
void sub_055af40(PlayerItems::Control* c, PlayerItems::Entry* e);
void sub_055b170(PlayerItems::Control* c);
void sub_055b750(PlayerItems::Control* c, U32 id, I32 count, bool replace);
bool sub_055b910(PlayerItems::Control* c, PlayerItems::Entry* source, bool);
bool sub_055bb60(PlayerItems::Control* c);
Process* sub_055bc10(PlayerItems::Control* c);
void sub_055bd00(PlayerItems::Control* c, I32 index, bool reset);
void sub_055c080(PlayerItems::Control* c);
void sub_055cb60(PlayerItems::Control* c, Process* obj, I32 index, bool flag);
void sub_055cd40(PlayerItems::Control* c, Process* old, I32, Process* next, I32 dest, bool);
void sub_055d0f0(PlayerItems::Control* c, I32 index);
void sub_055d250(Unk_MoveAction*);
void sub_055d260(Unk_MoveAction* a);
void sub_055d270(Unk_MoveAction* a, Character* p);
void sub_055d430(Unk_MoveAction*, Character*);
void sub_055d440(Unk_MoveAction* a, intptr_t delta, uintptr_t lo, uintptr_t hi);
void sub_055d450(Unk_MoveAction*);
void sub_055d460(Unk_MoveAction* a);
void sub_055d470(Unk_MoveAction* a, Character* p);
void sub_055d510(Unk_MoveAction*, Character*);
void sub_055d520(Unk_MoveAction*);
void sub_055d530(Unk_MoveAction* a);
void sub_055d540(Unk_MoveAction* a, Character* p);
void sub_055d600(Unk_MoveAction* a, Character* p);
void sub_055d660(Unk_MoveAction*);
void sub_055d670(Unk_MoveAction* a);
void sub_055d680(Unk_MoveAction* a, Character* p);
void sub_055d920(Unk_MoveAction*, Character*);
void sub_055d930(Unk_MoveAction* a, Character* p);
void sub_055daf0(Unk_MoveAction*);
void sub_055db00(Unk_MoveAction* a);
void sub_055db10(Unk_MoveAction* a, Character* p);
void sub_055ddd0(Unk_MoveAction* a, Character* p);
void sub_055df50(Unk_MoveAction* a, Unk_ProcessHandle h, I32 index);
void sub_055e070(Unk_MoveAction*);
void sub_055e080(Unk_MoveAction* a);
void sub_055e090(Unk_MoveAction* a, Character* p);
void sub_055e150(Unk_MoveAction* a, Character* p);
void sub_055e2f0(Unk_MoveAction*);
void sub_055e300(Unk_MoveAction* a);
void sub_055e310(Unk_MoveAction* a, Character* p);
void sub_055e3d0(Unk_MoveAction* a, Character* p);
void sub_055e5e0(Unk_MoveAction*);
void sub_055e5f0(Unk_MoveAction* a);
void sub_055e600(Unk_MoveAction* a, Character* p);
void sub_055e6e0(Unk_MoveAction* a, Character* p);
void sub_055e710(Unk_MoveAction*);
void sub_055e720(Unk_MoveAction* a);
void sub_055e730(Unk_MoveAction* a, Character* p);
void sub_055e890(Unk_MoveAction* a, Character* p);
void sub_055e8d0(Unk_MoveAction*);
void sub_055e8e0(Unk_MoveAction* a);
void sub_055e8f0(Unk_MoveAction* a, Character* p);
void sub_055e9b0(Unk_MoveAction* a, Character* p);
void sub_055ea10(PlayerItems::Control* c, I32 index, Process* obj);
void sub_055ecf0(PlayerItems::Control* c, I32 index);
void sub_055f050(PlayerItems::Control* c, U32 id);
void sub_055f170(PlayerItems::Control* c, I32 mode);
void sub_055f370(Unk_MoveAction*);
void sub_055f380(Unk_MoveAction* a);
void sub_055f390(Unk_MoveAction* a, Character* p);
void sub_055f450(Unk_MoveAction* a, Character* p);
void sub_055f460(Unk_MoveAction* a, Character* p);
void sub_055f4f0(Unk_MoveAction* a, Character* p, const void* event);
void sub_055f530(Unk_MoveAction* a, Character* p);
bool sub_055f6e0(PlayerItems::Control* c);
void sub_055f970(Unk_MoveAction*);
void sub_055f980(Unk_MoveAction* a);
void sub_055f990(Unk_MoveAction* a, Character* p);
void sub_055fc50(Unk_MoveAction* a, Character* p);
void sub_055fd30(Unk_MoveAction* a, Character* p);
void sub_055fdf0(Unk_MoveAction* a, Character* p);
void sub_0560630(Unk_MoveAction* a, Character* p, const void* event);
void sub_05607a0(Unk_MoveAction* a, Unk_ProcessHandle h, I32 index, bool flag);
void sub_05608d0(Unk_MoveAction*);
void sub_05608e0(Unk_MoveAction* a);
void sub_05608f0(Unk_MoveAction* a, Character* p);
void sub_0560ca0(Unk_MoveAction* a, Character* p);
void sub_0560d50(Unk_MoveAction* a, Character* p);
void sub_0560f10(Unk_MoveAction* a, Character* p, const void* event);
void sub_05610c0(PlayerItems::Control* c, Unk_ProcessHandle h, float blend);
void sub_05611a0(Unk_MoveAction* a);
void sub_05611f0(Unk_MoveAction* a);
void sub_0561240(Unk_MoveAction* a, Character* p);
void sub_05614b0(Unk_MoveAction* a, intptr_t delta, uintptr_t lo, uintptr_t hi);
