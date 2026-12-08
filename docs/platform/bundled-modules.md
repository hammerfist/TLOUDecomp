# Bundled modules, module loading and syscalls

Scope: the two modules shipped in `CUSA00552/sce_module/` (`libc.elf`, `libSceFios2.elf`, the
decrypted forms of the `.prx` files), how `eboot.elf` reaches them, how the game loads other
modules at run time, and whether the eboot issues raw system calls.
Companion document: [imports.md](imports.md).

Everything below is **verified** from the images with `tools/tlou_re/sceelf.py` unless a
sentence is marked *inference*. Names are listed only when their NID hash matches.

## Summary

* `eboot.elf` never names `libSceFios2`: the string does not occur anywhere in the file, and it
  is in neither `DT_NEEDED` nor the import-module table.
* The bundled `libSceFios2.prx` is pulled in by the bundled `libc.prx`, whose `DT_NEEDED` is
  `libkernel.prx`, `libSceFios2.prx`, `libSceLibcInternal.prx`. libc imports 11 FIOS2 functions.
* The game's own file I/O uses a **second, statically linked FIOS2** inside the eboot.
* `eboot.elf` contains no `syscall`, `int 0x80` or `sysenter` instruction. Every OS service goes
  through the PLT.

## Image facts

| | eboot.elf | libc.elf | libSceFios2.elf |
|---|---|---|---|
| ELF type | `0xfe10` (SCE executable) | `0xfe18` (SCE dynamic library) | `0xfe18` |
| Text segment size | `0x1473db8` | `0xd52ac` | `0x5abf0` |
| Module name / attr | `t1ps4` | `libc` | `libSceFios2` |
| Original path | `c:/build/discbot02/code/t1ps4final-1.11/t1ps4/ps4/final/release/t1ps4.elf` | `W:/Build/J01623669/sys/internal/usermode/src/libc/ORBIS_Release/libc.prx` | `W:/Build/J01623669/sys/build/integration/orbis-build_0002/package/target/phase2/usermode/src/fios2/libSceFios2.prx` |
| `SCE_LIBVERSION` tag | `04008061` on every entry | `04008061` | `04008061` |
| Exported symbols | 29 functions (library `t1ps4`) | 2,468 (1,785 functions, 679 objects, 4 other) in `libc` (2,466) and `libc_setjmp` (2) | 168 functions in `libSceFios2` |
| Imported symbols | 643 functions + 5 objects | 84 | 81 |
| Relocations (RELA / JMPREL) | see database | 1,593 / 82 | 247 / 78 |
| TLS | memsz `0xb0` | filesz `0x1a0`, memsz `0x490` | memsz `0x40` |

Both libraries carry the same `SCE_MODULE_PARAM` bytes
(`1800000000000000 bff4133c01000000 6180000400000000`).

## libc.elf

### Exports

* 2,466 symbols in library `libc`: 1,070 named by NID hash, 1,396 unnamed.
* 2 symbols in library `libc_setjmp`: `_setjmp` (`0x32fc0`), `_longjmp` (`0x33000`).
* All 103 `libc` NIDs that `eboot.elf` imports (99 functions and the objects `_Flt`, `_Stdout`,
  `_Stderr`, `Need_sceLibc`) are exported by this file, and all 103 are named.
* *Inference:* most unnamed exports are Itanium-mangled C++ standard-library symbols
  (the named neighbours include `_ZSt13_Syserror_mapi`, `_ZTSSt9type_info`, `_ZSt7_BADOFF`,
  `__cxa_demangle`, `_Unwind_Resume`). The game uses almost none of that surface.

### Imports (84)

| Library | Imports | Named | Content |
|---|---|---|---|
| `libkernel` | 72 | 71 | `scePthread*` (create/join/detach/once, mutex, cond, keys), `sceKernelMapNamedFlexibleMemory`, `sceKernelMunmap`, `sceKernelMlock`, `mmap`, `msync`, `sceKernelGetProcParam`, `sceKernelGetModuleInfoForUnwind`, `sceKernelGetModuleInfoFromAddr`, `sceKernelConvertUtcToLocaltime`, `sceKernelConvertLocaltimeToUtc`, `sceKernelDebugRaiseException`, `_read`, `_write`, `_exit`, `signal`, `sigprocmask`, `gettimeofday`, `clock_gettime`, `nanosleep`, `__stack_chk_fail`, `__stack_chk_guard`, `__tls_get_addr`, `__error`, `__progname`, `_sceKernelRtldSetApplicationHeapAPI` |
| `libSceFios2` | 11 | 8 | `sceFiosFHOpenWithModeSync`, `sceFiosFHCloseSync`, `sceFiosFHReadSync`, `sceFiosFHWriteSync`, `sceFiosFHSeek`, `sceFiosIsValidHandle`, `sceFiosDeleteSync`, `sceFiosRenameSync`; unnamed: `+mfO27a-bEY`, `oRgsgfJY3Mc`, `8dzXU5GxsjI` |
| `libSceLibcInternalExt` | 1 | 1 | `sceLibcHeapGetTraceInfo` |

Unnamed `libkernel` import: `Fjc4-n1+y2g`.

All 11 FIOS2 NIDs imported by libc are exported by the bundled `libSceFios2.elf`.

*Inference:* libc's `FILE` layer (`fopen`/`fread`/`fwrite`/`fseek`/`remove`/`rename`) is routed
through FIOS2, which is why the SDK ships the two modules together. The eboot calls `fopen` at
10 sites and `fread` at 2, so this path is lightly used.

## libSceFios2.elf

### Exports

168 functions, 118 named. The named set is the public FIOS2 API: `sceFiosInitialize`,
`sceFiosTerminate`, file handles (`sceFiosFHOpen[WithMode][Sync]`, `FHRead/Pread/Readv/Preadv`,
`FHWrite/Pwrite/Writev/Pwritev`, `FHSeek`, `FHStat`, `FHSync`, `FHTruncate`, `FHClose`,
`FHGetSize`, `FHGetOpenParams`), path operations (`sceFiosFileRead/Write/Delete/Exists/GetSize/Truncate`,
`sceFiosStat`, `sceFiosExists`, `sceFiosDelete`, `sceFiosRename`), directories
(`sceFiosDHOpen/Read/Close/GetPath`, `sceFiosDirectoryCreate[WithMode]/Delete/Exists`),
archives (`sceFiosArchiveMount[WithOrder]`, `ArchiveUnmount`, `ArchiveGetMountBufferSize`,
`ArchiveGet/SetDecompressorThreadCount`), cache (`sceFiosCachePrefetchFile/FH[Range]`,
`CacheFlush*`, `CacheContainsFile*`), overlays (`sceFiosOverlayAdd/Remove/Modify/GetInfo/GetList/ResolveSync`),
I/O filters (`sceFiosIOFilterAdd/Remove/GetInfo/Cache`), ops (`sceFiosOpDelete`, `OpIsDone`,
`OpReschedule[WithPriority]`, `OpSetBuffer`, `sceFiosCancelAllOps`, `sceFiosGetAllOps`), and
scheduler state (`sceFiosSuspend`, `Resume`, `IsSuspended`, `IsIdle`, `GetSuspendCount`,
`sceFiosSetGlobalDefaultOpAttr`, `SetThreadDefaultOpAttr`, `ShutdownAndCancelOps`, `CloseAllFiles`).

These names were found without guessing: they occur as plain strings (trace-log function names)
inside `libSceFios2.elf` and inside `eboot.elf`, and the hashes match. The 50 unnamed exports
have no matching string in either image.

### Imports (81)

| Library | Imports | Named | Content |
|---|---|---|---|
| `libkernel` | 61 | 61 | `sceKernelOpen/Close/Read/Write/Pread/Pwrite/Lseek/Fstat/Stat/Fsync/Ftruncate/Truncate/Unlink/Rename/Mkdir/Rmdir/Getdirentries`, `sceKernelUsleep`, `sceKernelClockGettime`, `sceKernelGettimeofday`, `scePthread*` (threads, mutex, cond, rwlock, affinity, priority), `__error`, `__stack_chk_fail`, `__stack_chk_guard`, `__tls_get_addr` |
| `libSceLibcInternal` | 16 | 16 | `malloc`, `free`, `memcpy`, `memset`, `printf`, `vprintf`, `vsnprintf`, `fflush`, `time`, `gmtime`, `gmtime_s`, `localtime`, `mktime`, `__cxa_finalize`, objects `_Stdout`, `Need_sceLibcInternal` |
| `libSceSysmodule` | 2 | 2 | `sceSysmoduleLoadModule`, `sceSysmoduleUnloadModule` |
| `libSceDiscMap` | 2 | 1 | `sceDiscMapIsRequestOnHDD` (NID `lbQKqsERhtE`); unnamed `fJgP+wqifno` |

Note the dependency direction: FIOS2 uses `libSceLibcInternal` (the system's private libc), not
the bundled `libc.prx`, so there is no cycle between the two bundled modules.

## How the eboot reaches FIOS2

1. **Dynamic path (verified).** `eboot.elf` `DT_NEEDED` ends with `libc.prx`;
   `libc.prx` `DT_NEEDED` contains `libSceFios2.prx`. The eboot has no import library, no
   needed-module entry and no string for `libSceFios2`. The bundled FIOS2 is therefore loaded
   only as a dependency of libc and is used only by libc's stdio.
2. **Static path (verified strings, inferred linkage).** The eboot contains the complete FIOS2
   trace and error vocabulary (`sceFiosInitialize: NULL parameters.`,
   `%s fios2/%-5s 0x%08llx %s%s ...`, `FIOS2 ERROR: ...`, `SceFiosPsarcDearchiverContext`,
   `SceFiosRamcache`, the `SCE_FIOS_ERROR_*` name table) at `0x11a019b..0x11a42a5`, next to the
   engine's own `shared/src/ndlib/io/file-system-fios2.cpp`. *Inference:* FIOS2 is linked
   statically into the eboot and the engine calls that copy directly. It is not listed in
   `SCE_LIBVERSION`, so this rests on the strings and on point 3.
3. **Supporting evidence (verified).** The eboot imports `libSceDiscMap` directly and calls it
   from TU 1561 (`sub_0cc10e0`, `sub_0cc1a50`), which is library-style code with no source path.
   The static copy uses DiscMap NID `ioKMruft1ek`, while the bundled `libSceFios2.elf` imports
   `fJgP+wqifno` instead. *Inference:* the two FIOS2 copies come from different library builds.

Consequence for a port (*inference*): replacing FIOS2 means replacing the code inside the eboot
(PSARC archive mounting, overlays, RAM cache, op scheduler). The bundled `.prx` can be ignored
once libc is replaced by a native CRT.

## Run-time module loading in the eboot

### sceSysmoduleLoadModule / sceSysmoduleUnloadModule (4 + 3 call sites)

| Call site | Function / source | Module id |
|---|---|---|
| `0x790950` | `sub_0790030`, `shared/src/gamelib/level/game-loading.cpp` | `0x83`; the error string in the image names it `SCE_SYSMODULE_PLAYGO` |
| `0x80bcfa` (load), `0x80c349` (unload) | `sub_080bce0`, `sub_080c340`, TU 839 | `0xa0`; the image string names it `SCE_SYSMODULE_SAVE_DATA_DIALOG` |
| `0xc7fce0`, `0xc7fdd2` (load), `0xc7fc21`, `0xc7fd63` (unload) | `sub_0c7fb90`, `SwitchSysModuleConfig` in `shared/src/corelib/memory/memory-ps4.cpp` | ids read from a table |

`SwitchSysModuleConfig` unloads and loads the difference between two module sets and prints
`Unloading PRX '%s'` / `Loading PRX '%s'`. One set is registered at start-up
(`sub_0010a60` calls `RegisterSysModuleConfig("single-player", 0x15181c0)`). The table at
`0x15181c0` holds 24 entries of 0x18 bytes (`id`, name pointer, zero), terminated by id 0:

| id | name in image | id | name in image | id | name in image |
|---|---|---|---|---|---|
| `0x06` | FIBER | `0x8d` | PNG_ENC | `0xb0` | FACEBOOK (listed twice) |
| `0x95` | LIBIME | `0x8c` | PNG_DEC | `0xb2` | NP_PROFILE_DIALOG |
| `0xa9` | MOUSE | `0x19` | NP_UTILIY (sic) | `0xa2` | INVITATION_DIALOG |
| `0xb4` | APP_CONTENT | `0x9d` | NP_AUTH (listed twice) | `0xa8` | NP_COMMERCE |
| `0x85` | VIDEO_RECORDING | `0xb5` | NP_SIGNALING | `0xa4` | MESSAGE_DIALOG |
| `0x8e` | VIDEO_DECODER | `0x1a` | VOICE | `0xb6` | REMOTE_PLAY |
| `0x8b` | JPEG_ENC | | | `0xad` | TROPHY |
| `0x8a` | JPEG_DEC | | | `0xd7` | DISC_MAP |

Only one direct caller of `RegisterSysModuleConfig` is recorded; whether other configurations
are registered through another path is not established.

This explains why the stubs are weak (`*_stub_weak` in `SCE_LIBVERSION`): the libraries in the
table are loaded on demand, after process start.

### sceKernelLoadStartModule / sceKernelDlsym / sceKernelStopUnloadModule (3 + 3 + 2 call sites)

All eight sites are in TU 1672 (`sub_0d7ee20`, `sub_0d7eac0`). The strings identify the code as
`brbPluginRegistry::RegisterPluginPackFromFile` of the SCREAM/Boomrang2 audio library
(`wws_sdk/components/wws_scream`). It builds a path with `"%s/%s%s"` or `"%s%s"` and the suffix
`".prx"`, loads it with `sceKernelLoadStartModule(path, 0, 0, 0, 0, &result)`, then resolves
`PrxInitializePluginPack` with `sceKernelDlsym`.

* No module name is hard-coded at these sites; the file name is a parameter.
* The only code reference to `sub_0d7ee20` is a tail call from `sub_0d76ec0`, which has no
  recorded direct caller. Whether it is reached through a function pointer is unknown.
* `sce_module/` contains no plugin-pack `.prx`. *Inference:* the retail game does not load audio
  plugin packs from files; effects are registered from statically linked code.

### sceKernelGetModuleList / sceKernelGetModuleInfo (1 + 1 call sites)

`sub_0b28690` in `shared/src/ndlib/render/ndgi/ndgi-orbis.cpp` (assert text
`IsGpuDebuggerPrxLoaded`) enumerates loaded modules and compares names with
`libSceGpuDebugger`. This is a development check, not a load.

## Raw system calls and trap instructions in eboot.elf

Method: every byte-pattern match in the text segment was located in its containing function
(58,870 functions in the database) and that function was disassembled linearly from its start
with Capstone. A match counts as an instruction only if an instruction starts exactly there.

| Pattern | Raw matches in mapped text segment | Below end of code | Real instructions |
|---|---|---|---|
| `syscall` (`0f 05`) | 51 | 40 | **0** |
| `int 0x80` (`cd 80`) | 26 | 26 | **0** |
| `sysenter` (`0f 34`) | 22 | 19 | **0** |
| `int 0x44` (`cd 44`) | 101 | 100 | **0** |

Every match below the end of code lies inside a longer instruction (an immediate or a
displacement); none fell in a gap between functions and no disassembly lost sync. The matches
above the end of code are in read-only data and unwind tables.

Other instructions relevant to a port (same method):

| Instruction | Count | Functions | Note |
|---|---|---|---|
| `int 0x41` | 9,296 | 4,677 | Follows the assert-report call in engine code (for example `0xc7f871` in `RegisterSysModuleConfig`). *Inference:* the engine's debug-break macro; a port maps it to `__debugbreak()` or removes it. |
| `ud2` | 494 | 378 | compiler-generated unreachable/trap |
| `int3` | 480 | 296 | |
| `rdtsc` | 429 | 209 | inline timing, in addition to the 5 `sceKernelReadTsc` call sites |
| `cpuid` | 0 | 0 | |

Bundled modules, best effort only (no function database exists for them; matches were checked
by linear disassembly from the nearest preceding exported function): `libc.elf` has 1 raw
`0f 05` match and `libSceFios2.elf` has 5, and all six fall inside longer instructions.
This is weaker evidence than for the eboot, but it agrees with their import tables, which route
all kernel access through `libkernel`.
