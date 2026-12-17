// Reconstruction of TU 1280 (0xaebfe0..0xaed848, 17 functions): the material "surfer" probe.
// Reconstruction by render-45.
//
// Path UNRESOLVED.  The TU has no .cpp path string; its only path string is the inlined header
// .\ndlib/render/interface/material-table.h (GetMaterial's 'index < m_numMaterials' assert).  It
// sits right after ndlib/render/dev/render-options.cpp (TU 1279) and before TU 1281 (no path);
// db/curated/tu_modules.csv gives ndlib/render (neighbour interpolation, low).  The file name stays
// tu_1280.cpp (src/unsorted/AGENTS.md).  INFERRED from the strings: a debug tool; the console
// command is 'surferCmd' [N] and the menu bool g_181db20 is labelled "Lock Surfer Probe (for
// debugging)" [N 0x8b6e55], so "surfer" appears in the type and global names below.
//
// What the code does [V]:
//   * sub_0aec220 (called each frame by PostRenderCameraFinalized with &g_181af80): while enabled
//     ('surferCmd start'), casts a 50 m ray along the camera's +z (unless the probe is locked) with
//     the mesh ray caster g_1a53a60; the callback (sub_0aec3a0 -> sub_0aecc50) records the hit
//     material's name, its second name and a "<mesh> level|actor<owner>" description.  On a
//     frame where the clock bit tested at +0x900 is set it looks the material up by name in every
//     loaded level and writes the first hit into the render debug options g_1526120 (+4 level slot,
//     +8 material index), then calls sub_0aee030; otherwise it prints "Couldn't find material".
//   * 'surferCmd patchparamN <material> <param> v1..vN' (N = 1..4) queues a parameter patch (32 at
//     most, g_181b220); sub_0aed220 (called by RenderFrameJob) applies the queued patches to every
//     material of that name and empties the queue.
//   * 'surferCmd teleportmanualcam x y z dx dy dz' places the manual camera; 'teleportplayer'
//     sends event 0x2257d603 with a BoundFrame to the screen-0 player process.
//
// The first two functions are the per-TU ndlib helper pair (code hashes 067a7c8b... and
// 0f68aaf4..., src/include/unk/nd-tu-statics.h).
//
// The material lookups use the level manager's two level lists (+0x48 and +0x58, each
// {count, Level**}) and the Level fields +0x118 (pool slot) and +0x178 (material table); these are
// read through byte offsets because unk/level.h does not type them.  Several functions take a
// first argument they never read (probe methods whose `this` is unused [I]); it is kept.
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>

#include "unk/simd-vec.h"
#include "unk/bound-frame.h"   // Locator, Unk_Binding, BoundFrame, UnkQ_Rotate
#include "unk/startup.h"       // g_1524a70, sub_0c84a70
#include "unk/process.h"       // Process, GetContextProcess, Unk_BoxedValue, sub_0a71ca0
#include "unk/level.h"         // Level, Unk_LevelMgr, Unk_GameIface, sub_079bb70
#include "unk/ndlib-util.h"    // Unk_MaterialTable, sub_0becb40
#include "unk/ndlib-io.h"      // sub_09ada40, Unk_CmdHandler
#include "unk/camera.h"        // g_172db10, sub_0748060
#include "unk/render.h"        // render-45 section; sub_0afda20, sub_0afda50, sub_0b5c9f0, g_1a53a60, g_1526120
#include "unk/assert.h"        // RECON_ASSERT
#include "unk/nd-tu-statics.h"

// ---------------------------------------------------------------------------
// Types and globals of this TU
// ---------------------------------------------------------------------------

// The probe object g_181af80 (0x25c bytes: the next global starts at 0x181b1dc).  Offsets [V];
// roles [I] from the strings written into them.
struct Unk_SurferProbe
{
    bool     m_valid;            // +0x000 [V] the last cast hit a material
    char     m_name[0xc0];       // +0x001 [V] material name (selectedInGame %s)
    char     m_desc[0xc0];       // +0x0c1 [V] "%s %s<%s>" description
    char     m_name2[0xc0];      // +0x181 [V] sub_0b6be80 of the material
    uint8_t  pad_241[3];
    uint32_t m_244;              // +0x244 [V] material +0x68
    uint32_t m_248[3];           // +0x248 [V] zeroed by the constructor only
    uint8_t  m_254;              // +0x254 [V] zeroed by the constructor only
    uint8_t  pad_255[3];
    uint32_t m_258;              // +0x258 [V] clock frame (+0x130) when the name was sent; 0 on change

    Unk_SurferProbe();           // 0xaec1e0
};

// A queued parameter patch (0x148 bytes, 32 of them at 0x181b220) [V 0xaecbaf..0xaecc02].
struct Unk_SurferPatch
{
    char    m_material[0x80];    // +0x000 [V]
    char    m_param[0x80];       // +0x080 [V]
    float   m_values[16];        // +0x100 [V] capacity from the record size [I]
    int32_t m_numValues;         // +0x140 [V]
    bool    m_flag;              // +0x144 [V] true from the console command
    uint8_t pad_145[3];
};

// Material hits of a name lookup (sub_0aed630): at most 128 [V cmp 0x7f].  0x404 bytes.
struct Unk_SurferHits
{
    int32_t m_count;
    struct
    {
        uint32_t m_levelSlot;    // Level +0x118: index in the level manager's pool [V 0xaed337]
        uint32_t m_index;        // material index in the level's material table
    } m_hits[128];
};

// A level list of the level manager: {count, Level**} at +0x48 and at +0x58 [V 0xaed677, 0xaed68a].
struct Unk_SurferLevelList
{
    uint32_t m_count;
    uint32_t pad_04;
    Level**  m_ppLevels;
};

// View of the mesh ray caster's result as read by sub_0aecc50 (meshraycaster.cpp, TU 1325, keeps
// the real type).  Offsets [V]; roles [I] from the "level" / "actor" strings.
struct Unk_SurferCastResult
{
    const uint8_t*             m_pLevel;    // +0x00 [V] name pointer at +0x108 ("level")
    const uint8_t*             m_pActor;    // +0x08 [V] +0x190 -> +0x28 name ("actor")
    const Unk_NgenMeshView108* m_pMesh;     // +0x10 [V] passed to sub_0b75b80
    const uint8_t*             m_pSubMesh;  // +0x18 [V] material at +0x38
};

// User block handed to the ray caster: it copies 0x90 bytes [render.h note on sub_0b5c9f0]; only
// the first qword is written [V 0xaec33d].
struct Unk_SurferCastUser
{
    Unk_SurferProbe* m_pProbe;
    uint8_t          pad_08[0x88];
};

Unk_SurferProbe g_181af80;               // 0x181af80
bool            g_181b1dc;               // 0x181b1dc enabled ('start' / 'stop') [V]
uint8_t         g_181b1e0;               // 0x181b1e0 command record argument (not read) [V]
Unk_Vec4        g_181b1f0;               // 0x181b1f0 ray start [V]
Unk_Vec4        g_181b200;               // 0x181b200 ray end [V]
int32_t         g_181b210;               // 0x181b210 queued patches [V]
Unk_SurferPatch g_181b220[32];           // 0x181b220 [V]

static inline Unk_SurferLevelList* Surfer_LevelList(uint32_t offset)
{
    return (Unk_SurferLevelList*)((uint8_t*)Unk_GetLevelMgr() + offset);
}

static inline const Unk_MaterialTable* Surfer_MaterialTable(const Level* pLevel)
{
    return *(const Unk_MaterialTable* const*)((const uint8_t*)pLevel + 0x178);   // [V 0xaed6b9]
}

// Inlined GetMaterial (material-table.h line 0xa6): entry `index`, 0x28 bytes each.
static inline void* const* Surfer_GetMaterial(const Unk_MaterialTable* pTable, uint32_t index)
{
    RECON_ASSERT(index < pTable->count, "index < m_numMaterials", ".\\ndlib/render/interface/material-table.h",
                 "GetMaterial", 0xa6);
    return (void* const*)((const uint8_t*)pTable->entries + (size_t)index * 0x28);
}

void sub_0aed630(Unk_SurferHits* pHits, const char* name, const Unk_SurferLevelList* pList);
bool sub_0aece10(Unk_SurferHits* pHits, const char* name);
void sub_0aec3b0(Unk_SurferProbe* pThis);
void sub_0aec3a0(void* pResult, void* pUser);
void sub_0aecc50(Unk_SurferProbe* pThis, const Unk_SurferCastResult* pResult);
bool sub_0aecb80(Unk_SurferProbe* pThis, const char* material, const char* param, const char* const* values,
                 int32_t numValues, bool flag);
bool sub_0aece60(Unk_SurferProbe* pThis, const char* material, const char* param, const float* values,
                 int32_t numValues, bool flag);
void sub_0aec490(Unk_SurferProbe* pThis, int32_t argc, const char* const* argv);

// @func 0x00aebfe0 sym=_ZL11sub_0aebfe0PcmPKcz
// @func 0x00aec0a0 sym=_ZL11sub_0aec0a0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0aebfe0, sub_0aec0a0)

// @func 0x00aec1c0
// 'surferCmd' console handler: forwards to the probe [V].
static void cmd_surferCmd(int32_t argc, const char* const* argv)
{
    sub_0aec490(&g_181af80, argc, argv);
}

// @func 0x00aec1e0 sym=_ZN15Unk_SurferProbeC2Ev
Unk_SurferProbe::Unk_SurferProbe()
{
    m_valid = false;
    m_name[0] = 0;
    m_desc[0] = 0;
    m_name2[0] = 0;
    m_258 = 0;
    m_244 = 0;
    m_248[0] = 0;
    m_248[1] = 0;
    m_248[2] = 0;
    m_254 = 0;
}

// @func 0x00aec220
// Per frame.  The two ray ends are the camera locator applied to (0,0,0) and (0,0,50) [V rodata
// 0x1171640 / 0x1171650 hold the halves of the cross products]; they are kept while the probe is
// locked (g_181db20).
void sub_0aec220(Unk_SurferProbe* pThis)
{
    if (!g_181b1dc)
        return;

    if (!g_181db20) {
        const Locator& cam = g_172db10[0].m_loc;
        g_181b1f0 = _mm_add_ps(cam.m_pos.m, UnkQ_Rotate(cam.m_rot.m, _mm_setzero_ps()));
        g_181b200 = _mm_add_ps(cam.m_pos.m, UnkQ_Rotate(cam.m_rot.m, _mm_setr_ps(0.0f, 0.0f, 50.0f, 0.0f)));
    }

    Unk_SurferCastUser user;
    user.m_pProbe = pThis;
    sub_0b5c9f0(g_1a53a60, &g_181b1f0, &g_181b200, 0x3f, 0xd, 0,
                sub_0aec3a0, &user);

    if (!pThis->m_valid)
        return;
    // UNRESOLVED: g_1524a70 +0x20 -> +0x20 must be NULL and the timing block's byte +0x900 must
    // have bit 5 set [V 0xaec365..0xaec374]; roles unknown.
    if (*(void* const*)((const uint8_t*)g_1524a70.field_20 + 0x20) != NULL)
        return;
    const uint8_t* pTiming = (const uint8_t*)g_1524a70.field_18;
    if (!(pTiming[0x900] & 0x20))
        return;
    pThis->m_258 = *(const uint32_t*)(pTiming + 0x130);   // field_120.m_frame [I]
    sub_0aec3b0(pThis);
}

// @func 0x00aec3a0
// Ray-cast callback (Unk_CastCallback): the user block starts with the probe [V].
void sub_0aec3a0(void* pResult, void* pUser)
{
    sub_0aecc50(((Unk_SurferCastUser*)pUser)->m_pProbe, (const Unk_SurferCastResult*)pResult);
}

// @func 0x00aec3b0
// Sends the selected material's name and, when it is found in a loaded level, selects it in the
// render debug options (g_1526120 +4 level slot, +8 material index) [V].
void sub_0aec3b0(Unk_SurferProbe* pThis)
{
    char text[0xe0];
    snprintf(text, sizeof(text), "selectedInGame %s", pThis->m_name);
    text[sizeof(text) - 1] = 0;
    sub_09b01a0(0, text);

    Unk_SurferHits hits;
    if (sub_0aece10(&hits, pThis->m_name)) {   // inlined [V 0xaec405..0xaec439]
        *(uint32_t*)(g_1526120 + 4) = hits.m_hits[0].m_levelSlot;
        *(uint32_t*)(g_1526120 + 8) = hits.m_hits[0].m_index;
        sub_0aee030();
    } else {
        MsgSetThreadChannel(6);
        sub_0c84a70("Couldn't find material '%s'\n", pThis->m_name);
    }
}

// @func 0x00aec490
// 'surferCmd' arguments [V].  The string compares are an inlined case-insensitive compare
// (ASCII 'A'..'Z' folded with +0x20); written with strncasecmp / strcasecmp.
void sub_0aec490(Unk_SurferProbe* pThis, int32_t argc, const char* const* argv)
{
    const char* cmd = argv[1];
    if (strncasecmp(cmd, "patchparam", 10) == 0) {
        // patchparam1 .. patchparam4: argv[2] material, argv[3] parameter, then N values.
        int32_t c = cmd[10];
        if (c >= '1' && c <= '4' && (uint32_t)(c - '0' + 4) <= (uint32_t)argc)
            sub_0aecb80(pThis, argv[2], argv[3], argv + 4, c - '0', true);   // inlined [V 0xaec563]
    } else if (strcasecmp(cmd, "stop") == 0) {
        g_181b1dc = false;
    } else if (strcasecmp(cmd, "start") == 0) {
        g_181b1dc = true;
    } else if (strcasecmp(cmd, "teleportmanualcam") == 0 && argc >= 8) {
        float x = (float)sub_0d0c320(argv[2]);
        float y = (float)sub_0d0c320(argv[3]);
        float z = (float)sub_0d0c320(argv[4]);
        float dx = (float)sub_0d0c320(argv[5]);
        float dy = (float)sub_0d0c320(argv[6]);
        float dz = (float)sub_0d0c320(argv[7]);
        // [V] the w lanes are filled with the y value (vinsertps 0x30 of y); the source most likely
        // built points from three floats with w unspecified.
        Unk_Vec4 dir(_mm_setr_ps(dx, dy, dz, dy));
        Unk_Vec4 up(_mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f));   // rodata 0x1171660 [V]
        Unk_Vec4 rot = sub_0c6e230(dir, up, true);
        Unk_Vec4 posAndRot[2];
        posAndRot[0] = _mm_setr_ps(x, y, z, y);
        posAndRot[1] = rot;
        sub_074a570(sub_0748060(0), posAndRot);
    } else if (strcasecmp(cmd, "teleportplayer") == 0 && argc >= 8 && g_1524a70.field_00 != NULL) {
        float x = (float)sub_0d0c320(argv[2]);
        float y = (float)sub_0d0c320(argv[3]);
        float z = (float)sub_0d0c320(argv[4]);
        float dx = (float)sub_0d0c320(argv[5]);
        float dy = (float)sub_0d0c320(argv[6]);
        float dz = (float)sub_0d0c320(argv[7]);
        Unk_Vec4 dir(_mm_setr_ps(dx, dy, dz, dy));   // w = y as above [V]
        Unk_Vec4 up(_mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f));
        Unk_Vec4 rot = sub_0c6e230(dir, up, true);
        Locator loc(_mm_setr_ps(x, y, z, y), rot.m);
        Unk_Binding binding;
        BoundFrame frame(loc, binding);

        Process* pPlayer = g_1524a70.field_00->vf_60(0);
        if (pPlayer == NULL)
            return;
        Process* pCtx = GetContextProcess();
        Unk_ProcessHandleRec* pSenderRec = NULL;
        U32 senderPid = 0;
        if (pCtx != NULL) {
            pSenderRec = pCtx->m_pHandle;
            senderPid = pCtx->field_8c;
        }
        Unk_BoxedValue p0, p1, p2, p3, ret;
        p0.m_type = 0xd;   // boxed pointer [V 0xaecacb]
        sub_0becb40((void**)&p0.m_value, &frame);
        p1.m_value = 0; p1.m_type = 0;
        p2.m_value = 0; p2.m_type = 0;
        p3.m_value = 0; p3.m_type = 0;
        // UNRESOLVED: the name of event 0x2257d603.
        sub_0a71ca0(&ret, pSenderRec, senderPid, 0x2257d603, pPlayer->m_pHandle, pPlayer->field_8c,
                    &p0, &p1, &p2, &p3);
    }
}

// @func 0x00aecb80
// Queues a parameter patch; false when the 32 slots are used.  numValues is not bounded against
// the 16-float record (original behaviour; the console passes at most 4).
bool sub_0aecb80(Unk_SurferProbe* pThis, const char* material, const char* param, const char* const* values,
                 int32_t numValues, bool flag)
{
    if (g_181b210 > 0x1f)
        return false;
    Unk_SurferPatch& patch = g_181b220[g_181b210++];
    strncpy(patch.m_material, material, 0x80);
    strncpy(patch.m_param, param, 0x80);
    patch.m_numValues = numValues;
    patch.m_flag = flag;
    for (int32_t i = 0; i < numValues; ++i)
        patch.m_values[i] = (float)sub_0d0c320(values[i]);
    return true;
}

// @func 0x00aecc50
// Ray-cast result: records the hit material's names and a description; a new name resets m_258.
void sub_0aecc50(Unk_SurferProbe* pThis, const Unk_SurferCastResult* pResult)
{
    // The buffers are 0x100 bytes apart in the frame [V 0xaecc6f..0xaecc7d], but only 0xc0 bytes
    // of each are used (size 0xc0, terminator at +0xbf) [V 0xaeccbc, 0xaecce1, 0xaecd71].
    char name[0x100];
    char name2[0x100];
    char desc[0x100];
    pThis->m_valid = false;
    name[0] = 0;
    name2[0] = 0;
    desc[0] = 0;

    if (pResult->m_pSubMesh != NULL) {
        const Unk_NgenMaterial* pMat = *(const Unk_NgenMaterial* const*)(pResult->m_pSubMesh + 0x38);
        if (pMat != NULL) {
            pThis->m_valid = true;
            snprintf(name, 0xc0, "%s", (const char*)sub_0b6bdd0(pMat));
            name[0xc0 - 1] = 0;
            snprintf(name2, 0xc0, "%s", (const char*)sub_0b6be80(pMat));
            name2[0xc0 - 1] = 0;
            if (pResult->m_pMesh != NULL) {
                const char* owner;
                if (pResult->m_pLevel != NULL) {
                    owner = *(const char* const*)(pResult->m_pLevel + 0x108);
                } else {
                    owner = "";
                    if (pResult->m_pActor != NULL) {
                        const uint8_t* p = *(const uint8_t* const*)(pResult->m_pActor + 0x190);
                        if (p != NULL)
                            owner = *(const char* const*)(p + 0x28);
                    }
                }
                const char* meshName = (const char*)sub_0b75b80(pResult->m_pMesh);
                const char* kind = pResult->m_pLevel != NULL ? "level"
                                 : pResult->m_pActor != NULL ? "actor" : "";
                snprintf(desc, 0xc0, "%s %s<%s>", meshName, kind, owner);
                desc[0xc0 - 1] = 0;
                strncpy(pThis->m_desc, desc, 0xc0);
                pThis->m_desc[0xbf] = 0;
            }
            pThis->m_244 = pMat->m_68;
        }
    }

    if (strcasecmp(name, pThis->m_name) != 0) {
        pThis->m_258 = 0;
        strcpy(pThis->m_name, name);
        strcpy(pThis->m_name2, name2);
    }
}

// @func 0x00aece10
// Material hits of `name` in both level lists; true when there is at least one [V].
bool sub_0aece10(Unk_SurferHits* pHits, const char* name)
{
    pHits->m_count = 0;
    sub_0aed630(pHits, name, Surfer_LevelList(0x48));
    sub_0aed630(pHits, name, Surfer_LevelList(0x58));
    return pHits->m_count != 0;
}

// @func 0x00aece60
// Writes `values` into parameter `param` of every material named `material`; calls sub_0aee030
// when something matched and `flag` is set.  Returns whether a parameter matched.  Original
// behaviour kept: `found` is never reset, so after the first match sub_0aef500 runs for every
// later material as well.
bool sub_0aece60(Unk_SurferProbe* pThis, const char* material, const char* param, const float* values,
                 int32_t numValues, bool flag)
{
    Unk_SurferHits hits;
    sub_0aece10(&hits, material);   // inlined [V]
    if (hits.m_count <= 0)
        return false;

    bool found = false;
    Unk_MatParamSet set;
    for (int32_t h = 0; h < hits.m_count; ++h) {
        uint32_t slot = hits.m_hits[h].m_levelSlot;
        if (slot > 0x1ff)
            continue;
        const Level* pLevel = &Unk_GetLevelMgr()->m_pPool[slot];
        if (pLevel == NULL)
            continue;
        void* const* pEntry = Surfer_GetMaterial(Surfer_MaterialTable(pLevel), hits.m_hits[h].m_index);
        if (pEntry == NULL)
            continue;
        void* pMaterial = *pEntry;
        for (uint32_t j = 0; j < sub_0afda50((const uint32_t* const*)pEntry); ++j) {
            void* const* pParams = *(void* const* const*)((const uint8_t*)pMaterial + 8);
            sub_0aeeee0(&set, pMaterial, pParams != NULL ? pParams[j] : NULL);
            for (int32_t k = 0; k < set.m_numParams; ++k) {
                if (strcasecmp(param, set.m_params[k].m_name) == 0) {
                    found = true;
                    for (int32_t d = 0; d < set.m_params[k].m_numValues && d < numValues; ++d)
                        set.m_params[k].m_pValues[d] = values[d];
                }
            }
            if (found)
                sub_0aef500(&set);
        }
    }
    if (found && flag)
        sub_0aee030();
    return found;
}

// @func 0x00aed220
// Applies the queued patches and empties the queue (called by RenderFrameJob) [V].
void sub_0aed220(Unk_SurferProbe* pThis)
{
    for (int64_t i = 0; i < g_181b210; ++i) {
        Unk_SurferPatch& patch = g_181b220[i];
        sub_0aece60(pThis, patch.m_material, patch.m_param, patch.m_values, patch.m_numValues, patch.m_flag);
    }
    g_181b210 = 0;
}

// @func 0x00aed290
// Collects into pOut the value pointers of every parameter of the materials named `material`.
// Original behaviour kept: the parameter names are compared with `material`, not with the third
// argument, which is never read [V 0xaed440]; INFERRED that a parameter name was meant.  pOut's
// records are not bounded and its m_pMaterial is not written.  No callers in the image.
bool sub_0aed290(Unk_SurferProbe* pThis, const char* material, const char* param, Unk_MatParamSet* pOut)
{
    if (pOut == NULL)
        return false;
    pOut->m_numParams = 0;

    Unk_SurferHits hits;
    sub_0aece10(&hits, material);   // inlined [V]
    int32_t n = 0;
    if (hits.m_count <= 0)
        return false;

    bool any = false;
    Unk_MatParamSet set;
    for (int32_t h = 0; h < hits.m_count; ++h) {
        uint32_t slot = hits.m_hits[h].m_levelSlot;
        if (slot > 0x1ff)
            continue;
        const Level* pLevel = &Unk_GetLevelMgr()->m_pPool[slot];
        if (pLevel == NULL)
            continue;
        void* const* pEntry = Surfer_GetMaterial(Surfer_MaterialTable(pLevel), hits.m_hits[h].m_index);
        if (pEntry == NULL)
            continue;
        void* pMaterial = *pEntry;
        for (uint32_t j = 0; j < sub_0afda50((const uint32_t* const*)pEntry); ++j) {
            void* const* pParams = *(void* const* const*)((const uint8_t*)pMaterial + 8);
            sub_0aeeee0(&set, pMaterial, pParams != NULL ? pParams[j] : NULL);
            for (int32_t k = 0; k < set.m_numParams; ++k) {
                if (strcasecmp(material, set.m_params[k].m_name) == 0) {
                    pOut->m_params[n].m_pValues = set.m_params[k].m_pValues;
                    pOut->m_params[n].m_numValues = set.m_params[k].m_numValues;
                    ++n;
                    any = true;
                }
            }
        }
    }
    if (!any)
        return false;
    pOut->m_numParams = n;
    return true;
}

// @func 0x00aed540
// Writes `values` into every collected parameter of pSet, then commits it (sub_0aef500).  No
// callers in the image.
void sub_0aed540(Unk_SurferProbe* pThis, Unk_MatParamSet* pSet, const float* values)
{
    if (pSet == NULL)
        return;
    for (int64_t i = 0; i < pSet->m_numParams; ++i) {
        Unk_MatParam& p = pSet->m_params[i];
        for (int64_t d = 0; d < p.m_numValues; ++d)
            p.m_pValues[d] = values[d];
    }
    sub_0aef500(pSet);
}

// @func 0x00aed630
// Appends to pHits (128 at most) every material of the loaded levels of pList whose name, up to
// its last ':', equals `name` up to its last ':' (case-insensitive) [V].
void sub_0aed630(Unk_SurferHits* pHits, const char* name, const Unk_SurferLevelList* pList)
{
    const char* colon = strrchr(name, ':');
    int32_t len = colon != NULL ? (int32_t)(colon - name) : (int32_t)strlen(name);
    if (pList->m_count == 0)
        return;

    for (Level** pp = pList->m_ppLevels; pp != pList->m_ppLevels + pList->m_count; ++pp) {
        if (pHits->m_count > 0x7f)
            return;
        Level* pLevel = *pp;
        if (!sub_079bb70(pLevel))
            continue;
        const Unk_MaterialTable* pTable = Surfer_MaterialTable(pLevel);
        if (pTable == NULL || pTable->count == 0)
            continue;
        for (uint64_t j = 0; j < Surfer_MaterialTable(pLevel)->count; ++j) {
            if (pHits->m_count > 0x7f)
                break;
            void* const* pEntry = Surfer_GetMaterial(pTable, (uint32_t)j);
            const char* entryColon = strrchr((const char*)sub_0afda20(pEntry), ':');
            if (entryColon == NULL)
                continue;
            if (entryColon - (const char*)sub_0afda20(pEntry) != (int64_t)len)
                continue;
            if (strncasecmp(name, (const char*)sub_0afda20(pEntry), len) != 0)
                continue;
            pHits->m_hits[pHits->m_count].m_levelSlot = *(const uint32_t*)((const uint8_t*)pLevel + 0x118);
            pHits->m_hits[pHits->m_count].m_index = (uint32_t)j;
            ++pHits->m_count;
        }
    }
}

// @func 0x00aed7f0 sym=_GLOBAL__sub_I_tu_1280.cpp
// Static initialiser: constructs g_181af80 (constructor inlined) and registers 'surferCmd'
// (flag false) [V].
static struct Unk_Init1280
{
    Unk_Init1280()
    {
        sub_09ada40(&g_181b1e0, "surferCmd", (Unk_CmdHandler)cmd_surferCmd, NULL, false);
    }
} s_init1280;
