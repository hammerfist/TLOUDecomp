// TU 1024, 0x995670..0x9961ce, 14 functions. No source path string.
// Catalog inferred from product labels and WebApi commerce requests.
#include <stdio.h>
#include <string.h>
#include "unk/nd-tu-statics.h"
#include "unk/net-tu1024.h"

using namespace Unk_Catalog;

// @func 0x00995670 sym=_ZL11sub_0995670PcmPKcz
// @func 0x00995730 sym=_ZL11sub_0995730PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0995670, sub_0995730)

// @func 0x00995850
void sub_0995850(State* s)
{
    s->idle=true;
    s->count=0;
    s->hasPrice=false;
}

// @func 0x00995870
void sub_0995870(State*) {} // ret

// @func 0x00995880
int sub_0995880(State* s)
{
    if (!s->idle) return -1;
    memset(s->items,0,sizeof(s->items));
    return 0;
}

// @func 0x009958b0
int sub_09958b0(Unk_1520b80* self,void* item,int)
{
    auto* s=(State*)self;
    s->pending=true;
    if (sub_0c0e4e0(g_1a926a8,item,true)) s->idle=false;
    return 0;
}

// @func 0x009958e0
int sub_09958e0(Unk_1520b80* self)
{
    auto* s=(State*)self;
    if (!s->idle && s->pending && sub_0c0e3c0(g_1a926a8,false)) s->idle=true;
    return 0;
}

// @func 0x00995920
int sub_0995920(void* self)
{
    auto* s=(State*)self;
    if (!sub_09b32f0() && !s->idle) sub_09958e0((Unk_1520b80*)self);
    sub_09b32f0();
    sub_0c0e3c0(g_1a926a8,true);
    sub_0995990(self);
    s->idle=true;
    return 0;
}

// @func 0x00995990
int sub_0995990(void* self)
{
    auto* s=(State*)self;
    begin();
    for (I32 i=0;i<s->count;++i) {
        Item& item=s->items[i];
        delete[] item.image; item.image=nullptr;
        delete[] item.label; item.label=nullptr;
        delete[] item.name; item.name=nullptr;
        delete[] item.extra; item.extra=nullptr;
        delete[] item.price; item.price=nullptr;
    }
    s->count=0;
    s->ready=false;
    PopAllocator();
    return 0;
}

// @func 0x00995a80
I32 sub_0995a80(void* self,const U8* region)
{
    auto* s=(State*)self;
    begin();
    s->ready=false;
    char hit=1;
    I32 progress=0;
    bool standalone=(((U8*)productConfig(g_1524a70.field_00))[0x1cc]&8)!=0;
    const char* base=standalone?"upgrades6-leftbehind":s->mode==1?"upgrades7":"extras7";
    const char* suffix=*region=='J'?"-jp":*region=='H'?"-as":*region=='E'?"-eu":"";
    char file[64],path[256],url[512];
    sprintf(file,"%s%s.ps4.txt.crypt",base,suffix);
    sprintf(path,"%s/%s",sub_0809680(&g_1647420),file);
    auto* info=Unk_GetNdNetInfo();
    auto host=(*(const char*(***)(void*))info)[13](info);
    sprintf(url,"http://%s.s3.amazonaws.com/t1/upgrades/%s",host,file);
    I32 result=0;
    if ((I32)(uintptr_t)sub_0991aa0(path,url,sub_0997a20(),&hit,&progress)>0) {
        Unk_FileStat stat;
        result=-1;
        if (g_1743038.sub_0a488c0(path,&stat)<=0) {
            char* bytes=new char[stat.field_00];
            I32 handle;
            if (g_1743038.sub_0a489b0(path,&handle,0,0)<=0) {
                int64_t n;
                result=g_1743038.sub_0a48c00(handle,bytes,stat.field_00,&n,1,0)>0?-1:0;
                if (!result) s->idle=false;
                g_1743038.sub_0a48ab0(handle);
                if (!result) {
                    const char* ids[8];
                    I32 count=0;
                    const char* delimiters=",\n \t\v\f\r";
                    for (auto* p=strtok(bytes,delimiters);p;p=strtok(nullptr,delimiters)) {
                        ids[count++]=p;
                        if (count==8) {
                            query(ids,count);
                            count=0;
                        }
                    }
                    if (count) query(ids,count);
                }
            }
            delete[] bytes;
        }
    }
    if (!result) s->ready=s->idle=true;
    PopAllocator();
    return result;
}

// @func 0x00995ef0
bool sub_0995ef0()
{
    // The body of query() is written out: the service buffer sits below ids in the frame, so it
    // is this function's own local, not an inlined helper's [V 0x995f23].
    const char* ids[]={"LBONLYMULTIPLAYR","LBSAFULLGAMEMP01","LBSAFULLGAMEMP02"};
    char service[16];
    sprintf(service,"%d",*(I32*)((U8*)productConfig(g_1524a70.field_00)+12));
    return queryCommerce(&g_1a92110,service,3,ids)>=0;
}

// @func 0x00995f60
void Unk_1520b80::sub_0995f60(const char* name,bool flag,const char* label,const char* price,const char* image)
{
    auto* s=(State*)this;
    I32 index=!strcmp(label,"LBONLYMULTIPLAYR")?2:
              !strcmp(label,"LBSAFULLGAMEMP01")?0:
              !strcmp(label,"LBSAFULLGAMEMP02")?1:-1;
    if (index!=-1) {
        s->hasPrice=true;
        strcpy(s->prices[index],price);
        return;
    }
    begin();
    Item& item=s->items[s->count];
    item.image=new char[strlen(image)+1];
    item.label=new char[strlen(label)+1];
    item.name=new char[strlen(name)+1];
    item.price=new char[strlen(price)+1];
    strcpy(item.image,image);
    strcpy(item.label,label);
    strcpy(item.name,name);
    strcpy(item.price,price);
    item.flag=flag;
    ++s->count;
    PopAllocator();
}

// @func 0x00996170
int sub_0996170(Unk_1520b80* self) { return ((State*)self)->count; }

// @func 0x00996180
int sub_0996180(Unk_1520b80* self,int index,void* out)
{
    auto* s=(State*)self;
    if (!s->ready || index>=s->count) return -1;
    auto* item=(Item*)out;
    *item=s->items[index];
    return item->image && item->name ? 0 : -1;
}
