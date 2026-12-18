// t1ps4/src/game/player/player-base.cpp (TU 465, 0x4677c0..0x46f18d, 76 functions).
// Path from the assert strings ("c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/
// player-base.cpp").  Reconstruction by play-7.
//
// PlayerBase [N type record "PlayerBase", g_15dfea8, parent "Character"; vtable 0x14b6888]: the
// common base of NetCharacter and Player.  It owns the exposure-map requests and their bitmaps, the
// position history, the prop control, the net armor records, the dismemberment object, the facts
// dictionary and, in network games, the customised character look (13 slots of up to 5 meshes)
// that replaces the look of the spawn info.  Layout: unk/game-player.h.
//
// Names with image evidence: Init, InitCustomLook, SetAnimOverlayForCustomCharacter,
// InitializeDrawControl, SetupAttachSystem, CreateCustomLook, RemoveModel, CleanupForSetModel,
// InitForSetModel, QueueForModelSwap (assert function names; the last one is inlined);
// m_isCustomPlayer, m_pDownHealth, sm_numDeferredLookSwaps and several locals (assert texts).
//
// Slots whose placeholder prototype in unk/game-object.h does not carry the real return type
// (+0x258, +0x288, +0x500, +0x5c0) keep that prototype; the body says what rax /
// rdi really hold.
#include <stddef.h>
#include <stdint.h>
#include <math.h>

#include <string.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/simd-vec.h"
#include "unk/process.h"
#include "unk/process-handle.h"
#include "unk/bound-frame.h"
#include "unk/startup.h"          // g_156a480, g_156a488, g_1524a70, PushAllocator
#include "unk/corelib-memory.h"
#include "unk/script.h"           // LookupPointer, Unk_DcMap
#include "unk/save.h"             // sub_0810ac0, g_1647ac4
#include "unk/ndlib-util.h"       // looks, Unk_Bitmap2d128, BoxedValue
#include "unk/ndlib-fx.h"         // g_172e520, sub_0a360b0
#include "unk/render.h"           // IDrawControl, SetInstanceMaxDistanceMultiplier
#include "unk/anim-layer.h"
#include "unk/particle-ngen.h"    // sub_0a0c330
#include "unk/ndphys.h"
#include "unk/nav.h"
#include "unk/search-map.h"       // exposure map requests
#include "unk/ailib.h"            // g_161f5c0
#include "unk/ai-controller.h"    // sub_08693c0
#include "unk/game-object.h"
#include "unk/gamelib-script.h"
#include "unk/gamelib-player.h"
#include "unk/sfx-process.h"
#include "unk/common-audio.h"
#include "unk/facts.h"
#include "unk/game-ai.h"
#include "unk/game-net.h"
#include "unk/game-weapon.h"
#include "unk/game-interactable.h"
#include "unk/game-player.h"

#define PLAYER_BASE_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/player-base.cpp"
#define POTENTIAL_TARGETS_H "../../shared/src\\ailib/util/potential-targets.h"

#define UNK_VCALL(R, obj, off, ...) \
    ((R(*)(void*, ##__VA_ARGS__))((*(void***)(obj))[(off) / 8]))
#define UNK_AT(T, p, off) (*(T*)((U8*)(p) + (off)))

// Parameters of Unk_HealthIface::vf_10: the same record as in tu_0790.cpp (private there).
// INFERRED meanings; only the stores are [V].  Proposal: move the struct to unk/game-object.h.
struct Unk_HealthParams
{
    bool  m_b00;
    U8    pad_01[3];
    I32   field_04;
    I32   field_08;
    I32   field_0c;
    I32   field_10;
    I32   field_14;
    I32   field_18;
    float field_1c;
    float field_20;
    float field_24;
    float field_28;
    float field_2c;
    float field_30;
    float field_34;
    float field_38;
    I32   field_3c;
    I32   field_40;
    I32   field_44;
    float field_48;
    float field_4c;
};

// DC record 0xbd3bb3b9: the custom character types.
struct Unk_CustomVoice { U8 pad_00[0x10]; U32 m_id; U32 pad_14; };                 // 0x18 bytes [V 0x468aca]
struct Unk_CustomVoiceList { const Unk_CustomVoice* m_items; U32 m_numVoices; };   // [N 'm_numVoices']
struct Unk_CustomCharacter                                                         // 0x70 bytes [V]
{
    U8                         pad_00[0x38];
    const Unk_CustomVoiceList* m_voices;      // +0x38 [N]
    U8                         pad_40[0x28];
    I32                        field_68;      // +0x68 [V] 1: female overlays
    U32                        pad_6c;
};
struct Unk_CustomCharacterArray { I32 m_num; U32 pad_04; const Unk_CustomCharacter* m_items; };   // [N 'm_num']

// Type record of PlayerBase (registered by 0x46efc0).
U8 g_15dfea8[0x90];

// File data (.bss, filled by the static initialiser 0x46efc0).
static U32        g_15dfd60[4];        // 0, 0x96, 0x12c, 0x12c; not read in this TU (UNRESOLVED)
static U32        g_15dfd70;           // mesh id 0x4be86cbb, shown instead of PlayerBase::field_6e8
Unk_ProcessHandle g_15dfda0[16];       // queued model swaps
U32               g_15dfea0;           // [N 'sm_numDeferredLookSwaps'] entries of g_15dfda0

// INFERRED inline: handle of a process.
static inline Unk_ProcessHandle HandleOf(const Process* p)
{
    Unk_ProcessHandle h;
    h.m_pRec = p ? p->m_pHandle : NULL;
    h.m_id = p ? p->field_8c : 0;
    return h;
}

static inline IDrawControl* DrawControl(Process* p) { return (IDrawControl*)sub_07e0050(p); }

// INFERRED inline: armor piece of a look slot (compiled out of line as 0x46dd40).
static inline I32 ArmorOfSlot(U32 slot)
{
    if (slot == 0)
        return 1;
    return slot == 1 ? 0 : -1;
}

void Unk_PlayerCustomLook::Clear()
{
    m_voiceId = 0;
    memset(m_mesh, 0, 0x659);   // m_mesh .. m_hidden
    memset(m_tintId, 0, 0x75);  // m_tintId .. m_hasTint
    memset(m_e04, 0, 0x68);     // m_e04, m_propSetId
}

// Relocation of one pointer.
template <class T> static inline void RelocPtr(T*& p, I64 delta, uintptr_t lo, uintptr_t hi)
{
    char* q = (char*)p;
    if (q < (char*)hi && q >= (char*)lo && q)
        p = (T*)(q + delta);
}

// @func 0x004677c0
PlayerBase::PlayerBase()
    : field_5e8(NULL)
{
    m_facts.m_entries = NULL;
    m_facts.m_capacity = 0;
    m_facts.m_count = 0;
    m_hiddenMeshes[0] = 0;
    field_ff8.m_pRec = NULL;
    field_ff8.m_id = 0;
    field_574 = -1;
}

// Remaps a look id in single-player games: outside the story g_1647ac4, when both numbers of
// g_156aad0 are set, five DC records are searched for the id (two with the first number, three with
// the second) and the replacement list of the record that has it is indexed with that number.
// @func 0x00467890
U32 sub_0467890(U32 lookId)
{
    if (Unk_NetIsNetGame())
        return lookId;
    if (sub_0810ac0().m_value == g_1647ac4.m_value)
        return lookId;
    const I32 index08 = UNK_AT(I32, &g_156aad0, 0x08);
    const I32 index10 = UNK_AT(I32, &g_156aad0, 0x10);
    if ((index08 & index10) < 0)
        return lookId;

    struct Remap
    {
        U8                     pad_00[0x18];
        const Unk_DcList<U32>* m_from;   // +0x18
        U8                     pad_20[8];
        const Unk_DcList<U32>* m_to;     // +0x28
    };
    struct Table
    {
        U32 m_ids[5];
        Table()
        {
            m_ids[0] = 0x9cb6ad64;
            m_ids[1] = 0x711936af;
            m_ids[2] = 0x9e9df399;
            m_ids[3] = 0x5274e533;
            m_ids[4] = 0x1ffd08d4;
        }
    };
    static Table s_tables;   // 0x15dfd80

    for (I32 i = 0; i < 5; ++i) {
        const I32 index = i < 2 ? index08 : index10;
        if (index < 0)
            continue;
        const Remap* r = (const Remap*)LookupPointer(s_tables.m_ids[i]);
        I64 n = r->m_from->m_count;
        for (I64 j = 0; j < n; ++j) {
            if (r->m_from->m_items[j] == lookId) {
                if (index < r->m_to->m_count)
                    lookId = r->m_to->m_items[index];
                return lookId;
            }
        }
    }
    return lookId;
}

// Init [N assert function name].
// @func 0x00467a80
I32 PlayerBase::vf_60(Unk_ProcessSpawnInfo* pSpawnInfo)
{
    const Unk_SpawnInfo_14ed1f0* pInfo = (const Unk_SpawnInfo_14ed1f0*)pSpawnInfo;
    const Unk_PlayerSpawnArgs* pArgs = (const Unk_PlayerSpawnArgs*)pSpawnInfo->field_28;

    field_fe0 = NULL;
    field_6d8 = 0;
    m_pDismemberment = NULL;
    m_pDownHealth = NULL;
    m_5f0_2 = 1;
    field_604[0].m_frame = (I32)0xc0000000;
    field_604[1].m_frame = (I32)0xc0000000;
    field_604[2].m_frame = (I32)0xc0000000;
    field_640 = _mm_setzero_ps();
    field_650 = _mm_setzero_ps();
    field_620 = _mm_setzero_ps();
    field_630 = _mm_setzero_ps();
    field_660 = 0.5f;
    field_664 = 0.5f;
    field_668 = 0.5f;
    field_66c = 0.5f;

    if (!Unk_NetIsNetGame() || sub_03eb200(g_15d5d40)) {
        field_610[0] = sub_0851f80(&g_1678cb0, this);
        field_610[1] = sub_0851f80(&g_1678cb0, this);
        field_610[2] = sub_0851f80(&g_1678cb0, this);
        field_670[0] = (Unk_Bitmap2d128*)operator new(0x800);
        field_670[1] = (Unk_Bitmap2d128*)operator new(0x800);
        field_670[2] = (Unk_Bitmap2d128*)operator new(0x800);
        field_670[3] = (Unk_Bitmap2d128*)operator new(0x800);
        field_690 = (Unk_Bitmap2d128*)operator new(0x800);
        field_698 = new Unk_PositionHistory;
        sub_0bf8890(field_670[0]);
        sub_0bf8890(field_690);
        sub_0bf8890(field_670[1]);
        sub_0bf8890(field_670[2]);
        sub_0bf8890(field_670[3]);
    } else {
        field_610[0] = 0;
        field_610[1] = 0;
        field_610[2] = 0;
        field_670[0] = NULL;
        field_670[1] = NULL;
        field_670[2] = NULL;
        field_670[3] = NULL;
        field_690 = NULL;
        field_698 = NULL;
    }

    m_pendingLookId = 0;
    field_6e0 = false;
    field_5fc.m_frame = (I32)0xc0000000;
    field_600.m_frame = (I32)0xc0000000;
    *(NavPolyHandle*)&field_6b8 = NavPolyHandle(NULL);
    *(NavPolyHandle*)&field_6c0 = NavPolyHandle(NULL);
    field_6c8.m_frame = (I32)0xc0000000;
    m_lookId = pInfo->sub_0a6ecf0();
    m_isCustomPlayer = pArgs->field_30 & 1;
    m_menuLook = (pArgs->field_30 >> 1) & 1;
    field_fd8 = pArgs->field_2c;
    field_fd4 = pArgs->field_28;
    m_female = 0;
    m_numArmor = 0;
    m_pArmor = NULL;
    field_5f4.m_frame = (I32)0xc0000000;
    field_5f8.m_frame = (I32)0xc0000000;
    // As m_customLook.Clear(), but without the voice id [V 0x467d2d..0x467d6f].
    memset(m_customLook.m_mesh, 0, 0x659);
    memset(m_customLook.m_tintId, 0, 0x75);
    memset(m_customLook.m_e04, 0, 0x68);
    m_hasArmor[0] = false;
    m_hasArmor[1] = false;
    memset(&m_custom, 0, 0x2c);   // also the pad / voice dword at +0x728 [V 0x467d88: +0x70c..+0x72b]

    const U64 heapSize = Unk_NetIsNetGame() ? 0x30000 : 0x20000;
    m_pHeapMem = operator new[](heapSize);
    m_heap.sub_0c7ec20(m_pHeapMem, heapSize);

    if (Unk_NetIsNetGame()) {
        m_numArmor = 2;
        m_pArmor = new Unk_PlayerArmor[2];
        if (UNK_AT(I32, g_15d5d40, 0x57a8) == 3) {
            if (Unk_NetPlayerTracker* t = sub_03f4800(g_15d5d40, this))
                EquipAllNetArmor(t, this, true);
        }
    } else {
        m_pArmor = NULL;
        m_numArmor = 0;
    }

    if (m_isCustomPlayer) {
        field_140 = 0x17;
        m_custom = pArgs->m_custom;
        InitCustomLook();
    }

    field_fe0 = new Unk_GamePropCtrl;
    m_pDismemberment = NULL;
    if (Unk_NetIsNetGame())
        m_pDismemberment = new Unk_PlayerDismemberment(this, NULL);

    I32 rc = Character::vf_60(pSpawnInfo);
    if (rc > 0)
        return rc;

    void* pLegFix = sub_0a1b580();
    sub_0a1b630(pLegFix, sub_07dea90(this));
    if (m_isCustomPlayer)
        sub_0468af0();
    else
        sub_0bee180((Unk_NdGameObject*)this);
    field_fa0 = _mm_setzero_ps();
    field_fb0 = _mm_setzero_ps();
    field_5e8 = sub_04f0820();
    field_5e8->vf_00();
    field_fd0.m_frame = field_b0->m_frame;
    field_fc0 = m_boundFrame.GetLocatorWs().m_pos;

    // Flag bit 24 of +0x144: not on the team of the local player.  The second me-tracker call has the
    // same argument as the first one (two inlined uses).  pTracker is not tested.
    Unk_NetPlayerTracker* pTracker = sub_03f4800(g_15d5d40, this);
    Unk_NetPlayerTracker* pMe = GetMeNetPlayerTracker(g_15d5d40, 0);
    Unk_NetPlayerTracker* pMe2 = GetMeNetPlayerTracker(g_15d5d40, 0);
    if (pMe) {
        bool other;
        if (pMe2)
            other = pMe->field_214 != pMe2->field_214 || pTracker->field_214 != pMe->field_214;
        else
            other = pTracker->field_214 != pMe->field_214;
        if (other)
            field_144b[3] |= 1;
    }

    vf_928();

    m_pDownHealth = NULL;
    if (Unk_NetIsNetGame()) {
        m_pDownHealth = sub_07b21b0();
        RECON_ASSERT(m_pDownHealth, "m_pDownHealth", PLAYER_BASE_FILE, "Init", 0x175);
        if (m_pDownHealth) {
            Unk_HealthParams params;
            params.m_b00 = false;
            params.field_04 = 100;
            params.field_08 = 1;
            params.field_0c = 100;
            // field_10 (+0x10) is not written (stack garbage in the original).
            params.field_14 = 100;
            params.field_18 = 0;
            params.field_1c = 0.0f;
            params.field_20 = 0.0f;
            params.field_24 = 0.0f;
            params.field_28 = 0.0f;
            params.field_2c = 0.0f;
            params.field_30 = 100.0f;
            params.field_34 = 0.0f;
            params.field_38 = 0.0f;
            params.field_3c = 0;
            params.field_40 = 0;
            params.field_44 = 0;
            params.field_48 = 0.0f;
            params.field_4c = 0.0f;
            if (const I32* pHealth = (const I32*)LookupPointer(0x11993817)) {
                float scale = g_151dbf8.sub_038d6a0(0x95355c3c, 0, 1.0f, NULL);
                if (Unk_NetPlayerTracker* t = UNK_VCALL(Unk_NetPlayerTracker*, this, 0x4b8)(this))
                    scale = sub_0389290(t, 0x95355c3c, 1.0f, NULL);
                I32 health = (I32)(scale * (float)*pHealth);
                params.field_14 = health;
                params.field_0c = health;
            }
            m_pDownHealth->vf_10(&params);
        }
    }

    // The last mesh of the draw control with one of these five ids.
    const IDrawControl* pDc = DrawControl(this);
    U32 numMeshes = pDc->m_numMeshes;
    field_6e8 = 0;
    for (U32 i = 0; i < numMeshes; ++i) {
        U32 id = pDc->m_pMeshes[i].m_lods[0].m_meshId;
        if (id == 0x0d457744 || id == 0x7b1c5ad5 || id == 0x5d62b8f2 || id == 0xabdfb158 || id == 0x0558003c)
            field_6e8 = id;
    }

    if (m_isCustomPlayer)
        SetAnimOverlayForCustomCharacter();
    field_6f0 = new Unk_14eb448(this);
    sub_07dcc00(this);   // result not used
    AnimLayer* pLayer = sub_09fa6b0(sub_07dcc00(this), 0x3553a206, 1, 0xd, field_6f0);
    sub_09f5120(pLayer, 1.0f, 0.0f, 1);
    return rc;
}

// @func 0x00468270
void PlayerBase::sub_0468270()
{
    m_customLook.Clear();
}

// Armor records of network games (inlined into Init).
// @func 0x004682f0
void PlayerBase::sub_04682f0()
{
    if (Unk_NetIsNetGame()) {
        m_numArmor = 2;
        m_pArmor = new Unk_PlayerArmor[2];
    } else {
        m_pArmor = NULL;
        m_numArmor = 0;
    }
}

// Fills m_customLook from the parts chosen in m_custom.  A slot is skipped when another slot already
// covers it (2 and 3 by 0; 8 by 1; 0xa by 2 or 0; 0xb by 3); armor slots 0 / 1 need the piece equipped.
// @func 0x00468380
void PlayerBase::InitCustomLook()
{
    m_customLook.Clear();

    I32 type = m_custom.m_type;
    const I32 b = m_custom.field_01;
    for (I32 slot = 0; slot < 13; ++slot) {
        const Unk_CustomPart* pPart =
            GetPart(g_15d38c0, type, b, slot, m_custom.PartIndex(sub_03e72e0(slot)), true);
        if (!pPart)
            continue;
        if ((slot | 1) == 1) {
            I32 armor = ArmorOfSlot(slot);
            if (armor == -1 || !m_hasArmor[armor])
                continue;
        }
        if (slot == 0xb) {
            if (m_customLook.m_mesh[3][0].m_meshId != 0 || m_customLook.m_propSetId[3] != 0)
                continue;
        } else {
            if (slot == 0xa) {
                if (m_customLook.m_mesh[2][0].m_meshId != 0 || m_customLook.m_propSetId[2] != 0)
                    continue;
            }
            if (slot == 0xa || (slot | 1) == 3) {
                if (m_customLook.m_mesh[0][0].m_meshId != 0 || m_customLook.m_propSetId[0] != 0)
                    continue;
            } else if (slot == 8) {
                if (m_customLook.m_mesh[1][0].m_meshId != 0 || m_customLook.m_propSetId[1] != 0)
                    continue;
            }
        }

        if (pPart->m_pMeshes) {
            for (I64 i = 0; i < 5 && i < pPart->m_pMeshes->m_count; ++i) {
                const Unk_CustomPartMesh& src = pPart->m_pMeshes->m_items[i];
                m_customLook.m_mesh[slot][i].field_00 = src.field_00;
                m_customLook.m_mesh[slot][i].m_meshId = src.m_meshId;
                m_customLook.m_mesh[slot][i].field_0c = src.field_0c;
            }
        }
        if (pPart->m_pList10) {
            I64 n = pPart->m_pList10->m_count;
            const U32* p = pPart->m_pList10->m_items;
            for (I64 i = 0; i < 5 && i < n; ++i)
                m_customLook.m_b40[slot][i] = p[i];
        }
        if (pPart->m_pList18) {
            I64 n = pPart->m_pList18->m_count;
            const U32* p = pPart->m_pList18->m_items;
            for (I64 i = 0; i < 5 && i < n; ++i)
                m_customLook.m_c44[slot][i] = p[i];
        }
        if (pPart->m_pList20) {
            I64 n = pPart->m_pList20->m_count;
            const U8* p = pPart->m_pList20->m_items;
            for (I64 i = 0; i < 5 && i < n; ++i)
                m_customLook.m_hidden[slot][i] = p[i];
        }

        // UNRESOLVED: the selector (+0x658 of the tracker, +0x1e40 of the local record).
        U32 sel;
        if (Unk_NetIsNetGame() && sub_03f4800(g_15d5d40, this))
            sel = UNK_AT(U8, sub_03f4800(g_15d5d40, this), 0x658);
        else
            sel = UNK_AT(U32, sub_03a6f50(g_15c1f80), 0x1e40);
        bool differs = (slot == 3 || slot == 0) ? sel != 2 : sel != 1;
        m_customLook.m_e04[slot] = differs ? 2 : 0;

        U32 tintId = pPart->m_tintId;
        m_customLook.m_hasTint[slot] = tintId != 0;
        m_customLook.m_tintId[slot] = tintId;
        m_customLook.m_tintIndex[slot] = m_custom.m_colors[sub_03e72e0(slot)];
        if (slot == 4 && m_customLook.m_propSetId[1] != 0)
            continue;
        m_customLook.m_propSetId[slot] = pPart->m_propSetId;
    }

    const Unk_CustomCharacterArray* pCustomCharacterArray = (const Unk_CustomCharacterArray*)LookupPointer(0xbd3bb3b9);
    RECON_ASSERT(type < pCustomCharacterArray->m_num, "type < pCustomCharacterArray->m_num", PLAYER_BASE_FILE,
                 "InitCustomLook", 0x76c);
    if (!(type < pCustomCharacterArray->m_num)) {
        Unk_NetPlayerTracker* t = sub_03f4800(g_15d5d40, this);
        type = sub_03e7cb0(g_15d38c0, t ? t->field_214 : 0);
    }
    const Unk_CustomCharacter* pCharacter = &pCustomCharacterArray->m_items[type];
    const Unk_CustomVoiceList* pVoices = pCharacter->m_voices;
    if (pVoices && pVoices->m_numVoices != 0) {
        U32 voiceSelection = m_custom.m_voice;
        RECON_ASSERT(voiceSelection < pCharacter->m_voices->m_numVoices,
                     "voiceSelection < pCharacter->m_voices->m_numVoices", PLAYER_BASE_FILE, "InitCustomLook", 0x77a);
        U64 index = voiceSelection < pCharacter->m_voices->m_numVoices ? voiceSelection : 0;
        m_customLook.m_voiceId = pVoices->m_items[index].m_id;
    }
}

// Applies the chosen tint of every part to its meshes (x, y, z, y of the table entry).
// @func 0x00468af0
void PlayerBase::sub_0468af0()
{
    IDrawControl* pDc = DrawControl(this);
    if (!pDc)
        return;
    PushAllocator((Unk_Allocator*)&m_heap, "", 0, "");
    if (pDc->m_numMeshes != 0) {
        const U32 type = m_custom.m_type;
        const U32 b = m_custom.field_01;
        for (U64 iMesh = 0; iMesh < pDc->m_numMeshes; ++iMesh) {
            const Unk_DrawControlMesh* pMesh = &pDc->m_pMeshes[iMesh];
            for (I32 slot = 0; slot < 13; ++slot) {
                if (!m_customLook.m_hasTint[slot])
                    continue;
                for (I32 i = 0; i < 5; ++i) {
                    if (pMesh->m_lods[0].m_meshId != m_customLook.m_mesh[slot][i].m_meshId)
                        continue;
                    I32 category = sub_03e72e0(slot);
                    I64 tintIndex = m_custom.m_colors[category];
                    const Unk_CustomPart* pPart =
                        GetPart(g_15d38c0, type, b, slot, m_custom.PartIndex(category), false);
                    if (!pPart || pPart->m_tintId == 0)
                        continue;
                    const Unk_LookTint* pTint = (const Unk_LookTint*)LookupPointerOrDefault(pPart->m_tintId, NULL);
                    if (!pTint || (I32)tintIndex >= pTint->count)
                        continue;
                    const float* c = pTint->colors[tintIndex];
                    Unk_Vec4 color = _mm_setr_ps(c[0], c[1], c[2], c[1]);
                    sub_07e42b0(this, (U32)iMesh, 1, &color);
                }
            }
        }
    }
    PopAllocator();
}

// Selects the animation overlay of the custom character (and remembers a female character).
// @func 0x00468ca0
void PlayerBase::SetAnimOverlayForCustomCharacter()
{
    sub_09fa7a0(sub_07dcc00(this));   // result not used
    Unk_AnimOverlays* pOverlays = UNK_AT(Unk_AnimOverlays*, sub_07dcc00(this), 0x48);
    U32 overlayId = sub_04b0050("custom-character-none");

    I32 type = m_custom.m_type;
    const Unk_CustomCharacterArray* pCustomCharacterArray = (const Unk_CustomCharacterArray*)LookupPointer(0xbd3bb3b9);
    RECON_ASSERT(type < pCustomCharacterArray->m_num, "type < pCustomCharacterArray->m_num", PLAYER_BASE_FILE,
                 "SetAnimOverlayForCustomCharacter", 0x627);
    if (!(type < pCustomCharacterArray->m_num)) {
        Unk_NetPlayerTracker* t = sub_03f4800(g_15d5d40, this);
        type = sub_03e7cb0(g_15d38c0, t ? t->field_214 : 0);
    }
    const Unk_CustomCharacter* pCharacter = &pCustomCharacterArray->m_items[type];
    if (pCharacter) {
        if (pCharacter->field_68 == 1) {
            m_female = 1;
            if (!m_menuLook)
                overlayId = sub_04b0050("custom-character-female");
            else
                overlayId = sub_04b0050("custom-character-menu-female");
        } else if (!m_menuLook) {
            overlayId = sub_04b0050("custom-character-male");
        } else {
            overlayId = sub_04b0050("custom-character-menu-male");
        }
    }
    pOverlays->sub_09ee180(overlayId, false);
}

// @func 0x00468de0 sym=_ZN10PlayerBaseD2Ev
// @func 0x00468ec0 sym=_ZN10PlayerBaseD0Ev
// (PlayerBase is abstract, so current clang emits only a trap for the deleting form.)
PlayerBase::~PlayerBase()
{
    if (field_5e8) {
        field_5e8->vf_08(this);
        field_5e8 = NULL;
    }
    if (field_fe0) {
        field_fe0->sub_07a8c90();
        field_fe0 = NULL;
    }
    if (m_pDismemberment) {
        // The original reloads and tests the pointer again between the destructor and the free.
        m_pDismemberment->~Unk_PlayerDismemberment();
        if (m_pDismemberment)
            operator delete(m_pDismemberment);
        m_pDismemberment = NULL;
    }
    if (m_pDownHealth) {
        delete m_pDownHealth;
        m_pDownHealth = NULL;
    }
    if (field_574 != -1) {
        sub_0a360b0(g_172e520, field_574);
        field_574 = -1;
    }
}

// InitializeDrawControl [N assert function name].  a1: the parent's argument, a2: the ResolvedLook.
// @func 0x00468ee0
U32 PlayerBase::vf_5e0(U64 a1, U64 a2)
{
    const ResolvedLook& resolvedLook = *(const ResolvedLook*)a2;
    RECON_ASSERT((U32)resolvedLook.m_numMeshes < field_140 * (m_isCustomPlayer + 1),
                 "resolvedLook.m_numMeshes < (m_gameObjectConfig.m_drawControlMaxMeshes * (m_isCustomPlayer ? 2 : 1))",
                 PLAYER_BASE_FILE, "InitializeDrawControl", 0x1d0);
    if (field_fe0)
        field_fe0->sub_07a8100(&resolvedLook);
    PushAllocator((Unk_Allocator*)&m_heap, "", 0, "");
    U32 res = Character::vf_5e0(a1, a2);
    field_338 = 0;
    field_340 = 0;
    field_348 = 0;
    InitTextureInstanceTable(this);
    if (m_pDismemberment)
        m_pDismemberment->sub_01ac580(&resolvedLook, true);
    PopAllocator();
    return res;
}

// @func 0x00468fd0
void PlayerBase::vf_610(U64 a1)
{
    PushAllocator((Unk_Allocator*)&m_heap, "", 0, "");
    Character::vf_610((U32)a1);
    PopAllocator();
}

// Spawns the props of the look.
// @func 0x00469010
U32 PlayerBase::vf_928()
{
    Unk_SpawnInfo_14ed1f0 info(0, NULL);
    if (field_fe0) {
        PushAllocator((Unk_Allocator*)&m_heap, "", 0, "");
        field_fe0->sub_07a8120(this, &info, 4);
        field_fe0->sub_07a8840();
        PopAllocator();
    }
    return 0;
}

// Result of an exposure-map request: parameter 1 of event 0xa6d1730a.
struct Unk_ExposureMapResult
{
    const Unk_Bitmap2d128* m_pBitmap;   // +0x00 [V]
    U64                    pad_08;
    Unk_Vec4               m_origin;    // +0x10 [V]
    float                  m_cellSize;  // +0x20 [V] [I role]
};

// Event handler.
// @func 0x004690b0
void PlayerBase::vf_78(Unk_Event* pEvent)
{
    switch (pEvent->m_message) {
    case 0xa6d1730a: {   // exposure map finished: (request id, result)
        const Unk_BoxedValue* p0 = pEvent->m_numParams > 0 ? &pEvent->m_params[0] : g_1512a38;
        U32 id = *(const U32*)&p0->m_value;
        if (id == 0)
            break;
        const Unk_BoxedValue* p1 = pEvent->m_numParams > 1 ? &pEvent->m_params[1] : g_1512a38;
        const Unk_ExposureMapResult* pRes = (const Unk_ExposureMapResult*)Unk_AsBoxed(p1)->GetPointer();
        if (id == field_610[0]) {
            sub_0bfc960(field_670[0], pRes->m_pBitmap, 2);
            field_604[0].m_frame = field_b0->m_frame;
            field_620 = pRes->m_origin;
            field_660 = pRes->m_cellSize;
            Unk_NpcManagerAccess acc;
            U32 n = acc.m_pMgr->m_numNpc;
            for (U32 i = 0; i < n; ++i) {
                if (Process* pNpc = sub_00c9250(acc.m_pMgr, i)) {
                    if (void* p = UNK_AT(void*, pNpc, 0xeb8))
                        UNK_VCALL(void, p, 0x60, U32)(p, 1);
                }
            }
        } else if (id == field_610[1]) {
            sub_0bfc960(field_670[1], pRes->m_pBitmap, 4);
            field_604[1].m_frame = field_b0->m_frame;
            field_640 = pRes->m_origin;
            field_668 = pRes->m_cellSize;
        } else if (id == field_610[2]) {
            sub_0bfc960(field_670[2], pRes->m_pBitmap, 4);
            field_604[2].m_frame = field_b0->m_frame;
            field_650 = pRes->m_origin;
            field_66c = pRes->m_cellSize;
        }
        break;
    }
    case 0x97e9aa6a:
        sub_00a75b0(this);
        break;
    case 0xd54676e0: {   // answers the facts dictionary
        Unk_BoxedValue v;
        v.m_type = 9;
        sub_0becb40((void**)&v, &m_facts);
        pEvent->m_response = v;
        break;
    }
    case 0x1da9f3f4: {   // flag bit 27 of +0x144, or the prop control's sub_00887f0
        bool res = ((field_144 >> 27) & 1) != 0;
        if (field_fe0 && !res)
            res = field_fe0->sub_00887f0();
        // The original also copies the 11 uninitialised bytes after the bool.
        Unk_BoxedValue v;
        *(bool*)&v.m_value = res;
        v.m_type = 1;
        pEvent->m_response = v;
        break;
    }
    }
    Character::vf_78(pEvent);
}

// @func 0x00469350
void PlayerBase::vf_10(I64 delta, uintptr_t lo, uintptr_t hi)
{
    RelocPtr(m_facts.m_entries, delta, lo, hi);
    if (field_5e8) {
        field_5e8->vf_10(delta, lo, hi);
        RelocPtr(field_5e8, delta, lo, hi);
    }
    RelocPtr(field_670[0], delta, lo, hi);
    RelocPtr(field_670[1], delta, lo, hi);
    RelocPtr(field_670[2], delta, lo, hi);
    RelocPtr(field_670[3], delta, lo, hi);
    RelocPtr(field_690, delta, lo, hi);
    RelocPtr(field_698, delta, lo, hi);
    RelocPtr(m_pHeapMem, delta, lo, hi);
    m_heap.sub_0c7f110(delta, (const void*)lo, (const void*)hi);
    RelocPtr(m_pArmor, delta, lo, hi);
    if (field_fe0) {
        field_fe0->sub_07a8670(delta, lo, hi);
        RelocPtr(field_fe0, delta, lo, hi);
    }
    RelocPtr(m_pDismemberment, delta, lo, hi);
    RelocPtr(m_pDownHealth, delta, lo, hi);
    if (field_6f0) {
        field_6f0->vf_40(delta, lo, hi);
        RelocPtr(field_6f0, delta, lo, hi);
    }
    Character::vf_10(delta, lo, hi);
}

// Visibility of a character for tracker t [I]: 0 unless flag bit 24 of +0x144 (other team) is set; 1
// when it moves faster than 0.1 or when sub_0381bf0 is positive.
// @func 0x004695b0
float sub_04695b0(Character* p, Unk_NetPlayerTracker* t)
{
    if (!(p->field_144b[3] & 1))
        return 0.0f;
    float f = 0.0f;
    if (Unk_NetPlayerTracker* pOwn = UNK_VCALL(Unk_NetPlayerTracker*, p, 0x4b8)(p)) {
        if (sub_0381bf0(pOwn, t, 1) > 0.0f)
            f = 1.0f;
    }
    // Q14: swapped-pair add order of the dot product.
    float speed = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3P(p->field_230.m, p->field_230.m)));
    return 0.1f < speed ? 1.0f : f;
}

// INFERRED inline: LOD distance multiplier of every LOD instance of an object's meshes.
static inline void SetMaxDistanceMultiplier(Process* p, float mult)
{
    I32 n = DrawControl(p)->m_numMeshes;
    for (I32 i = 0; i < n; ++i) {
        Unk_DrawControlMesh* pMesh = &DrawControl(p)->m_pMeshes[i];
        for (I64 j = 0; j < pMesh->m_availableLods; ++j)
            SetInstanceMaxDistanceMultiplier(g_178c858, pMesh->m_lods[j].m_pInstance, mult);
    }
}

// @func 0x004696a0
void PlayerBase::sub_04696a0(float mult)
{
    SetMaxDistanceMultiplier(this, mult);
}

// Per-frame update.
// @func 0x00469750
void PlayerBase::vf_340()
{
    Character::vf_340();

    if (vf_950())
        field_5fc.m_frame = field_b0->m_frame;
    if (field_b0->m_frame - field_5fc.m_frame >= 0xe2)
        field_600.m_frame = field_b0->m_frame;

    // The record returned by sub_05d4110 is not tested.
    Process* pMelee = UNK_VCALL(Process*, this, 0x7f8)(this);
    if (!pMelee || !(sub_05d4110(pMelee)[0x19] & 0x40)) {
        Unk_Vec4 pos = m_boundFrame.GetLocatorWs().m_pos;
        float scale = vf_940();
        sub_01d0bb0(0x08be283d, &pos, this, 0, scale);
    }
    if (field_5a0 == 0xd && !UNK_VCALL(bool, g_156a488, 0x50)(g_156a488)) {
        StringId32 noiseId = UNK_VCALL(bool, this, 0x668)(this) ? 0xae1d01eb : 0x71c89c0a;
        Unk_Vec4 pos = m_boundFrame.GetLocatorWs().m_pos;
        U8 kind = UNK_VCALL(U8, this, 0x6a8)(this);
        float scale = vf_940();
        sub_01d0bb0(noiseId, &pos, this, kind, scale);
    }

    field_5e8->vf_20(this);
    sub_0469c00();
    sub_0469eb0();

    // Network games: buff 0xa0ed94c0 scales the LOD distance of the player, its props and weapons.
    if (UNK_VCALL(bool, this, 0x420)(this) && Unk_NetIsNetGame()) {
        Unk_ProcessHandle h;
        h.m_pRec = m_pHandle;
        h.m_id = field_8c;
        float mult = 1.0f;
        if (g_151dbf8.sub_038d380(0xa0ed94c0, h, NULL)) {
            h.m_pRec = m_pHandle;
            h.m_id = field_8c;
            mult = g_151dbf8.sub_038d490(0xa0ed94c0, h, 1.0f, NULL);
        }
        float diff = 1.0f - mult;
        bool wasScaled = field_6a1;
        field_6a1 = diff > 1.17549435e-38f;
        if (wasScaled || diff > 1.17549435e-38f) {
            mult = 1.17549435e-38f < diff ? mult : 1.0f;
            SetMaxDistanceMultiplier(this, mult);
            if (field_fe0) {
                I32 n = field_fe0->m_size;
                for (I32 i = 0; i < n; ++i) {
                    if (Process* pProp = field_fe0->sub_07a9990(i))
                        SetMaxDistanceMultiplier(pProp, mult);
                }
            }
            for (I32 i = 0; i < 7; ++i) {
                if (Process* pObj = vf_998(i))
                    SetMaxDistanceMultiplier(pObj, mult);
            }
        }
    }

    if (m_pDismemberment)
        m_pDismemberment->sub_01ac840();
}

// Position history for the NPCs that follow the player: cleared when none does, otherwise the current
// position is appended, sub_008bc20 gets the followers' positions and the bitmap is rasterised around
// the player.
// @func 0x00469c00
void PlayerBase::sub_0469c00()
{
    if (!field_698)
        return;
    Unk_Vec4 followers[8];
    U32 numFollowers = 0;
    {
        Unk_ScopedProcessWriteLock lock("", 0, "");
        Unk_NpcManagerAccess acc;
        U32 n = acc.m_pMgr->m_numNpc;
        for (U32 i = 0; i < n && numFollowers < 8; ++i) {
            Process* pNpc = sub_00c9250(acc.m_pMgr, i);
            if (pNpc && sub_00ba600(pNpc) == this)
                followers[numFollowers++] = ((NdLocatableObject*)pNpc)->m_boundFrame.GetLocatorWs().m_pos;
        }
    }

    Unk_PositionHistory* pHistory = field_698;
    if (numFollowers == 0) {
        pHistory->sub_008c110();
        return;
    }
    Unk_Vec4 pos = m_boundFrame.GetLocatorWs().m_pos;
    pHistory->sub_008bb20(&pos);
    field_698->sub_008bc20(followers, numFollowers);
    if (!field_690)
        return;
    field_664 = 0.5f;
    field_630 = sub_0851b50(m_boundFrame.m_loc.m_pos);
    const Locator* pSpace = m_boundFrame.GetParentSpace();
    Locator grid;
    grid.m_rot = pSpace->m_rot;
    grid.m_pos = _mm_add_ps(UnkQ_Rotate(grid.m_rot.m, field_630.m), pSpace->m_pos.m);
    Unk_Vec4 radius = _mm_set1_ps(field_664);
    field_698->sub_008bde0(field_690, &grid, &radius);
}

// Requests the three exposure maps: 1 and 2 from the player's own position, 0 from the potential
// targets within 40 m.
// @func 0x00469eb0
void PlayerBase::sub_0469eb0()
{
    Unk_ExposureMapRequest req;
    req.m_center = m_boundFrame.GetLocatorWs().m_pos;
    req.m_numObservers = 0;
    sub_08990b0(&req.m_hMesh, NULL);
    if (field_260)
        sub_08990b0(&req.m_hMesh, sub_08990d0((const Unk_NavMeshHandle*)((U8*)field_260 + 0x10)));
    if (!sub_08990d0(&req.m_hMesh)) {
        // Not on a mesh: the mesh of the last valid poly, when the player is still close to it.
        if (const Unk_NavMesh* pMesh = sub_08991b0((const NavPolyHandle*)&field_6c0)) {
            Unk_Vec4 pos = m_boundFrame.GetLocatorWs().m_pos;
            if (sub_089c910(pMesh, pos, Unk_Vec4(_mm_set1_ps(1.0f))))
                sub_08990b0(&req.m_hMesh, pMesh);
        }
    }

    req.field_1b0 = g_15207a0[0x3c];
    if (field_610[1] != 0) {
        req.m_numObservers = 1;
        vf_980(&req.m_observers[0], req.m_hMesh);
        req.m_frame = field_604[1].m_frame;
        req.field_184 = 0.8f;
        req.field_1b4 = 0x20;
        sub_0852190(&g_1678cb0, field_610[1], &req);
    }
    if (field_610[2] != 0) {
        req.m_numObservers = 1;
        vf_980(&req.m_observers[0], req.m_hMesh);
        req.m_frame = field_604[2].m_frame;
        req.field_184 = 0.4f;
        req.field_1b4 = 0x20;
        sub_0852190(&g_1678cb0, field_610[2], &req);
    }

    req.m_numObservers = 0;
    Unk_AiProcessHandle targets[16];
    req.field_1b0 = g_15207a0[0x3e];
    RECON_ASSERT(g_161f5c0, "s_pAiPotentialTargets", POTENTIAL_TARGETS_H, "Get", 0x17);
    const Unk_PotentialTargets* pTargets = g_161f5c0;
    Unk_Vec4 center = m_boundFrame.GetLocatorWs().m_pos;
    Unk_Vec4 sphere = _mm_blend_ps(center.m, _mm_set_ps(40.0f, 0.0f, 0.0f, 0.0f), 8);
    U32 n = pTargets->sub_06e15f0(*(const Unk_AiVec4*)&sphere, targets, 16, field_178);
    for (U64 i = 0; i < n; ++i) {
        Unk_ExposureMapObserver& o = req.m_observers[req.m_numObservers++];
        // The results of the handle and of the downcast are not tested.
        NdLocatableObject* pTarget =
            (NdLocatableObject*)sub_06d1e90(Unk_ProcessFromHandle(targets[i].m_pRec, targets[i].m_id));
        o.field_28 = 0.0f;
        o.field_2c = pTarget->field_30 == 0x72294e11 ? 20.0f : 50.0f;
        o.m_pos = _mm_add_ps(_mm_setr_ps(0.0f, 1.6f, 0.0f, 1.6f), pTarget->m_boundFrame.GetLocatorWs().m_pos.m);
        const Unk_NavMesh* pMesh = NULL;
        if (sub_08693c0((const Unk_NavCharacter*)pTarget))
            pMesh = sub_08990d0((const Unk_NavMeshHandle*)sub_08693c0((const Unk_NavCharacter*)pTarget));
        sub_08990b0(&o.m_hMesh, pMesh);
        if (req.m_numObservers >= 8)
            break;
    }
    if (field_610[0] != 0) {
        req.m_frame = field_604[0].m_frame;
        req.field_184 = UNK_AT(float, g_1520754, 0x10);
        req.field_1b4 = 0x20;
        sub_0852190(&g_1678cb0, field_610[0], &req);
    }
}

// @func 0x0046a560
void PlayerBase::sub_046a560()
{
}

// Gives the exposure-map requests back and kills the prop dropped by sub_046de50.
// @func 0x0046a570
void PlayerBase::vf_158()
{
    sub_0852540(&g_1678cb0, field_610[0]);
    sub_0852540(&g_1678cb0, field_610[1]);
    sub_0852540(&g_1678cb0, field_610[2]);
    sub_0a7f5b0(Unk_ProcessFromHandle(field_ff8));
    Character::vf_158();
}

// Own observer of an exposure map: eye position 1.7 m above the feet.
// @func 0x0046a640
void PlayerBase::vf_980(Unk_ExposureMapObserver* pOut, Unk_NavMeshHandle hMesh)
{
    pOut->field_28 = 0.0f;
    pOut->field_2c = 50.0f;
    Locator loc = m_boundFrame.GetLocatorWs();
    const __m128 pos = _mm_add_ps(loc.m_pos.m, _mm_setr_ps(0.0f, 1.7f, 0.0f, 1.7f));
    pOut->m_rot = loc.m_rot;
    pOut->m_hMesh = hMesh;
    pOut->m_pos = pos;
}

// @func 0x0046a6a0
U32 PlayerBase::vf_708()
{
    return 0xcde4b742;
}

// @func 0x0046a6b0
U32 PlayerBase::vf_460()
{
    return 0xcde4b742;
}

// Down (the down health is empty) but not dead.
// @func 0x0046a6c0
bool PlayerBase::vf_6c8()
{
    Unk_HealthIface* pHealth = (Unk_HealthIface*)field_3e8;
    Unk_HealthIface* pDown = vf_9e0();
    if (!pDown)
        return false;
    bool down = pDown->vf_28();
    bool ok = pHealth && !down;
    return ok ? pHealth->vf_28() : false;
}

// Slot +0x6c0: both health controllers are empty (a missing one counts as empty).
// @func 0x0046a710
bool PlayerBase::sub_046a710()
{
    Unk_HealthIface* pHealth = (Unk_HealthIface*)field_3e8;
    Unk_HealthIface* pDown = vf_9e0();
    if (pHealth && !pHealth->vf_28())
        return false;
    if (!pDown)
        return true;
    return pDown->vf_28();
}

// Animation effect callback; a1 +0x08 is the effect data.
// @func 0x0046a760
void PlayerBase::vf_2f8(U64 a1)
{
    struct Event { U64 field_00; const void* m_pEffect; };
    const Event* pEvent = (const Event*)a1;

    switch (sub_0a0c2a0(pEvent->m_pEffect)) {
    case 0x549fc944: {   // swap mesh field_6e8 for mesh 0x4be86cbb
        field_6e0 = true;
        IDrawControl* pDc = DrawControl(this);
        if (!pDc)
            break;
        sub_0acff00(pDc, g_15dfd70);
        sub_0acfe00(pDc, g_15dfd70, -1);
        sub_0acfaa0(pDc, field_6e8);
        sub_0acf9a0(pDc, field_6e8, -1);
        // field_fe0 is not tested here.
        for (U32 i = 0; i < field_fe0->m_size; ++i) {
            if (field_fe0->sub_07a9990(i) && sub_0acf660(pDc, 0x92d65f24)) {
                sub_0acf840(pDc, -1);
                return;
            }
        }
        break;
    }
    case 0xd8f5a749: {   // limb id, optional kind
        const void* pLimb = sub_0a0c330(pEvent->m_pEffect, 0x0cea7d51);
        if (!pLimb)
            break;
        StringId32 limbId = sub_09d4640(pLimb);
        const void* pKind = sub_0a0c330(pEvent->m_pEffect, 0xdc5ebd8a);
        StringId32 kind = 0;
        if (pKind && sub_09d4610(pKind) == 0)
            kind = g_10ac890;
        Unk_DismembermentHit hit;
        hit.m_limbId = limbId;
        hit.m_kind = kind;
        hit.m_impulse = _mm_setzero_ps();
        hit.field_20 = 1;
        hit.field_21 = 1;
        hit.field_22 = 0;
        m_pDismemberment->sub_01adc90(&hit);
        break;
    }
    case 0x5be1c6a0: {   // limb id
        const void* pLimb = sub_0a0c330(pEvent->m_pEffect, 0x0cea7d51);
        if (!pLimb)
            break;
        Unk_DismembermentHit hit;
        hit.m_limbId = sub_09d4640(pLimb);
        hit.m_kind = 0;
        hit.m_impulse = _mm_setzero_ps();
        hit.field_20 = 1;
        hit.field_21 = 1;
        hit.field_22 = 0;
        m_pDismemberment->sub_01ad100(&hit);
        break;
    }
    case 0x6ea107c4: {   // footstep [I]: noise for the NPCs
        if (vf_958())
            break;
        if (sub_0a7f180(this, 0xbc9990a7))
            break;
        if (sub_0a7f1e0(this, 0xbc9990a7))
            break;
        float scale2 = vf_938();
        float scale = vf_940();
        StringId32 noiseId;
        if (vf_950()) {
            Unk_ScopedProcessWriteLock lock("", 0, "");
            bool b = false;
            if (field_b0->m_frame - field_600.m_frame >= 0x835) {
                Unk_NpcManagerAccess acc;
                b = sub_00c9da0(acc.m_pMgr);
            }
            bool quiet = UNK_VCALL(bool, this, 0x668)(this);   // [I role]
            if (b)
                noiseId = quiet ? 0xfe54fa32 : 0xc65f1d7c;
            else
                noiseId = quiet ? 0xfe54fa32 : 0x30e208bf;
        } else if (UNK_VCALL(bool, this, 0x668)(this)) {
            if (!Unk_NetIsNetGame() && g_15198f8.sub_00727f0() == 5 && vf_978())
                noiseId = 0xa682d81f;
            else
                noiseId = 0xca9a93ee;
        } else if (vf_948()) {
            noiseId = 0xe865aa08;
        } else if (!Unk_NetIsNetGame() && g_15198f8.sub_00727f0() == 5 && vf_978()) {
            noiseId = 0x867df529;
        } else {
            noiseId = 0x1b67fce6;
        }
        scale = scale * scale2;
        I32 kind = 0x26;
        if (!UNK_VCALL(bool, this, 0x3d0)(this))
            kind = UNK_VCALL(U8, this, 0x6a8)(this);
        Unk_Vec4 pos = m_boundFrame.GetLocatorWs().m_pos;
        sub_01d0bb0(noiseId, &pos, this, kind, scale);
        break;
    }
    }
}

// SetupAttachSystem [N assert function name].  a1 is not read.
// @func 0x0046abe0
void PlayerBase::vf_378(U64 a1)
{
    bool ret = sub_0a04ea0((Unk_AttachSystem*)sub_07e05f0(this), 0xb49dddbb, 0);
    RECON_ASSERT(ret, "ret", PLAYER_BASE_FILE, "SetupAttachSystem", 0x443);
}

// @func 0x0046ac40
U32 PlayerBase::vf_380(U64 a1)
{
    PushAllocator((Unk_Allocator*)&m_heap, "", 0, "");
    U32 res = Character::vf_380(a1);
    PopAllocator();
    return res;
}

// Look id; the look 0xc07ec033 is replaced by the first mesh id of the custom look.
// @func 0x0046ac80
U32 PlayerBase::vf_260()
{
    if (m_lookId != 0xc07ec033)
        return m_lookId;
    for (I64 slot = 0; slot < 13; ++slot) {
        for (I32 i = 0; i < 5; ++i) {
            if (U32 id = m_customLook.m_mesh[slot][i].m_meshId)
                return id;
        }
    }
    return m_lookId;
}

static inline void* LookAlloc(size_t size)
{
    Unk_AllocContext ctx = { 0xb };
    return sub_0c81190(size, &ctx);
}
static inline void* LookAllocArray(size_t size)
{
    Unk_AllocContext ctx = { 0xb };
    return sub_0c811e0(size, &ctx);
}

enum { kSwappableSlotModelsPerSlot = 5, kNumCustomSlots = 13, kNumModelSlots = 27 };   // [N, N, N 'numModelSlots']; values [V]

// CreateCustomLook [N assert function name]; slot +0x268.  Builds a DC-style look of 27 children from
// m_customLook: 13 parts (one mesh or a group), 13 prop sets and the meshes of the equipped armor.
// NULL without a custom player (and after a failed allocation).
// @func 0x0046ace0
Unk_Look* PlayerBase::CreateCustomLook()
{
    if (!m_isCustomPlayer)
        return NULL;

    Unk_LookMeshArray* pChildren = (Unk_LookMeshArray*)LookAlloc(sizeof(Unk_LookMeshArray));
    RECON_ASSERT(pChildren, "pChildren", PLAYER_BASE_FILE, "CreateCustomLook", 0x4a6);
    if (!pChildren)
        return NULL;
    Unk_LookMesh** apChildren = (Unk_LookMesh**)LookAllocArray(kNumModelSlots * sizeof(Unk_LookMesh*));
    pChildren->items = apChildren;
    pChildren->count = 0;
    Unk_LookMesh* aLookMeshes = (Unk_LookMesh*)LookAllocArray(kNumModelSlots * sizeof(Unk_LookMesh));
    RECON_ASSERT(aLookMeshes, "aLookMeshes", PLAYER_BASE_FILE, "CreateCustomLook", 0x4ad);
    if (!aLookMeshes)
        return NULL;
    memset(aLookMeshes, 0, kNumModelSlots * sizeof(Unk_LookMesh));

    for (I64 slot = 0; slot < kNumCustomSlots; ++slot) {
        const Unk_PlayerCustomMesh* aMesh = m_customLook.m_mesh[slot];
        U32 count = 0;
        for (I32 i = 0; i < kSwappableSlotModelsPerSlot; ++i)
            count += aMesh[i].m_meshId != 0;
        RECON_ASSERT(count <= kSwappableSlotModelsPerSlot, "count <= DC::kSwappableSlotModelsPerSlot", PLAYER_BASE_FILE,
                     "CreateCustomLook", 0x4c2);
        Unk_LookTint* pTint = NULL;
        if (m_customLook.m_tintId[slot] != 0)
            pTint = (Unk_LookTint*)LookupPointerOrDefault(m_customLook.m_tintId[slot], NULL);

        Unk_LookMesh* pMesh = &aLookMeshes[slot];
        if (count == 0) {
            pMesh->meshId = 0;
            pMesh->propSetId = 0;
        } else if (count == 1) {
            // Entry 0 is taken even when the only mesh id is in another entry.
            pMesh->meshId = aMesh[0].m_meshId;
            pMesh->propSetId = 0;
            pMesh->field_28 = m_customLook.m_b40[slot][0];
            pMesh->field_2c = m_customLook.m_c44[slot][0];
            pMesh->flag_24 = m_customLook.m_hidden[slot][0];
            pMesh->tint = pTint;
            pMesh->tintCounter = (U8)m_customLook.m_tintIndex[slot];
        } else {
            Unk_LookMeshArray* pGrandchildren = (Unk_LookMeshArray*)LookAlloc(sizeof(Unk_LookMeshArray));
            RECON_ASSERT(pGrandchildren, "pGrandchildren", PLAYER_BASE_FILE, "CreateCustomLook", 0x4da);
            if (!pGrandchildren)
                return NULL;
            Unk_LookMesh** apGrandchildren = (Unk_LookMesh**)LookAllocArray((U64)count * sizeof(Unk_LookMesh*));
            pGrandchildren->items = apGrandchildren;
            pGrandchildren->count = 0;
            Unk_LookMesh* aGrandchildMeshes = (Unk_LookMesh*)LookAllocArray((U64)count * sizeof(Unk_LookMesh));
            RECON_ASSERT(aGrandchildMeshes, "aGrandchildMeshes", PLAYER_BASE_FILE, "CreateCustomLook", 0x4e1);
            if (!aGrandchildMeshes)
                return NULL;
            memset(aGrandchildMeshes, 0, (U64)count * sizeof(Unk_LookMesh));
            for (U32 i = 0; i < count; ++i) {
                Unk_LookMesh* p = &aGrandchildMeshes[i];
                memset(p, 0, sizeof(*p));
                apGrandchildren[i] = p;
                pGrandchildren->count++;
                p->meshId = aMesh[i].m_meshId;
                p->propSetId = 0;
                p->field_28 = m_customLook.m_b40[slot][i];
                p->field_2c = m_customLook.m_c44[slot][i];
                p->flag_24 = m_customLook.m_hidden[slot][i];
                p->tint = pTint;
                p->tintCounter = (U8)m_customLook.m_tintIndex[slot];
            }
            RECON_ASSERT(pGrandchildren->count == count, "pGrandchildren->m_count == count", PLAYER_BASE_FILE,
                         "CreateCustomLook", 0x4fa);
            for (U32 jModel = 0; jModel < pGrandchildren->count; ++jModel) {
                for (U32 kModel = jModel + 1; kModel < pGrandchildren->count; ++kModel) {
                    RECON_ASSERT(pGrandchildren->items[jModel]->meshId != pGrandchildren->items[kModel]->meshId,
                                 "pGrandchildren->m_elems[jModel]->m_meshName != pGrandchildren->m_elems[kModel]->m_meshName",
                                 PLAYER_BASE_FILE, "CreateCustomLook", 0x4ff);
                }
            }
            pMesh->meshId = 0;
            pMesh->propSetId = 0;
            pMesh->children = pGrandchildren;
        }
        apChildren[slot] = pMesh;
        pChildren->count++;
    }

    for (I32 slot = 0; slot < kNumCustomSlots; ++slot) {
        Unk_LookMesh* pMesh = &aLookMeshes[kNumCustomSlots + slot];
        memset(pMesh, 0, sizeof(*pMesh));
        pMesh->propSetId = m_customLook.m_propSetId[slot];
        apChildren[kNumCustomSlots + slot] = pMesh;
        pChildren->count++;
    }

    I32 count = 0;
    for (I32 armor = 0; armor < 2; ++armor) {
        if (const Unk_CustomPart* pPart = sub_046ba30(armor)) {
            if (pPart->m_pArmor)
                count += pPart->m_pArmor->m_numMeshes;
        }
    }
    Unk_LookMesh* pArmorMesh = &aLookMeshes[2 * kNumCustomSlots];
    if (count > 0) {
        Unk_LookMeshArray* pGrandchildren = (Unk_LookMeshArray*)LookAlloc(sizeof(Unk_LookMeshArray));
        RECON_ASSERT(pGrandchildren, "pGrandchildren", PLAYER_BASE_FILE, "CreateCustomLook", 0x52c);
        if (!pGrandchildren)
            return NULL;
        Unk_LookMesh** apGrandchildren = (Unk_LookMesh**)LookAllocArray((U64)(I64)count * sizeof(Unk_LookMesh*));
        pGrandchildren->items = apGrandchildren;
        pGrandchildren->count = 0;
        Unk_LookMesh* aGrandchildMeshes = (Unk_LookMesh*)LookAllocArray((U64)(I64)count * sizeof(Unk_LookMesh));
        RECON_ASSERT(aGrandchildMeshes, "aGrandchildMeshes", PLAYER_BASE_FILE, "CreateCustomLook", 0x533);
        if (!aGrandchildMeshes)
            return NULL;
        memset(aGrandchildMeshes, 0, (I64)count * sizeof(Unk_LookMesh));
        // Original bug: the second piece starts at aGrandchildMeshes[0] again, so with both pieces equipped
        // it overwrites the entries of the first one (the list then points twice at the same entries).
        // m_pArmor is not tested here.
        for (I32 armor = 0; armor < 2; ++armor) {
            const Unk_CustomPart* pPart = sub_046ba30(armor);
            if (!pPart)
                continue;
            I64 first = (I32)pGrandchildren->count;
            for (I64 i = 0; i < (I32)pPart->m_pArmor->m_numMeshes; ++i) {
                Unk_LookMesh* p = &aGrandchildMeshes[i];
                memset(p, 0, sizeof(*p));
                U32 meshId = pPart->m_pArmor->m_meshIds[i];
                apGrandchildren[first + i] = p;
                pGrandchildren->count++;
                p->meshId = meshId;
                p->flag_24 = 1;
            }
        }
        RECON_ASSERT(pGrandchildren->count == (U32)count, "pGrandchildren->m_count == count", PLAYER_BASE_FILE,
                     "CreateCustomLook", 0x54f);
        pArmorMesh->meshId = 0;
        pArmorMesh->propSetId = 0;
        pArmorMesh->children = pGrandchildren;
    } else {
        pArmorMesh->meshId = 0;
        pArmorMesh->propSetId = 0;
    }
    apChildren[2 * kNumCustomSlots] = pArmorMesh;
    pChildren->count++;
    RECON_ASSERT(pChildren->count == kNumModelSlots, "pChildren->m_count == numModelSlots", PLAYER_BASE_FILE,
                 "CreateCustomLook", 0x55f);

    Unk_Look* pLook = (Unk_Look*)LookAlloc(sizeof(Unk_Look));
    RECON_ASSERT(pLook, "pLook", PLAYER_BASE_FILE, "CreateCustomLook", 0x562);
    if (!pLook)
        return NULL;
    memset(pLook, 0, sizeof(*pLook));
    pLook->id = 0xf19e22dc;
    pLook->children = pChildren;
    pLook->field_18 = 0xde7baff5;
    return pLook;
}

// INFERRED inline: look slot of an armor piece (compiled out of line as 0x46dbd0).
static inline I32 SlotOfArmor(I32 armor)
{
    if (armor == 0)
        return 1;
    return armor == 1 ? 0 : 0xd;
}

// Part of an equipped armor piece, else NULL.
// @func 0x0046ba30
const Unk_CustomPart* PlayerBase::sub_046ba30(I32 armor)
{
    if (!m_hasArmor[armor])
        return NULL;
    const I32 type = m_custom.m_type;
    const I32 b = m_custom.field_01;
    I32 slot = SlotOfArmor(armor);
    return GetPart(g_15d38c0, type, b, slot, m_custom.PartIndex(sub_03e72e0(slot)), false);
}

// m_e04 value of the slot that holds the mesh at draw-control index a1, else 0.
// @func 0x0046bab0
U32 PlayerBase::vf_4f8(U64 a1)
{
    U32 meshId = DrawControl(this)->m_pMeshes[(U32)a1].m_lods[0].m_meshId;
    for (I64 slot = 0; slot < 13; ++slot) {
        for (I32 i = 0; i < 5; ++i) {
            if (meshId == m_customLook.m_mesh[slot][i].m_meshId)
                return m_customLook.m_e04[slot];
        }
    }
    return 0;
}

// RemoveModel [N assert function name].
// @func 0x0046bb20
void PlayerBase::RemoveModel(bool clearLook)
{
    sub_068dbd0(this);
    if (sub_07e0050(this))
        sub_0acd990(sub_07e0050(this));
    if (sub_07dcc00(this)) {
        RECON_ASSERT(!IsRagdollPhysicalized(this) && !sub_0a7f180(this, 0xea3f5816) && !sub_0a7f180(this, 0x87280dbf),
                     "!IsRagdollPhysicalized() && !IsState(StringId(0xea3f5816U)) && !IsState(StringId(0x87280dbfU))",
                     PLAYER_BASE_FILE, "RemoveModel", 0x58e);
        sub_09fa860(sub_07dcc00(this), 0x4f0cff90);
        sub_09fa860(sub_07dcc00(this), 0xdd631c58);
    }
    if (field_210) {
        DestroyCompositeBody(field_210);
        field_210 = NULL;
        sub_091dcd0(m_pHandle, field_8c);
    }
    if (clearLook)
        m_customLook.Clear();
}

// CleanupForSetModel [N assert function name]: empties the model heap.
// @func 0x0046bc90
void PlayerBase::CleanupForSetModel()
{
    RemoveModel(false);
    RECON_ASSERT(UNK_AT(I32, sub_07dea90(this), 0xfc) == 0, "GetAnimData()->m_numDrivenInstances == 0", PLAYER_BASE_FILE,
                 "CleanupForSetModel", 0x5a5);
    if (field_160)
        UNK_VCALL(void, field_160, 0x20)(field_160);
    if (field_fe0)
        field_fe0->sub_07a8c90();
    const U64 heapSize = Unk_NetIsNetGame() ? 0x30000 : 0x20000;
    m_heap.sub_0c7ec20(m_pHeapMem, heapSize);
    memset(m_pHeapMem, 0, heapSize);
    m_customLook.m_voiceId = 0;
}

// InitForSetModel [N assert function name]: builds the model of the current look.
// @func 0x0046bd60
void PlayerBase::vf_990()
{
    struct Record { U8 pad_00[0x18]; U16 m_flags; };   // value of map 0x1b405df2 [V]

    U32 lookId = vf_260();
    const Unk_Look* pLook;
    if (m_isCustomPlayer)
        pLook = UNK_VCALL(const Unk_Look*, this, 0x268)(this);   // CreateCustomLook
    else
        pLook = (const Unk_Look*)sub_0bee120(lookId);
    RECON_ASSERT(pLook, "pLook", PLAYER_BASE_FILE, "InitForSetModel", 0x5be);

    ResolvedLook resolvedLook;
    sub_0bee310(&resolvedLook, 0, 0, lookId, pLook);
    m_hiddenMeshes[0] = resolvedLook.bits_620;
    Unk_SpawnInfo_14ed1f0 info(0, NULL);
    vf_5e0((U64)&info, (U64)&resolvedLook);
    vf_288();
    sub_0468af0();
    if (sub_07e0050(this))
        sub_0acec90(DrawControl(this));
    vf_930();
    vf_8c0();
    void* p370 = (void*)vf_370();
    UNK_VCALL(void, p370, 0x48, PlayerBase*)(p370, this);
    vf_610(resolvedLook.field_04);
    vf_928();
    if (UNK_VCALL(bool, this, 0x420)(this))
        vf_428();
    field_6e0 = false;
    if (m_isCustomPlayer)
        SetAnimOverlayForCustomCharacter();

    // Flag bits 26 / 27 of +0x144 from the records of the meshes and of prop 5; each mesh record is also
    // given to the +0x160 object.
    void* p160 = field_160;
    if (!p160)
        return;
    field_144b[3] &= 0xf3;
    const Unk_DcMap* pMap = (const Unk_DcMap*)LookupPointerOrDefault(0x1b405df2, NULL);
    if (!pMap)
        return;
    const IDrawControl* pDc = DrawControl(this);
    U32 n = pDc->m_numMeshes;
    for (U32 i = 0; i < n; ++i) {
        const char* name = *(const char* const*)pDc->m_pMeshes[i].m_lods[0].m_pGeo;
        const Record* pRec = (const Record*)sub_0bc4820(pMap, StringToStringId(name, true));
        if (!pRec)
            continue;
        UNK_VCALL(void, p160, 0x18, const Record*)(p160, pRec);
        if (pRec->m_flags & 1)
            field_144b[3] |= 4;
        if (pRec->m_flags & 2)
            field_144b[3] |= 8;
    }
    if (field_fe0) {
        if (StringId32 id = field_fe0->sub_07aa7a0(5)) {
            if (const Record* pRec = (const Record*)sub_0bc4820(pMap, id)) {
                if (pRec->m_flags & 1)
                    field_144b[3] |= 4;
                if (pRec->m_flags & 2)
                    field_144b[3] |= 8;
            }
        }
    }
}

// Rebuilds the custom model; prop type 2 stays hidden when it was hidden.
// @func 0x0046c030
void PlayerBase::sub_046c030()
{
    Process* pProp = NULL;
    if (Unk_GamePropCtrl* pCtrl = field_fe0)
        pProp = pCtrl->sub_07a9990(pCtrl->sub_07a96d0(2));
    if (pProp && sub_07e0050(pProp)) {
        bool hidden = sub_0ad0560(DrawControl(pProp), 0);
        CleanupForSetModel();
        InitCustomLook();
        vf_990();
        if (hidden && field_fe0)
            field_fe0->sub_07aaa10(2);
    } else {
        CleanupForSetModel();
        InitCustomLook();
        vf_990();
    }
    if (m_customLook.m_voiceId != 0) {
        void* p370 = (void*)vf_370();
        UNK_VCALL(void, p370, 0x40, U32)(p370, m_customLook.m_voiceId);
    }
}

// Performs a deferred model swap (not while dead or ragdolled).
// @func 0x0046c120
void PlayerBase::sub_046c120()
{
    if (UNK_VCALL(bool, this, 0x6c0)(this))
        return;
    if (IsRagdollPhysicalized(this) || sub_0a7f180(this, 0xea3f5816) || sub_0a7f180(this, 0x87280dbf))
        return;
    if (Unk_NetIsNetGame()) {
        sub_046c030();
        return;
    }
    if (m_pendingLookId == 0)
        return;
    CleanupForSetModel();
    m_customLook.Clear();
    m_lookId = m_pendingLookId;
    vf_990();
    m_pendingLookId = 0;
}

// Performs the queued model swaps (called once per frame [I]; skipped when the float is 0).
// @func 0x0046c240
void sub_046c240()
{
    if (UNK_AT(float, g_1524a70.field_18, 0x60) == 0.0f)
        return;
    for (U32 i = 0; i < g_15dfea0; ++i) {
        if (Process* p = Unk_ProcessFromHandle(g_15dfda0[i]))
            ((PlayerBase*)p)->sub_046c120();
    }
    g_15dfea0 = 0;
}

// INFERRED inline: id of the live process behind a queue entry, else 0.
static inline U32 DeferredSwapId(const Unk_ProcessHandle& h)
{
    if (!h.m_pRec || h.m_id == 0)
        return 0;
    Process* p = h.m_pRec->m_pProcess;
    return p && p->field_8c == h.m_id ? h.m_id : 0;
}

static inline bool IsQueuedForModelSwap(const PlayerBase* p)
{
    for (U64 i = 0; i < g_15dfea0; ++i) {
        if (DeferredSwapId(g_15dfda0[i]) == p->field_8c)
            return true;
    }
    return false;
}

// QueueForModelSwap [N assert function name], inlined in its two users.
static inline void QueueForModelSwap(PlayerBase* p)
{
    if (IsQueuedForModelSwap(p))
        return;
    RECON_ASSERT(g_15dfea0 < 16, "sm_numDeferredLookSwaps < kMaxNumDeferredLookSwaps", PLAYER_BASE_FILE,
                 "QueueForModelSwap", 0x6b4);
    Unk_ProcessHandle& h = g_15dfda0[g_15dfea0++];
    h.m_pRec = p ? p->m_pHandle : NULL;
    h.m_id = p ? p->field_8c : 0;
}

// @func 0x0046c330
void PlayerBase::vf_988(U32 lookId)
{
    m_pendingLookId = sub_0467890(lookId);
    QueueForModelSwap(this);
}

// @func 0x0046c460
void PlayerBase::sub_046c460()
{
    QueueForModelSwap(this);
}

// @func 0x0046c580
bool PlayerBase::sub_046c580() const
{
    return IsQueuedForModelSwap(this);
}

// True when the part of a slot is not shown (the test of InitCustomLook on the current look).
// @func 0x0046c600
bool PlayerBase::sub_046c600(U32 slot) const
{
    if (slot > 0xc)
        return false;
    if ((slot | 1) == 1) {
        I32 armor = ArmorOfSlot(slot);
        if (armor == -1 || !m_hasArmor[armor])
            return true;
    }
    if (slot == 0xb)
        return m_customLook.m_mesh[3][0].m_meshId != 0 || m_customLook.m_propSetId[3] != 0;
    if (slot == 0xa) {
        if (m_customLook.m_mesh[2][0].m_meshId != 0 || m_customLook.m_propSetId[2] != 0)
            return true;
    }
    if (slot == 0xa || (slot | 1) == 3)
        return m_customLook.m_mesh[0][0].m_meshId != 0 || m_customLook.m_propSetId[0] != 0;
    if (slot == 8)
        return m_customLook.m_mesh[1][0].m_meshId != 0 || m_customLook.m_propSetId[1] != 0;
    return false;
}

// @func 0x0046c6b0
bool PlayerBase::sub_046c6b0(U32 slot) const
{
    // Q14: Slot 1 selects armor 0, slot 0 selects armor 1, and other slots have no armor.
    const I32 armor = slot == 1 ? 0 : slot == 0 ? 1 : -1;
    if (armor == -1)
        return false;
    return m_hasArmor[armor];
}

// UNRESOLVED: the original returns nothing (tail call of PopAllocator).
// @func 0x0046c6e0
U64 PlayerBase::vf_288()
{
    PushAllocator((Unk_Allocator*)&m_heap, "", 0, "");
    U64 res = Character::vf_288();
    PopAllocator();
    return res;
}

// INFERRED inline: rotation rows of a quaternion and the translation row (w = 1).
static inline void LocatorToMat44(Unk_Mat44* pOut, const Locator& loc)
{
    const __m128 zero = _mm_setzero_ps();
    __m128 q = loc.m_rot.m;
    __m128 q2 = _mm_add_ps(q, q);
    __m128 yzx = _mm_permute_ps(q, 9);
    __m128 zxy = _mm_permute_ps(q, 0x12);
    __m128 w2 = UnkV_Splat3(q2);
    __m128 sq = _mm_mul_ps(q, q2);
    __m128 d = _mm_sub_ps(_mm_sub_ps(_mm_set1_ps(1.0f), _mm_permute_ps(sq, 9)), _mm_permute_ps(sq, 0x12));
    __m128 a = _mm_add_ps(_mm_mul_ps(zxy, q2), _mm_mul_ps(yzx, w2));
    __m128 b = _mm_sub_ps(_mm_mul_ps(yzx, q2), _mm_mul_ps(zxy, w2));
    d = _mm_blend_ps(d, zero, 8);
    a = _mm_blend_ps(a, zero, 8);
    b = _mm_blend_ps(b, zero, 8);
    pOut->row[0] = _mm_blend_ps(_mm_blend_ps(a, d, 1), b, 4);
    pOut->row[1] = _mm_blend_ps(_mm_blend_ps(d, b, 1), a, 4);
    pOut->row[2] = _mm_blend_ps(_mm_blend_ps(b, a, 1), d, 4);
    pOut->row[3] = _mm_blend_ps(loc.m_pos.m, _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f), 8);
}

// Anim data (Unk_AnimData*) of the player: as NdGameObject::vf_5c0, with room for twice the meshes in the
// custom case, plus the skeleton 0x2eb44c0 in network games or for look 0x6ac0a311.
// @func 0x0046c720
U64 PlayerBase::vf_5c0(U64 a1)
{
    Unk_AnimData* pAnim = AllocateAnimData((Unk_AnimMgr*)g_172ad80, field_140 * (m_isCustomPlayer + 1), this);
    Unk_Mat44 xform;
    LocatorToMat44(&xform, m_boundFrame.GetLocatorWs());
    pAnim->Init((const Unk_AnimSkelInfo*)a1, &xform, 2);
    sub_09d1600(UNK_AT(const Unk_ArtSkel*, pAnim, 0x18));
    if (Unk_NetIsNetGame() || m_lookId == 0x6ac0a311) {
        if (vf_270() != 0x2eb44c0) {
            if (const Unk_ArtSkel* pSkel = sub_09d14d0(0x2eb44c0)) {
                sub_09d1600(pSkel);
                sub_0a03260((Unk_AnimMgr*)g_172ad80, pAnim, pSkel);
            }
        }
    }
    return (U64)pAnim;
}

// Noise scale: buff 0xaa625329 in network games, else 1.
// @func 0x0046c8a0
float PlayerBase::vf_940()
{
    if (!Unk_NetIsNetGame())
        return 1.0f;
    Unk_ProcessHandle h = HandleOf(this);
    return g_151dbf8.sub_038d490(0xaa625329, h, 1.0f, NULL);
}

// Creates the facts dictionary (16 entries) and fills it.
// @func 0x0046c8f0
U32 PlayerBase::sub_046c8f0()
{
    m_facts.m_entries = new FactEntry[16];
    m_facts.m_capacity = 16;
    m_facts.m_count = 0;
    field_f98 = UNK_AT(I32, g_156a480, 0x30) - 1;
    vf_210();
    return 0;
}

// One fact of a dictionary set through map-array Set.
static inline void SetFactU32(FactDictionary* pDict, StringId32 key, U32 value)
{
    Unk_BoxedValue v;
    *(U32*)&v.m_value = value;
    v.m_type = 3;
    FactEntry entry(key, v);
    sub_0007480(pDict, &entry);
}
static inline void SetFactBool(FactDictionary* pDict, StringId32 key, bool value)
{
    Unk_BoxedValue v;
    *(bool*)&v.m_value = value;
    v.m_type = 1;
    FactEntry entry(key, v);
    sub_0007480(pDict, &entry);
}
static inline void SetFactFloat(FactDictionary* pDict, StringId32 key, float value)
{
    Unk_BoxedValue v;
    *(float*)&v.m_value = value;
    v.m_type = 6;
    FactEntry entry(key, v);
    sub_0007480(pDict, &entry);
}

// Refreshes the facts once per frame; returns whether it did (al).
// @func 0x0046ca80
U32 PlayerBase::vf_210()
{
    I32 frame = UNK_AT(I32, g_156a480, 0x30);
    if (field_f98 == frame)
        return false;
    field_f98 = frame;

    if (m_facts.m_capacity != 0) {
        SetFactU32(&m_facts, 0xffb75566, field_a8);
        SetFactU32(&m_facts, 0x38b89420, 0xcde4b742);
        if (field_3e8)
            SetFactFloat(&m_facts, 0x10e2f7bc, ((Unk_HealthIface*)field_3e8)->vf_108());
        SetFactBool(&m_facts, 0x9eff05e1, UNK_VCALL(bool, this, 0x668)(this));
        SetFactBool(&m_facts, 0xd7ee9f67, false);
        if (vf_718()) {
            SetFactU32(&m_facts, 0xf10d201f, sub_0106300(sub_0106270(vf_718())));
            SetFactU32(&m_facts, 0x5b75de8f, sub_06c0f30(vf_718()));
        } else {
            SetFactU32(&m_facts, 0xf10d201f, sub_0106300(1));
            SetFactU32(&m_facts, 0x5b75de8f, 0xf114b39d);
        }
        SetFactU32(&m_facts, 0xc204eb24, m_female ? 0xb5e64352 : 0x3b8710d6);
        sub_00177f0(g_1565d90, this, &m_facts);
    }

    if (Unk_NetIsNetGame()) {
        if (Unk_NetPlayerTracker* t = sub_03f4800(g_15d5d40, this)) {
            SetFactBool(&m_facts, 0xd659b78a, sub_0389290(t, 0x8cfe1c46, 1.0f, NULL) > 1.3f);
            SetFactBool(&m_facts, 0xacf2d55e, (I32)floorf(sub_0389290(t, 0xacf2d55e, 0.0f, NULL)) != 0);
        }
    }
    return true;
}

// Remembers the position and the time when the player moved more than 4 m from the last one.
// @func 0x0046ce20
void PlayerBase::sub_046ce20()
{
    // INFERRED: a position helper; its inlined locators share one frame slot [V 0x46ceb7].
    auto positionWs = [](BoundFrame& bf) { return bf.GetLocatorWs().m_pos; };
    __m128 d = _mm_sub_ps(positionWs(m_boundFrame).m, field_fc0.m);
    // Q14: swapped-pair add order of the dot product.
    if (_mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3P(d, d))) > 4.0f) {
        field_fc0 = positionWs(m_boundFrame);
        field_fd0.m_frame = field_b0->m_frame;
    }
}

// @func 0x0046cef0
bool PlayerBase::sub_046cef0() const
{
    return field_b0->m_frame - field_fd0.m_frame > 0x960;
}

// INFERRED: a void slot (sub_0380350, the tail call, sets no result); the returned value is meaningless.
// @func 0x0046cf10
U64 PlayerBase::vf_500()
{
    if (Unk_NetIsNetGame())
        sub_0380350(g_1598730, this, 0);
    return 0;
}

// Locator of the object by id.  UNRESOLVED calling form (see NdGameObject::vf_258): rdi = result Locator,
// rsi = the object, edx = the id.
// @func 0x0046cf40
U64 PlayerBase::vf_258(U64 a1, U64 a2)
{
    Locator* pOut = (Locator*)this;
    PlayerBase* pObj = (PlayerBase*)a1;
    const U32 id = (U32)a2;

    void* pAttach = sub_07e3df0(pObj);
    if (id == 0xb7483642 || id == 0x0fb430ff) {
        Unk_Vec4 rot = pObj->m_boundFrame.GetLocatorWs().m_rot;
        pOut->m_pos = pObj->field_fa0;
        pOut->m_rot = rot;
        return (U64)pOut;
    }
    if (id == 0x4fd13579) {
        bool b = UNK_VCALL(bool, pObj, 0x668)(pObj);
        if (pAttach && !b) {
            *pOut = GetLocator(pAttach, FindAttachPoint(pObj, 0x25e2f760));
            pOut->m_pos = _mm_add_ps(pOut->m_pos.m, _mm_setr_ps(0.0f, 0.15f, 0.0f, 0.15f));
            return (U64)pOut;
        }
    }
    if (id == 0x4fd13579 || id == 0x3664cf97) {
        Unk_Vec4 rot = pObj->m_boundFrame.GetLocatorWs().m_rot;
        pOut->m_pos = pObj->field_fb0;
        pOut->m_rot = rot;
        return (U64)pOut;
    }
    // Direct (non-virtual) call of the parent's slot 0x7e13a0 with the same registers.
    ((Character*)(void*)pOut)->Character::vf_258(a1, a2);
    return (U64)pOut;
}

// Effect of a hit on an armor piece: while hits are left +0x3c, else +0x40 or (sub_00a2a40) +0x44.
static inline U32 ArmorEffect(const Unk_PlayerArmor* pArmor, const Unk_NetAttack* pAttack)
{
    const Unk_NetArmorDef* pDef = pArmor->m_pDef;
    if (pArmor->m_hits != 0)
        return pDef->m_effect3c;
    return sub_00a2a40(pAttack) ? pDef->m_effect44 : pDef->m_effect40;
}

// Net damage reached armor piece a2 (0 / 1): stamps the HUD, spawns the hit effect and shows as many of the
// piece's hidden meshes as the lost hits are worth (the meshes that stay hidden: ceil(hits left / hits per mesh)).
// a1: the attack (Unk_NetAttack).
// @func 0x0046d040
void PlayerBase::vf_8e0(U64 a1, U64 a2)
{
    const Unk_NetAttack* pAttack = (const Unk_NetAttack*)a1;
    const I32 armor = (I32)a2;

    const Unk_PlayerArmor* aArmor = (const Unk_PlayerArmor*)vf_8f0();
    const Unk_NetArmorDef* pDef = aArmor[armor].m_pDef;
    if (!pDef)
        return;
    IDrawControl* pDc = DrawControl(this);
    if (!pDc)
        return;
    I32 numHidden = 0;
    for (U32 i = 0; i < pDef->m_numMeshes; ++i)
        numHidden += sub_0ad00f0(pDc, pDef->m_meshIds[i], -1);

    if (armor == 0)
        UNK_AT(I32, UNK_AT(U8*, g_15ff120, 0x568), 0x11a0) = g_156a480->field_a0;
    else if (armor == 1)
        UNK_AT(I32, UNK_AT(U8*, g_15ff120, 0x568), 0x11a4) = g_156a480->field_a0;

    if (numHidden == 0)
        return;
    const Unk_CustomPart* pPart = sub_046ba30(armor);
    if (!pPart || !pPart->m_pArmor)
        return;

    sub_046d4b0(pAttack, armor);

    U32 hits = aArmor[armor].m_hits;
    if (hits > (U32)(I32)__builtin_ceilf((float)pDef->m_maxHits * pDef->m_meshScale))
        return;
    I32 hitsPerMesh = aArmor[armor].m_numMeshes;
    if (hitsPerMesh <= 0)
        return;
    U64 numMeshes = pDc->m_numMeshes;
    if (numMeshes == 0)
        return;
    I32 numToShow = numHidden - (I32)(I64)__builtin_ceilf((float)hits / (float)hitsPerMesh);
    for (U64 i = 0; i < numMeshes && numToShow != 0; ++i) {
        U32 meshId = pDc->m_pMeshes[i].m_lods[0].m_meshId;
        if (!sub_0ad00f0(pDc, meshId, -1))
            continue;
        if (!sub_003ba90(pPart->m_pArmor, meshId))
            continue;
        U64* pMask = m_hiddenMeshes;   // one word; the index is not checked
        pMask[i >> 6] &= ~(1ull << (i & 63));
        sub_0acfe00(pDc, meshId, -1);
        --numToShow;
    }
}

// Hit effect of an armor piece at the attack's position, facing along +0xe0.
// @func 0x0046d4b0
Process* PlayerBase::sub_046d4b0(const Unk_NetAttack* pAttack, I32 armor)
{
    const Unk_PlayerArmor* aArmor = (const Unk_PlayerArmor*)vf_8f0();
    if (!aArmor[armor].m_pDef)
        return NULL;
    U32 effectId = ArmorEffect(&aArmor[armor], pAttack);
    Locator loc;
    loc.m_rot = sub_0c6e230(UNK_AT(const Unk_Vec4, pAttack, 0xe0), Unk_Vec4(_mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f)), true);
    loc.m_pos = UNK_AT(const Unk_Vec4, pAttack, 0xc0);
    return sub_046d570(&loc, effectId);
}

// Spawns effect process 0x3d0bd91d at a world locator, with the player as owner and its bound body.
// @func 0x0046d570
Process* PlayerBase::sub_046d570(const Locator* pLoc, U32 effectId)
{
    struct Args   // spawn argument +0x28 of type 0x3d0bd91d [V]
    {
        U32               m_effectId;   // +0x00
        U8                pad_04[0xc];
        Locator           m_loc;        // +0x10
        Unk_ProcessHandle m_hOwner;     // +0x30
        RigidBodyHandle   m_hBody;      // +0x40
        U8                field_50;     // +0x50
    };
    Args args;
    args.m_hOwner = HandleOf(this);
    args.m_effectId = effectId;
    RigidBodyHandle hBody;
    sub_0a6dec0(&hBody, sub_07cdf20());
    args.m_hBody.m_pBody = hBody.m_pBody;
    args.m_hBody.m_id = hBody.m_id;
    args.m_loc.m_pos = pLoc->m_pos;
    args.m_loc.m_rot = pLoc->m_rot;
    args.field_50 = 1;
    Unk_SpawnInfo_14ed1f0 info(0x3d0bd91d, g_1769bb0.field_f8, NULL, &args);
    return sub_0a80bb0(&info, NULL);
}

// INFERRED inline: three random numbers in [-0.25, 0.25) as (a, b, c, b).
static inline Unk_Vec4 RandomOffset()
{
    float a = (sub_0104b10() + -0.5f) * 0.5f;
    float b = (sub_0104b10() + -0.5f) * 0.5f;
    float c = (sub_0104b10() + -0.5f) * 0.5f;
    return _mm_setr_ps(a, b, c, b);
}

// An armor piece breaks: piece 1 first drops prop type 5 along pDir; then the piece's debris looks are
// spawned at their attach points and pushed away from the player, with an effect each and one sound.
// @func 0x0046d650
void PlayerBase::sub_046d650(const Unk_Vec4* pDir, I32 armor)
{
    if (!m_isCustomPlayer)
        return;

    if (armor == 1) {
        Unk_GamePropCtrl* pCtrl = field_fe0;   // not tested
        if (NdAttachableObject* pProp = (NdAttachableObject*)pCtrl->sub_07a9990(pCtrl->sub_07a96d0(5))) {
            Unk_Vec4 dir = UnkV_NormalizeOr(pDir->m, UnkV_Dot3(pDir->m, pDir->m), _mm_setzero_ps());
            Unk_Vec4 rnd = RandomOffset();
            pProp->sub_07d6dc0(&dir, &rnd, false, false, 0.0f);
            pProp->ChangeParentProcess(this);
            UNK_AT(U8, pProp, 0x54d) |= 2;
            field_fe0->sub_07aa040(pProp);
        }
    }

    I32 slot = SlotOfArmor(armor);
    if (slot == 0xd)
        return;
    Unk_Vec4 pos = m_boundFrame.GetLocatorWs().m_pos;
    // The part index is the one of category sub_03e72e0(1), whatever the slot is.
    const Unk_CustomPart* pPart =
        GetPart(g_15d38c0, m_custom.m_type, m_custom.field_01, slot, m_custom.PartIndex(sub_03e72e0(1)), false);
    if (!pPart || !pPart->m_pArmor || !pPart->m_pArmor->m_pDebrisLooks || !pPart->m_pArmor->m_pDebrisAttach)
        return;
    I64 numLooks = pPart->m_pArmor->m_pDebrisLooks->m_count;
    I64 numAttach = pPart->m_pArmor->m_pDebrisAttach->m_count;
    bool soundDone = false;
    for (I64 i = 0; i < numLooks && i < numAttach; ++i) {
        Locator loc = sub_0a058f0((const Unk_AttachSystem*)sub_07e05f0(this), pPart->m_pArmor->m_pDebrisAttach->m_items[i]);
        Unk_SpawnInfo_14ed1f0 info(0x2db62a42, this, &loc);
        info.field_60 = pPart->m_pArmor->m_pDebrisLooks->m_items[i];
        if (NdGameObject* pObj = (NdGameObject*)sub_0a80bb0(&info, NULL)) {
            if (Unk_CompositeBodyBodies* pBody = (Unk_CompositeBodyBodies*)pObj->field_210) {
                sub_091c500(pBody, 3);
                sub_091dd60(pBody, 0xc);
                // Pushed away from the player's vertical axis, at the height of the attach point.
                __m128 center = _mm_blend_ps(pos.m, loc.m_pos.m, 2);
                for (U64 j = 0; j < pBody->m_numBodies; ++j) {
                    RigidBody* pRb = (RigidBody*)(pBody->m_pBodies + j * 0x120);
                    __m128 d = _mm_sub_ps(pRb->m_loc.m_pos.m, center);
                    Unk_Vec4 dir = UnkV_NormalizeOr(d, UnkV_Dot3(d, d), _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f));
                    Unk_Vec4 rnd = RandomOffset();
                    sub_090bda0(pRb, dir, rnd);
                }
            }
            if (float* p = (float*)pObj->field_2d8) {
                p[3] = 1.0f;
                p[4] = 1.0f;
            }
        }
        sub_046d570(&loc, pPart->m_pArmor->m_effect40);
        if (!soundDone) {
            U8 sfxInfo[0x220] __attribute__((aligned(16)));
            sub_0703250(sfxInfo, 0x4b733a8d, loc.m_pos, 0);
            sub_0a80bb0((Unk_ProcessSpawnInfo*)sfxInfo, NULL);
            soundDone = true;
        }
    }
}

// Look slot of an armor piece (0xd: none).
// @func 0x0046dbd0
I32 PlayerBase::sub_046dbd0(I32 armor) const
{
    return SlotOfArmor(armor);
}

// Equips the armor of look slot 0 / 1.
// @func 0x0046dbf0
bool PlayerBase::vf_9b8(I32 slot)
{
    if (!m_isCustomPlayer)
        return false;
    I32 armor = ArmorOfSlot(slot);
    if (armor == -1)
        return false;
    const I32 type = m_custom.m_type;
    const I32 b = m_custom.field_01;
    const Unk_CustomPart* pPart = GetPart(g_15d38c0, type, b, slot, m_custom.PartIndex(sub_03e72e0(slot)), false);
    if (!pPart)
        return false;
    m_hasArmor[armor] = true;
    if (m_pArmor) {
        if (pPart->m_pArmor) {
            I32 hitsPerMesh = 0;
            if (pPart->m_pArmor->m_numMeshes != 0)
                hitsPerMesh = (I32)__builtin_ceilf((float)sub_003bc50(pPart->m_pArmor) / (float)(I32)pPart->m_pArmor->m_numMeshes);
            m_pArmor[armor].Set(pPart->m_pArmor, pPart->m_pArmor->m_maxHits, hitsPerMesh, true);
        } else {
            m_pArmor[armor].Set(NULL, 0, 0, false);
        }
    }
    return true;
}

// Armor piece of a look slot (-1: none).
// @func 0x0046dd40
I32 PlayerBase::sub_046dd40(U32 slot) const
{
    // Q14: Match the branch order at the return.
    return slot == 1 ? 0 : (slot == 0 ? 1 : -1);
}

// Removes the armor of look slot 0 / 1.  m_pArmor is not tested.
// @func 0x0046dd60
bool PlayerBase::vf_9c0(I32 slot)
{
    if (!m_isCustomPlayer)
        return false;
    // Q14: Slot 1 selects armor 0, slot 0 selects armor 1, and other slots have no armor.
    const I32 armor = slot == 1 ? 0 : slot == 0 ? 1 : -1;
    if (armor == -1)
        return false;
    m_hasArmor[armor] = false;
    m_pArmor[armor].Set(NULL, 0, 0, false);
    return true;
}

// Hits left of the armor of look slot 0 / 1, as a fraction.
// @func 0x0046ddd0
float PlayerBase::vf_9c8(I32 slot)
{
    // Q14: Slot 1 selects armor 0, slot 0 selects armor 1, and other slots have no armor.
    I32 armor = slot == 1 ? 0 : slot == 0 ? 1 : -1;
    if (armor == -1)
        return 0.0f;
    const Unk_PlayerArmor* aArmor = (const Unk_PlayerArmor*)vf_8f0();
    if (!aArmor)
        return 0.0f;
    if (!m_hasArmor[armor])
        return 0.0f;
    const Unk_NetArmorDef* pDef = aArmor[armor].m_pDef;
    if (!pDef)
        return 0.0f;
    return (float)(U32)aArmor[armor].m_hits / (float)pDef->m_maxHits;
}

static inline bool IsHandleAlive(const Unk_ProcessHandle& h)
{
    return h.m_pRec && h.m_id != 0 && h.m_pRec->m_pProcess && h.m_pRec->m_pProcess->field_8c == h.m_id;
}

// First look of a list of four that is loaded, else the first one.
static inline U32 FirstLoadedLook(const U32 (&ids)[4], U32 lookId)
{
    for (I32 i = 0; i < 4; ++i) {
        if (sub_07a0260(g_1524a70.field_48, ids[i]))
            return ids[i];
    }
    return lookId;
}

// Sends an event with the player's handle as its only parameter; the answer is not used.
static inline void SendPlayerEvent(StringId32 message, const Process* pPlayer, Process* pTarget)
{
    Unk_BoxedValue p0, p1, p2, p3, answer;
    sub_0becb20(Unk_AsBoxed(&p0), HandleOf(pPlayer));
    p1.m_value = 0;
    p1.m_type = 0;
    p2.m_value = 0;
    p2.m_type = 0;
    p3.m_value = 0;
    p3.m_type = 0;
    sub_0a71ca0(&answer, NULL, 0, message, pTarget->m_pHandle, pTarget->field_8c, &p0, &p1, &p2, &p3);
}

// Drops a copy of prop type 2 (the backpack [I]) at the prop, or at pLoc without one; a previous copy is
// killed first.  The look comes from the prop definition, else from the story / g_156aad0 tables.
// @func 0x0046de50
void PlayerBase::sub_046de50(const Locator* pLoc)
{
    if (IsHandleAlive(field_ff8)) {
        sub_0a7f5c0(field_ff8.m_pRec, field_ff8.m_id);
        field_ff8.m_pRec = NULL;
        field_ff8.m_id = 0;
    }
    Locator loc = *pLoc;
    const U8* pDef = NULL;
    I32 index = field_fe0->sub_07a96d0(2);
    if (index != -1) {
        if (NdLocatableObject* pProp = (NdLocatableObject*)field_fe0->sub_07a9990(index))
            loc = pProp->m_boundFrame.GetLocatorWs();
        pDef = field_fe0->sub_07a9a80(index);
    }
    Unk_SpawnInfo_14ed1f0 info(0x5b589fc6, g_1769bb0.field_f8, &loc);
    info.field_60 = 0xc726b0dc;

    struct Entry { U64 field_00; U32 m_lookId; U32 pad_0c; };   // 0x10 bytes
    const Unk_DcList<Entry>* pList = NULL;
    I32 listIndex = 0;
    const U8* pDefLook = pDef ? UNK_AT(const U8* const, pDef, 0x88) : NULL;
    if (pDefLook) {
        info.field_60 = UNK_AT(const U32, pDefLook, 0x18);
    } else if (Process* pPlayer = sub_049c950(this)) {
        if (sub_049e590(pPlayer))
            info.field_60 = 0x9c4007d6;
        if (g_156aad0.m_14 >= 0 && sub_049e590(pPlayer) && sub_0810ac0().m_value != g_1647ac4.m_value) {
            pList = UNK_AT(const Unk_DcList<Entry>* const, LookupPointer(0xecf46f98), 0x48);
            listIndex = g_156aad0.m_14;
        } else if (g_156aad0.m_0c >= 0 && !sub_049e590(pPlayer) && sub_0810ac0().m_value != g_1647ac4.m_value) {
            pList = UNK_AT(const Unk_DcList<Entry>* const, LookupPointer(0x9cb6ad64), 0x48);
            listIndex = g_156aad0.m_0c;
        }
    }
    if (pList && listIndex < pList->m_count) {
        info.field_60 = pList->m_items[listIndex].m_lookId;
    } else {
        if (info.field_60 == 0x9c4007d6) {
            const U32 ids[4] = { 0x9c4007d6, 0xef5b74f0, 0x59ebe65b, 0x505bb818 };
            info.field_60 = FirstLoadedLook(ids, info.field_60);
        }
        if (info.field_60 == 0xc726b0dc) {
            const U32 ids[4] = { 0xc726b0dc, 0xeed0e593, 0x60c0a8ec, 0x6970f6af };
            info.field_60 = FirstLoadedLook(ids, info.field_60);
        }
    }

    Process* pObj = sub_0a80bb0(&info, NULL);
    if (!pObj)
        return;
    UNK_VCALL(void, pObj, 0x678, U32)(pObj, 1);
    UNK_VCALL(void, pObj, 0x670, U32)(pObj, vf_4c8());
    sub_0ad0930(sub_07e0050(pObj), 0x820);
    SendPlayerEvent(0x41e4f473, this, pObj);
    if (Unk_NetIsNetGame()) {
        sub_07e6440((NdGameObject*)pObj, (U64)sub_03f4800(g_15d5d40, this));
        if (field_30 == 0xf2c86c22)
            SendPlayerEvent(0x312861c1, this, pObj);
    }
    field_ff8.m_pRec = pObj->m_pHandle;
    field_ff8.m_id = pObj->field_8c;
}

// Kills the dropped prop.
// @func 0x0046e3d0
void PlayerBase::sub_046e3d0()
{
    if (IsHandleAlive(field_ff8)) {
        sub_0a7f5c0(field_ff8.m_pRec, field_ff8.m_id);
        field_ff8.m_pRec = NULL;
        field_ff8.m_id = 0;
    }
}

// Limb table returned by slot +0x9d0.
struct Unk_PlayerLimb        // 0x40 bytes [V 0x46e507]
{
    U8         pad_00[0x30];
    StringId32 m_limbId;     // +0x30 [V]
    StringId32 m_jointId;    // +0x34 [V]
    U8         pad_38[8];
};
struct Unk_PlayerLimbList { U32 m_count; U32 pad_04; const Unk_PlayerLimb* m_items; };
// Hits of an attack record: count +0xb4, then 0x50-byte entries from +0xd0.
struct Unk_AttackHit
{
    Unk_Vec4        m_vec;       // +0x00 [V] scaled by 5 as the impulse
    U8              pad_10[0x10];
    RigidBodyHandle m_hBody;     // +0x20 [V]
    U8              pad_30[0x20];
};

// Gives every hit on a limb's rigid body to a Dismemberment member; true when one of the calls was.  The
// attack kind 0x6c1ec28e is excluded.  (The same code twice in the original, with different members.)
// Q14: the member is a template argument so that each caller gets its own copy of the body, as the
// originals do (0x46e430 and 0x46e630 each hold the full 501-byte body).
template<bool (Unk_PlayerDismemberment::*pfnHit)(const Unk_DismembermentHit*)>
static inline bool HitLimbs(PlayerBase* p, const Unk_NetAttack* pAttack)
{
    if (pAttack->m_sourceWeaponId == 0x6c1ec28e)
        return false;
    Unk_PlayerDismemberment* pDis = (Unk_PlayerDismemberment*)p->vf_780();
    if (!pDis)
        return false;
    const Unk_PlayerLimbList* pLimbs = (const Unk_PlayerLimbList*)p->vf_9d0();
    if (!pLimbs)
        return false;
    bool res = false;
    for (U64 i = 0; i < UNK_AT(const U32, pAttack, 0xb4); ++i) {
        const Unk_AttackHit* pHit = &((const Unk_AttackHit*)((const U8*)pAttack + 0xd0))[i];
        for (U32 j = 0; j < pLimbs->m_count; ++j) {
            const Unk_PlayerLimb* pLimb = &pLimbs->m_items[j];
            I32 joint = sub_07e00e0(p, pLimb->m_jointId);
            I32 body = sub_091c710(p->field_210, joint);
            if (body == -1)
                continue;
            const U8* pBody = ((const Unk_CompositeBodyBodies*)p->field_210)->m_pBodies + (U64)(U32)body * 0x120;
            if ((const U8*)pHit->m_hBody.ToBody() != pBody)
                continue;
            Unk_DismembermentHit hit;
            hit.field_20 = 1;
            hit.field_21 = 1;
            hit.field_22 = 0;
            hit.m_limbId = pLimb->m_limbId;
            hit.m_kind = g_10ac890;
            hit.m_impulse = _mm_mul_ps(_mm_set1_ps(5.0f), pHit->m_vec.m);
            if ((pDis->*pfnHit)(&hit))
                res = true;
        }
    }
    return res;
}

// @func 0x0046e430
bool PlayerBase::sub_046e430(const Unk_NetAttack* pAttack)
{
    return HitLimbs<&Unk_PlayerDismemberment::sub_01ad100>(this, pAttack);
}

// @func 0x0046e630
bool PlayerBase::sub_046e630(const Unk_NetAttack* pAttack)
{
    return HitLimbs<&Unk_PlayerDismemberment::sub_01adc90>(this, pAttack);
}

// INFERRED inline: whether mesh i is to be shown: a mesh of the custom look with its hidden byte set only when
// the dismemberment object reports it, any other mesh unless that object reports it or its hidden bit is set.
static inline bool ShouldShowMesh(const PlayerBase* p, Unk_PlayerDismemberment* pDis, U32 i, U32 meshId)
{
    bool hidden = false;
    for (I64 slot = 0; slot < 13; ++slot) {
        for (I32 j = 0; j < 5; ++j) {
            if (p->m_customLook.m_mesh[slot][j].m_meshId == meshId) {
                hidden = p->m_customLook.m_hidden[slot][j] != 0;
                goto found;
            }
        }
    }
found:
    bool dis = pDis && pDis->sub_01ad0f0(i);
    if (hidden)
        return dis;
    if (dis)
        return false;
    const U64* pMask = p->m_hiddenMeshes;   // one word; the index is not checked
    return ((pMask[i >> 6] >> (i & 63)) & 1) == 0;
}

// Shows the model's meshes in a view; mesh 0x4be86cbb replaces mesh field_6e8 while field_6e0 is set, and mesh
// 0x21c9b933 follows buff 0x6d3f69a5.
// @func 0x0046e830
void PlayerBase::sub_046e830(I32 view)
{
    IDrawControl* pDc = DrawControl(this);
    if (!pDc)
        return;
    Unk_PlayerDismemberment* pDis = (Unk_PlayerDismemberment*)vf_780();
    U32 n = pDc->m_numMeshes;
    for (U32 i = 0; i != n; ++i) {
        U32 meshId = pDc->m_pMeshes[i].m_lods[0].m_meshId;
        if (meshId == g_15dfd70) {
            if (field_6e0) {
                sub_0acfe00(pDc, meshId, -1);
                meshId = field_6e8;
            }
            sub_0acf9a0(pDc, meshId, -1);
        } else if (ShouldShowMesh(this, pDis, i, meshId)) {
            ShowMesh(pDc, i, view);
        }
    }
    if (g_151dbf8.sub_038d710(0x6d3f69a5, HandleOf(this), 0, NULL) != 0) {
        sub_0acff00((IDrawControl*)field_148, 0x21c9b933);
        sub_0acfe00(field_148, 0x21c9b933, -1);
    } else {
        sub_0acf9a0(field_148, 0x21c9b933, -1);
    }
}

// The same for the main view.
// @func 0x0046eb70
void PlayerBase::sub_046eb70()
{
    IDrawControl* pDc = DrawControl(this);
    if (!pDc)
        return;
    Unk_PlayerDismemberment* pDis = (Unk_PlayerDismemberment*)vf_780();
    U32 n = pDc->m_numMeshes;
    for (U32 i = 0; i != n; ++i) {
        U32 meshId = pDc->m_pMeshes[i].m_lods[0].m_meshId;
        if (meshId == g_15dfd70) {
            if (field_6e0) {
                sub_0acff00(pDc, meshId);
                meshId = field_6e8;
            }
            sub_0acfaa0(pDc, meshId);
        } else if (ShouldShowMesh(this, pDis, i, meshId)) {
            EnableMeshInMainView(pDc, i);
        }
    }
    if (g_151dbf8.sub_038d710(0x6d3f69a5, HandleOf(this), 0, NULL) != 0)
        sub_0acff00((IDrawControl*)field_148, 0x21c9b933);
    else
        sub_0acfaa0((IDrawControl*)field_148, 0x21c9b933);
}

// Passes slot +0x298 on to the props and, through slot +0x9a0, to the weapons [I].
// @func 0x0046ee70
void PlayerBase::vf_298(U64 a1, U64 a2)
{
    Character::vf_298(a1, a2);
    if (field_fe0) {
        for (U32 i = 0; i < field_fe0->m_size; ++i) {
            if (Process* pProp = field_fe0->sub_07a9990(i))
                UNK_VCALL(void, pProp, 0x298, U64, U32)(pProp, a1, (U32)a2);
        }
    }
    vf_9a0(a1, (U32)a2);
}

// 0x80 while a melee process exists (slot +0x7f8), else the U16 right behind this class (+0x1018), which both
// subclasses have.
// @func 0x0046eef0
U16 PlayerBase::sub_046eef0()
{
    if (UNK_VCALL(Process*, this, 0x7f8)(this))
        return 0x80;
    return UNK_AT(U16, this, 0x1018);
}

// @func 0x0046ef20
U32 PlayerBase::vf_4e8()
{
    return 0xf62a5ddb;
}

// PlayerBase is abstract: no instance.
// @func 0x0046ef30
static void* PlayerBase_TypeFactory()
{
    return NULL;
}

// @func 0x0046ef40
Character* sub_046ef40(Process* p)
{
    Character* pResult = NULL;
    if (p != NULL && Unk_TypeRecordIsA(p->field_38, g_15dfea8))
        pResult = (Character*)p;
    return pResult;
}

// @func 0x0046ef80
const PlayerBase* sub_046ef80(const Process* p)
{
    const PlayerBase* pResult = NULL;
    if (p != NULL && Unk_TypeRecordIsA(p->field_38, g_15dfea8))
        pResult = (const PlayerBase*)p;
    return pResult;
}

// Static initialiser of the TU: four words (0x15dfd60..0x15dfd6c), the mesh id 0x15dfd70, the empty swap
// queue and the type record.
// @func 0x0046efc0 sym=_GLOBAL__sub_I_player_base.cpp
static void sub_046efc0()
{
    g_15dfd60[0] = 0;
    g_15dfd60[1] = 0x96;
    g_15dfd60[2] = 0x12c;
    g_15dfd60[3] = 0x12c;
    g_15dfd70 = 0x4be86cbb;
    for (I32 i = 0; i < 16; ++i) {
        g_15dfda0[i].m_pRec = NULL;
        g_15dfda0[i].m_id = 0;
    }
    static const char kName[] = "PlayerBase";
    StringId32 id = StringToStringId(kName, true);
    sub_0beb8e0((Unk_TypeRecord*)g_15dfea8, (void*)kName, id, (Unk_TypeCreateFn)PlayerBase_TypeFactory, 0x10000,
                StringToStringId("Character", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, g_15dfea8, g_1520448);
}
// Q14: internal linkage, so the constructor is inlined into the static initialiser.
namespace {
struct Unk_Init465 { Unk_Init465() { sub_046efc0(); } } s_init465;
}  // namespace
