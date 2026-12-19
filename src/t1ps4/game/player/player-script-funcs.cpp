// t1ps4/src/game/player/player-script-funcs.cpp (TU 537, 0x523040..0x53479c, 305 functions).
// Path from the unique .cpp string in the TU. Reconstruction by player9.
// Native signatures follow EvalEx and the registration records built by 0x531150.
// The byte and word settings live in g_15f5110. Accesses that read the address
// from the relro slot 0x1512af0 (`add reg, [rip+slot]`) are the unrelaxed GOT
// load of the extern g_15f5110, not a separate pointer global. Keep the writes
// to live settings separate from their timed overrides.

#include "unk/player-script-inventory.h"
#include "unk/game-ai.h"
#include "unk/ndlib-io.h"
#include "unk/camera.h"
#include "unk/player-ledge-drop.h"
#include "unk/player-strafe-state.h"
#include "unk/render.h"
#include "unk/player-snapshot.h"
#include "unk/anim-layer.h"
#include "unk/player-ladder-jumps.h"
#include "unk/player-jump.h"
#include "unk/game-net.h"
#include <float.h>
#include <math.h>
#include <string.h>
#include "unk/player-wall-shimmy.h"
#include "unk/movie.h"
#include "unk/game-interactable.h"
#include "unk/feature.h"
#include "unk/player-fall.h"
#include "unk/memory.h"

#define PLAYER_SCRIPT_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/player-script-funcs.cpp"

namespace {
// INFERRED: common accessors for fields and virtual slots whose types are
// still missing from the shared player and component declarations.
template<class T>
T& field(void* object, size_t offset)
{
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(object) + offset);
}

template<class Result, class... Args>
Result invokeSlot(void* object, size_t offset, Args... args)
{
    using Method = Result (*)(void*, Args...);
    return field<Method>(field<void*>(object, 0), offset)(object, args...);
}

Unk_PlayerMoveMode* moveMode(void* player)
{
    return reinterpret_cast<Unk_PlayerMoveMode*>(static_cast<uint8_t*>(player) + 0x2528);
}
} // namespace

namespace {
// A 4-byte argument of a timed setting that sits in an 8-byte stack slot in some
// callers (the duration, or a string id value).
template <typename T>
struct SettingSlot {
    T value;
    uint32_t unk; // UNRESOLVED: second word never written or read
};
using TimedDuration = SettingSlot<int32_t>;
}

namespace {
// INFERRED: the script messages use four boxed parameters. Only the active
// bytes of each payload and its type are set before the process call.
struct ScriptMessage {
    Unk_BoxedValue params[4];
    Unk_BoxedValue result;

    ScriptMessage()
    {
        for (auto& param : params) {
            param.m_type = 0;
            param.m_value = 0;
        }
    }

    void setBool(unsigned i, bool value)
    {
        params[i].m_type = 1;
        *reinterpret_cast<U8*>(&params[i].m_value) = value;
    }

    void setId(unsigned i, StringId32 id)
    {
        params[i].m_type = 3;
        memcpy(&params[i].m_value, &id, sizeof(id));
    }

    void setFloat(unsigned i, float value)
    {
        params[i].m_type = 6;
        memcpy(&params[i].m_value, &value, sizeof(value));
    }

    void send(Process* player, U32 event)
    {
        sub_0a71ca0(&result, nullptr, 0, event, player ? player->m_pHandle : nullptr,
                    player ? player->field_8c : 0, &params[0], &params[1], &params[2], &params[3]);
    }
};

// INFERRED: boxed message parameters, each built in place as its own
// temporary (the four parameters sit at descending stack addresses). An empty
// parameter clears its value and type only.
struct BoxedParam : Unk_BoxedValue {
    BoxedParam()
    {
        m_type = 0;
        m_value = 0;
    }

    explicit BoxedParam(bool flag)
    {
        m_type = 1;
        *reinterpret_cast<U8*>(&m_value) = flag;
    }

    explicit BoxedParam(StringId32 id)
    {
        m_type = 3;
        memcpy(&m_value, &id, sizeof(id));
    }

    explicit BoxedParam(float f)
    {
        m_type = 6;
        memcpy(&m_value, &f, sizeof(f));
    }

    explicit BoxedParam(Locator* loc)
    {
        m_type = 12;
        sub_0becb40(reinterpret_cast<void**>(&m_value), loc);
    }
};

// INFERRED: the response slot is left uninitialised for the event call.
struct BoxedResult : Unk_BoxedValue {
    BoxedResult() {}
};

// INFERRED: the receiver's handle is taken before the parameters are built.
struct MessageTarget {
    Unk_ProcessHandleRec* m_rec;
    U32 m_pid;

    MessageTarget(Process* process)
        : m_rec(process ? process->m_pHandle : nullptr), m_pid(process ? process->field_8c : 0)
    {
    }
};

// Q14: the ignored response is a trailing default-argument temporary so that it is created after
// the four parameters (lowest stack slot), as in the original call.
void sendMessage(MessageTarget target, U32 event, const Unk_BoxedValue& p0 = BoxedParam(),
                 const Unk_BoxedValue& p1 = BoxedParam(), const Unk_BoxedValue& p2 = BoxedParam(),
                 const Unk_BoxedValue& p3 = BoxedParam(), Unk_BoxedValue&& result = BoxedResult())
{
    sub_0a71ca0(&result, nullptr, 0, event, target.m_rec, target.m_pid, &p0, &p1, &p2, &p3);
}

void sendMessage(Unk_BoxedValue& result, MessageTarget target, U32 event, const Unk_BoxedValue& p0 = BoxedParam(),
                 const Unk_BoxedValue& p1 = BoxedParam(), const Unk_BoxedValue& p2 = BoxedParam(),
                 const Unk_BoxedValue& p3 = BoxedParam())
{
    sub_0a71ca0(&result, nullptr, 0, event, target.m_rec, target.m_pid, &p0, &p1, &p2, &p3);
}
}

namespace {
bool validMoveMode(Character* player, U32 id)
{
    void* table = Unk_ScriptPointerGet(&field<Unk_ScriptPointer>(player, 0x2658));
    const I32 count = field<I32>(table, 8);
    for (I32 i = 0; i < count; ++i) {
        if (field<U32>(field<void*>(table, 0), size_t(i) * 0xe0 + 0x38) == id)
            return true;
    }
    return false;
}
}

namespace {
__m128 forwardVector(__m128 q)
{
    const __m128 x = UnkV_Splat0(q);
    const __m128 y = UnkV_Splat1(q);
    const __m128 z = UnkV_Splat2(q);
    const __m128 w = UnkV_Splat3(q);
    const __m128 square = _mm_mul_ps(q, q);
    const __m128 xxYY = _mm_add_ps(UnkV_Splat0(square), UnkV_Splat1(square));
    const __m128 xzWY = _mm_add_ps(_mm_mul_ps(x, z), _mm_mul_ps(w, y));
    const __m128 yzWX = _mm_sub_ps(_mm_mul_ps(y, z), _mm_mul_ps(w, x));
    const __m128 forward = _mm_setr_ps(0, 0, 1, 0);
    const __m128 direction = _mm_unpackhi_ps(_mm_unpackhi_ps(xzWY, _mm_sub_ps(_mm_setzero_ps(), xxYY)), yzWX);
    return _mm_add_ps(_mm_add_ps(direction, direction), forward);
}

float maskedLength(__m128 square, __m128 invLength)
{
    const __m128 nonzero = _mm_cmple_ps(_mm_set1_ps(FLT_MIN), square);
    return _mm_cvtss_f32(_mm_and_ps(nonzero, _mm_mul_ps(square, invLength)));
}
} // namespace

namespace {
float horizontalSpeed(__m128 v)
{
    const __m128 square = _mm_mul_ps(v, v);
    const __m128 xz = _mm_add_ps(UnkV_Splat0(square), UnkV_Splat2(square));
    return maskedLength(xz, UnkV_RsqrtNR(xz));
}

__m128 rightVector(__m128 q)
{
    const __m128 x = UnkV_Splat0(q);
    const __m128 y = UnkV_Splat1(q);
    const __m128 z = UnkV_Splat2(q);
    const __m128 w = UnkV_Splat3(q);
    const __m128 square = _mm_mul_ps(q, q);
    const __m128 yyZZ = _mm_add_ps(UnkV_Splat1(square), UnkV_Splat2(square));
    const __m128 xzWY = _mm_sub_ps(_mm_mul_ps(x, z), _mm_mul_ps(w, y));
    const __m128 xyWZ = _mm_add_ps(_mm_mul_ps(x, y), _mm_mul_ps(w, z));
    const __m128 direction = _mm_unpackhi_ps(_mm_unpackhi_ps(_mm_sub_ps(_mm_setzero_ps(), yyZZ), xzWY), xyWZ);
    return _mm_add_ps(_mm_add_ps(direction, direction), _mm_set_ss(1.0f));
}

__m128 flatDirection(__m128 v)
{
    const auto flat = _mm_mul_ps(v, _mm_setr_ps(1, 0, 1, 0));
    return UnkV_NormalizeOr(flat, UnkV_Dot3(flat, flat), _mm_setr_ps(0, 0, 1, 0));
}

// [I] The two stumble selectors share the same six animations and four
// distances. The last two animations are the random fallback pair.
struct StumbleArgs {
    StringId32 object;
    I32 direction;
    StringId32 anims[6];
    float distances[4];

    explicit StumbleArgs(ScriptArgIterator& args)
    {
        object = args.NextStringId(g_1520710, g_1520714);
        direction = args.sub_08119f0(0, g_1520714);
        for (auto& anim : anims)
            anim = args.NextStringId(g_1520710, g_1520714);
        for (auto& distance : distances)
            distance = args.NextFloat(0.0f, g_1520714);
    }

    StringId32 fallback() const
    {
        return sub_0c6f700() < 0.5f ? anims[4] : anims[5];
    }

    StringId32 choose(NdGameObject* actor, BoundFrame* space) const
    {
        auto& frame = actor->m_boundFrame;
        const auto forward = flatDirection(forwardVector(frame.GetLocatorWs().m_rot.m));
        const auto rotation = frame.GetLocatorWs().m_rot.m;
        __m128 axis;
        if (space) {
            auto basis = space->GetLocatorWs();
            if (U32(direction) <= 3)
                basis = space->GetLocatorWs();
            axis = direction == 2 || direction == 3 ? rightVector(basis.m_rot.m) : forwardVector(basis.m_rot.m);
            if (direction == 1 || direction == 3)
                axis = _mm_sub_ps(_mm_setzero_ps(), axis);
        } else {
            switch (direction) {
            case 1: axis = _mm_setr_ps(0, 0, -1, 0); break;
            case 2: axis = _mm_set_ss(1.0f); break;
            case 3: axis = _mm_set_ss(-1.0f); break;
            default: axis = _mm_setr_ps(0, 0, 1, 0); break;
            }
        }

        const float front = _mm_cvtss_f32(UnkV_Dot3(forward, axis));
        unsigned index;
        if (front > 0.707f) {
            index = 0;
        } else if (front < -0.707f) {
            index = 1;
        } else {
            const float side = _mm_cvtss_f32(UnkV_Dot3(flatDirection(rightVector(rotation)), axis));
            if (side < -0.707f)
                index = 2;
            else if (side > 0.707f)
                index = 3;
            else
                return fallback();
        }
        const auto q = frame.GetLocatorWs().m_rot.m;
        auto move = index < 2 ? forwardVector(q) : rightVector(q);
        if (index == 1 || index == 2)
            move = _mm_sub_ps(_mm_setzero_ps(), move);
        const auto dir = flatDirection(move);
        if (!anims[index])
            return fallback();

        // Sweep outwards, then check the ground at the end of that sweep.
        const auto pos = frame.GetLocatorWs().m_pos.m;
        Unk_SimpleProbe probes[2]{};
        for (auto& probe : probes) {
            probe.m_result.m_normal.m = _mm_setzero_ps();
            probe.m_result.m_t = -1.0f;
            probe.m_radius = 0.5f;
        }
        probes[0].m_start.m = _mm_add_ps(pos, _mm_setr_ps(0, 1.5f, 0, 1.5f));
        probes[0].m_dir.m = _mm_mul_ps(_mm_set1_ps(distances[index]), dir);
        probes[1].m_start.m = _mm_add_ps(probes[0].m_dir.m, probes[0].m_start.m);
        probes[1].m_dir.m = _mm_setr_ps(0, -2, 0, -2);
        sub_0923d00("", 0, "");
        Unk_ProbeFilter28 filter{};
        filter.m_layers = 0x1000fa;
        filter.field_10 = actor->m_pHandle;
        filter.field_18 = actor->field_8c;
        _SimpleProbeBatched(probes, &filter, 2, 0, 0);
        const auto& ground = probes[1].m_result;
        if (probes[0].m_fraction >= 0.0f || !(probes[1].m_fraction >= 0.0f) ||
            !(_mm_cvtss_f32(UnkV_Splat1(ground.m_normal.m)) >= 0.707f) || (ground.m_surface & 0x200000))
            return fallback();
        return anims[index];
    }
};
} // namespace

// $script::get-player-id
// @func 0x00523040
Unk_ScriptValue sub_0523040(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    Character* player = sub_0042ee0(&args, 0, g_1520714);
    return Unk_SV(player ? player->field_a8 : 0);
}

// $script::player-in-combat?
// @func 0x00523350
Unk_ScriptValue sub_0523350(int, Unk_ScriptValue*, const void*)
{
    return Unk_SV(sub_0649970() == 3);
}

// $script::set-tension-mode
// @func 0x00523370
Unk_ScriptValue sub_0523370(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    sub_0649d20(args.sub_0811a10(1, g_1520714), true);
    return Unk_SV(0);
}

// $script::get-tension-mode
// @func 0x005233d0
Unk_ScriptValue sub_05233d0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 0);
    return Unk_SV(uint32_t(sub_0649970()));
}

// $script::player-has-snuck-away?
// @func 0x005234a0
Unk_ScriptValue sub_05234a0(int, Unk_ScriptValue*, const void*)
{
    Unk_NpcManagerAccess access;
    for (U32 i = 0; i < access.m_pMgr->m_numNpc; ++i) {
        auto* npc = reinterpret_cast<Character*>(sub_00c9250(access.m_pMgr, i));
        if (!npc || invokeSlot<bool>(npc, 0x6c0))
            continue;
        auto* target = sub_009c740(npc);
        if (target && sub_020ec50(target))
            return Unk_SV(1);
    }
    return Unk_SV(0);
}

// $script::fall-to-death
// @func 0x00523580
Unk_ScriptValue sub_0523580(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    const bool flag = args.sub_08119d0(false, g_1520714);
    const StringId32 id = args.NextStringId(g_1520710, g_1520714);
    Character* player = sub_0042ee0(&args, 0, g_1520714);
    sendMessage(player, 0x9c136239, BoxedParam(flag), BoxedParam(id));
    return Unk_SV(0);
}

// $script::disable-fall-to-death
// @func 0x005236b0
Unk_ScriptValue sub_05236b0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    const float time = args.NextFloat(0.0f, g_1520714);
    Character* player = sub_0042ee0(&args, 0, g_1520714);
    sendMessage(player, 0x83d18bf4, BoxedParam(time));
    return Unk_SV(0);
}

// $script::player-in-state?
// @func 0x005238a0
Unk_ScriptValue sub_05238a0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    const StringId32 id = args.NextStringId(g_1520710, g_1520714);
    if (id) {
        Process* player = sub_04ab0c0(0);
        BoxedResult response;
        sendMessage(response, player, 0x27807427, BoxedParam(id));
        if (response.m_type == 1) {
            // The response byte is read as a bool twice (reloaded after the log call).
            sub_0776450(&g_1642b90, 3, "player-in-state? %s",
                        *reinterpret_cast<bool*>(&response.m_value) ? "#t" : "#f");
            return Unk_SV(*reinterpret_cast<bool*>(&response.m_value));
        }
    }
    return Unk_SV(0);
}

// $script::player-in-cover?
// @func 0x00523a40
Unk_ScriptValue sub_0523a40(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 0);
    Character* player = sub_0042ee0(&args, 0, g_1520714);
    if (player && sub_0a7f240(player) == 0x48c615d8)
        return Unk_SV(1);
    return Unk_SV(0);
}

// $script::disable-edge-grab
// @func 0x00523ab0
Unk_ScriptValue sub_0523ab0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    const float time = args.NextFloat(0.0f, g_1520714) + float(g_156a480->field_58) / 300.0f;
    Character* player = sub_0042ee0(&args, 0, g_1520714);
    sendMessage(player, 0xa54dbfb5, BoxedParam(time));
    return Unk_SV(0);
}

// $script::player-force-edge-fall
// @func 0x00523be0
Unk_ScriptValue sub_0523be0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 0);
    Character* player = sub_0042ee0(&args, 0, g_1520714);
    if (player && sub_0a7f180(player, 0xd69dcc37))
        invokeSlot<void>(player, 0xa60);
    return Unk_SV(0);
}

// $script::is-move-mode-relaxed?
// @func 0x00523c60
Unk_ScriptValue sub_0523c60(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 0);
    Character* player = sub_0042ee0(&args, 0, g_1520714);
    if (player) {
        const uint32_t mode = sub_0472b50(moveMode(player));
        if (mode == 0xb5ed2dac || mode == 0xe944aa9f || mode == 0x25a767cf)
            return Unk_SV(1);
    }
    return Unk_SV(0);
}

// $script::set-move-mode
// @func 0x00523ce0
Unk_ScriptValue sub_0523ce0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    const StringId32 id = args.NextStringId(g_1520710, g_1520714);
    Character* player = sub_0042ee0(&args, 0, g_1520714);
    if (!player || !sub_0a7dd80(player))
        return Unk_SV(0);
    if (!validMoveMode(player, id)) {
        args.sub_08118f0("set-move-mode: %s not found!", "");
        return Unk_SV(0);
    }
    auto* mode = moveMode(player);
    sub_0474190(mode, id);
    sub_0474230(mode, id);
    sub_0474410(mode, id);
    sub_0474370(mode, id);
    return Unk_SV(0);
}

// DcSetWalkType
// @func 0x00523e30
Unk_ScriptValue sub_0523e30(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    const StringId32 id = args.NextStringId(g_1520710, g_1520714);
    Character* player = sub_0042ee0(&args, 0, g_1520714);
    if (!player || !sub_0a7dd80(player))
        return Unk_SV(0);
    RECON_ASSERT(validMoveMode(player, id), "IsValidMoveMode(pPlayer, walkMode)",
                 PLAYER_SCRIPT_FILE, "DcSetWalkType", 384);
    auto* mode = moveMode(player);
    sub_0474230(mode, id);
    sub_0474370(mode, id);
    return Unk_SV(0);
}

// DcSetRunType
// @func 0x00523f80
Unk_ScriptValue sub_0523f80(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    const StringId32 id = args.NextStringId(g_1520710, g_1520714);
    Character* player = sub_0042ee0(&args, 0, g_1520714);
    if (!player || !sub_0a7dd80(player))
        return Unk_SV(0);
    RECON_ASSERT(validMoveMode(player, id), "IsValidMoveMode(pPlayer, runMode)",
                 PLAYER_SCRIPT_FILE, "DcSetRunType", 402);
    auto* mode = moveMode(player);
    sub_0474190(mode, id);
    sub_0474410(mode, id);
    return Unk_SV(0);
}

// $script::set-walk-relaxed-type
// @func 0x005240d0
Unk_ScriptValue sub_05240d0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    const StringId32 id = args.NextStringId(g_1520710, g_1520714);
    Character* player = sub_0042ee0(&args, 0, g_1520714);
    return ScriptSetMoveModeCommon(id, player, reinterpret_cast<uintptr_t>(&sub_0474230));
}

// The third argument is the first word of an Itanium member pointer.
// [V] Direct targets are even. Odd values encode the vtable byte offset plus one.
// @func 0x00524160
Unk_ScriptValue ScriptSetMoveModeCommon(StringId32 id, Character* player, uintptr_t target)
{
    if (!player || !sub_0a7dd80(player))
        return Unk_SV(0);

    auto& ref = field<Unk_ScriptPointer>(player, 0x2658);
    void* table = Unk_ScriptPointerGet(&ref);
    // The original dereferences the resolved pointer even if the ID was zero.
    const int32_t count = field<int32_t>(table, 8);
    int32_t i = 0;
    for (; i < count; ++i) {
        if (field<StringId32>(field<void*>(table, 0), size_t(i) * 0xe0 + 0x38) == id)
            break;
    }
    if (i >= count)
        RECON_ASSERT_FAIL("IsValidMoveMode(pPlayer, id)", PLAYER_SCRIPT_FILE,
                          "ScriptSetMoveModeCommon", "", 418);

    auto* mode = moveMode(player);
    using Setter = void (*)(Unk_PlayerMoveMode*, U32);
    Setter setter = (target & 1) ? field<Setter>(field<void*>(mode, 0), target - 1)
                                 : reinterpret_cast<Setter>(target);
    setter(mode, id);
    return Unk_SV(0);
}

// $script::set-run-relaxed-type
// @func 0x00524250
Unk_ScriptValue sub_0524250(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    const StringId32 id = args.NextStringId(g_1520710, g_1520714);
    Character* player = sub_0042ee0(&args, 0, g_1520714);
    return ScriptSetMoveModeCommon(id, player, reinterpret_cast<uintptr_t>(&sub_0474190));
}

// $script::set-sprint-relaxed-type
// @func 0x005242e0
Unk_ScriptValue sub_05242e0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    const StringId32 id = args.NextStringId(g_1520710, g_1520714);
    Character* player = sub_0042ee0(&args, 0, g_1520714);
    return ScriptSetMoveModeCommon(id, player, reinterpret_cast<uintptr_t>(&sub_04742d0));
}

// $script::set-walk-uneasy-type
// @func 0x00524370
Unk_ScriptValue sub_0524370(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    const StringId32 id = args.NextStringId(g_1520710, g_1520714);
    Character* player = sub_0042ee0(&args, 0, g_1520714);
    return ScriptSetMoveModeCommon(id, player, reinterpret_cast<uintptr_t>(&sub_0474730));
}

// $script::set-run-uneasy-type
// @func 0x00524400
Unk_ScriptValue sub_0524400(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    const StringId32 id = args.NextStringId(g_1520710, g_1520714);
    Character* player = sub_0042ee0(&args, 0, g_1520714);
    return ScriptSetMoveModeCommon(id, player, reinterpret_cast<uintptr_t>(&sub_04747d0));
}

// $script::set-sprint-tense-type
// @func 0x00524490
Unk_ScriptValue sub_0524490(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    const StringId32 id = args.NextStringId(g_1520710, g_1520714);
    Character* player = sub_0042ee0(&args, 0, g_1520714);
    return ScriptSetMoveModeCommon(id, player, reinterpret_cast<uintptr_t>(&sub_04744b0));
}

// $script::set-super-sprint-tense-type
// @func 0x00524520
Unk_ScriptValue sub_0524520(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    const StringId32 id = args.NextStringId(g_1520710, g_1520714);
    Character* player = sub_0042ee0(&args, 0, g_1520714);
    return ScriptSetMoveModeCommon(id, player, reinterpret_cast<uintptr_t>(&sub_0474550));
}

// $script::set-crouch-walk-type
// @func 0x005245b0
Unk_ScriptValue sub_05245b0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    const StringId32 id = args.NextStringId(g_1520710, g_1520714);
    Character* player = sub_0042ee0(&args, 0, g_1520714);
    return ScriptSetMoveModeCommon(id, player, reinterpret_cast<uintptr_t>(&sub_0474870));
}

// $script::set-crouch-sprint-type
// @func 0x00524640
Unk_ScriptValue sub_0524640(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    const StringId32 id = args.NextStringId(g_1520710, g_1520714);
    Character* player = sub_0042ee0(&args, 0, g_1520714);
    return ScriptSetMoveModeCommon(id, player, reinterpret_cast<uintptr_t>(&sub_0474910));
}

// $script::set-run-tense-type
// @func 0x005246d0
Unk_ScriptValue sub_05246d0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    const StringId32 id = args.NextStringId(g_1520710, g_1520714);
    Character* player = sub_0042ee0(&args, 0, g_1520714);
    ScriptSetMoveModeCommon(id, player, reinterpret_cast<uintptr_t>(&sub_04745f0));
    return ScriptSetMoveModeCommon(id, player, reinterpret_cast<uintptr_t>(&sub_0474410));
}

// $script::set-walk-tense-type
// @func 0x00524770
Unk_ScriptValue sub_0524770(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    const StringId32 id = args.NextStringId(g_1520710, g_1520714);
    Character* player = sub_0042ee0(&args, 0, g_1520714);
    ScriptSetMoveModeCommon(id, player, reinterpret_cast<uintptr_t>(&sub_0474370));
    return ScriptSetMoveModeCommon(id, player, reinterpret_cast<uintptr_t>(&sub_0474690));
}

// $script::force-distance-stop
// @func 0x00524880
Unk_ScriptValue sub_0524880(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 0);
    uint8_t* setting = g_15f5110 + 0x9c;
    const uint8_t initial = 0;
    sub_0bcb980(setting, &initial);
    const uint8_t value = 1;
    const int32_t duration = 0;
    sub_0bca420(0x4d95edb1, setting, &value, 100, &duration, 1.0f);
    return Unk_SV(0);
}

// $script::allow-back-jump-anywhere
// @func 0x00524910
Unk_ScriptValue sub_0524910(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 0);
    uint8_t* setting = g_15f5110 + 0x53;
    const uint8_t initial = 0;
    sub_0bcb980(setting, &initial);
    const uint8_t value = 1;
    const int32_t duration = 0;
    sub_0bca420(0x4d95edb1, setting, &value, 100, &duration, 1.0f);
    return Unk_SV(0);
}

// $script::set-reverse-jump-enable
// @func 0x005249a0
Unk_ScriptValue sub_05249a0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    const uint8_t value = args.sub_08119d0(false, g_1520714);
    if (argc == 1) {
        const int32_t duration = 0;
        sub_0bca420(0xf7374238, g_15f5110 + 0xb5, &value, 100, &duration, 1.0f);
    }
    return Unk_SV(0);
}

// $script::get-player-platform
// @func 0x00524a30
Unk_ScriptValue sub_0524a30(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 0);
    Character* player = sub_0042ee0(&args, 0, g_1520714);
    Process* parent = player ? player->sub_07cdfc0() : nullptr;
    while (parent && sub_0a7a0e0(&g_1769bb0, parent) != 2)
        parent = static_cast<NdLocatableObject*>(parent)->sub_07cdfc0();
    if (!parent || sub_0a7a0e0(&g_1769bb0, parent) != 2)
        return Unk_SV(0);
    return Unk_SV(parent->field_a8);
}

// $script::player-force-jump-at
// @func 0x00524b00
Unk_ScriptValue sub_0524b00(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    auto* target = static_cast<Unk_Float3*>(args.sub_0811b90(g_1520710, g_1520714));
    Character* player = sub_0042ee0(&args, 0, g_1520714);
    if (player) {
        auto& frame = player->m_boundFrame;
        const auto loc = frame.GetLocatorWs();
        Unk_Vec4 dir;
        if (target) {
            const auto dest = _mm_setr_ps(target->x, target->y, target->z, target->y);
            const auto delta = _mm_blend_ps(_mm_sub_ps(dest, frame.GetLocatorWs().m_pos.m), _mm_setzero_ps(), 2);
            const auto forward = forwardVector(frame.GetLocatorWs().m_rot.m);
            dir.m = UnkV_NormalizeOr(delta, UnkV_Dot3(delta, delta), forward);
        } else {
            dir.m = forwardVector(loc.m_rot.m);
        }
        if (invokeSlot<bool>(field<void*>(player, 0x10c8), 0x30, &dir, 1.0f))
            invokeSlot<void>(player, 0xa48);
    }
    return Unk_SV(0);
}

// $script::player-climbing-up?
// @func 0x00524d60
Unk_ScriptValue sub_0524d60(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 0);
    Character* player = sub_0042ee0(&args, 0, g_1520714);
    if (!player)
        return Unk_SV(0);
    return Unk_SV(sub_04af020(player));
}

// $script::player-facing-position?
// @func 0x00524dd0
Unk_ScriptValue sub_0524dd0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    auto* target = static_cast<Unk_Float3*>(args.sub_0811b90(g_1520710, g_1520714));
    const float maxAngle = args.NextFloat(0.0f, g_1520714);
    Character* player = sub_0042ee0(&args, 0, g_1520714);
    if (!target || !player)
        return Unk_SV(0);
    auto& frame = player->m_boundFrame;
    const auto dest = _mm_setr_ps(target->x, target->y, target->z, target->y);
    const auto delta = _mm_blend_ps(_mm_sub_ps(dest, frame.GetLocatorWs().m_pos.m), _mm_setzero_ps(), 2);
    const auto dir = UnkV_NormalizeOr(delta, UnkV_Dot3P(delta, delta), _mm_setr_ps(0, 0, 1, 0));
    const auto forward = forwardVector(frame.GetLocatorWs().m_rot.m);
    const auto dot = _mm_max_ss(UnkV_Dot3(forward, dir), _mm_set_ss(-1.0f));
    const float angle = acosf(_mm_cvtss_f32(_mm_min_ss(dot, _mm_set_ss(1.0f)))) * 57.29578f;
    if (g_15f54b8) {
        sub_0c84610(2);
        sub_0c84640(maxAngle > angle ? "Is Facing\n" : "Is NOT Facing\n");
        sub_0c84610(2);
        sub_0c84640("current angle = %f, max angle = %f\n", angle, maxAngle);
        frame.GetLocatorWs();
        frame.GetLocatorWs();
    }
    return Unk_SV(maxAngle > angle);
}

// $script::set-player-invincible
// @func 0x005250b0
Unk_ScriptValue sub_05250b0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 0);
    const uint8_t value = 1;
    const int32_t duration = 0;
    sub_0bca420(0xa707046c, g_15f5110 + 0xb6, &value, 100, &duration, 1.0f);
    return Unk_SV(0);
}

// $script::no-hit-reactions-when-invincible
// @func 0x00525120
Unk_ScriptValue sub_0525120(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 0);
    uint8_t* setting = g_15f5110 + 0x72;
    const uint8_t initial = 0;
    sub_0bcb980(setting, &initial);
    const uint8_t value = 1;
    const int32_t duration = 0;
    sub_0bca420(0x5cbb48a8, setting, &value, 100, &duration, 1.0f);
    return Unk_SV(0);
}

// $script::player-invincible?
// @func 0x005251b0
Unk_ScriptValue sub_05251b0(int, Unk_ScriptValue*, const void*)
{
    return Unk_SV(g_15f5110[0x71] | g_15f5110[0xb6]);
}

// $script::kill-player
// @func 0x005252f0
Unk_ScriptValue sub_05252f0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 0);
    if (!sub_04ab0c0(0))
        return Unk_SV(0);
    sub_0776450(&g_1642b90, 1, "kill-player");
    sendMessage(sub_04ab0c0(0), 0xc8887624);
    return Unk_SV(1);
}

// $script::kill-player-no-anim-by-id
// @func 0x00525400
Unk_ScriptValue sub_0525400(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 4);
    Character* player = sub_0042de0(&args, g_1520710, g_1520714);
    const bool ragdoll = args.sub_08119d0(false, g_1520714);
    const bool deathCam = args.sub_08119d0(true, g_1520714);
    const float delay = args.NextFloat(0.06666667014360428f, g_1520714);
    if (!player)
        return Unk_SV(0);
    sub_0776450(&g_1642b90, 1, "kill-player-no-anim (ragdoll=%s, death-cam=%s, ragdoll-delay=%g)",
                ragdoll ? "#t" : "#f", deathCam ? "#t" : "#f", double(delay));
    sendMessage(player, 0x0797bfca, BoxedParam(ragdoll), BoxedParam(deathCam), BoxedParam(delay));
    return Unk_SV(1);
}

// $script::kill-player-no-anim
// @func 0x005255a0
Unk_ScriptValue sub_05255a0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 3);
    const bool ragdoll = args.sub_08119d0(false, g_1520714);
    const bool deathCam = args.sub_08119d0(true, g_1520714);
    const float delay = args.NextFloat(0.06666667014360428f, g_1520714);
    if (!sub_04ab0c0(0))
        return Unk_SV(0);
    sub_0776450(&g_1642b90, 1, "kill-player-no-anim (ragdoll=%s, death-cam=%s, ragdoll-delay=%g)",
                ragdoll ? "#t" : "#f", deathCam ? "#t" : "#f", double(delay));
    sendMessage(sub_04ab0c0(0), 0x0797bfca, BoxedParam(ragdoll), BoxedParam(deathCam), BoxedParam(delay));
    return Unk_SV(1);
}

// $script::player-go-ragdoll
// @func 0x00525740
Unk_ScriptValue sub_0525740(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 0);
    Character* player = sub_0042ee0(&args, 0, g_1520714);
    const auto handle = Unk_NetHandleOf(player);
    Unk_BoxedValue p0, p1, p2, p3, result;
    p0.m_type = 0; p1.m_type = 0; p2.m_type = 0; p3.m_type = 0;
    p0.m_value = 0; p1.m_value = 0; p2.m_value = 0; p3.m_value = 0;
    sub_0a71ca0(&result, nullptr, 0, 0x91f4ca21, handle.m_pRec, handle.m_id, &p0, &p1, &p2, &p3);
    return Unk_SV(0);
}

// $script::force-uboat-collision
// @func 0x00525a70
Unk_ScriptValue sub_0525a70(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 0);
    const uint8_t value = 1;
    const int32_t duration = 30;
    sub_0bca420(0x97e5fdab, g_15f5110 + 0xc0, &value, 100, &duration, 1.0f);
    return Unk_SV(0);
}

// $script::player-run-speed
// @func 0x00525ae0
Unk_ScriptValue sub_0525ae0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    const float speed = args.NextFloat(1.0f, g_1520714);
    const float time = args.NextFloat(0.0f, g_1520714);
    if (speed <= 0.0f)
        args.sub_08118f0("player-run-speed: negative or zero speed %g specified, setting speed to 1.0\n", double(speed));
    if (time < 0.0f)
        args.sub_08118f0("player-run-speed: negative time %g specified, setting time to 0.0\n", double(time));
    args.sub_08118f0("player-run-speed: THIS FUNCTION NO LONGER WORKS -- ask a programmer\n");
    return Unk_SV(0);
}

// $script::disable-dyno-jump-fail-looks
// @func 0x00525bc0
Unk_ScriptValue sub_0525bc0(int, Unk_ScriptValue*, const void*)
{
    const uint8_t value = 1;
    Process* owner = GetContextProcess();
    sub_0bc9f30(g_15f5110 + 0x108, &value, 100, owner, 1.0f);
    return Unk_SV(0);
}

// $script::enable-dyno-jump-fail-looks
// @func 0x00525c00
Unk_ScriptValue sub_0525c00(int, Unk_ScriptValue*, const void*)
{
    const uint8_t value = 0;
    Process* owner = GetContextProcess();
    sub_0bc9f30(g_15f5110 + 0x108, &value, 100, owner, 1.0f);
    return Unk_SV(0);
}

// $script::disable-force-ledge-drop
// @func 0x00525c40
Unk_ScriptValue sub_0525c40(int, Unk_ScriptValue*, const void*)
{
    const uint8_t value = 1;
    const int32_t duration = 0;
    sub_0bca420(0x2db094c7, g_15f5110 + 0x99, &value, 100, &duration, 1.0f);
    return Unk_SV(0);
}

// $script::set-cover-push-back-dist
// @func 0x00525c90
Unk_ScriptValue sub_0525c90(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    const float distance = args.NextFloat(0.0f, g_1520714);
    if (argc > 0) {
        const uint8_t enabled = 1;
        TimedDuration first;
        first.value = 0;
        sub_0bca420(0x4a6311f5, g_15f5110 + 0xc8, &enabled, 100, &first.value, 1.0f);
        TimedDuration second;
        second.value = 0;
        sub_0bca690(0xf80436e1, reinterpret_cast<float*>(g_15f5110 + 0xcc),
                    &distance, 100, &second.value, 1.0f);
    }
    return Unk_SV(0);
}

// $script::swim-enable
// @func 0x00525d60
Unk_ScriptValue sub_0525d60(int, Unk_ScriptValue*, const void*)
{
    sub_0478be0();
    return Unk_SV(0);
}

// $script::swim-disable
// @func 0x00525d70
Unk_ScriptValue sub_0525d70(int, Unk_ScriptValue*, const void*)
{
    sub_0478a60();
    return Unk_SV(0);
}

// $script::dive-enable
// @func 0x00525d80
Unk_ScriptValue sub_0525d80(int, Unk_ScriptValue*, const void*)
{
    sub_0478ee0();
    return Unk_SV(0);
}

// $script::dive-disable
// @func 0x00525d90
Unk_ScriptValue sub_0525d90(int, Unk_ScriptValue*, const void*)
{
    sub_0478d60();
    return Unk_SV(0);
}

// $script::swim-allow-stand-on-bottom
// @func 0x00525da0
Unk_ScriptValue sub_0525da0(int, Unk_ScriptValue*, const void*)
{
    const uint8_t value = 1;
    Process* owner = GetContextProcess();
    sub_0bc9f30(g_15f5110 + 0x6c, &value, 1, owner, 1.0f);
    return Unk_SV(0);
}

// $script::swim-disallow-stand-on-bottom
// @func 0x00525de0
Unk_ScriptValue sub_0525de0(int, Unk_ScriptValue*, const void*)
{
    sub_0bca9e0(g_15f5110 + 0x6c, GetContextProcess());
    return Unk_SV(0);
}

// $script::force-player-swim
// @func 0x00525e00
Unk_ScriptValue sub_0525e00(int, Unk_ScriptValue*, const void*)
{
    const uint8_t value = 1;
    const int32_t duration = 30;
    sub_0bca420(0xfa72a080, g_15f5110 + 0xd0, &value, 100, &duration, 1.0f);
    return Unk_SV(0);
}

// $script::player-swimming?
// @func 0x00525e50
Unk_ScriptValue sub_0525e50(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    Character* player = sub_0042ee0(&args, 0, g_1520714);
    if (!player)
        return Unk_SV(0);
    return Unk_SV(invokeSlot<bool>(field<void*>(player, 0x1138), 0x68));
}

// $script::player-diving?
// @func 0x00525ec0
Unk_ScriptValue sub_0525ec0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    Character* player = sub_0042ee0(&args, 0, g_1520714);
    if (!player)
        return Unk_SV(0);
    return Unk_SV(invokeSlot<bool>(field<void*>(player, 0x1138), 0x230));
}

// $script::player-water-over-head?
// @func 0x00525f30
Unk_ScriptValue sub_0525f30(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    const float threshold = args.NextFloat(3.4028234663852886e+38f, g_1520714);
    Character* player = sub_0042ee0(&args, 0, g_1520714);
    if (!player)
        return Unk_SV(0);
    return Unk_SV(invokeSlot<bool>(field<void*>(player, 0x1138), 0x68) &&
                  invokeSlot<bool>(field<void*>(player, 0x1138), 0xc8, threshold));
}

// $script::player-swim-carry
// @func 0x00525fe0
Unk_ScriptValue sub_0525fe0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    Process* player = sub_049c950(args.sub_0812670(g_1520710, g_1520714));
    if (player) {
        auto* object = sub_07dbfd0(args.sub_0812670(g_1520710, g_1520714));
        if (object && (invokeSlot<bool>(field<void*>(player, 0x1138), 0x68) ||
                       sub_0a7f180(player, 0x25d76468)))
            invokeSlot<void>(field<void*>(player, 0x1138), 0x2b0, object);
    }
    return Unk_SV(0);
}

// $script::player-swim-flow
// @func 0x005260b0
Unk_ScriptValue sub_05260b0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 3);
    Process* player = sub_049c950(args.sub_0812670(g_1520710, g_1520714));
    if (player) {
        const uint32_t id = args.sub_0811a90(0, g_1520714);
        if (id) {
            const float amount = args.NextFloat(0.0f, g_1520714);
            invokeSlot<void>(field<void*>(player, 0x1138), 0x2c8, id, amount);
        }
    }
    return Unk_SV(0);
}

// $script::get-player-breath-level
// @func 0x00526160
Unk_ScriptValue sub_0526160(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    Process* player = sub_049c950(args.sub_0812670(g_1520710, g_1520714));
    if (!player)
        return Unk_SV(0);
    return Unk_SVFloat(invokeSlot<float>(field<void*>(player, 0x1138), 0x2d8));
}

// $script::set-player-breath-level
// @func 0x005261e0
Unk_ScriptValue sub_05261e0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    Process* player = sub_049c950(args.sub_0812670(g_1520710, g_1520714));
    if (player) {
        const float value = args.NextFloat(0.0f, g_1520714);
        invokeSlot<void>(field<void*>(player, 0x1138), 0x2e0, value);
    }
    return Unk_SV(0);
}

// $script::set-player-breath-settings-id
// @func 0x00526270
Unk_ScriptValue sub_0526270(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    Process* player = sub_049c950(args.sub_0812670(g_1520710, g_1520714));
    if (player) {
        const uint32_t value = args.sub_0811a90(0, g_1520714);
        invokeSlot<void>(field<void*>(player, 0x1138), 0x2e8, value);
    }
    return Unk_SV(0);
}

// $script::player-set-max-swim-depth
// @func 0x00526300
Unk_ScriptValue sub_0526300(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    const float depth = args.NextFloat(0.0f, g_1520714);
    const float time = args.NextFloat(0.0f, g_1520714);
    auto* setting = reinterpret_cast<float*>(g_1524a48 + 8);
    const float initial = 10.0f;
    sub_0bcbaa0(setting, &initial);
    TimedDuration duration;
    duration.value = int32_t(time * 300.0f);
    sub_0bca690(0x1f0e45cc, setting, &depth, 100, &duration.value, 1.0f);
    return Unk_SV(0);
}

// $script::set-player-scripted-crouch-mode
// @func 0x005263d0
Unk_ScriptValue sub_05263d0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    const int32_t value = int32_t(args.sub_0811a10(2, g_1520714));
    const int32_t duration = 30;
    sub_0bca5c0(0xe148f705, reinterpret_cast<int32_t*>(g_15f5110 + 0xd4), &value, 100, &duration, 1.0f);
    return Unk_SV(0);
}

// $script::is-player-crouched?
// @func 0x00526460
Unk_ScriptValue sub_0526460(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    Process* player = sub_049c950(args.sub_0812670(g_1647b94, g_1520714));
    if (!player)
        return Unk_SV(0);
    return Unk_SV(sub_0473060(moveMode(player)));
}

// $script::create-belt-attachment
// @func 0x00526540
Unk_ScriptValue sub_0526540(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    struct AttachmentArgs {
        const char* name;
        const char* joint;
        const Locator* loc;
    };
    // [I] Spawn data referenced by the attachable object's process.
    struct SpawnData {
        Locator base, offset;
        Unk_ProcessHandle parent;
        StringId32 name, field_54, joint;
        U8 flags[9];
        U8 slot;
        U8 pad[2];
        Unk_ProcessHandle other;
    };
    static_assert(offsetof(SpawnData, slot) == 0x65, "attachment slot");
    const StringId32 id = args.NextStringId(g_1520710, g_1520714);
    auto* input = static_cast<AttachmentArgs*>(args.sub_0811b90(g_1520710, g_1520714));
    Character* player = sub_0042ee0(&args, 0, g_1520714);
    if (!id || !input)
        return Unk_SV(0);
    SpawnData data{};
    data.base.m_pos.m = data.offset.m_pos.m = _mm_setzero_ps();
    data.base.m_rot.m = data.offset.m_rot.m = _mm_setr_ps(0, 0, 0, 1);
    data.slot = g_115ae20.m_value;
    if (player)
        data.parent = {player->m_pHandle, player->field_8c};
    auto* rec = data.parent.m_pRec;
    if (!rec || !data.parent.m_id || !rec->m_pProcess || rec->m_pProcess->field_8c != data.parent.m_id) {
        args.sub_08118f0("create-belt-attachment could not find player\n");
        return Unk_SV(0);
    }
    data.name = StringToStringId(input->name, true);
    data.joint = StringToStringId(input->joint, true);
    data.offset = *input->loc;
    Process* object = sub_07d3b10(&data, 0xa8a1056);
    Unk_ProcessHandle handle{};
    if (object) {
        sub_0a802f0(object, id);
        handle = {object->m_pHandle, object->field_8c};
    } else {
        args.sub_08118f0("create-belt-attachment: could not spawn the attachable.\n");
    }
    auto* playerRec = player->m_pHandle;
    const U32 pid = player->field_8c;
    ScriptMessage message;
    sub_0becb20(Unk_AsBoxed(&message.params[0]), handle);
    sub_0a71ca0(&message.result, nullptr, 0, 0x9f804fb1, playerRec, pid, &message.params[0],
                &message.params[1], &message.params[2], &message.params[3]);
    return Unk_SV(0);
}

// $script::player-pushing-object?
// @func 0x00526830
Unk_ScriptValue sub_0526830(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    Process* object = args.sub_0812670(g_1520710, g_1520714);
    Character* player = sub_0042ee0(&args, 0, g_1520714);
    if (!object)
        return Unk_SV(0);
    if (!player) {
        args.sub_08118f0("player-pushing-object? - player not found\n");
        return Unk_SV(0);
    }
    Process* current = invokeSlot<Process*>(field<void*>(player, 0x11a8), 0x80);
    return Unk_SV(current && object == current);
}

// $script::player-climb-up
// @func 0x005268f0
Unk_ScriptValue sub_05268f0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 0);
    return Unk_SV(0);
}

// $script::player-hanging-near-spawner?
// @func 0x00526930
Unk_ScriptValue sub_0526930(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    auto* spawner = args.sub_0812490(g_1520710, g_1520714);
    const float radius = args.NextFloat(0.5f, g_1520714);
    Character* player = sub_0042ee0(&args, 0, g_1520714);
    if (!spawner || !player || !sub_0a7f180(player, 0xd69dcc37))
        return Unk_SV(0);
    const __m128 origin = sub_044cfb0(player)->GetLocatorWs().m_pos.m;
    const auto b = sub_0795d20(spawner);
    const __m128 delta = _mm_sub_ps(b.m_pos.m, origin);
    const __m128 square = UnkV_Dot3P(delta, delta);
    return Unk_SV(radius > maskedLength(square, UnkV_RsqrtNR(square)));
}

// $script::player-get-closest-edge-bound-frame
// @func 0x00526ab0
Unk_ScriptValue sub_0526ab0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 0);
    Character* player = sub_0042ee0(&args, 0, g_1520714);
    if (!player) {
        args.sub_08118f0("player-get-closest-edge-bound-frame: Can't find player.\n");
        return Unk_SV(0);
    }
    Locator joint = GetPlayerJointLocator(player, 0x658ac43c);
    BoundFrame frame;
    Unk_FeatureEdgeHit hit{{nullptr, nullptr}};
    Unk_Vec4 up(_mm_setr_ps(0, 1, 0, 0));
    bool found = sub_0496650(field<void*>(player, 0x1e08), &joint.m_pos, &frame, &hit, nullptr, &up, 1.5f);
    if (!found) {
        joint = GetPlayerJointLocator(player, 0x57f325c7);
        Unk_Vec4 secondUp(_mm_setr_ps(0, 1, 0, 0));
        found = sub_0496650(field<void*>(player, 0x1e08), &joint.m_pos, &frame, &hit, nullptr, &secondUp, 0.5f);
    }
    if (found) {
        Unk_AllocContext context = {11};
        auto* result = new (sub_0c81270(0x60, &context, 16)) BoundFrame(frame);
        if (result)
            return Unk_SVPtr(result);
        args.sub_08118f0("player-get-closest-edge-bound-frame: Out of memory finding edge locator.\n");
    }
    args.sub_08118f0("player-get-closest-edge-bound-frame: Can't find edge locator.\n");
    return Unk_SV(0);
}

// $script::player-disable-jump-from-edge
// @func 0x00526ca0
Unk_ScriptValue sub_0526ca0(int, Unk_ScriptValue*, const void*)
{
    const uint8_t value = 1;
    const int32_t duration = 0;
    sub_0bca420(0x788f222d, g_15f5110 + 0x4d, &value, 100, &duration, 1.0f);
    return Unk_SV(0);
}

// $script::player-force-shorter-jumps
// @func 0x00526cf0
Unk_ScriptValue sub_0526cf0(int, Unk_ScriptValue*, const void*)
{
    const float value = 0.9f;
    const int32_t duration = 0;
    sub_0bca690(0x4d95edb1, reinterpret_cast<float*>(g_15f5110 + 0x12c), &value, 100, &duration, 1.0f);
    return Unk_SV(0);
}

// $script::player-disable-flat-jump
// @func 0x00526d40
Unk_ScriptValue sub_0526d40(int, Unk_ScriptValue*, const void*)
{
    const uint8_t value = 1;
    const int32_t duration = 0;
    sub_0bca420(0x8f89203b, g_15f5110 + 0x11e, &value, 100, &duration, 1.0f);
    return Unk_SV(0);
}

// $script::player-force-hard-land
// @func 0x00526d90
Unk_ScriptValue sub_0526d90(int, Unk_ScriptValue*, const void*)
{
    const uint8_t value = 1;
    const int32_t duration = 0;
    sub_0bca420(0x4d95edb1, g_15f5110 + 0x129, &value, 100, &duration, 1.0f);
    return Unk_SV(0);
}

// $script::player-disable-cover
// @func 0x00526de0
Unk_ScriptValue sub_0526de0(int, Unk_ScriptValue*, const void*)
{
    const uint8_t value = 1;
    const int32_t duration = 0;
    sub_0bca420(0x4d95edb1, g_15f5110 + 0x120, &value, 100, &duration, 1.0f);
    return Unk_SV(0);
}

// $script::player-disable-ledge-grab
// @func 0x00526e30
Unk_ScriptValue sub_0526e30(int, Unk_ScriptValue*, const void*)
{
    const uint8_t value = 1;
    const int32_t duration = 0;
    sub_0bca420(0x4d95edb1, g_15f5110 + 0x128, &value, 100, &duration, 1.0f);
    return Unk_SV(0);
}

// $script::disable-vault-to-edge
// @func 0x00526e80
Unk_ScriptValue sub_0526e80(int, Unk_ScriptValue*, const void*)
{
    const uint8_t value = 1;
    const int32_t duration = 0;
    sub_0bca420(0xeb1480fe, g_15f5110 + 0xd8, &value, 100, &duration, 1.0f);
    return Unk_SV(0);
}

// $script::player-disable-controls
// @func 0x00526ed0
Unk_ScriptValue sub_0526ed0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 0);
    args.sub_08118f0("player-disable-controls: deprecated, use joypad-disable-commands\n");
    return Unk_SV(0);
}

// $script::player-disable-controls-explicit
// @func 0x00526f20
Unk_ScriptValue sub_0526f20(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 0);
    args.sub_08118f0("player-disable-controls-explicit: deprecated, use joypad-disable-commands\n");
    return Unk_SV(0);
}

// $script::player-disable-no-target-jumps
// @func 0x00526f70
Unk_ScriptValue sub_0526f70(int, Unk_ScriptValue*, const void*)
{
    const uint8_t value = 1;
    const int32_t duration = 0;
    sub_0bca420(0x61a2b8a6, g_15f5110 + 0x45, &value, 100, &duration, 1.0f);
    return Unk_SV(0);
}

// $script::player-enable-orient-to-edge-mode
// @func 0x00526fc0
Unk_ScriptValue sub_0526fc0(int, Unk_ScriptValue*, const void*)
{
    const int32_t value = 1;
    const int32_t duration = 0;
    sub_0bca5c0(0xf4f2c4ad, reinterpret_cast<int32_t*>(g_15f5110 + 0x110), &value, 100, &duration, 1.0f);
    return Unk_SV(0);
}

// $script::player-enable-orient-to-edge-vent-mode
// @func 0x00527010
Unk_ScriptValue sub_0527010(int, Unk_ScriptValue*, const void*)
{
    const int32_t value = 2;
    const int32_t duration = 0;
    sub_0bca5c0(0xf4f2c4ad, reinterpret_cast<int32_t*>(g_15f5110 + 0x110), &value, 100, &duration, 1.0f);
    return Unk_SV(0);
}

// $script::player-disable-auto-stand-up
// @func 0x00527060
Unk_ScriptValue sub_0527060(int, Unk_ScriptValue*, const void*)
{
    const uint8_t value = 0;
    const int32_t duration = 0;
    sub_0bca420(0x7d2995c3, g_15f5110 + 0x114, &value, 100, &duration, 1.0f);
    return Unk_SV(0);
}

// $script::player-enable-move-tracker
// @func 0x005270b0
Unk_ScriptValue sub_05270b0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    if (argc >= 2) {
        const float a = args.NextFloat(0.0f, g_1520714);
        const float b = args.NextFloat(0.0f, g_1520714);
        if (Character* player = sub_0042ee0(&args, 0, g_1520714))
            sub_04ad6b0(player, a, b);
    }
    return Unk_SV(0);
}

// $script::disable-player-cover-exit
// @func 0x00527170
Unk_ScriptValue sub_0527170(int, Unk_ScriptValue*, const void*)
{
    uint8_t* setting = g_15f5110 + 0x13c;
    const uint8_t initial = 0;
    sub_0bcb980(setting, &initial);
    const uint8_t value = 1;
    const int32_t duration = 0;
    sub_0bca420(0x4d95edb1, setting, &value, 100, &duration, 1.0f);
    return Unk_SV(0);
}

// $script::player-set-teaching-combo-mode
// @func 0x005271d0
Unk_ScriptValue sub_05271d0(int, Unk_ScriptValue*, const void*)
{
    uint8_t* setting = g_15f5110 + 0x1b1;
    const uint8_t initial = 0;
    sub_0bcb980(setting, &initial);
    const uint8_t value = 1;
    const int32_t duration = 0;
    sub_0bca420(0xdb281d27, setting, &value, 100, &duration, 1.0f);
    return Unk_SV(0);
}

// $script::player-force-combo-medium-tutorial
// @func 0x00527230
Unk_ScriptValue sub_0527230(int, Unk_ScriptValue*, const void*)
{
    uint8_t* setting = g_15f5110 + 0x1af;
    const uint8_t initial = 0;
    sub_0bcb980(setting, &initial);
    const uint8_t value = 1;
    const int32_t duration = 0;
    sub_0bca420(0x3fe98b6f, setting, &value, 100, &duration, 1.0f);
    return Unk_SV(0);
}

// $script::player-force-combo-light-tutorial
// @func 0x00527290
Unk_ScriptValue sub_0527290(int, Unk_ScriptValue*, const void*)
{
    uint8_t* setting = g_15f5110 + 0x1b0;
    const uint8_t initial = 0;
    sub_0bcb980(setting, &initial);
    const uint8_t value = 1;
    const int32_t duration = 0;
    sub_0bca420(0x892ffa1, setting, &value, 100, &duration, 1.0f);
    return Unk_SV(0);
}

// $script::player-force-fight-finisher
// @func 0x00527460
Unk_ScriptValue sub_0527460(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    int32_t* setting = reinterpret_cast<int32_t*>(g_15f5110 + 0x1b4);
    const int32_t initial = -1;
    sub_0bcb9e0(setting, &initial);
    const int32_t value = args.sub_08119f0(-1, g_1520714);
    TimedDuration duration;
    duration.value = 0;
    sub_0bca4f0(0x2d1d9544, setting, &value, 100, &duration.value, 1.0f);
    return Unk_SV(0);
}

// $script::player-force-num-punches
// @func 0x00527510
Unk_ScriptValue sub_0527510(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    int32_t* setting = reinterpret_cast<int32_t*>(g_15f5110 + 0x1b8);
    const int32_t initial = -1;
    sub_0bcb9e0(setting, &initial);
    const int32_t value = args.sub_08119f0(-1, g_1520714);
    TimedDuration duration;
    duration.value = 0;
    sub_0bca4f0(0x39c8ba14, setting, &value, 100, &duration.value, 1.0f);
    return Unk_SV(0);
}

// $script::player-set-prone-mode
// @func 0x005275c0
Unk_ScriptValue sub_05275c0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    const StringId32 id = args.NextStringId(g_1520710, g_1520714);
    Character* player = sub_0042ee0(&args, 0, g_1520714);
    if (id && player) {
        field<StringId32>(player, 0x1bb0) = id;
        auto* settings = static_cast<const char**>(LookupPointerOrDefault(id, nullptr));
        if (!settings) {
            args.sub_08118f0("player-set-prone-mode: Can't find prone settings: %s.\n", "");
        } else {
            const U32 overlayId = sub_04b0070("prone", *settings);
            auto* overlay = static_cast<Unk_DcAnimOverlaySet*>(LookupPointerOrDefault(overlayId, nullptr));
            if (overlay)
                field<Unk_AnimOverlays*>(sub_07dcc00(player), 0x48)->SetOverlaySet(overlay, false);
            else
                args.sub_08118f0("player-set-prone-mode: Can't find prone overlay: %s.\n", *settings);
        }
    }
    return Unk_SV(0);
}

// $script::player-push-forward-speed
// @func 0x005276b0
Unk_ScriptValue sub_05276b0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    const float previous = args.NextFloat(0.0f, g_1520714);
    Character* player = sub_0042ee0(&args, 0, g_1520714);
    if (!player) {
        args.sub_08118f0("player-push-forward-speed: Can't find player\n");
        return Unk_SV(0);
    }
    const __m128 forward = forwardVector(field<BoundFrame>(player, 0xd0).GetLocatorWs().m_rot.m);
    auto* pad = &field<Unk_PlayerJoypad>(player, 0x1cb0);
    const __m128 stick = sub_07be3d0(pad, 0).m;
    const __m128 dir = UnkV_NormalizeOr(stick, UnkV_Dot3(stick, stick), _mm_setzero_ps());
    const float dot = _mm_cvtss_f32(UnkV_Dot3(dir, forward));
    const float target = sub_07be490(pad, 0) * dot > 0.5f ? 1.0f : 0.0f;
    const float dt = GetProcessDeltaTime();
    const float step = dt > 0.0f ? dt : 0.0f;
    const float delta = target - previous;
    const float change = delta < 0.0f ? (delta > -step ? delta : -step) : (delta < step ? delta : step);
    return Unk_SVFloat(previous + change);
}

// $script::player-enable-gear-climb
// @func 0x005278e0
Unk_ScriptValue sub_05278e0(int, Unk_ScriptValue*, const void*)
{
    uint8_t* setting = &g_15f7800;
    const uint8_t initial = 0;
    sub_0bcb980(setting, &initial);
    const uint8_t value = 1;
    const int32_t duration = 0;
    sub_0bca420(0x9e90ac9b, setting, &value, 100, &duration, 1.0f);
    return Unk_SV(0);
}

// $script::player-force-near-dyno-jumps
// @func 0x00527940
Unk_ScriptValue sub_0527940(int, Unk_ScriptValue*, const void*)
{
    const uint8_t value = 1;
    const int32_t duration = 0;
    sub_0bca420(0x22bb4100, g_15f5110 + 0x115, &value, 100, &duration, 1.0f);
    return Unk_SV(0);
}

// $script::player-no-edge-fall
// @func 0x00527990
Unk_ScriptValue sub_0527990(int, Unk_ScriptValue*, const void*)
{
    const uint8_t value = 1;
    const int32_t duration = 0;
    sub_0bca420(0xfff872a1, g_15f5110 + 0x116, &value, 100, &duration, 1.0f);
    return Unk_SV(0);
}

// $script::choose-stumble-anim
// @func 0x005279e0
Unk_ScriptValue sub_05279e0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 12);
    if (argc < 12)
        return Unk_SV(0);
    const StumbleArgs selection(args);
    auto* actor = sub_07dbfd0(sub_0a7a3d0(&g_1769bb0, selection.object));
    if (!actor) {
        args.sub_08118f0("player-choose-stumble-dir: No Character\n");
        return Unk_SV(0);
    }
    return Unk_SV(selection.choose(actor, nullptr));
}

// $script::choose-stumble-anim-with-space
// @func 0x005283f0
Unk_ScriptValue sub_05283f0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 13);
    if (argc < 13)
        return Unk_SV(0);
    auto* input = static_cast<BoundFrame*>(args.sub_0811b90(g_1520710, g_1520714));
    const StumbleArgs selection(args);
    const Locator identity(_mm_setzero_ps(), _mm_setr_ps(0, 0, 0, 1));
    BoundFrame space(identity, Unk_Binding(nullptr));
    if (input)
        space = *input;
    auto* actor = sub_07dbfd0(sub_0a7a3d0(&g_1769bb0, selection.object));
    if (!actor) {
        sub_0776d40(&g_1642b90, "player-choose-stumble-dir: No Character\n");
        return Unk_SV(0);
    }
    return Unk_SV(selection.choose(actor, &space));
}

// $script::player-force-self-fade
// @func 0x005295d0
Unk_ScriptValue sub_05295d0(int, Unk_ScriptValue*, const void*)
{
    auto* player = GetPlayer(0);
    if (!player)
        return Unk_SV(0);
    const U32 id = sub_09cd890(sub_09fa100(sub_07dcc00(player), 0x7339d08c));
    BoundFrame ap;
    sub_09ce7a0(sub_09fad80(sub_07dcc00(player)), &ap);
    const float phase = sub_09fbd50(sub_09fad80(sub_07dcc00(player)))->sub_09e2e50();
    Unk_AnimFadeParams params;
    alignas(BoundFrame) U8 storage[sizeof(BoundFrame)];
    BoundFrame* initial = reinterpret_cast<BoundFrame*>(storage);
    sub_0a7b8e0(initial);
    params.m_apRef = *initial;
    params.m_c8 = 1;
    params.m_hasApRef = 0;
    params.m_a0 = phase;
    params.m_apRef = ap;
    params.m_c8 = 5;
    params.m_a4 = params.m_a8 = 0.5f;
    sub_09cd0d0(sub_09fa100(sub_07dcc00(player), 0x7339d08c), id, &params);
    return Unk_SV(0);
}

// $script::force-player-no-crouch
// @func 0x005297f0
Unk_ScriptValue sub_05297f0(int, Unk_ScriptValue*, const void*)
{
    if (Character* player = GetPlayer(0)) {
        auto* mode = moveMode(player);
        sub_0473160(mode, false, true);
        sub_0472bc0(mode, true);
        sub_04724c0(mode, sub_0472860(mode));
    }
    return Unk_SV(0);
}

// $script::player-clear-inventory
// @func 0x0052a140
Unk_ScriptValue sub_052a140(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    Character* player = sub_0042de0(&args, g_1520710, g_1520714);
    if (player)
        invokeSlot<void>(field<void*>(player, 0x11c0), 0x230);
    return Unk_SV(0);
}

// $script::set-player-max-fall-height
// @func 0x0052a6d0
Unk_ScriptValue sub_052a6d0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    const float value = args.NextFloat(5.6f, g_1520714);
    const int32_t duration = 0;
    sub_0bca690(0x2516cf0d, reinterpret_cast<float*>(g_15f5110 + 0x144), &value, 100, &duration, 1.0f);
    return Unk_SV(0);
}

// $script::player-force-dyno-jump-up
// @func 0x0052a7b0
Unk_ScriptValue sub_052a7b0(int, Unk_ScriptValue*, const void*)
{
    const uint8_t value = 1;
    const int32_t duration = 0;
    sub_0bca420(0x87182f0b, g_15f5110 + 0x117, &value, 100, &duration, 1.0f);
    return Unk_SV(0);
}

// $script::player-disable-jump-away-from-edge
// @func 0x0052a800
Unk_ScriptValue sub_052a800(int, Unk_ScriptValue*, const void*)
{
    const uint8_t value = 1;
    const int32_t duration = 0;
    sub_0bca420(0x71b03ad1, g_15f5110 + 0x118, &value, 100, &duration, 1.0f);
    return Unk_SV(0);
}

// $script::get-grapple-ap-ref
// @func 0x0052a8a0
Unk_ScriptValue sub_052a8a0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    auto* a = static_cast<NdLocatableObject*>(args.sub_0812890(g_1520710, g_1520714));
    auto* b = static_cast<NdLocatableObject*>(args.sub_0812890(g_1520710, g_1520714));
    if (!a || !b)
        return Unk_SV(0);
    // INFERRED: a position helper; its inlined locators share one frame slot [V 0x52a91a, 0x52a936].
    auto positionWs = [](BoundFrame& bf) { return bf.GetLocatorWs().m_pos; };
    const __m128 pa = positionWs(a->m_boundFrame).m;
    const __m128 pb = positionWs(b->m_boundFrame).m;
    const __m128 diff = _mm_mul_ps(_mm_sub_ps(pa, pb), _mm_setr_ps(1, 0, 1, 0));
    // Q14: swapped-pair add order of the dot product.
    const __m128 dir = UnkV_NormalizeOr(diff, UnkV_Dot3P(diff, diff), _mm_setr_ps(0, 0, 1, 0));
    const __m128 pos = _mm_blend_ps(pb, _mm_max_ps(UnkV_Splat1(pb), UnkV_Splat1(pa)), 2);
    Unk_Vec4 rot = sub_0c6e230(_mm_sub_ps(_mm_setzero_ps(), dir), _mm_setr_ps(0, 1, 0, 0), true);
    Unk_AllocContext context = {11};
    // The locator is built at the constructor call [V 0x52aa59].
    auto* result = new (sub_0c81270(0x60, &context, 16)) BoundFrame(Locator(pos, rot.m), a->sub_07cdf80());
    args.sub_0811990(result);
    return Unk_SVPtr(result);
}

// $script::set-player-health
// @func 0x0052ad80
Unk_ScriptValue sub_052ad80(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    const I32 health = args.sub_08119f0(0, g_1520714);
    Character* player = sub_0042ee0(&args, 0, g_1520714);
    if (!player) {
        args.sub_08118f0("pget-player-health: cannot find player\n");
        return Unk_SV(0);
    }
    invokeSlot<void>(field<void*>(player, 0x3e8), 0x50, health);
    if (g_15dee08[0x32])
        sub_0436630(player, nullptr);
    if (invokeSlot<bool>(player, 0x6c0) && !sub_0a7f180(player, 0x4f875693)) {
        invokeSlot<void>(field<void*>(player, 0x10e8), 0x80, true, 0.0f);
        invokeSlot<void>(player, 0x9f0);
    }
    return Unk_SV(0);
}

// $script::get-player-speed
// @func 0x0052ae70
Unk_ScriptValue sub_052ae70(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 0);
    Character* player = sub_0042ee0(&args, 0, g_1520714);
    if (!player) {
        args.sub_08118f0("get-player-speed: cannot find player\n");
        return Unk_SV(0);
    }
    const __m128 velocity = _mm_loadu_ps(&field<float>(player, 0x230));
    // Q14: swapped-pair add order of the dot product.
    const __m128 n = UnkV_Dot3P(velocity, velocity);
    const __m128 speed = _mm_mul_ps(n, UnkV_RsqrtNR(n));
    return Unk_SVFloat(_mm_cvtss_f32(_mm_and_ps(speed, _mm_cmple_ps(_mm_set1_ps(FLT_MIN), n))));
}

// $script::get-player-velocity
// @func 0x0052af50
Unk_ScriptValue sub_052af50(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 0);
    Character* player = sub_0042ee0(&args, 0, g_1520714);
    static Unk_Vec4 zero(_mm_setzero_ps());
    if (player) {
        Unk_AllocContext context = {11};
        auto* result = static_cast<Unk_Vec4*>(sub_0c81270(16, &context, 16));
        result->m = _mm_loadu_ps(&field<float>(player, 0x230));
        if (args.sub_0811990(result))
            return Unk_SVPtr(result);
        args.sub_08118f0("get-player-velocity: couldn't allocate vector\n");
    } else {
        args.sub_08118f0("get-player-velocity: cannot find player\n");
    }
    return Unk_SVPtr(&zero);
}

// $script::set-target-spawner-angle
// @func 0x0052b040
Unk_ScriptValue sub_052b040(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    auto* setting = reinterpret_cast<float*>(g_15f5110 + 0x168);
    const float initial = 40.1070442199707f;
    sub_0bcbaa0(setting, &initial);
    const float value = args.NextFloat(0.0f, g_1520714);
    TimedDuration duration;
    duration.value = 0;
    sub_0bca690(0x174c4f7e, setting, &value, 100, &duration.value, 1.0f);
    return Unk_SV(0);
}

// $script::disable-look-around-dof
// @func 0x0052b0f0
Unk_ScriptValue sub_052b0f0(int, Unk_ScriptValue*, const void*)
{
    uint8_t* setting = reinterpret_cast<uint8_t*>(&g_1525030) + 0x23;
    const uint8_t initial = 0;
    sub_0bcb980(setting, &initial);
    const uint8_t value = 1;
    const int32_t duration = 0;
    sub_0bca420(0x60c027ef, setting, &value, 100, &duration, 1.0f);
    return Unk_SV(0);
}

// $script::disable-low-cover-exit-around
// @func 0x0052b150
Unk_ScriptValue sub_052b150(int, Unk_ScriptValue*, const void*)
{
    uint8_t* setting = g_15f5110 + 0x16c;
    const uint8_t initial = 0;
    sub_0bcb980(setting, &initial);
    const uint8_t value = 1;
    const int32_t duration = 0;
    sub_0bca420(0xb6b6e273, setting, &value, 100, &duration, 1.0f);
    return Unk_SV(0);
}

// $script::player-disable-cover-switch
// @func 0x0052b1b0
Unk_ScriptValue sub_052b1b0(int, Unk_ScriptValue*, const void*)
{
    uint8_t* setting = g_15f5110 + 0x18c;
    const uint8_t initial = 0;
    sub_0bcb980(setting, &initial);
    const uint8_t value = 1;
    const int32_t duration = 0;
    sub_0bca420(0x4d95edb1, setting, &value, 100, &duration, 1.0f);
    return Unk_SV(0);
}

// $script::player-force-enable-quick-turn
// @func 0x0052b210
Unk_ScriptValue sub_052b210(int, Unk_ScriptValue*, const void*)
{
    uint8_t* setting = g_15f5110 + 0x18d;
    const uint8_t initial = 0;
    sub_0bcb980(setting, &initial);
    const uint8_t value = 1;
    const int32_t duration = 0;
    sub_0bca420(0x45f8cf7b, setting, &value, 100, &duration, 1.0f);
    return Unk_SV(0);
}

// $script::player-set-cover-dir
// @func 0x0052b270
Unk_ScriptValue sub_052b270(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    const int32_t value = int32_t(args.sub_0811a10(0, g_1520714));
    int32_t* setting = reinterpret_cast<int32_t*>(g_15f5110 + 0x2d8);
    const int32_t initial = 0;
    sub_0bcba40(setting, &initial);
    TimedDuration duration;
    duration.value = 0;
    sub_0bca5c0(0xdba15993, setting, &value, 100, &duration.value, 1.0f);
    return Unk_SV(0);
}

// $script::player-set-cover-enter-spawner
// @func 0x0052b310
Unk_ScriptValue sub_052b310(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    if (EntitySpawner* spawner = args.sub_0812490(g_1520710, g_1520714)) {
        auto* setting = reinterpret_cast<uint32_t*>(g_15f5110 + 0x2dc);
        SettingSlot<uint32_t> initial;
        initial.value = 0;
        sub_0bcbce0(setting, &initial.value);
        SettingSlot<uint32_t> id;
        id.value = spawner->m_nameId;
        TimedDuration duration;
        duration.value = 0;
        sub_0bca830(0xceeed15e, setting, &id.value, 100, &duration.value, 1.0f);
    }
    return Unk_SV(0);
}

// $script::player-set-camera-space-spawner
// @func 0x0052b3d0
Unk_ScriptValue sub_052b3d0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    auto* spawner = args.sub_0812490(g_1520710, g_1520714);
    const float value = args.NextFloat(0.0f, g_1520714);
    if (spawner) {
        const U32 defaultId = 0;
        sub_0bcbce0(&field<U32>(g_1524a70.field_00, 0x3200), &defaultId);
        const float defaultValue = 0.0f;
        sub_0bcbaa0(&field<float>(g_1524a70.field_00, 0x3204), &defaultValue);
        const U32 id = spawner->m_nameId;
        TimedDuration first;
        first.value = 0;
        sub_0bca830(0x94dd59cc, &field<U32>(g_1524a70.field_00, 0x3200), &id, 100, &first.value, 1.0f);
        TimedDuration second;
        second.value = 0;
        sub_0bca690(0x5a688a62, &field<float>(g_1524a70.field_00, 0x3204), &value, 100, &second.value, 1.0f);
    }
    return Unk_SV(0);
}

// $script::tilt-adjust
// @func 0x0052b4f0
Unk_ScriptValue sub_052b4f0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    auto* target = static_cast<BoundFrame*>(args.sub_0811b90(g_1520710, g_1520714));
    if (!target)
        return Unk_SV(0);
    Unk_AllocContext context = {11};
    auto* result = new (sub_0c81270(0x60, &context, 16)) BoundFrame();
    if (args.sub_0811990(result)) {
        sub_07ab9f0(result, target, nullptr, nullptr);
        return Unk_SVPtr(result);
    }
    return Unk_SVPtr(target);
}

// $script::player-force-stealth
// @func 0x0052b5a0
Unk_ScriptValue sub_052b5a0(int, Unk_ScriptValue*, const void*)
{
    uint8_t* setting = g_15f5110 + 0x9e;
    const uint8_t initial = 0;
    sub_0bcb980(setting, &initial);
    const uint8_t value = 1;
    const int32_t duration = 0;
    sub_0bca420(0xbae0fb1e, setting, &value, 100, &duration, 1.0f);
    return Unk_SV(0);
}

// $script::disable-stealth-sound
// @func 0x0052b600
Unk_ScriptValue sub_052b600(int, Unk_ScriptValue*, const void*)
{
    uint8_t* setting = &g_16006b2;
    const uint8_t initial = 0;
    sub_0bcb980(setting, &initial);
    const uint8_t value = 1;
    const int32_t duration = 0;
    sub_0bca420(0xc64a74ba, setting, &value, 100, &duration, 1.0f);
    return Unk_SV(0);
}

// $script::player-enable-ladder-placement
// @func 0x0052b6c0
Unk_ScriptValue sub_052b6c0(int, Unk_ScriptValue*, const void*)
{
    uint8_t* setting = g_15f5110 + 0x2cc;
    const uint8_t initial = 1;
    sub_0bcb980(setting, &initial);
    *setting = 0;
    const uint8_t value = 0;
    const int32_t duration = 10;
    sub_0bca420(0xf17b9c6, setting, &value, 100, &duration, 0.5f);
    return Unk_SV(0);
}

// $script::player-no-drop-ladder
// @func 0x0052b730
Unk_ScriptValue sub_052b730(int, Unk_ScriptValue*, const void*)
{
    uint8_t* setting = g_15f5110 + 0x2ce;
    const uint8_t initial = 1;
    sub_0bcb980(setting, &initial);
    *setting = 0;
    const uint8_t value = 0;
    const int32_t duration = 10;
    sub_0bca420(0x55b1af4, setting, &value, 100, &duration, 0.5f);
    return Unk_SV(0);
}

// $script::player-no-vertical-drop-ladder
// @func 0x0052b7a0
Unk_ScriptValue sub_052b7a0(int, Unk_ScriptValue*, const void*)
{
    uint8_t* setting = g_15f5110 + 0x2cf;
    const uint8_t initial = 1;
    sub_0bcb980(setting, &initial);
    *setting = 0;
    const uint8_t value = 0;
    const int32_t duration = 10;
    sub_0bca420(0xb1d6a745, setting, &value, 100, &duration, 0.5f);
    return Unk_SV(0);
}

// $script::player-pickup-ladder-from-middle-only
// @func 0x0052b810
Unk_ScriptValue sub_052b810(int, Unk_ScriptValue*, const void*)
{
    uint8_t* setting = g_15f5110 + 0x2d0;
    const uint8_t initial = 0;
    sub_0bcb980(setting, &initial);
    *setting = 1;
    const uint8_t value = 1;
    const int32_t duration = 10;
    sub_0bca420(0x7bf773e, setting, &value, 100, &duration, 0.5f);
    return Unk_SV(0);
}

// $script::player-allow-pickup-ladder-in-combat-or-stealth-tension
// @func 0x0052b880
Unk_ScriptValue sub_052b880(int, Unk_ScriptValue*, const void*)
{
    uint8_t* setting = g_15f5110 + 0x2d1;
    const uint8_t initial = 0;
    sub_0bcb980(setting, &initial);
    *setting = 1;
    const uint8_t value = 1;
    const int32_t duration = 10;
    sub_0bca420(0xc979815d, setting, &value, 100, &duration, 0.5f);
    return Unk_SV(0);
}

// $script::player-allow-pickup-ladder-at-bottom-only
// @func 0x0052b8f0
Unk_ScriptValue sub_052b8f0(int, Unk_ScriptValue*, const void*)
{
    uint8_t* setting = g_15f5110 + 0x2d2;
    const uint8_t initial = 0;
    sub_0bcb980(setting, &initial);
    *setting = 1;
    const uint8_t value = 1;
    const int32_t duration = 10;
    sub_0bca420(0x934c967b, setting, &value, 100, &duration, 0.5f);
    return Unk_SV(0);
}

// $script::player-force-allow-place-plank-across-gap
// @func 0x0052b960
Unk_ScriptValue sub_052b960(int, Unk_ScriptValue*, const void*)
{
    uint8_t* setting = g_15f5110 + 0x2d3;
    const uint8_t initial = 0;
    sub_0bcb980(setting, &initial);
    *setting = 1;
    const uint8_t value = 1;
    const int32_t duration = 10;
    sub_0bca420(0xa589718b, setting, &value, 100, &duration, 0.5f);
    return Unk_SV(0);
}

// $script::set-plank-place-across-gap-find-navmesh-height-threshold
// @func 0x0052b9d0
Unk_ScriptValue sub_052b9d0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    field<float>(g_15f5110, 0x2d4) = args.NextFloat(0.0f, g_1520714);
    return Unk_SV(0);
}

// $script::player-able-to-lean?
// @func 0x0052ba30
Unk_ScriptValue sub_052ba30(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 0);
    Character* player = sub_0042ee0(&args, 0, g_1520714);
    if (!player)
        return Unk_SV(0);
    void* component = field<void*>(player, 0x11a0);
    if (!component)
        return Unk_SV(0);
    return Unk_SV(invokeSlot<bool>(component, 0x170));
}

// $script::player-force-carry-ladder-plank
// @func 0x0052bab0
Unk_ScriptValue sub_052bab0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    Process* player = sub_049c950(args.sub_0812670(g_1647b94, g_1520714));
    if (player) {
        auto* object = sub_02c1ad0(args.sub_0812670(g_1520710, g_1520714));
        if (object)
            sub_04a6620(reinterpret_cast<Character*>(player), object);
    }
    return Unk_SV(0);
}

// $script::player-force-no-stealth
// @func 0x0052bb50
Unk_ScriptValue sub_052bb50(int, Unk_ScriptValue*, const void*)
{
    uint8_t* setting = g_15f5110 + 0x9f;
    const uint8_t initial = 0;
    sub_0bcb980(setting, &initial);
    const uint8_t value = 1;
    const int32_t duration = 0;
    sub_0bca420(0xbae0fb1e, setting, &value, 100, &duration, 1.0f);
    return Unk_SV(0);
}

// $script::player-disable-cover-exit-over
// @func 0x0052bbb0
Unk_ScriptValue sub_052bbb0(int, Unk_ScriptValue*, const void*)
{
    uint8_t* setting = g_15f5110 + 0xa0;
    const uint8_t initial = 0;
    sub_0bcb980(setting, &initial);
    const uint8_t value = 1;
    const int32_t duration = 0;
    sub_0bca420(0x4d95edb1, setting, &value, 100, &duration, 1.0f);
    return Unk_SV(0);
}

// $script::force-high-ledge-drop
// @func 0x0052bc10
Unk_ScriptValue sub_052bc10(int, Unk_ScriptValue*, const void*)
{
    uint8_t* setting = g_15f5110 + 0x9b;
    const uint8_t initial = 0;
    sub_0bcb980(setting, &initial);
    const uint8_t value = 1;
    const int32_t duration = 0;
    sub_0bca420(0x4d95edb1, setting, &value, 100, &duration, 1.0f);
    return Unk_SV(0);
}

// $script::player-unparent
// @func 0x0052bc70
Unk_ScriptValue sub_052bc70(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 0);
    Character* player = sub_0042ee0(&args, 0, g_1520714);
    if (player)
        player->vf_1a8(0);
    return Unk_SV(0);
}

// $script::disable-follow-camera-collision
// @func 0x0052bcd0
Unk_ScriptValue sub_052bcd0(int, Unk_ScriptValue*, const void*)
{
    uint8_t* setting = g_15f5110 + 0x9d;
    const uint8_t initial = 0;
    sub_0bcb980(setting, &initial);
    const uint8_t value = 1;
    const int32_t duration = 0;
    sub_0bca420(0x4d95edb1, setting, &value, 100, &duration, 1.0f);
    return Unk_SV(0);
}

// $script::get-player-carried-object
// @func 0x0052bd30
Unk_ScriptValue sub_052bd30(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 0);
    Character* player = sub_0042ee0(&args, 0, g_1520714);
    if (!player) {
        args.sub_08118f0("DcGetPlayerCarriedObject: cannot find player\n");
        return Unk_SV(0);
    }
    Process* carried = invokeSlot<Process*>(field<void*>(player, 0x11a0), 0x40);
    return Unk_SV(carried ? carried->field_a8 : 0);
}

// $script::force-hair-anim
// @func 0x0052bdc0
Unk_ScriptValue sub_052bdc0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    SettingSlot<uint32_t> value;
    value.value = args.NextStringId(g_1520710, g_1520714);
    TimedDuration duration;
    duration.value = 0;
    sub_0bca830(0x152d3e69, reinterpret_cast<uint32_t*>(g_15f5110 + 0x14c), &value.value, 100, &duration.value, 1.0f);
    return Unk_SV(0);
}

// $script::player-in-npc-way?
// @func 0x0052be50
Unk_ScriptValue sub_052be50(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    auto* npc = args.sub_0812890(g_1520710, g_1520714);
    Character* player = sub_0042ee0(&args, 0, g_1520714);
    if (!npc || !player)
        return Unk_SV(0);
    const auto a = field<BoundFrame>(npc, 0xd0).GetLocatorWs();
    const auto b = field<BoundFrame>(player, 0xd0).GetLocatorWs();
    const __m128 delta = _mm_blend_ps(_mm_sub_ps(b.m_pos.m, a.m_pos.m), _mm_setzero_ps(), 2);
    // Q14: swapped-pair add order of the dot products.
    const __m128 square = UnkV_Dot3P(delta, delta);
    const __m128 inv = UnkV_RsqrtNR(square);
    if (!(maskedLength(square, inv) < 2.0f))
        return Unk_SV(0);
    const __m128 dot = UnkV_Dot3P(forwardVector(a.m_rot.m), _mm_mul_ps(delta, inv));
    return Unk_SV(_mm_cvtss_f32(dot) > 0.5f);
}

// $script::set-player-on-collapsing-building
// @func 0x0052c020
Unk_ScriptValue sub_052c020(int, Unk_ScriptValue*, const void*)
{
    const uint8_t value = 1;
    const int32_t duration = 0;
    sub_0bca420(0xce9461c8, g_15f5110 + 0x171, &value, 100, &duration, 1.0f);
    return Unk_SV(0);
}

// $script::force-death-camera
// @func 0x0052c070
Unk_ScriptValue sub_052c070(int, Unk_ScriptValue*, const void*)
{
    uint8_t* setting = g_15f5110 + 0x172;
    const uint8_t initial = 0;
    sub_0bcb980(setting, &initial);
    const uint8_t value = 1;
    const int32_t duration = 300;
    sub_0bca420(0xd76a667d, setting, &value, 100, &duration, 1.0f);
    return Unk_SV(0);
}

// $script::set-player-jump-spawner
// @func 0x0052c0d0
Unk_ScriptValue sub_052c0d0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    SettingSlot<uint32_t> value;
    value.value = args.NextStringId(g_1520710, g_1520714);
    TimedDuration duration;
    duration.value = 0;
    sub_0bca830(0xec27d02a, reinterpret_cast<uint32_t*>(g_15f5110 + 0x184), &value.value, 100, &duration.value, 1.0f);
    return Unk_SV(0);
}

// $script::player-force-hanging
// @func 0x0052c160
Unk_ScriptValue sub_052c160(int, Unk_ScriptValue*, const void*)
{
    const uint8_t value = 1;
    const int32_t duration = 0;
    sub_0bca420(0xf9550df4, g_15f5110 + 0x119, &value, 100, &duration, 1.0f);
    return Unk_SV(0);
}

// $script::player-disable-edge-180
// @func 0x0052c1b0
Unk_ScriptValue sub_052c1b0(int, Unk_ScriptValue*, const void*)
{
    const uint8_t value = 1;
    const int32_t duration = 0;
    sub_0bca420(0x79ecfbdc, g_15f5110 + 0x11a, &value, 100, &duration, 1.0f);
    return Unk_SV(0);
}

// $script::player-disable-jump
// @func 0x0052c200
Unk_ScriptValue sub_052c200(int, Unk_ScriptValue*, const void*)
{
    const uint8_t value = 1;
    const int32_t duration = 0;
    sub_0bca420(0x4330e22d, g_15f5110 + 0x11b, &value, 100, &duration, 1.0f);
    return Unk_SV(0);
}

// $script::player-disable-dyno-drop-to-foreground
// @func 0x0052c370
Unk_ScriptValue sub_052c370(int, Unk_ScriptValue*, const void*)
{
    const uint8_t value = 1;
    const int32_t duration = 0;
    sub_0bca420(0xc2f6486d, g_15f5110 + 0x11c, &value, 100, &duration, 1.0f);
    return Unk_SV(0);
}

// $script::player-foreground-edge-search
// @func 0x0052c3c0
Unk_ScriptValue sub_052c3c0(int, Unk_ScriptValue*, const void*)
{
    const uint8_t value = 1;
    const int32_t duration = 0;
    sub_0bca420(0x29bd1fc, g_15f5110 + 0x11d, &value, 100, &duration, 1.0f);
    return Unk_SV(0);
}

// $script::player-in-friendly-village
// @func 0x0052c410
Unk_ScriptValue sub_052c410(int, Unk_ScriptValue*, const void*)
{
    const uint8_t value = 1;
    const int32_t duration = 0;
    sub_0bca420(0xdd9574eb, g_15f5110 + 0x176, &value, 100, &duration, 1.0f);
    return Unk_SV(0);
}

// $script::player-set-min-fall-dist
// @func 0x0052c6b0
Unk_ScriptValue sub_052c6b0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    const float value = args.NextFloat(0.0f, g_1520714);
    const int32_t duration = 0;
    sub_0bca690(0x169759b5, reinterpret_cast<float*>(g_15f5110 + 0x124), &value, 100, &duration, 1.0f);
    return Unk_SV(0);
}

// $script::force-vault-to-edge
// @func 0x0052c740
Unk_ScriptValue sub_052c740(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 0);
    const uint8_t value = 1;
    const int32_t duration = 0;
    sub_0bca420(0xf712ec10, g_15f5110 + 0x178, &value, 100, &duration, 1.0f);
    return Unk_SV(0);
}

// $script::set-player-climb-spawner
// @func 0x0052c7b0
Unk_ScriptValue sub_052c7b0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    SettingSlot<uint32_t> value;
    value.value = args.NextStringId(g_1520710, g_1520714);
    TimedDuration duration;
    duration.value = 0;
    sub_0bca830(0x4e41ebc, reinterpret_cast<uint32_t*>(g_15f5110 + 0x188), &value.value, 100, &duration.value, 1.0f);
    return Unk_SV(0);
}

// $script::player-use-large-npc-edge-collision
// @func 0x0052c8e0
Unk_ScriptValue sub_052c8e0(int, Unk_ScriptValue*, const void*)
{
    const uint8_t value = 1;
    const int32_t duration = 0;
    sub_0bca420(0x6c6eab6e, g_15f5110 + 0x17b, &value, 100, &duration, 1.0f);
    return Unk_SV(0);
}

// $script::player-prefer-dyno-jumps
// @func 0x0052c980
Unk_ScriptValue sub_052c980(int, Unk_ScriptValue*, const void*)
{
    uint8_t* setting = g_15f5110 + 0xde;
    const uint8_t initial = 0;
    sub_0bcb980(setting, &initial);
    const uint8_t value = 1;
    const int32_t duration = 0;
    sub_0bca420(0x6456f574, setting, &value, 100, &duration, 1.0f);
    return Unk_SV(0);
}

// $script::maintain-tension-mode
// @func 0x0052c9e0
Unk_ScriptValue sub_052c9e0(int, Unk_ScriptValue*, const void*)
{
    uint8_t* setting = g_15f5110 + 0xdf;
    const uint8_t initial = 0;
    sub_0bcb980(setting, &initial);
    const uint8_t value = 1;
    const int32_t duration = 0;
    sub_0bca420(0xc584239b, setting, &value, 100, &duration, 1.0f);
    return Unk_SV(0);
}

// $script::player-hide-this-frame
// @func 0x0052ca40
Unk_ScriptValue sub_052ca40(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 0);
    Character* player = sub_0042ee0(&args, 0, g_1520714);
    if (player)
        field<uint8_t>(player, 0x1370) = 0;
    return Unk_SV(0);
}

// $script::player-disable-from-edge-jumps
// @func 0x0052caa0
Unk_ScriptValue sub_052caa0(int, Unk_ScriptValue*, const void*)
{
    const uint8_t value = 1;
    const int32_t duration = 0;
    sub_0bca420(0x75fddb26, g_15f5110 + 0x13d, &value, 100, &duration, 1.0f);
    return Unk_SV(0);
}

// $script::player-train-wreck-dyno-jump-hack
// @func 0x0052cbe0
Unk_ScriptValue sub_052cbe0(int, Unk_ScriptValue*, const void*)
{
    const uint8_t value = 1;
    const int32_t duration = 0;
    sub_0bca420(0x2a0b2311, g_15f5110 + 0x18f, &value, 100, &duration, 1.0f);
    return Unk_SV(0);
}

// $script::player-edge-character-relative-controls
// @func 0x0052cc30
Unk_ScriptValue sub_052cc30(int, Unk_ScriptValue*, const void*)
{
    const uint8_t value = 1;
    const int32_t duration = 0;
    sub_0bca420(0xca1772c6, g_15f5110 + 0x190, &value, 100, &duration, 1.0f);
    return Unk_SV(0);
}

// $script::player-allow-push-off-ledge-stealth-kill
// @func 0x0052cc80
Unk_ScriptValue sub_052cc80(int, Unk_ScriptValue*, const void*)
{
    const uint8_t value = 1;
    const int32_t duration = 0;
    sub_0bca420(0x6c5c0a69, g_15f5110 + 0x191, &value, 100, &duration, 1.0f);
    return Unk_SV(0);
}

// $script::player-set-corner-climb-dist-scale
// @func 0x0052ccd0
Unk_ScriptValue sub_052ccd0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    const float value = args.NextFloat(0.0f, g_1520714);
    const int32_t duration = 0;
    sub_0bca690(0x9b47d004, reinterpret_cast<float*>(g_15f5110 + 0x130), &value, 100, &duration, 1.0f);
    return Unk_SV(0);
}

// $script::player-set-custom-inv-pages
// @func 0x0052cd60
Unk_ScriptValue sub_052cd60(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    SettingSlot<uint32_t> value;
    value.value = args.NextStringId(g_1520710, g_1520714);
    TimedDuration duration;
    duration.value = 0;
    sub_0bca830(0x325747fc, reinterpret_cast<uint32_t*>(g_15f5110 + 0x32c), &value.value, 100, &duration.value, 1.0f);
    return Unk_SV(0);
}

// $script::player-disallow-consumables
// @func 0x0052d020
Unk_ScriptValue sub_052d020(int argc, Unk_ScriptValue* argv, const void*)
{
    // The original copies argc entries without a bounds check.
    for (uint32_t i = 0; i < uint32_t(argc); ++i)
        reinterpret_cast<uint32_t*>(g_15f5110 + 0x300)[i] = argv[i].m_u32;
    const int32_t value = argc;
    const int32_t duration = 0;
    sub_0bca5c0(0xbf9c3613, reinterpret_cast<int32_t*>(g_15f5110 + 0x320), &value, 100, &duration, 1.0f);
    return Unk_SV(0);
}

// $script::demo-reset-defaults
// @func 0x0052d230
Unk_ScriptValue sub_052d230(int, Unk_ScriptValue*, const void*)
{
    field<float>(g_15ea780, 0x20) = 0.5f;
    auto* options = g_156a488;
    field<U32>(options, 0x33e8) = 0;
    field<U32>(options, 0x33f0) = 0;
    field<U32>(options, 0x2f38) = 0;
    field<U32>(options, 0x2f40) = 0;
    field<U32>(options, 0x33f8) = 0;
    field<U32>(options, 0x2f30) = 2;
    sub_0317e80(g_158d680);
    field<U32>(&g_181dc20, 0x140) = 1;
    return Unk_SV(0);
}

// $script::get-player-edge-object
// @func 0x0052d2b0
Unk_ScriptValue sub_052d2b0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 0);
    Character* player = sub_0042ee0(&args, 0, g_1520714);
    auto ref = sub_044cfd0(player);
    auto* edge = &ref;
    const Unk_Vec4 up(_mm_setr_ps(0, 1, 0, 0));
    const Unk_Vec4 minDot(_mm_set1_ps(0.707f));
    Process* owner = edge->sub_06ecd90(up, minDot) ? edge->sub_06ecd70() : nullptr;
    return Unk_SV(owner ? owner->field_a8 : 0);
}

// $script::get-player-edge-object-joint
// @func 0x0052d360
Unk_ScriptValue sub_052d360(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 0);
    Character* player = sub_0042ee0(&args, 0, g_1520714);
    auto ref = sub_044cfd0(player);
    auto* edge = &ref;
    if (!edge->sub_06ecd90(_mm_setr_ps(0, 1, 0, 0), _mm_set1_ps(0.707f)))
        return Unk_SV(0);
    RigidBody* body = edge->m_handle.ToBody();
    if (!body || !sub_0a6c2d0(body))
        return Unk_SV(0);
    RigidBody* jointBody = sub_0a6c290(body);
    if (!jointBody)
        return Unk_SV(0);
    const I32 joint = sub_0907c10(jointBody);
    const auto owner = [jointBody]() {
        return static_cast<NdGameObject*>(Unk_ProcessFromHandle(field<Unk_ProcessHandleRec*>(jointBody, 0x88),
                                                                   field<U32>(jointBody, 0x90)));
    };
    if (joint < 0 || !owner() || !sub_07dcc00(owner()))
        return Unk_SV(0);
    return Unk_SV(sub_09fb8e0(sub_07dcc00(owner()), joint));
}

// $script::player-time-since-cover
// @func 0x0052d700
Unk_ScriptValue sub_052d700(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 0);
    Character* player = sub_0042ee0(&args, 0, g_1520714);
    if (!player)
        return Unk_SV(0);
    const uint32_t now = field<uint32_t>(sub_0a74fc0(), 0x10);
    const int32_t elapsed = int32_t(now - field<uint32_t>(player, 0x1360));
    return Unk_SVFloat(float(elapsed) / 300.0f);
}

// $script::player-time-combat-tension
// @func 0x0052d780
Unk_ScriptValue sub_052d780(int, Unk_ScriptValue*, const void*)
{
    return Unk_SVFloat(sub_0649a80());
}

// $script::player-teach-combo-triangle?
// @func 0x0052d790
Unk_ScriptValue sub_052d790(int, Unk_ScriptValue*, const void*)
{
    return Unk_SV(g_15f5110[0x1ac]);
}

// $script::player-teach-combo-square?
// @func 0x0052d7a0
Unk_ScriptValue sub_052d7a0(int, Unk_ScriptValue*, const void*)
{
    return Unk_SV(g_15f5110[0x1ad]);
}

// $script::player-move-to
// @func 0x0052d930
Unk_ScriptValue sub_052d930(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    auto* target = static_cast<BoundFrame*>(args.sub_0811b90(g_1520710, g_1520714));
    const bool flag = args.sub_08119d0(false, g_1520714);
    Character* player = sub_0042ee0(&args, 0, g_1520714);
    if (target)
        sub_0520490(player, *target, flag);
    return Unk_SV(0);
}

// $script::wait-player-move-to
// @func 0x0052d9d0
Unk_ScriptValue sub_052d9d0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    auto* target = static_cast<BoundFrame*>(args.sub_0811b90(g_1520710, g_1520714));
    const bool flag = args.sub_08119d0(false, g_1520714);
    Character* player = sub_0042ee0(&args, 0, g_1520714);
    SsInstance* instance = args.sub_0813110(g_1520710);
    auto* group = sub_0762560(sub_0761c10(), -1);
    void* track = sub_0762610(sub_0761c10(), -1);
    if (target && instance && group && track) {
        Process* context = GetContextProcess();
        const I16 index = field<I16>(field<void*>(track, 0x18), 4);
        // The original has no player null check on this path.
        sub_076ea40(&field<Unk_SsAction>(player, 0x1038), context ? context->m_pHandle : nullptr,
                    context ? context->field_8c : 0, U32(index));
        sub_0520490(player, *target, flag);
        sub_07748e0();
        sub_0bbd5a0(argv);
    }
    return Unk_SV(0);
}

// $script::player-turn-to
// @func 0x0052db10
Unk_ScriptValue sub_052db10(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    auto* target = static_cast<BoundFrame*>(args.sub_0811b90(g_1520710, g_1520714));
    Character* player = sub_0042ee0(&args, 0, g_1520714);
    if (target)
        sub_0520590(player, *target);
    return Unk_SV(0);
}

// $script::wait-player-turn-to
// @func 0x0052db90
Unk_ScriptValue sub_052db90(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    auto* target = static_cast<BoundFrame*>(args.sub_0811b90(g_1520710, g_1520714));
    Character* player = sub_0042ee0(&args, 0, g_1520714);
    SsInstance* instance = args.sub_0813110(g_1520710);
    auto* group = sub_0762560(sub_0761c10(), -1);
    void* track = sub_0762610(sub_0761c10(), -1);
    if (target && instance && group && track) {
        Process* context = GetContextProcess();
        const I16 index = field<I16>(field<void*>(track, 0x18), 4);
        // The original has no player null check on this path.
        sub_076ea40(&field<Unk_SsAction>(player, 0x1038), context ? context->m_pHandle : nullptr,
                    context ? context->field_8c : 0, U32(index));
        sub_0520590(player, *target);
        sub_07748e0();
        sub_0bbd5a0(argv);
    }
    return Unk_SV(0);
}

// $script::player-move-to-npc-and-lean
// @func 0x0052dcb0
Unk_ScriptValue sub_052dcb0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    const StringId32 id = args.NextStringId(g_1520710, g_1520714);
    Character* player = sub_0042ee0(&args, 0, g_1520714);
    sendMessage(player, 0x462b9b81, BoxedParam(id));
    return Unk_SV(0);
}

// $script::player-move-to-and-lean
// @func 0x0052ddc0
Unk_ScriptValue sub_052ddc0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    auto* target = static_cast<BoundFrame*>(args.sub_0811b90(g_1520710, g_1520714));
    BoundFrame copy(*target);
    Locator location = copy.GetLocatorWs();
    Character* player = sub_0042ee0(&args, 0, g_1520714);
    sendMessage(player, 0xd3bad2a4, BoxedParam(&location));
    return Unk_SV(0);
}

// $script::player-move-to-and-cross-gap
// @func 0x0052df10
Unk_ScriptValue sub_052df10(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    auto* target = static_cast<BoundFrame*>(args.sub_0811b90(g_1520710, g_1520714));
    BoundFrame copy(*target);
    Locator location = copy.GetLocatorWs();
    Character* player = sub_0042ee0(&args, 0, g_1520714);
    sendMessage(player, 0x858ce930, BoxedParam(&location));
    return Unk_SV(0);
}

// $script::force-set-lean-ladder-ap
// @func 0x0052e060
Unk_ScriptValue sub_052e060(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    const bool flag = args.sub_08119d0(false, g_1520714);
    auto* target = static_cast<BoundFrame*>(args.sub_0811b90(g_1520710, g_1520714));
    BoundFrame copy(*target);
    Locator location = copy.GetLocatorWs();
    Character* player = sub_0042ee0(&args, 0, g_1520714);
    sendMessage(player, 0x686c98b7, BoxedParam(flag), BoxedParam(&location));
    return Unk_SV(0);
}

// $script::force-set-lean-ladder-ap-direction
// @func 0x0052e1d0
Unk_ScriptValue sub_052e1d0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    const bool flag = args.sub_08119d0(false, g_1520714);
    auto* target = static_cast<BoundFrame*>(args.sub_0811b90(g_1520710, g_1520714));
    BoundFrame copy(*target);
    Locator location = copy.GetLocatorWs();
    Character* player = sub_0042ee0(&args, 0, g_1520714);
    sendMessage(player, 0xb7e56b68, BoxedParam(flag), BoxedParam(&location));
    return Unk_SV(0);
}

// $script::player-enable-brawl-mode
// @func 0x0052e340
Unk_ScriptValue sub_052e340(int, Unk_ScriptValue*, const void*)
{
    const uint8_t value = 1;
    const int32_t duration = 0;
    sub_0bca420(0xb485d8aa, g_15f5110 + 0x1fa, &value, 100, &duration, 1.0f);
    return Unk_SV(0);
}

// $script::player-enable-brawl-strafe
// @func 0x0052e390
Unk_ScriptValue sub_052e390(int, Unk_ScriptValue*, const void*)
{
    const uint8_t value = 1;
    const int32_t duration = 0;
    sub_0bca420(0xb485d8aa, g_15f5110 + 0x1fa, &value, 100, &duration, 1.0f);
    return Unk_SV(0);
}

// $script::player-force-brawl-look-at-target
// @func 0x0052e490
Unk_ScriptValue sub_052e490(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    SettingSlot<uint32_t> value;
    value.value = args.NextStringId(g_1520710, g_1520714);
    TimedDuration duration;
    duration.value = 0;
    sub_0bca830(0xb0a56cad, reinterpret_cast<uint32_t*>(g_15f5110 + 0x1fc), &value.value, 100, &duration.value, 1.0f);
    return Unk_SV(0);
}

// $script::player-very-long-tail-func
// @func 0x0052e520
Unk_ScriptValue sub_052e520(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 3);
    const I32 index = args.sub_08119f0(0, g_1520714);
    const I32 start = args.sub_08119f0(0, g_1520714);
    const float duration = args.NextFloat(0.0f, g_1520714);
    Character* player = GetPlayer(index);
    if (!player)
        return Unk_SV(0);
    const I32 elapsed = I32(U32(player->field_b0->m_frame) - U32(start));
    const float fraction = (float(elapsed) / 300.0f) / duration;
    const float lower = fraction > 0.0f ? fraction : 0.0f;
    const float phase = lower < 1.0f ? lower : 1.0f;
    const float exponent = float((double(powf(phase, 0.25f)) * 1.1 - 0.5) * -10.0);
    return Unk_SVFloat(1.0f / (expf(exponent) + 1.0f));
}

// $script::player-get-align-speed-from-anim
// @func 0x0052e630
Unk_ScriptValue sub_052e630(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 3);
    const I32 index = args.sub_08119f0(0, g_1520714);
    const StringId32 id = args.NextStringId(g_1520710, g_1520714);
    const float phase = args.NextFloat(0.0f, g_1520714);
    Character* player = GetPlayer(index);
    if (!player)
        return Unk_SVFloat(1.0f);
    auto* anim = sub_09f99e0(sub_07dcc00(player), id);
    if (!anim)
        return Unk_SVFloat(1.0f);
    const float clamped = phase <= 1.0f ? (phase >= 0.0f ? phase : 0.0f) : 1.0f;
    const U32 skeleton = invokeSlot<U32>(player, 0x2c0, 0);
    return Unk_SVFloat(sub_09dfb20(anim, skeleton, clamped));
}

// $script::player-get-translated-anim-name
// @func 0x0052e740
Unk_ScriptValue sub_052e740(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    const int32_t index = args.sub_08119f0(0, g_1520714);
    const StringId32 id = args.NextStringId(g_1520710, g_1520714);
    Character* player = GetPlayer(index);
    if (!player)
        return Unk_SV(id);
    auto* overlays = field<Unk_AnimOverlays*>(sub_07dcc00(player), 0x48);
    return Unk_SV(overlays->sub_09eea90(id));
}

// $script::set-player-base-look-gesture
// @func 0x0052e7e0
Unk_ScriptValue sub_052e7e0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    const StringId32 id = args.NextStringId(g_1520710, g_1520714);
    Character* player = GetPlayer(args.sub_08119f0(0, g_1520714));
    if (player)
        sub_04a4b50(player, int32_t(id));
    return Unk_SV(0);
}

// $script::reset-player-base-look-gesture
// @func 0x0052e870
Unk_ScriptValue sub_052e870(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 0);
    Character* player = GetPlayer(args.sub_08119f0(0, g_1520714));
    if (player)
        sub_04a4120(player);
    return Unk_SV(0);
}

// $script::set-player-random-lookats-enable
// @func 0x0052e8e0
Unk_ScriptValue sub_052e8e0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    const bool enabled = args.sub_08119d0(false, g_1520714);
    Character* player = GetPlayer(args.sub_08119f0(0, g_1520714));
    if (player) {
        auto& flags = field<uint16_t>(player, 0x1400);
        flags = (uint16_t(enabled) << 3) | (flags & 0xfff7);
    }
    return Unk_SV(0);
}

// $script::set-player-force-look-in-camera-direction
// @func 0x0052e970
Unk_ScriptValue sub_052e970(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    const bool enabled = args.sub_08119d0(false, g_1520714);
    Character* player = GetPlayer(args.sub_08119f0(0, g_1520714));
    if (player) {
        auto& flags = field<uint16_t>(player, 0x1400);
        flags = (uint16_t(enabled) << 4) | (flags & 0xffef);
    }
    return Unk_SV(0);
}

// $script::hack-anim-phase-func
// @func 0x0052ea00
Unk_ScriptValue sub_052ea00(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 4);
    const I32 index = args.sub_08119f0(0, g_1520714);
    const I32 start = args.sub_08119f0(0, g_1520714);
    args.sub_08119f0(0, g_1520714);
    const StringId32 id = args.NextStringId(g_1520710, g_1520714);
    Character* player = GetPlayer(index);
    if (!player)
        return Unk_SV(0);
    auto* clip = sub_09f99e0(sub_07dcc00(player), id)->field_28;
    const I32 elapsed = I32(U32(player->field_b0->m_frame) - U32(start));
    const float phase = (float(elapsed) / 300.0f) * clip->field_1c * clip->field_24;
    return Unk_SVFloat(phase <= 1.0f ? (phase >= 0.0f ? phase : 0.0f) : 1.0f);
}

// $script::player-set-cover-super-tense
// @func 0x0052eb10
Unk_ScriptValue sub_052eb10(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 0);
    const uint8_t value = 1;
    const int32_t duration = 0;
    sub_0bca420(0x6db8b72c, g_15f5110 + 0x22c, &value, 100, &duration, 1.0f);
    return Unk_SV(0);
}

// Sample the translation on both sides of the phase, including when
// the clamped interval is zero. Both samples run even if the first fails.
// @func 0x0052eb80
bool sub_052eb80(U32 skeleton, const Unk_9f99e0_Entry* anim, U32 channel, Locator* out, float phase)
{
    const float step = anim->field_28->field_24 * 0.5f;
    const auto clamp = [](float t) {
        return t <= 1.0f ? (t >= 0.0f ? t : 0.0f) : 1.0f;
    };
    const float start = clamp(phase - step);
    const float end = clamp(phase + step);
    Locator a, b;
    const bool first = sub_09dc5f0(skeleton, anim, channel, &a, false, false, 0, start);
    const bool second = sub_09dc5f0(skeleton, anim, channel, &b, false, false, 0, end);
    out->m_rot.m = _mm_setr_ps(0, 0, 0, 1);
    const __m128 delta = _mm_sub_ps(b.m_pos.m, a.m_pos.m);
    out->m_pos.m = _mm_mul_ps(delta, UnkV_RecipNR(_mm_set1_ps(end - start)));
    return first & second;
}

// $script::player-match-speed-phase
// @func 0x0052ecb0
Unk_ScriptValue sub_052ecb0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    const I32 index = args.sub_08119f0(0, g_1520714);
    auto* id = static_cast<const U32*>(args.sub_0811b70(nullptr, g_1520714));
    auto* player = GetPlayer(index);
    if (!player)
        return Unk_SV(0);
    const float speed = horizontalSpeed(field<Unk_Vec4>(player, 0x2290).m);
    const auto* anim = sub_09f99e0(sub_07dcc00(player), *id);
    float bestError = FLT_MAX;
    float bestPhase = -1.0f;
    for (float phase = 0.0f; phase < 1.0f; phase += 0.025f) {
        const U32 skeleton = invokeSlot<U32>(player, 0x2c0, 0);
        Locator sample;
        sub_052eb80(skeleton, anim, 0x76655cc5, &sample, phase);
        const float error = fabsf(speed - horizontalSpeed(sample.m_pos.m));
        if (error < bestError) {
            bestError = error;
            bestPhase = phase;
        }
    }
    return Unk_SVFloat(bestPhase >= 0.0f ? bestPhase : 0.0f);
}

// $script::interact-icon-shown?
// @func 0x0052eff0
Unk_ScriptValue sub_052eff0(int, Unk_ScriptValue*, const void*)
{
    return Unk_SV(g_15f5110[0xbb]);
}

// $script::player-can-push?
// @func 0x0052f000
Unk_ScriptValue sub_052f000(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    Process* object = args.sub_0812890(g_1520710, g_1520714);
    bool value = false;
    if (object && object->field_30 == 0x683456b5) {
        BoxedResult response;
        sendMessage(response, object, 0x1d99e5bf);
        value = (response.m_type != 0) & (U8(response.m_value) != 0);
    }
    return Unk_SV(value);
}

// $script::set-player-inventory-count-by-name
// @func 0x0052f120
Unk_ScriptValue sub_052f120(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 3);
    const StringId32 id = args.NextStringId(g_1520710, g_1520714);
    const I32 count = args.sub_08119f0(0, g_1520714);
    Character* player = sub_0042de0(&args, g_1520710, g_1520714);
    if (player)
        invokeSlot<void>(field<void*>(player, 0x11c0), 0xa0, id, count < 0 ? 0 : count);
    return Unk_SV(0);
}

// $script::get-player-inventory-count-by-name
// @func 0x0052f1d0
Unk_ScriptValue sub_052f1d0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    const StringId32 id = args.NextStringId(g_1520710, g_1520714);
    Character* player = sub_0042de0(&args, g_1520710, g_1520714);
    return Unk_SV(player ? invokeSlot<int32_t>(field<void*>(player, 0x11c0), 0xa8, id) : 0);
}

// $script::player-use-inventory-item
// @func 0x0052f270
Unk_ScriptValue sub_052f270(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    const StringId32 id = args.NextStringId(g_1520710, g_1520714);
    Character* player = sub_0042de0(&args, g_1520710, g_1520714);
    if (player)
        invokeSlot<void>(field<void*>(player, 0x11c0), 0x98, id, true);
    return Unk_SV(0);
}

// $script::player-learn-recipe
// @func 0x0052f390
Unk_ScriptValue sub_052f390(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    const StringId32 id = args.NextStringId(g_1520710, g_1520714);
    Character* player = sub_0042de0(&args, g_1520710, g_1520714);
    const bool flag = args.sub_08119d0(false, g_1520714);
    return Unk_SV(player && invokeSlot<bool>(field<void*>(player, 0x11c0), 0x178, id, flag));
}

// $script::player-show-recipe-notification
// @func 0x0052f440
Unk_ScriptValue sub_052f440(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    const StringId32 id = args.NextStringId(g_1520710, g_1520714);
    Character* player = sub_0042de0(&args, g_1520710, g_1520714);
    // No null guard before the screen lookup in the original.
    const U32 screen = field<U32>(player, 0x27d4);
    auto* hud = reinterpret_cast<Unk_GameHud*>(g_15ff120 + size_t(screen) * 0x5f0);
    sub_0611be0(hud, I32(id), 1, 0, 1, 5, nullptr, 5, -1, false);
    return Unk_SV(0);
}

// $script::player-knows-recipe
// @func 0x0052f510
Unk_ScriptValue sub_052f510(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    const StringId32 id = args.NextStringId(g_1520710, g_1520714);
    Character* player = sub_0042de0(&args, g_1520710, g_1520714);
    return Unk_SV(player && invokeSlot<bool>(field<void*>(player, 0x11c0), 0x180, id));
}

// $script::player-enter-workbench
// @func 0x0052f5b0
Unk_ScriptValue sub_052f5b0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    Character* player = sub_0042de0(&args, g_1520710, g_1520714);
    if (player)
        invokeSlot<void>(field<void*>(player, 0x11c0), 0x200);
    return Unk_SV(0);
}

// $script::player-exit-workbench
// @func 0x0052f620
Unk_ScriptValue sub_052f620(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    Character* player = sub_0042de0(&args, g_1520710, g_1520714);
    if (player)
        invokeSlot<void>(field<void*>(player, 0x11c0), 0x208);
    return Unk_SV(0);
}

// $script::player-collectibles-page-only
// @func 0x0052f730
Unk_ScriptValue sub_052f730(int, Unk_ScriptValue*, const void*)
{
    const uint8_t value = 1;
    const int32_t duration = 30;
    sub_0bca420(0x3c76f317, g_15f5110 + 0x2f5, &value, 100, &duration, 1.0f);
    return Unk_SV(0);
}

// $script::player-can-climb-jump?
// @func 0x0052f780
Unk_ScriptValue sub_052f780(int, Unk_ScriptValue*, const void*)
{
    auto* player = GetPlayer(0);
    if (!player || !sub_0a7f180(player, 0xf60bc7de))
        return Unk_SV(0);
    auto* pad = &field<Unk_PlayerJoypad>(player, 0x1cb0);
    Unk_Vec4 dir = sub_07be3d0(pad, 0);
    if (!(sub_07be490(pad, 0) > 0.0f)) {
        const auto camera = sub_074a020(field<I32>(player, 0x27d4));
        const auto forward = _mm_blend_ps(forwardVector(camera.m_rot.m), _mm_setzero_ps(), 2);
        dir.m = UnkV_NormalizeOr(forward, UnkV_Dot3(forward, forward), dir.m);
    }
    void* action = invokeSlot<void*>(field<void*>(player, 0x10c8), 0x140, &dir, 0, 0, 8, 1.0f);
    return Unk_SV(action && invokeSlot<bool>(action, 0x80) && field<U32>(action, 8) < 0x11);
}

// $script::set-player-in-blizzard
// @func 0x0052f930
Unk_ScriptValue sub_052f930(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 0);
    const uint8_t value = 1;
    const int32_t duration = 0;
    sub_0bca420(0x87655f34, g_15f5110 + 0x2e0, &value, 100, &duration, 1.0f);
    return Unk_SV(0);
}

// $script::set-player-hunting
// @func 0x0052f9a0
Unk_ScriptValue sub_052f9a0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 0);
    const uint8_t value = 1;
    const int32_t duration = 0;
    sub_0bca420(0x9022c30a, g_15f5110 + 0x2e1, &value, 100, &duration, 1.0f);
    return Unk_SV(0);
}

// $script::player-set-wade-current
// @func 0x0052fa10
Unk_ScriptValue sub_052fa10(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    auto* spawner = args.sub_0812490(g_1520710, g_1520714);
    const float value = args.NextFloat(0.0f, g_1520714);
    if (spawner) {
        const U32 id = spawner->m_nameId;
        const uint8_t enabled = 0;
        const I32 first = 0, second = 0, third = 0;
        sub_0bca830(0xdf77aecd, reinterpret_cast<U32*>(g_15f5110 + 0x2e4), &id, 100, &first, 1.0f);
        sub_0bca690(0xe54cd3c9, reinterpret_cast<float*>(g_15f5110 + 0x2e8), &value, 100, &second, 1.0f);
        sub_0bca420(0x370e98e3, g_15f5110 + 0x2ec, &enabled, 100, &third, 1.0f);
    }
    return Unk_SV(0);
}

// $script::player-constrain-to-spline-corridor
// @func 0x0052fb30
Unk_ScriptValue sub_052fb30(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    const StringId32 id = args.NextStringId(g_1520710, g_1520714);
    const float distance = args.NextFloat(0.0f, g_1520714);
    if (id) {
        const uint8_t enabled = 1;
        const int32_t first = 0, second = 0, third = 0;
        sub_0bca830(0xdf77aecd, reinterpret_cast<U32*>(g_15f5110 + 0x2e4), &id, 100, &first, 1.0f);
        sub_0bca690(0xe54cd3c9, reinterpret_cast<float*>(g_15f5110 + 0x2e8), &distance, 100, &second, 1.0f);
        sub_0bca420(0x370e98e3, g_15f5110 + 0x2ec, &enabled, 100, &third, 1.0f);
    }
    return Unk_SV(0);
}

// $script::player-check-for-interactables-during-igc
// @func 0x0052fc50
Unk_ScriptValue sub_052fc50(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 0);
    const uint8_t value = 1;
    const int32_t duration = 0;
    sub_0bca420(0x9138f4a8, g_15f5110 + 0x2e2, &value, 100, &duration, 1.0f);
    return Unk_SV(0);
}

// $script::player-disable-face-flashlight
// @func 0x0052fcc0
Unk_ScriptValue sub_052fcc0(int, Unk_ScriptValue*, const void*)
{
    const uint8_t value = 1;
    const int32_t duration = 0;
    sub_0bca420(0x63280c29, g_15f5110 + 0x2f1, &value, 100, &duration, 1.0f);
    return Unk_SV(0);
}

// $script::player-get-current-move-mode
// @func 0x0052fd10
Unk_ScriptValue sub_052fd10(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    Character* player = sub_0042de0(&args, g_1520710, g_1520714);
    return Unk_SV(player ? sub_0472b50(moveMode(player)) : 0);
}

// $script::player-is-in-idle?
// @func 0x0052fd80
Unk_ScriptValue sub_052fd80(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    Character* player = sub_0042de0(&args, g_1520710, g_1520714);
    return Unk_SV(player && invokeSlot<bool>(player, 0x958));
}

// $script::set-player-new-look
// @func 0x0052fdf0
Unk_ScriptValue sub_052fdf0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    Character* player = sub_0042de0(&args, g_1520710, g_1520714);
    const StringId32 id = args.NextStringId(g_1520710, g_1520714);
    if (player)
        invokeSlot<void>(player, 0x988, id);
    return Unk_SV(0);
}

// $script::player-allow-run-away-vox
// @func 0x0052fe80
Unk_ScriptValue sub_052fe80(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    Character* player = sub_0042de0(&args, g_1520710, g_1520714);
    const bool enabled = args.sub_08119d0(true, g_1520714);
    if (player) {
        auto& flags = field<uint16_t>(player, 0x1400);
        flags = (uint16_t(enabled) << 9) | (flags & 0xfdff);
    }
    return Unk_SV(0);
}

// $script::player-set-collision-radius
// @func 0x0052ff20
Unk_ScriptValue sub_052ff20(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    const float radius = args.NextFloat(-1.0f, g_1520714);
    if (sub_0042de0(&args, g_1520710, g_1520714)) {
        const int32_t duration = 0;
        sub_0bca690(0x4a78255a, reinterpret_cast<float*>(g_15f5110 + 0x2f8),
                    &radius, 100, &duration, 1.0f);
    }
    return Unk_SV(0);
}

// $script::player-disable-slope-speed-scale
// @func 0x0052ffd0
Unk_ScriptValue sub_052ffd0(int, Unk_ScriptValue*, const void*)
{
    const uint8_t value = 1;
    const int32_t duration = 0;
    sub_0bca420(0x9c5fe987, g_15f5110 + 0x2fe, &value, 100, &duration, 1.0f);
    return Unk_SV(0);
}

// $script::player-set-generator-minigame-enabled
// @func 0x00530020
Unk_ScriptValue sub_0530020(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    Character* player = sub_0042de0(&args, g_1520710, g_1520714);
    const bool enabled = args.sub_08119d0(false, g_1520714);
    if (player)
        sub_04b2b90(player, enabled);
    return Unk_SV(0);
}

// $script::player-set-generator-minigame-progress
// @func 0x005300a0
Unk_ScriptValue sub_05300a0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 3);
    Character* player = sub_0042de0(&args, g_1520710, g_1520714);
    const StringId32 id = args.NextStringId(g_1520710, g_1520714);
    const int32_t value = args.sub_08119f0(0, g_1520714);
    if (player)
        sub_04b2bc0(player, id, uint32_t(value));
    return Unk_SV(0);
}

// $script::is-generator-good-timing
// @func 0x00530140
Unk_ScriptValue sub_0530140(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    Character* player = sub_0042de0(&args, g_1520710, g_1520714);
    return Unk_SV(player && sub_04b2da0(player));
}

// $script::get-push-object-ap
// @func 0x005301b0
Unk_ScriptValue sub_05301b0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    PushObject* object = sub_02da010(args.sub_0812890(g_1520710, g_1520714));
    Character* player = sub_0042de0(&args, g_1520710, g_1520714);
    if (!object || !player)
        return Unk_SV(0);
    Unk_AllocContext context = {11};
    auto* result = new (sub_0c81270(0x60, &context, 16)) BoundFrame();
    if (!args.sub_0811990(result))
        return Unk_SV(0);
    const Unk_Vec4 position = field<BoundFrame>(player, 0xd0).GetLocatorWs().m_pos;
    BoundFrame ap = object->sub_02db0f0(position);
    *result = ap;
    return Unk_SVPtr(result);
}

// $script::get-push-object-ap-no-binding
// @func 0x005302d0
Unk_ScriptValue sub_05302d0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    PushObject* object = sub_02da010(args.sub_0812890(g_1520710, g_1520714));
    Character* player = sub_0042de0(&args, g_1520710, g_1520714);
    if (!object || !player)
        return Unk_SV(0);
    Unk_AllocContext context = {11};
    auto* result = new (sub_0c81270(0x60, &context, 16)) BoundFrame();
    if (!args.sub_0811990(result))
        return Unk_SV(0);
    const Unk_Vec4 position = field<BoundFrame>(player, 0xd0).GetLocatorWs().m_pos;
    BoundFrame ap = object->sub_02db0f0(position);
    Unk_Binding binding;
    result->sub_0a7c150(binding);
    result->SetLocatorWs(ap.GetLocatorWs());
    return Unk_SVPtr(result);
}

// $script::get-adjusted-to-ground-ap
// @func 0x00530430
Unk_ScriptValue sub_0530430(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    auto* target = static_cast<BoundFrame*>(args.sub_0811b90(g_1520710, g_1520714));
    if (!target)
        return Unk_SV(0);
    Unk_AllocContext context = {11};
    auto* result = new (sub_0c81270(0x60, &context, 16)) BoundFrame();
    if (!args.sub_0811990(result))
        return Unk_SV(0);
    const Unk_Vec4 start(_mm_add_ps(target->GetLocatorWs().m_pos.m, _mm_setr_ps(0, 0.5f, 0, 0.5f)));
    const __m128 end = _mm_add_ps(target->GetLocatorWs().m_pos.m, _mm_setr_ps(-0.0f, -0.5f, -0.0f, -0.5f));
    Unk_ProbeResult hit{};
    hit.m_normal.m = _mm_setzero_ps();
    hit.m_t = -1.0f;
    sub_0923d00("", 0, "");
    Unk_ProbeFilter28 filter{};
    filter.m_layers = 0x10001a;
    const Unk_Vec4 dir(_mm_sub_ps(end, start.m));
    if (_SimpleProbe(&start, &dir, &hit, &filter, 0.0f, false, 0, 0.0f) >= 0.0f) {
        *result = *target;
        result->sub_0a7c000(_mm_blend_ps(result->GetLocatorWs().m_pos.m, hit.m_point.m, 2));
    } else {
        result = target;
    }
    return Unk_SVPtr(result);
}

// $script::push-object-start-lerp-to-position
// @func 0x00530650
Unk_ScriptValue sub_0530650(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    Process* object = args.sub_0812890(g_1520710, g_1520714);
    Character* player = sub_0042de0(&args, g_1520710, g_1520714);
    if (object && player) {
        if (void* component = field<void*>(player, 0x11a8))
            invokeSlot<void>(component, 0xe8, object);
    }
    return Unk_SV(0);
}

// $script::push-object-stop-lerp-to-position
// @func 0x005306f0
Unk_ScriptValue sub_05306f0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    Process* object = args.sub_0812890(g_1520710, g_1520714);
    Character* player = sub_0042de0(&args, g_1520710, g_1520714);
    if (object && player) {
        if (void* component = field<void*>(player, 0x11a8))
            invokeSlot<void>(component, 0xf0);
    }
    return Unk_SV(0);
}

// $script::player-can-be-executed?
// @func 0x00530a50
Unk_ScriptValue sub_0530a50(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    Process* process = static_cast<Process*>(args.sub_0812940(g_1520710, g_1520714));
    if (!process)
        return Unk_SV(0);
    Character* player = sub_046ef40(process);
    if (!player)
        return Unk_SV(0);
    return Unk_SV(invokeSlot<bool>(player, 0x970));
}

// $script::player-set-animated-backpack
// @func 0x00530ad0
Unk_ScriptValue sub_0530ad0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    Process* player = sub_049c950(static_cast<Process*>(args.sub_0812940(g_1520710, g_1520714)));
    Process* object = args.sub_08127e0(0, g_1520710, g_1520714);
    if (player && object)
        invokeSlot<void>(field<void*>(player, 0x11c0), 0x220, object);
    return Unk_SV(0);
}

// $script::player-clear-animated-backpack
// @func 0x00530b70
Unk_ScriptValue sub_0530b70(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    Process* player = sub_049c950(static_cast<Process*>(args.sub_0812940(g_1520710, g_1520714)));
    Process* object = args.sub_08127e0(0, g_1520710, g_1520714);
    if (player && object)
        invokeSlot<void>(field<void*>(player, 0x11c0), 0x228, object);
    return Unk_SV(0);
}

// $script::player-force-carry-child-walk
// @func 0x00530c10
Unk_ScriptValue sub_0530c10(int, Unk_ScriptValue*, const void*)
{
    const uint8_t value = 1;
    const int32_t duration = 0;
    sub_0bca420(0xfac21d92, g_15f5110 + 0x332, &value, 100, &duration, 1.0f);
    return Unk_SV(0);
}

// $script::fade-out-screen-damage-fx
// @func 0x00530c60
Unk_ScriptValue sub_0530c60(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    const float time = args.NextFloat(2.0f, g_1520714);
    const float rate = time < 0.001f ? 10000.0f : 1.0f / time;
    const I32 duration = 0;
    sub_0bca690(0x647d7fe6, reinterpret_cast<float*>(g_15f5110 + 0x334),
                &rate, 100, &duration, 1.0f);
    return Unk_SV(0);
}

// $script::set-player-listen-mode-settings-override
// @func 0x00530d70
Unk_ScriptValue sub_0530d70(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    const StringId32 id = args.NextStringId(g_1520710, g_1520714);
    Character* player = GetPlayer(args.sub_08119f0(0, g_1520714));
    if (player)
        field<StringId32>(player, 0x2de8) = id;
    return Unk_SV(0);
}

// $script::set-player-ik-mode-override
// @func 0x00530e00
Unk_ScriptValue sub_0530e00(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    const int32_t mode = args.sub_08119f0(0, g_1520714);
    const float value = args.NextFloat(0.20000000298023224f, g_1520714);
    Character* player = GetPlayer(args.sub_08119f0(0, g_1520714));
    if (player) {
        field<int32_t>(player, 0x2dec) = mode;
        field<float>(player, 0x2df0) = value;
    }
    return Unk_SV(0);
}

// $script::player-set-anim-phase-on-top-2-instances-of-base-layer
// @func 0x00530ea0
Unk_ScriptValue sub_0530ea0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    Process* player = sub_049c950(static_cast<Process*>(args.sub_0812940(g_1520710, g_1520714)));
    const float phase = args.NextFloat(0.0f, g_1520714);
    if (player) {
        auto* layer = sub_09fad80(sub_07dcc00(player));
        if (layer) {
            if (auto* top = sub_09fbd50(layer)) {
                sub_09e2e60(top, phase);
                if (auto* previous = sub_09cdf30(layer, top->m_164 - 1))
                    sub_09e2e60(previous, phase);
            }
        }
    }
    return Unk_SV(0);
}

// $script::show-key
// @func 0x00530f80
Unk_ScriptValue sub_0530f80(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    SettingSlot<uint32_t> value;
    value.value = args.NextStringId(g_1520710, g_1520714);
    TimedDuration duration;
    duration.value = 30;
    sub_0bca830(0x1452cfd3, reinterpret_cast<uint32_t*>(g_15f5110 + 0x33c), &value.value, 100, &duration.value, 1.0f);
    return Unk_SV(0);
}

// $script::player-has-health-kit
// @func 0x00531010
Unk_ScriptValue sub_0531010(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    Process* player = sub_049c950(static_cast<Process*>(args.sub_0812940(g_1520710, g_1520714)));
    if (!player || !field<void*>(player, 0x3e8))
        return Unk_SV(0);
    void* inventory = field<void*>(player, 0x11c0);
    if (!inventory)
        return Unk_SV(0);
    const uint32_t count = invokeSlot<uint32_t>(inventory, 0xa8, 0x21056c8bu) + sub_003fc00(inventory);
    return Unk_SV(count != 0);
}

// $script::is-player-vaulting?
// @func 0x005310c0
Unk_ScriptValue sub_05310c0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 0);
    Character* player = GetPlayer(0);
    if (!player || !invokeSlot<bool>(field<void*>(player, 0x10c8), 0xc8))
        return Unk_SV(0);
    void* action = invokeSlot<void*>(field<void*>(player, 0x10c8), 0x158);
    return Unk_SV(action && invokeSlot<bool>(action, 0xc8));
}

// [V] Consecutive 0x18-byte registration records starting at 0x15f54c0.
U32 g_15f5490, g_15f5494, g_15f5498, g_15f549c;
Unk_ScriptNativeRecord g_15f54c0[301];

static inline void RegisterPlayerNative(U32 index, const char* name, Unk_ScriptNativeFn fn)
{
    sub_0bc3b70(&g_15f54c0[index], &fn, StringToStringId(name, true));
}

// @func 0x005230b0
Unk_ScriptValue HosterPlayerWeapon(int argc, Unk_ScriptValue* argv, const void* self, bool wait)
{
    ScriptArgIterator args(argc, argv, self, 1);
    I32 mode = args.sub_08119f0(1, g_1520714);
    Process* caller = nullptr;
    I32 track = 0;
    if (mode && wait) {
        auto* group = sub_0762560(sub_0761c10(), -1);
        void* current = sub_0762610(sub_0761c10(), -1);
        if (group && current) {
            caller = sub_0773eb0(group);
            track = field<I16>(field<void*>(current, 0x18), 4);
        }
    }
    const char* description = "unknown";
    if (U32(mode) < 3) {
        static const char* const names[] = {"immediate", "fast", "slow"};
        description = names[mode];
    } else {
        RECON_ASSERT(false, "false", PLAYER_SCRIPT_FILE, "HolsterModeToString", 105);
    }
    sub_0776450(&g_1642b90, 1, "holster-player-weapon %s", description);
    auto target = Unk_NetHandleOf(sub_04ab0c0(0));
    ScriptMessage message;
    message.params[0] = {(U32)mode, 0, 2};
    sub_0becb20(Unk_AsBoxed(&message.params[1]), Unk_NetHandleOf(caller));
    message.setId(2, track);
    sub_0a71ca0(&message.result, nullptr, 0, 0x2e0a4317, target.m_pRec, target.m_id,
                message.params, message.params + 1, message.params + 2, message.params + 3);
    if ((U8)message.result.m_value && caller) {
        RECON_ASSERT(mode != 0, "mode != DC::kHolsterModeImmediate", PLAYER_SCRIPT_FILE, "HosterPlayerWeapon", 142);
        sub_07748e0();
        sub_0bbd5a0(argv);
    }
    return Unk_SV(0);
}

// $script::wait-holster-player-weapon
// @func 0x00523330
Unk_ScriptValue sub_0523330(int argc, Unk_ScriptValue* argv, const void* self)
{
    return HosterPlayerWeapon(argc, argv, self, true);
}

// $script::holster-player-weapon
// @func 0x00523340
Unk_ScriptValue sub_0523340(int argc, Unk_ScriptValue* argv, const void* self)
{
    return HosterPlayerWeapon(argc, argv, self, false);
}

// $script::override-aim-fov
// @func 0x00523420
Unk_ScriptValue sub_0523420(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    field<float>(g_15f5110, 0xbc) = args.NextFloat(0, g_1520714);
    return Unk_SV(0);
}

// $script::reset-aim-fov
// @func 0x00523480
Unk_ScriptValue sub_0523480(int, Unk_ScriptValue*, const void*)
{
    field<float>(g_15f5110, 0xbc) = -1;
    return Unk_SV(0);
}

// $script::player-in-region?
// @func 0x005237d0
Unk_ScriptValue sub_05237d0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    U32 region = args.sub_0811bf0(g_1520710, g_1520714);
    I32 pad = args.sub_08119f0(2, g_1520714);
    if (!region)
        return Unk_SV(0);
    auto* p = GetPlayer(sub_08147e0(pad));
    if (!p)
        return Unk_SV(0);
    bool inside = sub_07e29d0(p, region);
    sub_0776450(&g_1642b90, 3, "player-in-region? %s", inside ? "#t" : "#f");
    return Unk_SV(inside);
}

// $script::player-is-aiming?
// @func 0x005239f0
Unk_ScriptValue sub_05239f0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 0);
    return Unk_SV(sub_04a5350(0));
}

// $script::player-disable-melee-swarmed
// @func 0x00524810
Unk_ScriptValue sub_0524810(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 0);
    U8 value = 1;
    I32 duration = 0;
    sub_0bca420(0xd09848fe, g_15f5110 + 0x2f3, &value, 100, &duration, 1);
    return Unk_SV(0);
}

// $script::set-player-infinite-ammo
// @func 0x005251d0
Unk_ScriptValue sub_05251d0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    U8 setting = args.sub_08119d0(false, g_1520714);
    sub_0bc9f30(g_15f5110 + 0x39, &setting, 1, GetContextProcess(), 1);
    return Unk_SV(0);
}

// $script::set-player-draw-weapon-in-combat-tension
// @func 0x00525250
Unk_ScriptValue sub_0525250(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    U8 setting = args.sub_08119d0(false, g_1520714);
    U8 initial = 0;
    sub_0bcb980(g_15f5110 + 0x59, &initial);
    sub_0bc9f30(g_15f5110 + 0x59, &setting, 1, GetContextProcess(), 1);
    return Unk_SV(0);
}

// $script::player-force-aiming
// @func 0x00525830
Unk_ScriptValue sub_0525830(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    bool flag = args.sub_08119d0(false, g_1520714);
    auto* process = args.sub_0812670(g_1520710, g_1520714);
    if (process) {
        U8* setting = g_15f5110 + 2;
        if (flag) {
            U8 value = 1;
            sub_0bc9f30(setting, &value, 100, process, 1);
        } else {
            sub_0bca9e0(setting, process);
        }
    }
    return Unk_SV(0);
}

// $script::player-force-aiming-time
// @func 0x005258f0
Unk_ScriptValue sub_05258f0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    float time = args.NextFloat(-1, g_1520714);
    if (time < 0)
        args.sub_08118f0("player-force-aiming-time : invalid time specified\n");
    else {
        U8 value = 1;
        I32 duration = (I32)(time * 300);
        sub_0bca420(0xfdcb8c4, g_15f5110 + 2, &value, 100, &duration, 1);
    }
    return Unk_SV(0);
}

// $script::player-force-scope-zoom
// @func 0x005259b0
Unk_ScriptValue sub_05259b0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    bool flag = args.sub_08119d0(false, g_1520714);
    auto* process = args.sub_0812670(g_1520710, g_1520714);
    if (process) {
        U8* setting = g_15f5110 + 3;
        if (flag) {
            U8 value = 1;
            sub_0bc9f30(setting, &value, 100, process, 1);
        } else {
            sub_0bca9e0(setting, process);
        }
    }
    return Unk_SV(0);
}

// $script::set-swim-drag-multiplier
// @func 0x005264e0
Unk_ScriptValue sub_05264e0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    if (argc == 1)
        sub_0479060(args.NextFloat(0, g_1520714));
    return Unk_SV(0);
}

// $script::weapon-set-reset
// @func 0x00526820
Unk_ScriptValue sub_0526820(int, Unk_ScriptValue*, const void*)
{
    sub_06517a0();
    return Unk_SV(0);
}

// $script::player-initiate-melee
// @func 0x00527150
Unk_ScriptValue sub_0527150(int, Unk_ScriptValue*, const void*)
{
    g_15f5110[0x1ab] = 1;
    return Unk_SV(0);
}

// $script::get-melee-teach-dest
// @func 0x005272f0
Unk_ScriptValue sub_05272f0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 0);
    auto* p = sub_0042ee0(&args, 0, g_1520714);
    if (!p)
        return Unk_SV(0);
    Unk_AllocContext ctx = {11};
    auto* dest = new (sub_0c81270(0x60, &ctx, 16)) BoundFrame(p->m_boundFrame);
    if (!args.sub_0811990(dest))
        return Unk_SV(0);
    auto pos = dest->GetLocatorWs().m_pos.m;
    auto dir = forwardVector(dest->GetLocatorWs().m_rot.m);
    dest->sub_0a7c000(Unk_Vec4(_mm_add_ps(pos, _mm_add_ps(dir, dir))));
    return Unk_SVPtr(dest);
}

// $script::player-has-weapon-and-ammo?
// @func 0x00529070
Unk_ScriptValue sub_0529070(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    U32 id = args.NextStringId(g_1520710, g_1520714);
    auto* p = sub_0042ee0(&args, 0, g_1520714);
    auto* item = p ? invokeSlot<void*>(field<void*>(p, 0x1088), 0x118, id) : nullptr;
    if (!item)
        return Unk_SV(0);
    U32 count = invokeSlot<U32>(item, 0x6b8);
    auto* inventory = field<void*>(p, 0x11c0);
    U32 type = invokeSlot<U32>(item, 0x6b0);
    count += invokeSlot<U32>(inventory, 0xa8, type);
    return Unk_SV((I32)count > 0);
}

// $script::player-has-weapon-and-no-ammo?
// @func 0x00529150
Unk_ScriptValue sub_0529150(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    U32 id = args.NextStringId(g_1520710, g_1520714);
    auto* p = sub_0042ee0(&args, 0, g_1520714);
    auto* item = p ? invokeSlot<void*>(field<void*>(p, 0x1088), 0x118, id) : nullptr;
    if (!item)
        return Unk_SV(0);
    U32 count = invokeSlot<U32>(item, 0x6b8);
    auto* inventory = field<void*>(p, 0x11c0);
    U32 type = invokeSlot<U32>(item, 0x6b0);
    count += invokeSlot<U32>(inventory, 0xa8, type);
    return Unk_SV((I32)count == 0);
}

// $script::player-get-selected-weapon
// @func 0x00529230
Unk_ScriptValue sub_0529230(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    auto* p = sub_0042ee0(&args, 0, g_1520714);
    auto* selected = p ? invokeSlot<void*>(p, 0x718) : nullptr;
    return Unk_SV(selected ? sub_06c0f30(selected) : 0);
}

// $script::player-has-weapon?
// @func 0x005292b0
Unk_ScriptValue sub_05292b0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    U32 id = args.NextStringId(g_1520710, g_1520714);
    auto* p = sub_0042ee0(&args, 0, g_1520714);
    if (p && invokeSlot<void*>(field<void*>(p, 0x1088), 0x118, id))
        return Unk_SV(1);
    return Unk_SV(0);
}

// $script::player-has-weapon-in-inventory?
// @func 0x00529350
Unk_ScriptValue sub_0529350(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    U32 id = args.NextStringId(g_1520710, g_1520714);
    auto* p = sub_0042ee0(&args, 0, g_1520714);
    if (!p)
        return Unk_SV(0);
    auto* entry = invokeSlot<U8*>(field<void*>(p, 0x1088), 0x420, id);
    return Unk_SV(entry && entry[0x28]);
}

// $script::player-has-slot?
// @func 0x005293f0
Unk_ScriptValue sub_05293f0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    I32 id = args.sub_08119f0(0, g_1520714);
    auto* p = sub_0042ee0(&args, 0, g_1520714);
    if (!p)
        return Unk_SV(0);
    return Unk_SV(invokeSlot<bool>(field<void*>(p, 0x1088), 0x448, id));
}

// $script::player-get-weapon-in-slot
// @func 0x00529480
Unk_ScriptValue sub_0529480(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    I32 index = args.sub_08119f0(-1, g_1520714);
    auto* p = sub_0042ee0(&args, 0, g_1520714);
    auto* selected = p ? invokeSlot<void*>(field<void*>(p, 0x1088), 0x108, index) : nullptr;
    return Unk_SV(selected ? sub_06c0f30(selected) : 0);
}

// $script::player-base-get-weapon-in-slot
// @func 0x00529520
Unk_ScriptValue sub_0529520(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    I32 index = args.sub_08119f0(-1, g_1520714);
    auto* process = args.sub_0812670(g_1520710, g_1520714);
    auto* p = sub_046ef40(process);
    auto* item = p ? invokeSlot<void*>(p, 0x998, index) : nullptr;
    return Unk_SV(item ? sub_06c0f30(item) : 0);
}

// $script::player-disable-auto-reload
// @func 0x00529790
Unk_ScriptValue sub_0529790(int, Unk_ScriptValue*, const void*)
{
    U8* setting = &g_15f7698;
    U8 initial = 0;
    sub_0bcb980(setting, &initial);
    U8 value = 1;
    I32 duration = 0;
    sub_0bca420(0x9936b3c3, setting, &value, 100, &duration, 1.0f);
    return Unk_SV(0);
}

// $script::give-player-weapon
// @func 0x00529850
Unk_ScriptValue sub_0529850(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    U32 id = args.NextStringId(g_1520710, g_1520714);
    I32 amount = args.sub_08119f0(-1, g_1520714);
    I32 mode = args.sub_08119f0(0, g_1520714);
    auto* p = sub_0042ee0(&args, 0, g_1520714);
    bool flag = args.sub_08119d0(false, g_1520714);
    I32 level = args.sub_08119f0(0, g_1520714);
    if (amount < 0) {
        amount = sub_06825c0(id);
        if (amount < 0)
            amount = 0;
        if (g_15198f8.sub_00727f0() >= 5) {
            float scale = *(const float*)(g_15198f8.sub_0072830() + 0x7c);
            amount = _mm_cvttss_si32(_mm_ceil_ss(_mm_setzero_ps(), _mm_set_ss(float(amount) * scale)));
        }
    }
    if (!p)
        return Unk_SV(0);
    I32 request[10] = {(I32)id, amount, 0, 0, 0, level ? 3 : 0, -1, level, 0, 0};
    ScriptMessage message;
    message.params[0].m_type = 9;
    sub_0becb40((void**)&message.params[0].m_value, request);
    message.params[1] = {(U32)mode, 0, 2};
    message.setBool(2, flag);
    message.send(p, 0xfb1091a3);
    return Unk_SV(0);
}

// $script::give-player-weapon-inhands
// @func 0x00529a70
Unk_ScriptValue sub_0529a70(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    U32 id = args.NextStringId(g_1520710, g_1520714);
    I32 amount = args.sub_08119f0(-1, g_1520714);
    I32 mode = args.sub_08119f0(0, g_1520714);
    auto* p = sub_0042ee0(&args, 0, g_1520714);
    bool flag = args.sub_08119d0(false, g_1520714);
    I32 level = args.sub_08119f0(0, g_1520714);
    if (amount < 0) {
        amount = sub_06825c0(id);
        if (amount < 0)
            amount = 0;
        if (g_15198f8.sub_00727f0() >= 5) {
            float scale = *(const float*)(g_15198f8.sub_0072830() + 0x7c);
            amount = _mm_cvttss_si32(_mm_ceil_ss(_mm_setzero_ps(), _mm_set_ss(float(amount) * scale)));
        }
    }
    if (!p)
        return Unk_SV(0);
    I32 request[10] = {(I32)id, amount, 0, 0, 0, level ? 3 : 0, -1, level, 0, 0};
    ScriptMessage message;
    message.params[0].m_type = 9;
    sub_0becb40((void**)&message.params[0].m_value, request);
    message.params[1] = {(U32)mode, 0, 2};
    message.setBool(2, flag);
    Locator loc(_mm_setzero_ps(), _mm_setr_ps(0, 0, 0, 1));
    message.params[3].m_type = 12;
    sub_0becb40((void**)&message.params[3].m_value, &loc);
    Unk_Event ev;
    sub_0084f80(&ev, 0xfb1091a3, nullptr, 0, message.params,
                message.params + 1, message.params + 2, message.params + 3);
    for (I32 i = 0; i < 2; ++i) {
        RECON_ASSERT(ev.m_numParams < 64, "m_numParams < kMaxFixedParams",
                     "../../shared/src\\ndlib/process/event.h", "PushParam", 184);
        ev.m_params[ev.m_numParams++] = {1, 0, 1};
    }
    sub_0a72050(&ev, p, false);
    sub_0a72680(&ev);
    return Unk_SV(0);
}

// $script::give-player-weapon-upgrade
// @func 0x00529dd0
Unk_ScriptValue sub_0529dd0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 4);
    auto* p = sub_0042ee0(&args, 0, g_1520714);
    U32 id = args.sub_0811a90(0, g_1520714);
    U32 type = args.sub_0811a10(0, g_1520714);
    U32 level = args.sub_0811a10(0, g_1520714);
    if (p)
        invokeSlot<void>(field<void*>(p, 0x1088), 0x450, id, type, level);
    return Unk_SV(0);
}

// $script::make-free-slot-for-player-weapon
// @func 0x00529e80
Unk_ScriptValue sub_0529e80(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    U32 id = args.NextStringId(g_1520710, g_1520714);
    auto* p = sub_0042ee0(&args, 0, g_1520714);
    if (!p || !(id = sub_04e6c70(id)))
        return Unk_SV(0);
    if (auto* item = invokeSlot<void*>(field<void*>(p, 0x1088), 0x118, id))
        invokeSlot<void>(field<void*>(p, 0x1088), 0x220, item, false);
    return Unk_SV(0);
}

// $script::get-player-weapon-upgrade
// @func 0x00529f30
Unk_ScriptValue sub_0529f30(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 3);
    auto* p = sub_0042ee0(&args, 0, g_1520714);
    U32 id = args.sub_0811a90(0, g_1520714);
    U32 type = args.sub_0811a10(0, g_1520714);
    auto* entry = p ? invokeSlot<int8_t*>(field<void*>(p, 0x1088), 0x420, id) : nullptr;
    return Unk_SV(entry ? (U32)(I32)(entry + 8)[type] : 0);
}

// $script::get-player-weapon-upgrade-by-name
// @func 0x00529ff0
Unk_ScriptValue sub_0529ff0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 3);
    auto* process = args.sub_0812670(g_1520710, g_1520714);
    U32 id = args.sub_0811a90(0, g_1520714);
    U32 type = args.sub_0811a10(0, g_1520714);
    auto* p = sub_049c950(process);
    auto* entry = p ? invokeSlot<int8_t*>(field<void*>(p, 0x1088), 0x420, id) : nullptr;
    return Unk_SV(entry ? (entry + 8)[type] : -1);
}

// $script::get-weapon-upgrade-cost
// @func 0x0052a0b0
Unk_ScriptValue sub_052a0b0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 3);
    U32 id = args.sub_0811a90(0, g_1520714);
    I32 type = args.sub_0811a10(0, g_1520714);
    int8_t level = args.sub_0811a10(0, g_1520714);
    return Unk_SV(sub_06c4160(id, type, level));
}

// $script::give-player-ammo
// @func 0x0052a1b0
Unk_ScriptValue sub_052a1b0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 0);
    auto* p = sub_0042ee0(&args, 0, g_1520714);
    U32 id = args.sub_0811a90(0, g_1520714);
    I32 amount = args.sub_08119f0(1000, g_1520714);
    bool a = args.sub_08119d0(false, g_1520714);
    bool b = args.sub_08119d0(false, g_1520714);
    if (p) {
        void* inventory = field<void*>(p, 0x11c0);
        if (id)
            invokeSlot<void>(inventory, 0x80, id, amount, a, b, 0);
        else
            invokeSlot<void>(inventory, 0x88, 0, amount, a);
    }
    return Unk_SV(0);
}

// $script::get-player-total-ammo
// @func 0x0052a2a0
Unk_ScriptValue sub_052a2a0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 0);
    auto* p = sub_0042ee0(&args, 0, g_1520714);
    U32 id = args.sub_0811a90(0, g_1520714);
    I32 count = 0;
    if (p && id) {
        count = invokeSlot<U32>(field<void*>(p, 0x11c0), 0xa8, id);
        if (auto* stored = invokeSlot<U32*>(field<void*>(p, 0x1088), 0x430, id))
            count += stored[1];
    }
    return Unk_SV(count);
}

// $script::get-player-max-ammo
// @func 0x0052a360
Unk_ScriptValue sub_052a360(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 0);
    auto* p = sub_0042ee0(&args, 0, g_1520714);
    U32 id = args.sub_0811a90(0, g_1520714);
    return Unk_SV(p && id ? invokeSlot<I32>(field<void*>(p, 0x11c0), 0xb8, id) : 0);
}

// $script::get-player-weapon-clip-size
// @func 0x0052a3f0
Unk_ScriptValue sub_052a3f0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 0);
    auto* p = sub_0042ee0(&args, 0, g_1520714);
    U32 id = args.sub_0811a90(0, g_1520714);
    if (!p || !id)
        return Unk_SV(0);
    auto* entry = invokeSlot<U8*>(field<void*>(p, 0x1088), 0x420, id);
    if (!entry)
        return Unk_SV(0);
    Unk_WeaponUpgrades upgrades;
    memcpy(upgrades.m_levels, entry + 8, sizeof(upgrades.m_levels));
    upgrades.m_extraClip = 0;
    return Unk_SV(sub_06c47a0(id, &upgrades));
}

// $script::remove-player-weapon
// @func 0x0052a4c0
Unk_ScriptValue sub_052a4c0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    U32 id = args.NextStringId(g_1520710, g_1520714);
    auto* p = sub_0042ee0(&args, 0, g_1520714);
    if (!p)
        return Unk_SV(0);
    if (auto* item = invokeSlot<void*>(field<void*>(p, 0x1088), 0x118, id))
        invokeSlot<void>(field<void*>(p, 0x1088), 0x220, item, true);
    return Unk_SV(0);
}

// $script::player-aim-at-attach-point
// @func 0x0052a570
Unk_ScriptValue sub_052a570(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    auto* target = args.sub_0812890(g_1520710, g_1520714);
    SettingSlot<U32> id;
    id.value = args.NextStringId(g_1520710, g_1520714);
    auto handle = Unk_NetHandleOf(target);
    // Only the id selects the default; a null target still clears the handle [V 0x52a5dc-0x52a5f0].
    if (!id.value)
        id.value = 0x9c4fb3b0;
    TimedDuration duration;
    duration.value = 0;
    sub_0bca830(0xa60ee080, (U32*)(g_15f5110 + 0x228), &id.value, 100, &duration.value, 1);
    field<Unk_ProcessHandleRec*>(g_15f5110, 0x218) = handle.m_pRec;
    field<U32>(g_15f5110, 0x220) = handle.m_id;
    return Unk_SV(0);
}

// $script::player-remove-weapons
// @func 0x0052a660
Unk_ScriptValue sub_052a660(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 0);
    auto* p = sub_0042ee0(&args, 0, g_1520714);
    if (p)
        invokeSlot<void>(field<void*>(p, 0x1088), 0x218, 1);
    return Unk_SV(0);
}

// $script::force-collision-for-aim-focus
// @func 0x0052a760
Unk_ScriptValue sub_052a760(int, Unk_ScriptValue*, const void*)
{
    U8* setting = g_15f5110 + 0x11f;
    U8 value = 1;
    I32 duration = 0;
    sub_0bca420(0x4d95edb1, setting, &value, 100, &duration, 1.0f);
    return Unk_SV(0);
}

// $script::player-auto-aim
// @func 0x0052a850
Unk_ScriptValue sub_052a850(int, Unk_ScriptValue*, const void*)
{
    U8* setting = g_15f5110 + 0x211;
    U8 value = 1;
    I32 duration = 0;
    sub_0bca420(0x9c5069bd, setting, &value, 100, &duration, 1.0f);
    return Unk_SV(0);
}

// $script::player-take-melee-damage
// @func 0x0052aab0
Unk_ScriptValue sub_052aab0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    auto* target = args.sub_0812890(g_1520710, g_1520714);
    I32 damage = args.sub_08119f0(0, g_1520714);
    if (!target)
        return Unk_SV(0);
    alignas(16) U8 data[0x9c0];
    auto* event = (Unk_NetAttack*)data;
    sub_003c350(event, 1);
    *(void* const**)data = g_14b3110 + 2;
    field<U32>(data, 0x87c) = 0;
    sub_05e2ff0(data + 0x880);
    data[0x888] = 0;
    data[0x889] &= 0xc0;
    event->m_attackerRec = target->m_pHandle;
    event->m_attackerId = target->field_8c;
    event->m_damage = damage;
    field<U32>(data, 0x850) = invokeSlot<void*>(target, 0x4b8)
        ? invokeSlot<U32>(invokeSlot<void*>(target, 0x4b8), 0) : 0;
    auto h = Unk_NetHandleOf(sub_04ab0c0(0));
    sub_003c800(event, h.m_pRec, h.m_id);
    sub_003c7e0(event);
    return Unk_SV(0);
}

// $script::player-take-crossbow-damage
// @func 0x0052ac00
Unk_ScriptValue sub_052ac00(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    auto* target = args.sub_0812890(g_1520710, g_1520714);
    I32 damage = args.sub_08119f0(0, g_1520714);
    if (!target)
        return Unk_SV(0);
    alignas(16) U8 data[0x9c0];
    auto* event = (Unk_NetAttack*)data;
    sub_003c350(event, 0);
    *(void* const**)data = g_1476240 + 2;
    sub_0a7b8e0((BoundFrame*)(data + 0x880));
    field<U32>(data, 0x8e0) = 1;
    memset(data + 0x8f0, 0, 0xc4);
    event->field_9b4 &= 0xfc00;
    const Unk_ProcessHandle attacker = {target->m_pHandle, target->field_8c};
    event->m_attackerRec = attacker.m_pRec;
    event->m_attackerId = attacker.m_id;
    event->m_sourceWeaponId = 0x94b0435b;
    event->m_damage = damage;
    field<U32>(data, 0x850) = invokeSlot<void*>(target, 0x4b8)
        ? invokeSlot<U32>(invokeSlot<void*>(target, 0x4b8), 0) : 0;
    field<U32>(data, 0x8e0) = 5;
    sub_003d290(event, sub_04ab0c0(0));
    sub_003c7e0(event);
    return Unk_SV(0);
}

// $script::player-disable-blindfire-targeting
// @func 0x0052b660
Unk_ScriptValue sub_052b660(int, Unk_ScriptValue*, const void*)
{
    U8* setting = g_15f5110 + 0x16d;
    U8 initial = 0;
    sub_0bcb980(setting, &initial);
    U8 value = 1;
    I32 duration = 0;
    sub_0bca420(0xef77b6e7, setting, &value, 100, &duration, 1.0f);
    return Unk_SV(0);
}

// $script::player-no-reload
// @func 0x0052c250
Unk_ScriptValue sub_052c250(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 0);
    auto* p = sub_0042ee0(&args, 0, g_1520714);
    if (invokeSlot<I32>(field<void*>(p, 0x1088), 0x90) != -3) {
        auto* item = invokeSlot<void*>(p, 0x718);
        if (item && !invokeSlot<I32>(item, 0x6b8)) {
            U32 id = invokeSlot<U32>(item, 0x6b0);
            if (!invokeSlot<I32>(field<void*>(p, 0x11c0), 0xa8, id))
                invokeSlot<void>(field<void*>(p, 0x11c0), 0x80, id, 1, true, false, 0);
            invokeSlot<void>(item, 0x6e0, p);
        }
    }
    U8 value = 1;
    I32 duration = 0;
    sub_0bca420(0xebfe460d, g_15f5110 + 0x3d, &value, 100, &duration, 1);
    return Unk_SV(0);
}

// $script::player-disable-melee
// @func 0x0052c460
Unk_ScriptValue sub_052c460(int, Unk_ScriptValue*, const void*)
{
    U8* setting = g_15f5110 + 0x177;
    U8 value = 1;
    I32 duration = 0;
    sub_0bca420(0x38040704, setting, &value, 100, &duration, 1.0f);
    return Unk_SV(0);
}

// $script::set-player-no-igc-kill-grenade
// @func 0x0052c4b0
Unk_ScriptValue sub_052c4b0(int, Unk_ScriptValue*, const void*)
{
    U8* setting = g_15f5110 + 0x173;
    *setting = 1;
    U8 value = 1;
    I32 duration = 0;
    sub_0bca420(0x738fa5b2, setting, &value, 100, &duration, 1.0f);
    return Unk_SV(0);
}

// $script::player-fire-weapon-at-reticle
// @func 0x0052c500
Unk_ScriptValue sub_052c500(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 0);
    auto* p = sub_0042ee0(&args, 0, g_1520714);
    bool flag = args.sub_08119d0(false, g_1520714);
    if (p) {
        auto* control = field<void*>(p, 0x1090);
        Unk_Vec4 forward(forwardVector(p->m_boundFrame.GetLocatorWs().m_rot.m));
        invokeSlot<void>(control, 0x68, &forward, 0, 0, 0.0f, 0.0f, 180.0f, 180.0f);
        invokeSlot<void>(field<void*>(p, 0x1098), 0x58, flag);
        invokeSlot<void>(field<void*>(p, 0x1090), 0x78);
    }
    return Unk_SV(0);
}

// $script::draw-reticle
// @func 0x0052c650
Unk_ScriptValue sub_052c650(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 0);
    g_15e1f70[0].sub_04b8d20(0, 1, 1, 1);
    return Unk_SV(0);
}

// $script::player-hide-weapons
// @func 0x0052c840
Unk_ScriptValue sub_052c840(int, Unk_ScriptValue*, const void*)
{
    U8* setting = g_15f5110 + 0x179;
    U8 value = 1;
    I32 duration = 0;
    sub_0bca420(0x15b08523, setting, &value, 100, &duration, 1.0f);
    return Unk_SV(0);
}

// $script::player-hide-long-weapons
// @func 0x0052c890
Unk_ScriptValue sub_052c890(int, Unk_ScriptValue*, const void*)
{
    U8* setting = g_15f5110 + 0x17a;
    U8 value = 1;
    I32 duration = 0;
    sub_0bca420(0xc92630f2, setting, &value, 100, &duration, 1.0f);
    return Unk_SV(0);
}

// $script::player-on-narrow-edge
// @func 0x0052c930
Unk_ScriptValue sub_052c930(int, Unk_ScriptValue*, const void*)
{
    U8* setting = g_15f5110 + 0x16e;
    U8 value = 1;
    I32 duration = 0;
    sub_0bca420(0x3385fa01, setting, &value, 100, &duration, 1.0f);
    return Unk_SV(0);
}

// $script::player-disable-brutal-melee
// @func 0x0052caf0
Unk_ScriptValue sub_052caf0(int, Unk_ScriptValue*, const void*)
{
    U8* setting = g_15f5110 + 0x16f;
    U8 value = 1;
    I32 duration = 0;
    sub_0bca420(0x8e83955a, setting, &value, 100, &duration, 1.0f);
    return Unk_SV(0);
}

// $script::player-set-dyno-jump-aim-angle
// @func 0x0052cb40
Unk_ScriptValue sub_052cb40(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    float angle = args.NextFloat(0, g_1520714);
    if (argc > 0) {
        I32 duration = 0;
        sub_0bca690(0xc5df59ce, (float*)(g_15f5110 + 0x104), &angle, 100, &duration, 1);
    }
    return Unk_SV(0);
}

// $script::player-disallow-long-gun
// @func 0x0052cdf0
Unk_ScriptValue sub_052cdf0(int, Unk_ScriptValue*, const void*)
{
    U8* setting = g_15f5110 + 0x2ff;
    U8 value = 0;
    I32 duration = 0;
    sub_0bca420(0xf66beb2f, setting, &value, 100, &duration, 1.0f);
    return Unk_SV(0);
}

// $script::player-instant-draw-weapon
// @func 0x0052ce40
Unk_ScriptValue sub_052ce40(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    bool flag = args.sub_08119d0(false, g_1520714);
    auto* p = sub_0042ee0(&args, 0, g_1520714);
    if (argc > 0 && p) {
        if (flag)
            invokeSlot<void>(field<void*>(p, 0x1088), 0x188);
        else
            invokeSlot<void>(field<void*>(p, 0x1088), 0x180);
    }
    return Unk_SV(0);
}

// $script::player-instant-draw-consumable
// @func 0x0052cee0
Unk_ScriptValue sub_052cee0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    U32 id = args.NextStringId(g_1520710, g_1520714);
    auto* p = sub_0042ee0(&args, 0, g_1520714);
    if (argc > 0 && p)
        invokeSlot<void>(field<void*>(p, 0x1088), 0x3e0, id, 0, 0);
    return Unk_SV(0);
}

// $script::player-draw-weapon
// @func 0x0052cf80
Unk_ScriptValue sub_052cf80(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    bool flag = args.sub_08119d0(false, g_1520714);
    auto* p = sub_0042ee0(&args, 0, g_1520714);
    if (argc > 0 && p) {
        if (flag)
            invokeSlot<void>(field<void*>(p, 0x1088), 0xe0, 0);
        else
            invokeSlot<void>(field<void*>(p, 0x1088), 0xd8, 0);
    }
    return Unk_SV(0);
}

// $script::player-disallow-weapon-slots
// @func 0x0052d0a0
Unk_ScriptValue sub_052d0a0(int argc, Unk_ScriptValue* argv, const void* self)
{
    U32 mask = 0;
    for (I32 i = 0; i < argc; ++i)
        mask |= 1u << (argv[i].m_u32 & 31);
    I32 value = (I32)mask, duration = 0;
    sub_0bca5c0(0xb1a01483, (I32*)(g_15f5110 + 0x324), &value, 100, &duration, 1);
    return Unk_SV(0);
}

// $script::player-draw-weapon-by-id
// @func 0x0052d110
Unk_ScriptValue sub_052d110(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    U32 id = args.NextStringId(g_1520710, g_1520714);
    auto* p = sub_0042ee0(&args, 0, g_1520714);
    if (!p)
        return Unk_SV(0);
    return Unk_SV(invokeSlot<bool>(field<void*>(p, 0x1088), 0xf8, id));
}

// $script::player-instant-draw-weapon-by-id
// @func 0x0052d1a0
Unk_ScriptValue sub_052d1a0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    U32 id = args.NextStringId(g_1520710, g_1520714);
    auto* p = sub_0042ee0(&args, 0, g_1520714);
    if (!p)
        return Unk_SV(0);
    return Unk_SV(invokeSlot<bool>(field<void*>(p, 0x1088), 0x100, id));
}

// $script::player-aim-time
// @func 0x0052d610
Unk_ScriptValue sub_052d610(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 0);
    auto* p = sub_0042ee0(&args, 0, g_1520714);
    if (!p)
        return Unk_SV(0);
    BoxedResult response;
    sendMessage(response, p, 0xb5e780aa);
    return Unk_SV((U32)response.m_value);
}

// $script::player-clip-percent-full
// @func 0x0052d7b0
Unk_ScriptValue sub_052d7b0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 0);
    auto* p = sub_0042ee0(&args, 0, g_1520714);
    auto* current = p ? invokeSlot<void*>(p, 0x718) : nullptr;
    if (!current)
        return Unk_SV(0);
    float count = invokeSlot<I32>(current, 0x6b8);
    return Unk_SVFloat(count / invokeSlot<I32>(current, 0x6c0));
}

// $script::player-weapon-num-bullets
// @func 0x0052d860
Unk_ScriptValue sub_052d860(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    auto* p = sub_0042ee0(&args, 0, g_1520714);
    bool flag = args.sub_08119d0(false, g_1520714);
    auto* current = p ? invokeSlot<void*>(p, 0x718) : nullptr;
    if (!current)
        return Unk_SV(0);
    U32 count = invokeSlot<U32>(current, 0x6b8);
    if (flag) {
        auto* inventory = field<void*>(p, 0x11c0);
        U32 id = invokeSlot<U32>(current, 0x6b0);
        count += invokeSlot<U32>(inventory, 0xa8, id);
    }
    return Unk_SV((I32)count);
}

// $script::enable-melee-spline
// @func 0x0052e3e0
Unk_ScriptValue sub_052e3e0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    SettingSlot<U32> id;
    id.value = args.NextStringId(g_1520710, g_1520714);
    auto* setting = (U32*)(g_15f8988 + 0x30);
    SettingSlot<U32> initial;
    initial.value = 0;
    sub_0bcbce0(setting, &initial.value);
    TimedDuration duration;
    duration.value = 0;
    sub_0bca830(0x3ff825f1, setting, &id.value, 100, &duration.value, 1);
    return Unk_SV(0);
}

// $script::player-shiv-durability
// @func 0x0052f310
Unk_ScriptValue sub_052f310(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    auto* p = sub_0042de0(&args, g_1520710, g_1520714);
    return Unk_SV(p ? invokeSlot<I32>(field<void*>(p, 0x11c0), 0xc0, 0x2ce414c0u) : 0);
}

// $script::player-update-weapon-upgrade-page
// @func 0x0052f690
Unk_ScriptValue sub_052f690(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    auto* p = sub_0042de0(&args, g_1520710, g_1520714);
    float value = args.NextFloat(1, g_1520714);
    if (!p)
        return Unk_SV(1);
    return Unk_SV(invokeSlot<bool>(field<void*>(p, 0x11c0), 0x210, value));
}

// $script::player-limb-is-dismembered?
// @func 0x00530790
Unk_ScriptValue sub_0530790(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    auto* process = args.sub_0812670(g_1520710, g_1520714);
    U32 id = args.NextStringId(g_1520710, g_1520714);
    auto* control = process ? invokeSlot<Unk_PlayerDismemberment*>(process, 0x780) : nullptr;
    if (!control)
        return Unk_SV(0);
    Unk_DismembermentHit hit;
    hit.m_kind = 0;
    hit.m_impulse.m = _mm_setzero_ps();
    hit.field_20 = 1;
    hit.field_21 = 1;
    hit.field_22 = 0;
    hit.m_limbId = id;
    return Unk_SV(sub_01ad890(control, &hit));
}

// $script::player-can-dismember-limb?
// @func 0x00530860
Unk_ScriptValue sub_0530860(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    auto* process = args.sub_0812670(g_1520710, g_1520714);
    U32 id = args.NextStringId(g_1520710, g_1520714);
    auto* control = process ? invokeSlot<Unk_PlayerDismemberment*>(process, 0x780) : nullptr;
    if (!control)
        return Unk_SV(0);
    Unk_DismembermentHit hit;
    hit.m_kind = 0;
    hit.m_impulse.m = _mm_setzero_ps();
    hit.field_20 = 1;
    hit.field_21 = 1;
    hit.field_22 = 0;
    hit.m_limbId = id;
    return Unk_SV(sub_01ad8d0(control, &hit));
}

// $script::player-dismember-limb
// @func 0x00530930
Unk_ScriptValue sub_0530930(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    auto* process = args.sub_0812670(g_1520710, g_1520714);
    U32 id = args.NextStringId(g_1520710, g_1520714);
    auto* impulse = (Unk_Vec4*)args.sub_0811b90(g_1647b94, g_1520714);
    U32 kind = args.NextStringId(g_1647b94, g_1520714);
    auto* control = process ? invokeSlot<Unk_PlayerDismemberment*>(process, 0x780) : nullptr;
    if (!control)
        return Unk_SV(0);
    Unk_DismembermentHit hit;
    hit.m_kind = 0;
    hit.m_impulse.m = _mm_setzero_ps();
    hit.field_20 = 1;
    hit.field_21 = 1;
    hit.field_22 = 0;
    hit.m_limbId = id;
    if (impulse)
        hit.m_impulse = *impulse;
    // The kind and field_20 are overwritten whether or not an impulse was given.
    hit.m_kind = kind;
    hit.field_20 = 0;
    return Unk_SV(control->sub_01adc90(&hit));
}

// $script::player-disable-friendly-fire
// @func 0x00530d20
Unk_ScriptValue sub_0530d20(int, Unk_ScriptValue*, const void*)
{
    U8* setting = g_15f5110 + 0x333;
    U8 value = 0;
    I32 duration = 0;
    sub_0bca420(0x4253c48f, setting, &value, 100, &duration, 1.0f);
    return Unk_SV(0);
}

// @func 0x00531150
void sub_0531150()
{
    g_15f5490 = 0;
    g_15f5494 = 150;
    g_15f5498 = 300;
    g_15f549c = 300;
    RegisterPlayerNative(0, "get-player-id", sub_0523040);
    RegisterPlayerNative(1, "wait-holster-player-weapon", sub_0523330);
    RegisterPlayerNative(2, "holster-player-weapon", sub_0523340);
    RegisterPlayerNative(3, "player-in-combat?", sub_0523350);
    RegisterPlayerNative(4, "set-tension-mode", sub_0523370);
    RegisterPlayerNative(5, "get-tension-mode", sub_05233d0);
    RegisterPlayerNative(6, "override-aim-fov", sub_0523420);
    RegisterPlayerNative(7, "reset-aim-fov", sub_0523480);
    RegisterPlayerNative(8, "player-has-snuck-away?", sub_05234a0);
    RegisterPlayerNative(9, "fall-to-death", sub_0523580);
    RegisterPlayerNative(10, "disable-fall-to-death", sub_05236b0);
    RegisterPlayerNative(11, "player-in-region?", sub_05237d0);
    RegisterPlayerNative(12, "player-in-state?", sub_05238a0);
    RegisterPlayerNative(13, "player-is-aiming?", sub_05239f0);
    RegisterPlayerNative(14, "player-in-cover?", sub_0523a40);
    RegisterPlayerNative(15, "disable-edge-grab", sub_0523ab0);
    RegisterPlayerNative(16, "player-force-edge-fall", sub_0523be0);
    RegisterPlayerNative(17, "is-move-mode-relaxed?", sub_0523c60);
    RegisterPlayerNative(18, "set-move-mode", sub_0523ce0);
    RegisterPlayerNative(19, "set-walk-type", sub_0523e30);
    RegisterPlayerNative(20, "set-run-type", sub_0523f80);
    RegisterPlayerNative(21, "set-walk-relaxed-type", sub_05240d0);
    RegisterPlayerNative(22, "set-run-relaxed-type", sub_0524250);
    RegisterPlayerNative(23, "set-sprint-relaxed-type", sub_05242e0);
    RegisterPlayerNative(24, "set-walk-uneasy-type", sub_0524370);
    RegisterPlayerNative(25, "set-run-uneasy-type", sub_0524400);
    RegisterPlayerNative(26, "set-sprint-tense-type", sub_0524490);
    RegisterPlayerNative(27, "set-super-sprint-tense-type", sub_0524520);
    RegisterPlayerNative(28, "set-crouch-walk-type", sub_05245b0);
    RegisterPlayerNative(29, "set-crouch-sprint-type", sub_0524640);
    RegisterPlayerNative(30, "set-run-tense-type", sub_05246d0);
    RegisterPlayerNative(31, "set-walk-tense-type", sub_0524770);
    RegisterPlayerNative(32, "player-disable-melee-swarmed", sub_0524810);
    RegisterPlayerNative(33, "force-distance-stop", sub_0524880);
    RegisterPlayerNative(34, "allow-back-jump-anywhere", sub_0524910);
    RegisterPlayerNative(35, "set-reverse-jump-enable", sub_05249a0);
    RegisterPlayerNative(36, "get-player-platform", sub_0524a30);
    RegisterPlayerNative(37, "player-force-jump-at", sub_0524b00);
    RegisterPlayerNative(38, "player-climbing-up?", sub_0524d60);
    RegisterPlayerNative(39, "player-facing-position?", sub_0524dd0);
    RegisterPlayerNative(40, "set-player-invincible", sub_05250b0);
    RegisterPlayerNative(41, "no-hit-reactions-when-invincible", sub_0525120);
    RegisterPlayerNative(42, "player-invincible?", sub_05251b0);
    RegisterPlayerNative(43, "set-player-infinite-ammo", sub_05251d0);
    RegisterPlayerNative(44, "set-player-draw-weapon-in-combat-tension", sub_0525250);
    RegisterPlayerNative(45, "kill-player", sub_05252f0);
    RegisterPlayerNative(46, "kill-player-no-anim-by-id", sub_0525400);
    RegisterPlayerNative(47, "kill-player-no-anim", sub_05255a0);
    RegisterPlayerNative(48, "player-go-ragdoll", sub_0525740);
    RegisterPlayerNative(49, "player-force-aiming", sub_0525830);
    RegisterPlayerNative(50, "player-force-aiming-time", sub_05258f0);
    RegisterPlayerNative(51, "player-force-scope-zoom", sub_05259b0);
    RegisterPlayerNative(52, "force-uboat-collision", sub_0525a70);
    RegisterPlayerNative(53, "player-run-speed", sub_0525ae0);
    RegisterPlayerNative(54, "disable-dyno-jump-fail-looks", sub_0525bc0);
    RegisterPlayerNative(55, "enable-dyno-jump-fail-looks", sub_0525c00);
    RegisterPlayerNative(56, "disable-force-ledge-drop", sub_0525c40);
    RegisterPlayerNative(57, "set-cover-push-back-dist", sub_0525c90);
    RegisterPlayerNative(58, "swim-enable", sub_0525d60);
    RegisterPlayerNative(59, "swim-disable", sub_0525d70);
    RegisterPlayerNative(60, "dive-enable", sub_0525d80);
    RegisterPlayerNative(61, "dive-disable", sub_0525d90);
    RegisterPlayerNative(62, "swim-allow-stand-on-bottom", sub_0525da0);
    RegisterPlayerNative(63, "swim-disallow-stand-on-bottom", sub_0525de0);
    RegisterPlayerNative(64, "force-player-swim", sub_0525e00);
    RegisterPlayerNative(65, "player-swimming?", sub_0525e50);
    RegisterPlayerNative(66, "player-diving?", sub_0525ec0);
    RegisterPlayerNative(67, "player-water-over-head?", sub_0525f30);
    RegisterPlayerNative(68, "player-swim-carry", sub_0525fe0);
    RegisterPlayerNative(69, "player-swim-flow", sub_05260b0);
    RegisterPlayerNative(70, "get-player-breath-level", sub_0526160);
    RegisterPlayerNative(71, "set-player-breath-level", sub_05261e0);
    RegisterPlayerNative(72, "set-player-breath-settings-id", sub_0526270);
    RegisterPlayerNative(73, "player-set-max-swim-depth", sub_0526300);
    RegisterPlayerNative(74, "set-player-scripted-crouch-mode", sub_05263d0);
    RegisterPlayerNative(75, "is-player-crouched?", sub_0526460);
    RegisterPlayerNative(76, "set-swim-drag-multiplier", sub_05264e0);
    RegisterPlayerNative(77, "create-belt-attachment", sub_0526540);
    RegisterPlayerNative(78, "weapon-set-reset", sub_0526820);
    RegisterPlayerNative(79, "player-pushing-object?", sub_0526830);
    RegisterPlayerNative(80, "player-climb-up", sub_05268f0);
    RegisterPlayerNative(81, "player-hanging-near-spawner?", sub_0526930);
    RegisterPlayerNative(82, "player-get-closest-edge-bound-frame", sub_0526ab0);
    RegisterPlayerNative(83, "player-disable-jump-from-edge", sub_0526ca0);
    RegisterPlayerNative(84, "player-force-shorter-jumps", sub_0526cf0);
    RegisterPlayerNative(85, "player-disable-flat-jump", sub_0526d40);
    RegisterPlayerNative(86, "player-force-hard-land", sub_0526d90);
    RegisterPlayerNative(87, "player-disable-cover", sub_0526de0);
    RegisterPlayerNative(88, "player-disable-ledge-grab", sub_0526e30);
    RegisterPlayerNative(89, "disable-vault-to-edge", sub_0526e80);
    RegisterPlayerNative(90, "player-disable-controls", sub_0526ed0);
    RegisterPlayerNative(91, "player-disable-controls-explicit", sub_0526f20);
    RegisterPlayerNative(92, "player-disable-no-target-jumps", sub_0526f70);
    RegisterPlayerNative(93, "player-enable-orient-to-edge-mode", sub_0526fc0);
    RegisterPlayerNative(94, "player-enable-orient-to-edge-vent-mode", sub_0527010);
    RegisterPlayerNative(95, "player-disable-auto-stand-up", sub_0527060);
    RegisterPlayerNative(96, "player-enable-move-tracker", sub_05270b0);
    RegisterPlayerNative(97, "player-initiate-melee", sub_0527150);
    RegisterPlayerNative(98, "disable-player-cover-exit", sub_0527170);
    RegisterPlayerNative(99, "player-set-teaching-combo-mode", sub_05271d0);
    RegisterPlayerNative(100, "player-force-combo-medium-tutorial", sub_0527230);
    RegisterPlayerNative(101, "player-force-combo-light-tutorial", sub_0527290);
    RegisterPlayerNative(102, "get-melee-teach-dest", sub_05272f0);
    RegisterPlayerNative(103, "player-force-fight-finisher", sub_0527460);
    RegisterPlayerNative(104, "player-force-num-punches", sub_0527510);
    RegisterPlayerNative(105, "player-set-prone-mode", sub_05275c0);
    RegisterPlayerNative(106, "player-push-forward-speed", sub_05276b0);
    RegisterPlayerNative(107, "player-enable-gear-climb", sub_05278e0);
    RegisterPlayerNative(108, "player-force-near-dyno-jumps", sub_0527940);
    RegisterPlayerNative(109, "player-no-edge-fall", sub_0527990);
    RegisterPlayerNative(110, "choose-stumble-anim", sub_05279e0);
    RegisterPlayerNative(111, "choose-stumble-anim-with-space", sub_05283f0);
    RegisterPlayerNative(112, "player-has-weapon-and-ammo?", sub_0529070);
    RegisterPlayerNative(113, "player-has-weapon-and-no-ammo?", sub_0529150);
    RegisterPlayerNative(114, "player-get-selected-weapon", sub_0529230);
    RegisterPlayerNative(115, "player-has-weapon?", sub_05292b0);
    RegisterPlayerNative(116, "player-has-weapon-in-inventory?", sub_0529350);
    RegisterPlayerNative(117, "player-has-slot?", sub_05293f0);
    RegisterPlayerNative(118, "player-get-weapon-in-slot", sub_0529480);
    RegisterPlayerNative(119, "player-base-get-weapon-in-slot", sub_0529520);
    RegisterPlayerNative(120, "player-force-self-fade", sub_05295d0);
    RegisterPlayerNative(121, "player-disable-auto-reload", sub_0529790);
    RegisterPlayerNative(122, "force-player-no-crouch", sub_05297f0);
    RegisterPlayerNative(123, "give-player-weapon", sub_0529850);
    RegisterPlayerNative(124, "give-player-weapon-inhands", sub_0529a70);
    RegisterPlayerNative(125, "give-player-weapon-upgrade", sub_0529dd0);
    RegisterPlayerNative(126, "make-free-slot-for-player-weapon", sub_0529e80);
    RegisterPlayerNative(127, "get-player-weapon-upgrade", sub_0529f30);
    RegisterPlayerNative(128, "get-player-weapon-upgrade-by-name", sub_0529ff0);
    RegisterPlayerNative(129, "get-weapon-upgrade-cost", sub_052a0b0);
    RegisterPlayerNative(130, "player-clear-inventory", sub_052a140);
    RegisterPlayerNative(131, "give-player-ammo", sub_052a1b0);
    RegisterPlayerNative(132, "get-player-total-ammo", sub_052a2a0);
    RegisterPlayerNative(133, "get-player-max-ammo", sub_052a360);
    RegisterPlayerNative(134, "get-player-weapon-clip-size", sub_052a3f0);
    RegisterPlayerNative(135, "remove-player-weapon", sub_052a4c0);
    RegisterPlayerNative(136, "player-aim-at-attach-point", sub_052a570);
    RegisterPlayerNative(137, "player-remove-weapons", sub_052a660);
    RegisterPlayerNative(138, "set-player-max-fall-height", sub_052a6d0);
    RegisterPlayerNative(139, "force-collision-for-aim-focus", sub_052a760);
    RegisterPlayerNative(140, "player-force-dyno-jump-up", sub_052a7b0);
    RegisterPlayerNative(141, "player-disable-jump-away-from-edge", sub_052a800);
    RegisterPlayerNative(142, "player-auto-aim", sub_052a850);
    RegisterPlayerNative(143, "get-grapple-ap-ref", sub_052a8a0);
    RegisterPlayerNative(144, "player-take-melee-damage", sub_052aab0);
    RegisterPlayerNative(145, "player-take-crossbow-damage", sub_052ac00);
    RegisterPlayerNative(146, "set-player-health", sub_052ad80);
    RegisterPlayerNative(147, "get-player-speed", sub_052ae70);
    RegisterPlayerNative(148, "get-player-velocity", sub_052af50);
    RegisterPlayerNative(149, "set-target-spawner-angle", sub_052b040);
    RegisterPlayerNative(150, "disable-look-around-dof", sub_052b0f0);
    RegisterPlayerNative(151, "disable-low-cover-exit-around", sub_052b150);
    RegisterPlayerNative(152, "player-disable-cover-switch", sub_052b1b0);
    RegisterPlayerNative(153, "player-force-enable-quick-turn", sub_052b210);
    RegisterPlayerNative(154, "player-set-cover-dir", sub_052b270);
    RegisterPlayerNative(155, "player-set-cover-enter-spawner", sub_052b310);
    RegisterPlayerNative(156, "player-set-camera-space-spawner", sub_052b3d0);
    RegisterPlayerNative(157, "tilt-adjust", sub_052b4f0);
    RegisterPlayerNative(158, "player-force-stealth", sub_052b5a0);
    RegisterPlayerNative(159, "disable-stealth-sound", sub_052b600);
    RegisterPlayerNative(160, "player-disable-blindfire-targeting", sub_052b660);
    RegisterPlayerNative(161, "player-enable-ladder-placement", sub_052b6c0);
    RegisterPlayerNative(162, "player-no-drop-ladder", sub_052b730);
    RegisterPlayerNative(163, "player-no-vertical-drop-ladder", sub_052b7a0);
    RegisterPlayerNative(164, "player-pickup-ladder-from-middle-only", sub_052b810);
    RegisterPlayerNative(165, "player-allow-pickup-ladder-in-combat-or-stealth-tension", sub_052b880);
    RegisterPlayerNative(166, "player-allow-pickup-ladder-at-bottom-only", sub_052b8f0);
    RegisterPlayerNative(167, "player-force-allow-place-plank-across-gap", sub_052b960);
    RegisterPlayerNative(168, "set-plank-place-across-gap-find-navmesh-height-threshold", sub_052b9d0);
    RegisterPlayerNative(169, "player-able-to-lean?", sub_052ba30);
    RegisterPlayerNative(170, "player-force-carry-ladder-plank", sub_052bab0);
    RegisterPlayerNative(171, "player-force-no-stealth", sub_052bb50);
    RegisterPlayerNative(172, "player-disable-cover-exit-over", sub_052bbb0);
    RegisterPlayerNative(173, "force-high-ledge-drop", sub_052bc10);
    RegisterPlayerNative(174, "player-unparent", sub_052bc70);
    RegisterPlayerNative(175, "disable-follow-camera-collision", sub_052bcd0);
    RegisterPlayerNative(176, "get-player-carried-object", sub_052bd30);
    RegisterPlayerNative(177, "force-hair-anim", sub_052bdc0);
    RegisterPlayerNative(178, "player-in-npc-way?", sub_052be50);
    RegisterPlayerNative(179, "set-player-on-collapsing-building", sub_052c020);
    RegisterPlayerNative(180, "force-death-camera", sub_052c070);
    RegisterPlayerNative(181, "set-player-jump-spawner", sub_052c0d0);
    RegisterPlayerNative(182, "player-force-hanging", sub_052c160);
    RegisterPlayerNative(183, "player-disable-edge-180", sub_052c1b0);
    RegisterPlayerNative(184, "player-disable-jump", sub_052c200);
    RegisterPlayerNative(185, "player-no-reload", sub_052c250);
    RegisterPlayerNative(186, "player-disable-dyno-drop-to-foreground", sub_052c370);
    RegisterPlayerNative(187, "player-foreground-edge-search", sub_052c3c0);
    RegisterPlayerNative(188, "player-in-friendly-village", sub_052c410);
    RegisterPlayerNative(189, "player-disable-melee", sub_052c460);
    RegisterPlayerNative(190, "set-player-no-igc-kill-grenade", sub_052c4b0);
    RegisterPlayerNative(191, "player-fire-weapon-at-reticle", sub_052c500);
    RegisterPlayerNative(192, "draw-reticle", sub_052c650);
    RegisterPlayerNative(193, "player-set-min-fall-dist", sub_052c6b0);
    RegisterPlayerNative(194, "force-vault-to-edge", sub_052c740);
    RegisterPlayerNative(195, "set-player-climb-spawner", sub_052c7b0);
    RegisterPlayerNative(196, "player-hide-weapons", sub_052c840);
    RegisterPlayerNative(197, "player-hide-long-weapons", sub_052c890);
    RegisterPlayerNative(198, "player-use-large-npc-edge-collision", sub_052c8e0);
    RegisterPlayerNative(199, "player-on-narrow-edge", sub_052c930);
    RegisterPlayerNative(200, "player-prefer-dyno-jumps", sub_052c980);
    RegisterPlayerNative(201, "maintain-tension-mode", sub_052c9e0);
    RegisterPlayerNative(202, "player-hide-this-frame", sub_052ca40);
    RegisterPlayerNative(203, "player-disable-from-edge-jumps", sub_052caa0);
    RegisterPlayerNative(204, "player-disable-brutal-melee", sub_052caf0);
    RegisterPlayerNative(205, "player-set-dyno-jump-aim-angle", sub_052cb40);
    RegisterPlayerNative(206, "player-train-wreck-dyno-jump-hack", sub_052cbe0);
    RegisterPlayerNative(207, "player-edge-character-relative-controls", sub_052cc30);
    RegisterPlayerNative(208, "player-allow-push-off-ledge-stealth-kill", sub_052cc80);
    RegisterPlayerNative(209, "player-set-corner-climb-dist-scale", sub_052ccd0);
    RegisterPlayerNative(210, "player-set-custom-inv-pages", sub_052cd60);
    RegisterPlayerNative(211, "player-disallow-long-gun", sub_052cdf0);
    RegisterPlayerNative(212, "player-instant-draw-weapon", sub_052ce40);
    RegisterPlayerNative(213, "player-instant-draw-consumable", sub_052cee0);
    RegisterPlayerNative(214, "player-draw-weapon", sub_052cf80);
    RegisterPlayerNative(215, "player-disallow-consumables", sub_052d020);
    RegisterPlayerNative(216, "player-disallow-weapon-slots", sub_052d0a0);
    RegisterPlayerNative(217, "player-draw-weapon-by-id", sub_052d110);
    RegisterPlayerNative(218, "player-instant-draw-weapon-by-id", sub_052d1a0);
    RegisterPlayerNative(219, "demo-reset-defaults", sub_052d230);
    RegisterPlayerNative(220, "get-player-edge-object", sub_052d2b0);
    RegisterPlayerNative(221, "get-player-edge-object-joint", sub_052d360);
    RegisterPlayerNative(222, "player-aim-time", sub_052d610);
    RegisterPlayerNative(223, "player-time-since-cover", sub_052d700);
    RegisterPlayerNative(224, "player-time-combat-tension", sub_052d780);
    RegisterPlayerNative(225, "player-teach-combo-triangle?", sub_052d790);
    RegisterPlayerNative(226, "player-teach-combo-square?", sub_052d7a0);
    RegisterPlayerNative(227, "player-clip-percent-full", sub_052d7b0);
    RegisterPlayerNative(228, "player-weapon-num-bullets", sub_052d860);
    RegisterPlayerNative(229, "player-move-to", sub_052d930);
    RegisterPlayerNative(230, "wait-player-move-to", sub_052d9d0);
    RegisterPlayerNative(231, "player-turn-to", sub_052db10);
    RegisterPlayerNative(232, "wait-player-turn-to", sub_052db90);
    RegisterPlayerNative(233, "player-move-to-npc-and-lean", sub_052dcb0);
    RegisterPlayerNative(234, "player-move-to-and-lean", sub_052ddc0);
    RegisterPlayerNative(235, "player-move-to-and-cross-gap", sub_052df10);
    RegisterPlayerNative(236, "force-set-lean-ladder-ap", sub_052e060);
    RegisterPlayerNative(237, "force-set-lean-ladder-ap-direction", sub_052e1d0);
    RegisterPlayerNative(238, "player-enable-brawl-mode", sub_052e340);
    RegisterPlayerNative(239, "player-enable-brawl-strafe", sub_052e390);
    RegisterPlayerNative(240, "enable-melee-spline", sub_052e3e0);
    RegisterPlayerNative(241, "player-force-brawl-look-at-target", sub_052e490);
    RegisterPlayerNative(242, "player-very-long-tail-func", sub_052e520);
    RegisterPlayerNative(243, "player-get-align-speed-from-anim", sub_052e630);
    RegisterPlayerNative(244, "player-get-translated-anim-name", sub_052e740);
    RegisterPlayerNative(245, "set-player-base-look-gesture", sub_052e7e0);
    RegisterPlayerNative(246, "reset-player-base-look-gesture", sub_052e870);
    RegisterPlayerNative(247, "set-player-random-lookats-enable", sub_052e8e0);
    RegisterPlayerNative(248, "set-player-force-look-in-camera-direction", sub_052e970);
    RegisterPlayerNative(249, "hack-anim-phase-func", sub_052ea00);
    RegisterPlayerNative(250, "player-set-cover-super-tense", sub_052eb10);
    RegisterPlayerNative(251, "player-match-speed-phase", sub_052ecb0);
    RegisterPlayerNative(252, "interact-icon-shown?", sub_052eff0);
    RegisterPlayerNative(253, "player-can-push?", sub_052f000);
    RegisterPlayerNative(254, "set-player-inventory-count-by-name", sub_052f120);
    RegisterPlayerNative(255, "get-player-inventory-count-by-name", sub_052f1d0);
    RegisterPlayerNative(256, "player-use-inventory-item", sub_052f270);
    RegisterPlayerNative(257, "player-shiv-durability", sub_052f310);
    RegisterPlayerNative(258, "player-learn-recipe", sub_052f390);
    RegisterPlayerNative(259, "player-show-recipe-notification", sub_052f440);
    RegisterPlayerNative(260, "player-knows-recipe", sub_052f510);
    RegisterPlayerNative(261, "player-enter-workbench", sub_052f5b0);
    RegisterPlayerNative(262, "player-exit-workbench", sub_052f620);
    RegisterPlayerNative(263, "player-update-weapon-upgrade-page", sub_052f690);
    RegisterPlayerNative(264, "player-collectibles-page-only", sub_052f730);
    RegisterPlayerNative(265, "player-can-climb-jump?", sub_052f780);
    RegisterPlayerNative(266, "set-player-in-blizzard", sub_052f930);
    RegisterPlayerNative(267, "set-player-hunting", sub_052f9a0);
    RegisterPlayerNative(268, "player-set-wade-current", sub_052fa10);
    RegisterPlayerNative(269, "player-constrain-to-spline-corridor", sub_052fb30);
    RegisterPlayerNative(270, "player-check-for-interactables-during-igc", sub_052fc50);
    RegisterPlayerNative(271, "player-disable-face-flashlight", sub_052fcc0);
    RegisterPlayerNative(272, "player-get-current-move-mode", sub_052fd10);
    RegisterPlayerNative(273, "player-is-in-idle?", sub_052fd80);
    RegisterPlayerNative(274, "set-player-new-look", sub_052fdf0);
    RegisterPlayerNative(275, "player-allow-run-away-vox", sub_052fe80);
    RegisterPlayerNative(276, "player-set-collision-radius", sub_052ff20);
    RegisterPlayerNative(277, "player-disable-slope-speed-scale", sub_052ffd0);
    RegisterPlayerNative(278, "player-set-generator-minigame-enabled", sub_0530020);
    RegisterPlayerNative(279, "player-set-generator-minigame-progress", sub_05300a0);
    RegisterPlayerNative(280, "is-generator-good-timing", sub_0530140);
    RegisterPlayerNative(281, "get-push-object-ap", sub_05301b0);
    RegisterPlayerNative(282, "get-push-object-ap-no-binding", sub_05302d0);
    RegisterPlayerNative(283, "get-adjusted-to-ground-ap", sub_0530430);
    RegisterPlayerNative(284, "push-object-start-lerp-to-position", sub_0530650);
    RegisterPlayerNative(285, "push-object-stop-lerp-to-position", sub_05306f0);
    RegisterPlayerNative(286, "player-limb-is-dismembered?", sub_0530790);
    RegisterPlayerNative(287, "player-can-dismember-limb?", sub_0530860);
    RegisterPlayerNative(288, "player-dismember-limb", sub_0530930);
    RegisterPlayerNative(289, "player-can-be-executed?", sub_0530a50);
    RegisterPlayerNative(290, "player-set-animated-backpack", sub_0530ad0);
    RegisterPlayerNative(291, "player-clear-animated-backpack", sub_0530b70);
    RegisterPlayerNative(292, "player-force-carry-child-walk", sub_0530c10);
    RegisterPlayerNative(293, "fade-out-screen-damage-fx", sub_0530c60);
    RegisterPlayerNative(294, "player-disable-friendly-fire", sub_0530d20);
    RegisterPlayerNative(295, "set-player-listen-mode-settings-override", sub_0530d70);
    RegisterPlayerNative(296, "set-player-ik-mode-override", sub_0530e00);
    RegisterPlayerNative(297, "player-set-anim-phase-on-top-2-instances-of-base-layer", sub_0530ea0);
    RegisterPlayerNative(298, "show-key", sub_0530f80);
    RegisterPlayerNative(299, "player-has-health-kit", sub_0531010);
    RegisterPlayerNative(300, "is-player-vaulting?", sub_05310c0);
}
