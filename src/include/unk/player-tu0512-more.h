#pragma once
#include "unk/process.h"
#include "unk/game-cover.h"
namespace PlayerCover {
struct Query {
    Unk_CoverRef records[128];
    I32 count;
    alignas(16) Unk_Vec4 origin, direction, forward, field_1840;
    float target, limit;
    alignas(16) Unk_CoverEdge previous;
    I32 mode;
    bool skipCost, field_18c5, checkDirection;
};
static_assert(offsetof(Query,mode)==0x18c0,"cover query");
struct Rater {
    void* table;
    Unk_CoverRef winner;
    bool flag;
};
}
void sub_04ea040(PlayerCover::Rater* self);
bool sub_04ea070(PlayerCover::Rater* self, const Unk_Vec4& a, const Unk_Vec4& b);
bool sub_04ea0a0(PlayerCover::Rater* self, I32 index, const Unk_Vec4& pos, const Unk_Vec4& dir);
bool sub_04ea300(PlayerCover::Rater* self, I32 index, const Unk_Vec4& pos, const Unk_Vec4& dir, bool check);
float sub_04ea520(PlayerCover::Rater* self, I32 index, const Unk_CoverRef* ref, const PlayerCover::Query* q, const Unk_Vec4& facing, BoundFrame* frame, U16 flags, float scale, float range);
float sub_04ea7d0(PlayerCover::Rater* self, I32 index, const Unk_CoverRef* ref, const PlayerCover::Query* q, const Unk_Vec4& facing, const Unk_Vec4& pos, float scale);
float sub_04eb4c0(PlayerCover::Rater* self, I32 index, const Unk_CoverRef* ref, const PlayerCover::Query* q, const Unk_Vec4& facing, float scale);
float sub_04ec9b0(PlayerCover::Rater* self, I32 index, const Unk_CoverRef* ref, const PlayerCover::Query* q, float scale);
void sub_04edc40(PlayerCover::Rater* self, const Unk_CoverRef* ref, const char* text, float size);
bool sub_04edce0(PlayerCover::Rater* self, I32 index, const Unk_CoverRef* ref, const PlayerCover::Query* q, const Unk_Vec4& point, float scale);
void sub_04edf10(PlayerCover::Rater* self, const Unk_CoverRef* ref, const Unk_Vec4& a, const Unk_Vec4& b, float size);
bool sub_04edfb0(PlayerCover::Rater* self);
float sub_04edfc0(PlayerCover::Rater* self, I32 index, const PlayerCover::Query* q, const Unk_Vec4& facing, BoundFrame* frame, U16 flags, float scale, float range);
bool sub_04ee1f0(const Unk_CoverRef* ref);
