// TU 699, unknown path, 0x6da320..0x6dad7f. 20 functions, pending10.
// Post references. Kind 1 resolves a handle before reading a moving position.
// The invalid kind, position kind, and pack kind are -1, 0, and 1 respectively.
#include "unk/ailib-post-ref.h"

static const Unk_ActionPack* pack699(const Unk_AiPostRef* p) {
    if(p->m_38!=1) return nullptr;
    return (const Unk_ActionPack*)sub_0898540(const_cast<U32*>(&p->m_10));
}
static BoundFrame& frame699(const void* p,int offset) {
    return *(BoundFrame*)((U8*)p+offset);
}
static Unk_Vec4 position699(const Unk_AiPostRef* p) {
    if(auto pack=pack699(p)) return frame699(pack,0x20).GetLocatorWs().m_pos;
    return _mm_loadu_ps(p->m_00.m_v);
}
static void copy699(Unk_AiPostRef* dst,const Unk_AiPostRef* src,I16 tag,float score) {
    if(src->m_38==-1) {
        resetPost699(dst);
        return;
    }
    dst->m_3a=tag;
    dst->m_14=score;
    dst->m_38=src->m_38;
    dst->m_10=src->m_10;
    _mm_storeu_ps(dst->m_00.m_v,position699(src).m);
    dst->m_1c=src->m_1c;
    dst->m_18=src->m_18;
    dst->m_20=src->m_20;
    dst->m_28=src->m_28;
    dst->m_2c=src->m_2c;
    dst->m_24=src->m_24;
    dst->m_30=src->m_30;
    dst->m_34=src->m_34;
    dst->m_3c=src->m_3c;
}

// @func 0x006da320
void sub_06da320(Unk_AiPostRef* dst,const Unk_AiPostRef* src) {
    dst->m_10=~0u;
    copy699(dst,src,src->m_3a,src->m_14);
}

// @func 0x006da420
void sub_06da420(Unk_AiPostRef* dst,const Unk_AiPostRef* src,I16 tag,float score) {
    copy699(dst,src,tag,score);
}

// @func 0x006da510
void sub_06da510(Unk_AiPostRef* dst,const Unk_AiPostRef* src,float score) {
    dst->m_10=~0u;
    copy699(dst,src,src->m_3a,score);
}

// @func 0x006da610
void sub_06da610(Unk_AiPostRef* dst,const Unk_AiPostRef* src,I16 tag,float score) {
    dst->m_10=~0u;
    copy699(dst,src,tag,score);
}
static void defaults699(Unk_AiPostRef* dst) {
    dst->m_18=dst->m_1c=dst->m_20=dst->m_24=dst->m_28=dst->m_2c=dst->m_30=FLT_MAX;
    dst->m_34=0x7f7fffff;
    dst->m_3c=0x240;
}
static void initPack699(Unk_AiPostRef* dst,U32 handle,I16 tag,float score) {
    dst->m_3a=tag;
    dst->m_14=score;
    dst->m_38=1;
    dst->m_10=handle;
    auto pack=sub_0898540(&handle);
    _mm_storeu_ps(dst->m_00.m_v,frame699(pack,0x20).GetLocatorWs().m_pos.m);
    defaults699(dst);
}

// @func 0x006da700
void sub_06da700(Unk_AiPostRef* dst,U32 handle,I16 tag,float score) {
    initPack699(dst,handle,tag,score);
}

// @func 0x006da760
void sub_06da760(Unk_AiPostRef* dst,U32 handle,I16 tag,float score) {
    initPack699(dst,handle,tag,score);
}

// @func 0x006da7c0
void sub_06da7c0(Unk_AiPostRef* dst,const Unk_Vec4* pos,I16 tag,float score) {
    dst->m_3a=tag;
    dst->m_14=score;
    dst->m_38=0;
    U32 handle;
    sub_0898520(&handle,nullptr);
    dst->m_10=handle;
    _mm_storeu_ps(dst->m_00.m_v,pos->m);
    defaults699(dst);
}

// @func 0x006da820
Unk_Vec4 sub_06da820(const Unk_AiPostRef* p) { return position699(p); }

// @func 0x006da880
const void* sub_06da880(const Unk_AiPostRef* p) { return pack699(p); }

// @func 0x006da8a0
Unk_Vec4 sub_06da8a0(const Unk_AiPostRef* p) { return _mm_loadu_ps(p->m_00.m_v); }

// @func 0x006da8b0
Unk_Vec4 sub_06da8b0(const Unk_AiPostRef* p,Process* actor) {
    if(auto pack=pack699(p)) {
        auto parent=frame699(actor,0xd0).GetParentSpace();
        return UnkQ_Rotate(parent->m_rot.m,pack->vf_88().m)+parent->m_pos.m;
    }
    return _mm_loadu_ps(p->m_00.m_v);
}

// @func 0x006da990
Unk_Vec4 sub_06da990(const Unk_AiPostRef* p,Process* actor) {
    if(auto pack=pack699(p)) return pack->vf_88();
    auto parent=frame699(actor,0xd0).GetParentSpace();
    return UnkQ_InvRotate(parent->m_rot.m,_mm_loadu_ps(p->m_00.m_v)-parent->m_pos.m);
}

// @func 0x006daa50
Unk_Vec4 sub_06daa50(const Unk_AiPostRef* p) {
    if(auto pack=pack699(p)) {
        auto pos=frame699(pack,0x20).GetLocatorWs().m_pos;
        return pos.m-sub_0898be0(pack).m*_mm_set1_ps(0.25f);
    }
    return _mm_loadu_ps(p->m_00.m_v);
}

// @func 0x006daae0
const Unk_ActionPack* sub_06daae0(const Unk_AiPostRef* p) { return pack699(p); }

// @func 0x006dab00
bool sub_06dab00(const Unk_AiPostRef* p) {
    switch(p->m_38) {
    case -1: return false;
    case 1: return sub_0898540(const_cast<U32*>(&p->m_10))!=nullptr;
    }
    return true;
}

// @func 0x006dab30
float sub_06dab30(const Unk_AiPostRef* a,const Unk_AiPostRef* b) {
    return a->m_3a==b->m_3a?a->m_14-b->m_14:FLT_MAX;
}

// @func 0x006dab50
Unk_Vec4 sub_06dab50(const Unk_AiPostRef* p) {
    if(!sub_06dab00(p)) return _mm_set1_ps(FLT_MAX);
    __m128 score=_mm_set1_ps(p->m_1c);
    if(p->m_1c>10000.f) return score;
    score=score-_mm_set1_ps(p->m_18)*_mm_set1_ps(10.f);
    return _mm_max_ps(_mm_setzero_ps(),score*UnkV_RecipNR(_mm_set1_ps(65.f)));
}
static void take699(Unk_AiPostRef* p,const Unk_AiPostSet* set,I16 tag,I32 i,float score) {
    p->m_00=set->m_000[i];
    p->m_10=set->m_a00[i];
    p->m_14=score;
    p->m_18=set->m_aa0[i];
    p->m_1c=set->m_b40[i];
    p->m_20=set->m_be0[i];
    p->m_28=set->m_d20[i];
    p->m_24=set->m_c80[i];
    p->m_2c=set->m_dc0[i];
    p->m_30=set->m_e60[i];
    p->m_34=set->m_f00[i];
    p->m_3c=set->m_fa0[i];
    p->m_38=(I16)set->m_1044;
    p->m_3a=tag;
}

// @func 0x006dabf0
void sub_06dabf0(Unk_AiPostRef* p,const Unk_AiPostSet* set,I16 tag,I32 i,float score) {
    p->m_10=~0u;
    take699(p,set,tag,i,score);
}

// @func 0x006dac90
void sub_06dac90(Unk_AiPostRef* p,const Unk_AiPostSet* set,I16 tag,I32 i,float score) {
    take699(p,set,tag,i,score);
}

// @func 0x006dad20
bool sub_06dad20(const Unk_AiPostRef* a,const Unk_AiPostRef* b) {
    if(a->m_38!=b->m_38) return false;
    // Q14: the original tests kind 1 first; 3.8.1 emits a small switch's tests in reverse order.
    switch(a->m_38) {
    case 0: {
        __m128 d=_mm_loadu_ps(b->m_00.m_v)-_mm_loadu_ps(a->m_00.m_v);
        return _mm_movemask_ps(_mm_cmple_ps(UnkV_Dot3P(d,d),_mm_set1_ps(0.0001f)))==15;
    }
    case 1: return b->m_10==a->m_10;
    }
    return true;
}
