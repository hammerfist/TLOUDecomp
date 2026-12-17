#include "unk/process.h"
#include "unk/startup.h"
#include "unk/level.h"
#include <stdio.h>
inline void* operator new(size_t,void* p) noexcept {return p;}
struct Timer21 { bool visible; I32 start; };
static Timer21 g_15686a0[2];  // file-local: the original addresses it rip-relative, not through the GOT
extern bool g_156abe8;
extern void* g_1a7bc10[];
extern U8 screen21[] __asm__("g_179f820");
void sub_0a74ea0(char*,size_t,const I32*);
void sub_0ba5500(void*);
I32 sub_0bacdb0(U32,const char*,float);
void sub_0badd90(Unk_WindowContext*,float,float,U32,const char*,...);
void sub_0a28c60(Unk_DMenuItem*);
static Clock* clock21(int i) {return (Clock*)((U8*)g_156a480+0x288+i*0x48);}

// @func 0x00030500
void sub_0030500() {
    for(int i=0;i<2;++i) {
        auto c=new(clock21(i)) Clock;
        c->sub_0a74d90();
        g_15686a0[i].visible=false;
        g_15686a0[i].start=c->m_frame;
    }
}
static int height21() {
    if(!g_1a7bc10[0]) {
        Unk_AllocContext c={19};
        PushAllocator(&c,"",0,"");
        auto p=::operator new(48);
        sub_0ba5500(p);
        g_1a7bc10[0]=p;
        PopAllocator();
    }
    auto dims=(U16*)((U8*)g_1a7bc10[0]+28);
    return dims[0]+dims[1];
}
static void format21(char* text,int i,const char* fmt) {
    sprintf(text,fmt,i);
    int n=strlen(text);
    I32 ticks=clock21(i)->m_frame-g_15686a0[i].start;
    sub_0a74ea0(text+n,64-n,&ticks);
}

// @func 0x00030580 sym=_Z11sub_0030580P17Unk_WindowContext
void sub_0030580(Unk_WindowContext* win) {
    auto draw=[&](const char* text,int line) {
        int width=sub_0bacdb0(0,text,1);
        int height=height21();
        sub_0badd90(win,*(I32*)(screen21+0x4c)-14-width,*(I32*)(screen21+0x50)-line*(height+4),~0u,text);
    };
    char text[64];
    for(int i=0;i<2;i++) if(g_15686a0[i].visible) {
        format21(text,i,"[%d] ");
        draw(text,4-i);
    }
    if(g_156abe8) {
        sub_0a74ea0(text,64,(I32*)((U8*)g_156a480+0x130));
        draw(text,5);
    }
}

// @func 0x00030890
void sub_0030890(U8* item,Unk_WindowContext* win,U32 x,int y) {
    int i=*(I32*)(item+0x48);
    char text[64];
    format21(text,i,"Timer%d ");
    U32 color=*(U32*)(item+(*(U16*)((U8*)clock21(i)+0x20)?0x58:0x5c));
    sub_0badd90(win,x+12,y+height21(),color,text);
}

// @func 0x000309e0
void sub_00309e0(void*) {} // bare ret

// @func 0x000309f0
void sub_00309f0(Unk_DMenuItem* item) { sub_0a28c60(item); }

// @func 0x00030a00
void sub_0030a00(Unk_DMenuItem* item) { sub_0a28c60(item); ::operator delete(item); }

// @func 0x00030a20
U32 sub_0030a20(void*) { return 0; }

// @func 0x00030a30
U32 sub_0030a30(U8* item) { return *(U32*)(item+0x88); }

// @func 0x00030a40
bool sub_0030a40(void*) { return true; }

// @func 0x00030a50
bool sub_0030a50(void*) { return true; }

// @func 0x00030a60
U32 sub_0030a60(void*) { return 0; }

// @func 0x00030a70
void sub_0030a70() { g_15686a0[0].start=0; g_15686a0[1].start=0; }
