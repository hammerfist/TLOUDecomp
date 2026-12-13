// TU434. Supplemental snapshot operations.
#pragma once
#include "unk/assert.h"
#include "unk/game-net.h"
#include "unk/game-ai.h"
#include "unk/game-player.h"
#include "unk/game-object.h"
#include "unk/render.h"
#include "unk/ndlib-io.h"
#include "unk/anim-layer.h"
#include <string.h>

U32 sub_03eb250(void*,U32);
const Process* sub_067b880(const Process*);
bool sub_0bebb00(const void*,U32);
#define SNAP_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/net/net-snapshot.cpp"

namespace Unk_SnapshotRead {
using Snapshot=Unk_NetSnapshot;
template<class T> inline T& at(const void* p,I64 offset)
{
    return *(T*)((U8*)p+offset);
}
template<class R> inline R invoke(const void* p,I32 slot)
{
    return at<R(*)(const void*)>(at<void*>(p,0),slot)(p);
}
// Types 3..7 and 9 copy unspecified stack bytes into unused fields in the
// binary. Only initialize the payload read by the visitor at 0x408210.
inline void append(Snapshot* s,U32 type,U32 instance=0,U32 id=0)
{
    RECON_ASSERT(U32(s->m_numAnimCommands)<0xc4,"m_numAnimCommands < kMaxAnimCommands",
                 SNAP_FILE,"PreparseAddAnimCmd",0x31f);
    auto& cmd=s->m_animCommands[s->m_numAnimCommands];
    if (type==5) cmd.m_id=id;
    if (type!=6 && type!=7) cmd.m_08=instance;
    cmd.m_type=type;
    I32 n=++s->m_numAnimCommands;
    if (n>g_15dd548) g_15dd548=n;
}
inline void* items(void* group)
{
    return at<void*>(at<void*>(group,0x30),0x10);
}
inline Unk_9f99e0_Entry* animation(void** groups,U32 group,U32 id,U32 bindPose,bool named)
{
    void* art;
    if (group<=6) {
        art=groups[group];
        RECON_ASSERTF(art,"pAnimArtGroup",SNAP_FILE,"Preparse",0x1de,
                      "Parser can't find anim group index %i",group);
    } else {
        art=sub_0a583f0(&g_1754d68,group,nullptr);
        RECON_ASSERTF(art,"pAnimArtGroup",SNAP_FILE,"Preparse",0x1e4,
                      "Parser can't find anim group name %s","");
    }
    void* entry;
    if (!art || id==0xfff) {
        entry=sub_0a5c960(items(groups[0]),bindPose);
        RECON_ASSERTF(entry,"pAnim",SNAP_FILE,"Preparse",0x1fc,"Parser can't find bind pose anim %s","");
    } else if (named) {
        entry=sub_0a5c8c0(items(art),id);
        RECON_ASSERTF(entry,"pAnim",SNAP_FILE,"Preparse",0x1ef,"Parser can't find anim name %s","");
    } else {
        entry=sub_0a5c960(items(art),id);
        RECON_ASSERTF(entry,"pAnim",SNAP_FILE,"Preparse",0x1f4,"Parser can't find anim index %i",id);
    }
    return (Unk_9f99e0_Entry*)entry;
}
}

I32 sub_07a96d0_index(const void*,U32) __asm__("_ZNK15Unk_PropControl11sub_07a96d0Ej");
Process* sub_07a9990_prop(const void*,I32) __asm__("_ZNK15Unk_PropControl11sub_07a9990Ei");
