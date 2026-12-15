// TU 938, 0x917ae0..0x919e00. Agent phys8. 25 game adapter and diagnostic functions.
// [I] Havok memory reporting from strings and TU 937 callers. No path string.
// 0x919e00 shared by middleware vtables (0x14f97c0 etc.), omitted.
#include "unk/ndphys.h"
#include "unk/ndlib-memory.h"
#include "unk/ndlib-io.h"
#include "unk/render.h"
#include "unk/msg.h"
#include "../shared/corelib/memory/allocator-heap.h"
#include <stdio.h>
#include <string.h>

void sub_08e2b20(Unk_Havok*);
uint32_t sub_08e4480(char*,uint32_t,uint8_t);
uint32_t sub_09177b0();
int32_t sub_0bacdb0(uint32_t,const char*,float);
extern Unk_HkHeapAllocator g_1c06678;

namespace {
template<class T> inline T& Field(void* base, size_t offset)
{
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(base)+offset);
}
template<class T> inline T& HavokField(size_t offset)
{
    return Field<T>(&g_16982c0,offset);
}
template<class Fn> inline Fn Slot(void* object, size_t offset)
{
    return Field<Fn*>(object,0)[offset/8];
}
struct Cursor {
    uintptr_t cur, end;
    char* Get() const { return (char*)cur; }
    size_t Remaining() const { return end > cur ? end-cur : 0; }
    template<class... T> void Print(const char* fmt, T... args)
    {
        cur += snprintf(Get(),Remaining(),fmt,args...);
    }
};
}

struct Unk_938Heap {
    void** vtable;
    Unk_HkHeapAllocator* heap;
    uint64_t current, peak, cumulative;
    void Account(int32_t n)
    {
        current += n;
        cumulative += n;
        if (current > peak) peak = current;
    }
};

// [V] Unreferenced leaf functions. UNRESOLVED signatures.
// @func 0x00917ae0
int sub_0917ae0() { return 0; }

// @func 0x00917af0
void sub_0917af0() {}

// @func 0x00917b00
void sub_0917b00() {}

// @func 0x00917b10
void sub_0917b10(void* node, uint32_t size, uint32_t, uint32_t tag, bool free, uint32_t, uint32_t, void* data)
{
    if (!free) static_cast<Cursor*>(data)->Print("Mem %p %8u %8u\n",node,size,tag);
}

// @func 0x00917b60
size_t sub_0917b60(void* allocator, char* buffer, size_t capacity)
{
    Cursor out = {(uintptr_t)buffer,(uintptr_t)buffer+capacity};
    VisitAllNodes(&Field<Unk_BigMallocHeap>(allocator,0x50),sub_0917b10,&out);
    return out.cur-(uintptr_t)buffer;
}

// @func 0x00917ba0
void* sub_0917ba0(Unk_938Heap* self, int32_t size)
{
    void* p = self->heap->BlockAlloc(size);
    self->Account(size);
    return p;
}

// @func 0x00917be0
void sub_0917be0(Unk_938Heap* self, void* p, int32_t size)
{
    if (!p) return;   // null blocks are ignored (test rsi; je at 0x917bed)
    self->heap->BlockFree(p,size);
    self->current -= size;
}

// @func 0x00917c10
void sub_0917c10(Unk_938Heap* self, void** blocks, int32_t count, int32_t size)
{
    using Batch = void (*)(Unk_HkHeapAllocator*,void**,int32_t,int32_t);
    Slot<Batch>(self->heap,0x38)(self->heap,blocks,count,size);
    self->Account(count*size);
}

// @func 0x00917c60
void sub_0917c60(Unk_938Heap* self, void** blocks, int32_t count, int32_t size)
{
    using Batch = void (*)(Unk_HkHeapAllocator*,void**,int32_t,int32_t);
    Slot<Batch>(self->heap,0x40)(self->heap,blocks,count,size);
    self->current -= count*size;
}

// @func 0x00917ca0
void sub_0917ca0(Unk_938Heap* self, uint64_t* stats)
{
    stats[1] = self->current;
    stats[2] = self->cumulative;
}

// @func 0x00917cc0
void sub_0917cc0(Unk_938Heap* self)
{
    self->peak = self->current;
    self->cumulative = self->current;
}

// @func 0x00919d70
void sub_0919d70(Unk_938Heap* self) { sub_0e24d90(self); }

// @func 0x00919d80
void sub_0919d80(Unk_938Heap* self) { sub_0e24d90(self); }

// @func 0x00919d90
int32_t sub_0919d90(Unk_938Heap* self, const void* p, int32_t size)
{
    using Size = int32_t (*)(Unk_HkHeapAllocator*,const void*,int32_t);
    return Slot<Size>(self->heap,0x50)(self->heap,p,size);
}

// @func 0x00919da0
void sub_0919da0(void*) {}

// @func 0x00919db0
void sub_0919db0(void* self)
{
    tls_m018->m_pHeap->BlockFree(self,Field<uint16_t>(self,8));
}

// @func 0x00919df0
bool sub_0919df0(void*) { return true; }

// @func 0x00918af0
int32_t sub_0918af0(void*, const char* text, int32_t len)
{
    if (len > 0 && text[len-1]) {
        using Alloc = char* (*)(Unk_HkHeapAllocator*,int32_t*);
        using Free = void (*)(Unk_HkHeapAllocator*,void*,int32_t);
        int32_t size = len+1;
        char* buffer = Slot<Alloc>(&g_1c06678,0x20)(&g_1c06678,&size);
        for (int32_t i = 0; i < len; ++i) buffer[i] = text[i];
        buffer[len] = 0;
        if (size > 0) Slot<Free>(&g_1c06678,0x28)(&g_1c06678,buffer,size&0x3fffffff);
    }
    return len;
}

// @func 0x00918c10
void sub_0918c10() {}

// @func 0x009184b0
uint32_t sub_09184b0(Unk_WindowContext* win, char* buffer, uint32_t size, bool log, uint32_t color,
                     float x, float y, float, float, const char* fmt, ...)
{
    va_list args;
    va_start(args,fmt);
    int result = 0;
    if (buffer) result = vsnprintf(buffer,size,fmt,args);
    else if (log) {
        auto out = sub_0c845c0(0x16);
        out->vtbl->slot_30(out,fmt,args,nullptr);
    } else sub_0bade20(win,color,fmt,args,x,y,0.7f,0.7f);
    va_end(args);
    return result;
}


namespace {
struct Report {
    Unk_WindowContext* win;
    Cursor out;
    bool log;
    char sep;
    template<class... T> void Line(float x, float y, uint32_t color, const char* fmt, T... args)
    {
        out.cur += sub_09184b0(win,out.Get(),out.Remaining(),log,color,x,y,0,0,fmt,args...,sep);
    }
    void Arena(float y, uint32_t color, const char* fmt, const HeapArena* heap)
    {
        uint32_t size = heap->field_18_size;
        uint32_t used = size+(uintptr_t)heap->m_pTop-(uintptr_t)heap->field_08;
        uint32_t peak = heap->field_20;
        Line(50,y,color,fmt,used,peak,peak*100.0f/size,size);
    }
};
}

// @func 0x00917cd0
uint32_t sub_0917cd0(void* heap, Unk_WindowContext* win, int top, char* buffer, uint32_t capacity, bool log)
{
    bool screen = !log && !buffer;
    Report out = {win,{(uintptr_t)buffer,(uintptr_t)buffer+capacity},log,screen ? ' ' : '\n'};
    float y = top;
    auto buckets = Field<Unk_SmallocAllocator*>(heap,8);
    if (buckets) {
        for (int i = 0; i < 512; ++i) sub_09865d0(buckets+i);
        uint32_t total = 0, spare = 0;
        for (int i = 0; i < 512; ++i) {
            auto bucket = buckets+i;
            auto p = sub_09865d0(bucket);
            if (!p) continue;
            uint32_t size = bucket->field_08, perPool = sub_09864e0(bucket);
            uint32_t pools = 0, full = 0, empty = 0, count = 0;
            for (; p; p = sub_09865e0(bucket,p)) {
                ++pools;
                empty += p->field_08 == 0;
                full += p->field_08 == p->field_10;
                count += p->field_08;
            }
            uint32_t used = count*size, bytes = pools*8192, free = bytes-used;
            out.Line(50,y,0xffffffff,"%04X:%3d pools(%3d empty/%3d full)%4d elems %6d B/%6.1f kB/%6.1f kB free (%3d/pool)%c",
                     size,pools,empty,full,count,used,used/1024.f,free/1024.f,perPool);
            if (screen) {
                int left = g_179f820.field_3c+715;
                float width = g_179f820.field_34-735;
                sub_0ac50e0(win,0x64000000,left-1,int(y)+2,left+1+int(bytes/1048576.f*width),int(y)+12);
                float scale = used/1048576.f;
                if (scale > 0) sub_0ac50e0(win,0x64ffc020,left,int(y)+3,left+int(scale*width),int(y)+11);
            }
            total += used;
            spare += free;
            y += 11;
        }
        if (!total && !spare) y += 11;
        out.Line(50,y,0xffffc020,"%51d B/%6.1f kB/%6.1f kB free TOTAL SMALL%c",total,total/1024.f,spare/1024.f);
        y += 22;
    }
    auto single = reinterpret_cast<AllocatorHeap*>(sub_0915c20())->sub_0c7ebb0();
    auto dbl = reinterpret_cast<AllocatorHeap*>(sub_0915c40())->sub_0c7ebb0();
    out.Line(50,y,0xffff00ff,"Single Frame Heap:        %7u B  High Water: %7u B (%5.1f%% / %7u B)%c",0,0,__builtin_nan(""),0);
    out.Line(50,y+11,0xffff0000,"Double Buffer Heap:       %7u B  High Water: %7u B (%5.1f%% / %7u B)%c",0,0,__builtin_nan(""),0);
    y += 22;
    if (HavokField<void*>(0x3b0)) {
        out.Arena(y,0xff007fff,"Phys Single Frame Heap:   %7u B  High Water: %7u B (%5.1f%% / %7u B)%c",single);
        y += 11;
    }
    if (HavokField<void*>(0x3c0))
        out.Arena(y,0xffffff00,"Phys Double Buffer Heap:  %7u B  High Water: %7u B (%5.1f%% / %7u B)%c",dbl);
    return out.out.cur-(uintptr_t)buffer;
}

// @func 0x00918580
uint32_t sub_0918580(char* buffer, uint32_t size)
{
    Unk_WindowContext win(1,nullptr);
    Cursor out = {(uintptr_t)buffer,(uintptr_t)buffer+size};
    out.Print("Havok Memory Report:\n\n");
    out.Print("Last Alloc:     size = %u B, align = %u\n",HavokField<uint32_t>(0x3e8),HavokField<uint32_t>(0x3ec));
    out.Print("Active Context: %s\n",HavokField<uint32_t>(0x40) == 0x1d ? "kAllocPhysics" : "kAllocDebug");
    uint32_t used = sub_09177b0();
    out.Print("Used Memory:    %7u B (%7.3f kB) %s\n",used,used/1024.f,HavokField<bool>(0x88) ? "(OVERFLOWED)" : "");
    if (HavokField<uint32_t>(0x40) == 0x1d) {
        Unk_AllocContext ctx = {0x1d};
        auto p = sub_0c7d170(&ctx);
        if (p) {
            uint32_t s[7];
            memcpy(s,&Field<uint32_t>(p,0x78),sizeof(s));
            out.Print("kAllocPhysics:\n");
            out.Print("  Total Memory:    %7u B (%7.3f kB)\n",s[0],s[0]/1024.f);
            out.Print("  Allocated:       %7u B (%7.3f kB)\n",s[2],s[2]/1024.f);
            out.Print("  Free:            %7u B (%7.3f kB)\n",s[1],s[1]/1024.f);
            out.Print("  Overhead:        %7u B (%7.3f kB)\n",s[3],s[3]/1024.f);
            out.Print("  High Water:      %7u B (%7.3f kB)\n",s[4],s[4]/1024.f);
            out.Print("  Alloc Units:     %u used, %u free\n",s[5],s[6]);
        }
    }
    if (HavokField<void*>(0xd0)) {
        out.Print("Small Memory Allocators:\n");
        out.cur += sub_0917cd0(HavokField<void*>(0xd0),&win,0,out.Get(),out.Remaining(),true);
    }
    if (!HavokField<bool>(0x39)) {
        auto p = HavokField<void*>(0xc0);
        out.Print("\n        Current    Peak StepCurrent StepPeak\n");
        out.Print("Solver        0       0 %11d %8d\n",Field<int>(p,0x510),Field<int>(p,0x50c));
        out.Print("Temp    %7d %7d %11d %8d\n",Field<int>(p,0x520),Field<int>(p,0x518),Field<int>(p,0x524),Field<int>(p,0x51c));
        out.Print("Stack   %7d %7d %11d %8d\n\n",Field<int>(p,0x534),Field<int>(p,0x52c),Field<int>(p,0x538),Field<int>(p,0x530));
    }
    out.cur += sub_08e4480(out.Get(),out.Remaining(),1);
    return out.cur-(uintptr_t)buffer;
}

// @func 0x00918a80
void sub_0918a80()
{
    char buffer[0x4801];
    sub_0918580(buffer,sizeof(buffer));
    buffer[0x4800] = 0;
    for (char* p = buffer;; p += 0xbff) {
        char saved = p[0xbff];
        p[0xbff] = 0;
        unsigned n = strlen(p);
        p[0xbff] = saved;
        if (n <= 0xbfe) break;
    }
}


// @func 0x009198d0
void sub_09198d0(Unk_WindowContext* win, uint32_t used, uint32_t peak, uint32_t size,
                 int y, int labelY, float threshold, float scale, uint32_t color, const char* name)
{
    float inv = 1.f/size;
    int width = int((g_179f820.field_34-40)*scale);
    int left = g_179f820.field_3c+20, right = left+width;
    int top = g_179f820.field_40+y;
    int high = left+int(peak*inv*width), current = left+int(used*inv*width);
    sub_0ac50e0(win,0xff000000,left-1,top-1,right+1,top+9);
    sub_0ac50e0(win,0xff5a5a5a,left,top,high,top+8);
    sub_0ac50e0(win,color,left,top,current,top+8);
    char a[128], b[128], c[128];
    snprintf(a,127,"%s 0x%08X B (%.3f MB)",name ? name : "Havok",used,used/1048576.f);
    a[127] = 0;
    int halfA = uint32_t(sub_0bacdb0(0,a,0.7f))>>1;
    snprintf(b,127,"0x%08X B (%.3f MB)",peak,peak/1048576.f);
    b[127] = 0;
    int halfB = uint32_t(sub_0bacdb0(0,b,0.7f))>>1;
    snprintf(c,127,"%.3f MB",size/1048576.f);
    c[127] = 0;
    int xC = right-sub_0bacdb0(0,c,0.7f);
    int xA = current-halfA, xB = high-halfB;
    if (xA > right-2*halfA) xA = right-2*halfA;
    if (xA < left) xA = left;
    if (xB > right-2*halfB) xB = right-2*halfB;
    if (xB < left) xB = left;
    labelY += g_179f820.field_40+10;
    if (xA+2*halfA < xC && xB+2*halfB < xC)
        sub_0bade40(win,color,"%s",float(xC),float(labelY),0.7f,0.7f,c);
    if (used) sub_0bade40(win,color,"%s",float(xA),float(labelY),0.7f,0.7f,a);
    if (threshold != 0) {
        float x = left+int(threshold*width);
        sub_0ac4e40(win,0xff0000ff,x,top-2,x,top+10);
        x = left+int((threshold*size-307200.f)*inv*width);
        sub_0ac4e40(win,0xffff8000,x,top-2,x,top+10);
    }
}

namespace {
inline void Meter(Unk_WindowContext* win, int x, int bottom, uint32_t capacity, uint32_t peak, uint32_t current, uint32_t color)
{
    int height = capacity*uint32_t(bottom-100)/700000;
    float inv = 1.f/capacity;
    int marker = bottom-int(peak*inv*height);
    sub_0ac50e0(win,0xff000000,x-1,bottom-height-1,x+9,bottom+1);
    sub_0ac50e0(win,color,x-2,marker-1,x+10,marker);
    sub_0ac50e0(win,color,x,bottom-int(current*inv*height),x+8,bottom);
}
}

// @func 0x00918c20
void sub_0918c20(Unk_WindowContext* win)
{
    int height = g_179f820.field_48;
    if (g_1525c90[0x11]) {
        sub_08e2b20(&g_16982c0);
        char buffer[1024];
        sub_08e4480(buffer,1023,0);
        buffer[1023] = 0;
        sub_0c84610(2);
        sub_0c84640(buffer);
        Unk_AllocContext phys = {0x1d}, debug = {0x1f};
        auto peak = Field<uint32_t>(sub_0c7d170(&phys),0x88);
        auto used = Field<uint32_t>(sub_0c7d170(&phys),0x80);
        auto debugPeak = Field<uint32_t>(sub_0c7d170(&debug),0x88);
        auto debugUsed = Field<uint32_t>(sub_0c7d170(&debug),0x80);
        int y = height-144;
        sub_09198d0(win,used,peak,HavokField<uint32_t>(0x48),y,y,HavokField<float>(0x5c),1,0xf000ffff,nullptr);
        y += 36;
        if (HavokField<bool>(0x88)) {
            float scale = float(sub_0c7d010(0x93))/HavokField<uint32_t>(0x48);
            sub_09198d0(win,debugUsed,debugPeak,sub_0c7d010(0x93),y,y,0,scale,0xf00080ff,"HkOverflow");
            y += 36;
        }
        static Unk_HeapBarState state = {20,20,100,0,{0,0},{0,0},0,0,0,0,nullptr,0,1,0,false,0};
        state.m_left = state.m_right = 20;
        state.m_top = y;
        state.m_bgColor = 0xff000000;
        state.m_freeColor[0] = 0xff080808;
        state.m_freeColor[1] = 0xff101010;
        state.m_usedColor[0] = 0xffff8000;
        state.m_usedColor[1] = 0xffb05800;
        state.m_hlFreeColor = 0xff808080;
        state.m_hlUsedColor = 0xff00ffff;
        state.m_numMarkers = 0;
        sub_0aa4b90(win,&Field<Unk_BigMallocHeap>(sub_0c7d170(&phys),0x50),&state);
    }
    if (g_1525c90[0x13]) {
        auto system = HavokField<void*>(0xc0);
        int right = g_179f820.field_44, bottom = height-180;
        float scale = (height-280)/700000.f;
        for (int i = 0; i <= 700000; i += 100000) {
            int y = bottom-int(scale*i);
            sub_0ac4e40(win,0x64ffffff,right-124,y,right-17,y);
        }
        auto p = &Field<uint32_t>(system,0x508);
        Meter(win,right-28,bottom,p[0],p[1],p[2],0xff0000ff);
        Meter(win,right-40,bottom,p[8],p[10],p[12],0xff00ffff);
        Meter(win,right-52,bottom,p[3],p[5],p[7],0xffff7d00);
        Meter(win,right-76,bottom,p[8],p[9],p[11],0xff00ffff);
        Meter(win,right-88,bottom,p[3],p[4],p[6],0xffff7d00);
    }
    if (g_1525c90[0x12] && HavokField<void*>(0xd0))
        sub_0917cd0(HavokField<void*>(0xd0),win,240,nullptr,0,false);
}

// Empty virtual slot (a single 'ret') emitted in this TU and shared by vtables 0x14e82d8, 0x14f97c0.., 0x1511be0.
// No callers.  UNRESOLVED: slot role and any (unused) arguments beyond the receiver.
// @func 0x00919e00
void sub_0919e00(void*) {}
