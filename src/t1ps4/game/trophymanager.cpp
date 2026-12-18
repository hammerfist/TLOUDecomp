// t1ps4/src/game/trophymanager.cpp (TU 23, 0x30be0..0x31d4d, 18 functions).
// Reconstruction by o55-gmisc-2 (17 of 18), thread loop by lead.  Path from
// the assert file string of PushOp (0x30cb5).
//
// The trophy manager (global g_15686f0, class layout in unk/game-trophy.h): game code reports
// stat changes (sub_0030ea0 with a stat id and a value); entries of the DC trophy table
// (symbol 0x57ca7e16) whose threshold is reached queue an unlock operation (PushOp) for a
// worker thread "NpTrophy Thread", through a kernel event queue whose user data packs the
// operation (high dword) and its argument (low dword).  Operation 0 initialises NP trophies,
// 1 unlocks a trophy, 3 and 4 are used for shutdown (4 by sub_0030df0).  Unlocked trophy ids
// are mirrored in m_unlocked, entries reached locally in m_awarded (shown on the HUD).
//
// Names with image evidence: PushOp (assert function name), g_pGameInfo->m_enableNpTrophies
// (assert text: g_156a488 +0x34c8), m_eventQueueId, s_eventId, m_npHandle, m_npContext (texts
// of the SDK result checks), Thread / IsPointerAligned (thread.h assert of the inlined thread
// handle constructor), the libkernel / libSceNpTrophy import names (nid-hash).
//
// Every SDK call is wrapped in a release-build result check (sub_09a6df0, returns its first
// argument) that receives the category "TrophyManager", the call text and 1.  Its declaration
// in unk/sce-net.h has the first parameter only (it is matched and owned by TU 1040); the call
// here goes through a 4-parameter view of the same function.  UNRESOLVED: its real prototype.
//
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/assert.h"
#include "unk/process.h"         // U8 .. I64, StringId32
#include "unk/startup.h"         // g_156a488, g_17152a0, g_1524a70
#include "unk/script.h"          // LookupPointer
#include "unk/game-net.h"        // g_15dee08, g_15ff120, sub_0612850, Unk_HudTrophyMsg
#include "unk/render.h"          // Unk_HudTexRef, sub_0af54e0
#include "unk/save.h"            // sub_09b0ec0
#include "unk/level.h"           // Unk_GameIface
#include "unk/sce-net.h"         // sub_09a6df0
#include "unk/sce-kernel-io.h"   // sceKernelCreateEqueue, ...
#include "unk/sce-np-trophy.h"   // sceNpTrophyDestroyHandle, ...
#include "unk/game-trophy.h"     // Unk_TrophyMgr, Unk_TrophyTable

#define TROPHYMANAGER_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/trophymanager.cpp"
#define THREAD_H_FILE      "../../shared/src\\corelib/system/platform/thread.h"

static const U32 kTrophyTableId = 0x57ca7e16;   // DC symbol of the trophy table [V]

static I32 s_eventId;   // [N assert text] 0x15686e8 (accessed rip-relative: internal)

// The result check with the arguments the image passes (see the file header).
static inline int Unk_TrophyCheck(int result, const char* text)
{
    typedef int32_t (*Fn)(int32_t, const char*, const char*, int);
    return ((Fn)&sub_09a6df0)(result, "TrophyManager", text, 1);
}

// g_pGameInfo (g_156a488) members used here [V]; unk/startup.h declares the object without its
// vtable, so slots and fields are reached by offset.  Roles [I].
static inline U32 Unk_EnableNpTrophies()
{
    return *(const U32*)((const U8*)g_156a488 + 0x34c8);   // m_enableNpTrophies [N]
}
static inline bool Unk_GameInfoSlot(U32 offset)
{
    typedef bool (*Fn)(Unk_156a488_target*);
    return ((Fn)(*(void***)g_156a488)[offset / 8])(g_156a488);
}

static inline const Unk_TrophyTable* Unk_GetTrophyTable()
{
    return (const Unk_TrophyTable*)LookupPointer(kTrophyTableId);
}
static inline const Unk_TrophyDef* Unk_GetTrophyDef(I32 index)
{
    const Unk_TrophyTable* pTable = Unk_GetTrophyTable();
    if (!pTable || index < 0 || pTable->m_count <= index)
        return NULL;
    return &pTable->m_entries[index];
}

// HUD record of a table entry: (index, icon texture) [V].
static inline void Unk_ShowTrophy(void* pHud, I32 index)
{
    const Unk_TrophyDef* pDef = Unk_GetTrophyDef(index);
    const Unk_HudTexRef tex = sub_0af54e0(pDef->m_iconId, 0);   // NULL entry not tested [V]
    Unk_HudTrophyMsg msg;
    msg.m_index = index;
    msg.m_texId = (U64)tex.m_table;
    msg.m_texIndex = tex.m_index;
    sub_0612850(pHud, &msg);
}

static void* sub_0031730(void* pArg);

// @func 0x00030be0
// INFERRED: init: queue operation 0 and find the largest trophy id of the table.
void Unk_TrophyMgr::sub_0030be0()
{
    PushOp(0, 0);
    const Unk_TrophyTable* pTable = Unk_GetTrophyTable();
    if (!pTable)
        return;
    field_184 = 0;
    I64 i = 0;   // Q14: index declared before the running maximum (register assignment)
    U32 maxId = 0;
    for (; i < pTable->m_count; i++) {
        const U32 id = (U32)pTable->m_entries[i].m_trophyId;
        if (id > maxId) {
            maxId = id;
            field_184 = id;
        }
    }
}

// @func 0x00030c50
// PushOp [N]: hand an operation to the trophy thread (started on first use).
void Unk_TrophyMgr::PushOp(U32 op, I32 data)
{
    RECON_ASSERTF(Unk_EnableNpTrophies() != 0, "g_pGameInfo->m_enableNpTrophies", TROPHYMANAGER_FILE,
                  "PushOp", 0x12a, "Save data cannot be from another user on PS4, yet we THINK it is!");
    if (op == 3)
        field_54 = 2;
    else if (op == 1 && Unk_EnableNpTrophies() == 0)
        return;
    ++s_eventId;
    Unk_TrophyCheck(sceKernelAddUserEvent(m_eventQueueId, s_eventId),
                    "sceKernelAddUserEvent(m_eventQueueId, s_eventId)");
    const U64 userData = ((U64)op << 32) | (U64)(I64)data;   // data sign-extended over op [V]
    Unk_TrophyCheck(sceKernelTriggerUserEvent(m_eventQueueId, s_eventId, (void*)userData),
                    "sceKernelTriggerUserEvent(m_eventQueueId, s_eventId, (void *)data)");
    if (!m_threadStarted) {
        m_threadStarted = true;
        Unk_ThreadAttr attr;
        attr.field_00 = 0x8000;
        attr.field_08 = 0x2bb;
        attr.m_cpuAffinity = 0xffffffff;
        attr.field_10 = 1;
        strcpy(attr.field_14, "NpTrophy Thread");
        m_thread = CreateThread(&attr, sub_0031730, this);
    }
}

// @func 0x00030de0
// INFERRED: shutdown entry used by GameCloseInternal (tail call).
void Unk_TrophyMgr::sub_0030de0()
{
    sub_0030df0();
}

// @func 0x00030df0
// INFERRED: queue operation 4, join the thread, release the NP handle / context and the queue.
void Unk_TrophyMgr::sub_0030df0()
{
    PushOp(4, 0);
    if (m_threadStarted) {
        Join(&m_thread);
        m_thread.field_00 = 0;
        m_thread.field_08 = 0;
        m_thread.pad_0c = 0;
    }
    if (m_npReady) {
        Unk_TrophyCheck(sceNpTrophyDestroyHandle(m_npHandle), "sceNpTrophyDestroyHandle(m_npHandle)");
        Unk_TrophyCheck(sceNpTrophyDestroyContext(m_npContext), "sceNpTrophyDestroyContext(m_npContext)");
    }
    Unk_TrophyCheck(sceKernelDeleteEqueue(m_eventQueueId), "sceKernelDeleteEqueue(m_eventQueueId)");
    m_eventQueueId = NULL;
}

// @func 0x00030ea0
// INFERRED: a stat changed.  For every table entry of this stat (threshold != 0, allowed in
// this game mode) whose threshold is reached (value, or its number of set bits 0..30 with flag
// bit 1): unlock its NP trophy (unless already unlocked; for network-only entries, a product
// flag 8 of +0x1cc also needs bit 5 or 6 of g_156aed8), then the platinum trophy (id 0) when
// every id 1..field_184 is unlocked; and award the entry once (points, HUD of screen 0 unless
// slot +0x50 of g_pGameInfo says no).  Nothing while g_17152a0 is set, for value 0, or when
// slot +0x30 of g_pGameInfo returns true.
void Unk_TrophyMgr::sub_0030ea0(StringId32 statId, I32 value)
{
    if (g_17152a0)
        return;
    const bool skip = Unk_GameInfoSlot(0x30);
    if (value == 0 || skip)
        return;
    const Unk_TrophyTable* pTable = Unk_GetTrophyTable();
    if (!pTable || pTable->m_count == 0)
        return;

    U32 numBits = 0;
    for (I32 b = 0; b < 31; b++) {
        if (value & (1 << b))
            numBits++;
    }
    const bool netGame = g_15dee08[0x32] != 0;

    // Signed indices compared unsigned [V jb / js / movsxd].
    for (I32 i = 0; (U32)i < (U32)pTable->m_count; i++) {
        const Unk_TrophyDef* pDef = &pTable->m_entries[i];
        if (pDef->m_statId != statId || pDef->m_threshold == 0)
            continue;
        const bool noNet = Unk_GameInfoSlot(0x20);
        const U32 flags = pDef->m_flags;
        if ((flags & 1) && noNet)
            continue;
        const U32 netOnly = flags & 1;
        if (netGame) {
            if (!netOnly)
                continue;
        } else if (netOnly) {
            continue;
        }
        if (flags & 2) {
            if (numBits < (U32)pDef->m_threshold)
                continue;
        } else if (pDef->m_threshold > value) {
            continue;
        }

        const I32 trophyId = pDef->m_trophyId;
        if (trophyId > 0 && !m_unlocked[trophyId]) {
            bool unlock = true;
            if (netOnly) {
                const U8* pCfg = (const U8*)sub_09b0ec0(g_1524a70.field_00);
                if ((pCfg[0x1cc] & 8) && !sub_006ef60(g_156aed8, 5) && !sub_006ef60(g_156aed8, 6))
                    unlock = false;
            }
            if (unlock) {
                PushOp(1, pDef->m_trophyId);
                if (!m_unlocked[0]) {
                    const U32 maxId = field_184;
                    bool all = true;
                    for (I32 j = 0; (U32)j < maxId; j++) {
                        if (j != 0 && !m_unlocked[j]) {
                            all = false;
                            break;
                        }
                    }
                    if (all)
                        PushOp(1, 0);
                }
            }
        }

        if (m_awarded[i] || (pDef->m_flags & 5))
            continue;
        m_awarded[i] = true;
        field_180 += pDef->m_points;
        if (*(const U32*)((const U8*)g_156a488 + 0x3508) == 0)   // [V] role [I]
            continue;
        if (Unk_GameInfoSlot(0x50))
            continue;
        Unk_ShowTrophy(g_15ff120, i);
    }
}

// @func 0x000312a0
// INFERRED: show table entry `index` on the HUD of `screen`.
void Unk_TrophyMgr::sub_00312a0(I32 screen, I32 index)
{
    Unk_ShowTrophy(g_15ff120 + (I64)screen * 0x5f0, index);
}

// @func 0x00031310
// INFERRED: re-evaluate every table entry with its own threshold.
void Unk_TrophyMgr::sub_0031310()
{
    const Unk_TrophyTable* pTable = Unk_GetTrophyTable();
    if (!pTable || pTable->m_count == 0)
        return;
    for (U32 i = 0; i < (U32)pTable->m_count; i++)
        sub_0030ea0(pTable->m_entries[i].m_statId, pTable->m_entries[i].m_threshold);
}

// @func 0x00031370
// INFERRED: re-evaluate table entry `index` with its own threshold (no lower bound check).
void Unk_TrophyMgr::sub_0031370(I32 index)
{
    const Unk_TrophyTable* pTable = Unk_GetTrophyTable();
    if (pTable && pTable->m_count > index)
        sub_0030ea0(pTable->m_entries[index].m_statId, pTable->m_entries[index].m_threshold);
}

// @func 0x000313c0
// Number of table entries (0 without a table).  `this` is not read.
I32 Unk_TrophyMgr::sub_00313c0()
{
    const Unk_TrophyTable* pTable = Unk_GetTrophyTable();
    return pTable ? pTable->m_count : 0;
}

// @func 0x000313e0
// Table entry `index`, NULL when out of range.  `this` is not read.
const Unk_TrophyDef* Unk_TrophyMgr::sub_00313e0(I32 index)
{
    return Unk_GetTrophyDef(index);
}

// @func 0x00031420
// Number of awarded table entries.
I32 Unk_TrophyMgr::sub_0031420()
{
    I32 n = 0;
    for (I32 i = 0; i < 0xa0; i++)
        n += m_awarded[i];
    return n;
}

// @func 0x00031640
bool Unk_TrophyMgr::sub_0031640(I32 index)
{
    if ((U32)index < 0xa0 && index >= 0)
        return m_awarded[index];
    return false;
}

// @func 0x00031660
void Unk_TrophyMgr::sub_0031660(I32 index)
{
    if ((U32)index < 0xa0 && index >= 0)
        m_awarded[index] = true;
}

// @func 0x00031680
// Constructor: the inlined thread handle constructor (alignment assert), cleared members, the
// event queue.
Unk_TrophyMgrBase::Unk_TrophyMgrBase()
{
    RECON_ASSERT(((uintptr_t)&m_thread & 0xf) == 0, "IsPointerAligned(this, kAlign16)", THREAD_H_FILE,
                 "Thread", 0x88);
    m_thread.field_00 = 0;
    m_thread.field_08 = 0;
    m_thread.pad_0c = 0;
    m_eventQueueId = NULL;
    m_threadStarted = false;
    m_npReady = false;
    m_npHandle = 0;
    m_npContext = 0;
    field_54 = 0;
    __builtin_memset(m_unlocked, 0, sizeof(m_unlocked));
    Unk_TrophyCheck(sceKernelCreateEqueue(&m_eventQueueId, "Trophy Event Queue"),
                    "sceKernelCreateEqueue(&m_eventQueueId, \"Trophy Event Queue\")");
}

// @func 0x00031730 sym=_ZL11sub_0031730Pv
// Thread entry of "NpTrophy Thread": the thread loop, then NULL.
static void* sub_0031730(void* pArg)
{
    ((Unk_TrophyMgr*)pArg)->sub_0031740();
    return NULL;
}

#include "unk/net-tu1037.h"
#include <stdio.h>
#include <stdlib.h>
extern "C" unsigned long _Stoul(const char*,char**,int);   // [V 0x31936]
extern Unk_GameData g_1647420;
const char* sub_09a2f60(void*,U32);
extern "C" {
int sceKernelDeleteUserEvent(Unk_KernelEqueue,int);
int sceNpTrophyCreateContext(I32*,I32,U32,U32);
int sceNpTrophyCreateHandle(I32*);
int sceNpTrophyRegisterContext(I32,I32,U32);
int sceNpTrophyUnlockTrophy(I32,I32,I32,I32*);
}

// @func 0x00031740
void Unk_TrophyMgr::sub_0031740()
{
    SceKernelEvent ev;
    I32 received;
    U32 timeout=0;
    char path[0x120],key[0x30]={};
    while(!sceKernelWaitEqueue(m_eventQueueId,&ev,1,&received,&timeout)) {
        U64 data=(U64)sceKernelGetEventUserData(&ev);
        sceKernelDeleteUserEvent(m_eventQueueId,*(I32*)&ev);
        U32 op=data>>32;
        if(op==4) break;
        if(op==0) {
            m_npReady=true;
            Unk_TrophyCheck(sceNpTrophyCreateContext(&m_npContext,sub_09a6dd0(),0,0),
                            "sceNpTrophyCreateContext(&m_npContext, GetDefaultUserId(), 0, 0)");
            Unk_TrophyCheck(sceNpTrophyCreateHandle(&m_npHandle),"sceNpTrophyCreateHandle(&m_npHandle)");
            field_00=0;
            Unk_TrophyCheck(sceNpTrophyRegisterContext(m_npContext,m_npHandle,0),
                            "sceNpTrophyRegisterContext(m_npContext, m_npHandle, 0)");
            if(g_1524870->vf_38()) {
                key[0]=1;
                U32 progress=0;
                auto dir=sub_0809680(&g_1647420);
                sprintf(path,"%s/campaign.config.txt.crypt",dir);
                if(I32((uintptr_t)sub_0991aa0(path,
                     "http://t1.campaign.config.s3.amazonaws.com/campaign3.config.txt.crypt",
                     sub_0997a20(),key,&progress))>0) {
                    Unk_AllocContext alloc={5};
                    sub_09a2b20((Unk_NetConfig::Config*)field_08,path,&alloc);
                    field_20=sub_09a2f60(field_08,0xcf0ad2c7);
                    auto port=sub_09a2f60(field_08,0x7de9d65);
                    field_28=port?_Stoul(port,nullptr,10):0;
                }
            }
        } else if(op==1) {
            I32 platinum;
            if(!sceNpTrophyUnlockTrophy(m_npContext,m_npHandle,I32(data),&platinum)
                && field_20 && field_28 && g_1524870->vf_38()) {
                Unk_9a7fb0 socket;
                if(!socket.sub_09a8900(field_20,field_28,"single-player-server")) {
                    auto report=[&](U32 id) {
                        sprintf(path,"stat %s trophy-%x\n",key,id);
                        if(socket.sub_09a8f60(path,strlen(path))<=0) return false;
                        socket.sub_09a8fb0(path);
                        return true;
                    };
                    if(report(U32(data)) && platinum!=-1) report(platinum);
                    socket.sub_09a82f0();
                }
            }
        } else if(op!=2) continue;
        sub_0031c30();
    }
    m_threadStarted=false;
    sub_0c823c0(nullptr);
}

// @func 0x00031c30
// INFERRED: refresh m_unlocked from the NP unlock state.
void Unk_TrophyMgr::sub_0031c30()
{
    Unk_NpTrophyFlagArray flags;
    uint32_t count;
    const int err = Unk_TrophyCheck(sceNpTrophyGetTrophyUnlockState(m_npContext, m_npHandle, &flags, &count),
                                    "sceNpTrophyGetTrophyUnlockState(m_npContext, m_npHandle, &flags, &count)");
    if (err == 0 && count != 0) {
        // Q14: Promote the index before comparing it to the count.
        for (int i = 0; size_t(i) < count; i++)
            m_unlocked[i] = (flags.m_bits[i >> 5] & (1u << (i & 31))) != 0;
    }
}

// @func 0x00031cb0 sym=_GLOBAL__sub_I_trophymanager.cpp
// Static initialiser: constructs g_15686f0 (no destructor registered).
Unk_TrophyMgr g_15686f0;
