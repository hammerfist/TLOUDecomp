// TU 974, 0x955b60 to 0x9566bb, 14 functions. Path unknown. Reconstructed by pending8.

#include "unk/gl-974.h"

using Vec = Unk_Vec4;
static float clamp(float x, float limit)
{
    x = x > -limit ? x : -limit;
    return x < limit ? x : limit;
}

// @func 0x00955b60
void sub_0955b60(Filter* f)
{
    new (f) Filter;
    f->velocity = {};
    f->value = {};
    f->initialized = false;
}

// @func 0x00955b90
Pair sub_0955b90(Filter* f, Pair error, float dt, float limit)
{
    f->error = error;
    if (!f->initialized) {
        f->horizontal.m_prevError = error.x;
        f->vertical.m_prevError = error.y;
        f->initialized = true;
    }
    f->horizontal.sub_0c01160(.1f, 0.f, .12f, 5.f);
    f->vertical.sub_0c01160(.1f, 0.f, .12f, 5.f);
    f->output.x = f->horizontal.Update(error.x, dt);
    f->output.y = f->vertical.Update(error.y, dt);
    float t = dt * 100.f;
    float decay = 1.f / (1.f + t + t*(.48f*t) + t*(t*(.235f*t)));
    auto smooth = [=](float input, float& value, float& velocity) {
        float target = clamp(input, 1.f);
        float offset = value - target;
        float change = dt * (velocity + offset*100.f);
        value = target + decay * (offset + change);
        velocity = decay * (velocity - change*100.f);
        return clamp(-value, limit);
    };
    return {smooth(f->output.x, f->value.x, f->velocity.x),
            smooth(f->output.y, f->value.y, f->velocity.y)};
}

// @func 0x00955d60
void sub_0955d60(Filter* f)
{
    sub_0c84610(2);
    sub_0c84640("hError accum: %f\n", f->horizontal.m_integral);
    sub_0c84610(2);
    sub_0c84640("VError accum: %f\n", f->vertical.m_integral);
}

static void bind(Target* t, Process* p, U8 index)
{
    t->record = p ? p->m_pHandle : nullptr;
    t->id = p ? p->field_8c : 0;
    t->attachment = index;
}

// @func 0x00955dc0
void sub_0955dc0(void* out, const void* frame)
{
    Target* t = (Target*)out;
    t->directional = false;
    new (&t->frame) BoundFrame(*(const BoundFrame*)frame);
    bind(t, nullptr, 0xff);
}

// @func 0x00955e00
void sub_0955e00(void* out, Process* p)
{
    Target* t = (Target*)out;
    t->directional = false;
    new (&t->frame) BoundFrame;
    bind(t, p, 0xff);
}

// @func 0x00955e60
void sub_0955e60(void* out, Process* p, U8 index)
{
    Target* t = (Target*)out;
    t->directional = false;
    new (&t->frame) BoundFrame;
    bind(t, p, index);
}

// @func 0x00955ec0
void sub_0955ec0(void* out, const void* direction)
{
    Target* t = (Target*)out;
    t->directional = true;
    new (&t->frame) BoundFrame;
    t->direction = *(const Vec*)direction;
    bind(t, nullptr, 0xff);
}

// @func 0x00955f10
void sub_0955f10(void* out, I32 screen)
{
    LookAt* c = (LookAt*)out;
    sub_0955b60(&c->filter);
    new (&c->target.frame) BoundFrame;
    bind(&c->target, nullptr, 0xff);
    c->limit = 1.f;
    c->screen = screen;
    c->active = false;
}

// @func 0x00955f80
Vec sub_0955f80(Target* t, const Vec& position)
{
    if (t->directional)
        return position.m + t->direction.m * _mm_set1_ps(10.f);
    Process* p = Unk_ProcessFromHandle(t->record, t->id);
    if (!p)
        return t->frame.GetLocatorWs().m_pos;
    if (t->attachment != 0xff)
        return GetLocator(sub_07e05f0(p), Unk_AttachIndex(t->attachment)).m_pos;
    using GetFrame = Locator(*)(Process*, U32);
    return (*(GetFrame**)p)[0x258 / 8](p, 0xb7483642).m_pos;
}

static float wrap(float angle)
{
    angle = __builtin_fmodf(angle, 360.f);
    if (angle < -180.f) angle += 360.f;
    else if (angle > 180.f) angle -= 360.f;
    return angle;
}

static float pitch(__m128 v)
{
    float sq = v[0]*v[0] + v[2]*v[2];
    float horizontal = 0.f;
    if (sq >= __FLT_MIN__) {
        float inv = _mm_cvtss_f32(_mm_rsqrt_ss(_mm_set_ss(sq)));
        horizontal = sq * (inv + inv*.5f*(1.f - sq*(inv*inv)));
    }
    return wrap(__builtin_atan2f(v[1], horizontal) * 57.29578f);
}

// @func 0x009560b0
void sub_09560b0(void* self, float dt)
{
    LookAt* c = (LookAt*)self;
    if (dt == 0.f || !c->active)
        return;
    Locator loc = sub_074a020(c->screen);
    auto point = sub_0955f80(&c->target, loc.m_pos);
    auto q = loc.m_rot.m;
    float x = q[0], y = q[1], z = q[2], w = q[3];
    __m128 forward = _mm_setr_ps(2*(x*z+w*y), 2*(y*z-w*x), 1-2*(x*x+y*y), 0);
    __m128 delta = point.m - loc.m_pos.m;
    float yaw = wrap(__builtin_atan2f(delta[0], delta[2]) * 57.29578f);
    float facing = wrap(__builtin_atan2f(forward[0], forward[2]) * 57.29578f);
    Pair error = {wrap(yaw - facing), wrap(pitch(delta) - pitch(forward))};
    if (sub_09564e0(c, &error))
        sub_0956510(c);
    else
        c->stick = sub_0955b90(&c->filter, error, dt, c->limit);
}

// @func 0x009564e0
bool sub_09564e0(LookAt* c, const Pair* error)
{
    float a = __builtin_fabsf(error->x), b = __builtin_fabsf(error->y);
    return c->threshold > (a > b ? a : b);
}

// @func 0x00956510
void sub_0956510(void* self)
{
    LookAt* c = (LookAt*)self;
    c->active = false;
    sub_0955b60(&c->filter);
}

// @func 0x00956570
void sub_0956570(void* self, const void* target, float threshold, float limit)
{
    LookAt* c = (LookAt*)self;
    auto* control = sub_0748420(sub_0748060(c->screen), false);
    if (control->vf_1e8()) {
        c->target = *(const Target*)target;
        c->threshold = threshold;
        c->limit = limit <= 1.f ? (limit >= 0.f ? limit : 0.f) : 1.f;
        c->active = true;
    }
}

// @func 0x00956650
void sub_0956650(void* self, void* pad)
{
    LookAt* c = (LookAt*)self;
    Pair& stick = *(Pair*)((U8*)pad + 8);
    if (c->active) {
        stick = c->stick;
        U8* game = *(U8**)&g_1524a70;
        if (((I32*)(game + 0x2f38))[c->screen]) stick.x = -stick.x;
        if (((I32*)(game + 0x2f40))[c->screen]) stick.y = -stick.y;
        *(Pair*)((U8*)pad + 0x18) = stick;
    } else {
        c->filter.value = stick;
    }
}
