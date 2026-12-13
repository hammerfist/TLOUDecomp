#pragma once
#include "unk/process.h"
#include "unk/simd-vec.h"

Clock* sub_0a74fc0();

struct Unk_HcomPoints
{
    U32 count;
    U32 capacity;
    Unk_Vec4* data;
};
struct Unk_HcomPose
{
    Unk_HcomPoints points;
    Unk_Vec4 center;
};
