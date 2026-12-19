// shared/src/gamelib/gameplay/nav/nav-path-find.cpp (TU 889, 0x887e30..0x88e54a, 29 functions).
// Reconstruction by o55-nav-6 (original 13 functions).  Path from the TU's assert strings.
//
// The nav-mesh searches (static, multiple and reachable-poly searches) and their open list.
// The open list keeps search nodes with a cost each; a debug option (g_15207a0 +0xbc) selects
// a linear list (0) or a binary min-heap (1).  Its member functions are emitted out of line
// although every use in the searches is inlined (no callers in the image).
//
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/msg.h"        // ScopedTempAllocator
#include "unk/nav.h"
#include "unk/simd-vec.h"

// Search node as seen by the open list: its first halfword is its slot in the list.
// File-local overlay (only this TU's searches use it).  [V]
struct Unk_PathSearchNode
{
    uint16_t m_listIndex;   // +0x00 [V] slot in the open list
};

// Open list (0x18 bytes).  File-local overlay.  Offsets [V], roles [I].
struct Unk_PathOpenList
{
    uint32_t             m_count;     // +0x00
    uint32_t             m_max;       // +0x04 (read with m_count as one qword)
    Unk_PathSearchNode** m_ppNodes;   // +0x08
    float*               m_pCosts;    // +0x10

    void                Swap(uint32_t i, uint32_t j);
    void                SiftUp(int32_t i, float cost);
    void                HeapPush(Unk_PathSearchNode* pNode, float cost);
    void                HeapUpdate(Unk_PathSearchNode* pNode, float cost);
    Unk_PathSearchNode* HeapPop();
    void                ListPush(Unk_PathSearchNode* pNode, float cost);
    void                ListUpdate(Unk_PathSearchNode* pNode, float cost);
    Unk_PathSearchNode* ListPop();
    void                Push(Unk_PathSearchNode* pNode, float cost);
    void                Update(Unk_PathSearchNode* pNode, float cost);
    Unk_PathSearchNode* Pop();
};

// Open-list kind (debug option, a 32-bit value at g_15207a0 +0xbc).
static inline int32_t OpenListMode()
{
    return *(const int32_t*)(g_15207a0 + 0xbc);
}

// @func 0x008889c0
void Unk_PathOpenList::Swap(uint32_t i, uint32_t j)
{
    const float c = m_pCosts[i];
    m_pCosts[i] = m_pCosts[j];
    m_pCosts[j] = c;
    Unk_PathSearchNode* p = m_ppNodes[i];
    m_ppNodes[i] = m_ppNodes[j];
    m_ppNodes[j] = p;
    m_ppNodes[i]->m_listIndex = (uint16_t)i;
    m_ppNodes[j]->m_listIndex = (uint16_t)j;
}

// @func 0x00888a10
// Moves slot i up while its cost is below its parent's.
void Unk_PathOpenList::SiftUp(int32_t i, float cost)
{
    while (i > 0) {
        const int32_t parent = ((i + 1) >> 1) - 1;
        if (cost >= m_pCosts[parent])
            break;
        Swap(i, parent);
        i = parent;
    }
}

// @func 0x00888a90
// Appends the node (when there is room) and sifts it up.
void Unk_PathOpenList::HeapPush(Unk_PathSearchNode* pNode, float cost)
{
    if (m_count < m_max) {
        const uint32_t i = m_count;
        m_count = i + 1;
        pNode->m_listIndex = (uint16_t)i;
        m_ppNodes[i] = pNode;
        m_pCosts[i] = cost;
        SiftUp(i, cost);
    }
}

// @func 0x00888b50
// New (lower) cost for a node already in the heap.
void Unk_PathOpenList::HeapUpdate(Unk_PathSearchNode* pNode, float cost)
{
    const uint32_t i = pNode->m_listIndex;
    m_pCosts[i] = cost;
    SiftUp(i, cost);
}

// @func 0x00888bf0
// Removes the cheapest node.  Original behaviour kept: slot 0 is cleared first, and with two
// nodes left the cost of slot 2 (one past the end) is still compared.
Unk_PathSearchNode* Unk_PathOpenList::HeapPop()
{
    Unk_PathSearchNode* pTop = m_ppNodes[0];
    m_ppNodes[0] = NULL;
    const uint32_t n = --m_count;
    if (n == 0)
        return pTop;
    const float cost = m_pCosts[(int32_t)n];
    m_ppNodes[0] = m_ppNodes[(int32_t)n];
    m_ppNodes[0]->m_listIndex = 0;
    m_pCosts[0] = cost;
    if (n < 2)
        return pTop;
    uint32_t child = m_pCosts[1] > m_pCosts[2] ? 2 : 1;
    uint32_t i = 0;
    while (!(m_pCosts[child] >= cost)) {
        Swap(i, child);
        const int32_t left = 2 * child + 1;
        if ((uint32_t)left >= n)
            break;
        const int32_t right = 2 * child + 2;
        const int32_t next = m_pCosts[left] > m_pCosts[right] ? right : left;
        i = child;
        child = next;
    }
    return pTop;
}

// @func 0x00888cf0
void Unk_PathOpenList::ListPush(Unk_PathSearchNode* pNode, float cost)
{
    if (m_count < m_max) {
        const uint32_t i = m_count;
        m_count = i + 1;
        pNode->m_listIndex = (uint16_t)i;
        m_ppNodes[i] = pNode;
        m_pCosts[i] = cost;
    }
}

// @func 0x00888d20
void Unk_PathOpenList::ListUpdate(Unk_PathSearchNode* pNode, float cost)
{
    m_pCosts[pNode->m_listIndex] = cost;
}

// @func 0x00888d30
// Linear search for the cheapest node; the last node takes its slot.
Unk_PathSearchNode* Unk_PathOpenList::ListPop()
{
    if (!m_count)
        return NULL;
    float best = 3.40282347e+38f;
    int32_t iBest = -1;
    for (uint32_t k = 0; k < m_count; k++) {
        if (m_pCosts[k] < best) {
            best = m_pCosts[k];
            iBest = k;
        }
    }
    const uint64_t last = m_count - 1;
    if (iBest < 0)
        return NULL;
    Unk_PathSearchNode* p = m_ppNodes[iBest];
    m_ppNodes[iBest] = m_ppNodes[last];
    m_pCosts[iBest] = m_pCosts[last];
    m_ppNodes[iBest]->m_listIndex = (uint16_t)iBest;
    m_count--;
    return p;
}

// @func 0x00888db0
void Unk_PathOpenList::Push(Unk_PathSearchNode* pNode, float cost)
{
    switch (OpenListMode()) {
    case 0: ListPush(pNode, cost); break;
    case 1: HeapPush(pNode, cost); break;
    }
}

// @func 0x00888ec0
void Unk_PathOpenList::Update(Unk_PathSearchNode* pNode, float cost)
{
    switch (OpenListMode()) {
    case 0: ListUpdate(pNode, cost); break;
    case 1: HeapUpdate(pNode, cost); break;
    }
}

// @func 0x00888f90
Unk_PathSearchNode* Unk_PathOpenList::Pop()
{
    switch (OpenListMode()) {
    case 0: return ListPop();
    case 1: return HeapPop();
    }
    return NULL;
}

// @func 0x0088dd00
// INFERRED: runs the reachable-poly search synchronously in a scoped temp allocation and
// copies at most maxOut polys and their positions out; returns the number copied.  The
// results block is never deleted (the scoped allocator rewinds it).
uint32_t sub_088dd00(NavPolyHandle* pOutPolys, Unk_Vec4* pOutPos, uint32_t maxOut,
                     const Unk_ReachablePolysParams* pParams)
{
    ScopedTempAllocator temp("", 0, "");
    Unk_ReachablePolysResults* pResults = (Unk_ReachablePolysResults*)operator new(sizeof(Unk_ReachablePolysResults));
    auto* pPoly = &pResults->m_polys[0];
    auto* const pPolyEnd = pPoly + 0x400;
    do {
        pPoly->m_index = 0;
        pPoly->m_iPoly = 0;
        pPoly->m_unique = 0;
    } while (++pPoly != pPolyEnd);
    memset(pResults, 0, sizeof(Unk_ReachablePolysResults));
    sub_088ce50(pParams, pResults);
    const uint32_t count = pResults->m_count > maxOut ? maxOut : pResults->m_count;
    for (uint32_t i = 0; i < count; i++) {
        pOutPolys[i].m_id = pResults->m_polys[i];
        pOutPos[i] = pResults->m_pos[i];
    }
    return count;
}

// @func 0x0088e430
// Search cost callback: straight-line distance from a to b (0 below FLT_MIN squared).
float sub_088e430(const void* pCtx, const Unk_Vec4& a, const Unk_Vec4& b)
{
    (void)pCtx;
    const __m128 d = _mm_sub_ps(b.m, a.m);
    return _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3P(d, d))); // Q14: swapped-pair add order
}

// Reconstruction by player8.
#include "unk/player-tu0889-extra.h"

#include "unk/assert.h"

#define PATH_FIND_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/nav/nav-path-find.cpp"
extern Unk_NavPathNodeMgr* g_15208a8;

typedef float (*NavCostFn)(const void*,const Unk_Vec4&,const Unk_Vec4&);
struct NavSearchWork {
    NavCostFn cost;
    float nearest;
    uint16_t prev[8192];
    uint32_t pad;
    uint64_t visited[128];
    Unk_Vec4 positions[8192];
    Unk_PathSearchNode slots[8192];
    float distance[8192];
    Unk_PathSearchNode* queue[2048];
    float costs[2048];
    uint16_t route[2048];
    PathPortal portals[2048];

    bool has(unsigned id) const { return (visited[id>>6] >> (id&63)) & 1; }
    void mark(unsigned id) { visited[id>>6] |= 1ull << (id&63); }
};
static_assert(offsetof(NavSearchWork, positions)==0x4410,"node position array");
static_assert(offsetof(NavSearchWork, queue)==0x30410,"queue");

namespace {
template<class T> T& pathAt(void* p, size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p)+off);
}
template<class T> const T& pathAt(const void* p, size_t off) {
    return *reinterpret_cast<const T*>(static_cast<const uint8_t*>(p)+off);
}
__m128 pathVector(const float* p) { return _mm_setr_ps(p[0],p[1],p[2],p[1]); }
float pathDot(__m128 a, __m128 b) { return UnkV_Dot3(a,b)[0]; }
float pathXZ(__m128 a, __m128 b) { return a[0]*b[0]+a[2]*b[2]; }
float pathClamp(float x) { return x < 0.f ? 0.f : x > 1.f ? 1.f : x; }
__m128 pathScale(__m128 a,float f) { return _mm_mul_ps(a,_mm_set1_ps(f)); }
__m128 pathClosest(__m128 a, __m128 b, __m128 p) {
    __m128 d = _mm_sub_ps(b,a);
    float n = pathDot(d,d);
    return n < __FLT_EPSILON__ ? a : _mm_add_ps(a,pathScale(d,pathClamp(pathDot(_mm_sub_ps(p,a),d)/n)));
}
float pathLength(__m128 a) { return UnkV_SafeSqrt(UnkV_Dot3(a,a))[0]; }
const Unk_Bitmap2d128* pathBitmap(const void* p) { return pathAt<const Unk_Bitmap2d128*>(p,0x1d8); }

struct PathReadLock {
    uint64_t* word;
    PathReadLock() : word(&pathAt<uint64_t>(g_1520860,0x20)) {
        uint64_t n;
        do { n = *reinterpret_cast<volatile uint64_t*>(word) & 0x7fffffffffffffffull; }
        while (!__sync_bool_compare_and_swap(word,n,n+1));
        _mm_lfence();
    }
    ~PathReadLock() { _mm_sfence(); __sync_fetch_and_sub(word,1); }
};

Unk_NavPoly* pathLink(Unk_NavPoly* poly)
{
    return poly && (poly->m_flags61 & 0x20) ? sub_089a590(g_1520860,poly) : poly;
}

Unk_NavPoly* pathStart(const Unk_PathFindParams* params, Unk_Vec4& pos, bool checkBounds)
{
    NavPolyHandle ph(nullptr);
    ph.m_id = params->field_040[0];
    if (auto poly = sub_08991d0(&ph)) return poly;
    Unk_NavMeshHandle mh = {params->field_040[1]};
    auto mesh = sub_08990d0(&mh);
    if (!mesh) return nullptr;
    auto poly = sub_089da40(mesh,&pos,2.0f);
    if (!poly) {
        Unk_NavMeshProbe q;
        q.m_pos = pos;
        q.m_radius = 1.f;
        sub_089da70(mesh,&q);
        poly = q.m_pPoly;
        __m128 d = _mm_sub_ps(q.m_nearest.m,q.m_pos.m);
        if (!poly || pathXZ(d,d) >= 1.f) return nullptr;
        pos = q.m_nearest;
        if (checkBounds) {
            __m128 margin = _mm_set1_ps(1001.f);
            __m128 lo = _mm_sub_ps(sub_089b600(poly).m,margin);
            __m128 hi = _mm_add_ps(sub_089b730(poly).m,margin);
            if ((_mm_movemask_ps(_mm_and_ps(_mm_cmple_ps(lo,q.m_pos.m),_mm_cmple_ps(q.m_pos.m,hi)))&7)!=7)
                return nullptr;
        }
    }
    return pathLink(poly);
}

void resetPath(Unk_PathFindResults* r)
{
    r->m_count = 0;
    r->field_410 = -1;
    r->field_421 = 0;
    r->field_444 = __FLT_MAX__;
    r->field_423 = r->field_425 = 0;
}

NavSearchWork* pathWorkspace()
{
    auto w = static_cast<NavSearchWork*>(::operator new(0x47410));
    memset(w->visited,0,sizeof(w->visited));
    return w;
}
}

namespace {
unsigned pathCount(const Unk_PathWaypoints* path)
{
    RECON_ASSERT((unsigned)path->m_count <= 64,"m_count >= 0 && m_count <= kMaxCount",
                 ".\\gamelib/gameplay/nav/path-waypoints.h","GetWaypointCount",0x26);
    return (unsigned)path->m_count <= 64 ? path->m_count : 0;
}
__m128 pathUnit(__m128 v)
{
    __m128 d = UnkV_Dot3(v,v);
    return d[0] > 1e-30f ? _mm_mul_ps(v,UnkV_RsqrtNR(d)) : _mm_setzero_ps();
}
float pathSide(__m128 a, __m128 b) { return a[2]*b[0]-a[0]*b[2]; }
}

namespace {
float pathHalf(uint16_t h)
{
    uint32_t mag = h & 0x7fff;
    uint32_t bits = mag == 0 ? 0 : (mag > 0x7bff ? 0x7f800000 : (mag<<13)+0x38000000);
    bits |= (h & 0x8000u)<<16;
    float f;
    memcpy(&f,&bits,4);
    return f;
}

Unk_Vec4 pathPosition(const NavSearchWork* w, const Unk_NavPathNode& node)
{
    return w->has(node.m_index) ? w->positions[node.m_index] : node.m_pos;
}

Unk_Vec4 pathCross(const Unk_NavMesh* mesh, unsigned poly, unsigned edge, __m128 point, float inset)
{
    auto& p = mesh->m_pPolys[poly];
    __m128 a = pathVector(p.m_verts[edge]);
    __m128 line = _mm_sub_ps(pathVector(p.m_verts[(edge+1)&3]),a);
    __m128 d = _mm_sub_ps(_mm_sub_ps(point,mesh->m_50.m),a);
    float len = pathDot(line,line);
    float t = pathDot(line,d)/(len < __FLT_MIN__ ? __FLT_MIN__ : len);
    if (t < inset) t = inset;
    if (t > 1-inset) t = 1-inset;
    return _mm_add_ps(mesh->m_50.m,_mm_add_ps(a,pathScale(line,t)));
}

bool pathReady(const Unk_NavPathNodeMgr* mgr)
{
    return !mgr->m_nodeOverflows && !mgr->m_linkOverflows;
}
}

void* sub_0898540(void*);
void sub_0bfc450(const Unk_Bitmap2d128*,const Unk_Vec4&,const Unk_Vec4&,float*,float*,float);

// @func 0x000887e30
bool sub_0887e30(PathPortal* out, const Unk_NavPoly* poly, uint32_t adjacent, const Unk_Vec4& radius)
{
    bool found = false;
    __m128 a = _mm_setzero_ps(), b = a;
    for (unsigned i=0; i<poly->m_numAdjacent; ++i) {
        if (poly->m_adjacent[i] != adjacent) continue;
        a = pathVector(poly->m_verts[i]);
        b = pathVector(poly->m_verts[(i+1)&3]);
        found = true;
        break;
    }
    __m128 d = _mm_sub_ps(b,a);
    __m128 len = UnkV_SafeSqrt(_mm_set1_ps(pathXZ(d,d)));
    if (_mm_movemask_ps(_mm_cmplt_ps(_mm_add_ps(radius.m,radius.m),len)) == 15) {
        __m128 inset = _mm_mul_ps(radius.m,_mm_div_ps(d,len));
        out->a = _mm_add_ps(a,inset);
        out->b = _mm_sub_ps(b,inset);
    } else {
        out->a = out->b = pathScale(_mm_add_ps(a,b),.5f);
    }
    return found;
}

// @func 0x000887f80
void sub_0887f80(Unk_Vec4* out, const Unk_Vec4& a, const Unk_Vec4& b, const PathPortal& portal)
{
    __m128 edge = _mm_sub_ps(portal.b.m,portal.a.m);
    __m128 normal = _mm_setr_ps(edge[2],0,-edge[0],0);
    float x = pathDot(_mm_sub_ps(a.m,portal.a.m),normal);
    float y = pathDot(_mm_sub_ps(b.m,portal.a.m),normal);
    __m128 p = a.m;
    const __m128 zero = _mm_setzero_ps();
    const __m128 minimum = _mm_set1_ps(__FLT_MIN__);
    if (__builtin_fabsf(y-x) > __FLT_MIN__) {
        __m128 factor = _mm_sub_ps(zero,_mm_set1_ps(x)) * UnkV_RecipNR(_mm_set1_ps(y-x));
        p = _mm_add_ps(a.m,_mm_mul_ps(_mm_sub_ps(b.m,a.m),factor));
    } else if (x != 0 && y == 0) p = b.m;

    // Project in XZ, retaining the reciprocal refinement and clamp order at 0x888076.
    const __m128 xz = _mm_setr_ps(1,0,1,0);
    const __m128 axis = _mm_mul_ps(edge,xz);
    const __m128 offset = _mm_mul_ps(_mm_sub_ps(p,portal.a.m),xz);
    __m128 n = _mm_max_ps(UnkV_Dot3(axis,axis),minimum);
    __m128 t = _mm_mul_ps(UnkV_Dot3(axis,offset),UnkV_RecipNR(n));
    t = _mm_max_ps(_mm_min_ps(t,_mm_set1_ps(1)),zero);
    *out = _mm_add_ps(portal.a.m,_mm_mul_ps(edge,t));
}

// @func 0x000888120
void sub_0888120(Unk_PathFindResults* result, const Unk_Vec4& start, const Unk_Vec4& end, const PathPortal* edges, unsigned count, unsigned limit)
{
    auto path = reinterpret_cast<Unk_PathWaypoints*>(result);
    auto append = [path](const Unk_Vec4& p) {
        if (path->m_count < 64) path->m_points[path->m_count++] = p;
    };
    append(start);
    Unk_Vec4 apex = start, goal = end;
    unsigned left = 0, right = 0;
    for (unsigned i=1; i<count; ++i) {
        __m128 l = _mm_sub_ps(edges[left].a.m,apex.m);
        __m128 r = _mm_sub_ps(edges[right].b.m,apex.m);
        __m128 a = _mm_sub_ps(edges[i].a.m,apex.m);
        __m128 b = _mm_sub_ps(edges[i].b.m,apex.m);
        bool crossed = pathSide(r,a) > 0;
        if (!crossed && pathSide(l,b) >= 0) {
            if (pathSide(l,a) > 0) left = i;
            if (pathSide(r,b) < 0) right = i;
            continue;
        }
        unsigned corner = crossed ? right : left;
        Unk_Vec4 point = crossed ? edges[corner].b : edges[corner].a;
        if (corner > limit) {
            sub_0887f80(&goal,apex,point,edges[limit]);
            break;
        }
        append(point);
        apex = point;
        i = corner+1;
        while (i<count) {
            __m128 d = _mm_sub_ps(crossed ? edges[i].b.m : edges[i].a.m,apex.m);
            if (pathDot(d,d)>0) break;
            ++i;
        }
        left = right = i;
    }
    if (limit < count && pathDot(_mm_sub_ps(goal.m,end.m),_mm_sub_ps(goal.m,end.m)) == 0.f)
        sub_0887f80(&goal,apex,end,edges[limit]);
    __m128 d = _mm_sub_ps(apex.m,goal.m);
    if (pathXZ(d,d) > 0 || pathCount(path) == 1) append(goal);
    result->pad_420 = limit < count;
    result->field_450 = goal;
}

// @func 0x000888770
float sub_0888770(const Unk_PathFindParams* params, const Unk_Vec4& startDistance, const Unk_Vec4& a, const Unk_Vec4& b)
{
    float nearest = __FLT_MAX__;
    const __m128 edge = b.m-a.m;
    const __m128 length2 = UnkV_Dot3(edge,edge);
    const bool point = length2[0] < __FLT_EPSILON__;
    const float inv = point ? 0.f : UnkV_RecipNR(length2)[0];
    for (unsigned i=0; i<params->field_0f0[48]; ++i) {
        __m128 diff = params->field_050[i+2].m - a.m;
        if (!point) {
            float t = pathDot(edge,diff) * inv;
            t = !(t <= 1.f) ? 1.f : t >= 0.f ? t : 0.f;
            diff -= pathScale(edge,t);
        }
        float d = pathLength(diff);
        if (d < nearest) nearest = d;
    }
    float ratio = (startDistance.m[0]-nearest) * UnkV_RecipNR(startDistance.m)[0];
    return ratio > 0 ? 1.f + 4.f*(ratio > .25f ? .25f : ratio) : 1.f;
}

// @func 0x000889030
void sub_0889030(const Unk_PathFindParams* p, NavSearchWork* w, unsigned target, const Unk_Vec4& goal, Unk_PathFindResults* r)
{
    if (target>=8192) return;
    auto nodes = g_15208a8->m_pNodes;
    unsigned n = 0;
    for (unsigned i=target; i<8192; i=w->prev[i]) w->route[n++] = i;
    for (unsigned i=0; i<n/2; ++i) {
        auto temp = w->route[i];
        w->route[i] = w->route[n-1-i];
        w->route[n-1-i] = temp;
    }
    Unk_Vec4 last = pathPosition(w,nodes[target]);
    r->field_444 = w->distance[target] + w->cost(p,goal,last)*sub_0888770(p,_mm_set1_ps(w->nearest),goal,last);
    auto flags = pathAt<uint8_t>(p,0x282);
    Unk_Vec4 end = goal;
    for (unsigned i=0; i<n; ++i) {
        auto& node = nodes[w->route[i]];
        if (node.m_type!=2 || r->field_410!=-1) continue;
        r->field_410 = node.field_20;
        if (flags & 2) {
            auto mesh = sub_08990d0(&node.m_hMesh);
            auto pack = static_cast<Unk_ActionPack*>(sub_0898540(&node.field_20));
            auto pos = sub_0878610(pack,_mm_set1_ps(pathAt<float>(p,0x1f0)));
            end = UnkQ_InvRotate(mesh->m_locator.m_rot.m,_mm_sub_ps(pos.m,mesh->m_locator.m_pos.m));
            n = i;
            break;
        }
    }
    auto path = reinterpret_cast<Unk_PathWaypoints*>(r);
    auto start = p->field_010[2];
    if (!(flags & 1)) {
        auto append = [path](const Unk_Vec4& point) {
            if (path->m_count<64) path->m_points[path->m_count++] = point;
        };
        append(start);
        for (unsigned i=1; i<n; ++i) append(pathPosition(w,nodes[w->route[i]]));
        append(end);
        r->field_450 = end;
        pathAt<uint64_t>(r,0x428) = 0;
    } else {
        unsigned cut = ~0u;
        uint64_t firstMesh = 0;
        Unk_Vec4 radius = _mm_set1_ps(pathAt<float>(p,0x1e4));
        for (unsigned i=0; i+1<n; ++i) {
            auto& a = nodes[w->route[i]];
            auto& b = nodes[w->route[i+1]];
            auto& edge = w->portals[i];
            if (a.m_type==2 || b.m_type==2) {
                edge.a = edge.b = pathPosition(w,a.m_type==2 ? a : b);
                continue;
            }
            auto mesh = sub_08990d0(&a.m_hMesh);
            auto poly = &mesh->m_pPolys[a.field_28];
            unsigned adjacent = b.field_28;
            uint64_t other = pathAt<uint64_t>(&b.m_hMesh,0);
            if (other != pathAt<uint64_t>(&a.m_hMesh,0)) {
                if ((flags&4) && cut>i) cut = i;
                if (!firstMesh) firstMesh = other;
                for (unsigned j=0; j<poly->m_numAdjacent; ++j) {
                    auto id = poly->m_adjacent[j];
                    if (id==~0u) continue;
                    auto& neighbor = mesh->m_pPolys[id];
                    if (!(neighbor.m_flags61&0x20)) continue;
                    auto& link = mesh->m_links[neighbor.m_iLink];
                    if (pathAt<uint64_t>(&link.m_hMesh,0)==other && link.m_iPoly==b.field_28) adjacent = id;
                }
            }
            sub_0887e30(&edge,poly,adjacent,radius);
            edge.a.m = _mm_add_ps(edge.a.m,mesh->m_50.m);
            edge.b.m = _mm_add_ps(edge.b.m,mesh->m_50.m);
        }
        if (n) {
            w->portals[n-1].a = w->portals[n-1].b = end;
            sub_0888120(r,start,end,w->portals,n,cut==n-1 ? ~0u : cut);
        }
        pathAt<uint64_t>(r,0x428) = firstMesh;
    }
    float set = 0, clear = 0, curve = 0;
    float scale = pathAt<float>(p,0x1e0);
    auto prev = start;
    unsigned count = pathCount(path);
    for (unsigned i=0; i<=count; ++i) {
        auto point = i<count ? path->m_points[i] : end;
        if (auto bitmap = pathBitmap(p)) {
            auto origin = p->field_050[0].m;
            Unk_Vec4 a = pathScale(_mm_sub_ps(prev.m,origin),1.f/scale);
            Unk_Vec4 b = pathScale(_mm_sub_ps(point.m,origin),1.f/scale);
            sub_0bfc450(bitmap,a,b,&set,&clear,scale);
        }
        if (i<count && (flags&16)) curve += sub_088a610(p,prev,point);
        prev = point;
    }
    pathAt<float>(r,0x438) = clear;
    pathAt<float>(r,0x43c) = set;
    pathAt<float>(r,0x440) = curve;
    pathAt<uint8_t>(r,0x426) = 0;
    if (count>=2) {
        auto unit = [](__m128 v) {
            return pathDot(v,v)>1.e-30f ? pathUnit(v) : _mm_setr_ps(0,0,1,0);
        };
        auto dir = unit(_mm_sub_ps(path->m_points[1].m,path->m_points[0].m));
        pathAt<uint8_t>(r,0x426) = pathDot(dir,unit(_mm_sub_ps(goal.m,start.m))) > .8f;
    }
}

// @func 0x00088a610
float sub_088a610(const void* ctx, const Unk_Vec4& a, const Unk_Vec4& b)
{
    __m128 d = _mm_sub_ps(b.m,a.m);
    float length = pathLength(d);
    auto curve = &pathAt<Unk_PointCurve>(ctx,0x220);
    auto& frame = pathAt<Locator>(ctx,0x200);
    float overlap = sub_0866010(curve,frame,a,b);
    if (!(overlap > 0)) return length;
    float ratio = overlap/length;
    Unk_Vec4 forward = UnkQ_Rotate(frame.m_rot.m,_mm_setr_ps(0,0,1,0));
    float dot = pathDot(pathScale(d,1.f/length),forward.m);
    float first = 1.f-sub_0866be0(a,frame.m_pos,forward,curve);
    float last = 1.f-sub_0866be0(b,frame.m_pos,forward,curve);
    float weight = 1.f+ratio*1.5f*(first+last);
    return weight*length*(1.f+(dot > 0 ? dot : 0)*2.f*ratio*weight);
}

// @func 0x00088a8a0
void sub_088a8a0(const Unk_StaticPathFindParams* p, Unk_PathFindResults* r)
{
    auto mgr = g_15208a8;
    PathReadLock lock;
    Unk_Vec4 from = p->field_010[2], to = p->field_290;
    auto start = pathStart(p,from,false);
    auto goal = sub_088ab60(p,p->field_2a0[0],p->field_2a0[1],&to);
    resetPath(r);
    if (start && goal && pathReady(mgr)) {
        ScopedTempAllocator temp("",0,"");
        auto w = pathWorkspace();
        if (sub_088ad60(p,w,start,goal,from,&to,nullptr)) {
            sub_0889030(p,w,goal->m_iPathNode,to,r);
            r->field_421 = 1;
        }
    }
    sub_088c0a0(r,p,to);
    r->pad_422 = 1;
}

// @func 0x00088ab60
Unk_NavPoly* sub_088ab60(const Unk_PathFindParams* p, Unk_NavId polyId, Unk_NavId meshId, Unk_Vec4* goal)
{
    RECON_ASSERT(goal,"pGoalPosPs",PATH_FIND_FILE,"FindGoalPoly",0x4b2);
    NavPolyHandle ph(nullptr);
        ph.m_id = polyId;
    if (auto result = sub_08991d0(&ph)) return result;
    float y = pathAt<float>(p,0x1e8);
    for (int i=0; i<2; ++i) {
        Unk_NavMeshHandle mh = {i ? p->field_040[1] : meshId};
        if (auto mesh = sub_08990d0(&mh))
            if (auto poly = sub_089da40(mesh,goal,y)) return pathLink(poly);
    }
    auto& loc = pathAt<Locator>(p,0x10);
    Unk_FindNavMeshParams q = {};
    q.m_pos = _mm_add_ps(loc.m_pos.m,UnkQ_Rotate(loc.m_rot.m,goal->m));
    q.m_radius = pathAt<float>(p,0x1ec);
    q.m_yThreshold = y;
    q.m_bindSpawnerId = p->field_270;
    sub_089a6e0(g_1520860,&q);
    if (!q.m_pPoly) return nullptr;
    *goal = UnkQ_InvRotate(loc.m_rot.m,_mm_sub_ps(q.m_nearestPos.m,loc.m_pos.m));
    return pathLink(q.m_pPoly);
}

// @func 0x00088ad60
bool sub_088ad60(const Unk_PathFindParams* p, NavSearchWork* w, Unk_NavPoly* start, Unk_NavPoly* goal, const Unk_Vec4& from, const Unk_Vec4* to, const uint64_t* goals)
{
    auto mgr = g_15208a8;
    auto links = mgr->m_pLinks;
    auto nodes = mgr->m_pNodes;
    int target = goal ? goal->m_iPathNode : -1;
    unsigned mode = pathAt<uint32_t>(p,0x284);
    w->cost = mode==1 ? sub_088e4a0 : mode==2 ? sub_088a610 : sub_088e430;
    w->nearest = __FLT_MAX__;
    for (unsigned j=0; j<p->field_0f0[48]; ++j) {
        float d = pathLength(_mm_sub_ps(p->field_010[2].m,p->field_050[2+j].m));
        if (d < w->nearest) w->nearest = d;
    }
    Unk_PathOpenList open = {0,2048,w->queue,w->costs};
    auto length = new float[8192];
    auto state = new uint8_t[8192]();
    uint64_t pending[128] = {};
    unsigned remaining = 0;
    if (goals) {
        memcpy(pending,goals,sizeof(pending));
        for (auto mask : pending) remaining += __builtin_popcountll(mask);
    }
    unsigned first = start->m_iPathNode;
    w->prev[first] = 0xffff;
    w->distance[first] = length[first] = 0;
    if (goal) {
        w->mark(target);
        w->positions[target] = *to;
    }
    w->mark(first);
    w->positions[first] = from;
    open.Push(&w->slots[first],0);
    uint64_t mask = 1ull << (first&63);
    if (pending[first>>6] & mask) {
        pending[first>>6] &= ~mask;
        --remaining;
    }
    while (open.m_count) {
        unsigned i = open.Pop()-w->slots;
        auto& current = nodes[i];
        auto mesh = sub_08990d0(&current.m_hMesh);
        if (int(i)==target) return true;
        mask = 1ull << (i&63);
        if (goals && (pending[i>>6] & mask)) {
            pending[i>>6] &= ~mask;
            if (!--remaining) return false;
        }
        state[i] = 2;
        for (unsigned k=current.m_firstLink; k && k<mgr->m_maxLinks; k=links[k].m_next) {
            auto& link = links[k];
            if (link.m_data == (pathAt<uint8_t>(p,0x282)&128 ? 1u : 2u)) continue;
            unsigned j = link.m_target;
            if (j>=mgr->m_maxNodes) continue;
            auto& next = nodes[j];
            if (!sub_08990f0(&next.m_hMesh) || state[j]==2 || (next.m_flags&1)) continue;
            Unk_Vec4 a = pathPosition(w,current);
            Unk_Vec4 b = pathPosition(w,next);
            if (next.m_type == 1)
                b = current.m_type==1 ? pathCross(mesh,current.field_28,link.m_edge,a.m,.1f) : a;
            if (next.m_type==2) {
                bool allowed = sub_08aa700(p->field_274[1],next.field_2e);
                if (!allowed || (next.field_24 && !(next.field_24&p->field_274[2])) ||
                    !(p->field_274[0] & (1u<<(next.field_2d&31)))) {
                    state[j] = 2;
                    continue;
                }
            }
            float step = w->cost(p,b,a);
            float cost = w->distance[i] + step*sub_0888770(p,_mm_set1_ps(w->nearest),b,a);
            if (next.m_type==2 && (current.m_type!=2 || current.field_20!=next.field_20)) {
                cost += pathHalf(next.m_halfSize);
                if ((unsigned)p->field_1f4==next.field_20) cost -= 3;
                if (cost < 0) cost = 0;
            }
            float distance = length[i] + pathLength(_mm_sub_ps(a.m,b.m));
            if (!goal && distance >= pathAt<float>(p,0x288)) continue;
            if (state[j]==1 ? w->distance[j]<=cost : open.m_count==open.m_max) continue;
            w->prev[j] = i;
            w->distance[j] = cost;
            length[j] = distance;
            float priority = cost;
            if (to) priority += 1.01f*(mode==1 ? 10.f : 1.f)*pathLength(_mm_sub_ps(to->m,b.m));
            if (state[j]==1) open.Update(&w->slots[j],priority);
            else {
                state[j] = 1;
                open.Push(&w->slots[j],priority);
            }
            w->mark(j);
            w->positions[j] = b;
        }
    }
    return false;
}

// @func 0x00088c0a0
void sub_088c0a0(Unk_PathFindResults* r, const Unk_PathFindParams* p, const Unk_Vec4& goal)
{
    auto path = reinterpret_cast<Unk_PathWaypoints*>(r);
    pathAt<float>(r,0x430) = path->sub_08975f0();
    auto flags = pathAt<uint8_t>(p,0x282);
    if (!(flags & 32) || !r->field_421) return;
    unsigned n = pathCount(path);
    float cost = 0.f;
    if (auto bitmap = pathBitmap(p)) {
        float scale = pathAt<float>(p,0x1e0);
        __m128 origin = p->field_050[0].m;
        for (unsigned i=1; i<n; ++i) {
            Unk_Vec4 a = pathScale(_mm_sub_ps(path->m_points[i-1].m,origin),1.f/scale);
            Unk_Vec4 b = pathScale(_mm_sub_ps(path->m_points[i].m,origin),1.f/scale);
            cost += scale*sub_0bfc010(bitmap,a,b,_mm_setzero_ps(),_mm_set1_ps(1.f)).m[0];
        }
    }
    pathAt<float>(r,0x434) = cost;
    if (flags & 64) pathAt<uint8_t>(r,0x423) = sub_088dde0(path,p->field_050[1]);
    // The first loop keeps the initial waypoint in xmm7. The second
    // loop advances its start point on every iteration (0x88c6ca).
    for (int pass=0; pass<2; ++pass) {
        if (pass && !pathAt<uint8_t>(p,0x1d0)) break;
        unsigned count = pass ? 1 : p->field_0f0[48];
        float nearest = __FLT_MAX__, baseline = __FLT_MAX__;
        for (unsigned j=0; j<count; ++j) {
            __m128 ref = pass ? p->field_1c0.m : p->field_050[2+j].m;
            float a = pathLength(_mm_sub_ps(p->field_010[2].m,ref));
            float b = pathLength(_mm_sub_ps(goal.m,ref));
            if (a < baseline) baseline = a;
            if (b < baseline) baseline = b;
            for (unsigned i=1; i<n; ++i) {
                __m128 start = path->m_points[pass ? i-1 : 0].m;
                __m128 pos = pathClosest(start,path->m_points[i].m,ref);
                float d = pathLength(_mm_sub_ps(pos,ref));
                if (d < nearest) nearest = d;
            }
        }
        if (nearest <= .75f*baseline) pathAt<uint8_t>(r,0x424+pass) = 1;
    }
}

// @func 0x00088c990
void FindMultiplePaths(const Unk_MultiPathFindParams* p, Unk_MultiPathFindResults* out)
{
    auto mgr = g_15208a8;
    PathReadLock lock;
    Unk_Vec4 from = p->field_010[2];
    auto start = pathStart(p,from,true);
    if (start && pathReady(mgr)) {
        ScopedTempAllocator temp("",0,"");
        auto w = pathWorkspace();
        auto targets = new Unk_NavPoly*[p->m_numGoals];
        auto points = new Unk_Vec4[p->m_numGoals];
        uint64_t goals[128] = {};
        for (unsigned i=0; i<p->m_numGoals; ++i) {
            points[i] = p->field_290[i];
            targets[i] = sub_088ab60(p,p->field_590[i],p->field_710[i],&points[i]);
            if (targets[i]) {
                unsigned id = targets[i]->m_iPathNode;
                goals[id>>6] |= 1ull << (id&63);
            }
        }
        sub_088ad60(p,w,start,nullptr,from,nullptr,goals);
        for (unsigned i=0; i<p->m_numGoals; ++i) {
            auto r = &out->m_results[i];
            resetPath(r);
            if (targets[i] && w->has(targets[i]->m_iPathNode)) {
                sub_0889030(p,w,targets[i]->m_iPathNode,points[i],r);
                r->field_421 = 1;
            }
            sub_088c0a0(r,p,points[i]);
            r->pad_422 = 1;
            ++pathAt<uint32_t>(out,0xd500);
        }
    }
    RECON_ASSERT(p->field_000==0xdeadbea7,"multiplePathParams.m_sentinel == FindStaticPathParams::kSentinel",
                 PATH_FIND_FILE,"FindMultiplePaths",0x6df);
}

// @func 0x00088ce50
void sub_088ce50(const Unk_ReachablePolysParams* p, Unk_ReachablePolysResults* out)
{
    ScopedTempAllocator temp("",0,"");
    auto w = pathWorkspace();
    auto mgr = g_15208a8;
    auto links = mgr->m_pLinks;
    auto nodes = mgr->m_pNodes;
    unsigned count = 0;
    auto finish = [&]() {
        out->m_count = count;
        pathAt<uint8_t>(out,0x6014) = 1;
    };
    Unk_NavMeshHandle mh = {p->field_20[0]};
    auto mesh = sub_08990d0(&mh);
    if (!mesh) return finish();
    Unk_Vec4 origin = p->field_00;
    auto& loc = mesh->m_locator;
    Unk_Vec4 world = _mm_add_ps(loc.m_pos.m,UnkQ_Rotate(loc.m_rot.m,origin.m));
    Unk_NavPoly* start = nullptr;
    if (pathAt<uint32_t>(p,0x28) == pathAt<uint64_t>(p,0x20))
        start = &mesh->m_pPolys[p->field_20[1].m_iPoly];
    if (!start) {
        Unk_NavMeshProbe q;
        q.m_pos = _mm_sub_ps(origin.m,mesh->m_50.m);
        q.m_radius = 1.f;
        sub_089cd20(mesh,&q);
        auto d = _mm_sub_ps(q.m_pos.m,q.m_nearest.m);
        if (pathXZ(d,d)<1 && __builtin_fabsf(d[1])<p->m_yThreshold) {
            start = q.m_pPoly;
        } else {
            Unk_FindNavMeshParams probe = {};
            probe.m_pos = world;
            probe.m_radius = 1.f;
            probe.m_yThreshold = p->m_yThreshold;
            probe.m_bindSpawnerId = p->field_30;
            sub_089a6e0(g_1520860,&probe);
            if ((start = probe.m_pPoly)) {
                auto& frame = probe.m_pMesh->m_locator;
                origin = UnkQ_InvRotate(frame.m_rot.m,_mm_sub_ps(world.m,frame.m_pos.m));
            }
        }
    }
    if (!start || start->m_iPathNode>=mgr->m_maxNodes || !pathReady(mgr)) return finish();
    unsigned first = start->m_iPathNode;
    Unk_PathOpenList open = {0,2048,w->queue,w->costs};
    uint64_t seen[128] = {};
    seen[first>>6] |= 1ull<<(first&63);
    w->distance[first] = 0;
    w->mark(first);
    w->positions[first] = origin;
    open.Push(&w->slots[first],0);
    while (open.m_count) {
        unsigned i = open.Pop()-w->slots;
        auto& current = nodes[i];
        auto src = sub_08990d0(&current.m_hMesh);
        auto a = pathPosition(w,current);
        if (current.m_type==1) {
            out->m_polys[count] = current.m_hMesh.m_id;
            out->m_polys[count].m_iPoly = current.field_28;
            // 0x88d62a broadcasts the accumulated distance, despite the m_pos name.
            out->m_pos[count] = _mm_set1_ps(w->distance[i]);
            if (++count == 1024) break;
        }
        for (unsigned k=current.m_firstLink; k && k<mgr->m_maxLinks; k=links[k].m_next) {
            auto& link = links[k];
            if (link.m_data == (p->field_40&4 ? 1u : 2u)) continue;
            unsigned j = link.m_target;
            if (j>=mgr->m_maxNodes) continue;
            uint64_t mask = 1ull<<(j&63);
            if (seen[j>>6]&mask) continue;
            auto& next = nodes[j];
            if ((next.m_flags&1) && !(p->field_40&1)) continue;
            seen[j>>6] |= mask;
            Unk_Vec4 b;
            if (next.m_type==2) {
                if (!sub_08aa700(p->field_38,next.field_2e) || !(next.field_24&p->field_3c)) continue;
                b = pathPosition(w,next);
            } else {
                auto dest = sub_08990d0(&next.m_hMesh);
                if (!dest) continue;
                Unk_Vec4 nearest;
                sub_089c660(&dest->m_pPolys[next.field_28],&nearest,origin);
                auto d = _mm_sub_ps(origin.m,nearest.m);
                if (pathXZ(d,d)>=p->m_radius*p->m_radius || __builtin_fabsf(d[1])>=p->m_yThreshold) continue;
                b = current.m_type==2 ? a : pathCross(src,current.field_28,link.m_edge,a.m,0);
                w->mark(j);
                w->positions[j] = b;
            }
            float distance = w->distance[i]+pathLength(_mm_sub_ps(b.m,a.m));
            if (!(p->field_40&2)) distance += pathHalf(next.m_halfSize);
            if (distance < p->field_18 && open.m_count < open.m_max) {
                w->distance[j] = distance;
                open.Push(&w->slots[j],distance);
            }
        }
    }
    finish();
}

// @func 0x00088dde0
bool sub_088dde0(const Unk_PathWaypoints* path, const Unk_Vec4& ref)
{
    unsigned n = pathCount(path);
    if (n < 2) return true;
    __m128 best = path->m_points[0].m;
    __m128 d = _mm_sub_ps(ref.m,best);
    float closest = pathDot(d,d);
    for (unsigned i=1; i<n; ++i) {
        __m128 prev = path->m_points[i-1].m, now = path->m_points[i].m;
        if (i+1 < n && pathDot(_mm_sub_ps(now,prev),_mm_sub_ps(path->m_points[i+1].m,now)) < 0.8660254f)
            return false;
        __m128 delta = _mm_sub_ps(ref.m,now);
        float dist = pathDot(delta,delta);
        if (pathDot(_mm_sub_ps(now,best),pathUnit(_mm_sub_ps(prev,ref.m))) > 3.f && dist >= 36.f)
            return false;
        if (dist < closest) {
            closest = dist;
            best = now;
        }
    }
    return true;
}

// @func 0x00088e070
Unk_Vec4 sub_088e070(const Unk_PathFindParams* params, const Unk_PathWaypoints* path)
{
    return sub_088e0a0(reinterpret_cast<const float*>(params->field_0f0),params->field_0f0[48],path);
}

// @func 0x00088e0a0
Unk_Vec4 sub_088e0a0(const float* refs, unsigned count, const Unk_PathWaypoints* path)
{
    if (path->sub_08975f0() < 0.5f) return _mm_setzero_ps();
    float total = 0.f;
    unsigned n = pathCount(path);
    for (unsigned i=1; i<n; ++i) {
        __m128 a = path->m_points[i-1].m, b = path->m_points[i].m;
        __m128 d = _mm_sub_ps(b,a);
        for (unsigned j=0; j<count; ++j) {
            __m128 p = pathVector(refs+6*j);
            if (pathDot(pathUnit(d),pathUnit(_mm_sub_ps(p,a))) < 0.f) continue;
            if (pathLength(_mm_sub_ps(p,pathClosest(a,b,p))) < 5.f)
                total += pathLength(d);
        }
    }
    return _mm_set1_ps(total);
}

// @func 0x00088e4a0
float sub_088e4a0(const void* ctx, const Unk_Vec4& a, const Unk_Vec4& b)
{
    float scale = pathAt<float>(ctx,0x1e0);
    __m128 origin = pathAt<Unk_Vec4>(ctx,0x50).m;
    Unk_Vec4 from = pathScale(_mm_sub_ps(a.m,origin),1.f/scale);
    Unk_Vec4 to = pathScale(_mm_sub_ps(b.m,origin),1.f/scale);
    return scale*sub_0bfc010(pathBitmap(ctx),from,to,_mm_set1_ps(10.f),_mm_set1_ps(65.f)).m[0];
}
