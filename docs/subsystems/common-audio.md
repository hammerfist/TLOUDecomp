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

The TU's reconstructed functions and build counts are tracked in
[`docs/progress/codex-third.md`](../progress/codex-third.md). `MATCH`/`MISMATCH` report object
comparison only; this callback has not had behavioral verification.
