#pragma once

extern float g_1520aac;   // [V 0x9603b1] derivative spring coefficient

inline void Unk_RootSpring(float& value, float& velocity, float target, float dt, float k)
{
    const float x = dt*k;
    const float decay = 1.f / (x + 1.f + x*(x*0.48f) + x*(x*(x*0.235f)));
    const float diff = value - target;
    const float step = dt*(velocity + k*diff);
    velocity = decay*(velocity - k*step);
    value = target + decay*(diff + step);
}
