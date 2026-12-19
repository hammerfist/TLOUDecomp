// shared/src/gamelib/ndphys/havok.cpp (TU 955, 0x933f50..0x935707, 28 functions).
// Reconstruction by phys9. Path and named functions from assertion strings.
// Frame accounting, dispatch to the middleware, simulation callbacks and water bodies.
// The nonzero return at 0x93484d skips both the parameter restore and the in-step
// flag clear. This unusual error path is present in the image.
#include <stdio.h>
#include "unk/assert.h"
#include "unk/corelib-memory.h"
#include "unk/job.h"
#include "unk/level.h"
#include "unk/msg.h"
#include "unk/ndphys.h"
#include "unk/process.h"
#include "unk/startup.h"

#define HK_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/ndphys/havok.cpp"

// Fields beyond the shared partial declarations. INFERRED types, verified offsets.
template<class T> static inline T& Field(void* base, size_t offset)
{
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(base) + offset);
}

// @func 0x00933f50
Process* sub_0933f50(Unk_HkRigidBody* entity)
{
    // Q14: one return per branch, so each handle is read and tested in its own branch [V 0x933f66, 0x933f92].
    if (RigidBody* body = sub_0904fa0(entity))
        return Unk_ProcessFromHandle(Field<Unk_ProcessHandle>(body, 0x88));
    if (Unk_ContactListener* listener = sub_08da690(entity))
        return Unk_ProcessFromHandle(Field<Unk_ProcessHandle>(listener, 0x30));
    return NULL;
}

// @func 0x00934010
const char* sub_0934010(Unk_HkRigidBody* entity)
{
    Process* p = sub_0933f50(entity);
    return p ? p->vf_30() : "(null)";
}

// @func 0x00934040
void sub_0934040(void*, Unk_HkRigidBody* a, Unk_HkRigidBody* b)
{
    if (g_16982c0.field_611) {
        char buffer[256];
        Process* pa = sub_0933f50(a);
        const char* nameA = pa ? pa->vf_30() : "(null)";
        Process* pb = sub_0933f50(b);
        const char* nameB = pb ? pb->vf_30() : "(null)";
        sprintf(buffer, "TOI (%s x %s)", nameA, nameB);
    }
}

// @func 0x009340d0
void sub_09340d0()
{
    sub_08e4320();
    sub_08e43c0();
}

// @func 0x009340e0
void NdiMotionDestructorCalled()
{
    RECON_ASSERT_FAIL("!\"Motion destroyed while in HavokStep!\"", HK_FILE, "NdiMotionDestructorCalled", "", 0x102);
}

// @func 0x00934120
bool sub_0934120()
{
    return g_16982c0.field_5d5;
}

// @func 0x00934130
uint32_t sub_0934130(int32_t waterUnit, Unk_HavokBackgroundData** out, uint32_t maxCount)
{
    if (!waterUnit)
        return 0;
    uint32_t written = 0;
    const uint32_t count = g_16982c0.m_numBackgrounds;
    for (uint32_t i = 0; i < count; ++i) {
        Unk_HavokBackgroundData* bg = g_16982c0.m_backgrounds[i];
        if (!bg->m_pBody || !bg->field_50)
            continue;
        for (uint32_t j = 0; j < bg->field_48; ++j) {
            if (bg->field_50[j] == waterUnit) {
                // Capacity is checked after the write, including for a zero limit.
                out[written++] = bg;
                if (written == maxCount)
                    return maxCount;
                break;
            }
        }
    }
    return written;
}

// @func 0x009341c0
void sub_09341c0()
{
    if (!sub_08e4250())
        return;
    Unk_Havok& h = g_16982c0;
    ++h.field_ac8;
    if (Field<float>(g_1524a70.field_18, 0x60) != 0.0f)
        ++h.field_acc;
    sub_08e4180();
    ICollCastJob::sub_0928260();
    float raw = Field<float>(g_1524a70.field_18, 0x60);
    float dt = raw > 0.05f ? 0.05f : raw;
    if (h.field_28 && dt > 0.0f)
        dt = Field<float>(g_1524a70.field_18, 0x1c);
    h.field_5a0 = dt;
    h.field_59c = 1.0f / dt;
    if (h.field_691 && !h.field_692) {
        g_15209c4 = 1;
        if (!(g_1525c90[0x15] | g_1525c90[0x17] | g_1525c90[0x16]))
            g_1525c90[0x15] = 1;
    }
    h.field_692 = h.field_691;
    memcpy(h.field_660, h.field_630, sizeof(h.field_660));
}

static inline void JointedCallbacks(bool after)
{
    for (uint32_t i = 0; i < sub_0921c70(); ++i) {
        Unk_955Owner* owner = GetJointedBodyOwner(i, true);
        if (!owner)
            continue;
        for (uint32_t j = 0; j < owner->count; ++j) {
            if (after)
                owner->bodies[j]->vf_50();
            else
                owner->bodies[j]->vf_48();
        }
    }
}

static inline void CheckAllocator(int line)
{
    RECON_ASSERT(!Field<uint8_t>(g_1524a70.field_00, 0x2e3d),
                 "!g_ndConfig.m_pGameInfo->m_onDisc", HK_FILE, "HavokStep", line);
    Unk_AllocContext ctx = {0x1d};
    Unk_Allocator* a = sub_0c7d170(&ctx);
    reinterpret_cast<void(*)(Unk_Allocator*)>(a->vtbl->slot_00[8])(a);
}

static inline void Warning(const char* text, uint32_t color = 0xffff0000)
{
    sub_0c85090(2, color);
    sub_0c84610(2);
    sub_0c84640(text);
    sub_0c85090(2, 0xffffffff);
}

static inline void ReportViolations()
{
    Unk_Havok& h = g_16982c0;
    int32_t frame;
    sub_08e4190(&frame);
    float time = float(frame) / 300.0f;
    float allocation = time - h.field_70;
    float broadPhase = time - h.field_74;
    float sphere = time - h.field_78;
    float capsule = time - h.field_7c;
    bool reported = false;
    if (time - h.field_80 < 4.0f) {
        Warning("**** HAVOK SINGLE FRAME ALLOCATOR VIOLATION ****\n");
        reported = true;
    }
    if (sphere < 30.0f) {
        Warning("**** HAVOK SPHERE PHANTOM COLLECTOR ARRAY VIOLATION ****\n");
        reported = true;
    }
    if (capsule < 30.0f) {
        Warning("**** HAVOK CAPSULE PHANTOM COLLECTOR ARRAY VIOLATION ****\n");
        reported = true;
    }
    if (broadPhase < 30.0f) {
        Warning("**** HAVOK BROAD PHASE NODES ARRAY VIOLATION ****\n");
        reported = true;
    }
    if (h.field_86 && allocation < 30.0f && !reported)
        Warning("**** HAVOK ALLOCATION VIOLATION ****\n", 0xffffff00);
}

static inline void SetWorldScale(Unk_HkWorld* world, float a, float b)
{
    float half = a * 0.5f;
    Field<float>(world, 0x2b4) = a;
    Field<float>(world, 0x2b8) = b;
    Field<float>(world, 0x2bc) = half;
    __m128 ratios = _mm_div_ps(_mm_setr_ps(b, a, b, half), _mm_setr_ps(a, b, half, b));
    Field<__m128>(world, 0x300) = ratios;
    Field<__m128>(world, 0x2e0) = _mm_permute_ps(ratios, 0x55);
    Field<__m128>(world, 0x2f0) = _mm_permute_ps(ratios, 0);
}

// @func 0x009342c0
void HavokStep()
{
    if (!sub_08e4250())
        return;
    sub_08e3df0();
    Unk_Havok& h = g_16982c0;
    if (h.field_5a0 > 0.0f && sub_08e4210()) {
        JointedCallbacks(false);
        sub_0922ec0();
    }
    UpdateHavokWind();
    if (sub_08e4210() && h.field_5a0 > __FLT_EPSILON__) {
        sub_094f480();
        sub_08e2a00(&h);
    }
    if (h.field_5f5)
        sub_08eb020();
    sub_0915e20();
    if (h.field_8a)
        CheckAllocator(0x335);
    sub_0917640();
    const float dt = h.field_5a0;
    __m128 gravity = h.field_5c0;
    g_16d8fc8 = 1;
    sub_0e24cf0(&gravity, &h.m_ws.m_qTrans.m_rotation, &gravity);
    sub_0f767c0(h.m_pWorld, &gravity);

    if (h.field_88)
        Warning("!!!! HAVOK MEMORY OVERFLOW: The game would have crashed on a retail or test unit !!!!\n");
    else if (h.field_54)
        Warning("!!!! ERROR: Havok is too low on memory. Most stuff will just fall through the collision !!!!\n");
    else if (h.field_58)
        Warning("**** WARNING: Havok is low on memory. Some contacts may get dropped. Things will start penetreating into each other ****\n", 0xffffff00);

    if (sub_08e4210() && dt > __FLT_EPSILON__) {
        ReportViolations();
        h.field_8b = 0;
        h.field_61c = 0;
        Unk_HkWorld* world = h.m_pWorld;
        float a = Field<float>(world, 0x2b4);
        float b = Field<float>(world, 0x2b8);
        RECON_ASSERT(h.field_5a0 > __FLT_EPSILON__, "g_havok.m_dt > HK_REAL_EPSILON",
                     HK_FILE, "HavokStepInternal", 0x176);
        if (h.field_5a0 < 0.0333f)
            SetWorldScale(world, (h.field_5a0 * a) * 30.0f, (h.field_5a0 * b) * 30.0f);

        g_16d8fd0 = __builtin_readcyclecounter();
        Field<uint32_t>(h.m_pWorld, 0x114) = h.field_628;
        // UNRESOLVED: both TU 965 forwarders ignore their parameter.
        sub_0948a90();
        if (sub_0f774b0(h.m_pWorld, h.field_4d8, h.field_5a0) != 0)
            goto finish;
        sub_0923c30(h.field_4d8);
        sub_0f77510(h.m_pWorld, NULL, NULL);
        sub_0948a80();
        sub_09131d0(dt);
        SetWorldScale(world, a, b);
        sub_0f94c90(h.m_pWorld);
    }
    g_16d8fc8 = 0;

finish:
    sub_0917660();
    if (h.field_8a)
        CheckAllocator(0x344);
    if (sub_08e4210() && h.field_5a0 > __FLT_EPSILON__)
        sub_0928960();
    sub_093b920();
    void* data = Field<void*>(h.m_pWorld, 0xb8);
    uint32_t* values = Field<uint32_t*>(data, 0x90);
    values[0] = h.field_5b0;
    values[1] = h.field_5d0;
    if (h.field_87) {
        h.field_87 = 0;
        sub_0918c10();
    }
    sub_08e8740(&Field<Unk_ContactCallbackQueue>(&h, 0x520));
    sub_08e40f0();
    if (h.field_660[0] || h.field_690 || h.field_692) {
        sub_0935720();
        sub_0935730();
        h.field_690 = 0;
    }
    if (sub_08e4210() && h.field_5a0 > __FLT_EPSILON__) {
        JointedCallbacks(true);
        sub_0922d60();
    }
}

// @func 0x00934aa0
void sub_0934aa0()
{
    sub_096b7d0();
}

// @func 0x00934ab0
uint32_t sub_0934ab0()
{
    int32_t end, it;
    sub_0903a60(&end, false);
    sub_0903a60(&it, true);
    uint32_t count = 0;
    for (; it != end; sub_0903ab0(&it)) {
        if (Field<Unk_HkRigidBody*>(sub_0903b10(&it), 0x40))
            ++count;
    }
    for (uint32_t i = 0; i < sub_0921c70(); ++i) {
        Unk_955Owner* owner = GetJointedBodyOwner(i, false);
        if (!owner)
            continue;
        for (uint32_t j = 0; j < owner->count; ++j) {
            Unk_ContactListener* joint = owner->bodies ? owner->bodies[j] : NULL;
            for (uint32_t k = 0; k < sub_08d2850(joint); ++k) {
                if (!sub_08d4be0(joint, k))
                    continue;
                uint8_t* records = Field<uint8_t*>(joint, 0x58);
                void* entry = records ? records + 0x60 * k : NULL;
                // Unlike the first loop this counts null body pointers (adc).
                if (!Field<void*>(entry, 0x40))
                    ++count;
            }
        }
    }
    return count;
}

// @func 0x00934c20
void sub_0934c20(uint8_t value)
{
    g_16982c0.field_00 = value;
}

// @func 0x00934c30
void sub_0934c30(uint8_t value)
{
    g_16982c0.field_02 = value;
}

// @func 0x00934c40
void sub_0934c40(uint8_t value)
{
    g_16982c0.field_39 = value;
}

// @func 0x00934c50
void sub_0934c50(uint32_t value)
{
    g_16982c0.field_3c = value;
}

// @func 0x00934c60
void NdiChangedMotionToFixed()
{
    RECON_ASSERT_FAIL("!\"Somebody changed motion type to fixed!\"", HK_FILE, "NdiChangedMotionToFixed", "", 0x3ff);
}

// @func 0x00934ca0
void CheckIslandEntityAlignment(Unk_HkSimIsland* island)
{
    RECON_ASSERT(island, "island", HK_FILE, "CheckIslandEntityAlignment", 0x405);
    for (int32_t i = 0; i < island->field_68; ++i) {
        uintptr_t entityPtr = reinterpret_cast<uintptr_t>(island->field_60[i]);
        RECON_ASSERTF((entityPtr & 0xf) == 0, "(entityPtr & 0xf) == 0", HK_FILE, "CheckIslandEntityAlignment",
                      0x40a, "Unaligned entity pointer (0x%08x) found!", entityPtr);
        // UNRESOLVED: type of the scratch output to motion slot 10.
        uint8_t scratch[0x38];
        void* motion = static_cast<uint8_t*>(island->field_60[i]) + 0x150;
        typedef void (*Slot)(void*, void*);
        Field<Slot*>(motion, 0)[10](motion, scratch);
    }
}

// @func 0x00934db0
void sub_0934db0()
{
}

// @func 0x00934dc0
void sub_0934dc0(const void* object, const char* message)
{
    if (!g_16d8fb8)
        return;
    uint32_t index = g_16d8fc4;
    Unk_955Log& entry = g_16d8fb8[index];
    entry.object = object;
    entry.message = message;
    memset(entry.stack, 0, sizeof(entry.stack));
    uint32_t count = g_16d8fc0 + 1;
    g_16d8fc0 = count < 256 ? count : 256;
    g_16d8fc4 = (index + 1) & 255;
}

static_assert(sizeof(Unk_955Log) == 0x88, "log record");

// @func 0x00934e30
int32_t sub_0934e30(const Unk_955Log* entry, char* out, uint32_t remaining)
{
    // The image advances by snprintf's return even if the buffer is too small.
    int n = snprintf(out, remaining, "------------------------------ LOG ------------------------------ \n");
    int total = n;
    out += n;
    remaining -= n;
    n = snprintf(out, remaining, "MSG: %s\n", entry->message);
    total += n;
    out += n;
    remaining -= n;
    n = snprintf(out, remaining, "OBJ: 0x%p\n", entry->object);
    total += n;
    for (uint32_t i = 0; i < 30 && entry->stack[i]; ++i) {
        out += n;
        remaining -= n;
        n = snprintf(out, remaining, i ? "       0x%08x\n" : "STACK: 0x%08x\n", entry->stack[i]);
        total += n;
    }
    return total;
}

// @func 0x00934f30
void sub_0934f30(char* out, uint32_t remaining)
{
    if (!g_16d8fb8)
        return;
    for (uint32_t i = g_16d8fc4; i < g_16d8fc0; ++i) {
        int n = sub_0934e30(&g_16d8fb8[i], out, remaining);
        out += n;
        remaining -= n;
    }
    for (uint32_t i = 0; i < g_16d8fc4; ++i) {
        int n = sub_0934e30(&g_16d8fb8[i], out, remaining);
        out += n;
        remaining -= n;
    }
}

// @func 0x00935040
void HavokDumpLog(const char* message, const void* object)
{
    if (!g_16d8fb8)
        return;

    const uint32_t capacity = 0x20000;
    Unk_AllocContext ctx = {8};
    char* buffer = static_cast<char*>(sub_0c811e0(capacity, &ctx));
    int n = snprintf(buffer, capacity, "********************************\n********************************\n"
                     "********************************\n********************************\n%s\n0x%p\nChangelist %d\n\n",
                     message, object, g_1524a70.field_c8);
    sub_0934f30(buffer + n, capacity - n);
    buffer[capacity - 1] = 0;
    sub_09af240("charles_tangora@naughtydog.com", message, buffer);
    printf(buffer);
    RECON_ASSERT_FAIL("0", HK_FILE, "HavokDumpLog", "", 0x479);
}

// @func 0x00935210
void HavokRegisterFgWaterBody(Unk_HkRigidBody* body)
{
    Unk_Havok& h = g_16982c0;
    RECON_ASSERTF(h.m_numFgWater < 64, "g_havok.m_numFgWater < Havok::MAX_FG_WATER", HK_FILE,
                  "HavokRegisterFgWaterBody", 0x47f, "Too many foreground water collision");
    h.field_8a0[h.m_numFgWater++] = body;
}

// @func 0x009352b0
void sub_09352b0(Unk_HkRigidBody* body)
{
    Unk_Havok& h = g_16982c0;
    for (uint32_t i = 0; i < h.m_numFgWater; ++i) {
        if (h.field_8a0[i] == body) {
            h.field_8a0[i] = h.field_8a0[h.m_numFgWater - 1];
            --h.m_numFgWater;
            break;
        }
    }
    sub_0927050(&body->m_collidable);
}

static inline void SetBodyBit(RigidBody* body, bool set)
{
    uint16_t index = body->m_handleIndex;
    uint64_t bit = uint64_t(1) << (index & 63);
    if (set)
        g_16cdf28[index >> 6] |= bit;
    else
        g_16cdf28[index >> 6] &= ~bit;
}

// @func 0x00935300
bool sub_0935300(Level* level, uint8_t enabled)
{
    bool found = false;
    for (uint32_t i = 0; i < g_16982c0.m_numBackgrounds; ++i) {
        Unk_HavokBackgroundData* bg = g_16982c0.m_backgrounds[i];
        if (!bg->m_pBody || bg->m_pLevel != level)
            continue;
        found = true;
        // The outer split tests enabled == 1, but the second branch also accepts
        // a nonzero byte when the body has no motion type.
        if (sub_0909540(bg->m_pBody)) {
            if (enabled == 1)
                continue;
            sub_0908d70(bg->m_pBody, 0);
            if (!(Field<uint8_t>(bg->m_pBody, 0x104) & 8))
                sub_08f6cc0(NULL, level->m_name);
            SetBodyBit(bg->m_pBody, false);
        } else if (enabled) {
            if (Field<uint8_t>(bg->m_pBody, 0x104) & 8) {
                SetBodyBit(bg->m_pBody, true);
            } else {
                sub_08f6cc0(Field<Unk_HkRigidBody*>(bg->m_pBody, 0x40), level->m_name);
                SetBodyBit(bg->m_pBody, false);
            }
            sub_0908d70(bg->m_pBody, 1);
        }
    }
    return found;
}

// @func 0x00935510
void sub_0935510(uint32_t levelId)
{
    for (uint64_t i = 0; i < g_16982c0.m_numBackgrounds; ++i) {
        Unk_HavokBackgroundData* bg = g_16982c0.m_backgrounds[i];
        if (!bg || !bg->m_pLevel || !bg->m_pBody || bg->m_pLevel->m_nameId != levelId)
            continue;
        RigidBody* body = bg->m_pBody;
        Level* level = bg->m_pLevel;
        Unk_c6acc0_out info;   // Q14: declared here for the original frame order (info above loc)
        Locator loc;
        const __m128* pPos;   // both branches meet at one position load
        __m128 rot;
        if (const Unk_LevelFrame* f = level->field_1b0) {
            const Locator* src = (sub_0c6acc0(&info) && info.field_38 < 0) ? &f->m_locB0 : &f->m_loc90;
            pPos = &src->m_pos.m;
            rot = src->m_rot.m;
        } else {
            pPos = &level->m_origin.m;
            rot = _mm_setr_ps(0, 0, 0, 1);
        }
        loc = Locator(*pPos, rot);
        sub_090b4b0(body, &loc);
    }
}

static inline bool QueryBounds(__m128* a, __m128* b)
{
    if (!g_16982c0.m_pWorld)
        return false;
    void* target = Field<void*>(g_16982c0.m_pWorld, 0x88);
    if (!target)
        return false;
    sub_08e4320();
    typedef void (*Slot)(void*, __m128*, __m128*);
    Field<Slot*>(target, 0)[0x90 / 8](target, a, b);
    sub_08e43c0();
    return true;
}

// @func 0x00935610
bool sub_0935610(__m128* a, __m128* b)
{
    return QueryBounds(a, b);
}

// @func 0x00935670
bool sub_0935670(Unk_Vec4* a, Unk_Vec4* b)
{
    __m128 x, y;
    if (!QueryBounds(&x, &y))
        return false;
    sub_08e22c0(&x);
    sub_08e22c0(&y);
    a->m = x;
    b->m = y;
    return true;
}
