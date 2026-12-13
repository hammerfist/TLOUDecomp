// Reconstruction of TU 319 (0x27cce0..0x27cdaf, 1 function) by opus-night.
// No source-path string; TUs 318 and 319 have none, TU 320 is t1ps4/game/anim/gesture-menu.cpp,
// so it is a game anim TU of unknown name.
//
// sub_027cce0 is the game's custom anim-plugin command handler (installed by GameInitInternal):
// six plugin ids map to a kind for sub_09dad00, the command block's +0x18 == 1 runs the leg-IK job
// sub_02839b0 directly, and every other command goes to NdCustomAnimPlugin_ProcessCommand.
#include <stddef.h>
#include <stdint.h>

#include "unk/anim-layer.h"   // NdCustomAnimPlugin_ProcessCommand, sub_09dad00
#include "unk/game-anim.h"    // sub_02839b0, Unk_LegIkJobArgs

// Command block (fifth argument), file-local view [I].
struct Unk_PluginCmdBlock
{
    U8    pad_00[8];
    void* m_08;   // +0x08 [V] plugin data
    void* m_10;   // +0x10 [V]
    I32   m_18;   // +0x18 [V] 1: run the leg-IK job here
};

// @func 0x0027cce0
void sub_027cce0(void* a, void** b, void* c, uint32_t cmd, Unk_PluginCmdBlock* pCmd, void* f)
{
    uint32_t kind;
    switch (cmd) {
    case 0x09fb50dd: kind = 0; break;
    case 0xae0f63db: kind = 1; break;
    case 0x947666e4: kind = 2; break;
    case 0x45aa0f46: kind = 4; break;
    case 0xb42bb580: kind = 5; break;
    case 0xa7d72ac2: kind = 6; break;
    default:
        NdCustomAnimPlugin_ProcessCommand(a, b, c, cmd, pCmd);
        return;
    }
    void* pPlugin = *b;
    void* pData = pCmd->m_08;
    if (pCmd->m_18 == 1) {
        Unk_LegIkJobArgs args;
        args.m_pData = (Unk_LegIkPluginData*)pData;
        args.m_pChain = (Unk_JointChainBase*)f;
        args.m_pXform = (const Unk_Mat44*)pCmd->m_10;
        args.m_pOut = (U8*)pData + 0x370;
        sub_02839b0(a, *(void**)a, pPlugin, &args);
        return;
    }
    sub_09dad00(pPlugin, kind, pData, pCmd->m_10, f);
}
