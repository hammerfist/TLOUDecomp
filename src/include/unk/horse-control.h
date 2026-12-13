// Horse control used by player scripts (game/vehicle, TU 641 and TU 648).
// NOT an original header. Owner p7. [V] disassembly, [I] inferred role or type.
#pragma once
#include "unk/player-script-funcs.h"
#include "unk/ndlib-io.h"

extern int g_1647b98;                 // [V] non-advancing argument read at 0x662dff
extern U8 g_1601758[];               // [V] type bit number at +0x14
extern U8* const g_1512af0;
Character* GetPlayer(I32 index);
Process* sub_0666fd0(Process*);      // [I] horse cast, same test as 0x662d4f

// [V] Player mount state, TU 482. The vehicle functions are in TU 648.
bool sub_04a0870(Process*);
void* sub_04af130(Process*);
float sub_066a090(void*);             // [V] float at horse->+0x698->+0x130
void sub_0667950(void*, StringId32);

namespace Unk_HorseControl {
inline bool isHorse(Process* p) {
    U32 bit = *(const U32*)(g_1601758 + 0x14);
    auto* words = (const U64*)((const U8*)p->field_38 + 0x20);
    return (words[bit >> 6] & (U64(1) << (bit & 63))) != 0;
}
inline void* controller(Character* player) {
    return *(void**)((U8*)player + 0x1180);
}
template<typename R, typename... A> inline R slot(void* obj, int offset, A... args) {
    auto fn = *(R (**)(void*, A...))(*(U8**)obj + offset);
    return fn(obj, args...);
}
}

#include "unk/spline.h"
#include "unk/ndlib-util.h"
Character* sub_00431f0(ScriptArgIterator*,int,int,bool);
void sub_066a0e0(Process*,U32);
void sub_0663770(Unk_CatmullRom*,void*);
extern U32 g_1601330;
extern Unk_ScriptNativeRecord g_1601338[];
namespace Unk_HorseControl {
template<class T> inline T& at(void* p,int n) { return *(T*)((U8*)p+n); }
inline void* riding(Character* p) {
    return at<void*>(at<void*>(at<void*>(p,0x610),8),0x78);
}
inline void send(Process* p,U32 id,const Unk_BoxedValue& first,const Unk_BoxedValue& second={}) {
    Unk_BoxedValue out,blank={};
    sub_0a71ca0(&out,nullptr,0,id,p->m_pHandle,p->field_8c,&first,&second,&blank,&blank);
}
inline void mount(Character* p,Process* h) {
    Unk_BoxedValue value;
    sub_0becb20((BoxedValue*)&value,{h->m_pHandle,h->field_8c,0});
    send((Process*)p,0xdba74b43,value);
}
inline bool tagged(Unk_CatmullRom* spline) {
    I32 def=0;
    auto* info=at<void*>(spline,0x10);
    if (!info) return false;
    auto* e=sub_07a3700(0x71eea63a,at<I32>(info,0x18),at<Unk_ParamEntry*>(info,0x20));
    return e && *sub_07a3730(e,&def)==1;
}
}
