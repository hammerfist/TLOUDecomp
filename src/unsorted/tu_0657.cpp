// TU 657. Nested chunk writer [I]. Header sizes follow the separate
// 4-byte writes at 0x6725a0 and 8-byte fixup at 0x6724b0.
#include <stdint.h>
#include <stddef.h>
#include <stdarg.h>
extern "C" {
    void* fopen(const char*,const char*);
    int fclose(void*);
    int fflush(void*);
    int fseek(void*,long,int);
    size_t fwrite(const void*,size_t,size_t,void*);
    int vsnprintf(char*,size_t,const char*,va_list);
}
struct Unk_672250 {
    uint64_t cursor,end;
    void* file;
    uint64_t stack[32];
    uint32_t depth,first,count;
    uint64_t history[1024];
};
void sub_06724b0(Unk_672250*);
void sub_0672310(Unk_672250*);
void sub_0672650(Unk_672250*);

// @func 0x00672250
void sub_0672250(Unk_672250* p)
{
    p->depth=0;
    p->count=0;
    p->first=0;
    p->cursor=p->end=0;
    p->file=nullptr;
}

// @func 0x00672280
bool sub_0672280(Unk_672250* p,const char* name)
{
    sub_0672310(p);
    p->file=fopen(name,"w+b");
    if (!p->file) return false;
    // Q14: separate assignments give the store order of 0x6722e0 (depth, count, first).
    p->depth=0;
    p->count=0;
    p->first=0;
    p->cursor=p->end=0;
    return true;
}

// @func 0x00672310
void sub_0672310(Unk_672250* p)
{
    if (!p->file) return;
    while (p->depth) sub_06724b0(p);
    fclose(p->file);
    p->file=nullptr;
}

// @func 0x00672360
bool sub_0672360(Unk_672250* p,const char* format,...)
{
    char name[1024];
    va_list ap;
    va_start(ap,format);
    vsnprintf(name,sizeof(name),format,ap);
    va_end(ap);
    return sub_0672280(p,name);
}

// @func 0x006724b0
void sub_06724b0(Unk_672250* p)
{
    if (!p->file || !p->depth || --p->depth>=32) return;
    uint64_t start=p->stack[p->depth];
    fseek(p->file,long(start+4-p->end),2);
    p->cursor=start+12;
    uint64_t length=p->end-p->cursor;
    fwrite(&length,8,1,p->file);
    if (!p->depth) {
        uint32_t next=p->count+1;
        p->count=next>1024?1024:next;
        p->first=(p->first-1)&1023;
        p->history[p->first]=start;
        if (p->file) fflush(p->file);
    }
}

// @func 0x00672590
void sub_0672590(Unk_672250* p)
{
    if (p->file) fflush(p->file);
}

// @func 0x006725a0
void sub_06725a0(Unk_672250* p,uint32_t tag)
{
    if (!p->file) return;
    if (p->depth<32) {
        p->stack[p->depth]=p->end;
        sub_0672650(p);
        fwrite(&tag,4,1,p->file);
        uint32_t zero=0;
        fwrite(&zero,4,1,p->file);
        p->cursor=p->end+=8;
    }
    ++p->depth;
}

// @func 0x00672650
void sub_0672650(Unk_672250* p)
{
    // Q14: end is loaded first and compared with the cursor (0x672659).
    if (p->end!=p->cursor) {
        fseek(p->file,0,2);
        p->cursor=p->end;
    }
}

// @func 0x00672680
void sub_0672680(Unk_672250* p,const void* bytes,uint32_t size)
{
    if (!p->file) return;
    sub_0672650(p);
    if (fwrite(bytes,size,1,p->file)) p->cursor=p->end+=size;
}

// @func 0x006726f0
void sub_06726f0(Unk_672250* p,uint32_t tag,const void* bytes,uint32_t size)
{
    sub_06725a0(p,tag);
    sub_0672680(p,bytes,size);
    sub_06724b0(p);
}
