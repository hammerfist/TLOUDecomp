#pragma once
#include "unk/player-edge.h"
#include "unk/player-wall-shimmy.h"
namespace ShimmySearch {
struct Definition {
    Unk_Vec4 offset, center, normal, extent, direction;
    float angle;
    U32 id, mode, mask, flags;
};
struct Search {
    Unk_Vec4 target, normal, center, threshold;
    const Definition* definition;
    bool blocked, midpoint;
};
static_assert(sizeof(Definition)==0x70 && sizeof(Search)==0x50,"shimmy layout");
}
bool sub_04cd150(const Unk_FeatureEdgeRef& start, const Unk_FeatureEdgeRef& target);
bool sub_04cd670(const Unk_FeatureEdgeRef& start, const Unk_FeatureEdgeRef& target);
bool sub_04cdab0(Character* p, Locator* loc, Unk_FeatureEdgeRef* current, int unused, const Unk_Vec4* stick, Unk_ShimmyEdgeResult* out, int mode);
bool sub_04cdbf0(Unk_ShimmyEdgeList* list, Character* p, Locator* loc, Unk_FeatureEdgeRef* current, int unused, const Unk_Vec4* stick, Unk_ShimmyEdgeResult* out, int mode, const Unk_FeatureSphere* bounds, void* cache);
void sub_04cefe0(ShimmySearch::Search* s, const Locator& pose, const Locator& base);
bool sub_04cf2d0(ShimmySearch::Search* s, Unk_ShimmyEdgeList* list, U32 count, const Unk_FeatureEdgeRef& current, const Locator& base, const Locator& pose, Unk_ShimmyEdgeResult* result, float scaleFactor);
float sub_04cf6a0(ShimmySearch::Search* s, const Unk_FeatureEdgeRef& edge, const Unk_FeatureEdgeRef& current, const Locator& pose, BoundFrame* frame, float scaleFactor);
bool sub_04cfc20(ShimmySearch::Search* s, const Unk_FeatureEdgeRef& current, const Unk_Vec4& start, const Unk_FeatureEdgeRef& edge, const Unk_Vec4& end, float scaleFactor);
