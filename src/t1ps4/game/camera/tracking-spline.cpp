// t1ps4/src/game/camera/tracking-spline.cpp (TU 344, 0x2b5a40..0x2b7261, 17 functions).
// Reconstruction by o55-gmisc-1.  Path from the assert file string of AddPoint (0x2b5b52).
//
// Two path followers used by the cameras:
//  * Unk_02b5a40 (unk/camera.h): a ring buffer of up to kMaxNumPoints (256) points; the current
//    position is moved along the recorded path by a critically damped spring (exp(-x) through the
//    rational approximation 1 / (1 + x + 0.48 x^2 + 0.235 x^3)).  Used by camera-zoom2.cpp.
//  * Unk_02b6170 (file-local): a pooled linked list of 64 nodes (position, delta to the next node,
//    length) with a cursor (node, fraction), a free list, collinear-node removal and an averaged
//    sample over the 64 points ahead of the cursor.  No function of this class has callers or
//    references in the image (UNRESOLVED: its users).
//
// Names: AddPoint and m_numPoints / kMaxNumPoints (assert text).  Everything else is sub_ / m_XX.
// Original bug kept: AddPoint compares against m_points[idx - 1] with idx == 0 mapped to index
// kMaxNumPoints (one past the array: m_pos), not to kMaxNumPoints - 1.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/simd-vec.h"
#include "unk/process.h"       // GetProcessDeltaTime
#include "unk/camera.h"        // Unk_02b5a40

#define TRACKING_SPLINE_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/camera/tracking-spline.cpp"

static const int32_t kMaxNumPoints = 0x100;

// Length of a vector, splatted (Dot3, then x * rsqrt(x) masked below FLT_MIN).
static inline __m128 Unk_Length(__m128 v)
{
    // Q14: Dot3P reproduces the original's add operand order.
    return UnkV_SafeSqrt(UnkV_Dot3P(v, v));
}

static int32_t g_158adac;   // .bss 0x158adac: next path id [V 0x2b5a53]

// @func 0x002b5a40
// Reset: the path is emptied and the current position set; takes a new id.
void Unk_02b5a40::sub_02b5a40(const Unk_Vec4& pos)
{
    m_pos = pos;
    m_numPoints = 0;
    m_start = 0;
    m_id = g_158adac++;
}

// @func 0x002b5a70
// Name: DB 'AddPoint' [string-evidence: assert function name].  Appends p unless it lies within
// 0.0005 of the previous point.
void Unk_02b5a40::AddPoint(const Unk_Vec4& p)
{
    int32_t idx = (m_start + m_numPoints) % kMaxNumPoints;
    if (m_numPoints == 0) {
        m_points[idx] = p;
        m_numPoints++;
    } else {
        // Original bug kept: idx 0 reads m_points[kMaxNumPoints] (m_pos).
        int32_t prev = (idx > 0) ? idx - 1 : kMaxNumPoints;
        __m128 dist = Unk_Length(_mm_sub_ps(m_points[prev].m, p.m));
        if (_mm_cvtss_f32(dist) > 0.0005f) {
            m_points[idx] = p;
            m_numPoints++;
        }
    }
    RECON_ASSERT(m_numPoints <= kMaxNumPoints, "m_numPoints <= kMaxNumPoints", TRACKING_SPLINE_FILE,
                 "AddPoint", 0x20);
}

// Inlined length of the remaining path: point to point, then the newest point to m_pos.
static inline __m128 Unk_PathLength(const Unk_02b5a40* self)
{
    __m128 len = _mm_setzero_ps();
    int32_t n = self->m_numPoints;
    int32_t start = self->m_start;
    for (int32_t i = 1; i < n; ++i) {
        int32_t a = (start + i) % kMaxNumPoints;
        int32_t b = (start + i - 1 + kMaxNumPoints) % kMaxNumPoints;
        len = _mm_add_ps(len, Unk_Length(_mm_sub_ps(self->m_points[a].m, self->m_points[b].m)));
    }
    if (n > 0) {
        int32_t last = (start + n - 1 + kMaxNumPoints) % kMaxNumPoints;
        len = _mm_add_ps(len, Unk_Length(_mm_sub_ps(self->m_points[last].m, self->m_pos.m)));
    }
    return len;
}

// @func 0x002b5b80
// Path length (splatted): sum of the segment lengths plus newest point to m_pos.
Unk_Vec4 Unk_02b5a40::sub_02b5b80() const
{
    Unk_Vec4 result = Unk_PathLength(this);
    return result;
}

// @func 0x002b5d40
// Moves m_pos and every slot of the ring (all 256, used or not) by offset.
void Unk_02b5a40::sub_02b5d40(const Unk_Vec4& offset)
{
    m_pos = _mm_add_ps(m_pos.m, offset.m);
    const __m128 o = offset.m;   // read once, after the m_pos store [V 0x2b5d56]
    for (int32_t i = 0; i < kMaxNumPoints; ++i)
        m_points[i] = _mm_add_ps(o, m_points[i].m);
}

// @func 0x002b5d80
// Spring step: the remaining path length is driven towards 0 by a critically damped spring
// (omega, dt; velocity in m_vel); m_pos then walks that distance along the points, consuming the
// points it passes.  Returns the new m_pos (unchanged when the path is empty).
Unk_Vec4 Unk_02b5a40::sub_02b5d80(float dt, float omega)
{
    if (m_numPoints == 0)
        return m_pos;
    __m128 total = Unk_PathLength(this);

    float x = dt * omega;
    float e = 1.0f / (1.0f + x + 0.48f * x * x + 0.235f * x * x * x);
    __m128 vOmega = _mm_set1_ps(omega);
    __m128 vDt = _mm_set1_ps(dt);
    __m128 target = _mm_setzero_ps();
    __m128 change = total;
    __m128 temp = _mm_mul_ps(vDt, _mm_add_ps(m_vel.m, _mm_mul_ps(vOmega, change)));
    __m128 vE = _mm_set1_ps(e);
    m_vel = _mm_mul_ps(vE, _mm_sub_ps(m_vel.m, _mm_mul_ps(vOmega, temp)));
    __m128 newValue = _mm_add_ps(_mm_mul_ps(vE, _mm_add_ps(change, temp)), target);
    __m128 move = _mm_sub_ps(total, newValue);

    if (0.0f >= _mm_cvtss_f32(move)) {
        m_numPoints = 0;
        return m_pos;
    }
    __m128 pos = m_pos.m;
    while (_mm_cvtss_f32(move) > 0.0f) {
        __m128 p = m_points[m_start].m;
        __m128 d = _mm_sub_ps(p, pos);
        __m128 len = Unk_Length(d);
        if (!UnkV_AllTrue(_mm_cmple_ps(len, _mm_add_ps(move, _mm_set1_ps(0.001f))))) {
            pos = _mm_add_ps(pos, _mm_mul_ps(d, _mm_mul_ps(move, UnkV_RecipNR(len))));
            m_pos = pos;
            return pos;
        }
        m_pos = p;
        m_numPoints--;
        m_start = (m_start + 1) % kMaxNumPoints;
        pos = p;
        if (m_numPoints == 0)
            break;
        move = _mm_sub_ps(move, len);
    }
    return pos;
}

// @func 0x002b6140
// x * 60 * the process delta time.  INFERRED: a per-frame rate scaled to the frame time.
float sub_02b6140(float x)
{
    float scaled = x * 60.0f;
    return GetProcessDeltaTime() * scaled;
}

// ---------------------------------------------------------------------------
// Node-list path (file-local: no other TU touches it).  Offsets [V 0x2b6170], roles [I].
// ---------------------------------------------------------------------------
static const int32_t kNullNode = (int32_t)0xf7ff8001;   // [V] end of list / no node

struct Unk_SplineNode                 // 0x30 bytes
{
    Unk_Vec4 m_pos;                   // +0x00
    Unk_Vec4 m_delta;                 // +0x10 next node's m_pos - m_pos
    float    m_len;                   // +0x20 length of m_delta
    int32_t  m_next;                  // +0x24 index or kNullNode
    int32_t  m_gen;                   // +0x28 incremented when the node is freed
    uint32_t pad_2c;
};

struct Unk_SplineCursor               // 8 bytes, copied as one qword
{
    int32_t m_node;                   // +0x0
    float   m_t;                      // +0x4 fraction of the node's segment
};

struct Unk_02b6170
{
    Unk_SplineNode   m_nodes[0x40];   // +0x000
    float            m_total;         // +0xc00 length from the cursor's node to the tail
    int32_t          m_free;          // +0xc04 free list head
    Unk_SplineCursor m_cursor;        // +0xc08
    int32_t          m_tail;          // +0xc10 newest node
    int32_t          m_prevTail;      // +0xc14 node before the tail
    float            m_speed;         // +0xc18
    float            m_lag;           // +0xc1c distance kept behind (0..4)
    int32_t          m_count;         // +0xc20 nodes in use - 1
    uint8_t          pad_c24[0xc];
    Unk_Vec4         m_start;         // +0xc30 position given to the constructor
    uint8_t          pad_c40[0x20];
    int32_t          m_sampleNode;    // +0xc60 node reached by the averaged sample (0x2b70cb)

    void              sub_02b6170(const Unk_Vec4& pos);
    Unk_Vec4*         sub_02b6210(Unk_Vec4* pPos, Unk_Vec4* pDir, Unk_SplineCursor* pCursor, float dist);
    Unk_Vec4*         sub_02b6340(Unk_Vec4* pPos, Unk_Vec4* pDir, Unk_SplineCursor* pCursor, float dist);
    void              sub_02b64b0(int32_t node);
    void              sub_02b65c0();
    void              sub_02b6850(float threshold);
    void              sub_02b6ab0(const Unk_Vec4& p, float minLen, float threshold, bool simplify);
    void              sub_02b6c10(const Unk_SplineCursor* pCursor);
    void              sub_02b6d10(Unk_Vec4* pOut);
    void              sub_02b70e0(float length);

    // Inlined walk: moves *pCursor dist along the list.  Returns true when it stops inside a
    // segment (*pOut = interpolated point), false at the tail (*pOut = the tail's position, t 0).
    // Both results carry w = 1.  The advance subtracts (1 - t) * len in double precision.
    bool Walk(Unk_SplineCursor* pCursor, float dist, __m128* pOut)
    {
        for (;;) {
            const Unk_SplineNode& n = m_nodes[pCursor->m_node];
            float inv = 1e10f;
            if (n.m_len != 0.0f)
                inv = 1.0f / n.m_len;
            if (pCursor->m_node == m_tail) {
                pCursor->m_t = 0.0f;
                *pOut = _mm_blend_ps(n.m_pos.m, _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), 8);
                return false;
            }
            float t = dist * inv + pCursor->m_t;
            if (t < 1.0f) {
                pCursor->m_t = t;
                __m128 a = n.m_pos.m;
                __m128 b = m_nodes[n.m_next].m_pos.m;
                __m128 p = _mm_add_ps(a, _mm_mul_ps(_mm_set1_ps(t), _mm_sub_ps(b, a)));
                *pOut = _mm_blend_ps(p, _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), 8);
                return true;
            }
            dist -= (float)((1.0 - pCursor->m_t) * n.m_len);
            pCursor->m_t = 0.0f;
            pCursor->m_node = n.m_next;
        }
    }
};

// x, y, z cleared, w kept.
static inline __m128 Unk_ClearXyz(__m128 v)
{
    return _mm_blend_ps(_mm_setzero_ps(), v, 8);
}

// @func 0x002b6170
// Constructor: node 0 at pos is the whole list; nodes 1..63 form the free list.
void Unk_02b6170::sub_02b6170(const Unk_Vec4& pos)
{
    m_nodes[0].m_pos = pos;
    m_nodes[0].m_next = kNullNode;
    m_total = 0.0f;
    m_free = 1;
    m_cursor.m_node = 0;
    m_cursor.m_t = 0.0f;
    m_tail = 0;
    m_prevTail = kNullNode;
    m_speed = 0.0f;
    m_lag = 0.0f;
    m_count = 0;
    m_start = pos;
    for (int32_t i = 1; i < 0x3f; ++i)
        m_nodes[i].m_next = i + 1;
    m_nodes[0x3f].m_next = kNullNode;
}

// @func 0x002b6210
// Adds the point dist ahead of the cursor (default: a copy of m_cursor) to *pPos and, inside a
// segment, the segment's delta to *pDir.  Returns pPos.
Unk_Vec4* Unk_02b6170::sub_02b6210(Unk_Vec4* pPos, Unk_Vec4* pDir, Unk_SplineCursor* pCursor, float dist)
{
    Unk_SplineCursor tmp;
    if (!pCursor) {
        tmp = m_cursor;
        pCursor = &tmp;
    }
    __m128 p;
    if (Walk(pCursor, dist, &p)) {
        int32_t node = pCursor->m_node;
        *pPos = _mm_add_ps(p, pPos->m);
        *pDir = _mm_add_ps(pDir->m, m_nodes[node].m_delta.m);
    } else {
        *pPos = _mm_add_ps(p, pPos->m);
    }
    return pPos;
}

// @func 0x002b6340
// As 0x2b6210 after clearing x, y, z of *pPos and *pDir.
Unk_Vec4* Unk_02b6170::sub_02b6340(Unk_Vec4* pPos, Unk_Vec4* pDir, Unk_SplineCursor* pCursor, float dist)
{
    *pPos = Unk_ClearXyz(pPos->m);
    *pDir = Unk_ClearXyz(pDir->m);
    Unk_SplineCursor tmp;
    if (!pCursor) {
        tmp = m_cursor;
        pCursor = &tmp;
    }
    __m128 p;
    if (Walk(pCursor, dist, &p)) {
        int32_t node = pCursor->m_node;
        *pPos = _mm_add_ps(p, pPos->m);
        *pDir = _mm_add_ps(pDir->m, m_nodes[node].m_delta.m);
    } else {
        *pPos = _mm_add_ps(p, pPos->m);
    }
    return pPos;
}

// @func 0x002b64b0
// Unlinks the node after `node` (when it and its successor exist) into the free list and
// recomputes node's delta and length.
void Unk_02b6170::sub_02b64b0(int32_t node)
{
    Unk_SplineNode& a = m_nodes[node];
    int32_t b = a.m_next;
    if (b == kNullNode)
        return;
    int32_t c = m_nodes[b].m_next;
    if (c == kNullNode)
        return;
    a.m_next = c;
    m_total -= m_nodes[b].m_len;
    m_nodes[b].m_next = m_free;
    m_free = b;
    m_nodes[b].m_gen++;
    m_total -= a.m_len;
    a.m_delta = _mm_sub_ps(m_nodes[a.m_next].m_pos.m, a.m_pos.m);
    a.m_len = _mm_cvtss_f32(Unk_Length(a.m_delta.m));
    m_total += a.m_len;
    m_count--;
}

// @func 0x002b65c0
// Frees one node: from the node m_lag ahead of the cursor (or the cursor's node near the tail),
// the node whose delta has the largest dot product with the next delta, when that exceeds -2.
void Unk_02b6170::sub_02b65c0()
{
    Unk_SplineCursor c = m_cursor;
    __m128 unused;
    Walk(&c, m_lag, &unused);
    int32_t node = c.m_node;
    if (node == m_tail || node == m_prevTail || m_nodes[node].m_next == m_prevTail)
        node = m_cursor.m_node;
    int32_t prev = m_nodes[node].m_next;
    if (prev == kNullNode)
        return;
    int32_t cur = m_nodes[prev].m_next;
    if (cur == kNullNode)
        return;
    float best = -2.0f;
    int32_t cand = prev;
    while (cur != m_tail) {
        float dot = _mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(m_nodes[prev].m_delta.m, m_nodes[cur].m_delta.m)));
        int32_t next = m_nodes[cur].m_next;
        if (dot >= best) {
            best = dot;
            cand = prev;
        }
        prev = cur;
        cur = next;
        if (cur == kNullNode)
            break;
    }
    if (best > -2.0f)
        sub_02b64b0(cand);
}

// @func 0x002b6850
// From the node m_lag ahead of the cursor, frees every following node b whose segment continues
// its predecessor a closely: (dot(a.delta, b.delta) + 1) * a.len < threshold.  Stops before the
// last two nodes.
void Unk_02b6170::sub_02b6850(float threshold)
{
    Unk_SplineCursor c = m_cursor;
    __m128 unused;
    Walk(&c, m_lag, &unused);
    int32_t a = m_nodes[c.m_node].m_next;
    if (a == kNullNode)
        return;
    int32_t b = m_nodes[a].m_next;
    if (b == kNullNode)
        return;
    for (;;) {
        int32_t next = m_nodes[b].m_next;
        if (next == kNullNode || next == m_tail || next == m_prevTail)
            return;
        float dot = _mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(m_nodes[a].m_delta.m, m_nodes[b].m_delta.m)));
        if (threshold > (dot + 1.0f) * m_nodes[a].m_len) {
            sub_02b64b0(a);
            b = m_nodes[a].m_next;
            if (b == kNullNode)
                return;
        } else {
            a = b;
            b = next;
        }
    }
}

// @func 0x002b6ab0
// Appends p when it is at least minLen from the tail (freeing a node through 0x2b65c0 first when
// the pool is empty and `simplify`), then thins the list (0x2b6850) when threshold > 0.  The
// tail's delta and length are updated even when p is rejected.
void Unk_02b6170::sub_02b6ab0(const Unk_Vec4& p, float minLen, float threshold, bool simplify)
{
    int32_t tail = m_tail;
    Unk_SplineNode& t = m_nodes[tail];
    t.m_delta = _mm_sub_ps(p.m, t.m_pos.m);
    t.m_len = _mm_cvtss_f32(Unk_Length(t.m_delta.m));
    if (minLen > t.m_len)
        return;
    if (m_free == kNullNode && simplify)
        sub_02b65c0();
    int32_t node = m_free;
    if (node == kNullNode)
        return;
    m_total = t.m_len + m_total;
    m_free = m_nodes[node].m_next;
    t.m_next = node;
    m_tail = node;
    m_prevTail = tail;
    m_nodes[node].m_next = kNullNode;
    m_nodes[node].m_pos = p;
    m_count++;
    if (threshold > 0.0f)
        sub_02b6850(threshold);
}

// @func 0x002b6c10
// Moves m_cursor to *pCursor, freeing the nodes passed (from the old cursor node up to the new
// one or the node before the tail) and keeping m_total.
void Unk_02b6170::sub_02b6c10(const Unk_SplineCursor* pCursor)
{
    m_cursor.m_t = pCursor->m_t;
    int32_t old = m_cursor.m_node;
    if (m_prevTail == old) {
        m_total = m_nodes[old].m_len;
        if (pCursor->m_node == m_tail)
            m_cursor.m_t = 0.99999899f;   // 0x3f7fffef [V]
    }
    if (pCursor->m_node == old)
        return;
    int32_t n = old;
    int32_t last;
    do {
        last = n;
        m_total -= m_nodes[n].m_len;
        n = m_nodes[n].m_next;
        m_nodes[last].m_gen++;
        m_count--;
    } while (n != m_prevTail && n != pCursor->m_node);
    m_nodes[last].m_next = m_free;
    m_free = m_cursor.m_node;
    m_cursor.m_node = pCursor->m_node;
    if (m_cursor.m_node == m_tail) {
        m_cursor.m_t = 0.0f;
        m_total = 0.0f;
    } else if (m_cursor.m_node == m_prevTail) {
        m_total = m_nodes[m_cursor.m_node].m_len;
    }
}

// @func 0x002b6d10
// Per-frame update: the speed approaches 0.1 x the remaining length (change per frame at most
// 0.04 * dt, speed at most 2 * dt, not negative), the lag approaches the remaining length
// (step 0.05, at most 4); the cursor advances by the speed (0x2b6c10 inlined).  *pOut (x, y, z
// cleared first) receives the average of 64 points: the cursor and 63 steps of m_lag / 64 ahead.
void Unk_02b6170::sub_02b6d10(Unk_Vec4* pOut)
{
    float maxStep = GetProcessDeltaTime() * 0.04f;
    float dt = GetProcessDeltaTime();
    Unk_SplineCursor c = m_cursor;
    float remaining = m_total - c.m_t * m_nodes[c.m_node].m_len;
    float speed = m_speed;
    float d = remaining * 0.1f - speed;
    speed = speed + (maxStep < d ? maxStep : d);
    float maxSpeed = dt + dt;
    speed = maxSpeed < speed ? maxSpeed : speed;
    m_speed = speed > 0.0f ? speed : 0.0f;
    float lag = m_lag;
    float dl = remaining - lag;
    lag = lag + (0.05f < dl ? 0.05f : dl);
    m_lag = 4.0f < lag ? 4.0f : lag;

    __m128 acc = Unk_ClearXyz(pOut->m);
    *pOut = acc;
    __m128 p;
    Walk(&c, m_speed, &p);
    *pOut = _mm_add_ps(acc, p);
    sub_02b6c10(&c);

    float step = m_lag * 0.015625f;
    for (int32_t i = 0; i < 0x3f; ++i) {
        Walk(&c, step, &p);
        *pOut = _mm_add_ps(p, pOut->m);
    }
    *pOut = _mm_mul_ps(pOut->m, _mm_set1_ps(0.015625f));
    m_sampleNode = c.m_node;
}

// @func 0x002b70e0
// Shortens the list to `length` behind the tail: moves the cursor (0x2b6c10 inlined) to the
// point m_total - length ahead of the cursor's node start.
void Unk_02b6170::sub_02b70e0(float length)
{
    if (!(m_total > length))
        return;
    Unk_SplineCursor c;
    c.m_node = m_cursor.m_node;
    c.m_t = 0.0f;
    __m128 unused;
    Walk(&c, m_total - length, &unused);
    sub_02b6c10(&c);
}

// @func 0x002b7260
// Empty.  UNRESOLVED: role (no callers, no references).
void sub_02b7260()
{
}
