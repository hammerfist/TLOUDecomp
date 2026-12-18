#include "unk/game-object.h"
#include "unk/assert.h"
namespace {
const char file694[]=".\\ndlib/util/bitmap-2d.h";
static int cell694(const Unk_Vec4* origin,float width,const Unk_Vec4* point,int& x,int& z) {
    auto grid=_mm_mul_ps(_mm_sub_ps(point->m,origin->m),UnkV_RecipNR(_mm_set1_ps(width)));
    grid=_mm_floor_ps(grid);
    x=_mm_cvttss_si32(grid);
    z=_mm_cvttss_si32(UnkV_Splat2(grid));
    if((unsigned)(x|z)>127) return -1;
    RECON_ASSERT((unsigned)x<128,"iX >= 0 && iX < kXDim",file694,"GetCellIndex",0xd4);
    RECON_ASSERT((unsigned)z<128,"iZ >= 0 && iZ < kZDim",file694,"GetCellIndex",0xd5);
    return z*128+x;
}
static bool bit694(const void* grid,U32 index) {
    RECON_ASSERT(index<16384,"i<kMaxBits",file694,"IsBitSet",0x1ad);
    return (((const U64*)grid)[index/64]&(0x8000000000000000ull>>(index&63)))!=0;
}
}

// @func 0x006d27e0
bool sub_06d27e0(const Unk_Vec4* origin,const void* grid,float width,const Unk_Vec4* pos,bool* value) {
    if(!grid) return false;
    int x,z;
    int i=cell694(origin,width,pos,x,z);
    if(i<0) return false;
    *value=bit694(grid,i);
    return true;
}

// @func 0x006d2940
bool sub_06d2940(const Unk_Vec4* origin,const void* grid,float width,const Unk_Vec4* pos) {
    int x,z;
    int i=cell694(origin,width,pos,x,z);
    if(i<0 || width==0) return true;
    for(int dz=-1;dz<=1;dz++) for(int dx=-1;dx<=1;dx++) {
        if((unsigned)(x+dx)>127 || (unsigned)(z+dz)>127 || !(dx||dz)) continue;
        if(bit694(grid,i+dz*128+dx)) return true;
    }
    return false;
}

// @func 0x006d2b70
void sub_06d2b70(void*,Character* p) {
    auto vt=*(void***)p;
    ((float(*)(Character*,int))vt[0x9e0/8])(p,0);
    // Q14: the result goes to a named local; a discarded temporary loads the slot before the call.
    Unk_Vec4 unused=((Unk_Vec4(*)(Character*,int))(*(void***)p)[0x9d8/8])(p,0);
    (void)unused;
}
