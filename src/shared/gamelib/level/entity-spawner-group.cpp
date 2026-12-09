// entity-spawner-group.cpp
//
// TU 979, 12 functions, 0x95c110 .. 0x95d025.  Reconstructed by recon-level.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/level/entity-spawner-group.cpp
//
// The spawner group of a level (Level::m_pSpawners, +0x198): an array of
// EntitySpawner pointers (at most kMaxNumLevelSpawners = 0x800 [N]) and a table
// sorted by spawner id.  Update [N: assert function name] kills or births the
// spawners whose bit is set in a 2048-bit pending mask, within a time budget
// measured with the TSC.  The other members initialise, kill, re-birth, count and
// collect schema properties over all spawners.  Class name UNRESOLVED.
#include "unk/level.h"
#include "unk/job.h"   // sub_095c600 (declared there by recon-e)
#include <x86intrin.h>

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/level/entity-spawner-group.cpp";

// Seconds since `start` as computed inline (integer seconds plus the remainder).
static inline float ElapsedSeconds(U64 start)
{
    U64 d = __rdtsc() - start;
    U64 q = d / g_153d958;
    return (float)q + (float)(d - q * g_153d958) / (float)g_153d958;
}

// @func 0x0095c110
// Stores the owner (+0) and runs the post-load initialisation of every spawner.
void sub_095c110(Unk_EntitySpawnerGroup* g, U64 a)
{
    g->field_00 = a;
    for (EntitySpawner** it = g->m_ppSpawners; it != g->m_ppSpawners + g->m_count; ++it)
        sub_07970c0(*it);
}

// @func 0x0095c160
// Kills the process of every spawner (reason "unknown").
void sub_095c160(Unk_EntitySpawnerGroup* g)
{
    for (EntitySpawner** it = g->m_ppSpawners; it != g->m_ppSpawners + g->m_count; ++it)
        sub_0796520(*it);
}

// @func 0x0095c1b0
// Update [N].  With killAll, kills every spawner ("Level") until the time limit is
// reached.  Then walks the pending bits: spawners that must be killed are killed
// ("Task Change"); when spawning, spawners that may spawn are spawned.  A pending bit
// is cleared once the spawner no longer needs work.  Returns the number of processes
// spawned (at most maxSpawns).  g_1773bd0 disables the time limit.
I32 sub_095c1b0(float timeLimit, Unk_EntitySpawnerGroup* g, bool spawn, bool killAll, U64* pPending,
                I32 maxSpawns)
{
    U64 start = __rdtsc();
    U32 n = (U32)g->m_count;
    RECON_ASSERT((I32)n < 0x800, "numSpawners < kMaxNumLevelSpawners", s_file, "Update", 0x4a);

    bool timeUp = false;
    I32 numSpawned = 0;
    if (n != 0 && killAll) {
        U64 i = 1;
        do {
            sub_0796410(g->m_ppSpawners[i - 1], "Level");
            if (g_1773bd0 == 0 && ElapsedSeconds(start) >= timeLimit)
                timeUp = true;
        } while (i < n && (++i, !timeUp));
    }

    U64 idx = sub_095c600(pPending);
    if (maxSpawns > 0 && idx != (U64)-1 && !timeUp) {
        bool worked = false;
        bool stop = false;
        numSpawned = 0;
        do {
            EntitySpawner* p = g->m_ppSpawners[idx];
            bool check = false;
            if (sub_07963e0(p)) {
                sub_0796410(p, "Task Change");
                worked = true;
                check = true;
            } else if (spawn) {
                if (sub_0795b80(p)) {
                    Process* pProc = sub_0796530(p, NULL, NULL, 0, 0, (U32)-1);
                    numSpawned += pProc != NULL;
                    worked = true;
                }
                check = true;
            }
            if (check && numSpawned < maxSpawns && spawn && sub_0795ac0(p))
                pPending[idx >> 6] &= ~(1ull << (idx & 63));
            if (g_1773bd0 == 0 && worked) {
                if (ElapsedSeconds(start) >= timeLimit)
                    stop = true;
                worked = false;
            }
            // Next set bit after idx (2048-bit mask).
            U64 w = idx >> 6;
            U64 bit = 1ull << (idx & 63);
            U64 m = pPending[w] & ~(bit | (bit - 1));
            while (m == 0) {
                if (++w > 0x1f)
                    return numSpawned;
                m = pPending[w];
            }
            idx = w * 64 + __builtin_ctzll(m);
        } while (numSpawned < maxSpawns && idx != (U64)-1 && !stop);
    }
    return numSpawned;
}

// @func 0x0095c600
// Index of the lowest set bit of a 2048-bit mask (32 words), -1 when empty.
uint64_t sub_095c600(const uint64_t* bits)
{
    for (U64 w = 0; w < 32; ++w) {
        if (bits[w] != 0)
            return w * 64 + __builtin_ctzll(bits[w]);
    }
    return (U64)-1;
}

// @func 0x0095c870
// Spawns every spawner whose flag 0x40 is set (the array is re-read after each
// spawn).
void sub_095c870(Unk_EntitySpawnerGroup* g)
{
    for (I32 i = 0; i < g->m_count; ++i) {
        EntitySpawner* p = g->m_ppSpawners[i];
        if (p->m_flags & 0x40)
            sub_0796530(p, NULL, NULL, 0, 0, (U32)-1);
    }
}

// @func 0x0095c8d0
// Resets actors: a spawner without a live process, or whose process answers true to
// virtual slot +0xe8 (kind), is killed with reason "Reset Actors".
void sub_095c8d0(Unk_EntitySpawnerGroup* g, U32 kind)
{
    for (EntitySpawner** it = g->m_ppSpawners; it != g->m_ppSpawners + g->m_count; ++it) {
        EntitySpawner* p = *it;
        Process* pProc = p->GetProcess();
        if (pProc == NULL || pProc->vf_e8(kind))
            sub_0796410(p, "Reset Actors");
    }
}

// @func 0x0095c9d0
// Empty body (arguments UNRESOLVED; no callers).
void sub_095c9d0(void)
{
}

// @func 0x0095c9e0
// Spawner by id (binary search in the sorted id table).
EntitySpawner* sub_095c9e0(const Unk_EntitySpawnerGroup* g, StringId32 id)
{
    I32 lo = 0;
    I32 n = g->m_numById;
    while (n > 0) {
        I32 half = n / 2;
        if (g->m_pById[lo + half].m_id < id) {
            lo += half + 1;
            n = n - 1 - half;
        } else {
            n = half;
        }
    }
    const Unk_SpawnerIdEntry* end = g->m_pById + g->m_numById;
    const Unk_SpawnerIdEntry* e = g->m_pById[lo].m_id == id ? &g->m_pById[lo] : end;
    return e != end ? e->m_pSpawner : NULL;
}

// Number of consecutive records with `key` starting at the lower bound.  INFERRED
// inline helper (equal_range style), inlined twice per property below.
static inline I32 CountProps(const Unk_EntityDbTable* pTable, StringId32 key)
{
    I32 n = 0;
    for (Unk_EntityDbRecord* r = sub_079eae0(pTable, key); r != sub_079eb30(pTable) && r->m_key == key; ++r)
        ++n;
    return n;
}

// Collects up to 32 non-default string-id values of a multi-valued property.
static inline I32 CollectProps(const Unk_EntityDbTable* pTable, StringId32 key, StringId32* pVals)
{
    StringId32 def = 0;
    I32 n = 0;
    for (Unk_EntityDbRecord* r = sub_079eae0(pTable, key); r != sub_079eb30(pTable) && r->m_key == key; ++r) {
        if (r->m_pValue == NULL)
            continue;
        StringId32 v = sub_079eba0(r->m_pValue, &def);
        if (n < 0x20 && def != v)
            pVals[n++] = v;
    }
    return n;
}

// @func 0x0095ca60
// Gathers the values of property 0xedc3f42 of every spawner into pOut (at most max).
I32 sub_095ca60(const Unk_EntitySpawnerGroup* g, StringId32* pOut, I32 max)
{
    I32 total = 0;
    for (EntitySpawner** it = g->m_ppSpawners; it != g->m_ppSpawners + g->m_count; ++it) {
        EntitySpawner* p = *it;
        if (p == NULL || CountProps(p->m_pProps, 0xedc3f42) <= 0)
            continue;
        StringId32 vals[0x20];
        I32 n = CollectProps(p->m_pProps, 0xedc3f42, vals);
        if (total < max && n > 0) {
            I32 k = n < max - total ? n : max - total;
            memcpy(pOut + total, vals, (size_t)k * sizeof(StringId32));
            total += k;
        }
    }
    return total;
}

// @func 0x0095cc50
// Same for property 0x746d9f51, writing ' ' into pOutChars for every value; property
// 0x57662d03 (an int, default ' ') of a spawner that has it is stored in *pChar.
I32 sub_095cc50(const Unk_EntitySpawnerGroup* g, StringId32* pOut, U8* pOutChars, I32 max, U8* pChar)
{
    I64 total = 0;
    for (EntitySpawner** it = g->m_ppSpawners; it != g->m_ppSpawners + g->m_count; ++it) {
        EntitySpawner* p = *it;
        if (p == NULL)
            continue;
        if (CountProps(p->m_pProps, 0x746d9f51) > 0) {
            StringId32 vals[0x20];
            I32 n = CollectProps(p->m_pProps, 0x746d9f51, vals);
            if (n > 0 && (I32)total < max) {
                I64 i = 0;
                do {
                    pOut[total + i] = vals[i];
                    pOutChars[total + i] = ' ';
                    ++i;
                } while (i < n && total + i < max);
                total += i;
            }
        }
        if (CountProps(p->m_pProps, 0x57662d03) > 0) {
            I32 def = ' ';
            Unk_EntityDbValue* v = sub_079ea80(p->m_pProps, 0x57662d03);
            *pChar = v ? (U8)sub_079eb40(v, &def) : (U8)def;
        }
    }
    return (I32)total;
}

// @func 0x0095cf00
// Counts the spawners that may birth now (*pTotal) and, of those, the ones with flag
// 0x1 or 0x8 (*pReady).  Clears g_16442bd.
void sub_095cf00(const Unk_EntitySpawnerGroup* g, I32* pTotal, I32* pReady)
{
    I32 total = 0, ready = 0;
    for (EntitySpawner** it = g->m_ppSpawners; it != g->m_ppSpawners + g->m_count; ++it) {
        EntitySpawner* p = *it;
        if (sub_0795780(p)) {
            ++total;
            ready += (p->m_flags & 9) != 0;
        }
    }
    *pTotal = total;
    *pReady = ready;
    g_16442bd = 0;
}

// @func 0x0095cfa0
// True when every spawner counted by 0x95cf00 is ready.
bool sub_095cfa0(const Unk_EntitySpawnerGroup* g)
{
    I32 total = 0, ready = 0;
    for (EntitySpawner** it = g->m_ppSpawners; it != g->m_ppSpawners + g->m_count; ++it) {
        EntitySpawner* p = *it;
        if (sub_0795780(p)) {
            ++total;
            ready += (p->m_flags & 9) != 0;
        }
    }
    g_16442bd = 0;
    return ready == total;
}
