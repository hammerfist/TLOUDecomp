# Common audio and dialogue

Owner: codex-third. Original source path is `shared/src/common/audio/dialog-manager.cpp` (TU 10,
0x14710..0x184ce). Its subsystem code is in `src/shared/common/audio/dialog-manager.cpp`.

## Reconstructed behavior

`sub_0016480` (0x16480) is installed as a vox callback by `PlayDialogRecursive` (0x15be0).
The callback checks its second argument's low byte. If set, it reads a lambda pointer at
the third argument's +0x30 and invokes `sub_0bbd9e0(lambda, 0, nullptr)`; if the flag is clear
or the pointer is null, it returns. This follows the branch and data flow in the function's
disassembly; the function retains its address-based name.

`sub_0bbd9e0` is declared in `unk/script.h` with the prototype from its definition in
`ndlib/script/script-manager.cpp`. This is the shared cross-TU declaration used by the callback.

`sub_0016820` (0x16820) is the companion callback installed by `PlayDialogRecursive`. When
enabled, it reads a key at callback context +0x30, checks that key in each imported module's
hash table, and for every match writes the game-interface frame to record +0x24 and the timing
frame (`g_1524a70.field_18` +0x58) to record +0x20. The key, lookup path, loop bound, and writes
are directly visible in the disassembly; the record roles are descriptive interpretations.

`RequestDialogInternal` (0x168b0) allocates and enqueues a type-3 vox request. It copies the
passed conversation handle, deep-copies the fact dictionary through TU 16's `sub_00241a0`,
stores the callback context and flags, and appends the request to the queue. If the queue's
processing byte is already set, it follows the assert path instead. Its descriptive name comes
from the function-name string embedded in that assert path.

`AllocRequest` (0x169b0) obtains 0x38 bytes with allocation context 0x41 and initializes the
request through TU 16's `sub_0024170`. Unless config byte +0x13 disables locking, it tracks
the active job id or tagged native-thread handle in the recursive lock at 0x1567820, incrementing
and later releasing its depth. The function initializes the allocation before checking it for
null, matching the observed call order. Its name is supported by the assert function string.

`RequestDialog` (0x170b0) uses a scoped temporary allocator while it copies the caller's
fact dictionary with four spare slots. It inserts up to four speaker ids under the four
keys in `g_001565d50`, boxing each as type 3, then submits the new dictionary through
`RequestDialogInternal`. It asserts on a nonpositive input count but continues through the
assert path in the reconstructed control flow. If dictionary creation fails, the original
cleanup path passes the initial facts pointer to `sub_0735fb0` after the scoped allocator
destructor; that sequence is preserved. Its name comes from the assertion function string.

The fact dictionary copy helper `sub_077c0f0` is declared in `unk/facts.h`. The callback-chain
declaration in `unk/sfx-process.h` aliases the compiled `VoxCallbackContext::FireAndDestroyChain`
symbol from TU 731, allowing the TU 10 call to resolve to the existing implementation.

`sub_0016fc0` (0x16fc0) gates a request on the presence of the first key in
`g_001565d50`. A miss prints the supplied dialog-request message and destroys the callback
chain after the scoped allocator is released. When the first key exists, it performs the next
two lookups in order and only performs the fourth lookup if both succeed; all of those paths
then submit the request and transfer the callback chain. No role name is evidenced, so the
function keeps its address-based identifier.

`sub_0017270` (0x17270) is a one-speaker adapter. It reads a speaker id from argument 3
at +0xa8, writes it to a local one-element list, then forwards it to `RequestDialog` with
speaker count 1, along with the flags, facts, conversation, and callback context. No name
evidence is present.

`sub_00172b0` (0x172b0) is the two-speaker adapter. It reads the ids at +0xa8 from the
third and fourth arguments into a local two-element list, then forwards that list with count 2
to `RequestDialog`, preserving the manager, flags, facts, conversation, and callback context.
No name evidence is present. The reconstruction compiles and reports `MATCH`; this is an
object comparison, not behavioral verification.

`sub_00172f0` (0x172f0) does the same for three speakers, reading each id at +0xa8 and
calling `RequestDialog` with count 3. No name evidence is present. It compiles but reports
`MISMATCH`; objdiff shows differences in local array placement and register forwarding. No
behavioral verification was run.

`sub_0017340` (0x17340) does the same for four speakers, reading each id at +0xa8 and
calling `RequestDialog` with count 4. No name evidence is present. It compiles but reports
`MISMATCH`; no behavioral verification was run.

`sub_00173a0` (0x173a0) adapts a `Unk_SpeakerSelector`. For a nonzero count at +0x18 it calls
the selector's vtable slot +8, then submits the ids at +8 with the empty conversation handle
`g_16207d0`. For a zero count it destroys the callback context only when that pointer is
non-null. The function compiles and reports `MISMATCH`; no behavioral verification was run.

`sub_0017420` (0x17420) allocates a 0x40-byte vox request with allocator context 0x41,
initializes it through TU 16's `sub_0024350`, and conditionally enters/releases the recursive
owner lock at `g_1567820`. The initializer call precedes the null assertion in the image and is
kept in that order. The assert's function string is `AllocRequest`, already used by another
function in this TU, so this address keeps its placeholder. It compiles with `MISMATCH`; no
behavioral verification was run.

The declaration `sub_0024350(void*)` was appended to `unk/common-audio.h` for the cross-TU
initializer call.

`sub_0017920` (0x17920) is the callback used during region-tag traversal. It reads tags
`0xcc2cd4bc` and `0xb03dbac2` from each nonnull region; for each nonzero integer value it stores
the region pointer and value in the corresponding local accumulator arrays while that array's
count is at most 7. It always returns true. The local accumulator layout is confined to this TU
and marked inferred. The function compiles with `MISMATCH`; no behavioral verification was run.

## Reconstruction proposal: 0x17570

The assert strings identify this function as `GetNextSpeakerContext`. Its disassembly remaps
speaker fact keys in a copy of the original dictionary when the requested speaker key matches
one of entries 1 through 3 in `g_001565d50`; the 4x4 remap table at `0x108b5c0` contains rows
`{0,1,2,3}`, `{1,0,2,3}`, `{2,1,0,3}`, and `{3,1,2,0}`. The copy is allocated by TU 767's
`sub_077c050` (0x77c050), whose declaration is currently absent from `unk/facts.h`. That header
is owned by another agent, and repository instructions say to propose cross-agent header changes
instead of making them. Proposed declaration, based on the callee ABI and its existing
`FactDictionary` definition: `FactDictionary* sub_077c050(void* pMgr, U32 capacity);`.

The TU's reconstructed functions and build counts are tracked in
[`docs/progress/codex-third.md`](../progress/codex-third.md). `MATCH`/`MISMATCH` report object
comparison only; this callback has not had behavioral verification.

## Reconstructed getter: 0x17bd0

`sub_0017bd0` returns the 32-bit value at `0x1565ea4`, which is offset `+0x10c` from
`g_001565d98`. The current shared declaration intentionally leaves that region as padding, so the
function accesses the observed address through a byte pointer rather than extending the global
structure layout. It compiles with `MISMATCH`; no behavioral verification was run.

`sub_0017be0` is the adjacent 32-bit getter for `0x1565ea8` (`g_001565d98 + 0x110`). This
offset also remains unnamed in the shared global layout. It compiles with `MISMATCH`; no
behavioral verification was run.

`sub_0017bf0` takes a key and walks the imported-module registry. For each module it searches
the table at module `+8`; if the key is present, it writes the timing frame to entry `+0x20` and
the game-interface frame to entry `+0x24`. It uses the existing `sub_0bbdbf0` declaration and
compiles with `MISMATCH`; no behavioral verification was run.

`sub_0017ef0` is a vtable thunk that tail-calls global `operator delete(void*)` with its incoming
pointer. Its type name is not evidenced. The thunk compiles with `MATCH*`; no behavioral
verification was run.

`sub_0017b70` writes a boxed value with type `2`. Starting from `0xc0000000`, it examines each
remap pointer and considers its `+0x20` signed value only when the adjacent `+0x24` frame equals
the game-interface frame at `+0x2eac`. It retains the largest signed candidate and writes only
the low 32 bits to the boxed value, matching the observed store width. The ABI check found no
contradiction; the function compiles with `MISMATCH`, and no behavioral verification was run.

`sub_0017ee0` is a bare `ret` at a vtable slot. It is reconstructed as a no-op with an unused
receiver argument; no function name or additional behavior is evidenced. It compiles with `MATCH`.

The vtable entries at `0x17f00`, `0x17f10`, and `0x17f20` are also bare returns. Each is
represented as a no-op with an unused receiver. Their bodies compile with `MATCH`; names and
more specific prototypes are not evidenced.

Additional TU 10 vtable entries: `sub_0017fb0` is a bare-return no-op; `sub_0017fc0` returns
whether receiver byte `+0x42` has bit 3 clear; `sub_0017fd0` and `sub_0017ff0` return zero;
`sub_0017fe0` returns the qword at receiver offset `+0x78`. All five compile with `MATCH`. Their
address placeholders remain because no function-name evidence is present.

`sub_00180c0` looks up the requested key in the entity table reached through receiver `+0x58`
and nested object `+0x68`. If the entry exists, it converts that value to bool using the supplied
default pointer; when the receiver object or entry is absent, it returns the pointed-to default
byte as a bool. Existing `unk/level.h` declarations cover the two helper calls. It compiles with
`MISMATCH`; no behavioral verification was run.

`sub_0018100` follows the same table path for an integer property. It returns the converted entry
value when present and the caller's pointed-to default when the receiver object or entry is
absent. The existing `sub_079ea80`/`sub_079eb40` declarations in `unk/level.h` cover its calls.
ABI check found no contradiction; object comparison reports `MATCH*`.

The adjacent methods `sub_0018140`, `sub_0018180`, and `sub_00181c0` use the same entity-table
lookup and fallback path for float, string-id, and C-string values respectively. They tail-call
the matching conversions already declared in `unk/level.h` and compile with `MATCH*`; no
behavioral verification was run.

## Reconstruction proposals with cross-TU dependencies

`sub_0017b10` (0x17b10) looks up the incoming id in the dialog manager's audio-prefetch table,
then passes each id from the returned record list to TU 16's `sub_0021a90(id, 0, 3)`. The latter
has no shared declaration in the common-audio header, whose owner is another agent. Proposed
ABI-level declaration: `void sub_0021a90(U32 id, U32 mode, U32 type);`. The function's first
argument appears unused; its second argument is the id.

`sub_00179e0` (0x179e0) has the assert function string `HandleTriggeredEffect`. It reads two
effect parameters through `sub_0a0c330` and `sub_09d4640`, and may resolve the resulting symbol
with `sub_07eaa10` before forwarding a speaker id to `RequestDialog`. The first two helpers lack
shared declarations; they are currently declared locally in other TUs. Those declarations need
to be placed in the appropriate defining-area header before this function can be reconstructed
without adding prohibited file-local cross-TU declarations.

`sub_0017c80` (0x17c80) validates the supplied boxed value, binary-searches a sorted list for four
speaker keys, reads a boxed id from a matching entry, resolves that id to a process, and uses
TU 16's `sub_0023ae0` and `sub_00282f0` to notify its vox controller. The TU 16 helpers have no
shared declarations in the common-audio header. These dependencies should be declared by that
header's owner before implementing the caller. All three functions remain unclaimed and
unreconstructed pending those shared declarations.

## codex-third: TU 16 `vox.cpp`

`sub_001e990` compares at most the requested number of bytes using the platform
`_Getptolower` table. It indexes the table with unsigned byte values, stops on a
zero second byte or a differing folded value, and returns the sign of the final
signed 16-bit table-value difference. A zero count returns zero. It has no
known callers or name evidence, so the address-based name is retained.

`sub_001ea20` scans the first string for a case-insensitive match of the second,
using `strlen` and `_Getptolower`; it returns the matching address or null, and
returns the first string for an empty second string. No caller or name evidence
is present, so it retains its address-based name.

`sub_001eb00` clears 0x100 bytes beginning at `0x1566c30` and returns that
address. Its caller passes the dword at receiver offset `+0x23c`, which the
function does not read, then formats the returned buffer as `%s`. The buffer's
role beyond that use is unresolved.

`sub_001eb50` acquires `g_1567840`, checks the invariant
`s_voxNumCharacters == 0 || s_voxCharacterTable != NULL`, scans the table in
0x20-byte entries with `VoxTypesMatch`, releases the lock, and returns the
matching entry or null. The names of the count and table come from that assert
text. The assert's `FindCharacterVoxTableNoLock` function string is shared with
the separate no-lock scan at `0x1ec60` and is retained as evidence for that
helper; `0x1eb50` keeps its address-based name.

`VoxTypesMatch` (0x1ed20) returns true when either input is `0x80e056d1` or the
inputs are equal. Otherwise it obtains `pVoxCharacters` through
`sub_0bc4d50(0x9441df14, g_sidVox, NULL)` and checks whether either ordered
pair occurs in the 0x30-byte records beginning at the array pointer plus 0x18.
The function name is supported by its assert function string. The owner and
initialization of `g_sidVox` remain unresolved. Its name is also confirmed by
assert text in `LookupVoxInfo`.

`sub_001ec60` performs the same character-table scan without taking
`g_1567840`. It asserts the table invariant, calls `VoxTypesMatch` for each
entry, and returns the first matching entry or null. Its assert contains the
string `FindCharacterVoxTableNoLock`; the existing shared declaration and
vox-action/vox-remap call sites continue to use the address-based symbol.

`sub_001ee60` checks a local list when its signed count at receiver `+0x17` is
positive and its pointer at `+0x20` is nonnull. It compares each 0x18-byte
record's dword at `+0` through `VoxTypesMatch` and returns that record. A zero
count or null list falls back to `sub_001eb50`, then searches the returned
character's `field_08` DC table with the dword at receiver `+8` as key. A
negative count with a nonnull list returns null. The shared
`Unk_VoxCharacter` layout now exposes `field_00` and `field_08`; its 0x20-byte
size and existing `field_10` / `field_18` offsets are unchanged.

`LookupVoxIgcInfo` (0x1eef0) asserts `g_sidVoxIgc[0] != INVALID_STRING_ID`,
then uses the signed count at `0x15678b0` to query each module id with
`sub_0bc4d50(id, moduleId, NULL)`. It returns the first nonnull result or null.
The function name and `g_sidVoxIgc` name come from assert text; the count's
meaning and the global storage's owner / initialization are unresolved.

`LookupVoxInfo` (0x1f020) asserts that `g_sidVox` and `g_sidVoxMp` are valid,
then queries the base vox module, each IGC module in order, and finally the
multiplayer module using `sub_0bc4d50(id, moduleId, NULL)`. The global and
function names are evidenced by assert text. The original inlines the IGC scan;
the reconstruction reuses `LookupVoxIgcInfo` for the same ordered search. The
global owners and initialization remain unresolved.

`sub_001f170` (0x1f170) keeps its current cache when a nonzero requested type
matches the cached id at `+0x24`. Otherwise it clears the first 0x1c bytes,
looks up the module id at `+0x1c`, checks the preceding dword for
`0xe3825e8d`, and walks lookup candidates using `sub_001f260`. For each
candidate it searches the 8-byte records from `+0x10` for the key at receiver
`+0x20`; on a match it stores the module, record, table result, and record
index in the cache. The name remains address-based. Its declaration is shared
because TU19 also calls it. It compiles, with a size-only `MISMATCH` (249 bytes
versus 232; zero differing bytes in the common portion).

`sub_001f260` advances the 0x18-byte lookup cursor used by `sub_001f170` and
`sub_001ffa0`. With a local list, it scans 0x18-byte records from the cursor
index and returns the next record whose first dword matches through
`VoxTypesMatch`, advancing the index. Otherwise it scans the shared character
table from the cursor index and looks up the module's `+8` key in each matching
character's `field_08` table, returning the first nonnull result. Both loops
use unsigned bounds checks; the local-list bound is a sign-extended byte, so a
negative value follows the original unsigned comparison behavior. The function
name remains address-based. It compiles with a size-only `MISMATCH` (209 bytes
versus 230; zero differing bytes in the common portion).

`sub_001f350` returns zero unless bit 0 of `g_001566d40` is set. It hashes the
32-bit input with FNV-1a seed `0x811c9dc5`, selects a bucket using the divisor
at `0x15667b4`, and follows nodes comparing the dword key at `+0x10`. It returns
the value at `+0x18` for a match other than the end sentinel stored at
`buckets[numBuckets]`; a missing key or sentinel match returns zero. The
function name remains address-based, and the table globals' owner and
initialization are unresolved. It compiles with `MISMATCH` (115 bytes both;
73 differing bytes).

`sub_001fa50` performs the same optional hash lookup for an id and returns 0
when no value is found. For a value at the table node's `+0x18`, it returns 2
when that value's byte at `+0x20` is nonzero and 1 otherwise. The existing
callers in TU119 consume these values separately. This reconstruction reuses
`sub_001f350` for the lookup; the original has the hash search inline. Its name
remains address-based. It compiles with a size-only `MISMATCH` (132 bytes
versus 152).

`sub_001faf0` resolves `g_1567f90` through `Unk_ProcessFromHandle`, preserving
the handle checks, process-access hooks, fences, and byte `+0x46` store in that
shared helper. If the handle resolves, it tail-dispatches process vtable slot
`+0x180`; otherwise it returns. Its name remains address-based. It compiles
with a size-only `MISMATCH` (132 bytes versus 140).

`sub_001fb80` lazily queries `LookupPointerInModule(0x4c77ba03, 0x64bc6080)`
when `g_0015678b8` is null. For a nonnull record with positive signed count,
it caches the count and the pointer at record `+8`; then it tail-dispatches
`sub_0022500` with global block `g_001567a00`, whether or not the lookup
populated the cache. The lookup and cache fields are shared with
`sub_001efa0`. Its name remains address-based. It compiles with a size-only
`MISMATCH` (82 bytes versus 79).

`sub_001fbd0` tail-dispatches `sub_0022500` with `g_001567a00`. It is a
12-byte wrapper and builds as `MATCH*`; the relocation to the separately
reconstructed target is unresolved.

`sub_001fbe0` tail-dispatches `sub_0a7a750` with `g_1769bb0`, its VoxTree at
`+0x120`, callback `sub_0023a10`, and null callback data. The callback function
is still unreconstructed. The cross-TU declaration is in `unk/common-audio.h`.
It compiles, with `MISMATCH` (28 bytes both, 7 differing bytes).

`sub_001fc00` makes the same VoxTree walk with the same callback and null data.
It has no discovered callers and no function-name evidence; the placeholder
is retained. It compiles with `MISMATCH` (28 bytes both, 7 differing bytes).

`sub_001f600` is registered by `SyncVoxVoice` as a `sub_0a7a750` process-walk
callback. It calls the process vtable slot at `+0x1f0` only when the process
pointer is nonnull and its dword at `+0x30` equals `0x06981cdd`, then returns
true in every case. Its name remains address-based. The reconstruction matches
all 31 bytes.

`VoxPickCharacterVariation` (0x1f630) obtains the characters voice array using
`g_sidVox`. If the array is present, it counts records whose dword at `+0x18`
equals the requested nonzero id. With no matches, it returns the input id.
Otherwise it allocates a temporary array, copies each matching record's dword
at `+8`, advances the random state `g_001566c18`, and returns the selected
variation using the random value modulo the match count. The function name is
supported by its assert text. It compiles with a size-only `MISMATCH` (857
bytes versus 1041).

`IsVoxCharacterOrGroup` (0x1fc20) obtains the same array and scans its 0x30-byte
records. Its first flag enables comparison of the dword at record `+8`; its
second enables comparison of the dword at `+0x18`. It returns true on the first
selected-field match and false when no selected field matches. Both flags clear
also returns false. The function name is supported by its assert string. It
compiles with a size-only `MISMATCH` (220 bytes versus 369).

`sub_001fda0` (0x1fda0) takes the shared vox lock and returns zero. With queued
work, it computes a cycle cutoff by adding 2 ms (the TSC frequency times two,
divided by 1000) to the current TSC converted to `float`. It looks up the module
id in the high dword of the first queued qword, then scans its 0x10-byte entries
from the shared cursor. It dispatches entries whose dword at `+4` is
`0xe3825e8d`, whose pointer at `+8` is nonnull, and whose pointed byte at `+0xd`
has bit zero set. The dispatch receives the entry dword at `+0`, the low dword
of the queued qword, and `3`; after each dispatch it checks the TSC cutoff and
returns if exceeded. At the end of a module scan or on a missing module, it
clears the cursor, decrements the pending-work count, and shifts that many
queued qwords left before continuing. The function name and queue ownership
remain unresolved. It compiles with a size-only `MISMATCH` (658 bytes versus
501); no behavioral verification was run.

Shared declarations added for this function: its two TU16 entry points and
three queue state globals in `unk/common-audio.h`, plus the loaded module
lookup declaration in `unk/script.h`.

`sub_001ffa0` (0x1ffa0) returns immediately for entry id zero or when byte
`g_0015184fc` is nonzero. It clamps the SFX clock from `g_1622210` to at least
one, then looks up the vox module and validates the dword cookie immediately
before it. A `sub_001f260` cursor walks matching tables for the requested
character type, defaulting to `0x80e056d1`. Each table result is rate-limited by
its dword at `+4` (nonzero timestamps within `0x15f8f` signed ticks are
skipped), then the timestamp is updated. For each nonzero id in its list, ids already reported by
`IsVoxLineInBank` are skipped. The others are formatted as uppercase hex, passed
to `sub_0707190` to form a path and populate a zeroed output dword, then queued
with `PrefetchFile` when the helper result is nonpositive and the output dword
is nonzero. The exact output field role and function name remain unresolved.
It compiles with a size-only `MISMATCH` (606 bytes versus 452); no behavioral
verification was run.

`VoxCacheQueueAddCharacterNoLock` (0x20170) checks the queue for a matching
`id`/`characterType` pair and returns without changing the count if found.
Otherwise it appends the pair as low/high dwords in a qword and increments the
pending count. When the count is at least `0x80`, it executes the assert with
the function's string evidence, then continues into the search/append path if
the assert handler returns. The queue and count globals are the same ones read
by `sub_001fda0`. It compiles with a size-only `MISMATCH` (181 bytes versus
164); no behavioral verification was run.

`sub_0020220` (0x20220) scans the pending vox queue for the first matching
id/type pair. If found, it decrements the count, shifts subsequent qwords left
through the new last index, and stores the new count. An empty queue or a
missing pair returns without writes. It has no name evidence or discovered
callers, so it remains address-named. It compiles with a size-only `MISMATCH`
(344 bytes versus 94); no behavioral verification was run.

`sub_0020280` (0x20280) forwards the return value of `sub_001fda0`; the
original is a five-byte tail thunk called by `GameFramePostRenderUpdate`. It
has no name evidence, so it remains address-named. The source compiles as a
13-byte call/return wrapper (`MISMATCH`); no behavioral verification was run.

`sub_00202a0` (0x202a0) refreshes the state block passed from TU11. It clears
the cached item and result pointers at `+8` and `+0x10` while retaining the
index at `+0x18`, looks up the module id at `+0x1c`, and uses the character type
at `+0x24`. With a positive local table count and nonnull local list, it selects
the first matching 0x18-byte record using `VoxTypesMatch` and sets the item
pointer to that record's list at `+0x10` plus the retained index. Otherwise,
when the local list is absent, it queries the character table and script table
fallback. A valid module remains in the state at `+0`; failed lookup clears the
module and result pointers. Its name and state-block type remain unresolved. It
compiles with a size-only `MISMATCH`; no behavioral verification was run.

`sub_001efa0` lazily queries `LookupPointerInModule(0x4c77ba03, 0x64bc6080)`
when `g_0015678b8` is null. For a returned record with positive count, it caches
the dword count at `0x15678c0` and the pointer at `0x15678b8`, then tests whether
the input id appears in that array. The array and count globals' owner and
initialization remain unresolved.

`sub_001f620` is a one-byte `ret`. Its sole caller, `sub_006ded0`, makes no
explicit argument setup before the call and continues with an allocation. It
is reconstructed as an unnamed zero-argument `void` function; its role remains
unresolved.

`sub_0020b90` is an unreferenced one-byte `ret`. Its role is unresolved; it is
represented as an unnamed zero-argument `void` function.

`sub_0022040` returns the address of opaque global block `g_001566d4c`. Its
three callers read byte `+0x11`; no evidence identifies the field's role.

`sub_0020290` tail-calls `sub_0c6f940` with the opaque state at
`g_001566c18` and seed zero. The RNG state type and function declaration come
from `unk/ndlib-util.h`; the state global remains opaque in `unk/common-audio.h`.

`sub_0023130` returns the 32-bit global at `0x1566d58`; its caller uses the
value during an audio update. The global's role remains unresolved.

`sub_00231b0` tail-calls `sub_0a802a0` with the receiver and state record
`g_001567f70`. The record is initialized as `VoxManager::Active` by
`sub_001b9a0`; the wrapper returns the state-request result. It compiles with
`MATCH*` because the wrapper is a tail call.

`sub_0027290` returns true and is referenced by five vtables at the same slot
offset. The receiver is unused and the slot's role remains unresolved. It
compiles with `MATCH`.

`sub_00231f0` is the `VoxManager` relocation slot at vtable offset `+0x10`.
It tail-calls the base `Process::vf_10` with the receiver and all three
relocation arguments. It compiles with `MATCH*`.

`sub_00280d0` returns the 32-bit field at receiver offset `+0x280`. It is
referenced at a shared vtable slot; the field and slot roles remain unresolved.
It compiles with `MATCH`.

`sub_00282e0` returns the receiver address plus `0x88`. Its caller reads the
returned block at offsets `0`, `8`, and `0xc`; the block's type and role remain
unresolved. It compiles with `MATCH`.

`sub_00294b0` returns the 32-bit field at receiver offset `+0x29c`. It is
referenced at a shared vtable slot; the field and slot roles remain unresolved.
It compiles with `MATCH`.

`sub_0029590` returns the 32-bit field at receiver offset `+0x2a0`. It is
referenced at a shared vtable slot; the field and slot roles remain unresolved.
It compiles with `MATCH`.

`sub_002cf80` stores the supplied 32-bit value at receiver offset `+0x2ac`.
It is referenced at a shared vtable slot; the field and slot roles remain
unresolved. It compiles with `MATCH`.

`sub_002d550` is a one-byte `ret` referenced by vtable slot `0x1474a90`. The
exact slot role is unresolved; the receiver is unused.

`sub_002d560` is the adjacent tail thunk from vtable slot `0x1474a98` to
`sub_0c81050`. The latter is the inferred scalar deallocator, now declared in
`unk/corelib-memory.h` for this cross-TU call.

`sub_002de70` and `sub_002de80` are bare returns referenced by multiple
vtables; their exact slot roles are unresolved. `sub_002de90` is a tail thunk
from vtable slot `0x1474ae8` to `sub_0c81050`.

`sub_002e490` is a bare return shared by 27 vtable slots. Its exact role is
unresolved; its receiver is unused.

`VoxInitialize` (0x20380) returns when its initialized bit is already set.
Otherwise it assigns three observer string ids, computes the memory requirement
and executes the original live assertion when a nonzero available size is too
small. It runs the audio initialization helpers under an allocator, starts the
VOX process, and invokes the metadata update when the stored process handle
resolves. It then clears the 0x110-byte state block, initializes two fixed-size
hash-table pools under allocation context 0x1a, allocates the 0x1000-byte cache
area and registers the VOX and script observers before setting the initialized
bit. The table pointer-field roles remain unnamed. `sub_00209c0` initializes the
related metadata table used by this process. `VoxInitialize` compiles; objdiff
reports `MISMATCH` (1245-byte object versus 1474-byte original). No behavioral
verification was run.

`sub_0020950` constructs a `Unk_SpawnInfo_14ed1f0` with type id `0x79c1b7f2`
and parent `g_1769bb0.field_120`, sets the flag at `+0x48`, and passes the
record to `SpawnProcess`. The address has no name evidence or discovered
callers. It compiles with `MISMATCH` (87-byte object versus 98-byte original);
the remaining differences are code generation around the global parent load
and inlined constructor. No behavioral verification was run.

`sub_00209c0` clears the metadata table's initialization byte, then allocates
0x1028 bytes aligned to 16 under context 0x1a. On success it installs the table
and node-pool pointers, uses 0x18-byte nodes with capacity 0x80, links the pool
to its sentinel, clears the bucket region, and sets the initialization byte.
Regardless of allocation success, it clears 0x300 bytes at metadata offset
0x54 before popping the allocator. The metadata field roles are unresolved.
The function compiles with `MISMATCH` (292-byte object versus 308-byte
original); no behavioral verification was run.

`sub_0020b60` kills the process identified by `g_1567f90`, then zeros the
handle's record pointer and id. It has no name evidence or discovered callers.
It compiles with `MISMATCH` (45-byte object and original, 17 differing bytes);
the differences are the global handle load/store code generation. No
behavioral verification was run.

`sub_0020b00` clears the dialog manager's initialization byte, then calls the
VOX-remap and VOX-action observer shutdown helpers. It kills the process
identified by `g_1567f90`, zeros that handle's record and id, and clears bit 0
of the VOX initialized byte when set. The function has no name evidence or
discovered callers. It compiles with `MISMATCH` (76-byte object versus 89-byte
original); no behavioral verification was run.

`sub_0020ba0` loads the shared metadata address and tail-calls
`sub_0020bb0`. The callee scans the first task-graph list for its flag masks
and writes seven bytes at the VOX state globals. Its first output is set by
mask `0x02000000`, or by the `0x00400000` path when `sub_0649970()` differs
from 3. The other scans test masks `0x1000`, `0x100`, `0x4000`, the sign bit
of the low word, `0x10000`, and `0x80000`. It clears `g_001566e00` after the
scans. The flag roles and function names remain unresolved. Both functions
compile; objdiff reports `MISMATCH` for the 5-byte wrapper versus 12 bytes and
the 499-byte updater versus 497 bytes. No behavioral verification was run.

`sub_0020db0` tail-calls `ClearOncePerCombatMemory` with `g_001567a00`.
`ClearOncePerCombatMemory` holds the VOX spin lock while asserting the three
string ids, dispatching `sub_002df70` over the base, IGC, and multiplayer
modules, then scanning cached task entries to clear bit `0x40` in each
per-entry byte. It releases the lock after the scan. The name is supported by
the assertion strings. It compiles with `MISMATCH` (569-byte object versus
537-byte original); no behavioral verification was run.

`sub_002df70` acts only when the callback type id is `0xe3825e8d`; then it
passes the callback's 64-bit value and mask `0x40` to `sub_002b520`. It compiles
with `MISMATCH` (26-byte object versus 29-byte original). The callback's
`sub_002b520` dependency is reconstructed below. No behavioral verification
was run.

`sub_002b520` selects a matching 0x18-byte entry or looks up the selected
character's entry through its VOX table. It updates bit fields at byte `+7` of
each 8-byte value, either in the selected entry or across the list, using the
observed masks and branch conditions. Its layout roles remain unresolved. It
compiles; objdiff reports `MISMATCH` (339-byte object vs. 392-byte original).
No behavioral verification was run.

`sub_0021800` returns the pointer from `LookupVoxInfo(id)` only when the dword
immediately before it is `0xe3825e8d`; otherwise it returns null. The
address-based helper compiles; objdiff reports a size-only `MISMATCH` (36-byte
object versus 27-byte original, with no differing overlapping bytes). ABI
review found no contradiction. No behavioral verification was run.

`sub_0021820` tail-calls `CacheCharacterDeathSounds(g_001567a00, id)`. Its
14-byte object has no differing overlapping bytes from the 16-byte original;
the size-only mismatch comes from the shorter argument move. ABI review found
no contradiction. The callee remains unreconstructed and no behavioral
verification was run.

`sub_0021a90` acquires the VOX spin lock, calls `sub_001ffa0(entryId,
characterType, mode)`, and releases the lock. It has no name evidence. The TU
compiles; objdiff reports a size-only `MISMATCH` (140-byte object versus
132-byte original, with no differing overlapping bytes). ABI review found no
argument contradiction; the zero written to `rax` is not consumed by its
callers. No behavioral verification was run.

`sub_0021b20` tail-calls `CacheBootFiles(g_001567a00, 0)`. Its 14-byte object
is `MATCH*`: both relocations are present, with the target for the unreconstructed
callee unverified. ABI review found no contradiction. No behavioral
verification was run.

`sub_0021ce0` tail-calls `AdjustGameTime(g_001567a00, id)`. ABI review found
no contradiction; the 14-byte object has no differing overlapping bytes from
the 16-byte original. No behavioral verification was run.

`AdjustGameTime` (0x21cf0; name from its three assertion function strings)
holds `g_1567840` while it follows the pointer slots at metadata `+8` through
the end pointer at `+0x38`, following each nonnull link until it reaches the
selected pointer indexed by metadata `+0x44`. It stores the record-area pointer
from `+0x20` at `+0x10`, initializes the observed 0x18-byte links for the count
at `+0x1c`, clears the list endpoints, and zeroes `index * 8` bytes from the
slot array. It calls `sub_0030110(g_001568008, id)`, increments
`g_001566d68` by `id` only when that global is already nonzero, asserts the
base/IGC/multiplayer string IDs, then dispatches `sub_002e430` for those IDs
under the same lock. The new `sub_0030110` declaration in `unk/common-audio.h`
is based on its observed two arguments and record accesses. The TU compiles;
objdiff reports a size-only `MISMATCH` (667-byte object versus 657-byte
original, with no differing overlapping bytes). No behavioral verification
was run.

`sub_0021f90` scales its float input by `300.0f`, converts the product to a
signed integer, adds the audio time from `sub_070d3d0`, and subtracts `0x4b0`
with 32-bit arithmetic. A zero result becomes one. It stores the candidate in
`g_001566d68` only when it is greater than the existing signed value. The
helper compiles; objdiff reports a size-only `MISMATCH` (81-byte object versus
79-byte original, with no differing overlapping bytes). ABI review found no
contradiction. No behavioral verification was run.

`sub_0022310` always returns true. When the process dword at `+0x30` equals
`0x06981cdd`, it passes the low 32 bits of callback data through
`sub_0be8910` and calls `sub_001f170` on the block at process `+0x3a0`. The
callback retains its address-based name. ABI review found no contradiction.
The TU compiles; objdiff reports a size-only `MISMATCH` (51-byte object versus
52-byte original, zero differing overlapping bytes). No behavioral
verification was run.

`sub_0022350` clears `g_001568008` through `sub_00301d0` and tail-calls
`sub_0a7a750` on `g_1769bb0.field_120` with `sub_0022310`. The script native
caller discards the result. ABI review found no contradiction. The TU compiles;
objdiff reports `MISMATCH` (both objects are 47 bytes, with 8 differing bytes
in the relocation/load sequence). No behavioral verification was run.

`sub_0022380` has the same state-block clear and process-tree tail call as
`sub_0022350`; no callers are recorded for it. It retains its address-based
name. ABI review found no contradiction. The TU compiles; objdiff reports
`MISMATCH` (both objects are 47 bytes, with 8 differing bytes in the
relocation/load sequence). No behavioral verification was run.

`sub_0020fe0` tail-calls `FillOncePerCombatMemory` with `g_001567a00`. Its
12-byte object matches the original, including both relocations when the
callee is mapped to `0x20ff0`. The callee remains unreconstructed.

`sub_0021210` tail-calls `ClearOncePerGameMemory` with the same metadata
address. Its 12-byte object matches the original with both relocations
verified. The callee remains unreconstructed.

`sub_0021440` tail-calls `FillOncePerGameMemory` with `g_001567a00`. Its
12-byte object matches the original with both relocations verified. The callee
remains unreconstructed.

`sub_0021670` passes `g_001567a00` first to the combat-memory clear routine,
then the game-memory clear routine, and tail-calls `ClearShuffleMemory` with
the same address. Its 43-byte object matches the original with all four
relocations verified. The game and shuffle callees remain unreconstructed.

`sub_0021780` walks the same VOX process tree with `sub_0023970`, clears the
same seven observed globals, and tail-calls the subtitle-manager clear routine.
The address-based function compiles; objdiff reports `MISMATCH` (127-byte
object and original, 55 differing bytes). ABI review found no contradiction.
No behavioral verification was run.

`sub_00216a0` walks the VOX process tree with `sub_0023970`, clears the subtitle
manager, zeros the observed VOX globals and 0x110-byte state block, then
tail-calls `ClearOncePerCombatMemory` with `g_001567a00`. The state reset uses
the same overlapping 32-byte stores seen in the disassembly. `sub_0023970`
checks process type `0x06981cdd`; matching processes receive message
`0xc3564d6e` with four zero-valued boxed arguments, and the callback returns
true for either branch. Both functions retain address-based names. Their ABI
checks found no contradictions and the TU compiles; objdiff reports size-only
`MISMATCH` for both (`0x216a0`: 215 bytes versus 209; `0x23970`: 138 versus
156). No behavioral verification was run.

`sub_0021fe0` returns when either supplied string id is zero, looks up the first
id through the process manager, checks the `NdGameObject` downcast, and calls
vtable slot `+0x370`; it then passes the second id to slot `+0x110` on the
returned object. The virtual method roles remain unresolved. The TU compiles;
ABI review found no contradiction. No behavioral verification was run.

`sub_0022050` acquires the shared VOX spin lock, waits using the observed
`0x2711` spin threshold and 1 ms sleep, calls `sub_00220d0` with the low byte of
its argument, and releases the lock. Its sole known caller passes zero and
ignores the return register. ABI review found no contradiction. The TU compiles;
objdiff reports a size-only `MISMATCH` (115-byte object versus 118-byte
original, zero differing overlapping bytes). No behavioral verification was
run.

`sub_00220d0` follows the bucket links until reaching the indexed sentinel,
reinitializes the observed 0x20-byte record links, clears a bucket-array prefix,
then looks up the id array at SID `0x0821d111`. For entries whose returned
records carry the observed `0x12243393` tag, it hashes the dword at `+8`, checks
the selected bucket and node fields, and calls `sub_002e770` on the eligible
paths. It then calls `SyncVoxVoice`, `sub_00301d0`, and walks
`g_1769bb0.field_120` with `sub_0022310`. The low-byte parameter is not read.
The TU compiles; objdiff reports a size-only `MISMATCH` (554-byte object versus
570-byte original, zero differing overlapping bytes). ABI review found no
contradiction. No behavioral verification was run.

`sub_00223b0` clamps its signed input to 0..2 and returns the corresponding
address at `g_001567a00 + index*0x80 + 0x354`. Caller `sub_00186e0` stores the
pointer for the VOX setup path; the returned field's role is unresolved. ABI
review found no contradiction. The TU compiles; objdiff reports `MISMATCH`
(37-byte object versus 46-byte original, with zero differing overlapping
bytes). No behavioral verification was run.

`sub_00223e0` clamps its first signed input to 0..1 and second to 0..2, then
returns `g_001567a00 + (firstIndex*3 + secondIndex)*0x80 + 0x54`. The caller
`sub_00186e0` supplies the first index as 1 on one VOX setup path and stores
the returned pointer. The relocation at `0x1512a78` resolves to
`g_001567a00`; the returned field's role remains unresolved. ABI review found
no contradiction. The TU compiles; objdiff reports `MISMATCH` (49-byte object
versus 77-byte original, with zero differing overlapping bytes). No behavioral
verification was run.

`sub_0022430` acquires `g_1567840`, clears `g_001568008`, walks the process
manager root at `g_1769bb0.field_120` with `sub_0022310`, and releases the lock.
The script entry `0x81290` discards its return value. It retains its address-
based name. ABI review found no contradiction. The TU compiles; objdiff reports
`MISMATCH` (143-byte object versus 137-byte original, with zero differing
overlapping bytes). No behavioral verification was run.

`sub_00224c0` clears `g_001568008` and tail-calls the process-tree walk on
`g_1769bb0.field_120` with `sub_0022310`; its body matches `sub_0022350` and
`sub_0022380`. No callers are recorded, so it retains its address-based name.
ABI review found no contradiction. The TU compiles; objdiff reports `MISMATCH`
(both objects are 47 bytes, with 8 differing bytes in the relocation/load
sequence). No behavioral verification was run.
`sub_00224f0` tail-dispatches `sub_0022500` with `g_001567a00`. Its known
caller at `0x70a5f0` ignores the result. The address-based thunk compiles and
objdiff reports `MATCH` for all 12 bytes after mapping the callee to `0x22500`
(both relocations verified). `sub_0022500` remains unreconstructed; no
behavioral verification was run.

## Shared-header changes

The link audit consolidated the three address-based declarations in
`unk/common-audio.h` at 0x1567860, 0x1567864 and 0x1567870 into the existing
`g_sidVox`, `g_sidVoxMp` and `g_sidVoxIgc` declarations. The definitions in
`vox.cpp` use zero-initialized storage. The module import check and the count
at 0x15678b0 establish the 16-element bound for `g_sidVoxIgc`. The unpadded
name `g_1567860` remains an alias of `g_sidVox` for callers in other units.

The local `unk/audio-725.h` floor and square-root declarations now use
compiler builtins, consistent with the wrappers in `compat/math.h`. TU 725
has its own three-argument declaration for `_FSin`, so including the whole
compatibility header here would introduce a conflicting prototype.
