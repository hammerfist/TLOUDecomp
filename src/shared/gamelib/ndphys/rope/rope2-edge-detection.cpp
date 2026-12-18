// shared/src/gamelib/ndphys/rope/rope2-edge-detection.cpp, TU 972.
// 0x9537a0..0x955a78, 5 functions, phys8. [N] Path and PrepareEdge from assertion.
// [I] Construct contacts for rope bends and relax the resulting edge positions.
#include "unk/ndphys.h"
#include "unk/assert.h"
#include "unk/msg.h"
#include <string.h>

extern uint8_t g_16e2798[];
bool g_1520aa9 = true;

namespace {
inline __m128 Unit(__m128 v)
{
    return UnkV_NormalizeOr(v,UnkV_Dot3(v,v),_mm_setzero_ps());
}
inline bool IsZero(__m128 v) { return UnkV_AllTrue(_mm_cmpeq_ps(v,_mm_setzero_ps())); }
inline __m128 Point(__m128 v) { return _mm_blend_ps(v,_mm_set1_ps(1),8); }
inline __m128 Distance(__m128 n, __m128 v)
{
    __m128 t = n*Point(v);
    t += _mm_permute_ps(t,0x39);
    return t+_mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(t),1));
}
inline __m128 Cross(__m128 a, __m128 b)
{
    return _mm_permute_ps(a*_mm_permute_ps(b,9)-b*_mm_permute_ps(a,9),9);
}
inline __m128 Error(Unk_RopeContacts* c, __m128 p)
{
    __m128 d = sub_094ffe0(c,&p,0,0xcf).m;
    return UnkV_Dot3(d,d);
}
inline void TryPair(Unk_Rope2* r, Unk_RopeContacts* c, const Unk_RopeContacts* other, uint32_t i)
{
    c->planes[1] = other->planes[i];
    c->points[1] = other->points[i];
    __m128 radius = _mm_set1_ps(r->radius);
    sub_094f5f0(c,&radius);
}
}

// @func 0x009537a0
bool sub_09537a0(Unk_Rope2* r, const __m128* current, const __m128* target, const __m128* adjacent,
                 const Unk_RopeContacts* other, __m128* out, Unk_RopeContacts* c)
{
    __m128 n = c->planes[0];
    if (other->flags&0x10) {
        for (int i = 0; i < 4; i += 2) {
            if (i && !(other->flags&0x20)) break;
            __m128 a = UnkV_Dot3(n,other->planes[i]), b = UnkV_Dot3(n,other->planes[i+1]);
            TryPair(r,c,other,UnkV_AllTrue(_mm_cmplt_ps(b,a)) ? i : i+1);
            if (c->flags&0x10) break;
        }
    } else {
        for (uint32_t i = 0; i < other->count; ++i) {
            if (IsZero(other->planes[i])) continue;
            TryPair(r,c,other,i);
            if (c->flags&0x10) break;
        }
        if (!(c->flags&0x10)) {
            __m128 d = *adjacent-*current;
            d -= n*UnkV_Dot3(n,d);
            if (_mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(d,d))) == 0) {
                *out = *current;
                return true;
            }
            d = Unit(d);
            c->planes[1] = _mm_blend_ps(d,UnkV_Dot3(d,_mm_setzero_ps()-*adjacent),8);
            c->flags |= 0x10;
        }
    }
    if (!(c->flags&0x10)) return false;
    __m128 projected = *target;
    if (IsZero(sub_094ffe0(c,&projected,r->radius,0xff).m)) return false;
    __m128 e0 = Error(c,*current), e1 = Error(c,projected);
    *out = UnkV_AllTrue(_mm_cmplt_ps(e0,e1)) ? *current : projected;
    return true;
}

namespace {
inline bool Behind(__m128 plane, __m128 pos)
{
    return UnkV_AllTrue(_mm_cmplt_ps(Distance(plane,pos),_mm_set1_ps(-0.001f)));
}

inline bool Crosses(__m128 start, __m128 end, const __m128* planes)
{
    __m128 dir = Unit(end-start), dot = UnkV_Dot3(dir,planes[0]);
    __m128 offset = _mm_setzero_ps();
    if (_mm_cvtss_f32(dot) != 0)
        offset = dir*((_mm_setzero_ps()-Distance(planes[0],start))*UnkV_RecipNR(dot));
    return Behind(planes[1],start+offset);
}
}

// @func 0x00953c50
bool sub_0953c50(Unk_Rope2* r, const __m128* start, const __m128* end, float a, float b,
                 uint32_t first, uint32_t last, __m128* out, float* outD, Unk_RopeContacts* edge)
{
    if (g_16e2798[2]) return false;
    int step = b > a ? 1 : -1;
    for (uint32_t i = first; i != last+step; i += step) {
        __m128 current = r->positions[i];
        __m128 next = i == last ? *end : r->positions[i+step];
        float d = i == last ? b : r->distances[i+step];
        __m128 target = *start+(next-*start)*_mm_set1_ps((r->distances[i]-a)/(d-a));
        Unk_RopeContacts extra;
        memset(edge,0,sizeof(*edge));
        memset(&extra,0,sizeof(extra));
        Unk_RopeContacts* c = edge;
        Unk_RopeContacts* src = r->contacts+i;
        int found = 0;
        uint32_t j = 0;
        for (uint32_t k = 0; k < 4; k += 2) {
            if (!(src->flags&(0x10<<(k/2)))) continue;
            j = k+2;
            if (!Crosses(*start,next,src->planes+k)) continue;
            c->planes[0] = src->planes[k];
            c->points[0] = src->points[k];
            c->planes[1] = src->planes[k+1];
            c->points[1] = src->points[k+1];
            c->flags = 0x10;
            sub_094ffe0(c,&target,r->radius,0xff);
            __m128 before = Error(c,current), after = Error(c,target);
            if (!(_mm_cvtss_f32(after) > r->radius*r->radius && UnkV_AllTrue(_mm_cmplt_ps(before,after))))
                current = target;
            ++found;
            c = &extra;
        }
        for (; j < src->count && found < 2; ++j) {
            memset(c,0,sizeof(*c));
            __m128 plane = src->planes[j];
            if (IsZero(plane)) continue;
            c->planes[0] = plane;
            c->points[0] = src->points[j];
            if (Behind(plane,*start)) {
                Unk_RopeContacts prev;
                if (i == first && r->distances[i-step] != a) memset(&prev,0,sizeof(prev));
                else prev = r->contacts[i-step];
                float prevD = i == first ? a : r->distances[i-step];
                __m128 pos = *start+(current-*start)*_mm_set1_ps((prevD-a)/(r->distances[i]-a));
                if (sub_09537a0(r,&current,&target,&pos,&prev,out,c)) {
                    if (++found == 2) break;
                    current = *out;
                    c = &extra;
                }
            }
            if (Behind(plane,next)) {
                Unk_RopeContacts following;
                if (i == last && r->distances[i+step] != b) memset(&following,0,sizeof(following));
                else following = r->contacts[i+step];
                if (sub_09537a0(r,&current,&target,&next,&following,out,c)) {
                    if (++found == 2) break;
                    current = *out;
                    c = &extra;
                }
            }
        }
        if (!found) continue;
        *out = current;
        *outD = r->distances[i];
        if (found == 2) {
            edge->planes[2] = extra.planes[0];
            edge->points[2] = extra.points[0];
            edge->planes[3] = extra.planes[1];
            edge->points[3] = extra.points[1];
            __m128 radius = _mm_set1_ps(r->radius);
            sub_094f5f0(edge,&radius);
        }
        return true;
    }
    return false;
}


struct Unk_972Edge {
    __m128 bisector, transverse;
};

// @func 0x00954c40
void PrepareEdge(const Unk_RopeContacts* c, uint32_t i, const void* unused, Unk_972Edge* edge)
{
    // Q14: every Dot3 here adds the swapped pair first (UnkV_Dot3P), as the original does.
    __m128 a = c->planes[i], b = c->planes[i+1];
    __m128 axis = Cross(a,b);
    __m128 len = UnkV_SafeSqrt(UnkV_Dot3P(axis,axis));
    __m128 zero = _mm_setzero_ps();
    if (_mm_cvtss_f32(len) <= 0.001f) {
        edge->bisector = edge->transverse = zero;
        return;
    }
    axis *= UnkV_RecipNR(len);
    __m128 n = a+b;
    __m128 l = UnkV_SafeSqrt(UnkV_Dot3P(n,n));
    RECON_ASSERTF(_mm_cvtss_f32(l) > 0.001f,"l > 0.001f",
        "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/ndphys/rope/rope2-edge-detection.cpp",
        "PrepareEdge",400,"Rope has hit a too sharp edge. The collision at this point is probably not right");
    n *= UnkV_RecipNR(l);
    __m128 from = zero-a*UnkV_Splat3(c->planes[i]);
    __m128 to = zero-b*UnkV_Splat3(c->planes[i+1]);
    __m128 tangent = Cross(axis,a);
    __m128 pos = from+tangent*UnkV_Dot3P(b,to-from)*UnkV_RecipNR(UnkV_Dot3P(b,tangent));
    edge->bisector = _mm_blend_ps(n,zero-UnkV_Dot3P(n,pos),8);
    __m128 transverse = Cross(axis,n);
    edge->transverse = _mm_blend_ps(transverse,zero-UnkV_Dot3P(transverse,pos),8);
}

namespace {
inline __m128 Intersection(__m128 plane, __m128 start, __m128 dir)
{
    return start-dir*UnkV_Dot4(Point(start),plane)*UnkV_RecipNR(UnkV_Dot3(plane,dir));
}
inline float LengthSq(__m128 d) { return _mm_cvtss_f32(UnkV_Dot3(d,d)); }
}

// @func 0x00954f90
bool sub_0954f90(const Unk_972Edge* e, const __m128* a, const __m128* b)
{
    __m128 mid = Intersection(e->transverse,*a,Unit(*b-*a));
    return _mm_cvtss_f32(UnkV_Dot4(Point(mid),e->bisector)) < 0;
}

// @func 0x009550a0
void sub_09550a0(Unk_Rope2* r, __m128* points, uint8_t* flags, float* distances, Unk_RopeContacts* contacts,
                 uint32_t* count)
{
    ScopedTempAllocator temp("",0,"");
    auto edges = new Unk_972Edge[2*(*count)];
    for (uint32_t i = 1; i < *count-1; ++i) {
        if (!(flags[i]&4)) continue;
        if ((flags[i]&2) || !g_1520aa9) sub_094ffe0(contacts+i,points+i,0,0xcf);
        // [V] Output in rcx. The third integer slot is unused in PrepareEdge.
        PrepareEdge(contacts+i,0,nullptr,edges+2*i);
        if (contacts[i].flags&0x20) PrepareEdge(contacts+i,2,nullptr,edges+2*i+1);
    }
    uint32_t iteration = 0;
    for (;;) {
        float minDot = 1, maxMove = 0;
        for (uint32_t i = 1; i <= *count-1;) {
            if (!(flags[i]&4)) { ++i; continue; }
            __m128 a = points[i-1], b = points[i+1];
            auto e = edges+2*i;
            if (!sub_0954f90(e,&a,&b) && (!(contacts[i].flags&0x20) || !sub_0954f90(e+1,&a,&b))) {
                // [V 0x955547..0x9555cc] Original shift includes the following spare slot.
                uint32_t n = *count-i;
                memmove(points+i,points+i+1,n*sizeof(*points));
                memmove(flags+i,flags+i+1,n);
                memmove(distances+i,distances+i+1,n*sizeof(*distances));
                memmove(contacts+i,contacts+i+1,n*sizeof(*contacts));
                memmove(e,e+2,2*n*sizeof(*e));
                --*count;
                iteration = 0;
                maxMove = 1000;
                continue;
            }
            if ((flags[i]&2) || !g_1520aa9) {
                __m128 n = e->bisector;
                a -= n*UnkV_Dot4(n,Point(a));
                b -= n*UnkV_Dot4(n,Point(b));
                __m128 d = b-a;
                __m128 mid = IsZero(e->transverse) ? a+d*_mm_set1_ps(0.5f)
                    : Intersection(e->transverse,a,UnkV_NormalizeOr(d,UnkV_Dot3(d,d),_mm_setr_ps(0,0,1,0)));
                __m128 old = points[i];
                for (int j = 0; j < 2; ++j) {
                    __m128 p = j ? b : a;
                    if (LengthSq(old-p) > 1e-6f) {
                        float dot = _mm_cvtss_f32(UnkV_Dot3(Unit(old-p),Unit(mid-p)));
                        if (dot < minDot) minDot = dot;
                    }
                }
                float move = LengthSq(old-mid);
                if (move > maxMove) maxMove = move;
                points[i] = mid;
            }
            ++i;
        }
        if (++iteration > 10*(*count) || (minDot >= 0.999f && maxMove <= 0.001f)) break;
    }
}
