// TU 1010, 0x983610..0x985ae9 (12 functions), reconstructed by pending7. Path unresolved.
#include "unk/nd-tu-statics.h"
// @func 0x00983610 sym=_ZL11sub_0983610PcmPKcz
// @func 0x009836d0 sym=_ZL11sub_09836d0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0983610, sub_09836d0)

#include "unk/nd-format-values.h"
using namespace Format1010;

// @func 0x009837f0
const char* sub_09837f0(const Unk_Vec4* v,int flags) {
    Buffer b(flags);
    if (!b.base) return nullptr;
    b.append("[");
    b.components((const float*)v,3);
    if (flags&1) b.append(" (%s)",b.number(UnkV_SafeSqrt(UnkV_Dot3(v->m,v->m))[0]));
    b.append("]");
    return b.base;
}

// @func 0x00983ad0
const char* sub_0983ad0(const Unk_Vec4* v,int flags) {
    Buffer b(flags);
    if (!b.base) return nullptr;
    b.append("[");
    b.components((const float*)v,3);
    b.append("]");
    return b.base;
}

// @func 0x00983ce0
const char* sub_0983ce0(const Unk_Vec4* q,int flags) {
    Buffer b(flags);
    if (!b.base) return nullptr;
    if (flags&32) {
        float euler[3];
        sub_0cd17e0(q,euler,euler+1,euler+2,0);
        if (flags&64) for (float& a:euler) a*=57.29578f;
        b.append("EA:[");
        b.components(euler,3);
    } else {
        b.append("[");
        b.components((const float*)q,4,true);
        if (flags&1) {
            __m128 s=q->m*q->m;
            __m128 pair=s+_mm_permute_ps(s,0x39);
            float norm=pair[0]+pair[2];
            b.append(" (%s)",norm>0 ? b.number(norm) : "invalid");
        }
    }
    b.append("]");
    return b.base;
}

// @func 0x00984190
const char* sub_0984190(const Locator* loc,int flags) {
    Buffer b(flags);
    if (!b.base) return nullptr;
    b.append("{ t:[");
    b.locator(*loc);
    return b.base;
}

// @func 0x00984500
const char* sub_0984500(BoundFrame* frame,int flags) {
    Buffer b(flags);
    if (!b.base) return nullptr;
    Locator pose=frame->GetLocatorWs();
    const char* name="WS";
    if (auto body=frame->m_handle.ToBody()) {
        if (auto owner=sub_0a6c2d0(body))
            name=((const char*(*)(Process*))(*(void***)owner)[6])(owner);
    }
    b.append("{ %s t:[",name);
    b.locator(pose);
    return b.base;
}

// @func 0x00984930
const char* sub_0984930(const Unk_Vec4* rows,int flags) {
    Buffer b(flags,384);
    if (!b.base) return nullptr;
    for (int row=0;row<4;++row) {
        b.append("%s|",flags&8 ? "    " : "");
        auto v=rows[row].m;
        b.append(" %s ",b.number(v[0]));
        for (int j=1;j<((flags&16) ? 3 : 4);++j) b.append("%s ",b.number(v[j]));
        b.append("|");
        b.append(flags&8 ? "\n" : "  ");
    }
    return b.base;
}

// @func 0x00984be0
const char* sub_0984be0(const Unk_Aabb* box,int flags) {
    Buffer b(flags);
    if (!b.base) return nullptr;
    if (flags&128) {
        __m128 center=(box->min.m+box->max.m)*_mm_set1_ps(.5f);
        __m128 extents=box->max.m-box->min.m;
        b.append("{ center:[");
        b.components((const float*)&center,3);
        b.append("] extents:[");
        b.components((const float*)&extents,3);
    } else {
        b.append("{ min:[");
        b.components((const float*)&box->min,3);
        b.append("] max:[");
        b.components((const float*)&box->max,3);
    }
    b.append("] }");
    return b.base;
}

// @func 0x00985270
const char* sub_0985270(const float* plane,int flags) {
    Buffer b(flags);
    if (!b.base) return nullptr;
    b.append("[");
    for (int i=0;i<3;++i) b.append("%s ",b.number(plane[i]));
    b.append("@ %s",b.number(plane[3]));
    b.append("]");
    return b.base;
}

// @func 0x009854f0
const char* sub_09854f0(const float* v,int flags) {
    Buffer b(flags);
    if (!b.base) return nullptr;
    b.append("[");
    b.components(v,3);
    if (flags&1) b.append(" (%s)",b.number(__builtin_sqrtf(v[0]*v[0]+v[1]*v[1]+v[2]*v[2])));
    b.append("]");
    return b.base;
}

// @func 0x00985790
const char* sub_0985790(const float* v,int flags) {
    Buffer b(flags);
    if (!b.base) return nullptr;
    b.append("[");
    for (int i=0;i<3;++i) b.append("%s ",b.number(v[i]));
    if (!(flags&256)) b.append("%s",b.number(v[3]));
    if (flags&1) {
        __m128 vec=_mm_loadu_ps(v),s=vec*vec;
        __m128 pair=s+_mm_permute_ps(s,0x39);
        b.append(" (%s)",b.number(UnkV_SafeSqrt(pair+_mm_permute_ps(pair,0x4e))[0]));
    }
    b.append("]");
    return b.base;
}
