// shared/src/ailib/util/black-list.cpp (TU 705, 0x6dfe40..0x6e010c, 5 functions).
// Reconstruction by opus55-nav-1.  Path from the assert strings.
//
// A small spatial black list: up to kMaxPoints (4) spheres (centre, squared radius) each
// stamped with a time.  When full, Add evicts the entry with the smallest time.  Field names
// m_numPoints / kMaxPoints / worstIndex come from the assert text; the class name is a
// placeholder.
//
// Names with image evidence: Add (assert function name).
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/simd-vec.h"

typedef int32_t I32;

#define BLACK_LIST_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ailib/util/black-list.cpp"

// Time stamp (only the 32-bit value is read). [V]
struct Unk_BlackListTime
{
    I32 m_value;
};

class Unk_BlackList
{
public:
    enum { kMaxPoints = 4 };

    void Clear();
    void Remove(int i);
    void Add(const Unk_Vec4& point, const Unk_BlackListTime& time, float radius);
    bool Contains(const Unk_Vec4& point) const;
    void Expire(const Unk_BlackListTime& now);

    Unk_Vec4 m_points[kMaxPoints];      // +0x00
    float    m_radiusSq[kMaxPoints];    // +0x40
    I32      m_numPoints;               // +0x50
    Unk_BlackListTime m_times[kMaxPoints];    // +0x54 INFERRED: stored as time objects (Add copies the whole struct)
};

// @func 0x006dfe40
// INFERRED: reset (count and time stamps to zero).
void Unk_BlackList::Clear()
{
    m_numPoints = 0;
    for (int i = 0; i < kMaxPoints; i++)
        m_times[i].m_value = 0;
}

// @func 0x006dfe60
// INFERRED: remove entry i by moving the last entry into its place.
void Unk_BlackList::Remove(int i)
{
    m_points[i] = m_points[m_numPoints - 1];
    m_radiusSq[i] = m_radiusSq[m_numPoints - 1];
    m_times[i] = m_times[m_numPoints - 1];
    m_numPoints--;
}

// @func 0x006dfea0
// Name: DB-free; 'Add' [string-evidence: assert function name, expressions
// 'm_numPoints <= kMaxPoints', 'worstIndex!=-1', 'm_numPoints < kMaxPoints'].
void Unk_BlackList::Add(const Unk_Vec4& point, const Unk_BlackListTime& time, float radius)
{
    RECON_ASSERT(m_numPoints <= kMaxPoints, "m_numPoints <= kMaxPoints", BLACK_LIST_FILE, "Add", 0x1b);
    if (m_numPoints == kMaxPoints) {
        int worstIndex = -1;
        I32 worstTime = 0x70000000;   // INFERRED: "never" sentinel
        for (int i = 0; i < m_numPoints; i++) {
            if (m_times[i].m_value < worstTime) {
                worstTime = m_times[i].m_value;
                worstIndex = i;
            }
        }
        RECON_ASSERT(worstIndex != -1, "worstIndex!=-1", BLACK_LIST_FILE, "Add", 0x2b);
        Remove(worstIndex);
    }
    RECON_ASSERT(m_numPoints < kMaxPoints, "m_numPoints < kMaxPoints", BLACK_LIST_FILE, "Add", 0x30);
    m_points[m_numPoints] = point;
    m_radiusSq[m_numPoints] = radius * radius;
    m_times[m_numPoints] = time;
    m_numPoints++;
}

// @func 0x006e0050
// INFERRED: point lies inside any of the spheres (3D distance).
bool Unk_BlackList::Contains(const Unk_Vec4& point) const
{
    for (int i = 0; i < m_numPoints; i++) {
        __m128 d = _mm_sub_ps(point.m, m_points[i].m);
        // Q14: swapped-pair add order of the original's horizontal sum.
        float distSq = _mm_cvtss_f32(UnkV_HSum3P(_mm_mul_ps(d, d)));
        if (distSq < m_radiusSq[i])
            return true;
    }
    return false;
}

// @func 0x006e00b0
// INFERRED: drop entries stamped before 'now'.  The entry moved into slot i is not
// re-examined (the index still advances), as in the original.
void Unk_BlackList::Expire(const Unk_BlackListTime& now)
{
    for (int i = 0; i < m_numPoints; i++) {
        if (now.m_value > m_times[i].m_value)
            Remove(i);
    }
}
