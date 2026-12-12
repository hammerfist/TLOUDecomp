// Page controls and layout in t1ps4/src/game/menu/ (TUs 374, 380, 388).
// NOT an original header. Owner: menu4. [V] observed, [I] inferred.
#pragma once
#include "unk/menu-control.h"
#include "unk/menu-host.h"

// [V] vt_14a7e40, 22 slots, address point +0x10. Base tail padding reused.
// [I] Array and field roles based on AddControl and the navigation loops.
class Unk_14a7e40 : public Control
{
public:
    Unk_14a7e40(uint32_t, Unk_MenuDataSource*, int);
    ~Unk_14a7e40() override;
    void vf_30(void*) override;
    void Draw(Unk_WindowContext*, const Unk_MenuDrawCtx*) override;
    int vf_60() override;
    int vf_68() override;
    bool vf_70() override;
    virtual void vf_98(bool, bool);
    virtual void vf_a0(uint32_t);
    virtual void vf_a8();

    int m_ac;
    Control** m_b0;
    float m_b8[4], m_c8[4]; // [V] bounds set by 0x2f7390
    int m_d8, m_dc, m_e0;
    float m_e4;
    bool m_e8, m_e9;
    uint8_t pad_ea[2];
    float m_ec;
    int m_f0;
    uint8_t pad_f4[4];
    void* m_f8;
    float m_100;
};
static_assert(__builtin_offsetof(Unk_14a7e40, m_ac) == 0xac, "first derived field");
static_assert(__builtin_offsetof(Unk_14a7e40, m_100) == 0x100, "page scalar");

void AddControl(Unk_14a7e40*, Control*);
void sub_02f63e0(Unk_14a7e40*);
void sub_02f64d0(Unk_14a7e40*, Control*);
void sub_02f65e0(Unk_14a7e40*, int, int);
extern float g_151b7bc; // [V] spacing at 0x2f7079

extern float g_151b7b0, g_151b7b4, g_151b7b8; // [V] per-control fades, 0x2f9ba0
extern uint8_t g_158d344; // [V] bounds overlay, 0x2fa0c2

struct Unk_02f9ba0; // [V] derived draw context at TU 374
void sub_02fb5a0(Unk_WindowContext* win, const Unk_02f9ba0* context, Unk_14a7e40* page, float alpha);

void sub_02fbd30(Unk_WindowContext* win, Unk_02f9ba0* ctx, Unk_14a7e40* from, Unk_14a7e40* to,
                 int direction, float t, float alpha);

void sub_02f83f0(Unk_14a7e40*, void* settings);

bool sub_02f8220(const Unk_14a7e40*);
bool sub_02f8290(const Unk_14a7e40*);
