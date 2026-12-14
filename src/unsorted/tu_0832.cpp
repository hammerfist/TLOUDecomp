#include "unk/startup.h"
#include "unk/process.h"
#include "unk/level.h"
#include "unk/region.h"
#include "unk/bound-frame.h"
#include <string.h>

// Region queries and per-level caches. Inferred cell layout at Level+0x1a8.
using Region=Unk_Region;
using Vec=Unk_Vec4;
using Entry=Unk_ParamEntry;
struct RegionList832 { Region** entries; int count; };
struct Kind832 { U32 id; U32 pad; RegionList832* regions; };
struct Kinds832 { Kind832* entries; int count; };
struct Cell832 { U32 fixed,moving; Region** regions; Vec* spheres; };
struct Grid832 {
    Vec base,scale;
    U32 x,y,z,pad;
    U32 size() const { return x*y*z; }
};
void* sub_0c810b0(size_t,U32);
template<class T> static inline T& at(void* p,int offset) {
    return *(T*)((U8*)p+offset);
}
static U32 levelCount() { return at<U32>(g_1524a70.field_48,0x68); }
static Level* levelAt(U32 i) { return at<Level**>(g_1524a70.field_48,0x70)[i]; }
static const RegionList832* regionsAt(U32 i,const Vec* pos,U32 kind) {
    return (const RegionList832*)sub_0799dd0(levelAt(i),pos,kind);
}
static bool inside(Region* r,const Vec* pos,float radius) {
    return sub_0807b90(r,pos,nullptr,false,false,nullptr,radius);
}

// @func 0x007ff220
void sub_07ff220() {}

// @func 0x007ff230
void sub_07ff230(void* p,Level* level) {
    for (Region** r=(Region**)p+1;*r;++r) sub_0805a60(*r,level);
}

// @func 0x007ff270
void sub_07ff270(void* p,Level*) {
    for (Region** r=(Region**)p+1;*r;++r) sub_0805a20(*r);
}
static Kind832* findKind(Kinds832* cell,U32 id) {
    int lo=0,hi=cell->count;
    while (lo<hi) {
        int mid=lo+(hi-lo)/2;
        if (cell->entries[mid].id<id) lo=mid+1;
        else hi=mid;
    }
    return lo<cell->count && cell->entries[lo].id==id ? cell->entries+lo : nullptr;
}
static void cacheSphere(Cell832& cell,U32 i) {
    Region* r=cell.regions[i];
    Locator inverse(_mm_setzero_ps(),_mm_set_ps(1,0,0,0));
    if (sub_0805990(r,&inverse)) {
        auto sphere=r->m_pShapes->m_pSphere->m;
        auto center=UnkQ_Rotate(inverse.m_rot.m,sphere)+inverse.m_pos.m;
        cell.spheres[i].m=_mm_blend_ps(center,sphere,8);
    } else cell.spheres[i].m=_mm_set_ps(0,1e38f,1e38f,1e38f);
}
static bool cacheable(Region* r) {
    if (!(r->m_flags&2)) return false;
    for (int i=0;i<r->m_numTags;++i) {
        U32 key=r->m_pTags[i].m_key;
        if (key==0xe601ddf1 || key==0x36cca78a || key==0x12b1cfdb) return true;
    }
    return false;
}

// @func 0x007ff2b0
U64 sub_07ff2b0(Level* level) {
    auto grid=*at<Grid832**>(level,0x1a0);
    auto source=(Kinds832**)(grid+1);
    U32 n=grid->size();
    U32 first=0;
    while (first<n && !findKind(source[first],0x794b37d3)) ++first;
    if (first==n) return 0;
    auto copy=(Grid832*)sub_0c810b0(sizeof(Grid832)+(n+1)*sizeof(Cell832),16);
    memcpy(copy,grid,0x2c);
    auto cells=(Cell832*)(copy+1);
    for (U32 i=0;i<=n;++i) {
        Cell832& cell=cells[i];
        cell={};
        auto kind=findKind(source[i],0x794b37d3);
        if (!kind || !kind->regions) continue;
        auto list=kind->regions;
        for (int j=0;j<list->count;++j) {
            Region* r=list->entries[j];
            if (cacheable(r)) ++(r->m_pSpawner?cell.moving:cell.fixed);
        }
        U32 count=cell.fixed+cell.moving;
        if (!count) continue;
        cell.regions=(Region**)sub_0c810b0(count*sizeof(Region*),16);
        U32 a=0,b=cell.fixed;
        for (int j=0;j<list->count;++j) {
            Region* r=list->entries[j];
            if (cacheable(r)) cell.regions[r->m_pSpawner?b++:a++]=r;
        }
        cell.spheres=(Vec*)sub_0c810b0(count*sizeof(Vec),16);
        for (U32 j=0;j<count;++j) cacheSphere(cell,j);
    }
    return (U64)copy;
}

// @func 0x007ff760
int sub_07ff760(void*,const Entry** out,int max,const Vec* pos,U32 kind,U32 key,float radius) {
    int n=0;
    for (U32 i=0,total=levelCount();i<total;++i) {
        auto list=regionsAt(i,pos,kind);
        for (int j=0;j<list->count;++j) {
            Region* r=list->entries[j];
            if (!sub_0806410(r,key) || !inside(r,pos,radius)) continue;
            n+=sub_0806470(r,out+n,max-n,key);
            if (n==max) return n;
        }
    }
    return n;
}

// @func 0x007ff8a0
int sub_07ff8a0(void*,const Entry** out,int max,const Vec* pos,U32 kind,float radius) {
    int n=0;
    for (U32 i=0,total=levelCount();i<total;++i) {
        auto list=regionsAt(i,pos,kind);
        for (int j=0;j<list->count;++j) {
            Region* r=list->entries[j];
            if (!inside(r,pos,radius)) continue;
            for (int k=0;k<r->m_numTags && n<max;++k) out[n++]=r->m_pTags+k;
            if (n>=max) return n;
        }
    }
    return n;
}

// @func 0x007ffa00
int sub_07ffa00(void*,const Entry** out,int max,U32 key) {
    int n=0;
    for (U32 i=0,total=levelCount();i<total;++i) {
        Region** regions=at<Region**>(levelAt(i),0x1a0);
        for (int j=1;regions[j];++j) {
            if (!sub_0806410(regions[j],key)) continue;
            n+=sub_0806470(regions[j],out+n,max-n,key);
            if (n==max) return n;
        }
    }
    return n;
}

// @func 0x007ffb10
const Unk_ScriptLambda* sub_07ffb10(void*,const Vec* pos,U32 kind,U32 key,float radius) {
    for (U32 i=0,total=levelCount();i<total;++i) {
        auto list=regionsAt(i,pos,kind);
        for (int j=0;j<list->count;++j) {
            auto r=list->entries[j];
            auto script=sub_0806ee0(r,key);
            if (script && inside(r,pos,radius)) return script;
        }
    }
    return nullptr;
}

// @func 0x007ffc20
void sub_07ffc20() {
    for (U32 i=0,total=levelCount();i<total;++i) {
        auto level=levelAt(i);
        auto grid=at<Grid832*>(level,0x1a8);
        if (!grid) continue;
        if (at<int>(level,0x1b0)) {
            Unk_c6acc0_out job;
            sub_0c6acc0(&job);
        }
        auto cells=(Cell832*)(grid+1);
        for (U32 j=0;j<=grid->size();++j) {
            auto& cell=cells[j];
            for (U32 k=cell.fixed;k<cell.fixed+cell.moving;++k) cacheSphere(cell,k);
        }
    }
}
// Each of the following debug hooks consists of a single ret.

// @func 0x008045d0
void sub_08045d0(void*,bool(*)(Region*),void*) {}

// @func 0x008045e0
void sub_08045e0(U8*,const Vec*,float,U32) {}

// @func 0x008045f0
void sub_08045f0() {}

// @func 0x00804600
void sub_0804600(void*,const float*) {}

// @func 0x00804610
bool sub_0804610(void*,StringId32 kind,const Vec* pos,StringId32 id,const void*,float radius) {
    for (U32 i=0,total=levelCount();i<total;++i) {
        auto list=regionsAt(i,pos,kind);
        for (int j=0;j<list->count;++j) {
            Region* r=list->entries[j];
            if (r->m_nameId==id && inside(r,pos,radius)) return true;
        }
    }
    return false;
}

// @func 0x008046e0
void sub_08046e0() {}
#include "unk/msg.h"
#include "unk/assert.h"
#include <math.h>
void sub_07a38a0(Entry*,const Entry*,int);
const void* sub_0bc4d50(U32,U32,const void*);
void* sub_0c81270(uint64_t,const Unk_AllocContext*,uint32_t);
static float unit832(float v) { return v<0?0:(v>1?1:v); }
static float dot832(__m128 a,__m128 b) {
    auto x=a*b;
    return x[0]+x[1]+x[2];
}
static float len832(__m128 v) { return sqrtf(dot832(v,v)); }
static float exponent832(Region* r) {
    auto p=sub_0806780(r);
    return p ? (*(float(***)(Process*))p)[0x668/8](p):0;
}
static void* sound832(U32 key) {
    return (void*)sub_0bc4d50(key,at<U32>(g_1524a70.field_00,0x2f84),nullptr);
}
static float nodeZ832(Unk_RegionShapeNode* n,__m128 p) {
    return (UnkQ_Rotate(n->m_matRot.m,p)+n->m_matPos.m)[2];
}
static bool soundShape832(Region* r,__m128 p,float width,float& blend) {
    for (auto s=r->m_pShapes;s;s=s->m_pNext) {
        auto d=p-s->m_center.m;
        if (s->m_type==0 && len832(d)<=s->m_center.m[3]) return true;
        if (s->m_type==1) {
            auto nodes=Unk_RegionNodes(s);
            int i=0;
            while (i<s->m_numNodes && nodeZ832(nodes+i,p)<=0) ++i;
            if (i==s->m_numNodes) return true;
        }
        if (s->m_type!=3) continue;
        auto local=UnkQ_Rotate(UnkQ_Conj(s->m_rot.m),d);
        float x=local[0],y=local[1],z=local[2],radius=s->m_radius;
        float radial=sqrtf(x*x+z*z);
        float depth=radius-radial;
        if (y<0 || y>s->m_height || radial>radius) {
            if (len832(d)<=radius) depth=radius-len832(d);
            else {
                y-=s->m_height;
                float dist=sqrtf(x*x+y*y+z*z);
                if (dist>radius) continue;
                depth=radius-dist;
            }
        }
        float extent=0.5f*(width<radius*2?width:radius*2);
        float dx=fabsf(x)-extent;
        if (dx<0) dx=0;
        float distance=sqrtf(z*z+dx*dx+y*y);
        float fraction=depth+distance==0 ? 1:depth/(depth+distance);
        blend=unit832(z<0?fraction*.5f:1-fraction*.5f);
        return true;
    }
    return false;
}
static Cell832& soundCell832(Level* level,Grid832* grid,const Vec* pos) {
    auto frames=at<U8*>(level,0x1b0);
    __m128 relative;
    if (frames) {
        Unk_c6acc0_out job;
        bool alternate=sub_0c6acc0(&job) && at<int8_t>(&job,0x38)<0;
        auto& frame=at<Locator>(frames,alternate?0xb0:0x90);
        relative=UnkQ_Rotate(UnkQ_Conj(frame.m_rot.m),pos->m-frame.m_pos.m);
    } else relative=pos->m-at<Vec>(level,32).m;
    auto uv=(relative-grid->base.m)/grid->scale.m;
    U32 index=grid->size();
    if (uv[0]>=0 && uv[0]<1 && uv[1]>=0 && uv[1]<1 && uv[2]>=0 && uv[2]<1)
        index=(U32(uv[0]*grid->x)*grid->y+U32(uv[1]*grid->y))*grid->z+U32(uv[2]*grid->z);
    RECON_ASSERT(index<=grid->size(),"index >= 0 && index <= m_size[0] * m_size[1] * m_size[2]",
                 ".\\gamelib/region/region.h","GetHashedEntity",0x100);
    return ((Cell832*)(grid+1))[index];
}
static bool soundFilter832(Region* r,const Vec* pos,bool include) {
    bool found=!include;
    for (int i=0;i<r->m_numTags;++i) {
        auto& tag=r->m_pTags[i];
        if (tag.m_type!=4 || (tag.m_key!=0x2983e4c9 && (tag.m_key!=0xada5fcbf || found))) continue;
        Region* other=sub_08063e0(*(Unk_RegionTagRef*)tag.m_value.raw);
        if (!other || !inside(other,pos,0)) continue;
        if (tag.m_key==0x2983e4c9) return false;
        found=true;
    }
    return found;
}

// @func 0x007ffe00
void sub_07ffe00(U8*,const Vec* pos,void** a,void** b,void** selected,
                         float* blend,float* adjusted,I32* kind,bool* paired) {
    if (a) *a=nullptr;
    if (b) *b=nullptr;
    if (selected) *selected=nullptr;
    *blend=*adjusted=0;
    *kind=0;
    *paired=false;
    if (!a || !b) {
        sub_0c84610(6);
        sub_0c84a70("RegionManager::GetSoundEnvironment(): Error, sound environment pointer argument is NULL!\n");
        return;
    }
    auto fallback=sound832(0xc7e63f8);
    *a=fallback;
    ScopedTempAllocator temp("",0,"");
    Region* best=nullptr;
    __m128 local=_mm_setzero_ps();
    int priority=-1;
    U32 mode=0;
    float factor=0;
    for (U32 i=0,n=levelCount();i<n;++i) {
        auto level=levelAt(i);
        auto grid=at<Grid832*>(level,0x1a8);
        if (!grid) continue;
        auto& cell=soundCell832(level,grid,pos);
        for (U32 j=0;j<cell.fixed+cell.moving;++j) {
            auto sphere=cell.spheres[j].m;
            auto delta=pos->m-sphere;
            if (!(dot832(delta,delta)<sphere[3]*sphere[3])) continue;
            Region* r=cell.regions[j];
            if (r->m_flags&1 || !sub_08064d0(r)) continue;
            Entry defs[]={{0x36cca78a,4,{}},{0xe601ddf1,4,{}},{0x12b1cfdb,4,{}},
                          {0x7bb1de7d,4,{}},{0xbbb3b618,2,{}},{0xada5fcbf,4,{}},
                          {0x2983e4c9,4,{}},{}};
            sub_07a38a0(defs,r->m_pTags,r->m_numTags);
            bool pair=defs[1].m_value.sid || defs[2].m_value.sid;
            if ((defs[5].m_value.sid || defs[6].m_value.sid) &&
                !soundFilter832(r,pos,defs[5].m_value.sid!=0)) continue;
            Locator loc(_mm_setzero_ps(),_mm_set_ps(1,0,0,0));
            if (!sub_0807230(r,&loc)) continue;
            auto p=UnkQ_Rotate(loc.m_rot.m,pos->m)+loc.m_pos.m;
            float t=0;
            if (!soundShape832(r,p,defs[4].m_value.f,t)) continue;
            auto left=sound832(defs[pair?1:0].m_value.sid);
            auto right=sound832(defs[2].m_value.sid);
            if (!left) left=fallback;
            if (!right && pair) right=fallback;
            int x=left?2*at<int>(left,44):-1;
            int y=right?2*at<int>(right,44):-1;
            int score=(x>y?x:y)+int(pair);
            if (best && score<=priority) {
                if (score!=priority || !pair || !*paired || *kind!=3 || *a!=left || *b!=right ||
                    mode!=defs[3].m_value.sid || fabsf(t-.5f)>=fabsf(factor-.5f)) continue;
            }
            best=r;
            priority=score;
            *a=left;
            *b=right;
            *paired=pair;
            *kind=r->m_pShapes->m_type;
            mode=defs[3].m_value.sid;
            local=p;
            factor=t;
        }
    }
    *selected=best;
    float t=0;
    if (*paired && best) {
        Locator loc;
        if (sub_0807230(best,&loc)) {
            if (*kind==3) t=factor;
            else if (*kind==1) {
                Unk_RegionShapeNode *left,*right;
                sub_08066b0(best,&left,&right);
                if (left && right) {
                    float x=nodeZ832(left,local),y=nodeZ832(right,local);
                    if (x+y!=0) t=unit832(x/(x+y));
                }
            }
            if (best->m_flags&16) {
                float value=powf(fabsf(t-.5f)*2,exponent832(best));
                t=unit832(.5f+(t<.5f?-.5f:.5f)*value);
            }
        }
    }
    *blend=t;
    *adjusted=mode==0x83098631?unit832(2*t-1):mode==0x7f9411d8?unit832(2*t):t;
}

// The caller passes the two sides as separate SIMD references. Group the
// splatted distances and gains with their corresponding vectors here.
struct Side832 {
    __m128 point,axis,direction;
    float distance,angle;
    bool force;
};
struct Pair832 {
    Side832 side[2];
    float blend,adjusted,width,inner,outer,power;
};
static void link832(void* owner,int list,int next,void* item) {
    auto& head=at<void*>(owner,list);
    auto& tail=at<void*>(owner,list+8);
    if (tail) at<void*>(tail,next)=item;
    if (!head) head=item;
    tail=item;
    ++at<U32>(owner,list+16);
}

// @func 0x008012c0
void* sub_08012c0(void* listener,Region* r,void* left,void* right,const Pair832& p) {
    Unk_AllocContext alloc={11};
    void* out=sub_0c81270(0xf0,&alloc,16);
    if (!out) return nullptr;
    link832(listener,0xb0,0xd0,out);
    for (int i=0;i<2;++i) {
        auto sound=i?right:left;
        void* bus=sound?at<void*>(sound,0x50):nullptr;
        if (bus) link832(bus,i?0x60:0x48,i?0xe0:0xd8,out);
        auto& side=p.side[i];
        float d=side.distance;
        bool active=sound && (at<U32>(sound,0)==at<U32>(listener,0xa0) ||
                              at<U32>(sound,0)==at<U32>(listener,0xa4));
        float amp=0;
        if (side.force && at<float>(listener,16)>=1) amp=1;
        else if (active && d>p.outer && !(p.blend>0)) amp=1;
        else if (d<p.outer) {
            float inner=p.inner<p.outer?p.inner:p.outer;
            amp=d<=inner?1:(p.outer-d)/(p.outer-inner);
            if (d>inner && p.power!=1) amp=powf(amp,p.power);
        }
        float dist=d>.1f?d:.1f;
        float energy=amp*amp*(p.width*p.width*1000)/(dist*dist);
        if (bus) at<float>(bus,i?0x7c:0x78)+=energy;
        U8* slot=(U8*)out+i*0x60;
        at<Vec>(slot,0).m=side.point;
        at<Vec>(slot,16).m=side.axis;
        at<Vec>(slot,32).m=side.direction;
        at<float>(slot,48)=d;
        at<float>(slot,52)=side.angle;
        at<float>(slot,56)=amp;
        at<float>(slot,60)=(i?p.blend<=.5f:p.blend>=.5f)?amp*p.width:amp;
        at<float>(slot,64)=p.inner;
        at<float>(slot,68)=p.outer;
        at<float>(slot,72)=p.power;
        at<float>(slot,76)=energy;
        at<void*>(slot,80)=sound;
    }
    at<float>(out,0xc0)=p.adjusted;
    at<float>(out,0xc4)=p.blend;
    at<Region*>(out,0xc8)=r;
    at<void*>(out,0xd0)=at<void*>(out,0xd8)=at<void*>(out,0xe0)=nullptr;
    return out;
}
extern U8 g_1622210[];
Vec sub_0c6e230(const Vec&,const Vec&,bool);
using Face832=Unk_RegionShapeNode;
static __m128 nearest832(const Face832& f,__m128 p) {
    auto q=UnkQ_Rotate(f.m_matRot.m,p)+f.m_matPos.m;
    q[2]=0;
    for (int i=0;i<4;++i) {
        auto a=f.m_corners[(i+3)&3],b=f.m_corners[i];
        float x=b[0]-a[0],y=b[1]-a[1];
        float u=q[0]-a[0],v=q[1]-a[1];
        if (u*y<=v*x) continue;
        float len=x*x+y*y;
        float t=len>1.17549435e-38f?unit832((x*u+y*v)/len):0;
        q[0]=a[0]+x*t;
        q[1]=a[1]+y*t;
        break;
    }
    return UnkQ_Rotate(f.m_rot.m,q)+f.m_pos.m;
}
static __m128 unitDir832(__m128 v) {
    float n=dot832(v,v);
    return n>1e-30f?v/_mm_set1_ps(sqrtf(n)):_mm_set_ps(0,1,0,0);
}
static U32 soundTag832(Region* r,U32 key) {
    U32 zero=0;
    auto e=sub_0806410(r,key);
    return e?*sub_07a3830(e,&zero):0;
}
static void emit832(void* listener,Region* r,void** sound,U32* id,Pair832& p) {
    auto arm=g_1622210;
    for (int i=0;i<2;++i)
        p.side[i].force=sound[i] && ((arm[0x1bfd]^1)&at<U8>(sound[i],0x38));
    if (p.side[0].force && p.side[1].force) return;
    if (!sub_08012c0(listener,r,sound[0],sound[1],p)) return;
    if (!p.side[0].force && !p.side[1].force) return;
    U64 mask=at<U64>(arm,0x118);
    while (mask) {
        U32 bit=__builtin_ctzll(mask);
        if (bit>=at<U32>(arm,0xf60)) break;
        mask&=mask-1;
        U32 key=at<U32>(arm,0x130+0x98*bit);
        if (!key) continue;
        int which=p.side[1].force;
        if (key==id[which]) continue;
        if (auto alt=sound832(key))
            sub_08012c0(listener,r,which?sound[0]:alt,which?alt:sound[1],p);
    }
}
// Inferred audio portal geometry. Scalar reduction of the packed
// plane, capsule and azimuth calculations, including the two mix modes.

// @func 0x00801890
void sub_0801890(U8*,void* listener) {
    at<void*>(listener,0xb0)=at<void*>(listener,0xb8)=nullptr;
    at<U32>(listener,0xc0)=0;
    Vec pos=at<Vec>(listener,0x40);
    U32 active=at<U32>(listener,0xa0);
    auto fallback=sound832(0xc7e63f8);
    for (U32 l=0,n=levelCount();l<n;++l) {
        if (at<U8>(levelAt(l),0)&4) continue;
        auto list=regionsAt(l,&pos,0x794b37d3);
        for (int j=0;j<list->count;++j) {
            Region* r=list->entries[j];
            if (!(r->m_flags&2) || soundTag832(r,0xa913e6f6) ||
                (r->m_flags&1) || !sub_08064d0(r)) continue;
            U32 id[]={soundTag832(r,0xe601ddf1),soundTag832(r,0x12b1cfdb)};
            if (!id[0] && !id[1]) continue;
            if (r->m_nameId==0x12d28658) id[1]=0xd06f5bfe;
            Entry defs[]={{0x7bb1de7d,4,{}},{0xbbb3b618,2,{}},{0x6d141b69,2,{}},
                          {0xb1cbcef9,2,{}},{0xd1065ee4,2,{}},{}};
            defs[2].m_value.f=3;
            defs[3].m_value.f=50;
            defs[4].m_value.f=1;
            sub_07a38a0(defs,r->m_pTags,r->m_numTags);
            Face832* faces[2]={};
            sub_08066b0(r,faces,faces+1);
            auto first=r->m_pShapes;
            if (!first) continue;
            if (first->m_type==1 && (!faces[0] || !faces[1])) {
                r->m_flags|=1;
                continue;
            }
            void* sounds[2];
            sounds[1]=sound832(id[1]);
            sounds[0]=sound832(id[0]);
            Locator loc(_mm_setzero_ps(),_mm_set_ps(1,0,0,0));
            if (!sub_0807230(r,&loc)) continue;
            __m128 local=UnkQ_Rotate(loc.m_rot.m,pos.m)+loc.m_pos.m;
            Pair832 p={};
            p.inner=defs[2].m_value.f;
            p.outer=defs[3].m_value.f;
            p.power=defs[4].m_value.f;
            p.width=(r->m_flags&16)?exponent832(r):1;
            float aperture=defs[1].m_value.f;
            float t=0;
            bool contained=soundShape832(r,local,aperture,t);
            if (!contained) t=active==id[1]?1:0;
            bool near=false;
            for (int i=0;i<2;++i) {
                auto& side=p.side[i];
                auto f=faces[i];
                __m128 q=local,normal=_mm_set_ps(0,1,0,0);
                if (first->m_type==1 && f) {
                    q=nearest832(*f,local);
                    normal=f->m_plane.m;
                } else if (first->m_type==3) {
                    auto v=UnkQ_Rotate(UnkQ_Conj(first->m_rot.m),local-first->m_center.m);
                    float extent=aperture*.5f;
                    if (extent>first->m_radius) extent=first->m_radius;
                    v[0]=v[0]<-extent?-extent:v[0]>extent?extent:v[0];
                    v[1]=v[1]<0?0:v[1]>first->m_height?first->m_height:v[1];
                    v[2]=0;
                    q=UnkQ_Rotate(first->m_rot.m,v)+first->m_center.m;
                    normal=UnkQ_Rotate(first->m_rot.m,_mm_set_ps(0,i?1:-1,0,0));
                }
                side.point=UnkQ_Rotate(UnkQ_Conj(loc.m_rot.m),q-loc.m_pos.m);
                side.axis=UnkQ_Rotate(UnkQ_Conj(loc.m_rot.m),normal);
                side.distance=len832(q-local);
                near|=side.distance<=p.outer || (sounds[i] && at<void*>(sounds[i],0x40));
                if (!sounds[i]) sounds[i]=fallback;
            }
            if (!contained && !near) continue;
            if (first->m_type==1 && contained) {
                float a=nodeZ832(faces[0],local),b=nodeZ832(faces[1],local);
                t=a+b==0?0:unit832(a/(a+b));
            }
            U32 mode=defs[0].m_value.sid;
            p.adjusted=t;
            p.blend=mode==0x83098631?unit832(t*2-1):mode==0x7f9411d8?unit832(t*2):t;
            for (int i=0;i<2;++i) {
                auto& side=p.side[i];
                auto dir=unitDir832(side.point-pos.m);
                if (first->m_type==3) {
                    Vec axis;
                    axis.m=side.axis;
                    auto rotation=sub_0c6e230(axis,at<Vec>(listener,0x80),true);
                    side.axis=UnkQ_Rotate(rotation.m,_mm_set_ps(0,1,0,0));
                }
                side.direction=sounds[i] && at<U32>(sounds[i],0)==active?p.side[1-i].axis:dir;
                float angle=-__builtin_atan2f(dot832(at<Vec>(listener,0x70).m,side.direction),
                                              dot832(at<Vec>(listener,0x90).m,side.direction))*57.29578f;
                if (angle<0) angle+=360;
                if (angle>360) angle-=360;
                side.angle=angle;
            }
            emit832(listener,r,sounds,id,p);
        }
    }
}
