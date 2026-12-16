# Emulation-based differential testing (`tlou.py emu`)

`tlou.py emu` runs a reconstructed function twice under the unicorn CPU emulator - once as
the **original** machine code from your own `CUSA00552/eboot.elf`, once as the
**recompiled** code built from `src/` - on the same generated inputs, and compares what
the two runs do.  It is the tool behind the `emulation-tested` verification level
(`docs/verification.md`).  Module: `tools/tlou_re/emu.py`.

Nothing from the image is written anywhere: original pages are mapped into the emulator
straight from the local file.  Objects and reports go to `build/emu/` (git-ignored).

## Running it

    python tools/tlou.py emu ADDR...              # test these functions
    python tools/tlou.py emu                      # pilot set: reconstructed + compiles in corelib
                                                  #   (TUs 1472-1530) and ndlib/util
    python tools/tlou.py emu --tu 1386            # one TU (or --tu LO:HI)
    python tools/tlou.py emu --file ndlib/util/   # functions whose source path contains this
    python tools/tlou.py emu --seeds 128 -v       # more input sets, one line per function
    python tools/tlou.py emu --record             # record eligible full-return results
    python tools/tlou.py emu --selftest           # harness self-test (needs the image)

Each run writes `build/emu/emu-report.txt` (one line per function: verdict, original
coverage, failure category, first divergence or the reason it is unsupported) and
`build/emu/emu-report.json`, and prints a summary by area, failure category and
unsupported reason.  Exit status 1 if any function failed.

`emu` compiles the function's source file itself (same clang and flags as `tlou.py
build`, output in `build/emu/obj/`), so it always tests the current source and never
races with a concurrent `build`.

## Read-only batch survey

Run `link-audit` on the current checkout first. Use the directory printed
by the audit, including its `obj/` tree and `compile-errors.csv`. A full
standalone link can still have unresolved imports. The survey requires
successful compilation and a local copy of the expected reference image.

```powershell
python tools/tlou.py emu-scan build/link-audit/DIRECTORY --jobs 4 --seeds 8
python tools/tlou.py emu-scan build/link-audit/DIRECTORY 0x9d45f0 0x111e60 --seeds 64
```

The default selection is reconstructed functions and thunks whose current
verification is `compiles`. Use `--file` for a source path substring or
`--limit` to cap a trial run. A local `--image` path overrides the standard
location. Each process reads the database in read-only mode and writes
a distinct CSV under an automatically created `survey-*` directory. The
combined `survey.csv` is written only after checking for duplicate and
missing addresses. It includes a SHA-256 digest of the input object.

For all marked ordinary functions and thunks, include previously tested and
byte-matched entries. Use a separate input range to check for differences
that did not surface during the first run.

~~~powershell
python tools/tlou.py emu-scan build/link-audit/DIRECTORY --all-reconstructed --seeds 8
python tools/tlou.py emu-scan build/link-audit/DIRECTORY --all-reconstructed --seeds 64 --seed-offset 200
~~~

The second command uses seeds 200 through 263. The first_difference column
identifies the absolute seed for replay. A blank entry means the harness
reported no difference, which can include unsupported tests. The seeds
column gives the requested count. Compare attempted, conclusive and returned
for the actual input counts. The stopped_after column replaces the earlier
instruction_budget_hits label and reports trials attempted before a wall
clock cutoff. A cutoff cannot pass. Coverage uses counted instruction
locations in reference blocks visited during conclusive trials.
The normal_coverage column restricts that calculation to trials where
both sides returned normally. Ignore coverage fields on unsupported rows.
The fully_returned flag requires every requested trial to return normally
on both sides with no observed difference and complete measured coverage.
Even full block coverage leaves untested data values, combinations of
branches and effects of simulated calls.

A scan uses the objects you select. Rebuild whenever the checkout or
compiler flags change. The tool cannot infer freshness from the object
hash alone. The scan has no recording option. A short run can miss
behavior differences and a discrepancy can arise from the harness,
synthetic inputs, optimization or a genuine reconstruction error. Review
individual cases with `emu` before assigning verification.

## Verdicts

| verdict | meaning |
|---|---|
| `pass` | no divergence on any seed; all counted reference instruction locations in blocks visited on conclusive trials; at least one seed returned normally; at least 3/4 of the seeds finished within the instruction limit |
| `agree-partial` | no divergence, but the coverage or "returned" condition is not met - the uncovered instruction addresses are listed in the report |
| `fail` | some seed produced a different observable result; the first difference is reported |
| `unsupported` | the harness cannot test the function (reason given), or too many seeds ran into the instruction limit |
| `error` | harness bug (exception) - report it |

Recording requires at least 64 inputs, a pass and the stricter fully_returned condition above.
For a declared Boolean return, an AL byte outside 0 or 1 on either
side also prevents recording. The general comparator still checks truth
values. See invalid_bool_reference and invalid_bool_object for the raw
counts and eligible_for_record for the combined evidence gate. Invalid
bytes may come from generated memory or simulated callbacks. Review the
input contract before concluding that the function is wrong. A survey
never updates the database, and claim and status checks still apply to
the separate recording command.

Use --verify-memory to cross-check changed bytes against the write hooks.
Recording enables this check automatically. A scan without this option
leaves eligible_for_record at zero. The check compares final scratch,
guard, mapped image, object, generated pages and caller stack bytes to
the initial values for the same input. It cannot detect stores that were
subsequently undone, and it excludes private stack frames, import and
unresolved arenas. Missing observations hold the result and force fresh
emulator instances for the next trial. memory_trials counts paired checks.
missed_reference and missed_object count unobserved changed bytes summed
across trials. Use --split-scratch with --verify-memory to investigate
scratch write-hook losses on Unicorn 2.1.4. This opt-in mapping preserves
guest addresses and costs additional setup time. Missing write notifications
may still occur in other regions.

Matching faults can contribute to the general block coverage metric.
They cannot qualify a function for recording. Prior records are unchanged.

## How a test works

### Memory (identical on both sides)

| region | content |
|---|---|
| `0x40_0000_0000 + v` | the original image (LOAD segments; RELATIVE relocations applied for this load address; import GOT slots point at the import's PLT stub, imported data at per-symbol slots); pages are mapped on first touch |
| image + 1 GiB | the recompiled object: only the sections reachable from the function under test, relocated in memory |
| `0x50_0000_0000` | 16 scratch buffers of 16 KiB (argument pointees, stub return pointers) |
| `0x48_0000_0000` | slots for imported data symbols |
| `0x7ff0_0000_0000` | 1 MiB stack; entry `rsp` points at the return address `SENTINEL`, followed by 16 generated stack-argument qwords |
| other canonical addresses >= 64 KiB | a generated page is mapped when a generated pointer is first dereferenced (at most 64 per run); the first 64 KiB stay unmapped so null dereferences fault |

The original is loaded at a high base (not 0) so that null pointers fault and 32-bit
truncation of addresses shows up.

### Linking the recompiled object

The object's relocations are applied by the harness.  A symbol resolves, in order, through
`sym=` markers anywhere in `src/`, the objdiff resolver (database names, import names,
`sub_/g_/vt_XXXXXXX` placeholders), reviewed function bindings and allocation
overloads, the demangled name's placeholder component
(`Class::sub_0c64d30(...)` -> `0xc64d30`), database names, and qualified `@func` marker
names.  Everything that resolves points at the *original* address, so calls to other
functions and accesses to globals go to the same places as in the original.  The function
under test itself, unbound local statics, string literals, constant pools and any helper the
compiler emitted out of line without a mapping stay in the object.  GOTPCREL references to
imports use the original GOT slot.  A function that references a symbol which does not
resolve is `unsupported` (it would otherwise read placeholder memory).

Address-labelled local BSS accesses are mapped only for an unambiguous
object extent and a decoded RIP-relative instruction. The effective
displacement accounts for trailing immediates. A complete destructor
can inherit a binding from a unique adjacent primary-table pair when both
base and deleting destructor markers support it. For local primary vtables
the harness compares the entire relocated table against a unique reference
table and checks the bytes again at comparison time. This affects pointer
comparison only. The recompiled side executes with its own table contents.

### Vector instruction checks

Some Unicorn builds use the previous destination as the first source of
a three-operand vector operation. For the supported non-destructive VEX.128
forms, the harness stages the first source when the destination is free.
When the second input occupies the destination it evaluates the equivalent
register-only SSE operation in an isolated Unicorn instance, carrying over
MXCSR. Unsupported overlapping operations in this conversion are rejected.
An invalid-instruction hook also handles the 128-bit lane operations
`vpermilps`, `vpermilpd`, `vbroadcastss` and `vblendvps` with integer bit
selection. Other missing operations still yield an unsupported verdict.
The 256-bit gate remains in effect. These corrections can change prior
results. Recheck vector-heavy code before relying on an earlier run.

Run `python tools/tests/test_lanes.py` and `python tools/tests/test_emu_symbols.py`
for synthetic regression tests independent of the original executable.

### Inputs

The prototype comes from the definition in the source (`// @func` header), else from the
database signature, else (no prototype at all) only from `abi` evidence.

* integer/pointer argument registers: a pointer parameter (or any register the original
  dereferences on entry, per `abi`) points into its own scratch buffer (`T*` is null in
  ~12% of seeds, `T&` never); integers get edge values (0, 1, -1, 0x7fffffff,
  0x80000000, ...) or random values, extended to 32 bits as the ABI requires and with
  **random upper halves** for parameters narrower than 64 bits;
* `this` for qualified non-static prototypes;
* registers beyond the prototype still get deterministic values; xmm registers get floats
  (0, +-1, 0.5, 100, random ...) or doubles per the prototype;
* scratch contents rotate through four modes by seed: all zero, pointer-rich (40% of
  qwords point into scratch), random bytes, small integers (every dword one value 1..8,
  or dwords drawn from 0..9/16/-1 - this is what reaches type-tag `switch`es);
* in half of the seeds the `.data`/`.bss` globals the original refers to (database
  xrefs) are overwritten with 256 bytes of scratch pattern;
* `al` (the vector-register count of a variadic call) is 0 or 8 on alternate seeds;
* callee-saved registers and other registers get fixed patterns.

Default 64 seeds (`--seeds`).

### Calls

Whenever execution reaches an address outside the function under test (outside the
original byte range on the original side; outside the object on the recompiled side), the
harness treats it as a call and answers it itself:

* the callee is canonicalised (original address, thunks followed to their target, import
  slots mapped to the import's PLT stub, scratch / generated addresses as such);
* it records the callee and the argument registers the callee takes, masked to the
  parameter widths (its database signature, else `abi` evidence for it; unknown imports:
  none; indirect calls into generated memory: `rdi`);
* it returns a value that depends only on the seed and the call's index in the sequence
  (0, 1, a scratch pointer, a small integer, -1; xmm0 a float), sets `rdx`, the other
  caller-saved registers and `xmm1-15` to fixed patterns, pops the return address and
  continues there;
* a tail call returns straight to the sentinel;
* if the return address is the end of the function (the call was the last instruction:
  the callee is `noreturn`) or points at `ud2`/`int3`, the run ends with `noreturn`.

`memcpy memmove memset strlen strcmp strncmp memcmp strcpy strncpy` imports are *executed*
(not recorded), so a copy the compiler inlines on one side and calls on the other compares
equal.  Callees never write through their pointer arguments.

### Termination

`ret` to the sentinel, a fault (read/write/fetch of unmapped memory, with the address), a
CPU exception (`int 0` division, ...), an invalid instruction, a return to an address
outside the function, `noreturn`, or a limit (200 000 instructions or 1 000 calls per
run; 60 s per function, after which the remaining seeds are skipped).  `int 0x41` (the
assert trap that follows a failed `ASSERT`) is recorded as an event and execution
continues, as on the console.  A seed in which either side hits a limit is inconclusive and is
not compared.  An instruction unicorn cannot execute (valid per capstone, e.g.
`vpermilpd`) makes the function `unsupported`.

### What is compared (per seed, in this order)

1. how the run ended (fault kind and canonical fault address; any access to the first
   64 KiB is reported as a `null-page` fault without the address, so that touching a
   different field of a null object first is not a difference);
2. the sequence of calls and `int 0x41` traps, with canonicalised arguments;
3. only for runs that returned (or ended in a `noreturn` call): the return value - `rax`
   masked to the declared width (`al` for `char`, `eax` for `int` ...), `al != 0` for
   `bool` (generated memory can hold a "bool" byte of 4; the original passes it through,
   clang normalises it - both mean `true`), the low 32/64 bits of `xmm0` for
   `float`/`double`, nothing for `void`, full `rax` for unclassified return types;
4. `rbx rbp r12-r15` and `rsp` after return;
5. the final value of every byte written outside the function's own stack frame (argument
   buffers, globals, generated pages, stack arguments), compared as state, not as a write
   sequence.  Where bytes differ, aligned qwords that canonicalise equal (below) are
   accepted.

After a fault or CPU exception only items 1 and 2 are compared: the memory a crash leaves
behind is not observable by the program.

Canonical values: a pointer into the function's own stack frame compares as `stack`; a
pointer to a NUL-terminated printable string in the image's read-only data or in the
object's string sections compares by the string's content (assert messages, file names);
a pointer to other object-local data compares as `objdata+offset` and therefore differs
from any original address.

Floating-point values are compared as bit patterns.

### Coverage

The original side records every translation block executed inside the function.  The
denominator is every decoded instruction of the original function except `nop`/`int3`
padding and in-function jump tables.  100% instruction coverage is the same as every
basic block executed.  A block in which a fault happens counts as executed.

## Self-test

`tlou.py emu --selftest`:

1. *identity*: original functions re-packed by `mkobj` (original bytes, relocations
   re-created) are linked by the harness's own loader and must not diverge from the
   original - this tests the loader, relocation handling, canonicalisation and stubs
   independently of clang;
2. *mutation*: in each identity case that reached full coverage, the first conditional
   branch is inverted; the harness must report `fail`;
3. *byte-matched*: functions with status `matched` are compiled from source and must
   not diverge.

## Failure categories

The report assigns each failure one category from its first divergence: `assert path
differs` (an assert fires on one side only, or with a different message/line),
`inlining: original calls, recompiled inlines a function of the same TU` (and the
reverse), `call arguments differ`, `different callee`, `call sequence differs`,
`return value differs`, `memory writes differs`, `different fault/termination`,
`noreturn handling differs`, `callee-saved registers`, `writes object-local data`.
A failure is a finding to be read, not automatically a bug: see the input-domain
limitation below.

## Limitations

* Inputs are not restricted to the function's valid domain.  Random values reach paths
  that are undefined behaviour in C++ (shift counts >= 32, out-of-range enums, invalid
  `bool` bytes, signed overflow); clang may compile those differently from the original
  compiler without either being wrong for valid inputs.  Check a failing seed's inputs
  before calling it a reconstruction bug.
* Inlining decisions are compared: if clang inlines a function of the same TU that the
  original called (or the reverse), the call sequences differ.  `__attribute__((noinline))`
  or a different source structure fixes the comparison when the original really called it.

* Equivalence on tested inputs only.  Random inputs rarely satisfy a data structure's
  invariants, so functions that walk real structures often reach `agree-partial` only.
* Calls are stubs: callees never write memory, so code after a call sees memory as the
  call left it.  Argument comparison depends on the callee's signature being right; for
  unknown imports and indirect calls little or nothing is compared.
* A difference in how work is split between functions (the original calls a helper that
  the recompiled source inlines, or the reverse) is reported as a call-sequence failure
  even when the overall behaviour is the same.  `memcpy`-style builtins are the exception.
* Reads are not compared, only their consequences.  Reading uninitialised stack gives the
  same (zero) values on both sides.
* Not supported: `fs:`-relative (TLS) accesses, `syscall`/`rdtsc`/`cpuid`, 256-bit AVX
  (unicorn 2.1 does not emulate VEX.256 and supports a subset of VEX.128), TLS relocations, unresolved
  symbols, `long double`, vector parameters/returns.
* Return values of class type are compared as a full `rax`; structs returned in
  `rax:rdx` or through memory are not modelled beyond the memory comparison.
* Floating-point exceptions/MXCSR state and x87 state are not compared.
* Unicorn is an emulator, not the console: instruction semantics are QEMU's.  Both sides
  run on the same emulator, so this matters only where the two binaries use different
  instructions for the same operation.

## Pilot results (first run)

Pilot set: every `reconstructed` + `compiles` function in corelib (TUs 1472-1530 and
other TUs whose source path is under `corelib/`) and `ndlib/util`, 64 seeds each:
762 functions - 379 `pass`, 89 `agree-partial`, 57 `fail`, 237 `unsupported`.
The 379 passes were re-run with `--record` and raised to `emulation-tested`; their
status stays `reconstructed`.  Control: all 174 byte-matched (`matched`) functions of the
same areas pass.

Unsupported, by reason: 256-bit AVX (60), AVX instructions unicorn 2.1 lacks
(`vpermilps/pd`, `vbroadcastss`, `vblendv*`, `vtestps`: 78), unresolved symbols (35:
vtable `vf_` slots of classes defined in the object, `operator new[]/delete`, named
globals without an address), too many seeds hitting the instruction limit (spin loops,
~50), TLS (10), `rdtsc` (6).

The 57 failures split into reconstruction findings (wrong assert text, a `bool` global
declared wider, a virtual call slot, float differences to review), structural
differences (clang inlines a same-TU function the original called, or the reverse) and
harness limits (vtables/tables defined in the object and not mapped to their original
address).  `build/emu/emu-failures.txt` has one line per failure.
