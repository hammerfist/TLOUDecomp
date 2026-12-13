# codex-third reconstruction log

## 2026-12-10

### TU 2 allocator destructor thunk at 0x80f0

- Reconstructed `sub_00080f0` as a forwarding wrapper to allocator base destructor `sub_0c7e2e0`, matching the tail-call disassembly and vtable reference at `0x14f43f8`.
- Added the missing shared prototype in `unk/corelib-memory.h`. ABI check reports no contradiction; `common-allocator.cpp` compiles with `MATCH*`.
- No behavioral verification was run. Claim released after status recording.
- Implementation commit: `d6a6af3` (`Reconstruct allocator destructor thunk`).

### TU 2 bare return at 0x99f0

- Reconstructed the one-byte `ret` as an unnamed zero-argument `void` function; no callers or table references were found, so its role remains unresolved.
- The ABI report provides no argument or return evidence. The TU compiles with `MATCH`; `tlou.py check` exits 0. No behavioral verification was run.
- Implementation commit: `1ec9f98` (`Reconstruct TU 2 bare return`).

### TU 2 unreferenced bare return at 0x9a10

- Added the one-byte `ret` as an unnamed zero-argument `void` function. There are no discovered callers or table references; no role is inferred.
- ABI check reports no contradiction. The TU compiles with `MATCH`; `tlou.py check` exits 0. No behavioral verification was run.
- Implementation commit: `353fd22` (`Reconstruct TU 2 unreferenced bare return`).

### TU 2 unreferenced bare return at 0x9ae0

- Added the one-byte `ret` as an unnamed zero-argument `void` function. No callers or table references provide a role.
- ABI check reports no contradiction. The TU compiles with `MATCH`; `tlou.py check` exits 0. No behavioral verification was run.
- Implementation commit: `f458c5c` (`Reconstruct TU 2 second unreferenced return`).

### TU 2 allocator vtable zero return at 0xa5c0

- Reconstructed `sub_000a5c0` to return integer zero with an unused receiver, matching `xor eax,eax; ret` and eight vtable references.
- The shared allocator header currently declares the corresponding `vf_50` as `void`; recorded a signature correction proposal in `docs/subsystems/startup.md` and left the separately owned header untouched.
- ABI check found no contradiction for the observed receiver and integer return. The TU compiles with `MATCH`; `tlou.py check` exits 0. No behavioral verification was run.
- Implementation commit: `69ed922` (`Reconstruct allocator vtable zero return`).

### TU 2 allocator vtable slot +0xa0 at 0xa730

- Reconstructed `sub_000a730` as an integer zero return with an unused receiver, matching the instructions and seven vtable references. The existing allocator header already declares slot `+0xa0` with a `U32` result.
- ABI check found no contradiction. The TU compiles with `MATCH`; `tlou.py check` exits 0. No behavioral verification was run.
- Implementation commit: `3b3b3b9` (`Reconstruct allocator vtable slot zero return`).

### TU 2 allocator vtable slot +0xa8 at 0xa740

- Reconstructed `sub_000a740` as `false` with unused receiver, pointer, and subtag arguments, matching `xor eax,eax; ret` and nine vtable references.
- ABI check found no contradiction. The TU compiles with `MATCH`; `tlou.py check` exits 0. No behavioral verification was run.
- Implementation commit: `52b12eb` (`Reconstruct allocator vtable false return`).

### TU 2 allocator vtable slot +0xb0 at 0xa750

- Reconstructed `sub_000a750` as a 64-bit zero return with an unused receiver, matching `xor eax,eax; ret` and nine vtable references. The existing declaration specifies `U64`.
- ABI check found no contradiction. The TU compiles with `MATCH`; `tlou.py check` exits 0. No behavioral verification was run.
- Implementation commit: `ba1d38e` (`Reconstruct allocator 64-bit zero slot`).

### TU 2 allocator vtable no-op at 0xa760

- Reconstructed the bare `ret` as a no-op with an unused receiver, matching slot `+0xc0` and nine allocator vtable references.
- ABI check found no contradiction. The TU compiles with `MATCH`; `tlou.py check` exits 0. No behavioral verification was run.
- Implementation commit: `73b7c62` (`Reconstruct allocator vtable no-op`).

### TU 2 allocator vtable no-op at 0xa770

- Added the bare return at `0xa770` as a no-op with unused receiver, matching slot `+0xc8` and nine allocator vtable references.
- ABI check found no contradiction. The TU compiles with `MATCH`; `tlou.py check` exits 0. No behavioral verification was run.
- Implementation commit: `84e4eec` (`Reconstruct allocator vtable no-op at 0xa770`).

### TU 2 allocator bare return at 0xa780

- Added the bare return as a no-op with unused receiver, matching three allocator vtable references. Its exact slot role remains unresolved.
- ABI check found no contradiction. The TU compiles with `MATCH`; `tlou.py check` exits 0. No behavioral verification was run.
- Implementation commit: `d081b76` (`Reconstruct allocator bare return at 0xa780`).

### TU 16 bare return at 0x1f620

- Added the one-byte `ret` to a new `vox.cpp` TU source file with an unnamed zero-argument `void` signature. The sole caller does not set explicit arguments; the function's role remains unresolved.
- ABI check found no contradiction. The new TU compiles with `MATCH`; `tlou.py check` exits 0. No behavioral verification was run.
- Implementation commit: `cf4ad30` (`Reconstruct TU 16 bare return`).

### TU 16 unreferenced bare return at 0x20b90

- Added the one-byte `ret` as an unnamed zero-argument `void` function. No callers or table references were discovered; its role remains unresolved.
- ABI check found no contradiction. The TU compiles with `MATCH`; `tlou.py check` exits 0. No behavioral verification was run.
- Implementation commit: `639722c` (`Reconstruct TU 16 unreferenced return`).

### TU 16 vtable bare return at 0x2d550

- Added the one-byte `ret` with an unused receiver. It is referenced by vtable slot `0x1474a90`; the exact role remains unresolved.
- ABI check found no contradiction. The TU compiles with `MATCH`; `tlou.py check` exits 0. No behavioral verification was run.
- Implementation commit: `8feb14c` (`Reconstruct TU 16 vtable bare return`).

### TU 16 allocator deleting-destructor thunk at 0x2d560

- Reconstructed the tail jump at `0x2d560` to `sub_0c81050`, with receiver forwarded to the scalar deallocator.
- Added the missing cross-TU declaration to `unk/corelib-memory.h`. ABI reports no contradiction, `vox.cpp` compiles with `MATCH*`, and `tlou.py check` exits 0. No behavioral verification was run.
- Implementation commit: `a967dc0` (`Reconstruct TU 16 deallocation thunk`).

### TU 16 vtable functions at 0x2de70..0x2de90

- Reconstructed two bare-return vtable functions (`0x2de70`, `0x2de80`) with unused receivers and unresolved roles, plus the `0x2de90` tail thunk to `sub_0c81050` at vtable slot `0x1474ae8`.
- ABI checks found no contradictions. `vox.cpp` compiles with `MATCH` for both returns and `MATCH*` for the deallocation thunk; `tlou.py check` exits 0. No behavioral verification was run.
- Implementation commit: `04e7691` (`Reconstruct TU 16 allocator vtable functions`).

### TU 16 shared vtable bare return at 0x2e490

- Added the one-byte `ret` as a no-op with unused receiver, supported by 27 vtable references; exact slot roles remain unresolved.
- ABI check found no contradiction. `vox.cpp` compiles with `MATCH`; `tlou.py check` exits 0. No behavioral verification was run.
- Implementation commit: `d946e88` (`Reconstruct TU 16 shared vtable return`).

### TU 16 state-block getter at 0x22040

- Reconstructed the getter to return the address of opaque global `g_001566d4c`; three callers read byte `+0x11` from the returned pointer.
- Added the cross-TU declaration in `unk/common-audio.h`; the block's semantic role remains unresolved. ABI reports no contradiction, `vox.cpp` compiles with `MATCH`, and `tlou.py check` exits 0. No behavioral verification was run.
- Implementation commit: `8a02d36` (`Reconstruct vox state getter`).

### TU 16 RNG state wrapper at 0x20290

- Reconstructed the 14-byte tail thunk to seed opaque state at `g_001566c18` with zero via existing `sub_0c6f940`.
- Added the opaque global declaration to `unk/common-audio.h`; reused `Unk_RandomMother` and the callee prototype from `unk/ndlib-util.h`. ABI reports no contradiction, `vox.cpp` compiles with `MATCH*`, and `tlou.py check` exits 0. No behavioral verification was run.
- Implementation commit: `2117de2` (`Reconstruct vox RNG state wrapper`).

### TU 16 global dword getter at 0x23130

- Reconstructed the no-argument getter as a read of the dword at `0x1566d58`; its sole caller uses the value during update. The global's role remains unresolved.
- Added the raw global and function declarations to `unk/common-audio.h`; ABI reports no contradiction, `vox.cpp` compiles with `MATCH`, and `tlou.py check` exits 0. No behavioral verification was run.
- Implementation commit: `bcec5a2` (`Reconstruct vox global dword getter`).

### TU 2 caller-supplied bare return at 0x9a00

- Reconstructed the one-byte `ret` with one unused 32-bit argument because its caller passes the low 32 bits from `sub_0c7d010` (a memory-map size lookup). The function's purpose and argument signedness remain unresolved.
- ABI check reports no contradiction. The TU compiles with `MATCH`; `tlou.py check` exits 0. No behavioral verification was run.
- Implementation commit: `1b90248` (`Reconstruct TU 2 caller-supplied bare return`).

### TU 9

- Added ten offset-based accessors at `0x14610`, `0x14620`, and `0x14680`–`0x146f0` in `src/unsorted/tu_0009.cpp`.
- Build result: 4 `MATCH`, 6 `MISMATCH`; all ten compile and are recorded as `reconstructed` / `compiles`.
- TU 9 has no evidenced source path. Its `common` module assignment is low-confidence neighbour interpolation. Names remain address placeholders and the type fields are named by offset.
- The other eight TU 9 functions inspected were more complex; they were released without source changes.

### TU 10, dialogue manager

- Added imported-symbol callbacks at `0x14750`, `0x14820`, and `0x14880`, the constant-return method at `0x14d30`, the byte reset at `0x14f80`, and twelve tiny methods at `0x18000`–`0x180b0` in `src/shared/common/audio/dialog-manager.cpp`.
- Added the offset-based global layout `Unk_001565d98` and its globals to `src/include/unk/common-audio.h`.
- `OnSymbolImported` is supported by the function's own assert string. It is address-qualified in the recorded name because the same short name already exists at `0x8c4350`.
- First build result: 13 `MATCH`, 4 `MISMATCH` across 17 methods; all compile and are recorded as `reconstructed` / `compiles`.
- The first four mismatches are `0x14750`, `0x14820`, `0x14880`, and `0x14f80`. The dialog registration and relocation logic has not been behaviorally tested. Roles and exact prototypes of the tiny vtable methods remain unresolved; their current signatures use the vtable receiver evidence and observed return registers.

### TU 10 entity database accessors

- Added `0x18200`, `0x18250`, and `0x182c0`: a vector property lookup with default, a count of repeated-key records, and a bounded collection of non-default string IDs.
- Reused the existing entity database declarations and helper prototypes from `unk/level.h`; ABI checks found no contradictions.
- Build result for these three: all compile, all `MISMATCH`; the code has not been behaviorally tested.

### TU 10 type factory and initializer

- Reconstructed `DelayedDialogRequest::$TypeFactory` at `0x14cd0` and its static initializer at `0x18370`.
- Added offset-based fields for the `DelayedDialogRequest` derived object and static data touched in `g_001565d98`, plus address-based declarations for fixed data blocks. The type and method names are supported by registration text; the function name at `0x18370` remains an address placeholder.
- Both compile and report `MISMATCH`; neither has been behaviorally tested. All six shared-audio header dependents compiled, as did `src/t1ps4/game/ai/behavior/behavior-throw-grenade.cpp`.
- TU 10 now has 31 reconstructed functions: 13 `MATCH`, 2 `MATCH*`, 16 `MISMATCH`.

### TU 10 request relocation and queueing

- Reconstructed pointer relocation `0x14b10`, clock-limit tree kill `0x14b60`, base kill callback `0x14b80`, and `RequestNextDialog` `0x14bd0`.
- `RequestNextDialog` uses its own assert function-name string as naming evidence; ABI checks for `0x14b80` and `0x14bd0` found no contradictions.
- Added TU16 queue helper/global declarations to `unk/common-audio.h` for the two cross-TU calls. All five `src/shared/common/audio` translation units compile.
- Build results across TU10: 13 `MATCH`, 1 `MATCH*` (`0x14b80`), 12 `MISMATCH`; the new functions compile. `tlou.py check`: 0 errors, 417 warnings in the shared tree.

### TU 10 prefetch initialization and observer callbacks

- Added the observer initializer `0x14710`, full audio manager initializer `0x14d40`, CharacterTree walk `0x14f30`, boolean getter `0x14f90`, and callback `0x15160`.
- The observer initializer writes the same vtable and fields as the inline setup in `0x14d40`. The process-walk callback uses the already declared NPC type check and clears the bit touched by `0x9c830`.
- Added declarations for allocator helpers (`unk/corelib-memory.h`), the faction initialization interface (`unk/game-faction.h`), and the NPC flag helper (`unk/game-ai.h`). The local allocator storage extent in `0x14d40` is inferred from its stack region; behavior has not been emulation-tested.
- Build results across TU10: 13 `MATCH`, 2 `MATCH*` (`0x14b80`, `0x15160`), 16 `MISMATCH`. All five audio translation units compile. `tlou.py check`: 0 errors, 417 warnings in the shared tree.

### Checks and next work

- `python tools/tlou.py check`: 0 errors; warnings remain elsewhere in the shared working tree.
- Request relocation and queueing commit: `dd8e6c33813227144ad489d988311bfab62c2669` (`Reconstruct dialogue request queue callbacks`).
- Observer and initialization commit: `f94c4b2ca71d7f050ecca55b44ff8581ca3865a9` (`Reconstruct dialogue manager initialization`).
- Next: inspect the remaining TU 10 request processing and manager callbacks.
- Initial implementation commit: `294d37f528e305f3ff3fcfa2b8af40043c64c165` (`Reconstruct dialog manager callbacks and TU 9 accessors`).
- Dialogue entity database accessor commit: `975c75786afc8971485648abe0da0d7248b2a3ae` (`Reconstruct dialogue entity database accessors`).
- Type factory and initializer commit: `dad2de47d82c25efb46dd7b6fef8458a0ac19573` (`Reconstruct dialog manager type registration`).

### TU 10 delayed request initialization

- Reconstructed `sub_00148e0`: base process initialization, frame limit and clock setup, conversation handle and parameter copy, and allocation/deep-copy of the optional fact map. The map header is offset-derived and marked inferred; the function name remains an address placeholder.
- ABI check reported no contradiction. The TU compiles; function reports `MISMATCH`, and has not been behaviorally tested.
- TU 10 now has 32 reconstructed functions: 13 `MATCH`, 2 `MATCH*`, 17 `MISMATCH`.
- Implementation commit: `ebf0485` (`Reconstruct delayed dialog request initialization`).

### TU 10 no-op callback

- Added `sub_0014fa0` as the observed single-instruction `ret`, retaining an address placeholder because the body provides no name or parameter evidence.
- ABI check found no contradiction for the chosen void/no-argument declaration. It compiles as `MATCH`; the no-op has no callers or references in the database.
- TU 10 now has 33 reconstructed functions: 14 `MATCH`, 2 `MATCH*`, 17 `MISMATCH`.
- Implementation commit: `5ee052c` (`Reconstruct TU 10 no-op callback`). Curation line-ending cleanup: `de2560c` (`Normalize TU 10 curation row ending`).

### TU 10 exclusive dialog setting gate

- Reconstructed `sub_0014fb0`, called by the `dialog-acquire-exclusive-lock` native and the VOX process. It rejects a differing active ID; otherwise it writes the ID and schedules the observed timed setting (priority 100, duration 30, image constant blend).
- Added the observed `g_001565d98+0x114` field and the `0x108aed4` constant declaration. The role as an exclusive-lock gate is inferred from the caller; the function keeps its address placeholder.
- ABI check found no contradiction. The TU compiles; `0x14fb0` reports `MISMATCH` and has not been behaviorally tested. TU 10 now has 34 reconstructed functions: 14 `MATCH`, 2 `MATCH*`, 18 `MISMATCH`.
- Implementation commit: `c380c3b` (`Reconstruct exclusive dialog setting gate`).

### TU 10 indexed state query

- Reconstructed `sub_0015020`: indices above 15 return true; other indices test the byte at `g_001565d98 + 0x119 + 2 * index` for zero. The function name and higher-level role remain unresolved; its two callers include a character check at `0x9c840`.
- ABI check found no contradiction. The TU compiles; `0x15020` reports `MISMATCH` and has not been behaviorally tested. TU 10 now has 35 reconstructed functions: 14 `MATCH`, 2 `MATCH*`, 19 `MISMATCH`.
- Implementation commit: `0ce72af` (`Reconstruct TU 10 indexed state query`).

### TU 10 indexed state update

- Reconstructed `sub_0015040`: for indices 0–15, stores the supplied boolean inverted into the odd byte at `g_001565d98 + 0x119 + 2 * index`; larger indices leave the table unchanged. Its caller is the `npc-faction-allow-combat-remarks` native.
- ABI check found no contradiction. The TU compiles; `0x15040` reports `MISMATCH` and has not been behaviorally tested. TU 10 now has 36 reconstructed functions: 14 `MATCH`, 2 `MATCH*`, 20 `MISMATCH`.
- Implementation commit: `cd8784b` (`Reconstruct TU 10 indexed state update`).

### TU 10 shared state initialization

- Reconstructed `sub_0015060`: clears the matching dictionary field, initializes faction state, copies the two observed 16-byte blocks, walks the CharacterTree with callback `0x15160`, and tail-calls the player stat-manager routine with its state object.
- Added `unk/game-player.h` for the cross-subsystem function/global declaration, and the observed constant declarations to `unk/common-audio.h`. The function name remains a placeholder.
- ABI check found no contradiction. The TU compiles; `0x15060` reports `MISMATCH` and has not been behaviorally tested. All seven `common-audio.h` consumers compiled. TU 10 now has 37 reconstructed functions: 14 `MATCH`, 2 `MATCH*`, 21 `MISMATCH`.
- Implementation commit: `b0d65ca` (`Reconstruct TU 10 shared state initialization`).

### TU 10 state-mode handler

- Reconstructed `sub_00150e0`: modes 0–2 set faction mode 1, copy two observed blocks, and run the CharacterTree callback; mode 3 sets faction mode 3; mode 4 sets faction mode 2; other values return without action.
- Added declarations for the two constant blocks. ABI check found no contradiction; the TU and all seven `common-audio.h` consumers compile. The function reports `MISMATCH`, has not been behaviorally tested, and keeps its address placeholder.
- TU 10 now has 38 reconstructed functions: 14 `MATCH`, 2 `MATCH*`, 22 `MISMATCH`.
- Implementation commit: `ad6ba56` (`Reconstruct TU 10 state mode handler`).

### TU 10 four-value membership query

- Reconstructed `sub_0015180` as an equality check against the four dwords at `g_001565d50`; all four comparisons are represented. Its name and caller-independent role remain unresolved.
- ABI check found no contradiction. The TU compiles; the function reports `MISMATCH` and has not been behaviorally tested. TU 10 now has 39 reconstructed functions: 14 `MATCH`, 2 `MATCH*`, 23 `MISMATCH`.
- Implementation commit: `02cdc20` (`Reconstruct TU 10 four-value membership query`).

### TU 10 three-value membership query

- Reconstructed `sub_00151b0` as an equality check against entries 1–3 of the four-dword table at `g_001565d50`. No name or caller evidence was found.
- ABI check found no contradiction. It compiles; the function reports `MISMATCH` and has not been behaviorally tested. TU 10 now has 40 reconstructed functions: 14 `MATCH`, 2 `MATCH*`, 24 `MISMATCH`.
- Implementation commit: `89c15d3` (`Reconstruct TU 10 three-value membership query`).

### TU 10 conversation-handle dispatcher

- Reconstructed `sub_00151d0`: invalid handles return 1; valid handles resolve the conversation parameter block and delegate with the observed constant table and a zeroed 16-dword buffer seeded from record +8.
- Added the constant-table declaration and a same-TU prototype for the still-unreconstructed worker `0x15240`. ABI check found no contradiction; `dialog-manager.cpp` compiles and reports `MISMATCH`. The receiver role is unresolved.
- TU 10 now has 41 reconstructed functions: 14 `MATCH`, 2 `MATCH*`, 25 `MISMATCH`.
- Implementation commit: `79bf0b7` (`Reconstruct TU 10 conversation handle dispatcher`).

### TU 10 recursive speaker-mask worker

- Reconstructed `sub_0015240` as a recursive 32-bit mask builder across imported dialogue-module hash tables. It constructs child lookup tables, tracks up to 16 path entries, and handles an optional override list.
- Added local offset overlays for returned hash values, marked inferred, and typed the read-only 0x108b5c0 table as dwords. The original unmatched-override path reads `table[-1]`; that unguarded access is preserved and documented in source.
- ABI check found no contradiction. The TU and all seven `common-audio.h` consumers compile; the function reports `MISMATCH` and has not been behaviorally tested. TU 10 now has 42 reconstructed functions: 14 `MATCH`, 2 `MATCH*`, 26 `MISMATCH`.
- Implementation commit: `67e6469` (`Reconstruct TU 10 recursive speaker mask`).

### TU 10 sorted entry removal

- Reconstructed `sub_00158b0`: lower-bound search of sorted 0x18-byte records by key, removal of the matching record by shifting subsequent keys and 16-byte payloads, then decrement of the qword count.
- ABI check found no contradiction. Its local offset views are inferred; it compiles and reports `MISMATCH`, with no behavioral test. TU 10 now has 43 reconstructed functions: 14 `MATCH`, 2 `MATCH*`, 27 `MISMATCH`.
- Implementation commit: `1687cd3` (`Reconstruct TU 10 sorted entry removal`).

### TU 10 boxed-value array accessor

- Reconstructed `sub_0015af0`: compares an entry pointer with the array end (`data + count * 0x18`), returns 0 at end, otherwise reads the integer value at entry +8 with default 0.
- Reused `sub_0bed100` from `unk/ndlib-util.h`. ABI check found no contradiction; it compiles and reports `MISMATCH`, with no behavioral test. TU 10 now has 44 reconstructed functions: 14 `MATCH`, 2 `MATCH*`, 28 `MISMATCH`.
- Implementation commit: `dbd781c` (`Reconstruct TU 10 boxed-value array accessor`).

### TU 10 process lookups from array entries

- Reconstructed `sub_0015b20`: for a non-end entry, reads a boxed integer ID and resolves it with `sub_07eaa10`; returns null for the end or ID zero. It builds as `MATCH*`.
- Reconstructed `sub_0015b60`: binary-searches the sorted 0x18-byte array by key, resolves the matched boxed integer ID, and returns null on misses/zero. It builds as `MISMATCH`.
- Both ABI checks found no contradiction. TU 10 now has 46 reconstructed functions: 14 `MATCH`, 3 `MATCH*`, 29 `MISMATCH`; no behavioral tests were run.
- Implementation commit: `34b3a2d` (`Reconstruct TU 10 process array lookups`).

### TU 10 dialog callback at 0x16480

- Reconstructed `sub_0016480`: if the callback's enable byte is nonzero, load the lambda pointer from context +0x30 and invoke it synchronously with zero arguments; null/disabled paths return directly.
- Added the existing script runtime function `sub_0bbd9e0` to the shared `unk/script.h` declarations. ABI check found no contradiction; TU 10 compiles. Build comparison is `MISMATCH` and no behavioral verification was run.
- TU 10 now has 47 reconstructed functions: 14 `MATCH`, 3 `MATCH*`, 30 `MISMATCH`. Implementation commit: `62e1485` (`Reconstruct TU 10 dialog callback`).

### TU 10 imported vox record callback at 0x16820

- Reconstructed `sub_0016820`: when enabled, look up the callback key in each imported module's hash table, then stamp matching records with the game frame and timing frame at the observed offsets.
- ABI check found no contradiction. TU 10 compiles; build comparison is `MISMATCH`. No behavioral verification was run. TU 10 now has 48 reconstructed functions: 14 `MATCH`, 3 `MATCH*`, 31 `MISMATCH`.
- Implementation commit: `f64e419` (`Reconstruct TU 10 vox update callback`).

### TU 10 internal dialog request enqueue at 0x168b0

- Reconstructed `RequestDialogInternal`: reject reentrant submissions through the existing assert path, allocate a type-3 request, copy its conversation handle and facts, store the callback context and flags, then append it to the vox request queue.
- The function name is recorded as `string-evidence` from the assertion's `__FUNCTION__` string. Added a shared TU 16 declaration for the request fact-copy helper. ABI check found no contradiction; TU 10 and all six `common-audio.h` consumers compile. Build result is `MISMATCH`; no behavioral verification was run.
- TU 10 now has 49 reconstructed functions: 14 `MATCH`, 3 `MATCH*`, 32 `MISMATCH`.
- Implementation commit: `15415f9` (`Reconstruct internal dialog request enqueue`).

### TU 10 request allocator at 0x169b0

- Reconstructed `AllocRequest`: conditionally tracks the active job/thread as a recursive lock owner, allocates a 0x38-byte record with allocator context 0x41, initializes it through TU 16, follows the null assert path, then decrements/releases the matching lock depth.
- The function-name string `AllocRequest` in its assertion supplies `string-evidence`. ABI check is consistent. TU 10 compiles and 29 consumers of the changed `job.h` / `common-audio.h` headers compile. Build comparison is `MISMATCH`; no behavioral test was run.
- TU 10 now has 50 reconstructed functions: 14 `MATCH`, 3 `MATCH*`, 33 `MISMATCH`.
- Implementation commit: `a5bc6cf` (`Reconstruct TU 10 request allocator`).

### TU 10 public dialog request at 0x170b0

- Reconstructed `RequestDialog`: asserts for nonpositive speaker counts, caps the inserted speakers at four, copies the initial fact dictionary with four spare entries, adds each speaker id under the corresponding key in `g_001565d50`, and submits the request.
- The name is `string-evidence` from the assertion function string. Added declarations for the fact dictionary copy helper and the vox callback chain method. The callback declaration uses the exact compiled TU 731 method symbol. ABI check found no contradiction; TU 10 and all 43 affected shared-header consumers compile. The build comparison is `MISMATCH`; no behavioral verification was run.
- Fixed `RequestDialogInternal` to call the now named `AllocRequest` symbol directly. TU 10 now has 51 reconstructed functions: 14 `MATCH`, 3 `MATCH*`, 34 `MISMATCH`.
- Implementation commit: `30b0d1e` (`Reconstruct TU 10 public dialog requests`).

### TU 10 context-fact request gate at 0x16fc0

- Reconstructed `sub_0016fc0`: under a scoped temporary allocator, requires the first key in `g_001565d50`; on a miss it logs the original message and releases the callback chain. When the first key exists it checks the next two keys in sequence, conditionally looks up the fourth, then enqueues the request regardless of those optional lookup results.
- Kept the address placeholder because no function name evidence is present. ABI check found no contradiction; TU 10 compiles with `MISMATCH`; no behavioral verification was run. TU 10 now has 52 reconstructed functions: 14 `MATCH`, 3 `MATCH*`, 35 `MISMATCH`.
- Implementation commit: `0031872` (`Reconstruct TU 10 dialog fact gate`).

### TU 10 single-speaker request adapter at 0x17270

- Reconstructed `sub_0017270`: reads the speaker id at object +0xa8, packages it into a local one-element list, and forwards the facts, conversation, flags, and callback context to `RequestDialog` with count 1.
- No function-name evidence was found, so the address placeholder remains. ABI check found no contradiction; TU 10 compiles with `MISMATCH`; no behavioral verification was run. TU 10 now has 53 reconstructed functions: 14 `MATCH`, 3 `MATCH*`, 36 `MISMATCH`.
- Implementation commit: `a8a9ae7` (`Reconstruct TU 10 speaker request adapter`).

### TU 10 two-speaker request adapter at 0x172b0

- Reconstructed `sub_00172b0`: reads both speaker ids at object +0xa8 into a local two-element array and forwards it to `RequestDialog` with count 2, retaining the manager and remaining arguments.
- No function-name evidence was found, so the address placeholder remains. ABI check found no contradiction. TU 10 compiles and the function reports `MATCH`; no behavioral verification was run. TU 10 now has 54 reconstructed functions: 15 `MATCH`, 3 `MATCH*`, 36 `MISMATCH`.
- Implementation commit: `52fe8ea` (`Reconstruct TU 10 two-speaker dialog adapter`).

### TU 10 three-speaker request adapter at 0x172f0

- Reconstructed `sub_00172f0`: reads three speaker ids at object +0xa8 into a local three-element array and forwards it to `RequestDialog` with count 3, retaining the manager and remaining arguments.
- No function-name evidence was found, so the address placeholder remains. ABI check found no contradiction. TU 10 compiles; objdiff reports `MISMATCH` with differences in local array placement and register forwarding. No behavioral verification was run. TU 10 now has 55 reconstructed functions: 15 `MATCH`, 3 `MATCH*`, 37 `MISMATCH`.
- Implementation commit: `9bd9968` (`Reconstruct TU 10 three-speaker dialog adapter`).

### TU 10 four-speaker request adapter at 0x17340

- Reconstructed `sub_0017340`: reads four speaker ids at object +0xa8 into a local four-element array and forwards it to `RequestDialog` with count 4, retaining the manager and remaining arguments.
- No function-name evidence was found, so the address placeholder remains. ABI check found no contradiction. TU 10 compiles with `MISMATCH`; no behavioral verification was run. TU 10 now has 56 reconstructed functions: 15 `MATCH`, 3 `MATCH*`, 38 `MISMATCH`.
- Implementation commit: `c8b38be` (`Reconstruct TU 10 four-speaker dialog adapter`).

### TU 10 speaker-selector request adapter at 0x173a0

- Reconstructed `sub_00173a0`: if selector count +0x18 is nonzero, calls virtual slot +8 and submits the speaker ids at +8 using `g_16207d0`; otherwise destroys a nonnull callback context.
- No function-name evidence was found, so the address placeholder remains. ABI check found no contradiction. TU 10 compiles with `MISMATCH`; no behavioral verification was run. TU 10 now has 57 reconstructed functions: 15 `MATCH`, 3 `MATCH*`, 39 `MISMATCH`.
- Implementation commit: `f8d3c9a` (`Reconstruct TU 10 selector dialog adapter`).

### TU 10 vox request allocator at 0x17420

- Reconstructed `sub_0017420`: allocates a 0x40-byte request with allocator context 0x41, initializes it through TU 16's `sub_0024350`, preserves the null-assert ordering, and conditionally acquires/releases the recursive lock at `g_1567820`.
- The assert contains the function string `AllocRequest`, but that name is already recorded for another TU 10 function; kept the address placeholder rather than duplicate it. Added the shared `sub_0024350(void*)` declaration to `unk/common-audio.h`. ABI check found no contradiction. TU 10 compiles with `MISMATCH`; no behavioral verification was run. TU 10 now has 58 reconstructed functions: 15 `MATCH`, 3 `MATCH*`, 40 `MISMATCH`.
- Implementation commit: `f0f0d41` (`Reconstruct TU 10 vox request allocator`).

### TU 10 next-speaker facts at 0x17570 — dependency proposal

- Analysis found the `GetNextSpeakerContext` name in its assert strings and decoded the 4x4 key remap table at `0x108b5c0`. The function depends on TU 767's `sub_077c050` to allocate a `FactDictionary`; `unk/facts.h` has no declaration for it.
- The facts header is owned by another agent, and the repository rules prohibit modifying another agent's header area. Released the claim without adding source. Proposal and the ABI-based declaration are recorded in `docs/subsystems/common-audio.md`.
- Documentation commit: `8b1a2af` (`Document TU 10 speaker-context dependency`).

### TU 10 region-tag callback at 0x17920

- Reconstructed `sub_0017920`: reads the two integer region tags `0xcc2cd4bc` and `0xb03dbac2` and appends nonzero values with their region pointers to separate eight-entry arrays; always returns true.
- No function-name evidence was found, so the address placeholder remains. Added the `unk/region.h` include to use the existing `Unk_Region` and `sub_0805ff0` declarations. ABI check found no contradiction. TU 10 compiles with `MISMATCH`; no behavioral verification was run. TU 10 now has 59 reconstructed functions: 15 `MATCH`, 3 `MATCH*`, 41 `MISMATCH`.
- Implementation commit: `aab7b30` (`Reconstruct TU 10 region tag callback`).

### TU 10 global getter at 0x17bd0

- Reconstructed `sub_0017bd0` as a no-argument 32-bit getter reading `0x1565ea4` (`g_001565d98 + 0x10c`). The shared global layout leaves this offset unnamed, so the implementation uses its address directly without changing the shared header.
- The ABI check found no contradiction and the TU compiled with `MISMATCH`; no behavioral verification was run. Claim released after recording status.
- Implementation commit: `7512c72` (`Reconstruct TU 10 global getter`).

### TU 10 adjacent global getter at 0x17be0

- Reconstructed `sub_0017be0` as a no-argument 32-bit getter of `0x1565ea8` (`g_001565d98 + 0x110`) using raw address access because this offset remains padding in the shared layout.
- ABI check found no contradiction. The TU compiles with `MISMATCH`; no behavioral verification was run. Claim released.
- Implementation commit: `c7ecc8e` (`Reconstruct TU 10 adjacent global getter`).

### TU 10 imported-module record updater at 0x17bf0

- Reconstructed `sub_0017bf0`: walks the imported-module list, looks up the supplied key in each module's table, and writes the timing frame at record `+0x20` and game-interface frame at `+0x24` for matches.
- ABI check found no contradiction. The TU compiles with `MISMATCH`; no behavioral verification was run. Reused `sub_0bbdbf0` from `unk/script.h`; claim released.
- Implementation commit: `ef7f124` (`Reconstruct TU 10 module record updater`).

### TU 10 deallocation thunk at 0x17ef0

- Reconstructed `sub_0017ef0` as a vtable thunk that forwards its incoming pointer to global `operator delete(void*)`. No type name is evidenced.
- ABI check found no contradiction. The TU compiles with `MATCH*`; no behavioral verification was run. Claim released.
- Implementation commit: `297f1b9` (`Reconstruct TU 10 deallocation thunk`).

### TU 491 player-hands dependency review

- Reviewed `0x4c7c30`, `0x4c7d70`, and `0x4c7ea0` (`Enable`). Each reads an animation id from `sub_04a0d90(owner)` before constructing/requesting the hand animation. `sub_04a0d90` is declared only locally in `player-face.cpp`, so these functions cannot use it without an ad-hoc cross-TU declaration.
- Released all three claims without source edits. Proposed adding the existing ABI-level declaration `void* sub_04a0d90(Unk_Player* pPlayer);` to the shared player header owned by another agent (`unk/game-player.h`). No header was changed.
- Documentation commit: `15db4b9` (`Document TU 491 player-hands dependency`).

### TU 1153 final-camera initializer at 0xa253d0

- Reconstructed `sub_0a253d0`: initializes two `g_172db10` records at stride `0x2e0`, writing the observed scalar, byte, and vector defaults. Reused the global declaration from `unk/camera.h` and removed the duplicate local camera-settings declaration that conflicted with that header.
- ABI check found no contradiction. The TU compiles with `MISMATCH`; no behavioral verification was run. No shared header was modified. Claim released.
- Implementation commit: `845b6f3` (`Reconstruct TU 1153 camera initializer`).

### TU 1153 final-camera `Set` review at 0xa25050

- Inspected the function and its callers. The ABI indicates `this`, a `Unk_CameraLocation` pointer, and four float arguments. Its render-camera update requires TU 1240's `sub_0aaafd0`; no shared prototype exists in `unk/render.h`.
- Released the claim without source changes. Proposed `bool sub_0aaafd0(const Unk_RenderCamera* pCamera);` for the render header owned by another agent. Behavior and the unresolved caller-specific float roles are documented in `docs/subsystems/ndlib-camera.md`.
- Documentation commit: `647b2ea` (`Document TU 1153 Set dependency`).

### TU 10 remap-frame boxed value at 0x17b70

- Reconstructed `sub_0017b70`: scans remap records for the game-interface frame, retains the largest signed `+0x20` value from matches (starting at `0xc0000000`), then writes the 32-bit value and boxed type `2`. The unused first argument and four-argument ABI match the existing declaration.
- ABI check found no contradiction. The TU compiles with `MISMATCH`; no behavioral verification was run. Claim released after recording status. TU 10 now has 61 reconstructed functions represented in the source, with 15 `MATCH`, 3 `MATCH*`, and 43 `MISMATCH`.
- Implementation commit: `90c8bb2` (`Reconstruct TU 10 remap frame value`).

### TU 10 empty vtable slot at 0x17ee0

- Reconstructed the bare return as a no-op with an unused receiver, supported by its vtable slot and one-instruction disassembly. ABI check found no contradiction; the TU compiles with `MATCH`. No behavioral verification was run.
- Implementation commit: `0a54a2a` (`Reconstruct TU 10 empty vtable slot`).

### TU 10 bare-return vtable slots at 0x17f00, 0x17f10, 0x17f20

- Reconstructed the three one-instruction `ret` entries as no-op methods with unused receiver parameters; all three are referenced by vtable slots. No names or further behavior are evidenced.
- ABI checks found no contradiction, and the TU compiles with `MATCH` for all three. No behavioral verification was run. TU 10 now has 65 reconstructed functions represented in source: 19 `MATCH`, 3 `MATCH*`, 43 `MISMATCH`.
- Implementation commit: `af16f42` (`Reconstruct TU 10 bare-return slots`).

### TU 10 cross-TU dependency review at 0x17b10, 0x179e0, 0x17c80

- Reviewed each candidate's disassembly and released its claim without adding source because the required callees lack shared declarations: TU 16 `sub_0021a90`, `sub_0023ae0`, and `sub_00282f0`, plus effect-tag helpers `sub_0a0c330` and `sub_09d4640` declared locally in other TUs.
- Recorded the observed behavior and dependency proposals in `docs/subsystems/common-audio.md`. The relevant shared header areas are owned by other agents, so no header was edited. These addresses remain open pending shared declarations.
- Documentation commit: `7c9504b` (`Document TU 10 cross-TU dependencies`).

### TU 10 vtable accessors at 0x17fb0..0x17ff0

- Reconstructed five vtable methods: no-op at `0x17fb0`, bit-3 test of receiver byte `+0x42` at `0x17fc0`, constant-zero returns at `0x17fd0` and `0x17ff0`, and qword getter at `+0x78` at `0x17fe0`.
- ABI checks found no contradictions. The TU compiles with `MATCH` for all five; no behavioral verification was run. TU 10 now has 70 reconstructed functions represented in source: 24 `MATCH`, 3 `MATCH*`, 43 `MISMATCH`.
- Implementation commit: `6e8fde4` (`Reconstruct TU 10 vtable accessors`).

### TU 10 entity-tag bool accessor at 0x180c0

- Reconstructed `sub_00180c0`: reads the entity-tag table through receiver offsets `+0x58/+0x68`, looks up the supplied key, converts a found entry to bool, or returns the supplied default byte. Reused the declarations in `unk/level.h`; no shared header change.
- ABI check found no contradiction. The TU compiles with `MISMATCH`; no behavioral verification was run. Claim released.
- Implementation commit: `1f7f32e` (`Reconstruct TU 10 entity tag bool lookup`).

### TU 10 entity-tag integer accessor at 0x18100

- Reconstructed `sub_0018100` to read the entity-tag table through receiver offsets `+0x58/+0x68`, look up the key, return an integer-converted value, or return the pointed-to default. Reused existing `unk/level.h` helper declarations.
- ABI check found no contradiction. The TU compiles with `MATCH*`; no behavioral verification was run. Claim released.
- Implementation commit: `f377d2e` (`Reconstruct TU 10 integer property accessor`).

### TU 10 entity-tag typed accessors at 0x18140, 0x18180, 0x181c0

- Reconstructed the entity-table lookup/default path for float (`0x18140`), string id (`0x18180`), and C string (`0x181c0`) values, reusing `unk/level.h` declarations.
- ABI checks found no contradictions. The TU compiles with `MATCH*` for all three; no behavioral verification was run. Claims released. TU 10 now has 75 reconstructed source functions: 24 `MATCH`, 7 `MATCH*`, 44 `MISMATCH`.
- Implementation commit: `87c4fd5` (`Reconstruct TU 10 typed property accessors`).

### TU 16 VoxManager Active state wrapper at 0x231b0

- Reconstructed `sub_00231b0` as a tail call to `sub_0a802a0` with the receiver
  and `g_001567f70`, the state record initialized as `VoxManager::Active`.
- Added the shared declaration in `unk/common-audio.h`. ABI check found no
  contradiction; the TU compiles with `MATCH*`. Global `tlou.py check` exits 0
  with pre-existing warnings. No behavioral verification was run.
- Implementation commit: `269baf5` (`Reconstruct VoxManager Active state wrapper`).

### TU 16 shared vtable true return at 0x27290

- Reconstructed `sub_0027290` as a constant true return with an unused receiver.
  Five vtables reference the function at the same slot offset; the slot role is
  unresolved.
- ABI check found no contradiction. The TU compiles with `MATCH`; global
  `tlou.py check` exits 0. No behavioral verification was run.
- Implementation commit: `687d1ab` (`Reconstruct TU16 shared true-return method`).

### TU 16 VoxManager relocation override at 0x231f0

- Reconstructed `sub_00231f0` as a tail call to the qualified base
  `Process::vf_10` implementation, forwarding the receiver and all three
  relocation arguments. The vtable slot is at `VoxManager` offset `+0x10`.
- ABI check found no contradiction. The TU compiles with `MATCH*`; global
  `tlou.py check` exits 0. No behavioral verification was run.
- Implementation commit: `ad13eb3` (`Reconstruct VoxManager relocation override`).

### TU 16 shared dword getter at 0x280d0

- Reconstructed `sub_00280d0` to return the 32-bit value at receiver offset
  `+0x280`. Five vtables share the slot; the field and slot roles remain
  unresolved.
- ABI check found no contradiction. The TU compiles with `MATCH`; global
  `tlou.py check` exits 0. No behavioral verification was run.
- Implementation commit: `a2ca629` (`Reconstruct TU16 shared dword getter`).

### TU 16 shared dword getter at 0x294b0

- Reconstructed `sub_00294b0` to return the 32-bit value at receiver offset
  `+0x29c`. Five vtables share the slot; the field and slot roles remain
  unresolved.
- ABI check found no contradiction. The TU compiles with `MATCH`; global
  `tlou.py check` exits 0. No behavioral verification was run.
- Implementation commit: `8dd3a36` (`Reconstruct TU16 shared field getter`).

### TU 16 shared dword getter at 0x29590

- Reconstructed `sub_0029590` to return the 32-bit value at receiver offset
  `+0x2a0`. Five vtables share the slot; the field and slot roles remain
  unresolved.
- ABI check found no contradiction. The TU compiles with `MATCH`; global
  `tlou.py check` exits 0. No behavioral verification was run.
- Implementation commit: `b67cb39` (`Reconstruct TU16 field getter at 0x29590`).

### TU 16 shared dword setter at 0x2cf80

- Reconstructed `sub_002cf80` to store the supplied 32-bit value at receiver
  offset `+0x2ac`. Five vtables share the slot; the field and slot roles remain
  unresolved.
- ABI check found no contradiction. The TU compiles with `MATCH`; global
  `tlou.py check` exits 0. No behavioral verification was run.
- Implementation commit: `3d734b5` (`Reconstruct TU16 shared dword setter`).

### PR #4 local integration

- Fetched PR head `929b093` and merged it locally on `codex/pr4-integration`.
  Integration commit: `fd958e5` (`Merge pull request #4 render reconstruction`).
- Resolved the duplicate inferred HUD element name, retained the packed texture
  reference ABI and menu field view, retained camera bytes `+0x271/+0x272`, and
  reconciled kernel event queue linkage. Details are in
  `docs/subsystems/ndlib-render.md`.
- Full `tlou.py build`: 666/666 files compiled (MATCH 2145, MATCH* 944,
  MISMATCH 10602). The object-comparison statuses are reported as generated;
  compilation passed for every file.
- `tlou.py check` reports 160 source/marker errors because the local database
  references source files preserved in the workspace stash, not present in the
  clean checkout. The errors point to `player-move-mode.cpp`,
  `common-drawscript.cpp`, `tu_0895.cpp`, `projectile-rendering.cpp`, and two
  markers in `cutscene-util.cpp`.
- The integration branch was fast-forward-pushed to `master` at `fc5bf2b`;
  GitHub's PR page still reports the pull request as open.

### TU 16 receiver offset getter at 0x282e0

- Reconstructed `sub_00282e0` as returning receiver address plus `0x88`. The
  caller reads the returned block at offsets `0`, `8`, and `0xc`; its type and
  role remain unresolved.
- ABI check found no contradiction. TU 16 compiles with `MATCH`; global
  `tlou.py check` reports 160 missing-source errors because reconstruction
  files are preserved in the workspace stash while this checkout is on clean
  `master`; it also reports 2292 existing marker warnings. No behavioral
  verification was run.
- Implementation commit: `bcc3da0` (`Reconstruct TU16 receiver offset getter`).

### TU 16 bounded case-folding comparison at 0x1e990

- Reconstructed `sub_001e990` to compare up to the requested byte count through
  `_Getptolower`, stopping at a zero second byte or differing folded values;
  the return is normalized to the sign of the signed 16-bit difference. No
  caller or name evidence was found, so the address-based name remains.
- ABI check found no contradiction. The TU compiles; the current compiler reports
  `MISMATCH` for this function (object size 156 bytes vs original 131, with no
  differing bytes in the overlapping region). No behavioral verification was
  run.
- Implementation commit: `6dbbabb` (`Reconstruct TU16 bounded case-fold compare`).

### TU 16 case-insensitive search at 0x1ea20

- Reconstructed `sub_001ea20` to scan the first string for the second using
  `strlen` and `_Getptolower`, returning the first matching address or null.
  No caller or name evidence was found, so the address-based name remains.
- ABI check found no contradiction. The TU compiles; the current compiler
  reports `MISMATCH` for this function (object size 180 bytes vs original 215,
  with no differing bytes in the overlapping region). No behavioral
  verification was run.
- Implementation commit: `17fba89` (`Reconstruct TU16 case-insensitive search`).

### TU 16 cleared message buffer at 0x1eb00

- Reconstructed `sub_001eb00` to clear the 0x100-byte buffer at `0x1566c30`
  and return its address. Caller `0x186e0` supplies the dword from receiver
  offset `+0x23c`; the function ignores it. The caller formats the returned
  address as `%s`.
- ABI check found no contradiction. All four `vox*` TUs compile; this function
  reports `MISMATCH` (object size 38 bytes vs original 76). No behavioral
  verification was run.
- Implementation commit: `eee1d00` (`Reconstruct TU16 message buffer reset`).

### TU 16 locked character-table search at 0x1eb50

- Reconstructed `sub_001eb50` to acquire `g_1567840`, check the table invariant,
  scan 0x20-byte entries through `sub_001ed20`, release the lock, and return the
  matching entry or null. `s_voxNumCharacters` and `s_voxCharacterTable` names
  are backed by assert text. The `FindCharacterVoxTableNoLock` assertion string
  is shared with the no-lock helper at `0x1ec60`, so this function keeps its
  address-based name.
- Added its common-audio declaration. ABI check found no contradiction; all
  four `vox*` TUs compile. The current compiler reports `MISMATCH` for this
  function (object size 267 bytes vs original 272). Its lookup dependency was
  subsequently reconstructed as `VoxTypesMatch` at `0x1ed20`; no behavioral
  verification was run.
- Implementation commit: `da5f645` (`Reconstruct locked TU16 character table search`).

### TU 16 `VoxTypesMatch` at 0x1ed20

- Reconstructed the special-id checks and unordered pair lookup over the script
  character table. The name is backed by the function string passed to the
  assertion at `0x1edbc`.
- Added common-audio declarations for `VoxTypesMatch` and the observed dword
  global, now named `g_sidVox` from assert text in `LookupVoxInfo`. Its owning
  TU and initialization are unresolved.
  The existing locked search at `0x1eb50` now calls this reconstruction.
- ABI check found no contradiction. All four `vox*` TUs compile; this function
  reports `MISMATCH` (object size 293 bytes vs original 315). No behavioral
  verification was run.
- Implementation commit: `63c2b51` (`Reconstruct VoxTypesMatch lookup`).

### TU 16 no-lock character-table scan at 0x1ec60

- Reconstructed `sub_001ec60` to assert the table invariant, scan entries with
  `VoxTypesMatch`, and return the first matching entry or null without taking
  the spin lock. Its assert contains `FindCharacterVoxTableNoLock`; the shared
  declaration and action/remap call sites retain the address-based symbol.
- ABI check found no contradiction. All four `vox*` TUs compile; the current
  compiler reports `MISMATCH` (object size 185 bytes vs original 177). No
  behavioral verification was run.
- Implementation commit: `fb203ed` (`Reconstruct TU16 no-lock character search`).

### TU 16 local character lookup at 0x1ee60

- Reconstructed `sub_001ee60` to scan a positive-length local list with
  `VoxTypesMatch`, then fall back through `sub_001eb50` and `sub_0bbdbf0` when
  the count is zero or the local pointer is null. A negative count with a
  nonnull list returns null.
- Added `Unk_VoxCharacter::field_00` and `field_08` from the table key and DC
  table accesses; the 0x20-byte size and existing fields at `+0x10/+0x18` stay
  fixed. ABI check found no contradiction. All six common-audio TUs compile;
  the current compiler reports `MISMATCH` (object size 121 bytes vs original
  133). No behavioral verification was run.
- Implementation commit: `2633bf2` (`Reconstruct TU16 local character lookup`).

### TU 16 `LookupVoxIgcInfo` at 0x1eef0

- Reconstructed the named lookup to assert the first `g_sidVoxIgc` entry is
  nonzero, then query each signed-count module id through `sub_0bc4d50`,
  returning the first nonnull result or null. The function and table names are
  evidenced by the assert text; the count global's role and global storage
  owner / initialization remain unresolved.
- Added common-audio declarations for the observed globals and function. ABI
  check found no contradiction. All six common-audio TUs compile; the current
  compiler reports `MISMATCH` with 105 differing bytes (object and original
  are both 166 bytes). No behavioral verification was run.
- Implementation commit: `2098c81` (`Reconstruct TU16 IGC info lookup`).

### TU 16 lazy module-id membership check at 0x1efa0

- Reconstructed `sub_001efa0` to look up the module table when its cached pointer
  is null, cache the positive count and pointer, then test the input id against
  the array. The storage owner and initialization of both globals remain
  unresolved.
- ABI check found no contradiction. All six common-audio TUs compile; the
  current compiler reports `MISMATCH` (object size 127 bytes vs original 118).
  No behavioral verification was run.
- Implementation commit: `ba1574a` (`Reconstruct TU16 module id membership check`).

### TU 16 `LookupVoxInfo` at 0x1f020

- Reconstructed the base vox lookup, IGC-module search, and multiplayer fallback
  in that order. Both global names and the function name are supported by
  assert text; their owning TU and initialization remain unresolved. The IGC
  scan reuses `LookupVoxIgcInfo` for the same ordered search.
- ABI check found no contradiction. All six common-audio TUs compile; this
  function reports `MISMATCH` due only to size (object 333 bytes, original 329;
  no differing bytes in the shared portion). `tlou.py check` still reports 160
  unrelated missing-source errors; no behavioral verification was run.
- Implementation commit: `11c2aa4` (`Reconstruct TU16 LookupVoxInfo`).

### TU 16 cache refresh at 0x1f170

- Reconstructed the cache-preservation check, cleared-state path, module lookup
  and magic validation, candidate iteration through `sub_001f260`, and the
  matching 8-byte record scan. The name remains address-based. Added its shared
  declaration because TU19 also calls it.
- ABI check found no contradiction. All six common-audio TUs compile; this
  function reports a size-only `MISMATCH` (object 249 bytes, original 232; zero
  differing bytes in the common portion). `tlou.py check` still has 160
  unrelated missing-source errors. No behavioral verification was run.
- Implementation commit: `c33d192` (`Reconstruct TU16 vox cache refresh`).

### TU 16 vox lookup cursor at 0x1f260

- Reconstructed cursor advancement for local records and the shared character
  table fallback. The local records and global character entries are compared
  through `VoxTypesMatch`; matching shared characters query `field_08` with the
  module key at `+8`. Preserved the unsigned comparisons against sign-extended
  local count bytes. Name remains address-based.
- ABI check found no contradiction. The `vox.cpp` object compiles; this
  function reports a size-only `MISMATCH` (object 209 bytes, original 230; zero
  differing bytes in the common portion). No behavioral verification was run.
- Implementation commit: `d80c610` (`Reconstruct TU16 vox lookup cursor`).

### TU 16 optional vox hash lookup at 0x1f350

- Reconstructed the bit-0 gate, FNV-1a bucket selection, linked-node key scan,
  end-sentinel check, and value return. Kept the address-based name and reused
  the existing `Unk_HashTable<U32, void*>::Node` layout. The shared declaration
  already specified a `U64` return used by vox-process.cpp.
- ABI check found no contradiction. `vox.cpp` compiles; this function reports
  `MISMATCH` (115 bytes both, 73 differing bytes). No behavioral verification
  was run.
- Implementation commit: `bce7a4c` (`Reconstruct TU16 vox hash lookup`).

### TU 16 process-walk callback at 0x1f600

- Reconstructed the optional vtable call for a nonnull process whose type dword
  at `+0x30` equals `0x06981cdd`, forwarding the process and callback data, and
  the unconditional true return. `SyncVoxVoice` registers it with
  `sub_0a7a750`; the name remains address-based.
- ABI check found no contradiction. `vox.cpp` compiles and the function is an
  exact `MATCH` (31 bytes). No behavioral verification was run.
- Implementation commit: `0722d6f` (`Reconstruct TU16 process walk callback`).

### TU 16 `VoxPickCharacterVariation` at 0x1f630

- Reconstructed the characters voice-array lookup and assert paths, count of
  nonzero records matching the requested id, collection of each matching
  record's variation id, and random selection using `g_001566c18`. The function
  name is backed by its assert string.
- ABI check found no contradiction. `vox.cpp` compiles; this function reports
  a size-only `MISMATCH` (object 857 bytes, original 1041). No behavioral
  verification was run.
- Implementation commit: `9f1bc62` (`Reconstruct TU16 character variation picker`).

### TU 16 optional hash value state at 0x1fa50

- Reconstructed the lookup result as 0 for missing/null values, 1 when the
  matched value's byte at `+0x20` is zero, and 2 when nonzero. Reused
  `sub_001f350` for the shared hash search; the original inlines that work.
  Added the cross-subsystem declaration used by TU119 callers. Name remains
  address-based.
- ABI check found no contradiction. `vox.cpp` compiles; this function reports
  a size-only `MISMATCH` (object 132 bytes, original 152). No behavioral
  verification was run.
- Implementation commit: `a3aa342` (`Reconstruct TU16 optional hash value state`).

### TU 16 saved-process dispatch at 0x1faf0

- Reconstructed resolution of `g_1567f90` through the shared process-handle
  helper, followed by the vtable `+0x180` dispatch on success. Added the shared
  declaration for the caller in TU1. Name remains address-based.
- ABI check found no contradiction. `vox.cpp` compiles; this function reports
  a size-only `MISMATCH` (object 132 bytes, original 140). No behavioral
  verification was run.
- Implementation commit: `c7aa4df` (`Reconstruct TU16 saved process dispatch`).

### TU 16 startup module-cache warmup at 0x1fb80

- Reconstructed the lazy table lookup and positive-count cache initialization,
  followed by the tail call to `sub_0022500(g_001567a00)`. This lookup shares
  cache globals with `sub_001efa0`; name remains address-based. Added the
  cross-TU declaration for GameInitInternal in TU1.
- ABI check found no contradiction. `vox.cpp` compiles; this function reports
  a size-only `MISMATCH` (object 82 bytes, original 79). No behavioral
  verification was run.
- Implementation commit: `481872f` (`Reconstruct TU16 startup cache warmup`).

### TU 16 vox metadata wrapper at 0x1fbd0

- Reconstructed the tail call to `sub_0022500(g_001567a00)`; no function name
  evidence or direct callers were found, so the placeholder remains.
- ABI check found no contradiction. `vox.cpp` compiles; objdiff reports
  `MATCH*` (12 bytes) with the target relocation unresolved. No behavioral
  verification was run.
- Implementation commit: `02cfdef` (`Reconstruct TU16 vox metadata wrapper`).

### TU 16 VoxTree process walk at 0x1fbe0

- Reconstructed the tail call to `sub_0a7a750` with `g_1769bb0`, the process
  manager's VoxTree at `+0x120`, callback `sub_0023a10`, and null callback data.
  Added the shared declaration because TU629 calls this wrapper. The callback
  itself remains unreconstructed.
- ABI check found no contradiction. `vox.cpp` compiles; this function reports
  `MISMATCH` (28 bytes both, 7 differing bytes). No behavioral verification
  was run.
- Implementation commit: `1116fce` (`Reconstruct TU16 VoxTree process walk`).

### TU 16 duplicate VoxTree walk at 0x1fc00

- Reconstructed the second wrapper with the same `g_1769bb0` VoxTree root,
  `sub_0023a10` callback, and null callback data. It has no discovered callers;
  the placeholder name remains.
- ABI check found no contradiction. `vox.cpp` compiles; this function reports
  `MISMATCH` (28 bytes both, 7 differing bytes). No behavioral verification
  was run.
- Implementation commit: `8c4e6f7` (`Reconstruct TU16 duplicate VoxTree walk`).

### TU 16 character/group array predicate at 0x1fc20

- Reconstructed the array lookup, assert paths, and record scan gated by two
  byte flags. The first flag checks the dword at `+8`, the second the dword at
  `+0x18`; either matching selected field returns true. The function name is
  supported by its assert string.
- ABI check found no contradiction. `vox.cpp` compiles; this function reports
  a size-only `MISMATCH` (object 220 bytes, original 369). No behavioral
  verification was run.
- Implementation commit: `c586838` (`Reconstruct TU16 character group predicate`).

### TU 16 queued vox SFX work at 0x1fda0

- Reconstructed the spin-locked queue walk, 2 ms TSC budget, loaded-module
  lookup, entry filters, dispatch, cursor advancement, and queue rotation. The
  function returns zero on both exits. Its name and queue ownership remain
  unresolved. Added shared declarations to `unk/common-audio.h` and the loaded
  module lookup declaration to `unk/script.h`.
- ABI check found no contradiction. `vox.cpp` compiles; objdiff reports a
  size-only `MISMATCH` (object 658 bytes, original 501). No behavioral
  verification was run.
- Implementation commit: `5ee0be2` (`Reconstruct TU16 queued vox SFX work`).

### TU 16 SFX prefetch scan at 0x1ffa0

- Reconstructed the gated vox module lookup, character-type cursor scan,
  per-table signed tick throttle, bank membership check, hexadecimal file name
  formatting, path helper call, and conditional prefetch. The helper's output
  dword role and this function's name remain unresolved. Added the byte gate
  declaration in `unk/common-audio.h`.
- ABI check found no contradiction. `vox.cpp` compiles; objdiff reports a
  size-only `MISMATCH` (object 606 bytes, original 452). No behavioral
  verification was run.
- Implementation commit: `3c85dc1` (`Reconstruct TU16 vox SFX prefetch scan`).

### TU 16 vox cache queue insertion at 0x20170

- Reconstructed duplicate detection for the id/type qword pairs, the `0x80`
  capacity assertion, append, and pending-count increment. The assertion is
  live; after its handler returns, the original continues. The name is backed
  by the assert function string.
- ABI check found no contradiction. `vox.cpp` compiles; objdiff reports a
  size-only `MISMATCH` (object 181 bytes, original 164). No behavioral
  verification was run.
- Implementation commit: `aed5df8` (`Reconstruct TU16 vox cache queue insertion`).

### TU 16 vox cache queue removal at 0x20220

- Reconstructed the search for the first matching id/type pair, count
  decrement, left shift, and no-write exits for empty/missing entries. The
  function has no name evidence or discovered callers, so it remains
  address-named.
- ABI check found no contradiction. `vox.cpp` compiles; objdiff reports a
  size-only `MISMATCH` (object 344 bytes, original 94). No behavioral
  verification was run.
- Implementation commit: `9c9acab` (`Reconstruct TU16 vox cache queue removal`).

### TU 16 frame vox queue thunk at 0x20280

- Reconstructed the no-argument wrapper returning `sub_001fda0`'s result and
  declared it for the TU1 frame caller. The original is a five-byte tail thunk;
  no name evidence was found.
- ABI check found no contradiction. `vox.cpp` compiles; the source wrapper is
  13 bytes versus the 5-byte original (`MISMATCH`). No behavioral verification
  was run.
- Implementation commit: `043d7bc` (`Reconstruct TU16 frame vox queue thunk`).

### TU 16 vox lookup-state refresh at 0x202a0

- Reconstructed module validation, cache pointer clearing, local-list matching,
  retained-index pointer selection, and the fallback character/script table
  lookup. The state-block layout and function name remain unresolved.
- ABI check found no contradiction. `vox.cpp` compiles; objdiff reports a
  size-only `MISMATCH` (object 224 bytes, original 216). No behavioral
  verification was run.
- Implementation commit: `a46e781` (`Reconstruct TU16 vox lookup state refresh`).

### TU 16 VOX initialization at 0x20380

- Reconstructed the one-time initialization guard, observer string ids, memory
  sizing assertion, scoped allocator setup, process spawn/metadata path, two
  hash-table backing pools and their sentinel/free-list links, cache allocation,
  and registration of the VOX and script observers. Added shared declarations
  for the observed globals and cross-TU calls.
- Name evidence is the embedded assert function string `VoxInitialize`. ABI
  check found no contradiction. `vox.cpp` compiles; objdiff reports
  `MISMATCH` (1245-byte object vs. 1474-byte original). No behavioral
  verification was run. `sub_00209c0` remains an unreconstructed dependency.
- `tlou.py check` still reports the existing cutscene marker errors in another
  agent's work; this change adds no check errors.
- Implementation commit: `5bab653` (`Reconstruct TU16 VoxInitialize`).

### TU 16 VOX spawn helper at 0x20950

- Reconstructed spawn-info construction for type `0x79c1b7f2` with parent
  `g_1769bb0.field_120`, set the `+0x48` flag, and called `SpawnProcess`.
- No name evidence or callers were found. ABI check found no contradiction.
  `vox.cpp` compiles; objdiff reports `MISMATCH` (87-byte object vs.
  98-byte original). No behavioral verification was run.
- Implementation commit: `ac2f316` (`Reconstruct TU16 VOX spawn helper`).

### TU 16 VOX metadata table init at 0x209c0

- Reconstructed allocation of the 0x1028-byte, 16-aligned metadata table under
  context 0x1a. On success it installs the table pointers, builds the 0x18-byte
  node pool and sentinel/free list, clears the 0x400-byte bucket area, and sets
  the initialization byte. The function always clears 0x300 bytes at metadata
  offset +0x54 before popping the allocator. Field roles remain unresolved.
- ABI check found no contradiction. `vox.cpp` compiles; objdiff reports
  `MISMATCH` (292-byte object vs. 308-byte original). No behavioral
  verification was run.
- Implementation commit: `e67406c` (`Reconstruct TU16 VOX metadata table init`).

### TU 16 VOX shutdown routine at 0x20b00

- Reconstructed the dialog manager clear, remap/action observer shutdown calls,
  process kill and handle reset, and conditional clear of the VOX initialized
  bit. Added the shared declaration for the dialog manager helper.
- No name evidence or discovered callers were found. ABI check found no
  contradiction. `vox.cpp` compiles; objdiff reports `MISMATCH` (76-byte
  object vs. 89-byte original). No behavioral verification was run.
- Implementation commit: `305dfa7` (`Reconstruct TU16 VOX shutdown routine`).

### TU 16 VOX process handle cleanup at 0x20b60

- Reconstructed the process kill using `g_1567f90` and the subsequent zeroing
  of its record pointer and id. No name evidence or callers were found.
- ABI check found no contradiction. `vox.cpp` compiles; objdiff reports
  `MISMATCH` (45-byte object and original, 17 differing bytes). No behavioral
  verification was run.
- Implementation commit: `efcaff5` (`Reconstruct TU16 VOX process handle cleanup`).

### TU 16 task-graph VOX flags at 0x20ba0 and 0x20bb0

- Reconstructed the metadata-address tail wrapper and its task-graph scan.
  The scan tests seven observed masks, includes the tension-level comparison
  for the first output byte, writes seven VOX state bytes, and clears
  `g_001566e00`. Added task-graph and tension includes plus the output-byte
  declarations in `unk/common-audio.h`.
- ABI checks found no contradiction. `vox.cpp` compiles. ObjDiff reports
  `MISMATCH` for the wrapper (5-byte object vs. 12-byte original) and updater
  (499-byte object vs. 497-byte original). No behavioral verification was run.
- Implementation commit: `09779cc` (`Reconstruct TU16 task-graph VOX flags`).

### TU 16 combat memory clear dispatch at 0x20db0, 0x20dc0, and 0x2df70

- Reconstructed the wrapper, the spin-locked ClearOncePerCombatMemory scan and
  cache-bit clearing, and its script-symbol callback dispatch for type
  `0xe3825e8d`. The callback forwards the value with mask `0x40` to
  `sub_002b520`, which remains an unreconstructed dependency.
- Name evidence for 0x20dc0 is the embedded assertion function string. ABI
  checks found no argument contradiction. `vox.cpp` compiles; objdiff reports
  MATCH* for 0x20db0 (12 bytes), MISMATCH for 0x20dc0 (569-byte object vs.
  537-byte original), and MISMATCH for 0x2df70 (26-byte object vs. 29-byte
  original). No behavioral verification was run. `tlou.py check` reports
  pre-existing missing markers in another agent's cutscene file.
- Implementation commit: `25300d1` (`Reconstruct TU16 combat memory clear dispatch`).

### TU 16 VOX metadata updater at 0x2b520

- Reconstructed selection of the 0x18-byte entry matching the supplied selector,
  fallback lookup through the character VOX table, and masked updates to byte
  `+7` of each 8-byte value. The no-selector path scans every list item. Field
  roles remain unresolved; no name was added. The callback target is kept
  out-of-line to preserve the original function boundary.
- ABI check found no argument contradiction. `vox.cpp` compiles; objdiff reports
  `MISMATCH` (339-byte object vs. 392-byte original). `tlou.py check` still
  reports the two existing missing markers in another agent's cutscene file
  (`0x754f00`, `0x754f40`); it added no errors for this TU. No behavioral
  verification was run. No shared headers changed.
- Implementation commit: `400744c` (`Reconstruct TU16 VOX metadata updater`).

### TU 16 combat-memory fill wrapper at 0x20fe0

- Reconstructed the no-argument tail-call wrapper to `FillOncePerCombatMemory`,
  passing `g_001567a00`. The wrapper has no name evidence; the callee remains
  unimplemented.
- ABI check found no contradiction. `vox.cpp` compiles; objdiff reports `MATCH`
  for all 12 bytes after mapping the callee to `0x20ff0` (both relocations
  verified). No behavioral verification was run. No shared headers changed.
- Implementation commit: `283d5e9` (`Reconstruct TU16 combat memory fill wrapper`).

### TU 16 game-memory clear wrapper at 0x21210

- Reconstructed the no-argument tail-call wrapper to `ClearOncePerGameMemory`,
  passing `g_001567a00`. It has no name evidence; the callee remains
  unreconstructed.
- ABI check found no contradiction. `vox.cpp` compiles; objdiff reports `MATCH`
  for all 12 bytes with both relocations verified. No behavioral verification
  was run. No shared headers changed.
- Implementation commit: `b7a52be` (`Reconstruct TU16 game memory clear wrapper`).

### TU 16 game-memory fill wrapper at 0x21440

- Reconstructed the no-argument tail-call wrapper to `FillOncePerGameMemory`,
  passing `g_001567a00`. It has no name evidence; the callee remains
  unreconstructed.
- ABI check found no contradiction. `vox.cpp` compiles; objdiff reports `MATCH`
  for all 12 bytes with both relocations verified. No behavioral verification
  was run. No shared headers changed.
- Implementation commit: `e06b0b7` (`Reconstruct TU16 game memory fill wrapper`).

### TU 16 memory-clear dispatcher at 0x21670

- Reconstructed the three-step dispatcher that passes `g_001567a00` to the
  combat-memory and game-memory clear routines, then tail-calls
  `ClearShuffleMemory` with it. It has no name evidence; the game and shuffle
  clear callees remain unreconstructed.
- ABI check found no contradiction. `vox.cpp` compiles; objdiff reports `MATCH`
  for all 43 bytes with four relocations verified. No behavioral verification
  was run. No shared headers changed.
- Implementation commit: `ad4b84b` (`Reconstruct TU16 memory clear dispatcher`).

### TU 16 VOX state reset and callback at 0x216a0 / 0x23970

- Reconstructed `sub_00216a0` to traverse the VOX process tree with a callback,
  clear subtitle state and observed VOX globals/state, then tail-call
  `ClearOncePerCombatMemory`. Added `sub_0023970`, which sends message
  `0xc3564d6e` with four zero-valued boxed arguments to processes of type
  `0x06981cdd` and returns true. Names remain address-based.
- ABI checks found no contradictions. The TU compiles; objdiff reports
  `MISMATCH` for both functions (`0x216a0`: 215 bytes versus 209; `0x23970`:
  138 versus 156). No behavioral verification was run. No shared headers
  changed.
- Implementation commit: `b1816e8` (`Reconstruct TU16 VOX reset callback`).

### TU 16 VOX state reset wrapper at 0x21780

- Reconstructed the process-tree traversal with `sub_0023970`, the seven
  observed global resets, and the tail call to clear subtitle state. The
  address-based function compiles; objdiff reports `MISMATCH` (127-byte object
  and original, 55 differing bytes). ABI review found no contradiction. No
  behavioral verification was run.
- Implementation commit: `b8db920` (`Reconstruct TU16 VOX subtitle reset wrapper`).

### TU 16 VOX module type filter at 0x21800

- Reconstructed the lookup helper to return its `LookupVoxInfo(id)` result only
  when the preceding dword is `0xe3825e8d`; otherwise it returns null. Its
  address-based name remains.
- ABI review found no contradiction. The TU compiles; objdiff reports a
  size-only `MISMATCH` (36-byte object versus 27-byte original, with no
  differing overlapping bytes). No behavioral verification was run.
- Implementation commit: `9efccc9` (`Reconstruct TU16 VOX module type filter`).

### TU 16 VOX death-sound cache wrapper at 0x21820

- Reconstructed the one-argument wrapper as a tail call to
  `CacheCharacterDeathSounds(g_001567a00, id)`. The callee remains
  unreconstructed.
- ABI review found no contradiction. The TU compiles; objdiff reports a
  size-only `MISMATCH` (14-byte object versus 16-byte original, with no
  differing overlapping bytes). No behavioral verification was run.
- Implementation commit: `448e8a2` (`Reconstruct TU16 VOX death sound wrapper`).

### TU 16 locked VOX cache dispatch at 0x21a90

- Reconstructed the three-argument wrapper to acquire the VOX spin lock, call
  `sub_001ffa0(entryId, characterType, mode)`, and release the lock. It has no
  name evidence.
- ABI review found no argument contradiction; callers ignore the zero left in
  `rax`. The TU compiles; objdiff reports a size-only `MISMATCH` (140-byte
  object versus 132-byte original, with no differing overlapping bytes). No
  behavioral verification was run.
- Implementation commit: `22aea8f` (`Reconstruct TU16 locked VOX cache dispatch`).

### TU 16 VOX boot-file cache wrapper at 0x21b20

- Reconstructed the no-argument thunk to tail-call
  `CacheBootFiles(g_001567a00, 0)`. The callee remains unreconstructed.
- ABI review found no contradiction. The TU compiles; objdiff reports `MATCH*`
  for all 14 bytes, with one unresolved relocation target. No behavioral
  verification was run.
- Implementation commit: `a7f9e83` (`Reconstruct TU16 VOX boot cache wrapper`).

### TU 16 VOX metadata wrapper at 0x21ce0

- Reconstructed the one-argument thunk to tail-call
  `AdjustGameTime(g_001567a00, id)` after reconstructing its callee.
- ABI review found no contradiction. The TU compiles; objdiff reports a
  size-only `MISMATCH` (14-byte object versus 16-byte original, with no
  differing overlapping bytes). No behavioral verification was run.
- Implementation commit: `277fb36` (`Reconstruct TU16 VOX metadata wrapper`).
- Dependency name update was included in `d398af8`.

### TU 16 AdjustGameTime at 0x21cf0

- Reconstructed the locked metadata update: follows the slot and link pointers,
  initializes the observed 0x18-byte chain, clears the selected slot prefix,
  updates the local record array, applies the conditional accumulator update,
  asserts the three VOX IDs, and dispatches the metadata callback over base,
  IGC, and multiplayer IDs. The name is supported by the three assertion
  function strings.
- Added the shared declaration for TU19 helper `sub_0030110` to
  `unk/common-audio.h`; the record count and 0x68-byte stride are observed at
  `sub_0030110`. The TU compiles; objdiff reports a size-only `MISMATCH` (667
  bytes versus 657, zero differing overlapping bytes). ABI review found no
  argument contradiction. No behavioral verification was run. The same
  implementation batch updates `sub_0021ce0` to call the confirmed name.
- Implementation commit: `d398af8` (`Reconstruct TU16 AdjustGameTime metadata update`).

### TU 16 VOX time threshold updater at 0x21f90

- Reconstructed the float-to-tick conversion using the observed `300.0f`
  multiplier, audio time query, `-0x4b0` offset, zero-to-one case, and signed
  maximum update to `g_001566d68`.
- Added a shared declaration for the TU16 function called by the script native.
  ABI review found no contradiction. The TU compiles; objdiff reports a
  size-only `MISMATCH` (81-byte object versus 79-byte original, zero differing
  overlapping bytes). No behavioral verification was run.
- Implementation commit: `53d0db7` (`Reconstruct TU16 VOX time threshold updater`).

### TU 16 two-id VOX dispatch at 0x21fe0

- Reconstructed the two nonzero string-id checks, process-manager lookup,
  `NdGameObject` downcast, and virtual dispatch through slots `+0x370` and
  `+0x110`. The virtual method roles remain unresolved; the function keeps its
  address-based name.
- ABI review found no contradiction. The TU compiles; objdiff reports a
  size-only `MISMATCH` (87-byte object versus 92-byte original, zero differing
  overlapping bytes). No behavioral verification was run. The repository check
  still reports two unrelated missing markers in another agent's cutscene file.
- Implementation commit: `47651bc0ee4424e3cd54f59c452cca85d7e45767`
  (`Reconstruct TU16 VOX string dispatch`).

### TU 16 VOX synchronization wrapper at 0x22050

- Reconstructed the shared spin-lock retry loop, its 1 ms sleep after the
  `0x2711` threshold, the low-byte call to `sub_00220d0`, and the lock release.
  The sole known caller passes zero and discards the wrapper's return register.
- ABI review found no contradiction (the return register is set by the release
  exchange and is unused by the caller). The TU compiles; objdiff reports a
  size-only `MISMATCH` (115-byte object versus 118-byte original, zero differing
  overlapping bytes). No behavioral verification was run.
- Implementation commit: `f923d67e3ee3a6dcfb2e7b8d15fc2674223166d4`
  (`Reconstruct TU16 VOX synchronization wrapper`).

### TU 16 VOX metadata synchronization at 0x220d0

- Reconstructed the bucket-sentinel traversal, volatile list-pointer reads, the
  observed 0x20-byte link initialization, bucket-prefix clear, tagged id-array
  lookup and hash checks, then the metadata calls and process-tree walk. The
  low-byte argument is not read by the function.
- ABI review found no contradiction. The TU compiles; objdiff reports a
  size-only `MISMATCH` (554-byte object versus 570-byte original, zero
  differing overlapping bytes). No behavioral verification was run. The
  repository check still reports two unrelated missing markers in another
  agent's cutscene file.
- Implementation commit: `7a030f95aa4dcede8fe9ccb9c5391d0f512bb5b3`
  (`Reconstruct TU16 VOX metadata synchronization`).

### TU 16 VOX process callback at 0x22310

- Reconstructed the type-id guard at process `+0x30`, the low-32-bit callback
  value passed through the existing identity helper `sub_0be8910`, and the call
  to `sub_001f170` on process `+0x3a0`. The callback returns true on both paths.
- Reused the existing `sub_0be8910` declaration from `unk/level.h`. ABI review
  found no contradiction. The TU compiles; objdiff reports a size-only
  `MISMATCH` (51-byte object versus 52-byte original, zero differing
  overlapping bytes). No behavioral verification was run.
- Implementation commit: `a8eb3160dc431024a7a37450a7a96d8db32359da`
  (`Reconstruct TU16 VOX process callback`).

### TU 16 VOX IGC sync wrapper at 0x22350

- Reconstructed the state-block clear and tail call to `sub_0a7a750` on the
  process manager's `+0x120` root, using callback `sub_0022310`.
- Added the `sub_0022350` declaration to `unk/common-audio.h` for its script
  native caller. ABI review found no contradiction. The TU compiles; objdiff
  reports `MISMATCH` (47-byte object and original, 8 differing bytes in the
  relocation/load sequence). No behavioral verification was run.
- Implementation commit: `d2c9ef4d7842c3fb25dccb9c4e0cba4949cc99dc`
  (`Reconstruct TU16 VOX IGC sync wrapper`).

### TU 16 VOX sync wrapper at 0x22380

- Reconstructed the duplicate state-block clear and process-tree tail call using callback `sub_0022310`; no callers are recorded.
- ABI review found no contradiction. TU compiles; objdiff reports `MISMATCH` (both objects are 47 bytes, with 8 differing bytes in relocation/load sequence). No behavioral verification was run.
- Implementation commit: `bef242a` (`Reconstruct TU16 VOX sync wrapper at 0x22380`).

### TU 16 VOX selector pointer at 0x223b0

- Reconstructed the signed 0..2 clamp and pointer calculation `g_001567a00 + index*0x80 + 0x354`. Caller `0x186e0` stores the returned pointer for VOX setup; the field role remains unresolved.
- ABI review found no contradiction. TU compiles; objdiff reports `MISMATCH` (37-byte object versus 46-byte original, zero differing overlapping bytes). No behavioral verification was run.
- Global `tlou.py check` still reports the two pre-existing missing markers at `0x754f00` and `0x754f40` in another agent's cutscene file.
- Implementation commit: `d87c785d95a7f6f95f16d244f5166ac660ba7404` (`Reconstruct TU16 VOX selector pointer`).

### TU 16 VOX selector pair at 0x223e0

- Reconstructed signed clamps for indices 0..1 and 0..2, then the pointer calculation `g_001567a00 + (firstIndex*3 + secondIndex)*0x80 + 0x54`. The relocation at `0x1512a78` resolves to `g_001567a00`; caller `0x186e0` stores this pointer for VOX setup. Field role remains unresolved.
- ABI review found no contradiction. TU compiles; objdiff reports `MISMATCH` (49-byte object versus 77-byte original, zero differing overlapping bytes). No behavioral verification was run.
- Implementation commit: `1b21a7d` (`Reconstruct TU16 VOX selector pair`).

### TU 16 VOX metadata sync entry at 0x22430

- Reconstructed acquisition of `g_1567840`, clearing `g_001568008`, the process-tree walk from `g_1769bb0.field_120` with callback `sub_0022310`, and lock release. Script entry `0x81290` discards its return value.
- Added the shared declaration to `unk/common-audio.h`. ABI review found no contradiction. TU compiles; objdiff reports `MISMATCH` (143-byte object versus 137-byte original, zero differing overlapping bytes). No behavioral verification was run.
- Implementation commit: `1b28535` (`Reconstruct TU16 VOX metadata sync entry`).

### TU 16 VOX duplicate sync wrapper at 0x224c0

- Reconstructed the state-block clear and process-tree tail call using `sub_0022310`. Its body matches `sub_0022350` and `sub_0022380`; no callers are recorded.
- ABI review found no contradiction. TU compiles; objdiff reports `MISMATCH` (both objects are 47 bytes, with 8 differing bytes in relocation/load sequence). No behavioral verification was run.
- Implementation commit: `21837a8e63c9584b667228dc8c8fa73d133bcb2f` (`Reconstruct TU16 VOX process walk wrapper`).

### TU 16 VOX metadata thunk at 0x224f0

- Reconstructed the tail dispatch to `sub_0022500` with `g_001567a00`. Its known caller `0x70a5f0` ignores the result; the target remains unreconstructed.
- ABI review found no contradiction. TU compiles; objdiff reports `MATCH` for all 12 bytes after mapping `sub_0022500` to `0x22500` (both relocations verified). No behavioral verification was run.
- Added the shared declaration to `unk/common-audio.h`.
- Implementation commit: `8e168a73e03c10a2272c7d1ff38d4401a2e9dcf2` (`Reconstruct TU16 VOX metadata thunk`).
