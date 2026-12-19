// t1ps4/src/game/player/jumps, ladder jump descriptions and probe interfaces (TUs 569, 571).
// NOT an original header. Owner player2. [V] verified access, [N] text, [I] inferred role.
#pragma once
#include "unk/player-climb-jumps.h"
#include "unk/process-handle.h"

// [V] Dismount object as constructed at 0x596440. A secondary Unk_PlayerJump
// resides at +8 and a third interface for the edge probes resides at +0x28.
// The vtable groups have different widths. The views below describe memory
// rather than asserting an exact C++ inheritance graph.
// First 0x30 bytes, set by a base constructor: the label, flag, kind and tag before the tables
// [V 0x596462..0x5964a8].
struct Unk_14c21e0Base
{
    const uintptr_t* m_vt;
    const uintptr_t* m_jump;
    int32_t          m_kind;
    int32_t          m_14;
    const char*      m_name;      // [N] ladder jump label
    bool             m_20;
    const uintptr_t* m_iface;

    Unk_14c21e0Base(const uintptr_t* table, int32_t kind, int32_t tag, const char* label)
    {
        m_name = label;
        m_20 = true;
        m_kind = kind;
        m_14 = tag;
        m_vt = table + 2;
        m_jump = table + 0xf8 / 8;
        m_iface = table + 0x260 / 8;
    }
};
struct Unk_14c21e0 : Unk_14c21e0Base
{
    uint8_t          m_probes[0x10];
    uint8_t          m_job[0xd0];
    int32_t          m_110;
    uint8_t          pad_114[12];
    BoundFrame       m_frame;
    Unk_Vec4         m_pos;
    Unk_Vec4         m_rot;
    Unk_FeatureEdgeRef m_edge;
    Unk_Vec4         m_1c0;
    Unk_FeatureEdgeRef m_1d0;
    Unk_Vec4         m_1f0;
    Unk_ProcessHandle m_process;
    bool             m_210;
    Unk_14c21e0(const char* label, int32_t tag);
};
static_assert(offsetof(Unk_14c21e0, m_job) == 0x40, "cast job");
static_assert(offsetof(Unk_14c21e0, m_frame) == 0x120, "target frame");
static_assert(offsetof(Unk_14c21e0, m_1d0) == 0x1d0, "second edge");
static_assert(offsetof(Unk_14c21e0, m_process) == 0x200, "process handle");
static_assert(sizeof(Unk_14c21e0) == 0x220, "dismount allocation");

// [V 0x591970] accessors return the enclosing primary interface.
Unk_14c21e0* sub_05963e0();
Unk_14c21e0* sub_05963f0();
Unk_14c21e0* sub_0596400();
Unk_14c21e0* sub_0596410();
Unk_14c21e0* sub_0596420();
Unk_14c21e0* sub_0596430();

extern Unk_14c21e0 *g_15f78b8, *g_15f78c0, *g_15f78c8, *g_15f78d0, *g_15f78d8, *g_15f78e0;
extern Unk_PlayerJump *g_15f78e8, *g_15f78f0;
extern const uintptr_t vt_14c1f50[], vt_14c21e0[], vt_14c2550[], vt_14c27e0[], vt_14c2a70[];
extern const uintptr_t vt_14c2d00[], vt_14c2fa8[], vt_14c3250[], vt_14c33b8[];

// [I] player queries in player.cpp. 0x596980 reads the handle and PID of the result.
Process* sub_04af070(Character* player);
void* sub_04b17a0(const void* pack, bool a, bool b);
void* sub_04b1890(uint32_t id, bool a, bool b);

class NdGameObject;
struct Unk_PlayerAnimRequest;
void sub_04f9e10(Unk_PlayerAnimRequest*);
void sub_04f9e90(Unk_PlayerAnimRequest*, NdGameObject*, const BoundFrame*);
void sub_04f9f10(Unk_PlayerAnimRequest*, NdGameObject*, const BoundFrame*);

// Common-action base calls by symbol [V 0x5984f0, 0x598a00, 0x598520].
// Unk_CommonAction's class declaration is not present in this base revision.
void sub_049a220(void*, void*) __asm__("_ZN16Unk_CommonAction5vf_10EPv");
void sub_049a390(void*, void*) __asm__("_ZN16Unk_CommonAction5vf_18EPv");
void sub_049a3e0(void*, void*) __asm__("_ZN16Unk_CommonAction5vf_28EPv");

struct Unk_CastJob;
void sub_05614f0(Unk_CastJob* job, int* index, const Unk_Vec4* pos, const Unk_Vec4* normal,
                 Process* ignore, float distance, float a, float b);
bool sub_0561960(Unk_CastJob* job, int index, bool* flag);


// [I] Edge flag test in TU 461 and carry-object cast in TU 356.
bool sub_044c7a0(const Unk_FeatureEdgeRef* edge);
class CarryObject;
CarryObject* sub_02c1ad0(Process*);

// TU 899's definition uses its own record overlay. Pass the original
// address through that ABI until the nav.h declaration and definition agree.
struct Unk_0899d50_Rec;
Unk_Vec4 sub_0899d50(const Unk_0899d50_Rec* p);


// [V 0x59715f, 0x59b8d1] Preserve the byte value 2 in r9 at the double-blend
// constructor. Its shared reconstructed declaration uses a bool there.
void sub_06fa7e0(void*, uint32_t, uint32_t, const Locator&, const BoundFrame&,
                 float, float, float, float, float, uint32_t, uint32_t)
    __asm__("_ZN17Unk_DoubleApBlendC2EjjRK7LocatorRK10BoundFramefffffbb");
void sub_0497ae0(void*, uint32_t id, float phase) __asm__("_ZN11Unk_14b8d10C2Ejf");
extern const uintptr_t vt_14c2470[], vt_14c24e0[], vt_14c3528[];
