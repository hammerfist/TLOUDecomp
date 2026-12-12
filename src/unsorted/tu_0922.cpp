// TU 922, 0x08e8db0..0x08e8f3f, two functions. No source path string.
// Between the contact callback queue and ease-penetration action in gamelib/ndphys.
// INFERRED: ray hit iterator, used by UpdateMovementWithCollision and 0x69e660.
#include "unk/bound-frame.h"
#include "unk/game-object.h"
#include "unk/ndphys.h"

struct Unk_922Hit {
    Unk_Vec4 normal;
    Unk_Vec4 point;
    uint64_t surface;
    float fraction;
    uint32_t pad_2c;
    RigidBodyHandle body;
    void* record;
    uint32_t pid;
    uint32_t pad_4c;
    uint8_t flags;
};
static_assert(offsetof(Unk_922Hit, flags) == 0x50, "hit flags");

struct Unk_922Filter {
    virtual bool vf_00(Unk_922Hit*) = 0; // accept this hit
    virtual bool vf_08(Unk_922Hit*) = 0; // continue after this hit
};

struct Unk_922Iterator {
    Unk_CastJob* job;
    int32_t probe;
    Unk_922Filter* filter;
    uint32_t next;
    bool done;
};
static_assert(offsetof(Unk_922Iterator, done) == 0x1c, "iterator state");

// @func 0x008e8db0
void sub_08e8db0(Unk_922Iterator* it, Unk_CastJob* job, int32_t probe, Unk_922Filter* filter)
{
    it->job = job;
    it->probe = probe;
    it->filter = filter;
    it->next = 0;
    sub_0927f80(job);
    it->done = !sub_0935fa0(it->job);
}

// @func 0x008e8df0
bool sub_08e8df0(Unk_922Iterator* it, Unk_922Hit* hit)
{
    if (it->done)
        return false;

    const uint32_t count = sub_09367e0(it->job, it->probe);
    while (it->next < count) {
        hit->fraction = _mm_cvtss_f32(sub_0936870(it->job, it->probe, it->next).m);
        hit->surface = sub_0936970(it->job, it->probe, it->next);
        hit->point = sub_0936a50(it->job, it->probe, it->next);
        hit->normal = sub_0936ab0(it->job, it->probe, it->next);
        const Unk_ProbeHitObject obj = sub_0936bc0(it->job, it->probe, it->next);
        hit->pid = obj.m_pid;
        hit->record = obj.m_rec;
        __builtin_memcpy(&hit->body, &obj.m_hBody, 16);
        ++it->next;

        if (it->filter && !it->filter->vf_00(hit))
            continue;

        // The first callback can clear the filter. Re-read it before slot 1.
        const bool more = it->filter && it->filter->vf_08(hit);
        hit->flags = (hit->flags & 0xfe) | more;
        if (!more)
            it->done = true;
        return true;
    }
    it->done = true;
    return false;
}
