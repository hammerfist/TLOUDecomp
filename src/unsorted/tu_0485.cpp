// TU 485 (0x4ba080..0x4ba428, 14 functions). No path string.
// Player controller with a second vox vtable. Compare npc-speech-controller.cpp
// for the same layer and the final three voice slots. Roles inferred.
#include "unk/player-speech.h"
#include "unk/game-object.h"
#include "unk/anim-layer.h"
#include "unk/corelib-memory.h"

// @func 0x004ba080
Unk_14ba508* sub_04ba080()
{
    auto* p = new Unk_14ba508;
    sub_0026640(&p->vox);
    *(void***)p = vt_014ba508 + 2;
    p->vox.vtable = vt_014ba508 + 14;
    return p;
}

// @func 0x004ba0d0
void sub_04ba0d0(Unk_14ba508* p)
{
    sub_0026b40(&p->vox);
    p->move.~MoveActionController();
}

// @func 0x004ba110
void sub_04ba110(Unk_14ba508* p)
{
    sub_04ba0d0(p);
    sub_0c81050(p);
}

// @func 0x004ba150
void sub_04ba150(Unk_14ba508* p, intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    p->move.MoveActionController::vf_18(delta, lo, hi);
    ((void (*)(void*, intptr_t, uintptr_t, uintptr_t))p->vox.vtable[6])(&p->vox, delta, lo, hi);
}

// @func 0x004ba1a0
void sub_04ba1a0(Unk_14ba508*) {}
// @func 0x004ba1b0
void sub_04ba1b0(Unk_14ba508*) {}

// @func 0x004ba1c0
bool sub_04ba1c0(Unk_14ba508* p, uint32_t anim)
{
    ((void (*)(void*))p->vox.vtable[0x88 / 8])(&p->vox);
    ((void (*)(void*))p->vox.vtable[0x80 / 8])(&p->vox);
    void* control = sub_07dcc00(p->move.m_pOwner);
    *(uint32_t*)((uint8_t*)sub_09fa7b0(control) + 0xbc) = anim;
    AnimLayer* layer = sub_09f9540(control, 0x5a3d445e, 1, 9);
    if (!layer)
        return false;
    Unk_AnimFadeParams params;
    params.m_a0 = params.m_a4 = params.m_a8 = 0.0f;
    params.m_c8 = 1;
    params.m_hasApRef = 0;
    params.m_c9_9 = 0;
    sub_09cd0d0((Unk_AnimStateLayer*)layer, 0x642107b5, &params);
    sub_09f5120(layer, 4, 1.0f, 0.2f);
    return true;
}

// @func 0x004ba2f0
void sub_04ba2f0(Unk_14ba508* p)
{
    auto* layer = sub_09fa100(sub_07dcc00(p->move.m_pOwner), 0x5a3d445e);
    if (layer)
        sub_09f5120((AnimLayer*)layer, 1, 0.0f, 0.0f);
}

// @func 0x004ba330
const char* sub_04ba330(Unk_14ba508*) { return "player"; }

static inline Unk_14ba508* owner485(Unk_14ba508::Vox* v)
{
    return (Unk_14ba508*)((uint8_t*)v - offsetof(Unk_14ba508, vox));
}

// Secondary vtable thunks at +0, +8, +0x160, +0x168 and +0x170.
// @func 0x004ba340
void sub_04ba340(Unk_14ba508::Vox* v) { sub_04ba0d0(owner485(v)); }
// @func 0x004ba380
void sub_04ba380(Unk_14ba508::Vox* v) { sub_04ba110(owner485(v)); }
// @func 0x004ba3d0
bool sub_04ba3d0(Unk_14ba508::Vox* v, uint32_t anim) { return sub_04ba1c0(owner485(v), anim); }
// @func 0x004ba3e0
void sub_04ba3e0(Unk_14ba508::Vox* v) { sub_04ba2f0(owner485(v)); }
// @func 0x004ba420
const char* sub_04ba420(Unk_14ba508::Vox*) { return "player"; }
