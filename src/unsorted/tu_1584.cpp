#include "unk/simd-vec.h"
#include <math.h>


// @func 0x00cd1060
void sub_0cd1060(Unk_Vec4* out,const Unk_Mat44& m) {
    float a[3][4];
    for(int i=0;i<3;i++) _mm_storeu_ps(a[i],m.row[i].m);
    float trace=a[0][0]+a[1][1]+a[2][2];
    float q[4]={};
    if(trace>0) {
        float s=sqrtf(1+trace);
        q[3]=0.5f*s;
        s=0.5f/s;
        q[0]=(a[1][2]-a[2][1])*s;
        q[1]=(a[2][0]-a[0][2])*s;
        q[2]=(a[0][1]-a[1][0])*s;
    } else {
        int i=a[0][0]<a[1][1]?1:0;
        if(a[i][i]<a[2][2]) i=2;
        int j=(i+1)%3,k=(i+2)%3;
        float s=sqrtf(a[i][i]-(a[j][j]+a[k][k])+1);
        q[i]=s*0.5f;
        if(s!=0) s=0.5f/s;
        q[3]=(a[j][k]-a[k][j])*s;
        q[j]=(a[i][j]+a[j][i])*s;
        q[k]=(a[i][k]+a[k][i])*s;
    }
    out->m=_mm_loadu_ps(q);
}
static Unk_Mat44 compose1584(const Unk_Mat44& a,const Unk_Mat44& b) {
    Unk_Mat44 m;
    for(int i=0;i<4;i++) {
        auto row=a.row[i].m;
        auto sum=_mm_add_ps(_mm_mul_ps(UnkV_Splat0(row),b.row[0].m),_mm_mul_ps(UnkV_Splat1(row),b.row[1].m));
        sum=_mm_add_ps(_mm_mul_ps(UnkV_Splat2(row),b.row[2].m),sum);
        m.row[i].m=_mm_add_ps(_mm_mul_ps(UnkV_Splat3(row),b.row[3].m),sum);
    }
    return m;
}

// @func 0x00cd1360
Unk_Vec4 sub_0cd1360(float x,float y,float z,int order) {
    // Per-axis matrix slots from 0x11a7610, 0x11a7640, 0x11a7670.
    static const int slot[][3]={{0,1,2},{2,0,1},{1,2,0},{0,2,1},{1,0,2},{2,1,0}};
    if((unsigned)order>5) order=0;
    Unk_Mat44 rotations[3];
    float angles[]={x,y,z};
    for(int i=0;i<3;i++) {
        int j=(i+1)%3,k=(i+2)%3;
        float rows[4][4]={};
        rows[3][3]=rows[i][i]=1;
        rows[j][j]=rows[k][k]=cosf(angles[i]);
        rows[j][k]=sinf(angles[i]);
        rows[k][j]=-rows[j][k];
        for(int r=0;r<4;r++) rotations[slot[order][i]].row[r].m=_mm_loadu_ps(rows[r]);
    }
    auto m=compose1584(compose1584(rotations[0],rotations[1]),rotations[2]);
    Unk_Vec4 q;
    sub_0cd1060(&q,m);
    return q;
}

// @func 0x00cd17e0
void sub_0cd17e0(const void* pQuat,float* pX,float* pY,float* pZ,int order) {
    // Sign and selection masks at 0x11a7530..0x11a75ef.
    static const int sign[][3]={{1,-1,1},{1,1,-1},{-1,1,1},{-1,-1,1},{1,-1,-1},{-1,1,-1}};
    static const int index[][3]={{1,0,2},{1,2,0},{0,1,2},{1,2,0},{0,1,2},{1,0,2}};
    if((unsigned)order>5) order=0;
    auto q=(const float*)pQuat;
    float x=q[0],y=q[1],z=q[2],w=q[3];
    float xx=x*x,yy=y*y,zz=z*z,ww=w*w;
    float a=(xx-yy)+(ww-zz), b=(yy-xx)+(ww-zz), c=(-xx-yy)+(zz+ww);
    auto s=sign[order];
    float u=2*(w*x+s[0]*y*z),v=2*(w*y+s[1]*x*z),t=2*(w*z+s[2]*x*y);
    float result[3];
    if(order==0 || order==5) {
        result[0]=asinf(v);
        result[1]=atan2f(u,c);
        result[2]=atan2f(t,a);
    } else if(order==1 || order==3) {
        result[0]=asinf(t);
        result[1]=atan2f(u,b);
        result[2]=atan2f(v,a);
    } else {
        result[0]=asinf(u);
        result[1]=atan2f(v,c);
        result[2]=atan2f(t,b);
    }
    *pX=result[index[order][0]];
    *pY=result[index[order][1]];
    *pZ=result[index[order][2]];
}

// @func 0x00cd19b0
Unk_Vec4 sub_0cd19b0(const Unk_Vec4& a,const Unk_Vec4& b,const Unk_Vec4& t) {
    float dot=_mm_cvtss_f32(UnkV_Dot4(a.m,b.m));
    auto end=b.m;
    if(dot<0) { end=_mm_sub_ps(_mm_setzero_ps(),end); dot=-dot; }
    float right=_mm_cvtss_f32(t.m),left=1-right;
    if(dot<0.999f) {
        float angle=acosf(dot);
        float denom=1/sinf(angle);
        left=sinf(left*angle)*denom;
        right=sinf(right*angle)*denom;
    }
    return _mm_add_ps(_mm_mul_ps(a.m,_mm_set1_ps(left)),_mm_mul_ps(end,_mm_set1_ps(right)));
}

// @func 0x00cd1ad0
Unk_Vec4 sub_0cd1ad0(const Unk_Vec4& from,const Unk_Vec4& to) {
    auto a=from.m,b=to.m;
    auto cross=_mm_sub_ps(_mm_mul_ps(a,_mm_permute_ps(b,9)),_mm_mul_ps(_mm_permute_ps(a,9),b));
    auto axis=_mm_permute_ps(cross,0xc9);
    float n=_mm_cvtss_f32(UnkV_Dot3(axis,axis));
    bool opposed=_mm_movemask_ps(UnkV_Dot3(a,b))!=0;
    float angle;
    if(n<=1.e-30f) {
        float f[4]; _mm_storeu_ps(f,a);
        axis=fabsf(f[0])>fabsf(f[1])?_mm_setr_ps(f[2],0,-f[0],0):_mm_setr_ps(0,f[2],-f[1],0);
        axis=_mm_mul_ps(axis,UnkV_RsqrtNR(UnkV_Dot3(axis,axis)));
        angle=opposed?3.14159274f:0;
    } else {
        float len=sqrtf(n);
        axis=_mm_mul_ps(axis,UnkV_RecipNR(_mm_set1_ps(len)));
        float scale=sqrtf(_mm_cvtss_f32(_mm_mul_ps(UnkV_Dot3(a,a),UnkV_Dot3(b,b))));
        float ratio=len/scale;
        angle=asinf(ratio>1?1:ratio);
        if(opposed) angle=3.14159274f-angle;
    }
    float half=angle*0.5f;
    auto q=_mm_blend_ps(_mm_mul_ps(axis,_mm_set1_ps(sinf(half))),_mm_set1_ps(cosf(half)),8);
    return _mm_mul_ps(q,UnkV_RsqrtNR(UnkV_Dot4(q,q)));
}
