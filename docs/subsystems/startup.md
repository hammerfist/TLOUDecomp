# Program startup (boot sequence)

Author: recon-a (startup pilot). All addresses are virtual addresses in
`eboot.elf` (image base 0). Nothing here has been compiled or executed: the
highest status reached is `decompiled` / `asm-reviewed`.

"Verified" below means read directly from the disassembly or the file bytes.
"Inferred" means an interpretation that the machine code does not dictate.

## 1. C runtime (SDK code) — verified

| Addr | Name | Evidence |
|---|---|---|
| 0x6d1e10 | `_start` | ELF `e_entry`; standard crt0 body |
| 0x20 | `_init` | `DT_INIT` = 0x20; called by `_start` |
| 0x1085b30 | `_fini` | `DT_FINI` = 0x1085b30; registered with `atexit` |

`_start(args, exitFn)`:

1. `argc = *(int*)args`, `argv = (char**)args + 1`.
2. `_init_env()` (libc).
3. `atexit(exitFn)`, `atexit(_fini)`.
4. `_init()`.
5. `rc = main(argc, argv, 0)` (0x10d40).
6. `catchReturnFromMain(rc)`, `exit(rc)`.

`_init` first walks a function-pointer array at 0x1555e38 that is empty in this
image (`DT_PREINIT_ARRAY`, `DT_INIT_ARRAY`, `DT_FINI_ARRAY` all point there with
size 0), then calls the static constructors: 834 pointers, walked backwards
from 0x1555e18 down to a `-1` sentinel at 0x1554408. `_fini` walks a destructor
list starting at 0x1555e30, which is empty (first slot is 0), guarded by the
flag byte at 0x1520458.

Source: `src/platform/ps4/crt/crt0.cpp`, `src/platform/ps4/crt/crt_init_fini.cpp`.

## 2. `main` (0x10d40, common-main-ps4.cpp) — verified

1. Stores the build number (rodata 0x108e120 = 2863488) to `g_1524a70+0xc8`
   and prints `===> build %d (%s @ %s)` with `"Sep 30 2020"`, `"12:26:54"`.
2. `InitExceptionHandler()` (0x83a430).
3. Six stages. A stage fails when it returns a value greater than 0.

| # | Addr | Name | On failure |
|---|---|---|---|
| 1 | 0x108c0 | `SystemConfig(argc, argv)` | `puts`, return 1 |
| 2 | 0x10a60 | `SystemInit(argc, argv)` | `puts`, return 1 |
| 3 | 0xc0 | `GameConfig(argc, argv)` | `puts`, return 1 |
| 4 | 0xdb90 | `GameInit()` | error message, return 1 |
| 5 | 0x7370 | `GameLoop()` | error message, **continues to GameClose** |
| 6 | 0x778d0 | `GameClose()` | error message, return 1 |

4. `sub_0c82070()` (empty), return 0.

Naming evidence: `SystemConfig` is the function-name string of the asserts
inside 0x108c0, and main's message for that call site is
`SystemConfig() returned failure!`. The other five names come only from the
matching message at each call site in main (confidence medium).

## 3. Stage details

### Allocator vtable thunk (0x80f0) — verified

`sub_00080f0` tail-calls the allocator base destructor at `0xc7e2e0`. It is
referenced by the vtable slot at `0x14f43f8`; its sole argument is the receiver.
The source wrapper compiles as `MATCH*`.

### Unreferenced bare return (0x99f0) — verified

`sub_00099f0` is a one-byte `ret` with no discovered callers or table
references. It is kept as an unnamed, zero-argument `void` function; the image
does not establish a role.

`sub_0009a10` is another one-byte `ret` with no discovered callers or table
references; its role also remains unresolved.

`sub_0009ae0` has the same one-byte bare-return form and no discovered callers
or table references. Its role is unresolved.

### Shared allocator vtable zero return (0xa5c0) — verified

`sub_000a5c0` writes zero to `EAX` and returns. Eight allocator-related vtable
slots reference it. The receiver is unused. The local allocator declarations
currently type `vf_50` as `void` (and leave the tracker slot unresolved); the
zero return suggests both declarations need an integer return type. This is a
header correction proposal for the allocator-header owner; the header was not
changed here.

`sub_000a730` is another shared allocator vtable zero return, referenced by
seven slots. The local allocator header already identifies it as slot `+0xa0`
with a `U32` result.

`sub_000a740` returns false from slot `+0xa8`; nine vtable slots reference it.
Its `(receiver, pointer, subtag)` signature follows the allocator declaration.

`sub_000a750` returns a 64-bit zero from slot `+0xb0`; nine vtable slots
reference it, and the existing allocator declaration specifies `U64`.

`sub_000a760` is the no-op at slot `+0xc0`, referenced by nine allocator
vtable slots; the local declaration specifies `void`.

`sub_000a770` is another no-op, at slot `+0xc8`, also referenced by nine
allocator vtable slots.

`sub_000a780` is a bare-return vtable function referenced by three allocator
tables. Its exact slot role is unresolved.

### Unresolved bare return called by GameSystemInitInternal (0x9a00) — verified

`sub_0009a00` is a one-byte `ret`. `GameSystemInitInternal` passes it the
low 32 bits returned by `sub_0c7d010`; that callee returns a memory-map size.
The function ignores the value, and its role and argument signedness remain
unresolved.

### 3.1 InitExceptionHandler (0x83a430) — verified

`sceCoredumpRegisterCoredumpHandler(&sub_08399f0, 0x200000, 0)`, result
asserted `== SCE_OK`. The handler itself (0x8399f0, 2461 bytes) is not
reconstructed.

### 3.2 SystemConfig (0x108c0) — verified

Command-line handling, case-insensitive (`strcasecmp`), scanning from `argv[1]`:

* `realuser <name>`: name must be shorter than `kMaxRealUserNameLength` (0x20);
  copied to `g_1b76710`.
* `redisuser <name>`: name must be shorter than 64; copied to `g_16018a0`.
* A missing value prints `No real user specified` / `No redis user specified`
  on message channel 6 and calls `exit(1)`.

Always returns 0.

### 3.3 SystemInit (0x10a60) — call order verified, purposes partly inferred

| Order | Call | What it does |
|---|---|---|
| 1 | `sub_0c82020()` | zeroes two TLS slots (thread-ps4.cpp) |
| 2 | `sub_0041340()` | `RegisterProductConfig` × 9 (objects 0x1518570…, stride 0x1d0) |
| 3 | `sub_09b3220()` | resets 18 global flags |
| 4 | `sub_0c86aa0(&sub_083a600)` | installs assert message formatter |
| 5 | `sub_0c86ab0(&sub_083a780)` | installs assert handler |
| 6 | `RegisterSysModuleConfig("single-player", &g_15181c0)` | memory-ps4.cpp |
| 7 | `sub_02f5e30()`, `sub_02f5d20()`, `sub_02f5f40()` | validate and return three memory-map tables |
| 8 | `sceKernelIsNeoMode()` | |
| 9 | scan `argv[0..]` for `highres-capture` | exact `strcmp` |
| 10 | `SetMemoryMap(...)` | Neo: `g_151a4f0`; base: `g_14a58c0`; base + `highres-capture`: `g_14a6b80` |
| 11 | `sceKernelGetDirectMemorySize()` | produces a flag, see below |
| 12 | `sub_0c7ff10(argc, argv, "single-player", 0, flag)` | memory-ps4.cpp, 1385 bytes, not reconstructed |
| 13 | `InitializeThreadAllocStack()` | |
| 14 | `g_19734d0 = 0`; `sub_0671be0()` | binds objects to the 27 message channels |
| 15 | `sub_0c86a70()` | records TSC frequency and TSC |
| 16 | `g_17151f8 = rdtsc` | |
| 17 | `sub_0c6fc70(&sub_00108b0)` | installs an empty hook |
| 18 | `InitializeNetwork()` | `sceNetInit()` |
| 19 | `sub_0c6f8e0(0x22bf865)` | seeds a 5-word generator state |
| 20 | `sub_0008420(argc, argv)` | common-allocator.cpp, 3712 bytes, not reconstructed |
| 21 | `PushAllocator(ctx 5, "", 0, "")` | never popped in this function |
| 22 | `sub_00098e0()` | `MakeThreadSafe(&g_15650f0)` |
| 23 | allocate map size of id 0x14 from ctx 5, align 0x400; `sub_0c79850(mem, size, 0x20)` | scoped-temp-allocator.cpp |
| 24 | scan `argv[0..]` for `noredis` | sets `g_153d930+0x15`; otherwise calls empty `sub_0671e00()` |
| 25 | allocate map size of id 0x13 (truncated to 32 bits) from ctx 7, align 0x80; `sub_0c695e0(&params)` | job-system.cpp, 2658 bytes, not reconstructed |
| 26 | `sub_0c84570()` | empty |

Flag passed to `sub_0c7ff10`: on Neo it is 0 when direct memory is
0x140000000, otherwise `size != 0x120000000`; on base it is
`size != 0x120000000`. Its meaning is unresolved.

Job-system parameter block (0x58 bytes): memory, size, 0, then the constants
0x300000, 0x800, 0x400, 6, 0x80, 0x20, 0x10000, 0x80000. Field meanings are
unresolved.

The three memory-map functions differ only in the table and in the first
expected size (0x13da00000 for the Neo table, 0x120000000 for the other two).

### 3.4 GameConfig (0xc0) — not reconstructed

9222 bytes, 182 calls. Status `named` only.

### 3.5 GameInit (0xdb90) — verified structure

1. `sub_0c6af50(&sub_000bf00, &result, 1, "", 0, "")`; returns `result` if
   non-zero. Inferred: this runs the job and waits for it.
2. `sub_0790e80()`.
3. Sets `g_17aaa20 = 1`, starts jobs `sub_000db10` and `sub_000c880` (both get
   `&result`), waits for both with `sub_0c6b090`.
4. `sub_0a86c60(&g_177f750)`, `sub_069f840(sub_0b3a610())`,
   `sub_09b1f40(sub_09b1a60(0))`.
5. `g_17aaa20 = 0`, `g_17aaa21 = 1`, `(*g_156a488)+0x2e9b = 1`,
   `g_1524a70+0xe0 = &sub_0002a80`; returns `result`.

The three job bodies (2430, 124 and 4741 bytes) are not reconstructed.

### 3.6 GameLoop (0x7370) — verified

Returns 0 immediately if `sub_09b32f0()` (byte `g_1715211`) is set. Otherwise
records the TSC, pushes allocator context 0, calls `sub_0a30870`, starts job
`sub_0007280` and polls the job handle (`+0x20 != 0`) with a 10 ms sleep. Then
waits on the handle, pops the allocator and returns 0. Inferred:
`sub_0007280` (225 bytes, not reconstructed) is the real frame loop.

### 3.7 GameClose (0x778d0) — verified

Runs job `sub_0077680` (583 bytes, not reconstructed) with `&result`, waits,
calls `sub_0c6a0f0()` and `sub_0c80490()`, returns `result`.

## 4. Assertion mechanism — verified

Every assert site calls `sub_0c86ae0()` to get the handler pointer
(`g_1b76790`), calls it with `(expr, file, func, "", line, msg-or-NULL)` when it
is non-null, then executes `int 0x41` and continues. The handler installed by
SystemInit is `sub_083a780`: it shortens the file path (`sub_0c86b50`), copies
the texts to static buffers at 0x164b340…0x164b760, formats an `ASSERTION` or
`HALT` banner, prints it with `printf` and on message channel 6. A recursion
counter (`g_1b76780`) limits nesting to two levels. The handler's fourth
parameter is printed as `Built: %s`; all sites seen pass `""`.

## 5. System libraries touched on this path

Verified by NID hash (the last five were hashed by recon-a and are not yet in
`nid_names`; they need adding to the candidate list):

* libc: `_init_env`, `atexit`, `exit`, `catchReturnFromMain`, `printf`, `puts`,
  `sprintf`, `snprintf`, `vsnprintf`, `strcmp`, `strcpy`, `strncpy`, `strlen`,
  `strstr`, **`strcasecmp`** (NID `AV6ipCNa4Rw`)
* libkernel: **`sceKernelIsNeoMode`** (`WslcK1FQcGI`),
  **`sceKernelGetDirectMemorySize`** (`pO96TwzOm5E`),
  **`sceKernelGetTscFrequency`** (`1j3S3n-tTW4`), `sceKernelUsleep`
* libSceNet: **`sceNetInit`** (`Nlev7Lg8k3A`)
* libSceCoredump: **`sceCoredumpRegisterCoredumpHandler`** (`8zLSfEfW5AU`)

## 6. Open questions

* `GameConfig` (0xc0) and the large initialisers `sub_0c7ff10`, `sub_0008420`,
  `sub_0c79850`, `sub_0c695e0` are not reconstructed, so most actual subsystem
  initialisation is still opaque.
* `sub_0010730` (the `MEM USAGE` mail function in common-main-ps4.cpp) has no
  caller and no data reference; how it is reached is unknown.
* Whether `_init_env` receives `_start`'s incoming arguments.
* Signatures of the job-system entry points (`sub_0c6ad30`, `sub_0c6af50`,
  `sub_0c6b090`) are known only as register usage; the job descriptor's
  `+0x38` field (0, 0x10, 0x50) is unexplained.
* Meaning of allocator context ids (0, 5, 6, 7, 0x44, 0x45) and memory-map ids
  (0xc, 0xe, 0x13, 0x14).
* Meaning of `PushAllocator` arguments 2–4, and of the `noredis` flag byte.
* Return types of `sub_083a6f0`, `sub_09af240` and the assert handler.
* TLS variables are named by thread-pointer offset (`tls_m0a8` etc.); their
  real names and types are unknown.
