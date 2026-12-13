#pragma once
#include "unk/ndlib-io.h"
#include "unk/startup.h"
#include <ctype.h>
uint32_t StringToStringId(const char*,bool);
namespace Unk_NetConfig {
struct Entry {
    uint32_t key;
    char* value;
};
struct Config {
    char* text;
    uint32_t count;
    Entry* entries;
};
inline char* token(char*& p,char* end) {
    while (p<end && *p && (_Getpctype()[int(*p)]&0x144)) ++p;
    char* first=p;
    while (p<end && *p && !(_Getpctype()[int(*p)]&0x144)) ++p;
    *p++=0;
    return first;
}
}
int sub_09a2b20(Unk_NetConfig::Config*,const char*,const Unk_AllocContext*);
