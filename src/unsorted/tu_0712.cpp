#include "unk/render.h"
#include "unk/mat33.h"
#include <string.h>

// Feature debug drawing and visibility filters. The retail image retains
// the mask, transforms and culling tests but several draw paths are just ret.
struct Options712 {
    uint8_t bytes[18];
    uint8_t pad[2];
    uint32_t mask,fields[3];
};
struct Shape712 {
    uint8_t rgba[4];
    uint32_t mask;
    Unk_Vec3 points[3];
};
static Options712 g_1620234;

// @func 0x006ea8a0
void sub_06ea8a0(Options712* options) {
    memset(options->bytes,0,18);
    memset(&options->mask,0,16);
    options->bytes[13]=1;
    options->bytes[9]=1;
    options->bytes[16]=1;
}

// @func 0x006ea8c0
void sub_06ea8c0(Options712* options) {
    uint32_t bits=options->bytes[9];
    for (int i=1;i<9;++i) if (options->bytes[9+i]) bits|=1u<<i;
    options->mask=bits;
}
using Camera712=Unk_RenderCamera;
using Point712=Unk_Vec3;

// @func 0x006ea950
bool sub_06ea950(const Point712* a,const Point712* b,const Camera712* camera) {
    Unk_Vec4f start={{a->x,a->y,a->z,a->y}},end={{b->x,b->y,b->z,b->y}};
    return sub_0aaab90(camera,&start,&end);
}

// @func 0x006ea9c0
void sub_06ea9c0() {}

// @func 0x006ea9d0
void sub_06ea9d0() {}

// @func 0x006ea9e0
void sub_06ea9e0() {}
// Retail 0xbaa550 is a ret. The third register contains normalized RGBA.
void draw712(void*,void*,void*) __asm__("_Z11sub_0baa550PvS_");

// @func 0x006ea9f0
void sub_06ea9f0(const Shape712* shape,void* context) {
    Unk_Vec4f sphere,rgba;
    memcpy(&sphere,shape->points,16);
    for (int i=0;i<4;++i) rgba.m[i]=shape->rgba[i]/255.f;
    draw712(context,&sphere,&rgba);
}

// @func 0x006eaa40
void sub_06eaa40() {}
static bool sphere712(const Shape712* s,const Camera712* c,uint32_t mask,int kind) {
    if (s->mask && !(s->mask&mask)) return false;
    Unk_Vec4f bounds;
    memcpy(&bounds,s->points,16);
    if (!kind) bounds.m[3]=1;
    if (!sub_0aaa8a0(c,&bounds)) return false;
    auto d=UnkR_Load(bounds)-UnkR_Load(c->m_230);
    float n=d[0]*d[0]+d[1]*d[1]+d[2]*d[2];
    float distance=0;
    if (n>=1.17549435e-38f) {
        float inv=_mm_rsqrt_ss(_mm_set_ss(n))[0];
        distance=n*(inv+inv*.5f*(1-inv*inv*n));
    }
    return distance<(kind==1?bounds.m[3]+60:kind==2?30:20);
}

// @func 0x006eaa50
bool sub_06eaa50(const Shape712* s,const Camera712* c,uint32_t mask) {
    return sphere712(s,c,mask,0);
}

// @func 0x006eab50
bool sub_06eab50(const Shape712* s,const Camera712* c,uint32_t mask) {
    return (!s->mask || (s->mask&mask)) && sub_06ea950(s->points,s->points+1,c);
}

// @func 0x006eabd0
bool sub_06eabd0(const Shape712* s,const Camera712* c,uint32_t mask) {
    if (s->mask && !(s->mask&mask)) return false;
    auto p=s->points;
    return sub_06ea950(p,p+1,c) || sub_06ea950(p+1,p+2,c) || sub_06ea950(p+2,p,c);
}

// @func 0x006ead20
bool sub_06ead20(const Shape712* s,const Camera712* c,uint32_t mask) {
    return sphere712(s,c,mask,1);
}

// @func 0x006eae10
bool sub_06eae10(const Shape712* s,const Camera712* c,uint32_t mask) {
    return sphere712(s,c,mask,2);
}

// @func 0x006eaf00
void sub_06eaf00(void*,const Unk_Mat34&) {}

// @func 0x006eaf10
void sub_06eaf10(Shape712* shape,const Unk_Mat34& m) {
    for (int i=0;i<1;++i) shape->points[i]=sub_0c6f540(m,shape->points[i]);
}

// @func 0x006eaf40
void sub_06eaf40(Shape712* shape,const Unk_Mat34& m) {
    for (int i=0;i<2;++i) shape->points[i]=sub_0c6f540(m,shape->points[i]);
}

// @func 0x006eaf80
void sub_06eaf80(Shape712* shape,const Unk_Mat34& m) {
    for (int i=0;i<3;++i) shape->points[i]=sub_0c6f540(m,shape->points[i]);
}

// @func 0x006eafe0
void sub_06eafe0(Shape712* shape,const Unk_Mat34& m) {
    for (int i=0;i<1;++i) shape->points[i]=sub_0c6f540(m,shape->points[i]);
}

// @func 0x006eb010
void sub_06eb010(Shape712* shape,const Unk_Mat34& m) {
    for (int i=0;i<1;++i) shape->points[i]=sub_0c6f540(m,shape->points[i]);
}

// @func 0x006eb040
void sub_06eb040() {}

// @func 0x006eb050
void sub_06eb050() {}

// @func 0x006eb060
void sub_06eb060() {}

// @func 0x006eb070
void sub_06eb070() {}

// @func 0x006eb080
void sub_06eb080() { sub_06ea8a0(&g_1620234); }
