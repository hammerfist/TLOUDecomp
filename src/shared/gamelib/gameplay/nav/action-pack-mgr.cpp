// shared/src/gamelib/gameplay/nav/action-pack-mgr.cpp (TU 893, 0x895400..0x897209, 36 functions).
// Reconstruction by o55-nav-4.  Path from the assert strings.
//
// The action-pack manager (g_167b580, 0x480 bytes): kMaxActionPackCount (0x1000) slots, each
// holding a logged-in action pack and its type byte.  Two 4096-bit sets track the slots:
// m_used (allocated by LoginActionPack, freed by 0x895ff0) and m_loggedIn (set and cleared by
// 0x8960d0 / 0x896190, which also run optional callbacks).  A pack's id (+0x0c) is
// slot << 16 | a 16-bit unique counter; 0x896250 turns an id back into the pack.  All slot
// changes run under the spin lock at +0x430.  The manager also owns 0xc8 "action pack
// mutexes" (0xb0 bytes each) found or created by name (0x896290); a mutex holds an owner,
// four waiting and four registered action-pack handles and eight process handles.
//
// Names with image evidence: LoginActionPack, LogoutLevel (assert function names);
// kMaxActionPackCount, m_maxActionPackMutexCount (message text); m_pActionPack, m_apType (assert
// text of TU 903).  Type and other function names are placeholders.
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/assert.h"
#include "unk/gamelib-script.h"   // sub_0898520 / sub_0898540 (action-pack handles, TU 895)
#include "unk/level.h"            // Level (m_name, m_nameId)
#include "unk/memory.h"           // Unk_SpinLockAcquire / Release
#include "unk/nav.h"
#include "unk/ndlib-util.h"       // sub_0bedc00
#include "unk/process.h"          // Process, Unk_ProcessFromHandle
#include "unk/simd-vec.h"         // UnkV_HSum3, UnkV_SafeSqrt
#include "unk/startup.h"          // Unk_AllocContext, PushAllocator, PopAllocator

#define ACTION_PACK_MGR_FILE \
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/nav/action-pack-mgr.cpp"

enum { kMaxActionPackCount = Unk_ActionPackMgr::kMaxActionPackCount };

// Registered action packs per mutex ('max count is %d' prints 4).  Unsigned: the count is
// compared with jbe (0x89555e).
static const U32 kMaxRegisteredAps = 4;

// Set once the 'Out of action pack mutexes' message has been printed (bss, read directly).
static bool g_167ba00;

// ---------------------------------------------------------------------------
// Inlined helpers (bit-array iteration, handles, locks).  INFERRED names.
// ---------------------------------------------------------------------------

// First set bit of a 4096-bit set; ~0 when empty.  iWord/rest keep the iteration state.
static inline U64 FirstSetBit(const U64* pWords, U32& iWord, U64& rest)
{
    for (iWord = 0; iWord < 0x40; iWord++) {
        if (pWords[iWord]) {
            const U64 low = pWords[iWord] & (0 - pWords[iWord]);
            rest = pWords[iWord] ^ low;
            return (((U64)iWord << 6) | 0x3f) - (U64)__builtin_clzll(low);
        }
    }
    return ~(U64)0;
}

// Next set bit after the ones already taken; kMaxActionPackCount when none is left.
static inline U64 NextSetBit(const U64* pWords, U32& iWord, U64& rest)
{
    while (!rest) {
        if (++iWord >= 0x40)
            return kMaxActionPackCount;
        rest = pWords[iWord];
    }
    const U64 low = rest & (0 - rest);
    rest ^= low;
    return (((U64)iWord << 6) | 0x3f) - (U64)__builtin_clzll(low);
}

static inline bool IsBitSet(const U64* pWords, U64 i)
{
    return (pWords[i >> 6] >> (i & 63)) & 1;
}

// Action-pack handle of TU 895: the pack's m_mgrId, -1 for NULL.  Built as a temporary
// object by its out-of-line constructor sub_0898520, then copied (the temporary's stack slot
// only matches this way).  INFERRED: the original handle class.
struct Unk_ApHandleTmp
{
    U32 m_id;
    Unk_ApHandleTmp(const Unk_ActionPack* pAp) { sub_0898520(&m_id, pAp); }
};
static inline U32 MakeApHandle(const Unk_ActionPack* pAp)
{
    return Unk_ApHandleTmp(pAp).m_id;
}

static inline Unk_ActionPack* ApFromHandle(U32* pHandle)
{
    return (Unk_ActionPack*)sub_0898540(pHandle);
}

// Process handle {record, id} of a process (NULL: {NULL, 0}).
static inline Unk_ProcessHandle MakeProcessHandle(Process* pProcess)
{
    Unk_ProcessHandle h;
    h.m_pRec = pProcess ? pProcess->m_pHandle : NULL;
    h.m_id = pProcess ? pProcess->field_8c : 0;
    return h;
}

static inline bool HasRegisteredPoly(const Unk_ActionPack* pAp)
{
    U64 bits;
    __builtin_memcpy(&bits, &pAp->m_hRegisteredPoly, sizeof(bits));   // whole 8-byte handle tested [V]
    return bits != 0;
}

// Exclusive lock on the nav-mesh manager's reader/writer word (+0x20; the manager layout is
// private to nav-mesh-mgr.cpp).  Spins without pause [V 0x8969a0].
static inline volatile int64_t* NavMeshMgrRwWord()
{
    return (volatile int64_t*)((U8*)g_1520860 + 0x20);
}

static inline void WriteLock(volatile int64_t* p)
{
    while (!__sync_bool_compare_and_swap(p, (int64_t)0, (int64_t)0x8000000000000000ull)) {
    }
    __builtin_ia32_lfence();
}

static inline void WriteUnlock(volatile int64_t* p)
{
    __builtin_ia32_sfence();
    __sync_lock_test_and_set(p, (int64_t)0);
}

// ---------------------------------------------------------------------------
// Action-pack mutex
// ---------------------------------------------------------------------------

// @func 0x00895400
// INFERRED: clear (no callers): the whole 0xb0 bytes are zeroed.
void sub_0895400(Unk_ActionPackMutex* pMutex)
{
    memset(pMutex, 0, sizeof(*pMutex));
}

// @func 0x00895430
// INFERRED: init with a name; every action-pack handle -1, the process handles untouched.
void sub_0895430(Unk_ActionPackMutex* pMutex, U32 nameId)
{
    pMutex->m_nameId = nameId;
    pMutex->m_numRegistered = 0;
    pMutex->m_numUsers = 0;
    pMutex->m_hOwner = 0xffffffff;
    pMutex->m_hWaiting[0] = 0xffffffff;
    pMutex->m_hWaiting[1] = 0xffffffff;
    pMutex->m_hWaiting[2] = 0xffffffff;
    pMutex->m_hWaiting[3] = 0xffffffff;
    pMutex->m_hRegistered[0] = 0xffffffff;
    pMutex->m_hRegistered[1] = 0xffffffff;
    pMutex->m_hRegistered[2] = 0xffffffff;
    pMutex->m_hRegistered[3] = 0xffffffff;
}

// @func 0x00895470
// INFERRED: in use (some action pack registered).
bool sub_0895470(const Unk_ActionPackMutex* pMutex)
{
    return pMutex->m_numRegistered > 0;
}

// @func 0x00895480
// INFERRED: add a waiting action pack: the first slot that is empty (stale) or already holds
// it.  Full: nothing happens.  The handle is resolved twice per slot [V].
void sub_0895480(Unk_ActionPackMutex* pMutex, Unk_ActionPack* pAp)
{
    if (!pAp)
        return;
    for (U32 i = 0; i < 4; i++) {
        if (!ApFromHandle(&pMutex->m_hWaiting[i]) || ApFromHandle(&pMutex->m_hWaiting[i]) == pAp) {
            pMutex->m_hWaiting[i] = MakeApHandle(pAp);
            return;
        }
    }
}

// @func 0x00895540
// INFERRED: register an action pack (first empty or matching slot, then the count goes up).
// Full: prints the message and the previous owners.
void sub_0895540(Unk_ActionPackMutex* pMutex, Unk_ActionPack* pAp)
{
    if (!pAp)
        return;
    if (pMutex->m_numRegistered >= kMaxRegisteredAps) {
        // The mutex name and the first name of the pack are "" (string-id-to-string compiled
        // out) [V].
        sub_0bedc00("ActionPack Mutex '%s' has too many registered Aps (trying to add '%s' '%s', max count is %d)\n",
                    "", "", pAp->vf_30(), kMaxRegisteredAps);
        sub_0bedc00("   Previous Owners:\n");
        // Original bug kept: each line prints the pack being added, not the registered owner.
        for (U32 i = 0; i < kMaxRegisteredAps; i++) {
            if (ApFromHandle(&pMutex->m_hRegistered[i]))
                sub_0bedc00("   - %s %s\n", "", pAp->vf_30());
        }
        return;
    }
    for (U32 i = 0; i < kMaxRegisteredAps; i++) {
        Unk_ActionPack* pOther = ApFromHandle(&pMutex->m_hRegistered[i]);
        if (!pOther || pOther == pAp) {
            pMutex->m_hRegistered[i] = MakeApHandle(pAp);
            pMutex->m_numRegistered++;
            return;
        }
    }
}

// @func 0x00895710
// INFERRED: unregister an action pack (slot whose handle equals the pack's).
void sub_0895710(Unk_ActionPackMutex* pMutex, Unk_ActionPack* pAp)
{
    if (!pAp)
        return;
    for (U32 i = 0; i < kMaxRegisteredAps; i++) {
        if (MakeApHandle(pAp) == pMutex->m_hRegistered[i]) {
            pMutex->m_hRegistered[i] = 0xffffffff;
            pMutex->m_numRegistered--;
            return;
        }
    }
}

// @func 0x008957c0
// INFERRED: add a user process: counted, then stored in the first stale or matching slot (no
// slot left: only counted).
void sub_08957c0(Unk_ActionPackMutex* pMutex, Process* pProcess)
{
    pMutex->m_numUsers++;
    for (U32 i = 0; i < 8; i++) {
        Process* pUser = Unk_ProcessFromHandle(pMutex->m_users[i]);
        if (!pUser || pUser == pProcess) {
            Unk_ProcessHandle h = MakeProcessHandle(pProcess);
            pMutex->m_users[i].m_pRec = h.m_pRec;
            pMutex->m_users[i].m_id = h.m_id;
            return;
        }
    }
}

// @func 0x008958a0
// INFERRED: remove a user process: uncounted, then the first slot resolving to it is cleared
// (a NULL process clears the first stale slot).
void sub_08958a0(Unk_ActionPackMutex* pMutex, Process* pProcess)
{
    pMutex->m_numUsers--;
    for (U32 i = 0; i < 8; i++) {
        if (Unk_ProcessFromHandle(pMutex->m_users[i]) == pProcess) {
            pMutex->m_users[i].m_pRec = NULL;
            pMutex->m_users[i].m_id = 0;
            return;
        }
    }
}

// @func 0x00895990
// INFERRED: may pAp take the mutex: no owner, or an owner whose vf_a8 is false and which is
// pAp or has no users.
bool sub_0895990(Unk_ActionPackMutex* pMutex, const Unk_ActionPack* pAp)
{
    Unk_ActionPack* pOwner = ApFromHandle(&pMutex->m_hOwner);
    if (!pOwner)
        return true;
    if (pOwner->vf_a8())
        return false;
    return pMutex->m_numUsers <= 0 || pOwner == pAp;
}

// @func 0x008959f0
// INFERRED: take the mutex for pAp under the conditions of 0x895990; true when taken.
bool sub_08959f0(Unk_ActionPackMutex* pMutex, Unk_ActionPack* pAp)
{
    Unk_ActionPack* pOwner = ApFromHandle(&pMutex->m_hOwner);
    if (pOwner) {
        if (pOwner->vf_a8())
            return false;
        if (pOwner != pAp && pMutex->m_numUsers > 0)
            return false;
    }
    pMutex->m_hOwner = MakeApHandle(pAp);
    return true;
}

// ---------------------------------------------------------------------------
// Manager
// ---------------------------------------------------------------------------

// @func 0x00895a60
// Constructor: the two bit sets and the lock are constructed, then the whole object is
// cleared.
Unk_ActionPackMgr::Unk_ActionPackMgr()
{
    memset(m_used, 0, sizeof(m_used));
    memset(m_loggedIn, 0, sizeof(m_loggedIn));
    __sync_lock_test_and_set(&m_lock.m_word, (int64_t)0);
    memset(this, 0, sizeof(*this));
}

// @func 0x00895aa0
// INFERRED: Init (GameInitInternal): slot tables and the mutex array from allocator 0x39.
void sub_0895aa0(Unk_ActionPackMgr* pMgr)
{
    Unk_AllocContext ctx = { 0x39 };
    PushAllocator(&ctx, "", 0, "");
    pMgr->m_pActionPack = new Unk_ActionPack*[kMaxActionPackCount];
    memset(pMgr->m_pActionPack, 0, kMaxActionPackCount * sizeof(Unk_ActionPack*));
    pMgr->m_apType = new U8[kMaxActionPackCount];
    memset(pMgr->m_apType, 0xff, kMaxActionPackCount);
    pMgr->m_maxActionPackMutexCount = 0xc8;
    Unk_ActionPackMutex* pMutexes = new Unk_ActionPackMutex[0xc8];
    memset(pMutexes, 0, 0xc8 * sizeof(Unk_ActionPackMutex));
    pMgr->m_pMutexes = pMutexes;
    __sync_lock_test_and_set(&pMgr->m_lock.m_word, (int64_t)0);
    PopAllocator();
}

// @func 0x00895b60
// INFERRED: set the login callback.
void sub_0895b60(Unk_ActionPackMgr* pMgr, Unk_ActionPackFn pfn)
{
    pMgr->m_pfnOnLogin = pfn;
}

// @func 0x00895b70
// INFERRED: set the logout callback.
void sub_0895b70(Unk_ActionPackMgr* pMgr, Unk_ActionPackFn pfn)
{
    pMgr->m_pfnOnLogout = pfn;
}

// File-local: the 8-byte argument copy of 0x895b80 (only its first word is written).
// INFERRED: a by-value time-delta class passed in memory.
struct Unk_ApTimeArg
{
    U32 m_value;
    U32 m_unk;          // UNRESOLVED: never written here
    explicit Unk_ApTimeArg(U32 value) : m_value(value) {}
    const U32* Ptr() const { return &m_value; }
};

// @func 0x00895b80
// INFERRED: call vf_e0 of every allocated pack with a copy of *pValue (no lock).  The caller
// (0x653f90) passes an 8-byte block; only its first word is read.
void sub_0895b80(Unk_ActionPackMgr* pMgr, const U32* pValue)
{
    for (U64 i = 0; i < kMaxActionPackCount; i++) {
        if (IsBitSet(pMgr->m_used, i)) {
            Unk_ActionPack* pAp = pMgr->m_pActionPack[i];
            if (pAp) {
                // Q14: the copy is built as a call argument, after the slot load.
                pAp->vf_e0(Unk_ApTimeArg(*pValue).Ptr());
            }
        }
    }
}

// @func 0x00895bf0
// Give the pack the first free slot and its id.  No free slot: counts the allocated but not
// logged-in packs by type and asserts.
void LoginActionPack(Unk_ActionPackMgr* pMgr, Unk_ActionPack* pActionPack)
{
    Unk_SpinLockAcquire(&pMgr->m_lock.m_word);
    RECON_ASSERT(!sub_08789b0(pActionPack), "!pActionPack->IsCorrupted()", ACTION_PACK_MGR_FILE,
                 "LoginActionPack", 0x114);

    // First clear bit of m_used (~0 when full).
    U64 slot = ~(U64)0;
    for (U32 w = 0; w < 0x40; w++) {
        const U64 freeBit = ~pMgr->m_used[w] & (pMgr->m_used[w] + 1);
        if (freeBit) {
            slot = (((U64)w << 6) | 0x3f) - (U64)__builtin_clzll(freeBit);
            break;
        }
    }

    if ((U32)slot < kMaxActionPackCount) {
        const U32 i = (U32)slot;
        const U32 unique = pMgr->m_nextUnique++;
        pMgr->m_used[i >> 6] |= 1ull << (i & 63);
        pMgr->m_loggedIn[i >> 6] &= ~(1ull << (i & 63));
        pMgr->m_pActionPack[i] = pActionPack;
        pMgr->m_apType[i] = (U8)pActionPack->m_type;
        pActionPack->m_mgrId = (i << 16) | (U16)unique;
        pMgr->m_numActionPacks++;
        pMgr->m_peakActionPacks = pMgr->m_peakActionPacks > pMgr->m_numActionPacks
                                      ? pMgr->m_peakActionPacks : pMgr->m_numActionPacks;
    } else {
        U32 numUnknown = 0;
        U32 numBad = 0;
        U32 numByType[8] = { 0, 0, 0, 0, 0, 0, 0, 0 };   // [7] is counted but not printed [V]
        for (U64 i = 0; i < kMaxActionPackCount; i++) {
            if (IsBitSet(pMgr->m_used, i) && !IsBitSet(pMgr->m_loggedIn, i)) {
                Unk_ActionPack* pAp = pMgr->m_pActionPack[i];
                if (pAp) {
                    if (sub_08789b0(pAp)) {
                        numBad++;
                    } else {
                        const U32 type = (U8)pAp->m_type;
                        if (type <= 7)
                            numByType[type]++;
                        else
                            numUnknown++;
                    }
                }
            }
        }
        RECON_ASSERTF(false, "false", ACTION_PACK_MGR_FILE, "LoginActionPack", 0x153,
                      "ActionPackMgr: ran out of slots, increase kMaxActionPackCount (or we have a leak), "
                      "alloc-count %d, reg-count %d, cover %d, traversal %d, cinematic %d, turret %d, "
                      "perch %d, investigate %d, exit %d, unk %d, bad %d",
                      sub_0897190(pMgr), sub_0897160(pMgr), numByType[0], numByType[1], numByType[2],
                      numByType[3], numByType[4], numByType[5], numByType[6], numUnknown, numBad);
    }
    Unk_SpinLockRelease(&pMgr->m_lock.m_word);
}

// @func 0x00895f20
// INFERRED: relocate the slot pointer of pAp when it lies in [lo, hi) (callers relocate the
// object that embeds the pack).
void sub_0895f20(Unk_ActionPackMgr* pMgr, Unk_ActionPack* pAp, int64_t delta, uintptr_t lo, uintptr_t hi)
{
    if (!pAp)
        return;
    Unk_SpinLockAcquire(&pMgr->m_lock.m_word);
    const U32 id = pAp->m_mgrId;
    if ((id >> 16) < kMaxActionPackCount) {
        const U32 i = id >> 16;
        char* q = (char*)pMgr->m_pActionPack[i];
        if (q < (char*)hi && q >= (char*)lo && q)
            pMgr->m_pActionPack[i] = (Unk_ActionPack*)(q + delta);
    }
    Unk_SpinLockRelease(&pMgr->m_lock.m_word);
}

// @func 0x00895ff0
// INFERRED: free the pack's slot (when allocated); the pack's id becomes -1.
void sub_0895ff0(Unk_ActionPackMgr* pMgr, Unk_ActionPack* pAp)
{
    Unk_SpinLockAcquire(&pMgr->m_lock.m_word);
    const U32 id = pAp->m_mgrId;
    if ((id >> 16) < kMaxActionPackCount) {
        const U32 i = id >> 16;
        if (IsBitSet(pMgr->m_used, i)) {
            pMgr->m_used[i >> 6] &= ~(1ull << (i & 63));
            pMgr->m_pActionPack[i] = NULL;
            pMgr->m_apType[i] = 0xff;
            pMgr->m_numActionPacks--;
        }
    }
    pAp->m_mgrId = 0xffffffff;
    Unk_SpinLockRelease(&pMgr->m_lock.m_word);
}

// @func 0x008960d0
// INFERRED: mark the pack logged in (RegisterSelfToNavPoly), then the login callback.
void sub_08960d0(Unk_ActionPackMgr* pMgr, Unk_ActionPack* pAp)
{
    Unk_SpinLockAcquire(&pMgr->m_lock.m_word);
    const U32 id = pAp->m_mgrId;
    if ((id >> 16) < kMaxActionPackCount) {
        const U32 i = id >> 16;
        pMgr->m_loggedIn[i >> 6] |= 1ull << (i & 63);
        pMgr->m_numLoggedIn++;
        if (pMgr->m_pfnOnLogin)
            pMgr->m_pfnOnLogin(pAp);
    }
    Unk_SpinLockRelease(&pMgr->m_lock.m_word);
}

// @func 0x00896190
// INFERRED: logout callback, then the pack's logged-in bit is cleared (not tested first).
void sub_0896190(Unk_ActionPackMgr* pMgr, Unk_ActionPack* pAp)
{
    Unk_SpinLockAcquire(&pMgr->m_lock.m_word);
    if (pMgr->m_pfnOnLogout)
        pMgr->m_pfnOnLogout(pAp);
    const U32 id = pAp->m_mgrId;
    if ((id >> 16) < kMaxActionPackCount) {
        const U32 i = id >> 16;
        pMgr->m_loggedIn[i >> 6] &= ~(1ull << (i & 63));
        pMgr->m_numLoggedIn--;
    }
    Unk_SpinLockRelease(&pMgr->m_lock.m_word);
}

// @func 0x00896250
// INFERRED: id -> logged-in pack carrying that id, else NULL (no lock).
Unk_ActionPack* sub_0896250(Unk_ActionPackMgr* pMgr, U32 id)
{
    if ((id >> 16) < kMaxActionPackCount) {
        const U32 i = id >> 16;
        if (IsBitSet(pMgr->m_loggedIn, i)) {
            Unk_ActionPack* pAp = pMgr->m_pActionPack[i];
            if (pAp)
                return pAp->m_mgrId == id ? pAp : NULL;
        }
    }
    return NULL;
}

// @func 0x00896290
// INFERRED: the mutex named nameId, else a free one (no registered packs) initialised with
// the name.  None left: the message is printed once and NULL returned.
Unk_ActionPackMutex* sub_0896290(Unk_ActionPackMgr* pMgr, U32 nameId)
{
    Unk_ActionPackMutex* pFound = NULL;
    for (U32 i = 0; i < pMgr->m_maxActionPackMutexCount; i++) {
        if (pMgr->m_pMutexes[i].m_nameId == nameId) {
            pFound = &pMgr->m_pMutexes[i];
            break;
        }
    }
    if (pFound)
        return pFound;
    for (U32 i = 0; i < pMgr->m_maxActionPackMutexCount; i++) {
        if (pMgr->m_pMutexes[i].m_numRegistered <= 0) {
            sub_0895430(&pMgr->m_pMutexes[i], nameId);
            return &pMgr->m_pMutexes[i];
        }
    }
    if (!g_167ba00) {
        sub_0bedc00("ActionPackMgr: Out of action pack mutexes - Increase m_maxActionPackMutexCount.\n");
        g_167ba00 = true;
    }
    return NULL;
}

// @func 0x00896370
// Level logout (LogoutInGameData): destroys the allocated packs of the level (vtable slot 0,
// INFERRED complete-object destructor) and clears their slots; then every logged-in type-1
// (traversal) pack whose mesh belongs to the level drops its nav data (0x893550).
void LogoutLevel(Unk_ActionPackMgr* pMgr, Level* pLevel)
{
    if (!pMgr->m_pActionPack)
        return;
    for (U64 i = 0; i < kMaxActionPackCount; i++) {
        if (!IsBitSet(pMgr->m_used, i))
            continue;
        Unk_ActionPack* pAp = pMgr->m_pActionPack[i];
        if (!pAp)
            continue;
        if (sub_08789b0(pAp)) {
            RECON_ASSERTF(false, "false", ACTION_PACK_MGR_FILE, "LogoutLevel", 0x202,
                          "ActionPack data corruption detected while logging out level '%s'\n", pLevel->m_name);
        } else if (pAp->m_pLevel == pLevel) {
            pAp->~Unk_ActionPack();   // slot +0x00 (complete destructor); o55-nav-6
            pMgr->m_pActionPack[i] = NULL;
        }
    }

    const StringId32 levelId = pLevel->m_nameId;
    U32 iWord;
    U64 rest = 0;
    for (U64 idx = FirstSetBit(pMgr->m_loggedIn, iWord, rest); (U32)idx < kMaxActionPackCount;
         idx = NextSetBit(pMgr->m_loggedIn, iWord, rest)) {
        const U32 i = (U32)idx;
        if (pMgr->m_apType[i] == 1) {
            Unk_ActionPack* pAp = pMgr->m_pActionPack[i];
            if (pAp) {
                const Unk_NavMesh* pMesh = sub_0891af0(pAp);
                // mesh +0x30: the level name id (compared the same way by nd-script-funcs.cpp) [V]
                if (pMesh && *(const StringId32*)((const U8*)pMesh + 0x30) == levelId)
                    sub_0893550(pAp);
            }
        }
    }
}

// @func 0x008965b0
// INFERRED: give every pack in the table a new id (fresh unique half).
void sub_08965b0(Unk_ActionPackMgr* pMgr)
{
    Unk_SpinLockAcquire(&pMgr->m_lock.m_word);
    for (U32 i = 0; i < kMaxActionPackCount; i++) {
        Unk_ActionPack* pAp = pMgr->m_pActionPack[i];
        if (pAp)
            pAp->m_mgrId = (i << 16) | (U16)pMgr->m_nextUnique++;
    }
    Unk_SpinLockRelease(&pMgr->m_lock.m_word);
}

// @func 0x00896670
// INFERRED: vf_18 of every logged-in pack.
void sub_0896670(Unk_ActionPackMgr* pMgr)
{
    Unk_SpinLockAcquire(&pMgr->m_lock.m_word);
    U32 iWord;
    U64 rest = 0;
    for (U64 idx = FirstSetBit(pMgr->m_loggedIn, iWord, rest); (U32)idx < kMaxActionPackCount;
         idx = NextSetBit(pMgr->m_loggedIn, iWord, rest)) {
        Unk_ActionPack* pAp = pMgr->m_pActionPack[(U32)idx];
        if (pAp)
            pAp->vf_18();
    }
    Unk_SpinLockRelease(&pMgr->m_lock.m_word);
}

// @func 0x008967e0
// INFERRED: 0x892aa0 on every logged-in type-1 (traversal) pack.
void sub_08967e0(Unk_ActionPackMgr* pMgr)
{
    Unk_SpinLockAcquire(&pMgr->m_lock.m_word);
    U32 iWord;
    U64 rest = 0;
    for (U64 idx = FirstSetBit(pMgr->m_loggedIn, iWord, rest); (U32)idx < kMaxActionPackCount;
         idx = NextSetBit(pMgr->m_loggedIn, iWord, rest)) {
        const U32 i = (U32)idx;
        if (pMgr->m_apType[i] == 1) {
            Unk_ActionPack* pAp = pMgr->m_pActionPack[i];
            if (pAp)
                sub_0892aa0(pAp);
        }
    }
    Unk_SpinLockRelease(&pMgr->m_lock.m_word);
}

// @func 0x00896960
// INFERRED: request the traversal update of 0x896970.
void sub_0896960(Unk_ActionPackMgr* pMgr)
{
    pMgr->m_traversalDirty = 1;
}

// @func 0x00896970
// INFERRED: pending traversal update: with the nav-mesh manager write-locked, 0x8967e0 and
// the path-node manager hook.
void sub_0896970(Unk_ActionPackMgr* pMgr)
{
    if (!pMgr->m_traversalDirty)
        return;
    volatile int64_t* pRw = NavMeshMgrRwWord();
    WriteLock(pRw);
    pMgr->m_traversalDirty = 0;
    sub_08967e0(pMgr);
    sub_08aa9f0();   // the original passes &g_1693eb0 (path-node manager); the callee is empty
    WriteUnlock(pRw);
}

// @func 0x008969e0
// INFERRED: logged-in type-1 packs (slot & 3 == slotMod4, -1 any) other than pExclude with
// flag bit 1 at +0x1a4 that accept one of the points (0x892740), at most maxOut.
U32 sub_08969e0(Unk_ActionPackMgr* pMgr, I32 slotMod4, Unk_ActionPack** pOut, U32 maxOut, I32 numPoints,
                const Unk_Vec4* pPoints, const Unk_ActionPack* pExclude)
{
    U32 count = 0;
    U32 iWord;
    U64 rest = 0;
    for (U64 idx = FirstSetBit(pMgr->m_loggedIn, iWord, rest); (U32)idx < kMaxActionPackCount;
         idx = NextSetBit(pMgr->m_loggedIn, iWord, rest)) {
        const U32 i = (U32)idx;
        if (slotMod4 != -1 && (I32)(i & 3) != slotMod4)
            continue;
        if (pMgr->m_apType[i] != 1)
            continue;
        Unk_ActionPack* pAp = pMgr->m_pActionPack[i];
        if (!pAp || pAp == pExclude)
            continue;
        // traversal action pack flags (+0x1a4, 16-bit) [V]
        if (!(*(const U16*)((const U8*)pAp + 0x1a4) & 2))
            continue;
        for (I32 j = 0; j < numPoints; j++) {
            if (sub_0892740(pAp, pPoints[j])) {
                pOut[count++] = pAp;
                break;
            }
        }
        if (count >= maxOut)
            break;
    }
    return count;
}

// @func 0x00896d90
// INFERRED: packs in the table whose field_b0 is key, at most maxOut (no lock).
U32 sub_0896d90(Unk_ActionPackMgr* pMgr, Unk_ActionPack** pOut, U32 maxOut, U32 key)
{
    U32 count = 0;
    for (U64 i = 0; i < kMaxActionPackCount; i++) {
        Unk_ActionPack* pAp = pMgr->m_pActionPack[i];
        if (pAp && pAp->field_b0 == key) {
            if (count >= maxOut)
                return count;
            pOut[count++] = pAp;
        }
    }
    return count;
}

// @func 0x00896de0
// INFERRED: logged-in packs of a type that are registered to a poly, at most maxOut.
U32 sub_0896de0(Unk_ActionPackMgr* pMgr, Unk_ActionPack** pOut, U32 maxOut, U8 type)
{
    U32 count = 0;
    U32 iWord;
    U64 rest = 0;
    for (U64 idx = FirstSetBit(pMgr->m_loggedIn, iWord, rest); (U32)idx < kMaxActionPackCount;
         idx = NextSetBit(pMgr->m_loggedIn, iWord, rest)) {
        const U32 i = (U32)idx;
        if (pMgr->m_apType[i] == type) {
            Unk_ActionPack* pAp = pMgr->m_pActionPack[i];
            if (pAp && HasRegisteredPoly(pAp)) {
                if (count >= maxOut)
                    return count;
                pOut[count++] = pAp;
            }
        }
    }
    return count;
}

// @func 0x00896f20
// INFERRED: closest logged-in pack of a type registered to a poly that passes vf_b0(arg), or
// vf_98(1) and not vf_a8; NULL when none.
void sub_0896f20(Unk_ActionPackMgr* pMgr, Unk_ActionPack** ppOut, U8 type, const Unk_Vec4* pPos,
                 const void* pFilterArg)
{
    *ppOut = NULL;
    U32 iWord;
    U64 rest = 0;
    float best = 3.40282347e+38f;
    for (U64 idx = FirstSetBit(pMgr->m_loggedIn, iWord, rest); (U32)idx < kMaxActionPackCount;
         idx = NextSetBit(pMgr->m_loggedIn, iWord, rest)) {
        const U32 i = (U32)idx;
        if (pMgr->m_apType[i] != type)
            continue;
        Unk_ActionPack* pAp = pMgr->m_pActionPack[i];
        if (!pAp || !HasRegisteredPoly(pAp))
            continue;
        if (pAp->vf_b0(pFilterArg) || (pAp->vf_98(1) && !pAp->vf_a8())) {
            const Unk_Vec4 apPos = sub_0899d50(pAp);
            const __m128 d = _mm_sub_ps(pPos->m, apPos.m);
            const float dist = _mm_cvtss_f32(UnkV_SafeSqrt(_mm_permute_ps(UnkV_HSum3(_mm_mul_ps(d, d)), 0)));
            if (best > dist) {
                best = dist;
                *ppOut = pAp;
            }
        }
    }
}

// @func 0x00897160
// INFERRED: number of logged-in packs (bits set in m_loggedIn).
U64 sub_0897160(const Unk_ActionPackMgr* pMgr)
{
    U64 n = 0;
    for (U64 w = 0; w < 0x40; w++)
        n += __builtin_popcountll(pMgr->m_loggedIn[w]);
    return n;
}

// @func 0x00897190
// INFERRED: number of allocated slots (bits set in m_used).
U64 sub_0897190(const Unk_ActionPackMgr* pMgr)
{
    U64 n = 0;
    for (U64 w = 0; w < 0x40; w++)
        n += __builtin_popcountll(pMgr->m_used[w]);
    return n;
}

// @func 0x008971c0
// Empty; no callers or references.  UNRESOLVED: role.
void sub_08971c0()
{
}

// @func 0x008971d0 sym=_GLOBAL__sub_I_action_pack_mgr.cpp
// Static initialiser: constructs the manager (constructor 0x895a60 inlined; no destructor
// registered).
Unk_ActionPackMgr g_167b580;
