// gamelib TU 766. NOT an original header. Owner pending8. Layouts inferred from accesses.
#pragma once
#include "unk/facts.h"
#include "unk/gamelib-script.h"
#include "unk/startup.h"
inline void* operator new(size_t, void* p) noexcept { return p; }
struct Unk_00158b0Array;
bool sub_00158b0(Unk_00158b0Array*, const U32*);
bool sub_0becf20(const BoxedValue*, bool);
I32 sub_0becf70(const BoxedValue*, I32);
I64 sub_0becfd0(const BoxedValue*, I64);
float sub_0bed080(const BoxedValue*, float);
void* sub_0c81190(size_t, const Unk_AllocContext*);
void* sub_0c811e0(size_t, const Unk_AllocContext*);
