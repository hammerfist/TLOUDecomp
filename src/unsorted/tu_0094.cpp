// TU 94, game/ai, 0x8baf0..0x8c130, 9 functions. pending4.

#include "unk/game-ai.h"
#include "unk/ndlib-util.h"
#include "unk/bound-frame.h"

void sub_0bf8bb0(Unk_Bitmap2d128*,const Unk_Bitmap2d128*);
void sub_0bf8bf0(Unk_Bitmap2d128*,const Unk_Bitmap2d128*);
void sub_0bfa1b0(Unk_RowSpans128*,const Unk_Vec4&,const Unk_Vec4&);
void sub_0bfa740(Unk_Bitmap2d128*,const Unk_Vec4&,const Unk_Vec4&,bool);
void sub_0bfabc0(Unk_Bitmap2d128*,const Unk_RowSpans128*,bool);
void sub_0bfc960(Unk_Bitmap2d128*,const Unk_Bitmap2d128*,U32);

struct XZ94 {float x,z;};


// @func 0x0008baf0
Unk_PositionHistory::Unk_PositionHistory():m_first(0),m_count(0),m_changed(1) {}

// @func 0x0008bb10
Unk_Vec4 sub_008bb10() {return Unk_Vec4(_mm_set1_ps(1.5f));}

// @func 0x0008bb20
void Unk_PositionHistory::sub_008bb20(const Unk_Vec4* pos)
{
    if (!m_count) {
        m_count=1;
        m_points[0][0]=pos->m[0];
        m_points[0][1]=pos->m[2];
    } else {
        const float* last=m_points[(m_first+m_count-1)&15];
        float x=last[0]-pos->m[0],z=last[1]-pos->m[2];
        if (!(x*x+z*z>.5625f)) return;
        U32 index=m_count>=16?m_first:(m_first+m_count)&15;
        m_points[index][0]=pos->m[0];
        m_points[index][1]=pos->m[2];
        if (m_count<16) ++m_count;
        else {
            m_first=(m_first+1)&15;
            m_count=16;
        }
    }
    m_changed=1;
}

// @func 0x0008bc00
XZ94 sub_008bc00(const Unk_Vec4& v) {return {v.m[0],v.m[2]};}

// @func 0x0008bc10
Unk_Vec4 sub_008bc10(XZ94 v) {return Unk_Vec4(_mm_setr_ps(v.x,0,v.z,0));}

static __m128 point94(const float* v) {return _mm_setr_ps(v[0],0,v[1],0);}

// @func 0x0008bc20
void Unk_PositionHistory::sub_008bc20(const Unk_Vec4* positions,U32 count)
{
    if (!m_count) return;
    auto latest=point94(m_points[(m_first+m_count-1)&15]);
    U32 removed=0;
    for (;removed<m_count;removed++) {
        auto p=point94(m_points[(m_first+removed)&15]);
        auto delta=p-latest;
        auto dir=UnkV_NormalizeOr(delta,UnkV_Dot3(delta,delta),_mm_setzero_ps());
        U32 j=0;
        for (;j<count;j++)
            if (UnkV_Dot3(dir,p-positions[j].m)[0]<1.5f) break;
        if (j<count) break;
    }
    if (removed) {
        m_first=(m_first+removed)&15;
        m_count-=removed;
        m_changed=1;
    }
}

// @func 0x0008bde0
void Unk_PositionHistory::sub_008bde0(void* dest,const Locator* grid,const Unk_Vec4* radius)
{
    if (!m_changed) return;
    m_changed=0;
    auto bitmap=(Unk_Bitmap2d128*)dest;
    sub_0bf8890(bitmap);
    if (!m_count) return;
    auto point=[&](U32 i,__m128& inv) {
        auto pos=point94(m_points[(m_first+i)&15]);
        auto local=UnkQ_InvRotate(grid->m_rot.m,pos-grid->m_pos.m);
        inv=_mm_rcp_ps(radius->m);
        inv+=inv*(_mm_set1_ps(1)-radius->m*inv);
        return Unk_Vec4(local*inv);
    };
    __m128 inv;
    auto prev=point(0,inv);
    Unk_Bitmap2d128 temp;
    if (m_count==1) {
        Unk_RowSpans128 spans;
        sub_0bfa1b0(&spans,prev,Unk_Vec4(inv*_mm_set1_ps(1.5f)));
        sub_0bfabc0(bitmap,&spans,true);
        sub_0bf8bb0(&temp,bitmap);
        sub_0bf8bf0(bitmap,&temp);
    } else {
        for (U32 i=1;i<m_count;i++) {
            auto next=point(i,inv);
            sub_0bfa740(bitmap,prev,next,true);
            prev=next;
        }
        sub_0bfc960(&temp,bitmap,7);
        sub_0bf8bb0(bitmap,&temp);
    }
}

// @func 0x0008c110
void Unk_PositionHistory::sub_008c110()
{
    if (m_count) m_changed=1;
    m_first=m_count=0;
}
// Single ret.

// @func 0x0008c130
void sub_008c130() {}
