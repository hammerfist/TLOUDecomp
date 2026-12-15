// TU 395 (0x37e400..0x37e4ec, 9 functions), source path unknown.
// Reconstruction by claude-opus.
//
// The game's network controller (vtable 0x14aff40), derived from the engine controller of
// ndlib/net/nd-net-controller.cpp (TU 1406; constructor 0xc03f10, destructor 0xc03f50).
// Every slot forwards to game network code (TUs 396, 418, 424).  Names are placeholders.
#include <stddef.h>
#include <stdint.h>

#include "unk/process.h"   // U8..U64

void operator delete(void* p) noexcept;

extern uint8_t g_15dee08[];   // net game state; byte +0x32 set in network games
extern uint8_t g_15d5d40[];
extern uint8_t g_1598730[];
void* sub_03f1850(void* pMgr, U32 id);
void* sub_03f4a70(void* pMgr);
void  sub_03da9e0(void* p);
void  sub_03d8f10(void* p);
struct BoundFrame;
void  sub_03d91e0(Process* p, U32 a, float value, const BoundFrame* b, bool c);
void  sub_0380350(void* p, Process* player, Process* alternate);

// nd-net-controller.cpp (TU 1406).
class Unk_NdNetController
{
public:
    Unk_NdNetController();
    virtual ~Unk_NdNetController();
    virtual void  vf_10();
    virtual void* vf_18();
    virtual void  vf_20(void* p);
    virtual void  vf_28(void* p);
    virtual void  vf_30(Process* p, U32 a, float value, const BoundFrame* b, bool c);
    virtual void  vf_38(Process* player, Process* alternate);

    U8  pad_08[0x50];
    U32 field_58;   // +0x58 [V] net id (0: local)
};

class Unk_NetController_14aff40 : public Unk_NdNetController
{
public:
    Unk_NetController_14aff40();
    virtual ~Unk_NetController_14aff40();
    virtual void  vf_10();
    virtual void* vf_18();
    virtual void  vf_20(void* p);
    virtual void  vf_28(void* p);
    virtual void  vf_30(Process* p, U32 a, float value, const BoundFrame* b, bool c);
    virtual void  vf_38(Process* player, Process* alternate);
};

// @func 0x0037e400 sym=_ZN25Unk_NetController_14aff40C2Ev
Unk_NetController_14aff40::Unk_NetController_14aff40()
{
}

// @func 0x0037e440 sym=_ZN25Unk_NetController_14aff40D0Ev

// @func 0x0037e430 sym=_ZN25Unk_NetController_14aff40D1Ev
Unk_NetController_14aff40::~Unk_NetController_14aff40()
{
}

// @func 0x0037e460
void Unk_NetController_14aff40::vf_10()
{
    vf_18();
}

// @func 0x0037e470
// INFERRED: the net player tracker of this controller (network games only).
void* Unk_NetController_14aff40::vf_18()
{
    if (!g_15dee08[0x32])
        return NULL;
    if (field_58)
        return sub_03f1850(g_15d5d40, field_58);
    return sub_03f4a70(g_15d5d40);
}

// @func 0x0037e4a0
void Unk_NetController_14aff40::vf_20(void* p)
{
    sub_03da9e0(p);
}

// @func 0x0037e4b0
void Unk_NetController_14aff40::vf_28(void* p)
{
    sub_03d8f10(p);
}

// @func 0x0037e4c0
void Unk_NetController_14aff40::vf_30(Process* p, U32 a, float value, const BoundFrame* b, bool c)
{
    sub_03d91e0(p, a, value, b, c);  // xmm0 passes through unchanged.
}

// @func 0x0037e4e0
void Unk_NetController_14aff40::vf_38(Process* player, Process* alternate)
{
    sub_0380350(g_1598730, player, alternate);  // Tail call forwards rsi and rdx.
}
