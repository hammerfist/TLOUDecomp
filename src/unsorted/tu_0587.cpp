// TU 587. [I] Rank melee magnet candidates for the query at 0x5b1bf0.
// [V] The caller pre-clears output entries and walks them until the first null pointer.
#include <stdint.h>
#include "unk/process.h"
#include "unk/game-player.h"
#include "unk/msg.h"
#include "unk/script.h"

struct Unk_MagnetRule587
{
    uint8_t pad_00[8];
    const Unk_ScriptLambda* condition;
    uint8_t pad_10[12];
    int32_t base;
    float weightA, weightB;
    uint8_t pad_28[0x14];
    float limit;
    uint8_t pad_40[0x10];
};

struct Unk_MagnetList587
{
    int32_t count;
    Unk_MagnetRule587* rules;
};

struct Unk_MagnetChoice587
{
    Unk_MagnetRule587* rule;
    float score;
};

extern const uint32_t* g_15f8960[2];

// @func 0x005d2110
void sub_05d2110(void* list, const void* input, const void* first, const void* second, void* output)
{
    auto* table = (Unk_MagnetList587*)list;
    auto* choices = (Unk_MagnetChoice587*)output;
    auto* params = (const uint8_t*)input;
    g_15f8960[0] = (const uint32_t*)first;
    g_15f8960[1] = (const uint32_t*)second;
    Unk_ScriptValue args[6] = {};
    args[0].m_u32 = g_15f8960[1][0];
    args[1].m_u32 = g_15f8960[0][0];
    args[2].m_u32 = params[8];
    args[3].m_u32 = params[9];
    args[4].m_float = *(const float*)(params + 12);
    args[5].m_u32 = params[16];
    int n = 0;
    int count = table->count;
    auto* rules = table->rules;
    for (int i = 0; i < count; ++i) {
        auto& rule = rules[i];
        auto* choice = table->rules + i;
        if (*(const float*)(params + 12) > rule.limit || !rule.condition)
            continue;
        uint8_t saved = g_15f8988[0x20];
        g_15f8988[0x20] = g_15f8988[0x3b];
        sub_0bbbb80(g_15f8988[0x3b] ? 24 : 0);
        bool accept = EvalEx(rule.condition, 6, args).m_i32 != 0;
        sub_0bbbb70();
        g_15f8988[0x20] = saved;
        if (g_15f8988[0x3b])
            sub_0c84ff0(24, accept ? 4 : 1);
        if (accept) {
            float value = *(const float*)(params + 12);
            float score = rule.base + value * rule.weightA + value * rule.weightB;
            if (((const uint32_t*)second)[2] == 0x751cc155)
                score += 100.0f;
            choices[n].rule = choice;
            choices[n++].score = score;
        }
        if (g_15f8988[0x3b])
            sub_0c84ff0(24, 0);
    }
}
