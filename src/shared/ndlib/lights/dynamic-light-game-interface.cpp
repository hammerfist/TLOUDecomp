// dynamic-light-game-interface.cpp
//
// TU 1194, 33 functions, 0x00a672f0 .. 0x00a69f21.
// Original path (assert file string of the TU, used by AddLight, UpdateGameLights, InitMgr):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/lights/dynamic-light-game-interface.cpp
//
// What it is: the game's dynamic lights.  GameDynamicLightMgr (one static instance) keeps a
// FixedSizeHeap of kMaxNumGameDynamicLights DynamicGameLight records (0x190 bytes) and an
// intrusive list of the live ones, guarded by a spin lock.  Lights come from the heap or, when
// double-buffered, from per-frame memory (allocation context 0x45); when the heap is full the
// farthest light from the camera (or the first one behind it) is evicted.  UpdateGameLights
// runs once a frame: it copies every light to be drawn into a new list (context 0x31) with its
// world locator cached, and removes expired lights (timed, keyed, or whose joint process is
// gone).  The free functions after InitMgr are the script / game entry points on the instance.
// Layouts: src/include/unk/ndlib-fx.h.
//
// Names with image evidence: DynamicGameLight, GameDynamicLightMgr, kMaxNumGameDynamicLights,
// kMaxDynamicLightsInBuffer (assert text); AddLight, UpdateGameLights, InitMgr (assert function
// names).  Everything else is sub_/m_/INFERRED.
//
// Reconstructed by o55-ndfx-3.
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <x86intrin.h>

#include "unk/assert.h"
#include "unk/nd-tu-statics.h"
#include "unk/startup.h"         // sub_0c84610, sub_0c7d010, Unk_AllocContext
#include "unk/level.h"           // sub_0c81270
#include "unk/corelib-memory.h"  // sub_0c81190
#include "unk/msg.h"             // sub_0c84640 (PrintToActiveMsgOutput), ScopedTempAllocator
#include "unk/camera.h"          // g_181a770
#include "unk/render.h"          // Unk_RenderCamera, Unk_Vec4f
#include "unk/gamelib-script.h"  // sub_07dcc00, sub_09f6a80
#include "unk/joint-modifiers.h" // sub_0a74fc0
#include "unk/ndlib-fx.h"

// The 16-byte colour copies (+0xc4 or +0xc8) are single vmovups stores that also cover the
// next float member; they are written with _mm_storeu_ps on the first member.
// Placement new without a NULL test: the image constructs on the allocator result directly.
inline void* operator new(size_t, void* p) { return p; }

static const char kFile[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/lights/dynamic-light-game-interface.cpp";

static_assert(sizeof(DynamicGameLight) == 0x190, "DynamicGameLight size");
static_assert(offsetof(DynamicGameLight, m_90) == 0x90, "m_90");
static_assert(offsetof(DynamicGameLight, m_c4) == 0xc4, "m_c4");
static_assert(offsetof(DynamicGameLight, m_130) == 0x130, "m_130");
static_assert(offsetof(DynamicGameLight, m_158) == 0x158, "m_158");
static_assert(offsetof(DynamicGameLight, m_node) == 0x170, "m_node");
static_assert(offsetof(GameDynamicLightMgr, m_lock) == 0x60, "m_lock");

// @func 0x00a672f0 sym=_ZL11sub_0a672f0PcmPKcz
// @func 0x00a673b0 sym=_ZL11sub_0a673b0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a672f0, sub_0a673b0)

// Unlink a light from a list (the node keeps its stale links) [V 0xa67dd0..0xa67dfd].
static inline void Unk_DynLightUnlink(Unk_DynLightList* pList, DynamicGameLight* pLight)
{
    Unk_DynLightNode* pPrev = pLight->m_node.m_prev;
    if (pPrev)
        pPrev->m_next = pLight->m_node.m_next;
    else
        pList->m_head = pLight->m_node.m_next;
    if (pLight->m_node.m_next)
        pLight->m_node.m_next->m_prev = pPrev;
}

// Push a node at the head of a list [V 0xa67bc4..0xa67bea].
static inline void Unk_DynLightPush(Unk_DynLightList* pList, Unk_DynLightNode* pNode)
{
    pNode->m_next = pList->m_head;
    pNode->m_prev = NULL;
    if (pList->m_head)
        pList->m_head->m_prev = pNode;
    pList->m_head = pNode;
}

// Inner cone angle from the outer one [V 0xa69a7f..0xa69ac2].
static inline void Unk_DynLightSetCone(DynamicGameLight* pLight, float coneDeg)
{
    pLight->m_f0 = coneDeg * 0.017453292f;
    const float frac = pLight->m_130 ? 0.9f : *(const float*)(g_1a85e50 + 0x3dc);
    pLight->m_f4 = frac * coneDeg * 0.017453292f;
}

// @func 0x00a674d0
GameDynamicLightMgr::GameDynamicLightMgr()
{
    m_list.m_head = NULL;
    __sync_lock_test_and_set(&m_lock.m_word, (int64_t)0);   // xchg, no fence
    m_lock.field_10 = 0;
}

// Empty function (a single ret, no callers).  Its role is UNRESOLVED.
// @func 0x00a67500
void sub_0a67500()
{
}

// @func 0x00a67510
DynamicGameLight* GameDynamicLightMgr::AddLight(bool doubleBuffer, U64 key)
{
    Unk_SpinLockAcquire(&m_lock.m_word);

    DynamicGameLight* pLight;
    if (doubleBuffer) {
        Unk_AllocContext ctx = {0x45};
        pLight = new (sub_0c81270(sizeof(DynamicGameLight), &ctx, 0x10)) DynamicGameLight;
        RECON_ASSERTF(pLight, "pLight", kFile, "AddLight", 0x4d,
                      "We are run out of double buffer memory");
        pLight->m_152 = 1;
    } else {
        void* pMemory = m_heap.sub_0c648e0();
        if (!pMemory) {
            if (!m_58) {
                sub_0c84610(2);
                sub_0c84640("WARNING!!! Too many runtime lights in scene - please remove some!!!\n");
                m_58 = 1;
            }
            // Evict the first light behind the camera, else the farthest one.
            const Unk_RenderCamera* pCam = (const Unk_RenderCamera*)sub_0aa82a0(0);
            DynamicGameLight* farthestLight = NULL;
            __m128 maxDist = _mm_setzero_ps();
            for (Unk_DynLightNode* pNode = m_list.m_head; pNode;) {
                DynamicGameLight* pOther = pNode->m_owner;
                pNode = pNode->m_next;
                if (pOther->m_152)
                    continue;
                const Locator loc = sub_0a67c10(pOther);
                const __m128 d = _mm_sub_ps(loc.m_pos.m, UnkR_Load(pCam->m_230));
                if (0.0f > _mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(d, UnkR_Load(pCam->m_220))))) {
                    farthestLight = pOther;
                    break;
                }
                const __m128 dist = UnkV_SafeSqrt(UnkV_Dot3(d, d));
                if (UnkV_AllTrue(_mm_cmplt_ps(maxDist, dist))) {
                    maxDist = dist;
                    farthestLight = pOther;
                }
            }
            RECON_ASSERT(farthestLight, "farthestLight", kFile, "AddLight", 0x78);
            Unk_DynLightUnlink(&m_list, farthestLight);
            if (!farthestLight->m_152)
                m_heap.Free(farthestLight);
            pMemory = m_heap.sub_0c648e0();
            RECON_ASSERT(pMemory, "pMemory", kFile, "AddLight", 0x7b);
        }
        pLight = new (pMemory) DynamicGameLight;
        RECON_ASSERTF(pLight, "pLight", kFile, "AddLight", 0x7f,
                      "We are run out of dynamic light heap memory");
        pLight->m_152 = 0;
    }

    pLight->m_148 = sub_0a74fc0()->m_frame;
    pLight->m_158 = key;
    pLight->m_08 = -1;
    UnkR_Store(pLight->m_a0[0], _mm_setzero_ps());
    UnkR_Store(pLight->m_a0[1], _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
    pLight->m_150 = 0;
    pLight->m_151 = 0;
    pLight->m_131 = 0;
    Unk_DynLightPush(&m_list, &pLight->m_node);

    Unk_SpinLockRelease(&m_lock.m_word);
    return pLight;
}

// World locator of a light: the cached one, the bound frame's, or the joint's locator times the
// joint-space locator m_a0.  When the joint process cannot be resolved nothing is written and the
// result is left uninitialised (original behaviour, kept) [V 0xa67c5a..0xa67c82 -> 0xa67dc2].
// @func 0x00a67c10
Locator sub_0a67c10(DynamicGameLight* pLight)
{
    if (pLight->m_134)
        return Locator(UnkR_Load(pLight->m_70[0]), UnkR_Load(pLight->m_70[1]));
    if (pLight->m_04 == 0)
        return pLight->m_frame.GetLocatorWs();

    Locator result;   // left uninitialised when the process cannot be resolved
    Unk_ProcessHandleRec* pRec = pLight->m_90.m_pRec;
    if (pRec != NULL) {
        const U32 id = pLight->m_90.m_id;
        if (id != 0) {
            Process* pProcess = pRec->m_pProcess;
            if (pProcess != NULL && pProcess->field_8c == id) {
                if (g_177157b | g_177157c)
                    CheckProcessAccessConflict(pProcess);
                if (g_177157d)
                    RecordProcessAccess(pProcess, "", 0, "");
                void* pAnimData = *(void**)((U8*)sub_07dcc00(pProcess) + 0x18);
                const Locator* pJoint = sub_09f6a80((U8*)pAnimData + 0x28, pLight->m_c0);
                const __m128 q = pJoint->m_rot.m;
                result.m_pos.m = _mm_add_ps(UnkQ_Rotate(q, UnkR_Load(pLight->m_a0[0])),
                                            pJoint->m_pos.m);
                result.m_rot.m = UnkQ_Mul(q, UnkR_Load(pLight->m_a0[1]));
            }
        }
    }
    return result;
}

// @func 0x00a67dd0
void GameDynamicLightMgr::sub_0a67dd0(DynamicGameLight* pLight)
{
    Unk_DynLightUnlink(&m_list, pLight);
    if (!pLight->m_152)
        m_heap.Free(pLight);
}

// Duplicate check: false (with a warning) when another light with the same m_0c (and, for a
// keyed light, the same key) is within 0.01 units.  Original bug kept: both locators are taken
// from the other light (rsi = rbx at both calls, 0xa67e72 and 0xa67e85), so the distance is
// always 0 and any such light counts as a duplicate.
// @func 0x00a67e10
bool GameDynamicLightMgr::sub_0a67e10(const DynamicGameLight* pLight)
{
    for (Unk_DynLightNode* pNode = m_list.m_head; pNode;) {
        DynamicGameLight* pOther = pNode->m_owner;
        pNode = pNode->m_next;
        if (pOther == pLight || pLight->m_0c != pOther->m_0c)
            continue;
        if (pLight->m_150 && pLight->m_158 != pOther->m_158)
            continue;
        const __m128 a = sub_0a67c10(pOther).m_pos.m;
        const __m128 d = _mm_sub_ps(a, sub_0a67c10(pOther).m_pos.m);
        // Q14: swapped-pair add order of the original's horizontal sum.
        if (0.0001f > _mm_cvtss_f32(UnkV_HSum3P(_mm_mul_ps(d, d)))) {
            sub_0c84610(2);
            sub_0c84640("WARNING!!! Duplicate lights. Probably a bug.\n");
            return false;
        }
    }
    return true;
}

// @func 0x00a67f00
DynamicGameLight* GameDynamicLightMgr::sub_0a67f00(I32 id)
{
    for (Unk_DynLightNode* pNode = m_list.m_head; pNode; pNode = pNode->m_next) {
        if (pNode->m_owner->m_160 == id)
            return pNode->m_owner;
    }
    return NULL;
}

// @func 0x00a67f30
void GameDynamicLightMgr::sub_0a67f30(I32 id)
{
    DynamicGameLight* pLight = sub_0a67f00(id);
    if (pLight)
        sub_0a68020(pLight);
}

// @func 0x00a68020
void GameDynamicLightMgr::sub_0a68020(DynamicGameLight* pLight)
{
    Unk_SpinLockAcquire(&m_lock.m_word);
    sub_0a67dd0(pLight);
    Unk_SpinLockRelease(&m_lock.m_word);
}

// @func 0x00a680e0
void GameDynamicLightMgr::sub_0a680e0()
{
    for (Unk_DynLightNode* pNode = m_list.m_head; pNode;) {
        DynamicGameLight* pLight = pNode->m_owner;
        pNode = pNode->m_next;
        if (!pLight->m_151)
            sub_0a68020(pLight);
    }
}

// Per-frame update.  clearAll: remove every double-buffered or keyed light and return an empty
// list.  Otherwise, while the clock is stopped (no ticks or a zero delta) the double-buffered
// lights are copied into this frame's double-buffer memory (in reverse, so the order is kept)
// and keyed lights are kept with their key advanced.  Every light to be drawn is copied
// (context 0x31) into the returned list with its world locator cached in m_70 / m_134.
// @func 0x00a681d0
Unk_DynLightList* GameDynamicLightMgr::UpdateGameLights(bool clearAll, U64 key)
{
    Unk_AllocContext listCtx = {0x31};
    Unk_DynLightList* pOut = new (&listCtx) Unk_DynLightList;

    if (clearAll) {
        for (Unk_DynLightNode* pNode = m_list.m_head; pNode;) {
            DynamicGameLight* pLight = pNode->m_owner;
            pNode = pNode->m_next;
            if (pLight->m_152 || pLight->m_150 || pLight->m_151)
                sub_0a68020(pLight);
        }
        return pOut;
    }

    Clock* pClock = sub_0a74fc0();
    bool refreshed = false;
    if (pClock->field_1c == 0 || pClock->m_deltaTime == 0.0f) {
        Unk_SpinLockAcquire(&m_lock.m_word);
        {
            ScopedTempAllocator tempAlloc("", 0, "");
            DynamicGameLight* lights[kMaxDynamicLightsInBuffer];
            U64 numLights = 0;
            for (Unk_DynLightNode* pNode = m_list.m_head; pNode;) {
                DynamicGameLight* pLight = pNode->m_owner;
                pNode = pNode->m_next;
                if (!pLight->m_152)
                    continue;
                DynamicGameLight* pCopy = new DynamicGameLight;
                lights[numLights] = pCopy;
                memcpy(pCopy, pLight, sizeof(DynamicGameLight));
                ++numLights;
            }
            RECON_ASSERT(numLights < kMaxDynamicLightsInBuffer,
                         "numLights < kMaxDynamicLightsInBuffer", kFile, "UpdateGameLights", 0x101);

            for (Unk_DynLightNode* pNode = m_list.m_head; pNode;) {
                DynamicGameLight* pLight = pNode->m_owner;
                pNode = pNode->m_next;
                if (pLight->m_152)
                    Unk_DynLightUnlink(&m_list, pLight);
            }

            for (U32 i = 0; i < numLights; ++i) {
                const U32 index = (U32)numLights - 1 - i;
                Unk_AllocContext ctx = {0x45};
                DynamicGameLight* pLight =
                    new (sub_0c81270(sizeof(DynamicGameLight), &ctx, 0x10)) DynamicGameLight;
                memcpy(pLight, lights[index], sizeof(DynamicGameLight));
                pLight->m_node.m_owner = pLight;
                Unk_DynLightPush(&m_list, &pLight->m_node);
            }
        }
        Unk_SpinLockRelease(&m_lock.m_word);
        refreshed = true;
    }

    U64 numAdded = 0;
    U64 numTotal = 0;
    for (Unk_DynLightNode* pNode = m_list.m_head; pNode; ++numTotal) {
        DynamicGameLight* pLight = pNode->m_owner;
        pNode = pNode->m_next;

        bool keep;
        bool remove;
        if (pLight->m_150 || pLight->m_151) {
            if (refreshed) {
                ++pLight->m_158;
                keep = true;
                remove = false;
            } else if (pLight->m_151) {
                keep = pLight->m_158 <= key;
                remove = keep;
            } else if (pLight->m_150) {
                remove = pLight->m_158 < key;
                keep = !remove;
            } else {
                keep = true;
                remove = false;
            }
        } else if (pLight->m_140) {
            const float age = (float)(pClock->m_frame - pLight->m_148) / 300.0f;
            const float life = (float)pLight->m_144 / 300.0f;
            remove = age > life;
            keep = !remove;
        } else if (pLight->m_04 == 1) {
            bool valid = false;
            Unk_ProcessHandleRec* pRec = pLight->m_90.m_pRec;
            if (pRec != NULL && pLight->m_90.m_id != 0 && pRec->m_pProcess != NULL)
                valid = pRec->m_pProcess->field_8c == pLight->m_90.m_id;
            keep = valid;
            remove = !valid;
        } else {
            keep = true;
            remove = false;
        }

        if (pLight->m_e8 != 0.0f && pLight->m_c4 != 0.0f && keep && g_181a770[0x176]) {
            Unk_AllocContext ctx = {0x31};
            DynamicGameLight* pCopy = new (&ctx) DynamicGameLight;
            memcpy(pCopy, pLight, sizeof(DynamicGameLight));
            pCopy->m_node.m_owner = pCopy;
            const Locator loc = sub_0a67c10(pCopy);
            UnkR_Store(pCopy->m_70[0], loc.m_pos.m);
            UnkR_Store(pCopy->m_70[1], loc.m_rot.m);
            pCopy->m_134 = 1;
            Unk_DynLightPush(pOut, &pCopy->m_node);
            ++numAdded;
        }

        if (remove)
            sub_0a68020(pLight);
    }

    if (g_181a770[0x156]) {
        sub_0c84610(2);
        sub_0c84640("Dynamic Lights added this frame: %d, total: %d\n", numAdded, numTotal);
    }
    m_58 = 0;
    return pOut;
}

// The identity BoundFrame constructor 0xa7b8e0 (declared as a free function in bound-frame.h).
// UNRESOLVED: the original passes esi = 0 as a second argument.
// @func 0x00a68e10
DynamicGameLight::DynamicGameLight()
    : m_00(0), m_04(0), m_0c(-1), m_frame(), m_d4(1.0f), m_144(0), m_148(0), m_14c(0)
{
    m_90.m_pRec = NULL;
    m_90.m_id = 0;
    m_c8[0] = 0.0f; m_c8[1] = 0.0f; m_c8[2] = 0.0f;
    m_d8[0] = 0.0f; m_d8[1] = 0.0f; m_d8[2] = 0.0f; m_d8[3] = 1.0f;
    m_node.m_owner = this;
    m_node.m_next = NULL;
    m_node.m_prev = NULL;

    alignas(16) U8 buf[sizeof(BoundFrame)];
    sub_0a7b8e0((BoundFrame*)buf);
    m_frame = *(BoundFrame*)buf;

    m_c4 = 1.0f;
    m_c8[0] = 1.0f; m_c8[1] = 1.0f; m_c8[2] = 1.0f;
    m_d4 = 1.0f;
    m_d8[0] = 0.0f; m_d8[1] = 0.0f; m_d8[2] = 0.0f; m_d8[3] = 0.0f;
    m_e8 = 1.0f; m_ec = 0.0f; m_f0 = 0.0f; m_f4 = 0.0f;
    m_f8 = 1.0f;
    m_fc = 1.0f;
    m_10c = 0;
    m_10d = 1;
    m_10e = 0;
    m_151 = 0;
    m_140 = 0;
    for (U32 i = 0; i < 6; ++i)
        m_118[i] = 0;
    m_130 = 0; m_131 = 0; m_132 = 0; m_133 = 0; m_134 = 0;
    m_150 = 1;
    m_160 = 0;
    m_168 = NULL;
    m_10f = 0;
    m_110 = 0;
    m_114 = 0;
    m_100 = 0.0f;
    m_104 = 0.0f;
    m_108 = 0.0f;
    m_138 = 0;
}

static GameDynamicLightMgr g_1758570;

// Double-buffered light kept while its key is not behind the UpdateGameLights key; only while
// the clock runs.
// @func 0x00a68f90
DynamicGameLight* sub_0a68f90(U64 key)
{
    Clock* pClock = sub_0a74fc0();
    if (pClock->m_deltaTime == 0.0f || pClock->field_1c <= 0)
        return NULL;
    DynamicGameLight* pLight = g_1758570.AddLight(true, key);
    if (!pLight)
        return NULL;
    pLight->m_150 = 1;
    return pLight;
}

// @func 0x00a68ff0
DynamicGameLight* sub_0a68ff0(U64 key)
{
    Clock* pClock = sub_0a74fc0();
    if (pClock->m_deltaTime == 0.0f || pClock->field_1c <= 0)
        return NULL;
    DynamicGameLight* pLight = g_1758570.AddLight(true, key);
    if (!pLight)
        return NULL;
    pLight->m_151 = 1;
    ++pLight->m_158;
    return pLight;
}

// @func 0x00a69060
DynamicGameLight* sub_0a69060(U64 key, I32 id)
{
    DynamicGameLight* pLight = g_1758570.AddLight(false, key);
    if (pLight) {
        pLight->m_160 = id;
        pLight->m_168 = "";
        pLight->m_150 = 0;
        UnkR_Store(pLight->m_a0[0], _mm_setzero_ps());
        UnkR_Store(pLight->m_a0[1], _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
    }
    return pLight;
}

// sub_0c7d010(0x7a) is Memory::GetSize(ALLOCATION_DYNAMIC_LIGHT_MEM) [N assert text].
// UNRESOLVED: FixedSizeHeap::Init also receives r8 = "", r9d = 0 and a stack argument "",
// which the declared three-argument Init does not take.
// @func 0x00a690c0
void InitMgr()
{
    RECON_ASSERT(sizeof(DynamicGameLight) * GameDynamicLightMgr::kMaxNumGameDynamicLights <=
                     sub_0c7d010(0x7a),
                 "sizeof(DynamicGameLight) * GameDynamicLightMgr::kMaxNumGameDynamicLights <= "
                 "Memory::GetSize(ALLOCATION_DYNAMIC_LIGHT_MEM)",
                 kFile, "InitMgr", 0x1f1);
    g_1758570.m_heap.Init(GameDynamicLightMgr::kMaxNumGameDynamicLights, sizeof(DynamicGameLight),
                          0x10);
}

// @func 0x00a69140
void sub_0a69140()
{
    g_1758570.m_heap.sub_0c64cf0();
}

// @func 0x00a69150
bool sub_0a69150(const DynamicGameLight* pLight)
{
    return g_1758570.sub_0a67e10(pLight);
}

// @func 0x00a69240
void sub_0a69240(DynamicGameLight* pLight)
{
    g_1758570.sub_0a68020(pLight);
}

// Called by the script native remove-dynamic-light.
// @func 0x00a69300
void sub_0a69300(I32 id)
{
    g_1758570.sub_0a67f30(id);
}

// Called by RemoveBackground.
// @func 0x00a693f0
void sub_0a693f0()
{
    g_1758570.sub_0a680e0();
}

// @func 0x00a694f0
DynamicGameLight* sub_0a694f0(const I32* pTicks, U64 key)
{
    DynamicGameLight* pLight = g_1758570.AddLight(false, key);
    if (pLight) {
        pLight->m_140 = 1;
        pLight->m_144 = *pTicks;
        pLight->m_150 = 0;
    }
    return pLight;
}

// Kind 0..3 to m_10d; other values leave it unchanged (jump table 0x116559c) [V].
static inline void Unk_DynLightSetKind(DynamicGameLight* pLight, U32 kind)
{
    switch (kind) {
    case 0: pLight->m_10d = 0; break;
    case 1: pLight->m_10d = 1; break;
    case 2: pLight->m_10d = 2; break;
    case 3: pLight->m_10d = 3; break;
    }
}

// @func 0x00a69530
DynamicGameLight* sub_0a69530(U64 key, const Unk_Vec4f* pPos, const Unk_Vec4f* pColor, U32 kind,
                              const I32* pTicks, const I32* pTicks14c, float intensity, float f8,
                              float fc)
{
    const Locator locWs(UnkR_Load(*pPos), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
    const Unk_Binding binding;
    BoundFrame frame(locWs, binding);
    const Unk_Vec4f color = *pColor;
    const I32 ticks = *pTicks;
    const I32 ticks14c = *pTicks14c;
    DynamicGameLight* pLight = g_1758570.AddLight(false, key);
    if (pLight) {
        pLight->m_frame = frame;
        pLight->m_c4 = intensity;
        _mm_storeu_ps(pLight->m_c8, UnkR_Load(color));   // +0xc8..+0xd7 [V 0xa69618]
        pLight->m_e8 = 1.0f;
        pLight->m_f8 = f8;
        pLight->m_fc = fc;
        pLight->m_14c = ticks14c;
        Unk_DynLightSetKind(pLight, kind);
        pLight->m_140 = 1;
        pLight->m_144 = ticks;
        pLight->m_150 = 0;
        pLight->m_00 = 0;
    }
    return pLight;
}

// @func 0x00a696c0
DynamicGameLight* sub_0a696c0(U64 key, const Unk_Vec4f* pPos, const Unk_DynLightDesc* pDesc)
{
    const Locator locWs(UnkR_Load(*pPos), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
    const Unk_DynLightDesc desc = *pDesc;
    const Unk_Binding binding;
    BoundFrame frame(locWs, binding);
    DynamicGameLight* pLight = g_1758570.AddLight(false, key);
    if (pLight) {
        const I32 ticks = (I32)(desc.m_00 * 300.0f);
        const I32 ticks14c = (I32)(desc.m_20 * 300.0f);
        pLight->m_frame = frame;
        _mm_storeu_ps(&pLight->m_c4, _mm_loadu_ps(desc.m_04));   // +0xc4..+0xd3 [V 0xa697b7]
        pLight->m_d4 = 0.0f;
        pLight->m_e8 = 1.0f;
        pLight->m_f8 = desc.m_14;
        pLight->m_fc = desc.m_18;
        pLight->m_14c = ticks14c;
        Unk_DynLightSetKind(pLight, desc.m_1c);
        pLight->m_140 = 1;
        pLight->m_144 = ticks;
        pLight->m_150 = 0;
        pLight->m_00 = 0;
    }
    return pLight;
}

// Called from 0x67e130.
// @func 0x00a69860
DynamicGameLight* sub_0a69860(U64 key, const BoundFrame* pFrame, const Unk_DynLightDesc* pDesc)
{
    const Unk_DynLightDesc desc = *pDesc;
    DynamicGameLight* pLight = g_1758570.AddLight(false, key);
    if (pLight) {
        const I32 ticks = (I32)(desc.m_00 * 300.0f);
        const I32 ticks14c = (I32)(desc.m_20 * 300.0f);
        pLight->m_frame = *pFrame;
        _mm_storeu_ps(&pLight->m_c4, _mm_loadu_ps(desc.m_04));   // +0xc4..+0xd3 [V 0xa698fd]
        pLight->m_d4 = 0.0f;
        pLight->m_e8 = 1.0f;
        pLight->m_f8 = desc.m_14;
        pLight->m_fc = desc.m_18;
        pLight->m_14c = ticks14c;
        Unk_DynLightSetKind(pLight, desc.m_1c);
        pLight->m_140 = 1;
        pLight->m_144 = ticks;
        pLight->m_150 = 0;
        pLight->m_00 = 0;
    }
    return pLight;
}

// Find or add the light with a script id (script native add-dynamic-light).  Original bug kept:
// when AddLight fails the frame is still assigned through a NULL light (0xa69a3d with rbx = 0).
// @func 0x00a699a0
DynamicGameLight* sub_0a699a0(U64 key, I32 id, const BoundFrame* pFrame, const Unk_Vec4f* pColor,
                              bool castShadows, float intensity, float coneDeg)
{
    DynamicGameLight* pLight = g_1758570.sub_0a67f00(id);
    if (!pLight) {
        pLight = g_1758570.AddLight(false, key);
        if (pLight) {
            pLight->m_160 = id;
            pLight->m_168 = "";
            pLight->m_150 = 0;
            UnkR_Store(pLight->m_a0[0], _mm_setzero_ps());
            UnkR_Store(pLight->m_a0[1], _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
        }
    }
    pLight->m_frame = *pFrame;
    pLight->m_c4 = intensity;
    _mm_storeu_ps(pLight->m_c8, UnkR_Load(*pColor));   // +0xc8..+0xd7 [V 0xa69a60]
    pLight->m_08 = id;
    U32 type;
    U8 shadow;
    if (coneDeg == 0.0f) {
        shadow = castShadows ? 2 : 0;
        type = 0;
    } else {
        Unk_DynLightSetCone(pLight, coneDeg);
        type = 1;
        shadow = castShadows;
    }
    pLight->m_10e = shadow;
    pLight->m_00 = type;
    return pLight;
}

// Find or add a light attached to a joint (script native add-dynamic-light-joint): the
// joint-space locator is inverse(joint locator) * pFrameWs.  Same NULL-light bug as 0xa699a0
// (0xa69bb0 with rbx = 0).
// @func 0x00a69af0
DynamicGameLight* sub_0a69af0(U64 key, I32 id, Process* pObj, I32 joint, BoundFrame* pFrameWs,
                              const Unk_Vec4f* pColor, float intensity, float coneDeg,
                              bool castShadows, bool flag)
{
    DynamicGameLight* pLight = g_1758570.sub_0a67f00(id);
    if (!pLight) {
        pLight = g_1758570.AddLight(false, key);
        if (pLight) {
            pLight->m_160 = id;
            pLight->m_168 = "";
            pLight->m_150 = 0;
            UnkR_Store(pLight->m_a0[0], _mm_setzero_ps());
            UnkR_Store(pLight->m_a0[1], _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
        }
    }
    pLight->m_04 = 1;
    pLight->m_90.m_pRec = pObj->m_pHandle;
    pLight->m_90.m_id = pObj->field_8c;
    pLight->m_c0 = joint;
    pLight->m_c4 = intensity;
    _mm_storeu_ps(pLight->m_c8, UnkR_Load(*pColor));   // +0xc8..+0xd7 [V 0xa69be7]
    pLight->m_08 = id;
    if (flag) {
        pLight->m_100 = 1.0f;
        pLight->m_104 = 1.0f;
        pLight->m_108 = 0.2f;
    }

    void* pAnimData = *(void**)((U8*)sub_07dcc00(pObj) + 0x18);
    const Locator jointLoc = *sub_09f6a80((U8*)pAnimData + 0x28, joint);
    const Locator locWs = pFrameWs->GetLocatorWs();
    const __m128 q = jointLoc.m_rot.m;
    UnkR_Store(pLight->m_a0[0], UnkQ_InvRotate(q, _mm_sub_ps(locWs.m_pos.m, jointLoc.m_pos.m)));
    UnkR_Store(pLight->m_a0[1], UnkQ_Mul(UnkQ_Conj(q), locWs.m_rot.m));

    U32 type;
    U8 shadow;
    if (coneDeg == 0.0f) {
        shadow = castShadows ? 2 : 0;
        type = 0;
    } else {
        Unk_DynLightSetCone(pLight, coneDeg);
        type = 1;
        shadow = castShadows;
    }
    pLight->m_10e = shadow;
    pLight->m_00 = type;
    return pLight;
}

// Script native update-dynamic-light.
// @func 0x00a69db0
void sub_0a69db0(I32 id, const BoundFrame* pFrame, const Unk_Vec4f* pColor, float intensity,
                 float coneDeg)
{
    DynamicGameLight* pLight = g_1758570.sub_0a67f00(id);
    if (!pLight)
        return;
    pLight->m_04 = 0;
    pLight->m_frame = *pFrame;
    pLight->m_c4 = intensity;
    _mm_storeu_ps(pLight->m_c8, UnkR_Load(*pColor));   // +0xc8..+0xd7 [V 0xa69e2b]
    pLight->m_08 = id;
    Unk_DynLightSetCone(pLight, coneDeg);
}

// Script native set-dynamic-light-color.
// @func 0x00a69e80
bool sub_0a69e80(I32 id, const Unk_Vec4f* pColor, float e8)
{
    DynamicGameLight* pLight = g_1758570.sub_0a67f00(id);
    if (!pLight)
        return false;
    _mm_storeu_ps(pLight->m_c8, UnkR_Load(*pColor));   // +0xc8..+0xd7 [V 0xa69eb5]
    pLight->m_e8 = e8;
    return true;
}

// @func 0x00a69ed0
Unk_DynLightList* sub_0a69ed0(U64 key, bool clearAll)
{
    return g_1758570.UpdateGameLights(clearAll, key);
}

// Static initialiser of g_1758570 (GameDynamicLightMgr constructor inlined).
// @func 0x00a69ef0 sym=_GLOBAL__sub_I_dynamic_light_game_interface.cpp
