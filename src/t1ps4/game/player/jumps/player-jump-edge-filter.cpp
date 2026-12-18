// t1ps4/src/game/player/jumps/player-jump-edge-filter.cpp
// TU 569, 0x590710..0x593b70, 41 functions. Reconstruction by player10.
// Path and factory names from the root-node assertions at 0x591620..0x591fe0.
// [I] Each stage transforms one input and sends the result to all children.
// A child list uses an embedded sentinel at +0x10, overlapping the prev field.
#include "unk/player-edge-filter.h"
#include "unk/player-climb-jumps.h"
#include "unk/player-ladder-jumps.h"
#include "unk/player-swim.h"
#include "unk/render.h"
#include "unk/ndlib-io.h"
#include "unk/game-ai.h"
#include "unk/corelib-memory.h"

#define FILTER_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/jumps/player-jump-edge-filter.cpp"
void* operator new(size_t);
inline void* operator new(size_t, void* p) { return p; }

namespace EdgeFilter {
template<class T> inline T& at(const void* p, ptrdiff_t offset)
{
    return *(T*)((uint8_t*)p + offset);
}
template<class T> inline T slot(void* p, int offset)
{
    return (T)at<const uintptr_t*>(p, 0)[offset / 8];
}

struct EdgeInput {
    Unk_FeatureEdgeRef edge;
    Unk_Vec4 point;
};
struct Candidate {
    Locator loc;
    Unk_Vec4 normal;
    const EdgeInput* source;
    float distance, alignment;
};
static_assert(offsetof(EdgeInput, point) == 0x20 && sizeof(Candidate) == 0x40, "filter payloads");

struct Node {
    const uintptr_t* table;
    Node *next, *prev;

    Node* end() { return (Node*)&prev; }
    Node*& first() { return at<Node*>(this, 0x18); }
    Node*& last()  { return at<Node*>(this, 0x20); }

    void insertBefore(Node* child, Node* pos)
    {
        child->prev = pos->prev;
        child->next = pos;
        pos->prev = child;
        child->prev->next = child;
    }

    void destroy() { slot<void (*)(Node*)>(this, 8)(this); }
};

inline void releaseRoot(void* owner)
{
    at<const uintptr_t*>(owner, 0) = vt_14c1960 + 2;
    if (Node* root = at<Node*>(owner, 8))
        root->destroy();
}

inline void releaseChildren(Node* node, const uintptr_t* table)
{
    node->table = table + 2;
    for (Node* child = node->first(); child != node->end();) {
        Node* next = child->next;
        next->prev = child->prev;
        child->prev->next = next;
        child->next = child->prev = NULL;
        if (child)
            child->destroy();
        child = next;
    }
}

inline void relocate(void*& ptr, intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    char* p = (char*)ptr;
    if (p < (char*)hi && p >= (char*)lo && p)
        ptr = p + delta;
}

inline void relocateChildren(Node* node, intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    for (Node* p = node->first(); p != node->end(); p = p->next)
        slot<void (*)(Node*, intptr_t, uintptr_t, uintptr_t)>(p, 0x18)(p, delta, lo, hi);
    if (!node->first())
        return;
    // Follow the original links even when rewriting them.
    for (Node* p = node->first(); p != node->end();) {
        Node* next = p->next;
        relocate((void*&)p->next, delta, lo, hi);
        relocate((void*&)p->prev, delta, lo, hi);
        p = next;
    }
    relocate((void*&)node->first(), delta, lo, hi);
    relocate((void*&)node->last(), delta, lo, hi);
}

template<class In, class Out>
inline void visit(Node* node, const In* in, Out* out, const Unk_Vec4* context, float scale)
{
    using Test = bool (*)(Node*, const In*, Out*, const Unk_Vec4*, float);
    using Apply = void (*)(Node*, const Out*, const Unk_Vec4*, float);
    if (slot<Test>(node, 0x20)(node, in, out, context, scale))
        for (Node* p = node->first(); p != node->end(); p = p->next)
            slot<Apply>(p, 0x10)(p, out, context, scale);
}

inline Node* makeBranch(size_t size, const uintptr_t* table)
{
    Node* p = (Node*)operator new(size);
    p->table = table + 2;
    p->next = p->prev = NULL;
    p->first() = p->last() = p->end();
    return p;
}

inline Node* makeRoot(float radiusSq, float low, float high, float scale)
{
    Node* root = makeBranch(0x70, vt_14c19b0);
    at<__m128>(root, 0x30) = _mm_set1_ps(radiusSq);
    at<__m128>(root, 0x40) = _mm_set1_ps(low);
    at<__m128>(root, 0x50) = _mm_set1_ps(high);
    at<__m128>(root, 0x60) = _mm_set1_ps(scale);
    return root;
}

inline Node* makeProjection(const uintptr_t* table, float radius, float angle)
{
    Node* p = makeBranch(0x30, table);
    at<float>(p, 0x28) = radius;
    at<float>(p, 0x2c) = angle;
    return p;
}

inline Node* addMask(Node* projection, uint32_t mask)
{
    Node* p = makeBranch(0x30, vt_14c1a98);
    at<uint32_t>(p, 0x28) = mask;
    projection->insertBefore(p, projection->end());
    return p;
}

template<class Getter>
inline void addTarget(Node* parent, Getter getter, float low, float high, float scale, bool orient)
{
    Node* p = (Node*)operator new(0x38);
    void* target = getter();
    p->table = vt_14c1b08 + 2;
    p->next = p->prev = NULL;
    at<void*>(p, 0x18) = target;
    at<float>(p, 0x20) = scale * low;
    at<float>(p, 0x24) = scale * high;
    at<float>(p, 0x28) = 5.0f;
    at<float>(p, 0x2c) = scale;
    at<bool>(p, 0x30) = orient;
    parent->insertBefore(p, parent->first());
}

inline float filterScale(void* owner, Character* player, const char* name, int line)
{
    RECON_ASSERT(owner && !at<Node*>(owner, 8), "pFilter && pFilter->m_pRootNode == NULL",
                 FILTER_FILE, name, line);
    return slot<float (*)(Character*)>(player, 0x1a0)(player);
}

inline void attach(void* owner, Node* root, Node* projection)
{
    at<Node*>(owner, 8) = root;
    root->insertBefore(projection, root->end());
}
} // namespace EdgeFilter
using namespace EdgeFilter;

// @func 0x00590710
void sub_0590710(void* owner)
{
    releaseRoot(owner);
}

// @func 0x00590730
void sub_0590730(void* owner)
{
    releaseRoot(owner);
    sub_0c81050(owner);
}

namespace EdgeFilter {
struct Context {
    Unk_Vec4 origin, direction, stick, screen, right, forward, dimensions;
    bool m_70, m_71;
    Unk_Vec4 m_80;
    Unk_RenderCamera camera;
    void* m_320;
};
static_assert(offsetof(Context, camera) == 0x90 && offsetof(Context, m_320) == 0x320,
              "edge query context");

static inline void query(void* owner, Character* player, const Unk_Vec4& origin,
                         const Unk_Vec4& direction, const void* edges)
{
    Context ctx;
    ctx.origin = origin;
    ctx.direction = direction;
    ctx.camera = sub_04af780(at<int32_t>(player, 0x27d4), true);
    __m128 pad = sub_07be3d0(&at<Unk_PlayerJoypad>(player, 0x1cb0), 0).m;
    __m128 neg = _mm_setzero_ps() - pad;
    __m128 stick = _mm_setr_ps(neg[0], neg[1], 0, neg[1]);
    ctx.stick = UnkV_NormalizeOr(stick, UnkV_Dot3(stick, stick), _mm_setr_ps(0, 1, 0, 0));

    __m128 q = sub_044cfb0(player)->GetLocatorWs().m_rot.m;
    float xy = q[0] * q[1] + q[3] * q[2];
    __m128 x = _mm_setr_ps(0.0f - (q[1]*q[1] + q[2]*q[2]), xy, q[0]*q[2] - q[3]*q[1], xy);
    ctx.right = x + x + _mm_set_ss(1);
    q = sub_044cfb0(player)->GetLocatorWs().m_rot.m;
    float yz = q[1]*q[2] - q[3]*q[0];
    __m128 z = _mm_setr_ps(q[0]*q[2] + q[3]*q[1], yz, 0.0f - (q[0]*q[0] + q[1]*q[1]), yz);
    ctx.forward = z + z + _mm_setr_ps(0, 0, 1, 0);
    float width = (float)g_179f820.field_08, height = (float)g_179f820.field_0c;
    ctx.dimensions = _mm_setr_ps(width, height, 0, height);

    __m128 pos = sub_044cfb0(player)->GetLocatorWs().m_pos.m;
    const Unk_Vec4* rows = ctx.camera.m_0c0.row;
    __m128 clip = UnkV_Splat2(pos) * rows[2].m +
                  (UnkV_Splat0(pos) * rows[0].m + UnkV_Splat1(pos) * rows[1].m);
    clip += rows[3].m;
    __m128 ndc = clip * UnkV_RecipNR(UnkV_Splat3(clip));
    __m128 unit = ndc * _mm_setr_ps(1, -1, 1, 1) + _mm_setr_ps(1, 1, 1, 0);
    ctx.screen = UnkV_RecipNR(_mm_set1_ps(2)) * (_mm_setr_ps(width, height, 0, 0) * unit);

    void* p = at<void*>(player, 0x10c8);
    ctx.m_320 = slot<void* (*)(void*)>(p, 0x190)(p);
    p = at<void*>(player, 0x1190);
    ctx.m_70 = slot<bool (*)(void*)>(p, 0x38)(p);
    p = at<void*>(player, 0x1138);
    ctx.m_71 = slot<bool (*)(void*)>(p, 0x128)(p);
    if (ctx.m_71) {
        p = at<void*>(player, 0x1138);
        ctx.m_80 = slot<Unk_Vec4 (*)(void*)>(p, 0x138)(p);
    } else {
        ctx.m_80 = _mm_setzero_ps();
    }
    if (!ctx.m_70) {
        p = at<void*>(player, 0x1190);
        // [I] Only the first word of the indirect result is consumed.
        alignas(16) uint32_t stamp[8];
        slot<void (*)(uint32_t*, void*)>(p, 0x50)(stamp, p);
        if (stamp[0] && (int32_t)(at<uint32_t>(at<void*>(player, 0xb0), 0x10) - stamp[0]) <= 74)
            ctx.m_70 = true;
    }

    using Apply = void (*)(Node*, const EdgeInput*, const Unk_Vec4*, float);
    for (size_t i = 0; i < at<uint32_t>(edges, 0); ++i) {
        Node* root = at<Node*>(owner, 8);
        const EdgeInput* edge = at<EdgeInput*>(edges, 8) + i;
        Apply apply = slot<Apply>(root, 0x10);
        float scale = slot<float (*)(Character*)>(player, 0x1a0)(player);
        apply(root, edge, &ctx.origin, scale);
    }
}
} // namespace EdgeFilter

// @func 0x00590770
void sub_0590770(void* owner, Character* player, const Unk_Vec4* origin,
                 const Unk_Vec4* direction, const void* edges)
{
    query(owner, player, *origin, *direction, edges);
}

// @func 0x00590ec0
void sub_0590ec0(void* owner, Character* player, const Unk_Vec4*,
                 const Unk_Vec4* direction, const void* edges)
{
    query(owner, player, GetIdealAlignFromHeels(player), *direction, edges);
}



// @func 0x00591620
void CreateClimbJumpEdgeFilter(Character* player, const void* settings, void* owner)
{
    float s = filterScale(owner, player, __func__, 0x1bd);
    const float* f = (const float*)settings;
    float radius = s * f[0];
    Node* root = makeRoot(radius * radius, s * 0.4f, f[26], s);
    Node* projection = makeProjection(vt_14c1a20, s * 2.5f, 20.0f);
    attach(owner, root, projection);
    Node* mask = addMask(projection, 0x102);
    addTarget(mask, sub_0588ff0, f[1], f[2], s, false);
    addTarget(mask, sub_0589000, f[3], f[4], s, false);
    addTarget(mask, sub_0589010, f[5], f[6], s, true);
    addTarget(mask, sub_0589020, f[7], f[8], s, true);
}

// @func 0x00591970
void CreateFromEdgeJumpEdgeFilter(Character* player, const void* settings, void* owner)
{
    float s = filterScale(owner, player, __func__, 0x2f0);
    const float* f = (const float*)settings;
    Node* root = makeRoot(1.0f, s * 0.4f, f[26], s);
    Node* projection = makeProjection(vt_14c1b38, s * 0.5f, 60.0f);
    attach(owner, root, projection);
    Node* mask = addMask(projection, 2);
    int index = sub_049e590(player) ? 13 : 11;
    addTarget(mask, sub_05963e0, f[index], f[index + 1], s, true);
    addTarget(mask, sub_0596400, f[15], f[16], s, true);
    addTarget(mask, sub_0596410, f[17], f[18], s, true);
    if (!sub_049e590(player)) {
        addTarget(mask, sub_0596420, f[19], f[20], s, true);
        addTarget(mask, sub_0596430, f[19], f[20], s, true);
    }
}

// @func 0x00591d70
void CreateFromSwimClimbJumpEdgeFilter(Character* player, const void* settings, void* owner)
{
    float s = filterScale(owner, player, __func__, 0x348);
    float radius = s * *(const float*)settings;
    Node* root = makeRoot(radius * radius, s * -0.1f, 0.65f, s);
    Node* projection = makeProjection(vt_14c1a20, s * 2.5f, 20.0f);
    attach(owner, root, projection);
    // The wider projection has no children in this factory.
    root->insertBefore(makeProjection(vt_14c1a20, s * 2.5f, 40.0f), root->first());
    addTarget(addMask(projection, 0x102), sub_0589030, -0.1f, 0.65f, s, false);
}

// @func 0x00591fe0
void CreateFromSwimToLadderJumpEdgeFilter(Character* player, const void* settings, void* owner)
{
    float s = filterScale(owner, player, __func__, 0x35f);
    const float* f = (const float*)settings;
    Node* root = makeRoot(6.25f, s * 0.4f, 1.2f, s);
    Node* projection = makeProjection(vt_14c1b38, s * 0.5f, 20.0f);
    attach(owner, root, projection);
    addTarget(addMask(projection, 2), sub_05963f0, f[21], f[22], s, true);
}

// @func 0x005921f0
void sub_05921f0(void* owner)
{
    releaseRoot(owner);
}

// @func 0x00592210
void sub_0592210(void* owner)
{
    releaseRoot(owner);
    sub_0c81050(owner);
}

// @func 0x00592250
void sub_0592250(Node* node)
{
    releaseChildren(node, vt_14c19e8);
}

// @func 0x005922c0
void sub_05922c0(Node* node)
{
    releaseChildren(node, vt_14c19e8);
    sub_0c81050(node);
}

// @func 0x00592340
void sub_0592340(Node* node, const EdgeInput* in, const Unk_Vec4* context, float scale)
{
    EdgeInput copy = *in;
    visit(node, in, &copy, context, scale);
}

// @func 0x005923d0
void sub_05923d0(Node* node, intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    relocateChildren(node, delta, lo, hi);
}

// @func 0x005924d0
bool sub_05924d0(Node* node, const EdgeInput* in, EdgeInput*, const Unk_Vec4* context, float scale)
{
    __m128 d = in->point.m - context->m;
    __m128 y = UnkV_Splat1(d);
    __m128 inv = UnkV_RecipNR(at<__m128>(node, 0x60));
    __m128 s = _mm_set1_ps(scale);
    if (!UnkV_AllTrue(_mm_cmple_ps(s * (inv * at<__m128>(node, 0x40)), y)) ||
        !UnkV_AllTrue(_mm_cmple_ps(y, s * (inv * at<__m128>(node, 0x50)))))
        return false;
    __m128 sq = d * d;
    __m128 radiusSq = inv * (inv * at<__m128>(node, 0x30));
    return UnkV_AllTrue(_mm_cmple_ps(UnkV_Splat0(sq) + UnkV_Splat2(sq), s * (s * radiusSq)));
}

// @func 0x00592570
void sub_0592570(Node* node)
{
    releaseChildren(node, vt_14c19e8);
}

// @func 0x005925e0
void sub_05925e0(Node* node)
{
    releaseChildren(node, vt_14c19e8);
    sub_0c81050(node);
}

// @func 0x00592660
void sub_0592660(Node* node)
{
    releaseChildren(node, vt_14c1a60);
}

// @func 0x005926d0
void sub_05926d0(Node* node)
{
    releaseChildren(node, vt_14c1a60);
    sub_0c81050(node);
}

// @func 0x00592750
void sub_0592750(Node* node, const EdgeInput* in, const Unk_Vec4* context, float scale)
{
    Candidate candidate;
    candidate.source = in;
    visit(node, in, &candidate, context, scale);
}

static inline float length3(__m128 v)
{
    return _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(v, v)));
}

// Q14: `limitRadius` is a template argument so that each caller gets its own copy of the body, as the
// originals do (0x5928c0 and 0x593850 each hold the full body).
template<bool limitRadius>
static inline bool projectEdge(Node* node, const EdgeInput* in, Candidate* out,
                               const Unk_Vec4* context, float scale)
{
    const Unk_FeatureEdgeRef& edge = in->edge;
    Unk_Vec4 up(_mm_setr_ps(0, 1, 0, 0));
    out->normal = edge.GetWallNormal(up);
    using Direction = Unk_Vec4 (*)(Node*, const Unk_Vec4*);
    Unk_Vec4 dir = slot<Direction>(node, 0x28)(node, context);
    __m128 zero = _mm_setzero_ps();
    if (UnkV_AllTrue(_mm_cmplt_ps(zero, UnkV_Dot3(dir.m, out->normal.m))))
        return false;

    Unk_Vec4 origin = context[0];
    Unk_Vec4 a = edge.GetVert0();
    Unk_Vec4 b = edge.GetVert1();
    Unk_Vec4 point;
    if (!sub_059bc50(origin, dir, a, b, &point, up, at<float>(node, 0x2c)))
        return false;
    if (limitRadius) {
        __m128 diff = point.m - context->m;
        __m128 sq = diff * diff;
        float range = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Splat0(sq) + UnkV_Splat2(sq)));
        float radius = scale * at<float>(node, 0x28);
        if (range > radius && !sub_057f1f0(&edge, context, &dir, &point, radius, at<float>(node, 0x2c)))
            return false;
    }

    __m128 delta = point.m - context->m;
    if (UnkV_AllTrue(_mm_cmplt_ps(UnkV_Dot3(delta, dir.m), zero)) ||
        UnkV_AllTrue(_mm_cmplt_ps(UnkV_Dot3(delta, zero - out->normal.m), zero)))
        return false;
    __m128 flat = _mm_blend_ps(delta, zero, 2);
    __m128 unit = UnkV_NormalizeOr(flat, UnkV_Dot3(flat, flat), _mm_setr_ps(0, 0, 1, 0));
    out->alignment = _mm_cvtss_f32(UnkV_Dot3(dir.m, unit));
    out->loc.m_pos = point;
    switch (at<int>(g_15f5110, 0x110)) {
    case 1: out->loc.m_rot = edge.sub_06ebae0(); break;
    case 2: out->loc.m_rot = edge.GetGrabQuaternionSpiderMode(); break;
    default: out->loc.m_rot = edge.sub_06ec2c0(); break;
    }
    out->distance = length3(context->m - point.m);
    return true;
}

// @func 0x005927c0
void sub_05927c0(Node* node, intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    relocateChildren(node, delta, lo, hi);
}

// @func 0x005928c0
bool sub_05928c0(Node* node, const EdgeInput* in, Candidate* out, const Unk_Vec4* context, float scale)
{
    return projectEdge<true>(node, in, out, context, scale);
}

// @func 0x00592c70
Unk_Vec4 sub_0592c70(Node*, const Unk_Vec4* context)
{
    return context[1];
}

// @func 0x00592c80
void sub_0592c80(Node* node)
{
    releaseChildren(node, vt_14c1a60);
}

// @func 0x00592cf0
void sub_0592cf0(Node* node)
{
    releaseChildren(node, vt_14c1a60);
    sub_0c81050(node);
}

// @func 0x00592d70
void sub_0592d70(Node* node)
{
    releaseChildren(node, vt_14c1ad0);
}

// @func 0x00592de0
void sub_0592de0(Node* node)
{
    releaseChildren(node, vt_14c1ad0);
    sub_0c81050(node);
}

// @func 0x00592e60
void sub_0592e60(Node* node, const Candidate* in, const Unk_Vec4* context, float scale)
{
    Candidate copy = *in;
    visit(node, in, &copy, context, scale);
}

// @func 0x00592f00
void sub_0592f00(Node* node, intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    relocateChildren(node, delta, lo, hi);
}

// @func 0x00593000
bool sub_0593000(Node* node, const Candidate* in, Candidate*, const Unk_Vec4*, float)
{
    return (in->source->edge.GetFlags() & at<uint32_t>(node, 0x28)) != 0;   // mask read after the call [V 0x593012]
}

// @func 0x00593020
void sub_0593020(Node* node)
{
    releaseChildren(node, vt_14c1ad0);
}

// @func 0x00593090
void sub_0593090(Node* node)
{
    releaseChildren(node, vt_14c1ad0);
    sub_0c81050(node);
}

// @func 0x00593110
void sub_0593110(Node*) {}

// @func 0x00593120
void sub_0593120(Node* node)
{
    sub_0c81050(node);
}

void sub_0593520(Node*, const Candidate*, const Unk_Vec4*, float);

// @func 0x00593130
void sub_0593130(Node* node, const Candidate* in, const Unk_Vec4* context, float scale)
{
    if (!at<void*>(node, 0x18))
        return;
    sub_0593520(node, in, context, scale);
    in->source->edge.sub_06eb310();
    // Two more samples along the edge, clamped to its endpoints.
    for (int i = 0; i != 2; ++i) {
        Candidate sample = *in;
        const Unk_FeatureEdgeRef& edge = sample.source->edge;
        __m128 axis = edge.sub_06eb310().m;
        axis = UnkV_NormalizeOr(axis, UnkV_Dot3(axis, axis), _mm_setzero_ps());
        __m128 end = i ? edge.GetVert0().m : edge.GetVert1().m;
        __m128 diff = end - sample.loc.m_pos.m;
        __m128 distance = UnkV_SafeSqrt(UnkV_Dot3(diff, diff));
        __m128 offset = _mm_min_ps(_mm_set1_ps(0.2f), distance) * _mm_set1_ps(i ? -1.0f : 1.0f);
        sample.loc.m_pos.m += offset * axis;
        sub_0593520(node, &sample, context, scale);
    }
}

// @func 0x00593500
void sub_0593500(Node* node, intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    relocate(at<void*>(node, 0x18), delta, lo, hi);
}

// @func 0x00593520
void sub_0593520(Node* node, const Candidate* in, const Unk_Vec4* context, float scale)
{
    float y = in->loc.m_pos.m[1] - context->m[1];
    float divisor = at<float>(node, 0x2c);
    if (!(y >= (at<float>(node, 0x20) / divisor) * scale &&
          y <= (at<float>(node, 0x24) / divisor) * scale))
        return;

    Unk_JumpProbeEntry entry;
    const EdgeInput* source = in->source;
    new (&entry.m_edge) Unk_FeatureEdgeRef(source->edge.m_handle.ToBody(), source->edge.m_pSrcEdge);
    entry.m_20 = source->point;
    RigidBody* body = in->source->edge.m_handle.ToBody();
    if (body && !sub_0a6c2d0(body))
        body = NULL;
    entry.m_frame = BoundFrame(in->loc, Unk_Binding(body));
    entry.m_score = in->distance - in->alignment * at<float>(node, 0x28);
    entry.m_94 = 1;
    if (at<bool>(node, 0x30)) {
        __m128 flat = _mm_blend_ps(_mm_setzero_ps(), context[1].m, 5);
        Unk_Vec4 direction(UnkV_NormalizeOr(flat, UnkV_Dot3(flat, flat), _mm_set_ss(1.0f)));
        entry.m_frame.sub_0a7c0a0(sub_0c6e230(direction, _mm_setr_ps(0, 1, 0, 0), true));
    }
    void* target = at<void*>(node, 0x18);
    sub_058e260(slot<void* (*)(void*)>(target, 0)(target), &entry);
}

// @func 0x00593760
void sub_0593760(Node* node)
{
    releaseChildren(node, vt_14c1a60);
}

// @func 0x005937d0
void sub_05937d0(Node* node)
{
    releaseChildren(node, vt_14c1a60);
    sub_0c81050(node);
}

// @func 0x00593850
bool sub_0593850(Node* node, const EdgeInput* in, Candidate* out, const Unk_Vec4* context, float scale)
{
    return projectEdge<false>(node, in, out, context, scale);
}

// @func 0x00593b60
Unk_Vec4 sub_0593b60(Node*, const Unk_Vec4*)
{
    return _mm_setr_ps(0, 1, 0, 0);
}
