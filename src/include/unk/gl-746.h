// gamelib TU 746. NOT an original header. Owner pending8. Layouts inferred from accesses.
#pragma once
#include "unk/camera.h"
struct Unk_EntityDbTable;
struct Unk_EntityDbValue;
Unk_EntityDbValue* sub_079ea80(const Unk_EntityDbTable*, U32);
float sub_079ebe0(const Unk_EntityDbValue*, const float*);
float sub_0c6ecd0(float(*)(void*, float), void*, U32, float, float);
float sub_1085fb0(float, I32, I32);
extern bool g_163a3e8;
extern U32 g_163a3ec;
typedef __m128 CurvePoint __attribute__((aligned(1)));
struct DoubleCubic {
    CurvePoint p[7];
    float length[2];
    U8 pad[8];
};
static_assert(sizeof(DoubleCubic) == 128, "curve storage stride");
float sub_07538c0(void*, float);
void sub_0753f30(Unk_Camera8440*, DoubleCubic*);
void sub_07541d0(Unk_Camera8440*, DoubleCubic*);
