// Provisional declarations for bound-frame.cpp (ndlib/process, TU 1219).
// NOT an original header.  Owner: recon-proc.  Other agents may append; keep
// edits small.
//
// A BoundFrame is a locator (position + rotation quaternion) expressed in the
// space of a parent rigid body.  The binding part (0x40 bytes) holds a
// RigidBodyHandle and a cached copy of the parent's world locator, refreshed from
// the body (body+0x00..+0x1f) whenever the frame is read or written; the frame
// adds the local locator at +0x40 (0x60 bytes in all).  Without a body the cached
// parent space is used as is (identity by default).
//
// Names: BoundFrame / Locator have string evidence elsewhere (string 'BoundFrame'
// next to the bound-frame.cpp assert strings; 'Locator' is a boxed-value type
// name); 'IsValid' and 'SetParentSpace' come from the assert in 0xa7b830.  The
// binding class name is UNRESOLVED (Unk_Binding); RigidBodyHandle::ToBody is a
// curated name (gamephys.cpp, TU 1200).
#ifndef UNK_BOUND_FRAME_H
#define UNK_BOUND_FRAME_H

#include <stddef.h>
#include <stdint.h>

#include "unk/simd-vec.h"

// Rigid body (gamephys.cpp).  Only the two locators read here.  [V] offsets.
struct Locator;
struct RigidBody;

// RigidBodyHandle (gamephys.cpp, TU 1200): {body, id}, passed by value in
// (rsi, edx) by 0xa7b680.
struct RigidBodyHandle
{
    RigidBody* m_pBody;   // +0x00 [V] in fact the address of the body's slot in the handle table
                          //       g_1759500 (gamephys.cpp: ToBody dereferences it); name kept
    uint32_t   m_id;      // +0x08
    uint32_t   pad_0c;

    RigidBodyHandle() : m_pBody(NULL), m_id(0) {}
    RigidBody* ToBody() const;   // 0xa6dfb0 [curated] NULL when the body is gone
};
void sub_0a6dec0(RigidBodyHandle* pHandle, const RigidBody* pBody);   // 0xa6dec0 handle of a body [I]

// Position + rotation quaternion (x, y, z, w).  0x20 bytes.  The default
// constructor leaves both uninitialised (BoundFrame(const Locator&, ...) never
// writes +0x40 before computing it).
struct Locator
{
    Unk_Vec4 m_pos;   // +0x00
    Unk_Vec4 m_rot;   // +0x10

    Locator() {}
    Locator(__m128 pos, __m128 rot) : m_pos(pos), m_rot(rot) {}
};

struct RigidBody
{
    Locator  m_loc;           // +0x00 current world locator (copied into the binding's parent space) [V]
    Locator  m_locPrev;       // +0x20 [I] previous-frame locator (0xa7c430 / 0xa7c690 diff the two)
    uint8_t  pad_40[0x10];
    uint32_t m_handleId;      // +0x50 [V][N 'pBody->m_handleId != kInvalidId'] (gamephys.cpp)
    uint16_t m_handleIndex;   // +0x54 [V][N 'pBody->m_handleIndex < kMaxRigidBodyHandles'] slot in g_1759500
};

// ---------------------------------------------------------------------------
// Quaternion helpers, operation for operation as inlined in bound-frame.cpp.
// Lane shuffle 9 = (y, z, x, x).
// ---------------------------------------------------------------------------
static inline __m128 UnkQ_Conj(__m128 q)        // (-x, -y, -z, w): xor with (-0,-0,-0,0)
{
    return _mm_xor_ps(q, _mm_castsi128_ps(_mm_set_epi32(0, (int)0x80000000, (int)0x80000000, (int)0x80000000)));
}

// v rotated by q: v + 2 (w u + q x u) with u = q x v (computed through yzx shuffles).
static inline __m128 UnkQ_Rotate(__m128 q, __m128 v)
{
    __m128 t = _mm_sub_ps(_mm_mul_ps(q, _mm_permute_ps(v, 9)), _mm_mul_ps(v, _mm_permute_ps(q, 9)));
    __m128 u = _mm_permute_ps(t, 9);
    __m128 c = _mm_mul_ps(q, t);
    __m128 wu = _mm_mul_ps(UnkV_Splat3(q), u);
    __m128 f = _mm_sub_ps(_mm_mul_ps(q, _mm_permute_ps(u, 9)), _mm_permute_ps(c, 9));
    __m128 g = _mm_add_ps(wu, _mm_permute_ps(f, 9));
    return _mm_add_ps(v, _mm_add_ps(g, g));
}

// v rotated by conj(q) (same sequence with the cross products reversed).
static inline __m128 UnkQ_InvRotate(__m128 q, __m128 v)
{
    __m128 t = _mm_sub_ps(_mm_mul_ps(_mm_permute_ps(q, 9), v), _mm_mul_ps(q, _mm_permute_ps(v, 9)));
    __m128 u = _mm_permute_ps(t, 9);
    __m128 c = _mm_mul_ps(q, t);
    __m128 wu = _mm_mul_ps(UnkV_Splat3(q), u);
    __m128 f = _mm_sub_ps(_mm_permute_ps(c, 9), _mm_mul_ps(q, _mm_permute_ps(u, 9)));
    __m128 g = _mm_add_ps(wu, _mm_permute_ps(f, 9));
    return _mm_add_ps(v, _mm_add_ps(g, g));
}

// Hamilton product q * r: q*rw + 0, + A(q)*rx, + B(q)*ry, + C(q)*rz.
static inline __m128 UnkQ_Mul(__m128 q, __m128 r)
{
    __m128 zero = _mm_setzero_ps();
    __m128 nq = _mm_sub_ps(zero, q);
    __m128 a = _mm_shuffle_ps(q, nq, 0x1b);
    __m128 b = _mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(_mm_blend_ps(nq, q, 9)), 1));
    __m128 c = _mm_permute_ps(_mm_blend_ps(nq, q, 0xa), 0xb1);
    __m128 res = _mm_add_ps(_mm_mul_ps(q, UnkV_Splat3(r)), zero);
    res = _mm_add_ps(res, _mm_mul_ps(a, UnkV_Splat0(r)));
    res = _mm_add_ps(_mm_mul_ps(b, UnkV_Splat1(r)), res);
    res = _mm_add_ps(_mm_mul_ps(c, UnkV_Splat2(r)), res);
    return res;
}

// ---------------------------------------------------------------------------
// Binding (0x40 bytes).
// ---------------------------------------------------------------------------
struct Unk_Binding
{
    uint32_t        field_00;        // +0x00 [V] 0x7fcccccc (NaN pattern) set by every constructor
    uint32_t        field_04;        // +0x04 [V] 0x7fcccccc
    RigidBodyHandle m_handle;        // +0x08 [V]
    alignas(16) Locator m_parentSpace;   // +0x20 [V] cached parent locator; [N 'SetParentSpace']

    Unk_Binding();                               // 0xa7b640 identity
    Unk_Binding(RigidBodyHandle handle);         // 0xa7b680
    Unk_Binding(const RigidBody* pBody);         // 0xa7b6b0

    bool operator==(const Unk_Binding& o) const; // 0xa7b6f0
    bool sub_0a7b770() const;                    // 0xa7b770 both +0 words still 0x7fcccccc
    bool IsValid() const;                        // 0xa7b790 [N '!IsValid()'] the body exists
    void sub_0a7b7f0();                          // 0xa7b7f0 refresh the cached parent space
    void SetParentSpace(const Locator& l);       // 0xa7b830 [N] only without a body

    // Inlined everywhere: refresh from the body, return the parent space.
    const Locator& RefreshParentSpace()
    {
        if (const RigidBody* pBody = m_handle.ToBody())
            m_parentSpace = Locator(pBody->m_loc.m_pos.m, pBody->m_loc.m_rot.m);   // both halves loaded first [V 0xa7b7b0]
        return m_parentSpace;
    }
};

// ---------------------------------------------------------------------------
// BoundFrame (0x60 bytes).
// ---------------------------------------------------------------------------
class BoundFrame : public Unk_Binding
{
public:
    Locator m_loc;                    // +0x40 [V] locator in parent space

    BoundFrame();                                                          // 0xa7b8a0
    // Second constructor 0xa7b8e0: the argument is never read and every caller passes 0.  The asm
    // label binds it to sub_0a7b8e0 below, which defines it.
    explicit BoundFrame(int unused) asm("_Z11sub_0a7b8e0P10BoundFramei");
    BoundFrame(const Locator& locWs, const Unk_Binding& binding);          // 0xa7b920
    BoundFrame(const Unk_Vec4& posWs, const Unk_Binding& binding);         // 0xa7ba90 identity rotation
    BoundFrame(const Unk_Vec4& posWs, const Unk_Vec4& rotWs, const Unk_Binding& binding); // 0xa7bbe0
    BoundFrame(const BoundFrame& o);                                       // 0xa7be80
    BoundFrame& operator=(const BoundFrame& o);                            // 0xa7bed0

    const Locator* GetParentSpace();                  // 0xa7b7b0 [curated] refresh, return &m_parentSpace
    void    SetLocatorWs(const Locator& locWs);       // 0xa7bd60 [I]
    Locator GetLocatorWs();                           // 0xa7bef0 [curated]
    void    sub_0a7c000(const Unk_Vec4& posWs);       // set world position
    void    sub_0a7c0a0(const Unk_Vec4& rotWs);       // set world rotation
    void    sub_0a7c150(const Unk_Binding& binding);  // rebind, keeping the world locator
    Locator sub_0a7c430();                            // world-space motion of the frame over the body's last step
    Locator sub_0a7c690();                            // same motion expressed in the previous frame's space
};

void sub_0a7b8e0(BoundFrame* pFrame, int unused = 0);   // 0xa7b8e0 same body as BoundFrame() (second constructor, UNRESOLVED); every caller passes 0 in esi, never read [V 0x85ffe0, 0x16c170, 0x7ce010]

#endif // UNK_BOUND_FRAME_H
