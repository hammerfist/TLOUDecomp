#pragma once
#include "unk/process.h"
#include "unk/hashtable.h"
#include "unk/assert.h"
#include <string.h>
extern "C" char* strerror(int);
template<class T> static T& at729(const void* p,U32 offset) {
    return *(T*)((U8*)p+offset);
}
extern U8 g_154b154,g_1b88284;
void sub_0d62f80(const char*,...);
const U8* sub_0d1bb70(const void*);

struct Bank729;
struct SizeKey729 {
    I32 size;
    U64 address;
    bool operator==(const SizeKey729& k) const { return size==k.size && address==k.address; }
    bool operator<(const SizeKey729& k) const { return size!=k.size ? size<k.size : address<k.address; }
};
template<class K> struct BankNode729 {
    K key;
    Bank729* bank;
    BankNode729 *parent,*left,*right;
    I32 priority;
};
using SizeNode729=BankNode729<SizeKey729>;
using AddrNode729=BankNode729<U64>;
struct HashValue729 { U32 a,b; };
using Hash729=Unk_HashTable<U32,HashValue729>;
using NameNode729=BankNode729<const char*>;
struct Bank729 {
    U64 references[16];
    void* handle;
    void* memory;
    U32 size,length;
    U32 id;
    U16 field_9c;
    U8 kind,state;
    char name[128];
    SizeNode729 bySize;
    NameNode729 byName;
    AddrNode729 addr;
};
struct BankManager729 {
    bool ready;
    U8 pad[7];
    void* hooks[12];
    void* pool;
    U32 poolSize,pad74;
    void* aux;
    U32 auxSize,pad84;
    Bank729* banks;
    U32 tableSize,count;
    void* memory;
    U32 capacity,pada4;
    void* freeStart;
    U32 remaining,reserved;
    Bank729* active;
    U8 pad_c0[0xf0];
    bool request;
    bool field_1b1,field_1b2;
    bool pending;
    U8 field_1b4;
    bool held,releasing;
    U8 optionA,optionB;
    U8 pad_1b9[3];
    U32 field_1bc;
    void* field_1c0;
    I32 error;
    I32 ioResult;
    U64 bits[5][64];
    NameNode729* names;
    SizeNode729* roots[3];
    AddrNode729* addressRoot;
    U64 cursor;
    char name[128];
    Hash729 table;
    I32 entries,peak;
};
static_assert(sizeof(Bank729)==0x1b8 && sizeof(BankManager729)==0xcd0,"bank layout");
struct Info729 {
    void* memory;
    void* handle;
    U32 size,loaded,references,status;
    char name[128];
};
struct Stats729 {
    void* pool;
    void* freeStart;
    U32 offset,totals[3],remaining,aligned,used,unused,count;
};
struct Config729 {
    void* hooks[12];
    U32 count,poolSize,auxSize,entries,flags;
};
void* sub_0d10920(void*);
void sub_0d37d40();
void sub_0d37d50();
I32 sub_0d10f80(void*);
I32 sub_0d11020(void*,I16,char*);   // Both callers test EAX, not AL.
void sub_0d10d30(void*,bool);
U32 sub_0be8610(U32,const char*,bool);
I32 sub_0d10e80(void*);
I32 sub_0d21420();
void sub_0c823f0(U32);
void sub_072f490(BankManager729*);
void sub_072fee0(BankManager729*);

void* sub_0d21500();
void sub_0d211c0(void*,void*,void*);
