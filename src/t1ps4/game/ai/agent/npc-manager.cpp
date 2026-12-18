// TU 109, t1ps4/src/game/ai/agent/npc-manager.cpp
#include "unk/assert.h"
#include "unk/simd-vec.h"

extern int g_1575550;

// @func 0x000cfc30
int ComparePlayer(const void* a,const void* b)
{
    RECON_ASSERT((unsigned)g_1575550<8,
        "s_playerCompareIndex >= 0 && s_playerCompareIndex < NetInfo::kMaxNetPlayers",
        "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/agent/npc-manager.cpp",
        "ComparePlayer",0x6fd);
    auto index=g_1575550+1;
    // Q14: Compute the vector stride at pointer width.
    auto x=_mm_loadu_ps((const float*)a+static_cast<ptrdiff_t>(index) * 4);
    auto y=_mm_loadu_ps((const float*)b+static_cast<ptrdiff_t>(index) * 4);
    if (_mm_movemask_ps(_mm_cmplt_ps(x,y))==15) return -1;
    return _mm_movemask_ps(_mm_cmplt_ps(y,x))==15;
}

#include "unk/game-ai.h"
#include "unk/game-object.h"
#include "unk/behavior.h"
#include "unk/game-net.h"
#include "unk/startup.h"
#include "unk/level.h"
#include "unk/nav.h"

#define MANAGER_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/agent/npc-manager.cpp"

void sub_00c8630(Unk_NpcManager*);
void sub_009fc30(Character*);
void sub_00b6100(Character*,bool);
void sub_00ba320(void*);
void sub_00b86e0(Character*);
Unk_Zone* sub_00b8620(Character*);
void sub_00cfd00(Unk_NpcManager*,Character*);
void sub_00cbf10(Unk_NpcManager*);
bool RestoreFromLimbo(Unk_NpcManager*,I32,const Locator*,Process**);
void RemoveLimboRecord(Unk_NpcManager*,I32);
void sub_0c6b160(Unk_JobHandle*,I64,U32);
void sub_0bca830(U32,U32*,const U32*,U32,const I32*,float);
Process* sub_049c630(I32);
void* sub_07e27b0(NdGameObject*);
bool sub_06ff670(U32,U8);
void operator delete(void*) noexcept;

Unk_NpcMgrLock g_1575510;
int g_1575550;
extern U8 g_1570080[],g_1570088[],g_1570098[],g_15700a8[];

template<class T> static T& mgrAt(const void* p,I32 off)
{
    return *(T*)((U8*)p+off);
}
template<class R,class... Args> static R mgrCall(void* p,int offset,Args... args)
{
    using F = R(*)(void*,Args...);
    return (*(F**)p)[offset/8](p,args...);
}
// Q14: Preserve the full search index when calculating the limbo record address.
static U8* limbo(Unk_NpcManager* m,I64 i)
{
    return (U8*)m+0x550+i*0x270;
}
static I32 numLimbo(Unk_NpcManager* m)
{
    return mgrAt<I32>(m,0x5350);
}
// Q14: Walk the record IDs and compute the indexed address only on a hit.
static U8* findLimboByIndex(Unk_NpcManager* m,U32 id)
{
    U8* record = limbo(m,0);
    for (I64 i=0; i<numLimbo(m); ++i, record += 0x270) {
        if (mgrAt<U32>(record,4) == id)
            return limbo(m,i);
    }
    return nullptr;
}

static U8* findLimbo(Unk_NpcManager* m,U32 id)
{
    for (I32 i=0; i<numLimbo(m); ++i) {
        auto record = limbo(m,i);
        if (mgrAt<U32>(record,4) == id)
            return record;
    }
    return nullptr;
}
static auto npcHandle109(Unk_NpcManager* m,U32 index) -> Unk_ProcessHandle
{
    RECON_ASSERT(index<8,"index < kMaxNpcCount",MANAGER_FILE,"GetNpcHandle",0xd9f);
    RECON_ASSERT(index<m->m_numNpc,"index < GetNumNpc()",MANAGER_FILE,"GetNpcHandle",0xda0);
    if (index>=m->m_numNpc)
        return Unk_ProcessHandle{};
    // The slot is indexed in 64 bits (shl rcx,4 at 0xd1414) and only m_pRec and the 32-bit m_id
    // are read (0xd141a).
    const auto& h = reinterpret_cast<const Unk_ProcessHandle*>(reinterpret_cast<const U8*>(m)+0xc8)[index];
    Unk_ProcessHandle r;
    r.m_pRec = h.m_pRec;
    r.m_id = h.m_id;
    return r;
}
static I32 npcIndex(Unk_NpcManager* m,U32 pid)
{
    for (U32 i=0; i<m->m_numNpc; ++i) {
        auto& h = mgrAt<Unk_ProcessHandle>(m,0xc8+i*16);
        if ((Unk_ProcessFromHandleNoMark(h.m_pRec,h.m_id) ? h.m_id : 0) == pid)
            return i;
    }
    return -1;
}

static void acquireManager()
{
    auto& lock = g_1575510;
    auto id = Unk_NpcMgrLockOwnerId();
    while (lock.m_owner != id && !__sync_bool_compare_and_swap(&lock.m_owner,0,id)) {}
    ++lock.m_count;
    __builtin_ia32_lfence();
}
static void releaseManager()
{
    auto& lock = g_1575510;
    __builtin_ia32_sfence();
    if (lock.m_owner == Unk_NpcMgrLockOwnerId() && --lock.m_count == 0)
        __sync_lock_test_and_set(&lock.m_owner,(I64)0);
}

// @func 0x000d59b0 sym=_ZN21Unk_NpcManagerAccessBC2Ev
Unk_NpcManagerAccessB::Unk_NpcManagerAccessB()
    : m_pLock(&g_1575510),field_08(""),field_18(0)
{
    field_10 = "";   // Q14: assigned after field_18, as in the original store order
    acquireManager();
    m_pMgr = &g_15700c0;
}

// @func 0x000d5a50 sym=_ZN21Unk_NpcManagerAccess2C2Ev
Unk_NpcManagerAccess2::Unk_NpcManagerAccess2()
    : m_pLock(&g_1575510),field_08(""),field_18(0)
{
    field_10 = "";   // Q14: assigned after field_18, as in the original store order
    acquireManager();
    m_pMgr = &g_15700c0;
}

// @func 0x000d5af0 sym=_ZN20Unk_NpcManagerAccessC2Ev
Unk_NpcManagerAccess::Unk_NpcManagerAccess()
    : m_pLock(&g_1575510),field_08(""),field_18(0)
{
    field_10 = "";   // Q14: assigned after field_18, as in the original store order
    acquireManager();
    m_pMgr = &g_15700c0;
}

// @func 0x000d5b90 sym=_ZN21Unk_NpcManagerAccessCC2Ev
Unk_NpcManagerAccessC::Unk_NpcManagerAccessC()
    : m_pLock(&g_1575510),field_08(""),field_18(0)
{
    field_10 = "";   // Q14: assigned after field_18, as in the original store order
    acquireManager();
    m_pMgr = &g_15700c0;
}

void KickPostAnalyzers(Unk_NpcManager*);
void KickPostGenerators(Unk_NpcManager*);
void GatherPostAnalyzers(Unk_NpcManager*);
void GatherPostGenerators(Unk_NpcManager*);
void PostJobSpawner(U64);

static void queuePosts(Unk_NpcManager* m)
{
    auto& counter = mgrAt<Unk_JobHandle*>(m,0x5428);
    RECON_ASSERT(!counter,"m_pPostJobSpawnerCounter==NULL",MANAGER_FILE,"KickPostJobs",0x32d);
    Unk_JobDesc job = {};
    job.field_00 = PostJobSpawner;
    job.field_08 = (U64)m;
    sub_0c6ad30(&job,1,&counter,"",0,"",3,0x3f);
}
static void updatePosts(Unk_NpcManager* m)
{
    KickPostAnalyzers(m);
    KickPostGenerators(m);
    GatherPostAnalyzers(m);
    GatherPostGenerators(m);
}

struct Cell109 { U32 x,y,z; };

// @func 0x000cc690
U32 sub_00cc690(void* map,const Unk_Vec4* pos,Unk_ProcessHandle* out,U32 max)
{
    if (!out || !max)
        return 0;
    auto cellSize = _mm_set1_ps(mgrAt<float>(map,0));
    auto reciprocal = _mm_rcp_ps(cellSize);
    reciprocal += reciprocal*(_mm_set1_ps(1)-reciprocal*cellSize);
    auto scaled = pos->m*reciprocal;
    U32 x = (U64)scaled[0], y = (U64)scaled[1], z = (U64)scaled[2];
    Cell109 cells[] = {{x,y,z},{x+1,y,z},{x,y-1,z},{x,y+1,z},{x,y,z-1},{x,y,z+1},{x-1,y,z}};
    U32 count = 0;
    for (const auto& c: cells) {
        U8 hash = c.x + c.y*c.y + c.z*c.z*c.z;
        auto bucket = (U8*)map + hash*0x88;
        for (U32 i=0; i<mgrAt<U16>(bucket,0x88); ++i) {
            auto& h = mgrAt<Unk_ProcessHandle>(bucket,8+i*16);
            out[count].m_pRec = h.m_pRec;
            out[count].m_id = h.m_id;
            if (++count == max)
                return count;
        }
    }
    return count;
}

static void copyHandles(Unk_ProcessHandle* out,const Unk_ProcessHandle* src,U32 count)
{
    for (U32 i=0; i<count; ++i) {
        out[i].m_pRec = src[i].m_pRec;
        out[i].m_id = src[i].m_id;
    }
}

// zone-info.cpp keeps its class local. Use the existing member symbols.
void setRegion109(void*,U32) asm("_ZN12Unk_ZoneInfo13SetFromRegionEj");
void setSpawner109(void*,const EntitySpawner*,float) asm("_ZN12Unk_ZoneInfo14SetFromSpawnerEPK13EntitySpawnerf");
void setFrame109(void*,const BoundFrame&,float) asm("_ZN12Unk_ZoneInfo12SetFromFrameERK10BoundFramef");
void setFollow109(void*,float,Unk_ProcessHandleRec*,U32) asm("_ZN12Unk_ZoneInfo9SetFollowEfP20Unk_ProcessHandleRecj");
void clearZone109(void*) asm("_ZN12Unk_ZoneInfo5ClearEv");
void updateMethod109(void*,I32) asm("_ZN12Unk_ZoneInfo15SetUpdateMethodEi");
BoundFrame zoneFrame109(const void*) asm("_ZNK8Unk_Zone13GetBoundFrameEv");
static void* zoneFor(Unk_NpcManager* m,Character* n,U32 id)
{
    if (n)
        return (mgrAt<U64>(n,0xcd0)&(1ull<<44)) ? nullptr : sub_00b8620(n);
    auto entry = findLimbo(m,id);
    return entry ? entry+0x50 : nullptr;
}

static U8 faction109(const void* n)
{
    return mgrAt<U8>(n,0x178);
}
static I32& factionStamp(Unk_NpcManager* m,Character* n)
{
    bool hostile = g_1645f10.sub_07ce550(sub_0062b50(0),faction109(n));
    return mgrAt<I32>(m,0x370+4*hostile);
}

#include "unk/ailib.h"
#include "unk/ndlib-util.h"

struct Unk_NavCharacter;
void sub_0869130(Unk_NavCharacter*);
Locator sub_04b3430(Character*);
void setBits109(void*,const void*,int) asm("_ZN13NavBlockerMgr19SetFactionEnemyBitsEPKvi");
void sub_0277220(U64);
void* sub_0c81190(size_t,const Unk_AllocContext*);
void sub_0becb40(void**,void*);
Clock* sub_0a74fc0();
Character* sub_05d51e0(void*);
const U8* sub_05d4110(Process*);
bool sub_01b3c10(void*,Character*);
bool sub_00b0c10(Character*);
EntitySpawner* sub_07a0730(const Unk_LevelMgr*,StringId32);
void RemoveDeadLimboNpcsBySpawner(Unk_NpcManager*,U32);

struct Awareness109 {
    U8 data[24];
    U32 targetId;
    I32 mode;
    Unk_Vec4 pos;
    U8 flags;
};
bool ApplyAwarenessRecord(Unk_NpcManager*,Character*,const Awareness109*);
void sub_00d0e90(void*,const Awareness109*);

// Q14: Specialize on the constant argument to inline the helper.
template<int line>
static void validateLimbo109(U8* p, const char* fn)
{
    RECON_ASSERT(mgrAt<Unk_Binding>(p,0x100).sub_0a7b770(),
                 "limboRecord.m_defendPoint.GetBinding().IsSignatureValid()",MANAGER_FILE,fn,line);
    auto frame = zoneFrame109(p+0x50);
    RECON_ASSERT(mgrAt<Unk_Binding>(&frame,0).sub_0a7b770(),
                 "limboRecord.m_zoneInfo.m_zone.GetBoundFrame().GetBinding().IsSignatureValid()",
                 MANAGER_FILE,fn,line+1);
}
template<class T> static void push109(void* ring,T value)
{
    auto& first = mgrAt<I32>(ring,0);
    auto& write = mgrAt<I32>(ring,4);
    auto& count = mgrAt<I32>(ring,8);
    auto capacity = mgrAt<I32>(ring,0x18);
    if (count == capacity) {
        --count;
        if (++first >= capacity)
            first -= capacity;
    }
    auto slot = write;
    if (++write == capacity)
        write = 0;
    ++count;
    mgrAt<T*>(ring,0x10)[slot] = value;
}

struct NpcListLock109 {
    volatile U64& word;
    explicit NpcListLock109(Unk_NpcManager* m) : word(mgrAt<volatile U64>(m,0x5430)) {
        while (!__sync_bool_compare_and_swap(&word,0,1ull<<63)) {}
        __builtin_ia32_lfence();
    }
    ~NpcListLock109() {
        __builtin_ia32_sfence();
        __sync_lock_test_and_set(&word,(U64)0);
    }
};


// @func 0x000c8590
void sub_00c8590(Unk_NpcManager* m)
{
    auto& guard = mgrAt<volatile I64>(m,0x510);
    for (U64 spin=1; guard || !__sync_bool_compare_and_swap(&guard,0,-1); ++spin) {
        if (spin>10000)
            sub_0c823f0(1);
        _mm_pause();
    }
    __builtin_ia32_lfence();
    mgrAt<U32>(m,0x538) = 0;
    mgrAt<U64>(m,0x530) = 0;
    __builtin_ia32_sfence();
    __sync_lock_test_and_set(&guard,(I64)0);
    sub_0927c10((Unk_CastJob*)((U8*)m+0x380));
}

// @func 0x000c8c00
void sub_00c8c00(Unk_NpcManager* m)
{
    sub_00c8630(m);
    sub_00c8c70(m);
    mgrAt<U64>(m,0x460) = 0;
    mgrAt<U32>(m,0x468) = 0;
    mgrAt<U64>(m,0x470) = 0;
    mgrAt<U32>(m,0x5368) = 0;
    mgrAt<U64>(m,0x5370) = 0;
    mgrAt<I32>(m,0x5378) = -1;
    mgrAt<U32>(m,0x536c) = 0xf19e22dc;
}

// @func 0x000c90a0
void sub_00c90a0(void*)
{

}

// @func 0x000c90b0
void sub_00c90b0(Unk_ActionPack* pack)
{
    if (auto npc = sub_0095ba0(sub_0878380(pack)))
        mgrCall<void>(npc,0xd28,pack);
}

// @func 0x000c9110
void sub_00c9110(Unk_NavMesh* mesh)
{
    Unk_NpcManagerAccess access;
    auto m = access.m_pMgr;
    for (U32 i=0; i<m->m_numNpc; ++i) {
        if (auto p = sub_00c9250(m,i)) {
            auto nav = sub_08681a0((Character*)p);
            if (nav && sub_08990d0((const Unk_NavMeshHandle*)nav)==mesh) {
                sub_0c84610(6);
                sub_0c84a70("NavMeshMgr::UnregisterNavMesh: found Npc %s using bad nav mesh\n",mgrCall<const char*>(p,0x30));
                sub_0869130((Unk_NavCharacter*)p);
            }
        }
    }
}

// @func 0x000c9250
Process* sub_00c9250(Unk_NpcManager* m,U32 index)
{
    auto h = npcHandle109(m,index);
    return Unk_ProcessFromHandle(h.m_pRec,h.m_id);
}

// @func 0x000c9360
void GetFactionEnemyBits()
{
    U32 count = g_1645f10.m_count;
    U8 bits[128];
    U32 bytes = (count*count+7)>>3;
    RECON_ASSERT(bytes<128,"iByteCount < size",MANAGER_FILE,"GetFactionEnemyBits",0x160);
    __builtin_memset(bits,0,bytes);
    for (U32 i=0; i<count; ++i)
        for (U32 j=0; j<count; ++j)
            if (g_1645f10.sub_07ce550(i,j)) {
                U32 bit = i*count+j;
                bits[bit>>3] |= 1u<<(bit&7);
            }
    setBits109(&g_167b450,bits,g_1645f10.m_count);
}

// @func 0x000c9490
I32 sub_00c9490(Unk_NpcManager* m,U32* out)
{
    Unk_NpcManagerAccess access;
    *out = 0;
    return 0;
}

// @func 0x000c9550
I32 sub_00c9550(Unk_NpcManager* m)
{
    return 0;
}

// @func 0x000c9560
I32 sub_00c9560(Unk_NpcManager* m)
{
    return 0;
}

// @func 0x000c9570
void sub_00c9570(Unk_NpcManager* m)
{
    Unk_NpcManagerAccess access;
}

// @func 0x000c9620
void sub_00c9620(void*)
{

}

// @func 0x000c9b20
void sub_00c9b20(Unk_NpcManager* m)
{
    sub_00c8c70(m);
}

// @func 0x000c9b30
void SaveFriendlyPositionsInCheckpoint(Unk_NpcManager* m,void* data)
{
    auto& count = mgrAt<I32>(data,0x4c4);
    count = 0;
    mgrAt<U8>(data,0x4c0) = 1;
    mgrAt<U8>(data,0x4c1) = mgrCall<bool>(sub_049c630(0),0x668);
    mgrAt<Locator>(data,0x4a0) = sub_04b3430((Character*)sub_049c630(0));
    for (U32 i=0; i<m->m_numNpc; ++i) {
        auto p = sub_00c9250(m,i);
        if (!p || !(mgrAt<U8>(p,0x494)&2))
            continue;
        if (count==3) {
            sub_0c84610(6);
            sub_0c84a70("NpcManagerNoProcessDereference::SaveFriendlyPositionsInCheckpoint: Exceeded max buddies (%u)\n",3);
            break;
        }
        mgrAt<Locator>(data,0x4d0+count*32) = mgrAt<BoundFrame>(p,0xd0).GetLocatorWs();
        mgrAt<U32>(data,0x530+count*4) = p->field_a8;
        ++count;
    }
}

// @func 0x000c9c70
void sub_00c9c70(Unk_NpcManager* m,void* n)
{
    mgrAt<U8>(n,0x4c0) = 0;
    mgrAt<U32>(n,0x4c4) = 0;
}

// @func 0x000c9c90
void GatherPostJobs(Unk_NpcManager* m)
{
    auto& job = mgrAt<Unk_JobHandle*>(m,0x5428);
    if (!job)
        return;
    RECON_ASSERT(g_1575510.m_owner && g_1575510.m_count == 1,
                 "m_singletonLock.IsLocked() && m_singletonLock.GetRefCount() == 1",
                 MANAGER_FILE,"GatherPostJobs",0x337);
    releaseManager();
    sub_0c6b090(job,0,0);
    acquireManager();
    job = nullptr;
}

// @func 0x000c9da0
bool sub_00c9da0(Unk_NpcManager* m)
{
    for (U32 i=0; i<m->m_numNpc; ++i) {
        auto p = sub_00c9250(m,i);
        if (!p || !g_1645f10.sub_07ce550(faction109(p),sub_0062a50()))
            continue;
        auto vision = mgrAt<void*>(p,0xf18);
        if (vision && mgrAt<U8>(vision,0x85e))
            return true;
    }
    return false;
}

// @func 0x000c9e40
bool sub_00c9e40(Unk_NpcManager* m)
{
    for (U32 i=0; i<m->m_numNpc; ++i) {
        auto p = (Character*)sub_00c9250(m,i);
        if (p && g_1645f10.sub_07ce550(faction109(p),sub_0062a50()) &&
            sub_009c740(p) && sub_020ec50(sub_009c740(p)))
            return true;
    }
    return false;
}

// @func 0x000c9ef0
void sub_00c9ef0(Unk_NpcManager* m,bool enabled,float seconds)
{
    // Q14: Initialize both timeout defaults before testing the requested duration.
    I32 ticks = 3000;
    bool active = false;
    if (seconds>=0 && seconds != 3.40282347e+38f) {
        ticks = I32(seconds*300);
        active = enabled;
    }
    mgrAt<I32>(m,0x350) = ticks;
    mgrAt<bool>(m,0x354) = active;
}

// @func 0x000c9f30
bool sub_00c9f30(Unk_NpcManager* m)
{
    auto& count = mgrAt<I32>(m,4);
    if (count > 0) return false;
    ++count;
    return true;
}

// @func 0x000c9f50
void sub_00c9f50(Unk_NpcManager* m)
{
    queuePosts(m);
}

// @func 0x000ca010
void sub_00ca010(Unk_NpcManager* m)
{
    queuePosts(m);
}

// @func 0x000ca0d0
void PostJobSpawner(U64)
{
    Unk_NpcManagerAccess access;
    updatePosts(access.m_pMgr);
}

// @func 0x000ca1b0
void sub_00ca1b0(Unk_NpcManager* m)
{
    updatePosts(m);
}

// @func 0x000cae20
void sub_00cae20(Unk_NpcManager* m)
{
    if (auto counter = mgrAt<Unk_JobHandle*>(m,0x5428))
        sub_0c6b160(counter,0,0);
}

// @func 0x000cae40
void sub_00cae40(Unk_NpcManager* m)
{
    for (U32 i=0; i<m->m_numNpc; ++i)
        if (auto n = sub_00c9250(m,i))
            sub_009fc30((Character*)n);
}

// @func 0x000cae90
void sub_00cae90(Unk_NpcManager* m)
{
    for (U32 i=0; i<m->m_numNpc; ++i) {
        auto n = sub_00c9250(m,i);
        if (n && !mgrCall<bool>(n,0x6c0))
            // Q14: Widen the NPC index before comparing it to the signed remainder.
            sub_00b6100((Character*)n,I64(i) == mgrAt<I64>(g_156a480,0x30) % m->m_numNpc);
    }
}

// @func 0x000caf10
void AssignToPost(Unk_NpcManager* m,Character* n,const void* post)
{
    RECON_ASSERT(n,"pNpc",MANAGER_FILE,"AssignToPost",0x36f);
    auto i = npcIndex(m,mgrAt<U32>(n,0x8c));
    if (i>=0 && (U32)i<m->m_numNpc)
        __builtin_memcpy((U8*)m+0x150+i*64,post,64);
}

// @func 0x000cb010
I32 sub_00cb010(Unk_NpcManager* m,Character* n)
{
    return npcIndex(m,mgrAt<U32>(n,0x8c));
}

// @func 0x000cbb10
void sub_00cbb10(Unk_NpcManager* m)
{
    auto job = (Unk_CastJob*)((U8*)m+0x380);
    if (sub_0935fa0(job))
        sub_0927f80(job);
}

// @func 0x000cbdc0
void sub_00cbdc0(Unk_NpcManager* m,void* out)
{
    auto& count = mgrAt<I32>(out,0);
    count = 0;
    for (U32 i=0; i<m->m_numNpc; ++i) {
        auto p = sub_00c9250(m,i);
        if (!p || mgrCall<bool>(p,0x6c0) || !sub_00c0c80((Character*)p))
            continue;
        auto planner = mgrAt<Unk_SearchPathPlanner*>(mgrAt<void*>(p,0xf40),0x120);
        if (sub_0220ad0(planner)) {
            auto path = GetBestTranslatedSearchGraphPath(planner);
            // Q14: Sign-extend the path index before scaling it into the 16-entry table.
            mgrAt<void*[16]>(out,8)[count++] = path;
            RECON_ASSERT((U32)count<=16,"m_npcCount >= 0 && m_npcCount <= kMaxNpcCount",
                         ".\\game/ai/knowledge/search-path-planner.h","AddSingleNpcPath",0x13f);
        }
    }
}

// @func 0x000cbeb0
void sub_00cbeb0(Unk_NpcManager* m)
{
    for (U32 i=0; i<m->m_numNpc; ++i) {
        auto p = sub_00c9250(m,i);
        if (mgrAt<U32>(p,0x30) != 0xa5a63e9b)
            mgrCall<void>(p,0xa98,10000,0);
    }
}

// @func 0x000cc670
U32 sub_00cc670(Unk_NpcManager* m,const Unk_Vec4* pos,Unk_ProcessHandle* out,U32 max)
{
    auto map = mgrAt<void*>(m,0x480);
    return map ? sub_00cc690(map,pos,out,max) : 0;
}

// @func 0x000cd060
void sub_00cd060(Unk_NpcManager* m,void* input,U32 n,U32 limit)
{
    if (!input || !n || !limit)
        return;
    Unk_AllocContext context = {11};
    auto block = sub_0c81190(0x108,&context);
    mgrAt<void*>(block,0) = input;
    mgrAt<U64>(block,8) = n;
    mgrAt<U64>(block,16) = mgrAt<U64>(m,0x360);
    mgrAt<U64>(block,24) = limit;
    mgrAt<U32>(block,0x100) = 3;
    Unk_JobDesc job = {};
    job.field_00 = sub_0277220;
    job.field_08 = (U64)block;
    sub_0c6ad30(&job,1,&mgrAt<Unk_JobHandle*>(m,0x368),"",0,"",3,0x3f);
}

// @func 0x000cd310
void sub_00cd310(Unk_NpcManager* m)
{
    auto& delta = mgrAt<float>(m,0xc);
    delta = GetProcessDeltaTime();
    if (mgrAt<float>(sub_0a74fc0(),0x18)!=0) {
        push109((U8*)m+0x10,delta*1000.f);
        auto& count = mgrAt<U32>(g_15761d0,0x130);
        if (auto ring = mgrAt<void*>(g_15761d0,0x128))
            push109(ring,count);
        count = 0;
    }
}

// @func 0x000ce3b0
void sub_00ce3b0(Unk_NpcManager* m)
{
    auto& enabled = mgrAt<U32>(m,0x537c);
    enabled = 0;
    U32 eligible = 0;
    for (U32 i=0; i<m->m_numNpc; ++i) {
        auto p = sub_00c9250(m,i);
        if (p && Unk_TypeRecordIsA(p->field_38,&g_15790d0) && !mgrCall<bool>(p,0x6c0)) {
            // Q14: Update the enabled count before advancing the total eligible count.
            if (mgrAt<U32>(p,0x44c8)==1)
                ++enabled;
            ++eligible;
        }
    }
    mgrAt<U32>(m,0x5380) = eligible>2 ? eligible/2 : 0;
}

// @func 0x000cf220
void sub_00cf220(void*)
{

}

// @func 0x000cf230
void sub_00cf230(Unk_NpcManager* m)
{
    sub_00cbf10(m);
    auto& count = mgrAt<U32>(m,0x5408);
    for (U32 i=0; i<count; ++i) {
        auto h = mgrAt<Unk_ProcessHandle>(m,0x5388+i*16);
        sub_0a7f5c0(h.m_pRec,h.m_id);
    }
    count = 0;
    auto& pending = mgrAt<I32>(m,0x540c);
    if (pending>=0) {
        Process* result = nullptr;
        RestoreFromLimbo(m,pending,0,&result);
        pending = -1;
    }
}

// @func 0x000cfcd0
I32 sub_00cfcd0(const void* a,const void* b)
{
    auto x = _mm_loadu_ps((const float*)a);
    auto y = _mm_loadu_ps((const float*)b);
    if (_mm_movemask_ps(_mm_cmplt_ps(x,y)) == 15)
        return -1;
    return _mm_movemask_ps(_mm_cmplt_ps(y,x)) == 15;
}

// @func 0x000cfe80
void sub_00cfe80(Unk_NpcManager* m,U32 id,bool flag)
{
    // Q14: Shift the flag before merging it with the current bits.
    if (auto p = findLimboByIndex(m,id))
        p[0x44] = (flag<<4) | (p[0x44]&~16);
}

// @func 0x000cfee0
void* sub_00cfee0(Unk_NpcManager* m,U32 id)
{
    return findLimbo(m,id);
}

// @func 0x000cff20
void* sub_00cff20(Unk_NpcManager* m,Character* n,U32 id)
{
    return zoneFor(m,n,id);
}

// @func 0x000cff90
void sub_00cff90(Unk_NpcManager* m,Character* n,U32 id,U32 region)
{
    if (auto zone = zoneFor(m,n,id)) {
        setRegion109(zone,region);
        if (n)
            sub_00b86e0(n);
    }
}

// @func 0x000d0030
void sub_00d0030(Unk_NpcManager* m,Character* n,U32 id,EntitySpawner* spawner,float radius)
{
    if (auto zone = zoneFor(m,n,id)) {
        setSpawner109(zone,spawner,radius);
        if (n)
            sub_00b86e0(n);
    }
}

// @func 0x000d00e0
void sub_00d00e0(Unk_NpcManager* m,Character* n,U32 id,const BoundFrame& frame,float radius)
{
    if (auto zone = zoneFor(m,n,id)) {
        setFrame109(zone,BoundFrame(frame),radius);
        if (n)
            sub_00b86e0(n);
    }
}

// @func 0x000d01b0
bool sub_00d01b0(Unk_NpcManager* m,Character* n,U32 id,I32 method)
{
    if (auto zone = zoneFor(m,n,id)) {
        if (method && mgrAt<I32>(zone,0))
            return false;
        updateMethod109(zone,method);
    }
    return true;
}

// @func 0x000d0240
void sub_00d0240(Unk_NpcManager* m,Character* n,U32 id,Unk_ProcessHandle h,float radius)
{
    if (auto zone = zoneFor(m,n,id)) {
        setFollow109(zone,radius,h.m_pRec,h.m_id);
        if (n)
            sub_00b86e0(n);
    }
}

// @func 0x000d0300
void sub_00d0300(Unk_NpcManager* m,Character* n,U32 id)
{
    if (auto zone = zoneFor(m,n,id)) {
        clearZone109(zone);
        if (n)
            sub_00b86e0(n);
    }
}

// @func 0x000d0390
void KillNpc(Unk_NpcManager* m,Character* n,U32 id)
{
    if (n) {
        sub_0a7f5b0((Process*)n);
        return;
    }
    for (int i=0; i<numLimbo(m); ++i) {
        auto p = limbo(m,i);
        RECON_ASSERT(mgrAt<Unk_Binding>(p,0x100).sub_0a7b770(),
                     "limboRecord.m_defendPoint.GetBinding().IsSignatureValid()",MANAGER_FILE,"KillNpc",0x88c);
        auto frame = zoneFrame109(p+0x50);
        RECON_ASSERT(mgrAt<Unk_Binding>(&frame,0).sub_0a7b770(),
                     "limboRecord.m_zoneInfo.m_zone.GetBoundFrame().GetBinding().IsSignatureValid()",
                     MANAGER_FILE,"KillNpc",0x88d);
        if (mgrAt<U32>(p,4) == id) {
            RemoveLimboRecord(m,i);
            return;
        }
    }
}

// @func 0x000d08f0
void sub_00d08f0(Unk_NpcManager* m,U32 id,I32 value,bool all)
{
    if (auto p = findLimbo(m,id)) {
        mgrAt<I32>(p,0x168) = value;
        mgrAt<I32>(p,0x164) = value;
        if (all)
            mgrAt<I32>(p,0x160) = value;
    }
}

// @func 0x000d0950
void sub_00d0950(Unk_NpcManager* m,Character* n,U32 id,bool flag)
{
    if (n) {
        auto& bits = mgrAt<U64>(n,0xcd0);
        bits = (bits & ~(1ull<<48)) | (U64(flag)<<48);
    } else if (auto p = findLimbo(m,id))
        p[0x44] = (p[0x44]&~8) | (flag<<3);
}

// @func 0x000d09e0
void sub_00d09e0(Unk_NpcManager* m,Character* n,U32 id,void* frame)
{
    if (n) {
        auto p = (Process*)n;
        Unk_BoxedValue out,args[4] = {};
        args[0].m_type = 13;
        sub_0becb40((void**)&args[0].m_value,frame);
        sub_0a71ca0(&out,nullptr,0,0xcf3b6eae,p->m_pHandle,p->field_8c,args,args+1,args+2,args+3);
    } else if (auto p = findLimbo(m,id)) {
        p[0x44] |= 2;
        mgrAt<BoundFrame>(p,0x100) = *(BoundFrame*)frame;
    }
}

// @func 0x000d0af0
void sub_00d0af0(Unk_NpcManager* m,Character* n,U32 id)
{
    if (n) {
        auto p = (Process*)n;
        Unk_BoxedValue out, args[4] = {};
        sub_0a71ca0(&out,nullptr,0,0xe69206fd,p->m_pHandle,p->field_8c,args,args+1,args+2,args+3);
    } else if (auto p = findLimbo(m,id))
        p[0x44] &= ~2;
}

// @func 0x000d10e0
bool sub_00d10e0(Unk_NpcManager* m,Character* n,U32 id,Process* target,const Unk_Vec4* pos,I32 mode,bool flag,const void* details)
{
    if (!target)
        return false;
    Awareness109 rec;
    rec.targetId = target->field_a8;
    rec.mode = mode;
    rec.pos.m = pos ? pos->m : _mm_setzero_ps();
    rec.flags = 1 | (flag<<1) | ((pos!=nullptr)<<2) | ((details!=nullptr)<<3);
    if (details)
        __builtin_memcpy(rec.data,details,24);
    if (n) {
        ApplyAwarenessRecord(m,n,&rec);
        return true;
    }
    auto entry = findLimbo(m,id);
    if (!entry)
        return false;
    sub_00d0e90(entry,&rec);
    return true;
}

// @func 0x000d1380
Unk_ProcessHandle sub_00d1380(Unk_NpcManager* m,U32 index)
{
    // Q14: Keep the record and ID in separate locals so the empty handle clears the ID first.
    RECON_ASSERT(index<8,"index < kMaxNpcCount",MANAGER_FILE,"GetNpcHandle",0xd9f);
    RECON_ASSERT(index<m->m_numNpc,"index < GetNumNpc()",MANAGER_FILE,"GetNpcHandle",0xda0);
    Unk_ProcessHandleRec* rec = nullptr;
    U32 id = 0;
    if (index < m->m_numNpc) {
        const auto& h =
            reinterpret_cast<const Unk_ProcessHandle*>(reinterpret_cast<const U8*>(m)+0xc8)[index];
        rec = h.m_pRec;
        id = h.m_id;
    }
    return {rec, id};
}

// @func 0x000d15f0
void sub_00d15f0(Unk_NpcManager* m)
{
    Unk_ScopedProcessWriteLock lock("",0,"");
    for (U32 i=0; i<m->m_numNpc; ++i)
        if (auto p = sub_00c9250(m,i))
            sub_00ba320(p);
}

// @func 0x000d1650
void sub_00d1650(void*)
{

}

// @func 0x000d1660
bool sub_00d1660(Unk_NpcManager* m,Process* n)
{
    if (npcIndex(m,n->field_8c)>=0)
        return true;
    RemoveDeadLimboNpcsBySpawner(m,mgrCall<U32>(n,0x190));
    if (m->m_numNpc>=8)
        return false;
    NpcListLock109 lock(m);
    auto& h = mgrAt<Unk_ProcessHandle>(m,0xc8+m->m_numNpc*16);
    h.m_pRec = n->m_pHandle;
    h.m_id = n->field_8c;
    auto post = (U8*)m+0x150+m->m_numNpc*64;
    __builtin_memset(post,0,64);
    mgrAt<U32>(post,0x10) = ~0u;
    mgrAt<U32>(post,0x38) = ~0u;
    ++m->m_numNpc;
    return true;
}

// @func 0x000d17d0
void RemoveDeadLimboNpcsBySpawner(Unk_NpcManager* m,U32 id)
{
    if (!id)
        return;
    for (I32 i=0; i<numLimbo(m); ++i) {
        auto p = limbo(m,i);
        validateLimbo109<0x107d>(p, "RemoveDeadLimboNpcsBySpawner");
        if (mgrAt<U32>(p,0)==id && (p[0x44]&1))
            RemoveLimboRecord(m,i--);
    }
}

// @func 0x000d18f0
bool sub_00d18f0(Unk_NpcManager* m,Process* n)
{
    NpcListLock109 lock(m);
    I32 index = npcIndex(m,n->field_8c);
    if (index<0)
        return false;
    auto last = --m->m_numNpc;
    auto& h = mgrAt<Unk_ProcessHandle>(m,0xc8+index*16);
    auto& other = mgrAt<Unk_ProcessHandle>(m,0xc8+last*16);
    h.m_pRec = other.m_pRec;
    h.m_id = other.m_id;
    if ((U32)index!=last)
        __builtin_memcpy((U8*)m+0x150+index*64,(U8*)m+0x150+last*64,64);
    return true;
}

// @func 0x000d2030
U32 sub_00d2030(Unk_NpcManager* m,Unk_ProcessHandle* out)
{
    copyHandles(out,(Unk_ProcessHandle*)((U8*)m+0xc8),m->m_numNpc);
    return m->m_numNpc;
}

// @func 0x000d2060
U32 sub_00d2060(Unk_NpcManager* m,Unk_ProcessHandle* out)
{
    auto count = mgrAt<U32>(m,0x40);
    copyHandles(out,(Unk_ProcessHandle*)((U8*)m+0x48),count);
    return count;
}

// @func 0x000d2690
Process* sub_00d2690(Unk_NpcManager* m,U32 type)
{
    for (U32 i=0; i<m->m_numNpc; ++i) {
        auto p = sub_00c9250(m,i);
        if (p && mgrAt<U32>(p,0x30) == type)
            return p;
    }
    return nullptr;
}

// @func 0x000d26e0
bool sub_00d26e0(Unk_NpcManager* m,Character* n)
{
    if (!n || !sub_07e27b0((NdGameObject*)n))
        return false;
    for (U32 i=0; i<m->m_numNpc; ++i) {
        auto p = sub_00c9250(m,i);
        if (!mgrCall<bool>(p,0x6c0) && mgrCall<Character*>(p,0xb90)==n)
            return true;
    }
    return false;
}

// @func 0x000d2770
void sub_00d2770(Unk_NpcManager* m)
{
    for (U32 i=0; i<m->m_numNpc; ++i) {
        auto p = sub_00c9250(m,i);
        if (p && g_1645f10.sub_07ce550(sub_0062b50(0),faction109(p)))
            mgrCall<void>(p,0xa98,10000,0);
    }
}

// @func 0x000d28f0
void sub_00d28f0(Unk_NpcManager* m)
{
    for (U32 i=0; i<m->m_numNpc; ++i) {
        auto p = sub_00c9250(m,i);
        if (p && g_1645f10.sub_07ce520(sub_0062b50(0),faction109(p)))
            sub_0a7f5b0(p);
    }
}

// @func 0x000d3080
I32 sub_00d3080(const void* a,const void* b)
{
    float d = mgrAt<float>(a,0x10)-mgrAt<float>(b,0x10);
    return d==0 ? 0 : d>0 ? 1 : -1;
}

// File-local: the setting value and duration sit in 8-aligned slots (rbp-8, rbp-0x10 [V 0xd30bf]),
// the stack placement of a class object, as in camera-strafe.cpp.  INFERRED: a 4-byte wrapper;
// UNRESOLVED: the original types.
struct Unk_NpcMgrSettingWord { U32 m_value; };

// @func 0x000d30b0
void sub_00d30b0(Unk_NpcManager* m,U32 id)
{
    Unk_NpcMgrSettingWord idWord;
    idWord.m_value = id;
    auto& value = mgrAt<U32>(m,0x536c);
    value = id;
    mgrAt<U32>(m,0x5378) = mgrAt<U32>(g_156a480,0x38)-1;
    Unk_NpcMgrSettingWord duration;
    duration.m_value = 0;
    sub_0bca830(0x088721b3,&value,&idWord.m_value,100,(const I32*)&duration.m_value,1.f);
}

// @func 0x000d3110
U32 sub_00d3110(Unk_NpcManager* m)
{
    return mgrAt<U32>(m,0x536c);
}

// @func 0x000d3120
void sub_00d3120(Unk_NpcManager* m,U32 index)
{
    mgrAt<U32>(m,0x5368) |= 1u<<(index&31);
}

// @func 0x000d3140
bool sub_00d3140()
{
    auto p = sub_049c630(0);
    if (!p)
        return false;
    Unk_AiProcessHandle out = {};
    Unk_AiVec4 sphere(_mm_blend_ps(mgrAt<BoundFrame>(p,0xd0).GetLocatorWs().m_pos.m,_mm_set1_ps(20.f),8));
    RECON_ASSERT(g_161f5c0,"s_pAiPotentialTargets","../../shared/src\\ailib/util/potential-targets.h","Get",0x17);
    return g_161f5c0->sub_06e1810(sphere,&out,1,faction109(p))!=0;
}

// @func 0x000d3680
I32 sub_00d3680(Unk_NpcManager* m,U32 pid)
{
    return npcIndex(m,pid);
}

// @func 0x000d36f0
void sub_00d36f0(Unk_NpcManager* m,Character* n)
{
    auto& stamp = factionStamp(m,n);
    stamp = mgrAt<I32>(mgrAt<void*>(n,0xb0),0x10);
}

// @func 0x000d3740
bool sub_00d3740(Unk_NpcManager* m,Character* n)
{
    auto stamp = factionStamp(m,n);
    auto now = mgrAt<U32>(mgrAt<void*>(n,0xb0),0x10);
    return I32(now-stamp) > I32(mgrAt<float>(g_15761d0,0x100)*300);
}

// @func 0x000d37b0
float sub_00d37b0(Character* n)
{
    auto p = sub_049c630(0);
    if (!p)
        return 0;
    auto pos = mgrAt<BoundFrame>(n,0xd0).GetLocatorWs().m_pos;
    auto d = pos.m-mgrAt<BoundFrame>(p,0xd0).GetLocatorWs().m_pos.m;
    float t = _mm_cvtss_f32(UnkV_Dot3(d,d))/100;
    return 1-__builtin_fminf(1,__builtin_fmaxf(0,t));
}

// @func 0x000d3860
bool sub_00d3860(Character* n)
{
    auto child = mgrAt<Behavior*>(mgrAt<void*>(n,0xf00),0x28);
    if (!child)
        return false;
    Unk_BoxedValue args[4] = {};
    auto result = sub_010e2b0(child,(Unk_BehaviorRunner*)n,0x5ff3b8cf,args,args+1,args+2,args+3);
    return result.m_value.m_type && (U8)result.m_value.m_value;
}

// @func 0x000d3900
bool sub_00d3900(Unk_NpcManager* m,Character* n)
{
    auto player = sub_049c630(0);
    if (!player)
        return false;
    auto cur = mgrCall<Process*>(player,0x7f8);
    if (cur && sub_05d51e0(cur)==(Character*)player && (sub_05d4110(cur)[0x18]&0x40))
        return false;
    if (!n || mgrCall<bool>(n,0x6c0))
        return false;
    auto ptr = mgrAt<void**>(n,0xf78);
    if (ptr && *ptr)
        return sub_01b3c10(*ptr,n);
    return !sub_00b0c10(n) && !sub_06ff670(0x978cf711,faction109(n));
}

// @func 0x000d39e0
bool sub_00d39e0(Unk_NpcManager* m,Character* n,U32 id)
{
    return sub_06ff670(id,faction109(n));
}

// @func 0x000d39f0
I32 sub_00d39f0(const void* a,const void* b)
{
    if (!!mgrAt<U8>(a,0x14) != !!mgrAt<U8>(b,0x14))
        return mgrAt<U8>(a,0x14) ? -1 : 1;
    if (!!mgrAt<U8>(a,0x15) != !!mgrAt<U8>(b,0x15))
        return mgrAt<U8>(a,0x15) ? 1 : -1;
    auto x = mgrAt<I32>(a,0x10), y = mgrAt<I32>(b,0x10);
    return x<y ? -1 : x>y;
}

// @func 0x000d3a60
void sub_00d3a60(Unk_NpcManager* m,Character* n)
{
    if (!n)
        return;
    U32 count = mgrAt<U32>(m,0x537c);
    auto limit = mgrAt<U32>(m,0x5380);
    auto& enabled = mgrAt<U32>(n,0x44c8);
    // Q14: Share the count update across the two limit checks.
    U32 next = count;
    if (enabled == 1) {
        if (count <= limit)
            return;
        enabled = 0;
        --count;
    } else {
        if (count >= limit)
            return;
        ++count;
        enabled = 1;
    }
    mgrAt<U32>(m,0x537c) = count;
}

// @func 0x000d3ab0
I32 sub_00d3ab0(const void* a,const void* b)
{
    if (!mgrAt<U32>(a,0x18))
        return mgrAt<U32>(b,0x18) ? -1 : 0;
    if (!mgrAt<U32>(b,0x18))
        return 1;
    // The head of each element is read as one 8-byte word: the flag is its low byte (+0), the
    // value its high dword (+4) [V 0xd3ac2, shr 0x20].
    // UNRESOLVED: the original type of the 8-byte head.
    U64 x = mgrAt<U64>(a,0), y = mgrAt<U64>(b,0);
    if ((U8)x) {
        if (!(U8)y)
            return 1;
    } else if ((U8)y) {
        return -1;
    }
    if ((I32)(x>>32) < (I32)(y>>32))
        return -1;
    return (I32)(x>>32) > (I32)(y>>32);
}

// @func 0x000d3d00
Unk_NpcLimboRecord* GetLimboRecord(Unk_NpcManager* m,I32 i)
{
    RECON_ASSERT(i>=0 && i<numLimbo(m),"index >= 0 && index < m_limboState.m_numRecords",
                 MANAGER_FILE,"GetLimboRecord",0xffd);
    return (Unk_NpcLimboRecord*)limbo(m,i);
}

// @func 0x000d40f0
void RemoveLimboNpcsByUserId(Unk_NpcManager* m,U32 id)
{
    if (!id)
        return;
    for (I32 i=0; i<numLimbo(m); ++i) {
        auto p = limbo(m,i);
        validateLimbo109<0x1069>(p, "RemoveLimboNpcsByUserId");
        if (mgrAt<U32>(p,4)==id)
            RemoveLimboRecord(m,i--);
    }
}

// @func 0x000d4210
void sub_00d4210(Unk_NpcManager* m)
{
    for (I32 i=0; i<numLimbo(m); ++i)
        limbo(m,i)[0x44] |= 4;
}

// @func 0x000d4250
void sub_00d4250(Unk_NpcManager* m)
{
    for (I32 i=0; i<numLimbo(m); ++i) {
        auto p = limbo(m,i);
        for (int j=0; j<4; ++j)
            if (p[0x1a0+j*0x40]&1)
                mgrAt<U32>(p,0x18c+j*0x40) = 0;
    }
}

// @func 0x000d42c0
void sub_00d42c0(Unk_NpcManager* m,U32 id)
{
    for (U32 i=0; i<m->m_numNpc; ++i) {
        auto p = sub_00c9250(m,i);
        if (p && p->field_a8 == id) {
            sub_00cfd00(m,(Character*)p);
            return;
        }
    }
}

// @func 0x000d4320
bool sub_00d4320(Unk_NpcManager* m,Character* n,U32 id)
{
    if (n)
        return mgrAt<U16>(n,0xcd8)&2;
    auto p = findLimbo(m,id);
    return p && (p[0x44]&4);
}

// @func 0x000d4380
U32 sub_00d4380(Unk_NpcManager* m,Character* n,U32 id)
{
    if (n)
        return mgrAt<U32>(n,0xcec);
    auto p = findLimbo(m,id);
    return !p ? 0 : (p[0x44]&1) ? 2 : mgrAt<U32>(p,0x40);
}

// @func 0x000d4bd0
bool sub_00d4bd0(Unk_NpcManager* m,U32 id,Process** out)
{
    *out = nullptr;
    for (I32 i=numLimbo(m)-1; i>=0; --i) {
        auto p = limbo(m,i);
        validateLimbo109<0x11f1>(p, "TryRestoreNpcFromLimbo");
        if (mgrAt<U32>(p,4)==id)
            return RestoreFromLimbo(m,i,nullptr,out);
    }
    return false;
}

// @func 0x000d4d10
bool sub_00d4d10(Unk_NpcManager* m,U32 id,const Locator* loc,Process** out)
{
    *out = nullptr;
    for (I32 i=numLimbo(m)-1; i>=0; --i) {
        auto p = limbo(m,i);
        validateLimbo109<0x1205>(p, "TryRestoreSpawnerFromLimbo");
        if (mgrAt<U32>(p,0)==id)
            return RestoreFromLimbo(m,i,loc,out);
    }
    return false;
}

// @func 0x000d4e50
bool sub_00d4e50(Unk_NpcManager* m,U32 id,bool dead)
{
    for (I32 i=0; i<numLimbo(m); ++i) {
        auto p = limbo(m,i);
        validateLimbo109<0x1217>(p, "IsAliveOrDeadInLimbo");
        if (mgrAt<U32>(p,0)==id)
            return (p[0x44]&1)==dead;
    }
    return false;
}

// @func 0x000d4f80
void LogoutSpawner(Unk_NpcManager* m,EntitySpawner* spawner)
{
    for (I32 i=numLimbo(m)-1; i>=0; --i) {
        auto p = limbo(m,i);
        validateLimbo109<0x122a>(p, "LogoutSpawner");
        if (mgrAt<U32>(p,0)==spawner->m_nameId)
            RemoveLimboRecord(m,i);
    }
}

// @func 0x000d5610
void RestoreCheckpoint(Unk_NpcManager* m,const void* data)
{
    __builtin_memcpy((U8*)m+0x550,data,0x4e10);
    for (I32 i=0; i<numLimbo(m); ++i) {
        auto p = limbo(m,i);
        mgrAt<void*>(p,0x58) = nullptr;
        validateLimbo109<0x1277>(p, "RestoreCheckpoint");
        if (!sub_07a0730(Unk_GetLevelMgr(),mgrAt<U32>(p,0)))
            RemoveLimboRecord(m,i--);
        else if ((p[0x44]&0x11)==0x11) {
            Process* out = nullptr;
            RestoreFromLimbo(m,i,nullptr,&out);
        }
    }
}

// @func 0x000d5900
Unk_NpcManager* sub_00d5900()
{
    return &g_15700c0;
}

// @func 0x000d5910
I32 sub_00d5910(const void* a,const void* b)
{
    if (mgrAt<U8>(a,0x50)) {
        if (!mgrAt<U8>(b,0x50))
            return -1;
    } else if (mgrAt<U8>(b,0x50)) {
        return 1;
    }
    if (mgrAt<U32>(a,0) < mgrAt<U32>(b,0))
        return -1;
    return mgrAt<U32>(b,0) < mgrAt<U32>(a,0);
}

// @func 0x000d5950
void sub_00d5950(void*)
{

}

// @func 0x000d5960
void* sub_00d5960()
{
    return g_1570080;
}

// @func 0x000d5970
void sub_00d5970(void*)
{

}

// @func 0x000d5980
void* sub_00d5980()
{
    return g_1570088;
}

// @func 0x000d5990
void* sub_00d5990()
{
    return g_1570098;
}

// @func 0x000d59a0
void* sub_00d59a0()
{
    return g_15700a8;
}

// @func 0x000d5ef0
void sub_00d5ef0(void* p)
{
    ::operator delete(p);
}

// @func 0x000d5f00
U32 sub_00d5f00(void*)
{
    Unk_NpcManagerAccess access;
    return access.m_pMgr->m_numNpc;
}

// @func 0x000d60a0
void sub_00d60a0(void* p)
{
    ::operator delete(p);
}

#include "unk/text.h"
extern "C" int snprintf(char*,size_t,const char*,...);
void* sub_0bc4c30(U32);
I32 sub_01061e0(NdGameObject*);
static void* snapshot109(Unk_ProcessHandle h,bool npc)
{
    auto p = Unk_ProcessFromHandleNoMark(h.m_pRec,h.m_id);
    if (!p || !p->field_80 || !sub_0a73a90((const ProcessSnapshot*)p->field_80))
        return nullptr;
    auto type = npc ? sub_00c6a30() : sub_0a73930();
    auto snap = p->field_80;
    return snap && Unk_TypeRecordIsA(mgrAt<void*>(snap,8),type) ? snap : nullptr;
}

extern U8 g_15f5110[];
struct Unk_TaskNode;
Unk_TaskNode* sub_0835960(void*,bool);
Character* sub_05d51c0(void*);
void sub_0c6a740(Unk_JobHandle*);
void sub_0c6a820(Unk_JobHandle*,I64);
void sub_00c2820(Character*,void*,U32);
void sub_00b47b0(Character*);
void sub_00b47d0(Character*,bool);
void sub_00cca80();
void sub_01a72d0(void*);
void sub_01a7430(void*);
struct Unk_ExposureMapMgr;
extern Unk_ExposureMapMgr g_1678cb0;
void sub_084f2d0(Unk_ExposureMapMgr*);
void sub_086d590(Unk_NavCharacter*);
void sub_01b2e50();
void sub_00cb080(Unk_NpcManager*);
void sub_00cd550(Unk_NpcManager*);

static void wait109(Unk_JobHandle*& job,const char* fn,int line)
{
    RECON_ASSERT(g_1575510.m_owner && g_1575510.m_count==1,
                 "m_singletonLock.IsLocked() && m_singletonLock.GetRefCount() == 1",
                 MANAGER_FILE,fn,line);
    releaseManager();
    sub_0c6b090(job,0,0);
    acquireManager();
}

static void notify109(Process* p)
{
    Unk_BoxedValue out,args[4] = {};
    sub_0a71ca0(&out,nullptr,0,0xf57ba7ff,p->m_pHandle,p->field_8c,args,args+1,args+2,args+3);
}

#include "unk/memory.h"
void sub_00c23b0(Character*,I32);
void sub_06da0e0(void*);
I32 sub_06d3670(void*,Unk_ProcessHandleRec*,U32,I32,bool);
void sub_06d2bc0(void*,void*,void*);
bool sub_0bebb00(const void*,U32);
void zoneInit109(void*) asm("_ZN8Unk_ZoneC2Ev");
void frameInit109(void*) asm("_ZN10BoundFrameC2Ev");
void sub_00d4730(Unk_NpcManager*,Character*,U8*);
void AddLimboRecord(Unk_NpcManager*,U8*);

static void initLimbo109(U8* r)
{
    mgrAt<U64>(r,0) = 0;
    mgrAt<U32>(r,8) = ~0u;
    r[12] = sub_0062b40();
    mgrAt<U32>(r,16) = 0;
    mgrAt<Unk_Vec4>(r,0x20).m = _mm_setzero_ps();
    mgrAt<Unk_Vec4>(r,0x30).m = _mm_set_ps(1,0,0,0);
    mgrAt<U64>(r,0x40) = 0;
    zoneInit109(r+0x50);
    mgrAt<U64>(r,0xe8) = 0;
    mgrAt<U32>(r,0xf0) = 0;
    frameInit109(r+0x100);
    mgrAt<U64>(r,0x160) = 0;
    mgrAt<U32>(r,0x168) = 0;
    for (int i=0; i<4; ++i)
        r[0x1a0+i*0x40] &= ~1;
}
inline void* operator new(size_t,void* p) noexcept {return p;}

template<bool construct = false>
static void copyLimbo109(U8* dst,const U8* src)
{
    if (dst==src)
        return;
    __builtin_memcpy(dst,src,construct ? 16 : 13);
    mgrAt<U32>(dst,0x10) = mgrAt<U32>(src,0x10);
    __builtin_memcpy(dst+0x20,src+0x20,0x28);
    mgrAt<U32>(dst,0x50) = mgrAt<U32>(src,0x50);
    __builtin_memcpy(dst+0x58,src+0x58,construct ? 0x18 : 0x14);
    if (construct)
        new(dst+0x70) BoundFrame(mgrAt<BoundFrame>(src,0x70));
    else
        mgrAt<BoundFrame>(dst,0x70) = mgrAt<BoundFrame>(src,0x70);
    mgrAt<U64>(dst,0xd0) = mgrAt<U64>(src,0xd0);
    __builtin_memcpy(dst+0xe0,src+0xe0,0x18);
    if (construct)
        new(dst+0x100) BoundFrame(mgrAt<BoundFrame>(src,0x100));
    else
        mgrAt<BoundFrame>(dst,0x100) = mgrAt<BoundFrame>(src,0x100);
    __builtin_memcpy(dst+0x160,src+0x160,12);
    for (int i=0; i<4; ++i)
        __builtin_memcpy(dst+0x170+i*0x40,src+0x170+i*0x40,0x31);
}

#include "unk/ai-coordinator.h"
void sub_0bee270(ResolvedLook*);
void setupSpawn109(void*,Unk_SpawnInfo_14ed1f0*) asm("_ZN12NpcSpawnInfo5SetupEP21Unk_SpawnInfo_14ed1f0");
U8 spawnFaction109(void*,Unk_ProcessSpawnInfo*) asm("_ZN12NpcSpawnInfo11sub_01a7820EP20Unk_ProcessSpawnInfo");
const Unk_Zone* sub_00b8640(Character*);
U32 sub_08682a0(const Unk_NavCharacter*);
U32 sub_086a2e0(Unk_NavCharacter*);
I32 sub_00993e0(Character*);

static void playerDistance109(void* state,int index,const Unk_Vec4& origin,Process* p)
{
    auto diff = origin.m - mgrAt<BoundFrame>(p,0xd0).GetLocatorWs().m_pos.m;
    auto d = diff*diff;
    auto squared = _mm_set1_ps((d[0]+d[1])+d[2]);
    mgrAt<Unk_Vec4>(state,0x10+index*16).m = squared;
    auto& nearest = mgrAt<Unk_Vec4>(state,0);
    nearest.m = _mm_min_ps(nearest.m,squared);
}

// @func 0x000c9870
void sub_00c9870(Unk_NpcManager* m,Character* excluded)
{
    if (g_15f5110[0x71] || !sub_0835960(g_164a780,false))
        return;
    for (U32 i=0; i<m->m_numNpc; ++i) {
        auto p = sub_00c9250(m,i);
        if (!p || mgrCall<bool>(p,0x6c0) || p==(Process*)excluded)
            continue;
        if (Unk_TypeRecordIsA(p->field_38,&g_15790d0) &&
            mgrAt<U8>(sub_0133640((Character*)p),0xa2))
            continue;
        auto action = mgrCall<void*>(p,0x7f8);
        if (action && (sub_05d51e0(action)==excluded || sub_05d51c0(action)==excluded))
            continue;
        notify109(p);
        mgrCall<void>(mgrCall<void*>(p,0x370),0xc8);
        auto props = mgrAt<void*>(p,0xf28);
        for (U32 j=0; j<mgrAt<U32>(props,0x38); ++j)
            if (auto prop = sub_07a9990(props,j))
                notify109(prop);
    }
    auto player = sub_049c630(0);
    if (player && player!=(Process*)excluded)
        mgrAt<U8>(player,0x1372) = 1;
}

// @func 0x000caa70
void GatherPostAnalyzers(Unk_NpcManager* m)
{
    auto& job = mgrAt<Unk_JobHandle*>(m,0x5420);
    if (!job)
        return;
    wait109(job,"GatherPostAnalyzers",0xfe0);
    job = nullptr;
    auto& count = mgrAt<U32>(m,0x508);
    for (U32 i=0; i<count; ++i) {
        auto result = mgrAt<void*>(m,0x488+i*8);
        auto n = sub_0095ba0(Unk_ProcessFromHandle(mgrAt<Unk_ProcessHandle>(result,8)));
        if (n && !mgrCall<bool>(n,0x6c0))
            sub_00c2820(n,mgrAt<void*>(mgrAt<void*>(result,0),0x18),mgrAt<U32>(result,0x18));
    }
    count = 0;
}

// @func 0x000cac90
void GatherPostGenerators(Unk_NpcManager* m)
{
    auto& job = mgrAt<Unk_JobHandle*>(m,0x5410);
    if (!job)
        return;
    auto& signal = mgrAt<Unk_JobHandle*>(m,0x5418);
    RECON_ASSERT(signal,"m_pPostGeneratorProcessSignal",MANAGER_FILE,"GatherPostGenerators",0xf01);
    __sync_lock_test_and_set(&mgrAt<I64>(signal,0x20),0);
    sub_0c6a820(signal,0);
    wait109(job,"GatherPostGenerators",0xf04);
    job = nullptr;
    sub_0c6a740(signal);
    signal = nullptr;
}

// @func 0x000cb550
void GetNpcSearchCoordinators(Unk_NpcManager* m,void** coords,I32* count)
{
    RECON_ASSERT(coords,"arrCoords != NULL",MANAGER_FILE,"GetNpcSearchCoordinators",0x473);
    RECON_ASSERT(count,"iNumCoords != NULL",MANAGER_FILE,"GetNpcSearchCoordinators",0x474);
    *count = 0;
    for (U32 i=0; i<m->m_numNpc; ++i) {
        auto p = sub_00c9250(m,i);
        if (!p || (mgrCall<bool>(p,0x6c0) && !(mgrAt<U8>(p,0x5f1)&2)))
            continue;
        auto coord = mgrAt<void*>(p,0xeb8);
        if (!coord)
            continue;
        int j = 0;
        for (; j<*count; ++j) {
            RECON_ASSERT(coords,"arrCoords != NULL",MANAGER_FILE,"FindCoordInArray",0x450);
            if (coords[j]==coord)
                break;
        }
        if (j==*count)
            coords[(*count)++] = coord;
    }
}

// @func 0x000cc8b0
void sub_00cc8b0(Unk_NpcManager* m)
{
    mgrAt<I32>(m,4) = 0;
    auto& first = mgrAt<I32>(m,8);
    I32 count = m->m_numNpc;
    if (++first>=count)
        first = 0;
    Process* ordered[8] = {};
    int used = 0;
    for (int i=first; i<count; ++i)
        ordered[used++] = sub_00c9250(m,i);
    for (int i=0; i<first; ++i)
        ordered[used++] = sub_00c9250(m,i);
    if (count>0 && ordered[0] && (mgrAt<U32>(ordered[0],0x40)&0x8004)==0x8000) {
        sub_0a7e220(ordered[0],"",0,"");
        sub_00b47b0((Character*)ordered[0]);
        sub_0a7e280("",0,"");
    }
    for (int i=0; i<count; ++i) {
        auto p = ordered[i];
        if (p && (mgrAt<U32>(p,0x40)&0x8004)==0x8000) {
            bool update = !(i&3) || mgrAt<U8>(p,0xce0);
            sub_0a7e220(p,"",0,"");
            sub_00b47d0((Character*)p,update);
            sub_0a7e280("",0,"");
        }
    }
    RECON_ASSERT(g_161f5c0,"s_pAiPotentialTargets","../../shared/src\\ailib/util/potential-targets.h","Get",0x17);
    g_161f5c0->sub_06e1d10();
    sub_00cca80();
}

// @func 0x000cd150
void ProcessVisionChecksResults(Unk_NpcManager* m)
{
    if (!mgrAt<void*>(m,0x360))
        return;
    auto& time = mgrAt<U32>(m,0x478);
    RECON_ASSERT(time==mgrAt<U32>(g_156a480,0x130),"m_visionJobStateTime == pClock->GetCurTime()",
                 MANAGER_FILE,"ProcessVisionChecksResults",0x5b3);
    auto& job = mgrAt<Unk_JobHandle*>(m,0x368);
    if (job)
        wait109(job,"ProcessVisionChecksResults",0x5b8);
    for (U32 i=0; i<m->m_numNpc; ++i)
        if (auto p = sub_00c9250(m,i))
            if (auto checks = mgrAt<void*>(p,0xf18)) {
                sub_01a72d0(checks);
                sub_01a7430(checks);
            }
    time = 0;
    __builtin_memset((U8*)m+0x358,0,0x18);
}

// @func 0x000cd410
void sub_00cd410(Unk_NpcManager* m)
{
    sub_084f2d0(&g_1678cb0);
    // Q14: Compare the widened NPC index to the frame remainder.
    for (U32 i=0; i<m->m_numNpc; ++i) {
        auto p = sub_00c9250(m,i);
        if (p && !mgrCall<bool>(p,0x6c0))
            sub_00b6100((Character*)p,I64(i) == mgrAt<I64>(g_156a480,0x30) % m->m_numNpc);
    }
    sub_00cb080(m);
    sub_00cd550(m);
    // Q14: Compare the widened NPC index to the frame remainder.
    for (U32 i=0; i<m->m_numNpc; ++i) {
        auto p = sub_00c9250(m,i);
        if (!p)
            continue;
        auto& flags = mgrAt<U16>(p,0x5f0);
        flags = (I64(i) == mgrAt<I64>(g_156a480,0x30) % m->m_numNpc) | (flags&~1);
        if (mgrAt<U16>(p,0x40)&0x8000) {
            sub_0a7e220(p,"",0,"");
            sub_086d590((Unk_NavCharacter*)p);
            sub_0a7e280("",0,"");
        }
    }
    sub_01b2e50();
}

// @func 0x000ce480
void sub_00ce480(Unk_NpcManager* m)
{
    auto& map = mgrAt<U8*>(m,0x480);
    if (!map)
        return;
    __builtin_memset(map+8,0,0x8800);
    mgrAt<float>(map,0) = mgrAt<float>(g_15761d0,0x1e4);
    for (U32 i=0; i<m->m_numNpc; ++i) {
        auto base = map;
        auto p = sub_00c9250(m,i);
        auto pos = mgrAt<BoundFrame>(p,0xd0).GetLocatorWs().m_pos;
        auto cellSize = _mm_set1_ps(mgrAt<float>(base,0));
        auto reciprocal = _mm_rcp_ps(cellSize);
        reciprocal += reciprocal*(_mm_set1_ps(1)-reciprocal*cellSize);
        auto scaled = pos.m*reciprocal;
        U32 x = (U64)scaled[0], y = (U64)scaled[1], z = (U64)scaled[2];
        U8 hash = x + y*y + z*z*z;
        auto bucket = base + hash*0x88;
        auto& count = mgrAt<U16>(bucket,0x88);
        if (count<8) {
            auto& h = mgrAt<Unk_ProcessHandle>(bucket,8+16*count++);
            h.m_pRec = p->m_pHandle;
            h.m_id = p->field_8c;
        }
    }
}

// @func 0x000cfd00
void sub_00cfd00(Unk_NpcManager* m,Character* n)
{
    if (mgrCall<bool>(n,0x6c0) || !mgrCall<U32>(n,0x190)) {
        sub_0c84610(3);
        sub_0c84640("CANNOT SEND NPC '%s' TO LIMBO\n","");
        return;
    }
    alignas(16) U8 record[0x270] = {};
    initLimbo109(record);
    sub_00d4730(m,n,record);
    AddLimboRecord(m,record);
    mgrAt<U8>(n,0xcd7) |= 0x10;
    auto& count = mgrAt<U32>(m,0x5408);
    auto& h = mgrAt<Unk_ProcessHandle>(m,0x5388+16*count++);
    h.m_pRec = ((Process*)n)->m_pHandle;
    h.m_id = ((Process*)n)->field_8c;
}

// @func 0x000d04c0
void RemoveLimboRecord(Unk_NpcManager* m,I32 index)
{
    RECON_ASSERT(index>=0 && index<numLimbo(m),
                 "iLimboRecord >= 0 && iLimboRecord < m_limboState.m_numRecords",
                 MANAGER_FILE,"RemoveLimboRecord",0x108b);
    auto p = limbo(m,index);
    copyLimbo109(p,limbo(m,numLimbo(m)-1));
    RECON_ASSERT(mgrAt<Unk_Binding>(p,0x100).sub_0a7b770(),
                 "m_limboState.m_records[iLimboRecord].m_defendPoint.GetBinding().IsSignatureValid()",
                 MANAGER_FILE,"RemoveLimboRecord",0x108f);
    auto frame = zoneFrame109(p+0x50);
    RECON_ASSERT(mgrAt<Unk_Binding>(&frame,0).sub_0a7b770(),
                 "m_limboState.m_records[iLimboRecord].m_zoneInfo.m_zone.GetBoundFrame().GetBinding().IsSignatureValid()",
                 MANAGER_FILE,"RemoveLimboRecord",0x1090);
    --mgrAt<I32>(m,0x5350);
}

// @func 0x000d0bd0
bool ApplyAwarenessRecord(Unk_NpcManager* m,Character* n,const Awareness109* rec)
{
    auto knowledge = mgrAt<void*>(n,0xf40);
    auto target = sub_07dbfd0(sub_0a7a3d0(&g_1769bb0,rec->targetId));
    if (!target)
        return false;
    auto pos = (rec->flags&4) ? rec->pos : mgrAt<BoundFrame>(target,0xd0).GetLocatorWs().m_pos;
    auto frame = sub_020ae90().m_value;
    auto options = (rec->flags&8) ? (const void*)rec->data : sub_0bc4c30(0xe63149c5);
    RECON_ASSERTF(options,"pDefaultOptions",MANAGER_FILE,"ApplyAwarenessRecord",0x8db,"*npc-awareness-options-default* not found");
    Unk_AiInferredStimulus stim;
    mgrAt<U8>(&stim,0x81) = 1;
    stim.field_70.m_pRec = nullptr;
    stim.field_70.m_id = 0;
    stim.field_10.m_pRec = ((Process*)target)->m_pHandle;
    stim.field_10.m_id = ((Process*)target)->field_8c;
    stim.field_24 = frame;
    stim.field_20 = sub_01061e0(target);
    mgrAt<U8>(&stim,0x83) = rec->mode!=0;
    stim.field_60 = (stim.field_60&~2u) | (rec->flags&2);
    stim.field_2c = frame;
    U32 kind = mgrAt<U32>(options,8);
    if (kind>=0xfffffffeu) {
        auto c = sub_07be670((Process*)target);
        kind = c ? sub_0106270(mgrCall<void*>(c,0x720)) : 1;
    }
    stim.field_28 = kind;
    stim.field_58 = frame;
    stim.field_30 = pos;
    if (rec->mode==0) {
        auto search = mgrAt<void*>(knowledge,0x118);
        RECON_ASSERT(search,"pSearchKnowledge",MANAGER_FILE,"ApplyAwarenessRecord",0x901);
        mgrAt<U16>(search,4) |= 0x8000;
        mgrAt<float>(search,0x1160) = mgrAt<float>(options,0);
        auto mode = mgrAt<I32>(options,12);
        if (mode!=-1) {
            mgrAt<I32>(search,0x1168) = mode;
            if (!mode) {
                mgrAt<Unk_Vec4>(search,0x1170) = pos;
                mgrAt<U8>(search,6) = (mgrAt<U8>(search,6)&~1) | mgrAt<U8>(options,16);
                mgrAt<float>(search,0x1164) = mgrAt<float>(options,20);
            }
        }
    }
    if (rec->mode!=-1) {
        stim.field_54 = frame;
        stim.field_60 = (stim.field_60&~1u) | (rec->mode==0);
    }
    mgrAt<U8>(&stim,0x80) = mgrAt<U8>(options,4);
    sub_021aeb0(knowledge,&stim);
    // The original sets no return value on this path (it returns whatever sub_021aeb0 left in
    // rax, the old lock word); both callers ignore the result.
    // Falling off the end is undefined in C++, so a value is written here. INFERRED: true.
    return true;
}

// @func 0x000d0e90
void sub_00d0e90(void* entry,const Awareness109* rec)
{
    Awareness109* available = nullptr;
    for (int i=0; i<4; ++i) {
        auto& slot = mgrAt<Awareness109>(entry,0x170+i*0x40);
        if (!(slot.flags&1)) {
            if (!available)
                available = &slot;
        } else if (slot.targetId==rec->targetId) {
            available = &slot;
            break;
        }
    }
    if (available) {
        __builtin_memcpy(available,rec,0x31);
        return;
    }
    for (int i=0; i<4; ++i) {
        auto& slot = mgrAt<Awareness109>(entry,0x170+i*0x40);
        sub_07dbfd0(sub_0a7a3d0(&g_1769bb0,slot.targetId));
        sub_0c84610(2);
        sub_0c84640("Limbo awareness record for: '%s'\n","");
    }
    sub_07dbfd0(sub_0a7a3d0(&g_1769bb0,rec->targetId));
}

// @func 0x000d11c0
U32 sub_00d11c0(Unk_NpcManager* m,U8 faction)
{
    U32 count = 0;
    for (U32 i=0, end=m->m_numNpc; i<end; ++i) {
        auto snap = snapshot109(npcHandle109(m,i),true);
        if (snap && !(mgrAt<U8>(snap,0x655)&8))
            count += mgrAt<U8>(snap,0x1b2)==faction;
    }
    return count;
}

// @func 0x000d1430
U32 sub_00d1430(Unk_NpcManager* m,U8 faction)
{
    U32 count = 0;
    for (U32 i=0, end=m->m_numNpc; i<end; ++i) {
        auto snap = snapshot109(npcHandle109(m,i),true);
        if (snap && !(mgrAt<U8>(snap,0x655)&8))
            count += g_1645f10.sub_07ce520(mgrAt<U8>(snap,0x1b2),faction);
    }
    return count;
}

// @func 0x000d1a20
void OnDeath(Unk_NpcManager* m,Process* n)
{
    auto info = mgrCall<void*>(n,0x138);
    if (!mgrCall<U32>(n,0x190) || g_15dee08[0x32] || (mgrAt<U16>(info,0x50)&0x1000))
        return;
    alignas(16) U8 record[0x270] = {};
    initLimbo109(record);
    mgrAt<U32>(record,4) = n->field_a8;
    mgrAt<U32>(record,0) = mgrCall<U32>(n,0x190);
    mgrAt<Locator>(record,0x20) = mgrAt<BoundFrame>(n,0xd0).GetLocatorWs();
    record[0x44] |= 1;
    validateLimbo109<0xaba>(record, "OnDeath");
    AddLimboRecord(m,record);
}

// @func 0x000d1c40
void AddLimboRecord(Unk_NpcManager* m,U8* record)
{
    auto& count = mgrAt<I32>(m,0x5350);
    if ((U32)(count+8)>=32) {
        bool removed = false;
        for (I32 i=0; i<count; ++i) {
            if (!sub_07a0730(Unk_GetLevelMgr(),mgrAt<U32>(limbo(m,i),0))) {
                RemoveLimboRecord(m,i--);
                removed = true;
            }
        }
        if (!removed) {
            for (I32 i=0; i<count; ++i) {
                if (limbo(m,i)[0x44]&1) {
                    RemoveLimboRecord(m,i--);
                    removed = true;
                }
            }
            if (!removed)
                return;
        }
    }
    RECON_ASSERT(mgrAt<Unk_Binding>(record,0x100).sub_0a7b770(),
                 "newLimboRecord.m_defendPoint.GetBinding().IsSignatureValid()",
                 MANAGER_FILE,"AddLimboRecord",0x1051);
    mgrAt<void*>(record,0x58) = nullptr;
    copyLimbo109(limbo(m,count++),record);
}

// @func 0x000d2350
Unk_ProcessHandle sub_00d2350(Unk_NpcManager* m,U32 id)
{
    for (U32 i=0; i<m->m_numNpc; ++i) {
        auto h = npcHandle109(m,i);
        auto p = Unk_ProcessFromHandleUnchecked(h);
        if (!p)
            continue;
        sub_0a73a90((const ProcessSnapshot*)p->field_80);
        auto type = sub_00c6a30();
        auto snap = p->field_80;
        if (Unk_TypeRecordIsA(mgrAt<void*>(snap,8),type) && sub_0bebb00(mgrAt<void*>(snap,8),id))
            return h;
    }
    return {};
}

// @func 0x000d24c0
Process* sub_00d24c0(Unk_NpcManager* m,U32 id)
{
    if (id==0xffb75566) {
        auto instance = sub_07624b0(sub_0761c10(),-1);
        if (!instance)
            return nullptr;
        auto& h = mgrAt<Unk_ProcessHandle>(instance,0x28);
        auto p = Unk_ProcessFromHandle(h.m_pRec,h.m_id);
        return p && Unk_TypeRecordIsA(p->field_38,g_156feb0) ? p : nullptr;
    }
    U32 offset = 0xa8;
    if (id==0x14fef648 || id==0x52b42d91) {
        offset = 0x30;
        id = id==0x14fef648 ? 0x179bf7e7 : 0xac86ed29;
    }
    for (U32 i=0; i<m->m_numNpc; ++i) {
        auto p = sub_00c9250(m,i);
        if (p && mgrAt<U32>(p,offset)==id)
            return p;
    }
    return nullptr;
}

// @func 0x000d27f0
void sub_00d27f0(Unk_NpcManager* m)
{
    for (U32 i=0; i<m->m_numNpc; ++i) {
        auto p = sub_00c9250(m,i);
        if (!p)
            continue;
        auto selection = sub_0a73e90();
        Unk_ProcessHandle h;
        h.m_pRec = p->m_pHandle;
        h.m_id = p->field_8c;
        auto snap = snapshot109(h,false);
        if (snap && selection->sub_0bead10(mgrAt<U32>(snap,0x20)))
            mgrCall<void>(p,0xa98,100000,0);
    }
}

// @func 0x000d3570
Process* sub_00d3570(Unk_NpcManager* m,U32 index)
{
    auto h = npcHandle109(m,index);
    auto p = Unk_ProcessFromHandleNoMark(h.m_pRec,h.m_id);
    if (p) {
        if (g_177157b | g_177157c)
            CheckProcessAccessConflict(p);
        if (g_177157d)
            RecordProcessAccess(p,"",0,"");
    }
    return p;
}

// @func 0x000d3b00
void* sub_00d3b00(Unk_NpcManager* m,Unk_ProcessHandleRec* rec,U32 id,I32 selector,void* a,void* b)
{
    bool debug = false;
    if (mgrAt<U8>(&g_1520474,2) && mgrAt<I32>(&g_1520474,0x10)==selector) {
        auto selection = sub_0a73e90();
        Unk_ProcessHandle h;
        h.m_pRec = rec;
        h.m_id = id;
        auto snap = snapshot109(h,false);
        debug = snap && selection->sub_0bead10(mgrAt<U32>(snap,0x20));
    }
    Unk_AllocContext context = {11};
    auto result = sub_0c81270(0x20,&context,16);
    mgrAt<U64>(result,8) = 0;
    mgrAt<U32>(result,16) = 0;
    auto status = sub_06d3670(result,rec,id,selector,debug);
    if (!status) {
        sub_06d2bc0(result,a,b);
        return result;
    }
    if (status==2) {
        auto npc = Unk_ProcessFromHandle(rec,id);
        sub_00c23b0((Character*)npc,selector);
        sub_06da0e0((U8*)npc+0x1340+(I64)selector*0x120);
        mgrAt<U8>(npc,0x2a18+selector) = 0;
    }
    return nullptr;
}

// @func 0x000d3d70
void sub_00d3d70(Unk_NpcManager* m,U32 id)
{
    auto& count = mgrAt<I32>(m,0x5350);
    for (I32 i=0; i<count; ++i) {
        auto p = limbo(m,i);
        if (mgrAt<U32>(p,4)==id) {
            copyLimbo109(p,limbo(m,count-1));
            --count;
        }
    }
}

// @func 0x000d43f0
U32 sub_00d43f0(Unk_NpcManager* m,EntitySpawner* spawner,const Locator* loc,Process* parent)
{
    if (findLimbo(m,spawner->m_nameId))
        return spawner->m_nameId;
    alignas(16) U8 record[0x270] = {};
    initLimbo109(record);
    I32 number = -1;
    Unk_SpawnInfo_14ed1f0 info(spawner);
    U32 id = info.GetNameId(0xa969642c);
    if (mgrAt<U16>(spawner,0x50)&0x1000)
        id = sub_07dcc10(id,&number);
    mgrAt<U32>(record,4) = id;
    mgrAt<U32>(record,0) = spawner->m_nameId;
    mgrAt<I32>(record,8) = number;
    mgrAt<Locator>(record,0x20) = *loc;
    record[0x44] |= 4;
    mgrAt<U32>(record,0x10) = parent ? parent->field_a8 : 0;
    Unk_SpawnInfo_14ed1f0 input(spawner);
    alignas(16) U8 spawn[0x9f0] = {};
    sub_0bee270((ResolvedLook*)(spawn+0x98));
    initLimbo109(spawn+0x770);
    mgrAt<I32>(spawn,0x90) = -1;
    mgrAt<U16>(spawn,0x86) = 0xffff;
    setupSpawn109(spawn,&input);
    record[0xc] = spawnFaction109(spawn,&input);
    AddLimboRecord(m,record);
    return id;
}

// @func 0x000d4730
void sub_00d4730(Unk_NpcManager* m,Character* n,U8* r)
{
    auto coord = mgrAt<void*>(n,0xeb8);
    mgrAt<I32>(r,0x40) = coord && (mgrAt<U8>(coord,0x6ce8)&1) ? 3 : sub_009c740(n) ? 4 : 1;
    mgrAt<U32>(r,4) = ((Process*)n)->field_a8;
    mgrAt<U32>(r,0) = mgrCall<U32>(n,0x190);
    mgrAt<U32>(r,8) = mgrAt<U32>(n,0xac);
    r[0xc] = faction109(n);
    mgrAt<Locator>(r,0x20) = mgrAt<BoundFrame>(n,0xd0).GetLocatorWs();
    auto zone = (const U8*)sub_00b8640(n);
    mgrAt<U32>(r,0x50) = mgrAt<U32>(zone,0);
    __builtin_memcpy(r+0x58,zone+8,0x14);
    mgrAt<BoundFrame>(r,0x70) = mgrAt<BoundFrame>(zone,0x20);
    mgrAt<U64>(r,0xd0) = mgrAt<U64>(zone,0x80);
    __builtin_memcpy(r+0xe0,zone+0x90,0x18);
    r[0x44] = (r[0x44]&~8) | ((mgrAt<U64>(n,0xcd0)>>45)&8);
    auto knowledge = mgrAt<void*>(n,0xf40);
    auto cur = sub_021ac60(knowledge);
    auto end = sub_021ac70(knowledge);
    auto& defend = mgrAt<BoundFrame>(r,0x100);
    defend = BoundFrame();
    for (; cur!=end; cur=mgrAt<Unk_AiEntity*>(cur,0)) {
        RECON_ASSERT(cur,"pEntity",MANAGER_FILE,"CreateLimboRecord",0x112f);
        if (cur->field_48!=7)
            continue;
        if (mgrAt<U8>(cur,0x1fd)&1) {
            r[0x44] |= 2;
            auto pos = sub_020b6c0(cur,sub_020cc60(cur));
            defend = BoundFrame(pos,Unk_Binding());
        }
        break;
    }
    mgrAt<U32>(r,0x160) = sub_08682a0((Unk_NavCharacter*)n);
    mgrAt<U32>(r,0x164) = sub_086a2e0((Unk_NavCharacter*)n);
    mgrAt<I32>(r,0x168) = sub_00993e0(n);
    mgrAt<U32>(r,0x10) = 0;
    auto& h = mgrAt<Unk_ProcessHandle>(n,0xe90);
    if (auto p = Unk_ProcessFromHandle(h.m_pRec,h.m_id))
        mgrAt<U32>(r,0x10) = p->field_a8;
    auto group = sub_021de90(knowledge);
    for (I32 i=0; i<group->sub_01ffbd0(); ++i) {
        auto threat = group->GetThreat(i);
        auto pos = sub_020b6c0(threat,sub_020cc60(threat));
        auto p = Unk_ProcessFromHandle(threat->field_38.m_pRec,threat->field_38.m_id);
        auto flags = mgrAt<U32>(threat,0x1fc);
        Awareness109 rec = {};
        rec.targetId = p ? p->field_a8 : 0;
        rec.mode = !(flags&0x4000);
        rec.pos.m = (flags&0x100) ? pos.m : _mm_setzero_ps();
        rec.flags = 1 | ((flags>>21)&2) | ((flags>>6)&4);
        sub_00d0e90(r,&rec);
    }
}

// @func 0x000d50b0
void SaveCheckpoint(Unk_NpcManager* m,U8* data)
{
    __builtin_memcpy(data,(U8*)m+0x550,0x4e10);
    auto& count = mgrAt<U32>(data,0x4e00);
    for (U32 i=0; i<count; ++i)
        mgrAt<void*>(data,i*0x270+0x58) = nullptr;
    for (U32 i=0; i<m->m_numNpc; ++i) {
        auto p = sub_00c9250(m,i);
        if (!p || mgrCall<bool>(p,0x6c0) || !mgrCall<U32>(p,0x190) ||
            (mgrAt<U8>(p,0x494)&2) || (mgrAt<U16>(mgrCall<void*>(p,0x138),0x50)&0x1000))
            continue;
        if (count>=32) {
            RECON_ASSERTF(false,"false",MANAGER_FILE,"SaveCheckpoint",0x125a,"NOT ENOUGH LIMBO RECORDS TO SAVE CHECKPOINT");
            break;
        }
        alignas(16) U8 record[0x270] = {};
        initLimbo109(record);
        sub_00d4730(m,(Character*)p,record);
        copyLimbo109(data+count*0x270,record);
        mgrAt<void*>(data,count*0x270+0x58) = nullptr;
        ++count;
    }
    for (U32 i=0; i<count; ++i)
        RECON_ASSERT(!mgrAt<void*>(data,i*0x270+0x58),
                     "!pLimboState->m_records[iLimbo].m_zoneInfo.m_zone.GetRegionHandle().HasCachedTarget()",
                     MANAGER_FILE,"SaveCheckpoint",0x1268);
}

// @func 0x000d5780
void sub_00d5780(Unk_NpcManager* m,U32 noiseId,const Unk_Vec4* position,Process* source,Process* owner,bool flag,float scale)
{
    auto& count = mgrAt<I32>(m,0x538);
    if (count>=128)
        return;
    auto pos = *position;
    auto sourceRec = source ? source->m_pHandle : nullptr;
    auto sourceId = source ? source->field_8c : 0;
    auto ownerRec = owner ? owner->m_pHandle : nullptr;
    auto ownerId = owner ? owner->field_8c : 0;
    auto& lock = mgrAt<volatile I64>(m,0x510);
    Unk_SpinLockAcquire(&lock);
    auto capacity = mgrAt<I32>(m,0x548);
    if (count<capacity) {
        auto& write = mgrAt<I32>(m,0x534);
        auto slot = mgrAt<U8*>(m,0x540)+write*0x60;
        ++count;
        if (++write==capacity)
            write = 0;
        mgrAt<U32>(slot,0) = noiseId;
        mgrAt<Unk_Vec4>(slot,0x10) = pos;
        mgrAt<Unk_ProcessHandleRec*>(slot,0x20) = sourceRec;
        mgrAt<U32>(slot,0x28) = sourceId;
        mgrAt<Unk_ProcessHandleRec*>(slot,0x30) = ownerRec;
        mgrAt<U32>(slot,0x38) = ownerId;
        slot[0x40] = flag;
        mgrAt<float>(slot,0x44) = scale;
    }
    Unk_SpinLockRelease(&lock);
}

// @func 0x000d5c30
int sub_00d5c30(void*,char* buffer,U32 capacity)
{
    U32 count = Unk_NpcManagerAccess().m_pMgr->m_numNpc;
    return snprintf(buffer,capacity,"NUM NPCs:%11s%2u\n","",count);
}

// @func 0x000d5d20
void sub_00d5d20(void* state,const Unk_Vec4* origin,U32 index)
{
    mgrAt<U32>(state,0x94) = index;
    mgrAt<Unk_Vec4>(state,0).m = _mm_set1_ps(__FLT_MAX__);
    if (g_15dee08[0x32]) {
        for (U32 i=0; i<8; ++i) {
            auto tracker = sub_03ec900(g_15d5d40,i);
            if (!tracker || !mgrCall<bool>(tracker,0x20,0))
                continue;
            auto& h = mgrAt<Unk_ProcessHandle>(tracker,8);
            if (auto p = Unk_ProcessFromHandle(h.m_pRec,h.m_id))
                playerDistance109(state,i,*origin,p);
        }
    } else if (auto p = sub_049c630(0))
        playerDistance109(state,0,*origin,p);
}

// @func 0x000d5fc0
U64 sub_00d5fc0(void*,U32 index)
{
    Unk_NpcManagerAccess access;
    auto m = access.m_pMgr;
    auto p = index<m->m_numNpc ? sub_00c9250(m,index) : nullptr;
    return p ? p->field_a8 : 0;
}

// @func 0x000d60b0
U32 sub_00d60b0(const void* self)
{
    Unk_NpcManagerAccess access;
    auto m = access.m_pMgr;
    U32 count = 0;
    for (U32 i=0, end=m->m_numNpc; i<end; ++i) {
        auto p = sub_00c9250(m,i);
        if (p && g_1645f10.sub_07ce520(faction109(p),mgrAt<U8>(self,8)))
            ++count;
    }
    return count;
}

// @func 0x000d61d0
U64 sub_00d61d0(const void* self,U32 index)
{
    Unk_NpcManagerAccess access;
    auto m = access.m_pMgr;
    U32 count = 0;
    for (U32 i=0, end=m->m_numNpc; i<end; ++i) {
        auto p = sub_00c9250(m,i);
        if (p && g_1645f10.sub_07ce520(faction109(p),mgrAt<U8>(self,8))) {
            if (count++==index)
                return p->field_a8;
        }
    }
    return 0;
}


// Instantiations of corelib/util/bigsort.h. Only the live fields move,
// preserving padding in NPC state, handle and noise records.
using Compare109 = int(*)(const void*,const void*);
template<int Kind> struct Sort109 {
    static constexpr int stride = Kind==0 ? 0xa0 : Kind==3 ? 0x60 : 0x20;
    static void copy(U8* to,const U8* from) {
        if (to==from)
            return;
        if (Kind==0)
            __builtin_memcpy(to,from,0x98);
        else if (Kind==1)
            __builtin_memcpy(to,from,0x1c);
        else if (Kind==2) {
            to[0] = from[0];
            __builtin_memcpy(to+4,from+4,0x18);
        } else {
            __builtin_memcpy(to,from,4);
            __builtin_memcpy(to+0x10,from+0x10,0x42);
        }
    }
    static void swap(U8* a,U8* b) {
        alignas(16) U8 temp[stride];
        copy(temp,a);
        copy(a,b);
        copy(b,temp);
    }
    static void sort(void* entries,I32 count,Compare109 cmp,I32* stack,U32 capacity) {
        using Row = U8[stride];
        auto a = (Row*)entries;
        alignas(16) Row pivot;
        I32 lo = 0, hi = count-1, top = 0;
        for (;;) {
            if (hi-lo<7) {
                for (I32 j=lo+1; j<=hi; ++j) {
                    copy(pivot,a[j]);
                    I32 i = j;
                    while (i>0 && cmp(a[i-1],pivot)>0) {
                        copy(a[i],a[i-1]);
                        --i;
                    }
                    copy(a[i],pivot);
                }
                if (!top)
                    return;
                hi = stack[top--];
                lo = stack[top--];
                continue;
            }
            swap(a[(lo+hi)>>1],a[lo+1]);
            if (cmp(a[lo],a[hi])>0) swap(a[lo],a[hi]);
            if (cmp(a[lo+1],a[hi])>0) swap(a[lo+1],a[hi]);
            if (cmp(a[lo],a[lo+1])>0) swap(a[lo],a[lo+1]);
            I32 i = lo+1, j = hi;
            copy(pivot,a[i]);
            for (;;) {
                do { ++i; } while (i<=j && cmp(a[i],pivot)<0);
                do { --j; } while (j>=i && cmp(a[j],pivot)>0);
                if (j<i)
                    break;
                swap(a[i],a[j]);
            }
            copy(a[lo+1],a[j]);
            copy(a[j],pivot);
            top += 2;
            RECON_ASSERT(top<=(I32)capacity,"jstack <= (I32)bufferSize",
                         "../../shared/src\\corelib/util/bigsort.h","QuickSort",0x4f);
            if (hi-i+1>=j-lo) {
                stack[top] = hi;
                stack[top-1] = i;
                hi = j-1;
            } else {
                stack[top] = j-1;
                stack[top-1] = lo;
                lo = i;
            }
        }
    }
};

struct Unk_CastJob;
bool sub_0935fa0(Unk_CastJob*);
void sub_0935fc0(Unk_CastJob*);
void initCast109(void*) asm("_ZN13Unk_958RayJobC1Ev");
void initRay109(void*) asm("_ZN14Unk_RayCaster1C2Ev");
void sub_0244090();
void sub_01b2df0();
void sub_0bcbce0(U32*,const U32*);
void sub_0bcb980(U8*,const U8*);
extern U8 g_156fea9;
void* operator new(size_t);
void* operator new[](size_t);
struct Unk_Allocator;
void PushAllocator(const Unk_AllocContext*,const char*,int,const char*);
Unk_Allocator* PopAllocator();
U8 sub_0062a60();
U8 sub_0062a90();
extern U8 g_1480560[],g_14805a8[],g_14805d8[];
U32 g_1570058, g_157005c, g_1570060, g_1570064;
Unk_JobNameRecord g_1570068;
alignas(8) U8 g_1570080[8],g_1570088[16],g_1570098[16],g_15700a8[16],g_1575538[24];

// game-ai.h exposes only the first field. The manager fills the storage
// between its global address and the adjacent singleton lock.
alignas(16) U8 managerStorage109[0x5450] asm("g_15700c0");

static void* checkedSnapshot109(Unk_ProcessHandle h,void* (*getType)())
{
    auto p = Unk_ProcessFromHandleNoMark(h.m_pRec,h.m_id);
    if (!p || !p->field_80 || !sub_0a73a90((const ProcessSnapshot*)p->field_80))
        return nullptr;
    auto type = getType();
    auto snap = p->field_80;
    return snap && Unk_TypeRecordIsA(mgrAt<void*>(snap,8),type) ? snap : nullptr;
}

#include "unk/msg.h"
#include "unk/ai-vision.h"
bool sub_00c2390(Character*,I32);
Unk_JobHandle* sub_0c6a5e0(const char*,U32,const char*,I64);
Unk_JobArray* sub_0c6aa30(U64,U32,U64);
void sub_0c6ab40(Unk_JobArray*);
void* sub_0c810b0(size_t,U32);
U32 sub_01a5f80(void*,Unk_VisionUnit*,Unk_VisionResultEntry*);
U32 sub_01a6970(void*,Unk_VisionUnit*,Unk_VisionResultEntry*);
void sub_00d71e0(void*,I32,Compare109,I32*,U32);
void sub_00d7860(void*,I32,Compare109,I32*,U32);

struct Analyzer109 {
    bool priority;
    I32 stamp;
    Unk_ProcessHandle handle;
    I32 selector;
};
struct Generator109 {
    Unk_ProcessHandle handle;
    I32 stamp;
    bool urgent;
    bool positive;
    I32 selector;
};
static_assert(sizeof(Analyzer109)==0x20 && sizeof(Generator109)==0x20,"post entry sizes");
static void postCount109(Unk_JobHandle* counter,I64 count)
{
    __sync_lock_test_and_set(&mgrAt<I64>(counter,0x20),count);
    sub_0c6a820(counter,count);
}

struct Unk_EnvAnalyzer;
Unk_EnvAnalyzer* sub_00c2b50(Character*);
U32 sub_01a3830(void*);
U32 sub_01a3f10(void*,Unk_CastJob*,U32);
void sub_01a4bc0(void*,Unk_CastJob*);
U32 rayCount109(void*) asm("_ZNK13Unk_RayCaster17GetNumEnabledRaysEv");
U32 setupRay109(void*,Unk_CastJob*,U32) asm("_ZN13Unk_RayCaster15SetupRaycastJobEP14Unk_RayCastJobj");
void finishRay109(void*,Unk_CastJob*) asm("_ZN13Unk_RayCaster24ProcessRaycastJobResultsEPK14Unk_RayCastJob");
I32 noiseCount109(void*) asm("_ZN13Unk_NoiseRays11GetRayCountEv");
I32 setupNoise109(void*,Unk_CastJob*,I32) asm("_ZN13Unk_NoiseRays15SetupRaycastJobEP11Unk_CastJobi");
void finishNoise109(void*,Unk_CastJob*) asm("_ZN13Unk_NoiseRays24ProcessRaycastJobResultsEP11Unk_CastJob");
void openCast109(Unk_CastJob*,U32,U32,U32,U32,void*,int) asm("_ZN13Unk_958RayJob4OpenEjjjjPvi");
void waitCast109(Unk_CastJob*) asm("_ZN12ICollCastJob11sub_0927f80Ev");
void sub_0935e50(Unk_CastJob*,const char*,I32,const char*,I32);
extern U8 g_1575532,g_1575533;
void SetupVisionChecks(Unk_NpcManager*);
struct Unk_RenderCamera;
struct Unk_Vec4f;
void* sub_0aa82a0(U32);
bool sub_0aaa8a0(const Unk_RenderCamera*,const Unk_Vec4f*);
bool IsRagdollPhysicalized(Character*);
bool sub_07c0820(Character*);
Process* sub_00cc250(Unk_NpcManager*,Character*);

static void* ray109(void* p,bool manager)
{
    auto& ray = mgrAt<void*>(p,manager ? 0x450 : 0xf38);
    RECON_ASSERT(ray,"m_pRayCaster",manager ? ".\\game/ai/agent/npc-manager.h" : ".\\game/ai/agent/npc.h",
                 "GetRayCaster",manager ? 0x49 : 0x306);
    return ray;
}

static I32 elapsed109(Process* p)
{
    I32 time;
    using Fn = void(*)(I32*,Process*);
    (*(Fn**)p)[0xb0/8](&time,p);
    return time;
}
static void markSpawner109(Process* p)
{
    if (auto spawner = mgrCall<void*>(p,0x138)) {
        auto& flags = mgrAt<U16>(spawner,0x50);
        flags = (flags&~0x8000) | 4;
    }
}

extern U8 g_1575530;
bool sub_08e4250();
void* sub_07c01e0(Character*);
U32 sub_08d2850(void*);
U32 sub_08d26c0(const void*);
I32 sub_00be930(Character*);
void sub_0870530(Unk_NavCharacter*);
struct CoordinatorManager;
CoordinatorManager* sub_0201500();
void updateCoordinators109(CoordinatorManager*) asm("_ZN18CoordinatorManager11sub_0201560Ev");
void sub_01a3350(void*);
void sub_00ce070(Unk_NpcManager*);
void sub_00ce630(Unk_NpcManager*);
void sub_00d7f20(void*,I32,Compare109,I32*,U32);
struct Unk_NoiseSettings;
const Unk_NoiseSettings* sub_01d02c0(U32,Character*);
void prepNoise109(void*) asm("_ZN9Unk_Noise11sub_01d0380Ev");
void applyNoise109(void*,Character*,const Unk_NoiseSettings*) asm("_ZN9Unk_Noise11sub_01d0520EP9CharacterPK17Unk_NoiseSettings");
void endNoise109(void*) asm("_ZN9Unk_Noise11sub_01d0ba0Ev");

extern "C" void qsort(void*,size_t,size_t,Compare109);
extern U8 g_172db10[],g_1622210[],g_1575558[];
struct Unk_DcMap;
U64 sub_0bc4820(const Unk_DcMap*,U32);
I32 sub_0105360(Unk_ProcessHandle*,I32);
void sub_00b8650(Character*,const Unk_Zone*);
void sub_00c22e0(Character*,I32);
void sub_086a250(Unk_NavCharacter*,U32,U32);
void sub_0c85090(U32,U32);
Process* body109(void*,U32) asm("_ZN15Unk_BodyManager11sub_00d8a70Ej");
void sub_00d6320(void*,I32,Compare109,I32*,U32);

struct Distance109 {
    Unk_ProcessHandle handle;
    float distance;
};
static float distance109(__m128 origin,void* snap)
{
    auto pos = snap ? mgrAt<BoundFrame>(snap,0x60).GetLocatorWs().m_pos.m : _mm_setzero_ps();
    auto delta = pos-origin;
    auto d = delta*delta;
    return (d[0]+d[1])+d[2];
}
static void postEvent109(Unk_ProcessHandle h,U32 msg,I32 index=-1)
{
    Unk_BoxedValue args[4] = {};
    if (index!=-1) {
        args[0].m_type = 2;
        args[0].m_value = (U32)index;
    }
    sub_0a72150(nullptr,0,&g_176fe00,msg,h.m_pRec,h.m_id,args,args+1,args+2,args+3);
}
static bool eligible109(void* snap)
{
    return snap && mgrAt<U8>(snap,0x7ce) && !(mgrAt<U8>(snap,0x129)&2) && mgrAt<U8>(snap,0x7d0);
}
static float weight109(void* list,U32 userId)
{
    if (list) {
        auto entries = mgrAt<U8*>(list,8);
        for (I32 i=0; i<mgrAt<I32>(list,0); ++i)
            if (mgrAt<U32>(entries,i*8)==userId)
                return mgrAt<float>(entries,i*8+4);
    }
    return 0;
}
struct alignas(16) LimboDistance109 {
    Unk_Vec4 min;
    Unk_Vec4 perPlayer[8];
    bool limbo;
    U32 index;
};
static_assert(sizeof(LimboDistance109)==0xa0,"limbo distance stride");

static bool playerActive109(int i)
{
    auto tracker = sub_03ec900(g_15d5d40,i);
    return tracker && mgrCall<bool>(tracker,0x20,0);
}
static void sortLimbo109(LimboDistance109* entries,I32 count,Compare109 cmp)
{
    if (count>=2) {
        ScopedTempAllocator temp("",0,"");
        U32 bytes = count*sizeof(*entries);
        sub_00d6320(entries,count,cmp,(I32*)::operator new[](bytes),bytes);
    }
}

// @func 0x000c8630
void sub_00c8630(Unk_NpcManager* m)
{
    auto base = (U8*)m;
    __builtin_memset(base+0x10,0,12);
    mgrAt<void*>(m,0x20) = base+0x2c;
    mgrAt<U32>(m,0x28) = 5;
    for (I32 i=0; i<16; ++i) {
        auto& h = mgrAt<Unk_ProcessHandle>(m,0x48+16*i);
        h.m_pRec = nullptr;
        h.m_id = 0;
    }
    for (int i=0; i<8; ++i) {
        auto post = base+0x150+64*i;
        __builtin_memset(post,0,64);
        mgrAt<U32>(post,0x10) = ~0u;
        mgrAt<U32>(post,0x38) = ~0u;
    }
    mgrAt<U32>(m,0x350) = 0;
    __builtin_memset(base+0x358,0,32);
    initCast109(base+0x380);
    __builtin_memset(base+0x450,0,16);
    mgrAt<U32>(m,0x478) = 0;
    mgrAt<void*>(m,0x480) = nullptr;
    __sync_lock_test_and_set(&mgrAt<I64>(m,0x510),0);
    mgrAt<U64>(m,0x520) = 0;
    __builtin_memset(base+0x530,0,12);
    mgrAt<void*>(m,0x540) = nullptr;
    mgrAt<U32>(m,0x548) = 0;
    for (int i=0; i<32; ++i)
        initLimbo109(limbo(m,i));
    mgrAt<U64>(m,0x5360) = 0;
    for (int i=0; i<8; ++i) {
        auto& h = mgrAt<Unk_ProcessHandle>(m,0x5388+16*i);
        h.m_pRec = nullptr;
        h.m_id = 0;
    }
    mgrAt<U32>(m,0x5408) = 0;
    mgrAt<I32>(m,0x540c) = -1;
    __builtin_memset(base+0x5410,0,32);
    __sync_lock_test_and_set(&mgrAt<I64>(m,0x5430),0);
    __sync_lock_test_and_set(&mgrAt<I64>(m,0x5440),0);
}

// @func 0x000c8c70
void sub_00c8c70(Unk_NpcManager* m)
{
    __builtin_memset((U8*)m+0x358,0,16);
    auto& vision = mgrAt<Unk_JobHandle*>(m,0x368);
    if (vision) {
        wait109(vision,"Reset",0x29a);
        vision = nullptr;
    }
    GatherPostJobs(m);
    RECON_ASSERT(!mgrAt<void*>(m,0x5410),"!m_pPostGeneratorJobCounter",MANAGER_FILE,"Reset",0x2a4);
    RECON_ASSERT(!mgrAt<void*>(m,0x5418),"!m_pPostGeneratorProcessSignal",MANAGER_FILE,"Reset",0x2a5);
    mgrAt<I32>(m,0x350) = 3000;
    mgrAt<U32>(m,8) = 0;
    mgrAt<U8>(m,0x354) = 1;
    for (U32 i=0; i<m->m_numNpc; ++i)
        if (auto p = sub_00c9250(m,i))
            sub_0a7f5b0(p);
    mgrAt<U64>(m,0x370) = 0;
    auto cast = (Unk_CastJob*)((U8*)m+0x380);
    if (sub_0935fa0(cast))
        sub_0935fc0(cast);
    auto& analyzer = mgrAt<Unk_JobHandle*>(m,0x5420);
    if (analyzer) {
        wait109(analyzer,"Reset",0x2bd);
        analyzer = nullptr;
    }
    auto& spawner = mgrAt<Unk_JobHandle*>(m,0x5428);
    if (spawner) {
        wait109(spawner,"Reset",0x2c7);
        spawner = nullptr;
    }
    mgrAt<U32>(m,0x508) = 0;
    mgrAt<U32>(m,0x5350) = 0;
    mgrAt<U64>(m,0x537c) = 0;
    mgrAt<U32>(m,0x40) = 0;
}

// @func 0x000c9630
void sub_00c9630(Unk_NpcManager* m)
{
    mgrAt<U32>(m,0x5368) = 0;
    mgrAt<U64>(m,0x5370) = 0;
    mgrAt<I32>(m,0x5378) = mgrAt<I32>(g_156a480,0x38)-1;
    U32 initial = 0xf19e22dc;
    mgrAt<U32>(m,0x536c) = initial;
    sub_0bcbce0(&mgrAt<U32>(m,0x536c),&initial);
    sub_00c8c70(m);
    sub_0895b60(&g_167b580,(Unk_ActionPackFn)sub_00c90a0);
    sub_0895b70(&g_167b580,sub_00c90b0);
    sub_0899fa0(g_1520860,sub_00c9110);
    GetFactionEnemyBits();
    U8 initialFlag = 0;
    sub_0bcb980(&g_156fea9,&initialFlag);
    Unk_AllocContext context = {57};
    PushAllocator(&context,"",0,"");
    auto map = (U8*)::operator new(0x8808);
    __builtin_memset(map+8,0,0x8800);
    mgrAt<float>(map,0) = mgrAt<float>(g_15761d0,0x1e4);
    mgrAt<void*>(m,0x480) = map;
    auto noises = (U8*)::operator new[](0x3000);
    for (int i=0; i<128; ++i)
        __builtin_memset(noises+0x60*i+0x20,0,32);
    __sync_lock_test_and_set(&mgrAt<I64>(m,0x510),0);
    mgrAt<U8*>(m,0x540) = noises;
    mgrAt<I32>(m,0x548) = 128;
    auto ray = ::operator new(24);
    initRay109(ray);
    mgrAt<void*>(m,0x450) = ray;
    mgrCall<void>(ray,0);
    PopAllocator();
    sub_0244090();
    sub_01b2df0();
}

// @func 0x000ca1e0
void KickPostAnalyzers(Unk_NpcManager* m)
{
    auto& numResults = mgrAt<I32>(m,0x508);
    numResults = 0;
    auto n = m->m_numNpc;
    if (!n)
        return;
    ScopedTempAllocator temp("",0,"");
    auto entries = new Analyzer109[n*20];
    U32 count = 0;
    for (U32 i=0; i<n; ++i) {
        auto p = sub_00c9250(m,i);
        if (!p || mgrCall<bool>(p,0x6c0))
            continue;
        U32 numSelectors;
        auto selectors = mgrCall<I32*>(p,0xd90,&numSelectors);
        for (U32 j=0; j<=numSelectors; ++j) {
            I32 selector = j ? selectors[j-1] : 0;
            if (j && (selector==-1 || !selector))
                continue;
            auto& e = entries[count++];
            e.handle.m_pRec = p->m_pHandle;
            e.handle.m_id = p->field_8c;
            e.priority = j && sub_00c2390((Character*)p,selector);
            e.stamp = mgrAt<I32>(p,0x29c8+4*selector);
            e.selector = selector;
        }
    }
    if (!count)
        return;
    if (count>=2) {
        ScopedTempAllocator scratch("",0,"");
        auto size = count*32;
        sub_00d7860(entries,count,sub_00d3ab0,(I32*)::operator new[](size),size);
    }
    auto& counter = mgrAt<Unk_JobHandle*>(m,0x5420);
    RECON_ASSERT(!counter,"m_pPostAnalyzerJobCounter == NULL",MANAGER_FILE,"KickPostAnalyzers",0xf85);
    auto jobs = sub_0c6aa30(16,4,0x3f);
    counter = sub_0c6a5e0("",0,"",0);
    numResults = 0;
    for (U32 i=0; i<count && numResults<16; ++i) {
        auto& e = entries[i];
        auto result = sub_00d3b00(m,e.handle.m_pRec,e.handle.m_id,e.selector,jobs,counter);
        if (result)
            mgrAt<void*>(m,0x488+8*numResults++) = result;
    }
    postCount109(counter,numResults);
    sub_0c6ab40(jobs);
}

// @func 0x000ca560
void KickPostGenerators(Unk_NpcManager* m)
{
    auto n = m->m_numNpc;
    if (!n)
        return;
    ScopedTempAllocator temp("",0,"");
    auto entries = new Generator109[n*4];
    U32 count = 0;
    for (U32 i=0; i<n; ++i) {
        auto p = sub_00c9250(m,i);
        if (!p || mgrCall<bool>(p,0x6c0))
            continue;
        for (int j=0; j<4; ++j) {
            auto gen = mgrCall<PostGenerator*>(p,0xb80,j);
            if (!gen)
                continue;
            auto& e = entries[count++];
            e.handle.m_pRec = p->m_pHandle;
            e.handle.m_id = p->field_8c;
            e.stamp = mgrAt<I32>(gen,0x20);
            e.urgent = (mgrAt<U8>(gen,8)&4)!=0;
            e.positive = e.stamp>0;
            e.selector = j;
        }
    }
    if (!count)
        return;
    if (count>=2) {
        ScopedTempAllocator scratch("",0,"");
        auto size = count*32;
        sub_00d71e0(entries,count,sub_00d39f0,(I32*)::operator new[](size),size);
    }
    auto jobs = sub_0c6aa30(count,4,0x3f);
    auto& counter = mgrAt<Unk_JobHandle*>(m,0x5410);
    auto& signal = mgrAt<Unk_JobHandle*>(m,0x5418);
    RECON_ASSERT(!counter,"m_pPostGeneratorJobCounter==NULL",MANAGER_FILE,"KickPostGenerators",0xea3);
    RECON_ASSERT(!signal,"m_pPostGeneratorProcessSignal==NULL",MANAGER_FILE,"KickPostGenerators",0xea4);
    counter = sub_0c6a5e0("",0,"",0);
    signal = sub_0c6a5e0("",0,"",1);
    I32 budget = 30;
    U32 numJobs = 0;
    bool pathfind = true;
    for (U32 i=0; i<count; ++i) {
        auto& e = entries[i];
        auto p = e.handle.m_pRec->m_pProcess;
        if (g_177157b | g_177157c)
            CheckProcessAccessConflict(p);
        if (g_177157d)
            RecordProcessAccess(p,"",0,"");
        __builtin_ia32_lfence();
        p->field_46 = 1;
        __builtin_ia32_sfence();
        auto gen = mgrCall<PostGenerator*>(p,0xb80,e.selector);
        U32 rays = 0;
        bool usedPathfind = false;
        if (gen->Kick(jobs,counter,signal,budget,pathfind,&rays,&usedPathfind)) {
            ++numJobs;
            budget -= rays;
            if (budget<=0)
                break;
            pathfind &= !usedPathfind;
        }
    }
    postCount109(counter,numJobs);
    sub_0c6ab40(jobs);
}

// @func 0x000cb080
void sub_00cb080(Unk_NpcManager* m)
{
    U32 count = 0;
    for (U32 i=0; i<m->m_numNpc; ++i) {
        auto p = sub_00c9250(m,i);
        if (mgrCall<bool>(p,0x6c0) && !(mgrAt<U8>(p,0x5f1)&2))
            continue;
        count += rayCount109(ray109(p,false));
        if (mgrCall<bool>(p,0x6c0))
            continue;
        if (auto vision = mgrAt<void*>(p,0xf18))
            count += sub_01a3830(vision);
        if (auto noise = mgrAt<void*>(p,0xf20))
            count += noiseCount109(noise);
        if (auto env = sub_00c2b50((Character*)p))
            count += mgrCall<U32>(env,0x10);
    }
    count += rayCount109(ray109(m,true));
    void* coords[8];
    I32 numCoords;
    GetNpcSearchCoordinators(m,coords,&numCoords);
    for (I32 i=0; i<numCoords; ++i) {
        mgrCall<void>(coords[i],0x78);
        count += mgrCall<U32>(coords[i],0x90);
    }
    auto job = (Unk_CastJob*)((U8*)m+0x380);
    if (!count || g_1575532) {
        sub_0935fc0(job);
    } else {
        openCast109(job,count,1,0x1008,6,nullptr,0);
        U32 index = 0;
        if (sub_0935fa0(job)) {
            for (U32 i=0; i<m->m_numNpc; ++i) {
                auto p = sub_00c9250(m,i);
                if (mgrCall<bool>(p,0x6c0) && !(mgrAt<U8>(p,0x5f1)&2))
                    continue;
                index = setupRay109(ray109(p,false),job,index);
                if (mgrCall<bool>(p,0x6c0))
                    continue;
                if (auto vision = mgrAt<void*>(p,0xf18))
                    index = sub_01a3f10(vision,job,index);
                if (auto noise = mgrAt<void*>(p,0xf20))
                    index = setupNoise109(noise,job,index);
                if (auto env = sub_00c2b50((Character*)p))
                    index = mgrCall<U32>(env,0,job,index);
            }
            for (I32 i=0; i<numCoords; ++i)
                index = mgrCall<U32>(coords[i],0x80,job,index);
        }
        index = setupRay109(ray109(m,true),job,index);
        sub_0935e50(job,"",0,"",index);
    }
    SetupVisionChecks(m);
}

// @func 0x000cb730
void SetupVisionChecks(Unk_NpcManager* m)
{
    auto& input = mgrAt<Unk_VisionUnits*>(m,0x358);
    auto& result = mgrAt<Unk_VisionResult*>(m,0x360);
    auto& counter = mgrAt<Unk_JobHandle*>(m,0x368);
    RECON_ASSERT(!input,"m_pVisionWorkInput == NULL",MANAGER_FILE,"SetupVisionChecks",0x562);
    RECON_ASSERT(!result,"m_pVisionJobResults == NULL",MANAGER_FILE,"SetupVisionChecks",0x563);
    RECON_ASSERT(!counter,"m_pVisionJobCounter == NULL",MANAGER_FILE,"SetupVisionChecks",0x564);
    input = nullptr;
    result = nullptr;
    if (counter) {
        sub_0c6a740(counter);
        counter = nullptr;
    }
    U32 capacity = m->m_numNpc*2;
    if (!capacity)
        return;
    Unk_AllocContext context = {11};
    PushAllocator(&context,"",0,"");
    U32 size = (capacity*0xf0+16+127)&~127u;
    U32 resultSize = (capacity*8+4+15)&~15u;
    input = (Unk_VisionUnits*)sub_0c810b0(size,128);
    result = (Unk_VisionResult*)sub_0c810b0(resultSize,16);
    __builtin_memset(result,0,resultSize);
    input->m_resultSize = resultSize;
    U32 count = 0;
    for (U32 i=0; i<m->m_numNpc; ++i) {
        auto p = sub_00c9250(m,i);
        if (!p || mgrCall<bool>(p,0x6c0))
            continue;
        auto vision = mgrAt<void*>(p,0xf18);
        if (vision) {
            if (sub_01a5f80(vision,input->m_units+count,result->m_units+count))
                ++count;
            if (sub_01a6970(vision,input->m_units+count,result->m_units+count))
                ++count;
        }
    }
    input->m_count = count;
    RECON_ASSERT(count<=capacity,"unitCountTest <= unitCount",MANAGER_FILE,"SetupVisionChecks",0x59c);
    if (g_15761d0[0x134])
        sub_00cd060(m,input,size,resultSize);
    else
        VisionSphereCheck(input,result,g_15761d0[0x135]!=0);
    mgrAt<U32>(m,0x478) = mgrAt<U32>(g_156a480,0x130);
    PopAllocator();
}

// @func 0x000cbb50
void sub_00cbb50(Unk_NpcManager* m)
{
    auto job = (Unk_CastJob*)((U8*)m+0x380);
    if (!sub_0935fa0(job))
        return;
    waitCast109(job);
    for (U32 i=0; i<m->m_numNpc; ++i) {
        auto p = sub_00c9250(m,i);
        if (!p || (mgrCall<bool>(p,0x6c0) && !(mgrAt<U8>(p,0x5f1)&2)))
            continue;
        finishRay109(ray109(p,false),job);
        if (mgrCall<bool>(p,0x6c0))
            continue;
        if (auto vision = mgrAt<void*>(p,0xf18))
            sub_01a4bc0(vision,job);
        if (auto noise = mgrAt<void*>(p,0xf20))
            finishNoise109(noise,job);
        if (auto env = sub_00c2b50((Character*)p))
            mgrCall<void>(env,8,job);
    }
    finishRay109(ray109(m,true),job);
    void* coords[8];
    I32 count;
    GetNpcSearchCoordinators(m,coords,&count);
    for (I32 i=0; i<count; ++i)
        mgrCall<void>(coords[i],0x88,job);
    sub_0935fc0(job);
}

// @func 0x000cbf10
void sub_00cbf10(Unk_NpcManager* m)
{
    if (!mgrAt<float>(g_156a480,0x60))
        return;
    bool network = g_15dee08[0x32];
    for (U32 i=0; i<m->m_numNpc; ++i) {
        auto p = sub_00c9250(m,i);
        if (!p || !mgrCall<bool>(p,0x6c0) || mgrAt<U32>(p,0x30)==0xa5a63e9b ||
            !sub_0a7f180(p,0xea3f5816))
            continue;
        if (network) {
            if (elapsed109(p)>4500) {
                markSpawner109(p);
                sub_0a7f5b0(p);
            }
            continue;
        }
        bool hidden = true;
        if (!mgrAt<U8>(m,0x354)) {
            auto camera = (const Unk_RenderCamera*)sub_0aa82a0(0);
            auto sphere = mgrCall<Unk_Vec4>(p,0x258,0xfb430ffu);
            sphere.m[3] = 1;
            hidden = !sub_0aaa8a0(camera,(const Unk_Vec4f*)&sphere);
        }
        auto n = (Character*)p;
        bool active = mgrCall<bool>(p,0x798);
        bool physical = IsRagdollPhysicalized(n);
        bool limp = sub_07c0330(n);
        bool ready = active && sub_07c0820(n);
        auto age = elapsed109(p);
        auto elapsed = elapsed109(p);
        auto& config = mgrAt<void*>(p,0xf30);
        RECON_ASSERT(config,"m_pConfiguration",".\\game/ai/agent/npc.h","GetConfiguration",0x304);
        auto limit = mgrAt<I32>(config,0x94) ? 1200 : 4500;
        if (g_15761d0[0xe4]) {
            if (!g_15761d0[0xb9] && elapsed109(p)>mgrAt<I32>(m,0x350) && hidden) {
                markSpawner109(p);
                sub_0a7f5b0(p);
            }
        } else {
            bool canRemove = physical && limp;
            if (g_1575533)
                canRemove &= (ready && age>30) || elapsed>limit;
            if ((active || physical)==canRemove) {
                markSpawner109(p);
                sub_00cc250(m,n);
            }
        }
    }
}

// @func 0x000cc250
Process* sub_00cc250(Unk_NpcManager* m,Character* n)
{
    auto p = (Process*)n;
    if (g_1575530 || !sub_08e4250()) {
        sub_0a7f5b0(p);
        return nullptr;
    }
    alignas(16) U8 data[0x460] = {};
    auto identity = _mm_set_ps(1,0,0,0);
    mgrAt<Unk_Vec4>(data,0).m = identity;
    mgrAt<Unk_Vec4>(data,0x10).m = identity;
    data[0x434] = sub_0062a30();
    for (int i=0; i<32; ++i)
        mgrAt<Unk_Vec4>(data,0x30+i*0x20).m = identity;
    mgrAt<I32>(data,0x45c) = -1;
    bool active = mgrCall<bool>(n,0x798);
    if (active && !IsRagdollPhysicalized(n)) {
        sub_0a7f5b0(p);
        return nullptr;
    }
    mgrAt<U32>(data,0x424) = mgrCall<U32>(n,0x260);
    auto& info = mgrAt<void*>(n,0xec8);
    RECON_ASSERT(info,"m_pSpawnInfo",".\\game/ai/agent/npc.h","GetSpawnInfo",0x300);
    mgrAt<U32>(data,0x428) = mgrAt<U32>(info,0x64);
    auto body = sub_07c01e0(n);
    if (!body)
        return nullptr;
    sub_08d2850(body);
    auto size = sub_08d26c0(body);
    data[0x420] = size<32 ? size : 32;
    mgrAt<I32>(data,0x45c) = sub_00be930(n);
    auto& frame = mgrAt<BoundFrame>(n,0xd0);
    auto pos = frame.GetLocatorWs().m_pos;
    pos.m[3] = 1;
    auto loc = frame.GetLocatorWs();
    loc.m_pos = pos;
    mgrAt<Unk_Vec4>(data,0x10) = pos;
    __builtin_memcpy(data,(U8*)&loc+16,16);
    data[0x421] = mgrCall<U8>(n,0x280);
    mgrAt<Unk_ProcessHandleRec*>(data,0x438) = p->m_pHandle;
    mgrAt<U32>(data,0x440) = p->field_8c;
    mgrAt<void*>(data,0x448) = active ? body : nullptr;
    if (auto parent = mgrAt<void*>(n,0xa0))
        mgrAt<U32>(data,0x450) = mgrAt<U32>(parent,0x74);
    Unk_SpawnInfo_14ed1f0 spawn(0xf790f48c,sub_0a7dce0(p),&loc,data);
    sub_00d18f0(m,p);
    sub_0870530((Unk_NavCharacter*)n);
    mgrAt<U8>(n,0xcd0) |= 4;
    auto result = sub_0a80bb0(&spawn,nullptr);
    if (!result)
        sub_0a7f5b0(p);
    return result;
}

// @func 0x000cca80
void sub_00cca80()
{
    auto origin = mgrAt<Unk_Vec4>(g_172db10,0).m;
    sub_0aa82a0(0);
    Unk_ProcessHandle handles[20] = {};
    I32 count = sub_0105360(handles,20);
    Distance109 entries[20];
    for (I32 i=0; i<count; ++i) {
        auto h = handles[i];
        entries[i].handle = h;
        entries[i].distance = __FLT_MAX__;
        if (Unk_ProcessFromHandleUnchecked(h))
            entries[i].distance = distance109(origin,snapshot109(h,true));
    }
    qsort(entries,count,sizeof(*entries),sub_00d3080);
    I32 selected = 0;
    for (I32 i=0; i<count; ++i) {
        auto h = entries[i].handle;
        auto snap = snapshot109(h,true);
        if (!snap || ((mgrAt<U8>(snap,0x129)&2) && !mgrAt<U8>(snap,0x7c9)) || mgrAt<U8>(snap,0x7c8))
            continue;
        postEvent109(h,selected++<2 ? 0xea82909b : 0xe325a823);
    }
}

// @func 0x000cd550
void sub_00cd550(Unk_NpcManager* m)
{
    auto& mask = mgrAt<U32>(m,0x5368);
    if (!mask)
        return;
    if (mask&2)
        mask &= ~1u;
    auto tableId = mgrAt<U32>(m,0x536c);
    auto& list = mgrAt<void*>(m,0x5370);
    auto& stamp = mgrAt<I32>(m,0x5378);
    if (!tableId)
        list = nullptr;
    else if (stamp!=mgrAt<I32>(g_156a480,0x38)) {
        if (auto table = (const Unk_DcMap*)sub_0bc4c30(0xb025804c))
            list = (void*)sub_0bc4820(table,tableId);
        stamp = mgrAt<I32>(g_156a480,0x38);
    }
    U32 count = m->m_numNpc;
    float total = 0, eligible = 0;
    for (U32 i=0; i<count; ++i) {
        auto h = npcHandle109(m,i);
        auto snap = snapshot109(h,true);
        if (eligible109(snap)) {
            ++eligible;
            total += weight109(list,mgrAt<U32>(snap,0x20));
        }
    }
    if (eligible>0) {
        float uniform = 1.f/eligible;
        for (I32 event=0; event<17; ++event) {
            if (!(mask&(1u<<event)))
                continue;
            float random = sub_0c6f700();
            float cumulative = 0;
            for (U32 i=0; i<count; ++i) {
                auto h = npcHandle109(m,i);
                auto snap = snapshot109(h,true);
                if (!eligible109(snap))
                    continue;
                float chance = uniform;
                if (uniform<1 && total>0 && list)
                    chance = weight109(list,mgrAt<U32>(snap,0x20))/total;
                cumulative += chance;
                if (cumulative>random) {
                    if (Unk_ProcessFromHandleUnchecked(h))
                        postEvent109(h,0x31d8eca6,event);
                    break;
                }
            }
        }
    }
    mask = 0;
}

// @func 0x000cdca0
void sub_00cdca0(Unk_NpcManager* m)
{
    sub_00ce070(m);
    ProcessVisionChecksResults(m);
    sub_00cbb50(m);
    for (U32 i=0; i<m->m_numNpc; ++i)
        if (auto p = sub_00c9250(m,i))
            sub_009fc30((Character*)p);
    sub_0896970(&g_167b580);
    updateCoordinators109(sub_0201500());
    GatherPostJobs(m);
    sub_00ce3b0(m);
    for (U32 i=0; i<m->m_numNpc; ++i) {
        auto p = sub_00c9250(m,i);
        if (!p || !(mgrAt<U16>(p,0x40)&0x8000))
            continue;
        auto nav = sub_08681a0((Character*)p);
        mgrAt<NavMap*>(nav,0x80)->sub_0886c60();
        if (auto vision = mgrAt<void*>(p,0xf18))
            sub_01a3350(vision);
    }
    if (mgrAt<float>(m,0xc)>0 || g_15761d0[0xba])
        sub_00cc8b0(m);
    sub_00ce480(m);
    g_15761d0[0x20d] = g_15761d0[0x20c];
    if ((g_15761d0[0x65] || (g_15dee08[0x32] && sub_03f3780(g_15d5d40))) && numLimbo(m)>0)
        sub_00ce630(m);
    mgrAt<U32>(m,0x40) = m->m_numNpc;
    copyHandles((Unk_ProcessHandle*)((U8*)m+0x48),(Unk_ProcessHandle*)((U8*)m+0xc8),m->m_numNpc);
}

// @func 0x000ce070
void sub_00ce070(Unk_NpcManager* m)
{
    alignas(16) U8 noises[128][0x60] = {};
    U32 count = 0;
    auto& lock = mgrAt<volatile I64>(m,0x510);
    for (;;) {
        Unk_SpinLockAcquire(&lock);
        auto& pending = mgrAt<I32>(m,0x538);
        if (pending<=0) {
            Unk_SpinLockRelease(&lock);
            break;
        }
        auto& first = mgrAt<I32>(m,0x530);
        auto slot = mgrAt<U8*>(m,0x540)+first*0x60;
        --pending;
        if (++first>=mgrAt<I32>(m,0x548))
            first -= mgrAt<I32>(m,0x548);
        Sort109<3>::copy(noises[count],slot);
        Unk_SpinLockRelease(&lock);
        prepNoise109(noises[count++]);
    }
    if (count>=2) {
        ScopedTempAllocator temp("",0,"");
        auto bytes = count*0x60;
        sub_00d7f20(noises,count,sub_00d5910,(I32*)::operator new[](bytes),bytes);
    }
    for (U32 i=0; i<m->m_numNpc; ++i) {
        auto p = sub_00c9250(m,i);
        if (!p || mgrCall<bool>(p,0x6c0) || !mgrCall<bool>(p,0xc40) || !count || !mgrAt<void*>(p,0xf40))
            continue;
        U32 previous = 0;
        for (U32 j=0; j<count && noises[j][0x50]; ++j) {
            auto id = mgrAt<U32>(noises[j],0);
            auto settings = mgrAt<const Unk_NoiseSettings*>(noises[j],0x48);
            if (id!=previous) {
                if (auto custom = sub_01d02c0(id,(Character*)p))
                    settings = custom;
                previous = id;
            }
            applyNoise109(noises[j],(Character*)p,settings);
        }
    }
    for (U32 i=0; i<count; ++i)
        endNoise109(noises[i]);
}

// @func 0x000ce630
void sub_00ce630(Unk_NpcManager* m)
{
    I32 capacity = m->m_numNpc;
    for (I32 i=0; i<numLimbo(m); ++i)
        if (!(limbo(m,i)[0x44]&1))
            ++capacity;
    if (capacity<=0)
        return;
    ScopedTempAllocator temp("",0,"");
    auto entries = new LimboDistance109[capacity];
    I32 count = 0;
    U64 forced = 0;
    for (I32 i=0; i<numLimbo(m); ++i) {
        auto entry = limbo(m,i);
        if (entry[0x44]&1)
            continue;
        auto& row = entries[count++];
        sub_00d5d20(&row,&mgrAt<Unk_Vec4>(entry,0x20),i);
        row.limbo = true;
    }
    for (U32 i=0; i<m->m_numNpc; ++i) {
        auto p = sub_00c9250(m,i);
        if (!p || mgrCall<bool>(p,0x6c0))
            continue;
        auto index = numLimbo(m)+i;
        if (!(mgrAt<U64>(p,0xcd0)&(1ull<<59)))
            forced |= 1ull<<index;
        auto& row = entries[count++];
        auto loc = mgrAt<BoundFrame>(p,0xd0).GetLocatorWs();
        sub_00d5d20(&row,&loc.m_pos,index);
        row.limbo = false;
        row.min.m *= _mm_set1_ps(0.7f);
    }
    U64 near = 0;
    bool network = g_15dee08[0x32];
    for (I32 i=0; i<(network ? 8 : 1); ++i) {
        if (!(network ? playerActive109(i) : sub_049c630(0)!=nullptr))
            continue;
        g_1575550 = i;
        sortLimbo109(entries,count,ComparePlayer);
        U64 mask = 0;
        for (I32 j=0; j<count && !(entries[j].perPlayer[i].m[0]>225.f); ++j)
            mask |= 1ull<<entries[j].index;
        near |= mask;
        if (g_15761d0[0x67]) {
            sub_0c84610(2);
            if (network)
                sub_0c84640("Limbo: %d NPCs found within %.1fm of player %d\n",__builtin_popcountll(mask),15.,i);
            else
                sub_0c84640("Limbo: %d NPCs found within %.1fm of single player\n",__builtin_popcountll(mask),15.);
        }
    }
    if (g_15761d0[0x67]) {
        for (I32 i=0; i<count; ++i) {
            auto& row = entries[i];
            char buffer[1024];
            I32 index = row.index-numLimbo(m);
            float distance = row.min.m[0];
            if (index>=0) {
                mgrAt<BoundFrame>(sub_00c9250(m,index),0xd0).GetLocatorWs();
                distance /= 0.7f;
            }
            int used = snprintf(buffer,sizeof buffer,index<0 ? "LIMBO %d: " : "NPC %d: ",index<0 ? (int)row.index : index);
            if (network) {
                for (int j=0; j<8; ++j)
                    if (playerActive109(j))
                        used += snprintf(buffer+used,sizeof buffer-used,"(%d : %.2f) ",j,row.perPlayer[j].m[0]);
            } else if (sub_049c630(0))
                used += snprintf(buffer+used,sizeof buffer-used,"(SP : %.2f) ",row.perPlayer[0].m[0]);
            snprintf(buffer+used,sizeof buffer-used,"(MIN : %.2f)",distance);
        }
    }
    sub_0c85090(2,0xff0000ff);
    bool overflow = false;
    if (__builtin_popcountll(forced)>8) {
        sub_0c84610(2);
        sub_0c84640("TOO MANY NPCs FORCED TO BE ACTIVE!\n");
        overflow = true;
    }
    if (__builtin_popcountll(near)>8) {
        sub_0c84610(2);
        sub_0c84640("TOO MANY NPCs WITHIN %.2fm OF PLAYERS!\n",15.);
        overflow = true;
    }
    sub_0c85090(2,~0u);
    sortLimbo109(entries,count,sub_00cfcd0);
    U64 active = forced | near;
    I32 mandatory = __builtin_popcountll(active);
    I32 slots = 8-mandatory;
    if (slots>count)
        slots = count;
    if (g_15761d0[0x67]) {
        sub_0c84610(2);
        sub_0c84640("Limbo: %d NPCs mandatorily active. Activate %d additional NPCs\n",mandatory,slots);
    }
    for (I32 i=0; i<count && slots>0; ++i) {
        U64 bit = 1ull<<entries[i].index;
        if (!(active&bit)) {
            active |= bit;
            --slots;
        }
    }
    Character* unload[128];
    U32 pending = 0;
    for (U32 i=0; i<m->m_numNpc; ++i) {
        auto p = sub_00c9250(m,i);
        if (p && !(active&(1ull<<(i+numLimbo(m)))) && !mgrCall<bool>(p,0x6c0))
            unload[pending++] = (Character*)p;
    }
    for (U32 i=0; i<pending; ++i)
        sub_00cfd00(m,unload[i]);
    if (m->m_numNpc>8) {
        pending = 0;
        for (U32 i=0; i<m->m_numNpc && m->m_numNpc-pending>8; ++i) {
            auto p = sub_00c9250(m,i);
            if (!(forced&(1ull<<(i+numLimbo(m)))))
                unload[pending++] = (Character*)p;
        }
        for (U32 i=0; i<pending; ++i)
            sub_00cfd00(m,unload[i]);
    }
    for (I32 i=0; i<numLimbo(m); ++i) {
        if (!(active&(1ull<<i)))
            continue;
        if (m->m_numNpc>=8) {
            sub_0c85090(2,0xff0000ff);
            sub_0c84610(2);
            sub_0c84640("TRYING TO RESTORE TOO MANY NPCS FROM LIMBO!\n");
            sub_0c85090(2,~0u);
        } else
            mgrAt<I32>(m,0x540c) = i;
        break;
    }
    mgrAt<U64>(m,0x5360) = active;
    if (overflow) {
        sub_0c85090(2,0xff0000ff);
        sub_0c84610(2);
        sub_0c84640("NO MORE THAN %d NPCS SHOULD BE ACTIVE AT ONCE!\n",8);
        sub_0c85090(2,~0u);
    }
}

// @func 0x000cf2c0
bool RestoreFromLimbo(Unk_NpcManager* m,I32 index,const Locator* loc,Process** out)
{
    alignas(16) U8 record[0x270] = {};
    copyLimbo109<true>(record,limbo(m,index));
    RECON_ASSERT(out,"ppOutProc",MANAGER_FILE,"RestoreFromLimbo",0x1178);
    validateLimbo109<0x1179>(record, "RestoreFromLimbo");
    *out = nullptr;
    auto userId = mgrAt<U32>(record,4);
    if (record[0x44]&1) {
        if (record[0x44]&16)
            *out = body109(g_1575558,userId);
        return true;
    }
    RemoveLimboRecord(m,index);
    if (sub_0a7a3d0(&g_1769bb0,userId)) {
        RECON_ASSERTF(false,"false",MANAGER_FILE,"RestoreFromLimbo",0x1195,
                      "NpcManagerNoProcessDereference::RestoreFromLimbo: trying to restore NPC '%s' that already exists!","");
        return true;
    }
    auto spawner = sub_07a0730(Unk_GetLevelMgr(),mgrAt<U32>(record,0));
    RECON_ASSERT(spawner,"pSpawner",MANAGER_FILE,"RestoreFromLimbo",0x119c);
    if (!spawner)
        return false;
    Unk_SpawnInfo_14ed1f0 info(spawner);
    alignas(16) U8 spawn[0x9e0] = {};
    sub_0bee270((ResolvedLook*)(spawn+0x98));
    initLimbo109(spawn+0x770);
    setupSpawn109(spawn,&info);
    copyLimbo109(spawn+0x770,record);
    spawn[0x89] |= 0x10;
    auto number = mgrAt<U32>(record,8);
    auto p = sub_0796530(spawner,spawn,loc ? loc : (Locator*)(record+0x20),0,userId,number);
    if (!p) {
        sub_0c84610(3);
        sub_0c84640("FAILED TO RESTORE NPC %d '%s'/'%s' FROM LIMBO (spawn failed)\n",number,"","");
        return false;
    }
    if (!Unk_TypeRecordIsA(p->field_38,g_156feb0)) {
        sub_0c84610(3);
        sub_0c84640("FAILED TO RESTORE NPC '%s'/'%s' FROM LIMBO (spawned process not an NPC)\n","","");
        return false;
    }
    auto n = (Character*)p;
    sub_00b8650(n,(const Unk_Zone*)(record+0x50));
    auto& flags = mgrAt<U64>(n,0xcd0);
    flags = (flags&~(1ull<<48)) | (U64((record[0x44]>>3)&1)<<48);
    sub_086a250((Unk_NavCharacter*)n,mgrAt<U32>(record,0x160),~0u);
    sub_086a1d0(n,mgrAt<I32>(record,0x164),-1);
    sub_00c22e0(n,mgrAt<I32>(record,0x168));
    if (record[0x44]&2)
        sub_00d09e0(m,n,0,record+0x100);
    for (I32 i=0; i<4; ++i) {
        auto& rec = mgrAt<Awareness109>(record,0x170+i*0x40);
        if (rec.flags&1)
            ApplyAwarenessRecord(m,n,&rec);
    }
    *out = p;
    return true;
}

// @func 0x000d2090
Unk_ProcessHandle sub_00d2090(Unk_NpcManager* m,U32 id)
{
    if (id==0xffb75566) {
        Unk_ProcessHandle h = {};
        if (auto p = sub_00d24c0(m,id)) {
            h.m_pRec = p->m_pHandle;
            h.m_id = p->field_8c;
        }
        return h;
    }
    if (id==0x14fef648 || id==0x52b42d91)
        return sub_00d2350(m,id==0x14fef648 ? 0x179bf7e7 : 0xac86ed29);
    for (U32 i=0; i<m->m_numNpc; ++i) {
        auto h = npcHandle109(m,i);
        auto p = Unk_ProcessFromHandleNoMark(h.m_pRec,h.m_id);
        if (!p)
            continue;
        sub_0a73a90((const ProcessSnapshot*)p->field_80);
        auto type = sub_00c6a30();
        auto snap = p->field_80;
        if (Unk_TypeRecordIsA(mgrAt<void*>(snap,8),type) && mgrAt<U32>(snap,0x20)==id)
            return h;
    }
    return {};
}

// @func 0x000d2960
void sub_00d2960(Unk_NpcManager* m,I32 event,const void* source)
{
    I32 count = m->m_numNpc;
    if (count<=0)
        return;
    bool sort = (U32)(event-4)<12 && (0xfcfu>>(event-4)&1);
    auto entries = (Distance109*)__builtin_alloca(count*sizeof(Distance109));
    auto origin = mgrAt<Unk_Vec4>(g_1622210,0xfe0).m;
    for (I32 i=0; i<count; ++i) {
        auto p = sub_00c9250(m,i);
        auto& h = entries[i].handle;
        h.m_pRec = p ? p->m_pHandle : nullptr;
        h.m_id = p ? p->field_8c : 0;
        auto snap = snapshot109(h,true);
        if (sort)
            entries[i].distance = Unk_ProcessFromHandleUnchecked(h) ? distance109(origin,snap) : __FLT_MAX__;
        else if (snap)
            mgrAt<BoundFrame>(snap,0x60).GetLocatorWs();
    }
    if (sort)
        qsort(entries,count,sizeof(*entries),sub_00d3080);
    for (I32 i=0; i<count; ++i) {
        auto h = entries[i].handle;
        if (!Unk_ProcessFromHandleUnchecked(h))
            continue;
        auto snap = snapshot109(h,true);
        U8 faction = source ? faction109(source) : sub_0062b50(0);
        if ((event|3)==7 && (!snap || (!g_1645f10.sub_07ce520(mgrAt<U8>(snap,0x100),faction) &&
                                      !g_1645f10.sub_07ce520(mgrAt<U8>(snap,0x100),sub_0062b50(0)))))
            continue;
        postEvent109(h,0x31d8eca6,event);
    }
}

// @func 0x000d3210
Unk_ProcessHandle sub_00d3210(Unk_NpcManager* m,Unk_ProcessHandle h,float limit)
{
    Unk_ProcessHandle best = {};
    auto player = checkedSnapshot109(h,sub_04d6c80);
    if (!player)
        return best;
    auto origin = mgrAt<BoundFrame>(player,0x60).GetLocatorWs().m_pos;
    auto faction = mgrAt<U8>(player,0x100);
    for (U32 i=0; i<m->m_numNpc; ++i) {
        auto npc = npcHandle109(m,i);
        auto snap = checkedSnapshot109(npc,sub_07dc960);
        if (!snap || !g_1645f10.sub_07ce520(mgrAt<U8>(snap,0x100),faction))
            continue;
        auto diff = mgrAt<BoundFrame>(snap,0x60).GetLocatorWs().m_pos.m-origin.m;
        auto sq = diff*diff;
        auto d = _mm_set1_ps((sq[0]+sq[1])+sq[2]);
        auto inv = _mm_rsqrt_ps(d);
        inv += inv*_mm_set1_ps(0.5f)*(_mm_set1_ps(1)-inv*inv*d);
        auto distance = _mm_and_ps(d*inv,_mm_cmple_ps(_mm_set1_ps(__FLT_MIN__),d))[0];
        if (!(distance>limit)) {
            limit = distance;
            best = npc;
        }
    }
    return best;
}

// @func 0x000d6320
void sub_00d6320(void* entries,I32 count,Compare109 compare,I32* stack,U32 capacity)
{
    Sort109<0>::sort(entries,count,compare,stack,capacity);
}

// @func 0x000d71e0
void sub_00d71e0(void* entries,I32 count,Compare109 compare,I32* stack,U32 capacity)
{
    Sort109<1>::sort(entries,count,compare,stack,capacity);
}

// @func 0x000d7860
void sub_00d7860(void* entries,I32 count,Compare109 compare,I32* stack,U32 capacity)
{
    Sort109<2>::sort(entries,count,compare,stack,capacity);
}

// @func 0x000d7f20
void sub_00d7f20(void* entries,I32 count,Compare109 compare,I32* stack,U32 capacity)
{
    Sort109<3>::sort(entries,count,compare,stack,capacity);
}

// @func 0x000d86f0
void sub_00d86f0()
{
    g_1570058 = 0;
    g_157005c = 150;
    g_1570060 = g_1570064 = 300;
    sub_00c8c00(&g_15700c0);
    __cxa_atexit((void(*)(void*))sub_00c8590,&g_15700c0,g_1520448);
    __sync_lock_test_and_set(&g_1575510.m_owner,0);
    g_1575510.m_count = 0;
    mgrAt<void*>(g_1575538,0) = g_1480560+16;
    __builtin_memset(g_1575538+8,0,16);
    sub_0002570(&g_1570068,"PostJobSpawner",PostJobSpawner);
    mgrAt<void*>(g_1570080,0) = g_14805a8+16;
    mgrAt<void*>(g_1570088,0) = g_14805d8+16;
    g_1570088[8] = sub_0062a90();
    mgrAt<void*>(g_1570098,0) = g_14805d8+16;
    g_1570098[8] = sub_0062a60();
    mgrAt<void*>(g_15700a8,0) = g_14805d8+16;
    g_15700a8[8] = sub_0062a70();
}
