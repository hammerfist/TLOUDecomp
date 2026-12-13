#pragma once
#include "unk/search-map.h"
#include "unk/bound-frame.h"
void sub_08612e0(Unk_SearchMapGrid* g, const Unk_SearchMapBitArray* mask, const __m128* src, __m128* dst, float lambdaFactor);
void sub_0862490(int32_t levels, uint32_t count, Unk_SearchMapGrid** grids, int32_t numPortals, Unk_SearchMapPortal* portals);
void sub_0863a60(Unk_SearchMapGrid* g, const Locator& parent, const Locator& eye, const Unk_Vec4* map, const uint64_t* bitmap, bool exclude, float angle, float radius, float exclusionRadius, const Unk_Vec4& exclusionPoint);
void sub_0864b80(Unk_SearchMapExposureParams* p, void* out, uint32_t count, Unk_SearchMapGrid** grids, Locator* locs, Unk_SearchMapAabb* boxes);
