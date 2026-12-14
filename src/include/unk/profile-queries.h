#pragma once
#include "unk/startup.h"
#include "unk/profiling.h"
#include <stdio.h>
#include <string.h>
struct Unk_GfxDevice;
struct Unk_GfxContext;
void* sub_0b3a610();
int64_t sub_0b3a650();
void* sub_0b43ee0(Unk_GfxDevice*,uint32_t);
void sub_0b2dd70(void*,const char*);
void* sub_0b2d230(void**);
void sub_0b2d1f0(void**,void*);
void sub_0b2d8b0(void**);
uint32_t sub_0b2d5d0(void**);
uint8_t* sub_09b1f00();
void EndQuery(Unk_GfxContext*,void*);
uint64_t sub_0b32ab0(Unk_GfxContext*,const uint64_t*);
extern "C" int strcpy_s(char*,size_t,const char*);

struct ProfileQueryName { const Unk_ProfileCategory* category; const char* name; };
struct ProfileQueryPair {
    void* start;
    void* end;
    uint64_t startTime,endTime;
    bool complete;
    uint8_t pad[7];
    uint64_t frame;
    ProfileQueryName* label;
    uint8_t reserved[16];
};
static_assert(sizeof(ProfileQueryPair)==0x48,"GPU query stride");
struct ProfileQueryList {
    ProfileQueryPair *base,*next,*end;
    uint32_t capacity;
};
struct ProfileComputeRing {
    Unk_ProfileEvent78* base;
    uint64_t capacity,count,next;
};
static inline void initProfilePair(Unk_GfxDevice* device,void** query,unsigned index,
                                  const char* start,const char* end) {
    query[0]=sub_0b43ee0(device,2);
    query[1]=sub_0b43ee0(device,2);
    ((uint8_t*)query)[0x20]=1;
    char a[32],b[32];
    snprintf(a,32,start,index);
    snprintf(b,32,end,index);
    sub_0b2dd70(query,a);
    sub_0b2dd70(query+1,b);
}
void sub_0c84640(const char*,...);
