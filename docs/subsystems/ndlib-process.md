# ndlib/process (TUs 1201-1221)

The process system: every game entity that runs per-frame logic is a `Process`
living in a relocatable process heap, linked into a tree, updated per bucket,
killed through a dead list. Reconstructed by recon-proc. 433 functions are
recorded: 46 byte-matched, 386 reconstructed, 1 named. The named one is
`SpawnProcess` at 0xa80bb0 (2.6 KB), with notes only.

Evidence tags as in the headers: [V] seen in code, [N] name from a string in the
image, [I] inferred.

## Files

| TU | File | Content |
|---|---|---|
| 1201 | src/shared/ndlib/process/processlist.cpp | ProcessListNode pool (0x400 nodes, one spin lock) |
| 1202 | src/unsorted/tu_1202.cpp | spawn-info (vt_14ed1f0) members |
| 1203 | src/shared/ndlib/process/process-tree.cpp | tree links, SetName, ChangeParentProcess |
| 1204 | src/unsorted/tu_1204.cpp | event script natives |
| 1205 | src/unsorted/tu_1205.cpp | Event send / global event queue |
| 1206 | src/unsorted/tu_1206.cpp | relocation stubs |
| 1207 | src/shared/ndlib/process/deferred-event.cpp | DeferredEvent |
| 1208 | src/shared/ndlib/process/process-snapshot.cpp | ProcessSnapshot |
| 1209 | src/shared/ndlib/process/debug-selection.cpp | DebugSelection, debug menus |
| 1210, 1213 | src/unsorted/tu_1210.cpp, tu_1213.cpp | small process subclasses (base UNRESOLVED) |
| 1211 | src/shared/ndlib/process/clock.cpp | Clock (1/300 s ticks) |
| 1212 | src/unsorted/tu_1212.cpp | PersistentEvent |
| 1214 | src/shared/ndlib/process/process-heap.cpp | ProcessHeap (ScanForProcessDroppings) |
| 1215 | src/shared/ndlib/process/process-critical-section.cpp | job read/write lock per process |
| 1216 | src/unsorted/tu_1216.cpp | ProcessError / ProcessError3d |
| 1217 | src/shared/ndlib/process/process-spawn-info.cpp | ProcessSpawnInfo |
| 1218 | src/shared/ndlib/process/process-mgr.cpp | ProcessMgr (g_processMgr = g_1769bb0) |
| 1219 | src/shared/ndlib/process/bound-frame.cpp | BoundFrame (src/include/unk/bound-frame.h) |
| 1220 | src/shared/ndlib/process/process.cpp | Process base, state machine, execution, kill/destroy |
| 1221 | src/shared/ndlib/process/new-process.cpp | SpawnProcess (named only) |

Shared declarations: `src/include/unk/process.h`.

## Process layout (sizeof 0xc8, tree nodes are spaced 0xe0 apart)

| Off | Field | Meaning |
|---|---|---|
| +0x00 | vptr | vt_14edde0, 48 slots (below) |
| +0x08 | m_name[32] | debug name, truncated with "..." (sub_0a6ef30) |
| +0x28 | field_28 | type/name string |
| +0x30 | field_30 | SID of field_28 |
| +0x38 | field_38 | type record (registry g_1a89ce8) |
| +0x40 | m_flags | bit-field struct in the original ('m_flags.m_reachedOnKill' [N]) |
| +0x44 | m_reachedRefresh [N] | set by Process::RefreshSnapshot |
| +0x46 | field_46 | "accessed/updated" mark, written between lfence/sfence |
| +0x48 | m_snapshotRefreshJobId [N] | -1 when idle |
| +0x50/58/60/68 | handle records | parent, first child, next sibling, previous sibling |
| +0x70 | heap | ProcessHeap the object lives in ('pHeap') |
| +0x78 | m_pHandle | own handle record (record+8 == this) |
| +0x80 | ProcessSnapshot* | ('pSnapshot') |
| +0x88 | allocation size | used by DestroyProcess |
| +0x8c | unique id (pid) | from an atomic counter, never 0; cleared on kill |
| +0x90 | state machine block ('fsm') | see below |
| +0x98 | dead-list link | |
| +0xa0 | m_pLevel [N] | |
| +0xa8 | user id | SID of "<name>-<n>", key of the manager's id table |
| +0xac | -1 | UNRESOLVED |
| +0xb0 | Clock* | m_frame at +0x10 |
| +0xb8 | U32 | cleared before each update |
| +0xc0 | time of death | *sub_09b1f00() |

Handle record (0x28 bytes): +0x08 process, +0x20 object size, +0x24 "destroyed".

m_flags bits: 0x1 real process, 0x2 failed, 0x4 killed, 0x8 destroyed, 0x10
spawning, 0x20 updating, 0x40 Init ran, 0x80 vf_68 ran (registered in the id
table), 0x100 m_reachedOnKill, 0x200 m_enteredOnKill, 0x400 relocated, 0x800 in
a state, 0x1000 state change requested, 0x4000/0x8000 updated this frame,
0x10000 switching state, 0x20000 skip when time is stopped, 0x80000 dead,
0x100000/0x200000/0x400000 update/script/region-control (letters U/T, S, R),
0x1000000/0x40000 used by vf_e8, 0x2000000 parallel bucket list.

## Vtable (named slots)

+0x00/+0x08 destructors; +0x10 relocate(delta, lo, hi); +0x30 GetName;
+0x38 GetHandle; +0x50 go Die; +0x58 go Active; +0x60 Init(spawnInfo) (returns 0
or an error code); +0x78 default event handler; +0x88 pre-update; +0x90
ProcessUpdate [N]; +0x98 script update; +0xa0 region-control update; +0xb0
frames in state; +0xb8 ValidateInternalPointer [N]; +0xc0 event dispatch;
+0xc8 ChangeParentProcess [N]; +0xd0 user id; +0x120 load(bit stream);
+0x148 debug flag letters; +0x158 OnKillProcess [N, medium]; +0x160 may a
state replace the pending one; +0x168 failure message; +0x170 create snapshot;
+0x178 RefreshSnapshot [N]. The others keep vf_ names (process.h comments).

## State machine

The state machine block (+0x90) holds the current state object, the pending
state record, the previous record, the state size and allocation size
('fsm.m_stateSize', 'm_stateAllocSize' [N]), the buffer, and a frame stamp
with an update counter. A state record ({class, state name, factory, SID,
priority}, built by sub_001b9a0) creates the state object (vtable: dtor,
OnEvent, Enter, Exit, Update, Relocate). Process has two base states:
"Active" (priority 6) and "Die" (priority 0, Enter = KillTree).

- **Request a state** (vf_50/vf_58 -> sub_0a802a0): store the record as
  pending when vf_160 agrees (a lower priority value wins) and set 0x1000.
- **Switch** (sub_0a7e5d0, on update): ExitState (Exit, record kept as
  previous, destroy). Then SwitchToNewState [N]: push a heap allocator over the
  state buffer, run the factory and Enter, record the used size, and assert
  that the allocator stack is balanced.

## Per-frame update (ProcessMgr -> ExecuteProcesses)

1. `sub_0a78470(bucket)` (process-mgr.cpp) flattens a bucket subtree into two
   lists: parallel (flag 0x2000000, when field_0b is set) and serial.
2. ExecuteProcesses runs these steps:
   1. Refresh snapshots: ProcessUpdateSnapshotJob runs as up to 4 jobs over
      one work block with 0xfacebeef sentinels.
   2. Run the parallel list as AsyncProcExecuteUpdateJob jobs through
      SpawnerJob, 8 per batch. Bucket 7 runs async and is waited for
      afterwards.
   3. Run the serial list inline.
   4. Queue script and region-control processes with the manager. These are
      only allowed up to the Attach bucket (5).
   5. Refresh snapshots again.
3. CleanupDeadList runs.

The update of one process (sub_0a7e5d0):
- sets the updating flag and the per-job "updating process" context;
- calls vf_88;
- switches state if a state is pending;
- runs the state's Update, or ProcessUpdate when there is no state machine;
- sets 0x8000;
- clears the context;
- copies 0x8000 into +0x46.

Two per-job hashes map a job id to a process: the context process (critical
section owner) and the updating process. Each has a reader/writer lock word in
which bit 63 is the writer. IdleProcess means "none".

## Kill and destroy

The steps below go from KillTree to destruction.

1. **KillTree** walks the subtree through the handle records. It asserts
   that kills are allowed. For each live process it:
   - asserts that the process is not selected in the debugger, when that
     option is on;
   - calls OnKillProcess, checks the reached/entered flags, and calls
     `g_processMgr.OnProcessKilled`;
   - marks the process killed (0x80004), clears the pid, stores the time of
     death, and pushes it onto the dead list (spin lock).
2. **CleanupDeadList** repeatedly takes the dead list:
   - reparents each process under DeadTree, with a 10000-entry watchdog;
   - exits the states of killed processes under DeadTree;
   - destroys them children-first through DestroyProcess.
3. **DestroyProcess** runs the destructor inside a heap allocator over the
   object's own block, then marks the handle destroyed and clears the vptr.
   The heap scans for leftover pointers when the manager's field_02 is set.

## Open questions

- Base class name of the state objects, and the bodies of the base
  Enter/Exit/Update. They are not in TU 1220.
- 0xa7d4a0 (empty, 426 references) is taken to be the base state destructor.
- What g_17697a0 is. It is copied [0] -> [1] before every update.
- Process +0xac, the vf_e8 kinds 6/7, flag bits 0x40000/0x1000000.
- Type ids 0x971d03e4 (tree node record) and 0x5ee1555c (DestroyProcess
  exempts this type from the "updating" assert).
- sub_0a5ccc0 (called after the bucket-7 wait), sub_09881a0 (heap free).
- Mismatches are mostly register allocation and instruction order; the
  per-TU header helpers mismatch everywhere.
