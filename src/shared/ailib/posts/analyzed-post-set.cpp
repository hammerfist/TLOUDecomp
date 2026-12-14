// shared/src/ailib/posts/analyzed-post-set.cpp (TU 708, 0x6e2120..0x6e2e52, 11 functions).
// Reconstruction by o55-ailib-1.  Path from the assert strings.
//
// Two small containers of the post analyzer (types in unk/ailib.h): the per-criterion score
// table (raw and normalised float arrays of criteriaCount * postCount entries, allocated with
// context 8) and the per-post accumulated score set, whose valid posts are sorted by score
// (insertion sort, best first) and ranked.
//
// Names with image evidence: Allocate, GetCriterionScoreIndex (assert function names); member
// names from assert expressions.  Other names are placeholders.
//
// 0x6e26a0: per-post score display reconstructed by pending10.
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/assert.h"
#include "unk/startup.h"          // Unk_AllocContext
#include "unk/corelib-memory.h"   // sub_0c811e0 (operator new[] (size, context))
#include "unk/ailib.h"

#define ANALYZED_POST_SET_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ailib/posts/analyzed-post-set.cpp"

// @func 0x006e2120
// Name: 'Allocate' [string-evidence: assert function name].
void Unk_PostCriterionScores::Allocate(U32 postCount, U32 criteriaCount)
{
    RECON_ASSERT(!m_aCriterionNorm, "!m_aCriterionNorm", ANALYZED_POST_SET_FILE, "Allocate", 0x1d);
    RECON_ASSERT(!m_aCriterionRaw, "!m_aCriterionRaw", ANALYZED_POST_SET_FILE, "Allocate", 0x1e);
    RECON_ASSERT(m_postCount == 0, "m_postCount == 0", ANALYZED_POST_SET_FILE, "Allocate", 0x1f);
    RECON_ASSERT(m_criteriaCount == 0, "m_criteriaCount == 0", ANALYZED_POST_SET_FILE, "Allocate", 0x20);
    RECON_ASSERT(m_size == 0, "m_size == 0", ANALYZED_POST_SET_FILE, "Allocate", 0x21);
    RECON_ASSERT(postCount <= kMaxNumPosts, "postCount <= kMaxNumPosts", ANALYZED_POST_SET_FILE, "Allocate", 0x22);

    m_postCount = postCount;
    m_criteriaCount = criteriaCount;
    U32 size = criteriaCount * postCount;
    if (size != 0) {
        Unk_AllocContext ctx1 = { 8 };
        m_aCriterionNorm = (float*)sub_0c811e0((size_t)size * sizeof(float), &ctx1);
        Unk_AllocContext ctx2 = { 8 };
        m_aCriterionRaw = (float*)sub_0c811e0((size_t)size * sizeof(float), &ctx2);
        memset(m_aCriterionNorm, 0, (size_t)size * sizeof(float));
        memset(m_aCriterionRaw, 0, (size_t)size * sizeof(float));
        m_size = size;
    }
}

// @func 0x006e2310
// INFERRED: constructor / reset (all members zero).
void Unk_PostCriterionScores::sub_06e2310()
{
    // INFERRED: all 0x1c data bytes cleared as one memset (overlapping 16-byte stores at +0x0c
    // and +0x00); written explicitly because the project build is freestanding (no memset
    // formation from member stores).
    __builtin_memset(this, 0, 0x1c);
}

// @func 0x006e2320
// INFERRED: frees both arrays (delete[]) and zeroes the members.
void Unk_PostCriterionScores::sub_06e2320()
{
    delete[] m_aCriterionNorm;
    delete[] m_aCriterionRaw;
    __builtin_memset(this, 0, 0x1c);   // INFERRED: as in sub_06e2310
}

// @func 0x006e2360
// Name: 'GetCriterionScoreIndex' [string-evidence: assert function name].
U32 Unk_PostCriterionScores::GetCriterionScoreIndex(U32 iPost, U32 iCriterion)
{
    U32 index = iCriterion * m_postCount + iPost;
    RECON_ASSERT(iCriterion < m_criteriaCount, "iCriterion < m_criteriaCount", ANALYZED_POST_SET_FILE,
                 "GetCriterionScoreIndex", 0x5b);
    RECON_ASSERT(iPost < m_postCount, "iPost < m_postCount", ANALYZED_POST_SET_FILE, "GetCriterionScoreIndex", 0x5c);
    RECON_ASSERT(index < m_size, "index < m_size", ANALYZED_POST_SET_FILE, "GetCriterionScoreIndex", 0x5d);
    return index;
}

// @func 0x006e2440
void Unk_PostScoreSet::sub_06e2440()
{
    m_postCount = 0;
    m_numSorted = 0;
    m_validBits = 0;
}

// @func 0x006e2460
void Unk_PostScoreSet::sub_06e2460(U32 postCount)
{
    m_postCount = postCount;
    m_validBits = 0;
}

// @func 0x006e2480
// Clears the scores and marks every rank / sorted slot empty.
void Unk_PostScoreSet::sub_06e2480()
{
    // INFERRED: memsets (the original shape: ymm zero stores, then -1 qword stores over both
    // index arrays).
    __builtin_memset(m_accumScore, 0, sizeof(m_accumScore));
    __builtin_memset(m_rank, -1, sizeof(m_rank) + sizeof(m_sorted));
}

// @func 0x006e2510
// qsort-style comparator: higher score first.
int sub_06e2510(const float* a, const float* b)
{
    if (*a > *b)
        return -1;
    return *b > *a;
}

// lzcnt with a defined result (64) for zero, as the lzcnt intrinsic.
static inline U64 CountLeadingZeros64(U64 x)
{
    return x ? __builtin_clzll(x) : 64;
}

// Single-word bit set scan helpers (inlined into sub_06e2530). ~0 when no bit is left. [V]
static inline U64 FirstSetBit(U64 word)
{
    if (word == 0)
        return ~0ull;
    return 63 - CountLeadingZeros64(word & (0 - word));
}

static inline U64 NextSetBit(const U64* pWords, U64 i)
{
    U64 bit = 1ull << (i & 63);
    U64 rest = pWords[i >> 6] & ~((bit - 1) | bit);
    U64 lowest = rest & (0 - rest);
    if (lowest == 0)
        return ~0ull;
    return (i | 63) - CountLeadingZeros64(lowest);
}

// @func 0x006e2530
// Collects the valid posts below the limit byte at +0x1040 of the argument, sorts them by
// accumulated score (best first) and records each post's rank.
void Unk_PostScoreSet::sub_06e2530(const void* pLimitOwner)
{
    U64 limit = ((const U8*)pLimitOwner)[0x1040];   // UNRESOLVED: owner type and member
    U32 n = 0;
    for (U64 i = FirstSetBit(m_validBits); i < limit; i = NextSetBit(&m_validBits, i))
        m_sorted[n++] = (int8_t)i;
    m_numSorted = n;

    for (U32 i = 1; i < m_numSorted; i++) {
        for (U32 j = i; j > 0; j--) {
            int8_t a = m_sorted[j];
            int8_t b = m_sorted[j - 1];
            if (!(m_accumScore[a] > m_accumScore[b]))
                break;
            m_sorted[j] = b;
            m_sorted[j - 1] = a;
        }
    }
    for (U32 i = 0; i < m_numSorted; i++)
        m_rank[m_sorted[i]] = (int8_t)i;
}

// @func 0x006e2690
// Empty; no callers or references found.
void sub_06e2690(void)
{
}

#include "unk/ailib-post-analysis.h"

// INFERRED: fields read by the score-display callback.
struct Unk_6e26a0 {
    Process* actor;
    const Unk_AiPostSet* posts;
    Unk_PostCriterionScores* scores;
    U32 selector;
    U8 pad_1c;
    bool filters,raw,failOnly;
};


// @func 0x006e26a0
bool sub_06e26a0(Unk_PostScoreSet* set,const Unk_6e26a0* ctx,I32 iPost,
                  const Unk_DebugColor& color,bool detail,float intensity) {
    const char* file=".\\ailib/posts/analyzed-post-set.h";
    RECON_ASSERT(iPost>=0 && U32(iPost)<set->m_postCount,"iPost >= 0 && iPost < m_postCount",file,"GetAccumScore",0xb9);
    Unk_AiPostRef post;
    sub_06dabf0(&post,ctx->posts,(I16)ctx->selector,iPost,set->m_accumScore[iPost]);
    auto base=sub_06daa50(&post);
    auto point=ctx->actor?sub_06da8b0(&post,ctx->actor):sub_06da820(&post);
    Unk_Vec4f anchor,sphere;
    UnkR_Store(anchor,_mm_blend_ps(base.m,point.m,2));
    sphere=anchor;
    sphere.m[3]=0.1f;
    if(!sub_0aaa8a0((Unk_RenderCamera*)sub_0aa82a0(0),&sphere)) return false;

    Unk_DebugColor tint=color;
    if(intensity>=0.f) {
        float s=intensity*0.9f+0.1f;
        tint={s*color.r,s*color.g,s*color.b,1.f};
    }
    auto def=(const Unk_PostSelectorDef*)AiPostAnalyzer::GetSelectorDef(ctx->selector,false);
    auto list=def->m_pList;
    Unk_TextLinePrinter printer={};
    auto camera=(Unk_RenderCamera*)sub_0aa82a0(0);
    auto d=UnkR_Load(anchor)-_mm_loadu_ps((float*)((U8*)camera+0x230));
    float t=(_mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(d,d)))-4.f)/26.f;
    t=t>0?t:0;
    sphere.m[3]=2.f*(t<1?t:1);
    if(sub_0aaa8a0(camera,&sphere)) {
        sub_0aad820(camera,(float*)(printer.pad_08+4),&printer.field_10,&anchor);
        printer.m_enabled=1;
    }
    printer.field_18=*(float*)((U8*)&g_1520474+0x24);
    char summary[16];
    sub_01241a0(summary,"%.3f\n",intensity);
    sub_01e2580(&printer,tint,summary);
    bool reported=false;
    for(U32 i=0;i<list->m_count;i++) {
        auto criterion=list->m_ppEntries[i];
        if(g_1520474.m_14 && g_1520474.m_14!=criterion->m_id) continue;
        float weight=*(float*)criterion;
        if(weight==0.f) continue;
        auto tab=ctx->scores;
        RECON_ASSERT(tab->m_aCriterionRaw,"m_aCriterionRaw",file,"GetRawScore",0x52);
        float raw=tab->m_aCriterionRaw[tab->GetCriterionScoreIndex(iPost,i)];
        RECON_ASSERT(tab->m_aCriterionNorm,"m_aCriterionNorm",file,"GetNormalizedScore",0x5a);
        float norm=tab->m_aCriterionNorm[tab->GetCriterionScoreIndex(iPost,i)];
        char line[64];
        // Retail strings for criterion names are empty at 0x110bc16.
        if(weight>0) {
            if(!detail) continue;
            if(!ctx->raw) sub_0007af0(line,"%-4s %4.1f: %.3f","",weight,norm);
            else if(raw==FLT_MAX) sub_0007af0(line,"%-4s %4.1f: %.3f MAX","",weight,norm);
            else sub_0007af0(line,"%-4s %4.1f: %.3f %.1f","",weight,norm,raw);
        } else {
            if(!ctx->filters || (norm==1.f && ctx->failOnly)) continue;
            if(detail) {
                const char* status=norm!=0?"pass":"FAIL";
                if(!ctx->raw) sub_0007af0(line,"%-4s %-4s: %.3f","",status,norm);
                else if(raw==FLT_MAX) sub_0007af0(line,"%-4s %-4s: %.3f MAX","",status,norm);
                else sub_0007af0(line,"%-4s %-4s: %.3f %.1f","",status,norm,raw);
            } else {
                if(reported || norm!=0) continue;
                if(ctx->raw) sub_0007af0(line,"%s: %.3f","",raw);
                else sub_0007af0(line,"%s","");
                reported=true;
            }
        }
        sub_01e2580(&printer,tint,line);
    }
    return true;
}
