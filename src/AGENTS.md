# src/: reconstruction technique

Applies to every source file. The root `AGENTS.md` rules still apply; the subsystem `AGENTS.md` below this
directory adds what is specific to an area.

## Layout

| Directory | Original tree | Instructions |
|---|---|---|
| `shared/{corelib,ndlib,gamelib,ailib,common}/` | `shared/src/<lib>/...` | `shared/<lib>/AGENTS.md` |
| `t1ps4/game/` | `t1ps4/src/game/...` | `t1ps4/game/AGENTS.md` |
| `platform/ps4/` | SDK runtime (crt0) | `platform/AGENTS.md` |
| `unsorted/` | TUs with no known path | `unsorted/AGENTS.md` |
| `include/unk/`, `include/compat/` | not original headers | `include/AGENTS.md` |

`build` compiles every `src/**/*.cpp` with `-I src/include -isystem src/include/compat`; nothing else is
on the include path. A new directory is created only when it mirrors a real path from a TU's
`source_path` (`tlou.py sql "SELECT source_path FROM tus WHERE id=<TU>"`).

## Target and compiler

Game code (TUs 0-1584) was built by orbis-clang (LLVM 3.8 base), `x86_64-scei-ps4`, `-march=btver2`,
`-fno-exceptions -fno-rtti -fno-stack-protector`, frame pointers kept. Details: `docs/toolchain.md`.

* The default `build` uses the installed modern clang and decides `compiles`. For byte-matching, iterate
  with stock clang 3.8.1 if it is installed (`build --cc <path-to-3.8.1>/clang++.exe --only <file> -v`),
  then diff one function with `tlou.py objdiff build/cc-3.8/<path>.o --func <mangled>=<addr>`. Record with
  the default `build --only <file> --record`.
* Not worth chasing (compiler-only): `vmovups` vs `vmovaps` constant-pool loads, commuted `vmulps`
  operands, register allocation, `lea`+load vs GOTPCREL `mov` of externs (objdiff accepts it).
* Status path that `set` accepts: `set --status decompiled --verification asm-reviewed`, then
  `build --only <file> --record`, then `set --status reconstructed`.

## Codegen idioms (verified against the image)

* **Asserts** are live: handler fetched through `sub_0c86ae0`, called with expression, `__FILE__`, function,
  `""`, line; then `int 0x41`, and execution continues. Write `RECON_ASSERT`/`RECON_ASSERTF`
  (`unk/assert.h`), never `noreturn`. The `__FILE__` string identifies the TU; a different file string
  marks inlined header code. Details: `docs/subsystems/corelib-pilot.md`.
* **Global access form decides `extern` vs `static`**: `lea rax,[rip+g]` then `[rax]` only byte-matches when
  the global is declared `extern` (even if the TU owns it); `mov [rip+g]` means `static`/internal.
* **In-range pointer relocation** (`cmp hi; cmp lo; test NULL`) reproduces only with `char*` compares:
  `char* q = (char*)p; if (q < (char*)hi && q >= (char*)lo && q) p = q + delta;` Integer compares hoist
  the NULL test.
* **Array new**: overflow-checked size (`mul; cmovno`) followed by an element-constructor loop is a
  new-expression: declare the allocator as an `operator new[]` overload and write `new (ctx) T[n]`.
  `cmp rax,-2; cmovg` before a new thunk is clang's clamp for a signed count.
* **Error-code sets** compile to `lea; cmp span; bt mask`: decode the mask back to the constants.
* **Signedness** comes from the instruction (`test; jne` on a `> 0` assert means unsigned), not the text.
* **Compare constants give the source operator.** LLVM rewrites `x <= C` / `x >= C` into `x < C+1` / `x > C-1`
  but keeps `<` and `>`. In a select with a different value, `cmp C; cmovbe`/`cmovle` is written `x > C ? a : b`
  (0x70b290, 0x54eb30, 0xc81730, 0x8f0db0) and `cmp C+1; cmovb` is `x <= C ? b : a`. A contiguous switch range
  (`case 2: case 3: case 4:`) is the only form that gives `lea; cmp 3; jae` (0x3b5c30). Some clamps to C or
  C±1 (0x3ee1f0 `cmp 8; cmovl` to 7, 0x927f40, 0x1c480) responded to no source form tried.
* **Equality chains and small switches** come out in the reverse of the source order (3.8.1): write the
  tests in the reverse of the order the original compares them (0x7cb240, 0x843b50, 0xc7d170); a 3-way chain
  can come out rotated (0x825050). Only reorder tests that are mutually exclusive and side-effect free, and
  mark it `// Q14:`.
* **Process handles**: resolve through `Unk_ProcessFromHandle(const Unk_ProcessHandle&)` when the original
  loads the id only after the record test and materialises `xor eax,eax` at each exit (0x878380); the
  two-argument form loads both words first. Assign a whole handle (`h = Unk_ProcessHandle{rec, id}`) when the
  original reads both words before storing either.
* **State factories** that store the descriptor after the vptr are `X* s = new X; s->m_pDesc = d;` (0x109610),
  not a base-constructor argument.
* **Vtable address point**: `lea r,[vt-0x10]; add r,0x10` means the vtable symbol is declared at its start
  and used as `vt_XXXX + 2` (0x87f690).
* **GOT slots**: `add reg,[rip+0x1512xxx]` reads a relro word that holds the address of an extern: it is
  clang's unrelaxed GOTPCREL load of that extern. Write the target global, not a `g_1512xxx` "pointer"
  (0x524880: slot 0x1512af0 holds &g_15f5110).
* **Jump tables**: `cmp N; ja; movsxd; lea table` is a `switch` on a signed int; the relro string tables
  it indexes are compiler switch tables, not source globals (0x106320).
* **Search loops** whose not-found `ret` sits right after the loop are a result variable plus `break`, not
  a `return` inside the loop (0x89e3c0, 0xc7a680).
* **Value-initialised locals**: a zero-fill of a local or base before its constructor call is `T x{}` /
  `: Base()` of a class with an implicit constructor (0xbb6870, 0x10a360).
* **Checked downcasts** with their own early `xor eax,eax; ret` are a result local:
  `T* pResult = NULL; if (p != NULL && IsA(p...)) pResult = (T*)p; return pResult;`. Neither the ternary
  form nor a file-local cast helper reproduces it (0x139a00, 0x2da010).
* **4-byte locals in 8-aligned slots** (rbp-8 where a scalar would sit at rbp-4, or an address taken for a
  call) are class objects (a StringId-like class with a constructor or non-trivial copy) or sret
  temporaries, not scalars; `alignas` is not the fix (Q1).
* **Temporaries and stack slots (3.8.1)**: a class-type temporary used in place (`T{v}.Method()`, a by-value
  return read through a member such as `GetLocatorWs().m_pos`) gets its own 8-aligned slot that is never
  shared; named locals, discarded results and temporaries inside an inlined helper or lambda get lifetime
  markers and can share a slot. When the original shares one slot between two such calls, read them through a
  small inline helper; when it keeps a 4-byte value in its own 8-aligned slot, it was a temporary (0xb2f730,
  0xb52080, 0x46ce20, 0x2d8dd0).
* **Horizontal sum add order**: `UnkV_HSum3P`/`UnkV_Dot3P` (`unk/simd-vec.h`) give the commuted `vaddps`
  after `vpermilpd`; it is not noise. Use them per call site where the original has that order (0x2de230).
* **Vtables** have no RTTI (both header words zero). A slot may point into an unrelated TU (an inline
  virtual emitted once): do not attribute it to that TU. Deleting (`D0`) destructors get their own
  `@func ... sym=` marker next to the destructor.
* **Struct clears** are single 16/32-byte `vmovups` stores and reveal object sizes.

## Common mistakes

* Declaring a callee with an `extern` line inside the `.cpp` instead of in `include/unk/`.
* Writing `uintptr_t` arithmetic where the original compares pointers (changes branch order).
* "Simplifying" a redundant reload after an assert or a call: the reload is real.
* Rewriting a file with a Python script on Windows: the repository is LF (`.gitattributes`); open files with
  `newline=''` or the whole file becomes CRLF.
