// t1ps4/src/game/player/jumps, shared climb and probe interfaces (TUs 568, 571, 574).
// NOT an original header. Owner player1. [V] offset, [N] text, [I] inferred role.
#pragma once

#include "unk/player-jumps.h"

// [V] 0x58aa30 allocation stride and 0x58e260 member copies.
// [N] 0x58e2d4 refers to the score as GetRating().
struct Unk_JumpProbeEntry {
    Unk_FeatureEdgeRef m_edge;
    Unk_Vec4           m_20;
    BoundFrame         m_frame;
    float              m_score;
    uint8_t            m_94;

    Unk_JumpProbeEntry() : m_edge(NULL, NULL) {}
};
static_assert(sizeof(Unk_JumpProbeEntry) == 0xa0, "jump probe entry stride");
static_assert(offsetof(Unk_JumpProbeEntry, m_score) == 0x90, "rating offset");

// Probes points at the candidate array header, iface at a secondary vptr.
// Output buffers and the previous-best flag are individually optional.
void sub_058aa30(void* probes, void* iface, uint32_t capacity);
void sub_058aaf0(void* probes, void* iface, float angle);
bool sub_058b910(void* probes, void* iface, void* best, void* previous, bool* hasPrevious, float angle);
void sub_058e260(void* probes, const void* entry);

struct Unk_9f99e0_Entry;
Unk_9f99e0_Entry* sub_0588d90(Character* pChar, uint32_t animId);

// [I] Pointers returned by the standalone accessors point to the primary
// interface. The factory returns the secondary Unk_PlayerJump at +0x08.
void* sub_0588ff0();
void* sub_0589000();
void* sub_0589010();
void* sub_0589020();
void* sub_0589030();

uint32_t sub_08e41f0();  // frame stamp, havok-base.cpp
void sub_05a7d50(void* p);  // shared embedded probe controller, TU 574
void sub_05a7dc0(void* p, float f);
void sub_05a8940(void* p, float f);

// [V] vtable group starts, including the two words preceding each address point.
extern const uintptr_t vt_14c0580[], vt_14c07e0[], vt_14c0b58[], vt_14c0db8[];
extern const uintptr_t vt_14c10f8[], vt_14c13c8[], vt_14c1588[], vt_14c1700[], vt_14c43b0[];

// Shared action components [V 0x589040]. The blend flags in R8D/R9D are
// 2 and 1, so preserve the low bytes instead of converting 2 to true.
// The existing reconstruction of the constructor types both as bool.
void sub_06fa6c0(void*, uint32_t, uint32_t, const BoundFrame&, float, float, float, float,
                 uint32_t, uint32_t) __asm__("_ZN17Unk_DoubleApBlendC2EjjRK10BoundFrameffffbb");
void sub_0497a30(void*, uint32_t) __asm__("_ZN11Unk_14b8ce8C2Ej");
void sub_0497bf0(void*, uint32_t, const BoundFrame*, float, float, float, bool, bool)
    __asm__("_ZN11Unk_14b8da8C2EjPK10BoundFramefffbb");
void sub_049a280(void*) __asm__("_ZN16Unk_CommonAction16ValidatePointersEv");
class Unk_PlayerMoveMode;
void sub_04724c0(Unk_PlayerMoveMode*, uint32_t);
void sub_0472bc0(Unk_PlayerMoveMode*, bool);
bool sub_0473030(Unk_PlayerMoveMode*);
void sub_048a970(void* action, Character* player);
extern const uintptr_t vt_14b5b38[], vt_14b9008[], vt_14b9260[], vt_14b87a0[];
extern const uintptr_t vt_14c0510[], vt_14c0a40[], vt_14c0ab0[];

Unk_MoveAction* sub_0588f90(const BoundFrame* frame, uint32_t animId, Character* owner, bool flag, float blend);

void sub_0563040(Unk_CastJob* job, int* index, const Unk_Vec4* pos, const Unk_Vec4* normal, float scale);
int sub_05631c0(Unk_CastJob* job, int index);
extern const uintptr_t vt_14b93d0[], vt_14c1018[], vt_14c1088[], vt_14c1358[];

extern const uintptr_t vt_14c0b20[];
void sub_048aab0(void* action);
struct Unk_AnimDataSub28;
void sub_09f7e00(Unk_AnimDataSub28* cache, uint32_t index, const Unk_Vec4& rot);

void sub_05a7dd0(void* p, float f);
void sub_05a8920(void* p, uint32_t count);
bool sub_05a8950(void* p, Character* player, void* best, void* previous, bool* hasPrevious, float scale);
void sub_05a8990(void* p, const void* entry);
bool sub_04ae3b0(Character* player, const Unk_FeatureEdgeRef* edge);
extern uint8_t g_1520231;
extern const uintptr_t vt_14b9048[];
