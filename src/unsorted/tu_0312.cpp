// Original path absent. game/anim from string-content
// TU 312, 0x02779a0..0x0277ea7, 6 pending functions. Reconstructed by pending9.
// INFERRED field roles, external prototypes and class layouts unless noted.
#include "unk/anim-angle-bounds.h"

static float limit312(float v,float low,float high) {
    v=high<v?high:v;
    return low>v?low:v;
}

// @func 0x002779a0
Unk_Vec2 sub_02779a0(const Bounds312& b,const Unk_Vec2& a) {
    float x=a.x;
    // Q14: distance tests written with the wrapped distance first, the order the original pairs them in.
    if (b.left>a.x && fabsf(b.right-(a.x+360))<fabsf(b.left-a.x)) x=b.right-1;
    if (a.x>b.right && fabsf(b.left-(a.x-360))<fabsf(b.right-a.x)) x=b.left+1;
    return sub_0c754c0(limit312(x,b.left+1,b.right-1),limit312(a.y,b.bottom+1,b.top-1));
}

// @func 0x00277a60
Unk_Vec2 sub_0277a60(const Bounds312& b,const Unk_Vec4& dir) {
    return sub_02779a0(b,sub_0c754e0(dir));
}

// @func 0x00277b30
Unk_Vec2 sub_0277b30(const Bounds312& b,const Unk_Vec2& from,const Unk_Vec2& to) {
    auto a=sub_02779a0(b,from);
    auto c=sub_02779a0(b,to);
    if (fabsf(a.x-c.x)>180)
        return sub_0c754c0(a.x<(b.left+b.right)*.5f?b.left+1:b.right-1,c.y);
    return c;
}

// @func 0x00277d30
Unk_Vec2 sub_0277d30(const Bounds312& b,const Unk_Vec4& from,const Unk_Vec4& to) {
    auto a=sub_0c754e0(from);
    return sub_0277b30(b,a,sub_0c754e0(to));
}

// @func 0x00277d80
Unk_Vec4 sub_0277d80(const Bounds312& b,const Unk_Vec4& dir) {
    return sub_0c755d0(sub_02779a0(b,sub_0c754e0(dir)));   // Q14: same as sub_0277a60(b,dir), which the original inlines here
}

// @func 0x00277e70
bool sub_0277e70(const Bounds312& b,const Unk_Vec2& a) {
    return a.x>=b.left && a.x<=b.right && a.y>=b.bottom && a.y<=b.top;
}
