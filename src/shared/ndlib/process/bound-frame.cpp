// bound-frame.cpp
//
// TU 1219, 25 functions, 0x00a7b460 .. 0x00a7c8eb.
// File-name evidence: the __FILE__ string
//   'c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/process/bound-frame.cpp'
//
// Locators bound to a rigid body (layout and quaternion helpers: unk/bound-frame.h).
// World = parent * local:  posWs = P + rotate(Q, pos), rotWs = Q * rot;
// local = inverse(parent) * world:  pos = rotate(conj Q, posWs - P), rot = conj(Q) * rotWs.
// Every accessor first refreshes the cached parent space from the body.
//
// Reconstructed by recon-proc from the disassembly.
#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/bound-frame.h"

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/process/bound-frame.cpp";

// @func 0x00a7b460 sym=_ZL11sub_0a7b460PcmPKcz
// @func 0x00a7b520 sym=_ZL11sub_0a7b520PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a7b460, sub_0a7b520)

static inline __m128 UnkQ_Identity() { return _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f); }

// @func 0x00a7b640 sym=_ZN11Unk_BindingC2Ev
Unk_Binding::Unk_Binding()
    : field_00(0x7fcccccc), field_04(0x7fcccccc),
      m_parentSpace(_mm_setzero_ps(), UnkQ_Identity())
{
}

// @func 0x00a7b680 sym=_ZN11Unk_BindingC2E15RigidBodyHandle
Unk_Binding::Unk_Binding(RigidBodyHandle handle)
    : field_00(0x7fcccccc), field_04(0x7fcccccc)
{
    m_handle.m_pBody = handle.m_pBody;
    m_handle.m_id = handle.m_id;
    m_parentSpace = Locator(_mm_setzero_ps(), UnkQ_Identity());
}

// @func 0x00a7b6b0 sym=_ZN11Unk_BindingC2EPK9RigidBody
Unk_Binding::Unk_Binding(const RigidBody* pBody)
{
    field_00 = 0x7fcccccc;
    field_04 = 0x7fcccccc;
    sub_0a6dec0(&m_handle, pBody);
    m_parentSpace = Locator(_mm_setzero_ps(), UnkQ_Identity());
}

// @func 0x00a7b6f0 sym=_ZNK11Unk_BindingeqERKS_
// Same body, or (both without a body) this binding's parent space is the
// identity (position xyz == 0, rotation == (0,0,0,1)).  The other binding's
// parent space is not compared (faithful).
bool Unk_Binding::operator==(const Unk_Binding& o) const
{
    RigidBody* a = m_handle.ToBody();
    RigidBody* b = o.m_handle.ToBody();
    if (a != NULL || a != b)
        return a == b;
    if ((_mm_movemask_ps(_mm_cmpeq_ps(_mm_setzero_ps(), m_parentSpace.m_pos.m)) & 7) != 7)
        return false;
    return _mm_movemask_ps(_mm_cmpeq_ps(m_parentSpace.m_rot.m, UnkQ_Identity())) == 0xf;
}

// @func 0x00a7b770 sym=_ZNK11Unk_Binding11sub_0a7b770Ev
// UNRESOLVED meaning: the two marker words are still the constructor value.
bool Unk_Binding::sub_0a7b770() const
{
    return *(const uint64_t*)&field_00 == 0x7fcccccc7fccccccull;
}

// @func 0x00a7b790 sym=_ZNK11Unk_Binding7IsValidEv
bool Unk_Binding::IsValid() const
{
    return m_handle.ToBody() != NULL;
}

// @func 0x00a7b7b0 sym=_ZN10BoundFrame14GetParentSpaceEv
const Locator* BoundFrame::GetParentSpace()
{
    RefreshParentSpace();
    return &m_parentSpace;
}

// @func 0x00a7b7f0 sym=_ZN11Unk_Binding11sub_0a7b7f0Ev
void Unk_Binding::sub_0a7b7f0()
{
    RefreshParentSpace();
}

// @func 0x00a7b830 sym=_ZN11Unk_Binding14SetParentSpaceERK7Locator
void Unk_Binding::SetParentSpace(const Locator& l)
{
    RECON_ASSERT(!IsValid(), "!IsValid()", s_file, "SetParentSpace", 0x5c);
    m_parentSpace.m_pos = l.m_pos;
    m_parentSpace.m_rot = l.m_rot;
}

// @func 0x00a7b8a0 sym=_ZN10BoundFrameC2Ev
BoundFrame::BoundFrame()
    : m_loc(_mm_setzero_ps(), UnkQ_Identity())
{
}

// @func 0x00a7b8e0
// Byte-identical to BoundFrame() (a second constructor whose arguments are
// unused; which one is UNRESOLVED).
void sub_0a7b8e0(BoundFrame* pFrame, int /*unused*/)
{
    pFrame->field_00 = 0x7fcccccc;
    pFrame->field_04 = 0x7fcccccc;
    pFrame->m_handle.m_pBody = NULL;
    pFrame->m_handle.m_id = 0;
    pFrame->m_parentSpace = Locator(_mm_setzero_ps(), UnkQ_Identity());
    pFrame->m_loc = Locator(_mm_setzero_ps(), UnkQ_Identity());
}

// Local locator from a world locator (inlined SetLocatorWs).
static inline void Unk_SetLocalFromWs(BoundFrame* f, __m128 posWs, __m128 rotWs)
{
    const Locator& parent = f->RefreshParentSpace();
    __m128 p = parent.m_pos.m;
    __m128 q = parent.m_rot.m;
    f->m_loc.m_pos = UnkQ_InvRotate(q, _mm_sub_ps(posWs, p));
    f->m_loc.m_rot = UnkQ_Mul(UnkQ_Conj(q), rotWs);
}

// @func 0x00a7b920 sym=_ZN10BoundFrameC2ERK7LocatorRK11Unk_Binding
BoundFrame::BoundFrame(const Locator& locWs, const Unk_Binding& binding)
{
    Unk_Binding::operator=(binding);
    Unk_SetLocalFromWs(this, locWs.m_pos.m, locWs.m_rot.m);
}

// @func 0x00a7ba90 sym=_ZN10BoundFrameC2ERK8Unk_Vec4RK11Unk_Binding
BoundFrame::BoundFrame(const Unk_Vec4& posWs, const Unk_Binding& binding)
{
    __m128 pos = posWs.m;
    Unk_Binding::operator=(binding);
    Unk_SetLocalFromWs(this, pos, UnkQ_Identity());
}

// @func 0x00a7bbe0 sym=_ZN10BoundFrameC2ERK8Unk_Vec4S2_RK11Unk_Binding
BoundFrame::BoundFrame(const Unk_Vec4& posWs, const Unk_Vec4& rotWs, const Unk_Binding& binding)
{
    __m128 pos = posWs.m;
    __m128 rot = rotWs.m;
    Unk_Binding::operator=(binding);
    Unk_SetLocalFromWs(this, pos, rot);
}

// @func 0x00a7bd60 sym=_ZN10BoundFrame12SetLocatorWsERK7Locator
void BoundFrame::SetLocatorWs(const Locator& locWs)
{
    Unk_SetLocalFromWs(this, locWs.m_pos.m, locWs.m_rot.m);
}

// @func 0x00a7be80 sym=_ZN10BoundFrameC2ERKS_
BoundFrame::BoundFrame(const BoundFrame& o)
{
    *this = o;
}

// @func 0x00a7bed0 sym=_ZN10BoundFrameaSERKS_
BoundFrame& BoundFrame::operator=(const BoundFrame& o)
{
    __builtin_memcpy(this, &o, sizeof(BoundFrame));
    return *this;
}

// @func 0x00a7bef0 sym=_ZN10BoundFrame12GetLocatorWsEv
Locator BoundFrame::GetLocatorWs()
{
    const Locator& parent = RefreshParentSpace();
    __m128 p = parent.m_pos.m;
    __m128 q = parent.m_rot.m;
    __m128 pos = _mm_add_ps(p, UnkQ_Rotate(q, m_loc.m_pos.m));
    return Locator(pos, UnkQ_Mul(q, m_loc.m_rot.m));
}

// @func 0x00a7c000 sym=_ZN10BoundFrame11sub_0a7c000ERK8Unk_Vec4
// Set the world position (rotation unchanged).
void BoundFrame::sub_0a7c000(const Unk_Vec4& posWs)
{
    const Locator& parent = RefreshParentSpace();
    __m128 p = parent.m_pos.m;
    __m128 q = parent.m_rot.m;
    m_loc.m_pos = UnkQ_InvRotate(q, _mm_sub_ps(posWs.m, p));
}

// @func 0x00a7c0a0 sym=_ZN10BoundFrame11sub_0a7c0a0ERK8Unk_Vec4
// Set the world rotation (position unchanged).
void BoundFrame::sub_0a7c0a0(const Unk_Vec4& rotWs)
{
    __m128 q = RefreshParentSpace().m_rot.m;
    m_loc.m_rot = UnkQ_Mul(UnkQ_Conj(q), rotWs.m);
}

// @func 0x00a7c150 sym=_ZN10BoundFrame11sub_0a7c150ERK11Unk_Binding
// Rebind to another binding while keeping the world locator; no-op when the
// bindings compare equal.
void BoundFrame::sub_0a7c150(const Unk_Binding& binding)
{
    if (Unk_Binding::operator==(binding))
        return;
    Locator ws = GetLocatorWs();
    Unk_Binding::operator=(binding);
    Unk_SetLocalFromWs(this, ws.m_pos.m, ws.m_rot.m);
}

// @func 0x00a7c430 sym=_ZN10BoundFrame11sub_0a7c430Ev
// World-space motion of the frame between the body's previous (+0x20) and
// current (+0x00) locators: position delta (w cleared) and the normalised
// rotation current * conj(previous).  Identity without a body.  INFERRED role.
Locator BoundFrame::sub_0a7c430()
{
    const RigidBody* pBody = m_handle.ToBody();
    if (!pBody)
        return Locator(_mm_setzero_ps(), UnkQ_Identity());
    __m128 lp = m_loc.m_pos.m;
    __m128 lr = m_loc.m_rot.m;
    __m128 q1 = pBody->m_locPrev.m_rot.m;
    __m128 q0 = pBody->m_loc.m_rot.m;
    __m128 posPrev = _mm_add_ps(UnkQ_Rotate(q1, lp), pBody->m_locPrev.m_pos.m);
    __m128 rotPrev = UnkQ_Mul(q1, lr);
    __m128 posCur = _mm_add_ps(UnkQ_Rotate(q0, lp), pBody->m_loc.m_pos.m);
    __m128 rotCur = UnkQ_Mul(q0, lr);
    __m128 d = _mm_blend_ps(_mm_sub_ps(posCur, posPrev), _mm_setzero_ps(), 8);
    __m128 r = UnkQ_Mul(rotCur, UnkQ_Conj(rotPrev));
    r = _mm_mul_ps(r, UnkV_RsqrtNR(UnkV_Dot4(r, r)));
    return Locator(d, r);
}

// @func 0x00a7c690 sym=_ZN10BoundFrame11sub_0a7c690Ev
// The same motion expressed in the frame's previous world locator:
// pos = rotate(conj rotPrev, posCur - posPrev), rot = conj(rotPrev) * rotCur.
Locator BoundFrame::sub_0a7c690()
{
    const RigidBody* pBody = m_handle.ToBody();
    if (!pBody)
        return Locator(_mm_setzero_ps(), UnkQ_Identity());
    __m128 lp = m_loc.m_pos.m;
    __m128 lr = m_loc.m_rot.m;
    __m128 q1 = pBody->m_locPrev.m_rot.m;
    __m128 q0 = pBody->m_loc.m_rot.m;
    __m128 posPrev = _mm_add_ps(UnkQ_Rotate(q1, lp), pBody->m_locPrev.m_pos.m);
    __m128 rotPrev = UnkQ_Mul(q1, lr);
    __m128 posCur = _mm_add_ps(UnkQ_Rotate(q0, lp), pBody->m_loc.m_pos.m);
    __m128 rotCur = UnkQ_Mul(q0, lr);
    __m128 pos = UnkQ_InvRotate(rotPrev, _mm_sub_ps(posCur, posPrev));
    return Locator(pos, UnkQ_Mul(UnkQ_Conj(rotPrev), rotCur));
}
