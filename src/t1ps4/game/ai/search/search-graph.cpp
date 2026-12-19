// TU 266, game/ai/search, 0x2389d0..0x23efe0, 45 functions. pending4.
#include "unk/ai-graph-266.h"
using namespace Graph266;


// @func 0x002389d0
int sub_02389d0(U64 a,U64 b)
{
    return a>b ? 1 : a<b ? -1 : 0;
}


// @func 0x002389f0
int sub_02389f0(const Poly* a,const Poly* b)
{
    NavPolyHandle x(a),y(b);
    return sub_02389d0(key(x),key(y));
}


// @func 0x00238a40
int sub_0238a40(Poly* a,Poly* b)
{
    NavPolyHandle x(a),y(b);
    return sub_02389d0(key(x),key(y));
}


// @func 0x00238bd0
void sub_0238bd0(Poly** list,I32 count)
{
    // Q14: Use this loop form to match the index and address calculation.
    if (count < 2) return;
    for (int i = 0; i < count - 1; ++i)
        RECON_ASSERT(sub_0238a40(list[i],list[i+1])<0,"CompareNavPolys(polyI0, polyI1) < 0",
                     SEARCH_GRAPH_FILE,"ValidateBinaryNavPolyArray",0x12f);
}


// @func 0x00238a90
I32 sub_0238a90(Poly** list,I32 count,const Poly* poly)
{
    if(g_1520754[0x43]) sub_0238bd0(list,count);
    int lo=0,hi=count-1;
    while(lo<=hi){
        int mid=(lo+hi)/2;
        int order=sub_02389f0(list[mid],poly);
        if(!order) return mid;
        if(order<0) lo=mid+1; else hi=mid-1;
    }
    return -1;
}


// @func 0x00238c70
I32 sub_0238c70(const U64* list,I32 count,U64 value)
{
    int lo=0,hi=count-1;
    while(lo<=hi){
        int mid=(lo+hi)/2;
        if(list[mid]==value) return mid;
        if(list[mid]<value) lo=mid+1; else hi=mid-1;
    }
    return -1;
}


// @func 0x00238cd0
void sub_0238cd0(Poly* poly,Poly** list,I32* count,I32 capacity,bool=false,U8=0)
{
    if(!poly || (poly->m_flags61&128) || *count>=capacity) return;
    if(g_1520754[0x43]) sub_0238bd0(list,*count);
    int lo=0,hi=*count;
    while(lo<hi){
        int mid=(lo+hi)/2;
        int order=sub_0238a40(list[mid],poly);
        if(!order) return;
        if(order<0) lo=mid+1; else hi=mid;
    }
    for(int i=*count;i>lo;--i) list[i]=list[i-1];
    list[lo]=poly;
    ++*count;
    if(g_1520754[0x43]) sub_0238bd0(list,*count);
}


// @func 0x002392e0 sym=_Z11sub_02392e0PK11Unk_NavPolybbbPPS_PiiPvS4_iS5_S4_i
bool sub_02392e0(const Poly* poly,bool includeTraversal,bool includeMesh,bool extend,
    Poly** neighbors,int* numNeighbors,int maxNeighbors,void* traversal,int* numTraversal,int maxTraversal,
    void* meshLinks,int* numLinks,int maxLinks)
{
    if(!poly) return false;
    Mesh* mesh=meshOf(poly);
    if(!mesh) return false;
    auto gather=[](const Poly* source,Mesh* mesh,Poly** list,int* count,int cap){
        for(int i=0;i<source->m_numAdjacent && *count<cap;++i){
            U32 index=source->m_adjacent[i];
            if(index==~0u) continue;
            RECON_ASSERT(index<mesh->m_numPolys,"i < m_polyCount",MESH266_FILE,"GetPoly",0x124);
            sub_0238cd0(mesh->m_pPolys+index,list,count,cap);
        }
    };
    *numNeighbors=0;
    gather(poly,mesh,neighbors,numNeighbors,maxNeighbors);
    if(includeMesh && (poly->m_flags61&0xa0)==0x20){
        RECON_ASSERT(poly->m_iLink<mesh->m_linkCount,"i < m_linkCount",MESH266_FILE,"GetLink",0x125);
        const auto& link=mesh->m_links[poly->m_iLink];
        Mesh* other=sub_08990d0(&link.m_hMesh);
        if(other && sub_089df60(other)){
            auto list=(Poly**)meshLinks;
            sub_0238cd0(other->m_pPolys+link.m_iOtherPrePoly,list,numLinks,maxLinks);
            if(extend){
                Poly* cross=other->m_pPolys+link.m_iPoly;
                if(!(cross->m_flags61&128)){
                    sub_0238cd0(cross,list,numLinks,maxLinks);
                    gather(cross,other,list,numLinks,maxLinks);
                }
            }
        }
    }
    if(includeTraversal){
        *numTraversal=0;
        for(auto pack=poly->m_pRegisteredAps;pack;pack=pack->m_pNextRegistered){
            if(pack->m_type!=Unk_ActionPack::kTraversalActionPack) continue;
            auto dest=((TraversalActionPack*)pack)->sub_0891ae0();
            if(dest!=poly) sub_0238cd0(dest,(Poly**)traversal,numTraversal,maxTraversal);
        }
    }
    return *numNeighbors+(includeMesh?*numLinks:0)+(includeTraversal?*numTraversal:0)>0;
}


// @func 0x00239750
bool sub_0239750(Unk_Zone* zone,const V* point,float tolerance)
{
    return zone266(zone,point,nullptr,tolerance);
}


// @func 0x00239760
void sub_0239760(Poi* p,Poly* poly,Poly* parent,U8 type)
{
    __builtin_memset(p,0,sizeof(*p));  // Includes the four bytes after field80.
    p->poly=poly;
    p->parent=parent;
    p->type=type;
    p->field80=sub_0884f50(poly).m[0];
}


// @func 0x002397c0
void sub_02397c0(Poi* p,const Poi* other,bool traversal,bool meshLink,float distance)
{
    if(p->poly==other->poly || p->count>=8) return;
    for(int i=0;i<p->count;++i) if(p->neighbors[i]==other->poly) return;
    int slot=p->count++;
    p->neighbors[slot]=other->poly;
    p->distances[slot]=distance>=15?255:distance<0?0:U8(distance*16);
    p->links[slot]=traversal?2:meshLink?3:1;
    RECON_ASSERT(p->count<=8,"m_numLinkedPoiPolys <= kMaxNumLinkedPoiPoly",SEARCH_GRAPH_FILE,"AddLinkedPoiPoly",0x1c7);
}


// @func 0x002398c0
V sub_02398c0(const Poi* p)
{
    return sub_089b430(p->poly);
}


// @func 0x002398e0
V sub_02398e0(const Poi* p)
{
    return world(meshOf(p->poly),sub_02398c0(p));
}


// @func 0x002399a0
V sub_02399a0(const Node* n)
{
    auto poly=sub_08991d0(&at<NavPolyHandle>(n,0));
    return poly?sub_089b430(poly):V(_mm_setzero_ps());
}


// @func 0x002399e0
V sub_02399e0(const Node* n)
{
    auto mesh=sub_08991b0(&at<NavPolyHandle>(n,0));
    return mesh?world(mesh,sub_02399a0(n)):V(_mm_setzero_ps());
}


// @func 0x0023d5a0
bool sub_023d5a0(const Graph* graph)
{
    for(int i=1;i<graph->GetNumSearchNodes();++i)
        if(at<U64>(&graph->GetSearchNode(i-1),0)>=at<U64>(&graph->GetSearchNode(i),0)) return false;
    return true;
}


// @func 0x0023d750
bool sub_023d750(const Graph* graph)
{
    auto& list=secondary(graph);
    for(int i=1;i<list.size();++i) if(list.get(i-1)>=list.get(i)) return false;
    return true;
}


// @func 0x0023d8f0
I32 sub_023d8f0(Graph* graph,NavPolyHandle handle)
{
    int lo=0,hi=graph->GetNumSearchNodes()-1;
    while(lo<=hi){
        int mid=(lo+hi)/2;
        U64 value=at<U64>(&graph->GetSearchNode(mid),0);
        if(value==key(handle)) return mid;
        if(value<key(handle)) lo=mid+1; else hi=mid-1;
    }
    return -1;
}


// @func 0x0023da20
I32 sub_023da20(Graph* graph,NavPolyHandle handle)
{
    auto& list=secondary(graph);
    int lo=0,hi=list.size()-1;
    while(lo<=hi){
        int mid=(lo+hi)/2;
        U64 value=list.get(mid);
        if(value==key(handle)) return mid;
        if(value<key(handle)) lo=mid+1; else hi=mid-1;
    }
    return -1;
}


// @func 0x0023db50
void sub_023db50(Graph* graph,I32 index,const Unk_AiFrame& time)
{
    auto& node=writable(graph,index);
    node.m_lastVisitTime=time.m_value;
    for(int i=0;i<node.GetNumLinkNodes();++i){
        if(node.GetLinkDist(i)*(1.f/16)<2.5f)
            writable(graph,sub_02233c0(&node,i)).m_lastVisitTime=time.m_value;
    }
}


// @func 0x0023dd90
void sub_023dd90(Graph* graph,U8* list)
{
    for(int i=0;i<at<int>(list,96);++i)
        writable(graph,list[i]).m_lastVisitTime=0xc0000000;
}


// @func 0x0023e470
bool sub_023e470(const Graph* graph)
{
    return sub_023d5a0(graph) && sub_023d750(graph);
}


// @func 0x0023e4a0
void sub_023e4a0(void* graph,I32 nodes,I32 extra)
{
    alloc((Graph*)graph,nodes,extra,"Alloc",0x7f7);
}


// @func 0x0023e610
void sub_023e610(Graph* graph,I32 nodes,I32 extra)
{
    alloc(graph,nodes,extra,"DebugAlloc",0x805);
}


// @func 0x0023e780
void sub_023e780(void* p)
{
    auto graph=(Graph*)p;
    if(graph->m_maxNumSearchNodes>0){
        graph->m_maxNumSearchNodes=0;
        delete[] graph->m_pNodes;
        graph->m_pNodes=nullptr;
    }
    auto& list=secondary(graph);
    if(list.capacity>0){
        list.capacity=0;
        delete[] list.nodes;
        list.nodes=nullptr;
    }
}


// @func 0x0023e7e0
void sub_023e7e0(Graph* g,const Graph* other)
{
    auto& dst=secondary(g);
    auto& src=secondary(other);
    RECON_ASSERT(g->m_maxNumSearchNodes==other->m_maxNumSearchNodes,"m_maxNumSearchNodes == other.m_maxNumSearchNodes",SEARCH_GRAPH_FILE,"CopyFrom",0x825);
    RECON_ASSERT(dst.capacity==src.capacity,"m_maxNumSecondaryNodes == other.m_maxNumSecondaryNodes",SEARCH_GRAPH_FILE,"CopyFrom",0x826);
    RECON_ASSERT(g->m_pNodes,"m_searchNodes != NULL",SEARCH_GRAPH_FILE,"CopyFrom",0x828);
    RECON_ASSERT(other->m_pNodes,"other.m_searchNodes != NULL",SEARCH_GRAPH_FILE,"CopyFrom",0x829);
    RECON_ASSERT(dst.nodes,"m_secondaryNodes != NULL",SEARCH_GRAPH_FILE,"CopyFrom",0x82b);
    RECON_ASSERT(src.nodes,"other.m_secondaryNodes != NULL",SEARCH_GRAPH_FILE,"CopyFrom",0x82c);
    for(int i=0;i<other->m_numSearchNodes;++i) __builtin_memcpy(g->m_pNodes+i,other->m_pNodes+i,44);
    g->m_numSearchNodes=other->m_numSearchNodes;
    for(int i=0;i<src.count;++i) dst.nodes[i]=src.nodes[i];
    dst.count=src.count;
    g->m_graphId=other->m_graphId;
}


// @func 0x0023e9f0
void sub_023e9f0(Graph* g,ptrdiff_t delta,const void* lo,const void* hi)
{
    char* q=(char*)g->m_pNodes;
    if(q<(char*)hi && q>=(char*)lo && q)
        g->m_pNodes=(Node*)(q+delta);
    auto& ptr=secondary(g).nodes;
    q=(char*)ptr;
    if(q<(char*)hi && q>=(char*)lo && q) ptr=(U64*)(q+delta);
}


// @func 0x0023ea30
I32 sub_023ea30(const U8* indices,U8 key)
{
    // The count is compared unsigned (jb at 0x23ea5e).
    for(U32 i=0;i<at<U32>(indices,96);++i) if(indices[i]==key) return i;
    return -1;
}


// @func 0x0023ea70
I32 sub_023ea70(const U8* indices,U8 key)
{
    int lo=0,hi=at<int>(indices,96)-1;
    while(lo<=hi){
        int mid=(lo+hi)/2;
        if(indices[mid]==key) return mid;
        if(indices[mid]<key) lo=mid+1; else hi=mid-1;
    }
    return -1;
}


// @func 0x0023eb40
bool sub_023eb40(const U8* indices)
{
    for(int i=1;i<at<int>(indices,96);++i) if(indices[i]<=indices[i-1]) return false;
    return true;
}

// The following four entry points consist of a single ret in the image.

// @func 0x0023ec20
void sub_023ec20() {}

// @func 0x0023efb0
void sub_023efb0() {}

// @func 0x0023efc0
void sub_023efc0(Graph*,const V*,const V*,const V*,bool,bool) {}

// @func 0x0023efd0
void sub_023efd0() {}


// @func 0x0023ec30
bool sub_023ec30(Graph* graph,void* out)
{
    int& count=at<int>(out,64);
    count=0;
    at<U32>(out,68)=g_151a1c8;
    if(graph->m_graphId==g_151a1c8) return false;
    for(int i=0;i<graph->GetNumSearchNodes() && count<64;++i){
        const auto& node=graph->GetSearchNode(i);
        int links=node.GetNumLinkNodes();
        if(links<4) continue;
        if(links==4){
            float total=0;
            for(int j=0;j<links;++j) total+=node.GetLinkDist(j)/16.f;
            if(total<=15.f) continue;
        }
        ((U8*)out)[count++]=i;
    }
    if(!count) return false;
    at<U32>(out,68)=frame();
    return true;
}


// @func 0x0023eed0
bool sub_023eed0(const U8* indices)
{
    for(int i=1;i<at<int>(indices,64);++i) if(indices[i]<=indices[i-1]) return false;
    return true;
}


// @func 0x00239ab0
void sub_0239ab0(const Poi* entry,Poi* list,int* count,int cap)
{
    if(!entry->poly || (entry->poly->m_flags61&128) || *count>=cap) return;
    validate(list,*count);
    int lo=0,hi=*count;
    while(lo<hi){
        int mid=(lo+hi)/2;
        int order=sub_02389f0(list[mid].poly,entry->poly);
        if(!order) return;
        if(order<0) lo=mid+1; else hi=mid;
    }
    for(int i=*count;i>lo;--i) list[i]=list[i-1];
    list[lo]=*entry;
    ++*count;
    validate(list,*count);
}


// @func 0x0023a670
void sub_023a670(Poi* a,Poi* b,bool traversal,bool meshLink)
{
    if(a->poly==b->poly) return;
    auto delta=sub_02398e0(b).m-sub_02398e0(a).m;
    float distance=UnkV_SafeSqrt(UnkV_Dot3(delta,delta))[0];
    sub_02397c0(a,b,traversal,meshLink,distance);
    sub_02397c0(b,a,traversal,meshLink,distance);
}


// @func 0x0023a320
void sub_023a320(U8 type,Poly* poly,Poi* source,bool traversal,bool meshLink,
    Poi* frontier,int* count,int cap,Poly** skipped,const int* numSkipped)
{
    if(sub_0238a90(skipped,*numSkipped,poly)!=-1) return;
    int index=findPoi(frontier,*count,poly);
    if(index==-1){
        Poi next;
        sub_0239760(&next,poly,source->poly,type);
        sub_023a670(source,&next,traversal,meshLink);
        sub_0239ab0(&next,frontier,count,cap);
        RECON_ASSERT(*count<=cap,"(*outNumNewFrontierPoiPolys) <= maxNumNewFrontierPoiPolys",SEARCH_GRAPH_FILE,"TryAddFrontierPoiPoly",0x349);
    }else if(traversal || meshLink){
        RECON_ASSERT(index<=cap,"foundIndex <= maxNumNewFrontierPoiPolys",SEARCH_GRAPH_FILE,"TryAddFrontierPoiPoly",traversal?0x350:0x356);
        sub_023a670(source,frontier+index,traversal,!traversal && meshLink);
    }
}


// @func 0x0023aa30
void sub_023aa30(Poly* poly,Poi* source,int depth,int limit,Poi* fixed,int count,Poly** skipped,int numSkipped)
{
    if(depth>=limit) return;
    auto mesh=meshOf(poly);
    for(int i=0;i<poly->m_numAdjacent;++i){
        U32 index=poly->m_adjacent[i];
        if(index==~0u) continue;
        auto next=mesh->m_pPolys+index;
        int first=findPoi(fixed,count,next);
        if(first!=-1 && linked(*source,fixed[first].poly)) continue;
        auto base=meshOf(source->poly);
        V start=sub_02398c0(source);
        bool restrictDir=sub_0238a90(skipped,numSkipped,next)==-1 && first!=-1;
        V axis=restrictDir?direction(start,sub_02398c0(fixed+first)):V(_mm_setzero_ps());
        for(int j=0;j<next->m_numAdjacent;++j){
            U32 id=next->m_adjacent[j];
            if(id==~0u) continue;
            auto dest=base->m_pPolys+id;
            if(meshOf(dest)!=base) continue;
            int k=findPoi(fixed,count,dest);
            if(k==-1 || linked(*source,fixed[k].poly)) continue;
            V end=sub_02398c0(fixed+k);
            if(restrictDir && UnkV_Dot3(direction(start,end).m,axis.m)[0]>.5f) continue;
            Unk_NavMeshMove move;
            move.m_start=start;
            move.m_move.m=end.m-start.m;
            move.m_pStartPoly=source->poly;
            sub_089d1b0(base,&move);
            if(!move.m_hit) sub_023a670(source,fixed+k,false,false);
        }
        sub_023aa30(next,source,depth+1,limit,fixed,count,skipped,numSkipped);
    }
}


// @func 0x0023d440
void sub_023d440(Node* node,int index,U8 neighbor,int type,U8 distance)
{
    const char* name="SetLinkedNodeInfo";
    RECON_ASSERT(index>=0 && index<node->m_numLinkedNodes,"index >= 0 && index < m_numLinkedNodes",SEARCH_GRAPH_H_FILE,name,0xc7);
    RECON_ASSERT(node->m_numLinkedNodes<=8,"m_numLinkedNodes <= kMaxNumLinkedNode",SEARCH_GRAPH_H_FILE,name,0xc8);
    RECON_ASSERT((U32)type<4,"nodeType >= kLinkTypeNone && nodeType <= kLinkTypeNavLink",SEARCH_GRAPH_H_FILE,name,0xc9);
    node->m_linkedNodes[index]=neighbor;
    U8 shift=2*index;
    RECON_ASSERT(shift<16,"offset < 0x10",SEARCH_GRAPH_H_FILE,name,0xcb);
    U16& flags=at<U16>(node,34);
    flags=(flags&~(3u<<shift))|(type<<shift);
    node->m_linkDist[index]=distance;
}


// @func 0x0023ce40
void sub_023ce40(const Poi* points,int count,Poly** other,int extra,Graph* graph)
{
    const char* name="BuildSearchGraphFromPoiPolys";
    auto& sec=secondary(graph);
    RECON_ASSERT(graph->m_pNodes,"outGraph.m_searchNodes != NULL",SEARCH_GRAPH_FILE,name,0x6d7);
    RECON_ASSERT(sec.nodes,"outGraph.m_secondaryNodes != NULL",SEARCH_GRAPH_FILE,name,0x6d8);
    RECON_ASSERT(count<=128,"numPoiPolys <= kMaxNumSearchNodes",SEARCH_GRAPH_FILE,name,0x6d9);
    RECON_ASSERT(count>=0 && count<=graph->m_maxNumSearchNodes,"num >= 0 && num <= m_maxNumSearchNodes",SEARCH_GRAPH_H_FILE,"SetNumSearchNodes",0x138);
    graph->m_numSearchNodes=count;
    for(int i=0;i<count;++i){
        auto& node=graph->m_pNodes[i];
        auto& src=points[i];
        at<NavPolyHandle>(&node,0)=NavPolyHandle(src.poly);
        at<NavPolyHandle>(&node,8)=NavPolyHandle(src.parent);
        at<U8>(&node,16)=src.type;
        node.m_numLinkedNodes=0;
        at<U16>(&node,34)=0;
        node.m_lastVisitTime=0xc0000000;
        at<float>(&node,40)=src.field80;
        RECON_ASSERT(src.count<=8,"poiPoly.m_numLinkedPoiPolys <= SearchGraphNode::kMaxNumLinkedNode",SEARCH_GRAPH_FILE,name,0x6e8);
        for(int j=0;j<src.count;++j){
            int k=findPoi(points,count,src.neighbors[j]);
            if(k<0) continue;
            RECON_ASSERT(points[k].poly==src.neighbors[j],"arrPoiPolys[linkIndex].m_poly == poiPoly.m_linkedPoiPolys[jj]",SEARCH_GRAPH_FILE,name,0x6f1);
            int slot=node.m_numLinkedNodes++;
            sub_023d440(&node,slot,k,src.links[j],src.distances[j]);
        }
    }
    RECON_ASSERT(extra>=0 && extra<=sec.capacity,"num >= 0 && num <= m_maxNumSecondaryNodes",SEARCH_GRAPH_H_FILE,"SetNumSecondaryNodes",0x13e);
    sec.count=extra;
    for(int i=0;i<extra;++i){
        RECON_ASSERT(other[i],"pNavPoly != NULL",SEARCH_GRAPH_FILE,name,0x6ff);
        sec.nodes[i]=key(NavPolyHandle(other[i]));
    }
}


// @func 0x0023de80
I32 sub_023de80(Graph* graph,I32 start,I32* out,I32 cap,float radius)
{
    V origin=sub_02399e0(&graph->GetSearchNode(start));
    U8 frontier[64]={(U8)start},next[64],found[64];
    int n=1,count=0;
    auto contains=[](U8* list,int size,int x){
        for(int i=0;i<size;++i) if(list[i]==x) return true;
        return false;
    };
    for(int level=0;level<8;++level){
        int added=0;
        for(int i=0;i<n;++i){
            const auto& node=graph->GetSearchNode(frontier[i]);
            for(int j=0;j<node.GetNumLinkNodes();++j){
                int link=sub_02233c0(&node,j);
                const auto& other=graph->GetSearchNode(link);
                if(contains(frontier,n,link) || contains(next,added,link) || contains(found,count,link)) continue;
                auto delta=sub_02399e0(&other).m-origin.m;
                if(added<64 && UnkV_Dot3(delta,delta)[0]<radius*radius){
                    next[added++]=link;
                    if(count<64) found[count++]=link;
                }
            }
            if(added>=64 || count>=cap) break;
        }
        if(!added || count>=cap) break;
        __builtin_memcpy(frontier,next,added);
        n=added;
    }
    out[0]=start;
    int written=1;
    for(int i=0;i<count;++i){
        out[written++]=found[i];
        if(written>=cap) break;
    }
    return written;
}

// Advance one possible path until a turn, traversal link, or previously discovered point.

// @func 0x0023efe0
void sub_023efe0(int pass,const Trail* path,Poi* source,Poi* active,int numActive,
    Poi* fixed,int numFixed,Poly** skipped,int* numSkipped,int maxSkipped,Poi* next,int* numNext,Unk_Zone* zone)
{
    auto start=path->nodes[0];
    auto mesh=meshOf(start);
    V first=sub_089b430(start);
    auto current=path->nodes[path->count-1];
    Poly* neighbors[16];
    int count=0;
    if(!(current->m_flags61&128) && (current->m_flags61&0x60)){
        if(sub_0238a90(skipped,*numSkipped,current)!=-1) return;
        if(current->m_flags61&0x20){
            if(findPoi(active,numActive,current)==-1 && findPoi(fixed,numFixed,current)==-1 &&
               findPoi(next,*numNext,current)==-1)
                sub_023a320(pass,current,source,false,true,next,numNext,64,skipped,numSkipped);
            return;
        }
        sub_02392e0(current,false,false,false,neighbors,&count,16,nullptr,nullptr,0,nullptr,nullptr,0);
        for(int i=0;i<count;++i){
            auto link=neighbors[i];
            if(!link || (link->m_flags61&0xa0)!=0x20 || path->contains(link)) continue;
            auto dest=crossMesh(link);
            if(!dest) continue;
            int k=findPoi(active,numActive,dest);
            if(k!=-1){ sub_023a670(source,active+k,false,false); return; }
            k=findPoi(fixed,numFixed,dest);
            if(k!=-1){ sub_023a670(source,fixed+k,false,false); return; }
            k=findPoi(next,*numNext,dest);
            if(k!=-1){ sub_023a670(source,next+k,false,true); return; }
        }
    }
    bool open[16]={};
    bool advance=false,blocked=false,deadEnd=false,known=false;
    if(sub_02392e0(current,false,false,false,neighbors,&count,16,nullptr,nullptr,0,nullptr,nullptr,0)){
        for(int i=0;i<count;++i){
            auto dest=neighbors[i];
            if(sub_0238a90(skipped,*numSkipped,dest)!=-1 || !inside(zone,dest)) continue;
            int k=findPoi(active,numActive,dest);
            if(k!=-1){
                known=active[k].poly!=start;
                continue;
            }
            k=findPoi(fixed,numFixed,dest);
            if(k!=-1){
                known=fixed[k].poly!=start;
                sub_023a670(source,fixed+k,false,false);
                continue;
            }
            k=findPoi(next,*numNext,dest);
            if(k!=-1){
                if(IsAdjacentPoly(source->poly,next[k].poly)) sub_023a670(source,next+k,false,false);
                continue;
            }
            if(narrowEnd(dest)){ deadEnd=true; break; }
            Unk_NavMeshMove move;
            move.m_start=first;
            move.m_move.m=sub_089b430(dest).m-first.m;
            move.m_pStartPoly=start;
            sub_089d1b0(mesh,&move);
            if(move.m_hit){ blocked=true; break; }
            open[i]=advance=true;
        }
        if(advance && !blocked && !deadEnd){
            if(path->count>=16 || *numSkipped>=maxSkipped) return;
            for(int i=0;i<count;++i){
                if(!open[i] || findPoi(next,*numNext,current)!=-1) continue;
                sub_0238cd0(current,skipped,numSkipped,maxSkipped);
                Trail extended;
                extended.count=path->count;
                __builtin_memcpy(extended.nodes,path->nodes,path->count*sizeof(Poly*));
                extended.nodes[extended.count++]=neighbors[i];
                if(sub_0238a90(skipped,*numSkipped,neighbors[i])==-1)
                    sub_023efe0(pass,&extended,source,active,numActive,fixed,numFixed,skipped,numSkipped,maxSkipped,next,numNext,zone);
            }
            return;
        }
        if(known && *numSkipped<maxSkipped){
            if(findPoi(next,*numNext,current)==-1)
                sub_0238cd0(current,skipped,numSkipped,maxSkipped);
            return;
        }
    }
    if(*numNext>=64 || (!blocked && !advance && narrowEnd(current))) return;
    sub_023a320(pass,current,source,false,false,next,numNext,64,skipped,numSkipped);
}


// @func 0x0023b380
bool sub_023b380(NavPolyHandle handle,void* region,Graph* graph,bool)
{
    Poly* seed=sub_08991d0(&handle);
    if(!seed) return false;
    auto zone=(Unk_Zone*)region;
    auto& sec=secondary(graph);
    RECON_ASSERT(graph->m_pNodes && sec.nodes,"outGraph.IsAllocated()",SEARCH_GRAPH_FILE,"GenerateSearchGraph",0x614);
    graph->m_numSearchNodes=0;
    graph->m_graphId=g_151a1c8;
    Poi active[32]={},fixed[128]={},next[64]={};
    Poly* skipped[160];
    int maxFixed=graph->m_maxNumSearchNodes<128?graph->m_maxNumSearchNodes:128;
    int maxSkipped=sec.capacity<160?sec.capacity:160;
    int numActive=1,numFixed=0,numSkipped=0,numNext=0;
    active[0].poly=seed;
    for(int pass=0;pass<16;++pass){
        for(int i=0;i<numActive;++i){
            Poi* source=active+i;
            auto poly=source->poly;
            if(poly->m_flags61&128) continue;
            auto candidate=[&](Poly* dest){
                return dest && sub_0238a90(skipped,numSkipped,dest)==-1 &&
                       findPoi(active,numActive,dest)==-1 && findPoi(fixed,numFixed,dest)==-1 && inside(zone,dest);
            };
            if(poly->m_flags61&0x20){
                auto dest=crossMesh(poly);
                if(candidate(dest)) sub_023a320(pass,dest,source,false,true,next,&numNext,64,skipped,&numSkipped);
            }
            Poly *neighbors[16],*taps[8];
            int count=0,numTaps=0;
            if(!sub_02392e0(poly,true,false,false,neighbors,&count,16,taps,&numTaps,8,nullptr,nullptr,0)) continue;
            Trail paths[16];
            int numPaths=0;
            for(int j=0;j<count;++j){
                if(!candidate(neighbors[j])) continue;
                auto& path=paths[numPaths++];
                path.count=2;
                path.nodes[0]=poly;
                path.nodes[1]=neighbors[j];
            }
            for(int j=0;j<numTaps;++j){
                if(taps[j]!=poly && candidate(taps[j]))
                    sub_023a320(pass,taps[j],source,true,false,next,&numNext,64,skipped,&numSkipped);
            }
            for(int j=0;j<numPaths;++j)
                sub_023efe0(pass,paths+j,source,active,numActive,fixed,numFixed,skipped,&numSkipped,maxSkipped,next,&numNext,zone);
        }
        if(!numNext || numFixed>=maxFixed || numSkipped>=maxSkipped || numNext>31) break;
        for(int i=0;i<numActive;++i) sub_0239ab0(active+i,fixed,&numFixed,maxFixed);
        numActive=numNext;
        for(int i=0;i<numActive;++i) active[i]=next[i];
        numNext=0;
        validate(active,numActive);
    }
    if(numFixed<maxFixed){
        for(int i=0;i<numNext && numActive<32;++i) active[numActive++]=next[i];
        for(int i=0;i<numActive && numFixed<maxFixed;++i)
            sub_0239ab0(active+i,fixed,&numFixed,maxFixed);
    }
    validate(fixed,numFixed);
    RECON_ASSERT(numFixed<=graph->m_maxNumSearchNodes,"numFixedPoiPolys <= outGraph.m_maxNumSearchNodes",SEARCH_GRAPH_FILE,"GenerateSearchGraph",0x67b);
    RECON_ASSERT(numSkipped<=sec.capacity,"numNoPoiNavPolys <= outGraph.m_maxNumSecondaryNodes",SEARCH_GRAPH_FILE,"GenerateSearchGraph",0x67c);
    // Complete links between retained points, including line-of-sight shortcuts.
    for(int i=0;i<numFixed;++i){
        Poi* point=fixed+i;
        auto poly=point->poly;
        auto mesh=meshOf(poly);
        sub_089b430(poly);
        for(int j=0;j<poly->m_numAdjacent;++j){
            U32 id=poly->m_adjacent[j];
            if(id==~0u) continue;
            int k=findPoi(fixed,numFixed,mesh->m_pPolys+id);
            if(k!=-1 && !linked(*point,fixed[k].poly)) sub_023a670(point,fixed+k,false,false);
        }
        sub_023aa30(poly,point,0,3,fixed,numFixed,skipped,numSkipped);
    }
    sub_023ce40(fixed,numFixed,skipped,numSkipped,graph);
    graph->m_graphId=frame();
    return graph->GetNumSearchNodes()>1;
}
