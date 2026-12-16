// shared/src/ailib/posts/post-analyzer.cpp (TU 700, 0x6dad80..0x6db211, 13 functions).
// Reconstruction by opus55-nav-1.  Path from the assert strings.
//
// Post analyzer support: two registries of criterion functors built by static registration
// objects (singly linked lists with counts), the sorted Evaluate-functor table built at start
// up, the lookup of selector definitions in the script table 0xdc9293ea, and the dispatch of
// a criterion to its Evaluate functor.
//
// Names with image evidence: AiPostAnalyzer::GetSelectorDef (assert text
// 'AiPostAnalyzer::GetSelectorDef(): unsupported selector', expression 'allowInvalid'),
// CriterionEvaluate (assert function name, expression 'pFunctor', message 'No Evaluate functor
// defined for post criterion %s!').  Other names are placeholders.
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

#include "unk/assert.h"
#include "unk/startup.h"     // Unk_AllocContext
#include "unk/script.h"      // LookupPointerOrDefault

#define POST_ANALYZER_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ailib/posts/post-analyzer.cpp"

void* sub_0c81190(size_t size, const Unk_AllocContext* context);   // operator new (size, context)

// Definition records (0x20 bytes) keyed by a 32-bit id. [V]
struct Unk_PostDef
{
    uint32_t    m_id;       // +0x00
    uint32_t    pad_04;
    const char* m_name;     // +0x08
    uint8_t     pad_10[0x10];
};
// {count, records} (script data). [V]
struct Unk_PostDefTable
{
    int32_t      m_count;   // +0x00
    uint32_t     pad_04;
    Unk_PostDef* m_pDefs;   // +0x08
};
struct Unk_PostDefOwner
{
    void*             pad_00;
    Unk_PostDefTable* m_pTable;   // +0x08
};

// @func 0x006dad80
// Definition with the given id, NULL for -1 or when absent.  UNRESOLVED: owner class (two
// byte-identical copies, see 0x6dadc0).
const Unk_PostDef* sub_06dad80(const Unk_PostDefOwner* self, uint32_t id)
{
    if (id == (uint32_t)-1)
        return NULL;
    const Unk_PostDefTable* pTable = self->m_pTable;
    for (int64_t i = 0; i < pTable->m_count; i++)
        if (pTable->m_pDefs[i].m_id == id)
            return &pTable->m_pDefs[i];
    return NULL;
}

// @func 0x006dadc0
const Unk_PostDef* sub_06dadc0(const Unk_PostDefOwner* self, uint32_t id)
{
    if (id == (uint32_t)-1)
        return NULL;
    const Unk_PostDefTable* pTable = self->m_pTable;
    for (int64_t i = 0; i < pTable->m_count; i++)
        if (pTable->m_pDefs[i].m_id == id)
            return &pTable->m_pDefs[i];
    return NULL;
}

// ---------------------------------------------------------------------------------------
// Functor registries.  Each registration object links itself into a list at construction.

typedef void (*Unk_CriterionEvaluateFn)(void* a, void* b, void* c, void* d, int e, void* f, bool g);

struct Unk_CriterionReg
{
    Unk_CriterionEvaluateFn m_fn;     // +0x00
    uint32_t                m_id;     // +0x08
    Unk_CriterionReg*       m_pNext;  // +0x10
};

extern Unk_CriterionReg* g_1615548;   // evaluate-functor registrations
extern int32_t           g_1615558;   // their count
extern Unk_CriterionReg* g_1615560;   // second registry  UNRESOLVED: role
extern int32_t           g_1615570;

// @func 0x006dae00
void sub_06dae00(Unk_CriterionReg* pReg)
{
    pReg->m_pNext = g_1615548;
    g_1615548 = pReg;
    g_1615558++;
}

// @func 0x006dae20
void sub_06dae20(Unk_CriterionReg* pReg)
{
    pReg->m_pNext = g_1615560;
    g_1615560 = pReg;
    g_1615570++;
}

// @func 0x006dae40
// Registration constructor (first registry); callers sub_022b510, sub_06d9a50.
void sub_06dae40(Unk_CriterionReg* pReg, Unk_CriterionEvaluateFn fn, uint32_t id)
{
    pReg->m_fn = fn;
    pReg->m_id = id;
    pReg->m_pNext = NULL;
    sub_06dae00(pReg);
}

// @func 0x006dae70
void sub_06dae70(Unk_CriterionReg* pReg, Unk_CriterionEvaluateFn fn, uint32_t id)
{
    pReg->m_fn = fn;
    pReg->m_id = id;
    pReg->m_pNext = NULL;
    sub_06dae20(pReg);
}

// 0xc811e0, declared as sub_0c811e0 in unk/corelib-memory.h: the image shows a new-expression
// (overflow-checked size, element constructor loop), so it is an operator new[] overload.
void* operator new[](size_t size, const Unk_AllocContext* context);
// Sorted evaluate-functor table. [V]  The registries and the table are globals of this TU,
// accessed in the original as external data (address loaded, then dereferenced).
struct Unk_CriterionEntry
{
    Unk_CriterionEntry() : m_fn(NULL) {}
    uint32_t                m_id;   // +0x00
    Unk_CriterionEvaluateFn m_fn;   // +0x08
};
struct Unk_CriterionTable
{
    Unk_CriterionEntry* m_pEntries; // +0x00
    int32_t             m_count;    // +0x08
};
extern Unk_CriterionTable* g_1615550;

// @func 0x006daf80
static int sub_06daf80(const void* pA, const void* pB)
{
    uint32_t a = ((const Unk_CriterionEntry*)pA)->m_id;
    uint32_t b = ((const Unk_CriterionEntry*)pB)->m_id;
    return a > b ? 1 : (a == b ? 0 : -1);
}

// @func 0x006daea0
// INFERRED: builds the sorted evaluate-functor table (called from GameInitInternal).
void sub_06daea0()
{
    Unk_AllocContext ctx = { 0x12 };
    int64_t count = g_1615558;
    Unk_CriterionEntry* pEntries = new (&ctx) Unk_CriterionEntry[count];

    int32_t i = 0;
    for (Unk_CriterionReg* pReg = g_1615548; pReg; pReg = pReg->m_pNext, i++) {
        // Q14: both fields read before the stores (load order of the image).
        const uint32_t id = pReg->m_id;
        const Unk_CriterionEvaluateFn fn = pReg->m_fn;
        pEntries[i].m_id = id;
        pEntries[i].m_fn = fn;
    }
    qsort(pEntries, count, sizeof(Unk_CriterionEntry), sub_06daf80);
    Unk_AllocContext ctx2 = { 0x12 };
    Unk_CriterionTable* pTable = (Unk_CriterionTable*)sub_0c81190(sizeof(Unk_CriterionTable), &ctx2);
    pTable->m_pEntries = pEntries;
    pTable->m_count = (int32_t)count;
    g_1615550 = pTable;
}

// Selector definitions (script table 0xdc9293ea). [V]
struct Unk_SelectorDefs
{
    uint32_t     m_count;   // +0x00
    uint32_t     pad_04;
    Unk_PostDef* m_pDefs;   // +0x08
};
struct Unk_SelectorTable
{
    void*             pad_00;
    Unk_SelectorDefs* m_pDefs;   // +0x08
};

class AiPostAnalyzer
{
public:
    static const Unk_PostDef* GetSelectorDef(uint32_t id, bool allowInvalid);
};

// @func 0x006dafa0
// Name: AiPostAnalyzer::GetSelectorDef [string-evidence: assert text and function name].
const Unk_PostDef* AiPostAnalyzer::GetSelectorDef(uint32_t id, bool allowInvalid)
{
    const Unk_SelectorDefs* pDefs =
        ((Unk_SelectorTable*)LookupPointerOrDefault(0xdc9293ea, NULL))->m_pDefs;
    for (uint32_t i = 0; i < pDefs->m_count; i++)
        if (pDefs->m_pDefs[i].m_id == id)
            return &pDefs->m_pDefs[i];
    RECON_ASSERTF(allowInvalid, "allowInvalid", POST_ANALYZER_FILE, "GetSelectorDef", 0xb5,
                  "AiPostAnalyzer::GetSelectorDef(): unsupported selector\n");
    return NULL;
}

// @func 0x006db050
// Name of a selector, '???' when unknown.
const char* sub_06db050(uint32_t id)
{
    const Unk_PostDef* pDef = AiPostAnalyzer::GetSelectorDef(id, true);
    return pDef ? pDef->m_name : "???";
}

static const char* const g_14d7480[4] = { "cover", "open", "perch", "search" };

// @func 0x006db0b0
// Name of a post type (cover, open, perch, search), '???' when out of range.
const char* sub_06db0b0(uint32_t type)
{
    if (type <= 3)
        return g_14d7480[(int)type];
    return "???";
}

// @func 0x006db0d0
// Name: CriterionEvaluate [string-evidence: assert function name, expression 'pFunctor'].
// Binary search of the sorted table by the criterion id (+4).  The message prints "" for
// the criterion name.
void CriterionEvaluate(const uint8_t* pCriterion, void* b, void* c, void* d, int e, void* f, bool g)
{
    uint32_t key = *(const uint32_t*)(pCriterion + 4);
    const Unk_CriterionTable* pTable = g_1615550;
    int32_t lo = 0;
    int32_t count = pTable->m_count;
    for (int32_t n = count; n > 0;) {
        int32_t half = n / 2;
        int32_t mid = lo + half;
        if (pTable->m_pEntries[mid].m_id < key) {
            lo = mid + 1;
            n = n - half - 1;
        } else {
            n = half;
        }
    }
    const Unk_CriterionEntry* pEnd = pTable->m_pEntries + count;
    const Unk_CriterionEntry* pEntry =
        pTable->m_pEntries[lo].m_id == key ? &pTable->m_pEntries[lo] : pEnd;
    Unk_CriterionEvaluateFn pFunctor = pEntry != pEnd ? pEntry->m_fn : NULL;
    RECON_ASSERTF(pFunctor, "pFunctor", POST_ANALYZER_FILE, "CriterionEvaluate", 0xe8,
                  "No Evaluate functor defined for post criterion %s!", "");
    pFunctor((void*)pCriterion, b, c, d, e, f, g);
}

// @func 0x006db210
void sub_06db210()
{
}
