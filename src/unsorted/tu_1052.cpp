// TU 1052, 0x9ad860..0x9adc6d (10 functions), reconstructed by pending7. Path unresolved.
#include "unk/nd-tu-statics.h"
// @func 0x009ad860 sym=_ZL11sub_09ad860PcmPKcz
// @func 0x009ad920 sym=_ZL11sub_09ad920PKcibS0_z
ND_TU_STATIC_HELPERS(sub_09ad860, sub_09ad920)

#include "unk/nd-command-table.h"
#include <string.h>

struct CommandTable {
    int count;
    struct Entry {
        char name[32];
        Unk_CmdHandler handler;
        void* arg;
        bool flag;
    } entries[128];
    CommandTable() : count(0) {}
};
inline CommandTable& commands() {   // not static: the original reaches the table and its guard through their addresses
    static CommandTable table;
    return table;
}

// @func 0x009ada40
void sub_09ada40(void*,const char* name,Unk_CmdHandler handler,void* arg,bool flag) {
    CommandTable& table=commands();
    if (strlen(name)>31 || table.count>=128) return;
    auto& entry=table.entries[table.count];
    strcpy(entry.name,name);
    entry.handler=handler;
    entry.arg=arg;
    entry.flag=flag;
    ++table.count;
}

// @func 0x009adb00
void sub_09adb00(Unk_16fa920* rec) {
    __atomic_exchange_n(&rec->current,nullptr,__ATOMIC_SEQ_CST);
    rec->data=nullptr;
    rec->index = 0;
    rec->size = 0;
    rec->flag=false;
}
// All four original entry points consist of a single return.

// @func 0x009adb30
void sub_09adb30() {}

// @func 0x009adb40
void sub_09adb40(void*) {}

// @func 0x009adb50
void sub_09adb50(void*) {}

// @func 0x009adb60
void sub_09adb60(void*) {}

// @func 0x009adb70
void sub_09adb70() { commands(); }

// @func 0x009adbb0
void sub_09adbb0() {
    sub_09adb00(&g_16fa920);
    sub_09ada40(&g_16fa920,"help",sub_09adb70,nullptr,true);
}
