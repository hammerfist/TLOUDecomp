// t1ps4/src/game/player/process-character-sync.cpp (TU 562, 0x57ddb0..0x57eb6b, 27 functions).
// Reconstruction by o55-gply-10.  Path from the unique source path string of the TU (the assert
// file string of AddCharacter / RemoveCharacter).
//
// ProcessCharacterSync [N: type registration, parent NdGameObject, 0x400 bytes, vtable
// vt_14bf240]: a game object that holds up to kMaxSyncChar (2) characters.  AddCharacter stores
// a character's handle, makes this process the owner of the character's anim data (+0xa0/+0xa8),
// sets bit 0 of its +0x178 word and clears bit 6 of its flag byte, remembering the old values;
// RemoveCharacter (and vf_158 for all) puts them back.  The process's Process slot +0xa8
// (sub_057de20, buckets 2 / 3 / 4) runs, for each character under that character's context, its
// vf_340 (then copies the character's world locator into its anim data), vf_348 and vf_350,
// whose own bodies are empty here.  Class declaration: unk/game-player.h.
// ProcessPlayerGrapple (vt_14c6d50) derives from it.
//
// Vtable 0x14bf240 (+0x10): D1 0x57ea40, D0 0x57ea50, +0x58 0x57ea30, +0x60 0x57ddb0, +0xa8
// 0x57de20, +0x158 0x57e300, +0x340/+0x348/+0x350 0x57ddf0/0x57de00/0x57de10, +0x648..+0x668
// 0x57e470, 0x57e5e0, 0x57e710, 0x57ea70, 0x57ea80; other slots NdGameObject's.
// State vtable 0x14bf8d0: D1 0x57ea90, D0 0x57eaa0, OnEvent 0xa7d4c0, Enter 0x7e9990, Exit
// 0x1bca0, Update 0x57e8b0, Relocate 0xa7d4d0.
//
// Process slot +0xa8 is declared `void vf_a8()` on Process (unk/process.h), but this override reads
// a third argument (edx: 2, 3, 4), as Character's 0x7bf4b0 does; it is written as the free function
// sub_057de20 like character.cpp's sub_07bf4b0 (proposal: give Process::vf_a8 the parameters
// (U32, U32) and make it an override here).
//
// Original bug kept: RemoveCharacter shifts the handles of the later slots down but not the saved
// values field_3d8 / field_3dc, so after removing slot 0 the remaining character is restored
// with the values saved for the removed one.
//
// Names with evidence: ProcessCharacterSync, Active (registration strings), AddCharacter,
// RemoveCharacter, m_numChars, kMaxSyncChar (assert text).  Others are placeholders.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"        // Process, Unk_ProcessFromHandle, sub_0a7e220, sub_0a7e280, sub_0a7f5a0
#include "unk/game-object.h"    // NdGameObject, Unk_ProcessStateObj, sub_07dcc00, sub_07e99a0, sub_001b9a0
#include "unk/bound-frame.h"    // BoundFrame, Locator
#include "unk/anim-layer.h"     // Unk_AnimData, g_172ad80
#include "unk/gamelib-script.h" // sub_07dea90
#include "unk/ndlib-util.h"     // StringToStringId
#include "unk/game-player.h"    // ProcessCharacterSync, sub_04b9670, g_17697a0

void* operator new(size_t size);
inline void* operator new(size_t, void* p) noexcept { return p; }

#define PROCESS_CHARACTER_SYNC_FILE \
    "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/process-character-sync.cpp"

Unk_TypeRecord  g_15f7748;
Unk_StateRecord g_15f77d8;

// INFERRED: the anim data of an object's anim control (control +0x18).  [V 0x57df41]
static inline Unk_AnimData* AnimDataOf(NdGameObject* pObj)
{
    return *(Unk_AnimData**)((U8*)sub_07dcc00(pObj) + 0x18);
}

// INFERRED helper: the handle names a live process (same tests as Unk_ProcessFromHandle, without
// the access hooks), as inlined in AddCharacter.  [V 0x57dea7..0x57df25]
static inline bool HandleValid(const Unk_ProcessHandle& h)
{
    if (h.m_pRec == NULL || h.m_id == 0)
        return false;
    Process* p = h.m_pRec->m_pProcess;
    return p != NULL && p->field_8c == h.m_id;
}

// INFERRED helper: handle {record, id} of p, {NULL, 0} for NULL (same shape as unk/game-net.h's
// Unk_NetHandleOf).  [V 0x57e239..0x57e256]
static inline Unk_ProcessHandle HandleOf(const Process* p)
{
    Unk_ProcessHandle h;
    h.m_pRec = NULL;
    h.m_id = 0;
    if (p) {
        h.m_pRec = p->m_pHandle;
        h.m_id = p->field_8c;
    }
    return h;
}

// @func 0x0057ddb0
// Init: no characters; register with the anim manager (flags 0x1c), then NdGameObject's.
I32 ProcessCharacterSync::vf_60(Unk_ProcessSpawnInfo* pInfo)
{
    m_numChars = 0;
    sub_04b9670(g_172ad80, this, 0x1c);
    return NdGameObject::vf_60(pInfo);
}

// @func 0x0057ddf0
void ProcessCharacterSync::vf_340()
{
}

// @func 0x0057de00
void ProcessCharacterSync::vf_348()
{
}

// @func 0x0057de10
void ProcessCharacterSync::vf_350()
{
}

// @func 0x0057de20
// Process slot +0xa8: per-bucket update; buckets 2 / 3 / 4 run the characters' vf_340 / vf_348 /
// vf_350 (bucket meaning [I]).  a1 is not read.
void sub_057de20(ProcessCharacterSync* self, U64 a1, U32 bucket)
{
    (void)a1;
    switch (bucket) {
    case 2: self->vf_648(); break;
    case 3: self->vf_650(); break;
    case 4: self->vf_658(); break;
    }
}

// @func 0x0057e220
// Make pOwner the owner of pChar's anim data, save its +0x178 word (low 16 bits) in *pSaved, set
// its bit 0 and clear bit 6 of the flag byte.  Returns the old flag byte.  No callers (inlined
// into AddCharacter and Active::Update).
U8 sub_057e220(Process* pOwner, NdGameObject* pChar, U16* pSaved)
{
    Unk_AnimData* pAnim = AnimDataOf(pChar);
    const Unk_ProcessHandle h = HandleOf(pOwner);
    pAnim->m_hOwnerRec = h.m_pRec;
    pAnim->m_hOwnerId = h.m_id;
    const U32 v = pAnim->m_178;
    const U8 flags = (U8)pAnim->m_flags;
    *pSaved = (U16)v;
    pAnim->m_flags &= ~0x40;
    pAnim->m_178 = v | 1;
    return flags;
}

// @func 0x0057e2a0
// Give pChar its anim data back: owner = pChar itself, flags and +0x178 restored.  self is not
// read.  No callers (inlined into RemoveCharacter and vf_158).
void sub_057e2a0(ProcessCharacterSync* self, NdGameObject* pChar, U16 flags, U16 saved)
{
    (void)self;
    Unk_AnimData* pAnim = AnimDataOf(pChar);
    const Unk_ProcessHandle h = HandleOf(pChar);
    pAnim->m_hOwnerRec = h.m_pRec;
    pAnim->m_hOwnerId = h.m_id;
    pAnim->m_flags = flags;
    pAnim->m_178 = saved;
}

// @func 0x0057de50
void ProcessCharacterSync::AddCharacter(NdGameObject* pChar)
{
    RemoveCharacter(pChar, false);
    RECON_ASSERT(m_numChars < kMaxSyncChar, "m_numChars < kMaxSyncChar", PROCESS_CHARACTER_SYNC_FILE,
                 "AddCharacter", 0x57);
    U32 i;
    for (i = 0; i < kMaxSyncChar; i++) {
        if (!HandleValid(m_hChars[i]))
            break;
    }
    if (i == kMaxSyncChar)
        return;
    const U8 flags = sub_057e220(this, pChar, &field_3dc[i]);
    const Unk_ProcessHandle h = HandleOf(pChar);
    m_hChars[i].m_pRec = h.m_pRec;
    m_hChars[i].m_id = h.m_id;
    field_3d8[i] = flags;
    m_numChars++;
    vf_668(pChar);
}

// @func 0x0057dfe0
// INFERRED: empty function (no references found).
void sub_057dfe0()
{
}

// @func 0x0057dff0
void ProcessCharacterSync::RemoveCharacter(NdGameObject* pProcess, bool notify)
{
    RECON_ASSERT(pProcess, "pProcess", PROCESS_CHARACTER_SYNC_FILE, "RemoveCharacter", 0x73);
    for (U32 i = 0; i < m_numChars; i++) {
        if (Unk_ProcessFromHandle(m_hChars[i].m_pRec, m_hChars[i].m_id) != pProcess)
            continue;
        sub_057e2a0(this, pProcess, field_3d8[i], field_3dc[i]);
        m_hChars[i].m_pRec = NULL;
        m_hChars[i].m_id = 0;
        // Original bug kept: the saved values are not shifted with the handles.
        for (I32 j = i; j + 1 < kMaxSyncChar; j++) {
            m_hChars[j].m_id = m_hChars[j + 1].m_id;
            m_hChars[j].m_pRec = m_hChars[j + 1].m_pRec;
        }
        m_numChars--;
        if (notify)
            vf_660(pProcess);
        return;
    }
}

// @func 0x0057e280
// INFERRED: empty function (no references found).
void sub_057e280()
{
}

// @func 0x0057e290
void sub_057e290(ProcessCharacterSync* self, NdGameObject* pProcess)
{
    self->RemoveCharacter(pProcess, true);
}

// @func 0x0057e300
// Give every live character its anim data back and forget all of them, then NdGameObject's.
void ProcessCharacterSync::vf_158()
{
    for (U32 i = 0; i < m_numChars; i++) {
        NdGameObject* p = (NdGameObject*)Unk_ProcessFromHandle(m_hChars[i].m_pRec, m_hChars[i].m_id);
        if (p == NULL)
            continue;
        sub_057e2a0(this, p, field_3d8[i], field_3dc[i]);
        m_hChars[i].m_pRec = NULL;
        m_hChars[i].m_id = 0;
    }
    m_numChars = 0;
    NdGameObject::vf_158();
}

// @func 0x0057e470
// Each live character: its vf_340 under its own context, then its anim data takes its world
// locator.  Ends by re-entering this process's context.
void ProcessCharacterSync::vf_648()
{
    for (U32 i = 0; i < m_numChars; i++) {
        NdGameObject* p = (NdGameObject*)Unk_ProcessFromHandle(m_hChars[i].m_pRec, m_hChars[i].m_id);
        if (p == NULL)
            continue;
        sub_0a7e220(p, "", 0, "");
        g_17697a0[1] = g_17697a0[0];
        p->vf_340();
        Unk_AnimData* pAnim = (Unk_AnimData*)sub_07dea90(p);
        pAnim->SetLocator(p->m_boundFrame.GetLocatorWs());
        sub_0a7e280("", 0, "");
    }
    sub_0a7e220(this, "", 0, "");
}

// @func 0x0057e5e0
// Each live character's vf_348 under its own context.
void ProcessCharacterSync::vf_650()
{
    for (U32 i = 0; i < m_numChars; i++) {
        NdGameObject* p = (NdGameObject*)Unk_ProcessFromHandle(m_hChars[i].m_pRec, m_hChars[i].m_id);
        if (p == NULL)
            continue;
        sub_0a7e220(p, "", 0, "");
        g_17697a0[1] = g_17697a0[0];
        p->vf_348();
        sub_0a7e280("", 0, "");
    }
    sub_0a7e220(this, "", 0, "");
}

// @func 0x0057e710
// Each live character's vf_350 under its own context.
void ProcessCharacterSync::vf_658()
{
    for (U32 i = 0; i < m_numChars; i++) {
        NdGameObject* p = (NdGameObject*)Unk_ProcessFromHandle(m_hChars[i].m_pRec, m_hChars[i].m_id);
        if (p == NULL)
            continue;
        sub_0a7e220(p, "", 0, "");
        g_17697a0[1] = g_17697a0[0];
        p->vf_350();
        sub_0a7e280("", 0, "");
    }
    sub_0a7e220(this, "", 0, "");
}

// @func 0x0057e840 sym=_ZL28ProcessCharacterSync_FactoryPvS_
// Name: DB 'ProcessCharacterSync::$TypeFactory' [string-evidence: type record].
static void* ProcessCharacterSync_Factory(void* a, void* b)
{
    (void)a;
    if (b == NULL)
        b = operator new(sizeof(ProcessCharacterSync));
    return new (b) ProcessCharacterSync();
}

// @func 0x0057e8b0
// Re-register with the anim manager and take over every character's anim data again (the saved
// +0x178 is overwritten, the flag byte is not); a character that is gone kills the process tree.
void ProcessCharacterSync::Active::Update()
{
    sub_07e99a0((U8*)this);
    ProcessCharacterSync* self = (ProcessCharacterSync*)m_pOwner;
    sub_04b9670(g_172ad80, self, 0x1c);
    for (U32 i = 0; i < self->m_numChars; i++) {
        NdGameObject* p = (NdGameObject*)Unk_ProcessFromHandle(self->m_hChars[i].m_pRec,
                                                              self->m_hChars[i].m_id);
        if (p == NULL) {
            sub_0a7f5a0(self);
            return;
        }
        sub_057e220(self, p, &self->field_3dc[i]);
    }
}

// @func 0x0057ea00
Unk_ProcessStateObj* ProcessCharacterSync::Active::StateFactory(const Unk_StateRecord* pRecord, void* pMem)
{
    (void)pMem;
    Active* s = new Active;
    s->m_pRecord = pRecord;
    return s;
}

// @func 0x0057ea30
void ProcessCharacterSync::vf_58()
{
    sub_0a802a0(this, &g_15f77d8);
}

// @func 0x0057ea40
// @func 0x0057ea50 sym=_ZN20ProcessCharacterSyncD0Ev
ProcessCharacterSync::~ProcessCharacterSync()
{
}

// @func 0x0057ea70
void ProcessCharacterSync::vf_660(Process* pChar)
{
    (void)pChar;
}

// @func 0x0057ea80
void ProcessCharacterSync::vf_668(Process* pChar)
{
    (void)pChar;
}

// @func 0x0057ea90
// @func 0x0057eaa0 sym=_ZN20ProcessCharacterSync6ActiveD0Ev
ProcessCharacterSync::Active::~Active()
{
}

// @func 0x0057eac0 sym=_GLOBAL__sub_I_process_character_sync.cpp
// Static initialiser: type "ProcessCharacterSync" (parent NdGameObject, 0x10000), state
// "Active" (priority 4).
static void RegisterTypes()
{
    static const char kName[] = "ProcessCharacterSync";
    const StringId32 id = StringToStringId(kName, true);
    sub_0beb8e0(&g_15f7748, (void*)kName, id, ProcessCharacterSync_Factory, 0x10000,
                StringToStringId("NdGameObject", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_15f7748, g_1520448);
    sub_001b9a0(&g_15f77d8, kName, "Active", ProcessCharacterSync::Active::StateFactory,
                StringToStringId("Active", true), 4);
}
static struct Unk_Init562 { Unk_Init562() { RegisterTypes(); } } s_init562;
