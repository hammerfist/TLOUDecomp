// TU 1411, 0xc0e010..0xc0ec37 (18 functions), reconstructed by pending7. Path unresolved.
#include "unk/nd-tu-statics.h"
// @func 0x00c0e010 sym=_ZL11sub_0c0e010PcmPKcz
// @func 0x00c0e0d0 sym=_ZL11sub_0c0e0d0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0c0e010, sub_0c0e0d0)

#include "unk/nd-game-dialog.h"
using namespace Dialog1411;

// @func 0x00c0e1f0
void sub_0c0e1f0(void*) { sceCommonDialogInitialize(); }

// @func 0x00c0e200
void sub_0c0e200(void*) {
    if (sceInvitationDialogTerminate()<0) report();
    if (sceNpCommerceDialogTerminate()>=0) report();
}

// @func 0x00c0e250
void sub_0c0e250(void*,void* target) {
    sceNpCommerceDialogUpdateStatus();
    sceNpCommerceDialogTerminate();
    invite(1,target);
}

// @func 0x00c0e3c0
bool sub_0c0e3c0(void*,bool force) {
    if (sceNpCommerceDialogUpdateStatus()!=3 && !force) return false;
    sceNpCommerceDialogTerminate();
    return true;
}

// @func 0x00c0e3f0
void sub_0c0e3f0(void*,void* npid) {
    ScopedTempAllocator temp("",0,"");
    struct {
        Common prefix;
        uint64_t size;
        int mode, user;
        uint8_t id[20], reserved[44];
    } p = {};
    p.prefix.init();
    p.size = sizeof(p);
    p.mode = 1;
    p.user = sub_09a6dd0();
    __builtin_memcpy(p.id,npid,20);
    sceNpProfileDialogInitialize();
    if (sceNpProfileDialogOpen(&p)) {
        report();
        return;
    }
    do sub_0c823f0(30); while (sceNpProfileDialogUpdateStatus()!=3);
    sceNpProfileDialogTerminate();
}

// @func 0x00c0e4e0
bool sub_0c0e4e0(void*,void* item,bool single) {
    sceNpCommerceDialogUpdateStatus();
    sceNpCommerceDialogTerminate();
    Commerce p = {};
    p.prefix.init();
    p.size = sizeof(p);
    p.user = sub_09a6dd0();
    p.mode = single ? 1 : 3;
    p.product = ((uint32_t*)sub_09b0ec0(g_1524a70.field_00))[3];
    p.items = &item;
    p.count = 1;
    return open(p);
}

// @func 0x00c0e5f0
bool sub_0c0e5f0(void*) {
    Commerce p = {};
    p.prefix.init();
    p.size = sizeof(p);
    p.user = sub_09a6dd0();
    p.mode = 5;
    p.flag = 1;
    return open(p);
}

// @func 0x00c0e6d0
bool sub_0c0e6d0(void*) { return message(0); }

// @func 0x00c0e7b0
bool sub_0c0e7b0(void*,bool force) { return closeMessage(force); }

// @func 0x00c0e7e0
bool sub_0c0e7e0(void*) { return message(-1); }

// @func 0x00c0e8e0
void sub_0c0e8e0(void*) { sceMsgDialogTerminate(); }

// @func 0x00c0e8f0
bool sub_0c0e8f0(void*) { return message(1); }

// @func 0x00c0e9d0
bool sub_0c0e9d0(void*,bool force) { return closeMessage(force); }

// @func 0x00c0ea00
bool sub_0c0ea00(void*) { return message(2); }

// @func 0x00c0eae0
bool sub_0c0eae0(void*,bool force) { return closeMessage(force); }

// @func 0x00c0eb10
void sub_0c0eb10(void*) { invite(2,nullptr); }
