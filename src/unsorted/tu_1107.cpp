// TU 1107, ndlib/anim. Reconstruction by pending5. Names and types inferred unless noted.
#include "unk/nd-tu-statics.h"

// @func 0x009f1b40 sym=_ZL11sub_09f1b40PcmPKcz


// @func 0x009f1c00 sym=_ZL11sub_09f1c00PKcibS0_z
ND_TU_STATIC_HELPERS(sub_09f1b40, sub_09f1c00)

#include "unk/anim-layer.h"
#include "unk/ndphys.h"

using S = Unk_AnimJointSqt;
using X = Unk_AnimJointXform;
using V = Unk_Vec4;
using Req = Unk_AnimChannelRequest;
using Anim = Unk_9f99e0_Entry;

extern uint8_t g_1524d10[];
float sub_1085fb0(float,int,int);
V sub_0c6e230(const V&,const V&,bool);
V sub_0cd19b0(const V&,const V&,const V&);
void sub_0c84610(uint32_t);
void sub_0c84640(const char*,...);
void sub_0c84a70(const char*,...);

namespace {
struct Channel {
    uint16_t count, flags;
    const uint16_t* values;
};
struct Table {
    uint32_t count;
    const uint32_t* ids;
    const Channel** channels;
};
S identity() {
    return { _mm_set1_ps(1), _mm_set_ps(1,0,0,0), _mm_setzero_ps() };
}
}

// @func 0x009f1d20
uint32_t sub_09f1d20(const void* channel, bool base)
{
    unsigned f = static_cast<const Channel*>(channel)->flags;
    unsigned n = 0;
    if (base || !(f & 8)) n += (f & 1) ? 1 : 4;
    if (base || !(f & 4)) n += (!base && (f & 16)) ? 2 : 3;
    if (base) n += 3;
    else if (!(f & 2)) {
        if (!(f & 32)) ++n;
        if (!(f & 64)) ++n;
        if (!(f & 128)) ++n;
    }
    return n * ((f & 256) ? 4 : 2);
}

// @func 0x009f1de0
uint32_t sub_09f1de0(const void* channel)
{
    return sub_09f1d20(channel,true) +
           static_cast<const Channel*>(channel)->count * sub_09f1d20(channel,false);
}

// @func 0x009f1e90
S* sub_09f1e90(S* out, unsigned f, const uint16_t* data, void*, const S* base)
{
    // Half values use a bias adjustment even for nonzero subnormals.
    auto next = [&]() {
        uint32_t v = *data++, bits;
        if (f & 256) bits = v | (uint32_t(*data++) << 16);
        else {
            unsigned mag = v & 0x7fff;
            bits = (v & 0x8000) << 16;
            if (mag) bits |= (mag << 13) + 0x38000000;
            if (mag > 0x7bff) bits |= 0x7f800000;
        }
        float value;
        __builtin_memcpy(&value,&bits,4);
        return value;
    };
    if (base && (f & 8)) out->m_rot = base->m_rot;
    else if (f & 1) {
        float angle = next();
        float x = sub_1085fb0(angle,1,0), z = sub_1085fb0(angle,0,0);
        out->m_rot = sub_0c6e230(_mm_set_ps(0,z,0,x),_mm_set_ps(0,0,1,0),true);
    } else {
        float x = next(), y = next(), z = next(), w = next();
        out->m_rot = _mm_set_ps(w,z,y,x);
    }
    auto q = out->m_rot.m;
    out->m_rot = q * UnkV_RsqrtNR(UnkV_Dot4(q,q));

    if (base && (f & 4)) out->m_trans = base->m_trans;
    else {
        float x = next(), y = base && (f & 16) ? base->m_trans.m[1] : next(), z = next();
        out->m_trans = _mm_set_ps(y,z,y,x);
    }
    if (base && (f & 2)) out->m_scale = base->m_scale;
    else {
        float x = base && (f & 32) ? base->m_scale.m[0] : next();
        float y = base && (f & 64) ? base->m_scale.m[1] : next();
        float z = base && (f & 128) ? base->m_scale.m[2] : next();
        out->m_scale = _mm_set_ps(y,z,y,x);
    }
    return out;
}

// @func 0x009f27d0
void sub_09f27d0(void* source, uint16_t index, X* out)
{
    const Channel* c = static_cast<Channel*>(source);
    uint32_t stride = sub_09f1d20(c,false);
    S base, sample;
    const S* result = sub_09f1e90(&base,c->flags,c->values,nullptr,nullptr);
    if (index && stride) {
        unsigned offset = sub_09f1d20(c,true) + stride * (index-1);
        result = sub_09f1e90(&sample,c->flags,c->values+offset/2,nullptr,&base);
    }
    *out = {result->m_scale,result->m_rot,result->m_trans};
}

// @func 0x009f2960
const void* sub_09f2960(const Anim* anim, uint32_t id)
{
    if (!anim) return nullptr;
    auto table = *(const Table* const*)((const char*)anim + 0x30);
    // Q14: Fetch the channel array alongside the IDs before searching.
    auto ids = table->ids;
    auto channels = table->channels;
    for (unsigned i=0; i<table->count; ++i)
        if (ids[i] == id) return channels[i];
    return nullptr;
}

// @func 0x009f29b0
void sub_09f29b0(S* out, const S* a, const S* b, bool skipScale)
{
    out->m_rot = UnkQ_Mul(a->m_rot.m,b->m_rot.m);
    out->m_trans = UnkQ_Rotate(a->m_rot.m,b->m_trans.m) + a->m_trans.m;
    out->m_scale = skipScale ? b->m_scale.m : a->m_scale.m * b->m_scale.m;
}

// @func 0x009f2aa0
void sub_09f2aa0(S* out, const S* a, const S* b, bool skipScale)
{
    out->m_rot = UnkQ_Mul(UnkQ_Conj(a->m_rot.m),b->m_rot.m);
    out->m_trans = UnkQ_InvRotate(a->m_rot.m,b->m_trans.m - a->m_trans.m);
    out->m_scale = skipScale ? b->m_scale.m : a->m_scale.m * UnkV_RecipNR(b->m_scale.m);
}

// @func 0x009f2bb0
void sub_09f2bb0(S* out, const S* a, const S* b, const V* t)
{
    out->m_rot = sub_0cd19b0(a->m_rot,b->m_rot,*t);
    out->m_trans = a->m_trans.m + (b->m_trans.m-a->m_trans.m)*t->m;
    out->m_scale = a->m_scale.m + (b->m_scale.m-a->m_scale.m)*t->m;
}

// @func 0x009f2c40
void sub_09f2c40(const Req* p, const void* source, S* out)
{
    constexpr uint32_t alignId = 0x76655cc5, cameraId = 0x306c3455;
    auto cut = (bool*)p->field_18;
    if (cut) *cut = false;
    auto anim = p->m_pAnim;
    auto name = *(const char* const*)anim;
    auto align = (const Channel*)sub_09f2960(anim,alignId);
    if (!align) {
        sub_0c84610(6);
        sub_0c84a70("No align channel in anim: %s\n",name);
        *out = identity();
        return;
    }
    float frame = uint16_t(align->count-1) * p->m_phase;
    float lo = __builtin_floorf(frame), hi = __builtin_ceilf(frame);
    V t = _mm_set1_ps(frame-lo);
    auto sample = [](const void* channel, float index) -> S {
        X x;
        sub_09f27d0(const_cast<void*>(channel),uint16_t(int(index)),&x);
        return {x.m_scale,x.m_rot,x.m_trans};
    };
    if (!g_1524d10[0x85]) {
        if (auto camera = sub_09f2960(anim,cameraId)) {
            float a = sample(camera,lo).m_scale.m[2], b = sample(camera,hi).m_scale.m[2];
            float value = a + (b-a)*t.m[0];
            if (value > 1e-5f && value < .99999f && __builtin_fabsf(a-b) > .4f) {
                if (!g_1524d10[0x86] || p->m_channel == cameraId) {
                    t = _mm_set1_ps(1);
                    if (cut) *cut = true;
                }
                // The second test uses the same sample on both sides at 0x9f30a0.
                if (b > 1e-5f && b < .99999f && __builtin_fabsf(b-b) > .4f) {
                    sub_0c84610(2);
                    sub_0c84640("CAMERA CUT DONE INCORRECTLY IN ANIMATION '%s' @ FRAME %0.2f -> %0.2f\n",name,lo,hi);
                }
            }
        }
    }
    S a = sample(align,lo), b = sample(align,hi);
    if (p->m_channel == alignId) sub_09f2bb0(out,&a,&b,&t);
    else {
        S x = sample(source,lo), y = sample(source,hi), ax, by, origin, world;
        sub_09f29b0(&ax,&a,&x,p->field_21);
        sub_09f29b0(&by,&b,&y,p->field_21);
        sub_09f2bb0(&world,&ax,&by,&t);
        sub_09f2bb0(&origin,&a,&b,&t);
        sub_09f2aa0(out,&origin,&world,p->field_21);
    }
    if (p->field_20) {
        out->m_trans.m[0] = -out->m_trans.m[0];
        out->m_rot.m[0] = -out->m_rot.m[0];
        out->m_rot.m[3] = -out->m_rot.m[3];
    }
}

// @func 0x009f3640
bool sub_09f3640(uint32_t skelId, const Req* p, S* out)
{
    auto anim = p->m_pAnim;
    auto channel = sub_09f2960(anim,p->m_channel);
    if (!channel) {
        *out = identity();
        return false;
    }
    sub_09f2c40(p,channel,out);
    auto src = *(uint32_t*)((char*)anim+0x40);
    if (skelId && skelId != src) {
        auto r = (const char*)sub_09d4130(src,skelId);
        if (r && !*(const uint16_t*)(r+0x22))
            out->m_trans.m *= _mm_set1_ps(*(const float*)(r+0x24));
    }
    return true;
}
