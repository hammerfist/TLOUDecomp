// render-settings.cpp
//
// TU 1378 (0xbce6e0..0xbe41cc, 48 functions).  Reconstruction by render-45.
// Original path (unique-cpp-path-string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/settings/render-settings.cpp
//
// Render settings: the 0x1110-byte settings block g_1a88070 (layout only partly known, see
// Unk_1a88070 in unk/render.h) and the RenderSettingProcess ("RenderSettingProcess" type name,
// 0x4600-byte object, vtable vt_14f2670 overriding the destructors, vf_60 and vf_80).  Two such
// processes are spawned (one per index 0 / 1, handles in g_1a89190); each keeps four copies of
// the block (+0xf0, +0x1210, +0x2320, +0x3430) and blends between region-selected settings.
// Blocks are looked up in the DC modules 0xfcdeaa5a / 0x4bd6aa97 ('render-variant' /
// 'render-setting' names in 0xbe2210) and copied whole.
//
// Names with image evidence: RenderSettingProcess (type name string; DB names of the
// destructors and $TypeFactory), PrepareFastFloatRenderSettings (DB name).
// Reconstructed: 45 of 48 (render-45; render-49 added 0xbce930, 0xbcffd0, 0xbd09e0, 0xbd1af0,
// 0xbd2f10, 0xbdec70, 0xbe06f0, 0xbe2550 and PrepareFastFloatRenderSettings 0xbe3b60).  The
// table-driven ones work through the DC group definitions (Unk_RsGroupDef below: 18 definitions,
// each a list of float offsets; groups at +0x0 .. +0x1030 as listed at 0xbe3b60) and per-field
// helpers in settings.cpp; the block layout itself stays offset-only.
// render-94 added 0xbd4360 and 0xbdb7d0 afterwards.
// render-95 added 0xbd7420 afterwards.
// Roles are INFERRED unless tagged; offsets are [V].
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/nd-tu-statics.h"
#include "unk/process.h"          // Process, Unk_ProcessFromHandle, Unk_SpawnInfo_14ed1f0, type records
#include "unk/ai-coordinator.h"   // Unk_ProcessFromHandleNoCheck
#include "unk/script.h"           // sub_0bc4d50, LookupPointerOrDefault, EvalEx
#include "unk/corelib-memory.h"   // sub_0c811e0, sub_0c81070
#include "unk/ndlib-io.h"         // sub_0bcb980, sub_0bccc20
#include "unk/ndphys.h"           // Unk_WaterDetector
#include "unk/render.h"           // g_1a88070, sub_0bcbaa0
#include "unk/ndlib-util.h"       // Unk_TypeRecord
#include "unk/level.h"            // Level, Unk_ParamEntry, sub_0799dd0
#include "unk/spline.h"           // Unk_CatmullRom, g_1643670, sub_07824a0, sub_0787b80
#include "unk/msg.h"              // sub_0c84640 (PrintToActiveMsgOutput)
#include "unk/ailib.h"            // sub_06d42a0
#include "unk/region.h"           // Unk_Region, sub_0807b90, sub_0806ee0, sub_0807170, sub_0806410
#include "unk/assert.h"           // RECON_ASSERT (render-49)
#include "unk/camera.h"           // g_172db10 (render-49)
#include "unk/ndlib-fx.h"         // g_1a85e50

void* operator new(size_t size);
void  operator delete(void* p) noexcept;
inline void* operator new(size_t, void* p) noexcept { return p; }

// ---------------------------------------------------------------------------------------------
// RenderSettingProcess (file-local: no other reconstructed TU reads its members).
class RenderSettingProcess : public Process
{
public:
    RenderSettingProcess();
    virtual ~RenderSettingProcess();                     // 0xbe13f0 / D0 0xbe1440 [N]
    virtual I32 vf_60(Unk_ProcessSpawnInfo* pInfo);      // 0xbe14a0
    virtual U32 vf_80();                                 // 0xbe15d0

    void Reset();   // INFERRED: inlined in 0xbe03b0 (twice) and 0xbe14a0

    U32     field_c8;            // +0xc8 index 0 / 1 (spawn info +0x80)
    U32     field_cc;            // +0xcc setting id in use
    U32     field_d0;            // +0xd0
    I32     field_d4;            // +0xd4 -300000 after Reset
    I32     field_d8;            // +0xd8 frame of the last change (-300000 after Reset)
    I32     field_dc;            // +0xdc -1
    U32     field_e0;            // +0xe0 0
    I32     field_e4;            // +0xe4 -1
    float   field_e8;            // +0xe8 last blend factor (-1 after Reset)
    U32     pad_ec;
    U8      m_settings0[0x1110]; // +0x0f0
    bool    field_1200;          // +0x1200 (sub_0be1350; set by sub_0be12a0)
    bool    field_1201;          // +0x1201
    bool    field_1202;          // +0x1202 initialised
    U8      pad_1203[0xd];
    U8      m_settings1[0x1110]; // +0x1210
    U8      m_settings2[0x1110]; // +0x2320
    U8      m_settings3[0x1110]; // +0x3430
    U32     field_4540;          // +0x4540
    U32     field_4544;          // +0x4544
    U8      pad_4548[8];
    U8      field_4550[0x90];    // +0x4550 Unk_WaterDetector (sub_0948730 / sub_0948780)
    void*   field_45e0;          // +0x45e0 one of the two g_1a891b8 buffers
    U32     field_45e8;          // +0x45e8
    bool    field_45ec;          // +0x45ec
    U8      pad_45ed[0x13];
};
static_assert(sizeof(RenderSettingProcess) == 0x4600, "RenderSettingProcess size");

// Two 0x2580-byte scratch buffers and their in-use flags [V 0xbdfeb0].
struct Unk_RsBuffers
{
    void* m_bufs[2];
    bool  m_used[2];
};
// DC entry of the modules 0xfcdeaa5a / 0x4bd6aa97: a settings symbol and a script that edits
// the copied block (EvalEx with one pointer argument) [V 0xbcff6e, 0xbcff96].
struct Unk_RsVariantDef
{
    U32                     m_settingId;
    U32                     pad_04;
    const Unk_ScriptLambda* m_pScript;
};
// Blend reference written by sub_0bdfe50: a flag byte and one or two ids with the factor.
struct Unk_RsBlendRef
{
    U8    m_00;
    U8    pad_01[3];
    U32   m_04;
    U32   m_08;
    float m_0c;
};

float                 g_1a89180;      // registered default -1.0 (sub_0be0320)
bool                  g_1a89184;      // registered default 1 (sub_0be0320)
static U32                   g_1a89188;      // name id of the current settings (0xe7a808ee)
Unk_ProcessHandle     g_1a89190[2];   // handles of the two processes, 0x10 apart [V 0xbe0086]
bool                  g_1a891b0;      // skipFirst of the last sub_0bcffd0 call [V 0xbd0007] (render-49)
Unk_RsBuffers         g_1a891b8;
Unk_TypeRecord        g_1a891d0;      // "RenderSettingProcess"

// Functions of this TU not reconstructed here (prototypes from their callers).
void sub_0bce930(U32 index);
void sub_0bdec70(U32 index, RenderSettingProcess* p);
void sub_0be06f0(RenderSettingProcess* p);
void sub_0bd1af0(U32 index, void* pBlock, U32 c, void* p, void* pBuf, U32 n, float t);
void sub_0bd2f10(U32 index, void* pBlock, U32 c, void* p, float t);
void sub_0bdb7d0(U32 index, U32 id, void* pBlock, U32 c, U32* pD, float t);
void sub_0be2550(void* pOut, const void* a, const void* b, float t);
void PrepareFastFloatRenderSettings(RenderSettingProcess* p);   // 0xbe3b60 [N DB name]
void sub_0bdeb60(int32_t index, void* pOut);
bool sub_0be2210(RenderSettingProcess* p, void* pOut, U32 id, const char** pKind);
float sub_0be23a0(RenderSettingProcess* p, bool force, float duration);
RenderSettingProcess* sub_0be0000(Process* p);

// Region scan of 0xbe15e0 / 0xbe1ae0 / 0xbe1f00.  Levels of the level manager: count +0x68,
// array +0x70 (inside Unk_LevelMgr's padding) [V 0xbe1f5e, 0xbe1f8b].
struct Unk_RsRegionList
{
    Unk_Region** m_pItems;
    int32_t      m_count;
};
struct Unk_RsRegionEntry
{
    U32         m_value;
    U32         pad_04;
    Unk_Region* m_pRegion;
};
static inline U32 Rs_NumLevels()
{
    return *(const U32*)((const U8*)g_1524a70.field_48 + 0x68);
}
static inline Level* Rs_Level(U64 i)
{
    return (*(Level* const* const*)((const U8*)g_1524a70.field_48 + 0x70))[i];
}
static inline int32_t Rs_Priority(const Unk_Region* r)
{
    return *(const int16_t*)((const U8*)r + 0xc);
}
// Insert before the first empty slot or the first lower-priority entry (slot 5 is overwritten
// in place).  The move loop copies forward, so entry k is repeated into every later slot
// instead of shifting them (as in the image) [V 0xbe2170].  Nothing is inserted when all six
// slots hold entries of at least the same priority.
static inline void Rs_InsertRegion(Unk_RsRegionEntry* entries, int32_t* pCount, Unk_Region* r, U32 v)
{
    const int32_t prio = Rs_Priority(r);
    int k;
    for (k = 0; k < 6; k++) {
        if (entries[k].m_pRegion == NULL || prio > Rs_Priority(entries[k].m_pRegion))
            break;
    }
    if (k == 6)
        return;
    for (int j = k; j < 5; j++) {
        entries[j + 1].m_value = entries[j].m_value;
        entries[j + 1].m_pRegion = entries[j].m_pRegion;
    }
    (*pCount)++;
    entries[k].m_value = v;
    entries[k].m_pRegion = r;
}

static inline const void* Rs_FindVariant(U32 id)
{
    const void* p = sub_0bc4d50(id, 0xfcdeaa5a, NULL);
    if (p == NULL)
        p = sub_0bc4d50(id, 0x4bd6aa97, NULL);
    return p;
}

// @func 0x00bce6e0 sym=_ZL11sub_0bce6e0PcmPKcz
// @func 0x00bce7a0 sym=_ZL11sub_0bce7a0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0bce6e0, sub_0bce7a0)

// @func 0x00bce8c0
// The DC symbol 0x45713b76 of module 0x9ec73b22.
const void* sub_0bce8c0()
{
    return sub_0bc4d50(0x45713b76, 0x9ec73b22, NULL);
}

// @func 0x00bce8e0
// Makes `id` the current settings: copies its block into g_1a88070 and applies it.
bool sub_0bce8e0(U32 index, U32 id)
{
    g_1a89188 = id;
    const void* p = LookupPointerOrDefault(id, NULL);
    if (p == NULL)
        return false;
    memcpy(&g_1a88070, p, 0x1110);
    sub_0bce930(index);
    return true;
}

// @func 0x00bcfea0
// Copies the current settings (g_1a89188) into g_1a88070 again and applies them.
bool sub_0bcfea0(uint32_t a)
{
    const void* p = LookupPointerOrDefault(g_1a89188, NULL);
    if (p == NULL)
        return false;
    memcpy(&g_1a88070, p, 0x1110);
    sub_0bce930(a);
    return true;
}

// @func 0x00bcfef0
// Copies block i of the settings array g_1a85e50 into g_1a88070 and applies it.  The
// original's `add rsi, [0x1512ac8]` is an unrelaxed GOT load: the relro word holds 0x1a85e50.
bool sub_0bcfef0(int32_t i)
{
    memcpy(&g_1a88070, g_1a85e50 + (int64_t)i * 0x1110, 0x1110);
    sub_0bce930(i);
    return true;
}

// @func 0x00bcff30
// Applies the variant `id`: its settings block, then its script on g_1a88070.  `unused` is
// never read.
bool sub_0bcff30(U32 unused, U32 id)
{
    (void)unused;
    const Unk_RsVariantDef* pDef = (const Unk_RsVariantDef*)Rs_FindVariant(id);
    if (pDef == NULL)
        return false;
    const void* p = LookupPointerOrDefault(pDef->m_settingId, NULL);
    if (p == NULL)
        return false;
    memcpy(&g_1a88070, p, 0x1110);
    if (pDef->m_pScript) {
        Unk_ScriptValue arg;
        arg.m_ptr = &g_1a88070;
        EvalEx(pDef->m_pScript, 1, &arg);
    }
    sub_0bce930(0);
    return true;
}

// ---------------------------------------------------------------------------------------------
// render-49: DC definitions of the settings groups (symbol 0x45713b76, module 0x9ec73b22): an array of
// group definitions, each with a list of float fields given by their offset in the group
// [V 0xbd0019..0xbd00a9].  Roles INFERRED.
struct Unk_RsFieldDef
{
    U8  pad_00[8];
    I32 m_offset;                // +0x08 byte offset of the float in its group
};
struct Unk_RsFieldList
{
    const Unk_RsFieldDef* const* m_items;   // +0x00
    U32                          m_count;   // +0x08
};
struct Unk_RsGroupDef
{
    U8                     pad_00[8];
    const Unk_RsFieldList* m_fields;        // +0x08
};

// One group of sub_0bcffd0 (inlined sixteen times there).
static void Rs_SetChangedFloats(U8* pBlock, const U8* pNew, const Unk_RsGroupDef* pGroup, U32 groupOff,
                                U32 priority, void* pOwner, float blend)
{
    for (U64 k = 0; k < pGroup->m_fields->m_count; ++k) {
        const I64 off = pGroup->m_fields->m_items[k]->m_offset;
        float* pDst = (float*)(pBlock + groupOff + off);
        if (g_1a891b0 && (U8*)pDst >= pBlock && (U8*)pDst < pBlock + 0x50)
            continue;
        const float* pSrc = (const float*)(pNew + groupOff + off);
        if (*pSrc != *pDst)
            sub_0bca190(pDst, pSrc, priority, pOwner, blend);
    }
}

// One group of sub_0bce930 (inlined there): each float field is copied with sub_0bcbe60.
static void Rs_CopyGroup(U8* pBlock, const U8* pSrc, U32 groupOff, const Unk_RsGroupDef* pDef)
{
    for (U64 k = 0; k < pDef->m_fields->m_count; ++k) {
        const I64 off = pDef->m_fields->m_items[k]->m_offset;
        sub_0bcbe60(pBlock + groupOff + off, pSrc + groupOff + off);
    }
}

// @func 0x00bce930
// Copies block g_1a88070 (index 2) into block g_1a85e50 [index], field by field: the DC float
// groups (same definitions and offsets as sub_0bdec70, the shared-definition runs skipped whole
// when empty), then 102 single fields with the copy for their kind, the last as a tail call.
// Nothing without the definitions.
void sub_0bce930(U32 index)
{
    const Unk_RsGroupDef* const* defs =
        (const Unk_RsGroupDef* const*)sub_0bc4d50(0x45713b76, 0x9ec73b22, NULL);
    if (defs == NULL)
        return;
    U8* b = g_1a85e50 + (int64_t)(I32)index * 0x1110;
    const U8* s = (const U8*)&g_1a88070;
    static const struct { U8 def; U16 off; } kGroups[] = {
        {0, 0x0}, {1, 0x320}, {2, 0x480}, {3, 0x550}, {4, 0x600}, {5, 0x6a0}, {2, 0x7e0}, {6, 0x8b0},
    };
    for (U32 g = 0; g < sizeof(kGroups) / sizeof(kGroups[0]); ++g)
        Rs_CopyGroup(b, s, kGroups[g].off, defs[kGroups[g].def]);
    static const U16 kDef16[15] = {
        0x8f0, 0x910, 0x930, 0x950, 0x970, 0x990, 0x9b0, 0x9d0, 0x9f0, 0xa10, 0xa30, 0xa50, 0xa70, 0xa90, 0xab0,
    };
    if (defs[16]->m_fields->m_count != 0) {
        for (U32 g = 0; g < 15; ++g)
            Rs_CopyGroup(b, s, kDef16[g], defs[16]);
    }
    static const struct { U8 def; U16 off; } kGroups2[] = {
        {7, 0xad0}, {8, 0xb30}, {9, 0xbe0}, {10, 0xe60}, {11, 0xf20}, {12, 0xfa0}, {13, 0x1000}, {14, 0x1030},
    };
    for (U32 g = 0; g < sizeof(kGroups2) / sizeof(kGroups2[0]); ++g)
        Rs_CopyGroup(b, s, kGroups2[g].off, defs[kGroups2[g].def]);
    if (defs[15]->m_fields->m_count != 0) {
        Rs_CopyGroup(b, s, 0x0, defs[15]);
        Rs_CopyGroup(b, s, 0x50, defs[15]);
        Rs_CopyGroup(b, s, 0xa0, defs[15]);
    }
    if (defs[17]->m_fields->m_count != 0) {
        Rs_CopyGroup(b, s, 0x720, defs[17]);
        Rs_CopyGroup(b, s, 0x780, defs[17]);
    }

    sub_0bcbe00(b + 0x580, s + 0x580);
    sub_0bcbe00(b + 0x584, s + 0x584);
    sub_0bcbe00(b + 0x650, s + 0x650);
    sub_0bcbe00(b + 0x654, s + 0x654);
    sub_0bcbe00(b + 0x6e4, s + 0x6e4);
    sub_0bcbd40(b + 0x70c, s + 0x70c);
    sub_0bcbe00(b + 0x30, s + 0x30);
    sub_0bcbe00(b + 0x80, s + 0x80);
    sub_0bcbe00(b + 0xd0, s + 0xd0);
    sub_0bcbe00(b + 0xad0, s + 0xad0);
    sub_0bcbe00(b + 0xaf4, s + 0xaf4);
    sub_0bcbda0(b + 0xae8, s + 0xae8);
    sub_0bcbe00(b + 0xc8c, s + 0xc8c);
    sub_0bcbe00(b + 0xdc8, s + 0xdc8);
    sub_0bcbe00(b + 0xdc4, s + 0xdc4);
    sub_0bcbe00(b + 0xdd0, s + 0xdd0);
    sub_0bcbe00(b + 0xdec, s + 0xdec);
    sub_0bcbe00(b + 0xdf8, s + 0xdf8);
    sub_0bcbe00(b + 0xdfc, s + 0xdfc);
    sub_0bcbd40(b + 0xe10, s + 0xe10);
    sub_0bcbda0(b + 0x1030, s + 0x1030);
    sub_0bcbe00(b + 0x1040, s + 0x1040);
    sub_0bcbe00(b + 0x1044, s + 0x1044);
    sub_0bcbe00(b + 0x1058, s + 0x1058);
    sub_0bcbe00(b + 0x103c, s + 0x103c);
    sub_0bcbe00(b + 0x10dc, s + 0x10dc);
    sub_0bcbe00(b + 0x10e0, s + 0x10e0);
    sub_0bcbe00(b + 0x10e4, s + 0x10e4);
    sub_0bcbd40(b + 0x10e8, s + 0x10e8);
    sub_0bcbd40(b + 0x10e9, s + 0x10e9);
    sub_0bcbd40(b + 0x10ea, s + 0x10ea);
    sub_0bcbd40(b + 0x10eb, s + 0x10eb);
    sub_0bcbd40(b + 0x10ec, s + 0x10ec);
    sub_0bcbd40(b + 0x10ed, s + 0x10ed);
    sub_0bcbd40(b + 0x10ee, s + 0x10ee);
    sub_0bcbd40(b + 0x10ef, s + 0x10ef);
    sub_0bcbe00(b + 0xe60, s + 0xe60);
    sub_0bcbe00(b + 0xe6c, s + 0xe6c);
    sub_0bcbe00(b + 0xe70, s + 0xe70);
    sub_0bcbe00(b + 0xe74, s + 0xe74);
    sub_0bcbe00(b + 0xe78, s + 0xe78);
    sub_0bcbda0(b + 0xe7c, s + 0xe7c);
    sub_0bcbda0(b + 0xee0, s + 0xee0);
    sub_0bcbda0(b + 0xf00, s + 0xf00);
    sub_0bcbe60(b + 0xe80, s + 0xe80);
    sub_0bcbda0(b + 0xe84, s + 0xe84);
    sub_0bcbda0(b + 0xe88, s + 0xe88);
    sub_0bcbda0(b + 0xe94, s + 0xe94);
    sub_0bcbda0(b + 0xed8, s + 0xed8);
    sub_0bcbe00(b + 0xf20, s + 0xf20);
    sub_0bcbe00(b + 0xf2c, s + 0xf2c);
    sub_0bcbe00(b + 0xf30, s + 0xf30);
    sub_0bcbe00(b + 0xf34, s + 0xf34);
    sub_0bcbda0(b + 0xf80, s + 0xf80);
    sub_0bcbda0(b + 0xf98, s + 0xf98);
    sub_0bcbda0(b + 0xf38, s + 0xf38);
    sub_0bcbda0(b + 0xf3c, s + 0xf3c);
    sub_0bcbda0(b + 0xf78, s + 0xf78);
    sub_0bcbda0(b + 0x360, s + 0x360);
    sub_0bcbda0(b + 0x364, s + 0x364);
    sub_0bcbda0(b + 0x368, s + 0x368);
    sub_0bcbda0(b + 0x36c, s + 0x36c);
    sub_0bcbda0(b + 0x38c, s + 0x38c);
    sub_0bcbda0(b + 0x478, s + 0x478);
    sub_0bcbda0(b + 0x47c, s + 0x47c);
    sub_0bcbda0(b + 0x390, s + 0x390);
    sub_0bcbda0(b + 0x39c, s + 0x39c);
    sub_0bcbe00(b + 0x3c8, s + 0x3c8);
    sub_0bcbe00(b + 0x3f0, s + 0x3f0);
    sub_0bcbe00(b + 0x410, s + 0x410);
    sub_0bcbe00(b + 0x41c, s + 0x41c);
    sub_0bcbe00(b + 0x420, s + 0x420);
    sub_0bcbe00(b + 0x424, s + 0x424);
    sub_0bcbd40(b + 0x470, s + 0x470);
    sub_0bcbe00(b + 0x514, s + 0x514);
    sub_0bcbe00(b + 0x530, s + 0x530);
    sub_0bcbd40(b + 0x1c0, s + 0x1c0);
    sub_0bcbd40(b + 0x1cc, s + 0x1cc);
    sub_0bcbe00(b + 0x1d8, s + 0x1d8);
    sub_0bcbd40(b + 0x1ec, s + 0x1ec);
    sub_0bcbd40(b + 0x1f8, s + 0x1f8);
    sub_0bcbd40(b + 0x200, s + 0x200);
    sub_0bcbd40(b + 0x214, s + 0x214);
    sub_0bcbd40(b + 0x228, s + 0x228);
    sub_0bcbd40(b + 0x215, s + 0x215);
    sub_0bcbd40(b + 0x216, s + 0x216);
    sub_0bcbd40(b + 0x217, s + 0x217);
    sub_0bcbd40(b + 0x220, s + 0x220);
    sub_0bcbe00(b + 0x260, s + 0x260);
    sub_0bcbe00(b + 0x264, s + 0x264);
    sub_0bcbd40(b + 0x234, s + 0x234);
    sub_0bcbd40(b + 0x244, s + 0x244);
    sub_0bcbd40(b + 0x245, s + 0x245);
    sub_0bcbd40(b + 0x246, s + 0x246);
    sub_0bcbd40(b + 0x247, s + 0x247);
    sub_0bcbd40(b + 0x24c, s + 0x24c);
    sub_0bcbd40(b + 0x170, s + 0x170);
    sub_0bcbd40(b + 0x1a4, s + 0x1a4);
    sub_0bcbda0(b + 0x2cc, s + 0x2cc);
    sub_0bcbda0(b + 0x2d0, s + 0x2d0);
    sub_0bcbec0(b + 0xb40, s + 0xb40);
    sub_0bcbd40(b + 0x1000, s + 0x1000);
}

// @func 0x00bcffd0 sym=_Z11sub_0bcffd0iPKvjPvbf
// For each settings group (definition index, block offset): 0 +0, 1 +0x320, 2 +0x480, 3 +0x550,
// 4 +0x600, 5 +0x6a0, 2 +0x7e0, 7 +0xad0, 8 +0xb30, 9 +0xbe0, 12 +0xfa0, 13 +0x1000, 14 +0x1030,
// 15 +0 / +0x50 / +0xa0, sets the changed floats (see the declaration in unk/render.h).  The flag
// is kept in g_1a891b0.  Nothing without the definitions.  The first empty group-15 list ends the
// function (the three share the definition, so the others are empty too).
void sub_0bcffd0(int32_t index, const void* pNew, uint32_t priority, void* pOwner, bool skipFirst,
                 float blend)
{
    g_1a891b0 = skipFirst;
    const Unk_RsGroupDef* const* defs =
        (const Unk_RsGroupDef* const*)sub_0bc4d50(0x45713b76, 0x9ec73b22, NULL);
    if (defs == NULL)
        return;
    U8* pBlock = g_1a85e50 + (int64_t)index * 0x1110;
    const U8* pSrc = (const U8*)pNew;
    static const struct { U8 def; U16 off; } kGroups[13] = {
        {0, 0x0},   {1, 0x320},  {2, 0x480},  {3, 0x550},   {4, 0x600},   {5, 0x6a0},  {2, 0x7e0},
        {7, 0xad0}, {8, 0xb30},  {9, 0xbe0},  {12, 0xfa0},  {13, 0x1000}, {14, 0x1030},
    };
    for (U32 g = 0; g < 13; ++g)
        Rs_SetChangedFloats(pBlock, pSrc, defs[kGroups[g].def], kGroups[g].off, priority, pOwner, blend);
    if (defs[15]->m_fields->m_count == 0)
        return;
    Rs_SetChangedFloats(pBlock, pSrc, defs[15], 0x0, priority, pOwner, blend);
    Rs_SetChangedFloats(pBlock, pSrc, defs[15], 0x50, priority, pOwner, blend);
    Rs_SetChangedFloats(pBlock, pSrc, defs[15], 0xa0, priority, pOwner, blend);
}

// Bounds check of the DC array accessor (dc-builtins.h 'at', inlined) [V 0xbd0a90..0xbd0ac8].
static inline const Unk_RsFieldDef* Rs_At(const Unk_RsFieldList* pList, U64 i)
{
    RECON_ASSERT(i < pList->m_count, "i < m_count && \"out of range\"",
                 "c:/build/discbot02/code/t1ps4final-1.11/t1ps4/ps4/final/dch/shared/src\\ndlib/script/h/dc-builtins.h",
                 "at", 0x3d);
    return pList->m_items[i];
}

// One group of sub_0bd09e0 (inlined sixteen times there).
static void Rs_SetLerpedFloats(U8* pBlock, const U8* pA, const U8* pB, const Unk_RsGroupDef* pGroup,
                               U32 groupOff, U32 priority, void* pOwner, float t)
{
    const float s = 1.0f - t;
    for (U64 k = 0; k < pGroup->m_fields->m_count; ++k) {
        const I64 off = Rs_At(pGroup->m_fields, k)->m_offset;
        const float a = *(const float*)(pA + groupOff + off);
        const float b = *(const float*)(pB + groupOff + off);
        float* pDst = (float*)(pBlock + groupOff + off);
        if (g_1a891b0 && (U8*)pDst >= pBlock && (U8*)pDst < pBlock + 0x50)
            continue;
        float v = a * s + b * t;
        if (v != *pDst)
            sub_0bca190(pDst, &v, priority, pOwner, 1.0f);
    }
}

// @func 0x00bd09e0 sym=_Z11sub_0bd09e0iPKvS0_jPvbf
// As sub_0bcffd0 with the value lerp(pA, pB, t) of each float (set with blend 1); same groups,
// same skipFirst rule (g_1a891b0).  No callers in the image.
void sub_0bd09e0(int32_t index, const void* pA, const void* pB, uint32_t priority, void* pOwner,
                 bool skipFirst, float t)
{
    g_1a891b0 = skipFirst;
    const Unk_RsGroupDef* const* defs =
        (const Unk_RsGroupDef* const*)sub_0bc4d50(0x45713b76, 0x9ec73b22, NULL);
    if (defs == NULL)
        return;
    U8* pBlock = g_1a85e50 + (int64_t)index * 0x1110;
    const U8* a = (const U8*)pA;
    const U8* b = (const U8*)pB;
    static const struct { U8 def; U16 off; } kGroups[13] = {
        {0, 0x0},   {1, 0x320},  {2, 0x480},  {3, 0x550},   {4, 0x600},   {5, 0x6a0},  {2, 0x7e0},
        {7, 0xad0}, {8, 0xb30},  {9, 0xbe0},  {12, 0xfa0},  {13, 0x1000}, {14, 0x1030},
    };
    for (U32 g = 0; g < 13; ++g)
        Rs_SetLerpedFloats(pBlock, a, b, defs[kGroups[g].def], kGroups[g].off, priority, pOwner, t);
    if (defs[15]->m_fields->m_count == 0)
        return;
    Rs_SetLerpedFloats(pBlock, a, b, defs[15], 0x0, priority, pOwner, t);
    Rs_SetLerpedFloats(pBlock, a, b, defs[15], 0x50, priority, pOwner, t);
    Rs_SetLerpedFloats(pBlock, a, b, defs[15], 0xa0, priority, pOwner, t);
}

// @func 0x00bd1af0 sym=_Z11sub_0bd1af0jPvjS_S_jf
// Sets block g_1a85e50 [index] from `pSrc` with priority `c`, owner `p` and blend `t`: the 36 DC
// float groups (definitions and offsets as in PrepareFastFloatRenderSettings) go through
// FastApplyFloatRenderSettings with the cache `pBuf` / `n`; when that fails each float is set with
// sub_0bca190 (no compare, unlike sub_0bcffd0).  Then 100 single fields with the set for their
// kind.  Nothing without the definitions.
void sub_0bd1af0(U32 index, void* pSrc, U32 c, void* p, void* pBuf, U32 n, float t)
{
    const Unk_RsGroupDef* const* defs =
        (const Unk_RsGroupDef* const*)sub_0bc4d50(0x45713b76, 0x9ec73b22, NULL);
    if (defs == NULL)
        return;
    U8* b = g_1a85e50 + (int64_t)(I32)index * 0x1110;
    const U8* s = (const U8*)pSrc;
#define RS_E(d, off) {defs[d], b + (off), (uint64_t)(uintptr_t)(s + (off))}
    const Unk_FastFloatEntry table[0x24] = {
        RS_E(0, 0x0),     RS_E(1, 0x320),   RS_E(2, 0x480),   RS_E(3, 0x550),   RS_E(4, 0x600),
        RS_E(5, 0x6a0),   RS_E(2, 0x7e0),   RS_E(6, 0x8b0),   RS_E(16, 0x8f0),  RS_E(16, 0x910),
        RS_E(16, 0x930),  RS_E(16, 0x950),  RS_E(16, 0x970),  RS_E(16, 0x990),  RS_E(16, 0x9b0),
        RS_E(16, 0x9d0),  RS_E(16, 0x9f0),  RS_E(16, 0xa10),  RS_E(16, 0xa30),  RS_E(16, 0xa50),
        RS_E(16, 0xa70),  RS_E(16, 0xa90),  RS_E(16, 0xab0),  RS_E(7, 0xad0),   RS_E(8, 0xb30),
        RS_E(9, 0xbe0),   RS_E(10, 0xe60),  RS_E(11, 0xf20),  RS_E(12, 0xfa0),  RS_E(13, 0x1000),
        RS_E(14, 0x1030), RS_E(15, 0x0),    RS_E(15, 0x50),   RS_E(15, 0xa0),   RS_E(17, 0x720),
        RS_E(17, 0x780),
    };
#undef RS_E
    if (!FastApplyFloatRenderSettings(table, 0x24, pBuf, n, c, p, t)) {
        for (U32 e = 0; e < 0x24; ++e) {
            const Unk_RsFieldList* pList = ((const Unk_RsGroupDef*)table[e].m_def)->m_fields;
            for (U64 k = 0; k < pList->m_count; ++k) {
                const I64 off = pList->m_items[k]->m_offset;
                sub_0bca190((float*)((U8*)table[e].m_dst + off),
                            (const float*)((const U8*)(uintptr_t)table[e].m_10 + off), c, p, t);
            }
        }
    }

    sub_0bca0d0((int32_t*)(b + 0x580), (const int32_t*)(s + 0x580), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0x584), (const int32_t*)(s + 0x584), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0x650), (const int32_t*)(s + 0x650), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0x654), (const int32_t*)(s + 0x654), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0x6e4), (const int32_t*)(s + 0x6e4), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0x514), (const int32_t*)(s + 0x514), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0x530), (const int32_t*)(s + 0x530), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x70c), (const uint8_t*)(s + 0x70c), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0x30), (const int32_t*)(s + 0x30), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0x80), (const int32_t*)(s + 0x80), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0xd0), (const int32_t*)(s + 0xd0), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0xad0), (const int32_t*)(s + 0xad0), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0xaf4), (const int32_t*)(s + 0xaf4), c, p, t);
    sub_0bc9ff0(b + 0xae8, s + 0xae8, c, p, t);
    sub_0bca0d0((int32_t*)(b + 0xc8c), (const int32_t*)(s + 0xc8c), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0xdc8), (const int32_t*)(s + 0xdc8), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0xdc4), (const int32_t*)(s + 0xdc4), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0xdd0), (const int32_t*)(s + 0xdd0), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0xdec), (const int32_t*)(s + 0xdec), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0xdf8), (const int32_t*)(s + 0xdf8), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0xdfc), (const int32_t*)(s + 0xdfc), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0xe10), (const uint8_t*)(s + 0xe10), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0xe60), (const int32_t*)(s + 0xe60), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0xe6c), (const int32_t*)(s + 0xe6c), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0xe70), (const int32_t*)(s + 0xe70), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0xe74), (const int32_t*)(s + 0xe74), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0xe78), (const int32_t*)(s + 0xe78), c, p, t);
    sub_0bc9ff0(b + 0xe7c, s + 0xe7c, c, p, t);
    sub_0bca190((float*)(b + 0xe80), (const float*)(s + 0xe80), c, p, t);
    sub_0bc9ff0(b + 0xe84, s + 0xe84, c, p, t);
    sub_0bc9ff0(b + 0xe88, s + 0xe88, c, p, t);
    sub_0bc9ff0(b + 0xe94, s + 0xe94, c, p, t);
    sub_0bc9ff0(b + 0xed8, s + 0xed8, c, p, t);
    sub_0bc9ff0(b + 0xee0, s + 0xee0, c, p, t);
    sub_0bc9ff0(b + 0xf00, s + 0xf00, c, p, t);
    sub_0bca0d0((int32_t*)(b + 0xf20), (const int32_t*)(s + 0xf20), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0xf2c), (const int32_t*)(s + 0xf2c), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0xf30), (const int32_t*)(s + 0xf30), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0xf34), (const int32_t*)(s + 0xf34), c, p, t);
    sub_0bc9ff0(b + 0xf38, s + 0xf38, c, p, t);
    sub_0bc9ff0(b + 0xf3c, s + 0xf3c, c, p, t);
    sub_0bc9ff0(b + 0xf78, s + 0xf78, c, p, t);
    sub_0bc9ff0(b + 0xf80, s + 0xf80, c, p, t);
    sub_0bc9ff0(b + 0xf98, s + 0xf98, c, p, t);
    sub_0bc9ff0(b + 0x1030, s + 0x1030, c, p, t);
    sub_0bca0d0((int32_t*)(b + 0x1040), (const int32_t*)(s + 0x1040), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0x1044), (const int32_t*)(s + 0x1044), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0x1058), (const int32_t*)(s + 0x1058), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0x103c), (const int32_t*)(s + 0x103c), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0x10dc), (const int32_t*)(s + 0x10dc), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0x10e0), (const int32_t*)(s + 0x10e0), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0x10e4), (const int32_t*)(s + 0x10e4), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x10e8), (const uint8_t*)(s + 0x10e8), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x10e9), (const uint8_t*)(s + 0x10e9), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x10ea), (const uint8_t*)(s + 0x10ea), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x10eb), (const uint8_t*)(s + 0x10eb), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x10ec), (const uint8_t*)(s + 0x10ec), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x10ed), (const uint8_t*)(s + 0x10ed), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x10ee), (const uint8_t*)(s + 0x10ee), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x10ef), (const uint8_t*)(s + 0x10ef), c, p, t);
    sub_0bc9ff0(b + 0x360, s + 0x360, c, p, t);
    sub_0bc9ff0(b + 0x364, s + 0x364, c, p, t);
    sub_0bc9ff0(b + 0x368, s + 0x368, c, p, t);
    sub_0bc9ff0(b + 0x36c, s + 0x36c, c, p, t);
    sub_0bc9ff0(b + 0x38c, s + 0x38c, c, p, t);
    sub_0bc9ff0(b + 0x478, s + 0x478, c, p, t);
    sub_0bc9ff0(b + 0x47c, s + 0x47c, c, p, t);
    sub_0bc9ff0(b + 0x390, s + 0x390, c, p, t);
    sub_0bc9ff0(b + 0x39c, s + 0x39c, c, p, t);
    sub_0bca0d0((int32_t*)(b + 0x3c8), (const int32_t*)(s + 0x3c8), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0x3f0), (const int32_t*)(s + 0x3f0), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0x410), (const int32_t*)(s + 0x410), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0x41c), (const int32_t*)(s + 0x41c), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0x420), (const int32_t*)(s + 0x420), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0x424), (const int32_t*)(s + 0x424), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x470), (const uint8_t*)(s + 0x470), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x1c0), (const uint8_t*)(s + 0x1c0), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x1cc), (const uint8_t*)(s + 0x1cc), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0x1d8), (const int32_t*)(s + 0x1d8), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x1ec), (const uint8_t*)(s + 0x1ec), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x1f8), (const uint8_t*)(s + 0x1f8), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x200), (const uint8_t*)(s + 0x200), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x214), (const uint8_t*)(s + 0x214), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x228), (const uint8_t*)(s + 0x228), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x215), (const uint8_t*)(s + 0x215), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x216), (const uint8_t*)(s + 0x216), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x217), (const uint8_t*)(s + 0x217), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x220), (const uint8_t*)(s + 0x220), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x234), (const uint8_t*)(s + 0x234), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x244), (const uint8_t*)(s + 0x244), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x245), (const uint8_t*)(s + 0x245), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x246), (const uint8_t*)(s + 0x246), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x247), (const uint8_t*)(s + 0x247), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x24c), (const uint8_t*)(s + 0x24c), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x170), (const uint8_t*)(s + 0x170), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x1a4), (const uint8_t*)(s + 0x1a4), c, p, t);
    sub_0bc9ff0(b + 0x2cc, s + 0x2cc, c, p, t);
    sub_0bc9ff0(b + 0x2d0, s + 0x2d0, c, p, t);
    sub_0bca260(b + 0xb40, s + 0xb40, c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x1000), (const uint8_t*)(s + 0x1000), c, p, t);
}

// @func 0x00bd2f10 sym=_Z11sub_0bd2f10jPvjS_f
// As sub_0bd1af0 without the float cache: the 36 groups go through sub_0bcd5f0 (each float set with
// sub_0bca190 when that fails), then the same single fields plus the two ints +0x260 / +0x264.
void sub_0bd2f10(U32 index, void* pSrc, U32 c, void* p, float t)
{
    const Unk_RsGroupDef* const* defs =
        (const Unk_RsGroupDef* const*)sub_0bc4d50(0x45713b76, 0x9ec73b22, NULL);
    if (defs == NULL)
        return;
    U8* b = g_1a85e50 + (int64_t)(I32)index * 0x1110;
    const U8* s = (const U8*)pSrc;
#define RS_E(d, off) {defs[d], b + (off), (uint64_t)(uintptr_t)(s + (off))}
    const Unk_FastFloatEntry table[0x24] = {
        RS_E(0, 0x0),     RS_E(1, 0x320),   RS_E(2, 0x480),   RS_E(3, 0x550),   RS_E(4, 0x600),
        RS_E(5, 0x6a0),   RS_E(2, 0x7e0),   RS_E(6, 0x8b0),   RS_E(16, 0x8f0),  RS_E(16, 0x910),
        RS_E(16, 0x930),  RS_E(16, 0x950),  RS_E(16, 0x970),  RS_E(16, 0x990),  RS_E(16, 0x9b0),
        RS_E(16, 0x9d0),  RS_E(16, 0x9f0),  RS_E(16, 0xa10),  RS_E(16, 0xa30),  RS_E(16, 0xa50),
        RS_E(16, 0xa70),  RS_E(16, 0xa90),  RS_E(16, 0xab0),  RS_E(7, 0xad0),   RS_E(8, 0xb30),
        RS_E(9, 0xbe0),   RS_E(10, 0xe60),  RS_E(11, 0xf20),  RS_E(12, 0xfa0),  RS_E(13, 0x1000),
        RS_E(14, 0x1030), RS_E(15, 0x0),    RS_E(15, 0x50),   RS_E(15, 0xa0),   RS_E(17, 0x720),
        RS_E(17, 0x780),
    };
#undef RS_E
    if (!sub_0bcd5f0(table, 0x24, c, p, t)) {
        for (U32 e = 0; e < 0x24; ++e) {
            const Unk_RsFieldList* pList = ((const Unk_RsGroupDef*)table[e].m_def)->m_fields;
            for (U64 k = 0; k < pList->m_count; ++k) {
                const I64 off = pList->m_items[k]->m_offset;
                sub_0bca190((float*)((U8*)table[e].m_dst + off),
                            (const float*)((const U8*)(uintptr_t)table[e].m_10 + off), c, p, t);
            }
        }
    }

    sub_0bca0d0((int32_t*)(b + 0x580), (const int32_t*)(s + 0x580), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0x584), (const int32_t*)(s + 0x584), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0x650), (const int32_t*)(s + 0x650), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0x654), (const int32_t*)(s + 0x654), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0x6e4), (const int32_t*)(s + 0x6e4), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0x514), (const int32_t*)(s + 0x514), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0x530), (const int32_t*)(s + 0x530), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x70c), (const uint8_t*)(s + 0x70c), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0x30), (const int32_t*)(s + 0x30), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0x80), (const int32_t*)(s + 0x80), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0xd0), (const int32_t*)(s + 0xd0), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0xad0), (const int32_t*)(s + 0xad0), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0xaf4), (const int32_t*)(s + 0xaf4), c, p, t);
    sub_0bc9ff0(b + 0xae8, s + 0xae8, c, p, t);
    sub_0bca0d0((int32_t*)(b + 0xc8c), (const int32_t*)(s + 0xc8c), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0xdc8), (const int32_t*)(s + 0xdc8), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0xdc4), (const int32_t*)(s + 0xdc4), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0xdd0), (const int32_t*)(s + 0xdd0), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0xdec), (const int32_t*)(s + 0xdec), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0xdf8), (const int32_t*)(s + 0xdf8), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0xdfc), (const int32_t*)(s + 0xdfc), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0xe10), (const uint8_t*)(s + 0xe10), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0xe60), (const int32_t*)(s + 0xe60), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0xe6c), (const int32_t*)(s + 0xe6c), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0xe70), (const int32_t*)(s + 0xe70), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0xe74), (const int32_t*)(s + 0xe74), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0xe78), (const int32_t*)(s + 0xe78), c, p, t);
    sub_0bc9ff0(b + 0xe7c, s + 0xe7c, c, p, t);
    sub_0bca190((float*)(b + 0xe80), (const float*)(s + 0xe80), c, p, t);
    sub_0bc9ff0(b + 0xe84, s + 0xe84, c, p, t);
    sub_0bc9ff0(b + 0xe88, s + 0xe88, c, p, t);
    sub_0bc9ff0(b + 0xe94, s + 0xe94, c, p, t);
    sub_0bc9ff0(b + 0xed8, s + 0xed8, c, p, t);
    sub_0bc9ff0(b + 0xee0, s + 0xee0, c, p, t);
    sub_0bc9ff0(b + 0xf00, s + 0xf00, c, p, t);
    sub_0bca0d0((int32_t*)(b + 0xf20), (const int32_t*)(s + 0xf20), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0xf2c), (const int32_t*)(s + 0xf2c), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0xf30), (const int32_t*)(s + 0xf30), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0xf34), (const int32_t*)(s + 0xf34), c, p, t);
    sub_0bc9ff0(b + 0xf38, s + 0xf38, c, p, t);
    sub_0bc9ff0(b + 0xf3c, s + 0xf3c, c, p, t);
    sub_0bc9ff0(b + 0xf78, s + 0xf78, c, p, t);
    sub_0bc9ff0(b + 0xf80, s + 0xf80, c, p, t);
    sub_0bc9ff0(b + 0xf98, s + 0xf98, c, p, t);
    sub_0bc9ff0(b + 0x1030, s + 0x1030, c, p, t);
    sub_0bca0d0((int32_t*)(b + 0x1040), (const int32_t*)(s + 0x1040), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0x1044), (const int32_t*)(s + 0x1044), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0x1058), (const int32_t*)(s + 0x1058), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0x103c), (const int32_t*)(s + 0x103c), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0x10dc), (const int32_t*)(s + 0x10dc), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0x10e0), (const int32_t*)(s + 0x10e0), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0x10e4), (const int32_t*)(s + 0x10e4), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x10e8), (const uint8_t*)(s + 0x10e8), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x10e9), (const uint8_t*)(s + 0x10e9), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x10ea), (const uint8_t*)(s + 0x10ea), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x10eb), (const uint8_t*)(s + 0x10eb), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x10ec), (const uint8_t*)(s + 0x10ec), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x10ed), (const uint8_t*)(s + 0x10ed), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x10ee), (const uint8_t*)(s + 0x10ee), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x10ef), (const uint8_t*)(s + 0x10ef), c, p, t);
    sub_0bc9ff0(b + 0x360, s + 0x360, c, p, t);
    sub_0bc9ff0(b + 0x364, s + 0x364, c, p, t);
    sub_0bc9ff0(b + 0x368, s + 0x368, c, p, t);
    sub_0bc9ff0(b + 0x36c, s + 0x36c, c, p, t);
    sub_0bc9ff0(b + 0x38c, s + 0x38c, c, p, t);
    sub_0bc9ff0(b + 0x478, s + 0x478, c, p, t);
    sub_0bc9ff0(b + 0x47c, s + 0x47c, c, p, t);
    sub_0bc9ff0(b + 0x390, s + 0x390, c, p, t);
    sub_0bc9ff0(b + 0x39c, s + 0x39c, c, p, t);
    sub_0bca0d0((int32_t*)(b + 0x3c8), (const int32_t*)(s + 0x3c8), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0x3f0), (const int32_t*)(s + 0x3f0), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0x410), (const int32_t*)(s + 0x410), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0x41c), (const int32_t*)(s + 0x41c), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0x420), (const int32_t*)(s + 0x420), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0x424), (const int32_t*)(s + 0x424), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x470), (const uint8_t*)(s + 0x470), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x1c0), (const uint8_t*)(s + 0x1c0), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x1cc), (const uint8_t*)(s + 0x1cc), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0x1d8), (const int32_t*)(s + 0x1d8), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x1ec), (const uint8_t*)(s + 0x1ec), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x1f8), (const uint8_t*)(s + 0x1f8), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x200), (const uint8_t*)(s + 0x200), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x214), (const uint8_t*)(s + 0x214), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x228), (const uint8_t*)(s + 0x228), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x215), (const uint8_t*)(s + 0x215), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x216), (const uint8_t*)(s + 0x216), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x217), (const uint8_t*)(s + 0x217), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x220), (const uint8_t*)(s + 0x220), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0x260), (const int32_t*)(s + 0x260), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0x264), (const int32_t*)(s + 0x264), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x234), (const uint8_t*)(s + 0x234), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x244), (const uint8_t*)(s + 0x244), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x245), (const uint8_t*)(s + 0x245), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x246), (const uint8_t*)(s + 0x246), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x247), (const uint8_t*)(s + 0x247), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x24c), (const uint8_t*)(s + 0x24c), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x170), (const uint8_t*)(s + 0x170), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x1a4), (const uint8_t*)(s + 0x1a4), c, p, t);
    sub_0bc9ff0(b + 0x2cc, s + 0x2cc, c, p, t);
    sub_0bc9ff0(b + 0x2d0, s + 0x2d0, c, p, t);
    sub_0bca260(b + 0xb40, s + 0xb40, c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x1000), (const uint8_t*)(s + 0x1000), c, p, t);
}

// One group of sub_0bd4360 (inlined 36 times there).  Unlike Rs_SetLerpedFloats there is no compare
// and no skipFirst rule.
static void Rs_SetLerpedGroup(U8* pBlock, const U8* pA, const U8* pB, const Unk_RsGroupDef* pGroup,
                              U32 groupOff, U32 priority, void* pOwner, float t)
{
    const float s = 1.0f - t;
    for (U64 k = 0; k < pGroup->m_fields->m_count; ++k) {
        const I64 off = pGroup->m_fields->m_items[k]->m_offset;
        float v = s * *(const float*)(pA + groupOff + off) + t * *(const float*)(pB + groupOff + off);
        sub_0bca190((float*)(pBlock + groupOff + off), &v, priority, pOwner, 1.0f);
    }
}

// One int field of sub_0bd4360 (inlined there): the lerp, truncated, set with blend 1.
static void Rs_SetLerpedInt(U8* pBlock, const U8* pA, const U8* pB, U32 off, U32 priority, void* pOwner,
                            float t)
{
    I32 v = (I32)((float)*(const I32*)(pA + off) * (1.0f - t) + (float)*(const I32*)(pB + off) * t);
    sub_0bc9ff0(pBlock + off, &v, priority, pOwner, 1.0f);
}

void sub_0bdfe50(Unk_RsBlendRef* pOut, const Unk_RsBlendRef* a, const Unk_RsBlendRef* b, float t);

// @func 0x00bd4360 sym=_Z11sub_0bd4360iPKvS0_jPvf
// Sets block g_1a85e50 [index] from the blend of `pA` and `pB` by `t`, with priority `c` and owner
// `p`: the floats of the 36 DC groups (as in sub_0bd1af0) and 15 int fields get the lerped value with
// blend 1; the other 85 plain fields get the value of `pB` with blend `t` (not a value of `pA`); last
// the pair +0xb40, resolved as in sub_0bdfe50 (inlined), with blend 1.  Nothing without the
// definitions.
void sub_0bd4360(int32_t index, const void* pA, const void* pB, uint32_t c, void* p, float t)
{
    const Unk_RsGroupDef* const* defs =
        (const Unk_RsGroupDef* const*)sub_0bc4d50(0x45713b76, 0x9ec73b22, NULL);
    if (defs == NULL)
        return;
    U8* b = g_1a85e50 + (int64_t)index * 0x1110;
    const U8* pSrcA = (const U8*)pA;
    const U8* s = (const U8*)pB;
    static const struct { U8 def; U16 off; } kGroups[0x24] = {
        {0, 0x0},    {1, 0x320},  {2, 0x480},  {3, 0x550},   {4, 0x600},   {5, 0x6a0},   {2, 0x7e0},
        {6, 0x8b0},  {16, 0x8f0}, {16, 0x910}, {16, 0x930},  {16, 0x950},  {16, 0x970},  {16, 0x990},
        {16, 0x9b0}, {16, 0x9d0}, {16, 0x9f0}, {16, 0xa10},  {16, 0xa30},  {16, 0xa50},  {16, 0xa70},
        {16, 0xa90}, {16, 0xab0}, {7, 0xad0},  {8, 0xb30},   {9, 0xbe0},   {10, 0xe60},  {11, 0xf20},
        {12, 0xfa0}, {13, 0x1000}, {14, 0x1030}, {15, 0x0},  {15, 0x50},   {15, 0xa0},   {17, 0x720},
        {17, 0x780},
    };
    for (U32 g = 0; g < 0x24; ++g)
        Rs_SetLerpedGroup(b, pSrcA, s, defs[kGroups[g].def], kGroups[g].off, c, p, t);

    sub_0bca0d0((int32_t*)(b + 0x580), (const int32_t*)(s + 0x580), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0x584), (const int32_t*)(s + 0x584), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0x650), (const int32_t*)(s + 0x650), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0x654), (const int32_t*)(s + 0x654), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0x6e4), (const int32_t*)(s + 0x6e4), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0x514), (const int32_t*)(s + 0x514), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0x530), (const int32_t*)(s + 0x530), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x70c), (const uint8_t*)(s + 0x70c), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0x30), (const int32_t*)(s + 0x30), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0x80), (const int32_t*)(s + 0x80), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0xd0), (const int32_t*)(s + 0xd0), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0xad0), (const int32_t*)(s + 0xad0), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0xaf4), (const int32_t*)(s + 0xaf4), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0xc8c), (const int32_t*)(s + 0xc8c), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0xdc8), (const int32_t*)(s + 0xdc8), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0xdc4), (const int32_t*)(s + 0xdc4), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0xdd0), (const int32_t*)(s + 0xdd0), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0xdec), (const int32_t*)(s + 0xdec), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0xdf8), (const int32_t*)(s + 0xdf8), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0xdfc), (const int32_t*)(s + 0xdfc), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0xe10), (const uint8_t*)(s + 0xe10), c, p, t);
    Rs_SetLerpedInt(b, pSrcA, s, 0xae8, c, p, t);
    sub_0bc9ff0(b + 0x1030, s + 0x1030, c, p, t);
    sub_0bca0d0((int32_t*)(b + 0x1040), (const int32_t*)(s + 0x1040), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0x1044), (const int32_t*)(s + 0x1044), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0x1058), (const int32_t*)(s + 0x1058), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0x103c), (const int32_t*)(s + 0x103c), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0x10dc), (const int32_t*)(s + 0x10dc), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0x10e0), (const int32_t*)(s + 0x10e0), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0x10e4), (const int32_t*)(s + 0x10e4), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x10e8), (const uint8_t*)(s + 0x10e8), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x10e9), (const uint8_t*)(s + 0x10e9), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x10ea), (const uint8_t*)(s + 0x10ea), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x10eb), (const uint8_t*)(s + 0x10eb), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x10ec), (const uint8_t*)(s + 0x10ec), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x10ed), (const uint8_t*)(s + 0x10ed), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x10ee), (const uint8_t*)(s + 0x10ee), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x10ef), (const uint8_t*)(s + 0x10ef), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0xe60), (const int32_t*)(s + 0xe60), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0xe6c), (const int32_t*)(s + 0xe6c), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0xe70), (const int32_t*)(s + 0xe70), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0xe74), (const int32_t*)(s + 0xe74), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0xe78), (const int32_t*)(s + 0xe78), c, p, t);
    sub_0bc9ff0(b + 0xee0, s + 0xee0, c, p, t);
    sub_0bc9ff0(b + 0xf00, s + 0xf00, c, p, t);
    Rs_SetLerpedInt(b, pSrcA, s, 0xe7c, c, p, t);
    Rs_SetLerpedInt(b, pSrcA, s, 0xe84, c, p, t);
    Rs_SetLerpedInt(b, pSrcA, s, 0xe88, c, p, t);
    Rs_SetLerpedInt(b, pSrcA, s, 0xe94, c, p, t);
    Rs_SetLerpedInt(b, pSrcA, s, 0xed8, c, p, t);
    sub_0bca0d0((int32_t*)(b + 0xf20), (const int32_t*)(s + 0xf20), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0xf2c), (const int32_t*)(s + 0xf2c), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0xf30), (const int32_t*)(s + 0xf30), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0xf34), (const int32_t*)(s + 0xf34), c, p, t);
    sub_0bc9ff0(b + 0xf80, s + 0xf80, c, p, t);
    sub_0bc9ff0(b + 0xf98, s + 0xf98, c, p, t);
    Rs_SetLerpedInt(b, pSrcA, s, 0xf38, c, p, t);
    Rs_SetLerpedInt(b, pSrcA, s, 0xf3c, c, p, t);
    Rs_SetLerpedInt(b, pSrcA, s, 0xf78, c, p, t);
    sub_0bc9ff0(b + 0x360, s + 0x360, c, p, t);
    sub_0bc9ff0(b + 0x364, s + 0x364, c, p, t);
    sub_0bc9ff0(b + 0x368, s + 0x368, c, p, t);
    sub_0bca0d0((int32_t*)(b + 0x3c8), (const int32_t*)(s + 0x3c8), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0x3f0), (const int32_t*)(s + 0x3f0), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0x410), (const int32_t*)(s + 0x410), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0x41c), (const int32_t*)(s + 0x41c), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0x420), (const int32_t*)(s + 0x420), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0x424), (const int32_t*)(s + 0x424), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x470), (const uint8_t*)(s + 0x470), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x1c0), (const uint8_t*)(s + 0x1c0), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x1cc), (const uint8_t*)(s + 0x1cc), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0x1d8), (const int32_t*)(s + 0x1d8), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x1ec), (const uint8_t*)(s + 0x1ec), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x1f8), (const uint8_t*)(s + 0x1f8), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x200), (const uint8_t*)(s + 0x200), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x214), (const uint8_t*)(s + 0x214), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x228), (const uint8_t*)(s + 0x228), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x215), (const uint8_t*)(s + 0x215), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x216), (const uint8_t*)(s + 0x216), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x217), (const uint8_t*)(s + 0x217), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x220), (const uint8_t*)(s + 0x220), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0x260), (const int32_t*)(s + 0x260), c, p, t);
    sub_0bca0d0((int32_t*)(b + 0x264), (const int32_t*)(s + 0x264), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x234), (const uint8_t*)(s + 0x234), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x244), (const uint8_t*)(s + 0x244), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x245), (const uint8_t*)(s + 0x245), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x246), (const uint8_t*)(s + 0x246), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x247), (const uint8_t*)(s + 0x247), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x24c), (const uint8_t*)(s + 0x24c), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x170), (const uint8_t*)(s + 0x170), c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x1a4), (const uint8_t*)(s + 0x1a4), c, p, t);
    sub_0bc9ff0(b + 0x2cc, s + 0x2cc, c, p, t);
    sub_0bc9ff0(b + 0x2d0, s + 0x2d0, c, p, t);
    Rs_SetLerpedInt(b, pSrcA, s, 0x36c, c, p, t);
    Rs_SetLerpedInt(b, pSrcA, s, 0x38c, c, p, t);
    Rs_SetLerpedInt(b, pSrcA, s, 0x478, c, p, t);
    Rs_SetLerpedInt(b, pSrcA, s, 0x47c, c, p, t);
    Rs_SetLerpedInt(b, pSrcA, s, 0x390, c, p, t);
    Rs_SetLerpedInt(b, pSrcA, s, 0x39c, c, p, t);
    sub_0bc9f30((uint8_t*)(b + 0x1000), (const uint8_t*)(s + 0x1000), c, p, t);

    Unk_RsBlendRef ref;
    ref.m_04 = 0;
    ref.m_08 = 0;
    sub_0bdfe50(&ref, (const Unk_RsBlendRef*)(pSrcA + 0xb40), (const Unk_RsBlendRef*)(s + 0xb40), t);
    sub_0bca260(b + 0xb40, &ref, c, p, 1.0f);
}

// render-95: the timed sets of sub_0bd7420 (all inlined there).  `frames` is by value: every call gets
// the address of its own copy.  The kinds follow the callee (sub_0bca5c0 / sub_0bca420 /
// sub_0bca4f0); the names of the helpers are INFERRED.
static inline void Rs_Timed4(U32 id, U8* dst, const U8* src, U32 off, U32 priority, I32 frames, float blend)
{
    sub_0bca5c0(id, (int32_t*)(dst + off), (const int32_t*)(src + off), priority, &frames, blend);
}
static inline void Rs_Timed1(U32 id, U8* dst, const U8* src, U32 off, U32 priority, I32 frames, float blend)
{
    sub_0bca420(id, dst + off, src + off, priority, &frames, blend);
}
static inline void Rs_TimedI(U32 id, U8* dst, const U8* src, U32 off, U32 priority, I32 frames, float blend)
{
    sub_0bca4f0(id, (int32_t*)(dst + off), (const int32_t*)(src + off), priority, &frames, blend);
}
// An int lerped through float and truncated (as Rs_LerpI), set with blend 1.
static inline void Rs_TimedLerpI(U32 id, U8* dst, const U8* a, const U8* b, U32 off, U32 priority, I32 frames,
                                   float t)
{
    const int32_t v =
        (int32_t)((float)*(const I32*)(a + off) * (1.0f - t) + (float)*(const I32*)(b + off) * t);
    sub_0bca4f0(id, (int32_t*)(dst + off), &v, priority, &frames, 1.0f);
}
// One float group: every field lerped and set with blend 1.
static void Rs_TimedLerpGroup(U32 id, U8* dst, const U8* a, const U8* b, U32 groupOff,
                              const Unk_RsGroupDef* pDef, U32 priority, I32 frames, float t)
{
    const float s = 1.0f - t;
    for (U64 k = 0; k < pDef->m_fields->m_count; ++k) {
        const I64 off = groupOff + (I64)pDef->m_fields->m_items[k]->m_offset;
        const float v = *(const float*)(a + off) * s + *(const float*)(b + off) * t;
        const I32 d = frames;
        sub_0bca690(id, (float*)(dst + off), &v, priority, &d, 1.0f);
    }
}
void sub_0bdfe50(Unk_RsBlendRef* pOut, const Unk_RsBlendRef* a, const Unk_RsBlendRef* b, float t);

// @func 0x00bd7420 sym=_Z11sub_0bd7420jjPKvS0_jPKif
// Timed blend of the blocks `pA` -> `pB` into g_1a85e50 [index]: name id `id`, priority `c`, duration
// *pD (re-read before each set; once per float group).  The 36 DC float groups (definitions and
// offsets as in sub_0bd1af0) are lerped by `t` and set with blend 1.  The single fields of
// sub_0bd1af0 (order differs, and +0xe80 is not set here) follow: 15 ints are lerped and truncated
// and set with blend 1; the other 83 take the value of `pB` with blend `t`, so `pA` is not used for
// them.  Last the blend reference +0xb40 (sub_0bdfe50, inlined).  Nothing without the definitions.
// No callers in the image.
void sub_0bd7420(U32 index, U32 id, const void* pA, const void* pB, U32 c, const int32_t* pD, float t)
{
    const Unk_RsGroupDef* const* defs =
        (const Unk_RsGroupDef* const*)sub_0bc4d50(0x45713b76, 0x9ec73b22, NULL);
    if (defs == NULL)
        return;
    U8* dst = g_1a85e50 + (int64_t)(I32)index * 0x1110;
    const U8* a = (const U8*)pA;
    const U8* b = (const U8*)pB;
    static const struct { U8 def; U16 off; } kGroups[0x24] = {
        {0, 0x0}, {1, 0x320}, {2, 0x480}, {3, 0x550}, {4, 0x600}, {5, 0x6a0}, {2, 0x7e0},
        {6, 0x8b0}, {16, 0x8f0}, {16, 0x910}, {16, 0x930}, {16, 0x950}, {16, 0x970}, {16, 0x990},
        {16, 0x9b0}, {16, 0x9d0}, {16, 0x9f0}, {16, 0xa10}, {16, 0xa30}, {16, 0xa50}, {16, 0xa70},
        {16, 0xa90}, {16, 0xab0}, {7, 0xad0}, {8, 0xb30}, {9, 0xbe0}, {10, 0xe60}, {11, 0xf20},
        {12, 0xfa0}, {13, 0x1000}, {14, 0x1030}, {15, 0x0}, {15, 0x50}, {15, 0xa0}, {17, 0x720},
        {17, 0x780},
    };
    for (U32 g = 0; g < 0x24; ++g)
        Rs_TimedLerpGroup(id, dst, a, b, kGroups[g].off, defs[kGroups[g].def], c, *pD, t);

    Rs_Timed4(id, dst, b, 0x580, c, *pD, t);
    Rs_Timed4(id, dst, b, 0x584, c, *pD, t);
    Rs_Timed4(id, dst, b, 0x650, c, *pD, t);
    Rs_Timed4(id, dst, b, 0x654, c, *pD, t);
    Rs_Timed4(id, dst, b, 0x6e4, c, *pD, t);
    Rs_Timed4(id, dst, b, 0x514, c, *pD, t);
    Rs_Timed4(id, dst, b, 0x530, c, *pD, t);
    Rs_Timed1(id, dst, b, 0x70c, c, *pD, t);
    Rs_Timed4(id, dst, b, 0x30, c, *pD, t);
    Rs_Timed4(id, dst, b, 0x80, c, *pD, t);
    Rs_Timed4(id, dst, b, 0xd0, c, *pD, t);
    Rs_Timed4(id, dst, b, 0xad0, c, *pD, t);
    Rs_Timed4(id, dst, b, 0xaf4, c, *pD, t);
    Rs_Timed4(id, dst, b, 0xc8c, c, *pD, t);
    Rs_Timed4(id, dst, b, 0xdc8, c, *pD, t);
    Rs_Timed4(id, dst, b, 0xdc4, c, *pD, t);
    Rs_Timed4(id, dst, b, 0xdd0, c, *pD, t);
    Rs_Timed4(id, dst, b, 0xdec, c, *pD, t);
    Rs_Timed4(id, dst, b, 0xdf8, c, *pD, t);
    Rs_Timed4(id, dst, b, 0xdfc, c, *pD, t);
    Rs_Timed1(id, dst, b, 0xe10, c, *pD, t);
    Rs_TimedLerpI(id, dst, a, b, 0xae8, c, *pD, t);
    Rs_TimedI(id, dst, b, 0x1030, c, *pD, t);
    Rs_Timed4(id, dst, b, 0x1040, c, *pD, t);
    Rs_Timed4(id, dst, b, 0x1044, c, *pD, t);
    Rs_Timed4(id, dst, b, 0x1058, c, *pD, t);
    Rs_Timed4(id, dst, b, 0x103c, c, *pD, t);
    Rs_Timed4(id, dst, b, 0x10dc, c, *pD, t);
    Rs_Timed4(id, dst, b, 0x10e0, c, *pD, t);
    Rs_Timed4(id, dst, b, 0x10e4, c, *pD, t);
    Rs_Timed1(id, dst, b, 0x10e8, c, *pD, t);
    Rs_Timed1(id, dst, b, 0x10e9, c, *pD, t);
    Rs_Timed1(id, dst, b, 0x10ea, c, *pD, t);
    Rs_Timed1(id, dst, b, 0x10eb, c, *pD, t);
    Rs_Timed1(id, dst, b, 0x10ec, c, *pD, t);
    Rs_Timed1(id, dst, b, 0x10ed, c, *pD, t);
    Rs_Timed1(id, dst, b, 0x10ee, c, *pD, t);
    Rs_Timed1(id, dst, b, 0x10ef, c, *pD, t);
    Rs_Timed4(id, dst, b, 0xe60, c, *pD, t);
    Rs_Timed4(id, dst, b, 0xe6c, c, *pD, t);
    Rs_Timed4(id, dst, b, 0xe70, c, *pD, t);
    Rs_Timed4(id, dst, b, 0xe74, c, *pD, t);
    Rs_Timed4(id, dst, b, 0xe78, c, *pD, t);
    Rs_TimedI(id, dst, b, 0xee0, c, *pD, t);
    Rs_TimedI(id, dst, b, 0xf00, c, *pD, t);
    Rs_TimedLerpI(id, dst, a, b, 0xe7c, c, *pD, t);
    Rs_TimedLerpI(id, dst, a, b, 0xe84, c, *pD, t);
    Rs_TimedLerpI(id, dst, a, b, 0xe88, c, *pD, t);
    Rs_TimedLerpI(id, dst, a, b, 0xe94, c, *pD, t);
    Rs_TimedLerpI(id, dst, a, b, 0xed8, c, *pD, t);
    Rs_Timed4(id, dst, b, 0xf20, c, *pD, t);
    Rs_Timed4(id, dst, b, 0xf2c, c, *pD, t);
    Rs_Timed4(id, dst, b, 0xf30, c, *pD, t);
    Rs_Timed4(id, dst, b, 0xf34, c, *pD, t);
    Rs_TimedI(id, dst, b, 0xf80, c, *pD, t);
    Rs_TimedI(id, dst, b, 0xf98, c, *pD, t);
    Rs_TimedLerpI(id, dst, a, b, 0xf38, c, *pD, t);
    Rs_TimedLerpI(id, dst, a, b, 0xf3c, c, *pD, t);
    Rs_TimedLerpI(id, dst, a, b, 0xf78, c, *pD, t);
    Rs_TimedI(id, dst, b, 0x360, c, *pD, t);
    Rs_TimedI(id, dst, b, 0x364, c, *pD, t);
    Rs_TimedI(id, dst, b, 0x368, c, *pD, t);
    Rs_Timed4(id, dst, b, 0x3c8, c, *pD, t);
    Rs_Timed4(id, dst, b, 0x3f0, c, *pD, t);
    Rs_Timed4(id, dst, b, 0x410, c, *pD, t);
    Rs_Timed4(id, dst, b, 0x41c, c, *pD, t);
    Rs_Timed4(id, dst, b, 0x420, c, *pD, t);
    Rs_Timed4(id, dst, b, 0x424, c, *pD, t);
    Rs_Timed1(id, dst, b, 0x470, c, *pD, t);
    Rs_Timed1(id, dst, b, 0x1c0, c, *pD, t);
    Rs_Timed1(id, dst, b, 0x1cc, c, *pD, t);
    Rs_Timed4(id, dst, b, 0x1d8, c, *pD, t);
    Rs_Timed1(id, dst, b, 0x1ec, c, *pD, t);
    Rs_Timed1(id, dst, b, 0x1f8, c, *pD, t);
    Rs_Timed1(id, dst, b, 0x200, c, *pD, t);
    Rs_Timed1(id, dst, b, 0x214, c, *pD, t);
    Rs_Timed1(id, dst, b, 0x228, c, *pD, t);
    Rs_Timed1(id, dst, b, 0x215, c, *pD, t);
    Rs_Timed1(id, dst, b, 0x216, c, *pD, t);
    Rs_Timed1(id, dst, b, 0x217, c, *pD, t);
    Rs_Timed1(id, dst, b, 0x220, c, *pD, t);
    Rs_Timed1(id, dst, b, 0x234, c, *pD, t);
    Rs_Timed1(id, dst, b, 0x244, c, *pD, t);
    Rs_Timed1(id, dst, b, 0x245, c, *pD, t);
    Rs_Timed1(id, dst, b, 0x246, c, *pD, t);
    Rs_Timed1(id, dst, b, 0x247, c, *pD, t);
    Rs_Timed1(id, dst, b, 0x24c, c, *pD, t);
    Rs_Timed1(id, dst, b, 0x170, c, *pD, t);
    Rs_Timed1(id, dst, b, 0x1a4, c, *pD, t);
    Rs_TimedI(id, dst, b, 0x2cc, c, *pD, t);
    Rs_TimedI(id, dst, b, 0x2d0, c, *pD, t);
    Rs_TimedLerpI(id, dst, a, b, 0x36c, c, *pD, t);
    Rs_TimedLerpI(id, dst, a, b, 0x38c, c, *pD, t);
    Rs_TimedLerpI(id, dst, a, b, 0x478, c, *pD, t);
    Rs_TimedLerpI(id, dst, a, b, 0x47c, c, *pD, t);
    Rs_TimedLerpI(id, dst, a, b, 0x390, c, *pD, t);
    Rs_TimedLerpI(id, dst, a, b, 0x39c, c, *pD, t);
    Rs_Timed1(id, dst, b, 0x1000, c, *pD, t);

    Unk_RsBlendRef ref;
    ref.m_04 = 0;
    ref.m_08 = 0;
    sub_0bdfe50(&ref, (const Unk_RsBlendRef*)(a + 0xb40), (const Unk_RsBlendRef*)(b + 0xb40), t);
    const int32_t frames = *pD;
    sub_0bca760(id, dst + 0xb40, &ref, c, &frames, 1.0f);
}

// One group of sub_0bdb7d0 (inlined 36 times there).  Each call gets its own copy of the duration.
static void Rs_SetTimedGroup(U32 id, U8* pBlock, const U8* pSrc, const Unk_RsGroupDef* pGroup,
                             U32 groupOff, U32 priority, I32 duration, float t)
{
    for (U64 k = 0; k < pGroup->m_fields->m_count; ++k) {
        const I64 off = pGroup->m_fields->m_items[k]->m_offset;
        const int32_t d = duration;
        sub_0bca690(id, (float*)(pBlock + groupOff + off), (const float*)(pSrc + groupOff + off), priority, &d, t);
    }
}

// @func 0x00bdb7d0 sym=_Z11sub_0bdb7d0jjPvjPjf
// As sub_0bd2f10 with timed settings: every field of block g_1a85e50 [index] is set from `pSrc` under
// the name id `id` for the duration *pD, with priority `c` and blend `t`: the floats of the 36 DC
// groups one by one, then 102 single fields (*pD is read again for each of them).  Nothing without the definitions.
void sub_0bdb7d0(U32 index, U32 id, void* pSrc, U32 c, U32* pD, float t)
{
    const Unk_RsGroupDef* const* defs =
        (const Unk_RsGroupDef* const*)sub_0bc4d50(0x45713b76, 0x9ec73b22, NULL);
    if (defs == NULL)
        return;
    U8* b = g_1a85e50 + (int64_t)(I32)index * 0x1110;
    const U8* s = (const U8*)pSrc;
    static const struct { U8 def; U16 off; } kGroups[0x24] = {
        {0, 0x0},    {1, 0x320},  {2, 0x480},  {3, 0x550},   {4, 0x600},   {5, 0x6a0},   {2, 0x7e0},
        {6, 0x8b0},  {16, 0x8f0}, {16, 0x910}, {16, 0x930},  {16, 0x950},  {16, 0x970},  {16, 0x990},
        {16, 0x9b0}, {16, 0x9d0}, {16, 0x9f0}, {16, 0xa10},  {16, 0xa30},  {16, 0xa50},  {16, 0xa70},
        {16, 0xa90}, {16, 0xab0}, {7, 0xad0},  {8, 0xb30},   {9, 0xbe0},   {10, 0xe60},  {11, 0xf20},
        {12, 0xfa0}, {13, 0x1000}, {14, 0x1030}, {15, 0x0},  {15, 0x50},   {15, 0xa0},   {17, 0x720},
        {17, 0x780},
    };
    for (U32 g = 0; g < 0x24; ++g)
        Rs_SetTimedGroup(id, b, s, defs[kGroups[g].def], kGroups[g].off, c, (I32)*pD, t);

    Rs_Timed4(id, b, s, 0x580, c, (I32)*pD, t);
    Rs_Timed4(id, b, s, 0x584, c, (I32)*pD, t);
    Rs_Timed4(id, b, s, 0x650, c, (I32)*pD, t);
    Rs_Timed4(id, b, s, 0x654, c, (I32)*pD, t);
    Rs_Timed4(id, b, s, 0x6e4, c, (I32)*pD, t);
    Rs_Timed4(id, b, s, 0x514, c, (I32)*pD, t);
    Rs_Timed4(id, b, s, 0x530, c, (I32)*pD, t);
    Rs_Timed1(id, b, s, 0x70c, c, (I32)*pD, t);
    Rs_Timed4(id, b, s, 0x30, c, (I32)*pD, t);
    Rs_Timed4(id, b, s, 0x80, c, (I32)*pD, t);
    Rs_Timed4(id, b, s, 0xd0, c, (I32)*pD, t);
    Rs_Timed4(id, b, s, 0xad0, c, (I32)*pD, t);
    Rs_Timed4(id, b, s, 0xaf4, c, (I32)*pD, t);
    Rs_TimedI(id, b, s, 0xae8, c, (I32)*pD, t);
    Rs_Timed4(id, b, s, 0xc8c, c, (I32)*pD, t);
    Rs_Timed4(id, b, s, 0xdc8, c, (I32)*pD, t);
    Rs_Timed4(id, b, s, 0xdc4, c, (I32)*pD, t);
    Rs_Timed4(id, b, s, 0xdd0, c, (I32)*pD, t);
    Rs_Timed4(id, b, s, 0xdec, c, (I32)*pD, t);
    Rs_Timed4(id, b, s, 0xdf8, c, (I32)*pD, t);
    Rs_Timed4(id, b, s, 0xdfc, c, (I32)*pD, t);
    Rs_Timed1(id, b, s, 0xe10, c, (I32)*pD, t);
    Rs_Timed4(id, b, s, 0xe60, c, (I32)*pD, t);
    Rs_Timed4(id, b, s, 0xe6c, c, (I32)*pD, t);
    Rs_Timed4(id, b, s, 0xe70, c, (I32)*pD, t);
    Rs_Timed4(id, b, s, 0xe74, c, (I32)*pD, t);
    Rs_Timed4(id, b, s, 0xe78, c, (I32)*pD, t);
    Rs_TimedI(id, b, s, 0xe7c, c, (I32)*pD, t);
    const int32_t frames0 = (I32)*pD;
    sub_0bca690(id, (float*)(b + 0xe80), (const float*)(s + 0xe80), c, &frames0, t);
    Rs_TimedI(id, b, s, 0xe84, c, (I32)*pD, t);
    Rs_TimedI(id, b, s, 0xe88, c, (I32)*pD, t);
    Rs_TimedI(id, b, s, 0xe94, c, (I32)*pD, t);
    Rs_TimedI(id, b, s, 0xed8, c, (I32)*pD, t);
    Rs_TimedI(id, b, s, 0xee0, c, (I32)*pD, t);
    Rs_TimedI(id, b, s, 0xf00, c, (I32)*pD, t);
    Rs_Timed4(id, b, s, 0xf20, c, (I32)*pD, t);
    Rs_Timed4(id, b, s, 0xf2c, c, (I32)*pD, t);
    Rs_Timed4(id, b, s, 0xf30, c, (I32)*pD, t);
    Rs_Timed4(id, b, s, 0xf34, c, (I32)*pD, t);
    Rs_TimedI(id, b, s, 0xf38, c, (I32)*pD, t);
    Rs_TimedI(id, b, s, 0xf3c, c, (I32)*pD, t);
    Rs_TimedI(id, b, s, 0xf78, c, (I32)*pD, t);
    Rs_TimedI(id, b, s, 0xf80, c, (I32)*pD, t);
    Rs_TimedI(id, b, s, 0xf98, c, (I32)*pD, t);
    Rs_TimedI(id, b, s, 0x1030, c, (I32)*pD, t);
    Rs_Timed4(id, b, s, 0x1040, c, (I32)*pD, t);
    Rs_Timed4(id, b, s, 0x1044, c, (I32)*pD, t);
    Rs_Timed4(id, b, s, 0x1058, c, (I32)*pD, t);
    Rs_Timed4(id, b, s, 0x103c, c, (I32)*pD, t);
    Rs_Timed4(id, b, s, 0x10dc, c, (I32)*pD, t);
    Rs_Timed4(id, b, s, 0x10e0, c, (I32)*pD, t);
    Rs_Timed4(id, b, s, 0x10e4, c, (I32)*pD, t);
    Rs_Timed1(id, b, s, 0x10e8, c, (I32)*pD, t);
    Rs_Timed1(id, b, s, 0x10e9, c, (I32)*pD, t);
    Rs_Timed1(id, b, s, 0x10ea, c, (I32)*pD, t);
    Rs_Timed1(id, b, s, 0x10eb, c, (I32)*pD, t);
    Rs_Timed1(id, b, s, 0x10ec, c, (I32)*pD, t);
    Rs_Timed1(id, b, s, 0x10ed, c, (I32)*pD, t);
    Rs_Timed1(id, b, s, 0x10ee, c, (I32)*pD, t);
    Rs_Timed1(id, b, s, 0x10ef, c, (I32)*pD, t);
    Rs_TimedI(id, b, s, 0x360, c, (I32)*pD, t);
    Rs_TimedI(id, b, s, 0x364, c, (I32)*pD, t);
    Rs_TimedI(id, b, s, 0x368, c, (I32)*pD, t);
    Rs_TimedI(id, b, s, 0x36c, c, (I32)*pD, t);
    Rs_TimedI(id, b, s, 0x38c, c, (I32)*pD, t);
    Rs_TimedI(id, b, s, 0x478, c, (I32)*pD, t);
    Rs_TimedI(id, b, s, 0x47c, c, (I32)*pD, t);
    Rs_TimedI(id, b, s, 0x390, c, (I32)*pD, t);
    Rs_TimedI(id, b, s, 0x39c, c, (I32)*pD, t);
    Rs_Timed4(id, b, s, 0x3c8, c, (I32)*pD, t);
    Rs_Timed4(id, b, s, 0x3f0, c, (I32)*pD, t);
    Rs_Timed4(id, b, s, 0x410, c, (I32)*pD, t);
    Rs_Timed4(id, b, s, 0x41c, c, (I32)*pD, t);
    Rs_Timed4(id, b, s, 0x420, c, (I32)*pD, t);
    Rs_Timed4(id, b, s, 0x424, c, (I32)*pD, t);
    Rs_Timed1(id, b, s, 0x470, c, (I32)*pD, t);
    Rs_Timed1(id, b, s, 0x1c0, c, (I32)*pD, t);
    Rs_Timed1(id, b, s, 0x1cc, c, (I32)*pD, t);
    Rs_Timed4(id, b, s, 0x1d8, c, (I32)*pD, t);
    Rs_Timed1(id, b, s, 0x1ec, c, (I32)*pD, t);
    Rs_Timed1(id, b, s, 0x1f8, c, (I32)*pD, t);
    Rs_Timed1(id, b, s, 0x200, c, (I32)*pD, t);
    Rs_Timed1(id, b, s, 0x214, c, (I32)*pD, t);
    Rs_Timed1(id, b, s, 0x228, c, (I32)*pD, t);
    Rs_Timed1(id, b, s, 0x215, c, (I32)*pD, t);
    Rs_Timed1(id, b, s, 0x216, c, (I32)*pD, t);
    Rs_Timed1(id, b, s, 0x217, c, (I32)*pD, t);
    Rs_Timed1(id, b, s, 0x220, c, (I32)*pD, t);
    Rs_Timed4(id, b, s, 0x260, c, (I32)*pD, t);
    Rs_Timed4(id, b, s, 0x264, c, (I32)*pD, t);
    Rs_Timed1(id, b, s, 0x234, c, (I32)*pD, t);
    Rs_Timed1(id, b, s, 0x244, c, (I32)*pD, t);
    Rs_Timed1(id, b, s, 0x245, c, (I32)*pD, t);
    Rs_Timed1(id, b, s, 0x246, c, (I32)*pD, t);
    Rs_Timed1(id, b, s, 0x247, c, (I32)*pD, t);
    Rs_Timed1(id, b, s, 0x24c, c, (I32)*pD, t);
    Rs_Timed1(id, b, s, 0x170, c, (I32)*pD, t);
    Rs_Timed1(id, b, s, 0x1a4, c, (I32)*pD, t);
    Rs_TimedI(id, b, s, 0x2cc, c, (I32)*pD, t);
    Rs_TimedI(id, b, s, 0x2d0, c, (I32)*pD, t);
    const int32_t frames = (I32)*pD;
    sub_0bca760(id, b + 0xb40, s + 0xb40, c, &frames, t);
    Rs_Timed1(id, b, s, 0x1000, c, (I32)*pD, t);
}

// @func 0x00bdea70
// Builds the block of process `index` (sub_0bdeb60) into a local copy, runs the script of the
// variant `id` on it, then hands it on: to sub_0bd2f10 with `p` when there is one, else to
// sub_0bdb7d0 with a copy of *pD.
void sub_0bdea70(U32 index, U32 id, U32 c, const U32* pD, void* p, float t)
{
    U8 block[0x1110];
    sub_0bdeb60(index, block);
    const Unk_RsVariantDef* pDef = (const Unk_RsVariantDef*)Rs_FindVariant(id);
    if (pDef && pDef->m_pScript) {
        Unk_ScriptValue arg;
        arg.m_ptr = block;
        EvalEx(pDef->m_pScript, 1, &arg);
    }
    if (p) {
        sub_0bd2f10(index, block, c, p, t);
    } else {
        // INFERRED: a 4-byte class copied into an argument temporary of its own slot [V 0xbdeb42].
        struct Duration { U32 m_value; Duration(U32 v) : m_value(v) {} U32* Ptr() { return &m_value; } };
        sub_0bdb7d0(index, id, block, c, Duration(*pD).Ptr(), t);
    }
}

// @func 0x00bdeb60
// Copies the block process `index` is using: +0x3430 when +0x1200 is set and +0xd0 is
// non-zero, or +0xcc is zero (when +0x1200 is clear) and +0x45ec is set; +0x2320 otherwise.
// A dead or foreign process gives a NULL dereference (as in the image).
void sub_0bdeb60(int32_t index, void* pOut)
{
    RenderSettingProcess* p = sub_0be0000(Unk_ProcessFromHandle(*(const Unk_ProcessHandle*)&g_1a89190[index]));
    const U8* pSrc;
    if ((p->field_1200 && p->field_d0 != 0) || ((p->field_1200 || p->field_cc == 0) && p->field_45ec))
        pSrc = p->m_settings3;
    else
        pSrc = p->m_settings2;
    memcpy(pOut, pSrc, 0x1110);
}

// One group of sub_0bdec70 (inlined there): the owner's values of the group's float fields are
// removed.
static void Rs_RemoveGroup(U8* pGroup, const Unk_RsGroupDef* pDef, void* pOwner)
{
    for (U64 k = 0; k < pDef->m_fields->m_count; ++k)
        sub_0bcac50(pGroup + pDef->m_fields->m_items[k]->m_offset, pOwner);
}

// @func 0x00bdec70
// Removes every value `p` holds on block g_1a85e50 [index]: the DC float groups (as in
// PrepareFastFloatRenderSettings, definition 16 for the fifteen groups +0x8f0..+0xab0 in the
// order below; a run sharing an empty definition is skipped whole), then 102 single fields with
// the removal for their kind (sub_0bcab80 / sub_0bcaab0 / sub_0bca9e0 / sub_0bcb060), the last as
// a tail call.  Nothing without the definitions.
void sub_0bdec70(U32 index, RenderSettingProcess* p)
{
    const Unk_RsGroupDef* const* defs =
        (const Unk_RsGroupDef* const*)sub_0bc4d50(0x45713b76, 0x9ec73b22, NULL);
    if (defs == NULL)
        return;
    U8* b = g_1a85e50 + (int64_t)(I32)index * 0x1110;
    static const struct { U8 def; U16 off; } kGroups[] = {
        {0, 0x0}, {1, 0x320}, {2, 0x480}, {3, 0x550}, {4, 0x600}, {5, 0x6a0}, {2, 0x7e0}, {6, 0x8b0},
    };
    for (U32 g = 0; g < sizeof(kGroups) / sizeof(kGroups[0]); ++g)
        Rs_RemoveGroup(b + kGroups[g].off, defs[kGroups[g].def], p);
    static const U16 kDef16[15] = {
        0x8f0, 0x910, 0x930, 0x950, 0x970, 0x990, 0x9b0, 0x9d0, 0x9f0, 0xa10, 0xa30, 0xa50, 0xab0, 0xa70, 0xa90,
    };
    if (defs[16]->m_fields->m_count != 0) {
        for (U32 g = 0; g < 15; ++g)
            Rs_RemoveGroup(b + kDef16[g], defs[16], p);
    }
    static const struct { U8 def; U16 off; } kGroups2[] = {
        {7, 0xad0}, {8, 0xb30}, {9, 0xbe0}, {10, 0xe60}, {11, 0xf20}, {12, 0xfa0}, {13, 0x1000}, {14, 0x1030},
    };
    for (U32 g = 0; g < sizeof(kGroups2) / sizeof(kGroups2[0]); ++g)
        Rs_RemoveGroup(b + kGroups2[g].off, defs[kGroups2[g].def], p);
    if (defs[15]->m_fields->m_count != 0) {
        Rs_RemoveGroup(b + 0x0, defs[15], p);
        Rs_RemoveGroup(b + 0x50, defs[15], p);
        Rs_RemoveGroup(b + 0xa0, defs[15], p);
    }
    if (defs[17]->m_fields->m_count != 0) {
        Rs_RemoveGroup(b + 0x720, defs[17], p);
        Rs_RemoveGroup(b + 0x780, defs[17], p);
    }

    sub_0bcab80(b + 0x580, p);
    sub_0bcab80(b + 0x584, p);
    sub_0bcab80(b + 0x654, p);
    sub_0bcab80(b + 0x650, p);
    sub_0bcab80(b + 0x6e4, p);
    sub_0bcab80(b + 0x514, p);
    sub_0bcab80(b + 0x530, p);
    sub_0bca9e0(b + 0x70c, p);
    sub_0bcab80(b + 0x30, p);
    sub_0bcab80(b + 0x80, p);
    sub_0bcab80(b + 0xd0, p);
    sub_0bcab80(b + 0xad0, p);
    sub_0bcab80(b + 0xaf4, p);
    sub_0bcaab0(b + 0xae8, p);
    sub_0bcab80(b + 0xc8c, p);
    sub_0bcab80(b + 0xdc8, p);
    sub_0bcab80(b + 0xdc4, p);
    sub_0bcab80(b + 0xdd0, p);
    sub_0bcab80(b + 0xdec, p);
    sub_0bcab80(b + 0xdf8, p);
    sub_0bcab80(b + 0xdfc, p);
    sub_0bca9e0(b + 0xe10, p);
    sub_0bcab80(b + 0xe60, p);
    sub_0bcab80(b + 0xe6c, p);
    sub_0bcab80(b + 0xe70, p);
    sub_0bcab80(b + 0xe74, p);
    sub_0bcab80(b + 0xe78, p);
    sub_0bcaab0(b + 0xe7c, p);
    sub_0bcac50(b + 0xe80, p);
    sub_0bcaab0(b + 0xe84, p);
    sub_0bcaab0(b + 0xe88, p);
    sub_0bcaab0(b + 0xe94, p);
    sub_0bcaab0(b + 0xed8, p);
    sub_0bcaab0(b + 0xee0, p);
    sub_0bcaab0(b + 0xf00, p);
    sub_0bcab80(b + 0xf20, p);
    sub_0bcab80(b + 0xf2c, p);
    sub_0bcab80(b + 0xf30, p);
    sub_0bcab80(b + 0xf34, p);
    sub_0bcaab0(b + 0xf38, p);
    sub_0bcaab0(b + 0xf3c, p);
    sub_0bcaab0(b + 0xf78, p);
    sub_0bcaab0(b + 0xf80, p);
    sub_0bcaab0(b + 0xf98, p);
    sub_0bcaab0(b + 0x1030, p);
    sub_0bcab80(b + 0x1040, p);
    sub_0bcab80(b + 0x1044, p);
    sub_0bcab80(b + 0x1058, p);
    sub_0bcab80(b + 0x103c, p);
    sub_0bcab80(b + 0x10dc, p);
    sub_0bcab80(b + 0x10e0, p);
    sub_0bcab80(b + 0x10e4, p);
    sub_0bca9e0(b + 0x10e8, p);
    sub_0bca9e0(b + 0x10e9, p);
    sub_0bca9e0(b + 0x10ea, p);
    sub_0bca9e0(b + 0x10eb, p);
    sub_0bca9e0(b + 0x10ec, p);
    sub_0bca9e0(b + 0x10ed, p);
    sub_0bca9e0(b + 0x10ee, p);
    sub_0bca9e0(b + 0x10ef, p);
    sub_0bcaab0(b + 0x360, p);
    sub_0bcaab0(b + 0x364, p);
    sub_0bcaab0(b + 0x368, p);
    sub_0bcaab0(b + 0x36c, p);
    sub_0bcaab0(b + 0x38c, p);
    sub_0bcaab0(b + 0x478, p);
    sub_0bcaab0(b + 0x47c, p);
    sub_0bcaab0(b + 0x390, p);
    sub_0bcaab0(b + 0x39c, p);
    sub_0bcab80(b + 0x3c8, p);
    sub_0bcab80(b + 0x3f0, p);
    sub_0bcab80(b + 0x410, p);
    sub_0bcab80(b + 0x41c, p);
    sub_0bcab80(b + 0x420, p);
    sub_0bcab80(b + 0x424, p);
    sub_0bca9e0(b + 0x470, p);
    sub_0bca9e0(b + 0x1c0, p);
    sub_0bca9e0(b + 0x1cc, p);
    sub_0bcab80(b + 0x1d8, p);
    sub_0bca9e0(b + 0x1ec, p);
    sub_0bca9e0(b + 0x1f8, p);
    sub_0bca9e0(b + 0x200, p);
    sub_0bca9e0(b + 0x214, p);
    sub_0bca9e0(b + 0x228, p);
    sub_0bca9e0(b + 0x215, p);
    sub_0bca9e0(b + 0x216, p);
    sub_0bca9e0(b + 0x217, p);
    sub_0bca9e0(b + 0x220, p);
    sub_0bcab80(b + 0x260, p);
    sub_0bcab80(b + 0x264, p);
    sub_0bca9e0(b + 0x234, p);
    sub_0bca9e0(b + 0x244, p);
    sub_0bca9e0(b + 0x245, p);
    sub_0bca9e0(b + 0x246, p);
    sub_0bca9e0(b + 0x247, p);
    sub_0bca9e0(b + 0x24c, p);
    sub_0bca9e0(b + 0x170, p);
    sub_0bca9e0(b + 0x1a4, p);
    sub_0bcaab0(b + 0x2cc, p);
    sub_0bcaab0(b + 0x2d0, p);
    sub_0bcb060(b + 0xb40, p);
    sub_0bca9e0(b + 0x1000, p);
}

// @func 0x00bdfe50
// Blend reference: the flag byte of b when t == 1, else of a; one id (a's for t == 0, b's for
// t == 1) with factor 0, otherwise both ids and t.
void sub_0bdfe50(Unk_RsBlendRef* pOut, const Unk_RsBlendRef* a, const Unk_RsBlendRef* b, float t)
{
    pOut->m_00 = (t == 1.0f ? b : a)->m_00;
    if (t == 0.0f) {
        pOut->m_04 = a->m_04;
        pOut->m_0c = 0.0f;
    } else if (t == 1.0f) {
        pOut->m_04 = b->m_04;
        pOut->m_0c = 0.0f;
    } else {
        pOut->m_04 = a->m_04;
        pOut->m_08 = b->m_04;
        pOut->m_0c = t;
    }
}

// @func 0x00bdfeb0
// Allocates the two scratch buffers (0x2580 bytes each, context 0x36).
void sub_0bdfeb0()
{
    Unk_AllocContext ctx = { 0x36 };
    g_1a891b8.m_bufs[0] = sub_0c811e0(0x2580, &ctx);
    g_1a891b8.m_used[0] = false;
    ctx.field_00 = 0x36;
    g_1a891b8.m_bufs[1] = sub_0c811e0(0x2580, &ctx);
    g_1a891b8.m_used[1] = false;
}

// @func 0x00bdff10
// Frees the two scratch buffers.
void sub_0bdff10()
{
    if (g_1a891b8.m_bufs[0])
        sub_0c81070(g_1a891b8.m_bufs[0]);
    g_1a891b8.m_bufs[0] = NULL;
    g_1a891b8.m_used[0] = false;
    if (g_1a891b8.m_bufs[1])
        sub_0c81070(g_1a891b8.m_bufs[1]);
    g_1a891b8.m_bufs[1] = NULL;
    g_1a891b8.m_used[1] = false;
}

// @func 0x00bdff60 sym=_ZL32RenderSettingProcess_TypeFactoryPvS_
// Name: DB 'RenderSettingProcess::$TypeFactory' [string-evidence].
__attribute__((used)) static void* RenderSettingProcess_TypeFactory(void* a, void* pMem)
{
    (void)a;
    if (pMem == NULL)
        pMem = operator new(0x4600);
    return new (pMem) RenderSettingProcess;
}

RenderSettingProcess::RenderSettingProcess()
{
    field_cc = 0;
    field_d0 = 0;
    field_d4 = 0;
    field_d8 = 0;
    field_dc = -1;
    field_e0 = 0;
    field_e4 = -1;
    field_1200 = false;
    field_1201 = false;
    field_1202 = false;
    ((Unk_WaterDetector*)field_4550)->sub_0948730();
    field_45e0 = NULL;
    field_45e8 = 0;
    field_45ec = false;
}

// Back to the defaults; the first time, the block is built (sub_0bdec70) and copied to +0xf0.
inline void RenderSettingProcess::Reset()
{
    if (!field_1202) {
        sub_0bdec70(field_c8, this);
        memcpy(m_settings0, m_settings2, 0x1110);
    }
    field_cc = 0;
    field_d0 = 0;
    field_d4 = -300000;
    field_d8 = -300000;
    field_1200 = false;
    field_1201 = false;
    field_dc = -1;
    field_e0 = 0;
    field_e4 = -1;
    field_e8 = -1.0f;
    field_4540 = 0;
    field_4544 = 0;
    field_1202 = true;
    field_45e8 = 0;
}

// @func 0x00be0000
// INFERRED: checked downcast Process* -> RenderSettingProcess*.
RenderSettingProcess* sub_0be0000(Process* p)
{
    if (p == NULL)
        return NULL;
    // Q14: Spell out the type check to match the return sequence.
    if (Unk_TypeRecordIsA(p->field_38, &g_1a891d0)) return (RenderSettingProcess*)p;
    return NULL;
}

// @func 0x00be0040
// INFERRED: const overload of sub_0be0000 (identical code).
const RenderSettingProcess* sub_0be0040(const Process* p)
{
    if (p == NULL)
        return NULL;
    // Q14: Spell out the type check to match the return sequence.
    if (Unk_TypeRecordIsA(p->field_38, &g_1a891d0)) return (const RenderSettingProcess*)p;
    return NULL;
}

// @func 0x00be0080
// Setting id in use by process i.  The handle is not validated and the downcast result is
// dereferenced even when it is NULL (as in the image).
U32 sub_0be0080(int32_t i)
{
    Process* p = Unk_ProcessFromHandleNoCheck(g_1a89190[i].m_pRec);
    RenderSettingProcess* rs = Unk_TypeRecordIsA(p->field_38, &g_1a891d0) ? (RenderSettingProcess*)p : NULL;
    return rs->field_cc;
}

// @func 0x00be0120
// As sub_0be0080, for +0xd0.
U32 sub_0be0120(int32_t i)
{
    Process* p = Unk_ProcessFromHandleNoCheck(g_1a89190[i].m_pRec);
    RenderSettingProcess* rs = Unk_TypeRecordIsA(p->field_38, &g_1a891d0) ? (RenderSettingProcess*)p : NULL;
    return rs->field_d0;
}

// @func 0x00be01c0
// Spawns the processes that are not alive: spawn info of type 0x468c91f2 under the process
// manager's +0x100 tree with &i as its fourth argument, flag 1 in +0x48 and the index in +0x80.
void sub_0be01c0()
{
    for (int32_t i = 0; i < 2; i++) {
        if (Unk_ProcessFromHandle(g_1a89190[i].m_pRec, g_1a89190[i].m_id) != NULL)
            continue;
        Unk_SpawnInfo_14ed1f0 info(0x468c91f2, g_1769bb0.field_100, NULL, &i);
        info.field_48 |= 1;
        info.field_80 = (U32)i;
        Process* p = sub_0a80bb0(&info, NULL);
        g_1a89190[i].m_pRec = p ? p->m_pHandle : NULL;
        g_1a89190[i].m_id = p ? p->field_8c : 0;
    }
}

// @func 0x00be0320
// Registers the defaults of g_1a89184 (1) and g_1a89180 (-1.0), then spawns the processes.
void sub_0be0320()
{
    uint8_t one = 1;
    g_1a89184 = true;
    sub_0bcb980((uint8_t*)&g_1a89184, &one);
    float minusOne = -1.0f;
    sub_0bcbaa0(&g_1a89180, &minusOne);
    sub_0be01c0();
}

// @func 0x00be0370
// Kills both processes; with `flag`, then sub_0bccc20(true).
void sub_0be0370(bool flag)
{
    sub_0a7f5c0(g_1a89190[0].m_pRec, g_1a89190[0].m_id);
    sub_0a7f5c0(g_1a89190[1].m_pRec, g_1a89190[1].m_id);
    if (flag)
        sub_0bccc20(true);
}

// @func 0x00be03b0
// Resets both processes (script-manager.cpp calls it).  No type check on the processes.
void sub_0be03b0()
{
    for (int i = 0; i < 2; i++) {
        RenderSettingProcess* p =
            (RenderSettingProcess*)Unk_ProcessFromHandle(g_1a89190[i].m_pRec, g_1a89190[i].m_id);
        if (p)
            p->Reset();
    }
}

// @func 0x00be05f0
// sub_0be06f0 on both live processes.
void sub_0be05f0()
{
    for (int i = 0; i < 2; i++) {
        RenderSettingProcess* p =
            (RenderSettingProcess*)Unk_ProcessFromHandle(g_1a89190[i]);
        if (p)
            sub_0be06f0(p);
    }
}

// Same-TU functions defined further down (render-49: used by sub_0be06f0).
bool sub_0be15e0(RenderSettingProcess* p, const Unk_Vec4* pPos);
U32  sub_0be1ae0(RenderSettingProcess* p, const Unk_Vec4* pPos, U32 current, int32_t maxPriority,
                 Unk_Region** ppRegion, float* pBlend);
U32  sub_0be1f00(RenderSettingProcess* p, const Unk_Vec4* pPos, Unk_Region** ppRegion);

// render-49: object at g_1524a70 +0x08 as used here: slot +0x18 maps a camera position (Unk_Vec4
// returned through memory) [V 0xbe0818..0xbe0824].  Each user declares its own view of it.
class Unk_RsPosFilter
{
public:
    virtual void     vf_00();
    virtual void     vf_08();
    virtual void     vf_10();
    virtual Unk_Vec4 vf_18(const Unk_Vec4& pos);
};

// Region print helper of sub_0be06f0: "(no region)" when `id` is 0, else the region's name.
// Original behaviour: the underwater prints test the settings id from sub_0be1ae0, not the
// underwater region [V 0xbe0f20].
static inline const char* Rs_NameIf(U32 id, const Unk_Region* r)
{
    return id == 0 ? "(no region)" : *(const char* const*)r;
}

// Applies settings block +0x3430 (sub_0be23a0's fast path / sub_0bdec70) and prints the
// underwater line; returns whether it printed.
static bool Rs_ApplyUnderwater(RenderSettingProcess* p, const Unk_Region* pUnder)
{
    if (g_181a770[0x473]) {
        if (p->field_45e8 == 0) {
            PrepareFastFloatRenderSettings(p);
            if (p->field_45e8 == 0) {
                sub_0bd2f10(p->field_c8, p->m_settings3, 10, p, 1.0f);
                goto print;
            }
        }
        sub_0bd1af0(p->field_c8, p->m_settings3, 10, p, p->field_45e0, p->field_45e8, 1.0f);
    } else {
        p->field_45e8 = 0;
        sub_0bdec70(p->field_c8, p);
    }
print:
    if (!g_181a770[0x474])
        return false;
    sub_0c84610(4);
    if (pUnder)
        sub_0c84640("render-settings-underwater: %s from '%s'", "", *(const char* const*)pUnder);
    else
        sub_0c84640("render-settings-underwater: %s'", "");
    return true;
}

// @func 0x00be06f0
// Per-frame update of a RenderSettingProcess (sub_0be05f0).  Off (g_1a89184 clear) or, for the
// second process, in render mode sub_0aebc30 / sub_0aebbc0: back to the defaults (Reset).
// Otherwise, at the camera position of screen field_c8 (through g_1524a70 +0x08 slot +0x18):
//  * underwater state +0x1200: forced by game-interface bytes +0x2ea2 (off) / +0x2ea3 (on), else
//    the water detector at the position lowered by 1.5 (height g_1524a48 +8 + 1.5); a change runs
//    ProcessUpdate (slot +0x90); a change against +0x1201 clears the blend factor +0xe8;
//  * the mode variant ids +0x4540 / +0x4544 from region tags 0x2b75e223 / 0x8efec6be;
//  * render splines (sub_0be15e0) win; else the region setting (sub_0be1ae0) becomes +0xcc (a
//    new one restarts the blend from the current block; blend 0 forces the apply flag), and the
//    underwater setting (sub_0be1f00) is kept in +0xd0;
//  * not underwater: settings +0xcc are loaded into +0x1210 and blended (sub_0be23a0);
//    underwater: settings / variant +0xd0 are copied into +0x3430 and applied directly.
// Changes call sub_0bccc20(true).  Messages go to channel 4 with render option +0x474; +0x475
// shows the region used (sub_0806ed0).
void sub_0be06f0(RenderSettingProcess* p)
{
    const Unk_RenderOptions* pOpt = (const Unk_RenderOptions*)g_181a770;
    if (!g_1a89184 || ((sub_0aebc30(pOpt) || sub_0aebbc0(pOpt)) && (I32)p->field_c8 > 0)) {
        p->Reset();
        return;
    }

    p->field_1202 = false;
    Unk_Vec4 pos = g_172db10[(I32)p->field_c8].m_loc.m_pos;
    pos = (*(Unk_RsPosFilter**)g_1524a70.pad_08)->vf_18(pos);

    // Underwater state.
    const U8* pGame = (const U8*)g_1524a70.field_00;
    bool changed;
    {
        bool under;
        if (pGame[0x2ea2]) {
            under = false;
        } else if (pGame[0x2ea3]) {
            under = true;
        } else {
            Unk_WaterDetector* pDet = (Unk_WaterDetector*)p->field_4550;
            Unk_Vec4 probe;
            probe.m = _mm_add_ps(pos.m, _mm_setr_ps(-0.0f, -1.5f, -0.0f, -1.5f));
            pDet->Update(probe, *(const float*)(g_1524a48 + 8) + 1.5f);
            under = false;
            const __m128 y = _mm_set1_ps(_mm_cvtss_f32(_mm_permute_ps(pos.m, 0x55)));
            if (pDet->m_80) {
                if (pDet->m_31 && pDet->m_30)
                    under = _mm_movemask_ps(_mm_cmplt_ps(y, _mm_permute_ps(pDet->m_surface.m, 0x55))) == 0xf;
            } else if (pDet->m_pResult && pDet->m_pResult->m_hit) {
                const __m128 s = pDet->m_pResult ? pDet->m_pResult->m_waterSurface.m : _mm_setzero_ps();
                under = _mm_movemask_ps(_mm_cmplt_ps(y, _mm_permute_ps(s, 0x55))) == 0xf;
            }
        }
        if (under != p->field_1200) {
            p->field_1200 = under;
            p->ProcessUpdate();
        }
        changed = p->field_1200 != p->field_1201;
        if (changed)
            p->field_e8 = 0.0f;
    }

    // Mode variant ids from the regions.
    {
        const bool m = sub_0aebc30(pOpt);
        if (!g_181a770[0x484] && !g_181a770[0x6a0] && !m) {
            const bool b = sub_0aebbc0(pOpt);
            U32* pOut = b ? &p->field_4540 : &p->field_4544;
            const Unk_ParamEntry* entries[1];
            const int n = sub_07ff760(g_1647396, entries, 1, &pos, 0x89335b6e,
                                      b ? 0x2b75e223 : 0x8efec6be, 0.1f);
            *pOut = n ? *(const U32*)((const U8*)entries[0] + 8) : 0;
        }
    }

    bool printed = false;
    bool forceApply = false;
    bool under = changed;
    bool oldUnder = false;
    if (sub_0be15e0(p, &pos))
        goto done;
    {
        Unk_Region* pRegion = NULL;
        Unk_Region* pUnder = NULL;
        float blend = 2.5f;
        const U32 id = sub_0be1ae0(p, &pos, p->field_cc, p->field_dc, &pRegion, &blend);
        if (pRegion)
            p->field_dc = *(const I16*)((const U8*)pRegion + 0xc);
        if (id != p->field_cc) {
            const I32* pStart = p->field_cc != 0 ? &g_1524a70.field_18->field_58 : &p->field_d4;
            p->field_d8 = *pStart;
            p->field_cc = id;
            p->field_dc = pRegion ? *(const I16*)((const U8*)pRegion + 0xc) : -1;
            p->field_e8 = -1.0f;
            memcpy(p->m_settings0, p->m_settings2, 0x1110);
            forceApply = blend == 0.0f;
        }
        const U32 uid = sub_0be1f00(p, &pos, &pUnder);

        oldUnder = p->field_1201;
        if (oldUnder) {
            under = p->field_1200;
        } else if (p->field_1200) {
            p->field_d0 = uid;
            under = uid != 0;
            if (!under)
                p->field_1200 = false;
        } else {
            under = false;
        }
        if (under != oldUnder)
            p->field_d8 = p->field_d4;
        const char* kind = "render-(setting|variant)";
        p->field_1201 = under;

        if (!under && p->field_cc != 0) {
            if (sub_0be2210(p, p->m_settings1, p->field_cc, &kind)) {
                const float f = sub_0be23a0(p, false, blend);
                if (g_181a770[0x474]) {
                    sub_0c84610(4);
                    if (f == 1.0f)
                        sub_0c84640("%s: %s from '%s'", kind, "", Rs_NameIf(id, pRegion));
                    else
                        sub_0c84640("%s: %s blend @ %.02f from '%s'", kind, "", (double)f, Rs_NameIf(id, pRegion));
                    printed = true;
                }
            } else if (g_181a770[0x474]) {
                sub_0c84610(4);
                sub_0c84640("%s: %s not found '%s'", kind, "", Rs_NameIf(id, pRegion));
                p->field_e8 = -1.0f;
                printed = true;
            }
            if (g_181a770[0x475])
                sub_0806ed0(pRegion);
        } else if (!under || p->field_d0 == 0) {
            if (g_181a770[0x474]) {
                sub_0c84610(4);
                sub_0c84640("%s: none found from regions", kind);
                printed = true;
                p->field_e8 = -1.0f;
            }
        } else {
            const Unk_RsVariantDef* pDef =
                (const Unk_RsVariantDef*)sub_0bc4d50(p->field_d0, 0xfcdeaa5a, NULL);
            const void* pDirect = LookupPointerOrDefault(p->field_d0, NULL);
            if (pDef == NULL)
                pDef = (const Unk_RsVariantDef*)sub_0bc4d50(p->field_d0, 0x4bd6aa97, NULL);
            if (pDef) {
                const void* pSrc = LookupPointerOrDefault(pDef->m_settingId, NULL);
                if (pSrc) {
                    U8 tmp[0x1110];
                    memcpy(tmp, pSrc, 0x1110);
                    Unk_ScriptValue arg;
                    arg.m_ptr = tmp;
                    if (pDef->m_pScript)
                        EvalEx(pDef->m_pScript, 1, &arg);
                    memcpy(p->m_settings3, tmp, 0x1110);
                    p->field_45ec = true;
                    printed = Rs_ApplyUnderwater(p, pUnder);
                }
            } else if (pDirect) {
                memcpy(p->m_settings3, pDirect, 0x1110);
                p->field_45ec = true;
                printed = Rs_ApplyUnderwater(p, pUnder);
            } else if (g_181a770[0x474]) {
                sub_0c84610(4);
                if (pUnder == NULL)
                    sub_0c84640("render-settings-underwater: %s not found", "");
                else
                    sub_0c84640("render-settings-underwater: %s not found '%s'", "", Rs_NameIf(id, pUnder));
                printed = true;
            }
            if (g_181a770[0x475] && pUnder)
                sub_0806ed0(pUnder);
        }
    }
    under = under != oldUnder;
done:
    if (under || forceApply)
        sub_0bccc20(true);
    if (g_181a770[0x474] && !g_181a770[0x473]) {
        sub_0c84610(4);
        sub_0c84640(" (not applied)\n");
        printed = true;
    }
    if (printed) {
        sub_0c84610(4);
        sub_0c84640("\n");
    }
}

// @func 0x00be1170
// Process i is alive.
bool sub_0be1170(int32_t i)
{
    return Unk_ProcessFromHandle(g_1a89190[i]) != NULL;
}

// @func 0x00be1210
// Process i (no type check).
Process* sub_0be1210(int32_t i)
{
    return Unk_ProcessFromHandle(g_1a89190[i]);
}

// @func 0x00be12a0
// Sets +0x1200 of process i; on a change, runs its ProcessUpdate slot (+0x90).
void sub_0be12a0(int32_t i, bool b)
{
    RenderSettingProcess* p =
        (RenderSettingProcess*)Unk_ProcessFromHandle(g_1a89190[i].m_pRec, g_1a89190[i].m_id);
    if (p == NULL || b == p->field_1200)
        return;
    p->field_1200 = b;
    p->ProcessUpdate();
}

// @func 0x00be1350
// +0x1200 of process i (false when it is not alive); nd-script-funcs.cpp calls it.
bool sub_0be1350(int i)
{
    RenderSettingProcess* p =
        (RenderSettingProcess*)Unk_ProcessFromHandle(g_1a89190[i]);
    if (p == NULL)
        return false;
    return p->field_1200;
}

// @func 0x00be13f0
// Name: DB 'RenderSettingProcess::~RenderSettingProcess' [string-evidence].  D0 0xbe1440.
// Releases the scratch buffer the process held.
// @func 0x00be1440 sym=_ZN20RenderSettingProcessD0Ev
RenderSettingProcess::~RenderSettingProcess()
{
    for (U32 i = 0; i < 2; ++i) {
        if (g_1a891b8.m_bufs[i] == field_45e0) {
            g_1a891b8.m_used[i] = false;
            break;
        }
    }
    field_45e0 = NULL;
}

// @func 0x00be14a0
// Init: base Init (result ignored), index from the spawn info, flags 0x40000 set and
// 0xa60000 cleared, Reset, the water detector reset, then the default block 0xe7a808ee of
// module 0x9ec73b22 into +0x2320 and +0x3430.  Returns 0.
I32 RenderSettingProcess::vf_60(Unk_ProcessSpawnInfo* pInfo)
{
    Process::vf_60(pInfo);
    field_c8 = ((Unk_SpawnInfo_14ed1f0*)pInfo)->field_80;
    m_flags = (m_flags & 0xff59ffff) | 0x40000;
    Reset();
    ((Unk_WaterDetector*)field_4550)->sub_0948780();
    field_45e0 = NULL;
    field_45e8 = 0;
    const void* p = sub_0bc4d50(0xe7a808ee, 0x9ec73b22, NULL);
    if (p) {
        memcpy(m_settings2, p, 0x1110);
        memcpy(m_settings3, p, 0x1110);
    }
    return 0;
}

// @func 0x00be15d0
U32 RenderSettingProcess::vf_80()
{
    return 0;
}

// Value of the spline tag `name` (StringId32 of the formatted name), 0 when absent.
static inline U32 Rs_SplineTag(const Unk_CatmullRom* pSpline, U32 index)
{
    char name[0x28];
    sub_06d42a0(name, "render-settings-%d", index);
    const StringId32 id = StringToStringId(name, true);
    StringId32 def = 0;
    const StringId32* pv = &def;
    const Unk_CatmullRomData* pData = pSpline->m_pData;
    if (pData) {
        const Unk_ParamEntry* e = sub_07a3700(id, pData->m_numTags, pData->m_tags);
        if (e)
            pv = sub_07a3830(e, &def);
    }
    return *pv;
}
static inline const char* Rs_RegionName(const Unk_Region* r)
{
    return r ? *(const char* const*)r : "(no region)";
}

// @func 0x00be15e0
// Render splines: for every region containing the position (grid id 0x89335b6e of every level)
// with a spline id (tag 0x9fbadca0) and a blend duration (g_1a89180, else the region's
// 0x93ec4f23, else 2.5), the spline's tags "render-settings-0" / "-1" name two settings that are
// loaded (sub_0be2210) and blended at the closest point's parameter into +0x1210; a new spline
// id restarts the blend from the current block.  The first usable region wins (true);
// lookup failures are printed with render option +0x474.  The debug line prints the fixed
// values 0, "", 1, "" (as in the image).
bool sub_0be15e0(RenderSettingProcess* p, const Unk_Vec4* pPos)
{
    U8 blockA[0x1110];
    U8 blockB[0x1110];
    char line[0x80];
    const U32 numLevels = Rs_NumLevels();
    for (U64 lv = 0; lv < numLevels; lv++) {
        const Unk_RsRegionList* pList =
            (const Unk_RsRegionList*)sub_0799dd0(Rs_Level(lv), pPos, 0x89335b6e);
        for (Unk_Region** pp = pList->m_pItems; pp != pList->m_pItems + pList->m_count; pp++) {
            Unk_Region* r = *pp;
            if (!sub_0807b90(r, pPos, NULL, false, false, NULL, 0.0f))
                continue;
            U32 splineId;
            if (sub_0806ee0(r, 0x9fbadca0)) {
                splineId = sub_0807170(r, 0x9fbadca0, 1).m_u32;
            } else {
                const Unk_ParamEntry* e = sub_0806410(r, 0x9fbadca0);
                splineId = e ? e->m_value.sid : 0;
            }
            float duration = g_1a89180;
            if (!(duration >= 0.0f)) {
                const Unk_ScriptLambda* pScript = sub_0806ee0(r, 0x93ec4f23);
                if (pScript) {
                    duration = EvalEx(pScript, 0, NULL).m_float;
                } else {
                    const Unk_ParamEntry* e = sub_0806410(r, 0x93ec4f23);
                    duration = e ? e->m_value.f : 2.5f;
                }
            }
            if (splineId == 0)
                continue;
            Unk_CatmullRom* pSpline = sub_07824a0(&g_1643670, splineId, 0);
            if (pSpline == NULL) {
                if (g_181a770[0x474]) {
                    sub_0c84610(4);
                    sub_0c84640("render-spline: can't find spline %s from '%s'\n", "", Rs_RegionName(r));
                }
                continue;
            }
            const float t = sub_0787b80(pSpline, pPos, -1, NULL);
            const U32 id0 = Rs_SplineTag(pSpline, 0);
            const U32 id1 = Rs_SplineTag(pSpline, 1);
            if (id0 == 0 || id1 == 0)
                continue;
            if (!sub_0be2210(p, blockA, id0, NULL) || !sub_0be2210(p, blockB, id1, NULL)) {
                if (g_181a770[0x474]) {
                    sub_0c84610(4);
                    sub_0c84640("render-spline: can't find %s from '%s'\n", "", Rs_RegionName(r));
                }
                continue;
            }
            if (splineId != p->field_cc) {
                p->field_d8 = p->field_cc == 0 ? p->field_d4 : g_1524a70.field_18->field_58;
                p->field_cc = splineId;
                memcpy(p->m_settings0, p->m_settings2, 0x1110);
            }
            sub_0be2550(p->m_settings1, blockA, blockB, t);
            const float f = sub_0be23a0(p, true, duration);
            if (g_181a770[0x474]) {
                sub_01316e0(line, "%d:%s -> %d:%s @ %.06f", 0, "", 1, "", (double)t);
                sub_0c84610(4);
                if (f == 1.0f)
                    sub_0c84640("render-spline: %s from '%s'\n", line, *(const char* const*)r);
                else
                    sub_0c84640("render-spline: %s blend @ %.02f from '%s'\n", line, (double)f,
                                *(const char* const*)r);
            }
            if (g_181a770[0x475])
                sub_0806ed0(r);
            return true;
        }
    }
    return false;
}

// @func 0x00be1ae0
// The render-settings region at the position: up to six regions containing it (grid id
// 0x89335b6e of every level) whose tag 0x9ec73b22 (script value or tag value) is neither 0 nor
// 0xf114b39d are kept ordered by priority (+0xc, descending); the first whose priority exceeds
// `maxPriority` or whose value is `current` is picked (the first one otherwise).  *ppRegion
// gets it and *pBlend g_1a89180, or when that is negative the region's 0x93ec4f23 (script,
// tag, else 2.5).  Returns its value, 0 when no region qualifies.  `p` is never read.
U32 sub_0be1ae0(RenderSettingProcess* p, const Unk_Vec4* pPos, U32 current, int32_t maxPriority,
                Unk_Region** ppRegion, float* pBlend)
{
    (void)p;
    Unk_RsRegionEntry entries[6];
    for (int k = 0; k < 6; k++)
        entries[k].m_pRegion = NULL;
    const U32 numLevels = Rs_NumLevels();
    if (numLevels == 0)
        return 0;
    int32_t count = 0;
    for (U64 lv = 0; lv < numLevels; lv++) {
        const Unk_RsRegionList* pList =
            (const Unk_RsRegionList*)sub_0799dd0(Rs_Level(lv), pPos, 0x89335b6e);
        for (Unk_Region** pp = pList->m_pItems; pp != pList->m_pItems + pList->m_count; pp++) {
            if (count > 5)
                goto pick;
            Unk_Region* r = *pp;
            if (!sub_0807b90(r, pPos, NULL, false, false, NULL, 0.0f))
                continue;
            U32 v;
            if (sub_0806ee0(r, 0x9ec73b22)) {
                v = sub_0807170(r, 0x9ec73b22, 1).m_u32;
            } else {
                const Unk_ParamEntry* e = sub_0806410(r, 0x9ec73b22);
                if (e == NULL)
                    continue;
                v = e->m_value.sid;
            }
            if (v == 0xf114b39d || v == 0)
                continue;
            Rs_InsertRegion(entries, &count, r, v);
        }
    }
    if (count <= 0)
        return 0;
pick:
    int64_t k = 0;
    for (int64_t i = 0; i < count; i++) {
        if (Rs_Priority(entries[i].m_pRegion) > maxPriority || entries[i].m_value == current) {
            k = i;
            break;
        }
    }
    Unk_Region* r = entries[(int32_t)k].m_pRegion;
    float blend = g_1a89180;
    if (!(blend >= 0.0f)) {
        const Unk_ScriptLambda* pScript = sub_0806ee0(r, 0x93ec4f23);
        if (pScript) {
            blend = EvalEx(pScript, 0, NULL).m_float;
        } else {
            const Unk_ParamEntry* e = sub_0806410(r, 0x93ec4f23);
            blend = e ? e->m_value.f : 2.5f;
        }
    }
    *ppRegion = r;
    *pBlend = blend;
    return entries[(int32_t)k].m_value;
}

// @func 0x00be1f00
// As sub_0be1ae0 for tag 0xbc214ef (only 0 is skipped): the value of the highest-priority
// region (its region in *ppRegion), 0 when none.  `p` is never read.
U32 sub_0be1f00(RenderSettingProcess* p, const Unk_Vec4* pPos, Unk_Region** ppRegion)
{
    (void)p;
    Unk_RsRegionEntry entries[6];
    for (int k = 0; k < 6; k++)
        entries[k].m_pRegion = NULL;
    const U32 numLevels = Rs_NumLevels();
    if (numLevels == 0)
        return 0;
    int32_t count = 0;
    for (U64 lv = 0; lv < numLevels; lv++) {
        const Unk_RsRegionList* pList =
            (const Unk_RsRegionList*)sub_0799dd0(Rs_Level(lv), pPos, 0x89335b6e);
        for (Unk_Region** pp = pList->m_pItems; pp != pList->m_pItems + pList->m_count; pp++) {
            if (count > 5)
                goto pick;
            Unk_Region* r = *pp;
            if (!sub_0807b90(r, pPos, NULL, false, false, NULL, 0.0f))
                continue;
            U32 v;
            if (sub_0806ee0(r, 0xbc214ef)) {
                v = sub_0807170(r, 0xbc214ef, 1).m_u32;
            } else {
                const Unk_ParamEntry* e = sub_0806410(r, 0xbc214ef);
                if (e == NULL)
                    continue;
                v = e->m_value.sid;
            }
            if (v == 0)
                continue;
            Rs_InsertRegion(entries, &count, r, v);
        }
    }
    if (count <= 0)
        return 0;
pick:
    *ppRegion = entries[0].m_pRegion;
    return entries[0].m_value;
}

// @func 0x00be2210
// Loads the settings `id` into pOut: a variant (DC modules 0xfcdeaa5a / 0x4bd6aa97; its block,
// then its script) or a plain settings symbol; *pKind gets 'render-variant' or
// 'render-setting'.  Unless sub_0aebc30 or the render options +0x484 / +0x6a0 say otherwise,
// the script of a mode variant runs on the block too: with sub_0aebbc0, +0x4540 (default
// 0x107c264b; 0x9073a0e2 while +0xcc is 0x47933d3c), otherwise +0x4544 (default 0x6232ff2b).
// That script is run without a NULL test.  False when the block is missing.
bool sub_0be2210(RenderSettingProcess* p, void* pOut, U32 id, const char** pKind)
{
    const Unk_RsVariantDef* pDef = (const Unk_RsVariantDef*)Rs_FindVariant(id);
    const void* pSrc;
    bool isVariant;
    if (pDef) {
        if (pKind)
            *pKind = "render-variant";
        pSrc = LookupPointerOrDefault(pDef->m_settingId, NULL);
        isVariant = true;
    } else {
        if (pKind)
            *pKind = "render-setting";
        pSrc = LookupPointerOrDefault(id, NULL);
        isVariant = false;
    }
    if (pSrc == NULL)
        return false;
    memcpy(pOut, pSrc, 0x1110);
    Unk_ScriptValue arg;
    arg.m_ptr = pOut;
    if (isVariant && pDef->m_pScript)
        EvalEx(pDef->m_pScript, 1, &arg);
    const Unk_RenderOptions* pOpt = (const Unk_RenderOptions*)g_181a770;
    const bool m = sub_0aebc30(pOpt);
    if (g_181a770[0x484] || g_181a770[0x6a0] || m)
        return true;
    U32 modeId;
    if (sub_0aebbc0(pOpt)) {
        const U32 v = p->field_4540 ? p->field_4540 : 0x107c264b;
        modeId = p->field_cc == 0x47933d3c ? 0x9073a0e2 : v;
    } else {
        modeId = p->field_4544 ? p->field_4544 : 0x6232ff2b;
    }
    const Unk_RsVariantDef* pMode = (const Unk_RsVariantDef*)Rs_FindVariant(modeId);
    if (pMode)
        EvalEx(pMode->m_pScript, 1, &arg);
    return true;
}

// @func 0x00be23a0
// Advances the blend: factor = clamp((frame - +0xd8) / 300 / duration, 0, 1) (1 without a
// duration).  At 1 (and not `force`) the target +0x1210 becomes current (+0xf0 and +0x2320)
// unless that was already done (+0xe8 == 1); otherwise +0x2320 = blend of +0xf0 and +0x1210
// (sub_0be2550); either way the dword +0x1104 of +0xf0 and +0x2320 is cleared.  Then the block
// is applied (render option +0x473: the fast path through PrepareFastFloatRenderSettings and
// sub_0bd1af0 / sub_0bd2f10; else sub_0bdec70) and +0xe8 keeps the factor, which is returned
// (xmm0 at every ret; 0xbe15e0 reads it).
float sub_0be23a0(RenderSettingProcess* p, bool force, float duration)
{
    p->field_45ec = false;
    float f;
    if (duration > 0.0f) {
        f = (float)(g_1524a70.field_18->field_58 - p->field_d8) / 300.0f / duration;
        f = f > 0.0f ? f : 0.0f;
        f = f < 1.0f ? f : 1.0f;
        f = f + (1.0f - f) * 0.0f;   // (as in the image)
    } else {
        f = 1.0f;
    }
    if (f == 1.0f && !force) {
        if (p->field_e8 == 1.0f)
            goto apply;
        memcpy(p->m_settings0, p->m_settings2, 0x1110);
        memcpy(p->m_settings2, p->m_settings1, 0x1110);
    } else {
        sub_0be2550(p->m_settings2, p->m_settings0, p->m_settings1, f);
    }
    *(U32*)(p->m_settings0 + 0x1104) = 0;
    *(U32*)(p->m_settings2 + 0x1104) = 0;
apply:
    if (!g_181a770[0x473]) {
        p->field_45e8 = 0;
        sub_0bdec70(p->field_c8, p);
    } else {
        if (p->field_45e8 == 0) {
            PrepareFastFloatRenderSettings(p);
            if (p->field_45e8 == 0) {
                sub_0bd2f10(p->field_c8, p->m_settings2, 10, p, 1.0f);
                p->field_e8 = f;
                return f;
            }
        }
        sub_0bd1af0(p->field_c8, p->m_settings2, 10, p, p->field_45e0, p->field_45e8, 1.0f);
    }
    p->field_e8 = f;
    return f;
}

static const char kRenderSettingProcessName[] = "RenderSettingProcess";

// Field kinds of sub_0be2550 (all inlined there, branch-free): a 4-byte field taken from `b` only
// at t == 1 (cmovne/cmovp, so NaN keeps `a`), and an int lerped through float and truncated.
static inline void Rs_Sel4(U8* o, const U8* a, const U8* b, U32 off, bool sel)
{
    *(U32*)(o + off) = sel ? *(const U32*)(b + off) : *(const U32*)(a + off);
}
static inline void Rs_LerpI(U8* o, const U8* a, const U8* b, U32 off, float t)
{
    *(I32*)(o + off) = (I32)((float)*(const I32*)(a + off) * (1.0f - t) + (float)*(const I32*)(b + off) * t);
}
// One float group of sub_0be2550: out = a * (1 - t) + b * t, no skip rule.
static void Rs_LerpGroup(U8* o, const U8* a, const U8* b, U32 groupOff, const Unk_RsGroupDef* pDef, float t)
{
    const float s = 1.0f - t;
    for (U64 k = 0; k < pDef->m_fields->m_count; ++k) {
        const I64 off = groupOff + pDef->m_fields->m_items[k]->m_offset;
        *(float*)(o + off) = s * *(const float*)(a + off) + t * *(const float*)(b + off);
    }
}

// @func 0x00be2550
// Blends two settings blocks into `pOut` (sub_0be15e0, sub_0be23a0): every float of the DC groups
// (definitions and offsets as in sub_0bce930, shared-definition runs skipped whole when empty) is
// lerped by `t`; 17 int fields are lerped and truncated; the other 76 plain fields come from `b` at
// t == 1, else from `a`.  The pair +0xb44 is resolved: t == 0 -> a's, t == 1 -> b's (+0xb4c = 0),
// else a's in +0xb44, b's in +0xb48 and t in +0xb4c.  Then sub_0b9ac70(&g_1a7b050, ...) as a tail
// call.  Nothing without the definitions.  Original behaviour: the singles +0x3f0 +0x410 +0x41c
// +0x420 +0x424 +0xe78 +0xe80 +0xf34 +0x1000 that sub_0bd1af0 sets are not written here.  The
// stores are emitted in offset order (the original interleaves them; the callers pass distinct
// blocks).
void sub_0be2550(void* pOut, const void* pA, const void* pB, float t)
{
    const Unk_RsGroupDef* const* defs =
        (const Unk_RsGroupDef* const*)sub_0bc4d50(0x45713b76, 0x9ec73b22, NULL);
    if (defs == NULL)
        return;
    U8* o = (U8*)pOut;
    const U8* a = (const U8*)pA;
    const U8* b = (const U8*)pB;
    static const struct { U8 def; U16 off; } kGroups[] = {
        {0, 0x0}, {1, 0x320}, {2, 0x480}, {3, 0x550}, {4, 0x600}, {5, 0x6a0}, {2, 0x7e0}, {6, 0x8b0},
    };
    for (U32 g = 0; g < sizeof(kGroups) / sizeof(kGroups[0]); ++g)
        Rs_LerpGroup(o, a, b, kGroups[g].off, defs[kGroups[g].def], t);
    if (defs[16]->m_fields->m_count != 0) {
        for (U32 g = 0; g < 15; ++g)
            Rs_LerpGroup(o, a, b, 0x8f0 + g * 0x20, defs[16], t);
    }
    static const struct { U8 def; U16 off; } kGroups2[] = {
        {7, 0xad0}, {8, 0xb30}, {9, 0xbe0}, {10, 0xe60}, {11, 0xf20}, {12, 0xfa0}, {13, 0x1000}, {14, 0x1030},
    };
    for (U32 g = 0; g < sizeof(kGroups2) / sizeof(kGroups2[0]); ++g)
        Rs_LerpGroup(o, a, b, kGroups2[g].off, defs[kGroups2[g].def], t);
    if (defs[15]->m_fields->m_count != 0) {
        Rs_LerpGroup(o, a, b, 0x0, defs[15], t);
        Rs_LerpGroup(o, a, b, 0x50, defs[15], t);
        Rs_LerpGroup(o, a, b, 0xa0, defs[15], t);
    }
    if (defs[17]->m_fields->m_count != 0) {
        Rs_LerpGroup(o, a, b, 0x720, defs[17], t);
        Rs_LerpGroup(o, a, b, 0x780, defs[17], t);
    }

    const bool sel = t == 1.0f;
    Rs_Sel4(o, a, b, 0x30, sel);
    Rs_Sel4(o, a, b, 0x80, sel);
    Rs_Sel4(o, a, b, 0xd0, sel);
    o[0x170] = sel ? b[0x170] : a[0x170];
    o[0x1a4] = sel ? b[0x1a4] : a[0x1a4];
    o[0x1c0] = sel ? b[0x1c0] : a[0x1c0];
    o[0x1cc] = sel ? b[0x1cc] : a[0x1cc];
    Rs_LerpI(o, a, b, 0x1d8, t);
    o[0x1ec] = sel ? b[0x1ec] : a[0x1ec];
    o[0x1f8] = sel ? b[0x1f8] : a[0x1f8];
    o[0x200] = sel ? b[0x200] : a[0x200];
    o[0x214] = sel ? b[0x214] : a[0x214];
    o[0x215] = sel ? b[0x215] : a[0x215];
    o[0x216] = sel ? b[0x216] : a[0x216];
    o[0x217] = sel ? b[0x217] : a[0x217];
    o[0x220] = sel ? b[0x220] : a[0x220];
    o[0x228] = sel ? b[0x228] : a[0x228];
    o[0x234] = sel ? b[0x234] : a[0x234];
    o[0x244] = sel ? b[0x244] : a[0x244];
    o[0x245] = sel ? b[0x245] : a[0x245];
    o[0x246] = sel ? b[0x246] : a[0x246];
    o[0x247] = sel ? b[0x247] : a[0x247];
    o[0x24c] = sel ? b[0x24c] : a[0x24c];
    Rs_Sel4(o, a, b, 0x260, sel);
    Rs_Sel4(o, a, b, 0x264, sel);
    Rs_Sel4(o, a, b, 0x2cc, sel);
    Rs_Sel4(o, a, b, 0x2d0, sel);
    Rs_LerpI(o, a, b, 0x360, t);
    Rs_LerpI(o, a, b, 0x364, t);
    Rs_LerpI(o, a, b, 0x368, t);
    Rs_LerpI(o, a, b, 0x36c, t);
    Rs_LerpI(o, a, b, 0x38c, t);
    Rs_LerpI(o, a, b, 0x390, t);
    Rs_LerpI(o, a, b, 0x39c, t);
    Rs_LerpI(o, a, b, 0x3c8, t);
    o[0x470] = sel ? b[0x470] : a[0x470];
    Rs_LerpI(o, a, b, 0x478, t);
    Rs_LerpI(o, a, b, 0x47c, t);
    Rs_Sel4(o, a, b, 0x514, sel);
    Rs_Sel4(o, a, b, 0x530, sel);
    Rs_Sel4(o, a, b, 0x580, sel);
    Rs_Sel4(o, a, b, 0x584, sel);
    Rs_Sel4(o, a, b, 0x650, sel);
    Rs_Sel4(o, a, b, 0x654, sel);
    Rs_Sel4(o, a, b, 0x6e4, sel);
    o[0x70c] = sel ? b[0x70c] : a[0x70c];
    Rs_Sel4(o, a, b, 0xad0, sel);
    Rs_Sel4(o, a, b, 0xae8, sel);
    Rs_Sel4(o, a, b, 0xaf4, sel);
    o[0xb40] = sel ? b[0xb40] : a[0xb40];
    Rs_Sel4(o, a, b, 0xc8c, sel);
    Rs_Sel4(o, a, b, 0xdc4, sel);
    Rs_Sel4(o, a, b, 0xdc8, sel);
    Rs_Sel4(o, a, b, 0xdd0, sel);
    Rs_Sel4(o, a, b, 0xdec, sel);
    Rs_Sel4(o, a, b, 0xdf8, sel);
    Rs_LerpI(o, a, b, 0xdfc, t);
    o[0xe10] = sel ? b[0xe10] : a[0xe10];
    Rs_Sel4(o, a, b, 0xe60, sel);
    Rs_Sel4(o, a, b, 0xe6c, sel);
    Rs_Sel4(o, a, b, 0xe70, sel);
    Rs_Sel4(o, a, b, 0xe74, sel);
    Rs_LerpI(o, a, b, 0xe7c, t);
    Rs_LerpI(o, a, b, 0xe84, t);
    Rs_LerpI(o, a, b, 0xe88, t);
    Rs_LerpI(o, a, b, 0xe94, t);
    Rs_LerpI(o, a, b, 0xed8, t);
    Rs_Sel4(o, a, b, 0xee0, sel);
    Rs_Sel4(o, a, b, 0xf00, sel);
    Rs_Sel4(o, a, b, 0xf20, sel);
    Rs_Sel4(o, a, b, 0xf2c, sel);
    Rs_Sel4(o, a, b, 0xf30, sel);
    Rs_Sel4(o, a, b, 0xf38, sel);
    Rs_Sel4(o, a, b, 0xf3c, sel);
    Rs_Sel4(o, a, b, 0xf78, sel);
    Rs_Sel4(o, a, b, 0xf80, sel);
    Rs_Sel4(o, a, b, 0xf98, sel);
    Rs_Sel4(o, a, b, 0x1030, sel);
    Rs_Sel4(o, a, b, 0x103c, sel);
    Rs_Sel4(o, a, b, 0x1040, sel);
    Rs_Sel4(o, a, b, 0x1044, sel);
    Rs_Sel4(o, a, b, 0x1058, sel);
    Rs_Sel4(o, a, b, 0x10dc, sel);
    Rs_Sel4(o, a, b, 0x10e0, sel);
    Rs_Sel4(o, a, b, 0x10e4, sel);
    o[0x10e8] = sel ? b[0x10e8] : a[0x10e8];
    o[0x10e9] = sel ? b[0x10e9] : a[0x10e9];
    o[0x10ea] = sel ? b[0x10ea] : a[0x10ea];
    o[0x10eb] = sel ? b[0x10eb] : a[0x10eb];
    o[0x10ec] = sel ? b[0x10ec] : a[0x10ec];
    o[0x10ed] = sel ? b[0x10ed] : a[0x10ed];
    o[0x10ee] = sel ? b[0x10ee] : a[0x10ee];
    o[0x10ef] = sel ? b[0x10ef] : a[0x10ef];

    if (t == 0.0f) {
        *(U32*)(o + 0xb44) = *(const U32*)(a + 0xb44);
        *(U32*)(o + 0xb4c) = 0;
    } else if (t == 1.0f) {
        *(U32*)(o + 0xb44) = *(const U32*)(b + 0xb44);
        *(U32*)(o + 0xb4c) = 0;
    } else {
        *(U32*)(o + 0xb44) = *(const U32*)(a + 0xb44);
        *(U32*)(o + 0xb48) = *(const U32*)(b + 0xb44);
        *(float*)(o + 0xb4c) = t;
    }
    sub_0b9ac70(&g_1a7b050, pOut, pA, pB, t);
}

// @func 0x00be3b60 sym=_Z30PrepareFastFloatRenderSettingsP20RenderSettingProcess
// Takes one of the two g_1a891b8 buffers on first use (none when both are in use), then lists 36
// float groups of the block g_1a85e50 [field_c8] against the definitions of DC symbol 0x45713b76
// (module 0x9ec73b22) through sub_0bcd310 into that buffer, count in field_45e8.  Without the
// definitions or a buffer the count is 0.  Definition index -> block offset [V 0xbe3bdd..0xbe40bf]:
// 0 +0, 1 +0x320, 2 +0x480 / +0x7e0, 3 +0x550, 4 +0x600, 5 +0x6a0, 6 +0x8b0, 16 the fifteen
// 0x20-spaced groups +0x8f0..+0xab0, 7 +0xad0, 8 +0xb30, 9 +0xbe0, 10 +0xe60, 11 +0xf20, 12 +0xfa0,
// 13 +0x1000, 14 +0x1030, 15 +0 / +0x50 / +0xa0, 17 +0x720 / +0x780.
void PrepareFastFloatRenderSettings(RenderSettingProcess* p)
{
    if (p->field_45e0 == NULL) {
        void* pBuf = NULL;
        if (!g_1a891b8.m_used[0]) {
            g_1a891b8.m_used[0] = true;
            pBuf = g_1a891b8.m_bufs[0];
        } else if (!g_1a891b8.m_used[1]) {
            g_1a891b8.m_used[1] = true;
            pBuf = g_1a891b8.m_bufs[1];
        }
        p->field_45e0 = pBuf;
    }

    const void* const* defs = (const void* const*)sub_0bc4d50(0x45713b76, 0x9ec73b22, NULL);
    if (defs == NULL || p->field_45e0 == NULL) {
        p->field_45e8 = 0;
        return;
    }

    U8* b = g_1a85e50 + (int64_t)(I32)p->field_c8 * 0x1110;
    const Unk_FastFloatEntry table[0x24] = {
        {defs[0], b + 0x0, 0},     {defs[1], b + 0x320, 0},   {defs[2], b + 0x480, 0},
        {defs[3], b + 0x550, 0},   {defs[4], b + 0x600, 0},   {defs[5], b + 0x6a0, 0},
        {defs[2], b + 0x7e0, 0},   {defs[6], b + 0x8b0, 0},   {defs[16], b + 0x8f0, 0},
        {defs[16], b + 0x910, 0},  {defs[16], b + 0x930, 0},  {defs[16], b + 0x950, 0},
        {defs[16], b + 0x970, 0},  {defs[16], b + 0x990, 0},  {defs[16], b + 0x9b0, 0},
        {defs[16], b + 0x9d0, 0},  {defs[16], b + 0x9f0, 0},  {defs[16], b + 0xa10, 0},
        {defs[16], b + 0xa30, 0},  {defs[16], b + 0xa50, 0},  {defs[16], b + 0xa70, 0},
        {defs[16], b + 0xa90, 0},  {defs[16], b + 0xab0, 0},  {defs[7], b + 0xad0, 0},
        {defs[8], b + 0xb30, 0},   {defs[9], b + 0xbe0, 0},   {defs[10], b + 0xe60, 0},
        {defs[11], b + 0xf20, 0},  {defs[12], b + 0xfa0, 0},  {defs[13], b + 0x1000, 0},
        {defs[14], b + 0x1030, 0}, {defs[15], b + 0x0, 0},    {defs[15], b + 0x50, 0},
        {defs[15], b + 0xa0, 0},   {defs[17], b + 0x720, 0},  {defs[17], b + 0x780, 0},
    };
    sub_0bcd310(table, 0x24, p, p->field_45e0, &p->field_45e8);
    RECON_ASSERT(p->field_45e8 < 0x4b0,
                 "m_numFastFloatRenderSettings < RenderSettingsCache::kMaxSettingsCached",
                 "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/settings/render-settings.cpp",
                 "PrepareFastFloatRenderSettings", 0x795);
}

// @func 0x00be4130 sym=_GLOBAL__sub_I_render_settings.cpp
// INFERRED: the constructors of the globals inlined into the initialiser.
static void InitRenderSettingsGlobals()
{
    g_1a89188 = 0xe7a808ee;
    g_1a89190[0].m_pRec = NULL;
    g_1a89190[0].m_id = 0;
    g_1a89190[1].m_pRec = NULL;
    g_1a89190[1].m_id = 0;
    g_1a891b8.m_bufs[0] = NULL;
    g_1a891b8.m_bufs[1] = NULL;
    g_1a891b8.m_used[0] = false;
    g_1a891b8.m_used[1] = false;
    sub_0beb8e0(&g_1a891d0, (void*)kRenderSettingProcessName, StringToStringId(kRenderSettingProcessName, true),
                RenderSettingProcess_TypeFactory, 0x8000, 0);
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_1a891d0, g_1520448);
}
static struct Unk_Init1378 { Unk_Init1378() { InitRenderSettingsGlobals(); } } s_init1378;
