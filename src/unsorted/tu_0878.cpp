// TU 878, 0x8745c0..0x874c40, 20 functions. No source path string.
// Between nav-character.cpp and animaction-controller.cpp. Vtable at 0x14e5228.
#include "unk/player-nav-actions.h"

// @func 0x008745c0 sym=_ZN14Unk_NavActionsC1Ej
Unk_NavActions::Unk_NavActions(U32 size) : count(size)
{
    entries = new Unk_AnimActionController*[size]();
}

// @func 0x00874600 sym=_ZN14Unk_NavActionsD1Ev
// @func 0x00874620 sym=_ZN14Unk_NavActionsD0Ev
Unk_NavActions::~Unk_NavActions()
{
    delete[] entries;
}

// @func 0x00874660
void sub_0874660(Unk_NavActions* p, Unk_NavCharacter* character, Unk_NavControl* control)
{
    for (U32 i = 0; i < p->count; ++i)
        if (p->entries[i])
            p->entries[i]->Init(character, control);
}

// @func 0x008746b0
void sub_08746b0(Unk_NavActions* p)
{
    for (U32 i = 0; i < p->count; ++i)
        if (p->entries[i])
            p->entries[i]->CtrlVf18();
}

// @func 0x00874700
void sub_0874700(Unk_NavActions* p)
{
    for (U32 i = 0; i < p->count; ++i)
        if (p->entries[i])
            p->entries[i]->CtrlVf20();
}

// @func 0x00874750
void sub_0874750(Unk_NavActions* p, const Unk_NavMask* skip)
{
    for (U32 i = 0; i < p->count; ++i)
        if (!skip->test(i) && p->entries[i])
            p->entries[i]->CtrlVf20();
}

// @func 0x008747b0
void sub_08747b0(Unk_NavActions* p)
{
    for (U32 i = 0; i < p->count; ++i)
        if (p->entries[i])
            p->entries[i]->CtrlVf28();
}

// @func 0x008748a0
void sub_08748a0(Unk_NavActions* p)
{
    for (U32 i = 0; i < p->count; ++i)
        if (p->entries[i])
            p->entries[i]->CtrlVf38();
}

// @func 0x008748f0
void sub_08748f0(Unk_NavActions* p)
{
    for (U32 i = 0; i < p->count; ++i)
        if (p->entries[i])
            p->entries[i]->UpdateStatus();
}

// @func 0x00874940
void sub_0874940(Unk_NavActions* p)
{
    for (U32 i = 0; i < p->count; ++i)
        if (p->entries[i])
            p->entries[i]->CtrlVf48();
}

// @func 0x00874990
void sub_0874990(Unk_NavActions* p)
{
    for (U32 i = 0; i < p->count; ++i)
        if (p->entries[i])
            p->entries[i]->CtrlVf58();
}

// @func 0x00874800
void Unk_NavActions::Relocate(I64 delta, uintptr_t lo, uintptr_t hi)
{
    for (U32 i = 0; i < count; ++i) {
        auto& entry = entries[i];
        if (entry) {
            entry->Relocate(delta, lo, hi);
            uintptr_t a = (uintptr_t)entry;
            if (a && a >= lo && a < hi)
                entry = (Unk_AnimActionController*)(a + delta);
        }
    }
    uintptr_t a = (uintptr_t)entries;
    if (a && a >= lo && a < hi)
        entries = (Unk_AnimActionController**)(a + delta);
}

// @func 0x008749e0
bool sub_08749e0(Unk_NavActions* p)
{
    bool any = false;
    for (U32 i = 0; i < p->count; ++i)
        if (p->entries[i])
            any |= p->entries[i]->CtrlVf60();
    return any;
}

// @func 0x00874a40
void sub_0874a40(Unk_NavActions* p, U32 i, Unk_AnimActionController* entry)
{
    if (i < p->count)
        p->entries[i] = entry;
}

// @func 0x00874a50
void* sub_0874a50(Unk_NavActionLookup* p, const Unk_NavIndex* key)
{
    return key ? p->vf_18(key->index) : nullptr;
}

// @func 0x00874a70
U32 sub_0874a70(Unk_NavActionLookup* p, const Unk_NavIndex* key)
{
    return key ? p->vf_20(key->index) : 0;
}

// @func 0x00874a90
void sub_0874a90(Unk_NavActions* p, Unk_NavMask* out)
{
    *out = {};
    for (U32 i = 0; i < p->count; ++i)
        if (p->entries[i] && p->entries[i]->CtrlVf60())
            out->set(i);
}

// @func 0x00874b10
bool sub_0874b10(Unk_NavActions* p, const Unk_NavMask* skip)
{
    // Even masked controllers are queried. The image retains per-index results.
    bool* results = (bool*)__builtin_alloca(p->count);
    bool any = false;
    for (U32 i = 0; i < p->count; ++i) {
        bool value = false;
        if (p->entries[i]) {
            value = p->entries[i]->CtrlVf60();
            if (!skip->test(i))
                any |= value;
        }
        results[i] = value;
    }
    return any;
}

// @func 0x00874be0
U32 sub_0874be0(Unk_NavActions* p)
{
    // Q14: the counter is declared before the result (register order).
    U32 i = 0;
    U32 flags = 0;
    for (; i < p->count; ++i)
        if (p->entries[i])
            flags |= p->entries[i]->CtrlVf80();
    return flags;
}
