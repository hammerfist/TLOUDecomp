# Code quality rules (Q1-Q14)

These rules apply to every function written in `src/`, by people and by AI agents alike. They come
on top of the hard rules in [AGENTS.md](../AGENTS.md) and never relax one.

Each rule has a level:

* **REFUSE**: code that breaks the rule is not accepted. Do not commit it; fix it first.
* **FLAG**: code is accepted, but each case is debt that is counted and cleaned up later.

The rules were adapted from another decompilation project. Here the toolchain is clang for the
PS4 (Orbis), not MSVC; wherever the two differ, the clang form is the one that applies.

**How they are checked today.** No automated lint exists yet, so every rule is checked by the
author and by the reviewer before a commit (see "Review" in [CONTRIBUTING.md](../CONTRIBUTING.md)).
A `tlou.py` lint that checks the REFUSE rules is planned; until it exists, nothing in this file
claims an automatic check.

## Q1 - No codegen steering (REFUSE)

No `#pragma clang optimize`, `__attribute__((optnone))`, `__attribute__((noinline))` or
`always_inline` on functions the game does not have that way, no compiler barriers
(`asm volatile("" ::: "memory")`, `__builtin_*` used only to block optimisation), and no
`volatile` on local variables.

* Not this: `volatile int n = count; asm volatile("" ::: "memory");`
* This: `int n = count;`

`volatile` is allowed where the original really has volatile semantics and you can show it: a
lock word or hardware register the code reads through on every access (for example the reader/
writer spin lock in `src/t1ps4/game/tasks/tension.cpp`), or a declaration copied from a library's
own header and cited with `file:line`. That second case is counted under Q14.

Fix: write the code the way the original author would have. If the bytes only match with
steering, leave the function at `MISMATCH` and note what a header or TU-level fix might change.

## Q2 - No assembly (REFUSE)

No inline assembly statements (`asm(...)`, `__asm__ volatile (...)`) and no hand-written `.s`
files.

* Not this: `asm("int3");`
* This: `__builtin_debugtrap();`

Not covered: an **asm label** on a declaration, which only binds a C++ name to a link symbol and
emits no instructions (`void sub_0xxxxxx(void*) asm("_ZN...");`,
`extern U8 g[] __asm__("g_179f820");`). Those stay allowed.

Fix: use the compiler builtin or plain C++.

## Q3 - No decompiler leftovers (REFUSE)

No `undefined1/2/4/8` types, `CONCAT`/`SUB`/`ZEXT` macros, `param_N`, `uVar`/`iVar`/`pVar`/`bVar`
names, decompiler stack names (`local_` with a hex offset such as `local_10` or `local_1c`; `in_`
with a register such as `in_EAX`, `in_RDI`), `extraout_`/`unaff_` names, or raw stack offsets.
Ordinary names that only look similar (`local_face`, `in_out_count`) are fine.

A decompiler listing passed through a renamer (`argument1`/`value1` names, chains of raw offset
casts such as `*(uint32_t **)(argument1 + 0x60)`, placeholder casts) is accepted for now but
counted as debt and listed for rework.

* Not this: `undefined8 uVar1 = *(undefined8 *)(param_1 + 0x10);`
* This: `Unk_Node* parent = node->m_parent;`

Fix: use the shared types and give every parameter and local a name. This also follows from hard
rule 5 (Ghidra output is evidence, never source).

## Q4 - Fields by name (REFUSE)

No member access through pointer arithmetic on a type the shared headers already lay out.

* Not this: `*(int*)((char*)self + 0x48)` or `field<I32>(self, 0x48)` when the header has the field
* This: `self->m_48` (or its evidence-backed name)

Where the header does not know the field yet, `field<T>(p, off)` and raw offsets are accepted but
flagged until the field is added.

Fix: use the field from `src/include/unk/`; if it is missing, add it following
[src/include/AGENTS.md](../src/include/AGENTS.md).

## Q5 - Shared types only (REFUSE)

No private redefinition of a type the shared headers define. Types and fields come from
`src/include/unk/`; new ones arrive through a header change. A file-local overlay for a type no
other TU touches is accepted but flagged, and must say so in a comment; it moves into the shared
header as soon as a second TU needs it.

* Not this: `struct MyActor { char pad[0x48]; int hp; };` in a `.cpp` file
* This: `#include "unk/<area>.h"`

## Q6 - One name, one address, one definition (REFUSE)

Every function or global name binds to exactly one address and is defined in exactly one file.

* Not this: two TUs each defining `g_15ff120`, or one name bound to two addresses.
* This: one definition, `extern` declarations in the area header.

Fix: use the existing name for that address (`tlou.py func <addr>`), or rename. `tlou.py check`
reports duplicates as `E-NAME-DUP`.

## Q7 - Matched in its real file (REFUSE)

A function counts as `matched` (verification `byte-matched`) only once it compiles byte-exact
inside its real TU file, built together with every other function already in that file
(`tlou.py build --only <file>`, never an isolated snippet).

* Not this: a function that matches on its own but breaks a neighbour's match.
* This: it matches in the file's full build, and the file's other matches still hold.

Fix: when a change breaks a neighbour, adjust the shared declarations, not the neighbour.

## Q8 - Real translation units (REFUSE)

Files follow the original source files, not address windows (see "Modularity" in AGENTS.md). One
compiler flag set per file; a different flag set needs recorded evidence in the file header.

Fix: use the TU that `tlou.py func <addr>` gives; if it is wrong, propose a TU-map change with the
evidence instead of moving the function.

## Q9 - Real names (FLAG)

Names come from an allowed evidence class with the evidence in `notes`: `nid-hash`, `sdk-known`,
`library-match`, `string-evidence` (hard rule 4), or `inferred` for a behaviour-based name.
Placeholders (`sub_`, `g_`, `vt_`, `Unk_`) are accepted but flagged as unnamed.

* Not this: a name with no evidence class
* This: `GameFramePreRenderUpdate` with class `string-evidence` and the string in `notes`

## Q10 - Clean comments (REFUSE)

No model, tool or pipeline names (Claude, GPT-5, Opus 5.5, Codex, ...), agent run names that
contain them, internal paths outside the repository, e-mail addresses, or checkpoint/run ids in
comments. Ordinary English is fine (a magnum opus, the context pack).

* Not this: `// Reconstructed by <model> in <tool>, run 1234`
* This: `// Clamps the radius to the cell's bounds.`

Who wrote a function is recorded in the commit (`AI-Model:` trailer) and in the claim history,
not in the source. Existing file headers that name an agent are debt to remove in a cleanup
change by their owners.

Fix: describe the code, not how it was produced.

## Q11 - Builds clean (REFUSE)

No new compiler warnings under the project build flags (`tlou.py build`) in the code you submit,
and the style of the neighbouring files. Neither changes the bytes.

* Not this: an implicit narrowing or sign-compare warning introduced by your change
* This: no new warnings

Fix: fix the warning with the right types. The repository has no `.clang-format` yet; match the
file you are editing.

## Q12 - Third-party code stays out (REFUSE)

SDK and third-party code (Havok, Scream, FIOS2, zlib, crypto, ICE, pffft, Gnm/Gnmx/GpuAddress,
OrbisAnim) is not reconstructed: declare the interface only (AGENTS.md). If a library with a
public source is ever needed in the build, it goes unmodified under `third_party/<name>-<version>/`
with a checksum and its licence, never pasted into a game file, and only with the user's approval
(hard rule 7).

* Not this: zlib's `inflate` pasted into a game TU
* This: a declaration in the area header, or `third_party/zlib-<version>/inflate.c`

## Q13 - Second-executable cross-check (FLAG)

Where another build of the same code is available (for example another patch of the game), the
same source should also match there. A bonus when it holds; flagged when it does not. No such
check exists in the project yet.

* Not this: a match that only holds through shaping for one build
* This: the plain form that matches both

## Q14 - Semantics-neutral shaping is counted (FLAG)

Redundant parentheses, a temporary, a cast or a meaning-preserving statement order that is needed
for the bytes stays allowed, but each case is declared and counted:

* mark it with a `// Q14:` comment at the spot, saying what was shaped and why;
* `volatile` copied from a library's own declaration and cited with `file:line` counts here too;
* compiler-generated functions (static initialisers, exit-time destructors, deleting destructors)
  written out by hand count here as well.

* Not this: `((a)) + ((b))` with no comment
* This: `a + b`, or the shaped form with `// Q14: order needed for the register allocation`

Fix: remove the shaping if the bytes still match without it.
