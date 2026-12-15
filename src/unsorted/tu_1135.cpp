// TU 1135, ndlib/anim. Reconstruction by pending5. Names and types inferred unless noted.
#include "unk/nd-tu-statics.h"

// @func 0x00a1b0c0 sym=_ZL11sub_0a1b0c0PcmPKcz


// @func 0x00a1b180 sym=_ZL11sub_0a1b180PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a1b0c0, sub_0a1b180)

#include "unk/anim-layer.h"
#include "unk/assert.h"
#include "unk/startup.h"

struct Unk_Skeleton;
struct IkChainSetupData { enum { kMaxJointIndices=15 }; };
class Unk_IkChainSetup {
public:
    virtual bool Init(uint32_t endJoint,Unk_Skeleton* pSkel);
    virtual ~Unk_IkChainSetup();
    virtual void vf_18();
    int32_t GetChainIndex(uint32_t jointName,Unk_Skeleton* pSkel) const;
    uint8_t pad_08[8];
    int32_t m_numJoints;
    int32_t m_jointIndices[IkChainSetupData::kMaxJointIndices];
};
class Unk_IkChainSetupA : public Unk_IkChainSetup {
public:
    virtual bool Init(uint32_t endJoint,Unk_Skeleton* pSkel);
    virtual ~Unk_IkChainSetupA();
    int32_t m_50,m_54,m_58,pad_5c;
    __m128 m_dir;
};

struct Unk_AnimSetupCache {
    struct Entry { uint32_t key; Unk_IkChainSetupA* pair; };
    Entry storage[32];
    uint32_t size, capacity;
    Entry* entries;
    uint32_t* cookie;
    Unk_AnimSetupCache();
    ~Unk_AnimSetupCache();
};

// @func 0x00a1b2a0 sym=_ZN18Unk_AnimSetupCacheC2Ev
Unk_AnimSetupCache::Unk_AnimSetupCache() : size(0),capacity(32),entries(storage),cookie(nullptr)
{
    // Preserve the four bytes between each key and pointer.
    for (Entry& entry : storage) {
        entry.key = 0;
        entry.pair = nullptr;
    }
    Unk_AllocContext ctx = {45};
    PushAllocator(&ctx,"",0,"");
    cookie = new uint32_t(0xfeedcab1);
    PopAllocator();
}

// @func 0x00a1b580
void* sub_0a1b580()
{
    static Unk_AnimSetupCache cache;
    return &cache;
}

// @func 0x00a1b5e0 sym=_ZN18Unk_AnimSetupCacheD2Ev
Unk_AnimSetupCache::~Unk_AnimSetupCache() { size = 0; }

// @func 0x00a1b5f0
const void* sub_0a1b5f0(void* owner,uint32_t id)
{
    auto* cache = (Unk_AnimSetupCache*)owner;
    for (unsigned i=0; i<cache->size; ++i)
        if (cache->entries[i].key == id) return cache->entries[i].pair;
    return nullptr;
}

// @func 0x00a1b630
void sub_0a1b630(void* owner,void* animData)
{
    if (!animData) return;
    auto* cache = (Unk_AnimSetupCache*)owner;
    for (int off=0x18; off<=0x98; off+=0x80) {
        auto* skel = *(uint8_t**)((uint8_t*)animData+off);
        if (!skel) continue;
        auto id = *(uint32_t*)(skel+0x50);
        if (sub_0a1b5f0(owner,id)) continue;
        Unk_AllocContext ctx = {45};
        PushAllocator(&ctx,"",0,"");
        struct Pair { Unk_IkChainSetupA sides[2]; };
        static_assert(sizeof(Pair)==0xe0,"two IK chains");
        auto* sides = (new Pair())->sides;
        sides[0].Init(0xf273a70c,(Unk_Skeleton*)animData);
        sides[1].Init(0xc00a46f7,(Unk_Skeleton*)animData);
        RECON_ASSERTF(cache->size < cache->capacity,"m_size < m_allocSize",
                      ".\\corelib/containers/list-array.h","PushBack",0xc4,
                      "ListArray: m_size(%u) met or exceeded m_allocSize(%u)",cache->size,cache->capacity);
        cache->entries[cache->size++] = {id,sides};
        PopAllocator();
    }
}
