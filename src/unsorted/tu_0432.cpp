// TU 432, 0x4058c0..0x405d9d, 12 functions. No source path.
// Reconstructed by netlead.
// Between net-booster-manager.cpp and net-snapshot.cpp. Three sphere probes.
#include "unk/net-tu432.h"

// @func 0x004058c0
Unk_NetProbes* sub_04058c0()
{
    auto* p = new Unk_NetProbes;
    p->table = vt_14b2458+2;
    p->owner.m_pRec = nullptr;
    p->owner.m_id = 0;
    for (auto& probe : p->probes) {
        auto& r = probe.m_result;
        r.m_normal.m = (__m128){0,0,0,0};
        r.m_surface = 0;
        r.m_t = -1;
        *(U32*)probe.pad_80 = 0;
        __builtin_memset(&r.m_hBody,0,0x1c);
    }
    sub_0936f00(p->job());
    return p;
}

// @func 0x004059b0
void sub_04059b0(Unk_NetProbes* p)
{
    p->table = vt_14b2458+2;
    sub_0927c10(p->job());
}

// @func 0x004059d0
void sub_04059d0(Unk_NetProbes* p)
{
    sub_04059b0(p);
    ::operator delete(p);
}

// @func 0x00405a10
void sub_0405a10(Unk_NetProbes* p, Process* owner)
{
    const auto handle = Unk_NetHandleOf(owner);
    p->owner.m_pRec = handle.m_pRec;
    p->owner.m_id = handle.m_id;
    p->last = ((BoundFrame*)((U8*)owner+0xd0))->GetLocatorWs();
    p->normal.m = (__m128){0,1,0,0};
}

// @func 0x00405a80
void sub_0405a80(Unk_NetProbes* p)
{
    Process* owner = Unk_ProcessFromHandle(p->owner.m_pRec,p->owner.m_id);
    if (!owner)
        return;
    auto* job = p->job();
    Unk_ProbeFilter28 filter;
    filter.m_layers = 0x10001a;
    filter.field_08 = 0;
    filter.field_10 = nullptr;
    filter.field_18 = 0;
    filter.field_20 = 0;
    auto* q = p->probes;
    if (sub_0937210(job) && sub_0937210(job) && (p->storage[0x46] & 0x20)) {
        sub_0923d00("",0,"");
        sub_09241b0(job,q,&filter,3);
        p->hit = false;
        if (q[0].m_fraction >= 0 || q[1].m_fraction >= 0)
            p->hit = true;
        p->normal.m = q[2].m_fraction >= 0 && q[2].m_result.m_normal.m[1] > .707f ?
            q[2].m_result.m_normal.m : (__m128){0,1,0,0};
    }

    auto* frame = (BoundFrame*)((U8*)owner+0xd0);
    __m128 lift = {0,.5f,0,.5f};
    __m128 start = lift + p->last.m_pos.m;
    __m128 delta = (lift + frame->GetLocatorWs().m_pos.m + p->offset.m) - start;
    q[0].m_start.m = start;
    q[0].m_dir.m = delta;
    q[0].m_radius = .5f;
    q[1].m_start.m = start + (__m128){0,.79999995f,0,.79999995f};
    q[1].m_dir.m = delta;
    q[1].m_radius = .5f;
    q[2].m_start.m = start + (__m128){0,.1f,0,.1f};
    q[2].m_dir.m = (__m128){0,-1,0,0};
    q[2].m_radius = .5f;
    sub_0936fc0(job,3,16,0,11,nullptr,0);
    sub_0923d00("",0,"");
    sub_0924100(job,q,&filter,3);
    p->last = frame->GetLocatorWs();
}

// @func 0x00405d20
void sub_0405d20(Unk_NetProbes* p, const Unk_Vec4& v) { p->offset = v; }

// @func 0x00405d30
void sub_0405d30(Unk_NetProbes* p, const Unk_Vec4& v) { p->secondary = v; }

// @func 0x00405d40
bool sub_0405d40(const Unk_NetProbes* p) { return p->hit; }

// @func 0x00405d50
Unk_Vec4 sub_0405d50(const Unk_NetProbes* p) { return p->secondary; }

// @func 0x00405d60
Unk_Vec4 sub_0405d60(const Unk_NetProbes* p) { return p->offset; }

// @func 0x00405d70
Locator sub_0405d70(const Unk_NetProbes* p) { return p->last; }

// @func 0x00405d90
Unk_Vec4 sub_0405d90(const Unk_NetProbes* p) { return p->normal; }
