// Reconstruction of TU 637 (0x659e90..0x659f56, 5 functions) by o55-weap-1.
// No source-path string.  Module: game/vehicle (tu_modules.csv, string content, low).
//
// An 8-byte object with a 4-slot vtable (0x14c9ce8): empty destructor, deleting destructor,
// an empty slot and a slot that maps the pitch of a quaternion to 0..1.  sub_0659e90 (caller
// sub_0667250) allocates one.  The class has no registration string: placeholders.
#include <stddef.h>
#include <stdint.h>
#include <math.h>

void* operator new(size_t size);

// Argument of slot 3: a quaternion at +0x10 (x, y, z, w).  [V 0x659ee4]
struct Unk_0659ee0_Arg
{
    uint8_t pad_00[0x10];
    float   m_q[4];   // +0x10 [V]
};

class Unk_14c9ce8
{
public:
    virtual ~Unk_14c9ce8();
    virtual void  vf_10();
    virtual float vf_18(const Unk_0659ee0_Arg* pArg);
};

// @func 0x00659e90
Unk_14c9ce8* sub_0659e90()
{
    return new Unk_14c9ce8;
}

// @func 0x00659eb0 sym=_ZN11Unk_14c9ce8D2Ev
Unk_14c9ce8::~Unk_14c9ce8()
{
}

// @func 0x00659ec0 sym=_ZN11Unk_14c9ce8D0Ev
// (deleting destructor: operator delete only)

// @func 0x00659ed0 sym=_ZN11Unk_14c9ce85vf_10Ev
void Unk_14c9ce8::vf_10()
{
}

// @func 0x00659ee0 sym=_ZN11Unk_14c9ce85vf_18EPK15Unk_0659ee0_Arg
// asin(2(yz - wx)) in degrees, negated, mapped from -30..30 to 0..1 and clamped.
float Unk_14c9ce8::vf_18(const Unk_0659ee0_Arg* pArg)
{
    const float* q = pArg->m_q;
    float deg = asinf(2.0f * (q[1] * q[2] - q[3] * q[0]) + 0.0f) * -57.29578f;
    float t = deg / 30.0f * 0.5f + 0.5f;
    t = t > 0.0f ? t : 0.0f;    // vmaxss
    return t < 1.0f ? t : 1.0f; // vminss
}
