// TU 1055, 0x9afed0..0x9b021f (13 functions), reconstructed by pending7. Path unresolved.
#include "unk/nd-tu-statics.h"
// @func 0x009afed0 sym=_ZL11sub_09afed0PcmPKcz
// @func 0x009aff90 sym=_ZL11sub_09aff90PKcibS0_z
ND_TU_STATIC_HELPERS(sub_09afed0, sub_09aff90)

#include "unk/nd-command-table.h"
#include "unk/assert.h"
#include <string.h>


// @func 0x009b00b0
void sub_09b00b0(Unk_1700b30* p,int port,const char* name,void* cb) {
    p->vtable=vt_14ea548+2;
    RECON_ASSERT(!(uintptr_t(p->lock)&15),"IsPointerAligned(this, kAlign16)",
                 ".\\corelib/system/platform/mutex.h","Mutex",71);
    memset(p->lock,0,32);
    p->callback=cb;
    p->name=name;
    sub_0c83080((Unk_SocketData*)p->sockets);
    sub_0c83080((Unk_SocketData*)(p->sockets+16));
    p->port=port;
    p->stop=false;  // +0x68, not the adjacent active byte.
}
// Empty in this build (one ret instruction each).

// @func 0x009b0150
void sub_09b0150() {}

// @func 0x009b0160
void sub_09b0160() {}

// @func 0x009b0170
void sub_09b0170() {}

// @func 0x009b0180
void sub_09b0180() {}

// @func 0x009b0190
void sub_09b0190() {}

// @func 0x009b01a0
void sub_09b01a0(uint32_t,const char*) {}

// @func 0x009b01b0
void sub_09b01b0() {}

// @func 0x009b01c0
bool sub_09b01c0() { return false; }

// @func 0x009b01d0
void sub_09b01d0(Unk_1700b20* cb) { sub_09adb50(cb->data); }

// @func 0x009b01e0
void sub_09b01e0() {
    g_1700b20.vtable=vt_14ea530+2;
    g_1700b20.data=&g_16fa920;
    sub_09b00b0(&g_1700b30,8081,"TCP Session",&g_1700b20);
}
