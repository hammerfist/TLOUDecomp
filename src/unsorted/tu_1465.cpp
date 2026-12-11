// Reconstruction of TU 1465 (0xc59530..0xc5b49d, 13 functions): the particle force fields of
// the update job (four particles at a time, SoA vectors).
// Reconstruction by render-60: 12 of 13 functions.
//
// Path UNRESOLVED.  The TU has no path string (no strings at all outside the helper pair).  It
// sits between ndlib/render/particle/particle-node-state.cpp (TU 1464) and
// ndlib/render/particle/ngen/particle-make-instance.cpp (TU 1466);
// db/curated/tu_modules.csv gives ndlib/render/particle (neighbour interpolation).  The file name
// stays tu_1465.cpp (src/unsorted/AGENTS.md).
//
// What the code does [V]: sub_0c59710 (only caller UpdateJob::sub_0c4e950) gathers four
// particles of a block into SoA position / velocity vectors and, for every field state, calls
// g_14f4310[state->m_type] (types 2..9).  Each of the eight field functions weighs its force
// with sub_0c5b0e0: the shape test (box, sphere or y cylinder in the state's unit space, the
// radius, the invert bit) times an optional distance falloff powf((5 - d) / 5 clamped to
// [0, 1], m_falloff).  Roles of the types (drag, uniform force, steering, attractor, vortex,
// combined, noise, kill) are INFERRED from the arithmetic.  The state is the view
// Unk_PartFieldStateF of unk/particle-ngen.h.
//
// FLOAT CAVEAT: the length and normalisation steps use vrsqrtps with one Newton step
// (unk/simd-vec.h); results are bit-exact only on the original micro-architecture.
//
// NOT reconstructed (released): 0xc59710 (3566 bytes, the per-block driver).
//
// The first two functions are the per-TU ndlib helper pair (src/include/unk/nd-tu-statics.h).
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <x86intrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/simd-vec.h"
#include "unk/particle-ngen.h"   // UpdateJob, Unk_Particle, Unk_PartFieldStateF, sub_0c3fca0

// @func 0x00c59530 sym=_ZL11sub_0c59530PcmPKcz
// @func 0x00c595f0 sym=_ZL11sub_0c595f0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0c59530, sub_0c595f0)

// Field function of g_14f4310: positions, velocities (updated in place), the kill mask (type
// 9), the state, a strength factor (1.0, or a definition float for the global records) and the
// per-lane time step (frames / 300) [V 0xc59c1c..0xc59c75, 0xc59f84, 0xc5a04e].
typedef void (*Unk_PartFieldFn)(const Unk_PartSoa3* pPos, Unk_PartSoa3* pVel, __m128* pKill,
                                const Unk_PartFieldStateF* pState, float strength, __m128 dt);

static inline __m128 T1465_Load(const float* p)
{
    return _mm_loadu_ps(p);
}

// @func 0x00c5a500
// No callers and no table slot found.  The same test as UpdateJob::sub_0c504b0
// (particle-update.cpp) without its age condition: when the particle has the scale / alpha
// field and the definition a non-zero field_140 (flag bit 3) or field_54, and flag bit 6 is
// clear, sets flag bit 1 and the field to 1; otherwise clears flag bit 0.
void sub_0c5a500(UpdateJob* pJob, Unk_Particle* pPart)
{
    const Unk_PartDef* pDef = pJob->m_pDef;
    float* pField = UnkP_Field(pPart, pDef->m_pLayout->m_scale);
    bool set = false;
    if (pField != NULL) {
        if ((pDef->m_flags & 8) && pDef->field_140 != 0.0f)
            set = true;
        else
            set = pDef->field_54 != 0.0f;
    }
    const uint16_t flags = pPart->m_flags;
    if (set && !(flags & 0x40)) {
        pPart->m_flags = flags | 2;
        *pField = 1.0f;
        return;
    }
    pPart->m_flags = flags & 0xfffe;
}

__m128 sub_0c5b0e0(const Unk_PartFieldStateF* pState, bool invertWeight, __m128 x, __m128 y, __m128 z);

// @func 0x00c5a590
// Type 2: removes the velocity component along m_dir (scaled by |m_dir|), or the whole
// velocity when m_dir is zero.  The four products m_dir * d[i] are transposed back to SoA.
void sub_0c5a590(const Unk_PartSoa3* pPos, Unk_PartSoa3* pVel, __m128* pKill,
                 const Unk_PartFieldStateF* pState, float strength, __m128 dt)
{
    (void)pKill;
    const __m128 dir = T1465_Load(pState->m_dir);
    const __m128 w   = sub_0c5b0e0(pState, false, pPos->m_x, pPos->m_y, pPos->m_z);
    const __m128 vx = pVel->m_x, vy = pVel->m_y, vz = pVel->m_z;
    const __m128 s  = _mm_mul_ps(_mm_set1_ps(strength * pState->m_strength), dt);
    const __m128 n   = UnkV_Dot3(dir, dir);
    const __m128 r   = UnkV_RsqrtNR(n);
    const __m128 len = _mm_and_ps(_mm_mul_ps(n, r), _mm_cmple_ps(_mm_set1_ps(1.17549435e-38f), n));
    __m128 fx, fy, fz;
    if (_mm_cvtss_f32(len) != 0.0f) {
        const __m128 nd = _mm_sub_ps(_mm_setzero_ps(), _mm_mul_ps(dir, r));
        const __m128 d  = _mm_add_ps(_mm_mul_ps(UnkV_Splat2(nd), vz),
                                     _mm_add_ps(_mm_mul_ps(UnkV_Splat0(nd), vx),
                                                _mm_mul_ps(UnkV_Splat1(nd), vy)));
        __m128 r0 = _mm_mul_ps(dir, UnkV_Splat0(d));
        __m128 r1 = _mm_mul_ps(dir, UnkV_Splat1(d));
        __m128 r2 = _mm_mul_ps(dir, UnkV_Splat2(d));
        __m128 r3 = _mm_mul_ps(dir, UnkV_Splat3(d));
        _MM_TRANSPOSE4_PS(r0, r1, r2, r3);
        fx = r0;
        fy = r1;
        fz = r2;
    } else {
        const __m128 sign = _mm_set1_ps(-0.0f);
        fx = _mm_xor_ps(vx, sign);
        fy = _mm_xor_ps(vy, sign);
        fz = _mm_xor_ps(vz, sign);
    }
    const __m128 k = _mm_mul_ps(w, s);
    pVel->m_x = _mm_add_ps(_mm_mul_ps(k, fx), vx);
    pVel->m_y = _mm_add_ps(_mm_mul_ps(k, fy), vy);
    pVel->m_z = _mm_add_ps(_mm_mul_ps(k, fz), vz);
}

// @func 0x00c5a750
// Type 3: uniform acceleration along m_dir.
void sub_0c5a750(const Unk_PartSoa3* pPos, Unk_PartSoa3* pVel, __m128* pKill,
                 const Unk_PartFieldStateF* pState, float strength, __m128 dt)
{
    (void)pKill;
    const __m128 dir = T1465_Load(pState->m_dir);
    const __m128 w   = sub_0c5b0e0(pState, false, pPos->m_x, pPos->m_y, pPos->m_z);
    const __m128 k   = _mm_mul_ps(w, _mm_mul_ps(_mm_set1_ps(pState->m_strength), dt));
    const __m128 s   = _mm_set1_ps(strength);
    pVel->m_x = _mm_add_ps(_mm_mul_ps(s, _mm_mul_ps(UnkV_Splat0(dir), k)), pVel->m_x);
    pVel->m_y = _mm_add_ps(_mm_mul_ps(s, _mm_mul_ps(UnkV_Splat1(dir), k)), pVel->m_y);
    pVel->m_z = _mm_add_ps(_mm_mul_ps(s, _mm_mul_ps(UnkV_Splat2(dir), k)), pVel->m_z);
}

// @func 0x00c5a800
// Type 4: blends the velocity towards m_strength * direction by the weight.  With field_70 !=
// -1 the direction is the unit vector from m_centre (not masked for zero length) and only
// lanes where dot(m_dir, it) > field_70 are affected; otherwise the direction is m_dir.
void sub_0c5a800(const Unk_PartSoa3* pPos, Unk_PartSoa3* pVel, __m128* pKill,
                 const Unk_PartFieldStateF* pState, float strength, __m128 dt)
{
    (void)pKill;
    const __m128 px = pPos->m_x, py = pPos->m_y, pz = pPos->m_z;
    const __m128 dir = T1465_Load(pState->m_dir);
    const __m128 w   = sub_0c5b0e0(pState, false, px, py, pz);
    const float  cosLimit = pState->field_70;
    const __m128 str = _mm_set1_ps(pState->m_strength);
    __m128 k = _mm_mul_ps(w, _mm_mul_ps(_mm_set1_ps(strength * pState->field_6c), dt));
    __m128 fx, fy, fz;
    if (cosLimit != -1.0f) {
        const __m128 c  = T1465_Load(pState->m_centre);
        const __m128 dx = _mm_sub_ps(px, UnkV_Splat0(c));
        const __m128 dy = _mm_sub_ps(py, UnkV_Splat1(c));
        const __m128 dz = _mm_sub_ps(pz, UnkV_Splat2(c));
        const __m128 r  = UnkV_RsqrtNR(_mm_add_ps(_mm_add_ps(_mm_mul_ps(dx, dx), _mm_mul_ps(dy, dy)),
                                                  _mm_mul_ps(dz, dz)));
        fx = _mm_mul_ps(dx, r);
        fy = _mm_mul_ps(dy, r);
        fz = _mm_mul_ps(dz, r);
        const __m128 d = _mm_add_ps(_mm_mul_ps(UnkV_Splat2(dir), fz),
                                    _mm_add_ps(_mm_mul_ps(UnkV_Splat1(dir), fy),
                                               _mm_mul_ps(UnkV_Splat0(dir), fx)));
        k = _mm_and_ps(_mm_cmplt_ps(_mm_set1_ps(cosLimit), d), k);
    } else {
        fx = UnkV_Splat0(dir);
        fy = UnkV_Splat1(dir);
        fz = UnkV_Splat2(dir);
    }
    const __m128 keep = _mm_sub_ps(_mm_set1_ps(1.0f), k);
    const __m128 a    = _mm_mul_ps(str, k);
    pVel->m_x = _mm_add_ps(_mm_mul_ps(fx, a), _mm_mul_ps(keep, pVel->m_x));
    pVel->m_y = _mm_add_ps(_mm_mul_ps(fy, a), _mm_mul_ps(keep, pVel->m_y));
    pVel->m_z = _mm_add_ps(_mm_mul_ps(fz, a), _mm_mul_ps(keep, pVel->m_z));
}

// @func 0x00c5a9b0
// Type 5: acceleration away from m_centre (unit direction, not masked for zero length); the
// weight is remapped to field_74 + w * (1 - field_74) where w > 0, and 0 elsewhere.
void sub_0c5a9b0(const Unk_PartSoa3* pPos, Unk_PartSoa3* pVel, __m128* pKill,
                 const Unk_PartFieldStateF* pState, float strength, __m128 dt)
{
    (void)pKill;
    const __m128 px = pPos->m_x, py = pPos->m_y, pz = pPos->m_z;
    const __m128 w  = sub_0c5b0e0(pState, false, px, py, pz);
    const __m128 c  = T1465_Load(pState->m_centre);
    const __m128 s  = _mm_mul_ps(_mm_set1_ps(strength * pState->m_strength), dt);
    const __m128 dx = _mm_sub_ps(px, UnkV_Splat0(c));
    const __m128 dy = _mm_sub_ps(py, UnkV_Splat1(c));
    const __m128 dz = _mm_sub_ps(pz, UnkV_Splat2(c));
    const __m128 r  = UnkV_RsqrtNR(_mm_add_ps(_mm_add_ps(_mm_mul_ps(dx, dx), _mm_mul_ps(dy, dy)),
                                              _mm_mul_ps(dz, dz)));
    const float  floorW = pState->field_74;
    const __m128 ww = _mm_and_ps(_mm_add_ps(_mm_set1_ps(floorW),
                                            _mm_mul_ps(w, _mm_set1_ps(1.0f - floorW))),
                                 _mm_cmplt_ps(_mm_setzero_ps(), w));
    const __m128 k = _mm_mul_ps(s, ww);
    pVel->m_x = _mm_add_ps(_mm_mul_ps(_mm_mul_ps(dx, r), k), pVel->m_x);
    pVel->m_y = _mm_add_ps(_mm_mul_ps(_mm_mul_ps(dy, r), k), pVel->m_y);
    pVel->m_z = _mm_add_ps(_mm_mul_ps(_mm_mul_ps(dz, r), k), pVel->m_z);
}

// @func 0x00c5aaf0
// Type 6: acceleration along normalize(m_axis x (p - m_centre)); (0, 0, 1) where the cross
// product is zero.
void sub_0c5aaf0(const Unk_PartSoa3* pPos, Unk_PartSoa3* pVel, __m128* pKill,
                 const Unk_PartFieldStateF* pState, float strength, __m128 dt)
{
    (void)pKill;
    const __m128 px = pPos->m_x, py = pPos->m_y, pz = pPos->m_z;
    const __m128 axis = T1465_Load(pState->m_axis);
    const __m128 w    = sub_0c5b0e0(pState, false, px, py, pz);
    const __m128 c    = T1465_Load(pState->m_centre);
    const __m128 s    = _mm_mul_ps(_mm_set1_ps(strength * pState->m_strength), dt);
    const __m128 dx = _mm_sub_ps(px, UnkV_Splat0(c));
    const __m128 dy = _mm_sub_ps(py, UnkV_Splat1(c));
    const __m128 dz = _mm_sub_ps(pz, UnkV_Splat2(c));
    const __m128 k  = _mm_mul_ps(w, s);
    const __m128 ax = UnkV_Splat0(axis), ay = UnkV_Splat1(axis), az = UnkV_Splat2(axis);
    const __m128 cx = _mm_sub_ps(_mm_mul_ps(ay, dz), _mm_mul_ps(az, dy));
    const __m128 cy = _mm_sub_ps(_mm_mul_ps(az, dx), _mm_mul_ps(ax, dz));
    const __m128 cz = _mm_sub_ps(_mm_mul_ps(ax, dy), _mm_mul_ps(ay, dx));
    const __m128 n  = _mm_add_ps(_mm_mul_ps(cz, cz), _mm_add_ps(_mm_mul_ps(cx, cx), _mm_mul_ps(cy, cy)));
    const __m128 r  = UnkV_RsqrtNR(n);
    const __m128 ok = _mm_cmplt_ps(_mm_setzero_ps(), n);
    const __m128 fx = _mm_and_ps(_mm_mul_ps(cx, r), ok);
    const __m128 fy = _mm_and_ps(_mm_mul_ps(cy, r), ok);
    const __m128 fz = _mm_or_ps(_mm_and_ps(_mm_mul_ps(cz, r), ok), _mm_andnot_ps(ok, _mm_set1_ps(1.0f)));
    pVel->m_x = _mm_add_ps(_mm_mul_ps(k, fx), pVel->m_x);
    pVel->m_y = _mm_add_ps(_mm_mul_ps(k, fy), pVel->m_y);
    pVel->m_z = _mm_add_ps(_mm_mul_ps(k, fz), pVel->m_z);
}

// @func 0x00c5ac70
// Type 7: acceleration by a weighted sum of five terms: field_78 * m_dir, field_7c * the unit
// direction from m_centre (n), field_80 * n's xz part normalised (the y lane is 0 * the
// reciprocal length, kept as in the image), field_84 * m_axis and field_88 * normalize(m_axis x
// n) ((0, 0, 1) where zero).  field_98 != 0 inverts the falloff weight.  The lengths of n and of
// its xz part are not masked for zero.
void sub_0c5ac70(const Unk_PartSoa3* pPos, Unk_PartSoa3* pVel, __m128* pKill,
                 const Unk_PartFieldStateF* pState, float strength, __m128 dt)
{
    (void)pKill;
    const __m128 px = pPos->m_x, py = pPos->m_y, pz = pPos->m_z;
    const __m128 dir  = T1465_Load(pState->m_dir);
    const __m128 axis = T1465_Load(pState->m_axis);
    const __m128 w    = sub_0c5b0e0(pState, pState->field_98 != 0, px, py, pz);
    const __m128 s    = _mm_mul_ps(_mm_set1_ps(strength * pState->m_strength), dt);
    const __m128 zero = _mm_setzero_ps();
    const __m128 c    = T1465_Load(pState->m_centre);
    const __m128 dx = _mm_sub_ps(px, UnkV_Splat0(c));
    const __m128 dy = _mm_sub_ps(py, UnkV_Splat1(c));
    const __m128 dz = _mm_sub_ps(pz, UnkV_Splat2(c));
    const __m128 r  = UnkV_RsqrtNR(_mm_add_ps(_mm_add_ps(_mm_mul_ps(dx, dx), _mm_mul_ps(dy, dy)),
                                              _mm_mul_ps(dz, dz)));
    const __m128 ny = _mm_mul_ps(dy, r);
    const __m128 nz = _mm_mul_ps(dz, r);
    const __m128 nx = _mm_mul_ps(dx, r);
    const __m128 d78 = _mm_mul_ps(_mm_set1_ps(pState->field_78), dir);

    // xz part of n: x * x + 0 * 0 + z * z (the constant product folds; the + 0 stays).
    const __m128 rXZ = UnkV_RsqrtNR(_mm_add_ps(_mm_mul_ps(nz, nz),
                                               _mm_add_ps(_mm_mul_ps(nx, nx), _mm_mul_ps(zero, zero))));

    const __m128 ax = UnkV_Splat0(axis), ay = UnkV_Splat1(axis), az = UnkV_Splat2(axis);
    const __m128 cx = _mm_sub_ps(_mm_mul_ps(ay, nz), _mm_mul_ps(az, ny));
    const __m128 cy = _mm_sub_ps(_mm_mul_ps(az, nx), _mm_mul_ps(ax, nz));
    const __m128 cz = _mm_sub_ps(_mm_mul_ps(ax, ny), _mm_mul_ps(ay, nx));
    const __m128 n2 = _mm_add_ps(_mm_mul_ps(cz, cz), _mm_add_ps(_mm_mul_ps(cx, cx), _mm_mul_ps(cy, cy)));
    const __m128 r2 = UnkV_RsqrtNR(n2);
    const __m128 ok = _mm_cmplt_ps(zero, n2);
    const __m128 tx = _mm_and_ps(_mm_mul_ps(cx, r2), ok);
    const __m128 ty = _mm_and_ps(_mm_mul_ps(cy, r2), ok);
    const __m128 tz = _mm_or_ps(_mm_and_ps(_mm_mul_ps(cz, r2), ok), _mm_andnot_ps(ok, _mm_set1_ps(1.0f)));

    const __m128 f7c = _mm_set1_ps(pState->field_7c);
    __m128 fx = _mm_add_ps(UnkV_Splat0(d78), _mm_mul_ps(f7c, nx));
    __m128 fy = _mm_add_ps(UnkV_Splat1(d78), _mm_mul_ps(f7c, ny));
    __m128 fz = _mm_add_ps(UnkV_Splat2(d78), _mm_mul_ps(f7c, nz));
    const __m128 f80 = _mm_set1_ps(pState->field_80);
    fx = _mm_add_ps(fx, _mm_mul_ps(f80, _mm_mul_ps(nx, rXZ)));
    fz = _mm_add_ps(fz, _mm_mul_ps(f80, _mm_mul_ps(nz, rXZ)));
    fy = _mm_add_ps(fy, _mm_mul_ps(f80, _mm_mul_ps(rXZ, zero)));
    const __m128 a84 = _mm_mul_ps(axis, _mm_set1_ps(pState->field_84));
    const __m128 f88 = _mm_set1_ps(pState->field_88);
    fx = _mm_add_ps(_mm_add_ps(UnkV_Splat0(a84), fx), _mm_mul_ps(f88, tx));
    fz = _mm_add_ps(_mm_add_ps(UnkV_Splat2(a84), fz), _mm_mul_ps(f88, tz));
    fy = _mm_add_ps(_mm_add_ps(UnkV_Splat1(a84), fy), _mm_mul_ps(f88, ty));

    const __m128 k = _mm_mul_ps(s, w);
    pVel->m_x = _mm_add_ps(_mm_mul_ps(k, fx), pVel->m_x);
    pVel->m_y = _mm_add_ps(_mm_mul_ps(k, fy), pVel->m_y);
    pVel->m_z = _mm_add_ps(_mm_mul_ps(k, fz), pVel->m_z);
}

// @func 0x00c5af60
// Type 8: acceleration by one octave of vector noise (sub_0c3fca0, TU 1448) sampled at
// (p - m_centre) * field_8c + m_offset.
void sub_0c5af60(const Unk_PartSoa3* pPos, Unk_PartSoa3* pVel, __m128* pKill,
                 const Unk_PartFieldStateF* pState, float strength, __m128 dt)
{
    (void)pKill;
    const __m128 px = pPos->m_x, py = pPos->m_y, pz = pPos->m_z;
    const __m128 w   = sub_0c5b0e0(pState, false, px, py, pz);
    const __m128 off = T1465_Load(pState->m_offset);
    const __m128 s   = _mm_mul_ps(_mm_set1_ps(strength * pState->m_strength), dt);
    const __m128 c   = T1465_Load(pState->m_centre);
    const __m128 f   = _mm_set1_ps(pState->field_8c);
    const Unk_T1448Vec3x4 nv = sub_0c3fca0(1,
        _mm_add_ps(UnkV_Splat0(off), _mm_mul_ps(_mm_sub_ps(px, UnkV_Splat0(c)), f)),
        _mm_add_ps(UnkV_Splat1(off), _mm_mul_ps(_mm_sub_ps(py, UnkV_Splat1(c)), f)),
        _mm_add_ps(UnkV_Splat2(off), _mm_mul_ps(_mm_sub_ps(pz, UnkV_Splat2(c)), f)));
    const __m128 k = _mm_mul_ps(s, w);
    pVel->m_x = _mm_add_ps(_mm_mul_ps(k, nv.m_x), pVel->m_x);
    pVel->m_y = _mm_add_ps(_mm_mul_ps(k, nv.m_y), pVel->m_y);
    pVel->m_z = _mm_add_ps(_mm_mul_ps(k, nv.m_z), pVel->m_z);
}

// @func 0x00c5b0a0
// Type 9: marks the lanes with a positive weight in the kill mask.
void sub_0c5b0a0(const Unk_PartSoa3* pPos, Unk_PartSoa3* pVel, __m128* pKill,
                 const Unk_PartFieldStateF* pState, float strength, __m128 dt)
{
    (void)pVel;
    (void)strength;
    (void)dt;
    const __m128 w = sub_0c5b0e0(pState, false, pPos->m_x, pPos->m_y, pPos->m_z);
    *pKill = _mm_or_ps(_mm_cmplt_ps(_mm_setzero_ps(), w), *pKill);
}

// @func 0x00c5b0e0
// Weight of the field for four points: the points are moved into the shape's unit space by
// m_xform (rows 0..2 with w cleared, row 3 the translation); m_shape 1 tests |x|, |y|, |z| < 1,
// 2 the length < 1, 3 |y| < 1 and the xz length < 1, any other value passes.  m_invert bit 0
// inverts that test; lanes must also lie within m_radius of the unit-space origin (or m_radius
// == -1).  The falloff (m_falloff != 0) uses the world distance d to m_centre:
// powf(clamp((5 - d) * 0.2, 0, 1), m_falloff), else 1; invertWeight gives 1 - that.
// INFERRED: the 5 and 0.2 are literal (rodata 0x11959f0 / 0x1195a00), not state fields.
__m128 sub_0c5b0e0(const Unk_PartFieldStateF* pState, bool invertWeight, __m128 x, __m128 y, __m128 z)
{
    const __m128 zero = _mm_setzero_ps();
    const __m128 row0 = _mm_blend_ps(zero, T1465_Load(pState->m_xform[0]), 7);
    const __m128 row1 = _mm_blend_ps(zero, T1465_Load(pState->m_xform[1]), 7);
    const __m128 row2 = _mm_blend_ps(zero, T1465_Load(pState->m_xform[2]), 7);
    const __m128 row3 = T1465_Load(pState->m_xform[3]);
    const __m128i inv = _mm_set1_epi32((int32_t)(pState->m_invert & 1));

    const __m128 lx = _mm_add_ps(UnkV_Splat0(row3),
                                 _mm_add_ps(_mm_add_ps(_mm_mul_ps(UnkV_Splat0(row0), x),
                                                       _mm_mul_ps(UnkV_Splat0(row1), y)),
                                            _mm_mul_ps(UnkV_Splat0(row2), z)));
    const __m128 ly = _mm_add_ps(UnkV_Splat1(row3),
                                 _mm_add_ps(_mm_add_ps(_mm_mul_ps(UnkV_Splat1(row0), x),
                                                       _mm_mul_ps(UnkV_Splat1(row1), y)),
                                            _mm_mul_ps(UnkV_Splat1(row2), z)));
    const __m128 lz = _mm_add_ps(UnkV_Splat2(row3),
                                 _mm_add_ps(_mm_add_ps(_mm_mul_ps(UnkV_Splat2(row0), x),
                                                       _mm_mul_ps(UnkV_Splat2(row1), y)),
                                            _mm_mul_ps(UnkV_Splat2(row2), z)));
    const __m128 absY = UnkV_Abs(ly);
    const __m128 absX = UnkV_Abs(lx);
    const __m128 absZ = UnkV_Abs(lz);
    const __m128 xx = _mm_mul_ps(lx, lx);
    const __m128 yy = _mm_mul_ps(ly, ly);
    const __m128 zz = _mm_mul_ps(lz, lz);
    const __m128 len   = UnkV_SafeSqrt(_mm_add_ps(zz, _mm_add_ps(xx, yy)));
    // x * x + 0 * 0 + z * z (the constant product folds; the + 0 stays).
    const __m128 lenXZ = UnkV_SafeSqrt(_mm_add_ps(zz, _mm_add_ps(xx, _mm_mul_ps(zero, zero))));

    const __m128 one    = _mm_set1_ps(1.0f);
    const __m128 radius = _mm_set1_ps(pState->m_radius);
    const __m128 inRange = _mm_or_ps(_mm_cmplt_ps(len, radius), _mm_cmpeq_ps(radius, _mm_set1_ps(-1.0f)));
    const __m128 yIn   = _mm_cmplt_ps(absY, one);
    const __m128 inBox = _mm_and_ps(_mm_and_ps(yIn, _mm_cmplt_ps(absX, one)), _mm_cmplt_ps(absZ, one));
    const __m128i ones  = _mm_set1_epi32(1);
    const __m128i invW  = _mm_cmpeq_epi32(_mm_set1_epi32(invertWeight), ones);
    const __m128i shape = _mm_set1_epi32((int32_t)pState->m_shape);

    const __m128 isBox = _mm_castsi128_ps(_mm_cmpeq_epi32(shape, ones));
    __m128 in = _mm_or_ps(inBox, _mm_xor_ps(isBox, _mm_castsi128_ps(_mm_set1_epi32(-1))));
    const __m128 isSphere = _mm_castsi128_ps(_mm_cmpeq_epi32(shape, _mm_set1_epi32(2)));
    in = _mm_or_ps(_mm_andnot_ps(isSphere, in), _mm_and_ps(_mm_cmplt_ps(len, one), isSphere));
    const __m128 isCyl = _mm_castsi128_ps(_mm_cmpeq_epi32(shape, _mm_set1_epi32(3)));
    in = _mm_or_ps(_mm_andnot_ps(isCyl, in), _mm_and_ps(_mm_and_ps(yIn, isCyl), _mm_cmplt_ps(lenXZ, one)));
    in = _mm_xor_ps(_mm_castsi128_ps(_mm_cmpeq_epi32(inv, ones)), in);
    const __m128 mask = _mm_and_ps(in, inRange);

    __m128 weight = one;
    const float e = pState->m_falloff;
    if (e != 0.0f) {
        const __m128 c  = T1465_Load(pState->m_centre);
        const __m128 dx = _mm_sub_ps(x, UnkV_Splat0(c));
        const __m128 dy = _mm_sub_ps(y, UnkV_Splat1(c));
        const __m128 dz = _mm_sub_ps(z, UnkV_Splat2(c));
        const __m128 d  = UnkV_SafeSqrt(_mm_add_ps(_mm_mul_ps(dz, dz),
                                                   _mm_add_ps(_mm_mul_ps(dx, dx), _mm_mul_ps(dy, dy))));
        __m128 f = _mm_mul_ps(_mm_sub_ps(_mm_set1_ps(5.0f), d), _mm_set1_ps(0.2f));
        const __m128 over = _mm_cmplt_ps(one, f);
        f = _mm_or_ps(_mm_andnot_ps(over, f), _mm_and_ps(over, one));
        f = _mm_andnot_ps(_mm_cmplt_ps(f, zero), f);
        weight = _mm_setr_ps(powf(f[0], e), powf(f[1], e), powf(f[2], e), powf(f[3], e));
    }
    const __m128 invMask = _mm_castsi128_ps(invW);
    const __m128 r = _mm_or_ps(_mm_and_ps(_mm_sub_ps(one, weight), invMask),
                               _mm_andnot_ps(invMask, weight));
    return _mm_and_ps(mask, r);
}

// Field functions by Unk_PartFieldStateF::m_type (.data.rel.ro 0x14f4310; types 0 and 1 are
// NULL).  Read by sub_0c59710 [V 0xc59fa5, 0xc5a05e].
const Unk_PartFieldFn g_14f4310[10] = {
    NULL,        NULL,        sub_0c5a590, sub_0c5a750, sub_0c5a800,
    sub_0c5a9b0, sub_0c5aaf0, sub_0c5ac70, sub_0c5af60, sub_0c5b0a0,
};
