// TU 564, 0x57ece0..0x57f1e3, 40 functions. No source path string.
// Jump descriptor and selector immediately before player-climb-jumps.cpp (TU 565).
#include "unk/player-jump-base.h"
#include "unk/player-jump.h"
#include <string.h>

// @func 0x0057ece0
Unk_JumpChoice564* sub_057ece0(Unk_14bf908* jump, Unk_JumpController* c,
                                const Unk_Vec4* pos, bool flag)
{
    Selector564 visitor(c, jump, flag);
    sub_059e1c0(&visitor, NULL, c->m_pOwner, pos, NULL);
    return visitor.result;
}

// @func 0x0057ed40 sym=_ZN11Unk_14bf908C2EiPKc
Unk_14bf908::Unk_14bf908(int32_t kind, const char* name)
    : Unk_PlayerJump(kind, name), choice(NULL) {}

// @func 0x0057ed70 sym=_ZN11Unk_14bf908C2EiiPKc
Unk_14bf908::Unk_14bf908(int32_t kind, int32_t flags, const char* name)
    : Unk_PlayerJump(kind, name), choice(NULL)
{
    m_0c = flags;
}

// @func 0x0057eda0
void Unk_14bf908::vf_10(intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    uintptr_t p = (uintptr_t)choice;
    if (p < hi && p >= lo && p)
        choice = (Unk_JumpChoice564*)(p + delta);
}

// @func 0x0057edc0
void Unk_14bf908::vf_40(Unk_JumpController*) { choice = NULL; }

// @func 0x0057edd0
bool sub_057edd0(Unk_14bf908* jump, Unk_JumpController* c, const Unk_Vec4* pos,
                 bool flag, float stick)
{
    jump->choice = sub_057ece0(jump, c, pos, flag);
    if (!jump->choice)
        return false;
    if (jump->choice->vf_58()) {
        void* p = *(void**)((uint8_t*)c->m_pOwner + 0x1088);
        ((void (*)(void*))(*(void***)p)[0x270 / 8])(p);
    }
    jump->choice->vf_20(c, stick);
    return jump->choice != NULL;
}

// @func 0x0057ee80
bool Unk_14bf908::vf_60() { return !choice || choice->vf_40(); }
// @func 0x0057eea0
int32_t Unk_14bf908::vf_68() { return choice ? choice->vf_30() : 0; }
// @func 0x0057eec0
void Unk_14bf908::GetEdgeData(Unk_FeatureEdgeRef& edge, Locator& loc)
{
    if (choice)
        choice->vf_38(edge, loc);
}

// @func 0x0057eee0 sym=_ZN11Unk_14bf908D1Ev
// @func 0x0057eef0 sym=_ZN11Unk_14bf908D0Ev
Unk_14bf908::~Unk_14bf908() {}

// @func 0x0057ef00
void Unk_PlayerJump::vf_18(Unk_JumpController*) {}
// @func 0x0057ef10
void Unk_PlayerJump::vf_28(Unk_JumpController*) {}
// @func 0x0057ef20
Unk_Vec4 Unk_PlayerJump::vf_38() { return _mm_setzero_ps(); }
// @func 0x0057ef30
bool Unk_14bf908::vf_48() { return choice && choice->vf_58(); }
// @func 0x0057ef50
bool Unk_14bf908::vf_50() { return !choice || !choice->vf_58(); }
// @func 0x0057ef70
bool Unk_PlayerJump::vf_58() { return true; }
// @func 0x0057ef80
bool Unk_PlayerJump::vf_78() { return false; }
// @func 0x0057ef90
bool Unk_PlayerJump::vf_80() { return true; }
// @func 0x0057efa0
bool Unk_PlayerJump::vf_88() { return false; }
// @func 0x0057efb0
bool Unk_PlayerJump::vf_90(Unk_JumpController*, Unk_Vec4) { return false; }
// @func 0x0057efc0
Unk_Vec4 Unk_PlayerJump::vf_98() { return _mm_set_ss(1.0f); }
// @func 0x0057efd0
bool Unk_PlayerJump::vf_a0() { return true; }
// @func 0x0057efe0
bool Unk_PlayerJump::vf_a8(void*) { return false; }
// @func 0x0057eff0
uint32_t Unk_PlayerJump::vf_b8() { return 0; }
// @func 0x0057f000
bool Unk_PlayerJump::vf_c0(void** out) { *out = NULL; return false; }
// @func 0x0057f010
bool Unk_PlayerJump::vf_c8() { return false; }
// @func 0x0057f020
bool Unk_PlayerJump::vf_d0() { return false; }
// @func 0x0057f030
bool Unk_PlayerJump::vf_d8() { return false; }
// @func 0x0057f040
bool Unk_PlayerJump::vf_e0() { return false; }
// @func 0x0057f050
void Unk_PlayerJump::vf_e8(Process**, Locator*) {}
// @func 0x0057f060
bool Unk_PlayerJump::vf_f0() { return false; }
// @func 0x0057f070
float Unk_PlayerJump::vf_f8() { return 1.0f; }
// @func 0x0057f080
bool Unk_PlayerJump::vf_130() { return false; }
// @func 0x0057f090
void Unk_PlayerJump::vf_138(Unk_JumpController*, const Unk_Vec4&, Unk_Vec4*, void**, float) {  }
// @func 0x0057f0a0
void Unk_PlayerJump::vf_140(float) {  }
// @func 0x0057f0b0
Process* Unk_PlayerJump::vf_148() { return NULL; }
// @func 0x0057f0c0
bool Unk_PlayerJump::vf_150(Character*, void*) { return false; }

// @func 0x0057f0d0
void Selector564::visit(Character* player, const Unk_Vec4* pos, const Unk_Vec4*, const void* input)
{
    playerIndex = *(uint32_t*)((uint8_t*)player + 0x27d4);
    void* p = *(void**)((uint8_t*)player + 0x10c8);
    void* group = ((void* (*)(void*))(*(void***)p)[0x188 / 8])(p);
    void* entries;
    uint32_t count = sub_059d5c0(group, &entries);
    Unk_JumpProbe564 probe;
    memcpy(probe.input, input, sizeof(probe.input));
    probe.position = *pos;
    probe.origin = ((BoundFrame*)((uint8_t*)controller->m_pOwner + 0xd0))->GetLocatorWs().m_pos;
    probe.jump = jump;
    auto** choices = (Unk_JumpChoice564**)entries;
    for (int32_t i = (int32_t)(count - 1); i >= 0; --i) {
        bool eligible = accepts(choices[i]);
        // Both tests run, including for a rejected choice.
        bool valid = choices[i]->vf_10(controller, &probe);
        if (eligible && valid) {
            result = choices[i];
            break;
        }
    }
}

// @func 0x0057f1e0
bool Selector564::accepts(Unk_JumpChoice564*) { return true; }
