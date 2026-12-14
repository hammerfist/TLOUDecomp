#pragma once
#include "unk/ai-post-common.h"
#include "unk/region.h"
#include <float.h>
#include <string.h>
#define OPEN_POST_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/query/open-post-generator.cpp"
void initZone261(Unk_Zone*) asm("_ZN8Unk_ZoneC1Ev");
void sub_0234c00(void*);
class Unk_OpenPostGenerator : public PostGenerator {
public:
    static void* operator new(size_t,void* p){return p;}
    explicit Unk_OpenPostGenerator(Character* npc):PostGenerator(1),mode(0),radius(20),halfHeight(6),m_hOwner(npc) {
        initZone261((Unk_Zone*)((U8*)this+0x1b00));
        sub_0234c00((U8*)this+0x1bd0);
    }
    bool vf_00() override;
    void vf_08() override;
    U32 vf_10() override;
    U32 NumRaycastsPerPost() override;
    U32 NumPathfindsPerPost() override;
    U32 vf_38(U32,U32) override;
    void vf_40(U32,U32) override;
    bool vf_48(U32) override;
    void vf_50(U32) override;
    void vf_58() override;
    bool vf_60(Process*) override;
    bool vf_68(Process*) override;
    void vf_80() override;
    void vf_88() override;
    virtual U32 GetMaxDesiredPathfinds();

    U8 pad_1a01[15];
    I32 mode;
    float radius,halfHeight;
    U32 pad_1a1c;
    Unk_AiProcessHandle m_hOwner;
    Unk_Vec4 target;
    U8 extra;
    U8 pad_1a41[15];
    Unk_Vec4 second;
    U8 flags;
    U8 pad_1a61[15];
    Unk_Vec4 field_1a70,field_1a80;
    U8 pad_1a90[0x140];
    U8 postCount;
    U8 pad_1bd1[15];
    Unk_Vec4 posts[40];
    Unk_NavId poly[40];
    U8 hits[3][40];
    Unk_PostPathResult paths[40];
    float secondary[2][40];
};
