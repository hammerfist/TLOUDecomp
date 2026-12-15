// shared/src/gamelib/cutscene/cutscene-table.cpp (TU 754, 0x75cd40..0x75d001, 8 functions).
// Reconstruction by opus55-nav-1.  Path from the assert strings.
//
// The table of logged-in cutscenes: a fixed array of up to 64 cutscene pointers
// (s_numLoadedCutscenes / kMaxLoadedCutscenes, both named by the assert text) plus a
// circular list of observers notified on every login / logout.  The list head is a static
// observer object (g_1520590, vtable vt_14db0f0 with the two empty defaults 0x75cff0 /
// 0x75d000).  Cutscenes are logged in from the package loader (PackageLoginResItem,
// data-loading.cpp).
//
// Names with image evidence: LoginCutscene (assert function name).  Everything else keeps a
// placeholder.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"

typedef uint8_t  U8;
typedef int32_t  I32;
typedef uint32_t U32;

#define CUTSCENE_TABLE_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/cutscene/cutscene-table.cpp"

// Art-group entry pointer target (partial). [V offsets]
struct Unk_ArtItem
{
    U8  pad_00[0x1c];
    U32 m_type;           // +0x1c 0x6d1fbc6e selects the items that are logged in
    U8  pad_20[0x20];
    U32 m_arg;            // +0x40 passed to LoginArtGroup
};

// 16-byte entry of the art group's item array. [V]
struct Unk_ArtGroupEntry
{
    U8            pad_00[8];
    Unk_ArtItem** m_ppItem;    // +0x08
};

// Art group of a cutscene (partial). [V offsets]
struct Unk_ArtGroup
{
    U8                 pad_00[0x1c];
    I32                m_numEntries;    // +0x1c
    Unk_ArtGroupEntry* m_pEntries;      // +0x20
};

// Cutscene (partial). [V offsets]
struct Unk_Cutscene
{
    U8            pad_00[0x18];
    U32           m_id;          // +0x18 INFERRED: name id (looked up by sub_075cfb0)
    U8            pad_1c[0x44];
    Unk_ArtGroup* m_pArtGroup;   // +0x60
};

// Observer: vtable + circular list links. [V]
struct Unk_CutsceneObserver
{
    constexpr Unk_CutsceneObserver() : m_pNext(nullptr), m_pPrev(nullptr) {}
    virtual void OnLogin(U32 id, Unk_Cutscene* pCutscene);     // slot 0 (0x75cff0 default)
    virtual void OnLogout(U32 id, Unk_Cutscene* pCutscene);    // slot 1 (0x75d000 default)

    Unk_CutsceneObserver* m_pNext;   // +0x08
    Unk_CutsceneObserver* m_pPrev;   // +0x10

    void Register();
    void Unregister();
};

static Unk_CutsceneObserver g_1520590;    // list head (vt_14db0f0, initialised data)

static const U32 kMaxLoadedCutscenes = 64;   // INFERRED: unsigned (the assert compares unsigned)
static I32           g_163ac00;           // s_numLoadedCutscenes
static Unk_Cutscene* g_163ac10[kMaxLoadedCutscenes];

void LoginArtGroup(Unk_ArtGroup* pGroup, U32 arg);   // anim-table.cpp
void sub_09d7700(Unk_ArtGroup* pGroup);              // anim-table.cpp, INFERRED: logout

// @func 0x0075cd40
// Static initializer of the observer list head g_1520590 (empty circular list).  The vtable
// pointer is already in the image's initialised data; only the two links are set at run time.
// INFERRED: written as a function run by a static-init object; the original is the TU's
// global initializer, whose exact source form is UNRESOLVED (clang folds a constructor).
void sub_075cd40()
{
    // Keep these as startup stores. The links are initially null.
    volatile Unk_CutsceneObserver& head = g_1520590;
    head.m_pNext = &g_1520590;
    head.m_pPrev = &g_1520590;
}
static struct Unk_Init754 { Unk_Init754() { sub_075cd40(); } } s_init754;

// @func 0x0075cd60
// INFERRED: insert this observer at the front of the list.
void Unk_CutsceneObserver::Register()
{
    m_pNext = this;   // INFERRED: dead store kept by the original (may alias the head)
    m_pNext = g_1520590.m_pNext;
    m_pPrev = &g_1520590;
    m_pNext->m_pPrev = this;
    m_pPrev->m_pNext = this;
}

// @func 0x0075cd90
// INFERRED: unlink this observer and clear its links.
void Unk_CutsceneObserver::Unregister()
{
    m_pNext->m_pPrev = m_pPrev;
    m_pPrev->m_pNext = m_pNext;
    m_pNext = NULL;
    m_pPrev = NULL;
}

// @func 0x0075cdb0
// Name: DB 'LoginCutscene' [string-evidence: assert function name].
void LoginCutscene(Unk_Cutscene* pCutscene)
{
    for (I32 i = 0; i < g_163ac00; i++) {
        if (g_163ac10[i] == pCutscene)
            return;
    }

    RECON_ASSERTF(g_163ac00 < kMaxLoadedCutscenes, "s_numLoadedCutscenes < kMaxLoadedCutscenes",
                  CUTSCENE_TABLE_FILE, "LoginCutscene", 0x2c,
                  "Tell Dylan to up the loaded cutscene limit!");
    g_163ac10[g_163ac00++] = pCutscene;

    Unk_ArtGroup* pGroup = pCutscene->m_pArtGroup;
    if (pGroup) {
        for (Unk_ArtGroupEntry* pEntry = pGroup->m_pEntries;
             pEntry != pGroup->m_pEntries + pGroup->m_numEntries; pEntry++) {
            if (pEntry->m_ppItem) {
                Unk_ArtItem* pItem = *pEntry->m_ppItem;
                if (pItem->m_type == 0x6d1fbc6e)
                    LoginArtGroup(pGroup, pItem->m_arg);
            }
        }
    }

    for (Unk_CutsceneObserver* p = g_1520590.m_pNext; p != &g_1520590; p = p->m_pNext)
        p->OnLogin(pCutscene->m_id, pCutscene);
}

// @func 0x0075cf10
// INFERRED: logout counterpart of LoginCutscene (swap-remove, art group logout, notify).
void sub_075cf10(Unk_Cutscene* pCutscene)
{
    for (I32 i = 0; i < g_163ac00; i++) {
        if (g_163ac10[i] == pCutscene) {
            g_163ac10[i--] = g_163ac10[--g_163ac00];
        }
    }

    if (pCutscene->m_pArtGroup)
        sub_09d7700(pCutscene->m_pArtGroup);

    for (Unk_CutsceneObserver* p = g_1520590.m_pNext; p != &g_1520590; p = p->m_pNext)
        p->OnLogout(pCutscene->m_id, pCutscene);
}

// @func 0x0075cfb0
// INFERRED: find a logged-in cutscene by id.
Unk_Cutscene* sub_075cfb0(U32 id)
{
    for (I32 i = 0; i < g_163ac00; i++) {
        if (g_163ac10[i]->m_id == id)
            return g_163ac10[i];
    }
    return NULL;
}

// @func 0x0075cff0
// Default (empty) OnLogin of the observer base (vt_14db0f0 slot 0).
void Unk_CutsceneObserver::OnLogin(U32, Unk_Cutscene*)
{
}

// @func 0x0075d000
// Default (empty) OnLogout of the observer base (vt_14db0f0 slot 1).
void Unk_CutsceneObserver::OnLogout(U32, Unk_Cutscene*)
{
}
