// TU 503, 0x4d7360..0x4d7cd0, 22 functions. No source path.
// Between PlayerSnapshot and player-death.cpp. [N] Player / FrontEnd at 0x4d7ccb.
#include "unk/static-init.h"
#include "unk/player-front-end.h"

struct Unk_14bb4a0 : MoveActionController
{
    ~Unk_14bb4a0() override;
    void vf_18(intptr_t, uintptr_t, uintptr_t) override;
    virtual void vf_30();
    virtual void vf_38();
    virtual void vf_40();
    virtual bool vf_48();
    virtual void vf_50();
    virtual void vf_58();
    virtual void vf_60();
    virtual bool vf_68();
    virtual void vf_70();

    float m_128;
    void appendFrame(uint32_t, const BoundFrame&, float, float);
    void appendState(uint32_t, bool);
};
static_assert(sizeof(Unk_14bb4a0) == 0x130, "controller size");

struct Unk_14bb528 : Unk_PlayerStateBase
{
    ~Unk_14bb528() override;
    void OnEvent(Unk_Event*) override;
    void Enter() override;
    void Exit() override;
    void Update() override;
    bool m_18;
};

static inline void* component503(Process* p, size_t offset)
{
    return *(void**)((uint8_t*)p + offset);
}
template<class R, class... A> static inline R call503(void* obj, size_t offset, A... args)
{
    return ((R (*)(void*, A...))(*(void***)obj)[offset / 8])(obj, args...);
}

// @func 0x004d7360
Unk_14bb4a0* sub_04d7360() { return new Unk_14bb4a0; }

// @func 0x004d73a0
Unk_ProcessStateObj* sub_04d73a0(const Unk_StateRecord* record, void*)
{
    auto* state = new Unk_14bb528;
    state->m_pRecord = record;
    return state;
}

// @func 0x004d73d0
bool sub_04d73d0(Process* p) { return sub_0a802a0(p, &g_15eab48); }

// @func 0x004d73e0 sym=_ZN11Unk_14bb4a0D1Ev
// @func 0x004d7400 sym=_ZN11Unk_14bb4a0D0Ev
Unk_14bb4a0::~Unk_14bb4a0() {}

// @func 0x004d7430
void Unk_14bb4a0::vf_18(intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    MoveActionController::vf_18(delta, lo, hi);
}

// @func 0x004d7440
void Unk_14bb4a0::vf_30()
{
    if (m_128 > 0.2f)
        call503<void>(component503(m_pOwner, 0x10b0), 0x50, 0.2f);
}

// The action allocator is selected before its components are created. The
// update object is allocated first, then the move and optional condition.
inline void Unk_14bb4a0::appendFrame(uint32_t id, const BoundFrame& frame, float fade, float phase)
{
    void* mem = operator new(sizeof(Unk_14b9260));
    auto* update = new Unk_14b8d98(id, &frame, fade, fade, phase, false, false);
    auto* action = new (mem) Unk_14b9260(new Unk_14b9008);
    action->m_pUpdate = update;
    action->ValidatePointers();
    sub_07f4cd0(0, action);
}

inline void Unk_14bb4a0::appendState(uint32_t id, bool finish)
{
    void* mem = operator new(sizeof(Unk_14b9260));
    auto* update = new Unk_14b8e38(id, NULL);
    auto* move = new Unk_14b9008;
    auto* condition = finish ? new Unk_14b8f20(id) : NULL;
    auto* action = new (mem) Unk_14b9260(move);
    action->m_pFinishCondition = condition;
    action->m_pUpdate = update;
    action->ValidatePointers();
    sub_07f4cd0(0, action);
}

// @func 0x004d7480
void Unk_14bb4a0::vf_38()
{
    Character* owner = m_pOwner;
    m_128 = 0;
    uint32_t first = *(uint32_t*)((uint8_t*)owner + 0xfd4);
    uint32_t second = *(uint32_t*)((uint8_t*)owner + 0xfd8);
    if (sub_09cd890(sub_09fad80(sub_07dcc00(owner))) == second ||
        sub_09cd890(sub_09fad80(sub_07dcc00(m_pOwner))) == first)
        return;
    float fade = 0;
    if (sub_0a7f280(owner) == 0xe9be68ac) {
        fade = 0.2f;
        call503<void>(component503(owner, 0x10b0), 0x58);
        first = second;
    }
    sub_07f4e80(0, true);
    CreateAction(0);
    BoundFrame frame(owner->m_boundFrame);
    appendFrame(first, frame, fade, 0);
    CreateAction(0);
    appendState(second, true);
}

// @func 0x004d76f0
void Unk_14bb4a0::vf_40() {}
// @func 0x004d7700
bool Unk_14bb4a0::vf_48() { return false; }

// @func 0x004d7710
void Unk_14bb4a0::vf_50()
{
    sub_07f4e80(0, true);
    CreateAction(0);
    appendState(0x8198c07f, false);
}

// @func 0x004d77e0
void Unk_14bb4a0::vf_58()
{
    sub_07f4e80(0, true);
    CreateAction(0);
    appendState(0x98d2ed23, false);
}

// @func 0x004d78b0
void Unk_14bb4a0::vf_60()
{
    Character* owner = m_pOwner;
    sub_07f4e80(0, true);
    CreateAction(0);
    appendState(*(uint32_t*)((uint8_t*)owner + 0xfd8), false);
}

// @func 0x004d7990
bool Unk_14bb4a0::vf_68()
{
    // Q14: nested test with the true return inside, as the original's branch layout.
    if (sub_07f4f20(0, false)) {
        if ((sub_07f4f20(0, false)->m_state | 1) != 3)
            return true;
    }
    return false;
}

// @func 0x004d79d0
void Unk_14bb4a0::vf_70()
{
    if (!g_15dee08[0x32] || !sub_0314600(g_158d680))
        return;
    uint32_t state = sub_09cd890(sub_09fa100(sub_07dcc00(m_pOwner), 0x7339d08c));
    float phase = sub_09fbd50(sub_09fad80(sub_07dcc00(m_pOwner)))->sub_09e2e50();
    BoundFrame frame;
    sub_09ce530(sub_09fad80(sub_07dcc00(m_pOwner)), &frame);
    sub_07f4e80(0, true);
    CreateAction(0);
    appendFrame(state, frame, 0, phase);
}

// @func 0x004d7b70 sym=_ZN11Unk_14bb528D1Ev
// @func 0x004d7b80 sym=_ZN11Unk_14bb528D0Ev
Unk_14bb528::~Unk_14bb528() {}

// @func 0x004d7ba0
void Unk_14bb528::OnEvent(Unk_Event* event)
{
    if (event->m_message != 0xeadb6903)
        return Unk_PlayerStateBase::OnEvent(event);
    Process* p = m_pOwner;
    const auto& value = event->m_numParams > 0 ? event->m_params[0] : g_17697c0;
    call503<void>(component503(p, 0x1168), 0x58, (uint32_t)value.m_value);
    call503<void>(p, 0xa88);
}

// @func 0x004d7bf0
void Unk_14bb528::Enter()
{
    m_18 = false;
    call503<void>(component503(m_pOwner, 0x1188), 0x38);
}

// @func 0x004d7c10
void Unk_14bb528::Exit() {}

// @func 0x004d7c20
void Unk_14bb528::Update()
{
    auto* player = (Character*)m_pOwner;
    call503<void>(component503(player, 0x1188), 0x30);
    if (player != GetPlayer(0))
        return;
    if (call503<bool>(component503(player, 0x1188), 0x48))
        sub_04b1590(player);
    sub_054ca70(this);
}

static Unk_StaticWord g_15eab40(0);
Unk_StateRecord g_15eab48;
// @func 0x004d7c80 sym=_GLOBAL__sub_I_tu_0503.cpp
static struct Init503
{
    Init503()
    {
        sub_001b9a0(&g_15eab48, "Player", "FrontEnd", sub_04d73a0,
                    StringToStringId("FrontEnd", true), 6);
    }
} s_init503;
