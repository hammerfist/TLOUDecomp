// TU 1026, 0x996a70..0x996df5, 7 functions. Reconstructed by netlead.
// No path string. Adjacent to net-event-connection.cpp. The virtual
// signatures follow the calls through Unk_NetEvent in that unit.
#include "unk/net-tu1026.h"

// @func 0x00996a70 sym=_ZL11sub_0996a70PcmPKcz
// @func 0x00996b30 sym=_ZL11sub_0996b30PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0996a70,sub_0996b30)

// @func 0x00996c50
void Unk_NetEvent::vf_28(Unk_NetEventConnection* sender, U32 count, const U16* ids)
{
    if (!Unk_GetNetSession()->vf_00())
        return;
    for (U32 i=0; i<count; ++i) {
        auto* member = (Unk_NetRelayMember*)Unk_GetNetSession()->vf_08(ids[i]);
        if (!member || !member->vf_20(false) || member->vf_10())
            continue;
        auto* connection = g_1524840->vf_48(member->vf_08());
        if (connection && connection->vf_58()!=sender)
            connection->vf_58()->sub_0998090(this,0,nullptr,true);
    }
}

// @func 0x00996d60
void Unk_NetEvent::vf_30(Unk_NetEventConnection*, U64 arg)
{
    auto* member = (Unk_NetRelayMember*)arg;
    if (member && member->vf_20(false)) {
        auto* session = *(Unk_NetSession**)(g_1524a70.field_10+0x18);
        session->vf_00(this,member->vf_00());
    }
}

// @func 0x00996dc0
void sub_0996dc0(Unk_NetEvent* event, Process* owner)
{
    if (owner) {
        event->m_sendToObjectOwner = true;
        event->field_10 = *(U32*)((U8*)owner+0xa8);
    }
}

// Complete slot is a single ret. Deleting slot tail-calls operator delete.
// @func 0x00996de0 sym=_ZN12Unk_NetEventD1Ev
// @func 0x00996df0 sym=_ZN12Unk_NetEventD0Ev
Unk_NetEvent::~Unk_NetEvent() {}
