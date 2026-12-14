#pragma once
#include "unk/game-object.h"

class T1BloodCollider : public Process
{
public:
    T1BloodCollider() {}
    virtual ~T1BloodCollider();
    virtual void vf_58();                       // +0x058 request "Active"
    virtual void vf_78(Unk_Event* pEvent);      // +0x078
    class Active;

    void SetParticle(Unk_ParticleRef ref);

    Unk_ParticleRef m_particle;   // +0xc8 [V]
    U64             field_d8;     // +0xd8 (size 0xe0 [V]; not touched here)
};
