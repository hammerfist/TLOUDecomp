#pragma once
#include "unk/game-net.h"
#include "unk/sce-net.h"
#include "unk/nd-tu-statics.h"
// Additional view of the session member returned by slot 8.
struct Unk_NetRelayMember {
    virtual U32 vf_00();
    virtual I32 vf_08();
    virtual bool vf_10();
    virtual void vf_18();
    virtual bool vf_20(bool);
};
