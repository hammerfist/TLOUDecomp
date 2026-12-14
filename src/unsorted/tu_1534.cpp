// TU 1534, 0xc89b80..0xc89e32 (17 functions), reconstructed by pending7. Path unresolved.
#include "../shared/corelib/job/job-system.h"

// TP-0x88 (slot 0x1513278). Bit 15 distinguishes worker zero from an unset TLS word.
thread_local uint64_t tls_m088;

// @func 0x00c89b80
void sub_0c89b80() { tls_m088 = sub_0c82060(); }

// @func 0x00c89bb0
void sub_0c89bb0() { sub_0c82080(tls_m088); }

// @func 0x00c89bd0
uint64_t sub_0c89bd0() {
    return (tls_m088 & 0x8000) ? (tls_m088 ^ 0x8000) : ~uint64_t(0);
}

// @func 0x00c89c10
void sub_0c89c10(uint64_t index) { sub_0c82390(&tls_m088,index | 0x8000); }

// @func 0x00c89c50
void sub_0c89c50(const char*) { Lock(&g_1aa4780->field_0d50, ~0u); }

// @func 0x00c89c70
void sub_0c89c70() { sub_0c68a10(); Unlock(&g_1aa4780->field_0d50); }

// @func 0x00c89c90
void sub_0c89c90(const char*) { Lock(&g_1aa4780->field_4e70, ~0u); }

// @func 0x00c89cb0
void sub_0c89cb0() { Unlock(&g_1aa4780->field_4e70); }

// @func 0x00c89cd0
void sub_0c89cd0(const char*) { Lock(&g_1aa4780->field_0c10, ~0u); }

// @func 0x00c89cf0
void sub_0c89cf0() { Unlock(&g_1aa4780->field_0c10); }

// @func 0x00c89d10
void sub_0c89d10(const char*) { Lock(&g_1aa4780->field_4d90, ~0u); }

// @func 0x00c89d30
void sub_0c89d30() { Unlock(&g_1aa4780->field_4d90); }

// @func 0x00c89d50
void sub_0c89d50(const char*) { Lock(&g_1aa4780->field_4f30, ~0u); }

// @func 0x00c89d70
void sub_0c89d70() { Unlock(&g_1aa4780->field_4f30); }

// @func 0x00c89d90
void sub_0c89d90(const char*) { Lock(&g_1aa4780->field_4ef0, ~0u); }

// @func 0x00c89db0
void sub_0c89db0() { Unlock(&g_1aa4780->field_4ef0); }

// @func 0x00c89dd0
bool sub_0c89dd0(const Unk_Mutex* m) {
    auto* js = g_1aa4780;
    return m == &js->field_0ac0 || m == &js->field_4f30 || m == &js->field_0d50 ||
           m == &js->field_4d90 || m == &js->field_0c10 || m == &js->field_4e70 ||
           m == &js->field_4ef0;
}
