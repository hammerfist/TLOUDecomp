# Toolchain, code generation and ABI

Evidence-based description of how `CUSA00552/eboot.elf` was built, and what that
means for byte-matching.  Every statement is tagged:

* **[V]** verified in the image (address, query or script given)
* **[I]** inference from verified facts plus knowledge of LLVM/clang history (not checkable
  on this machine: there is no compiler here to test against)

Figures come from `python tools/toolchain_survey.py --out survey.json` (disassembles all
56,535 FDE-covered/`nofde` functions, 3,893,902 instructions) and from ad-hoc queries on
`db/tlou.sqlite`.  The survey was run before the lead's latest DB rebuild; function
addresses are unchanged, but re-run it if exact counts matter.

## 1. Summary

| Question | Answer | Confidence |
|---|---|---|
| Compiler | Sony `orbis-clang` from PS4 SDK **4.008.061** (install named `4.008.061-compiler-fix-2`) | SDK version: verified. Compiler binary: inferred |
| LLVM base | **LLVM/clang 3.8.x** (bracketed: >= 3.8 and < 3.9) | medium-high (inference from codegen) |
| Target | `x86_64-scei-ps4`, `-march=btver2` (AVX, BMI1, LZCNT, POPCNT, MOVBE, F16C; no AVX2/BMI2/FMA) | high |
| Optimisation | `-O2`/`-O3` class, asserts still compiled in | high / exact level unknown |
| Game flags that differ from PS4 defaults | `-fno-stack-protector`, `-fno-rtti`, `-ffunction-sections` | high |
| PS4 defaults left on | `-fPIC`, `-fno-exceptions`, frame pointers with leaf omission, red zone, `.ctors` static init, threadsafe statics | high |
| Link | plain link: no LTO, no ICF, no `--gc-sections`; objects laid out in link order | high |
| Build date of game code | `Sep 30 2020` `12:26:54` (strings at 0x108e124 / 0x108e130) | verified |
| C++ ABI | Itanium, vtables without RTTI, SysV AMD64 calling convention | high |
| Byte-matching | Not achievable in general without the proprietary SDK compiler; see section 7 | - |

The image is **not homogeneous**: 0x0000c0..0xcd1d8c (TUs 0-1584, ~13 MB) is game code
built in 2020; everything above is prebuilt library code from at least three older
compiler generations (section 6).

## 2. SCE metadata

### 2.1 SCE_COMMENT (segment 9, file offset 0x1714310, 0x58 bytes) [V]

`"PATH"`, u32 0x50, u32 length 0x4a, then
`c:/build/discbot02/code/t1ps4final-1.11/t1ps4/ps4/final/release/t1ps4.elf`.
`DT_SCE_ORIGINAL_FILENAME` holds the same string.  Module name `t1ps4` (attr 0x0101).

### 2.2 SCE_PROCPARAM (0x1518000, 0x48 bytes) [V]

| Offset | Value | Meaning |
|---|---|---|
| +0x00 | 0x48 | size |
| +0x08 | `ORBI`, 2 | magic, entry count |
| +0x10 | 0x04008061 | SDK version 4.008.061 |
| +0x18..0x30 | 0 | process name, main-thread name/priority/stack size: defaults |
| +0x38 | 0x14d6628 | `_sceLibcParam` |
| +0x40 | 0x14d66b8 | `_sceKernelMemParam` (size 0x18, all zero) |

`_sceLibcParam` (0x14d6628, size 0x90, count 0xc, flag 1): heap-size fields null;
`Need_sceLibc` slot at 0x14d6670 (import NID `P330P3dFF68`); and three replacement tables:

* `SceLibcMallocReplace` 0x14d66d0 (size 0x70, v1): 12 functions 0xc80b60..0xc80f10
* `SceLibcNewReplace` 0x14d6740 (size 0x70, v2): 8 functions 0xc81630..0xc81710
  (operator new/delete family; hence no `_Znwm`/`_ZdlPv` imports)
* `SceLibcMallocReplaceForTls` 0x14d67b0 (size 0x38, v1): 5 functions 0xc80f50..0xc80fd0

The game therefore supplies its own allocator to libc (TU 1515 region). Field names follow
the publicly documented layout of these structures. [I for names, V for contents]

### 2.3 SCE_LIBVERSION (segment 10, file offset 0x1714368, 0x90b bytes) [V]

Records are `u8 length`, `name`, `':'`, 4 version bytes.  **All 99 records carry
`04 00 80 61`** (4.008.061).  A name repeats once per archive member that was linked in.

| Kind | Entries |
|---|---|
| Startup objects | `crt1`, `crti`, `crtbegin`, `crtend`, `crtn` |
| Statically linked SDK archives (members) | `libSceGpuAddress` x4, `libSceHmac` x2, `libSceSha1` x1, `libSceMd5` x1, `libSceSecure` x16, `libSceGnm` x19 |
| Import stub archives (`*_stub_weak`, one each) | SceGnmDriver, SceFiber, SceNet, SceNetCtl, ScePosix, SceSysmodule, SceVideoOut, SceMouse, ScePad, SceUserService, SceIme, SceAudioIn, SceAudioOut, SceAjm, SceNpCommon, SceNpTrophy, SceNpTus, SceNpUtility, SceNpAuth, SceNpCommerce, SceNpManager, SceNpWebApi, SceNpSignaling, SceNpParty, SceNpScore, SceNpSns, SceNpSnsFacebookDialog, SceHttp, SceSsl, SceInvitationDialog, SceGameCustomDataDialog, SceRtc, SceAppContent, SceCoredump, SceVideoRecording, SceJpegEnc, ScePngEnc, SceSystemService, SceVoice, SceCommonDialog, ScePngDec, SceJpegDec, SceVideodec, SceSaveData, SceNpProfileDialog, SceSaveDataDialog, SceMsgDialog, SceRemoteplay, ScePlayGo, SceDiscMap, kernel, c |

Not listed (so not SDK archives with version notes): Gnmx, Havok, Scream, zlib.
`libc.prx` is imported dynamically (99 functions); **no libc/libc++ is statically linked**.
The C++ library imports that resolve by NID hash are Dinkumware-style
(`_ZSt11_Xbad_allocv`, `_ZSt14_Xlength_errorPKc`, `_ZSt14_Xout_of_rangePKc`,
`_ZSt13_Syserror_mapi`, `_Getpctype`, `_Stoul`, `_FSin`), i.e. the SDK's own STL, not libc++. [V]

## 3. Compiler identification

### 3.1 Direct evidence [V]

* There is **no** compiler version string: no `clang version`, `LLVM`, `GCC:`, `.comment`
  content, or producer string anywhere in the file (raw byte scan).
* `C:\temp\orbis-sdk\4.008.061-compiler-fix-2\target\src\gnmx\gfxcontext.cpp` (0x11c81bc,
  used by TU 1829) names the SDK install and shows it was a hot-fixed toolchain drop.
* `/hostapp/bin/orbis_clang` (0x11be99b) is a **runtime path inside the Scream/boomrang2
  audio library** (TU 1662), not a compiler banner.  It only shows that library's build
  flavour was called `orbis_clang`.
* Build stamps: game `Sep 30 2020 12:26:54`; Scream / snd_stream / boomrang `Jun 25 2014`
  (0x11b009c, 0x11bd8b8, 0x11c4668).
* Source roots: `c:/perforce/discbot02/t1ps4final-1.11/{shared,t1ps4}/src` (803 TUs with a
  path), `C:/perforce/main/shared/src/{physics,wws_sdk}`,
  `C:/depot/Release/2011_3/Custom/2011_3_ND_Toaster` (Havok 2011.3 custom drop).

### 3.2 LLVM base version of the game code [I, from V observations]

| Observation in game TUs (0-1584) | Implies |
|---|---|
| Shrink-wrapped prologues: 774 functions in 352 TUs test and branch *before* `push rbp` (e.g. 0xa2e0, 0x15b20, 0x472bc0). SDK 4.00 `crtbegin` `_fini` 0x1085b30 does the same | shrink-wrapping on by default: LLVM >= 3.8 |
| PIC jump tables are in `.rodata` (580 `movsxd [tbl+idx*4]; add; jmp reg` sites, 0 tables in text) | LLVM >= 3.7 |
| `setcc r8` followed by `movzx r32, r8`: 1,045 times; `xor r32,r32` placed before the compare: none (the 141 window hits were checked and are different control-flow paths; `mov r15d, 0` after a `cmp` at 0x43149 shows no flag-safe pre-zeroing) | no X86FixupSetCC: LLVM < 3.9 |
| 9,984 partial-register byte loads `mov r8, byte ptr [m]` vs 5,392 `movzx` | no FixupBWInsts: LLVM < 3.9 |
| `bsf`/`bsr`: 0, `shld`/`shrd`: 0, `tzcnt`/`lzcnt` used | btver2 tuning (slow SHLD, LZCNT/BMI) |

Bracket: **3.8 <= base < 3.9**.  This agrees with the SDK's age (4.00, autumn 2016).
Confidence medium-high; Sony's fork carries private patches, so "3.8" means "branched from
upstream 3.8", not "identical to upstream 3.8".

What would confirm it: the SDK 4.00 release notes or `orbis-clang --version`; or compiling
a few self-contained functions with upstream clang 3.7.1, 3.8.1 and 3.9.1
(`-target x86_64-scei-ps4 -O2`) and comparing against the image.

## 4. Code generation (game code unless stated)

### 4.1 Layout and linking [V]

* **Function alignment 16.** Every function start is 16-aligned (56,508 of 56,508).
* **Padding.** In TUs 0-1607 every inter-function gap is single-byte `0x90` (42,869 gaps,
  0 multi-byte) although the same functions use multi-byte NOPs internally for loop
  alignment. The assembler would have used long NOPs inside one section, so the `0x90`
  fill is the linker padding between sections: **`-ffunction-sections`**. [I]
  Library TUs >= 1608 use assembler long-NOP padding (`66 .. 2e 0f 1f 84 ..`, up to 15
  bytes; 7,262 gaps), i.e. one `.text` per object.
* **One CIE per object file.** 2,529 CIEs; FDE-derived TUs are contiguous in address
  order (2,535 runs for 2,529 TUs) and TU ids ascend with address. Source-path strings
  map cleanly onto single TUs. **No LTO** (LTO would give one merged unit). [I, strong]
* **Order inside a TU = emission order.** Live FDEs are in ascending address order in
  2,197 of 2,529 CIEs, and in all but one game TU (1588).
* **Static initialisers use `.ctors`**, not `.init_array` (`DT_INIT_ARRAYSZ` = 0).
  `_init` at 0x20 walks the list backwards from 0x1555e18 to the `-1` marker at
  0x1554408: 834 entries in strictly ascending address order. 814 of the 821 that are
  function starts are the **last function of their TU** (the per-file static-init
  function). 600 game TUs have one.
* **No identical-code folding.** 3,577 separate one-byte `ret` functions, 995 separate
  `xor eax,eax; ret`, and 94 groups of byte-identical functions >= 64 bytes (largest 1,296
  bytes: 0x7b0050 and 0xb54360) coexist.
* **No `--gc-sections`.** 12,509 live functions (2.08 MB; 8,432 in game TUs) have no code
  reference and no relocated pointer to them.
* **Dead FDEs are discarded COMDAT duplicates.** All 16,649 have `pc_begin` = 0 and keep
  their original `pc_range`; median size 3 bytes; of 684 with range >= 96 only one has a
  size that no live function has. They record the size and position of every inline
  function each TU emitted, which is useful when reconstructing a TU. 15,051 belong to
  game TUs.
* `crt1` `_start` is at 0x6d1e10 (TU 689), so link order is not "crt first".

### 4.2 Frames, stack, calls [V]

| Feature | Count / form |
|---|---|
| `push rbp; mov rbp, rsp` first | 35,037 functions; **every** function that makes a call has a frame |
| No frame pointer | 20,716 functions, **all leaves** (0 with calls): `-momit-leaf-frame-pointer` |
| Leaf with frame pointer | 59 |
| Red zone | 507 leaf functions address `[rsp - N]` (5,749 instructions): red zone enabled |
| 8-byte adjust | `push rax` in prologue in 10,809 functions (LLVM idiom for `sub rsp, 8`) |
| Stack realignment (`and rsp, -N`) | 756 functions |
| Stack protector | `__stack_chk_guard` slot 0x1512ae0; 2,687 functions call `__stack_chk_fail`: **0 in game TUs 0-1584**, 105 in TUs 1585-1607, 2,582 in other libraries |
| Direct tail calls | 9,933 `jmp` to another function; 677 `jmp qword ptr [reg+disp]` (virtual tail calls) |
| Indirect calls | 24,787 `call qword ptr [reg+disp]`, 11,816 `call reg` |
| Noreturn | `ud2` after noreturn calls (494; e.g. after `exit` in `_start` 0x6d1e5f): trap-unreachable, a PS4 target setting |
| Debug traps | `int 0x41` about 9,300 times: assertion breaks are compiled in |
| TLS | 1,981 x `mov reg, qword ptr fs:[0]` (local-exec); `__tls_get_addr` imported but not called directly |

### 4.3 Instruction set [V]

* **100% VEX.** 667,709 VEX-encoded instructions (17.1% of all); legacy-encoded SSE: 0.
  x87: 0.
* 256-bit: 26,377 instructions in 2,665 functions, but 21,638 are `vmovups ymm` and 2,371
  `vxorps ymm` (block copies and zeroing). Packed ymm arithmetic is rare (`vmulps` 55,
  `vaddps` 20): **little or no 256-bit loop auto-vectorisation**; most SIMD is 128-bit
  math-library code (`vmulps` 80k, `vpermilps` 58k, `vdpps` 3.1k, `vrsqrtps` 4.9k).
* BMI1: `bextr` 1,582, `andn` 736, `blsi` 292, `blsr` 6, `tzcnt` 4. `lzcnt` 554,
  `popcnt` 267, `movbe` 143, `vcvtph2ps` 5, `lock cmpxchg16b` 8.
* Absent: AVX2, FMA/FMA4, BMI2, XOP, TBM, SSE4a, `bsf`/`bsr`, `shld`/`shrd`.
  This is exactly the `btver2` feature set as LLVM uses it.
* Floating point is NaN-aware: 693 `jp` / 620 `jnp` after `vucomiss`. So not
  `-ffast-math`/`-ffinite-math-only` globally. [I]

### 4.4 Other idioms [V]

* **Switches:** PIC 32-bit relative tables in `.rodata`
  (`lea base; movsxd r,[base+idx*4]; add r,base; jmp r`). The 298 tables stored in
  `.text` after their function (DB table `jumptables`) are all in library code >= 0xcd1d90.
* **Global access:** `lea reg,[rip+sym]` directly for own data; 319 GOT-style relro slots
  are read by code (7,880 loads), mostly for bss objects.
* **Static locals:** byte guard test, then `lea rdi, guard; call __cxa_guard_acquire;
  test eax, eax; je` (503 call sites, e.g. 0x36e82), `__cxa_guard_release` 503,
  `__cxa_atexit` 467. Threadsafe statics on.
* **Varargs:** `al` is set before variadic calls: `printf` 1,692 of 1,701 call sites have
  `xor eax,eax` or `mov al, N` in the preceding window (`mov al, N` when float arguments
  are passed); `memcpy` 4 of 854.
* **Optimisation level:** registers allocated across calls, heavy inlining (median static
  init and accessor functions are a few bytes, large functions of several KB with inlined
  vector math), tail calls, shrink-wrapping, `cmov` (12,162). `-O2` or `-O3`; they cannot
  be told apart from the binary alone. [I]

## 5. ABI

| Item | Finding | Status |
|---|---|---|
| Calling convention | SysV AMD64: integer args rdi, rsi, rdx, rcx, r8, r9; FP xmm0-7; `al` = vector-register count for varargs | V (section 4.4, all sampled functions) |
| `this` | in rdi; virtual call is `mov rax,[rdi]; call [rax+off]` (e.g. 0x472c1e) | V |
| Vtable layout | Itanium: `{offset-to-top, typeinfo, slots...}`. 2,337 vtables referenced as `lea reg,[rip+vt]; add reg, 0x10` all have both header words zero. 110 secondary vtables have negative offset-to-top (e.g. -24 at 0x14941d0) and a zero typeinfo slot | V |
| RTTI | **None.** No typeinfo pointer in any vtable, no typeinfo-name strings, no `__dynamic_cast` or `__cxxabiv1` type-info imports. The `rtti` evidence class in WORKFLOW.md will not apply to this image | V |
| Pure virtuals | 681 slots relocated to `__cxa_pure_virtual` | V |
| Exceptions | Off: every CIE is `zR`, no personality/LSDA, no `__cxa_throw`/`_Unwind_*` imports | V |
| Member-function pointers | Itanium form (`test ptr, 1`, then `[vtbl + ptr - 1]`): 3 sites (0x52422d, 0xdd6f46, 0xec62ca) | V, rare |
| Static init/exit | `.ctors`, `__cxa_atexit`, `__cxa_guard_*` | V |
| `sret`, small-struct passing in SSE registers, `long` = 64 bit | Expected from the target (LP64, SysV classification) | **I: not independently demonstrated here**; confirm on the first reconstructed functions that return structs or take `{float,float,float}` by value |

## 6. Statically linked non-game code (brief)

Boundaries come from padding style, stack-protector use, jump-table placement and CIE
version; names from strings. The subsystems agent should refine these.

| Range | TUs | Identity | Evidence |
|---|---|---|---|
| 0x0000c0..0xcd1d8c | 0-1584 | Game + ND engine, built 2020 | paths, no stack protector, shrink-wrap |
| 0xcd1d90..0xcf712c | 1585-1607 | Probably the SDK 4.00 archives (Gnm, GpuAddress, Secure, Hmac, Sha1, Md5) | function sections + stack protector + shrink-wrap; unnamed [I] |
| 0xcf7130..0xcfb8f5 | 1608-1613 | zlib 1.2.8 (`inflate` at 0xcf7700) | " inflate 1.2.8 Copyright 1995-2013 Mark Adler"; **CIE version 3** (only these 6 TUs), table in text: an LLVM 3.5-era build [I] |
| 0xcfb900..0xd0c0cf | 1614-1629 | unidentified C++ library | 21 dead FDEs per TU |
| 0xd0c0d0..0xd7455f | 1630-1661 | WWS Scream + boomrang2 | `wws_sdk/components/wws_scream/...`, built Jun 25 2014 |
| 0xd74560..0xdaea7f | 1662-1802 | boomrang core / audio codecs (uses SceAjm) | strings; unrefined |
| 0xdaea80..0xdcef0f | 1803-1820 | Scream `snd_stream` | paths |
| 0xdcef10..0xe0cfbf | 1821-1854 | Gnmx (`gfxcontext.cpp`) and related | SDK path; function sections, stack protector, rodata tables, no shrink-wrap |
| 0xe0cfc0..0x1085b2e | 1855-2528 | Havok 2011.3.0-r1 (Animation, Destruction, Physics, Serialize, SceneData) | `hk2011_3_0_r1/Source/...`, `2011_3_ND_Toaster` |

All library code is also VEX/btver2 and has frame pointers. Thirteen `.ctors` targets
(e.g. 0xcfc1e0, 0xe1e2d0, 0x10483d0) are code without FDEs inside library ranges.

## 7. Matching feasibility

**Compiler needed.** `orbis-clang` from PS4 SDK 4.008.061 with its hot-fix. It is
proprietary, licensed only to registered developers, and cannot be obtained or
redistributed by this project. Nothing in this repository should depend on it.

**How close upstream gets [I].** Upstream clang 3.8.x with `-target x86_64-scei-ps4`
already encodes most PS4 defaults seen here (btver2, PIC, no exceptions, frame pointer
with leaf omission, `.ctors`, trap-unreachable, stack-protector-strong unless disabled).
Expected results, untested:

| Class of function | Expectation with upstream 3.8.x |
|---|---|
| Trivial accessors, thunks, constant returns, empty bodies (roughly 7,500 byte-identical-group functions) | match from almost any clang |
| Small leaf and straight-line functions, simple virtual forwarding | likely to match once types and flags are right |
| Medium functions with branches and calls | often match in instruction selection but differ in block order, register choice or spill slots where Sony patches or the hot-fix touched the optimiser |
| Large functions with inlined vector math, loops, switches | match only with exact inlining decisions, which need the original headers and every inlined callee reconstructed exactly; rarely achievable |
| Functions using SDK inline headers (Gnm command-buffer writers, Dinkumware STL) | need the SDK headers, which are also proprietary |
| Library regions (Havok, Scream, zlib 2014 builds) | would need other, older compilers; out of scope |

Other obstacles: unknown exact flags (`-O2` vs `-O3`, inline thresholds, any
`-mllvm` options), asserts whose `__FILE__`/`__LINE__` values are embedded in code, and
no symbol names for nearly all functions.

**Recommended policy.**

1. **Functional equivalence is the required standard** (`equivalent`, shown by
   differential testing against the original function).
2. **Byte-matching is opportunistic**: attempt it where it is cheap (small functions) and
   record `matched` only when the tool proves it after relocation masking. Never bend
   source into unnatural shapes to chase a match.
3. Use the facts above as **cheap structural checks** even without a matching compiler:
   same function order within a TU, same set and sizes of inline functions (dead FDEs),
   static-init function last, frame/leaf form, no stack protector, VEX only.
4. Build reconstructed code with upstream clang and the flag set
   `-target x86_64-scei-ps4 -O2 -fno-rtti -fno-stack-protector -ffunction-sections`
   (PS4 defaults supply the rest), and treat diffs as hints, not failures.

Reasons: the exact compiler is unobtainable, 17 MB of optimised C++ with heavy inlining
makes whole-image matching unrealistic even with it, and the project's legal position is
simpler if it never touches SDK material.

## 8. Tools to obtain (each needs the owner's approval)

| Tool | What it unlocks |
|---|---|
| LLVM/clang 3.8.1 prebuilt (plus 3.7.1 and 3.9.1 for bracketing) | Confirms the LLVM base; gives the closest legal compiler for match attempts and for `compiles` verification |
| A current clang/LLVM | Building and differential testing of reconstructed code; `llvm-objdump`, `llvm-readelf`, `llvm-dwarfdump` for cross-checking our own parsers |
| Ghidra (with a PS4 ELF loader extension) | Decompiler output as a starting point, type propagation, switch recovery; cross-check of function boundaries |
| Public PS4 NID database (e.g. the community `ps4libdoc` lists) | Names for remaining imports; 642 of 643 function imports are already named by local hashing |
| zlib 1.2.8 source; Havok 2011.3 headers only if the owner holds a licence | `library-match` naming for the zlib range; Havok cannot be assumed available |
| Unicorn (CPU emulator, Python) | `emulation-tested` verification by running original and rebuilt functions on the same inputs |

## 9. Open questions

* Exact compiler version string and the content of "compiler-fix-2".
* `-O2` versus `-O3`, and any non-default inlining or vectoriser options.
* Why the Gnmx range (TUs 1821-1854) shows no shrink-wrapping despite the SDK 4.008.061
  path: different flags or an older compiler.
* Identity of TUs 1585-1607 and 1614-1629.
* `sret`, SSE struct passing and `long` width are assumed from the target, not yet shown
  on concrete functions.
* Why TU 1588 is the one game-region TU whose FDE order differs from address order.

## Upstream clang flag set (established 2026-12-08)

Installed tools: LLVM/clang 23.1.7 (`C:\Program Files\LLVM`), Ghidra 12.2
(`C:\Users\Acek\Tools\ghidra_12.2_PUBLIC`, SHA-256 verified against the official
release), unicorn 2.1.4 (Python).

`tlou.py build` compiles reconstructed source with:

```
-target x86_64-unknown-freebsd -fPIE -fdirect-access-external-data -O2 -march=btver2
-std=c++11 -fno-rtti -fno-exceptions -fno-omit-frame-pointer -momit-leaf-frame-pointer
-fno-math-errno -nostdlibinc -ffunction-sections -fno-stack-protector
```

Evidence for each choice (measured with `objdiff` on the pilot functions):

| Flag | Why |
|---|---|
| FreeBSD target, not `x86_64-scei-ps4` | upstream clang's PS4 target forces GOT-indirect access to external globals (`mov rax,[rip+GOT]; mov rax,[rax]`); the original always addresses globals directly. The PS4 OS is FreeBSD-derived and shares the SysV ABI. |
| `-fPIE -fdirect-access-external-data` | reproduces the original's direct RIP-relative global access |
| `-fno-omit-frame-pointer -momit-leaf-frame-pointer` | the original keeps `rbp` frames in every non-leaf function and omits them in leaves |
| `-nostdlibinc` + `src/include/compat` | no Sony headers; the project writes its own libc declarations |
| `-fno-math-errno` | the original inlines `sqrtf` as `vsqrtss` with no errno call path; with clang 3.8.1 over the whole tree it gave 100 more byte matches and lost none |
| clang 3.8.1 only: `-target x86_64-scei-ps4` | stock 3.8.1 has no `-fdirect-access-external-data`, so the FreeBSD target gains nothing there; the PS4 target lowers `__builtin_debugtrap()` to `int 0x41` (the assert trap, `RECON_TRAP`) without an inline-asm scheduling barrier and emits `ud2` after unreachable code like the original; whole tree +101 byte matches, 0 lost |
| no `-ffreestanding` | the original compiler treats `memset`/`memcpy`/`strcpy`/`sqrtf` as builtins (inlined, memsets formed from stores, dead stores removed before `delete`); with clang 3.8.1 over the whole tree dropping it gave 659 more byte matches and lost 14 |

Result on the 106 pilot functions: all 32 files compile. 23 functions match
byte for byte, 13 match apart from unverified relocation targets, and 69
mismatch. The mismatches are a mix of reconstruction choices (statement order,
types) and codegen differences between clang 23 and the original
LLVM-3.8-based compiler (register allocation, loop alignment, scheduling).
Byte-matching stays opportunistic; functional equivalence is the standard.

**Unverified ABI details of the FreeBSD stand-in:** `wchar_t` width, `long double`
handling, default symbol visibility. Do not rely on them until confirmed from the image.

### Open question: global addressing model (2026-12-08)

The job-system TUs load *cross-TU* globals with `lea reg,[rip+sym]; mov reg,[reg]`,
which is the shape of a linker-relaxed `GOTPCRELX` load, while small accessors
whose globals live in the same TU use direct `mov reg,[rip+sym]`. That points to
the original compiling with GOT access for external globals (as upstream
`x86_64-scei-ps4` does) and direct access for globals the TU defines. On the
751 mapped functions of the corelib sweep, the two flag sets come out level
(FreeBSD-PIE: 136 MATCH / 949 bytes; PS4 target: 137 MATCH / 1,039 bytes),
because reconstructed sources currently declare every global `extern`, even
ones the TU owns. Resolving it needs (a) TU-owned globals defined in their TU,
then (b) the PS4 target plus `objdiff`'s GOT-relaxation modelling. Until then the
FreeBSD-PIE flags stay the default.

## Stock clang 3.8.1 (established 2026-12-09)

The original was built with orbis-clang, Sony's fork of LLVM 3.8 (section 2). The closest public
compiler is the official LLVM 3.8.1 release, installed outside the repository at `C:\LLVM-3.8.1`
(installer `LLVM-3.8.1-win64.exe` from releases.llvm.org, sha256
`a8a41b1738cfad9151e3cc77d89ae326d3cad3283f0a2cbd7a679a8ef26f3d5d`, GPG signature by the 3.8
release manager, key `B6C8 F982 82B9 44E3 B0D5 C253 0FC3 042E 345A D05D`, verified). It is not on
PATH. Use it with:

    python tools/tlou.py build --cc C:/LLVM-3.8.1/bin/clang++.exe

Objects and the report go to `build/cc-3.8/`, never mixed with the default `build/cc/`. The flag set
is the same except `-fdirect-access-external-data`, which clang 3.8 does not have (`flags_for` in
`tools/tlou_re/build.py` drops it for clang < 12).

Comparison on the whole tree (221 files, 4,985 markers):

| compiler | MATCH | MATCH* | matched bytes |
|---|---:|---:|---:|
| upstream clang 23.1.7 (default) | 719 | 292 | 5,856 |
| stock clang 3.8.1 | 1,019 | 1,218 | 24,667 |

681 functions match with both, 338 only with 3.8.1, 38 only with 23.1.7 (union 1,057). With 3.8.1, 46
markers stay unmapped (vs 3): it emits or names some inline functions, constructors and destructor
variants differently, so their `sym=` markers find no symbol. Source must stay valid for both
compilers: no builtins newer than clang 3.8 (e.g. `__builtin_bitreverse32`; entity-spawner.cpp now
uses the byte-wise reversal the original code shows).

Open: why the remaining MATCH* / MISMATCH differ (orbis-clang patches, the global addressing model
above, or reconstruction choices) has not been categorised yet.

### vzeroupper (established 2026-12-09)

The original never emits `vzeroupper` after 256-bit (ymm) code such as large struct copies or
memsets; stock LLVM 3.8 inserts one before every return/call that follows ymm use. `flags_for`
therefore adds `-mllvm -x86-use-vzeroupper=false` for clang < 12. Whole-tree effect with
3.8.1: MATCH 1052 -> 1057, MATCH* 1251 -> 1253, no function got worse.

### Constructor aliases (established 2026-12-14)

The clang driver passes `-mconstructor-aliases` to the front end on ELF targets (3.8.1 and 23
alike; clang 23's `-mno-constructor-aliases` does not remove it). With it, an empty destructor's
D1 becomes an alias of its D2, and an inline one is replaced by the base class destructor, so it
gets no symbol of its own. The original emits them as separate functions: 1-byte `ret` D1 at
0x7f19b0 (vtable slot 0 of vt_14e38e0), tail-call D1 at 0x2d3340. `build.py` therefore takes the
driver's `-cc1` command (`clang -###`, once per compiler and flag set), drops
`-mconstructor-aliases` and runs it per file (`CTOR_ALIASES = False`).

Markers for these destructors name **D1**, the complete-object destructor that the vtable's
slot 0 holds; D2 is emitted only where a derived class calls it. 23 markers that named a D2 (or
the base class's D2, as a workaround) were renamed to the D1 that is now emitted. A constructor
now has both C1 and C2; a plain marker (no `sym=`) maps to the base-object variant C2/D2, which
holds the body (the original's C1 is a separate tail-call thunk, e.g. 0x852a20 -> 0x8526e0).

clang 23 compiles the D1 of an **abstract** class as a `ud2` trap (it can never run); 3.8.1 and the
original emit the real body (`ret`, or a tail call). Those 9 D1s are MISMATCH under clang 23 and
MATCH/MATCH* under 3.8.1: a compiler-only difference, not a source problem.

### Tree-wide relocation resolution (established 2026-12-16)

Until now `build` checked each file's relocations with only that file's markers, so a call to a
function reconstructed in another file, a mangled placeholder (`_Z11sub_0c86ae0v`), a constant-pool
load, a vtable store or a `g_` placeholder the TU defines stayed unresolved (MATCH*). `build` now
resolves those (rules in docs/verification.md, `objdiff`), and compiles files in parallel
(`--jobs`, default CPU count; a full 3.8.1 build takes ~3.5 minutes instead of ~50).

Whole tree, clang 3.8.1, same sources: MATCH 17,415 -> 21,840, MATCH* 5,773 -> 1,286, MISMATCH
20,706 -> 20,768. The MISMATCH increase is real differences MATCH* had hidden, for example
`NdSimpleObject::Active::~Active` tail-calls the root destructor 0xa7d4a0 where the source calls
the intermediate `NdDrawableObject::Active` destructor, and a global array destructor in
scoped-temp-allocator.cpp addresses different element offsets.

### Known compiler differences that source cannot fix

* **Aligned vector moves.** orbis-clang emits `vmovups` for 16-byte loads/stores even when the
  alignment is known; stock 3.8.1 emits `vmovaps`. In the image, `vmovups` outnumbers `vmovaps` about
  100:1 for accesses through a pointer register (sample of 6,000 functions: 6,908 vs 22), while stack
  slots mostly use `vmovaps`. The 3.8 build therefore passes `-fmax-type-align=8`, which caps the
  alignment assumed for pointer dereferences: whole tree +288 matches, 0 lost (2026-12-16); caps of 4
  and 1 lose 148 and 323. Constant-pool and global loads (`[rip+...]`) still come out as `vmovaps`
  where the original has `vmovups`; that remainder is compiler-only.
* **TLS access.** The original reads thread-locals as `mov rax, fs:[0]; add rax, [rip+slot]`;
  clang emits the GOTTPOFF form `mov rax, [rip+slot]; mov rcx, fs:[0]; mov rax, [rcx+rax]`.

### Source idiom: relocating a pointer

The `Relocate(delta, lo, hi)` virtuals test `p < hi && p >= lo && p != NULL` in that order. Only a
pointer comparison reproduces it (`char* q = (char*)p; if (q < (char*)hi && q >= (char*)lo && q)`);
with `uintptr_t` comparisons clang 3.8 hoists the NULL test to the front.
