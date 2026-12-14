# ndlib/script and ndlib/text (TUs 1370-1374, 1379-1383)

Owner: recon-script. TU 1381 (StringToStringId and the other string-id helpers) belongs to
recon-util and is not covered here. Shared declarations: `src/include/unk/script.h`,
`src/include/unk/text.h`, `src/include/unk/nd-tu-statics.h`. Field tags in the headers:
[V] verified access, [I] inferred role, [N] name from image text.

## Files and status

| TU | File | Functions | Status | MATCH / MATCH* |
|---|---|---|---|---|
| 1370 | `src/unsorted/tu_1370.cpp` (no path; Scaleform stubs) | 16 | 16 reconstructed | 13 / 1 |
| 1371 | `src/shared/ndlib/script/script-material-param.cpp` | 7 | 7 reconstructed | 0 / 1 |
| 1372 | `src/shared/ndlib/script/script-manager.cpp` | 114 | 112 reconstructed, 2 named | 20 / 4 |
| 1373 | `src/shared/ndlib/script/script-manager-eval.cpp` | 26 | 26 reconstructed | 5 / 0 |
| 1374 | `src/shared/ndlib/script/script-module.cpp` | 34 | 34 reconstructed | 6 / 7 |
| 1379 | `src/unsorted/tu_1379.cpp` (no path; text databases) | 25 | 25 reconstructed | 1 / 1 |
| 1380 | `src/shared/ndlib/text/parser.cpp` | 52 | 52 reconstructed | 7 / 0 |
| 1382 | `src/shared/ndlib/text/languagemanager.cpp` | 17 | 16 reconstructed, 1 named | 0 / 1 |
| 1383 | `src/shared/ndlib/text/stringid-selection.cpp` | 10 | 10 reconstructed | 1 / 0 |

Left `named`, with analysis in the DB notes:
* `ExecuteScriptCode` 0xbbc050 (5.4 KB), the frame-based interpreter.
* `InitializeModuleIndex` 0xbc0870 (2.4 KB).
* 0xbe8b40 (3.8 KB), which builds the language table.

### Per-object header statics

Every ndlib object begins with two byte-identical functions (492 copies in the image, 191
and 285 bytes): a bounded `vsnprintf` and an "An assertion fired in: %s @ line: %d"
printer. They have internal linkage and no callers in their own object. The second calls
the one external copy at 0x704d30 (`SafeSnprintf`). `unk/nd-tu-statics.h` provides
`ND_TU_STATIC_HELPERS(name1, name2)`, which emits both functions with
`__attribute__((used))`. The markers need `sym=_ZL11sub_XXXXXXXPcmPKcz` and
`sym=_ZL11sub_YYYYYYYPKcibS0_z`. `tlou.py check` does not report them as dangling: a
`sym=` marker names its symbol, so it may sit above a macro instead of a function body.

## Script system design

### Data: DC modules

Scripts are compiled offline into DC files. Each file starts with the magic 0x44433030
(`Unk_DcHeader`) and holds an entry table of 16-byte records `{nameId, typeId, value}`,
sorted by name id. Pointer fixups are stored as one bit per qword and read with the
inline `ReadBit` from `ndlib/util/bit-reader.h`.

`ScriptModule` (0x68 bytes, vtable 0x14f2480) wraps one loaded file:
* The name is from the assert string `ScriptModule::Loader::Start`.
* The flags include `m_allowRelocation`; modules can move inside the relocatable DC heap
  through `Relocate`, vtable slot 2.
* Entry 0x87b03989 is the module's init lambda, which runs through `EvalEx` after binding.
* Entry 0x5f52eea6 turns off symbol registration.
* Entry 0x40a82f97, or a type outside a 22-id whitelist, forbids relocation.

Modules load on a `ScriptModule::Loader` thread named "DCLoader". The allocator context
of the request picks where the module goes: 0x2a temporary `AllocatorHeap`, 0x12 DC
heap, 0x23 `HeapArena`.

### The manager

`g_scriptManagerData` lives at 0x1a7f080; the name comes from assert text. It is
`Unk_ScriptManagerData` in script.h and is protected by one spin lock at +0. It holds:
* the module-request lists;
* the module-info ring and table;
* the loaded-module ring and table;
* the module collections;
* the global symbol table (+0x40);
* the native map (+0x188);
* the loader (+0x190).

The constructor is sub_0bc5180 and the static initialiser is 0xbc54a0.

`ScriptManagerUpdateJob` (TU 1372) handles the loader's results and starts the next
request. Requests come from `AddModuleRequest` and from module arrays (`*module-array*`
in the "startup" module, `ProcessModuleArray`).

### Native functions (registration mechanism)

* **Signature:** `Unk_ScriptValue fn(int argc, Unk_ScriptValue *argv, const void *self)`.
  `self` is the native's own address. EvalEx passes it (`call rdx` with rdx = fn), and
  `ScriptArgIterator` keeps it so that `LookupNativeKey` can name the native in error
  messages.
* **Record:** a bss object `{fn +0, sid +8, next +0x10}` built by
  `sub_0bc3b70(&rec, &fn, StringToStringId(name, true))` inside static initialisers.
  There are 1,955 of them in 51 initialisers. `tu_1370.cpp` shows the macro form
  (`RECON_REGISTER_NATIVE`). The records form a LIFO list (head 0x1a7f6d8, count
  0x1a7f6e0) and are never destroyed.
* **Native map:** at init the list is copied into an array of `{sid, fn}` entries,
  sorted with `qsort` by unsigned sid (`Unk_ScriptNativeMap`).
* **Lookup:** `sub_0bc46b0(sid)` binary-searches the native map first; the symbol's value
  is then the native's address. Otherwise it consults the global symbol table, a corelib
  `hashtable.h` table keyed by FNV-1a.
* **Wrappers:** `LookupPointer`, `LookupPointerInModule` and `LookupPointerInCollection`
  are the asserting wrappers (names from their asserts). Each has a variant that returns
  a default value instead.
* **null-function:** `$script::null-function` (0xbc3b40) is registered by TU 1373 itself.
  It is the fallback value when a symbol load fails, and EvalEx turns calls to it into 0.

The individual `$script::` natives in game TUs were not reconstructed.

### Values and the two interpreters

* **Values:** `Unk_ScriptValue` is an 8-byte register or argument slot.
  * Integer operations use the whole qword.
  * Float operations read and write only the low dword.
  * String ids are the low dword.
* **Booleans:** comparison and logic opcodes produce 0 / -1. The exceptions are integer
  equality (0 / 1) and float equality (0.0f / 1.0f).
* **Instructions:** each is 4 bytes, `DC::ScriptInstruction {op, dst, a, b}` (the type name
  is from an assert). There are 0x52 opcodes; 0x2b and 0x2c are invalid. Jumps go to
  instruction `b << 8 | dst`.
* **`EvalEx` (0xbc3f10):** a recursive, stack-local interpreter.
  * It has 40 registers, and arguments go to registers 24 and up.
  * It accepts up to 40 arguments, so more than 16 overrun the register file (kept as in
    the image).
  * Opcode 0x1b calls a lambda; opcode 0x1c calls a native.
  * The bounds assert divides the instruction index by `sizeof(pInstr)` (8). That is an
    original bug, kept.
* **`ExecuteScriptCode` (TU 1372):** the resumable form of the same instruction set. Its
  0x160-byte stack frames come from a pool (`Unk_ScriptStackFrame`, `Unk_ScriptFramePool`).
  Opcode names appear in the trace strings `DC::kScriptCode*`.
* **DC maps:** sorted `{count, keys[], values[]}` maps (`Unk_DcMap`) are searched by
  sub_0bc4820 / sub_0bc48a0, which together have about 200 callers in game code.

### Material parameters (TU 1371)

The natives `set-table-shader-material-values-param` and `...-param-by-index` write into
0x48-byte parameter records of a table looked up by symbol. The writes are queued as
patches in a queue of 0x100 entries, guarded by the spin lock g_181e670.

## Text utilities

* **Text databases (TU 1379):** `Unk_TextDb`, with four instances: networking,
  subtitles-temp, subtitles, common. Each loads `<dir>/build/<lang>/text1/<n>.<ext>`,
  re-encodes the strings with the TU 1402 bit coder and binary-searches `{sid, bitPos}`.
  It also keeps a 32-slot cache of decoded strings and does tag substitution.
* **parser.cpp (TU 1380):** a small configuration parser.
  * Input has the form `key = value`, with `[section]` headers, `{lists}`,
    `(key: value, ...)` tuples and `#` comments.
  * It reads characters from an abstract stream with one character of pushback.
  * It builds a tree of `Unk_ParserNode` and has typed accessors (integer, hex, float,
    enum).
* **Language manager (TU 1382):** global object at g_1a89630.
  * 21 language entries and 4 category lists.
  * Picks the system language, with a PlayGo-aware choice of voice language
    (`FindPlayGoAvailableLanguage`).
  * Locale-aware number formatting.
* **StringIdSelection (TU 1383):** a spin-locked set of unique string ids in
  caller-supplied storage. The class name is from its message.

## Shared-header changes other agents should know

* `unk/script.h`:
  * `Unk_ScriptLambda::m_code` is now `const Unk_ScriptInstruction *` (4-byte struct). It
    used to be `const uint8_t *`; the one user, script-manager.cpp, was updated.
  * TU 1373 lookup and EvalEx prototypes are now declared in the header. The two locally
    declared prototypes that conflicted with them were removed (in script-module.cpp and
    script-manager.cpp).
* `unk/nd-tu-statics.h`: new, and already used by about 30 ndlib files. It declares
  `bool SafeSnprintf(char*, size_t, const char*, ...)`. recon-util's duplicate
  `header-statics.h` was merged into it during integration; it is now the only header.

## Open questions

* What these string ids stand for: 0xaaefa679 (the "module" that maps to the native
  map), 0x7576132e, 0x1aa8a79b, and the 22 relocation-whitelist type ids.
* The meaning of the `StringToStringId` bool argument.
* Why sub_0bc3ba0 (an alternative native-map and symbol-table init) and sub_0bc4fa0 (a
  reduced relocate) have no callers.
* Store order in the manager constructor is not reproduced exactly.
* `HeapArena::Allocate` is called with 5 or 6 arguments, but the shared declaration
  takes 2.
* The roles of the TU 1379 formatters, the language categories, and the availability bits
  in the language table.
