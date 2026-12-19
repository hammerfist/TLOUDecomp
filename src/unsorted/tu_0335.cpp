// TU 335, 0x0289bf0..0x0289f0b, 7 functions. No source path string.
// game/camera inferred from neighbouring units. Reconstructed by gplead.
#include "unk/camera.h"


#include <stdio.h>
#include <string.h>
struct Unk_156a488_target;
extern Unk_156a488_target* g_156a488;
struct Unk_ViewList {
    Unk_Mat44 views[64];
    I32 current,count;
};
extern Unk_ViewList g_1588bd0;


// @func 0x00289bf0
void sub_0289bf0(Unk_ViewList* p) {
    char path[256];   // Q14: declared at function scope: the original sets up the frame before the test
    p->current=p->count=0;
    if (g_156a488) {
        auto root=(char*)g_156a488+0x918;
        auto name=*(const char**)((U8*)g_156a488+16);
        if (name) snprintf(path,sizeof path,"%s/cfg/views-%s.cfg",root,name);
        else snprintf(path,sizeof path,"%s/cfg/views.cfg",root);
    }
}

// @func 0x00289c70
void sub_0289c70(Unk_ViewList*) {}

// @func 0x00289c80
void sub_0289c80(Unk_ViewList* p,int index) {
    if (index==-1) {
        if (p->count==64) return;
        index=p->count++;
    }
    auto& m=p->views[index];
    auto& loc=g_172db10[0].m_loc;
    auto q=loc.m_rot.m;
    auto twice=q+q;
    auto sq=q*twice;
    auto a=_mm_permute_ps(q,9),b=_mm_permute_ps(q,18);
    auto w=UnkV_Splat3(twice);
    auto diagonal=_mm_set1_ps(1)-_mm_permute_ps(sq,9)-_mm_permute_ps(sq,18);
    auto minus=a*twice-b*w,plus=b*twice+a*w;
    m.row[0]=_mm_setr_ps(diagonal[0],plus[1],minus[2],0);
    m.row[1]=_mm_setr_ps(minus[0],diagonal[1],plus[2],0);
    m.row[2]=_mm_setr_ps(plus[0],minus[1],diagonal[2],0);
    m.row[3]=_mm_blend_ps(loc.m_pos.m,_mm_set1_ps(1),8);
    p->current=index;
}

// @func 0x00289d90
void sub_0289d90(Unk_ViewList* p,int index) {
    if (!p->count) return;
    if (index==-1) index=p->current;
    if (index>63) return;
    memmove(p->views+index,p->views+index+1,(p->count-index-1)*sizeof(Unk_Mat44));
    p->count--;
    if (p->current==p->count) p->current=0;   // Q14: decrement, then compare current with count (operand order of the image)
}

// @func 0x00289e10
void sub_0289e10(Unk_ViewList* p,int index) {
    if (!p->count) return;
    if (index==-1) index=p->current;
    Locator loc;
    sub_0c6f650((Unk_PosRot*)&loc,p->views[index]);
    sub_074a110(sub_0748060(0),&loc,true);
    p->current=index;
}

// @func 0x00289e80
void sub_0289e80(Unk_ViewList*) {}

// @func 0x00289e90
void sub_0289e90() { sub_0289bf0(&g_1588bd0); }
