#pragma once
#include "unk/process.h"
#include "unk/game-cover.h"
#include "unk/anim-layer.h"
#include "unk/ndphys.h"
namespace PlayerProbe {
struct Entry { U32 id; U8 a,b; U16 pad; };
struct State {
    const void* table;
    U8 pad[0x78];
    Unk_ProcessHandle owner;
    U8 base[0xe0];
    Entry storage[8];
    Unk_CoverList<Entry> entries;
    U32 index,field_1c4,mode;
    I32 lastFrame;
};
static_assert(offsetof(State,index)==0x1c0,"probe state");
struct Filter {
    void* table;
    Unk_Vec4 point, normal, origin, axis, radius, threshold;
    bool checkPlane, checkAxis;
};
struct Label {
    const void* table;
    Unk_Vec4 pos;
    U32 color;
    float scale;
    bool flag;
    char text[256];
};
using Check = bool (*)(void*,void*,U32);
using Mode = U32 (*)(void*,U32);
}

namespace PlayerProbe {
struct Query {
    Unk_CoverList<Unk_9f99e0_Entry*> clips;
    float phase;
    U8 flag;
    Locator pose;
    const Locator* reference;
    Filter* filter;
    bool shortProbe;
    Character* actor;
};
static_assert(offsetof(Query,actor)==0x58, "animation query");
}
void sub_04ee370(PlayerProbe::State* s, Process* owner, U32 id);
void sub_04ee3d0(PlayerProbe::State* s, I64 delta, uintptr_t lo, uintptr_t hi);
bool sub_04ee410(void* ctx, void* unused, U32 id);
U32 sub_04ee440(void* ctx, U32 id);
float sub_04ee460(PlayerProbe::State* s);
void sub_04ee500(Unk_CoverList<U32>* out, const PlayerProbe::Query* query);
void sub_04efaa0(Unk_CastJob* job, Unk_CoverList<U32>* out);
void sub_04efd20(PlayerProbe::State* s, bool force);
void sub_04efdd0(PlayerProbe::State* s);
void sub_04efde0(PlayerProbe::State* s, U32 id, bool reset, U8 a, U8 b);
void sub_04f0030(PlayerProbe::State* s);
void sub_04f00e0(PlayerProbe::State* s);
bool sub_04f00f0(PlayerProbe::State* s);
bool sub_04f0100(const PlayerProbe::Filter* test, const Locator* loc);
bool sub_04f02e0(const PlayerProbe::Filter* test, const Locator* loc);
bool sub_04f0320(const PlayerProbe::Filter* test, const Locator* loc);
Unk_Vec4 sub_04f04b0(const PlayerProbe::Filter* test, const Unk_Vec4& origin, const Unk_Vec4& axis, const Unk_Vec4& point);
void sub_04f0590(PlayerProbe::Label* label, const Unk_Vec4& pos, const char* fmt, ...);
