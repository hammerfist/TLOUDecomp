// TU 378, 6 functions, 0x003039f0 .. 0x0030426b (exclusive).
// No path string. Between TU 377 and control-clip.cpp in game/menu.
// [I] Scrolling text strip. No direct callers, so class name, flag meaning and
// the return type of the insertion routine are unresolved.
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "unk/process.h"
#include "unk/startup.h"
#include "unk/render.h"
#include "unk/ndlib-gui.h"

struct Unk_StripItem {
    float x, width;
    char text[512];
    uint32_t flags;
};
struct Unk_MenuStrip {
    float x, width, y, height, time;
    Unk_StripItem items[8];
};
static_assert(sizeof(Unk_StripItem)==0x20c, "item stride");
static_assert(offsetof(Unk_MenuStrip,items)==0x14, "item start");

// @func 0x003039f0
void sub_03039f0(const Unk_MenuStrip* strip, Unk_HudTextParams* p)
{
    p->m_00[0] = strip->x;
    p->m_00[1] = strip->y;
    p->m_94[0] = strip->width;
    p->m_94[1] = strip->height;
    p->m_20[0]=0.6f;
    p->m_20[1]=0.6f;
    p->m_08[2] = p->m_00[0];
    p->m_08[3] = p->m_00[0] + p->m_94[0];
    p->m_18 = p->m_00[1];
    p->m_1c = p->m_00[1] + p->m_94[1];
    p->m_28 = 0xffffff80;
    p->m_30 = 1;
    p->m_34 = 0x10;
}

// @func 0x00303a60
int32_t sub_0303a60(Unk_MenuStrip* strip, const char* text, uint32_t flags)
{
    float next = strip->width + 10.0f;
    Unk_StripItem* slot = nullptr;
    for (auto& item : strip->items) {
        if (item.text[0]) {
            float end = item.x + item.width + 10.0f;
            if (end > next) next = end;
        } else if (!slot) {
            slot = &item;
        }
    }
    if (slot) {
        // [V 0x303d02] The original calls strcpy. Input must fit the 512-byte slot.
        strcpy(slot->text, text);
        slot->x = next;
        slot->flags = flags;
        Unk_HudTextParams params;
        sub_03039f0(strip, &params);
        params.m_34 = 0x14;
        sub_0baecd0(&params, text);
        slot->width = params.m_94[0];
    }
    return 0;
}

// @func 0x00303e50
bool sub_0303e50(const Unk_MenuStrip* strip)
{
    for (const auto& item : strip->items)
        if (item.text[0] && item.x + item.width + 10.0f > strip->width)
            return false;
    return true;
}

// @func 0x00303fa0
bool sub_0303fa0(const Unk_MenuStrip* strip)
{
    float delta = (int32_t)g_156a480->field_130 / -300.0f + strip->time;
    return __builtin_fabsf(delta) < 0.1;
}

// @func 0x00303fe0
void sub_0303fe0(Unk_MenuStrip* strip, float alpha)
{
    strip->time = (int32_t)g_156a480->field_130 / 300.0f;
    for (auto& item : strip->items) {
        if (!item.text[0]) continue;
        item.x += GetProcessDeltaTime() * -40.0f;
        if (item.x + item.width < 0.0f) {
            item.text[0] = 0;
            continue;
        }
        Unk_HudTextParams params;
        sub_03039f0(strip, &params);
        params.m_00[0] = item.x + strip->x;
        params.m_00[1] = strip->y + 6.0f;
        params.m_28 = 0xc8c8c800u | (uint32_t)(int32_t)(alpha * ((item.flags & 1) ? 255.0f : 128.0f));
        sub_0baecd0(&params, item.text);
    }
}

// @func 0x003041f0
void sub_03041f0(Unk_MenuStrip* strip)
{
    for (auto& item : strip->items)
        if (item.text[0]) item.text[0] = 0;
}
