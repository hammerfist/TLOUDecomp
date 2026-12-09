// retarget.plugin.cpp
//
// TU 1141 (0xa1e7b0..0xa1ea57, 3 functions).  Reconstruction by claude-opus.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/anim/plugin/retarget.plugin.cpp
//
// Anim plugin callback: repacks the plugin parameters into the joint-retarget argument
// block and runs ApplyJointRetargets [DB name].  Structure names and field roles are
// placeholders.
#include <stdint.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"   // RECON_ASSERT

typedef uint32_t U32;
typedef uint64_t U64;

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/anim/plugin/retarget.plugin.cpp";

struct Unk_Pair16
{
    U64 m_a;
    U64 m_b;
};

// Plugin parameters as passed by AddRetargetPlugin's caller.
struct Unk_RetargetPluginParams
{
    U64        field_00;
    const void* pRetargetTable;   // +0x08 [V][N assert text]
    U64        field_10;
    Unk_Pair16 field_18;
    U64        field_28;
    U64        field_30;
    Unk_Pair16 field_38;
    U64        field_48;          // not used
    Unk_Pair16 field_50;
};

// Argument block of ApplyJointRetargets (0x58 bytes).
struct Unk_RetargetArgs
{
    U64        field_00;
    const void* m_pTable;
    U64        field_10;
    U64        field_18;
    U64        field_20;
    Unk_Pair16 field_28;
    Unk_Pair16 field_38;
    Unk_Pair16 field_48;
};

struct Unk_AnimPluginResult
{
    U32 m_status;   // +0x00 [V] 0
    U32 pad_04;
    U64 field_08;
    U64 field_10;
};

void ApplyJointRetargets(const Unk_RetargetArgs* pArgs);   // 0xa21660

// @func 0x00a1e7b0 sym=_ZL11sub_0a1e7b0PcmPKcz
// @func 0x00a1e870 sym=_ZL11sub_0a1e870PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a1e7b0, sub_0a1e870)

// @func 0x00a1e990
// RetargetAnimPluginCallback [N assert func; pRetargetTable, line 0x30].
Unk_AnimPluginResult RetargetAnimPluginCallback(const Unk_RetargetPluginParams* pParams)
{
    Unk_RetargetArgs args = {};
    args.field_00 = pParams->field_00;
    args.m_pTable = pParams->pRetargetTable;
    args.field_10 = pParams->field_30;
    args.field_18 = pParams->field_28;
    args.field_20 = pParams->field_10;
    args.field_28 = pParams->field_38;
    args.field_38 = pParams->field_50;
    args.field_48 = pParams->field_18;
    RECON_ASSERT(args.m_pTable, "pRetargetTable", s_file, "RetargetAnimPluginCallback", 0x30);
    ApplyJointRetargets(&args);
    Unk_AnimPluginResult result;
    result.m_status = 0;
    return result;
}
