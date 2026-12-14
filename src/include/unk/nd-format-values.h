#pragma once
#include "unk/render.h"
#include "unk/bound-frame.h"
#include "unk/corelib-memory.h"
#include "unk/ndphys.h"
#include <stdio.h>
class Process;
Process* sub_0a6c2d0(const RigidBody*);
extern char g_16e4570[64];

namespace Format1010 {
struct Buffer {
    char* base;
    int capacity,used,flags;
    Buffer(int mode,int size=192) : capacity(size),used(0),flags(mode) {
        Unk_AllocContext c;
        c.field_00=68;
        base=(char*)sub_0c811e0(size,&c);
    }
    template<typename... Args> void append(const char* fmt,Args... args) {
        int n=snprintf(base+used,capacity-used,fmt,args...);
        if (n>0) used=n<capacity-used ? used+n : capacity-1;
    }
    const char* number(float value,bool rotation=false) {
        const char* spec=flags&2 ? "% 16.8f" : (rotation || (flags&4)) ? "% 6.3f" : "% 10.5f";
        snprintf(g_16e4570,64,spec,value);
        return g_16e4570;
    }
    void components(const float* v,int n,bool rotation=false) {
        for (int i=0;i<n;++i) append(i==n-1 ? "%s" : "%s ",number(v[i],rotation));
    }
    void locator(const Locator& loc) {
        components((const float*)&loc.m_pos,3);
        append("] r:[");
        components((const float*)&loc.m_rot,4,true);
        append("] }");
    }
};
}
