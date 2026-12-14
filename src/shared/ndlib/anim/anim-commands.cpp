// shared/src/ndlib/anim/anim-commands.cpp (TU 1125, 0xa0aab0..0xa0c0b0, 10 functions).
// Reconstruction by o55-ndanim-5.  Path from the assert strings of ProcessAnimCmdList
// (0xa0b1a0), which pass this file name.
//
// Contents:
//   * sub_0a0ac90: cached build of a joint retarget entry (Unk_RetargetEntry, unk/ndphys.h)
//     between two skeletons.  A local static hash table keyed by the two hierarchy ids,
//     guarded by a local static spin lock, caches the entries.  No direct callers in the image.
//   * the out-of-line Insert of that table (corelib hashtable.h template, 0xa0bee0);
//   * the out-of-line virtuals of Unk_14eb570 (vt_14eb570, unk/anim-layer.h).
//
// ProcessAnimCmdList reconstructed by pending5 with external animation library calls.
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/nd-tu-statics.h"
#include "unk/memory.h"           // Unk_SpinLock, Unk_SpinLockAcquire / Release
#include "unk/hash.h"             // sub_0c685e0 (FNV-1a)
#include "unk/hashtable.h"        // Unk_HashTable
#include "unk/corelib-memory.h"   // sub_0c81090
#include "unk/ndlib-util.h"       // sub_0c810b0
#include "unk/ndphys.h"           // Unk_ArtSkel, Unk_RsxSkel, Unk_RetargetEntry
#include "unk/bound-frame.h"      // Locator
#include "unk/anim-layer.h"       // sub_09d3f00, Unk_14eb570

// @func 0x00a0aab0 sym=_ZL11sub_0a0aab0PcmPKcz
// @func 0x00a0ab70 sym=_ZL11sub_0a0ab70PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a0aab0, sub_0a0ab70)

// ---------------------------------------------------------------------------
// Retarget entry cache
// ---------------------------------------------------------------------------

// Key: {source hierarchy id, destination hierarchy id}, passed in one register.  [V 0xa0aec7]
struct Unk_RetargetKey
{
    uint32_t m_srcId;   // +0x00
    uint32_t m_dstId;   // +0x04
};

static inline bool operator==(const Unk_RetargetKey& a, const Unk_RetargetKey& b)
{
    return a.m_srcId == b.m_srcId && a.m_dstId == b.m_dstId;
}

// This table hashes the two words separately and xors the results.  [V 0xa0aed2..0xa0aef3,
// 0xa0bf14..0xa0bf32]
template <>
inline uint32_t Unk_HashTable<Unk_RetargetKey, Unk_RetargetEntry*>::Hash(Unk_RetargetKey key) const
{
    uint32_t h = sub_0c685e0(&key.m_srcId, 4, 0x811c9dc5u);
    return sub_0c685e0(&key.m_dstId, 4, 0x811c9dc5u) ^ h;
}

// One retarget record (0x2a bytes; array of 0x400 at Unk_RetargetEntry::m_pTable).
// File-local overlay: read by ApplyJointRetargets (0xa21660, not reconstructed).  [V 0xa0b049..0xa0b0a2]
struct Unk_JointRetargetRec
{
    uint8_t  m_00[0xe];   // +0x00 packed locator (sub_09d3f00)
    uint8_t  m_0e[0xe];   // +0x0e packed locator (sub_09d3f00)
    uint16_t m_22;        // +0x22 half 1.0 (0x3c00)
    uint16_t m_24;        // +0x24 source joint index
    uint16_t m_26;        // +0x26 destination joint index
    uint8_t  m_28;        // +0x28 0
    uint8_t  pad_29;
};

// Local static table (bss 0x172d870, guard 0x172d8b8): its constructor clears buckets,
// dead list, bucket count and the initialized flag.  [V 0xa0ace3..0xa0acf4]
struct Unk_RetargetCache : Unk_HashTable<Unk_RetargetKey, Unk_RetargetEntry*>
{
    Unk_RetargetCache()
    {
        m_buckets = NULL;
        m_pDeadList = NULL;
        m_numBuckets = 0;
        m_initialized = false;
    }
};

// Local static lock (bss 0x172d8c0, guard 0x172d8e0).  [V 0xa0ad24..0xa0ad2b]
struct Unk_RetargetCacheLock : Unk_SpinLock
{
    Unk_RetargetCacheLock()
    {
        __sync_lock_test_and_set(&m_word, (int64_t)0);
        field_10 = 0;
    }
};

// Returns in *ppOut the retarget entry from pSrc to pDst, building and caching it when it does
// not exist yet.  pSrcJointIds holds one joint id per source joint.  No callers in the image.
// @func 0x00a0ac90
void sub_0a0ac90(const Unk_ArtSkel* pSrc, const uint32_t* pSrcJointIds, const Unk_ArtSkel* pDst,
                 Unk_RetargetEntry** ppOut)
{
    static Unk_RetargetCache s_table;
    static Unk_RetargetCacheLock s_lock;

    if (!s_table.m_initialized)
        s_table.Init(0x80, "", 0, "");

    Unk_SpinLockAcquire(&s_lock.m_word);
    Unk_RetargetKey key = { pSrc->m_pRsxSkel->m_hierarchyId, pDst->m_pRsxSkel->m_hierarchyId };
    Unk_HashTable<Unk_RetargetKey, Unk_RetargetEntry*>::Iter it = s_table.Find(key);
    if (it.node != s_table.EndNode()) {
        *ppOut = it.node->value;
        Unk_SpinLockRelease(&s_lock.m_word);
        return;
    }
    Unk_SpinLockRelease(&s_lock.m_word);

    Unk_RetargetEntry* pEntry = (Unk_RetargetEntry*)sub_0c81090(0x28, 0x10);
    memset(pEntry, 0, 0x28);
    const Unk_RsxSkel* pSrcSkel = pSrc->m_pRsxSkel;
    const Unk_RsxSkel* pDstSkel = pDst->m_pRsxSkel;
    const uint32_t numSrc = pSrcSkel->m_numJoints;
    const uint32_t numDst = pDstSkel->m_numJoints;
    pEntry->m_srcId = pSrc->field_50;
    pEntry->m_dstId = pDst->field_50;
    pEntry->field_10 = pSrcSkel->m_hierarchyId;
    pEntry->field_14 = pDstSkel->m_hierarchyId;
    Unk_JointRetargetRec* pRecs = (Unk_JointRetargetRec*)sub_0c810b0(0xa800, 0x10);
    pEntry->m_pTable = pRecs;

    uint32_t count = 0;
    for (uint32_t i = 0; i < numSrc; ++i) {
        const uint32_t jointId = pSrcJointIds[i];
        uint32_t j = 0;
        for (; j < numDst; ++j)
            if (jointId == *(const uint32_t*)(pDst->field_38 + (uint64_t)j * 16))
                break;
        if (j == numDst)
            continue;
        Unk_JointRetargetRec* pRec = &pRecs[count];
        pRec->m_24 = (uint16_t)i;
        pRec->m_26 = (uint16_t)j;
        pRec->m_28 = 0;
        Locator a(_mm_setzero_ps(), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
        sub_09d3f00(pRec->m_0e, &a);
        Locator b(_mm_setzero_ps(), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
        sub_09d3f00(pRec->m_00, &b);
        pRec->m_22 = 0x3c00;
        ++count;
    }
    pEntry->field_20 = (uint16_t)count;
    pEntry->field_24 = 1.0f;
    *ppOut = pEntry;

    if (s_table.m_pDeadList) {
        Unk_SpinLockAcquire(&s_lock.m_word);
        Unk_RetargetKey newKey = { pSrc->m_pRsxSkel->m_hierarchyId, pDst->m_pRsxSkel->m_hierarchyId };
        s_table.Insert(newKey, pEntry, 1);
        Unk_SpinLockRelease(&s_lock.m_word);
    }
}

// ---------------------------------------------------------------------------
// Unk_14eb570 (vt_14eb570)
// ---------------------------------------------------------------------------

// @func 0x00a0be80
Locator Unk_14eb570::vf_18() const
{
    return Locator(_mm_setzero_ps(), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
}

// @func 0x00a0bea0 sym=_ZN11Unk_14eb570D2Ev
// @func 0x00a0beb0 sym=_ZN11Unk_14eb570D0Ev
Unk_14eb570::~Unk_14eb570()
{
}

// @func 0x00a0bec0
void Unk_14eb570::vf_28()
{
}

// @func 0x00a0bed0
void Unk_14eb570::vf_30()
{
}

// Out-of-line Insert of the cache table (instantiated from unk/hashtable.h).
// @func 0x00a0bee0 sym=_ZN13Unk_HashTableI15Unk_RetargetKeyP17Unk_RetargetEntryE6InsertES0_RKS2_i
template Unk_HashTable<Unk_RetargetKey, Unk_RetargetEntry*>::Iter
Unk_HashTable<Unk_RetargetKey, Unk_RetargetEntry*>::Insert(Unk_RetargetKey key,
                                                           Unk_RetargetEntry* const& value, int mode);
#include "unk/msg.h"
#include "unk/startup.h"

using GroupContext = Unk_AnimPluginGroupContext;
using RootContext = Unk_AnimPluginRoot;
using AnimEntry = Unk_9f99e0_Entry;
extern uint8_t g_153da20[];
extern uint16_t g_153da28;
void sub_09df180(void*);

// Opaque animation library calls. The first pointer of most is the status result.
void sub_0c8f300(void*,void*,uint32_t,void*,uint32_t);
void sub_0c8ae90(void*,RootContext*,void*,const Unk_RsxSkel*,void*,unsigned);
void sub_0c8bcd0(unsigned);
GroupContext* sub_0c8bcf0(RootContext*,unsigned,void*);
void sub_0c8bd40(void*,GroupContext*,RootContext*,unsigned);
void sub_0c8bd60(void*,GroupContext*,unsigned);
void sub_0c8d1f0(void*,GroupContext*,const void*,const void*);
void sub_0c8bff0(void*,GroupContext*);
void sub_0c8b150(void*,RootContext*);
void sub_0c8b050(void*,RootContext*);
void sub_0c8b010(void*,RootContext*);
void sub_0c8af00(void*,RootContext*);
void sub_0c8c160(void*,GroupContext*,unsigned,const Unk_9f99e0_Clip*,unsigned,float);
void sub_0c8c6f0(void*,GroupContext*,unsigned,unsigned,bool,unsigned,float,void*,void*);
void sub_0c8c940(void*,GroupContext*,unsigned,const void*,const void*,const void*);
void sub_0c8c620(void*,GroupContext*,unsigned);
void sub_0c8ca90(void*,GroupContext*,unsigned,const void*,const void*,const void*);
void sub_0c8ce70(void*,GroupContext*,unsigned,const void*,const void*,const void*);
void sub_0c8d100(void*,GroupContext*,unsigned,unsigned);
void sub_0c8b090(void*,RootContext*,void*,void*);
void sub_0c8bc50(void*,RootContext*);
void sub_0c8b200(void*,RootContext*,void*);
void sub_0c8afd0(void*,RootContext*);
void sub_0c8b2c0(void*,RootContext*);
void sub_0c8b4b0(void*,RootContext*);
void sub_0c8b5d0(void*,RootContext*,void*);
void sub_0c8af90(void*,RootContext*);
void sub_0c8b870(void*,RootContext*,void*,void*,unsigned,unsigned);
void sub_0c8b670(void*,RootContext*,void*,void*,unsigned,unsigned);
void sub_0c8ba60(void*,RootContext*,void*,unsigned,unsigned);

namespace {
template<class T>
T cmdRead(const void* data,unsigned offset)
{
    T result;
    memcpy(&result,(const char*)data+offset,sizeof(T));
    return result;
}
struct __attribute__((packed)) CmdOwner {
    const Unk_ArtSkel* skel;
    void* mirror[3];
    void* reserved[2];
    void* floats;
    void* channels;
    void* animData;
};
constexpr char cmdPath[] = "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/anim/anim-commands.cpp";
#define CMD_CHECK(c,t,l) RECON_ASSERT(c,t,cmdPath,"ProcessAnimCmdList",l)

void evaluateClip(void* status, GroupContext* group, const Unk_RsxSkel* s, CmdOwner* owner,
                  AnimEntry* anim,unsigned index,float phase,void* valid)
{
    auto clip = anim->field_28;
    if (g_1524d10[0x83]) {
        unsigned crc = sub_0c68740(clip,clip->field_08,0);
        auto& stored = *(unsigned*)((char*)anim+0x14);
        if (stored==0x12345) stored=crc;
        else CMD_CHECK(stored==crc,"pCmdEvalClip->m_pArtItemAnim->m_res.m_crc32 == crcValue",0x2a6);
    }
    if (clip->field_04 != s->m_hierarchyId) {
        auto dst = owner->skel;
        auto retarget = anim->m_skelId==dst->field_50 ? nullptr : sub_09d4130(anim->m_skelId,dst->field_50);
        if (retarget && !retarget->field_22) {
            CMD_CHECK(retarget->m_pTable,"pRetargetEntry->m_jointRetarget",0x2d6);
            auto src = (const Unk_ArtSkel*)sub_09d13b0(anim->m_skelId);
            ScopedTempAllocator temp("",0,"");
            Unk_JointParams* params = nullptr;
            Unk_JointValidBits* bits = nullptr;
            RetargetAnimUsingBatchMgr(anim,src,dst,retarget,&params,&bits,phase);
            sub_0c8ca90(status,group,index,params,nullptr,bits);
        } else if (anim->field_24 & 2) sub_0c8c620(status,group,index);
        else {
            memset(valid,0xff,16*s->field_18);
            unsigned off = cmdRead<unsigned>(s,0x2c);
            sub_0c8ca90(status,group,index,sub_09bb0b0(s),off ? (const char*)s+off : nullptr,valid);
        }
        return;
    }
    auto locations = [&]() -> void* {
        auto ptr = group->m_pLocs[index*group->m_20->m_02];
        return (void*)((uintptr_t)ptr & ~uintptr_t(1));
    };
    using Before = bool(*)(AnimEntry*,unsigned,unsigned,void*,float*,void**,void**,float);
    using After = void(*)(AnimEntry*,unsigned,unsigned,void*,float);
    if (auto before = cmdRead<Before>(g_1524d10,0x98)) {
        auto desc = group->m_20;
        unsigned n = cmdRead<uint8_t>(desc,0);
        if (n) if (auto ptr = locations()) {
            float overridePhase = __FLT_MAX__;
            void *src=nullptr, *dst=nullptr;
            if (before(anim,cmdRead<uint16_t>(desc,4),n,ptr,&overridePhase,&src,&dst,phase) && src && dst) {
                sub_0c8c160(status,group,index,anim->field_28,0,overridePhase==__FLT_MAX__ ? phase : overridePhase);
                memcpy(dst,ptr,48*cmdRead<uint8_t>(desc,0));
                memcpy(ptr,src,48*cmdRead<uint8_t>(desc,0));
            }
        }
    }
    sub_0c8c160(status,group,index,clip,0,phase);
    if (auto after = cmdRead<After>(g_1524d10,0xa0)) {
        auto desc = group->m_20;
        unsigned n = cmdRead<uint8_t>(desc,0);
        if (n) if (auto ptr = locations()) after(anim,cmdRead<uint16_t>(desc,4),n,ptr,phase);
    }
}
}

// @func 0x00a0b1a0
void ProcessAnimCmdList(const Unk_AnimCmdList* list, Unk_AnimMgrCmdFn fn, void*)
{
    unsigned end = list->m_numWords;
    if (!end) return;
    ScopedTempAllocator temp("",0,"");
    auto data = sub_0c810b0(0x10000,128);
    auto aux = sub_0c810b0(0x1000,128);
    auto pipeline = sub_0c81090(0x58,128);
    *(uint64_t*)((char*)pipeline+16) = 0;
    sub_0c8f300(pipeline,data,0x10000,aux,0x1000);
    auto scratch = sub_0c810b0(0x1000,128);
    alignas(32) unsigned char storage[0x80] = {};
    auto root = (RootContext*)storage;
    GroupContext empty = {};
    empty.m_00 = root;
    GroupContext* group = nullptr;
    CmdOwner* owner = nullptr;
    const Unk_RsxSkel* skel = nullptr;
    void* workspace = nullptr;
    unsigned section = 0;
    uint64_t status;
    alignas(16) uint8_t valid[0x12c0];
    auto defaults = [&]() {
        memset(valid,0xff,16*skel->field_18);
        return valid;
    };
    for (unsigned i=0; i<end;) {
        auto p = list->m_pWords+i;
        _mm_prefetch((const char*)(p+32),_MM_HINT_T0);
        unsigned opcode = uint16_t(*p);
        i += *p>>16;
        auto ptr = [&](unsigned off) { return cmdRead<void*>(p,off); };
        switch (opcode) {
        case 0:
            owner = (CmdOwner*)(p+1);
            skel = owner->skel->m_pRsxSkel;
            workspace = sub_0c810b0(cmdRead<uint16_t>(skel,0x1e),128);
            break;
        case 1:
            sub_0c8ae90(&status,root,pipeline,skel,workspace,section++);
            *(CmdOwner**)(storage+8) = owner;
            *(void**)(storage+16) = g_153da20;
            *(uint16_t*)(storage+24) = g_153da28;
            break;
        case 2: case 25: case 26: case 27:
            break;
        case 3: {
            unsigned n = p[2];
            sub_0c8bcd0(2*n);
            group = sub_0c8bcf0(root,2*n,scratch);
            sub_0c8bd40(&status,group,root,p[1]);
            sub_0c8bd60(&status,group,n);
            if ((unsigned)status) sub_09df180(const_cast<Unk_AnimCmdList*>(list));
            break;
        }
        case 4: {
            auto s = (const Unk_RsxSkel*)group->m_00->m_20;
            sub_0c8d1f0(&status,group,(const char*)s+s->m_defaultJointsOfs,
                        (const char*)s+cmdRead<unsigned>(s,0x2c));
            sub_0c8bff0(&status,group);
            group = nullptr;
            break;
        }
        case 5: sub_0c8b150(&status,root); break;
        case 6:
            *(void**)(storage+8) = nullptr;
            sub_0c8b050(&status,root);
            sub_0c8b010(&status,root);
            sub_0c8af00(&status,root);
            break;
        case 7: section=0; owner=nullptr; break;
        case 8: {
            auto anim = (AnimEntry*)ptr(4);
            evaluateClip(&status,group,skel,owner,anim,p[3],cmdRead<float>(p,16),valid);
            break;
        }
        case 9:
            sub_0c8c6f0(&status,group,p[1],p[2],p[3]==p[2],p[4],cmdRead<float>(p,20),nullptr,nullptr);
            break;
        case 10:
            sub_0c8c940(&status,group,p[1],owner->mirror[0],owner->mirror[1],owner->mirror[2]);
            break;
        case 11: sub_0c8c620(&status,group,p[1]); break;
        case 12: sub_0c8ca90(&status,group,p[1],ptr(8),ptr(16),ptr(24)); break;
        case 13: {
            unsigned off = cmdRead<unsigned>(skel,0x2c);
            sub_0c8ca90(&status,group,p[1],sub_09bb0b0(skel),off ? (const char*)skel+off : nullptr,defaults());
            break;
        }
        case 14: sub_0c8ce70(&status,group,p[1],ptr(8),ptr(16),ptr(24)); break;
        case 15: sub_0c8d100(&status,group,p[1],p[2]); break;
        case 16: sub_0c8b090(&status,root,ptr(4),ptr(12)); break;
        case 17:
            if (cmdRead<uint16_t>(root->m_30,0x12)) sub_0c8bc50(&status,root);
            if (!root->m_40) sub_0c8b200(&status,root,owner->floats);
            sub_0c8afd0(&status,root);
            sub_0c8b2c0(&status,root);
            break;
        case 18: sub_0c8b4b0(&status,root); break;
        case 19:
            if (owner->channels && root->m_40+1==cmdRead<uint8_t>(root->m_20,0x12) &&
                cmdRead<uint16_t>(root->m_20,0x22)) sub_0c8b5d0(&status,root,owner->channels);
            sub_0c8af90(&status,root);
            break;
        case 20: case 21: {
            auto chain = (Unk_JointChainBase*)ptr(4);
            auto xforms = (Unk_AnimJointXform*)root->m_48;
            if (opcode==20) CMD_CHECK(chain,"pCmdInitJointSet->m_pJointSet",0x3f2);
            else CMD_CHECK(chain,"pCmdCommitJointSet->m_pJointSet",0x400);
            auto start = root->m_30->m_00;
            unsigned n = cmdRead<uint16_t>(root->m_30,10);
            float scale = cmdRead<float>(p,12);
            if (opcode==20) sub_0a17910(chain,xforms,start,n,scale);
            else sub_0a17c00(chain,xforms,start,n,true,scale);
            break;
        }
        case 22:
            // The sixth argument register also carries ptr(8), unused by the ND handler.
            fn(pipeline,group?group:&empty,owner,p[1],p+4);
            break;
        case 23:
            for (unsigned j=0; j<p[25]; ++j) {
                unsigned off = 4+32*j;
                unsigned start = cmdRead<uint16_t>(p,off+24), n = cmdRead<uint16_t>(p,off+26);
                switch (p[off/4]) {
                case 0: sub_0c8b670(&status,root,ptr(off+8),ptr(off+16),start,n); break;
                case 2: sub_0c8b870(&status,root,ptr(off+8),ptr(off+16),start,n); break;
                case 4: sub_0c8ba60(&status,root,ptr(off+16),start,n); break;
                }
            }
            break;
        case 24:
            sub_0c8b670(&status,root,ptr(4),ptr(12),p[5],p[6]);
            break;
        case 29: {
            auto src = (const Unk_ArtSkel*)ptr(4), dst = (const Unk_ArtSkel*)ptr(12);
            auto entry = sub_09d4130(src->field_50,dst->field_50);
            CMD_CHECK(entry,"pRetargetEntry",0x460);
            Unk_PostRetargetSetup setup = {entry,src,dst,ptr(20)};
            AddPostRetargetPlugin(pipeline,root,&setup);
            break;
        }
        default: CMD_CHECK(false,"false",0x472); break;
        }
    }
}
#undef CMD_CHECK
