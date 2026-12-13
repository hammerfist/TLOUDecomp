// TU 879, 0x874c40..0x874f83, 13 functions. No source path string.
// Between nav-character.cpp and animaction-controller.cpp, notify records [V].
#include "unk/player-nav-actions.h"

// @func 0x00874c40
const char* sub_0874c40(U32 value, bool nullable)
{
    static const char* const names[] = {"walk", "run", "sprint"};
    return value < 3 ? names[value] : nullable ? NULL : "<invalid>";
}

// @func 0x00874c70
const char* sub_0874c70(U32 value, bool nullable)
{
    if (value == 0) return "stop";
    if (value == 1) return "continue";
    return nullable ? NULL : "<invalid>";
}

// @func 0x00874ca0
const char* sub_0874ca0(U32 value, bool nullable)
{
    if (value == 0) return "GunHolstered";
    if (value == 1) return "GunOut";
    return nullable ? NULL : "<invalid>";
}

namespace {
inline const Unk_AnimStateLayer* layer879(NdGameObject* obj)
{
    void* control = obj ? sub_07dcc00(obj) : NULL;
    return control ? (const Unk_AnimStateLayer*)sub_09fade0(control) : NULL;
}
inline U32 resolve879(Unk_NavCharAnimNotify* p, NdGameObject* obj)
{
    if (p->field_14 == 0xffffffff) {
        auto* layer = layer879(obj);
        auto* instance = layer ? sub_09cde70(layer, p->m_instanceId) : NULL;
        if (instance)
            p->field_14 = instance->m_164;
    }
    return p->field_14;
}
}

// @func 0x00874cd0
bool sub_0874cd0(Unk_NavCharAnimNotify* p, NdGameObject* obj)
{
    if (p->m_instanceId == g_1156a40 && p->field_14 == 0xffffffff)
        return false;
    auto* layer = layer879(obj);
    auto* current = layer ? sub_09fbd30(layer) : NULL;
    U32 key = resolve879(p, obj);
    if (!current)
        return false;
    bool same = current->m_164 == key;
    return same | (current->sub_09e2b40() == p->field_0c);
}

// @func 0x00874db0
U32 sub_0874db0(Unk_NavCharAnimNotify* p, NdGameObject* obj)
{
    return resolve879(p, obj);
}

// @func 0x00874e10
void sub_0874e10(Unk_NavCharAnimNotify* p, U32 id)
{
    if (p->m_instanceId != id) {
        p->m_instanceId = id;
        p->field_14 = 0xffffffff;
    }
}

// @func 0x00874e20
void sub_0874e20(Unk_NavCharAnimNotify* p, U32 key)
{
    p->m_instanceId = g_1156a40;
    p->field_14 = key;
}

// @func 0x00874e30
void sub_0874e30(Unk_NavCharAnimNotify* p, const Unk_NavNotifySettings* settings)
{
    if (settings) {
        p->field_08 = settings->field_00;
        p->field_04 = settings->field_04;
        p->m_mode = sub_0866ec0(settings->mode);
    }
}

// @func 0x00874e60
bool sub_0874e60(Unk_NavCharAnimNotify* p, NdGameObject* obj, Unk_NavCharAnimNotify* other)
{
    if (!sub_0874cd0(p, obj))
        return false;
    if (p->m_instanceId == other->m_instanceId || p->field_0c == other->field_0c)
        return true;
    U32 key = resolve879(p, obj);
    return key == resolve879(other, obj);
}

// @func 0x00874f40
void sub_0874f40(Unk_NavController879* p)
{
    p->character = NULL;
    p->control = NULL;
    p->table = vt_014e52a8 + 2;
}

// @func 0x00874f60
void sub_0874f60(Unk_NavController879*) {} // Complete destructor is a single ret.

// @func 0x00874f70
void sub_0874f70(Unk_NavController879* p) { delete p; }

// @func 0x00874f80
U32 sub_0874f80(const void*) { return 0; } // Default slot at 0x14e5450.
