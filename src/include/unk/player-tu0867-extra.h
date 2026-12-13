#pragma once
#include "unk/search-map.h"
void sub_0853710(Unk_SearchMapGrid* g, Unk_NavMesh* mesh, const Unk_Vec4& center, const Unk_Vec4& minimum, const Unk_Vec4& cellSize);
void sub_08562a0(Unk_SearchMapGrid* g, const Unk_NavMesh* mesh);
float sub_0856ce0(Unk_SearchMapGrid* g, const __m128* values, int x0, int x1, int z0, int z1, void* counter);
float GetAreaEnergyPeak(Unk_SearchMapGrid* g, const __m128* values, int x0, int x1, int z0, int z1, int* counter);
void SetAreaAverageEnergy(Unk_SearchMapGrid* g, __m128* values, int x0, int x1, int z0, int z1, float energy);
int32_t sub_0857a60(Unk_SearchMapGrid* g, const Unk_NavMesh* mesh, int32_t cell);
void sub_0858f60(Unk_SearchMapGrid* g, int32_t cell, int32_t* out, int32_t* count, int32_t capacity, int32_t range);
void sub_085a520(Unk_SearchMapGrid* g, Unk_SearchMapBitArray* out);
