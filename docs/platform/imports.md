# Imported system libraries (eboot.elf)

Scope: every dynamic import of `CUSA00552/eboot.elf`, what it is for, how heavily the game
uses it, and what would replace it in a native Windows build.
Companion document: [bundled-modules.md](bundled-modules.md) (`libc.prx`, `libSceFios2.prx`, module loading, syscalls).

## How to read this document

* **Verified** means read directly from the image or the project database: import counts,
  NID strings, call-site counts (table `xrefs`, `dst = imports.plt_addr`, kinds `call` + `tail`),
  and every function name listed. A name is listed only if `nid(name)` (SHA-1 based, see
  `tools/tlou_re/nids.py`) reproduces the NID stored in the image; that is evidence class `nid-hash`.
* **General SDK knowledge / inference** means the one-line purpose of a library and the suggested
  Windows replacement. These are not derived from the image and are labelled as such.
* Call-site counts are direct `call`/`jmp` references to the PLT stub. Calls made through a
  function pointer are not counted, so a count is a lower bound.

Reproduce: `python tools/tlou.py nids` (resolution summary) and `python tools/tlou.py nids --missing`.

## Resolution status (verified)

| Symbol class | Total | Named by NID hash | Unresolved |
|---|---|---|---|
| Imported functions (PLT) | 643 | 642 | 1 |
| Imported data objects (`_Flt`, `_Stdout`, `_Stderr`, `Need_sceLibc`, `__stack_chk_guard`) | 5 | 5 | 0 |
| Functions the eboot itself exports (library `t1ps4`) | 29 | 29 | 0 |
| **All NIDs in the image** | **677** | **676** | **1** |

Before this pass 178 of 677 were named. The candidate names that produced the hits are in
`tools/data/nid_candidates_{kernel,pthread_posix,gnm,sce_misc,libc,round2,static_exports}.txt`.

Data relocations (table `data_imports`, 688 rows over 7 distinct NIDs): `__cxa_pure_virtual` is
referenced by 681 vtable slots, `Need_sceLibc` twice, and `memcpy`, `_Flt`, `_Stdout`, `_Stderr`,
`__stack_chk_guard` once each.

### The one unresolved import

`libSceDiscMap` NID `ioKMruft1ek` (bytes `8A828CAEE7EDD5E9`), 3 call sites
(`0xcc11bb`, `0xcc132b` in `sub_0cc10e0`; `0xcc1acb` in `sub_0cc1a50`, TU 1561).

* Verified from the call at `0xcc1acb`: six arguments
  `(rdi = pointer taken from a file record, rsi = 64-bit offset, rdx = 64-bit length, rcx/r8/r9 = three pointers to zero-initialised 64-bit stack slots)`,
  returns an `int` where 0 is success; on success the caller uses the second output shifted left by 16.
* Inference: it is the "where on the disc is this byte range" companion of
  `sceDiscMapIsRequestOnHDD`, feeding the I/O scheduler's seek ordering.
* About 170 `sceDiscMap*` guesses were hashed without a match
  (`tools/data/nid_candidates_round2.txt`).
* It does **not** block understanding: the behaviour needed for a port (treat everything as
  already on HDD) is clear from the caller.

### What a public NID database would add

All import names needed to read the game code are now known, so nothing in `eboot.elf` is
blocked on NIDs any more. A public NID database (downloading one needs the project owner's
permission, per `docs/WORKFLOW.md` rule 6) would still help in two places:

1. Possibly `ioKMruft1ek`. From memory, open-source PS4 projects also carry this NID without a
   name, so a database may not contain it. This recollection is unverified.
2. The bundled modules: 1,396 of 2,466 `libc.prx` exports and 50 of 168 `libSceFios2.prx`
   exports are still unnamed (see bundled-modules.md). They matter only if those modules are
   themselves studied; the game imports none of the unnamed ones.

## Libraries ranked by porting difficulty

Rank 1 is hardest. The rank is a judgement (inference) that weighs how much engine code sits
on the API and how far the Windows equivalent is from it, not just the number of calls.
The counts are verified.

| Rank | Library | Imports | Named | Unresolved | Call sites | Calling functions |
|---|---|---|---|---|---|---|
| 1 | libSceGnmDriver | 94 | 94 | 0 | 194 | 194 |
| 2 | libSceVideoOut | 14 | 14 | 0 | 19 | 7 |
| 3 | libkernel | 103 | 103 | 0 | 3178 | 2911 |
| 4 | libSceAjm | 11 | 11 | 0 | 17 | 7 |
| 4 | libSceFiber | 9 | 9 | 0 | 9 | 7 |
| 5 | libc | 99 | 99 | 0 | 12818 | 5101 |
| 5 | libSceNpManager | 21 | 21 | 0 | 42 | 26 |
| 5 | libSceNpSignaling | 10 | 10 | 0 | 22 | 10 |
| 5 | libSceNpWebApi | 18 | 18 | 0 | 22 | 9 |
| 6 | libScePosix | 39 | 39 | 0 | 297 | 161 |
| 6 | libSceNet | 37 | 37 | 0 | 287 | 143 |
| 6 | libSceHttp | 26 | 26 | 0 | 47 | 10 |
| 6 | libSceVoice | 15 | 15 | 0 | 36 | 15 |
| 6 | libSceVideodec | 6 | 6 | 0 | 7 | 3 |
| 6 | libSceSsl | 2 | 2 | 0 | 2 | 2 |
| 7 | libSceAudioOut | 6 | 6 | 0 | 31 | 5 |
| 7 | libSceSaveDataDialog | 8 | 8 | 0 | 26 | 11 |
| 7 | libScePlayGo | 11 | 11 | 0 | 22 | 10 |
| 7 | libSceNpCommerce | 6 | 6 | 0 | 15 | 6 |
| 7 | libSceNpTrophy | 7 | 7 | 0 | 10 | 3 |
| 7 | libScePad | 7 | 7 | 0 | 9 | 5 |
| 7 | libSceSaveData | 8 | 8 | 0 | 8 | 8 |
| 7 | libSceNpUtility | 5 | 5 | 0 | 5 | 1 |
| 7 | libSceNpAuth | 4 | 4 | 0 | 4 | 2 |
| 8 | libSceNetCtl | 4 | 4 | 0 | 24 | 15 |
| 8 | libSceRtc | 8 | 8 | 0 | 24 | 9 |
| 8 | libSceMsgDialog | 4 | 4 | 0 | 19 | 8 |
| 8 | libSceUserService | 2 | 2 | 0 | 14 | 11 |
| 8 | libSceInvitationDialog | 5 | 5 | 0 | 11 | 3 |
| 8 | libSceJpegDec | 5 | 5 | 0 | 10 | 2 |
| 8 | libSceAppContent | 6 | 6 | 0 | 8 | 4 |
| 8 | libSceSystemService | 4 | 4 | 0 | 7 | 4 |
| 8 | libSceSysmodule | 2 | 2 | 0 | 7 | 4 |
| 8 | libSceNpSnsFacebookDialog | 5 | 5 | 0 | 6 | 2 |
| 8 | libScePngDec | 5 | 5 | 0 | 5 | 1 |
| 8 | libSceIme | 4 | 4 | 0 | 5 | 1 |
| 8 | libSceNpSns | 4 | 4 | 0 | 4 | 2 |
| 8 | libSceMouse | 4 | 4 | 0 | 4 | 3 |
| 8 | libSceNpProfileDialog | 4 | 4 | 0 | 4 | 1 |
| 8 | libSceJpegEnc | 4 | 4 | 0 | 4 | 1 |
| 8 | libSceCommonDialog | 1 | 1 | 0 | 1 | 1 |
| 9 | libSceDiscMap | 2 | 1 | 1 | 6 | 5 |
| 9 | libSceRemoteplay | 2 | 2 | 0 | 2 | 2 |
| 9 | libSceCoredump | 2 | 2 | 0 | 2 | 2 |
| | **total** | **643** | **642** | **1** | **17294** | |

Observations (verified unless marked):

* `libc` and `libkernel` carry 92.5% of all call sites (15,996 of 17,294). Of the `libkernel`
  sites, 2,687 are `__stack_chk_fail` (stack-protector epilogues) and 134 are
  `scePthreadMutexLock/Unlock`; the rest of the kernel surface is small.
* `printf` alone has 1,713 call sites and `_FSin` 1,465. `_FSin` is the Dinkumware core that the
  SCE `<math.h>` inlines `sinf`/`cosf` into (inference from the Dinkumware library design; the
  name itself is verified).
* `malloc` has 16 call sites and `free` 23, against 5 sites for the direct/flexible memory calls.
  Inference: the engine runs its own allocators on memory obtained from
  `sceKernelAllocateDirectMemory`/`sceKernelMapDirectMemory` (`corelib/memory/memory-ps4.cpp`).
* Each `libSceGnmDriver` import is called from its own small set of functions (194 sites in 194
  functions). `SCE_LIBVERSION` lists 19 `libSceGnm` and 4 `libSceGpuAddress` objects linked
  statically. Inference: the static Gnm layer builds command buffers in place and only these
  thin wrappers cross into the driver, so most rendering work never touches an import.
* Eight libraries are in `DT_NEEDED` but contribute no symbol: `libSceAudioIn`, `libSceNpCommon`,
  `libSceNpTus`, `libSceNpParty`, `libSceNpScoreRanking`, `libSceGameCustomDataDialog`,
  `libSceVideoRecording`, `libScePngEnc`. All stubs are `_stub_weak` (verified in
  `SCE_LIBVERSION`); nothing needs replacing for these.
* `libScePosix` and `libSceCoredump` are import *libraries* without a `DT_NEEDED` module of
  their own. General SDK knowledge: `libScePosix` is exported by `libkernel.prx`.
* Two imported functions have no recorded direct call site: `__cxa_pure_virtual` (referenced
  only from vtables) and `__tls_get_addr`.

## Statically linked SCE code that the eboot exports (verified)

The image exports 29 functions under library `t1ps4`, all in TU 1593 (`0xcdff70..0xce5a60`).
All 29 hash-match `sceLibSecure*` names: `sceLibSecureInit`, `Destroy`, `AddCipher`,
`RemoveCipher`, `AddHash`, `RemoveHash`, `Random`, `CryptographyEncrypt`, `Decrypt`,
`GenerateKey`, `GetBlockSize`, `GetKeySize`, `GetContextSize`, `SetContext`, `ResetContext`,
`DeleteContext`, `MessagePadding`, `MessagePaddingSize`, `MessageUnpadding`, `HashMessage`,
`HashHmac`, `HashAddMessage`, `HashGetDigest`, `HashGetDigestSize`, `HashGetBlockSize`,
`HashGetContextSize`, `HashSetContext`, `HashResetContext`, `HashDeleteContext`.
`SCE_LIBVERSION` confirms static `libSceSecure` (15 objects), `libSceHmac`, `libSceSha1`,
`libSceMd5`. Callers sit next to `ndlib/net` code (`sub_09ac310` passes flags `0x10108` and a
0x5000-byte block to `sceLibSecureInit`). Windows replacement (inference): BCrypt or any
small crypto library, once the cipher/hash selection is read from the callers.

## Per-library detail

### libSceGnmDriver

* **Purpose (general SDK knowledge):** GPU driver entry points of the Gnm graphics API: command-buffer submission/flip, shader binding packets, draw/dispatch packet writers, compute queues, debug markers, validation, Razor GPU capture hooks.
* **Use in this image (verified):** 94 imported functions, 94 named by NID hash, 0 unresolved; 194 direct call/tail-call sites in 194 functions.
* **Windows replacement (inference):** A new render backend (D3D12 or Vulkan). Not a call-for-call shim: the imports only *finish* command buffers that the statically linked libSceGnm/Gnmx-style code fills with raw PM4 packets, so the port must replace the renderer above this layer (ndgi) and recompile/translate all shaders (PSSL bytecode) and GNF textures.
* **Functions** (call sites in parentheses): `sceGnmDispatchDirect` (8), `sceGnmDrawIndex` (8), `sceGnmSetVgtControl` (8), `sceGnmSetCsShaderWithModifier` (6), `sceGnmDispatchIndirect` (4), `sceGnmDispatchIndirectOnMec` (4), `sceGnmDrawIndexAuto` (4), `sceGnmDrawIndexIndirect` (4), `sceGnmDrawIndexIndirectCountMulti` (4), `sceGnmDrawIndexIndirectMulti` (4), `sceGnmDrawIndexMultiInstanced` (4), `sceGnmDrawIndexOffset` (4), `sceGnmDrawIndirect` (4), `sceGnmDrawIndirectCountMulti` (4), `sceGnmDrawIndirectMulti` (4), `sceGnmDrawOpaqueAuto` (4), `sceGnmInsertPopMarker` (4), `sceGnmInsertPushColorMarker` (4), `sceGnmInsertPushMarker` (4), `sceGnmInsertSetColorMarker` (4), `sceGnmInsertSetMarker` (4), `sceGnmInsertThreadTraceMarker` (4), `sceGnmSetHsShader` (4), `sceGnmDispatchInitDefaultHardwareState` (2), `sceGnmDrawInitDefaultHardwareState350` (2), `sceGnmDrawInitToDefaultContextState400` (2), `sceGnmInsertDingDongMarker` (2), `sceGnmInsertWaitFlipDone` (2), `sceGnmResetVgtControl` (2), `sceGnmSetEmbeddedPsShader` (2), `sceGnmSetEmbeddedVsShader` (2), `sceGnmSetEsShader` (2), `sceGnmSetGsShader` (2), `sceGnmSetLsShader` (2), `sceGnmSetPsShader350` (2), `sceGnmSetVsShader` (2), `sceGnmUpdateGsShader` (2), `sceGnmUpdateHsShader` (2), `sceGnmUpdatePsShader350` (2), `sceGnmUpdateVsShader` (2), `sceGnmAddEqEvent` (1), `sceGnmAreSubmitsAllowed` (1), `sceGnmBeginWorkload` (1), `sceGnmCreateWorkloadStream` (1), `sceGnmDebugHardwareStatus` (1), `sceGnmDeleteEqEvent` (1), `sceGnmDestroyWorkloadStream` (1), `sceGnmDingDong` (1), `sceGnmDingDongForWorkload` (1), `sceGnmDisableMipStatsReport` (1), `sceGnmDriverCaptureInProgress` (1), `sceGnmDriverTraceInProgress` (1), `sceGnmDriverTriggerCapture` (1), `sceGnmEndWorkload` (1), `sceGnmFlushGarlic` (1), `sceGnmGetEqEventType` (1), `sceGnmGetEqTimeStamp` (1), `sceGnmGetGpuBlockStatus` (1), `sceGnmGetGpuInfoStatus` (1), `sceGnmGetLastWaitedAddress` (1), `sceGnmGetNumTcaUnits` (1), `sceGnmGetOffChipTessellationBufferSize` (1), `sceGnmGetProtectionFaultTimeStamp` (1), `sceGnmGetShaderProgramBaseAddress` (1), `sceGnmGetShaderStatus` (1), `sceGnmGetTheTessellationFactorRingBufferBaseAddress` (1), `sceGnmIsUserPaEnabled` (1), `sceGnmLogicalCuIndexToPhysicalCuIndex` (1), `sceGnmLogicalCuMaskToPhysicalCuMask` (1), `sceGnmMapComputeQueue` (1), `sceGnmMapComputeQueueWithPriority` (1), `sceGnmRequestFlipAndSubmitDone` (1), `sceGnmRequestFlipAndSubmitDoneForWorkload` (1), `sceGnmRequestMipStatsReportAndReset` (1), `sceGnmSetGsRingSizes` (1), `sceGnmSetWaveLimitMultipliers` (1), `sceGnmSetupMipStatsReport` (1), `sceGnmSubmitAndFlipCommandBuffers` (1), `sceGnmSubmitAndFlipCommandBuffersForWorkload` (1), `sceGnmSubmitCommandBuffers` (1), `sceGnmSubmitCommandBuffersForWorkload` (1), `sceGnmSubmitDone` (1), `sceGnmUnmapComputeQueue` (1), `sceGnmValidateDisableDiagnostics` (1), `sceGnmValidateDispatchCommandBuffers` (1), `sceGnmValidateDrawCommandBuffers` (1), `sceGnmValidateGetDiagnosticInfo` (1), `sceGnmValidateGetDiagnostics` (1), `sceGnmValidateGetVersion` (1), `sceGnmValidateOnSubmitEnabled` (1), `sceGnmValidateResetState` (1), `sceGnmValidationRegisterMemoryCheckCallback` (1), `sceRazorCaptureImmediate` (1), `sceRazorIsLoaded` (1)

### libSceVideoOut

* **Purpose (general SDK knowledge):** Display output: open the video port, register scan-out buffers, flip, vblank/flip events, gamma, output mode.
* **Use in this image (verified):** 14 imported functions, 14 named by NID hash, 0 unresolved; 19 direct call/tail-call sites in 7 functions.
* **Windows replacement (inference):** Swap chain + window (DXGI flip-model swap chain or Vulkan WSI), vsync interval instead of flip rate, DXGI gamma/HDR controls.
* **Functions** (call sites in parentheses): `sceVideoOutConfigureOutputMode_` (2), `sceVideoOutGetDeviceCapabilityInfo_` (2), `sceVideoOutModeSetAny_` (2), `sceVideoOutSetFlipRate` (2), `sceVideoOutSubmitFlip` (2), `sceVideoOutAddFlipEvent` (1), `sceVideoOutAdjustColor_` (1), `sceVideoOutColorSettingsSetGamma_` (1), `sceVideoOutGetResolutionStatus` (1), `sceVideoOutIsFlipPending` (1), `sceVideoOutOpen` (1), `sceVideoOutRegisterBuffers` (1), `sceVideoOutSetBufferAttribute` (1), `sceVideoOutUnregisterBuffers` (1)

### libkernel

* **Purpose (general SDK knowledge):** Kernel interface: sceKernel* memory (direct/flexible memory, virtual query), files, event queues, semaphores, time/TSC, module loading, and the scePthread* threading family; also __stack_chk_fail/guard, __error, __tls_get_addr.
* **Use in this image (verified):** 103 imported functions, 103 named by NID hash, 0 unresolved; 3178 direct call/tail-call sites in 2911 functions.
* **Windows replacement (inference):** A platform layer: VirtualAlloc-based reservation/commit for direct+flexible memory, CreateFile/ReadFile (or CRT) for sceKernel file I/O, Win32 threads/SRWLOCK/CONDITION_VARIABLE/CRITICAL_SECTION for scePthread*, an event-queue emulation (IOCP or condvar queue) for equeues, QueryPerformanceCounter/__rdtsc for time, compiler /GS or nothing for the stack protector, native TLS.
* **Functions** (call sites in parentheses): `__stack_chk_fail` (2687), `scePthreadMutexUnlock` (70), `scePthreadMutexLock` (64), `sceKernelUsleep` (19), `sceKernelClose` (14), `sceKernelOpen` (13), `sceKernelUnlink` (12), `sceKernelStat` (11), `sceKernelDeleteEqueue` (10), `__error` (8), `scePthreadMutexDestroy` (8), `scePthreadMutexattrDestroy` (8), `scePthreadSelf` (8), `scePthreadMutexInit` (7), `scePthreadMutexattrInit` (7), `scePthreadMutexattrSettype` (7), `sceKernelIsNeoMode` (6), `sceKernelRead` (6), `scePthreadAttrInit` (6), `scePthreadCreate` (6), `sceKernelCreateEqueue` (5), `sceKernelGetTscFrequency` (5), `sceKernelLseek` (5), `sceKernelReadTsc` (5), `sceKernelWaitEqueue` (5), `sceKernelWrite` (5), `scePthreadAttrDestroy` (5), `scePthreadAttrSetstacksize` (5), `scePthreadEqual` (5), `scePthreadExit` (5), `scePthreadJoin` (5), `scePthreadSetprio` (5), `sceKernelMapDirectMemory` (4), `sceKernelMunmap` (4), `sceKernelRename` (4), `scePthreadCondInit` (4), `scePthreadCondSignal` (4), `sceKernelAddUserEvent` (3), `sceKernelDlsym` (3), `sceKernelGetDirectMemorySize` (3), `sceKernelGetEventData` (3), `sceKernelGetEventFilter` (3), `sceKernelGetEventUserData` (3), `sceKernelGettimeofday` (3), `sceKernelLoadStartModule` (3), `sceKernelTriggerUserEvent` (3), `sceKernelUtimes` (3), `scePthreadAttrSetaffinity` (3), `scePthreadAttrSetdetachstate` (3), `scePthreadAttrSetinheritsched` (3), `scePthreadAttrSetschedparam` (3), `scePthreadCondDestroy` (3), `scePthreadCondTimedwait` (3), `scePthreadGetaffinity` (3), `scePthreadMutexTrylock` (3), `scePthreadSetaffinity` (3), `scePthreadYield` (3), `sceKernelCreateSema` (2), `sceKernelDeleteSema` (2), `sceKernelDeleteUserEvent` (2), `sceKernelFsync` (2), `sceKernelSignalSema` (2), `sceKernelStopUnloadModule` (2), `sceKernelWaitSema` (2), `scePthreadCondBroadcast` (2), `scePthreadCondWait` (2), `scePthreadCondattrDestroy` (2), `scePthreadCondattrInit` (2), `scePthreadGetprio` (2), `scePthreadMutexTimedlock` (2), `scePthreadMutexattrSetprotocol` (2), `scePthreadRwlockInit` (2), `scePthreadRwlockUnlock` (2), `sceKernelAllocateDirectMemory` (1), `sceKernelClockGettime` (1), `sceKernelFstat` (1), `sceKernelFtruncate` (1), `sceKernelGetEventId` (1), `sceKernelGetModuleInfo` (1), `sceKernelGetModuleList` (1), `sceKernelGetProcessTime` (1), `sceKernelGetdirentries` (1), `sceKernelMapFlexibleMemory` (1), `sceKernelMkdir` (1), `sceKernelPollSema` (1), `sceKernelPread` (1), `sceKernelPwrite` (1), `sceKernelReleaseDirectMemory` (1), `sceKernelReleaseFlexibleMemory` (1), `sceKernelRmdir` (1), `sceKernelSetVirtualRangeName` (1), `sceKernelSync` (1), `sceKernelTruncate` (1), `sceKernelVirtualQuery` (1), `scePthreadAttrGet` (1), `scePthreadAttrGetdetachstate` (1), `scePthreadAttrSetschedpolicy` (1), `scePthreadRwlockDestroy` (1), `scePthreadRwlockRdlock` (1), `scePthreadRwlockTryrdlock` (1), `scePthreadRwlockTrywrlock` (1), `scePthreadRwlockWrlock` (1), `__tls_get_addr` (0)

### libSceAjm

* **Purpose (general SDK knowledge):** Audio codec job manager: hardware-accelerated batch decode (ATRAC9 / MP3 / etc.) for the SCREAM sound system.
* **Use in this image (verified):** 11 imported functions, 11 named by NID hash, 0 unresolved; 17 direct call/tail-call sites in 7 functions.
* **Windows replacement (inference):** Software decoders behind the same batch interface (ATRAC9 software decode, MP3 decode), or transcode the audio assets offline to a PC-friendly codec.
* **Functions** (call sites in parentheses): `sceAjmBatchJobControlBufferRa` (3), `sceAjmDecMp3ParseFrame` (2), `sceAjmInstanceDestroy` (2), `sceAjmModuleRegister` (2), `sceAjmModuleUnregister` (2), `sceAjmBatchJobRunSplitBufferRa` (1), `sceAjmBatchStartBuffer` (1), `sceAjmBatchWait` (1), `sceAjmFinalize` (1), `sceAjmInitialize` (1), `sceAjmInstanceCreate` (1)

### libSceFiber

* **Purpose (general SDK knowledge):** User-mode fibers (cooperative context switching) used by the job system.
* **Use in this image (verified):** 9 imported functions, 9 named by NID hash, 0 unresolved; 9 direct call/tail-call sites in 7 functions.
* **Windows replacement (inference):** Win32 fibers (ConvertThreadToFiber/CreateFiber/SwitchToFiber) or a small hand-written context switch; the nine calls map almost one-to-one.
* **Functions** (call sites in parentheses): `_sceFiberInitializeImpl` (1), `sceFiberFinalize` (1), `sceFiberGetInfo` (1), `sceFiberGetSelf` (1), `sceFiberOptParamInitialize` (1), `sceFiberRename` (1), `sceFiberReturnToThread` (1), `sceFiberRun` (1), `sceFiberSwitch` (1)

### libc

* **Purpose (general SDK knowledge):** The title-bundled C/C++ runtime (Dinkumware-based SCE libc): stdio, string, math, time, malloc, C++ ABI guard/atexit helpers, a few std:: throw helpers.
* **Use in this image (verified):** 99 imported functions, 99 named by NID hash, 0 unresolved; 12818 direct call/tail-call sites in 5101 functions.
* **Windows replacement (inference):** MSVC UCRT / libc++ equivalents. Mostly source-level: printf/strlen/etc. recompile directly. Care points: Dinkumware internals called directly because SCE headers inline them (_FSin = sinf/cosf core, _FLog, _Sin, _Stoul/_Stod, _Getpctype) must be mapped back to the standard function they came from; stdio file access goes through FIOS2 on PS4.
* **Functions** (call sites in parentheses): `printf` (1713), `_FSin` (1465), `memset` (1292), `vsnprintf` (1095), `snprintf` (954), `memcpy` (901), `strlen` (505), `__cxa_guard_acquire` (503), `__cxa_guard_release` (503), `sprintf` (498), `__cxa_atexit` (467), `fmodf` (255), `strcmp` (251), `strncpy` (248), `acosf` (240), `atan2f` (233), `perror` (213), `powf` (161), `strcpy` (161), `strcasecmp` (139), `puts` (81), `memmove` (64), `sscanf` (51), `strchr` (49), `asinf` (46), `memcmp` (44), `strstr` (44), `rand` (39), `strncmp` (38), `strcat` (36), `_FLog` (32), `expf` (32), `qsort` (32), `_Stoul` (27), `strtok_r` (24), `free` (23), `tanf` (21), `fwrite` (18), `strtok` (18), `malloc` (16), `strlcat` (16), `strncasecmp` (16), `strncat` (15), `_Stoull` (14), `fprintf` (13), `time` (13), `_Getpctype` (12), `strrchr` (12), `vsprintf` (12), `fclose` (11), `strlcpy` (11), `fopen` (10), `gmtime` (10), `strerror` (8), `atanf` (7), `fseek` (7), `exp2f` (6), `memchr` (6), `strcat_s` (6), `strtod` (6), `_Getptolower` (5), `_Sin` (5), `mktime` (5), `_ZSt13_Syserror_mapi` (4), `exit` (4), `lroundf` (4), `_Stod` (3), `bsearch` (3), `fflush` (3), `vprintf` (3), `atexit` (2), `difftime` (2), `fmod` (2), `fread` (2), `gmtime_s` (2), `localtime` (2), `strcpy_s` (2), `strtol` (2), `_FSinh` (1), `_Getptoupper` (1), `_Stoll` (1), `_ZSt11_Xbad_allocv` (1), `_ZSt14_Xlength_errorPKc` (1), `_ZSt14_Xout_of_rangePKc` (1), `_ZSt15set_new_handlerPFvvE` (1), `__isinff` (1), `_init_env` (1), `atan2` (1), `catchReturnFromMain` (1), `fputs` (1), `ftell` (1), `localeconv` (1), `memalign` (1), `modff` (1), `pow` (1), `putchar` (1), `remove` (1), `strftime` (1), `__cxa_pure_virtual` (0)

### libSceNpManager

* **Purpose (general SDK knowledge):** PlayStation Network account state: sign-in state, NP ID / account ID, PS Plus check, parental control, in-game messages.
* **Use in this image (verified):** 21 imported functions, 21 named by NID hash, 0 unresolved; 42 direct call/tail-call sites in 26 functions.
* **Windows replacement (inference):** Stub or adapter to a PC online-service layer (Steam-like): local profile for offline play, service account for online.
* **Functions** (call sites in parentheses): `sceNpCheckCallback` (9), `sceNpGetNpId` (8), `sceNpDeleteRequest` (4), `sceNpCreateRequest` (3), `sceNpGetAccountIdA` (2), `sceNpAbortRequest` (1), `sceNpCheckNpAvailability` (1), `sceNpCheckPlus` (1), `sceNpGetAccountCountry` (1), `sceNpGetParentalControlInfo` (1), `sceNpGetState` (1), `sceNpInGameMessageAbortHandle` (1), `sceNpInGameMessageCreateHandle` (1), `sceNpInGameMessageInitialize` (1), `sceNpInGameMessagePrepare` (1), `sceNpInGameMessageSendData` (1), `sceNpInGameMessageTerminate` (1), `sceNpNotifyPlusFeature` (1), `sceNpRegisterStateCallback` (1), `sceNpSetContentRestriction` (1), `sceNpUnregisterStateCallback` (1)

### libSceNpSignaling

* **Purpose (general SDK knowledge):** NP peer-to-peer signaling (NAT traversal / connection establishment between players).
* **Use in this image (verified):** 10 imported functions, 10 named by NID hash, 0 unresolved; 22 direct call/tail-call sites in 10 functions.
* **Windows replacement (inference):** Replace with the PC service's P2P/relay networking or plain UDP with a rendezvous server.
* **Functions** (call sites in parentheses): `sceNpSignalingGetConnectionInfo` (5), `sceNpSignalingGetConnectionStatus` (4), `sceNpSignalingTerminateConnection` (4), `sceNpSignalingActivateConnection` (3), `sceNpSignalingCreateContext` (1), `sceNpSignalingDeleteContext` (1), `sceNpSignalingGetConnectionFromNpId` (1), `sceNpSignalingGetPeerNetInfoResult` (1), `sceNpSignalingInitialize` (1), `sceNpSignalingTerminate` (1)

### libSceNpWebApi

* **Purpose (general SDK knowledge):** PSN Web API client (REST requests, push event filters/callbacks) used for sessions, invitations, presence.
* **Use in this image (verified):** 18 imported functions, 18 named by NID hash, 0 unresolved; 22 direct call/tail-call sites in 9 functions.
* **Windows replacement (inference):** Service-layer adapter; no direct Windows equivalent. Offline build: stub returning 'not signed in'.
* **Functions** (call sites in parentheses): `sceNpWebApiCreateContext` (2), `sceNpWebApiCreateHandle` (2), `sceNpWebApiDeleteContext` (2), `sceNpWebApiRegisterExtdPushEventCallback` (2), `sceNpWebApiAbortRequest` (1), `sceNpWebApiCreateExtdPushEventFilter` (1), `sceNpWebApiCreateRequest` (1), `sceNpWebApiCreateServicePushEventFilter` (1), `sceNpWebApiDeleteExtdPushEventFilter` (1), `sceNpWebApiDeleteRequest` (1), `sceNpWebApiDeleteServicePushEventFilter` (1), `sceNpWebApiInitialize` (1), `sceNpWebApiReadData` (1), `sceNpWebApiRegisterServicePushEventCallback` (1), `sceNpWebApiSendRequest2` (1), `sceNpWebApiTerminate` (1), `sceNpWebApiUnregisterExtdPushEventCallback` (1), `sceNpWebApiUtilityParseNpId` (1)

### libScePosix

* **Purpose (general SDK knowledge):** POSIX-named aliases exported by libkernel (pthread_*, socket calls, open/read/write/close, clock_gettime) - used by third-party/portable code in the image.
* **Use in this image (verified):** 39 imported functions, 39 named by NID hash, 0 unresolved; 297 direct call/tail-call sites in 161 functions.
* **Windows replacement (inference):** Same platform layer as libkernel: a thin pthread shim over Win32 primitives and Winsock/CRT for the fd calls.
* **Functions** (call sites in parentheses): `pthread_mutex_unlock` (76), `pthread_mutex_lock` (69), `pthread_mutex_destroy` (24), `pthread_mutex_init` (19), `pthread_mutexattr_init` (18), `pthread_mutexattr_settype` (18), `close` (13), `setsockopt` (9), `clock_gettime` (7), `inet_pton` (4), `lseek` (4), `socket` (4), `accept` (2), `connect` (2), `open` (2), `pthread_join` (2), `select` (2), `bind` (1), `fsync` (1), `getpeername` (1), `getsockopt` (1), `listen` (1), `pthread_attr_init` (1), `pthread_attr_setdetachstate` (1), `pthread_cond_destroy` (1), `pthread_cond_init` (1), `pthread_cond_signal` (1), `pthread_cond_wait` (1), `pthread_condattr_init` (1), `pthread_create` (1), `pthread_self` (1), `read` (1), `recv` (1), `recvfrom` (1), `send` (1), `sendto` (1), `shutdown` (1), `usleep` (1), `write` (1)

### libSceNet

* **Purpose (general SDK knowledge):** BSD-like sockets, epoll, DNS resolver, byte-order helpers, memory pools for the network stack.
* **Use in this image (verified):** 37 imported functions, 37 named by NID hash, 0 unresolved; 287 direct call/tail-call sites in 143 functions.
* **Windows replacement (inference):** Winsock2 (socket/bind/sendto/recvfrom, WSAPoll or select for epoll, getaddrinfo for the resolver, htons/ntohl intrinsics).
* **Functions** (call sites in parentheses): `sceNetErrnoLoc` (51), `sceNetNtohs` (43), `sceNetHtons` (30), `sceNetNtohl` (22), `sceNetHtonl` (17), `sceNetSetsockopt` (14), `sceNetGetsockopt` (12), `sceNetInetNtop` (11), `sceNetHtonll` (10), `sceNetNtohll` (5), `sceNetEpollDestroy` (4), `sceNetInetPton` (4), `sceNetPoolCreate` (4), `sceNetPoolDestroy` (4), `sceNetRecv` (4), `sceNetSend` (4), `sceNetBind` (3), `sceNetConnect` (3), `sceNetEpollControl` (3), `sceNetListen` (3), `sceNetRecvfrom` (3), `sceNetResolverCreate` (3), `sceNetResolverDestroy` (3), `sceNetSendto` (3), `sceNetSocket` (3), `sceNetTerm` (3), `sceNetAccept` (2), `sceNetEpollCreate` (2), `sceNetEpollWait` (2), `sceNetGetsockname` (2), `sceNetInit` (2), `sceNetResolverStartNtoa` (2), `sceNetSocketClose` (2), `sceNetGetpeername` (1), `sceNetResolverStartAton` (1), `sceNetShutdown` (1), `sceNetSocketAbort` (1)

### libSceHttp

* **Purpose (general SDK knowledge):** HTTP client (templates, connections, requests, epoll-based async, URI parse/build, HTTPS callback).
* **Use in this image (verified):** 26 imported functions, 26 named by NID hash, 0 unresolved; 47 direct call/tail-call sites in 10 functions.
* **Windows replacement (inference):** WinHTTP or libcurl.
* **Functions** (call sites in parentheses): `sceHttpUriParse` (12), `sceHttpAddRequestHeader` (5), `sceHttpRemoveRequestHeader` (5), `sceHttpReadData` (2), `sceHttpSendRequest` (2), `sceHttpAbortWaitRequest` (1), `sceHttpCreateConnectionWithURL` (1), `sceHttpCreateEpoll` (1), `sceHttpCreateRequestWithURL` (1), `sceHttpCreateTemplate` (1), `sceHttpDeleteConnection` (1), `sceHttpDeleteRequest` (1), `sceHttpDeleteTemplate` (1), `sceHttpDestroyEpoll` (1), `sceHttpGetAllResponseHeaders` (1), `sceHttpGetResponseContentLength` (1), `sceHttpGetStatusCode` (1), `sceHttpInit` (1), `sceHttpParseResponseHeader` (1), `sceHttpSetEpoll` (1), `sceHttpSetNonblock` (1), `sceHttpTerm` (1), `sceHttpUnsetEpoll` (1), `sceHttpUriBuild` (1), `sceHttpWaitRequest` (1), `sceHttpsSetSslCallback` (1)

### libSceVoice

* **Purpose (general SDK knowledge):** Voice chat ports (microphone in, playback out, port routing, mute/volume).
* **Use in this image (verified):** 15 imported functions, 15 named by NID hash, 0 unresolved; 36 direct call/tail-call sites in 15 functions.
* **Windows replacement (inference):** WASAPI capture/render + an Opus codec, or the PC service's voice API; can be stubbed for single-player.
* **Functions** (call sites in parentheses): `sceVoiceDeletePort` (6), `sceVoiceSetMuteFlag` (6), `sceVoiceCreatePort` (5), `sceVoiceConnectIPortToOPort` (3), `sceVoiceSetVolume` (3), `sceVoiceGetPortInfo` (2), `sceVoiceGetVolume` (2), `sceVoiceWriteToIPort` (2), `sceVoiceEnd` (1), `sceVoiceGetMuteFlag` (1), `sceVoiceInit` (1), `sceVoiceReadFromOPort` (1), `sceVoiceSetMuteFlagAll` (1), `sceVoiceStart` (1), `sceVoiceStop` (1)

### libSceVideodec

* **Purpose (general SDK knowledge):** Hardware H.264 video decoder (movie playback).
* **Use in this image (verified):** 6 imported functions, 6 named by NID hash, 0 unresolved; 7 direct call/tail-call sites in 3 functions.
* **Windows replacement (inference):** Media Foundation / D3D11VA or a software decoder (FFmpeg-class library).
* **Functions** (call sites in parentheses): `sceVideodecFlush` (2), `sceVideodecCreateDecoder` (1), `sceVideodecDecode` (1), `sceVideodecDeleteDecoder` (1), `sceVideodecQueryResourceInfo` (1), `sceVideodecReset` (1)

### libSceSsl

* **Purpose (general SDK knowledge):** TLS library initialisation for libSceHttp.
* **Use in this image (verified):** 2 imported functions, 2 named by NID hash, 0 unresolved; 2 direct call/tail-call sites in 2 functions.
* **Windows replacement (inference):** Covered by WinHTTP/SChannel or libcurl's TLS backend; init/term become no-ops.
* **Functions** (call sites in parentheses): `sceSslInit` (1), `sceSslTerm` (1)

### libSceAudioOut

* **Purpose (general SDK knowledge):** PCM audio output ports.
* **Use in this image (verified):** 6 imported functions, 6 named by NID hash, 0 unresolved; 31 direct call/tail-call sites in 5 functions.
* **Windows replacement (inference):** WASAPI (or XAudio2) output streams; sceAudioOutOutputs maps to a blocking multi-port submit.
* **Functions** (call sites in parentheses): `sceAudioOutClose` (15), `sceAudioOutOpen` (6), `sceAudioOutSetVolume` (5), `sceAudioOutGetPortState` (2), `sceAudioOutOutputs` (2), `sceAudioOutInit` (1)

### libSceSaveDataDialog

* **Purpose (general SDK knowledge):** System UI dialog for save/load/delete and progress bars.
* **Use in this image (verified):** 8 imported functions, 8 named by NID hash, 0 unresolved; 26 direct call/tail-call sites in 11 functions.
* **Windows replacement (inference):** In-game UI or no-op state machine that reports 'finished/OK'.
* **Functions** (call sites in parentheses): `sceSaveDataDialogGetResult` (7), `sceSaveDataDialogOpen` (7), `sceSaveDataDialogProgressBarSetValue` (4), `sceSaveDataDialogClose` (2), `sceSaveDataDialogIsReadyToDisplay` (2), `sceSaveDataDialogUpdateStatus` (2), `sceSaveDataDialogInitialize` (1), `sceSaveDataDialogTerminate` (1)

### libScePlayGo

* **Purpose (general SDK knowledge):** PlayGo chunked install progress (which data chunks are on HDD).
* **Use in this image (verified):** 11 imported functions, 11 named by NID hash, 0 unresolved; 22 direct call/tail-call sites in 10 functions.
* **Windows replacement (inference):** Stub: report every chunk as fully installed.
* **Functions** (call sites in parentheses): `scePlayGoGetEta` (4), `scePlayGoGetProgress` (4), `scePlayGoSetInstallSpeed` (4), `scePlayGoGetLanguageMask` (2), `scePlayGoGetLocus` (2), `scePlayGoGetInstallSpeed` (1), `scePlayGoGetToDoList` (1), `scePlayGoInitialize` (1), `scePlayGoOpen` (1), `scePlayGoPrefetch` (1), `scePlayGoSetLanguageMask` (1)

### libSceNpCommerce

* **Purpose (general SDK knowledge):** PlayStation Store commerce dialog and store icon.
* **Use in this image (verified):** 6 imported functions, 6 named by NID hash, 0 unresolved; 15 direct call/tail-call sites in 6 functions.
* **Windows replacement (inference):** Stub / PC store overlay.
* **Functions** (call sites in parentheses): `sceNpCommerceDialogTerminate` (6), `sceNpCommerceDialogUpdateStatus` (3), `sceNpCommerceDialogInitialize` (2), `sceNpCommerceDialogOpen` (2), `sceNpCommerceHidePsStoreIcon` (1), `sceNpCommerceShowPsStoreIcon` (1)

### libSceNpTrophy

* **Purpose (general SDK knowledge):** Trophy context and unlock.
* **Use in this image (verified):** 7 imported functions, 7 named by NID hash, 0 unresolved; 10 direct call/tail-call sites in 3 functions.
* **Windows replacement (inference):** Achievement adapter or local stub.
* **Functions** (call sites in parentheses): `sceNpTrophyGetTrophyUnlockState` (4), `sceNpTrophyCreateContext` (1), `sceNpTrophyCreateHandle` (1), `sceNpTrophyDestroyContext` (1), `sceNpTrophyDestroyHandle` (1), `sceNpTrophyRegisterContext` (1), `sceNpTrophyUnlockTrophy` (1)

### libScePad

* **Purpose (general SDK knowledge):** DualShock 4 input, vibration, light bar.
* **Use in this image (verified):** 7 imported functions, 7 named by NID hash, 0 unresolved; 9 direct call/tail-call sites in 5 functions.
* **Windows replacement (inference):** XInput / Windows.Gaming.Input / raw HID for DS4; light bar optional.
* **Functions** (call sites in parentheses): `scePadOpen` (2), `scePadSetLightBar` (2), `scePadGetControllerInformation` (1), `scePadInit` (1), `scePadRead` (1), `scePadReadState` (1), `scePadSetVibration` (1)

### libSceSaveData

* **Purpose (general SDK knowledge):** Save-data mount/umount, directory search, params and icon.
* **Use in this image (verified):** 8 imported functions, 8 named by NID hash, 0 unresolved; 8 direct call/tail-call sites in 8 functions.
* **Windows replacement (inference):** Plain files under %USERPROFILE%/Saved Games (mount = pick directory, umount = flush).
* **Functions** (call sites in parentheses): `sceSaveDataDelete` (1), `sceSaveDataDirNameSearch` (1), `sceSaveDataInitialize3` (1), `sceSaveDataMount2` (1), `sceSaveDataSaveIcon` (1), `sceSaveDataSetParam` (1), `sceSaveDataTerminate` (1), `sceSaveDataUmount` (1)

### libSceNpUtility

* **Purpose (general SDK knowledge):** NP lookup (resolve online ID to NP ID).
* **Use in this image (verified):** 5 imported functions, 5 named by NID hash, 0 unresolved; 5 direct call/tail-call sites in 1 functions.
* **Windows replacement (inference):** Service-layer lookup or stub.
* **Functions** (call sites in parentheses): `sceNpLookupCreateRequest` (1), `sceNpLookupCreateTitleCtx` (1), `sceNpLookupDeleteRequest` (1), `sceNpLookupDeleteTitleCtx` (1), `sceNpLookupNpId` (1)

### libSceNpAuth

* **Purpose (general SDK knowledge):** NP authorization code request (OAuth-style token for game servers).
* **Use in this image (verified):** 4 imported functions, 4 named by NID hash, 0 unresolved; 4 direct call/tail-call sites in 2 functions.
* **Windows replacement (inference):** Service-layer token or stub.
* **Functions** (call sites in parentheses): `sceNpAuthAbortRequest` (1), `sceNpAuthCreateRequest` (1), `sceNpAuthDeleteRequest` (1), `sceNpAuthGetAuthorizationCode` (1)

### libSceNetCtl

* **Purpose (general SDK knowledge):** Network connection state / IP info / NAT type.
* **Use in this image (verified):** 4 imported functions, 4 named by NID hash, 0 unresolved; 24 direct call/tail-call sites in 15 functions.
* **Windows replacement (inference):** IP Helper API (GetAdaptersAddresses) or constants.
* **Functions** (call sites in parentheses): `sceNetCtlGetState` (10), `sceNetCtlGetInfo` (6), `sceNetCtlInit` (6), `sceNetCtlGetNatInfo` (2)

### libSceRtc

* **Purpose (general SDK knowledge):** Real-time clock: ticks, date-time conversion, RFC 2822 format, parsing.
* **Use in this image (verified):** 8 imported functions, 8 named by NID hash, 0 unresolved; 24 direct call/tail-call sites in 9 functions.
* **Windows replacement (inference):** GetSystemTimeAsFileTime / std::chrono plus small format/parse helpers.
* **Functions** (call sites in parentheses): `sceRtcGetTime_t` (6), `sceRtcGetCurrentNetworkTick` (4), `sceRtcSetTick` (4), `sceRtcParseDateTime` (3), `sceRtcFormatRFC2822` (2), `sceRtcGetCurrentClockLocalTime` (2), `sceRtcGetCurrentTick` (2), `sceRtcTickAddSeconds` (1)

### libSceMsgDialog

* **Purpose (general SDK knowledge):** System message box / progress dialog.
* **Use in this image (verified):** 4 imported functions, 4 named by NID hash, 0 unresolved; 19 direct call/tail-call sites in 8 functions.
* **Windows replacement (inference):** In-game UI or MessageBox-style state machine.
* **Functions** (call sites in parentheses): `sceMsgDialogTerminate` (8), `sceMsgDialogInitialize` (4), `sceMsgDialogOpen` (4), `sceMsgDialogUpdateStatus` (3)

### libSceUserService

* **Purpose (general SDK knowledge):** Logged-in user enumeration (initial user id).
* **Use in this image (verified):** 2 imported functions, 2 named by NID hash, 0 unresolved; 14 direct call/tail-call sites in 11 functions.
* **Windows replacement (inference):** Constant single local user.
* **Functions** (call sites in parentheses): `sceUserServiceGetInitialUser` (10), `sceUserServiceInitialize` (4)

### libSceInvitationDialog

* **Purpose (general SDK knowledge):** System game-invitation dialog.
* **Use in this image (verified):** 5 imported functions, 5 named by NID hash, 0 unresolved; 11 direct call/tail-call sites in 3 functions.
* **Windows replacement (inference):** Stub / service overlay invite UI.
* **Functions** (call sites in parentheses): `sceInvitationDialogTerminate` (3), `sceInvitationDialogGetResult` (2), `sceInvitationDialogInitialize` (2), `sceInvitationDialogOpen` (2), `sceInvitationDialogUpdateStatus` (2)

### libSceJpegDec

* **Purpose (general SDK knowledge):** JPEG decode.
* **Use in this image (verified):** 5 imported functions, 5 named by NID hash, 0 unresolved; 10 direct call/tail-call sites in 2 functions.
* **Windows replacement (inference):** Any JPEG library (WIC, libjpeg-turbo, stb_image).
* **Functions** (call sites in parentheses): `sceJpegDecCreate` (2), `sceJpegDecDecode` (2), `sceJpegDecDelete` (2), `sceJpegDecParseHeader` (2), `sceJpegDecQueryMemorySize` (2)

### libSceAppContent

* **Purpose (general SDK knowledge):** DLC (additional content) enumeration/mount, app params, download-data space.
* **Use in this image (verified):** 6 imported functions, 6 named by NID hash, 0 unresolved; 8 direct call/tail-call sites in 4 functions.
* **Windows replacement (inference):** Directory scan for installed DLC; constants.
* **Functions** (call sites in parentheses): `sceAppContentAddcontMount` (2), `sceAppContentGetAddcontInfoList` (2), `sceAppContentAddcontEnqueueDownload` (1), `sceAppContentAppParamGetInt` (1), `sceAppContentDownloadDataGetAvailableSpaceKb` (1), `sceAppContentInitialize` (1)

### libSceSystemService

* **Purpose (general SDK knowledge):** System status/events (resume, splash screen, system params such as language).
* **Use in this image (verified):** 4 imported functions, 4 named by NID hash, 0 unresolved; 7 direct call/tail-call sites in 4 functions.
* **Windows replacement (inference):** Window-message pump for focus/suspend; GetUserDefaultUILanguage.
* **Functions** (call sites in parentheses): `sceSystemServiceParamGetInt` (3), `sceSystemServiceHideSplashScreen` (2), `sceSystemServiceGetStatus` (1), `sceSystemServiceReceiveEvent` (1)

### libSceSysmodule

* **Purpose (general SDK knowledge):** Loads optional system modules by numeric id before their APIs are used.
* **Use in this image (verified):** 2 imported functions, 2 named by NID hash, 0 unresolved; 7 direct call/tail-call sites in 4 functions.
* **Windows replacement (inference):** No-op returning success (see bundled-modules.md for the id table found in the image).
* **Functions** (call sites in parentheses): `sceSysmoduleLoadModule` (4), `sceSysmoduleUnloadModule` (3)

### libSceNpSnsFacebookDialog

* **Purpose (general SDK knowledge):** Facebook share dialog.
* **Use in this image (verified):** 5 imported functions, 5 named by NID hash, 0 unresolved; 6 direct call/tail-call sites in 2 functions.
* **Windows replacement (inference):** Remove/stub.
* **Functions** (call sites in parentheses): `sceNpSnsFacebookDialogTerminate` (2), `sceNpSnsFacebookDialogGetResult` (1), `sceNpSnsFacebookDialogInitialize` (1), `sceNpSnsFacebookDialogOpen` (1), `sceNpSnsFacebookDialogUpdateStatus` (1)

### libScePngDec

* **Purpose (general SDK knowledge):** PNG decode.
* **Use in this image (verified):** 5 imported functions, 5 named by NID hash, 0 unresolved; 5 direct call/tail-call sites in 1 functions.
* **Windows replacement (inference):** WIC / libpng / stb_image.
* **Functions** (call sites in parentheses): `scePngDecCreate` (1), `scePngDecDecode` (1), `scePngDecDelete` (1), `scePngDecParseHeader` (1), `scePngDecQueryMemorySize` (1)

### libSceIme

* **Purpose (general SDK knowledge):** Physical keyboard events via the IME keyboard API.
* **Use in this image (verified):** 4 imported functions, 4 named by NID hash, 0 unresolved; 5 direct call/tail-call sites in 1 functions.
* **Windows replacement (inference):** Win32 keyboard messages / raw input.
* **Functions** (call sites in parentheses): `sceImeKeyboardClose` (2), `sceImeKeyboardGetResourceId` (1), `sceImeKeyboardOpen` (1), `sceImeUpdate` (1)

### libSceNpSns

* **Purpose (general SDK knowledge):** Facebook access-token request via PSN.
* **Use in this image (verified):** 4 imported functions, 4 named by NID hash, 0 unresolved; 4 direct call/tail-call sites in 2 functions.
* **Windows replacement (inference):** Remove/stub (feature is obsolete).
* **Functions** (call sites in parentheses): `sceNpSnsFacebookAbortRequest` (1), `sceNpSnsFacebookCreateRequest` (1), `sceNpSnsFacebookDeleteRequest` (1), `sceNpSnsFacebookGetAccessToken` (1)

### libSceMouse

* **Purpose (general SDK knowledge):** USB mouse input (development/debug camera).
* **Use in this image (verified):** 4 imported functions, 4 named by NID hash, 0 unresolved; 4 direct call/tail-call sites in 3 functions.
* **Windows replacement (inference):** Win32 raw input.
* **Functions** (call sites in parentheses): `sceMouseClose` (1), `sceMouseInit` (1), `sceMouseOpen` (1), `sceMouseRead` (1)

### libSceNpProfileDialog

* **Purpose (general SDK knowledge):** System profile-card dialog.
* **Use in this image (verified):** 4 imported functions, 4 named by NID hash, 0 unresolved; 4 direct call/tail-call sites in 1 functions.
* **Windows replacement (inference):** Stub / service overlay.
* **Functions** (call sites in parentheses): `sceNpProfileDialogInitialize` (1), `sceNpProfileDialogOpen` (1), `sceNpProfileDialogTerminate` (1), `sceNpProfileDialogUpdateStatus` (1)

### libSceJpegEnc

* **Purpose (general SDK knowledge):** JPEG encode (photo mode / screenshots).
* **Use in this image (verified):** 4 imported functions, 4 named by NID hash, 0 unresolved; 4 direct call/tail-call sites in 1 functions.
* **Windows replacement (inference):** WIC / libjpeg-turbo / stb_image_write.
* **Functions** (call sites in parentheses): `sceJpegEncCreate` (1), `sceJpegEncDelete` (1), `sceJpegEncEncode` (1), `sceJpegEncQueryMemorySize` (1)

### libSceCommonDialog

* **Purpose (general SDK knowledge):** Common dialog framework initialisation.
* **Use in this image (verified):** 1 imported functions, 1 named by NID hash, 0 unresolved; 1 direct call/tail-call sites in 1 functions.
* **Windows replacement (inference):** No-op.
* **Functions** (call sites in parentheses): `sceCommonDialogInitialize` (1)

### libSceDiscMap

* **Purpose (general SDK knowledge):** Disc-vs-HDD location query for file ranges (used by the I/O scheduler while the game is still installing from disc).
* **Use in this image (verified):** 2 imported functions, 1 named by NID hash, 1 unresolved; 6 direct call/tail-call sites in 5 functions.
* **Windows replacement (inference):** Stub: everything is 'on HDD'.
* **Functions** (call sites in parentheses): `sceDiscMapIsRequestOnHDD` (3), `nid_ioKMruft1ek` (3)

### libSceRemoteplay

* **Purpose (general SDK knowledge):** Remote Play initialisation.
* **Use in this image (verified):** 2 imported functions, 2 named by NID hash, 0 unresolved; 2 direct call/tail-call sites in 2 functions.
* **Windows replacement (inference):** No-op.
* **Functions** (call sites in parentheses): `sceRemoteplayInitialize` (1), `sceRemoteplayTerminate` (1)

### libSceCoredump

* **Purpose (general SDK knowledge):** Registers a crash handler that appends user data to the system core dump.
* **Use in this image (verified):** 2 imported functions, 2 named by NID hash, 0 unresolved; 2 direct call/tail-call sites in 2 functions.
* **Windows replacement (inference):** SetUnhandledExceptionFilter + MiniDumpWriteDump, or no-op.
* **Functions** (call sites in parentheses): `sceCoredumpRegisterCoredumpHandler` (1), `sceCoredumpWriteUserData` (1)
