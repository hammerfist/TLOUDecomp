#pragma once
#include "unk/ndphys.h"
#include "unk/startup.h"
#include "unk/msg.h"

bool sub_0c6dc70(const Unk_Aabb&,int,const Unk_Vec4&,Unk_Aabb*,Unk_Aabb*,const Unk_Vec4&);
extern __m128 g_1b768b0;

void* operator new(size_t,void*);
namespace KdDebug1384 {
struct Pair { uint32_t object,primitive; };
struct Node {
    float distance;
    uint16_t left,right;
    uint32_t start;
    uint16_t count,axis;
    bool leaf() const { return left==0xffff && right==0xffff; }
};
struct Tree {
    void** table;
    void* source;
    Unk_Aabb bounds;
    Node* nodes;
    Pair* pairs;
    uint32_t nodeCount,pairCount,depth;
    bool supported() {
        return ((uint32_t(*)(Tree*))table[2])(this)==0x45a928c6;
    }
    Node* child(unsigned i) { return i<nodeCount ? nodes+i : nullptr; }
    Pair* pair(Node* n,unsigned i) {
        uint32_t ix=n->start+i;
        return i<n->count && int32_t(ix)>=0 && ix<pairCount ? pairs+ix : nullptr;
    }
    Unk_Aabb get(const Pair* p) {
        using Bounds=Unk_Aabb(*)(void*,uint32_t,uint32_t);
        return ((Bounds)(*(void***)source)[10])(source,p->object,p->primitive);
    }
};
inline void split(const Node& n,const Unk_Aabb& box,Unk_Aabb& a,Unk_Aabb& b) {
    a.min=b.min=_mm_set1_ps(3.402823466e38f);
    a.max=b.max=_mm_set1_ps(-3.402823466e38f);
    sub_0c6dc70(box,n.axis,_mm_set1_ps(n.distance),&a,&b,g_1b768b0);
}
}
void sub_0beb0e0(KdDebug1384::Tree*,uint32_t);
void sub_0beb420(KdDebug1384::Tree*,KdDebug1384::Node*,const Unk_Aabb&,unsigned);
