// TU 1535, 0xc89e40..0xc8a15a (20 functions), reconstructed by pending7. Path unresolved.
#include "unk/corelib-memory.h"
#include "../shared/corelib/system/platform/thread-ps4.h"

// Storage lives in tu_1534.cpp. The allocation slots at 0x15132c0..0x15132e0
// use local-exec TLS in the main image, as when defined in this file.

extern __thread uint64_t tls_m080 __attribute__((tls_model("local-exec"))); // stack

// @func 0x00c89e40
void sub_0c89e40() { tls_m080 = sub_0c82060(); }

// @func 0x00c89e70
void sub_0c89e70() { sub_0c82080(tls_m080); }

// @func 0x00c89e90
Unk_AllocStack* sub_0c89e90() { return (Unk_AllocStack*)sub_0c82380(tls_m080); }

// @func 0x00c89eb0
void sub_0c89eb0(Unk_AllocStack* stack) { sub_0c82390(&tls_m080, (uint64_t)stack); }

extern __thread uint64_t tls_m078 __attribute__((tls_model("local-exec"))); // id

// @func 0x00c89ee0
void sub_0c89ee0() { tls_m078 = sub_0c82060(); }

// @func 0x00c89f10
void sub_0c89f10() { sub_0c82080(tls_m078); }

// @func 0x00c89f30
uint32_t sub_0c89f30() { return (uint32_t)sub_0c82380(tls_m078); }

// @func 0x00c89f50
void sub_0c89f50(uint32_t id) { sub_0c82390(&tls_m078, (uint64_t)id); }

extern __thread uint64_t tls_m070 __attribute__((tls_model("local-exec"))); // file

// @func 0x00c89f80
void sub_0c89f80() { tls_m070 = sub_0c82060(); }

// @func 0x00c89fb0
void sub_0c89fb0() { sub_0c82080(tls_m070); }

// @func 0x00c89fd0
const char* sub_0c89fd0() { return (const char*)sub_0c82380(tls_m070); }

// @func 0x00c89ff0
void sub_0c89ff0(const char* file) { sub_0c82390(&tls_m070, (uint64_t)file); }

extern __thread uint64_t tls_m068 __attribute__((tls_model("local-exec"))); // line

// @func 0x00c8a020
void sub_0c8a020() { tls_m068 = sub_0c82060(); }

// @func 0x00c8a050
void sub_0c8a050() { sub_0c82080(tls_m068); }

// @func 0x00c8a070
uint32_t sub_0c8a070() { return (uint32_t)sub_0c82380(tls_m068); }

// @func 0x00c8a090
void sub_0c8a090(uint32_t line) { sub_0c82390(&tls_m068, (uint64_t)line); }

extern __thread uint64_t tls_m060 __attribute__((tls_model("local-exec"))); // func

// @func 0x00c8a0c0
void sub_0c8a0c0() { tls_m060 = sub_0c82060(); }

// @func 0x00c8a0f0
void sub_0c8a0f0() { sub_0c82080(tls_m060); }

// @func 0x00c8a110
const char* sub_0c8a110() { return (const char*)sub_0c82380(tls_m060); }

// @func 0x00c8a130
void sub_0c8a130(const char* func) { sub_0c82390(&tls_m060, (uint64_t)func); }
