// Reconstruction of TU 1389 (0xbedeb0..0xbeee8c, 18 functions).
// Original path (string in the image):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/util/look-utils.cpp
//
// Resolution of character "looks": a look is a tree of look meshes; resolving it walks
// the tree (all children, or one child picked sequentially or randomly with a shuffled
// variation table), collects up to 64 meshes (missing ones are recorded from the end
// of the id table), a tint colour per mesh, and up to 8 prop sets, and writes a short
// text key describing the choices made.  The TU's RNG is g_1a8b018 (corelib
// Mother-of-All generator); g_1a8b02c is a generation counter that resets the per-node
// counters on each new resolve.
//
// Names: ResolveRecursive (lead, assert function-name string); ResolvedLook and its
// member names from assert texts/messages.  The rest keep sub_ names.

#include <stdint.h>
#include <stddef.h>
#include <string.h>

#include "unk/assert.h"
#include "unk/nd-tu-statics.h"
#include "unk/startup.h"
#include "unk/ndlib-util.h"

static_assert(offsetof(ResolvedLook, meshIds) == 0x218, "layout");
static_assert(offsetof(ResolvedLook, tintColor) == 0x518, "layout");
static_assert(offsetof(ResolvedLook, m_numPropSets) == 0x630, "layout");
static_assert(offsetof(ResolvedLook, field_658) == 0x658, "layout");
static_assert(offsetof(ResolvedLook, key) == 0x698, "layout");
static_assert(offsetof(Unk_LookMesh, tint) == 0x30, "layout");
static_assert(offsetof(Unk_Look, tintMode) == 0x31, "layout");

static const char kThisFile[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/util/look-utils.cpp";

// corelib/random (tu_1490.cpp); same layout as there.
struct Unk_RandomMother {
    uint32_t x[5];
};
float sub_0c6f780(Unk_RandomMother *state);                 // uniform [0, 1)
void  sub_0c6f940(Unk_RandomMother *state, uint32_t seed);  // seed
void  sub_0c6fbd0(Unk_RandomMother *state);                 // default seed

uint32_t sub_0be8610(uint32_t seed, const char *str, bool flag);   // tu_1381.cpp

// ndlib/anim/mesh-table.cpp (TU 1082): mesh lookup by id, NULL when missing [I].
void *sub_09cb420(uint32_t meshId);
// ndlib/script (TUs 1372/1373), not reconstructed.
void *LookupPointerOrDefault(uint32_t id, void *def);     // 0xbc4cb0 (lead name, inferred)
typedef void (*Unk_ScriptSymbolCb)(void *user, uint32_t symbolId, uint32_t typeId, void *value);
void sub_0bbf910(Unk_ScriptSymbolCb cb, uint32_t id, void *user);   // INFERRED: enumerates
// gamelib/gameplay/nd-game-object.cpp (TU 818), not reconstructed.
struct Unk_NdGameObject;
struct Unk_DrawControl;
Unk_DrawControl *sub_07e0050(Unk_NdGameObject *obj);        // returns obj +0x148
void sub_07e4450(Unk_NdGameObject *obj, uint32_t index);
void sub_07e42b0(Unk_NdGameObject *obj, uint32_t index, bool b, const float *rgba);

Unk_RandomMother g_1a8b018;   // 0x1a8b018 (.bss)
static uint8_t   g_1a8b02c;   // 0x1a8b02c (.bss) resolve generation

static inline const uint8_t *Config()     // see tu_1387.cpp
{
    return *(const uint8_t *const *)&g_1524a70;
}

static inline void MissingMesh(ResolvedLook *r, uint32_t meshId)
{
    sub_0c84610(6);
    sub_0c84a70("Mesh '%s' not found!\n", "");
    if (r->m_numMeshes + r->m_numMissingMeshes <= 0x3f) {
        uint32_t missing = r->m_numMissingMeshes;
        r->m_numMissingMeshes = missing + 1;
        r->meshIds[0x3f - missing] = meshId;
    }
}

// Fisher-Yates shuffle of the identity permutation (indices 0..count-1).
static inline void ShuffleVariations(uint8_t *indices, uint32_t count, Unk_RandomMother *rng)
{
    for (uint32_t i = 0; i < count; ++i)
        indices[i] = (uint8_t)i;
    float range = (float)count;
    for (uint32_t i = count - 1; i != 0; --i) {
        float r = sub_0c6f780(rng);
        uint32_t j = (uint32_t)(int64_t)__builtin_floorf(range * r);
        uint8_t t = indices[i];
        indices[i] = indices[j];
        indices[j] = t;
        range += -1.0f;
    }
}

static inline int ToInt255(float x)
{
    x = x > 0.0f ? x : 0.0f;
    x = x < 1.0f ? x : 1.0f;
    return (int)(x * 255.0f);
}

static inline uint8_t ToByte(float x)
{
    return (uint8_t)ToInt255(x);
}

// @func 0x00bedeb0 sym=_ZL11sub_0bedeb0PcmPKcz

// @func 0x00bedf70 sym=_ZL11sub_0bedf70PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0bedeb0, sub_0bedf70)

// @func 0x00bee090
// Reseeds the TU's RNG with a + b.
void sub_0bee090(uint32_t a, uint32_t b)
{
    sub_0c6f940(&g_1a8b018, a + b);
}

struct Unk_PtrCollector {     // [V 0xbee0c4]
    void   **items;
    uint32_t capacity;
    uint32_t count;
};

void sub_0bee0f0(void *user, uint32_t symbolId, uint32_t typeId, void *value);

// @func 0x00bee0a0
// Collects up to `capacity` script values of type 0xa399fa92 found under `id`
// (through sub_0bbf910); returns how many were stored.  0 without a script config.
uint32_t sub_0bee0a0(uint32_t id, void **items, uint32_t capacity)
{
    if (capacity == 0 || items == NULL || Config() == NULL)
        return 0;
    Unk_PtrCollector c;
    c.items = items;
    c.capacity = capacity;
    c.count = 0;
    sub_0bbf910(sub_0bee0f0, id, &c);
    return c.count;
}

// @func 0x00bee0f0
// Callback of sub_0bee0a0.
void sub_0bee0f0(void *user, uint32_t symbolId, uint32_t typeId, void *value)
{
    (void)symbolId;
    Unk_PtrCollector *c = (Unk_PtrCollector *)user;
    if (c == NULL || typeId != 0xa399fa92)
        return;
    if (c->count < c->capacity) {
        c->items[c->count] = value;
        c->count++;
    }
}

// @func 0x00bee120
// Script lookup of `id` (NULL without a config object).  13 callers.
void *sub_0bee120(uint32_t id)
{
    if (Config() == NULL)
        return NULL;
    return LookupPointerOrDefault(id, NULL);
}

// @func 0x00bee140
void sub_0bee140(const void *pLook)
{
}

// @func 0x00bee150
// Redirect: the u32 at +4 of the script value registered under `id`, else `id`.
uint32_t sub_0bee150(uint32_t id)
{
    if (Config() != NULL) {
        const uint32_t *p = (const uint32_t *)LookupPointerOrDefault(id, NULL);
        if (p != NULL)
            id = p[1];
    }
    return id;
}

// @func 0x00bee180
// Applies the per-mesh colours stored in a game object's draw control (entries of
// 0x210 bytes, enabled by byte +0x204, RGBA8 at +0x200) through sub_07e4450 /
// sub_07e42b0.
void sub_0bee180(Unk_NdGameObject *obj)
{
    const uint8_t *ctrl = (const uint8_t *)sub_07e0050(obj);
    if (ctrl == NULL)
        return;
    int32_t n = *(const int32_t *)(ctrl + 0x20);
    for (int32_t i = 0; i < n; ++i) {
        const uint8_t *e = *(const uint8_t *const *)(ctrl + 0x18) + (size_t)i * 0x210;
        if (e[0x204] == 0)
            continue;
        sub_07e4450(obj, i);
        float rgba[4];
        rgba[0] = (float)e[0x200] / 255.0f;
        rgba[1] = (float)e[0x201] / 255.0f;
        rgba[2] = (float)e[0x202] / 255.0f;
        rgba[3] = (float)e[0x203] / 255.0f;
        sub_07e42b0(obj, i, true, rgba);
    }
}

static inline void ResolvedLookInit(ResolvedLook *r)
{
    r->lookId = 0;
    r->field_04 = 0;
    r->field_08 = -1;
    r->field_0c = 0;
    r->field_0d = 0;
    r->fromLook = 0;
    memset(r->field_658, 0, sizeof(r->field_658));
    memset(&r->m_numMeshes, 0, 0x644);
}

// @func 0x00bee270
// ResolvedLook initialisation (12 callers).
void sub_0bee270(ResolvedLook *r)
{
    ResolvedLookInit(r);
}

// @func 0x00bee2c0
// Same code, not a tail call (1 caller).
void sub_0bee2c0(ResolvedLook *r)
{
    ResolvedLookInit(r);
}

void sub_0bee430(ResolvedLook *r, uint32_t seed, uint32_t b, uint32_t lookId, const Unk_Look *look,
                 Unk_RandomMother *rng);

// @func 0x00bee310
// Clears `r`, seeds the RNG with (seed ? seed : 0xfdf39c3) + b, starts a new
// generation and resolves.
void sub_0bee310(ResolvedLook *r, uint32_t seed, uint32_t b, uint32_t lookId, const Unk_Look *look)
{
    ResolvedLookInit(r);
    uint32_t s = seed ? seed : 0xfdf39c3;
    sub_0c6f940(&g_1a8b018, s + b);
    ++g_1a8b02c;
    sub_0bee430(r, s, b, lookId, look, &g_1a8b018);
}

// @func 0x00bee3c0
// As sub_0bee310 without clearing.
void sub_0bee3c0(ResolvedLook *r, uint32_t seed, uint32_t b, uint32_t lookId, const Unk_Look *look)
{
    uint32_t s = seed ? seed : 0xfdf39c3;
    sub_0c6f940(&g_1a8b018, s + b);
    ++g_1a8b02c;
    sub_0bee430(r, s, b, lookId, look, &g_1a8b018);
}

// @func 0x00bee430
// Resolves a look (or, without one, the single mesh `lookId`).
void sub_0bee430(ResolvedLook *r, uint32_t seed, uint32_t b, uint32_t lookId, const Unk_Look *look,
                 Unk_RandomMother *rng)
{
    if (look != NULL) {
        r->fromLook = 1;
        r->lookId = look->id;
        r->field_04 = look->field_18;
        r->field_0d = look->flags & 1;
        uint32_t n = look->children ? look->children->count : 0;
        Unk_LookResolveCtx ctx;
        ctx.look = look;
        ctx.defaultTint = look->tint;
        ctx.rng = rng;
        ctx.seed = seed;
        ctx.field_1c = b;
        ctx.depth = 0;
        ctx.keyLen = 0;
        for (uint32_t i = 0; i < n; ++i) {
            const Unk_LookMesh *m = look->children->items[i];
            if (m != NULL)
                r->ResolveRecursive(m, &ctx);
        }
        const Unk_LookPtrList *list = look->list_28;
        if (list != NULL && list->count > 0) {
            int64_t cnt = list->count;
            for (int64_t i = 0; (uint64_t)i < sizeof(r->field_658) / sizeof(r->field_658[0]) && i < cnt; ++i)
                r->field_658[i] = list->items[i];
        }
        r->key[ctx.keyLen] = 0;
        return;
    }
    r->fromLook = 0;
    r->lookId = lookId;
    r->field_04 = lookId ? sub_0be8610(lookId, "-ambient-occluders*", true) : 0;
    void *mesh = sub_09cb420(lookId);
    if (mesh != NULL) {
        r->m_numMeshes = 1;
        r->meshes[0] = mesh;
        r->meshIds[0] = lookId;
    } else {
        MissingMesh(r, lookId);
    }
}

// @func 0x00bee6b0
// Visits one look mesh: picks children (all for mode 0; one per resolve, sequential or
// shuffled-random, for modes 1/2), then adds the node's mesh with its tint and its
// prop set.  Appends one key character per decision ('a'+count, 'A'+choice,
// '('+tint).
void ResolvedLook::ResolveRecursive(const Unk_LookMesh *lookMeshC, Unk_LookResolveCtx *ctx)
{
    Unk_LookMesh &lookMesh = *const_cast<Unk_LookMesh *>(lookMeshC);
    uint32_t keyLen = ctx->keyLen;
    ++ctx->depth;
    uint8_t mode = lookMesh.mode;
    if (lookMesh.generation != g_1a8b02c) {
        lookMesh.generation = g_1a8b02c;
        lookMesh.variationCounter = 0;
        lookMesh.tintCounter = 0;
    }

    Unk_LookMeshArray *children = lookMesh.children;
    if (children != NULL) {
        if (mode == 0) {
            if (keyLen <= 0x3d) {
                uint32_t c = children->count & 0x1f;
                ctx->keyLen = keyLen + 1;
                key[keyLen] = (char)('a' + (c < 0x1d ? c : 0x1d));
                children = lookMesh.children;
            }
            for (uint32_t i = 0; i < children->count; ++i) {
                const Unk_LookMesh *m = children->items[i];
                if (m != NULL) {
                    ResolveRecursive(m, ctx);
                    children = lookMesh.children;
                }
            }
        }
        if (children != NULL && lookMesh.mode != 0 && children->count != 0) {
            uint32_t n = children->count;
            uint8_t counter = lookMesh.variationCounter;
            lookMesh.variationCounter = counter + 1;
            uint32_t sel = counter % n;
            if (lookMesh.mode == 2 && !Config()[0x2e7d]) {
                if (!lookMesh.m_variationIndices) {
                    Unk_AssertHandler h = sub_0c86ae0();
                    if (h) {
                        Unk_AssertFormatter fmt = sub_0c86ad0();
                        const char *msg =
                            fmt ? fmt("look-mesh-random with a NULL variation-indices array?!?") : "";
                        h("lookMesh.m_variationIndices", kThisFile, "ResolveRecursive", "", 0x1b3,
                          msg);
                    }
                    RECON_TRAP();
                }
                if (sel == 0 && lookMesh.m_variationIndices != NULL)
                    ShuffleVariations(lookMesh.m_variationIndices, lookMesh.children->count,
                                      ctx->rng);
                sel = (uint32_t)(int32_t)(int8_t)lookMesh.m_variationIndices[sel];
            }
            uint32_t len = ctx->keyLen;
            if (len <= 0x3e) {
                ctx->keyLen = len + 1;
                key[len] = (char)('A' + (sel & 0x1f));
            }
            const Unk_LookMesh *m = lookMesh.children->items[sel];
            if (m != NULL)
                ResolveRecursive(m, ctx);
        }
    }

    uint32_t meshId = lookMesh.meshId;
    if (meshId != 0xf114b39d && meshId != 0) {
        void *mesh = sub_09cb420(meshId);
        bool missing = mesh == NULL;
        uint32_t num = m_numMeshes;
        uint32_t numMissing = m_numMissingMeshes;
        if (missing) {
            sub_0c84610(6);
            sub_0c84a70("Mesh '%s' not found!\n", "");
            num = m_numMeshes;
            numMissing = m_numMissingMeshes;
            if (num + numMissing <= 0x3f) {
                m_numMissingMeshes = numMissing + 1;
                meshIds[0x3f - numMissing] = lookMesh.meshId;
            }
        }
        if (num + numMissing == 0x40) {
            sub_0c84610(6);
            sub_0c84a70("Too many meshes in look -- ask the programmers to increase "
                        "ResolvedLook::kMaxMeshes.\n");
        } else if (!missing) {
            if (!(num + numMissing < 0x40)) {
                Unk_AssertHandler h = sub_0c86ae0();
                if (h)
                    h("m_numMeshes + m_numMissingMeshes < kMaxMeshes", kThisFile, "ResolveRecursive",
                      "", 0x1f7, NULL);
                RECON_TRAP();
                num = m_numMeshes;
                numMissing = m_numMissingMeshes;
            }
            uint64_t bit = (uint64_t)1 << (num & 63);
            meshes[num] = mesh;
            meshIds[num] = lookMesh.meshId;
            field_318[num] = lookMesh.field_28;
            field_418[num] = lookMesh.field_2c;
            if (lookMesh.flag_24)
                (&bits_620)[num >> 6] |= bit;
            else
                (&bits_620)[num >> 6] &= ~bit;
            if (lookMesh.flag_25)
                (&bits_628)[num >> 6] |= bit;
            else
                (&bits_628)[num >> 6] &= ~bit;

            Unk_LookTint *tint = lookMesh.tint ? lookMesh.tint : ctx->defaultTint;
            if (tint != NULL) {
                uint32_t t;
                if (ctx->look->tintMode == 2) {
                    float r = sub_0c6f780(ctx->rng);
                    t = (uint32_t)(int64_t)__builtin_floorf(r * (float)tint->count);
                } else {
                    uint8_t c = lookMesh.tintCounter;
                    t = (uint32_t)((int32_t)c % tint->count);
                    lookMesh.tintCounter = c + 1;
                }
                uint32_t len = ctx->keyLen;
                if (len <= 0x3e) {
                    uint32_t c = t & 0x1f;
                    ctx->keyLen = len + 1;
                    key[len] = (char)('(' + (c < 0x18 ? c : 0x18));
                }
                num = m_numMeshes;
                numMissing = m_numMissingMeshes;
                (&tintedBits)[num >> 6] |= (uint64_t)1 << (num & 63);
                const float *c = tint->colors[t];
                tintColor[num] = ((uint32_t)ToInt255(c[3]) << 24)
                                 | ToByte(c[0]) | ((uint32_t)ToByte(c[1]) << 8)
                                 | ((uint32_t)ToByte(c[2]) << 16);
            }
            m_numMeshes = num + 1;
            if (!(num + numMissing + 1 <= 0x40)) {
                Unk_AssertHandler h = sub_0c86ae0();
                if (h)
                    h("m_numMeshes + m_numMissingMeshes <= kMaxMeshes", kThisFile,
                      "ResolveRecursive", "", 0x229, NULL);
                RECON_TRAP();
            }
        }
    }

    if (lookMesh.propSetId != 0) {
        if (m_numPropSets == 8) {
            sub_0c84610(6);
            sub_0c84a70("Too many prop sets in look -- ask the programmers to increase "
                        "ResolvedLook::kMaxPropSets.\n");
        } else {
            if (!(m_numPropSets < 8)) {
                Unk_AssertHandler h = sub_0c86ae0();
                if (h)
                    h("m_numPropSets < kMaxPropSets", kThisFile, "ResolveRecursive", "", 0x235,
                      NULL);
                RECON_TRAP();
            }
            propSets[m_numPropSets] = lookMesh.propSetId;
            ++m_numPropSets;
            if (!(m_numPropSets <= 8)) {
                Unk_AssertHandler h = sub_0c86ae0();
                if (h)
                    h("m_numPropSets <= kMaxPropSets", kThisFile, "ResolveRecursive", "", 0x238,
                      NULL);
                RECON_TRAP();
            }
        }
    }
    --ctx->depth;
}

// @func 0x00beed50
// SID(id + "-ambient-occluders*") (0 for id 0).
uint32_t sub_0beed50(uint32_t id)
{
    if (id == 0)
        return 0;
    return sub_0be8610(id, "-ambient-occluders*", true);
}

// @func 0x00beed70
// Out-of-line copy of the variation shuffle (no callers; `self` unused).
void sub_0beed70(ResolvedLook *self, const Unk_LookMesh *lookMesh, Unk_LookResolveCtx *ctx)
{
    (void)self;
    uint8_t *indices = lookMesh->m_variationIndices;
    if (indices == NULL)
        return;
    ShuffleVariations(indices, lookMesh->children->count, ctx->rng);
}

// @func 0x00beee80
// Static initialiser of the TU: default-seeds g_1a8b018.
void sub_0beee80(void)
{
    sub_0c6fbd0(&g_1a8b018);
}
