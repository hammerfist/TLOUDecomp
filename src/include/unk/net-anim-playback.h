#pragma once
#include "unk/game-net.h"
#include "unk/assert.h"
#include "unk/ndlib-util.h"
#include "unk/startup.h"
class Character;
extern U8 g_156feb0[];
void sub_00134e0(Unk_Event*,U32,Unk_ProcessHandleRec*,U32);
void sub_03907d0(void*,I32*,float*,float);

namespace Unk_AnimPlayback {
template<class T> inline T& at(void* p, size_t offset)
{
    return *(T*)((U8*)p+offset);
}
inline Unk_NetSnapshot& snapshot(void* p,I32 index)
{
    return ((Unk_NetSnapshot*)((U8*)p+0xe0))[index];
}
inline void send(Process* target,U32 id,Unk_BoxedValue param={})
{
    Unk_BoxedValue result,empty[3]={};
    sub_0a71ca0(&result,nullptr,0,id,target->m_pHandle,target->field_8c,
                 &param,empty,empty+1,empty+2);
}
inline Unk_BoxedValue boolean(bool value)
{
    Unk_BoxedValue result;
    *(U8*)&result.m_value = value;
    result.m_type = 1;
    return result;
}
inline Unk_BoxedValue pointer(void* p)
{
    Unk_BoxedValue result;
    result.m_type = 9;
    sub_0becb40((void**)&result.m_value,p);
    return result;
}
inline U32 mode(U32 flags)
{
    return (flags&2) ? 2 : (flags>>5)&1;
}
}
void MsgSetThreadChannel(I32);
void sub_0c84a70(const char*,...);
void* sub_0a5c8c0(const void*,U32);
extern void* vt_14b0370[];
namespace Unk_AnimPlayback {
struct CommandBuffer {
    U32* data;
    U32 capacity,count,high;
    U32* append(U32 op,U32 words,U32 channel) {
        auto* out = data+count;
        out[0] = op|(words<<16);
        out[1] = channel;
        count += words;
        if (high<channel)
            high = channel;
        return out;
    }
};
struct CacheSlot {
    U64 pad, group[2], info[2];
    bool dirty;
    float time;
};
static_assert(sizeof(CacheSlot)==0x30, "ICE snapshot cache");
struct CommandPlayer {
    void** table;
    U32 fields[2];
    BoundFrame frame;
    U8 state[8];
    CommandBuffer* output;
    U32 field80;
};
static_assert(offsetof(CommandPlayer,output)==0x78, "command buffer");
}
#define NET_GENERATOR_PATH "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/net/net-anim-command-generator.cpp"
void sub_0a0cac0(void*,bool,bool,bool,bool,void*,float,float,float);
namespace Unk_AnimPlayback {
struct AnimSample {
    U32 id;
    void* resource;
    float position;
    bool reverse,flag;
};
struct AnimList {
    AnimSample items[22];
    U32 count;
    bool same(const AnimList& other) const {
        if (count!=other.count)
            return false;
        for (U32 i=0; i<count; ++i)
            if (items[i].id!=other.items[i].id)
                return false;
        return true;
    }
    void reset() { __builtin_memset(this,0,0x214); }
    void add(U32 id,float position,bool reverse) {
        RECON_ASSERTF(count<22,"m_numAnims < kMaxAnims",NET_GENERATOR_PATH,"AddAnim",
                      0x617,"NetAnimList::AddAnim - too many animations");
        if (count>=22)
            return;
        auto& sample = items[count++];
        sample.id = id;
        sample.resource = nullptr;
        sample.position = position;
        sample.reverse = reverse;
        sample.flag = false;
    }
};
static_assert(offsetof(AnimList,count)==0x210,"snapshot anim count");
inline float clip(float x,float high)
{
    float capped = x<high ? x : high;
    return capped>0 ? capped : 0;
}
inline void advance(AnimList& cache,AnimList& older,AnimList& newer,bool paired,
                    float elapsed,void* output)
{
    for (U32 i=0; i<older.count; ++i) {
        auto& sample = older.items[i];
        auto& saved = cache.items[i];
        bool duplicate = false;
        for (I32 j=I32(i)-1; j>=0; --j) {
            auto& prev = older.items[j];
            if (prev.id==sample.id && (!paired || __builtin_fabsf(prev.position-sample.position)<0.1f)) {
                duplicate = true;
                break;
            }
        }
        void* meta = at<void*>(sample.resource,0x28);
        if (!meta)
            continue;
        float last = float(at<U16>(meta,0x22))-1;
        float duration = last*(30*at<float>(meta,0x2c));
        bool loop = at<U32>(sample.resource,0x24)&1;
        float pos = sample.position;
        if (paired) {
            float next = newer.items[i].position;
            if (saved.reverse && !(next>pos)) {
                if (loop && pos-next>0.1f)
                    saved.position = 0;
                continue;
            }
            if (!saved.reverse && !(pos>next)) {
                if (loop && next-pos>0.1f)
                    saved.position = 1;
                continue;
            }
        }
        float dest = clip(clip(last*pos+(saved.reverse ? elapsed : -elapsed),last)/last,1);
        float start = saved.position;
        if (saved.reverse ? dest>start : start>dest) {
            saved.position = dest;
            if (!duplicate)
                sub_0a0cac0(at<void*>(sample.resource,0x48),saved.reverse,loop,false,true,
                            output,duration*start,duration*dest,duration);
        }
    }
}
}
extern void* vt_14b0288[];
void sub_04083a0(Unk_NetSnapshot*,U64,U32,void*,U32,U32);
namespace Unk_AnimPlayback {
inline Process* owner(void* self)
{
    return Unk_ProcessFromHandle(at<Unk_ProcessHandleRec*>(self,0x68),at<U32>(self,0x70));
}
inline U32 ownerGroup(void* self)
{
    if (!owner(self))
        return 0;
    auto* p = at<Unk_ProcessHandleRec*>(self,0x68)->m_pProcess;
    if (g_177157b|g_177157c)
        CheckProcessAccessConflict(p);
    if (g_177157d)
        RecordProcessAccess(p,"",0,"");
    __builtin_ia32_lfence();
    p->field_46 = 1;
    __builtin_ia32_sfence();
    return Unk_NetVSlot<U32(*)(Process*,int)>(p,0x2c0)(p,0);
}
// A snapshot copy assigns three bound frames. Byte ranges between them omit
// the padding skipped by the two assignment sequences at 0x390100 and 0x390480.
inline void swapSnapshots(Unk_NetSnapshot& a,Unk_NetSnapshot& b)
{
    U8* x = (U8*)&a;
    U8* y = (U8*)&b;
    alignas(16) U8 temp[0x1d20];
    auto exchange = [&](U32 offset,U32 n) {
        __builtin_memcpy(temp+offset,x+offset,n);
        __builtin_memcpy(x+offset,y+offset,n);
        __builtin_memcpy(y+offset,temp+offset,n);
    };
    BoundFrame first(a.field_230.Get()), second(a.field_2a0), third(a.m_frame.Get());
    exchange(0,0x18);
    for (U32 j=0; j<22; ++j) {
        exchange(0x18+24*j,4);
        exchange(0x20+24*j,14);
    }
    exchange(0x228,4);
    a.field_230.Get() = b.field_230.Get();
    b.field_230.Get() = first;
    exchange(0x290,16);
    a.field_2a0 = b.field_2a0;
    b.field_2a0 = second;
    exchange(0x300,0x31);
    a.m_frame.Get() = b.m_frame.Get();
    b.m_frame.Get() = third;
    exchange(0x3a0,0x39);
    exchange(0x3e0,0x5c);
    exchange(0x440,0x2c);
    exchange(0x470,0x18ac);
}
}

#include "unk/anim-layer.h"
void sub_0c84c70(U32,const char*,...);
void sub_0c85090(U32,U32);
void sub_09df180(void*);
bool sub_09f3d50(void*,Unk_AnimSkelInfo*,void**,void**,float);
namespace Unk_AnimPlayback {
inline void collect(CommandPlayer* p, void* clip, float phase)
{
    p->field80 = 0;
    if (!clip)
        return;
    auto* entry = at<U32*>(clip,0x48);
    if (!entry || !entry[1] || !at<void*>(clip,0x28))
        return;
    p->field80 = entry[0];
    auto* resolved = sub_09b9e20((Unk_9f99e0_Entry*)clip);
    auto& list = *(AnimList*)p->output;
    RECON_ASSERTF(list.count<22,"m_numAnims < kMaxAnims",NET_GENERATOR_PATH,"AddAnim",
                  0x617,"NetAnimList::AddAnim - too many animations");
    if (list.count<22)
        list.items[list.count++] = {p->field80,resolved ? resolved : clip,phase,true,false};
}
inline void checkChannel(CommandPlayer* p,U32 channel,const char* name,U32 line)
{
    if (channel+p->fields[1]>=8) {
        sub_09df180(p->output);
        RECON_ASSERTF(false,"false",NET_GENERATOR_PATH,name,line,
                      "NetSnapshotAnimCmdParser - not enough ice instances\n");
    }
}
inline float frameCountMinusOne(void* resource)
{
    return float(at<U16>(at<void*>(resource,0x28),0x22))-1;
}
inline Unk_AnimJointSqt& joint(void* p,U32 index)
{
    return ((Unk_AnimJointSqt*)((U8*)p+0x80))[index];
}
inline void identity(Unk_AnimJointSqt& q)
{
    q.m_scale = _mm_set1_ps(1);
    q.m_rot = _mm_set_ps(1,0,0,0);
    q.m_trans = _mm_setzero_ps();
}
inline void sampleJoint(void* p,void* clip,U32 out,float phase)
{
    if (!at<bool>(p,0x144))
        return;
    Unk_AnimChannelRequest req;
    req.m_pAnim = (Unk_9f99e0_Entry*)clip;
    req.m_channel = at<U32>(p,0x140);
    req.m_phase = phase;
    req.field_18 = 0;
    req.field_20 = req.field_21 = 0;
    if (!sub_09f3640(0,&req,&joint(p,out)))
        identity(joint(p,out));
}
}

void* sub_07dea90(Process*);
void sub_038f1e0(void*,void*);
extern void* vt_14b02f8[];
namespace Unk_AnimPlayback {
inline float stamp(void* p,I32 index)
{
    return at<float>(&snapshot(p,index),8);
}
inline void assignSnapshot(Unk_NetSnapshot& dest,Unk_NetSnapshot& src)
{
    auto copy = [&](U32 offset,U32 n) {
        __builtin_memcpy((U8*)&dest+offset,(U8*)&src+offset,n);
    };
    copy(0,0x18);
    for (U32 j=0; j<22; ++j) {
        copy(0x18+24*j,4);
        copy(0x20+24*j,14);
    }
    copy(0x228,4);
    dest.field_230.Get() = src.field_230.Get();
    copy(0x290,16);
    dest.field_2a0 = src.field_2a0;
    copy(0x300,0x31);
    dest.m_frame.Get() = src.m_frame.Get();
    copy(0x3a0,0x39);
    copy(0x3e0,0x5c);
    copy(0x440,0x2c);
    copy(0x470,0x18ac);
}
}

extern void* vt_14b03e0[];
Process* sub_07eaa10(StringId32);
namespace Unk_AnimPlayback {
struct JointPlayer {
    void** table;
    U32 fields[2];
    BoundFrame frame;
    U8 state[16];
    Unk_AnimJointSqt joints[4];
    U32 channel;
    bool active;
};
static_assert(offsetof(JointPlayer,channel)==0x140,"joint channel");
inline __m128 interpolate(__m128 a,__m128 b,float t)
{
    return _mm_add_ps(a,_mm_mul_ps(_mm_sub_ps(b,a),_mm_set1_ps(t)));
}
inline Locator interpolateFrame(Locator& a,Locator& b,float t)
{
    __m128 q = sub_0cd19b0(a.m_rot,b.m_rot,Unk_Vec4(_mm_set1_ps(t))).m;
    return Locator(interpolate(a.m_pos.m,b.m_pos.m,t),
                   _mm_mul_ps(q,UnkV_RsqrtNR(UnkV_Dot4(q,q))));
}
inline float interpolateField(void* self,I32 index,U32 offset,float t)
{
    return at<float>(&snapshot(self,index+1),offset)*t +
           at<float>(&snapshot(self,index),offset)*(1-t);
}
}
