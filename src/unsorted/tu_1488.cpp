// TU 1488 (0xc6f390..0xc6f641, 6 functions): 3x4 affine transform matrix.
//
// No source-path string is attributed to this TU, so it stays in src/unsorted.
// Identity (inferred): a 48-byte row-major 3x4 matrix (rotation in columns 0-2,
// translation in column 3: +0x0c, +0x1c, +0x2c).  Functions: build from a
// position + quaternion pair, set translation, identity, rotate a vector, transform a
// point (two variants).  Three-float vectors are returned in xmm0 (x, y) and xmm1 (z)
// as SysV requires for a 12-byte struct of floats (verified: z is left in xmm1).
// Class and function names are UNRESOLVED.  Constants 0x1198290/0x1198294.

struct Unk_Mat34 {
    float m[3][4];
};

struct Unk_Vec3 {
    float x, y, z;
};

// Position + rotation pair as read by 0xc6f390: position at +0x00, quaternion
// (x, y, z, w) at +0x10.  INFERRED (same layout as the object built by 0xc6f650).
struct Unk_PosQuat {
    float pos[4];
    float rot[4];
};

// @func 0x00c6f390
// Rotation matrix of the quaternion plus translation = position.
void sub_0c6f390(Unk_Mat34 *out, const Unk_PosQuat &pq)
{
    float x = pq.rot[0], y = pq.rot[1], z = pq.rot[2], w = pq.rot[3];
    float xx = x * x, yy = y * y, zz = z * z;
    float xy = x * y, xz = x * z, yz = y * z;
    float wx = w * x, wy = w * y, wz = w * z;
    float sxz = xx + zz, sxy = xx + yy;
    out->m[0][0] = (yy + zz) * -2.0f + 1.0f;
    float t = xy + wz;
    out->m[1][0] = t + t;
    t = xz - wy;
    out->m[2][0] = t + t;
    t = xy - wz;
    out->m[0][1] = t + t;
    out->m[1][1] = 1.0f - (sxz + sxz);
    t = yz + wx;
    out->m[2][1] = t + t;
    t = xz + wy;
    out->m[0][2] = t + t;
    t = yz - wx;
    out->m[1][2] = t + t;
    out->m[2][2] = 1.0f - (sxy + sxy);
    out->m[0][3] = pq.pos[0];
    out->m[1][3] = pq.pos[1];
    out->m[2][3] = pq.pos[2];
}

// @func 0x00c6f480
// Sets the translation column (copied as raw 32-bit words in the image).
void sub_0c6f480(Unk_Mat34 *self, const Unk_Vec3 &t)
{
    self->m[0][3] = t.x;
    self->m[1][3] = t.y;
    self->m[2][3] = t.z;
}

// @func 0x00c6f4a0
// Identity.
void sub_0c6f4a0(Unk_Mat34 *self)
{
    for (int r = 0; r < 3; ++r)
        for (int c = 0; c < 4; ++c)
            self->m[r][c] = (r == c) ? 1.0f : 0.0f;
}

// @func 0x00c6f4d0
// Rotates v (no translation): row . v for each row, ((v0 m0 + v1 m1) + v2 m2).
Unk_Vec3 sub_0c6f4d0(const Unk_Mat34 &m, const Unk_Vec3 &v)
{
    Unk_Vec3 r;
    r.x = (v.x * m.m[0][0] + v.y * m.m[0][1]) + v.z * m.m[0][2];
    r.y = (v.x * m.m[1][0] + v.y * m.m[1][1]) + v.z * m.m[1][2];
    r.z = (v.x * m.m[2][0] + v.y * m.m[2][1]) + v.z * m.m[2][2];
    return r;
}

// @func 0x00c6f540
// Transforms point v: rotation as in sub_0c6f4d0, then + translation.
Unk_Vec3 sub_0c6f540(const Unk_Mat34 &m, const Unk_Vec3 &v)
{
    Unk_Vec3 r;
    r.x = ((v.x * m.m[0][0] + v.y * m.m[0][1]) + v.z * m.m[0][2]) + m.m[0][3];
    r.y = ((v.x * m.m[1][0] + v.y * m.m[1][1]) + v.z * m.m[1][2]) + m.m[1][3];
    r.z = ((v.x * m.m[2][0] + v.y * m.m[2][1]) + v.z * m.m[2][2]) + m.m[2][3];
    return r;
}

// @func 0x00c6f5c0
// Same arithmetic as sub_0c6f540 (x and y computed as a 2-lane vector, translation
// added last); a second, separately emitted copy.
// UNRESOLVED: why two copies exist (different parameter types or overloads).
Unk_Vec3 sub_0c6f5c0(const Unk_Mat34 &m, const Unk_Vec3 &v)
{
    Unk_Vec3 r;
    r.x = m.m[0][3] + ((v.x * m.m[0][0] + v.y * m.m[0][1]) + v.z * m.m[0][2]);
    r.y = m.m[1][3] + ((v.x * m.m[1][0] + v.y * m.m[1][1]) + v.z * m.m[1][2]);
    r.z = ((v.x * m.m[2][0] + v.y * m.m[2][1]) + v.z * m.m[2][2]) + m.m[2][3];
    return r;
}
