#pragma once
#include "unk/startup.h"
#include "unk/msg.h"
#include "unk/text.h"
#include "unk/sce-net.h"
#include "unk/ndlib-io.h"
struct Unk_ProductConfig* sub_09b0ec0(Unk_GameIface*) __asm__("_ZN14Unk_NdGameInfo11sub_09b0ec0Ev");
void sub_0c84ff0(uint32_t channel, int kind);
extern "C" {
int sceCommonDialogInitialize();
int sceInvitationDialogGetResult(void*);
int sceInvitationDialogInitialize();
int sceInvitationDialogOpen(const void*);
int sceInvitationDialogUpdateStatus();
int sceInvitationDialogTerminate();
int sceMsgDialogInitialize();
int sceMsgDialogOpen(const void*);
int sceMsgDialogUpdateStatus();
int sceMsgDialogTerminate();
int sceNpCommerceDialogInitialize();
int sceNpCommerceDialogOpen(const void*);
int sceNpCommerceDialogUpdateStatus();
int sceNpCommerceDialogTerminate();
int sceNpProfileDialogInitialize();
int sceNpProfileDialogOpen(const void*);
int sceNpProfileDialogUpdateStatus();
int sceNpProfileDialogTerminate();
}

namespace Dialog1411 {
struct Common {
    uint32_t size;
    uint8_t reserved[40];
    uint32_t magic;
    void init() {
        size = sizeof(*this);
        magic = uint32_t(uintptr_t(this)) + 0xc0d1a109;
    }
};
static_assert(sizeof(Common)==48,"dialog prefix");
struct Commerce {
    Common prefix;
    uint32_t size;
    int32_t user;
    uint32_t mode, product;
    void** items;
    uint32_t count, pad, flag;
    uint8_t reserved[44];
};
static_assert(sizeof(Commerce)==128,"commerce params");

inline void report() {
    sub_0c84ff0(22,1);
    sub_0c84ff0(22,0);
}
inline void invite(int mode,void* target) {
    ScopedTempAllocator temp("",0,"");
    struct Details {
        const char* text;
        void* context;
        uint64_t count;
        void* target;
        uint64_t flag;
        uint8_t reserved[24];
    } details = {};
    struct {
        Common prefix;
        int size, mode, user;
        uint8_t pad[12];
        Details* details;
        uint8_t reserved[64];
    } p = {};
    p.prefix.init();
    p.size = sizeof(p);
    p.mode = mode;
    p.user = -1;
    p.details = &details;
    if (mode==1) {
        details.text = "";
        details.context = (uint8_t*)&g_1a92110+0x4c;
        details.count = 1;
        details.target = target;
        details.flag = 1;
    }
    p.user = sub_09a6dd0();
    sceInvitationDialogInitialize();
    if (sceInvitationDialogOpen(&p)) {
        report();
        return;
    }
    do sub_0c823f0(30); while (sceInvitationDialogUpdateStatus()!=3);
    alignas(8) uint8_t result[56];
    sceInvitationDialogGetResult(result);
    sceInvitationDialogTerminate();
}
inline bool open(Commerce& p) {
    if (sceNpCommerceDialogInitialize()) {
        report();
        return false;
    }
    if (!sceNpCommerceDialogOpen(&p)) return true;
    report();
    sceNpCommerceDialogTerminate();
    return false;
}
inline bool message(int kind) {
    struct {
        Common prefix;
        uint64_t size, mode;
        void* custom;
        void* unused;
        void* system;
        int user;
        uint8_t reserved[44];
    } p = {};
    struct { uint64_t type; const char* text; uint8_t pad[32]; } custom = {};
    uint32_t system[10] = {};
    p.prefix.init();
    p.size = sizeof(p);
    if (kind < 0) {
        p.mode = 1;
        p.custom = &custom;
        custom.text = sub_0be50f0(&g_1a89460,0xa69b05bd);
    } else {
        p.mode = 3;
        p.system = system;
        system[0] = kind;
        p.user = sub_09a6dd0();
    }
    if (!sceMsgDialogInitialize()) {
        if (!sceMsgDialogOpen(&p)) return true;
        sceMsgDialogTerminate();
    }
    report();
    return false;
}
inline bool closeMessage(bool force) {
    if (sceMsgDialogUpdateStatus()!=3 && !force) return false;
    sceMsgDialogTerminate();
    return true;
}
}
