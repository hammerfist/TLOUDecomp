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

The TU's reconstructed functions and build counts are tracked in
[`docs/progress/codex-third.md`](../progress/codex-third.md). `MATCH`/`MISMATCH` report object
comparison only; this callback has not had behavioral verification.
