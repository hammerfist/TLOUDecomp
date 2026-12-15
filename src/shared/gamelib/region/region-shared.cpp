#include "unk/region.h"
#include "unk/bound-frame.h"
#include "unk/assert.h"
#include <math.h>
#include <float.h>
void sub_0c84610(uint32_t);
void sub_0c84640(const char*,...);
using Node=Unk_RegionShapeNode;
using Vec=Unk_Vec4;


// @func 0x008046f0
Unk_Region* sub_08046f0(Unk_Region* region) {
    auto link=&region->m_pShapes;
    for (auto shape=*link;shape;shape=shape->m_pNext) {
        // The original passes no expression text (NULL), only the formatted message.
        RECON_ASSERTF(shape->m_type<4,nullptr,
                      "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/region/region-shared.cpp",
                      "GetRegionLs",0x2c,"Invalid region piece type %d!",shape->m_type);
        *link=shape;
        link=&shape->m_pNext;
    }
    return region;
}
static float dot3(__m128 a,__m128 b) {
    auto p=a*b;
    return p[0]+p[1]+p[2];
}
static float length3(__m128 a) {
    return sqrtf(dot3(a,a));
}
static __m128 closestFace(Node& face,__m128 p) {
    auto normal=face.m_plane.m;
    auto projected=p-normal*_mm_set1_ps(dot3(p-face.m_pos.m,normal));
    auto local=UnkQ_Rotate(face.m_matRot.m,projected)+face.m_matPos.m;
    for (int i=0;i<4;++i) {
        auto a=face.m_corners[(i+3)&3];
        auto b=face.m_corners[i];
        float x=b[0]-a[0],y=b[1]-a[1];
        float dx=local[0]-a[0],dy=local[1]-a[1];
        if (dx*y-dy*x<=0) continue;
        float len=sqrtf(x*x+y*y);
        if (len>1.08420217e-19f) { x/=len; y/=len; }
        float t=dx*x+dy*y;
        t=t<0?0:(t>len?len:t);
        auto edge=_mm_set_ps(0,0,a[1]+y*t,a[0]+x*t);
        return UnkQ_Rotate(face.m_rot.m,edge)+face.m_pos.m;
    }
    return projected;
}

// @func 0x008047b0
bool sub_08047b0(Unk_Region* region,const Vec* local,bool* flag,Vec* out,float radius) {
    auto p=local->m;
    auto first=region->m_pShapes;
    if (flag) *flag=false;
    if (!out) {
        auto bound=first->m_pSphere->m;
        float r=bound[3]+radius;
        if (!(dot3(p-bound,p-bound)<r*r)) return false;
    }
    float best=FLT_MAX;
    for (auto shape=first;shape;shape=shape->m_pNext) {
        if (shape->m_type==0) {
            auto center=shape->m_center.m;
            auto delta=p-center;
            float distance=length3(delta);
            if (flag && distance<=center[3]-radius) *flag=true;
            if (distance<=center[3]+radius) return true;
            if (out && distance<best)
                out->m=center+delta*_mm_set1_ps(center[3]/distance);
        } else if (shape->m_type==1) {
            float maxDist=-FLT_MAX;
            Node* face=nullptr;
            auto nodes=Unk_RegionNodes(shape);
            for (int i=0;i<shape->m_numNodes;++i) {
                auto plane=nodes[i].m_plane.m;
                float distance=dot3(plane,p)+plane[3];
                if (maxDist<distance) { maxDist=distance; face=nodes+i; }
            }
            if (flag && maxDist<=-radius) *flag=true;
            if (radius>maxDist) return true;
            if (out && maxDist<best && face) {
                best=maxDist;
                out->m=closestFace(*face,p);
            }
        } else if (shape->m_type==3) {
            auto axis=UnkQ_Rotate(shape->m_rot.m,_mm_set_ps(0,0,1,0));
            auto delta=p-shape->m_center.m;
            float h=dot3(axis,delta),r=shape->m_radius,height=shape->m_height;
            float radial=length3(delta-axis*_mm_set1_ps(h));
            if (out) {
                sub_0c84610(2);
                sub_0c84640("I've not yet implemented the check for closest point on a cylinder region!");
            }
            if (flag) *flag=radial<=r-radius && h>=radius-r && h<=r+height-radius;
            if ((radial<=r+radius && h>=-radius && h<=height+radius) ||
                length3(delta)<=r+radius || length3(delta-axis*_mm_set1_ps(height))<=r+radius)
                return true;
        }
    }
    return false;
}
