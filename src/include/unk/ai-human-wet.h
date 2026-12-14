// Wet effects shared by TUs 173-175. Tables use separate storage for each
// character type [V 0x13d450, 0x13e1a0, 0x13ef00].
#pragma once
#include "unk/ai-human.h"
#include "unk/ndlib-fx.h"
#include "unk/render.h"
#include "unk/level.h"
#include "unk/startup.h"

void sub_00bee00(Unk_Npc*);
void sub_07c1f20(Character*,I32);
void sub_0a35dd0(U8*, const void*, U32, const void*, U32, const void*, U32,
                 const void*, U32, const void*, const void*, U32, const void*,
                 bool, bool, bool, bool, bool);
extern U8 g_1519d60[],g_1519ea0[],g_1519fe0[];
namespace HumanAI {
struct WetSetup {
    Unk_WetTestPoint points[15];
    Unk_WetEmitter emitters[6];
    Unk_WetSegment segments[5];
    WetSetup() : points{}, emitters{
        {0,0,{},-.7071f,.7071f,0x47f060fb,{}},
        {2,2,{},-.7071f,.7071f,0x376f1b81,{}},
        {1,1,{},-.7071f,.7071f,0x726218ad,{}},
        {3,3,{},-.7071f,.7071f,0x02fd63d7,{}},
        {1,3,{},-.7071f,.7071f,0x678e49c0,{}},
        {14,14,{},.1f,1,0xbda168bd,{}}
    }, segments{
        {3,6,.5f,0x3dcccccd,{},0,0x3e4ccccd,1,{{0,0,1,1}}},
        {0,0,.5f,0x3dcccccd,{},0,0x3e4ccccd,1,{{0,0,1,1}}},
        {2,2,.5f,0x3dcccccd,{},0,0x3e4ccccd,1,{{0,0,1,1}}},
        {1,3,.5f,0x3dcccccd,{},0,0x3e4ccccd,1,{{0,0,1,1}}},
        {14,14,.5f,0x3e19999a,{},0,0x3e4ccccd,1,{{0,0,1,1}}}
    } {
        static const U32 ids[]={
            0xf23d57ff,0x879756d8,0xc7ccd918,0x3411880a,0x56b68bd7,
            0xce0d66d3,0xc2c715dc,0x63470530,0xbed82340,0x7141cb0e,
            0x1ec37151,0xc41df4de,0xf336091c,0xc6c787fb,0x9c4fb3b0
        };
        for (U32 i=0;i<15;++i) {
            points[i].m_attachId=ids[i];
            points[i].m_charId=3;
            points[i].m_rot=_mm_setr_ps(0,0,0,1);
            points[i].m_useDetector=i<14;
            points[i].m_applyOffset=i==14;
            points[i].m_detector=-1;
        }
        points[14].m_offY=points[14].m_offZ=.2f;
    }
};
}
