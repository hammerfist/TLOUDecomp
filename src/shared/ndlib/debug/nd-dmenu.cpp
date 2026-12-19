// TU 1158, 0xa285a0..0xa323bc (224 functions), reconstructed by pending7. c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/debug/nd-dmenu.cpp
#include "unk/nd-tu-statics.h"
// @func 0x00a285a0 sym=_ZL11sub_0a285a0PcmPKcz
// @func 0x00a28660 sym=_ZL11sub_0a28660PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a285a0, sub_0a28660)

#include "unk/dmenu-components.h"
#include "unk/assert.h"
#include <stdio.h>
#include <string.h>
#define DM_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/debug/nd-dmenu.cpp"
using Item=Unk_DMenuItem;
using Menu=Unk_DMenu;
using Node=Unk_DMenuNode;
using Callback=Unk_DMenuCallback;
template<class T> static inline T& at(void* p,int offset) {
    return *(T*)((U8*)p+offset);
}
template<class R,class... A> static inline R call(void* p,int slot,A... args) {
    using Fn=R(*)(void*,A...);
    return (*(Fn**)p)[slot/8](p,args...);
}
static Node* node(void* p) { return (Node*)p; }
static Item* item(void* p) { return (Item*)p; }


// @func 0x00a28780
void sub_0a28780(void* ctx,U32 color,const char* text,float x,float y) {
    float k=g_1525108;
    sub_0bada70((Unk_WindowContext*)ctx,color,7,"%s",x*k,y*k,k,k,text);
}

// @func 0x00a287b0
void sub_0a287b0(void* ctx,U32 color,U32,const char* text,float x,float y) {
    sub_0a28780(ctx,color,text,x,y);
}

// @func 0x00a287e0
void sub_0a287e0(void* ctx,U32 color,U32,const char* text,float x,float y,float sx,float sy) {
    float k=g_1525108;
    sub_0bada70((Unk_WindowContext*)ctx,color,7,"%s",x*k,y*k,sx*k,sy*k,text);
}

// @func 0x00a28820
void sub_0a28820(int /*a*/, int /*b*/) {}

// @func 0x00a28830
void sub_0a28830() {}

// @func 0x00a28cd0
const char* sub_0a28cd0(const Item* it) {
    const char* name=((const Node*)it)->m_name;
    return name?name:"unnamed";
}

// @func 0x00a28890
const char* GetFullPath(Node* cur) {
    Node* parents[32];
    int count=0;
    for (auto p=cur->m_pParent;p;p=p->m_pParent)
        if (!p->vf_40() && count<32) parents[count++]=p;
    int len=0;
    while (count) {
        const char* part=sub_0a28cd0(item(parents[--count]));
        int n=strlen(part);
        if (len+n+1>256) return "no path";
        memcpy(g_172e3c0+len,part,n);
        len+=n;
        g_172e3c0[len++]='|';
    }
    const char* name=sub_0a28cd0(item(cur));
    if (len+int(strlen(name))>256) return "no path";
    strcpy(g_172e3c0+len,name);
    RECON_ASSERT(strlen(g_172e3c0)<256,"nameLen < kMaxLength",DM_FILE,"GetFullPath",0x144);
    return g_172e3c0;
}

// @func 0x00a28840
void sub_0a28840(Unk_172e1b0* out,double value) {
    if (out->m_pItem) sprintf(out->m_text,"\"%s\" = %f\n",GetFullPath(out->m_pItem),value);
}

// @func 0x00a28a30
void sub_0a28a30(Unk_172e1b0* out,I64 value) {
    if (out->m_pItem) sprintf(out->m_text,"\"%s\" = %ld\n",GetFullPath(out->m_pItem),long(value));
}

// @func 0x00a28ae0
void sub_0a28ae0(Item* it) {
    it->m_data=0;
    at<void*>(it,0x78)=nullptr;
    memset((U8*)it+0x28,0,0x24);
    at<U32>(it,0x58)=0xffc8c8c8;
    at<U32>(it,0x5c)=0xff00ffff;
    at<U32>(it,0x60)=0xffb0ffb0;
    node(it)->m_cfgFlags=0;
    at<void*>(it,0x68)=nullptr;
    node(it)->m_shortcutKey=0;
}

// @func 0x00a28a80
void sub_0a28a80(Item* it) {
    at<void**>(it,0)=vt_14eb968+2;
    sub_0a28ae0(it);
}

// @func 0x00a28b30
void Component(Item* it,const char* name) {
    sub_0a28a80(it);
    if (!name) return;
    int n=strlen(name);
    char* text=(char*)it+8;
    if (n<=31) strcpy(text,name);
    else {
        if (n>255) n=255;
        text=(char*)sub_0c810b0(n+1,4);
        RECON_ASSERT(text,"newString != 0",DM_FILE,"Component",0xd8);
        strncpy(text,name,n);
        text[n]=0;
    }
    node(it)->m_name=text;
}

// @func 0x00a28c60
void sub_0a28c60(Item* it) {
    at<void**>(it,0)=vt_14eb968+2;
    char* text=(char*)node(it)->m_name;
    if (text && text!=(char*)it+8) sub_0c81070(text);
}

// @func 0x00a28c90
void sub_0a28c90(Item* it) {
    sub_0a28c60(it);
    operator delete(it);
}

// @func 0x00a28cf0
void sub_0a28cf0(Item*,I32) {}

// @func 0x00a28d60
U8* sub_0a28d60(Item* it) {
    U8*& host=at<U8*>(it,0x78);
    if (!host) for (Node* p=node(it)->m_pParent;p;p=p->m_pParent) {
        if (at<U8*>(p,0x78)) { host=at<U8*>(p,0x78); break; }
    }
    return host;
}

// @func 0x00a28d00
void sub_0a28d00(Item* it) {
    if (node(it)->m_cfgFlags&1) return;
    if (U8* host=sub_0a28d60(it)) call<void>(host,0x20);
    Node* p=node(it);
    do {
        if (p->m_cfgFlags&1) break;
        p->m_cfgFlags|=1;
        p=p->m_pParent;
    } while (p);
}

// @func 0x00a28d90
Node* sub_0a28d90(Node*,int) { return nullptr; }

// @func 0x00a28da0
Node* sub_0a28da0(Node* root,const char* name) {
    Unk_DMenuIter it;
    sub_0a32a70(&it,root);
    for (Node* p=it.m_pCur;p;sub_0a32bd0(&it),p=it.m_pCur)   // the advance's return value is not used [V 0xa28df2]
        if (p->m_name && strcmp(name,p->m_name)==0) return p;
    return nullptr;
}

// @func 0x00a28e10
Node* sub_0a28e10(Node* root,const char* path) {
    if (!path) return nullptr;
    Unk_DMenuIter it;
    sub_0a32a70(&it,root);
    for (;;) {
        if (!sub_0a32a90(&it)) return nullptr;
        const char* end=path;
        while (*end && *end!='|') ++end;
        if (end==path) return nullptr;
        char key[512];
        memcpy(key,path,end-path);
        key[end-path]=0;
        auto p=sub_0a32ab0(&it);
        for (;p;p=sub_0a32b00(&it)) {
            Node* child=p->vf_40()?p->vf_28(0):nullptr;
            if (child && child->m_name && !strcmp(child->m_name,key)) {
                p=sub_0a32ab0(&it);
                break;
            }
            if (p->m_name && !strcmp(p->m_name,key)) break;
        }
        if (!p || !*end) return p;
        path=end+1;
    }
}

// @func 0x00a28f70
void sub_0a28f70(Node* p,const char* name) {
    // Q14: Evaluate the low configuration bit as a byte before comparing names.
    const uint8_t canVisit = (p->m_cfgFlags & 1) == 0;
    if (p->m_name && canVisit && !strcmp(name,p->m_name)) p->vf_20();
}

// @func 0x00a28fb0
void sub_0a28fb0(Node* p) {
    if (!(p->m_cfgFlags&1)) return;
    p->m_cfgFlags&=~1;
    if (auto fn=at<void(*)(Node*)>(p,0x68)) {
        fn(p);
        call<void>(p,0x48,0);
    }
}

// @func 0x00a28ff0
void sub_0a28ff0(Item* p) { at<int>(p,0x44)=0; }

// @func 0x00a29000
void sub_0a29000(Item* p,Unk_TextLinePrinter* printer) {
    float color[]={1,1,0,1};
    sub_01e2580(printer,*(const Unk_DebugColor*)color,sub_0a28cd0(p));
}

// @func 0x00a305e0 sym=_ZN11Unk_14ec2d8C2Ev
Unk_14ec2d8::Unk_14ec2d8() {
    memset(m_08,1,4);
    m_08[4]=0;
    m_08[5]=0;
    at<int>(this,0x10)=10;
    memset(m_08+12,0,7);
    memset(m_08+20,0,28);
}

// @func 0x00a30630
void Unk_14ec2d8::vf_18() {}

// @func 0x00a30640
void Unk_14ec2d8::vf_20() {}

// @func 0x00a31750
void* Unk_14ec2d8::vf_10(int index) {
    if (index<0) return nullptr;
    void* a=at<void*>(this,40);
    if (a && --index==0) return a;
    void* b=at<void*>(this,48);
    if (b && --index==0) return b;
    return nullptr;
}
// Shared base and item destructor slots. Distinct emitted bodies in the executable.

// @func 0x00a31e80
void sub_0a31e80(void*) {}

// @func 0x00a31e90
void sub_0a31e90(void* p) { operator delete(p); }

// @func 0x00a31ea0
void sub_0a31ea0(Item*,int) {}

// @func 0x00a31f90
bool sub_0a31f90(Item*) { return false; }

// @func 0x00a320f0
bool sub_0a320f0(Item* it) { return at<bool>(it,0x99); }

// @func 0x00a32170
bool sub_0a32170(Item*) { return false; }

// @func 0x00a32340
bool sub_0a32340(Item* it) { return at<bool>(it,0x9d); }

// @func 0x00a31eb0
void sub_0a31eb0(Item* p) { sub_0a28c60(p); }

// @func 0x00a31ee0
void sub_0a31ee0(Item* p) { sub_0a28c90(p); }

// @func 0x00a31f20
void sub_0a31f20(Item* p) { sub_0a28c60(p); }

// @func 0x00a31f50
void sub_0a31f50(Item* p) { sub_0a28c90(p); }

// @func 0x00a31fa0
void sub_0a31fa0(Item* p) { sub_0a28c60(p); }

// @func 0x00a31fd0
void sub_0a31fd0(Item* p) { sub_0a28c90(p); }

// @func 0x00a32010
void sub_0a32010(Item* p) { sub_0a28c60(p); }

// @func 0x00a32040
void sub_0a32040(Item* p) { sub_0a28c90(p); }

// @func 0x00a32080
void sub_0a32080(Item* p) { sub_0a28c60(p); }

// @func 0x00a320b0
void sub_0a320b0(Item* p) { sub_0a28c90(p); }

// @func 0x00a32100
void sub_0a32100(Item* p) { sub_0a28c60(p); }

// @func 0x00a32130
void sub_0a32130(Item* p) { sub_0a28c90(p); }

// @func 0x00a32180
void sub_0a32180(Item* p) { sub_0a28c60(p); }

// @func 0x00a321b0
void sub_0a321b0(Item* p) { sub_0a28c90(p); }

// @func 0x00a321f0
void sub_0a321f0(Item* p) { sub_0a28c60(p); }

// @func 0x00a32220
void sub_0a32220(Item* p) { sub_0a28c90(p); }

// @func 0x00a32260
void sub_0a32260(Item* p) { sub_0a28c60(p); }

// @func 0x00a32290
void sub_0a32290(Item* p) { sub_0a28c90(p); }

// @func 0x00a322d0
void sub_0a322d0(Item* p) { sub_0a28c60(p); }

// @func 0x00a32300
void sub_0a32300(Item* p) { sub_0a28c90(p); }

// @func 0x00a32350
void sub_0a32350(Item* p) { sub_0a28c60(p); }

// @func 0x00a32380
void sub_0a32380(Item* p) { sub_0a28c90(p); }
static inline void init(Item* it,void** vt,int kind,U64 data) {
    at<void**>(it,0)=vt+2;
    at<int>(it,0x80)=0;
    at<int>(it,0x84)=0;
    at<int>(it,0x88)=kind;
    it->m_data=data;
}
// Q14: as init, with the vtable stored last; the derived-item constructors store it after
// the fields (0xa296ad/0xa296b5).
static inline void initVtLast(Item* it,void** vt,int kind,U64 data) {
    at<int>(it,0x80)=0;
    at<int>(it,0x84)=0;
    at<int>(it,0x88)=kind;
    it->m_data=data;
    at<void**>(it,0)=vt+2;
}
static U32 fontHeight(int font) {
    if (!g_1a7bc10[font]) {
        Unk_AllocContext ctx={19};
        PushAllocator(&ctx,"",0,"");
        void* p=operator new(48);
        sub_0ba5500(p);
        g_1a7bc10[font]=p;
        PopAllocator();
    }
    U32 metrics=at<U32>(g_1a7bc10[font],28);
    return (metrics&65535)+(metrics>>16);
}
static int width(int font,const char* text) { return sub_0bacdb0(font,text,1); }
static void measure(Item* it,int w,int h) {
    at<U16>(it,0x44)=w;
    at<U16>(it,0x46)=h;
}
static void label(Item* it,void* ctx,U32 x,U32 y,U32 color) {
    sub_0a28780(ctx,color,sub_0a28cd0(it),x+12,y);
}

// @func 0x00a29040
void sub_0a29040(Item* it,const char* name,U64 data) {
    Component(it,name);
    init(it,vt_14eb9d8,0,data);
}

// @func 0x00a29090
void sub_0a29090(Item* it,I32 kind,const char* name,U64 data) {
    Component(it,name);
    init(it,vt_14eb9d8,kind,data);
}

// @func 0x00a290f0
void sub_0a290f0(Item* it,int mode) {
    int w=width(mode!=0,node(it)->m_name);
    // Q14: Read the font height before adding the horizontal margin.
    auto height=fontHeight(mode!=0);
    measure(it,w+44,height);
}

// @func 0x00a291a0
void sub_0a291a0(Item* it,void* ctx,U32 x,U32 y,bool active,int mode,int span) {
    if (active && mode==1) {
        float a=20*at<float>(g_1524a70.field_18,0x138);
        float bounds[]={float(x+6),float(y),float(x+at<U16>(node(it)->m_pParent,0x44)-16),
                        float(y+at<U16>(it,0x46))};
        for (int i=0;i<4;++i) g_172e4c4[i]=(1-a)*g_172e4c4[i]+a*bounds[i];
    } else if (active) sub_0a28780(ctx,~0u,">",x,y);
    if (node(it)->m_shortcutKey) {
        char text[8];
        U8 flags=node(it)->m_cfgFlags;
        sprintf(text,"%s%s%s%c",flags&64?"C":"",flags&32?"A":"",flags&96?"-":"",node(it)->m_shortcutKey);
        size_t left=int(x+span)-12*strlen(text)-8;
        sub_0a28780(ctx,0x80808080,text,float(left),y);
    }
}

// @func 0x00a293c0
void sub_0a293c0(Item* it,void* ctx,int x,int y,bool active) {
    U8 flags=node(it)->m_cfgFlags;
    bool saved=(flags&12)==4;
    bool loaded=(flags&2)!=0;
    if (!saved && !loaded) return;
    U32 color=saved?(active?0xff00ff00:0xff00a400):(active?0xff0000ff:0xff0000a4);
    if (saved && loaded) color=active?0xff00ffff:0xff00a4a4;
    else if (at<U8>(g_1524a70.field_18,0x130)<11) color=~0u;
    sub_0a28780(ctx,color,saved?(loaded?"*":"+"):"X",x-12,y);
}

// @func 0x00a294b0
void sub_0a294b0(Item* it,void* ctx,U32 x,U32 y) {
    label(it,ctx,x,y,at<U32>(it,0x58));
}

// @func 0x00a29510
void sub_0a29510(Item* it) {
    sub_0a28ae0(it);
    initVtLast(it,vt_14eba78,0,0);
}

// Node box at +0x40, copied whole (one 8-byte load) where the original reads it by value.
// File-local overlay; field roles from boxX/boxY/boxW/boxH below.
struct DMenuBox { I16 x; I16 y; U16 w; U16 h; };
static DMenuBox nodeBox(void* p) { return at<DMenuBox>(p,0x40); }

// @func 0x00a29590
void sub_0a29590(Item* it,Unk_WindowContext* ctx,int,int y) {
    if (Node* p=node(it)->m_pParent) {
        DMenuBox box=nodeBox(p);
        int x=box.x;
        sub_0ac4e40(ctx,0xff808080,x+3,y+3,box.w+x-4,y+3); // Q14: operand order of box.w+x
    }
}

// @func 0x00a295e0
void sub_0a295e0(Item*) {}

// @func 0x00a295f0
void sub_0a295f0(Item* it) { measure(it,32,5); }

using LabelFn=const char*(*)(const Item*);

// @func 0x00a29600
void sub_0a29600(Item* it,LabelFn fn,U32 color,const char* text) {
    Component(it,"");
    initVtLast(it,vt_14ebb18,0,U64(text));
    at<LabelFn>(it,0x90)=fn;
    at<U32>(it,0x58)=color;
}

// @func 0x00a29670
void sub_0a29670(Item* it,const char* text,U32 color,void* arg) {
    Component(it,text);
    initVtLast(it,vt_14ebb18,0,U64(arg));
    at<LabelFn>(it,0x90)=nullptr;
    at<U32>(it,0x58)=color;
}
static const char* dynamicLabel(Item* it) {
    auto fn=at<LabelFn>(it,0x90);
    return fn?fn(it):node(it)->m_name;
}

// @func 0x00a296e0
void sub_0a296e0(Item* it,int mode) {
    int w=width(mode!=0,dynamicLabel(it));
    // Q14: Read the font height before adding the horizontal margin.
    auto height=fontHeight(mode!=0);
    measure(it,w+44,height);
}

// @func 0x00a297b0
void sub_0a297b0(Item* it,void* ctx,U32 x,U32 y) {
    auto text=dynamicLabel(it);
    sub_0a28780(ctx,at<U32>(it,0x58),text,x+12,y);
}

// @func 0x00a29830
void sub_0a29830(Item* it,const char* name,bool* value) {
    Component(it,name);
    // init() written out: the data pointer is stored after the value is read (0xa2987b).
    at<int>(it,0x80)=0;
    at<int>(it,0x84)=0;
    at<int>(it,0x88)=3;
    at<void**>(it,0)=vt_14ebbb8+2;
    at<Callback>(it,0x90)=sub_0a298a0;
    at<bool>(it,0x98)=*value;
    it->m_data=U64(value);
    at<int>(it,0x48)=0;
    at<int>(it,0x80)=1;
}

// @func 0x00a298a0
bool sub_0a298a0(Item* it,I32 msg) {
    bool& value=*(bool*)it->m_data;
    if (msg==4) value=!value;
    else if (msg==6) {
        Unk_ParserNode* node=g_172e3b8;   // loaded once for both calls [V]
        if (sub_0be7470(node)) value=sub_0be7bb0(node)!=0;
    }
    else if (msg==7) sub_0a28a30(&g_172e1b0,value);
    return value;
}

// @func 0x00a29930
void sub_0a29930(Item* it,const char* name,Callback cb,U64 data,U32 arg) {
    Component(it,name);
    // init() written out: the data word is stored after the item fields (0xa2997c).
    at<int>(it,0x80)=0;
    at<int>(it,0x84)=0;
    at<int>(it,0x88)=3;
    at<void**>(it,0)=vt_14ebbb8+2;
    at<Callback>(it,0x90)=cb;
    at<bool>(it,0x98)=false;
    it->m_data=data;
    at<U32>(it,0x48)=arg;
    at<int>(it,0x80)=1;
}

// @func 0x00a299a0
void sub_0a299a0(Item* it,void* ctx,U32 x,U32 y) {
    label(it,ctx,x,y,at<U32>(it,at<bool>(it,0x98)?0x5c:0x58));
}

// @func 0x00a29a10
void sub_0a29a10(Item* it,int msg) { at<bool>(it,0x98)=at<Callback>(it,0x90)(it,msg); }
static void toolPath(Item* it,char* out,const char* prefix) {
    if (prefix) sprintf(out,"%s%s",prefix,node(it)->m_name);
    else strcpy(out,GetFullPath(node(it)));
}
static void toolMessage(const char* msg) {
    g_1754370.sub_0a4b350(msg,"cmdfromgametotools");
}

// @func 0x00a29a30
void sub_0a29a30(Item* it,const char* prefix) {
    if (!g_172e1a8) return;
    char path[256],state[256]="",text[1024];
    toolPath(it,path,prefix);
    int value=at<Callback>(it,0x90)(it,-1);
    if ((node(it)->m_cfgFlags&12)==4) sprintf(state,", \"s\":%d",value);
    sprintf(text,"{\"name\":\"setMenu\", \"path\":\"%s\", \"type\":\"bool\", \"v\":%d%s}",path,value,state);
    toolMessage(text);
}

// @func 0x00a29b20
void sub_0a29b20(Item* it,Unk_TextLinePrinter* printer) {
    float red,green;
    if (at<bool>(it,0x98)) { red=0; green=1; }
    else { red=1; green=0; }
    float color[]={red,green,0,1};
    sub_01e2580(printer,*(const Unk_DebugColor*)color,sub_0a28cd0(it));
}

// @func 0x00a29b90
void sub_0a29b90(Item* it,const char* name,bool* value) {
    sub_0a29830(it,name,value);
    at<void**>(it,0)=vt_14ebc58+2;
    at<bool>(it,0x99)=false;
}

// @func 0x00a29c00
void sub_0a29c00(Item* it,const char* name,Callback cb,U64 data,U32 arg) {
    sub_0a29930(it,name,cb,data,arg);
    at<void**>(it,0)=vt_14ebc58+2;
    at<bool>(it,0x99)=false;
}

// @func 0x00a29c70
void sub_0a29c70(Item* it,void* ctx,U32 x,U32 y) {
    if (at<bool>(it,0x99)) label(it,ctx,x,y,0xf0323232);
    else sub_0a299a0(it,ctx,x,y);
}

// @func 0x00a29cf0
void sub_0a29cf0(Item* it,int msg) {
    bool value=at<Callback>(it,0x90)(it,msg);
    if (msg==3) at<bool>(it,0x99)=!value;
    if (msg==4) at<bool>(it,0x98)=value;
}

using IntFn=I32(*)(Item*,int,int,int);
using EnumName=const char*(*)(int);
using EnumStep=int(*)(int,int);
struct Choice1158 { const char* text; int value; };

// @func 0x00a29e90
I32 sub_0a29e90(Item* it,I32 msg,I32 next,I32) {
    I32& value=*(I32*)it->m_data;
    if (msg==4) value=next;
    else if (msg==6) {
        Unk_ParserNode* node=g_172e3b8;   // loaded once for both calls [V]
        if (sub_0be7470(node)) value=sub_0be7bb0(node);
    }
    else if (msg==7) sub_0a28a30(&g_172e1b0,value);
    return value;
}

// @func 0x00a29d30
void sub_0a29d30(Item* it,const char* name,const void* choices,Callback cb,U64 data,U32 arg,U64 step) {
    Component(it,name);
    // init() written out: the data word is stored after the item fields (0xa29dad).
    at<int>(it,0x80)=0;
    at<int>(it,0x84)=0;
    at<int>(it,0x88)=4;
    at<void**>(it,0)=vt_14ebcf8+2;
    at<Callback>(it,0x90)=cb;
    at<U64>(it,0x98)=step;
    memset((U8*)it+0xa0,0,20);
    at<const void*>(it,0xb8)=choices;
    it->m_data=data;
    at<U32>(it,0x48)=arg;
}

// @func 0x00a29dd0
void sub_0a29dd0(Item* it,const char* name,int* value,EnumName fn,U32 count,IntFn cb,EnumStep step) {
    Component(it,name);
    // init() written out, in the original store order (0xa29dfd..0xa29e6d): the callback
    // is stored, then replaced by the default when NULL.
    at<int>(it,0x80)=0;
    at<int>(it,0x84)=0;
    at<int>(it,0x88)=4;
    at<void**>(it,0)=vt_14ebcf8+2;
    at<int>(it,0xac)=0;
    at<int>(it,0xb0)=0;
    it->m_data=U64(value);
    at<EnumName>(it,0xa0)=fn;
    at<void*>(it,0xb8)=nullptr;
    at<U32>(it,0xa8)=count;
    at<IntFn>(it,0x90)=cb;
    at<EnumStep>(it,0x98)=step;
    if (!cb)
        at<IntFn>(it,0x90)=static_cast<IntFn>(sub_0a29e90);
}

// @func 0x00a29f10
void sub_0a29f10(Item* it,int mode) {
    int f=mode!=0;
    int w=width(f,node(it)->m_name);
    int h=fontHeight(f);
    w+=width(f,g_15250f0);
    U32 longest=width(f,g_15250f8);
    if (auto c=at<const Choice1158*>(it,0xb8)) {
        for (;c->text;++c) {
            U32 n=width(f,c->text);
            longest=longest>n?longest:n;
        }
    } else for (U32 i=0;i<at<U32>(it,0xa8);++i) {
        U32 n=width(f,at<EnumName>(it,0xa0)(i));
        longest=longest>n?longest:n;
    }
    measure(it,w+longest+44,h);
}
static int wrapIndex(int n,int count) {
    while (n<0) n+=count;
    while (n>=count) n-=count;
    return n;
}

// @func 0x00a2a0a0
int sub_0a2a0a0(Item* it,int delta) {
    int value=at<int>(it,0xac);
    if (auto fn=at<EnumStep>(it,0x98)) return fn(value,delta);
    if (auto c=at<const Choice1158*>(it,0xb8)) {
        int count=0,current=0;
        for (;c[count].text;++count) if (c[count].value==value) current=count;
        return count?c[wrapIndex(current+delta,count)].value:value;
    }
    return wrapIndex(value+delta,at<int>(it,0xa8));
}

// @func 0x00a2a380
const char* sub_0a2a380(Item* it,int value) {
    if (auto c=at<const Choice1158*>(it,0xb8)) {
        for (;c->text;++c) if (c->value==value) return c->text;
        return nullptr;
    }
    return at<EnumName>(it,0xa0)(at<int>(it,0xac));
}
static void drawValue(Item* it,void* ctx,int x,int y,int f,const char* value) {
    U8* host=sub_0a28d60(it);
    bool focus=at<Item*>(host,0xb0)==it;
    U32 color=at<U32>(it,focus?0x5c:0x58);
    x+=12;
    sub_0a28780(ctx,color,node(it)->m_name,x,y);
    x+=width(f,node(it)->m_name);
    sub_0a28780(ctx,color,g_15250f0,x,y);
    width(f,g_15250f0);
    Node* p=node(it)->m_pParent;
    int left=at<I16>(p,0x40)+at<U16>(p,0x44)-32-width(f,value);
    sub_0a28780(ctx,at<U32>(it,focus?0x5c:0x60),value,left,y);
}

// @func 0x00a2a170
void sub_0a2a170(Item* it,void* ctx,int x,int y,bool,int mode) {
    const char* value=sub_0a2a380(it,at<int>(it,0xac));
    drawValue(it,ctx,x,y,mode!=0,value?value:g_15250f8);
}
static void printLine(Unk_TextLinePrinter* printer,const char* line) {
    const float color[]={1,1,0,1};
    sub_01e2580(printer,*(const Unk_DebugColor*)color,line);
}

// @func 0x00a2a3d0
void sub_0a2a3d0(Item* it,Unk_TextLinePrinter* printer) {
    const char* value=sub_0a2a380(it,at<int>(it,0xac));
    char text[64];
    sub_0007af0(text,"%s %s",sub_0a28cd0(it),value?value:g_15250f8);
    printLine(printer,text);
}
using EditFn=void(*)(Item*,U8*,U8*,U8*);

// @func 0x00a2a6a0
void sub_0a2a6a0(U8* host,Item* it) {
    if (at<Item*>(host,0xb0)==it) memset(host+0xb0,0,16);
}

// @func 0x00a2aa70
U8* sub_0a2aa70(U8* host) {
    U8* pad=(U8*)g_1524a70.field_18;
    if (g_1743030) return at<U8*>(host,0x98)=pad+0xb40;
    return at<U8*>(host,0x98)=pad+0x830;
}

// @func 0x00a2aab0
U8* sub_0a2aab0(U8* host) {
    auto& p=at<U8*>(host,0xa0);
    if (!p) p=(U8*)g_1524a70.field_18+0x768;
    return p;
}

// @func 0x00a2aae0
bool sub_0a2aae0(U8* host,Item* it,EditFn fn) {
    Item*& active=at<Item*>(host,0xb0);
    if (active && active!=it) return false;
    active=it;
    at<EditFn>(host,0xb8)=fn;
    host[0xc0]=g_172e4d5;
    return true;
}
static bool endEdit(U8* host,U8* pad,U8* aux,U8* key) {
    if (host[0xc0]) return (pad[0xd0]&32)||(aux[16]&1)||(key[1]&2);
    return !(pad[0xe0]&32) && !(aux[24]&1);
}
static void enumUpdate(Item* it,int msg,int value) {
    int& cur=at<int>(it,0xac);
    cur=at<IntFn>(it,0x90)(it,msg,value,cur);
}

// @func 0x00a2a490
void sub_0a2a490(Item* it,U8* pad,U8* aux,U8* key) {
    U8* host=sub_0a28d60(it);
    U32 bits=at<U32>(pad,0xd0);
    if (at<int>(host,0xc4)!=1) {
        if (endEdit(host,pad,aux,key)) { sub_0a2a6a0(host,it); return; }
        if (bits&0x1000) {
            at<IntFn>(it,0x90)(it,5,at<int>(it,0xb0),at<int>(it,0xac));
            return;
        }
    }
    if (bits&16) { enumUpdate(it,4,at<int>(it,0xb0)); return; }
    int delta=(bits&10)?1:(bits&5)?-1:at<int>(aux,36);
    if (!delta) delta=at<int>(key,24);
    if (!delta) delta=at<int>(key,16);
    if (delta) enumUpdate(it,4,sub_0a2a0a0(it,delta));
}
static void pollEdit(U8* host,Item* it,EditFn fn) {
    U8* pad=sub_0a2aa70(host);
    U8* aux=(U8*)g_1524a70.field_18+0x31c;
    fn(it,pad,aux,sub_0a2aab0(host));
}

// @func 0x00a2a6c0
void sub_0a2a6c0(Item* it,int msg) {
    U8* host=sub_0a28d60(it);
    if (host && at<int>(host,0xc4)==1 && (msg==4 || msg==8 || msg==9)) {
        pollEdit(host,it,sub_0a2a490);
        return;
    }
    switch (msg) {
    case 0: case 3: case 6: case 7: enumUpdate(it,msg,at<int>(it,0xac)); break;
    case 1: sub_0a2a6a0(host,it); break;
    case 4:
        if (g_172e4d4&1) enumUpdate(it,4,sub_0a2a0a0(it,1));
        else if (!at<Item*>(host,0xb0) && sub_0a2aae0(host,it,sub_0a2a490))
            at<int>(it,0xb0)=at<int>(it,0xac);
        break;
    case 10: case 11: enumUpdate(it,4,sub_0a2a0a0(it,msg==10?1:-1)); break;
    }
}

// @func 0x00a2ab20
void sub_0a2ab20(Item* it,const char* prefix) {
    if (!g_172e1a8) return;
    char path[256],state[256]="",text[1024];
    toolPath(it,path,prefix);
    node(it)->vf_18(3);
    if ((node(it)->m_cfgFlags&12)==4)
        sprintf(state,", \"s\":\"%s\"",sub_0a2a380(it,at<int>(it,0xac)));
    sprintf(text,"{\"name\":\"setMenu\", \"path\":\"%s\", \"type\":\"enum\", \"v\":\"%s\"%s}",
            path,sub_0a2a380(it,at<int>(it,0xac)),state);
    toolMessage(text);
}
template<class T> struct Ramp1158 { T step,base; int start; };

// @func 0x00a2ac90
void sub_0a2ac90(Ramp1158<int>* r) { r->start=0; r->step=0; }

// @func 0x00a2aca0
void sub_0a2aca0(Ramp1158<int>* r,int step,int base,const int* frame) {
    r->step=step;
    r->base=base;
    r->start=*frame;
}

// @func 0x00a2acb0
int sub_0a2acb0(Ramp1158<int>* r,const int* frame) {
    float t=float(*frame-r->start)/300.f-.8f;
    int n=r->step+r->base;
    if (t>0) n+=int(r->step*(t+t+1.6f*t*t+1.f));
    return n;
}

// @func 0x00a2ad10
void sub_0a2ad10(Ramp1158<float>* r) { r->start=0; r->step=0.f; }

// @func 0x00a2ad20
void sub_0a2ad20(Ramp1158<float>* r,float step,float base,const int* frame) {
    r->step=step;
    r->base=base;
    r->start=*frame;
}

// @func 0x00a2ad30
float sub_0a2ad30(Ramp1158<float>* r,const int* frame) {
    float t=float(*frame-r->start)/300.f-.8f;
    float n=r->step+r->base;
    if (t>0) n+=r->step*float(I64(t+t+1.6f*t*t+1.f));
    return n;
}

// @func 0x00a2ad90
void sub_0a2ad90(Item* it,int kind,const char* name,int digits,const char* fmt) {
    Component(it,name);
    initVtLast(it,vt_14ebd98,kind,0);
    at<bool>(it,0x8c)=false;
    at<U8>(it,0x8d)=digits;
    at<const char*>(it,0x90)=fmt;
}

// @func 0x00a2ae00
void sub_0a2ae00(Item* it,const char* name,Callback cb,I32 digits,const char* fmt,I32* addr,U32 arg) {
    sub_0a2ad90(it,2,name,digits,fmt);
    at<void**>(it,0)=vt_14ebe38+2;
    at<Callback>(it,0x98)=cb;
    memset((U8*)it+0xa0,0,16);
    at<int>(it,0xb0)=1;
    at<int>(it,0xb4)=100;
    sub_0a2ac90(&at<Ramp1158<int>>(it,0xb8));
    it->m_data=U64(addr);
    at<U32>(it,0x48)=arg;
    if (!fmt) at<const char*>(it,0x90)="%d";
}

// @func 0x00a2aed0
void sub_0a2aed0(Item* it,const char* name,I32* value,const Unk_DMenuIntPair* range,const Unk_DMenuIntPair* steps) {
    // This overload does not write the callback argument at +0x48.
    sub_0a2ad90(it,2,name,7,"%d");
    at<void**>(it,0)=vt_14ebe38+2;
    at<Callback>(it,0x98)=sub_0a29e90;
    at<U64>(it,0xa0)=0;
    sub_0a2ac90(&at<Ramp1158<int>>(it,0xb8));
    it->m_data=U64(value);
    int lo=at<int>(it,0xa8)=range->m_0;
    int hi=at<int>(it,0xac)=range->m_1;
    int span=hi-lo;
    at<bool>(it,0x8c)=span!=0;
    int a=1,b=10;
    if (span) {
        a=steps->m_0; b=steps->m_1;
        if (!a && !b) {
            if (span<0) span=-span;
            if (span<=100) { a=1;b=10; }
            else if (span<=1000) { a=1;b=100; }
            else if (span<=10000) { a=10;b=1000; }
            else { a=span/1000; b=span/10; }
        }
    }
    at<int>(it,0xb0)=a;
    at<int>(it,0xb4)=b;
}

// @func 0x00a2b040
void sub_0a2b040(Item* it,I32 a,I32 b) {
    at<bool>(it,0x8c)=true;
    int lo=at<int>(it,0xa8)=a>b?b:a;
    int hi=at<int>(it,0xac)=a>b?a:b;
    for (int off=0xa0;off<=0xa4;off+=4) {
        int& n=at<int>(it,off);
        if (n<lo) n=lo;
        else if (n>hi) n=hi;
    }
}

// @func 0x00a2b0a0
void sub_0a2b0a0(Item* it,I32 a,I32 b) {
    at<int>(it,0xb4)=a<b?b:a;     // Q14: max stored first [V]
    at<int>(it,0xb0)=a<=b?a:b;
}

// Integer item as read by the clamp below (the range flag and both limits).
struct Unk_DMenuIntItem {
    void** m_vt;
    U8 pad_08[0x84];
    bool m_hasRange;   // +0x8c
    U8 pad_8d[0x1b];
    I32 m_min;         // +0xa8
    I32 m_max;         // +0xac
};

// @func 0x00a2b0c0
int sub_0a2b0c0(Item* it,int value) {
    const auto* item=(const Unk_DMenuIntItem*)it;
    if (!item->m_hasRange) return value;
    if (item->m_min>value) return item->m_min;
    if (item->m_max<=value) value=item->m_max;
    return value;
}

// @func 0x00a2b0f0
void sub_0a2b0f0(Item* it,int mode) {
    int w=width(mode!=0,node(it)->m_name);
    int h=fontHeight(mode!=0);
    w+=width(0,g_15250f0);
    char text[256];
    sprintf(text,at<const char*>(it,0x90),at<int>(it,0xa0));
    measure(it,w+width(0,text)+44,h);
}

// @func 0x00a2b200
void sub_0a2b200(Item* it,void* ctx,int x,int y) {
    char text[256];
    snprintf(text,sizeof text,at<const char*>(it,0x90),at<int>(it,0xa0));
    drawValue(it,ctx,x,y,0,text);
}


// @func 0x00a2b960
void sub_0a2b960(Item* it,const char* name,Callback cb,I32 digits,const char* fmt,float* value) {
    sub_0a2ad90(it,1,name,digits,fmt);
    at<void**>(it,0)=vt_14ebed8+2;
    at<Callback>(it,0x98)=cb;
    memset((U8*)it+0xa0,0,16);
    at<float>(it,0xb0)=.1f;
    at<float>(it,0xb4)=10;
    sub_0a2ad10(&at<Ramp1158<float>>(it,0xb8));
    it->m_data=U64(value);
    if (!fmt) at<const char*>(it,0x90)="%5.1f";
}

// @func 0x00a2ba30
void sub_0a2ba30(Item* it,const char* name,float* value,const Unk_DMenuFloatPair* range,const Unk_DMenuFloatPair* steps) {
    sub_0a2b960(it,name,sub_0a2bbd0,7,"%6.2f",value);
    float lo=at<float>(it,0xa8)=range->m_0;
    float hi=at<float>(it,0xac)=range->m_1;
    float& small=at<float>(it,0xb0);
    float& large=at<float>(it,0xb4);
    small=steps->m_0; large=steps->m_1;
    at<bool>(it,0x8c)=true;
    if (!large && !small) {
        large=__builtin_fabsf(hi-lo)/20;
        small=large/20;
    }
    lo=__builtin_fabsf(lo); hi=__builtin_fabsf(hi);
    float m=lo>hi?lo:hi;
    at<const char*>(it,0x90)=m<=1?"%6.4f":m<=10?"%6.3f":m<=100?"%6.2f":m<=1000?"%6.1f":"%6.0f";
}

// @func 0x00a2bbd0
float sub_0a2bbd0(Item* it,I32 msg,float next) {
    float& value=*(float*)it->m_data;
    if (msg==4) value=next;
    else if (msg==6) {
        Unk_ParserNode* node=g_172e3b8;   // loaded once for both calls [V]
        if (sub_0be7a40(node)) value=float(sub_0be7d00(node));
    }
    else if (msg==7) sub_0a28840(&g_172e1b0,value);
    return value;
}

// @func 0x00a2bd10
float sub_0a2bd10(Item* it,float value) {
    if (!at<bool>(it,0x8c)) return value;
    float lo=at<float>(it,0xa8);
    if (lo>value) return lo;
    float hi=at<float>(it,0xac);
    if (value>hi) return hi;
    return value;
}

// @func 0x00a2bc70
void sub_0a2bc70(Item* it,float a,float b) {
    at<bool>(it,0x8c)=true;
    at<float>(it,0xa8)=a>b?b:a;
    at<float>(it,0xac)=a>b?a:b;
    for (int off=0xa0;off<=0xa4;off+=4)
        at<float>(it,off)=sub_0a2bd10(it,at<float>(it,off));
}

// @func 0x00a2bce0
void sub_0a2bce0(Item* it,float a,float b) {
    if (a>=b) { float t=a; a=b; b=t; }
    at<float>(it,0xb4)=b;
    at<float>(it,0xb0)=a;
}

// @func 0x00a2bd50
void sub_0a2bd50(Item* it) {
    int w=width(0,node(it)->m_name);
    int h=fontHeight(0);
    w+=width(0,g_15250f0);
    char text[256];
    sprintf(text,at<const char*>(it,0x90),at<float>(it,0xa0));
    measure(it,w+width(0,text)+44,h);
}

// @func 0x00a2be50
void sub_0a2be50(Item* it,void* ctx,int x,int y) {
    char text[256];
    snprintf(text,sizeof text,at<const char*>(it,0x90),at<float>(it,0xa0));
    drawValue(it,ctx,x,y,0,text);
}
template<class T> using NumberFn=T(*)(Item*,int,T,T);
static int limited(Item* it,int v) { return sub_0a2b0c0(it,v); }
static float limited(Item* it,float v) { return sub_0a2bd10(it,v); }
static int repeatValue(Ramp1158<int>& r,int frame) { return sub_0a2acb0(&r,&frame); }
static float repeatValue(Ramp1158<float>& r,int frame) { return sub_0a2ad30(&r,&frame); }
template<class T> static void numberEdit(Item* it,U8* pad,U8* aux,U8* key,bool real) {
    U8* host=sub_0a28d60(it);
    auto cb=at<NumberFn<T>>(it,0x98);
    T& value=at<T>(it,0xa0);
    T prev=at<T>(it,0xa4);
    auto& r=at<Ramp1158<T>>(it,0xb8);
    if (endEdit(host,pad,aux,key)) {
        sub_0a2a6a0(host,it); r.step=0; return;
    }
    U32 bits=at<U32>(pad,0xd0),held=at<U32>(pad,0xe0);
    if (!real && (bits&0x1000)) { cb(it,5,prev,value); return; }
    if (bits&16) { value=cb(it,4,prev,value); r.step=0; return; }
    if (bits&0x1000) { cb(it,5,prev,value); return; }
    auto update=[&](T v) { value=cb(it,4,limited(it,v),value); };
    int frame=at<int>(g_1524a70.field_18,0x130);
    T fine=at<T>(it,0xb0),coarse=at<T>(it,0xb4);
    if (bits&15) {
        T step=(bits&12)?fine:coarse;
        if (!(bits&8) && ((bits&4)||!(bits&1))) step=-step;
        if (real && (held&0x800)) step/=10;
        else if (real && (held&0x400)) step*=10;
        r={step,value,frame};
    } else if (!real || !(held&0xc00)) {
        Unk_JoypadVec2 axis;
        sub_0a457c0((Unk_Joypad*)pad,&axis,0,.3f,.9f);
        if (axis.x!=0) {
            r.step=0;
            float dt=at<float>(g_1524a70.field_18,0x138);
            if (real) {
                T span=at<T>(it,0xac)-at<T>(it,0xa8);
                float rate=span>0?(span<100?float(span):100.f):2.f;
                update(T(value+axis.x*(rate/1.25f)*dt));
            } else {
                T amount=__builtin_fabsf(axis.x)>.5f?coarse:fine;
                update(value+T(amount*(dt*60*(axis.x>0?1:-1))));
            }
        }
    }
    if (r.step) {
        if (held&15) update(repeatValue(r,frame));
        else r.step=0;
    }
    int wheel=at<int>(aux,0x24);
    if (!wheel) wheel=at<int>(key,0x18);
    if (!wheel) wheel=at<int>(key,0x10);
    if (wheel) update(value+wheel*at<T>(it,0xb4));
}

// @func 0x00a2b3e0
void sub_0a2b3e0(Item* it,U8* pad,U8* aux,U8* key) { numberEdit<int>(it,pad,aux,key,false); }

// @func 0x00a2c030
void sub_0a2c030(Item* it,U8* pad,U8* aux,U8* key) { numberEdit<float>(it,pad,aux,key,true); }
template<class T> static void numberMessage(Item* it,int msg,EditFn fn) {
    T& value=at<T>(it,0xa0);
    auto cb=at<NumberFn<T>>(it,0x98);
    switch (msg) {
    case 0: case 3: case 6: case 7: value=cb(it,msg,value,value); break;
    case 1: sub_0a2a6a0(sub_0a28d60(it),it); break;
    case 4: {
        U8* host=sub_0a28d60(it);
        if (!(g_172e4d4&1)) {
            if (!at<Item*>(host,0xb0) && sub_0a2aae0(host,it,fn)) {
                at<T>(it,0xa4)=value;
                at<T>(it,0xb8)=0;
            }
            break;
        }
    }
    case 10: case 11:
        T step=at<T>(it,0xb0);
        value=cb(it,4,limited(it,msg==11?value-step:value+step),value);
        break;
    }
}

// @func 0x00a2b7d0
void sub_0a2b7d0(Item* it,int msg) { numberMessage<int>(it,msg,sub_0a2b3e0); }

// @func 0x00a2c540
void sub_0a2c540(Item* it,int msg) { numberMessage<float>(it,msg,sub_0a2c030); }

// @func 0x00a2c730
void sub_0a2c730(Item* it,const char* prefix) {
    if (!g_172e1a8) return;
    char path[256],state[256]="",text[1024];
    toolPath(it,path,prefix);
    float v=at<NumberFn<float>>(it,0x98)(it,-1,0,0);
    if ((node(it)->m_cfgFlags&12)==4) sprintf(state,", \"s\":%f",v);
    sprintf(text,"{\"name\":\"setMenu\", \"path\":\"%s\", \"type\":\"float\", \"v\":%f%s}",path,v,state);
    toolMessage(text);
}


// @func 0x00a2c830
void sub_0a2c830(Item* it,const char* name,Callback cb,U64 data,U32 flag) {
    Component(it,name);
    initVtLast(it,vt_14ebf78,5,data);
    at<Callback>(it,0x90)=cb;
    at<int>(it,0x98)=0;
    at<bool>(it,0x9c)=false;
    at<U8>(it,0x9d)=flag;
}
static U32 actionColor(Item* it) {
    int& until=at<int>(it,0x98);
    if (until) {
        if (at<int>(g_1524a70.field_18,0x130)<until)
            return at<bool>(it,0x9c)?at<U32>(it,0x5c):0xff0000ff;
        until=0;
    }
    return at<U32>(it,0x58);
}

// @func 0x00a2c8b0
void sub_0a2c8b0(Item* it,void* ctx,int x,int y) {
    U32 color=at<U8>(it,0x9d)?at<U32>(it,at<bool>(it,0x9c)?0x5c:0x58):actionColor(it);
    label(it,ctx,x,y,color);
}

// @func 0x00a2c970
void sub_0a2c970(Item* it,int msg) {
    at<bool>(it,0x9c)=at<Callback>(it,0x90)(it,msg);
    at<int>(it,0x98)=msg==4?at<int>(g_1524a70.field_18,0x130)+120:0;
}

// @func 0x00a2c9b0
void sub_0a2c9b0(Item* it,const char* prefix) {
    if (!g_172e1a8) return;
    char path[256],text[1024];
    toolPath(it,path,prefix);
    sprintf(text,"{\"name\":\"setMenu\", \"path\":\"%s\", \"type\":\"func\"}",path);
    toolMessage(text);
}

// @func 0x00a2ca40
void sub_0a2ca40(Item* it,const char* name,Callback cb,const char* param) {
    sub_0a2c830(it,name,cb,0,0);
    at<void**>(it,0)=vt_14ec018+2;
    char* copy=nullptr;
    if (param) {
        int n=strlen(param)+1;
        copy=new char[n];
        memcpy(copy,param,n);
    }
    it->m_data=U64(copy);
}
struct MenuAllocator {
    Unk_AllocContext ctx;
    MenuAllocator():ctx{10} { PushAllocator(&ctx,"",0,""); }
    ~MenuAllocator() { PopAllocator(); }
};

// @func 0x00a2cb10
void sub_0a2cb10(Item* it) {
    at<void**>(it,0)=vt_14ec018+2;
    {
        MenuAllocator scope;
        if (it->m_data) sub_0c81070((void*)it->m_data);
    }
    sub_0a28c60(it);
}

// @func 0x00a2cb90
void sub_0a2cb90(Item* it) { sub_0a2cb10(it); operator delete(it); }

// @func 0x00a2cc10
void sub_0a2cc10(Item* it,const char* name,Callback cb,U64 data,I32 arg) {
    // The function item's constructor written out: kind 0 is stored with the base fields [V 0xa2cc3d].
    Component(it,name);
    initVtLast(it,vt_14ec0b8,0,data);
    at<Callback>(it,0x90)=cb;
    at<int>(it,0x98)=0;
    at<bool>(it,0x9c)=false;
    at<U8>(it,0x9d)=0;
    at<int>(it,0x48)=arg;
    at<int>(it,0x80)=1;
}

// @func 0x00a2cc90
void sub_0a2cc90(Item* it,void* ctx,int x,int y) {
    label(it,ctx,x,y,at<bool>(it,0x9d)?0xf0323232:actionColor(it));
}

// @func 0x00a2cd40
void sub_0a2cd40(Item* it,int msg) {
    if (msg==3) at<bool>(it,0x9d)=!at<Callback>(it,0x90)(it,3);
    if (msg==4 && !call<bool>(it,0x78)) {
        bool ok=at<bool>(it,0x9c)=at<Callback>(it,0x90)(it,4);
        at<int>(it,0x98)=ok?at<int>(g_1524a70.field_18,0x130)+120:0;
    }
}

// @func 0x00a2cdc0
void sub_0a2cdc0(Item* it,const char* name,Menu* sub,Callback cb,U64 data) {
    Component(it,name);
    initVtLast(it,vt_14ec158,0,data);
    at<Callback>(it,0x90)=cb;
    it->m_pSubMenu=sub;
    at<int>(it,0x80)=1;
    if (sub) at<Item*>(sub,0x30)=it;
}
static Menu*& nextMenu(Menu* p) { return at<Menu*>(p,0x38); }
static Menu*& rootMenu(U8* host) { return at<Menu*>(host,0x90); }

// @func 0x00a2d150
bool sub_0a2d150(U8* host,Menu* target) {
    for (Menu* p=rootMenu(host);p;p=nextMenu(p)) if (p==target) return true;
    return false;
}
static Menu* popMenu(U8* host,bool pop) {
    Menu* p=rootMenu(host);
    Menu* parent=nullptr;
    while (p && nextMenu(p)) { parent=p; p=nextMenu(p); }
    if (parent && pop) { call<void>(p,0x18,1); nextMenu(parent)=nullptr; }
    return p;
}

// @func 0x00a2d450
void sub_0a2d450(U8* host,Menu* menu) {
    if (!menu) return;
    if (sub_0a2d150(host,menu)) {
        while (popMenu(host,false)!=menu) popMenu(host,true);
        return;
    }
    if (rootMenu(host)) nextMenu(popMenu(host,false))=menu;
    else { rootMenu(host)=menu; at<U8*>(menu,0x78)=host; }
    nextMenu(menu)=nullptr;
    at<bool>(menu,0x88)=true;
    call<void>(menu,0x18,0);
}

// @func 0x00a2d580
bool sub_0a2d580(U8* host,Menu* menu) {
    if (!menu || menu==rootMenu(host) || !sub_0a2d150(host,menu)) return false;
    while (popMenu(host,true)!=menu) {}
    return true;
}

// @func 0x00a2cf80
Menu* sub_0a2cf80(Item* it) {
    Menu* sub=it->m_pSubMenu;
    if (sub) {
        U8* host=sub_0a28d60(it);
        if (host) sub_0a2d580(host,sub);
        it->m_pSubMenu=nullptr;
    }
    return sub;
}

// @func 0x00a2ce30
void sub_0a2ce30(Item* it) {
    at<void**>(it,0)=vt_14ec158+2;
    {
        MenuAllocator scope;
        if (Menu* sub=sub_0a2cf80(it)) call<void>(sub,8);
    }
    sub_0a28c60(it);
}

// @func 0x00a2d070
void sub_0a2d070(Item* it) { sub_0a2ce30(it); operator delete(it); }

// @func 0x00a2d090
void sub_0a2d090(Item* it,void* ctx,int x,int y) {
    bool active=it->m_pSubMenu && sub_0a2d150(sub_0a28d60(it),it->m_pSubMenu);
    label(it,ctx,x,y,active?0xff00ffff:0xffc8c8c8);
}
static Item*& nextItem(Item* it) { return at<Item*>(it,0x38); }
static Item*& first(Menu* m) { return at<Item*>(m,0x98); }

// @func 0x00a2d410
Item* sub_0a2d410(Menu* menu,int index) {
    if (index<0) return nullptr;
    Item* it=first(menu);
    for (;index>0 && it;--index) it=nextItem(it);
    return it;
}

// @func 0x00a2d180
void sub_0a2d180(Item* it,U32 msg) {
    U8* host=sub_0a28d60(it);
    if (auto cb=at<Callback>(it,0x90)) cb(it,msg);
    Menu* sub=it->m_pSubMenu;
    if (!sub) return;
    if (msg<2) {
        if (sub_0a2d150(host,sub)) call<void>(sub,0x18,msg);
    } else if (msg==4) sub_0a2d450(host,sub);
    else if (msg==3) {
        if (at<bool>(sub,0x94)) call<void>(sub,0x18,3);
        else for (U32 i=0;i<at<U32>(sub,0x84);++i) {
            Item* child=sub_0a2d410(sub,i);
            if (child && call<bool>(child,0x40)) node(child)->vf_18(3);
        }
    }
}

// @func 0x00a2d650
void sub_0a2d650(Item* it,Menu* menu) {
    MenuAllocator scope;
    if (Menu* old=sub_0a2cf80(it)) call<void>(old,8);
    it->m_pSubMenu=menu;
    if (menu) at<Item*>(menu,0x30)=it;
}

// @func 0x00a2d790
Item* sub_0a2d790(Menu* menu) { return at<Item*>(menu,0x30); }

// @func 0x00a2d7a0
void sub_0a2d7a0(Item* it,const char* prefix) {
    if (!g_172e1a8) return;
    char path[256];
    toolPath(it,path,prefix);
    at<Callback>(it,0x90)(it,3);
    call<void>(it->m_pSubMenu,0x48,prefix?(const char*)path:nullptr);   // not tested for null [V 0xa2d808]
}

// @func 0x00a2d830
Menu* sub_0a2d830(Item* it,int i) { return i==0?it->m_pSubMenu:nullptr; }

// @func 0x00a2d840
void sub_0a2d840(Item* it,const char* name) {
    Node* n=node(it);
    // Q14: Evaluate the low configuration bit as a byte before comparing names.
    const uint8_t canVisit = (n->m_cfgFlags & 1) == 0;
    if (n->m_name && canVisit && !strcmp(name,n->m_name)) call<void>(it,0x20);
    if (it->m_pSubMenu) call<void>(it->m_pSubMenu,0x30,name);
}

// @func 0x00a2d8a0
void sub_0a2d8a0(Item* it) {
    // Everything, the sub-menu step included, is inside the flag test (all exits go to 0xa2d8f5).
    if (!(node(it)->m_cfgFlags&1)) return;
    node(it)->m_cfgFlags&=~1;
    if (auto cb=at<void(*)(Item*)>(it,0x68)) {
        cb(it);
        call<void>(it,0x48,(const char*)nullptr);
    }
    Menu* m=it->m_pSubMenu;
    if (m && (node(m)->m_cfgFlags&1) && at<bool>(m,0x94)) call<void>(m,0x38);
}

#include <strings.h>

// @func 0x00a2d900
void sub_0a2d900(Menu* m,const char* name,U32 a,U32 b) {
    Component(item(m),name);
    at<void**>(m,0)=vt_14ec1f8+2;
    at<int>(m,0x80)=0;
    at<int>(m,0x84)=0;
    at<bool>(m,0x88)=true;
    at<int>(m,0x8c)=b;
    at<int>(m,0x90)=a;
    at<bool>(m,0x94)=false;
    memset((U8*)m+0x98,0,24);
}
static void unlinkItem(Menu* m,Item*& link,int i) {
    Item* it=link;
    if (at<bool>(m,0x94)) node(it)->vf_18(1);
    node(it)->vf_18(2);
    link=nextItem(it);
    if (i<at<int>(m,0x80)) --at<int>(m,0x80);
    --at<int>(m,0x84);
    at<bool>(m,0x88)=true;
}

// @func 0x00a2da80
void sub_0a2da80(Menu* m) {
    MenuAllocator scope;
    while (Item* it=first(m)) { unlinkItem(m,first(m),0); call<void>(it,8); }
}

// @func 0x00a2d980
void sub_0a2d980(Menu* m) {
    at<void**>(m,0)=vt_14ec1f8+2;
    sub_0a2da80(m);
    if (at<bool>(m,0x94)) node(m)->vf_18(1);
    sub_0a28c60(item(m));
}

// @func 0x00a2db40
void sub_0a2db40(Menu* m) { sub_0a2d980(m); operator delete(m); }

// @func 0x00a2db60
U32 sub_0a2db60(Menu*) { return 0xffffffc8; }

// @func 0x00a2db70
U32 sub_0a2db70(Menu*) { return 0xd21e1e1e; }

// @func 0x00a2dc50
void sub_0a2dc50(Menu* m,Item* it) {
    ++at<int>(m,0x84);
    at<bool>(m,0x88)=true;
    if (at<bool>(m,0x94)) node(it)->vf_18(0);
}

// @func 0x00a2dd20
void sub_0a2dd20(Menu* m,Item* it,Item* after) {
    // The old link is read and replaced before the item's own next pointer is set.
    Item* old;
    if (after) {
        old=nextItem(after);
        nextItem(after)=it;
    } else {
        old=first(m);
        first(m)=it;
    }
    nextItem(it)=old;
    at<Menu*>(it,0x30)=m;
    sub_0a2dc50(m,it);
}

// @func 0x00a2db80
void sub_0a2db80(Menu* m,Item* it) {
    Item* prev=nullptr;
    Item* p=first(m);
    for (;p;p=nextItem(p)) {
        if (!node(p)->m_name || strcasecmp(node(it)->m_name,node(p)->m_name)<0) break;
        prev=p;
    }
    // Linked in place between `prev` and the item the search stopped at [V 0xa2dbd8..0xa2dbf7].
    if (prev) nextItem(prev)=it;
    else first(m)=it;
    nextItem(it)=p;
    at<Menu*>(it,0x30)=m;
    sub_0a2dc50(m,it);
}

// @func 0x00a2dc80
// Prepend: the item's links are set before the head is replaced.
void sub_0a2dc80(Menu* m,Item* it) {
    nextItem(it)=first(m);
    at<Menu*>(it,0x30)=m;
    first(m)=it;
    sub_0a2dc50(m,it);
}

// @func 0x00a2dcc0
// Append.  Links the item after the tail first and only then clears its next pointer
// (0xa2dce4/0xa2dcea, then 0xa2dced): appending the current tail again leaves the list
// unchanged instead of making the item point at itself.
void sub_0a2dcc0(Menu* m,Item* it) {
    Item* tail;
    Item* p=nullptr;
    Item** link=&first(m);
    do {
        tail=p;
        p=*link;
        link=&nextItem(p);
    } while (p);
    if (tail) nextItem(tail)=it;
    else first(m)=it;
    nextItem(it)=nullptr;
    at<Menu*>(it,0x30)=m;
    sub_0a2dc50(m,it);
}

// @func 0x00a2dd70
void sub_0a2dd70(Menu* m,Item* it) {
    Item** link=&first(m);
    for (int i=0;*link;++i) {
        if (*link==it) {
            unlinkItem(m,*link,i);
            MenuAllocator scope;
            call<void>(it,8);
            return;
        }
        link=&nextItem(*link);
    }
}

// @func 0x00a2de60
Item* sub_0a2de60(Menu* m,const char* name,int skip) {
    int n=skip;
    for (Item* p=first(m);p;p=nextItem(p))
        if (node(p)->m_name && !strcmp(node(p)->m_name,name) && n--<=0) return p;
    return nullptr;
}

// @func 0x00a2ded0
Item* sub_0a2ded0(Menu* m,U32 id,int skip) {
    for (Item* p=first(m);p;p=nextItem(p))
        if (at<U32>(p,0x48)==id && skip--<=0) return p;
    return nullptr;
}

// @func 0x00a2df00
void sub_0a2df00(Menu* m,const char* prefix) {
    if (!g_172e1a8) return;
    char path[512];
    if (prefix) sprintf(path,"%s%s|",prefix,node(m)->m_name);
    Unk_DMenuIter it;
    sub_0a32a70(&it,node(m));
    if (!sub_0a32a90(&it)) return;
    for (Node* n=sub_0a32ab0(&it);n;n=sub_0a32b00(&it)) {
        Node* child=n;
        if (call<bool>(n,0x40)) {
            if (auto cb=at<Callback>(n,0x90)) cb(item(n),3);
            child=call<Node*>(n,0x28,0);
        }
        if (child) call<void>(child,0x48,prefix?(const char*)path:nullptr);
    }
}

// @func 0x00a2e020
void sub_0a2e020() { if (g_172e1a8) toolMessage("{\"name\":\"gameStarted\"}"); }

// @func 0x00a2e050
void sub_0a2e050(Menu* m,int msg) {
    if (msg==0 || msg==1) {
        at<bool>(m,0x94)=msg==0;
        if (msg==0 && (node(m)->m_cfgFlags&1)) call<void>(m,0x38);
    } else if (msg!=3) return;
    for (Item* it=first(m);it;) {
        Item* next=nextItem(it);
        if (msg==3) {
            int interval=at<int>(it,0x80);
            int& remaining=at<int>(it,0x84);
            if (!interval) { it=next; continue; }
            if (remaining>=2) { --remaining; it=next; continue; }
            remaining=interval;
        }
        node(it)->vf_18(msg);
        it=next;
    }
}

// @func 0x00a2e120
Item* sub_0a2e120(Menu* m,int i) { return sub_0a2d410(m,i); }

// @func 0x00a2e160
void sub_0a2e160(Menu* m,const char* name) {
    Node* n=node(m);
    // Q14: Evaluate the low configuration bit as a byte before comparing names.
    const uint8_t canVisit = (n->m_cfgFlags & 1) == 0;
    if (n->m_name && canVisit && !strcmp(name,n->m_name)) n->vf_20();
    for (Item* it=first(m);it;it=nextItem(it)) call<void>(it,0x30,name);
}

// @func 0x00a2e1c0
void sub_0a2e1c0(Menu* m) {
    // The item loop is inside the flag test too (the test exits to 0xa2e218, the ret).
    if (!(node(m)->m_cfgFlags&1)) return;
    node(m)->m_cfgFlags&=~1;
    if (auto cb=at<void(*)(Menu*)>(m,0x68)) {
        cb(m);
        call<void>(m,0x48,(const char*)nullptr);
    }
    for (Item* p=first(m);p;) {
        Item* next=nextItem(p);
        if (node(p)->m_cfgFlags&1) call<void>(p,0x38);
        p=next;
    }
}

// @func 0x00a2e220
void sub_0a2e220(Menu*,void* ctx,int x,int y,int* w,int* h,bool measureOnly) {
    *w=width(0," [MORE]");
    *h=fontHeight(0);
    if (!measureOnly) sub_0a28780(ctx,0xffffffc8," [MORE]",x,y);
}

// @func 0x00a2e5c0
int sub_0a2e5c0(Menu* m,Item* target) {
    int i=0;
    for (Item* p=first(m);p;p=nextItem(p),++i) if (p==target) return i;
    return -1;
}
// The index type follows each caller: int in the step loops (jge), U32 in sub_0a2f2a0 (jae).
// Q14: the index is taken by reference so the bound test keeps the order `index < first row`.
template<typename T> static bool selectIndex(Menu* m,const T& index) {
    at<int>(m,0x80)=index;
    if (index<at<int>(m,0xa0)) at<int>(m,0xa0)=index;
    at<bool>(m,0x88)=true;
    Item* it=sub_0a2d410(m,index);
    return it && call<bool>(it,0x68) && !(node(it)->m_cfgFlags&16);
}

// @func 0x00a2f110
void sub_0a2f110(Menu* m,int step) {
    while (int n=at<int>(m,0x84)) {
        int i=at<int>(m,0x80)-step;
        if (i<0 && step>4) i=0;
        while (i<0) i+=n;
        if (selectIndex(m,i)) return;
        step=1;
    }
}

// @func 0x00a2f1d0
void sub_0a2f1d0(Menu* m,int step) {
    while (int n=at<int>(m,0x84)) {
        int i=at<int>(m,0x80)+step;
        if (i>=n) i=step>=5?n-1:i%n;
        if (selectIndex(m,i)) return;
        step=1;
    }
}

// @func 0x00a2f2a0
void sub_0a2f2a0(Menu* m,U32 index) {
    U32 n=at<U32>(m,0x84);
    if (n && !selectIndex(m,index<n?index:n-1)) sub_0a2f1d0(m,1);
}

// @func 0x00a2f390
Item* sub_0a2f390(Menu* m) { return sub_0a2d410(m,at<int>(m,0x80)); }

// @func 0x00a2f3d0
U32 sub_0a2f3d0(Menu* m) { return at<U32>(m,0x80); }

// @func 0x00a2f3e0
Item* sub_0a2f3e0(Menu* m) {
    Item* parent=at<Item*>(m,0x30);
    if (!parent || !call<bool>(parent,0x40)) parent=nullptr;
    return parent;
}

// @func 0x00a2f410
Menu* sub_0a2f410(Menu* m) {
    Item* parent=sub_0a2f3e0(m);
    return parent?at<Menu*>(parent,0x30):nullptr;
}


// @func 0x00a2f440
void sub_0a2f440(void* host,const char* name,U32 mode,U32 flags) {
    Component(item(host),name);
    at<void**>(host,0)=vt_14ec268+2;
    at<int>(host,0x80)=flags;
    memset((U8*)host+0x88,0,32);
    at<bool>(host,0xa8)=false;
    at<bool>(host,0xa9)=true;
    memset((U8*)host+0xac,0,21);  // Overlapping clears end at +0xc0 inclusive.
    at<int>(host,0xc4)=mode;
    at<int>(host,0x2d0)=0;
    at<int>(host,0x2d4)=0;
}
static void destroyRoot(U8* host) {
    if (rootMenu(host)) {
        MenuAllocator scope;
        if (Menu* m=rootMenu(host)) call<void>(m,8);
    }
}

// @func 0x00a2f4d0
void sub_0a2f4d0(U8* host) {
    at<void**>(host,0)=vt_14ec268+2;
    destroyRoot(host);
    sub_0a28c60(item(host));
}

// @func 0x00a2f550
void sub_0a2f550(U8* host) { sub_0a2f4d0(host); operator delete(host); }

// @func 0x00a2f5e0
void sub_0a2f5e0(void* owner,Menu* menu) {
    U8* host=(U8*)owner;
    if (!menu || menu==rootMenu(host)) return;
    destroyRoot(host);
    rootMenu(host)=menu;
    nextMenu(menu)=nullptr;
    at<bool>(menu,0x88)=true;
    at<U8*>(menu,0x78)=host;
    node(menu)->vf_18(0);
}

// @func 0x00a2f670
Menu* sub_0a2f670(U8* host) {
    // The root menu is not tested for null [V 0xa2f683].
    Menu* p=rootMenu(host);
    while (Menu* next=nextMenu(p)) p=next;
    return p;
}

// @func 0x00a2f6a0
void sub_0a2f6a0(U8* host) {
    Menu* last=rootMenu(host);
    if (!last) return;
    Menu* next=nextMenu(last);
    if (!next) return;
    Menu* parent;
    do {
        parent=last;
        last=next;
        next=nextMenu(last);
    } while (next);
    if (parent) { call<void>(last,0x18,1); nextMenu(parent)=nullptr; }
}

// @func 0x00a2f6f0
void sub_0a2f6f0(U8* host,int msg) {
    if (msg==0) {
        if (host[0xa8]) return;
        host[0xa8]=1;
        at<int>(host,0xac)=at<int>(g_1524a70.field_18,0x130);
    } else if (msg==1) {
        if (!host[0xa8]) return;
        host[0xa8]=0;
    } else if (msg!=3) return;
    if (rootMenu(host)) node(rootMenu(host))->vf_18(msg);
}

// @func 0x00a30440
void sub_0a30440(Node* n) {
    if ((n->m_cfgFlags&12)==4) n->m_cfgFlags&=~4;
    else {
        if (n->m_cfgFlags&8) return;
        g_172e1b0.m_text[0]=0;
        g_172e1b0.m_pItem=n;
        n->vf_18(7);
        if (!g_172e1b0.m_text[0]) return;
        n->m_cfgFlags|=4;
    }
    call<void>(g_1524a70.field_20,0x20);
}

// @func 0x00a304b0
Menu* sub_0a304b0(U8* host,int index) {
    if (index<0) return nullptr;
    Menu* m=rootMenu(host);
    for (;index>0 && m;--index) m=nextMenu(m);
    return m;
}

// @func 0x00a304f0
void sub_0a304f0(U8* host,const char* name) {
    Node* n=node(host);
    // Q14: Evaluate the low configuration bit as a byte before comparing names.
    const uint8_t canVisit = (n->m_cfgFlags & 1) == 0;
    if (n->m_name && canVisit && !strcmp(name,n->m_name)) n->vf_20();
    for (Menu* m=rootMenu(host);m;m=nextMenu(m)) call<void>(m,0x30,name);
}

// @func 0x00a30550
void sub_0a30550(Node* n) { n->m_cfgFlags|=1; }

// @func 0x00a30560
void sub_0a30560(U8* host) {
    Node* n=node(host);
    if (!(n->m_cfgFlags&1) || host[0xa8]) return;
    n->m_cfgFlags&=~1;
    if (auto cb=at<void(*)(U8*)>(host,0x68)) {
        cb(host);
        call<void>(host,0x48,(const char*)nullptr);
    }
    Menu* m=rootMenu(host);
    if (m && (node(m)->m_cfgFlags&1) && at<bool>(m,0x94)) call<void>(m,0x38);
}

// @func 0x00a30870
void sub_0a30870(Unk_1568970* mgr,U32 enabled) {
    if (at<U8>(mgr,0x15)!=U8(enabled)) {
        at<U8>(mgr,0x15)=enabled;
        at<int>(mgr,0x1c)=0;
    }
}

// @func 0x00a307a0
void sub_0a307a0(Unk_1568970* mgr,U8* host) {
    if (sub_09b32f0()) return;
    U8*& active=at<U8*>(mgr,0x20);
    if (active==host) return;
    if (active && active[0xa8]) node(active)->vf_18(1);
    active=host;
    if (host) {
        node(host)->vf_18(0);
        if (at<bool>(mgr,8) && !(host[0x80]&1) && at<U8>(mgr,0x15)!=1) {
            sub_0a30870(mgr,1);
            sub_0bac080(true);
        }
    } else {
        sub_0a30870(mgr,at<U8>(mgr,9));
        sub_0bac080(false);
    }
}

// @func 0x00a30650
void sub_0a30650(Unk_1568970* mgr,U32 index) {
    U8* host=(&at<U8*>(mgr,0x28))[(U64)index];   // index zero-extended, scaled in 64 bits
    if (!host) return;
    if (host!=at<U8*>(mgr,0x20)) {
        at<bool>(rootMenu(host),0x88)=true;
        sub_0a307a0(mgr,host);
    } else {
        void* frame=g_1524a70.field_18;
        if (at<int>(frame,0x130)-at<int>(host,0xac)<int(at<float>(frame,0x24)*.1f*300)) return;
        sub_0a307a0(mgr,nullptr);
        sub_0a30870(mgr,0);
    }
}

// @func 0x00a31570
void sub_0a31570(Unk_1568970* mgr,bool flag) {
    int& count=at<int>(mgr,0x1c);
    if (flag && count>0) { --count; flag=false; }
    at<bool>(mgr,0x18)=flag;
}

// @func 0x00a31720
bool sub_0a31720(Item*,int msg) {
    auto mgr=(Unk_1568970*)g_1524a70.field_20;
    bool flag=at<bool>(mgr,8);
    if (msg==4) { flag=!flag; at<bool>(mgr,8)=flag; sub_0a30870(mgr,flag); }
    return flag;
}

// @func 0x00a31780
void sub_0a31780(Unk_1568970* mgr,const char* name) {
    for (int i=0;i<2;++i)
        if (void* host=at<void*>(mgr,0x28+8*i)) call<void>(host,0x30,name);
}

// @func 0x00a317c0
bool sub_0a317c0(Item* it,int msg) {
    U8& value=*(U8*)it->m_data;
    if (msg==4) value^=1;
    return value!=0;
}

// @func 0x00a317e0
bool sub_0a317e0(Item* it,int msg) {
    int& value=*(int*)it->m_data;
    if (msg==4) value=!value;
    else if (msg==6) {
        Unk_ParserNode* node=g_172e3b8;   // loaded once for both calls [V]
        if (sub_0be7470(node)) value=sub_0be7bb0(node)!=0;
    }
    else if (msg==7) sub_0a28a30(&g_172e1b0,value!=0);
    return value!=0;
}

// @func 0x00a31880
bool sub_0a31880(Item* it,int msg) {
    bool* value=(bool*)it->m_data;   // returned as loaded, without a 0/1 test [V 0xa3190a]
    if (msg==4) *value^=1;
    else if (msg==6) {
        Unk_ParserNode* node=g_172e3b8;   // loaded once for both calls [V]
        if (sub_0be7470(node)) *value=sub_0be7bb0(node)!=0;
    } else if (msg==7) sub_0a28a30(&g_172e1b0,*value);
    sub_0bcb980((U8*)value,(U8*)value);   // on every message [V 0xa318ff]
    return *value;
}
template<class T> static bool bitMessage(T& word,T mask,int msg) {
    bool value=(word&mask)!=0;
    if (msg==4) {
        value=!value;
        word^=mask;
    } else if (msg==6) {
        Unk_ParserNode* node=g_172e3b8;   // loaded once for both calls [V]
        if (sub_0be7470(node)) {
            bool loaded=sub_0be7bb0(node)!=0;
            if (loaded!=value) {
                value=loaded;
                word^=mask;
            }
        }
    } else if (msg==7) sub_0a28a30(&g_172e1b0,value);
    return value;
}

// @func 0x00a31920
bool sub_0a31920(Item* it,int msg) {
    U32 bit=at<U32>(it,0x48);
    return bitMessage(((U32*)it->m_data)[bit/32],1u<<(bit%32),msg);
}

// @func 0x00a31a10
bool sub_0a31a10(Item* it,int msg) {
    U32 bit=at<U32>(it,0x48);
    return bitMessage(((U64*)it->m_data)[bit/64],U64(1)<<(bit%64),msg);
}

// @func 0x00a31b00
bool sub_0a31b00(Item* it,int msg) { return bitMessage(*(U32*)it->m_data,at<U32>(it,0x48),msg); }
static bool radioMessage(Item* it,int msg,bool updateDefault) {
    U32& value=*(U32*)it->m_data;
    if (msg==4) value=at<U32>(it,0x48);
    else if (msg==6) {
        Unk_ParserNode* node=g_172e3b8;   // loaded once for both calls [V]
        if (sub_0be7470(node)) value=sub_0be7bb0(node);
    } else if (msg==7) sub_0a28a30(&g_172e1b0,value);
    if (updateDefault) sub_0bcba40((int*)&value,(int*)&value);   // on every message [V 0xa31d03]
    return value==at<U32>(it,0x48);
}

// @func 0x00a31be0
bool sub_0a31be0(Item* it,int msg) { return radioMessage(it,msg,false); }

// @func 0x00a31c80
bool sub_0a31c80(Item* it,int msg) { return radioMessage(it,msg,true); }

// @func 0x00a31d30
int sub_0a31d30(Item* it,int msg,int next) {
    int& value=*(int*)it->m_data;
    int mask=at<int>(it,0x48);
    if (msg==4) value=(value&~mask)|(next&mask);
    else if (msg==6) {
        Unk_ParserNode* node=g_172e3b8;   // loaded once for both calls [V]
        if (sub_0be7470(node)) value=(value&~mask)|(sub_0be7bb0(node)&mask);
    }
    else if (msg==7) sub_0a28a30(&g_172e1b0,value);
    return value&mask;
}

// @func 0x00a31de0
double sub_0a31de0(Item* it,int msg,double next) {
    double& value=*(double*)it->m_data;
    if (msg==4) value=next;
    else if (msg==6) {
        Unk_ParserNode* node=g_172e3b8;   // loaded once for both calls [V]
        if (sub_0be7a40(node)) value=sub_0be7d00(node);
    }
    else if (msg==7) sub_0a28840(&g_172e1b0,value);
    return value;
}


// @func 0x00a305d0
bool sub_0a305d0() { return false; }
using Win=Unk_WindowContext;
static int screen(int offset) { return at<int>(&g_179f820,offset); }
static U16& boxW(void* p) { return at<U16>(p,0x44); }
static U16& boxH(void* p) { return at<U16>(p,0x46); }
static I16& boxX(void* p) { return at<I16>(p,0x40); }
static I16& boxY(void* p) { return at<I16>(p,0x42); }
static const char* heading(Menu* m) { return node(m)->m_name?node(m)->m_name:"unnamed"; }

// @func 0x00a2e310
bool sub_0a2e310(Menu* m,Win*,bool scroll,U32 limit) {
    int& end=at<int>(m,0xa4);
    end=0;
    U32 w=width(0,heading(m));
    U32 h=at<int>(m,0x90)?6:fontHeight(0)+18;
    U32 moreW=width(0," [MORE]"), moreH=fontHeight(0);
    int index=0;
    Item* p=first(m);
    if (scroll && at<int>(m,0xa0)>0) {
        if (w<moreW) w=moreW;
        h+=moreH;
        while (p && index<at<int>(m,0xa0)) {
            if (w<boxW(p)) w=boxW(p);
            p=nextItem(p); ++index;
        }
    }
    bool fits=true,full=false;
    for (;p;p=nextItem(p),++index) {
        if (node(p)->m_cfgFlags&16) continue;
        if (w<boxW(p)) w=boxW(p);
        if (full) continue;
        if (scroll && h+boxH(p)+moreH>limit) {
            if (w<moreW) w=moreW;
            if (at<int>(m,0x80)>=index) fits=false;
            full=true;
            h+=moreH;
        } else {
            end=index+1;
            h+=boxH(p);
        }
    }
    measure(item(m),w+10,h);
    return fits;
}

// @func 0x00a2e600
int sub_0a2e600(Menu* m,Win* ctx,int x,int y) {
    x-=boxX(m); y-=boxY(m);
    if (x<0 || U32(y)>boxH(m) || x>boxW(m)) return -1;
    int top=at<int>(m,0x90)?6:fontHeight(0)+10;
    if (y<top) return -1;
    int w,h;
    sub_0a2e220(m,ctx,0,0,&w,&h,true);
    int i=at<int>(m,0xa0);
    if (i>0) top+=h;
    else i=0;
    if (y<top) return -1;
    for (Item* p=sub_0a2d410(m,i);p;p=nextItem(p),++i) {
        int bottom=top+boxH(p);
        if (y<bottom) {
            sub_0ac50e0(ctx,~0u,boxX(m),boxY(m)+top,boxX(m)+boxW(m),boxY(m)+bottom);
            return i;
        }
        if (i>=at<int>(m,0xa4)) return 0;
        top=bottom;
    }
    return -1;
}

// @func 0x00a2e840
void sub_0a2e840(Menu* m,Win* ctx,int x,int y) {
    at<bool>(m,0x88)=false;
    for (Item* p=first(m);p;p=nextItem(p)) {
        call<void>(p,0x10,at<int>(m,0x90));
        boxW(p)=I64(boxW(p)*g_1525108);
        boxH(p)=I64(boxH(p)*g_1525108);
    }
    sub_0a2e310(m,ctx,false,screen(0x50)-y);
    auto mgr=g_1524a70.field_20;
    if (at<bool>(mgr,13)) x=screen(0x4c)-at<int>(mgr,16)-boxW(m);
    int& start=at<int>(m,0xa0);
    if (boxH(m)+y<screen(0x50)) start=0;
    else {
        if (start>at<int>(m,0x80)) start=at<int>(m,0x80);
        while (!sub_0a2e310(m,ctx,true,screen(0x50)-y)) ++start;
    }
    boxX(m)=x; boxY(m)=y;
}
static void drawItem(Menu* m,Item* p,Win* ctx,int x,int y,bool selected) {
    int mode=at<int>(m,0x90);
    call<void>(p,0x60,ctx,int(boxX(p)),int(boxY(p)),selected,mode);
    call<void>(p,0x88,ctx,boxX(m)+boxW(m)-13,int(boxY(p)),selected);
    if (selected) { boxX(p)=x; boxY(p)=y; }
    call<void>(p,0x80,ctx,int(boxX(p)),int(boxY(p)),selected,mode,int(boxW(m)));
}

// @func 0x00a2e9f0
void sub_0a2e9f0(Menu* m,Win* ctx,int x,int y) {
    if (at<int>(m,0x90)) {
        if (sub_0a28d60(item(m))[0x80]&4) {
            sub_0ac50e0(ctx,0xdc03080b,0,0,screen(8),100);
            sub_0ac50e0(ctx,0xdc03080b,0,screen(12)-100,screen(8),screen(12));
        }
        sub_0ac50e0(ctx,0xa0143250,x,y,x+boxW(m),y+boxH(m));
        float k=g_1525108;
        sub_0bada70(ctx,~0u,7,"%s",(screen(0x3c)+150)*k,(screen(0x40)+120)*k,k*1.5f,k*1.5f,node(m)->m_name);
        int flags=at<int>(m,0x8c);
        if (flags&3) {
            int bottom=screen(0x48)-120-fontHeight(1);
            const char* text=sub_0be50f0(&g_1a89460,(flags&1)?0xfbf811dd:0x763e12ac);
            sub_0a28780(ctx,~0u,text,screen(0x3c)+150,bottom);
        }
    } else {
        sub_0ac50e0(ctx,0xd21e1e1e,x+1,y,x+boxW(m)-1,y+boxH(m)-2);
        sub_0ac55d0(ctx,~0u,x,y,x+boxW(m)-1,y+boxH(m)-1);
        x+=5;
    }
    y+=3;
    if (!at<int>(m,0x90)) {
        sub_0a28780(ctx,0xffffffc8,heading(m),x,y);
        y+=fontHeight(0)+3;
        sub_0ac4e40(ctx,0xff808080,boxX(m)+3,y,boxX(m)+boxW(m)-4,y);
        y+=3;
    }
    int w,h,i=0;
    Item* p=first(m);
    if (at<int>(m,0xa0)>0) {
        sub_0a2e220(m,ctx,x,y,&w,&h,false);
        y+=h;
        while (p && i<at<int>(m,0xa0)) { p=nextItem(p); ++i; }
    }
    Item* selected=nullptr;
    int row=0;
    for (;p;p=nextItem(p),++i) {
        if (node(p)->m_cfgFlags&16) continue;
        if (i>=at<int>(m,0xa4)) { sub_0a2e220(m,ctx,x,y,&w,&h,false); break; }
        boxX(p)=x; boxY(p)=y;
        if (at<int>(m,0x90)==1) {
            call<void>(p,0x10,1);
            if (call<bool>(p,0x70)) boxX(p)+=(boxW(m)-boxW(p))/2;
        }
        if (i==at<int>(m,0x80)) { selected=p; row=y; }
        else drawItem(m,p,ctx,x,y,false);
        y+=boxH(p);
    }
    if (selected) drawItem(m,selected,ctx,x,row,true);
    if (auto fn=at<void(*)(Win*,Menu*)>(m,0xa8)) fn(ctx,m);
}

// @func 0x00a2e990
bool sub_0a2e990(Menu* m,Win* ctx,int x,int y,bool force) {
    bool update=force||at<bool>(m,0x88);
    if (update) sub_0a2e840(m,ctx,x,y);
    DMenuBox box=nodeBox(m);
    sub_0a2e9f0(m,ctx,box.x,box.y);
    return update;
}

// @func 0x00a2f790
void sub_0a2f790(U8* host,Win* ctx) {
    int x=screen(0x3c),y=screen(0x40);
    bool update=false;
    for (Menu* m=rootMenu(host);m;m=nextMenu(m)) {
        if (nextMenu(m)) continue;
        if (at<int>(host,0xc4)) {
            sub_0a2e840(m,ctx,x,y);
            x=screen(0x3c)+(screen(0x34)-boxW(m))/2;
            y=screen(0x40)+(screen(0x38)-boxH(m))/2;
            sub_0a2e9f0(m,ctx,x+at<int>(host,0xc8),y+at<int>(host,0xcc));
        } else update=sub_0a2e990(m,ctx,x,y,update);
    }
}

// @func 0x00a30220
void sub_0a30220(U8* host,Win* ctx) {
    Menu* m=sub_0a2f670(host);
    if (!m) return;
    void* frame=g_1524a70.field_18;
    int i=sub_0a2e600(m,ctx,int(at<float>(frame,0x31c)),int(at<float>(frame,0x320)));
    if (i<0) return;
    if (at<bool>(frame,0x344)) sub_0a2f2a0(m,i);
    int buttons=at<int>(frame,0x32c);
    if (buttons&1) {
        sub_0a2f2a0(m,i);
        if (Item* p=sub_0a2f390(m)) node(p)->vf_18(4);
    } else if (buttons&4) sub_0a2f6a0(host);
    else if (int wheel=at<int>(frame,0x340)) {
        sub_0a2f2a0(m,i);
        if (Item* p=sub_0a2f390(m))
            for (U32 j=0;j<(wheel>0?U32(wheel):0u-U32(wheel));++j) node(p)->vf_18(wheel>0?10:11);
    }
}


// @func 0x00a2f940
void sub_0a2f940(U8* host) {
    Menu* m=sub_0a2f670(host);
    if (!m) return;
    U8* pad=sub_0a2aa70(host);
    U8* keys=sub_0a2aab0(host);
    int wheel=at<int>(keys,0x18);
    if (!wheel) wheel=at<int>(keys,0x10);
    int step=wheel<0?-wheel:wheel?wheel:1;
    U32 buttons=at<U32>(pad,0xd0),k=at<U32>(keys,0);
    if (at<int>(host,0xc4)==1) {
        Item* p=sub_0a2f390(m);
        if (wheel<0 || (buttons&1)) sub_0a2f110(m,step);
        else if ((buttons&4)||(k&0x2000)) { if (p) node(p)->vf_18(8); }
        else if (wheel>0 || (buttons&2)) sub_0a2f1d0(m,step);
        else if ((buttons&8)||(k&0x4000)) { if (p) node(p)->vf_18(9); }
        else if ((buttons&32)||(k&0x200)) {
            if (p) { g_172e4d5=0; node(p)->vf_18(4); }
        } else if ((buttons&128)||(k&0x800)) sub_0a2f6a0(host);
        return;
    }
    if (buttons&1) sub_0a2f110(m,1);
    else if (buttons&4) sub_0a2f110(m,5);
    else if (buttons&2) sub_0a2f1d0(m,1);
    else if (buttons&8) sub_0a2f1d0(m,5);
    else if (wheel<0) sub_0a2f110(m,step);
    else if (wheel>0) sub_0a2f1d0(m,step);
    else if ((buttons&32)||(k&0x200)) {
        if (Item* p=sub_0a2f390(m)) { g_172e4d5=(k&0x200)!=0; node(p)->vf_18(4); }
    } else {
        bool swap=at<bool>(g_1524a70.field_20,12);
        if ((buttons&(swap?128:64))||(k&0x800)) sub_0a2f6a0(host);
        else if ((buttons&(swap?64:128))||(k&0x4000))
            if (Item* p=sub_0a2f390(m)) sub_0a30440(node(p));
    }
}

// @func 0x00a2f8b0
void sub_0a2f8b0(U8* host,Win* ctx) {
    if (!host[0xa8]) return;
    call<void>(host,0x38);
    node(host)->vf_18(3);
    if (Item* it=at<Item*>(host,0xb0))
        at<EditFn>(host,0xb8)(it,at<U8*>(host,0x98),(U8*)g_1524a70.field_18+0x31c,at<U8*>(host,0xa0));
    else {
        sub_0a2f940(host);
        sub_0a30220(host,ctx);
    }
    if (host[0xa9]) sub_0a2f790(host,ctx);
}

// @func 0x00a30890
void sub_0a30890(Unk_1568970* mgr) {
    auto kb=(Unk_Keyboard*)((U8*)g_1524a70.field_18+0x1a90);
    if (!at<bool>(kb,0)) return;
    U64 down=0,held=0;
    for (int i=0;i<4;++i) {
        down|=at<U64>(kb,8+i*8);
        held|=at<U64>(kb,0x48+i*8);
    }
    if (!down && !held) return;
    auto pressed=[&](int k) { return at<U64>(kb,8+(k/64)*8)&(U64(1)<<(k%64)); };
    U8*& active=at<U8*>(mgr,0x20);
    if (down) {
        struct { U8 mode; int zero,time; float x,y,z,scale; } printer={
            1,0,int(g_1525104*300)*65536,390,260,0,1.5f};
        for (int i=0;i<2;++i) {
            U8* host=at<U8*>(mgr,0x28+i*8);
            if (!host) continue;
            Unk_DMenuIter it;
            sub_0a32a70(&it,node(host));
            while (Node* n=sub_0a32bd0(&it)) {
                U8 key=at<U8>(n,0x70);
                if (!key || !pressed(key)) continue;
                if (bool(n->m_cfgFlags&32)!=kb->sub_0a4dd10() ||
                    bool(n->m_cfgFlags&64)!=kb->sub_0a4dd30()) continue;
                g_172e4d4=1;
                n->vf_18(4);
                if (call<bool>(n,0x40) && active!=host) sub_0a30650(mgr,i);
                g_172e4d4=0;
                if (g_1525100) call<void>(n,0x50,&printer);
            }
        }
    }
    if (active && active[0xa8]) {
        if (at<U8>(kb,0x4c)&1) {
            Item* p=sub_0a2f390(sub_0a2f670(active));
            for (int k=1;k<128;++k) if (k!=32 && pressed(k)) {
                at<U8>(p,0x70)=k;
                node(p)->m_cfgFlags=(node(p)->m_cfgFlags&~0x60)|(kb->sub_0a4dd10()<<5)|(kb->sub_0a4dd30()<<6);
                call<void>(mgr,0x20);
            }
        }
        if (at<U8>(kb,0x5c)&128) {
            Item* p=sub_0a2f390(sub_0a2f670(active));
            at<U8>(p,0x70)=0;
            node(p)->m_cfgFlags&=~0x60;
            call<void>(mgr,0x20);
        }
    }
    if (at<U8>(kb,0x1b)&1) sub_0a30650(mgr,1);
}
struct MenuWindow {
    alignas(16) U8 storage[96];
    MenuWindow(bool enable) { sub_0ac4b90(storage,enable,0); }
    ~MenuWindow() { sub_0ac4d90(storage); }
    operator Win*() { return (Win*)storage; }
};

// @func 0x00a311d0
void sub_0a311d0() {
    static int last=at<int>(g_1524a70.field_18,0x130);
    static bool blink;
    int now=at<int>(g_1524a70.field_18,0x130);
    if (now-last>=90) { last=now; blink=!blink; }
    if (!blink) return;
    MenuWindow ctx(true);
    int x1=screen(0x44)-6,y1=screen(0x48)-10;
    int x=x1-width(0,"PAUSED")-4,y=y1-fontHeight(0)-4;
    sub_0ac50e0(ctx,0xbe141414,x,y,x1,y1);
    sub_0ac55d0(ctx,0xffc0c0c0,x,y,x1,y1);
    sub_0a28780(ctx,~0u,"PAUSED",x+4,y+2);
}

// @func 0x00a313f0
void sub_0a313f0(Unk_1568970* mgr) {
    MenuWindow ctx(true);
    bool active=at<void*>(mgr,0x20)!=nullptr;
    int x=screen(0x3c),y=screen(0x40);
    int r=x+width(0,"DEBUG")+4,b=y+fontHeight(0)+4;
    sub_0ac50e0(ctx,0xbe141414,0,0,r,b);
    sub_0ac55d0(ctx,0xffc0c0c0,0,0,r,b);
    if (!active) sub_0a28780(ctx,~0u,"DEBUG",x-4,y-2);
}

// @func 0x00a30ce0
void sub_0a30ce0(void* owner) {
    auto mgr=(Unk_1568970*)owner;
    U8* f=(U8*)g_1524a70.field_18;
    U8* game=(U8*)g_1524a70.field_00;
    auto pad=(Unk_Joypad*)(f+(g_1743030?0xb40:0x830));
    auto command=[&](U32 id){ return sub_0a44b40(pad,id,true); };
    if ((f[0x769]&16) && game[0x2e81]) game[0x2e85]^=1;
    bool second=command(0x0eb43c86)||(f[0x1b2d]&&command(0xcc1c4a7c))||(f[0x768]&2);
    bool firstMenu=command(0x6762f278)||command(0x5ec5f114);
    if (f[0x1b2d]) firstMenu=command(0x6762f278)||command(0x135315b4);
    if (second && game[0x2e81]) sub_0a30650(mgr,1);
    else if ((firstMenu||(f[0x768]&1)) && game[0x2e81]) sub_0a30650(mgr,0);
    else {
        if (U8* host=at<U8*>(mgr,0x20)) {
            if ((command(0x91409250)||game[0x2ea0]) &&
                at<int>(f,0x130)-at<int>(host,0xac)>=int(at<float>(f,0x24)*.1f*300))
                sub_0a307a0(mgr,nullptr);
        } else {
            if (game[0x2e81] && (at<bool>(mgr,0x17)||call<bool>(game,0x10)) &&
                (command(0x2a377978)||command(0xc1901ccb)||(f[0x768]&4)))
                sub_0a30870(mgr,!at<bool>(mgr,0x15));
            if (command(0x81873317) && game[0x2e81]) game[0x2e85]^=1;
        }
        if ((at<bool>(mgr,11) && command(0xd00550f6) && game[0x2e81]) || game[0x2ea0])
            sub_0a30870(mgr,0);
    }
    if (at<bool>(mgr,0x17) && at<bool>(mgr,10) &&
        !at<int>(at<void*>(&g_1524a70,0x98),8) && game[0x2e81]) sub_0a311d0();
    for (int i=0;i<2;++i) if (U8* host=at<U8*>(mgr,0x28+i*8)) {
        MenuWindow ctx(!g_181a770[0x74b]);
        sub_0a2f8b0(host,ctx);
    }
    if (f[0x318]) sub_0a30890(mgr);
}
static void pauseChannels(U32& reasons,U32 channels,bool enable,void (*pause)(void*),void (*resume)(void*)) {
    if (enable) {
        if (!reasons) {
            sub_07219a0(&g_1622210,channels);
            if (pause) pause(&g_1622210);
        }
        reasons|=1;
    } else if (!(reasons&=~1u)) {
        sub_07219b0(&g_1622210,channels);
        if (resume) resume(&g_1622210);
    }
}

// @func 0x00a31590
bool sub_0a31590(Unk_1568970* mgr) {
    U8* p=(U8*)mgr;
    U8 prev=p[0x17];
    if (!call<bool>(g_1524a70.field_00,0x18)) p[0x15]=p[0x18]=0;
    p[0x14]=p[0x17]; p[0x17]=p[0x16]; p[0x16]=p[0x15];
    p[0x1a]=p[0x19]; p[0x19]=p[0x18];
    if (p[0x18]) p[0x16]=0;
    if (prev!=p[0x17]) {
        pauseChannels(g_172e190,0xffff1fd5,p[0x17],sub_07239f0,sub_0723a10);
        pauseChannels(g_172e194,2,p[0x17],sub_0723a00,sub_0723a20);
        pauseChannels(g_172e198,40,p[0x17],nullptr,nullptr);
    }
    return prev!=p[0x17];
}
