#pragma once
#include "unk/nav.h"
#include "unk/game-ai.h"
#include "unk/search-graph.h"
#include "unk/bound-frame.h"
#include "unk/corelib-memory.h"

#define SEARCH_GRAPH_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/search/search-graph.cpp"

extern U8 g_1520754[];
bool zone266(const Unk_Zone*,const Unk_Vec4*,Unk_Vec4*,float) asm("_ZNK8Unk_Zone11sub_0860500EPK8Unk_Vec4PS0_f");
I32 sub_02233c0(const Unk_SearchNode*,int);
namespace Graph266 {
using V=Unk_Vec4;
using Poly=Unk_NavPoly;
using Mesh=Unk_NavMesh;
using Node=Unk_SearchNode;
using Graph=Unk_SearchGraph;
template<class T> inline T& at(const void* p,I32 off){
    return *(T*)((U8*)p+off);
}
inline U64 key(const NavPolyHandle& h){return at<U64>(&h,0);}
inline Mesh* meshOf(const Poly* p){
    return sub_08990d0(&at<Unk_NavMeshHandle>(p,0x58));
}
inline V world(Mesh* mesh,V local){
    return UnkQ_Rotate(mesh->m_locator.m_rot.m,local.m+mesh->m_50.m)+mesh->m_locator.m_pos.m;
}
// Point-of-interest records are transient. The committed graph holds only handles.
struct Poi {
    Poly* poly;
    Poly* parent;
    U8 type;
    int8_t count;
    U8 pad12[6];
    Poly* neighbors[8];
    U8 distances[8];
    I32 links[8];
    float field80;
};
static_assert(sizeof(Poi)==0x88,"POI stride");
}

#define MESH266_FILE "../../shared/src\\gamelib/gameplay/nav/nav-mesh.h"
namespace Graph266 {
struct Secondary {
    U64* nodes;
    int count,capacity;
    int size() const{
        RECON_ASSERT(count<=capacity,"m_numSecondaryNodes <= m_maxNumSecondaryNodes",SEARCH_GRAPH_H_FILE,"GetNumSecondaryNodes",0x13f);
        return count;
    }
    U64 get(int i) const{
        RECON_ASSERT(i>=0 && i<count && count<=capacity,
            "index >= 0 && index < m_numSecondaryNodes && m_numSecondaryNodes <= m_maxNumSecondaryNodes",SEARCH_GRAPH_H_FILE,"GetSecondaryNode",0x13c);
        return nodes[i];
    }
};
inline Secondary& secondary(const Graph* graph){return at<Secondary>(graph,16);}
inline Node& writable(Graph* graph,int index){return const_cast<Node&>(graph->GetSearchNode(index));}
inline void alloc(Graph* graph,int nodes,int extra,const char* name,int line){
    RECON_ASSERT(!graph->m_pNodes,"!m_searchNodes",SEARCH_GRAPH_FILE,name,line);
    graph->m_maxNumSearchNodes=nodes;
    graph->m_pNodes=new Node[nodes];
    for(int i=0;i<nodes;++i){
        auto& n=graph->m_pNodes[i];
        at<NavPolyHandle>(&n,0)=NavPolyHandle(nullptr);
        at<U64>(&n,8)=0;
        n.m_numLinkedNodes=0;
        at<U16>(&n,34)=0;
        n.m_lastVisitTime=0xc0000000;
        at<float>(&n,40)=-1;
        __builtin_memset(n.m_linkedNodes,255,8);
    }
    auto& sec=secondary(graph);
    RECON_ASSERT(!sec.nodes,"!m_secondaryNodes",SEARCH_GRAPH_FILE,name,line+5);
    sec.capacity=extra;
    sec.nodes=new U64[extra]();
}
inline int frame(){return at<int>(at<void*>(GetContextProcess(),0xb0),16);}
}

bool IsAdjacentPoly(const Unk_NavPoly*,const Unk_NavPoly*);
int sub_02389f0(const Unk_NavPoly*,const Unk_NavPoly*);
namespace Graph266 {
inline void validate(const Poi* list,int count){
    if(!g_1520754[0x43]) return;
    for(int i=1;i<count;++i)
        RECON_ASSERT(sub_02389f0(list[i-1].poly,list[i].poly)<0,"CompareNavPolys(poiPoly0.m_poly, poiPoly1.m_poly) < 0",
                     SEARCH_GRAPH_FILE,"ValidateBinaryPoiPolyArray",0x1f5);
}
inline int findPoi(const Poi* list,int count,const Poly* p){
    validate(list,count);
    int lo=0,hi=count-1;
    while(lo<=hi){
        int mid=(lo+hi)/2;
        int order=sub_02389f0(list[mid].poly,p);
        if(!order) return mid;
        if(order<0) lo=mid+1; else hi=mid-1;
    }
    return -1;
}
inline bool linked(const Poi& p,const Poly* poly){
    for(int i=0;i<p.count;++i) if(p.neighbors[i]==poly) return true;
    return false;
}
inline V direction(V from,V to){
    auto d=to.m-from.m;
    return UnkV_NormalizeOr(d,UnkV_Dot3(d,d),_mm_setzero_ps());
}
}

namespace Graph266 {
struct Trail {
    Poly* nodes[16];
    int count;
    bool contains(Poly* p) const{
        for(int i=0;i<count;++i) if(nodes[i]==p) return true;
        return false;
    }
};
inline bool inside(Unk_Zone* zone,Poly* p){
    if(!zone) return true;
    V pos=world(meshOf(p),sub_089b430(p));
    return zone266(zone,&pos,nullptr,2.f);
}
inline Poly* crossMesh(Poly* source){
    auto mesh=meshOf(source);
    RECON_ASSERT(source->m_iLink<mesh->m_linkCount,"i < m_linkCount",MESH266_FILE,"GetLink",0x125);
    auto& link=mesh->m_links[source->m_iLink];
    Mesh* other=sub_08990d0(&link.m_hMesh);
    if(!other || !sub_089df60(other)) return nullptr;
    RECON_ASSERT(link.m_iOtherPrePoly<other->m_numPolys,"i < m_polyCount",MESH266_FILE,"GetPoly",0x124);
    auto dest=other->m_pPolys+link.m_iOtherPrePoly;
    return (dest->m_flags61&128)?nullptr:dest;
}
inline bool narrowEnd(Poly* p){
    if(sub_0884f50(p).m[0]>=1.2f) return false;
    int links=0;
    bool corner=false;
    for(int i=0;i<p->m_numAdjacent;++i){
        U32 index=p->m_adjacent[i];
        if(index!=~0u) ++links;
        else if(p->m_adjacent[(i+1)&3]==~0u) corner=true;
    }
    return links<=1 && corner;
}
}
