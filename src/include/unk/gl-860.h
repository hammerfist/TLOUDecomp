// gamelib TU 860. NOT an original header. Owner pending8. Layouts inferred from accesses.
#pragma once
#include "unk/process.h"
struct Wave { I32 shape; float duration, period, gain, peak; };
struct Channel { const Wave* wave; float time; bool active; };
struct Settings { bool separate; const Wave* first; const Wave* second; };
struct Motors { float left, right; };
struct Slot {
    const Settings* settings;
    Motors value;
    Channel channel[2];
    float scale;
    bool active;
    U8 flag;
    U32 key;
    float elapsed, duration, delay;
};
struct Bank { Slot slots[16]; };
static_assert(sizeof(Bank) == 0x480, "rumble bank stride");
struct Observer { void* vptr; U8 links[24]; const char* name; U32 flags; };
struct Unk_ScriptObserver;
struct Unk_DcMap;
extern U8 g_14e44c0[], g_1520750;
extern U8* g_1524a70[];
float GetProcessDeltaTime();
void sub_0a4d110(I32, float, float);
void sub_0bba720(Unk_ScriptObserver*);
I32 sub_0bc48a0(const Unk_DcMap*, U32);
const void* LookupPointer(U32);
void* LookupPointerOrDefault(U32, void*);
void sub_0bedd70(const char*, ...);
float sub_0c6f700();
float sub_1085fb0(float, I32, I32);
void sub_084aff0(Bank*, Motors*, float);
void sub_084b1d0(Bank*, const Settings*, U8, U32, float, float);
void sub_084b3c0(I32, const void*);
void sub_084b4f0(Bank*);
float sub_084b610(Channel*, float);
