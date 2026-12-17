// process-tree.cpp
//
// TU 1203, 16 functions, 0x00a6ed40 .. 0x00a6f4eb.
// File-name evidence: the __FILE__ string
//   'c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/process/process-tree.cpp'
// (tus.path_evidence = unique-cpp-path-string).
//
// What it is: the parent / first-child / sibling links of the process tree.
// Every link is stored as the neighbour's handle record (Process+0x78), never as
// a Process*: +0x50 parent, +0x58 first child, +0x60 next sibling, +0x68
// previous sibling.  The getters (sub_0a7dce0 .. sub_0a7dd40) live in
// process.cpp; the setters, insert/unlink, the reparenting virtual
// ChangeParentProcess (slot +0xc8, name from its own assert) and the pre-order
// walk are here.  Reparenting runs under the process manager's recursive lock
// (g_processMgr +0x80 owner / +0x90 count).
//
// Names from strings: ChangeParentProcess, GetParentProcess (assert expression),
// g_processMgr.m_pDeadTree.  Everything else is INFERRED.
#include <string.h>

#include "unk/nd-tu-statics.h"
#include "unk/process.h"
#include "../../corelib/job/job-system.h"

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/process/process-tree.cpp";

// @func 0x00a6ed40 sym=_ZL11sub_0a6ed40PcmPKcz
// @func 0x00a6ee00 sym=_ZL11sub_0a6ee00PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a6ed40, sub_0a6ee00)

// The process manager's recursive lock, inlined into ChangeParentProcess.  The
// owner id is the active job id, or (outside jobs) the native thread handle with
// bit 62 set.  INFERRED helper names.
static inline I64 Unk_ProcessMgrLockOwnerId()
{
    I64 id = GetActiveJobId();
    if (id < 0) {
        Unk_Thread t = GetCurrent();
        id = (I64)(uintptr_t)sub_0c823a0(&t) | 0x4000000000000000LL;
    }
    return id;
}

static inline void Unk_ProcessMgrLock(Unk_ProcessMgr* mgr)
{
    I64 id = Unk_ProcessMgrLockOwnerId();
    while (mgr->m_lockOwner != id && !__sync_bool_compare_and_swap(&mgr->m_lockOwner, (I64)0, id))
        ;
    ++mgr->m_lockCount;
    __builtin_ia32_lfence();
}

static inline void Unk_ProcessMgrUnlock(Unk_ProcessMgr* mgr)
{
    __builtin_ia32_sfence();
    I64 id = Unk_ProcessMgrLockOwnerId();
    if (mgr->m_lockOwner == id && --mgr->m_lockCount == 0)
        __sync_lock_test_and_set(&mgr->m_lockOwner, (I64)0);
}

// @func 0x00a6ef20
// Slot +0x30 of vt_14edde0 (and of most Process vtables): the debug name buffer.
const char* Process::vf_30()
{
    return m_name;
}

// @func 0x00a6ef30
// Copies a name into m_name[32].  Names of 32 characters or more keep their first
// 14 and last 14 characters around "...".  NULL clears the buffer.  24 callers,
// among them the tree-node constructor sub_0a7d6b0 (tail call).  Name INFERRED.
void sub_0a6ef30(Process* p, const char* name)
{
    if (!name) {
        p->m_name[0] = 0;
        return;
    }
    U32 len = (U32)strlen(name);
    if (len >= 32) {
        strncpy(p->m_name, name, 14);
        p->m_name[14] = '.';
        p->m_name[15] = '.';
        p->m_name[16] = '.';
        strncpy(p->m_name + 17, name + (len - 14), 14);
    } else {
        strncpy(p->m_name, name, 32);
    }
    p->m_name[31] = 0;
}

// @func 0x00a6efc0
// Link setters: store the other process's handle record, or NULL.  INFERRED names.
void sub_0a6efc0(Process* p, Process* parent)
{
    if (parent)
        p->field_50 = parent->m_pHandle;
    else
        p->field_50 = NULL;
}

// @func 0x00a6efe0
void sub_0a6efe0(Process* p, Process* firstChild)
{
    if (firstChild)
        p->field_58 = firstChild->m_pHandle;
    else
        p->field_58 = NULL;
}

// @func 0x00a6f000
void sub_0a6f000(Process* p, Process* next)
{
    if (next)
        p->field_60 = next->m_pHandle;
    else
        p->field_60 = NULL;
}

// @func 0x00a6f020
void sub_0a6f020(Process* p, Process* prev)
{
    if (prev)
        p->field_68 = prev->m_pHandle;
    else
        p->field_68 = NULL;
}

// @func 0x00a6f040
// Inserts `child` as the first child of `parent`.  Note: GetFirstChild is called on
// `parent` even when it is NULL (as compiled).
void sub_0a6f040(Process* parent, Process* child)
{
    sub_0a6efc0(child, parent);
    Process* first = sub_0a7dd00(parent);
    parent->field_58 = child->m_pHandle;
    if (first) {
        child->field_60 = first->m_pHandle;
        child->field_68 = NULL;
        first->field_68 = child->m_pHandle;
    } else {
        child->field_60 = NULL;
        child->field_68 = NULL;
    }
}

// @func 0x00a6f0a0
// Appends `child` as the last child of `parent`.
void sub_0a6f0a0(Process* parent, Process* child)
{
    sub_0a6efc0(child, parent);
    Process* first = sub_0a7dd00(parent);
    if (!first) {
        parent->field_58 = child->m_pHandle;
        child->field_60 = NULL;
        child->field_68 = NULL;
        return;
    }
    Process* last = first;
    // Q14: Use this loop form to match the index and address calculation.
    for (;;) {
        Process* next = sub_0a7dd20(last);
        if (next) last = next;
        else break;
    }
    child->field_60 = NULL;
    sub_0a6f020(child, last);   // INFERRED: the original keeps the NULL test of the setter
    last->field_60 = child->m_pHandle;
}

// Unlink body shared by sub_0a6f140 and ChangeParentProcess (inlined there).
static inline void Unk_UnlinkFromParent(Process* p)
{
    Process* prev = sub_0a7dd40(p);
    Process* next = sub_0a7dd20(p);
    if (prev)
        sub_0a6f000(prev, next);
    if (next)
        sub_0a6f020(next, prev);
    Process* parent = sub_0a7dce0(p);
    if (parent && sub_0a7dd00(parent) == p)
        sub_0a6efe0(parent, next);
    p->field_50 = NULL;
    p->field_60 = NULL;
    p->field_68 = NULL;
}

// @func 0x00a6f140
// Removes the process from its parent's child list.
void sub_0a6f140(Process* p)
{
    Unk_UnlinkFromParent(p);
}

// @func 0x00a6f1f0
// Slot +0xc8.  Moves the process under pNewParent (first child), or detaches it
// when pNewParent is NULL.  A process hanging under the dead tree may only be
// moved to the dead tree again.
void Process::ChangeParentProcess(Process* pNewParent)
{
    Unk_ProcessMgrLock(&g_1769bb0);

    if (!(sub_0a7dce0(this) != g_1769bb0.m_pDeadTree || pNewParent == g_1769bb0.m_pDeadTree))
        RECON_ASSERTF(false,
                      "(GetParentProcess() != g_processMgr.m_pDeadTree) || (pNewParent == g_processMgr.m_pDeadTree)",
                      s_file, "ChangeParentProcess", 0xc5,
                      "Tried to unparent dead process '%s' from dead tree!", vf_30());

    Unk_UnlinkFromParent(this);
    if (pNewParent) {
        field_50 = pNewParent->m_pHandle;
        Process* first = sub_0a7dd00(pNewParent);
        pNewParent->field_58 = m_pHandle;
        if (first) {
            field_60 = first->m_pHandle;
            field_68 = NULL;
            first->field_68 = m_pHandle;
        } else {
            field_60 = NULL;
            field_68 = NULL;
        }
    }

    Unk_ProcessMgrUnlock(&g_1769bb0);
}

// @func 0x00a6f450
// Pre-order walk: the next process after `p` inside the subtree of `root`, or NULL.
// 7 callers (process-mgr.cpp walkers, LookupProcessByPid).  Name INFERRED.
Process* sub_0a6f450(Process* p, Process* root)
{
    Process* r = sub_0a7dd00(p);
    if (r)
        return r;
    for (; p; p = sub_0a7dce0(p)) {
        if (p == root)
            return NULL;
        r = sub_0a7dd20(p);
        if (r)
            return r;
    }
    return NULL;
}

// @func 0x00a6f4c0
// Slot +0x128 of vt_14edde0: empty.
void Process::vf_128()
{
}

// @func 0x00a6f4d0
// Checked downcast: the object when bit 0 of m_flags is set (Process() sets it,
// the tree-node constructor sub_0a7d6b0 clears the flags), else NULL.  Two
// identical copies (0xa6f4d0 with 6 callers, 0xa6f4e0 with none), probably the
// const and non-const overloads.  INFERRED.
Process* sub_0a6f4d0(Process* p)
{
    return (p->m_flags & 1) ? p : NULL;
}

// @func 0x00a6f4e0
const Process* sub_0a6f4e0(const Process* p)
{
    return (p->m_flags & 1) ? p : NULL;
}
