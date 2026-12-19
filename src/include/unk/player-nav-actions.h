// Gameplay navigation controllers, TUs 878 and 879. Roles inferred from slot calls.
#pragma once
#include "unk/ai-controller.h"

struct Unk_NavMask {
    U64 words[2];
    bool test(U32 i) const { return (words[1 - (i >> 6)] >> (i & 63)) & 1; }
    void set(U32 i) { words[1 - (i >> 6)] |= U64(1) << (i & 63); }
};

struct Unk_NavActions {
    explicit Unk_NavActions(U32 count);
    virtual ~Unk_NavActions();
    virtual void Relocate(I64 delta, uintptr_t lo, uintptr_t hi);
    Unk_AnimActionController** entries;
    U32 count;
};
struct Unk_NavActionLookup {
    virtual ~Unk_NavActionLookup();
    virtual void vf_10();
    virtual void* vf_18(U32);
    virtual U32 vf_20(U32);
};
struct Unk_NavIndex { U32 fields[2], index; };
void sub_0874660(Unk_NavActions*, Unk_NavCharacter*, Unk_NavControl*);
void sub_08746b0(Unk_NavActions*);
void sub_0874700(Unk_NavActions*);
void sub_0874750(Unk_NavActions*, const Unk_NavMask*);
void sub_08747b0(Unk_NavActions*);
void sub_08748a0(Unk_NavActions*);
void sub_08748f0(Unk_NavActions*);
void sub_0874940(Unk_NavActions*);
void sub_0874990(Unk_NavActions*);
bool sub_08749e0(Unk_NavActions*);
void sub_0874a40(Unk_NavActions*, U32, Unk_AnimActionController*);
void* sub_0874a50(Unk_NavActionLookup*, const Unk_NavIndex*);
U32 sub_0874a70(Unk_NavActionLookup*, const Unk_NavIndex*);
void sub_0874a90(Unk_NavActions*, Unk_NavMask*);
bool sub_0874b10(Unk_NavActions*, const Unk_NavMask*);
U32 sub_0874be0(Unk_NavActions*);


// TU 879, another copy of TU 881's controller vtable. Use a distinct symbol
// for the constructor and destructor copies to avoid redefining the inlines.
struct Unk_NavController879 {
    void** table;
    Unk_NavCharacter* character;
    Unk_NavControl* control;
};
extern void* vt_014e52a8[];
struct Unk_NavNotifySettings { float field_00, field_04; U32 mode; };
U32 sub_0866ec0(U32);
const char* sub_0874c40(U32, bool);
const char* sub_0874c70(U32, bool);
const char* sub_0874ca0(U32, bool);
bool sub_0874cd0(Unk_NavCharAnimNotify*, NdGameObject*);
U32 sub_0874db0(Unk_NavCharAnimNotify*, NdGameObject*);
void sub_0874e30(Unk_NavCharAnimNotify*, const Unk_NavNotifySettings*);
bool sub_0874e60(Unk_NavCharAnimNotify*, NdGameObject*, Unk_NavCharAnimNotify*);
void sub_0874f40(Unk_NavController879*);
void sub_0874f60(Unk_NavController879*);
void sub_0874f70(Unk_NavController879*);
U32 sub_0874f80(const void*);
