// Provisional declarations shared by the reconstructed program-startup path.
//
// Everything in this header is a placeholder recovered from disassembly of
// eboot.elf (image base 0).  Naming rules (docs/WORKFLOW.md):
//   sub_XXXXXXX  function not yet named          g_XXXXXXX  global not yet named
//   Unk_...      provisional type                field_NN   member at offset 0xNN
// A real-looking identifier is used only where the image itself supplies it
// (assert text, NID hash); the evidence is quoted next to each such name.
//
// Owner of this file: recon-a (startup pilot).  Later agents should move the
// declarations into per-subsystem headers as the owning TUs are reconstructed.
#ifndef UNK_STARTUP_H
#define UNK_STARTUP_H

#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>

// ---------------------------------------------------------------------------
// Assertion plumbing
// ---------------------------------------------------------------------------

// Merged into the shared header (handler/formatter types, getters, RECON_ASSERT*).
// Installed values at startup: handler sub_083a780, formatter sub_083a600.
#include "unk/assert.h"

typedef void (*Unk_VoidFn)(void);

// ---------------------------------------------------------------------------
// Provisional types
// ---------------------------------------------------------------------------

// 4-byte value passed by address to the allocator API.  Assert text in
// memory.cpp calls it 'context' and uses 'context.GetValue()', 'kMaxAllocators'
// (0x43) and 'kAllocCustom' (0x2a); the class name itself is not in the image.
struct Unk_AllocContext {
    uint32_t field_00; // +0x00  context id
};

struct Unk_Allocator;
struct Unk_Allocator_vtbl {
    void *slot_00[9];                                             // +0x00 .. +0x40
    void *(*slot_48)(Unk_Allocator *self, uint32_t a1, uint32_t a2, const char *a3,
                     uint32_t a4, const char *a5);                // +0x48  (see sub_0c812c0)
    void *slot_50[9];                                             // +0x50 .. +0x90
    uint32_t (*slot_98)(Unk_Allocator *self);                     // +0x98  (see sub_0010730)
};
struct Unk_Allocator {
    const Unk_Allocator_vtbl *vtbl; // +0x00
};

// Object passed to MakeThreadSafe (sub_0c7e4c0).  'm_isThreadSafe' is the
// member name quoted by the assert in that function.
struct Unk_c7e4c0_this {
    uint8_t  pad_00[0x10];
    uint64_t field_10;       // +0x10  exchanged with 0 (xchg)
    uint8_t  pad_18[0x18];
    uint8_t  m_isThreadSafe; // +0x30  name from assert text '!m_isThreadSafe'
};

// Per-thread allocator stack.  'AllocStack', 'm_allocatorStackSize' and
// 'kMaxAllocatorStackDepth' (0x2e) come from assert text in PushAllocator.
struct Unk_AllocStackEntry { // 0x28 bytes
    Unk_Allocator *field_00; // +0x00
    const char    *field_08; // +0x08  PushAllocator arg 2
    int32_t        field_10; // +0x10  PushAllocator arg 3
    uint32_t       pad_14;
    const char    *field_18; // +0x18  PushAllocator arg 4
    uint32_t       field_20; // +0x20  context id
    uint32_t       pad_24;
};
struct Unk_AllocStack {
    Unk_AllocStackEntry field_000[0x2e]; // +0x000 .. +0x730
    uint32_t            m_allocatorStackSize; // +0x730  name from assert text
    uint8_t             pad_734[0x4c];        // +0x734  size 0x780: element stride of the pool g_1b5e380 (recon-e); contents unknown
};

// Memory-map table entry (0x20 bytes, table terminated by field_00 == 0).
struct Unk_MemoryMapEntry {
    uint32_t field_00; // +0x00  allocation id
    uint32_t field_04; // +0x04  (not read by the startup code)
    uint64_t field_08; // +0x08  size in bytes
    uint64_t field_10; // +0x10  (not read by the startup code)
    uint64_t field_18; // +0x18  (not read by the startup code)
};

// Entry of the table filled by RegisterSysModuleConfig (0x30 bytes).
struct Unk_SysModuleConfigEntry {
    char     field_00[0x20]; // +0x00  strcpy destination
    void    *field_20;       // +0x20
    uint64_t field_28;       // +0x28  never written (copied uninitialised)
};

// Product-config object; nine of them live 0x1d0 bytes apart in .data.
struct Unk_ProductConfig {
    uint8_t pad_000[0x1c8];
    uint8_t field_1c8; // +0x1c8  bit 0 tested; assert text: 'pProdCfg->IsMediaBluRay()'
    uint8_t pad_1c9[7];
};

// Job descriptor handed to sub_0c6ad30 (callee multiplies the count by 0x40).
// INFERRED: 64-byte alignment, from the 'and rsp, -0x40' in every function that
// builds one on its stack.
struct alignas(64) Unk_JobDesc {
    void   (*field_00)(uint64_t); // +0x00  entry point
    uint64_t field_08;            // +0x08  argument (arrives in rdi)
    uint64_t field_10[5];         // +0x10 .. +0x30  zeroed by all callers seen
    uint64_t field_38;            // +0x38  0, 0x10 or 0x50 in the callers seen
};
// Job counter (recon-c, job-system.cpp): 0x80-byte element of the counter pool
// allocated by sub_0c6a5e0.  Type name UNRESOLVED ('NotifyCounterUpdate' string).
struct Unk_JobHandle {
    const char *field_00; // +0x00  file of the allocation site
    uint64_t    field_08; // +0x08  line (U32 zero-extended)
    const char *field_10; // +0x10  function of the allocation site
    uint64_t    field_18; // +0x18  rdtsc at allocation
    uint64_t    field_20; // +0x20  value (atomic; polled until 0 by GameLoop)
    uint8_t     pad_28[0x58];
};

// Parameter block for sub_0c695e0 (job-system.cpp), 0x58 bytes.
struct Unk_c695e0_params {
    void    *field_00; // +0x00
    uint64_t field_08; // +0x08
    uint64_t field_10; // +0x10
    uint64_t field_18; // +0x18
    uint64_t field_20; // +0x20
    uint64_t field_28; // +0x28
    uint64_t field_30; // +0x30
    uint64_t field_38; // +0x38
    uint64_t field_40; // +0x40
    uint64_t field_48; // +0x48
    uint64_t field_50; // +0x50
};

// Output object used by sub_0c84a70 (msg.cpp).
struct Unk_MsgOutput;
struct Unk_MsgOutput_vtbl {
    // Slot roles refined by recon-e from msg.cpp (TU 1523) and the null output's
    // vtable 0x14f4f90 (+0x50..+0x78 hold further, unanalysed slots).
    void *slot_00[2];                                                              // +0x00 D1, +0x08 D0
    void (*slot_10)(Unk_MsgOutput *self);                                          // +0x10 called on registration (sub_0c84490)
    const char *(*slot_18)(Unk_MsgOutput *self);                                   // +0x18 INFERRED name ("NULL" for the null output)
    void *slot_20[2];                                                              // +0x20, +0x28
    void (*slot_30)(Unk_MsgOutput *self, const char *fmt, va_list args, const char *prefix); // +0x30
    void *slot_38;                                                                 // +0x38
    void (*slot_40)(Unk_MsgOutput *self, const float *rgba);                       // +0x40 INFERRED set colour (4 floats 0..1)
    void (*slot_48)(Unk_MsgOutput *self, int a1);                                  // +0x48 message kind: 1 error, 3 warning, 0 normal
};
struct Unk_MsgOutput {
    const Unk_MsgOutput_vtbl *vtbl; // +0x00
};

// Three (pointer, length) pairs built by sub_0671be0.
struct Unk_671be0_bufs {
    void    *field_00; // +0x00
    uint32_t field_08; // +0x08
    uint32_t pad_0c;
    void    *field_10; // +0x10
    uint32_t field_18; // +0x18
    uint32_t pad_1c;
    void    *field_20; // +0x20
    uint32_t field_28; // +0x28
    uint32_t pad_2c;
};

// Filled by sub_0c6acc0; only the byte at +0x38 is read by the startup path.
struct alignas(64) Unk_c6acc0_out {
    uint8_t pad_00[0x38];
    union {
        int8_t   field_38;   // +0x38  low byte, tested for sign (bit 7)
        uint32_t m_flags;    // +0x38  whole word, read for bit 6 [V 0xa9d1a5]
    };
    uint8_t pad_3c[4];
};
// Size 0x40: submit-queue.cpp's Add (0xb500a0) reserves exactly 0x80 bytes of stack, 0x40 of them for this block.

struct Unk_1524a70_18;   // unk/process.h (clock.cpp reads it)
struct Unk_1524a70_20;   // unk/process.h
class Unk_GameIface;      // unk/level.h (recon-level): polymorphic object, slots +0x38, +0x88, +0x90
struct Unk_LevelMgr;      // unk/level.h (recon-level)
class Unk_StringCache;    // unk/ndlib-util.h
class Unk_FileSystem;     // unk/ndlib-io.h (file-system-fios2.cpp)
struct Unk_1524a70 {
    Unk_GameIface *field_00;  // +0x00  game interface object (calls through [[g_1524a70]+N]; recon-level)
    uint8_t pad_08[8];
    uint8_t *field_10;        // +0x10  byte +0x32 gates blood-mask effects flagged +0x15 (blood-mask-util.cpp 0x43694) [V] (o55-weap-1)
    Unk_1524a70_18 *field_18; // +0x18  frame-timing block (clock.cpp, TU 1211; recon-proc)
    Unk_1524a70_20 *field_20; // +0x20  byte +0x17 read by clock.cpp
    Unk_FileSystem *field_28; // +0x28  engine file system (g_1743038; unk/ndlib-io.h; recon-io)
    struct Unk_Prefetcher *field_30; // +0x30  prefetcher (PrefetchFile self; render-3 [V 0xb6e442])
    uint8_t pad_38[8];
    struct Unk_LoadRegistry *field_40; // +0x40  want-load registry (common-drawscript-init.cpp, sub_0794650)
    Unk_LevelMgr    *field_48; // +0x48  level manager (level-mgr.cpp, TU 776; recon-level)
    Unk_StringCache *field_50; // +0x50  string cache used for level names (want-load.cpp; recon-level)
    uint8_t pad_58[0x68];
    int32_t field_c0; // +0xc0  printed as %d in the anim stream path (anim-streaming.cpp 0x9b8b32; o55-ndanim-20)
    int32_t field_c4; // +0xc4  -1 by default (nd-config.cpp)
    int32_t field_c8; // +0xc8  build number, written by main
    uint8_t pad_cc[0x14];
    void   *field_e0; // +0xe0  set to &sub_0002a80 by GameInit

    // Configuration record (shared/src/ndlib/nd-config.cpp): the game builds one and passes it
    // to Initialize, which copies it into g_1524a70.
    Unk_1524a70();    // 0x9b35d0: all zero, field_c4 = -1
};
static_assert(sizeof(Unk_1524a70) == 0xe8, "Unk_1524a70 size");

struct Unk_153d930 {
    uint8_t pad_00[0x15];
    uint8_t field_15; // +0x15  set when 'noredis' is on the command line
};

// Target of the pointer stored at g_156a488.
struct Unk_156a488_target {
    uint8_t     pad_0000[0x2e9b];
    uint8_t     field_2e9b; // +0x2e9b
    uint8_t     pad_2e9c[0x2ed0 - 0x2e9c];
    int32_t     field_2ed0; // +0x2ed0 [V] id matched against the table entries of tu_0431.cpp (0x405808) (o55-weap-1)
    uint8_t     pad_2ed4[0x2f58 - 0x2ed4];
    const char *field_2f58; // +0x2f58  printed with %s
    uint8_t     pad_2f60[0x33e0 - 0x2f60];
    int32_t     field_33e0; // +0x33e0 [V] blood-mask effects enabled when non-zero (blood-mask-util.cpp 0x434f2) (o55-weap-1)
    uint8_t     pad_33e4[3];
    uint8_t     field_33e7; // +0x33e7
};

// Target of the pointer stored at g_156a480.
struct Unk_156a480_target {
    uint8_t  pad_000[0x38];
    int64_t  field_38;  // +0x38 [V] tick count read by the TU 586 timer helpers (tu_0586.cpp 0x5d20b8) (o55-weap-1)
    uint8_t  pad_040[0x18];
    int32_t  field_58;  // +0x58 [V] frame counter (process-pickup.cpp 0x2d877f; game-ai.h sub_020c9f0) (o55-gint-2)
    uint8_t  pad_05c[0xa0 - 0x5c];
    int32_t  field_a0;  // +0xa0 [V] frame counter stamped at spawn, compared after (shell-casing.cpp 0x699af8, 0x69a1a2) (o55-weap-1)
    uint8_t  pad_0a4[0x130 - 0xa4];
    uint32_t field_130; // +0x130
    uint8_t  pad_134[0x11c];
    int32_t  field_250; // +0x250 [V] frame counter compared against stored frames (net-interactable-manager.cpp)
};

struct Unk_15181c0;  // sys-module config blob in .data (contents not analysed)
struct Unk_1568970;
struct Unk_177f750;
struct Unk_1b5e380;
struct Unk_MsgChannelObj; // objects registered per message channel by sub_0671be0

// ---------------------------------------------------------------------------
// Globals
// ---------------------------------------------------------------------------

// crt
extern Unk_VoidFn        g_1555e38[];  // .bss start; DT_PREINIT_ARRAY/DT_INIT_ARRAY/DT_FINI_ARRAY all point here with size 0
extern Unk_VoidFn *const g_1512ef8;    // relro slot holding 0x1555e38 (array end bound used by _init)
extern Unk_VoidFn        g_1555e18[];  // last constructor slot (list runs down to the -1 sentinel at 0x1554408)
extern Unk_VoidFn        g_1555e30[];  // first destructor slot (0 in this image), preceded by -1 at 0x1555e28
extern uint8_t           g_1520458;    // _fini 'already run' flag

// rodata
extern const int32_t g_108e120; // build number constant (2863488)

// data / bss
extern Unk_1524a70 g_1524a70;
extern uint8_t     g_1524a60;
extern Unk_153d930 g_153d930;
typedef void (*Unk_RandomHook)(uint32_t value);  // called with the seed in edi (verified at 0xc6f8ed)
extern Unk_RandomHook g_153d918;         // hook called by sub_0c6f8e0, set by sub_0c6fc70
extern uint64_t    g_153d958;            // sceKernelGetTscFrequency() result
extern Unk_MsgChannelObj g_153d948;
extern Unk_15181c0 g_15181c0;
extern Unk_ProductConfig g_1518570, g_1518740, g_1518910, g_1518ae0, g_1518cb0,
                         g_1518e80, g_1519050, g_1519220, g_15193f0;
extern Unk_MemoryMapEntry g_151a4f0[];  // .data
extern Unk_MemoryMapEntry g_14a58c0[];  // .data.rel.ro
extern Unk_MemoryMapEntry g_14a6b80[];  // .data.rel.ro

extern uint32_t g_1555f10;
extern uint64_t g_1556118;
extern Unk_c7e4c0_this g_15650f0;
extern Unk_1568970 g_1568970;
extern Unk_156a480_target *g_156a480;
extern Unk_156a488_target *g_156a488;
extern char     g_16018a0[0x40];         // 'redisuser' argument (asserted < 64 chars)
extern Unk_MsgChannelObj g_16018e0;
extern Unk_MsgChannelObj g_1601900, g_1601920, g_1601940, g_1601960, g_1601980,
                         g_16019a0, g_16019c0, g_16019e0, g_1601a00, g_1601a20,
                         g_1601a40, g_1601a60, g_1601a80, g_1601aa0, g_1601ac0,
                         g_1601ae0, g_1601b00, g_1601b20, g_1601b40, g_1601b60,
                         g_1601b80;      // 0x20 bytes apart
extern uint8_t  g_1601b90[0x1800];
extern uint8_t  g_1603390[0x1800];
extern uint8_t  g_1604b90[0x4000];
extern char     g_164ab40[2][0x400];     // per-recursion-level message buffers
extern char     g_164b340[0x100];
extern char     g_164b440[0x100];
extern char     g_164b540[0x100];
extern char     g_164b640[0x100];
extern const char *g_164b740;
extern const char *g_164b748;
extern const char *g_164b750;
extern const char *g_164b758;
extern int32_t  g_164b760;
extern uint32_t g_1700ba0;               // number of registered product configs
extern Unk_ProductConfig *g_1700bb0[];
extern uint64_t g_17151f8;
extern uint8_t  g_1715200;
extern uint64_t g_1715208;
extern uint8_t  g_1715210, g_1715212, g_1715220;
extern bool     g_1715211;   // returned with mov al [V 0x9b32f0]
extern uint8_t  g_17152a0, g_17152a1, g_17152a3, g_17152a4, g_17152a5,
                g_17152a6, g_17152a7, g_17152a8, g_17152a9;
// Cross-thread flag: 0x9b33b0 re-reads it after storing g_17152a3 and on every pass of its wait
// loop, before the first sleep as well (no value forwarded from the earlier test) [V].
extern volatile uint8_t g_17152a2;
extern Unk_177f750 g_177f750;
extern uint8_t  g_17aaa20, g_17aaa21;
extern uint8_t  g_19734d0;
extern uint32_t g_1aa4910[5];            // generator state written by sub_0c6f8e0
extern Unk_SysModuleConfigEntry g_1aa9d90[10];
extern uint32_t g_numSysModuleConfigs;   // 0x1aa9f70; name from assert text in RegisterSysModuleConfig
extern Unk_MemoryMapEntry *g_pMemoryMap; // 0x1ae6138; name from assert text in SetMemoryMap
extern Unk_Allocator *g_1ae6150[];       // allocator table indexed by context id (also reached via relro slot 0x1512c28)
extern Unk_1b5e380 g_1b5e380;
// g_1b76620 (per-channel output objects) and g_1b766f8 (channel-remap hook): statics of msg.cpp.
extern char     g_1b76710[];             // 'realuser' argument (asserted < kMaxRealUserNameLength = 0x20)
extern uint64_t g_1b76778;
// g_1b76780 (assert recursion depth), g_1b76788, g_1b76790, g_1b76798: statics of tu_1528.cpp.

// Thread-local variables, addressed as fs:[0] + (negative offset from a relro slot).
extern __thread uint64_t tls_m0a8;     // tp-0xa8, offset slot 0x15132b0
extern __thread uint64_t tls_m0a0;     // tp-0xa0, offset slot 0x1513280
extern __thread uint64_t tls_m098;     // tp-0x98, offset slot 0x15132b8 (current message channel)
extern __thread uint64_t tls_m090;     // tp-0x90, offset slot 0x15132a8 (TU 1530 accessors)
extern __thread uint64_t tls_m0b0;     // tp-0xb0, offset slot 0x15132a0 (TU 1391 per-thread DoutJob data, recon-util)

// ---------------------------------------------------------------------------
// Functions reconstructed by the startup pilot
// ---------------------------------------------------------------------------

extern "C" void _start(void *args, void (*exitFn)(void)); // 0x06d1e10
extern "C" void _init(void);                              // 0x0000020
extern "C" void _fini(void);                              // 0x1085b30
int main(int argc, char **argv);                          // 0x0010d40

void sub_0010730(void);                                   // 0x0010730
void sub_00108b0(uint32_t);                               // 0x00108b0 (empty Unk_RandomHook)
int  SystemConfig(int aArgc, char **aArgv);               // 0x00108c0
int  SystemInit(int argc, char **argv);                   // 0x0010a60
int  GameInit(void);                                      // 0x000db90
bool sub_000ddb0(void);                                   // 0x000ddb0
int  GameLoop(void);                                      // 0x0007370
int  GameClose(void);                                     // 0x00778d0
void sub_00098e0(void);                                   // 0x00098e0
void sub_0041340(void);                                   // 0x0041340
Unk_MemoryMapEntry *sub_02f5d20(void);                    // 0x02f5d20
Unk_MemoryMapEntry *sub_02f5e30(void);                    // 0x02f5e30
Unk_MemoryMapEntry *sub_02f5f40(void);                    // 0x02f5f40
void sub_0671be0(void);                                   // 0x0671be0
void sub_0671e00(void);                                   // 0x0671e00
void InitExceptionHandler(void);                          // 0x083a430
const char *sub_083a600(const char *fmt, ...);            // 0x083a600
void sub_083a6f0(char *buf, int size, const char *expr, const char *msg, const char *func,
                 const char *file, int line, const char *built); // 0x083a6f0
int  sub_083a780(const char *expr, const char *file, const char *func, const char *built,
                 int line, const char *msg);              // 0x083a780
void sub_09af240(const char *a0, const char *a1, const char *a2); // 0x09af240
void RegisterProductConfig(Unk_ProductConfig *pProdCfg);  // 0x09b15b0
void sub_09b3220(void);                                   // 0x09b3220
bool sub_09b32f0(void);                                   // 0x09b32f0
void sub_0c6f8e0(uint32_t seed);                          // 0x0c6f8e0
void sub_0c6fc70(Unk_RandomHook fn);                          // 0x0c6fc70
void SetMemoryMap(Unk_MemoryMapEntry *map);               // 0x0c7cc60
uint64_t sub_0c7d010(uint32_t id);                        // 0x0c7d010
Unk_Allocator *sub_0c7d170(const Unk_AllocContext *context); // 0x0c7d170
void RegisterAllocator(const Unk_AllocContext *context, Unk_Allocator *allocator); // 0x0c7d650
void InitializeThreadAllocStack(void);                    // 0x0c7db70
// Two overloads (memory.cpp, both with assert function name 'PushAllocator'); the
// trailing arguments are stored in the AllocStack entry as file / line / func.
void PushAllocator(const Unk_AllocContext *context, const char *file, int line, const char *func); // 0x0c7dd30
void PushAllocator(Unk_Allocator *allocator, const char *file, int line, const char *func);       // 0x0c7de90
Unk_Allocator *PopAllocator(void);                        // 0x0c7e170
void MakeThreadSafe(Unk_c7e4c0_this *self);               // 0x0c7e4c0
void RegisterSysModuleConfig(const char *name, void *config); // 0x0c7f820
void *sub_0c812c0(uint64_t size, const Unk_AllocContext *context, uint32_t align); // 0x0c812c0
void sub_0c82020(void);                                   // 0x0c82020
void sub_0c82070(void);                                   // 0x0c82070
void InitializeNetwork(void);                             // 0x0c83c60
void sub_0c84570(void);                                   // 0x0c84570
void sub_0c84610(uint32_t channel);                       // 0x0c84610
void sub_0c84a70(const char *fmt, ...);                   // 0x0c84a70
void sub_0c86a70(void);                                   // 0x0c86a70
void sub_0c86aa0(Unk_FormatHook hook);                    // 0x0c86aa0
void sub_0c86ab0(Unk_AssertHandler handler);              // 0x0c86ab0
void sub_0c86ac0(void *value);                            // 0x0c86ac0
Unk_FormatHook sub_0c86ad0(void);                         // 0x0c86ad0
Unk_AssertHandler sub_0c86ae0(void);                      // 0x0c86ae0
void *sub_0c86af0(void);                                  // 0x0c86af0
int32_t sub_0c86b00(void);                                // 0x0c86b00
void sub_0c86b20(void);                                   // 0x0c86b20
void sub_0c86b40(void);                                   // 0x0c86b40
char *sub_0c86b50(const char *path, char *out, size_t outSize); // 0x0c86b50
uint64_t sub_0c86c80(void);                               // 0x0c86c80
void sub_0c86ca0(uint64_t value);                         // 0x0c86ca0

// ---------------------------------------------------------------------------
// Callees that are NOT reconstructed yet (signatures are what the call sites
// show; every one of them is UNRESOLVED beyond register usage)
// ---------------------------------------------------------------------------

int  GameConfig(int argc, char **argv);   // 0x00000c0 (9222 bytes) - name from main's 'GameConfig() returned failure!'
bool sub_0002a80(struct Unk_Region*);               // 0x0002a80 - only its address is taken
void FrameSpawnerJob(uint64_t);               // 0x0007280 - job entry
void sub_0008420(int argc, char **argv);  // 0x0008420 - common-allocator.cpp
void sub_000bf00(uint64_t);               // 0x000bf00 - job entry
void sub_000c880(uint64_t);               // 0x000c880 - job entry
void sub_000db10(uint64_t);               // 0x000db10 - job entry
void sub_0077680(uint64_t);               // 0x0077680 - job entry
void sub_069f840(void *a0);               // 0x069f840
void sub_0790e80(void);                   // 0x0790e80
int  sub_08399f0(void *a0);               // 0x08399f0 - coredump handler (exception-handling-ps4.cpp)
void sub_09ade50(const char *a0, const char *a1, uint64_t a2, uint64_t a3); // 0x09ade50 - mail.cpp
void sub_09ae6e0(const char *a0, uint32_t a1, uint64_t a2);                 // 0x09ae6e0 - mail.cpp
void sub_09af050(void);                   // 0x09af050 - mail.cpp
void *sub_09b1a60(uint64_t a0);           // 0x09b1a60
void sub_09b1f40(void *a0);               // 0x09b1f40
void sub_0a30870(Unk_1568970 *a0, uint32_t a1); // 0x0a30870
bool sub_0a86c60(Unk_177f750 *a0);        // 0x0a86c60 (render-6: was void; returns true [V 0xa86e6c])
void *sub_0b3a610(void);                  // 0x0b3a610
void sub_0bedad0(Unk_671be0_bufs *a0);    // 0x0bedad0
int  sub_0c695e0(Unk_c695e0_params *a0);  // 0x0c695e0 - job-system.cpp (always returns 0; callers ignore it)
void sub_0c6a0f0(void);                   // 0x0c6a0f0 - job-system.cpp
bool sub_0c6acc0(Unk_c6acc0_out *out);    // 0x0c6acc0 - job-system.cpp
void sub_0c6ad30(Unk_JobDesc *descs, uint64_t count, Unk_JobHandle **outHandle,
                 const char *a3, uint32_t a4, const char *a5,
                 uint32_t a6, uint64_t a7); // 0x0c6ad30 - job-system.cpp ('RegisterJobArray' string nearby)
void sub_0c6af50(void (*fn)(uint64_t), void *arg, uint64_t a2,
                 const char *a3, uint32_t a4, const char *a5); // 0x0c6af50 - job-system.cpp
void sub_0c6b090(Unk_JobHandle *handle, int64_t a1, uint32_t a2); // 0x0c6b090 - job-system.cpp (a1: 64-bit target value, recon-c)
void InitializeScopedTempAllocSystem(void *mem, uint64_t memSize, uint64_t numBlocks); // 0x0c79850 - scoped-temp-allocator.cpp (name: assert text; numBlocks is 64-bit, recon-mem)
char *sub_0c84080(const char *src, char *dst, size_t n); // 0x0c84080 - tu_1521.cpp: bounded copy, always terminated
char *sub_0c840c0(const char *src);                     // 0x0c840c0 - tu_1521.cpp: sub_0c84080 into the static buffer g_1b764b0
uint64_t sub_0c7a680(Unk_MemoryMapEntry *map, uint32_t id); // 0x0c7a680 - memory-map.cpp
void sub_0c7a6c0(Unk_MemoryMapEntry *map, const Unk_AllocContext *context, uint64_t expectedSize,
                 uint64_t padding); // 0x0c7a6c0 - memory-map.cpp (assert text names it 'ValidateContext')
Unk_AllocStack *sub_0c7d750(Unk_1b5e380 *a0); // 0x0c7d750 - memory.cpp
void sub_0c7ff10(int argc, char **argv, const char *name, uint32_t a3, uint32_t a4); // 0x0c7ff10 - memory-ps4.cpp
void sub_0c80490(void);                   // 0x0c80490
uint64_t sub_0c82060(void);               // 0x0c82060 - thread-ps4.cpp (returns 0)
void sub_0c82080(uint64_t value);         // 0x0c82080 - thread-ps4.cpp (empty)
uint64_t sub_0c82380(uint64_t value);     // 0x0c82380 - thread-ps4.cpp (returns its argument)
void sub_0c82390(uint64_t *slot, uint64_t value); // 0x0c82390 - thread-ps4.cpp (*slot = value)
void sub_0c823f0(uint32_t ms);            // 0x0c823f0 - thread-ps4.cpp (sceKernelUsleep(ms * 1000))
void sub_0c84490(uint32_t channel, Unk_MsgChannelObj *obj); // 0x0c84490 - msg.cpp
void sub_0c844c0(Unk_671be0_bufs *a0);    // 0x0c844c0 - msg.cpp
Unk_AllocStack *sub_0c89e90(void);        // 0x0c89e90 - reads a thread-local slot
void sub_0c89eb0(Unk_AllocStack *stack);  // 0x0c89eb0 - writes the same thread-local slot

// ---------------------------------------------------------------------------
// Imports (names verified by NID hash unless noted; prototypes are the public
// SDK / libc ones and are INFERRED, the call sites only show register usage)
// ---------------------------------------------------------------------------
extern "C" {
void     _init_env(void *args);                 // libc  NID bzQExy189ZI
void     catchReturnFromMain(int rc);           // libc  NID XKRegsFpEpk
int      sceKernelIsNeoMode(void);              // libkernel NID WslcK1FQcGI (hash checked by recon-a)
size_t   sceKernelGetDirectMemorySize(void);    // libkernel NID pO96TwzOm5E (hash checked by recon-a)
uint64_t sceKernelGetTscFrequency(void);        // libkernel NID 1j3S3n-tTW4 (hash checked by recon-a)
int      sceNetInit(void);                      // libSceNet NID Nlev7Lg8k3A (hash checked by recon-a)
int      sceCoredumpRegisterCoredumpHandler(int (*handler)(void *), size_t stackSize,
                                            void *common); // libSceCoredump NID 8zLSfEfW5AU (hash checked by recon-a)
}

// ---- used by nd-game-info.cpp (TU 1057; appended by o55-ndcore-1) ----
// product-config.cpp (TU 1058): returns the registered record whose name (first bytes)
// equals the code; asserts 'No product configuration specified...' otherwise (function
// name in that assert: 'GetProductConfig', not recorded here; TU 1058 owns it).
Unk_ProductConfig *sub_09b1620(const char *productCode);  // 0x09b1620
bool sub_0c86d70(void);                   // 0x0c86d70 (TU 1531: `xor eax,eax; ret`; return type INFERRED)
extern uint8_t g_1524d10[];               // .data; byte +0xe4 cleared by sub_09b1110 (same form as nd-game-object.cpp)
extern uint8_t g_1524a48[];               // .data flags; byte +0 gates the pad light-bar close in nd-frame-state.cpp (same form as nd-script-funcs.cpp)

// common/audio/vox.cpp (TU 16), declared by o55-greg-1 for region.cpp (TU 834).  Roles [I].
int32_t sub_0022ec0(uint32_t id);          // vox line of an id (> 0 when known)
bool    IsVoxLineInBank(int32_t line);     // 0x22f90 [curated string-evidence name]

// Appended by render-47 (gamelib/render/dev/dmenu-render.cpp).  TU 1388 (src/unsorted/tu_1388.cpp):
// clears the output of message channel 3, 4 or 5.
void sub_0bedd20(uint32_t channel);   // 0xbedd20
// TU 1384 (no path): called on the object at Unk_Background +0x150 with a 32-bit argument; the first
// checks the object's type id (virtual +0x10, 0x45a928c6) [V 0xbeb0c0], the second starts with
// MsgSetThreadChannel(arg) [V 0xbeb3bc].  Roles UNRESOLVED.
void sub_0beb0b0(void* pObj, uint32_t a);   // 0xbeb0b0
void sub_0beb3b0(void* pObj, uint32_t a);   // 0xbeb3b0

// gamelib/util/exception-handling-ps4.cpp (TU 852) and the path-less crash-report TU 993 it
// calls (0x96dcb0..0x96ec74: minidump / screenshot report text, 'MINIDUMP CAPTURED: %s').
// Appended by o55-glib-4.  Parameter types of the TU 993 functions are [I] from register widths
// (tlou.py abi); roles UNRESOLVED.
void *sub_0839660(uint32_t size);          // 0x839660 'ExceptionAlloc: %d' print, then new[](size, 0x20)
void  sub_0839690(void);                   // 0x839690 crash report under a 0x9b heap allocator
void  sub_0839740(void *a0, uint32_t a1);  // 0x839740 hook stored at 0x1700570 by GameSystemInitInternal
int   sub_096de80(void *a0, uint32_t a1, void *a2, void *a3, void *a4, void *a5,
                  uint32_t a6, void *a7, uint32_t a8, uint32_t a9);   // 0x96de80 (TU 993) [I]
void  sub_096e770(void *a0, void *a1, uint32_t a2, void *a3);        // 0x96e770 (TU 993) [I]
extern uint8_t g_164ab38;                  // .bss byte read by 0x839690 [V]

// ---- render-104: callees and globals of common-drawscript.cpp (TU 4) outside the renderer ----
// None of these functions is reconstructed, except PrepareNewRenderFrame and sub_09b2640
// (frame-params.cpp).  Prototypes from abi and the call sites; roles [I].
struct Unk_GfxContext;       // unk/render.h
struct Unk_WindowContext;    // unk/render.h
struct Unk_CameraManager;    // unk/camera.h
class  CameraControl;        // unk/camera.h
void  sub_0030580(Unk_WindowContext* pWin);             // 0x30580 TU 21: debug text
void  sub_0088a30(uint8_t* p);                          // 0x88a30 TU 91: ages a list of 0x30-byte entries (count +0x600)
void* sub_031c010(void* pMh);                           // 0x31c010 TU 382: *(pMh +0x60) +0x1708
bool  sub_031c080(void* pMh);                           // 0x31c080 TU 382: tail-calls 0x373940 on g_15965c0
void  sub_031c0c0(void* pMh);                           // 0x31c0c0 TU 382: tail-calls 0x373960 on g_15965c0
uint32_t sub_0317300(const void* pMenuHost);            // 0x317300 menuhost.cpp: id of the current menu, 0 when none
void  RenderEmblem(Unk_GfxContext* pCtx, void* pEmblem);   // 0x37f640 emblem-manager.cpp [N assert function]
void* sub_04ab1a0(void);                                // 0x4ab1a0 player.cpp: returns 0
void  sub_04f6bc0(uint8_t* p, Unk_WindowContext* pWin);  // 0x4f6bc0 player-stat-manager.cpp, empty (so are the next three)
void  sub_04f6bd0(uint8_t* p, Unk_WindowContext* pWin);  // 0x4f6bd0
void  sub_04f6be0(uint8_t* p, Unk_WindowContext* pWin);  // 0x4f6be0
void  sub_04f6bf0(uint8_t* p, Unk_WindowContext* pWin);  // 0x4f6bf0
CameraControl* sub_0748420(Unk_CameraManager* pMgr, bool b);   // 0x748420 camera-manager.cpp: a camera of the list at +0xc8 or NULL
void  sub_0939580(int32_t frame);                       // 0x939580 cloth.cpp
void* PrepareNewRenderFrame(int64_t frameNumber);       // 0x9b1a60 frame-params.cpp (sub_09b1a60 above is the old name)
void  sub_09b2640(void);                                // 0x9b2640 frame-params.cpp
extern uint8_t g_156efa0[];           // object of sub_0088a30
extern uint8_t g_1a926b0[];           // TU 1413 object (water animation channels)
extern uint8_t g_17aaa22;             // 1 while RenderFrameJob runs [V 0xe601, 0xef6d]
extern Unk_JobHandle* g_17150b0;      // render job counter, created by sub_000ef90; owner UNRESOLVED
// ---- end render-104 ----

#endif // UNK_STARTUP_H
