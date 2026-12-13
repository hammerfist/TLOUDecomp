// PlayerSnapshot, TU 502. Owner and type come from the factory at 0x4d6ab0.
#pragma once
#include "unk/process.h"
#include "unk/process-handle.h"
#include "unk/game-object.h"
#include "unk/feature.h"
#include "unk/game-player.h"

class PlayerSnapshot : public NdGameObjectSnapshot
{
public:
    PlayerSnapshot(Process* owner, StringId32 id);
    void vf_08(I64 delta, uintptr_t lo, uintptr_t hi) override;

    uint8_t pad_130[0x28];
    Unk_ProcessHandle handles[4];
    uint8_t m_198, m_199, m_19a, m_19b, m_19c, pad_19d[3];
    uint32_t playerIndex;
    float m_1a4, m_1a8;
    uint8_t m_1ac, m_1ad, m_1ae, pad_1af;
    uint32_t m_1b0;
    uint8_t pad_1b4[12];
    uint8_t m_1c0[0x40];
    Unk_ProcessHandle m_200;
    bool hasData;
    uint8_t pad_211[15];
    uint8_t m_220[0x20];
    uint8_t m_240, pad_241[15];
    Unk_FeatureBodyList* bodies;
    uint8_t m_258[0x1d8];
    uint32_t flags;
    uint8_t m_434;
    int8_t levels[32];
};
static_assert(offsetof(PlayerSnapshot, handles) == 0x158, "first handle");
static_assert(offsetof(PlayerSnapshot, levels) == 0x435, "level array");
static_assert(sizeof(PlayerSnapshot) == 0x460, "registered size");

extern Unk_TypeRecord g_15eaab0;
extern uint8_t g_15dee08[];
void* operator new(size_t);
void* operator new(size_t, void*);
void sub_0088ca0(void*);
void sub_008a8e0(void*, const void*);
uint32_t sub_003fc00(void*);
uint32_t sub_004d610();
struct Unk_ItemDropList;
bool sub_004d8e0(const Unk_ItemDropList*, Process*);
const void* LookupPointer(uint32_t);
const void* sub_0459fe0();
float sub_045b2e0(uint32_t, const int8_t*, float);
int32_t sub_045b3d0(uint32_t, const int8_t*);
bool sub_04a5810(Character*);
void sub_04d6f00(Character*, ProcessSnapshot*);
void* sub_04d6c80();
