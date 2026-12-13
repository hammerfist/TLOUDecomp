#pragma once
#include "unk/nav.h"
#include "unk/bound-frame.h"

struct PathPortal { Unk_Vec4 a, b; };
struct NavSearchWork;
struct Unk_PointCurve;
struct Unk_Bitmap2d128;
Unk_Vec4 sub_0bfc010(const Unk_Bitmap2d128*,const Unk_Vec4&,const Unk_Vec4&,const Unk_Vec4&,const Unk_Vec4&);
float sub_0866010(const Unk_PointCurve*,const Locator&,const Unk_Vec4&,const Unk_Vec4&);
float sub_0866be0(const Unk_Vec4&,const Unk_Vec4&,const Unk_Vec4&,const Unk_PointCurve*);
bool sub_08990f0(const Unk_NavMeshHandle*);
bool sub_08aa700(int32_t,uint32_t);
void sub_0889030(const Unk_PathFindParams* p, NavSearchWork* w, unsigned target, const Unk_Vec4& goal, Unk_PathFindResults* r);
bool sub_0887e30(PathPortal* out, const Unk_NavPoly* poly, uint32_t adjacent, const Unk_Vec4& radius);
void sub_0887f80(Unk_Vec4* out, const Unk_Vec4& a, const Unk_Vec4& b, const PathPortal& portal);
void sub_0888120(Unk_PathFindResults* result, const Unk_Vec4& start, const Unk_Vec4& end, const PathPortal* edges, unsigned count, unsigned limit);
float sub_0888770(const Unk_PathFindParams* params, const Unk_Vec4& startDistance, const Unk_Vec4& a, const Unk_Vec4& b);
float sub_088a610(const void* ctx, const Unk_Vec4& a, const Unk_Vec4& b);
void sub_088a8a0(const Unk_StaticPathFindParams* p, Unk_PathFindResults* r);
Unk_NavPoly* sub_088ab60(const Unk_PathFindParams* p, Unk_NavId polyId, Unk_NavId meshId, Unk_Vec4* goal);
bool sub_088ad60(const Unk_PathFindParams* p, NavSearchWork* w, Unk_NavPoly* start, Unk_NavPoly* goal, const Unk_Vec4& from, const Unk_Vec4* to, const uint64_t* goals);
void sub_088c0a0(Unk_PathFindResults* r, const Unk_PathFindParams* p, const Unk_Vec4& goal);
void FindMultiplePaths(const Unk_MultiPathFindParams* p, Unk_MultiPathFindResults* out);
void sub_088ce50(const Unk_ReachablePolysParams* p, Unk_ReachablePolysResults* out);
bool sub_088dde0(const Unk_PathWaypoints* path, const Unk_Vec4& ref);
Unk_Vec4 sub_088e070(const Unk_PathFindParams* params, const Unk_PathWaypoints* path);
Unk_Vec4 sub_088e0a0(const float* refs, unsigned count, const Unk_PathWaypoints* path);
float sub_088e4a0(const void* ctx, const Unk_Vec4& a, const Unk_Vec4& b);
