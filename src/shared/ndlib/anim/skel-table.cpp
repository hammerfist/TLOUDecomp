// shared/src/ndlib/anim/skel-table.cpp (TU 1088, 0x9d10a0..0x9d440f, 33 functions; 33 here).
// Reconstruction by o55-ndanim-7.  Path from the assert strings.
//
// The skeleton table: up to 256 logged-in skeletons (g_171fc00, count g_1721400), looked up by
// skeleton id (Unk_ArtSkel +0x50), by name id, by pointer or by hierarchy id; a reference count
// per entry; a list of listeners (head g_1721c30) told about every login and logout; and the
// retarget table (48 entries at g_1721480, count g_1721c00) filled from the DC list
// LookupPointer(0xfe014fd2).  Types in unk/anim-layer.h and unk/ndphys.h.
//
// Names with image evidence: LoginSkeleton, AddRetargetEntry, LookupSkelByHierarchyId
// (sub_09d1510) (assert function names); m_table, m_pSkel, m_pRsxSkel, m_numEntries,
// kMaxNumEntries, m_numRetargetEntries, kMaxNumRetargetEntries, pSkelRetarget (assert texts).
//
// Retarget construction and listener initialisation added by pending5.
//
// The table entries are reached through the GOT in some functions (0x1512fe0, 0x1512ba8) and
// directly in others; both are the same extern arrays.
#include <stddef.h>
#include <stdint.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/ndlib-util.h"   // StringToStringId
#include "unk/script.h"       // LookupPointer
#include "unk/level.h"        // Unk_GetGameIface
#include "unk/ndphys.h"       // Unk_ArtSkel, Unk_RsxSkel, Unk_RetargetEntry, sub_09d1510, sub_09d4130
#include "unk/anim-layer.h"   // Unk_SkelTableEntry, Unk_SkelTableListener, sub_09d13b0

#define SKEL_TABLE_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/anim/skel-table.cpp"

static const uint32_t kMaxNumEntries = 256;
static const uint32_t kMaxNumRetargetEntries = 48;

static_assert(sizeof(Unk_SkelTableEntry) == 0x18, "size");
static_assert(sizeof(Unk_RetargetEntry) == 0x28, "size");
static_assert(sizeof(Unk_DcSkelRetarget) == 0x30, "size");

// @func 0x009d10a0 sym=_ZL11sub_09d10a0PcmPKcz
// @func 0x009d1160 sym=_ZL11sub_09d1160PKcibS0_z
ND_TU_STATIC_HELPERS(sub_09d10a0, sub_09d1160)

Unk_SkelTableEntry g_171fc00[256];
uint32_t           g_1721400;
Unk_RetargetEntry  g_1721480[48];
uint32_t           g_1721c00;
uint32_t           g_1721c04;
uint64_t           g_1721c10[2];
uint64_t           g_1721c20[2];

// Listener list head (vt_14eaeb0).  Read with direct rip-relative loads (internal in the
// original); kept external so the image address maps to it (as g_171fad8 in mesh-table.cpp).
Unk_SkelTableListener g_1721c30;   // constructed by the static initialiser 0x9d43f0 below


// Last entry whose skeleton has this id.
static inline Unk_SkelTableEntry* SkelTable_FindById(uint32_t skelId)
{
    for (int i = g_1721400 - 1; i >= 0; i--) {
        if (g_171fc00[i].m_pSkel && g_171fc00[i].m_pSkel->field_50 == skelId)
            return &g_171fc00[i];
    }
    return NULL;
}

// Last entry holding this skeleton.
static inline Unk_SkelTableEntry* SkelTable_FindBySkel(const Unk_ArtSkel* pSkel)
{
    for (int i = g_1721400 - 1; i >= 0; i--) {
        if (g_171fc00[i].m_pSkel == pSkel)
            return &g_171fc00[i];
    }
    return NULL;
}

// Last entry with this name id.
static inline Unk_ArtSkel* SkelTable_FindByNameId(uint32_t nameId)
{
    if (g_1721400 == 0)
        return NULL;
    for (int i = g_1721400 - 1; i >= 0; i--) {
        if (g_171fc00[i].m_nameId == nameId)
            return g_171fc00[i].m_pSkel;
    }
    return NULL;
}

// Generation stamp: incremented, skipping 0.
static inline void SkelTable_BumpGeneration()
{
    uint32_t g = g_1721c04 + 1;
    g_1721c04 = g ? g : 1;
}

// @func 0x009d1280
void sub_09d1280()
{
    g_1721c10[1] = ~0ull;
    g_1721c20[1] = ~0ull;
    g_1721c10[0] = ~0ull;
    g_1721c20[0] = ~0ull;
}

// @func 0x009d12b0
void sub_09d12b0()
{
    g_1721c30.m_pNext = &g_1721c30;
    g_1721c30.m_pPrev = &g_1721c30;
}

// @func 0x009d12d0
void sub_09d12d0(Unk_SkelTableListener* pListener)
{
    pListener->m_pNext = pListener;   // INFERRED: overwritten at once; kept as compiled
    pListener->m_pNext = g_1721c30.m_pNext;
    pListener->m_pPrev = &g_1721c30;
    pListener->m_pNext->m_pPrev = pListener;
    pListener->m_pPrev->m_pNext = pListener;
}

// @func 0x009d1300
void sub_09d1300(Unk_SkelTableListener* pListener)
{
    Unk_SkelTableListener* pNext = pListener->m_pNext;
    pNext->m_pPrev = pListener->m_pPrev;
    pListener->m_pPrev->m_pNext = pNext;
    pListener->m_pNext = NULL;
    pListener->m_pPrev = NULL;
}

// @func 0x009d1320
Unk_SkelTableEntry* sub_09d1320(uint32_t skelId)
{
    return SkelTable_FindById(skelId);
}

// @func 0x009d1370
Unk_SkelTableEntry* sub_09d1370(const Unk_ArtSkel* pSkel)
{
    return SkelTable_FindBySkel(pSkel);
}

// @func 0x009d13b0
// Declared in unk/anim-layer.h as returning Unk_AnimSkelInfo* (the same object seen by other
// users); the table stores it as Unk_ArtSkel*.
Unk_AnimSkelInfo* sub_09d13b0(uint32_t skelId)
{
    Unk_SkelTableEntry* pEntry = SkelTable_FindById(skelId);
    return pEntry ? (Unk_AnimSkelInfo*)pEntry->m_pSkel : NULL;
}

// @func 0x009d1400
const char* sub_09d1400(uint32_t skelId)
{
    Unk_SkelTableEntry* pEntry = SkelTable_FindById(skelId);
    return pEntry ? pEntry->m_pName : NULL;
}

// @func 0x009d1470
uint32_t sub_09d1470(uint32_t skelId)
{
    Unk_SkelTableEntry* pEntry = SkelTable_FindById(skelId);
    return pEntry ? pEntry->m_nameId : 0;
}

// @func 0x009d14d0
Unk_ArtSkel* sub_09d14d0(uint32_t nameId)
{
    return SkelTable_FindByNameId(nameId);
}

// @func 0x009d1510
// LookupSkelByHierarchyId (assert function name): last skeleton whose RSX skeleton has this
// hierarchy id.
Unk_ArtSkel* sub_09d1510(uint32_t hierarchyId)
{
    if (g_1721400 == 0)
        return NULL;
    for (int i = g_1721400 - 1; i >= 0; i--) {
        RECON_ASSERT(g_171fc00[i].m_pSkel, "m_table[i].m_pSkel", SKEL_TABLE_FILE,
                     "LookupSkelByHierarchyId", 0xa6);
        RECON_ASSERT(g_171fc00[i].m_pSkel->m_pRsxSkel, "m_table[i].m_pSkel->m_pRsxSkel",
                     SKEL_TABLE_FILE, "LookupSkelByHierarchyId", 0xa7);
        if (g_171fc00[i].m_pSkel->m_pRsxSkel->m_hierarchyId == hierarchyId)
            return g_171fc00[i].m_pSkel;
    }
    return NULL;
}

// @func 0x009d1600
void sub_09d1600(const Unk_ArtSkel* pSkel)
{
    Unk_SkelTableEntry* pEntry = SkelTable_FindBySkel(pSkel);
    if (pEntry)
        pEntry->m_refCount++;
}

// @func 0x009d1650
void sub_09d1650(const Unk_ArtSkel* pSkel)
{
    Unk_SkelTableEntry* pEntry = SkelTable_FindBySkel(pSkel);
    if (pEntry)
        pEntry->m_refCount--;
}

// @func 0x009d16a0
// A skeleton id already in the table is reported (unless either game-interface byte +0x2e7d or
// +0x2e98 is set) and not added again.
void LoginSkeleton(Unk_ArtSkel* pSkel, const char* pName)
{
    Unk_SkelTableEntry* pExisting = SkelTable_FindById(pSkel->field_50);
    if (pExisting) {
        const uint8_t* pIface = (const uint8_t*)Unk_GetGameIface();
        if (pIface[0x2e7d] == 0 && pIface[0x2e98] == 0) {
            RECON_ASSERTF(false, "false", SKEL_TABLE_FILE, "LoginSkeleton", 0xd5,
                          "Skeleton ID 0x%X logged in from multiple actors (%s and %s)\n"
                          "This will cause all sorts of terrible problems -- please fix immediately.",
                          pSkel->field_50, pExisting->m_pName, pName);
        }
        return;
    }

    RECON_ASSERT(g_1721400 < kMaxNumEntries, "m_numEntries < kMaxNumEntries", SKEL_TABLE_FILE,
                 "LoginSkeleton", 0xdb);
    Unk_SkelTableEntry& entry = g_171fc00[g_1721400];
    entry.m_pSkel = pSkel;
    entry.m_pName = pName;
    entry.m_nameId = StringToStringId(pName, true);
    entry.m_refCount = 0;
    g_1721400++;
    SkelTable_BumpGeneration();

    for (Unk_SkelTableListener* p = g_1721c30.m_pNext; p != &g_1721c30; p = p->m_pNext)
        p->vf_08(pSkel, pName);
}

// @func 0x009d1890
// Logout: every entry holding the skeleton clears the retarget entries of its id, tells the
// listeners (only while referenced) and is replaced by the last entry.
void sub_09d1890(Unk_ArtSkel* pSkel, const char* pName)
{
    for (int i = 0; (uint32_t)i < g_1721400; i++) {
        if (g_171fc00[i].m_pSkel != pSkel)
            continue;
        sub_09d1a00(pSkel->field_50);   // inlined in the original
        Unk_SkelTableEntry* pEntry = &g_171fc00[i];
        if (g_171fc00[i].m_refCount > 0) {
            for (Unk_SkelTableListener* p = g_1721c30.m_pNext; p != &g_1721c30; p = p->m_pNext)
                p->vf_00(pSkel, pName);
        }
        g_1721400--;
        const Unk_SkelTableEntry& last = g_171fc00[g_1721400];
        pEntry->m_pSkel = last.m_pSkel;
        pEntry->m_pName = last.m_pName;
        g_171fc00[i].m_nameId = last.m_nameId;
        pEntry->m_refCount = last.m_refCount;
        i--;
    }
    SkelTable_BumpGeneration();
}

// @func 0x009d1a00
void sub_09d1a00(uint32_t skelId)
{
    for (uint32_t i = 0; i < g_1721c00; i++) {
        Unk_RetargetEntry& e = g_1721480[i];
        if (e.m_srcId == skelId || e.m_dstId == skelId) {
            e.m_srcId = 0;
            e.m_dstId = 0;
            e.m_pTable = NULL;
        }
    }
}

// @func 0x009d1a50
int32_t sub_09d1a50(uint32_t nameId)
{
    int32_t total = 0;
    if (g_1721400 == 0)
        return 0;
    for (int i = g_1721400 - 1; i >= 0; i--) {
        if (g_171fc00[i].m_nameId == nameId)
            total += g_171fc00[i].m_refCount;
    }
    return total;
}

// @func 0x009d1a90
// Returns true; no callers or references found.  Parameters UNRESOLVED.
bool sub_09d1a90()
{
    return true;
}

// The body of AddRetargetEntry, inlined into sub_09d1aa0.
static inline void SkelTable_AddRetarget(const Unk_DcSkelRetarget* pRec)
{
    RECON_ASSERTF(g_1721c00 < kMaxNumRetargetEntries,
                  "m_numRetargetEntries < kMaxNumRetargetEntries", SKEL_TABLE_FILE,
                  "AddRetargetEntry", 0x1bc, "AddRetargetEntry: Exceeded %d retargets\n",
                  kMaxNumRetargetEntries);
    Unk_RetargetEntry& e = g_1721480[g_1721c00++];
    e.m_pRec = pRec;
    e.field_24 = pRec->m_28;
    e.m_srcId = 0;
    e.m_dstId = 0;
    e.m_pTable = NULL;
    e.field_20 = pRec->m_20;
    e.field_22 = 0;
}

// @func 0x009d1aa0
// Adds a retarget entry for every record of the DC list 0xfe014fd2.  (The database name
// AddRetargetEntry came from the inlined callee's assert; that function is 0x9d1be0.)
void sub_09d1aa0()
{
    const Unk_DcSkelRetargetList* pList = (const Unk_DcSkelRetargetList*)LookupPointer(0xfe014fd2);
    if (pList) {
        for (uint32_t i = 0; i < pList->m_count; i++)
            SkelTable_AddRetarget(&pList->m_pArray[i]);
    }
}

// @func 0x009d1be0
void AddRetargetEntry(const Unk_DcSkelRetarget* pRec)
{
    SkelTable_AddRetarget(pRec);
}

// Float to half with flush to zero below the half range and infinity above it (NaN is not
// preserved); the sign is or-ed in.  Bit form as in 0x9d3f0d..0x9d3f56.
static inline uint16_t SkelTable_FloatToHalf(uint32_t u)
{
    uint32_t exp = (u >> 23) & 0xff;
    uint32_t s = u << 3;
    uint32_t h = ((s & 0xfc000000) + (s & 0x03ff0000) + 0x40000000) >> 16;
    if (exp <= 0x70)
        h = 0;
    if (exp > 0x8e)
        h = 0x7c00;
    return (uint16_t)(h | ((u >> 16) & 0x8000));
}

// @func 0x009d3f00
// Packs a locator into 7 halfs: position xyz, rotation xyzw.
void sub_09d3f00(void* pOut14, const Locator* pLoc)
{
    uint16_t* pOut = (uint16_t*)pOut14;
    const uint32_t* pPos = (const uint32_t*)&pLoc->m_pos;
    const uint32_t* pRot = (const uint32_t*)&pLoc->m_rot;
    pOut[0] = SkelTable_FloatToHalf(pPos[0]);
    pOut[1] = SkelTable_FloatToHalf(pPos[1]);
    pOut[2] = SkelTable_FloatToHalf(pPos[2]);
    pOut[3] = SkelTable_FloatToHalf(pRot[0]);
    pOut[4] = SkelTable_FloatToHalf(pRot[1]);
    pOut[5] = SkelTable_FloatToHalf(pRot[2]);
    pOut[6] = SkelTable_FloatToHalf(pRot[3]);
}

// @func 0x009d4120
// Empty (called by PostRenderCameraFinalized).
void sub_09d4120()
{
}

// @func 0x009d4130
const Unk_RetargetEntry* sub_09d4130(uint32_t srcId, uint32_t dstId)
{
    for (uint64_t i = 0; i < g_1721c00; i++) {
        if (g_1721480[i].m_srcId == srcId && g_1721480[i].m_dstId == dstId)
            return &g_1721480[i];
    }
    return NULL;
}

// Shared body of sub_09d4180 / sub_09d4260: the retarget entry between the skeletons of the
// two names, with field_22 set to value.
static inline bool SkelTable_SetRetargetFlag(uint32_t srcNameId, uint32_t dstNameId, uint16_t value)
{
    Unk_ArtSkel* pSrc = SkelTable_FindByNameId(srcNameId);
    Unk_ArtSkel* pDst = SkelTable_FindByNameId(dstNameId);
    if (!pSrc || !pDst)
        return false;
    Unk_RetargetEntry* pEntry = (Unk_RetargetEntry*)sub_09d4130(pSrc->field_50, pDst->field_50);
    if (!pEntry)
        return false;
    pEntry->field_22 = value;
    return true;
}

// @func 0x009d4180
bool sub_09d4180(uint32_t srcNameId, uint32_t dstNameId)
{
    return SkelTable_SetRetargetFlag(srcNameId, dstNameId, 0);
}

// @func 0x009d4260
bool sub_09d4260(uint32_t srcNameId, uint32_t dstNameId)
{
    return SkelTable_SetRetargetFlag(srcNameId, dstNameId, 1);
}

// @func 0x009d4340
// Calls fn for every retarget entry with field_22 clear whose source or destination is the
// skeleton id.
void sub_09d4340(uint32_t skelId, uint32_t arg, Unk_SkelRetargetFn fn, void* pCtx)
{
    for (uint32_t i = 0; i < g_1721c00; i++) {
        Unk_RetargetEntry* pEntry = &g_1721480[i];
        if (pEntry->field_22 != 0)
            continue;
        if (pEntry->m_srcId == skelId || pEntry->m_dstId == skelId)
            fn(skelId, arg, pEntry, pCtx);
    }
}

// @func 0x009d43d0
void Unk_SkelTableListener::vf_00(Unk_ArtSkel* pSkel, const char* pName)
{
}

// @func 0x009d43e0
void Unk_SkelTableListener::vf_08(Unk_ArtSkel* pSkel, const char* pName)
{
}
#include "unk/msg.h"
#include "unk/ndlib-io.h"
#include "unk/corelib-memory.h"

void sub_0c84610(uint32_t);
void sub_0c84a70(const char*,...);
struct Unk_ScopedLevelMemAlloc {
    Unk_ScopedLevelMemAlloc(Unk_Package*,const char*,int,const char*);
    ~Unk_ScopedLevelMemAlloc();
    alignas(16) unsigned char storage[0x80]; // opaque allocator, allocator-levelmem.cpp
};

struct BindMatrix { __m128 rows[3]; };
namespace {
struct JointMap {
    uint8_t child[14],parent[14];
    uint16_t translation[3],scale,src,dst;
    uint8_t flags,pad;
};
static_assert(sizeof(JointMap)==42,"packed joint mapping");

static __m128 Cross(__m128 a,__m128 b)
{
    return _mm_permute_ps(_mm_sub_ps(_mm_mul_ps(a,_mm_permute_ps(b,9)),
                                     _mm_mul_ps(_mm_permute_ps(a,9),b)),9);
}

// Invert an affine transform, retaining the transposed 3x4 storage of the bind pose.
static BindMatrix InverseBind(const Unk_Mat44& m)
{
    __m128 a=m.row[0].m,b=m.row[1].m,c=m.row[2].m,t=m.row[3].m;
    BindMatrix out={{Cross(b,c),Cross(c,a),Cross(a,b)}};
    auto inv=UnkV_RecipNR(UnkV_Dot3(c,out.rows[2]));
    for(auto& row:out.rows) {
        row=_mm_mul_ps(row,inv);
        row=_mm_blend_ps(row,_mm_sub_ps(_mm_setzero_ps(),UnkV_Dot3(row,t)),8);
    }
    return out;
}

static Locator BindLocator(const BindMatrix& b)
{
    __m128 x=b.rows[0],y=b.rows[1],z=b.rows[2],w=_mm_setr_ps(0,0,0,1);
    _MM_TRANSPOSE4_PS(x,y,z,w);
    Unk_Mat44 inv={{x,y,z,w}};
    BindMatrix pose=InverseBind(inv);
    x=pose.rows[0];
    y=pose.rows[1];
    z=pose.rows[2];
    w=_mm_setr_ps(0,0,0,1);
    _MM_TRANSPOSE4_PS(x,y,z,w);
    Unk_Mat44 world={{x,y,z,w}};
    Unk_Vec4 rotation;
    sub_0cd1060(&rotation,world);
    return Locator(w,rotation.m);
}

static Locator RelativeBind(const BindMatrix& ref,const BindMatrix& other)
{
    auto a=BindLocator(ref);
    auto b=BindLocator(other);
    return Locator(UnkQ_InvRotate(a.m_rot.m,_mm_sub_ps(b.m_pos.m,a.m_pos.m)),
                   UnkQ_Mul(UnkQ_Conj(a.m_rot.m),b.m_rot.m));
}

static int JointOffset(const Unk_ArtSkel* skel,uint32_t name)
{
    for(unsigned i=0;i<skel->m_pRsxSkel->m_numJoints;i++)
        if(*(const uint32_t*)(skel->field_38+i*16)==name)return i;
    return -1;
}

static float BoneLength(const Unk_JointParams& p)
{
    return _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(p.m_trans,p.m_trans)));
}
}

#define RETARGET_CHECK(c,t,l) RECON_ASSERT(c,t,SKEL_TABLE_FILE,"BuildRetargetEntry",l)

// @func 0x009d2210
bool BuildRetargetEntry(Unk_RetargetEntry* entry,const Unk_ArtSkel* src,const Unk_ArtSkel* dst,
                        const Unk_JointParams* from,const Unk_JointParams* to,
                        const BindMatrix* srcBind,const BindMatrix* dstBind)
{
    RETARGET_CHECK(entry,"pRetargetEntry",0x220);
    RETARGET_CHECK(entry->m_pRec,"pRetargetEntry->m_pSkelRetarget",0x221);
    RETARGET_CHECK(src,"pSrcSkel",0x222);
    RETARGET_CHECK(dst,"pDestSkel",0x223);
    const auto rec=entry->m_pRec;
    int count=*(const int*)&rec->m_20;
    RETARGET_CHECK(count>0||(count==0&&((const Unk_AnimSkelInfo*)src)->m_numJoints<=1024&&
                   ((const Unk_AnimSkelInfo*)dst)->m_numJoints<=1024),
                   "(pRetargetEntry->m_pSkelRetarget->m_count > 0) || (pRetargetEntry->m_pSkelRetarget->m_count == 0 && pSrcSkel->m_numJoints <= kDefaultRetargetJointCount && pDestSkel->m_numJoints <= kDefaultRetargetJointCount)",0x224);
    auto sh=sub_09bb090(src->m_pRsxSkel);
    auto dh=sub_09bb090(dst->m_pRsxSkel);
    entry->m_srcId=src->field_50;
    entry->m_dstId=dst->field_50;
    entry->field_10=src->m_pRsxSkel->m_hierarchyId;
    entry->field_14=dst->m_pRsxSkel->m_hierarchyId;
    if(entry->field_10==entry->field_14)return true;
    if(!entry->m_pTable) {
        Unk_ScopedLevelMemAlloc scope(sub_0a58390(&g_1754d68),"",0,"");
        entry->m_pTable=operator new[](sizeof(JointMap)*(entry->field_20?entry->field_20:1024),16u);
    }
    struct Pair { uint32_t source,destination; uint8_t flags,pad[3]; };
    auto pairs=*(const Pair* const*)(rec->pad_14+4);
    unsigned total=count?entry->field_20:src->m_pRsxSkel->m_numJoints;
    unsigned used=0;
    for(unsigned i=0;i<total;i++) {
        int a=count?JointOffset(src,pairs[i].source):int(i);
        uint32_t id=count?pairs[i].destination:*(const uint32_t*)(src->field_38+16*i);
        int b=JointOffset(dst,id);
        if(a<0||b<0)continue;
        auto& m=((JointMap*)entry->m_pTable)[used++];
        m.src=a;
        m.dst=b;
        m.flags=count?pairs[i].flags:0;
        if(count)for(int j=0;j<3;j++)
            m.translation[j]=SkelTable_FloatToHalf(((const uint32_t*)&from[a].m_trans)[j]);

        Locator parent(_mm_setzero_ps(),_mm_setr_ps(0,0,0,1));
        if(sh[a].m_parent>=0)
            parent=RelativeBind(srcBind[sh[a].m_parent],dstBind[dh[b].m_parent]);
        sub_09d3f00(m.parent,&parent);
        auto child=RelativeBind(dstBind[b],srcBind[a]);
        sub_09d3f00(m.child,&child);

        float length=BoneLength(from[a]);
        float scale=length>0?BoneLength(to[b])/length:0;
        uint32_t bits=*(uint32_t*)&scale;
        RETARGET_CHECK((bits&0x7f800000)!=0x7f800000,"IsFinite(boneScale)",count?0x311:0x293);
        m.scale=SkelTable_FloatToHalf(bits);
        RETARGET_CHECK((m.scale&0x7c00)!=0x7c00,"IsFinite(testVal)",count?0x314:0x296);
    }
    entry->field_20=used;
    return true;
}


// @func 0x009d1cb0
void BuildRetargetEntries(uint32_t skelId)
{
    ScopedTempAllocator temp("",0,"");
    auto slot=SkelTable_FindById(skelId);
    if(!slot||!slot->m_nameId)return;
    for(unsigned i=0;i<g_1721c00;++i) {
        auto entry=&g_1721480[i];
        auto rec=entry->m_pRec;
        RECON_ASSERT(rec,"pSkelRetarget",SKEL_TABLE_FILE,"BuildRetargetEntries",0x1d8);
        if(rec->m_srcNameId!=slot->m_nameId&&rec->m_dstNameId!=slot->m_nameId)continue;
        auto src=SkelTable_FindByNameId(rec->m_srcNameId);
        auto dst=SkelTable_FindByNameId(rec->m_dstNameId);
        if(!src||!dst)continue;
        auto skel=dst->m_pRsxSkel;
        auto anim=rec->m_24?sub_09d7100(dst->field_50,skel->m_hierarchyId,rec->m_24,true):nullptr;
        auto from=sub_09bb0b0(src->m_pRsxSkel);
        auto to=sub_09bb0b0(skel);
        auto srcBind=(const BindMatrix*)sub_09bb0c0(src->m_pRsxSkel);
        auto dstBind=(const BindMatrix*)sub_09bb0c0(skel);
        if(anim) {
            unsigned n=*(uint16_t*)(skel->pad_08+4);
            auto world=(Unk_Mat44*)operator new[](n*sizeof(Unk_Mat44),16u);
            auto params=(Unk_AnimJointXform*)operator new[](skel->m_numJoints*48,16u);
            Unk_Mat44 identity={{_mm_setr_ps(1,0,0,0),_mm_setr_ps(0,1,0,0),
                                _mm_setr_ps(0,0,1,0),_mm_setr_ps(0,0,0,1)}};
            if(!sub_09dd7e0(&identity,(const Unk_AnimSkelInfo*)dst,anim,world,params,nullptr,nullptr,false,0)) {
                sub_0c84610(6);
                sub_0c84a70("AnimateObject() failed, can't BuildRetargetEntry\n");
                return;
            }
            auto inverse=(BindMatrix*)operator new[](sizeof(BindMatrix)*n,16u);
            for(unsigned j=0;j<n;j++)inverse[j]=InverseBind(world[j]);
            dstBind=inverse;
            to=(const Unk_JointParams*)params;
        }
        BuildRetargetEntry(entry,src,dst,from,to,srcBind,dstBind);
    }
}

inline void* operator new(size_t, void* p) noexcept { return p; }   // placement new (no <new> here)

// @func 0x009d43f0
// Static initialiser of g_1721c30: constructs it in place (vtable pointer, both links cleared)
// and returns nothing.  Kept as an explicit function because clang initialises the global
// statically and emits no initialiser.  (It was written as a function returning the object, which
// wrote through rdi; the original takes no arguments.)
void sub_09d43f0()
{
    new (&g_1721c30) Unk_SkelTableListener();
}
