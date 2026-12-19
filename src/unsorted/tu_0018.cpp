#include "unk/process.h"
#include "unk/msg.h"
#include "unk/assert.h"
#include <string.h>
#include <strings.h>
// Asset table views inferred from the three array strides and filters.
namespace Scan18 {
struct List18 { const U32* data; I32 count; };
struct Rules18 { List18 wide,medium,narrow; };
struct Asset18 { U32 id,count; U64 pad; Rules18** rules; };
struct Table18 { U64 pad; I32 count; U32 pad2; U32* keys; Asset18** values; };
struct Registry18 { U8 pad[128]; Table18* tables[16]; I32 count; bool flag; };
struct Row18 { Asset18* value; const char* name; int kind; };
bool matches18(List18 list,int stride,U32 mode) {
    const U32 key=0x794b37d3;
    auto p=list.data;
    for(int i=0;i<list.count;i++,p+=stride) {
        if(!p[0] && p[1]==key) return true;
        if(mode && p[2]==mode && (p[0]==key || p[1]==key)) return true;
    }
    return false;
}
void sort18(Row18* data,int n) {
    ScopedTempAllocator temp("",0,"");
    auto stack=new int[6*n];
    int depth=0,lo=0,hi=n-1;
    auto swap=[&](int a,int b){auto v=data[a];data[a]=data[b];data[b]=v;};
    for(;;) {
        if(hi-lo<7) {
            for(int i=lo+1;i<=hi;i++) {
                auto pivot=data[i];
                int j=i;
                while(j>0 && strcasecmp(data[j-1].name,pivot.name)>0) {data[j]=data[j-1];--j;}
                data[j]=pivot;
            }
            if(!depth) break;
            hi=stack[--depth];
            lo=stack[--depth];
            continue;
        }
        swap((lo+hi)/2,lo+1);
        if(strcasecmp(data[lo].name,data[hi].name)>0) swap(lo,hi);
        if(strcasecmp(data[lo+1].name,data[hi].name)>0) swap(lo+1,hi);
        if(strcasecmp(data[lo].name,data[lo+1].name)>0) swap(lo,lo+1);
        int i=lo+1,j=hi;
        auto pivot=data[i];
        for(;;) {
            do {++i;} while(i<=j && strcasecmp(data[i].name,pivot.name)<0);
            do {--j;} while(j>=i && strcasecmp(data[j].name,pivot.name)>0);
            if(j<i) break;
            swap(i,j);
        }
        data[lo+1]=data[j];
        data[j]=pivot;
        // The bound is the stack size in bytes (n*24), compared against an entry index, as in the original.
        RECON_ASSERT(depth+2<=n*24,"jstack <= (I32)bufferSize","../../shared/src\\corelib/util/bigsort.h","QuickSort",0x4f);
        if(hi-i+1>=j-lo) {stack[depth++]=i;stack[depth++]=hi;hi=j-1;}
        else {stack[depth++]=lo;stack[depth++]=j-1;lo=i;}
    }
}
}
using namespace Scan18;
extern Registry18 g_1565d98;

// @func 0x0002f7f0
void sub_002f7f0() {} // bare ret

// @func 0x0002f800
bool sub_002f800() {return g_1565d98.flag;}

// @func 0x0002f810
void sub_002f810() {g_1565d98.flag=false;}

// @func 0x0002f820
void sub_002f820(void*) {
    auto& reg=g_1565d98;
    int total=0;
    for(int i=0;i<reg.count;i++) total+=reg.tables[i]->count;
    if(!total) return;
    ScopedTempAllocator temp("",0,"");
    auto rows=new Row18[total];
    int n=0;
    for(int i=0;i<reg.count;i++) {
        auto t=reg.tables[i];
        for(int j=0;j<t->count;j++) {
            if(!t->keys[j]) continue;
            auto asset=t->values[j];
            if(!asset) continue;
            U32 hits=0;
            for(U32 k=0;k<asset->count;k++) {
                auto r=asset->rules[k];
                if(matches18(r->narrow,4,0)||matches18(r->medium,5,2)||matches18(r->wide,7,3)) hits++;
            }
            rows[n++]={asset,"",hits==asset->count?0:hits?1:2};
        }
    }
    // Retail image sorts the blank labels, then releases the scratch storage.
    if(n>=2) sort18(rows,n);
}

// @func 0x000300f0
void sub_00300f0() {} // bare ret
