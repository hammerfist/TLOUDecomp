// t1ps4/src/game/player/player-knocked-down.cpp (TU 505, 0x4db5d0..0x4df02e, 71 functions in image).
// Unique .cpp path string. Reconstruction by player7. State names and priorities
// come from the TU initializer. [I] Callback prototypes and flag interpretations.
// UNRESOLVED: unused virtual parameters and result types of indirect tail jumps.
// Empty callbacks are single-return functions in the image.
#include "unk/static-init.h"
#include "unk/player-knocked-down.h"
#include "unk/script.h"

using player_carry::field;
using player_carry::slot;
using Vec = Unk_Vec4;
static inline uint8_t* at(void* p, size_t offset) { return (uint8_t*)p + offset; }

#define KNOCKDOWN_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/player-knocked-down.cpp"
static Unk_StaticWord g_15eabbc(0);
Unk_StateRecord g_15eabc0, g_15eabe0, g_15eac00;

// @func 0x004db5d0
void sub_04db5d0(Character* player)
{
    RECON_ASSERT(slot<bool>(player, 0x6c8), "IsDown()", KNOCKDOWN_FILE, "GoKnockedDownFromMelee", 61);
    void* controller = field<void*>(player, 0x1148);
    if (!controller)
        return;
    if (slot<bool>(controller, 0x30)) {
        slot<void>(player, 0xa08);
    } else {
        slot<void>(field<void*>(player, 0x1148), 0x90);
        slot<void>(player, 0xa00);
    }
}

// @func 0x004db670
Unk_ProcessStateObj* sub_04db670(const Unk_StateRecord* record, void*)
{
    auto* p = (Unk_ProcessStateObj*)operator new(0x20);
    *(void***)p = vt_014bb8f8 + 2;
    p->m_pRecord = record;
    return p;
}

// @func 0x004db6a0
bool sub_04db6a0(Process* player) { return sub_0a802a0(player, &g_15eabc0); }

// @func 0x004db6b0
Unk_ProcessStateObj* sub_04db6b0(const Unk_StateRecord* record, void*)
{
    auto* p = (Unk_ProcessStateObj*)operator new(0x60);
    *(void***)p = vt_014bb9a0 + 2;
    field<void**>(p, 0x20) = vt_014bba48 + 2;
    field<uint32_t>(p, 0x50) = 0;
    p->m_pRecord = record;
    return p;
}

// @func 0x004db700
bool sub_04db700(Process* player) { return sub_0a802a0(player, &g_15eabe0); }

// @func 0x004db710
const U32* sub_04db710(NetCharacter* player, Unk_NetAttack* attack, BoundFrame* out)
{
    alignas(16) uint8_t context[0x30];
    sub_053d9b0(context, player, attack, false);
    *out = field<BoundFrame>(player, 0xd0);
    const U32* reaction = sub_053f170(context, attack, 0xf3ead6e9);
    RECON_ASSERT(!reaction || !((const uint8_t*)reaction)[0xa],
                 "pReaction == NULL || pReaction->m_animType == DC::kPlayerHitReactionAnimTypeFullBody",
                 KNOCKDOWN_FILE, "GetPlayerDownReactionFromAttack", 626);
    return reaction;
}

// @func 0x004db7b0
MoveActionController* sub_04db7b0()
{
    auto* p = new (operator new(0x1c0)) MoveActionController;
    *(void***)p = vt_014bba88 + 2;
    for (int i = 0; i < 8; ++i)
        field<uint32_t>(p, 0x12c + 8 * i) = 0;
    field<uint32_t>(p, 0x170) = 0;
    field<uint32_t>(p, 0x174) = 0;
    sub_04e0a70(at(p, 0x180));
    field<uint16_t>(p, 0x1b0) = 0;
    return p;
}

// @func 0x004db860
Unk_ProcessStateObj* sub_04db860(const Unk_StateRecord* record, void*)
{
    auto* p = (Unk_ProcessStateObj*)operator new(0x20);
    *(void***)p = vt_014bbb38 + 2;
    field<uint32_t>(p, 0x1c) = 0;
    p->m_pRecord = record;
    return p;
}

// @func 0x004db8a0
bool sub_04db8a0(Process* player) { return sub_0a802a0(player, &g_15eac00); }

// @func 0x004db8b0
MoveActionController* sub_04db8b0()
{
    auto* p = new (operator new(0x300)) MoveActionController;
    *(void***)p = vt_014bbbe0 + 2;
    for (int i = 0; i < 8; ++i)
        player_carry::save(field<Unk_ProcessHandle>(p, 0x128 + 0x18 * i), NULL);
    player_carry::save(field<Unk_ProcessHandle>(p, 0x1f0), NULL);
    player_carry::save(field<Unk_ProcessHandle>(p, 0x200), NULL);
    sub_0936f00((void*)at(p, 0x210));
    field<Vec>(p, 0x2f0) = _mm_setzero_ps();
    return p;
}

// @func 0x004db9d0
void sub_04db9d0(void* self) { sub_0a7d4a0(self); }

// @func 0x004db9e0
void sub_04db9e0(void* self)
{
    sub_0a7d4a0(self);
    operator delete(self);
}

// @func 0x004dba00
void sub_04dba00(void* self)
{
    Character* player = field<Character*>(self, 8);
    field<uint32_t>(player, 0x144) |= 2;
    field<uint64_t>(self, 0x18) = 0;
    slot<void>(field<void*>(player, 0x1088), 0x1b8);
    field<uint8_t>(player, 0x226c) = 0;
    slot<void>(field<void*>(player, 0x10d8), 0x30);
    field<uint8_t>(player, 0x1464) |= 1;
    slot<void>(field<void*>(player, 0x10b0), 0x98, 0.5f);
    slot<void>(field<void*>(player, 0x10a0), 0x138);
    slot<void>(field<void*>(player, 0x10a0), 0x148);
    sub_07bec40(player, 13);
    field<uint16_t>(player, 0x1018) = 16;
}

// @func 0x004dbaa0
void sub_04dbaa0(void* self) { field<uint8_t>(field<void*>(self, 8), 0x1464) &= 0xfe; }

// Quaternion +Z basis used by both down states. The unpack replicates Y in W.
static inline __m128 downForward(__m128 q)
{
    float xz = q[0] * q[2] + q[3] * q[1];
    float yz = q[1] * q[2] - q[3] * q[0];
    float zz = 0.0f - (q[0] * q[0] + q[1] * q[1]);
    __m128 v = _mm_setr_ps(xz, yz, zz, yz);
    return _mm_add_ps(_mm_add_ps(v, v), _mm_setr_ps(0, 0, 1, 0));
}

static inline void downInput(void* self, Character* player)
{
    auto* pad = &field<Unk_PlayerJoypad>(player, 0x1cb0);
    float amount = sub_07be490(pad, 0);
    Vec stick = sub_07be3d0(pad, 0);
    if (amount > 0) {
        Locator camera = sub_074a020(field<int32_t>(player, 0x27d4));
        __m128 dir = _mm_blend_ps(downForward(camera.m_rot.m), _mm_setzero_ps(), 0xa);
        field<Vec>(self, 0x40) = UnkV_NormalizeOr(dir, UnkV_Dot3(dir, dir), _mm_setr_ps(0, 0, 1, 0));
    } else {
        Locator loc = field<BoundFrame>(player, 0xd0).GetLocatorWs();
        field<Vec>(self, 0x40) = downForward(loc.m_rot.m);
    }
    field<Vec>(self, 0x30) = stick;
}

// @func 0x004dbab0
void sub_04dbab0(Unk_PlayerStateBase* self)
{
    Character* player = field<Character*>(self, 8);
    bool special = slot<bool>(player, 0x6c0);
    auto& frame = field<BoundFrame>(player, 0xd0);
    __m128 dir = downForward(frame.GetLocatorWs().m_rot.m);
    dir = _mm_blend_ps(dir, _mm_setzero_ps(), 2);
    Vec forward = UnkV_NormalizeOr(dir, UnkV_Dot3(dir, dir), _mm_setr_ps(1, 0, 0, 0));
    Vec rotation = frame.GetLocatorWs().m_rot;
    Vec goal = sub_0c6e230(forward, Vec(_mm_setr_ps(0, 1, 0, 0)), true);
    float dt = GetProcessDeltaTime();
    player->sub_07cded0(sub_0cd19b0(rotation, goal, Vec(_mm_set1_ps(dt + dt))));
    slot<void>(field<void*>(player, 0x10d8), 0x50, 0);

    auto drop = [&]() {
        float start = field<float>(player, 0x1070);
        return start - frame.GetLocatorWs().m_pos.m[1];
    };
    float distance = drop();
    bool falling = special || distance > field<float>(g_15f5110, 0x144);
    void* camera = falling ? g_158ac60 : g_158ad80;
    uint64_t params = 0;
    sub_028c780(field<U32>(player, 0x27d4), &camera, 0, &params, NULL);
    if (falling)
        field<float>(self, 0x18) = GetProcessDeltaTime() + field<float>(self, 0x18);

    auto canExit = [&]() {
        return !sub_0a7f180(player, 0x4f875693) && (!g_15f5110[0x71] || sub_037cd90());
    };
    if ((field<float>(self, 0x1c) > 5.0f && canExit())
        || (slot<bool>(player, 0x6c0) && sub_0c1a3d0(g_1a999a0, frame.GetLocatorWs().m_pos.m[1] + 1.6f)
            && canExit())) {
        slot<void>(field<void*>(player, 0x3e8), 0x30);
        slot<void>(slot<void*>(player, 0x9d8), 0x30);
        sub_0436630(player, NULL);
        slot<void>(field<void*>(player, 0x10e8), 0x30, true);
        slot<void>(player, 0x9f0);
        sub_054ca70(self);
        return;
    }
    if (slot<bool>(field<void*>(player, 0x10d8), 0x60)
        || slot<bool>(field<void*>(player, 0x10d8), 0x48)) {
        sub_054ca70(self);
        return;
    }

    struct Range {
        float low, high, first, last;
        uint8_t pad_10[0x11];
        bool field_21;
        const Range* next;
    };
    float height = _mm_max_ss(_mm_set_ss(drop()), _mm_setzero_ps())[0];
    auto* range = (const Range*)LookupPointer(0x6577007e);
    while (range && range->next && !(height >= range->low && range->high > height))
        range = range->next;
    // Original bug at 0x4dbed8: the denominator subtracts low from itself.
    // The following max/min also select the second operand for NaN.
    float t = (height - range->low) / (range->low - range->low);
    t = _mm_min_ss(_mm_max_ss(_mm_set_ss(t), _mm_setzero_ps()), _mm_set_ss(1.0f))[0];
    int amount = _mm_cvttss_si32(_mm_set_ss(t * range->last + (1.0f - t) * range->first));
    if (!range->field_21) {
        int limit = int(slot<uint32_t>(slot<void*>(player, 0x9d8), 0xb0) - 1);
        if (amount > limit)
            amount = limit;
    }
    alignas(16) uint8_t event[0x880];
    sub_003c350(event, 7);
    player_carry::save(field<Unk_ProcessHandle>(event, 8), player);
    field<int>(event, 0xb0) = amount;
    event[0x878] &= 0xfd;
    sub_003c800(event, player ? player->m_pHandle : NULL, player ? player->field_8c : 0);
    if (!slot<bool>(player, 0x6c0)) {
        slot<void>(field<void*>(player, 0x10b0), 0x58, 0.2f);
        slot<void>(field<void*>(player, 0x1148), 0x88);
        slot<void>(player, 0xa00);
    }
    sub_054ca70(self);
    sub_003c7e0(event);
}

// @func 0x004dc010
void sub_04dc010(void* self) { sub_0a7d4a0(self); }

// @func 0x004dc020
void sub_04dc020(void* self)
{
    sub_0a7d4a0(self);
    operator delete(self);
}

// @func 0x004dc040
void sub_04dc040(void* self, void* event)
{
    if (field<uint32_t>(event, 0) != 0xeafe981e) {
        sub_054e610(self, event);
        return;
    }
    Character* player = field<Character*>(self, 8);
    void* info = slot<void*>(field<void*>(player, 0x1148), 0x50);
    bool active = (!info || !field<uint32_t>(info, 0x40)) && field<bool>(self, 0x54)
        && sub_09cd890(sub_09fad80(sub_07dcc00(player))) != 0xafb7dfb0;
    player_down::reply(event, active);
}

// @func 0x004dc0f0
void sub_04dc0f0(Unk_PlayerStateBase* self)
{
    Character* player = field<Character*>(self, 8);
    uint8_t flag = slot<uint8_t>(field<void*>(player, 0x1148), 0x78);
    U32 previous = sub_0a7f280(player);
    slot<void>(field<void*>(player, 0x1088), 0x1b8);
    slot<void>(field<void*>(player, 0x1148), 0x38);
    field<uint8_t>(player, 0x480) |= 1;
    field<uint8_t>(player, 0x144) |= 2;
    field<uint16_t>(self, 0x54) = 0;
    field<uint8_t>(self, 0x56) = 0;
    if (auto* tracker = sub_03f42e0(g_15d5d40, player)) {
        field<uint64_t>(tracker, 0x4c0) = 0;
        sub_0438130(tracker, NULL, 0xe5a7cde7, 1);
    }
    downInput(self, player);
    NpcAndNearestAlly selector(player, 0, 0.0f, 0.0f);
    sub_00173a0(g_1565d90, 0x126d1532, &selector, NULL, NULL);
    sub_04f5690(g_0015eed78, 0x4991c5de, player, 0, 0, 0);
    if ((flag | (previous == 0x9aa003f4)) == 1) {
        field<bool>(self, 0x54) = true;
        slot<void>(field<void*>(player, 0x1190), 0xa0);
        slot<void>(field<void*>(player, 0x1148), 0x60);
    }
    sub_07bec40(player, 22);
    field<uint16_t>(player, 0x1018) = 0x200;
    field<uint32_t>(self, 0x50) = field<uint32_t>(g_15c2aa0, 0x10);
}

// @func 0x004dc400
void sub_04dc400(void* self)
{
    Process* owner = field<Process*>(self, 8);
    field<uint8_t>(owner, 0x480) &= 0xfe;
    field<uint8_t>(owner, 0x144) &= 0xfd;
    void* target = field<void*>(owner, 0x1148);
    auto notify = (void (*)(void*, bool))(*(void***)target)[8];
    notify(target, sub_0a7f2c0(owner) == 0x9aa003f4);
    slot<void>(field<void*>(owner, 0x1148), 0x70, 0.2f);
}

// @func 0x004dc470
void sub_04dc470(Unk_PlayerStateBase* self)
{
    Character* player = field<Character*>(self, 8);
    void* camera = &g_158a780;
    uint64_t params = 0;
    sub_028c780(field<U32>(player, 0x27d4), &camera, 0, &params, NULL);
    slot<void>(field<void*>(player, 0x10b0), 0x98, 0.2f);
    auto& frame = field<BoundFrame>(player, 0xd0);
    float& ground = field<float>(player, 0x1070);
    if (sub_07f9950((Unk_NdPlayerCollision*)at(player, 0x1e30))) {
        ground = frame.GetLocatorWs().m_pos.m[1];
    } else {
        float height = ground;
        if (height - frame.GetLocatorWs().m_pos.m[1] > 0.25f) {
            slot<void>(player, 0xa08);
            sub_054ca70(self);
            return;
        }
    }

    void* info = slot<void*>(field<void*>(player, 0x1148), 0x50);
    auto* tracker = sub_03f42e0(g_15d5d40, player);
    if (info && tracker) {
        field<float>(tracker, 0x4c0) = sub_04151c0(info);
        field<float>(tracker, 0x4c4) = sub_0414df0(info);
        if (sub_0414dd0(info)) {
            const void* config = sub_04147f0(info);
            int value;
            if (config) {
                float offset = sub_0414cb0(info, 0x798cc53b, sub_0389520, 0.0f);
                int extra = _mm_cvttss_si32(_mm_floor_ss(_mm_setzero_ps(), _mm_set_ss(offset)));
                value = int(((const uint32_t*)config)[3] + extra);
                int limit = slot<int>(field<void*>(player, 0x3e8), 0xb8);
                if (value > limit)
                    value = limit;
            } else {
                value = slot<int>(field<void*>(player, 0x3e8), 0xb8);
            }
            slot<void>(field<void*>(player, 0x3e8), 0x50, value);
            void* destination = slot<void*>(player, 0x9d8);
            auto set = (void (*)(void*, int))(*(void***)destination)[0x50 / 8];
            set(destination, slot<int>(slot<void*>(player, 0x9d8), 0xb8));
            sub_0436630(player, NULL);
            field<uint8_t>(player, 0x480) &= 0xfe;
            slot<void>(field<void*>(player, 0x1148), 0x48);
            sub_0414900(info, player);
            sub_04b1590(player);
            sub_04f5690(g_0015eed78, 0xa434b592, player, 0, 0, 0);
            sub_054ca70(self);
            return;
        }

        auto shouldExit = [&]() {
            if (sub_0415070(info) || g_15d5d40[0x59d0])
                return true;
            uint32_t now = field<uint32_t>(g_15c2aa0, 0x10);
            if (int32_t(now - field<uint32_t>(self, 0x50)) < 600)
                return false;
            U32 team = field<U32>(tracker, 0x214);
            if ((int32_t)GetRespawnPool(g_15d5d40, team) > 0)
                return false;
            for (int i = 0; i < 8; ++i) {
                auto* member = sub_03ec900(g_15d5d40, i);
                if (member && slot<bool>(member, 0x20, false) && field<U32>(member, 0x214) == team
                    && !sub_0384e30(member) && !sub_0388d70(member))
                    return false;
            }
            return true;
        };
        if (shouldExit()) {
            slot<void>(field<void*>(player, 0x3e8), 0x30);
            slot<void>(slot<void*>(player, 0x9d8), 0x30);
            sub_0436630(player, NULL);
            slot<void>(field<void*>(player, 0x10e8), 0x88);
            slot<void>(player, 0x9f0);
            sub_054ca70(self);
            return;
        }
        if (!field<bool>(self, 0x55) && sub_0415140(info)) {
            field<bool>(self, 0x55) = true;
            NpcAndNearestAlly selector(player, 0, 0.0f, 0.0f);
            sub_00173a0(g_1565d90, 0x48c6e28e, &selector, NULL, NULL);
        }
    }
    if (!field<bool>(self, 0x54) && sub_09cd890(sub_09fad80(sub_07dcc00(player))) == 0xafb7dfb0) {
        field<bool>(self, 0x54) = true;
        slot<void>(field<void*>(player, 0x1190), 0xd8);
        slot<void>(field<void*>(player, 0x1190), 0xa0);
        slot<void>(field<void*>(player, 0x1148), 0x60);
    }
    if (field<bool>(self, 0x54)) {
        downInput(self, player);
        slot<void>(field<void*>(player, 0x1190), 0xf8, at(self, 0x20));
    }
    sub_054ca70(self);
}

// @func 0x004dca60
bool sub_04dca60(void* self)
{
    Process* owner = field<Process*>(self, 8);
    return !sub_05ed9f0(owner) && !sub_05ed970(owner);
}

// @func 0x004dca90
uint32_t sub_04dca90(void*) { return 0xde559577; }

// @func 0x004dcaa0
Vec sub_04dcaa0(void* self) { return field<Vec>(self, 0x10); }

// @func 0x004dcab0
Vec sub_04dcab0(void* self) { return field<Vec>(self, 0x20); }

// @func 0x004dcac0
bool sub_04dcac0(void*) { return false; }

// @func 0x004dcad0
Vec sub_04dcad0(void*) { return _mm_setzero_ps(); }

// @func 0x004dcae0
bool sub_04dcae0(void*) { return false; }

// @func 0x004dcaf0
void sub_04dcaf0(void* self)
{
    *(void***)self = vt_014e3a80 + 2;
    sub_0c7ea10((Unk_Allocator*)at(self, 0x10));
}

// @func 0x004dcb10
void sub_04dcb10(void* self)
{
    sub_04dcaf0(self);
    operator delete(self);
}

// @func 0x004dcb40
void sub_04dcb40(MoveActionController* self, Character* owner, PlayerMoveSequencer* sequencer)
{
    self->MoveActionController::vf_10(owner, sequencer);
    uint32_t id = 0xbfca2ef0;
    if (auto* tracker = sub_03f4800(g_15d5d40, owner)) {
        int32_t index = field<int32_t>(tracker, 0x214);
        id = ((uint32_t*)(g_15d5d40 + 0x18))[index];
    } else if (!(field<uint8_t>(owner, 0x5f0) & 2)) {
        if (void* task = sub_03f2950(g_15d5d40))
            if (void* entry = sub_03f2a10(g_15d5d40, task))
                id = field<uint32_t>(entry, 8);
    }
    sub_0414650(at(self, 0x128), id);
}

// @func 0x004dcbe0
void sub_04dcbe0(MoveActionController* self, intptr_t delta, uintptr_t lo, uintptr_t hi)
{ self->MoveActionController::vf_18(delta, lo, hi); }

// @func 0x004dcbf0
bool sub_04dcbf0(void* self)
{
    Process* owner = field<Process*>(self, 0x118);
    return slot<bool>(field<void*>(owner, 0x10d8), 0x48)
        || sub_0a7f180(owner, 0xd69dcc37)
        || sub_0a7f180(owner, 0x5ec9a3e7);
}

// @func 0x004dcc40
void sub_04dcc40(void* self)
{
    if (!field<bool>(self, 0x1b1)) {
        auto* tracker = sub_03f42e0(g_15d5d40, field<Process*>(self, 0x118));
        field<uint32_t>(tracker, 0x268) = field<uint32_t>(g_156a480, 0x250);
        sub_0414680(at(self, 0x128));
    }
    field<uint16_t>(self, 0x1b0) = 0;
}

// @func 0x004dcca0
void sub_04dcca0(void* self, bool value)
{
    field<bool>(self, 0x1b1) = value;
    if (void* p = slot<void*>(field<void*>(self, 0x118), 0x8b8))
        sub_0414810(p);
}

// @func 0x004dccd0
void sub_04dccd0(void* self)
{
    sub_04e1190(at(self, 0x180), 0.2f);
    sub_0473160(at(field<void*>(self, 0x118), 0x2528), true, false);
}

// @func 0x004dcd10
void* sub_04dcd10(void* self) { return at(self, 0x128); }

// @func 0x004dcd20
void sub_04dcd20(void* self)
{
    Character* player = field<Character*>(self, 0x118);
    void* controller = at(self, 0x180);   // Q14: address taken before the calls, as in the original
    Vec normal = sub_07f9960(at(player, 0x1e30));
    sub_04e0ab0(controller, player, &normal, GetProcessDeltaTime());
}

// @func 0x004dcd70
void sub_04dcd70(void* self) { sub_04e11b0(at(self, 0x180), 0.2f); }

// @func 0x004dcd90
bool sub_04dcd90(void* self) { return sub_04e0de0(at(self, 0x180)); }

// @func 0x004dcda0
void sub_04dcda0(void* self, float seconds) { sub_04e1190(at(self, 0x180), seconds); }

// @func 0x004dcdb0
bool sub_04dcdb0(void* self) { return field<bool>(self, 0x1b0); }

// @func 0x004dcdc0
bool sub_04dcdc0(MoveActionController* self, Unk_NetAttack* attack)
{
    BoundFrame frame;
    const U32* reaction = sub_04db710((NetCharacter*)self->m_pOwner, attack, &frame);
    if (!reaction)
        return false;
    self->sub_07f4e80(0, true);
    slot<void>(field<void*>(self->m_pOwner, 0x1100), 0x58, 0.1f);
    void* control = sub_09f9630(sub_07dcc00(self->m_pOwner));
    field<uint32_t>(control, 0xa8) = *reaction;
    self->CreateAction(10);
    void* storage = operator new(sizeof(Unk_14b9260));
    auto* update = new Unk_14b8d98(0xafb7dfb0, NULL, 0.15f, 0.15f, 0.0f, false, false);
    auto* action = new (storage) Unk_14b9260(new Unk_14b9008);
    action->m_pUpdate = update;
    action->ValidatePointers();
    self->sub_07f4cd0(0, action);
    return true;
}

// @func 0x004dcf90
void sub_04dcf90(MoveActionController* self)
{
    self->sub_07f4e80(0, true);
    field<uint32_t>(sub_09f9630(sub_07dcc00(self->m_pOwner)), 0xa8) = 0x1c97a99d;
    self->CreateAction(10);
    void* storage = operator new(sizeof(Unk_14b9260));
    auto* update = new Unk_14b8d98(0xafb7dfb0, NULL, 0.15f, 0.15f, 0.0f, false, false);
    auto* move = new Unk_14b9008;
    auto* action = new (storage) Unk_14b9260(move);
    action->m_pUpdate = update;
    action->ValidatePointers();
    self->sub_07f4cd0(0, action);
}

// @func 0x004dd090
void sub_04dd090(MoveActionController* self)
{
    self->sub_07f4e80(0, true);
    sub_04724c0(at(self->m_pOwner, 0x2528), 0xde559577);
    self->CreateAction(10);
    void* storage = operator new(sizeof(Unk_14b9260));
    auto* update = new Unk_14b8d98(0x41c84248, NULL, 0.15f, 0.15f, 0.0f, false, false);
    auto* move = operator new(8);
    *(void***)move = vt_014b92d0 + 2;
    auto* action = new (storage) Unk_14b9260(move);
    action->m_pUpdate = update;
    action->ValidatePointers();
    self->sub_07f4cd0(0, action);
    field<bool>(self, 0x1b0) = true;
}

// @func 0x004dd190
void sub_04dd190(void* self) { field<bool>(self, 0x1b0) = true; }

// @func 0x004dd1a0
void sub_04dd1a0(void* self) { sub_0a7d4a0(self); }

// @func 0x004dd1b0
void sub_04dd1b0(void* self)
{
    sub_0a7d4a0(self);
    operator delete(self);
}

// @func 0x004dd1d0
void sub_04dd1d0(void* self, void* event)
{
    if (field<uint32_t>(event, 0) == 0x0539335e)
        field<bool>(self, 0x18) = true;
    sub_054e610(self, event);
}

// @func 0x004dd1f0
void sub_04dd1f0(void* self)
{
    field<bool>(self, 0x18) = false;
    Character* owner = field<Character*>(self, 8);
    void* camera = g_158ad80;
    uint64_t params = 0;
    sub_028c780(field<U32>(owner, 0x27d4), &camera, 0, &params, NULL);
    sub_0017270(g_1565d90, 0x53e517fa, owner, NULL, &g_16207d0, NULL);
    field<uint32_t>(self, 0x1c) = field<uint32_t>(sub_0a74fc0(), 0x10);
    void* target = slot<void*>(field<void*>(owner, 0x1158), 0x60);
    auto* tracker = sub_03f42e0(g_15d5d40, owner);
    sub_0415820(target, slot<uint32_t>(tracker, 0), 0);
}

// @func 0x004dd2a0
void sub_04dd2a0(void* self)
{
    Process* owner = field<Process*>(self, 8);
    void* target = slot<void*>(field<void*>(owner, 0x1158), 0x60);
    auto* tracker = sub_03f42e0(g_15d5d40, owner);
    sub_0415820(target, slot<uint32_t>(tracker, 0), 1);
    slot<void>(field<void*>(owner, 0x1158), 0x48);
}

// @func 0x004dd300
void sub_04dd300(Unk_PlayerStateBase* self)
{
    Character* player = field<Character*>(self, 8);
    auto* pad = &field<Unk_PlayerJoypad>(player, 0x1cb0);
    sub_07be4b0(pad, 0x35a09934);
    Unk_HudInteractRecord record;
    record.m_icon = 0x35a09934;
    void* controller = field<void*>(field<void*>(self, 8), 0x1158);
    auto* object = slot<Process*>(controller, 0x60);
    record.m_pRec = object ? object->m_pHandle : NULL;
    record.m_id = object ? object->field_8c : 0;
    record.field_18 = field<int32_t>(g_156a480, 0xa0);
    record.m_avail = 1;
    record.field_20 = record.field_24 = record.field_28 = 0;
    record.field_2c = record.field_2d = 0;
    record.field_90 = record.field_a0 = _mm_setzero_ps();
    record.field_b0 = record.field_b4 = 0;
    size_t index = field<uint32_t>(field<void*>(self, 8), 0x27d4);
    sub_0611210(g_15ff120 + index * 0x5f0, &record);
    slot<void>(field<void*>(player, 0x1158), 0x38);
    index = field<uint32_t>(player, 0x27d4);
    field<bool>(field<void*>(g_15ff120, index * 0x5f0 + 0x568), 0x117c) = true;
    if (slot<bool>(field<void*>(player, 0x1158), 0x50)) {
        auto* target = slot<Character*>(field<void*>(player, 0x1158), 0x60);
        if (target)
            slot<void*>(target, 0x8b8);
        bool keep = false;
        if (!field<bool>(self, 0x18) && sub_07be4e0(pad, 0x35a09934, false)
            && target && !slot<bool>(target, 0x6c0) && slot<bool>(target, 0x6c8)) {
            Vec a = field<BoundFrame>(target, 0xd0).GetLocatorWs().m_pos;
            Vec b = field<BoundFrame>(player, 0xd0).GetLocatorWs().m_pos;
            __m128 d = _mm_sub_ps(b.m, a.m);
            keep = _mm_movemask_ps(_mm_add_ps(UnkV_Dot3(d, d), _mm_set1_ps(-4.5f)))
                && sub_03f0470(g_15d5d40) > 0;
        }
        if (!keep) {
            slot<void>(field<void*>(field<void*>(self, 8), 0x1158), 0x40);
            sub_04b1590(field<Character*>(self, 8));
        }
    }
    sub_054ca70(self);
}

// @func 0x004dd590
bool sub_04dd590(void*) { return true; }

// @func 0x004dd5a0
void sub_04dd5a0(void* self)
{
    *(void***)self = vt_014bbbe0 + 2;
    field<ICollCastJob>(self, 0x210).ICollCastJob::~ICollCastJob();
    sub_04dcaf0(self);
}

// @func 0x004dd5f0
void sub_04dd5f0(void* self)
{
    sub_04dd5a0(self);
    operator delete(self);
}

// @func 0x004dd640
void sub_04dd640(MoveActionController* self, Character* owner, PlayerMoveSequencer* sequencer)
{
    self->MoveActionController::vf_10(owner, sequencer);
    field<uint32_t>(self, 0x1e8) = 0;
}

// [I] Horizontal direction to the revive target. The two GetLocatorWs calls
// on the owner and the repeated lane in the fallback follow both callers.
static inline __m128 reviveDirection(MoveActionController* self, BoundFrame& target)
{
    Vec pos = target.GetLocatorWs().m_pos;
    Vec owner = field<BoundFrame>(self->m_pOwner, 0xd0).GetLocatorWs().m_pos;
    __m128 d = _mm_blend_ps(_mm_sub_ps(pos.m, owner.m), _mm_setzero_ps(), 0xa);
    __m128 q = field<BoundFrame>(self->m_pOwner, 0xd0).GetLocatorWs().m_rot.m;
    float xz = q[0] * q[2] + q[3] * q[1];
    float yz = q[1] * q[2] - q[3] * q[0];
    float zz = 0.0f - (q[0] * q[0] + q[1] * q[1]);
    __m128 v = _mm_setr_ps(xz, yz, zz, yz);
    __m128 forward = _mm_add_ps(_mm_add_ps(v, v), _mm_setr_ps(0, 0, 1, 0));
    return UnkV_NormalizeOr(d, UnkV_Dot3(d, d), forward);
}

// @func 0x004dd660
void sub_04dd660(MoveActionController* self, intptr_t delta, uintptr_t lo, uintptr_t hi)
{ self->MoveActionController::vf_18(delta, lo, hi); }

// @func 0x004dd670
void sub_04dd670(MoveActionController* self, Process* target)
{
    player_carry::save(field<Unk_ProcessHandle>(self, 0x200), target);
    slot<void>(field<void*>(self->m_pOwner, 0x1088), 0x270);
    self->sub_07f4e80(0, true);
    self->CreateAction(0);
    auto& targetFrame = field<BoundFrame>(target, 0xd0);
    BoundFrame frame(targetFrame);
    Vec pos = frame.GetLocatorWs().m_pos;
    Vec origin = field<BoundFrame>(self->m_pOwner, 0xd0).GetLocatorWs().m_pos;
    __m128 d = _mm_blend_ps(_mm_sub_ps(pos.m, origin.m), _mm_setzero_ps(), 2);
    Vec forward = UnkV_NormalizeOr(d, UnkV_Dot3(d, d), _mm_setr_ps(0, 0, 1, 0));
    frame.sub_0a7c0a0(sub_0c6e230(forward, Vec(_mm_setr_ps(0, 1, 0, 0)), true));
    void* storage = operator new(sizeof(Unk_14b9260));
    auto* update = new Unk_14b8d98(0x8d361374, &frame, 0.15f, 0.15f, 0.0f, false, false);
    auto* action = new (storage) Unk_14b9260(new Unk_14b93d0);
    action->m_pUpdate = update;
    action->ValidatePointers();
    self->sub_07f4cd0(0, action);
    if (void* body = field<void*>(target, 0x210))
        sub_091dd60(body, 6);
    field<Vec>(self, 0x2f0) = _mm_setzero_ps();
    field<Vec>(self, 0x2e0) = reviveDirection(self, targetFrame);
}

// @func 0x004dda10
void sub_04dda10(MoveActionController* self)
{
    if (!slot<bool>(self, 0x50))
        return;
    auto* target = slot<Process*>(self, 0x60);
    if (!target)
        return;

    __m128 desired = reviveDirection(self, field<BoundFrame>(target, 0xd0));
    float dt = GetProcessDeltaTime();
    float t = dt * 10.0f;
    float decay = 1.0f / (t + 1.0f + t * (t * 0.48f) + t * (t * (t * 0.235f)));
    Vec& direction = field<Vec>(self, 0x2e0);
    Vec& velocity = field<Vec>(self, 0x2f0);
    __m128 difference = direction.m - desired;
    __m128 step = _mm_set1_ps(dt) * (velocity.m + difference * _mm_set1_ps(10.0f));
    velocity.m = (velocity.m - step * _mm_set1_ps(10.0f)) * _mm_set1_ps(decay);
    direction.m = desired + (difference + step) * _mm_set1_ps(decay);

    Character* owner = self->m_pOwner;
    __m128 q = field<BoundFrame>(owner, 0xd0).GetLocatorWs().m_rot.m;
    float xy = q[0] * q[1] - q[3] * q[2];
    float yz = q[1] * q[2] + q[3] * q[0];
    float yy = 0.0f - (q[0] * q[0] + q[2] * q[2]);
    __m128 v = _mm_setr_ps(xy, yy, yz, yy);
    Vec up = _mm_add_ps(_mm_add_ps(v, v), _mm_setr_ps(0, 1, 0, 0));
    owner->sub_07cded0(sub_0c6e230(direction, up, true));
}

// @func 0x004ddcd0
void sub_04ddcd0(MoveActionController* self)
{
    self->sub_07f4e80(0, true);
    self->CreateAction(0);
    void* storage = operator new(sizeof(Unk_14b9260));
    auto* update = new Unk_14b8d98(0x8314132c, NULL, 0.15f, 0.15f, 0.0f, false, false);
    auto* move = new Unk_14b93d0;
    auto* action = new (storage) Unk_14b9260(move);
    action->m_pUpdate = update;
    action->ValidatePointers();
    self->sub_07f4cd0(0, action);
    sub_0473160(at(self->m_pOwner, 0x2528), true, false);
}

// @func 0x004dddd0
void sub_04dddd0(void* self)
{
    if (void* object = slot<void*>(self, 0x60)) {
        if (void* body = field<void*>(object, 0x210))
            sub_091dd60(body, 7);
    }
    field<uint64_t>(self, 0x200) = 0;
    field<uint32_t>(self, 0x208) = 0;
}

// @func 0x004dde20
bool sub_04dde20(void* self)
{
    return sub_09cd890(sub_09fad80(sub_07dcc00(field<Character*>(self, 0x118)))) == 0x5b751f8d;
}

// @func 0x004dde50
bool sub_04dde50(void* self)
{
    Process* target = player_carry::resolve(field<Unk_ProcessHandle>(self, 0x1f0));
    if (!target || !slot<bool>(self, 0x70, target))
        return false;
    Character* owner = field<Character*>(self, 0x118);
    size_t index = field<uint32_t>(owner, 0x27d4);
    void* hud = field<void*>(g_15ff120, index * 0x5f0 + 0x568);
    field<bool>(hud, 0x117c) = true;
    if (!sub_07be4e0(&field<Unk_PlayerJoypad>(owner, 0x1cb0), 0x35a09934, false))
        return false;
    slot<void>(self, 0x30, target);
    slot<void>(field<void*>(self, 0x118), 0xa10);
    return true;
}

// @func 0x004ddf70
Process* sub_04ddf70(void* self)
{
    return Unk_ProcessFromHandle(field<Unk_ProcessHandle>(self, 0x200));
}

// @func 0x004de000
void sub_04de000(MoveActionController* self)
{
    int32_t& count = field<int32_t>(self, 0x1e8);
    count = 0;
    if (!g_15dee08[0x32] || sub_04acea0(field<uint32_t>(self->m_pOwner, 0x27d4)))
        return;
    for (int i = 0; i < 8; ++i) {
        player_carry::save(field<Unk_ProcessHandle>(self, 0x128 + i * 0x18), NULL);
        field<bool>(self, 0x138 + i * 0x18) = false;
    }
    auto* own = sub_03f42e0(g_15d5d40, self->m_pOwner);
    Vec origin = field<BoundFrame>(self->m_pOwner, 0xd0).GetLocatorWs().m_pos;
    auto addNearby = [&](Process* p) {
        Vec pos = field<BoundFrame>(p, 0xd0).GetLocatorWs().m_pos;
        __m128 d = _mm_sub_ps(pos.m, origin.m);
        if (_mm_movemask_ps(_mm_sub_ps(_mm_set1_ps(16.0f), UnkV_Dot3(d, d))))
            return;
        player_carry::save(field<Unk_ProcessHandle>(self, 0x128 + count * 0x18), p);
        field<bool>(self, 0x138 + count * 0x18) = false;
        ++count;
    };
    for (int i = 0; i < 8 && uint32_t(count) < 8; ++i) {
        auto* tracker = sub_03ec900(g_15d5d40, i);
        if (!own || !tracker || !slot<bool>(tracker, 0x20, false))
            continue;
        U32 id = slot<U32>(tracker, 0);
        if (id == slot<U32>(own, 0) || !sub_03f82c0(g_15d5d40, tracker, own))
            continue;
        auto* p = player_carry::resolve(field<Unk_ProcessHandle>(tracker, 8));
        if (p && slot<bool>(p, 0x6c8))
            addNearby(p);
    }
    {
        Unk_NpcManagerAccess access;
        int n = (int)access.m_pMgr->m_numNpc;
        for (int i = 0; i < n && uint32_t(count) < 8; ++i) {
            Process* p = sub_00c9250(access.m_pMgr, i);
            if (p && slot<bool>(p, 0x6c8)
                && g_1645f10.sub_07ce520(field<U8>(p, 0x178), field<U8>(self->m_pOwner, 0x178)))
                addNearby(p);
        }
    }
    sub_04de750(self);
}

// @func 0x004de4c0
bool sub_04de4c0(MoveActionController* self, Process* target)
{
    if (!g_15dee08[0x32] || sub_03f0470(g_15d5d40) <= 0)
        return false;
    auto* pad = &field<Unk_PlayerJoypad>(self->m_pOwner, 0x1cb0);
    if (!sub_07be4b0(pad, 0x35a09934) || !sub_03f42e0(g_15d5d40, self->m_pOwner))
        return false;
    if (slot<void*>(target, 0x7f8))
        return false;
    sub_04dec30(self);
    if (sub_04acea0(field<uint32_t>(self->m_pOwner, 0x27d4)))
        return false;
    Locator ownerLoc = field<BoundFrame>(self->m_pOwner, 0xd0).GetLocatorWs();
    for (int i = 0; i < field<int32_t>(self, 0x1e8); ++i) {
        auto& handle = field<Unk_ProcessHandle>(self, 0x128 + i * 0x18);
        if (player_carry::resolve(handle) != target)
            continue;
        if (!target || !slot<bool>(target, 0x6c8) || field<bool>(self, 0x138 + i * 0x18))
            return false;
        Locator loc = field<BoundFrame>(target, 0xd0).GetLocatorWs();
        __m128 d = _mm_sub_ps(loc.m_pos.m, ownerLoc.m_pos.m);
        return !_mm_movemask_ps(_mm_sub_ps(_mm_set1_ps(4.5f), UnkV_Dot3(d, d)));
    }
    return false;
}

// [V] The probe scratch arrays at 0x4de750 and 0x4dec30 use the same
// partial initialization as the single result returned by 0x4deb00.
static inline void initProbe(Unk_SimpleProbe& probe)
{
    probe.m_result.m_normal = _mm_setzero_ps();
    probe.m_result.m_surface = 0;
    probe.m_result.m_t = -1.0f;
    field<uint32_t>(&probe, 0x80) = 0;
    memset(at(&probe, 0x60), 0, 0x1c);
}

// @func 0x004de6f0
void sub_04de6f0(void* self, Process* candidate)
{
    auto& handle = field<Unk_ProcessHandle>(self, 0x1f0);
    player_carry::save(handle, NULL);
    Process* other = (Process*)sub_07be670(candidate);
    if (other && slot<bool>(self, 0x70, other)) {
        // Both handle words are read before either is stored: built as a value, then copied.
        Unk_ProcessHandle value;
        value.m_pRec = other->m_pHandle;
        value.m_id = other->field_8c;
        handle = value;
    }
}

// @func 0x004de750
void sub_04de750(MoveActionController* self)
{
    Unk_SimpleProbe probes[8];
    for (auto& probe : probes)
        initProbe(probe);
    int32_t& count = field<int32_t>(self, 0x1e8);
    count = 0;
    for (int i = 0; i < 8; ++i) {
        auto& handle = field<Unk_ProcessHandle>(self, 0x128 + 0x18 * i);
        auto* rec = handle.m_pRec;
        if (!rec || !handle.m_id || !rec->m_pProcess || rec->m_pProcess->field_8c != handle.m_id)
            continue;
        Unk_SimpleProbe probe;
        int index = count;
        sub_04deb00(&probe, &handle, self->m_pOwner);
        // Original also copies the untouched trailing fraction and result padding.
        memcpy(&probes[index], &probe, 0x24);
        memcpy(at(&probes[index], 0x30), at(&probe, 0x30), 0x58);
        memcpy(&probes[index].m_fraction, &probe.m_fraction, sizeof(float));
        ++count;
    }
    auto* job = (Unk_CastJob*)at(self, 0x210);
    if (sub_0937210(job))
        sub_0937230(job);
    sub_0936fc0(job, count, 1, 0, 7, NULL, 0);
    sub_0923d00("", 0, "");
    uint64_t filter[5] = {0x10001a, 0, 0, 0, 0};
    sub_0924100(job, probes, filter, count);
}

// @func 0x004deb00
Unk_SimpleProbe* sub_04deb00(Unk_SimpleProbe* out, const Unk_ProcessHandle* handle, Character* owner)
{
    initProbe(*out);
    out->m_radius = 0.1f;
    __m128 lift = _mm_setr_ps(0, 0.5f, 0, 0);
    Locator start = field<BoundFrame>(owner, 0xd0).GetLocatorWs();
    out->m_start = _mm_add_ps(start.m_pos.m, lift);
    Process* target = player_carry::resolve(*handle);
    // The original still calls GetLocatorWs at 0xd0 if this second lookup fails.
    auto* frame = (BoundFrame*)((uintptr_t)target + 0xd0);
    Vec origin = out->m_start;
    Locator end = frame->GetLocatorWs();
    out->m_dir = _mm_sub_ps(_mm_add_ps(end.m_pos.m, lift), origin.m);
    return out;
}

// @func 0x004dec30
void sub_04dec30(void* self)
{
    auto* job = (Unk_CastJob*)at(self, 0x210);
    if (!sub_0937210(job))
        return;
    Unk_SimpleProbe probes[8];
    for (auto& probe : probes)
        initProbe(probe);
    sub_0923d00("", 0, "");
    uint64_t filter[5] = {0x10001a, 0, 0, 0, 0};
    int32_t& count = field<int32_t>(self, 0x1e8);
    sub_09241b0(job, probes, filter, count);
    for (int i = 0; i < count; ++i) {
        bool& blocked = field<bool>(self, 0x138 + i * 0x18);
        blocked = false;
        if (probes[i].m_fraction >= 0.0f) {
            auto& hit = probes[i].m_result;
            auto* p = Unk_ProcessFromHandle((Unk_ProcessHandleRec*)hit.m_hRec, hit.m_hPid);
            blocked = !p || field<uint32_t>(p, 0x30) != 0x683456b5;
        }
    }
    sub_0937230(job);
}

// @func 0x004def70 sym=_GLOBAL__sub_I_player_knocked_down.cpp
static struct Init505 {
    Init505()
    {
        sub_001b9a0(&g_15eabc0, "Player", "KnockedDownFalling", sub_04db670,
                    StringToStringId("KnockedDownFalling", true), 1);
        sub_001b9a0(&g_15eabe0, "Player", "KnockedDown", sub_04db6b0,
                    StringToStringId("KnockedDown", true), 1);
        sub_001b9a0(&g_15eac00, "Player", "ReviveCharacter", sub_04db860,
                    StringToStringId("ReviveCharacter", true), 6);
    }
} init505;
