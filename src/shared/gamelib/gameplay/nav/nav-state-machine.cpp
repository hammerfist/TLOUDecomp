// c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/nav/nav-state-machine.cpp
// TU 883, 0x878ae0..0x883d69, 152 functions. Unique .cpp path string. Owner player8.
// INFERRED: offset-based views and virtual prototypes in player-nav-character.h.
// State identities follow descriptor registration at 0x883bf0.
#include "unk/player-nav-character.h"
#include <stdio.h>
#include <stdarg.h>

using namespace NavDetail;

#define NAV_STATE_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/nav/nav-state-machine.cpp"

Unk_FsmStateDesc g_167b330;
Unk_FsmStateDesc g_167b270;
alignas(8) U8 g_167b288[sizeof(Unk_FsmStateDesc)];
Unk_FsmStateDesc g_167b348;
alignas(8) U8 g_167b300[sizeof(Unk_FsmStateDesc)];
Unk_FsmStateDesc g_167b2d0;
Unk_FsmStateDesc g_167b360;
Unk_FsmStateDesc g_167b2b8;
Unk_FsmStateDesc g_167b258;
Unk_FsmStateDesc g_167b2a0;
Unk_FsmStateDesc g_167b2e8;
Unk_FsmStateDesc g_167b318;

// @func 0x000878ae0
void sub_0878ae0(void*)
{
    // Empty in the image (ret).
}

// @func 0x000878af0
void sub_0878af0(void*)
{
    // Empty in the image (ret).
}

// @func 0x000878b00
void sub_0878b00(Unk_CinematicParams* out, Unk_ActionPack* pack, Unk_NavCharacter* p)
{
    *out = Unk_CinematicParams();
    out->Frame() = pack->m_frame;
    out->field_90 = 0;
    out->field_98 = 0;
    out->field_a0 = 0;
    out->field_b0 = 0;
    out->m_b4 = (out->m_b4 & 0x3c) | 1;
    Unk_Vec4 offset(_mm_set1_ps(sub_08693c0(p)->field_24));
    auto pos = sub_0878610(pack, offset);
    auto ws = pack->m_frame.GetLocatorWs();
    ws.m_pos = pos;
    auto* parent = field<BoundFrame>(p, 0xd0).GetParentSpace();
    out->field_60 = UnkQ_InvRotate(parent->m_rot.m, _mm_sub_ps(ws.m_pos.m, parent->m_pos.m));
    out->field_70 = UnkQ_Mul(UnkQ_Conj(parent->m_rot.m), ws.m_rot.m);
    out->m_b4 &= ~0x20;
}

// @func 0x000878d70
void sub_0878d70(NavDetail::Machine* m)
{
    new (m) Machine;
    field<void**>(m, 0) = vt_14e5a40 + 2;
    __sync_lock_test_and_set(&field<volatile int64_t>(m, 0x60), 0);
    field<U64>(m, 0x70) = 0;
    new (&field<Request>(m, 0x80)) Request;
    new (&field<Request>(m, 0x120)) Request;
    field<U32>(m, 0x1c0) = 0;
    __builtin_memset(&field<U8>(m, 0x1c8), 0, 0x18);
    __builtin_memset(&field<U8>(m, 0x208), 0, 0x28);
    sub_0898520(&field<U32>(m, 0x230), nullptr);
    new (&field<BoundFrame>(m, 0x240)) BoundFrame;
    __builtin_memset(&field<U8>(m, 0x2a0), 0, 0x24);
    __builtin_memset(&field<U8>(m, 0x2c4), 0xff, 0x1c);
    field<U64>(m, 0x2e0) = 0;
    new (&field<Unk_CinematicParams>(m, 0x2f0)) Unk_CinematicParams;
    field<U32>(m, 0x3b0) = 0;
    field<U32>(m, 0x3b4) = 5;
    field<void*>(m, 0x3b8) = nullptr;
    field<void*>(m, 0x3c0) = nullptr;
    field<U8>(m, 0x3c8) = (field<U8>(m, 0x3c8) & 0xe0) | 0x10;
    field<U8>(m, 0x3c9) = 0;
    field<U32>(m, 0x430) = 0;
    field<U32>(m, 0x434) = 0;
    field<U32>(m, 0x440) = 0;
    field<Unk_Vec4>(m, 0x850) = _mm_setr_ps(0, 0, 1, 0);
    __builtin_memset(&field<U8>(m, 0x3d0), 0, 0x60);
    __builtin_memset(&field<U8>(m, 0x1e0), 0, 0x28);
    field<const char*>(m, 0x860) = "<invalid-file>";
    field<U32>(m, 0x868) = ~0u;
    field<const char*>(m, 0x870) = "<invalid-func>";
}

// @func 0x000879090
void sub_0879090(NavDetail::Machine* m, void* actions, void*, Character* p)
{
    field<void*>(m, 0x1c8) = actions;
    field<Character*>(m, 0x1d0) = p;
    field<Unk_Vec4>(m, 0x850) = forward(field<Unk_Vec4>(p, 0x120).m);
    auto* memory = static_cast<U8*>(::operator new(0x6020));
    for (auto* entry = memory + 8; entry != memory + 0x2008; entry += 8) {
        field<U16>(entry, 0) = 0;
        field<U32>(entry, 4) = 0;
        field<U16>(entry, 2) = 0;
    }
    __builtin_memset(memory, 0, 0x6020);
    field<void*>(m, 0x3b8) = memory;
    m->InitRaw(m, 0xa0, 0);
    m->SetupNextState(&g_167b330, nullptr, 0);
    m->sub_0c02960();
    sub_08792a0(m, 0.0f);
}

// @func 0x0008792a0
void sub_08792a0(NavDetail::Machine* m, float distance)
{
    field<U32>(m, 0x230) = emptyHandle();
    field<BoundFrame>(m, 0x240) = field<BoundFrame>(character(m), 0xd0);
    field<float>(m, 0x2c0) = distance;
    auto pos = sub_0879470(m);
    _mm_storeu_ps(&field<float>(m, 0x2a0), pos.m);
    sub_08795a0(m, 5, &pos);
    field<U32>(m, 0x3b0) = 0;
    field<U8>(m, 0x3c8) &= 0xfa;
}

// @func 0x0008793b0
void sub_08793b0(NavDetail::Machine* m, intptr_t delta, const void* lo, const void* hi)
{
    char* q = field<char*>(m, 0x1c8);
    if (q < (char*)hi && q >= (char*)lo && q) field<char*>(m, 0x1c8) = q + delta;
    q = field<char*>(m, 0x1d0);
    if (q < (char*)hi && q >= (char*)lo && q) field<char*>(m, 0x1d0) = q + delta;
    q = field<char*>(m, 0x3b8);
    if (q < (char*)hi && q >= (char*)lo && q) field<char*>(m, 0x3b8) = q + delta;
    m->sub_0c028a0(delta, lo, hi);
}

// @func 0x000879420
void sub_0879420(void*)
{
    // Empty in the image (ret).
}

// @func 0x000879430
void sub_0879430(void*)
{
    // Empty in the image (ret).
}

// @func 0x000879440
void sub_0879440(void*)
{
    // Empty in the image (ret).
}

// @func 0x000879450
void sub_0879450(void*)
{
    // Empty in the image (ret).
}

// @func 0x000879460
void sub_0879460(void*)
{
    // Empty in the image (ret).
}

// @func 0x000879470
Unk_Vec4 sub_0879470(NavDetail::Machine* m)
{
    auto ws = field<BoundFrame>(m, 0x240).GetLocatorWs();
    if (!character(m)) return _mm_setzero_ps();
    auto* parent = field<BoundFrame>(character(m), 0xd0).GetParentSpace();
    return UnkQ_InvRotate(parent->m_rot.m, _mm_sub_ps(ws.m_pos.m, parent->m_pos.m));
}

// @func 0x000879520
const char* sub_0879520(NavDetail::Machine* m)
{
    auto* pack = resolve(m, 0x2d8);
    const char* name = NULL;
    if (m->m_pState) {
        auto* desc = m->m_pState->field_10;
        if (pack && desc == &g_167b258) {
            // The string table 0x14e5b20 is this switch's lookup table (hole mask 0x6f).
            switch (pack->m_type) {
            case 0xac710200: return "Cover";
            case 0xac710201: return "TAP";
            case 0xac710202: return "CAP";
            case 0xac710203: return "Turret";
            case 0xac710205: return "Investigate";
            case 0xac710206: return "Exit";
            }
        }
        name = field<const char*>(desc, 8);
    }
    return name ? name : "<none>";
}

// @func 0x0008795a0
void sub_08795a0(NavDetail::Machine* m, U32 mode, const Unk_Vec4* pos)
{
    field<U32>(m, 0x3b4) = mode;
    _mm_storeu_ps(&field<float>(m, 0x2b0), pos->m);
}

// @func 0x0008795c0
bool sub_08795c0(NavDetail::Machine* m)
{
    return (field<U32>(m, 0x3b4) & ~1u) == 2;
}

// @func 0x0008795d0
bool sub_08795d0(NavDetail::Machine* m)
{
    return field<U32>(m, 0x3b4) == 2;
}

// @func 0x0008795e0
Process* sub_08795e0(NavDetail::Machine* m)
{
    auto* pack = resolve(m, 0x2d8);
    if (!pack || pack->m_type != 0xac710200u) return nullptr;
    auto* owner = sub_08a8a80(pack);
    if (owner == field<Process*>(m, 0x1d0))   // Q14: character(m) read through the non-const field (branch, not cmov)
        return nullptr;
    return owner;
}

// @func 0x000879630
bool sub_0879630(NavDetail::Machine* m)
{
    auto* c = slot<void*>(field<void*>(m, 0x1c8), 0x50);
    return c && slot<bool>(c, 0xf8);
}

// @func 0x000879660
bool sub_0879660(NavDetail::Machine* m)
{
    bool b;
    if (current(m) == &g_167b270) b = (field<U8>(m, 0x3c8) >> 5) & 1;
    else b = sub_08795c0(m);
    return b;
}

// @func 0x0008796a0
Unk_ProcessFrames sub_08796a0(NavDetail::Machine* m)
{
    Unk_ProcessFrames result;
    result.m_value = 0;
    if (sub_0879660(m)) result.m_value = I32(frame(character(m)) - field<U32>(m, 0x210));
    return result;
}

// @func 0x000879700
U32 sub_0879700(NavDetail::Machine* m, const void* data)
{
    auto& request = *static_cast<const Request*>(data);
    auto& active = field<Request>(m, 0x120);
    auto& queued = field<Request>(m, 0x80);
    auto& serial = field<U32>(m, 0x1c0);
    U32 command = request.command;
    if (command - 2 < 3) {
        auto* config = sub_0869610(character(m));
        auto* parent = field<BoundFrame>(character(m), 0xd0).GetParentSpace();
        auto previous = field<Unk_Vec4>(m, 0x2a0).m;
        auto ws = const_cast<BoundFrame&>(request.target).GetLocatorWs();
        auto target = UnkQ_InvRotate(parent->m_rot.m, _mm_sub_ps(ws.m_pos.m, parent->m_pos.m));
        bool changed = field<U32>(m, 0x208) != 2 && !queued.command;
        U32 activeCommand = active.command;
        bool sameBinding = field<Unk_Binding>(&request.target, 0) == field<Unk_Binding>(&active.target, 0);
        if (command != 4) {
            auto delta = _mm_sub_ps(previous, target);
            auto sq = _mm_mul_ps(delta, delta);
            float horizontal = _mm_cvtss_f32(UnkV_SafeSqrt(_mm_add_ps(UnkV_Splat0(sq), UnkV_Splat2(sq))));
            float vertical = __builtin_fabsf(_mm_cvtss_f32(UnkV_Splat1(delta)));
            if (!(horizontal < field<float>(config, 0x50)) || !(vertical < 1.5f)) changed = true;
        }
        if (!changed && command == activeCommand && sameBinding &&
            field<float>(data, 4) == field<float>(&active, 4) &&
            request.field_94 == active.field_94 && request.handle == active.handle &&
            field<U32>(data, 0xc) == field<U32>(&active, 0xc) &&
            field<U32>(data, 0x10) == field<U32>(&active, 0x10))
            return serial;
    } else if (command == 1 && active.command == 1 && (field<U32>(m, 0x208) & ~1u) == 2) {
        return serial;
    }
    ++serial;
    if (request.command - 2 < 3) {
        sub_0874c40(field<U32>(character(m), 0x668), false);
        if (request.command == 4) sub_0898540(const_cast<U32*>(&request.handle));
    }
    queued.copyFrom(request);
    field<U32>(m, 0x208) = 1;
    field<U32>(m, 0x214) = frame(character(m));
    return serial;
}

// @func 0x000879a60
void sub_0879a60(NavDetail::Machine* m)
{
    field<U32>(m, 0x208) = 2;
    auto& request = field<Request>(m, 0x80);
    if (request.command - 2 < 3) sub_0879fd0(m);
    else if (request.command == 1) sub_0879ba0(m);
    field<Request>(m, 0x120).copyFrom(request);
    field<U32>(m, 0x218) = frame(character(m));
    request.reset();
}

// @func 0x000879ba0
void sub_0879ba0(NavDetail::Machine* m)
{
    sub_087a930(m);
    sub_08795a0(m, 5, &field<Unk_Vec4>(m, 0x2a0));
    auto* action = slot<void*>(field<void*>(m, 0x1c8), 0x30);
    Unk_Vec4 direction;
    sub_0974f40(&direction, character(m));
    slot<void>(action, 0xe8, &direction);
    auto stop = [&]() {
        alignas(16) U8 info[0x30];
        info[0x18] = 0;
        sub_087a980(info, m);
        field<float>(info, 0x20) = field<float>(m, 0x84);
        slot<void>(action, 0x98, info);
        m->SetupNextState(&g_167b348, nullptr, 0);
        m->sub_0c02960();
    };
    auto* desc = current(m);
    if (desc) {
        switch (field<U32>(desc, 0x10)) {
        case 0x13086739:
        case 0x653cd352:
            sub_087aa40(m);
            break;
        case 0x19ec9068:
        case 0x85b18d4b:
        case 0xe8ee4a84:
        case 0x3353b841:
            stop();
            sub_087ab20(m);
            field<U32>(m, 0x2d8) = emptyHandle();
            break;
        case 0xaba3754a:
            if (slot<bool>(action, 0x158)) stop();
            else field<U32>(m, 0x208) = 3;
            break;
        }
    }
    sub_08792a0(m, field<float>(m, 0x84));
}

// @func 0x000879fd0
void sub_0879fd0(NavDetail::Machine* m)
{
    auto* pack = resolve(m, 0x110);
    auto& queued = field<Request>(m, 0x80);
    auto& status = field<U32>(m, 0x208);
    if (queued.command == 4) {
        // UNRESOLVED: 0x87a016 reads +8 even on a failed lookup. Preserve the failure
        // status and avoid dereferencing null on hosts without a mapped low page.
        if (!pack) {
            status = 4;
            return;
        }
        if (field<U32>(pack, 8) == 0xac710200) {
            auto* owner = sub_08a8a80(pack);
            if (owner && owner != character(m)) {
                slot<const char*>(owner, 0x30);
                status = 4;
                return;
            }
        }
    }
    pack = resolve(m, 0x110);
    sub_0898520(&field<U32>(m, 0x230), pack);
    auto& target = field<BoundFrame>(m, 0x240);
    target = queued.target;
    field<float>(m, 0x2c0) = field<float>(&queued, 4);
    field<U32>(m, 0x3b0) = field<U32>(&queued, 0x10);
    if (queued.command == 4) {
        auto* action = actionFor(m, field<U32>(pack, 8));
        alignas(16) U8 context[0x490];
        sub_0866fb0(context, npc(m));
        Unk_CinematicParams params;
        if (!slot<bool>(action, 0x98, context, pack, &params)) sub_0878b00(&params, pack, npc(m));
        target = pack->m_frame;
        target.m_loc.m_pos = params.field_60;
        target.m_loc.m_rot = params.field_70;
    } else if (queued.command == 2) {
        Unk_FindNavMeshParams q{};
        q.m_pos = target.GetLocatorWs().m_pos;
        q.m_radius = 1;
        q.m_yThreshold = 2;
        q.m_bindSpawnerId = g_1133080;
        sub_089a6e0(g_1520860, &q);
        if (q.m_pMesh && q.m_pPoly) target.sub_0a7c000(q.m_nearestPos);
    }
    auto& goal = field<Unk_Vec4>(m, 0x2a0);
    goal = sub_0879470(m);
    if (queued.command == 2) sub_0879470(m);
    if (queued.command == 4) field<BoundFrame>(character(m), 0xd0).GetLocatorWs();
    auto* active = resolve(m, 0x2d8);
    auto& mode = field<U32>(m, 0x3b4);
    if (active && field<U32>(active, 8) == 0xac710201 &&
        current(m) == reinterpret_cast<Unk_FsmStateDesc*>(g_167b288) && mode <= 1) {
        auto* control = sub_08681a0(character(m));
        auto start = field<Unk_Vec4>(character(m), 0x110);
        auto poly = control->m_hPoly;
        Unk_PathFindResults result;
        __builtin_memset(&result, 0, sizeof(result));
        result.field_410 = -1;
        result.field_444 = 3.402823466e38f;
        auto* parent = field<BoundFrame>(character(m), 0xd0).GetParentSpace();
        NavPolyHandle end(nullptr);
        if (sub_089ffa0(control, *parent, character(m), start, goal, poly, end.m_id, &result) &&
            sub_0898540(&field<U32>(&result, 0x410)) == active) return;
    }
    sub_08795a0(m, 5, &goal);
    auto* movement = locomotion(m);
    auto* desc = current(m);
    U32 id = desc ? field<U32>(desc, 0x10) : 0;
    auto& flags = field<U8>(m, 0x3c8);
    auto start = [m, &flags]() {
        flags |= 1;
        transition(m, &g_167b270);
    };
    auto changePack = [m, &flags]() {
        auto* next = resolve(m, 0x110);
        if (next) {
            auto* action = actionFor(m, field<U32>(next, 8));
            if (action) {
                alignas(16) U8 context[0x490];
                sub_0866fb0(context, npc(m));
                auto& params = field<Unk_CinematicParams>(m, 0x2f0);
                if (slot<bool>(action, 0xc0, context, next, &params)) {
                    sub_087ad40(m);
                    sub_087ab20(m);
                    sub_0898520(&field<U32>(m, 0x2d8), next);
                    sub_087ad80(m);
                    if (slot<bool>(action, 0xc8, next, &params)) {
                        sub_087aee0(m, next);
                        transition(m, &g_167b2d0);
                        return;
                    }
                }
            }
        }
        flags |= 1;
        transition(m, field<U32>(m, 0x2e0) == 2 ? &g_167b2a0 : &g_167b270);
    };
    if (id == 0x13086739 || id == 0x653cd352) {
        if (field<U32>(m, 0x2e0) != 2) start();
        else if (pack && pack == resolve(m, 0x2d8)) status = 3;
        else if (actionFor(m, field<U32>(m, 0x2e4))) changePack();
        else {
            sub_087ad40(m);
            sub_087ab20(m);
            field<U32>(m, 0x2d8) = emptyHandle();
            start();
        }
    } else if (id == 0x3353b841) {
        start();
    } else {
        bool arrived = false;
        if (id == 0xaba3754a) {
            field<U32>(m, 0x2d8) = emptyHandle();
            if (!slot<bool>(movement, 0x158) && mode == 5 && queued.command != 4) {
                auto diff = _mm_sub_ps(goal.m, field<Unk_Vec4>(character(m), 0x110).m);
                float radius = field<float>(sub_0869610(character(m)), 0x50);
                auto sq = _mm_mul_ps(diff, diff);
                if (__builtin_fabsf(_mm_cvtss_f32(UnkV_Splat1(diff))) < 2 &&
                    radius * radius > _mm_cvtss_f32(_mm_add_ps(UnkV_Splat0(sq), UnkV_Splat2(sq)))) {
                    alignas(16) U8 info[0x20]{};
                    sub_087a980(info, m);
                    arrived = sub_0975430(character(m), info);
                }
            }
        }
        if (arrived) status = 3;
        else {
            transition(m, &g_167b270);
            flags |= 1;
        }
    }
    sub_087a930(m);
    sub_08a9e40(g_1693b80, character(m));
}

// @func 0x00087a930
void sub_087a930(NavDetail::Machine* m)
{
    field<U32>(m, 0x440) = 0;
    __builtin_memset(&field<U8>(m, 0x3d0), 0, 0x60);
    field<U32>(m, 0x3f4) = frame(GetContextProcess());
}

// @func 0x00087a980
void* sub_087a980(void* out, NavDetail::Machine* m)
{
    auto* owner = character(m);
    __m128 rotation = _mm_setr_ps(0, 0, 0, 1);
    U32 mode = field<U32>(m, 0x3b4);
    U32 type = field<U32>(owner, 0x668);
    U32 value = 0;
    bool flag = true;
    switch (mode) {
    case 0:
    case 1:
        rotation = _mm_loadu_ps(&field<float>(m, 0x360));
        if (mode == 1) type = field<U32>(m, 0x394);
        value = (~field<U8>(m, 0x3a4)) & 1;
        flag = false;
        break;
    case 2:
        rotation = _mm_loadu_ps(&field<float>(owner, 0x120));
        flag = false;
        break;
    case 4:
        value = 1;
        break;
    case 5:
        rotation = _mm_loadu_ps(&field<float>(m, 0x290));
        value = field<U32>(m, 0x3b0);
        break;
    }
    _mm_storeu_ps(&field<float>(out, 0), rotation);
    field<U32>(out, 0x10) = value;
    field<U32>(out, 0x14) = type;
    auto& bits = field<U8>(out, 0x18);
    bits = (bits & 0xfe) | flag;
    return out;
}

// @func 0x00087aa30
bool sub_087aa30(NavDetail::Machine* m)
{
    return m->SetupNextState(&g_167b348, nullptr, 0);
}

// File-local: the (kind, pack id) pair at Machine +0x2e0, read as one 8-byte copy [V 0x87aa49].
struct Unk_NavSmPackUse { U32 m_kind; U32 m_id; };
// Q14: read through a by-value accessor (the original loads the pair as one qword).
static inline Unk_NavSmPackUse PackUse(NavDetail::Machine* m) { return field<Unk_NavSmPackUse>(m, 0x2e0); }

// @func 0x00087aa40
void sub_087aa40(NavDetail::Machine* m)
{
    const Unk_NavSmPackUse use = PackUse(m);
    bool usingPack = use.m_kind == 2;
    if (usingPack && slot<void*>(field<void*>(m, 0x1c8), 0x20, use.m_id)) {
        m->SetupNextState(&g_167b2a0, nullptr, 0);
        m->sub_0c02960();
        return;
    }
    m->SetupNextState(&g_167b330, nullptr, 0);
    m->sub_0c02960();
    if (usingPack) {
        sub_087ad40(m);
        sub_087ab20(m);
    }
    if (field<U32>(m, 0x208) == 2) field<U32>(m, 0x208) = 3;
}

// @func 0x00087ab20
void sub_087ab20(NavDetail::Machine* m)
{
    if (field<U32>(m, 0x2e0)) {
        if (auto* pack = resolve(m, 0x2d8)) slot<void>(pack, 0xc0, character(m));
        resolve(m, 0x2d8); // The second lookup is present even when the first failed.
        for (size_t offset = 0x2c4; offset < 0x2d8; offset += 4) {
            if (auto* pack = resolve(m, offset)) {
                slot<void>(pack, 0xc0, character(m));
                field<U32>(m, offset) = emptyHandle();
            }
        }
    }
    if (auto* obj = field<void*>(character(m), 0x260)) field<U8>(obj, 0x24) &= 0xdf;
    field<U32>(m, 0x2e0) = 0;
}

// @func 0x00087acb0
bool sub_087acb0(NavDetail::Machine* m, void* request)
{
    auto* pack = static_cast<Unk_ActionPack*>(sub_0898540(&field<U32>(request, 0x90)));
    if (field<U32>(request, 0) != 4) return false;
    bool changed = !pack;
    if (!pack) field<U32>(m, 0x208) = 4;
    // Original bug: 0x87ace8 dereferences the pack even after the null branch.
    if (pack->m_type == 0xac710200) {
        auto* owner = sub_08a8a80(pack);
        if (owner && owner != character(m)) {
            slot<const char*>(owner, 0x30);
            changed = true;
            field<U32>(m, 0x208) = 4;
        }
    }
    return changed;
}

// @func 0x00087ad30
bool sub_087ad30(NavDetail::Machine* m)
{
    return m->SetupNextState(&g_167b270, nullptr, 0);
}

// @func 0x00087ad40
void sub_087ad40(NavDetail::Machine* m)
{
    auto& flags = field<U8>(character(m), 0x578);
    if (flags & 1) flags &= 0xfe;
    field<U32>(m, 0x220) = frame(character(m));
}

// @func 0x00087ad80
bool sub_087ad80(NavDetail::Machine* m)
{
    auto* pack = resolve(m, 0x2d8);
    if (!pack || !pack->vf_a0(character(m))) return false;
    field<U32>(m, 0x2e4) = pack->m_type;
    if (pack->m_type == 0xac710201) {
        if (sub_087c280(m, pack)) return false;
        auto* tap = static_cast<TraversalActionPack*>(pack);
        if (tap->sub_0894940()) {
            // The shared declaration of 0x8949c0 is void. This caller tests AL.
            // Expand the two operations in that function to retain the result of 0x8947d0.
            if (!tap->sub_08947d0(character(m))) return false;
            field<U8>(tap, 0x1a5) |= 0x10;
        } else if (!pack->vf_b8(character(m))) {
            return false;
        }
    } else if (!pack->vf_b8(character(m))) {
        return false;
    }
    field<U32>(m, 0x2e0) = 1;
    return true;
}

// @func 0x00087aee0
void sub_087aee0(NavDetail::Machine* m, Unk_ActionPack* pack)
{
    if (pack) {
        U32 type = field<U32>(m, 0x2e4);
        field<U32>(m, 0x2e0) = 2;
        if (type == 0xac710200 || type == 0xac710203) {
            field<U8>(character(m), 0x578) |= 1;
            auto* p = character(m);
            if (type == 0xac710200) {
                auto dir = sub_0898be0(pack);
                sub_07c25a0(p, &dir);
                p = character(m);
                sub_07c2580(field<float>(p, 0x3c0), field<float>(p, 0x3c4), p);
            } else {
                Unk_Vec4 dir = forward(pack->m_frame.GetLocatorWs().m_rot.m);
                sub_07c25a0(p, &dir);
                sub_07c2580(45.0f, 60.0f, character(m));
            }
        } else {
            field<U8>(character(m), 0x578) &= 0xfe;
        }
    }
    auto* c = slot<void*>(field<void*>(m, 0x1c8), 0x30);
    slot<void>(c, 0x28);
    field<U32>(m, 0x21c) = frame(character(m));
}

// @func 0x00087b090
bool sub_087b090(NavDetail::Machine* m)
{
    return m->SetupNextState(&g_167b2d0, nullptr, 0);
}

// @func 0x00087b0a0
bool sub_087b0a0(NavDetail::Machine* m)
{
    return m->SetupNextState(&g_167b2a0, nullptr, 0);
}

// @func 0x00087b0b0
bool sub_087b0b0(NavDetail::Machine* m)
{
    return m->SetupNextState(&g_167b330, nullptr, 0);
}

// @func 0x00087b0c0
void sub_087b0c0(NavDetail::Machine* m)
{
    auto* lock = &field<volatile int64_t>(m, 0x60);
    Unk_SpinLockAcquire(lock);
    alignas(16) U8 info[0x30];
    info[0x18] = 0;
    sub_087a980(info, m);
    field<float>(info, 0x20) = 0;
    slot<void>(slot<void*>(field<void*>(m, 0x1c8), 0x30), 0x98, info);
    if (current(m) != &g_167b2a0 && field<U32>(m, 0x2e0) != 2) {
        sub_087ab20(m);
        field<U32>(m, 0x2d8) = emptyHandle();
        m->SetupNextState(&g_167b348, nullptr, 0);
        m->sub_0c02960();
        sub_08792a0(m, 0);
    }
    if (field<U32>(m, 0x208) == 2) field<U32>(m, 0x208) = 4;
    drainPath(m);
    Unk_SpinLockRelease(lock);
}

// @func 0x00087b3e0
void sub_087b3e0(NavDetail::Machine* m, U32 mode)
{
    auto* lock = &field<volatile int64_t>(m, 0x60);
    Unk_SpinLockAcquire(lock);
    field<Request>(m, 0x80).reset();
    field<Request>(m, 0x120).reset();
    auto* control = character(m) ? sub_08681a0(character(m)) : nullptr;
    if (mode != 1 && control) control->sub_089e1d0(nullptr);
    field<U32>(m, 0x230) = emptyHandle();
    field<BoundFrame>(m, 0x240) = character(m) ? field<BoundFrame>(character(m), 0xd0) : BoundFrame();
    auto pos = sub_0879470(m);
    field<Unk_Vec4>(m, 0x2a0) = pos;
    sub_08795a0(m, 5, &pos);
    m->SetupNextState(&g_167b330, nullptr, 0);
    m->sub_0c02960();
    if (field<U32>(m, 0x2e0) == 2) sub_087ad40(m);
    sub_087b780(m, mode);
    sub_087ab20(m);
    field<U32>(m, 0x2d8) = emptyHandle();
    sub_087a930(m);
    field<U8>(m, 0x3c8) &= 0xd0;
    field<U8>(m, 0x3c9) = 0;
    if (auto* search = field<Unk_ReachablePolysResults*>(m, 0x3b8)) sub_0899400(search);
    if (auto* path = field<Unk_PathFindResults*>(m, 0x3c0)) {
        sub_0899850(path);
        field<void*>(m, 0x3c0) = nullptr;
    }
    if (control && control->m_pNavMap) control->m_pNavMap->sub_0886c30();
    field<U32>(m, 0x208) = 0;
    Unk_SpinLockRelease(lock);
}

// @func 0x00087b780
void sub_087b780(NavDetail::Machine* m, U32 mode)
{
    auto* tap = static_cast<TraversalActionPack*>(resolve(m, 0x2dc));
    if (tap) {
        if (field<U16>(tap, 0x1a4) & 0x4000) {
            tap->sub_0894a90();
            tap->vf_c8(false);
        }
        tap->sub_0892720(character(m));
        field<U32>(m, 0x2dc) = emptyHandle();
        if (!mode) {
            Unk_Vec4 dir(forward(_mm_loadu_ps(&field<float>(character(m), 0x120))));
            auto* c = slot<void*>(field<void*>(m, 0x1c8), 0x30);
            slot<void>(c, 0xe8, &dir);
            if (tap->sub_0892a30()) {
                auto* p = character(m);
                using Fn = void (*)(Character*, RigidBody*);
                auto fn = field<Fn>(field<void*>(p, 0), 0x1a8);
                fn(p, field<RigidBodyHandle>(tap, 0xd8).ToBody());
            }
        }
    }
    field<U32>(m, 0x228) = frame(character(m));
    sub_087ab20(m);
    field<U32>(m, 0x2d8) = emptyHandle();
}

// @func 0x00087b910
void sub_087b910(NavDetail::Machine* m)
{
    if (character(m)) sub_087b3e0(m, 1);
}

// @func 0x00087b930
void sub_087b930(NavDetail::Machine* m)
{
    sub_087b3e0(m, 0);
    __builtin_memset(&field<U8>(m, 0x214), 0, 0x1c);
    if (sub_08681a0(character(m))) {
        auto* control = sub_08681a0(character(m));
        auto* p = reinterpret_cast<Unk_NavCharacter*>(character(m));
        Unk_Vec4 pos(Unk_NavCharPos110(p));
        sub_089e6d0(control, &pos, p);
    }
    auto* actions = field<Unk_NavActions*>(character(m), 0x610);
    if (!actions) return;
    auto* anim = sub_07dcc00(static_cast<NdGameObject*>(character(m)));
    auto* layer = sub_09fa100(anim, 0x7339d08c);
    sub_09ce110(layer, 0xff);
    auto name = slot<U32>(character(m), 0xad8);
    Unk_AnimFadeParams params;
    params.m_a0 = params.m_a4 = params.m_a8 = 0.0f;
    params.m_c8 = 1;
    params.m_hasApRef = params.m_c9_9 = 0;
    sub_09cd0d0(layer, name, &params);
    sub_0874700(actions);
}

// @func 0x00087ba80
void sub_087ba80(NavDetail::Machine* m, Unk_ActionPack* pack)
{
    RECON_ASSERT(pack, "pNewAp", NAV_STATE_FILE, "SwitchActionPack", 0x485);
    U32 handle;
    sub_0898520(&handle, pack);
    if (!sub_0898540(&handle)) {
        auto* name = slot<const char*>(character(m), 0x30);
        auto* other = pack ? slot<const char*>(pack, 0x30) : "<null>";
        sub_0bedc00("NPC %s: SwitchActionPack() to ActionPack '%s' that isn't registered\n", name, other);
        return;
    }
    sub_087b3e0(m, 0);
    if (auto* control = sub_08681a0(character(m))) {
        auto* p = reinterpret_cast<Unk_NavCharacter*>(character(m));
        Unk_Vec4 pos(Unk_NavCharPos110(p));
        sub_089e6d0(control, &pos, p);
    }
    auto* c = slot<void*>(field<void*>(m, 0x1c8), 0x30);
    slot<void>(c, 0x20);
    sub_0898520(&handle, pack);
    field<U32>(m, 0x2d8) = handle;
    field<U8>(pack, 0xb4) |= 0x10;
    sub_087ad80(m);
    sub_087aee0(m, pack);
    field<U8>(pack, 0xb4) &= 0xef;
    if (field<U32>(m, 0x2e4) == 0xac710201) {
        auto* parent = field<BoundFrame>(character(m), 0xd0).GetParentSpace();
        auto ws = static_cast<TraversalActionPack*>(pack)->sub_0891040();
        auto local = UnkQ_InvRotate(parent->m_rot.m, _mm_sub_ps(ws.m, parent->m_pos.m));
        _mm_storeu_ps(&field<float>(m, 0x2a0), local);
        sub_087bcb0(m);
    } else if (current(m) != &g_167b258) {
        m->SetupNextState(&g_167b258, nullptr, 0);
        m->sub_0c02960();
    }
}

// @func 0x00087bca0
bool sub_087bca0(NavDetail::Machine* m)
{
    return m->SetupNextState(&g_167b258, nullptr, 0);
}

// @func 0x00087bcb0
void sub_087bcb0(NavDetail::Machine* m)
{
    auto* tap = static_cast<TraversalActionPack*>(resolve(m, 0x2d8));
    if (!tap) {
        RECON_ASSERT(tap, "pTap", NAV_STATE_FILE, "EnterTraversalActionPack", 0x65c);
        sub_0898560(&field<U32>(m, 0x2d8));
        sub_087b930(m);
        m->SetupNextState(&g_167b330, nullptr, 0);
        m->sub_0c02960();
        return;
    }
    union { U32 id; U64 word; } handle;   // Q14: an 8-byte aligned slot in the original
    sub_0898520(&handle.id, tap);
    field<U32>(m, 0x2dc) = handle.id;
    if (tap->m_pMutex) sub_08959f0(tap->m_pMutex, tap);
    tap->sub_0892700(character(m));
    tap->sub_0894a90();
    field<U32>(m, 0x3b4) = 5;
    _mm_storeu_ps(&field<float>(m, 0x2b0), _mm_loadu_ps(&field<float>(m, 0x2a0)));
    field<U8>(m, 0x3c8) |= 1;
    auto* control = sub_08681a0(character(m));
    control->sub_089e270(tap->sub_0891ae0());
    field<U32>(m, 0x224) = frame(character(m));
    field<U32>(m, 0x440) = 0;
    m->SetupNextState(reinterpret_cast<Unk_FsmStateDesc*>(g_167b300), nullptr, 0);
    m->sub_0c02960();
}

// @func 0x00087be20
void sub_087be20(NavDetail::Machine* m, const char* file, U32 line, const char* func)
{
    field<const char*>(m, 0x860) = file;
    field<U32>(m, 0x868) = line;
    field<const char*>(m, 0x870) = func;
    auto* desc = current(m);
    if (desc == &g_167b2b8) return;
    field<const Unk_FsmStateDesc*>(m, 0x1d8) = desc;
    field<U8>(m, 0x3c8) &= 0xfd;
    slot<void>(slot<void*>(field<void*>(m, 0x1c8), 0x30), 0x28);
    slot<void>(slot<void*>(field<void*>(m, 0x1c8), 0x50), 0x20);
    desc = current(m);
    if (desc == &g_167b258 || desc == &g_167b2d0 || desc == &g_167b2a0 || desc == &g_167b2e8) {
        auto* c = slot<void*>(field<void*>(m, 0x1c8), 0x20, field<U32>(m, 0x2e4));
        if (c && !slot<bool>(c, 0x68)) slot<void>(c, 0x20);
    }
    m->SetupNextState(&g_167b2b8, nullptr, 0);
    m->sub_0c02960();
    if (field<U32>(m, 0x2e0) == 2) sub_087ad40(m);
    sub_087b780(m, 0);
    sub_087ab20(m);
    field<U32>(m, 0x2d8) = emptyHandle();
    sub_087a930(m);
}

// @func 0x00087bfc0
bool sub_087bfc0(NavDetail::Machine* m)
{
    return m->SetupNextState(&g_167b2b8, nullptr, 0);
}

// @func 0x00087bfd0
void sub_087bfd0(NavDetail::Machine* m)
{
    if (!field<void*>(m, 0x1d8)) return;
    auto* anim = sub_07dcc00(character(m));
    auto* layer = static_cast<Unk_AnimStateLayer*>(sub_09fade0(anim));
    constexpr U64 mask = 0x2000000000ull;
    bool currentSet = false;
    bool pendingSet = false;
    if (auto* instance = sub_09fbd30(layer)) {
        instance->sub_09e2b40();
        currentSet = field<U64>(instance, 0xf8) & mask;
    }
    auto* request = sub_09cd620(layer, 0);
    if (request && field<U8>(request, 0xdc) == 4) {
        auto* source = static_cast<const Unk_AnimTreeKeySource*>(sub_09fa7c0(anim));
        if (auto* record = sub_09b4c20(source, field<U32>(request, 0xe0))) {
            ScopedTempAllocator temp("", 0, "");
            Unk_AnimStateSnapshot snapshot;
            field<U64>(&snapshot, 0x70) = 0;
            field<U8>(&snapshot, 0x9c) = 0;
            size_t size = size_t(sub_09f4e30(&g_172a850)) * 64;
            auto* memory = ::operator new[](size);
            Unk_SnapshotNodeHeap heap;
            heap.Init(memory, size, 64, 12345);
            __builtin_memset(&snapshot, 0, 0x70);
            snapshot.m_pHeap = &heap;
            auto* table = static_cast<const Unk_AnimTable*>(sub_09f9650(anim));
            auto* tree = static_cast<const Unk_AnimTreeTable*>(sub_09f9670(anim));
            auto** overlay = field<Unk_AnimOverlay**>(anim, 0x48);
            auto* desc = reinterpret_cast<const Unk_AnimStateDesc*>(sub_09fa790(anim));
            snapshot.SnapshotAnimState(record, tree, overlay ? *overlay : nullptr, nullptr, table, desc);
            pendingSet = field<U64>(&snapshot, 0x68) & mask;
        }
    }
    if (!currentSet && !pendingSet) return;
    field<U8>(m, 0x3c8) |= 2;
    if (auto* action = slot<void*>(field<void*>(m, 0x1c8), 0x30)) {
        Unk_Vec4 direction(forward(field<Unk_Vec4>(character(m), 0x120).m));
        slot<void>(action, 0xe8, &direction);
    }
}

// The position of the block timer's debug text (read, then dropped).
static inline void readLocator(NavDetail::Machine* m)
{
    field<BoundFrame>(character(m), 0xd0).GetLocatorWs();
}

// @func 0x00087c280
bool sub_087c280(NavDetail::Machine* m, const Unk_ActionPack* pack)
{
    if (!pack || pack->m_type != 0xac710201) return false;
    I32 limit = field<I32>(m, 0x22c);
    if (limit <= 0) return false;
    U32 now = frame(character(m));
    I32 elapsed = I32(now - field<U32>(m, 0x228));
    I32 sinceTap = I32(now - field<U32>(m, 0x218));
    bool result = false;
    if (sinceTap < elapsed && elapsed < limit) {
        char text[256];
        sprintf(text, "firstTapBlock %.2f / %.2f", elapsed / 300.0f, limit / 300.0f);
        readLocator(m);
        result = true;
    }
    return result;
}

// @func 0x00087c340
void sub_087c340(NavDetail::Machine* m, Unk_ActionPack* pack)
{
    sub_087aee0(m, pack);
    auto* c = slot<void*>(field<void*>(m, 0x1c8), 0x20, field<U32>(m, 0x2e4));
    auto& params = field<Unk_CinematicParams>(m, 0x2f0);
    slot<void>(c, 0xa8, pack, &params);
    field<U8>(m, 0x3c8) &= 0xfe;
    params = Unk_CinematicParams();
    if (resolve(m, 0x230) == pack) {
        m->SetupNextState(&g_167b2d0, nullptr, 0);
        m->sub_0c02960();
    } else {
        if (field<U32>(m, 0x2e4) != 0xac710201) {
            slot<const char*>(pack, 0x30);
            if (resolve(m, 0x230)) slot<const char*>(resolve(m, 0x230), 0x30);
            RECON_ASSERT(field<U32>(m, 0x2e4) == 0xac710201,
                         "GetActionPackUsageType() == ActionPack::kTraversalActionPack",
                         NAV_STATE_FILE, "BeginEnterActionPack", 0x617);
        }
        sub_087bcb0(m);
    }
}

// @func 0x00087c510
Unk_ActionPack* sub_087c510(void* m)
{
    return resolve(static_cast<Machine*>(m), 0x230);
}

// @func 0x00087c520
bool sub_087c520(NavDetail::Machine* m)
{
    return m->SetupNextState(reinterpret_cast<Unk_FsmStateDesc*>(g_167b300), nullptr, 0);
}

// @func 0x00087c530
void sub_087c530(NavDetail::Machine* m)
{
    if (field<U32>(m, 0x80)) {
        sub_08795a0(m, 5, &field<Unk_Vec4>(m, 0x2a0));
        m->SetupNextState(&g_167b330, nullptr, 0);
        m->sub_0c02960();
        return;
    }
    U32 mode = 5;
    if (resolve(m, 0x230)) {
        field<U32>(m, 0x2d8) = field<U32>(m, 0x230);
        mode = 0;
    }
    sub_08795a0(m, mode, &field<Unk_Vec4>(m, 0x2a0));
    m->SetupNextState(&g_167b270, nullptr, 0);
    m->sub_0c02960();
    field<U8>(m, 0x3c8) |= 1;
    field<U8>(m, 0x3d0) &= 0x7f;
    field<U32>(m, 0x3f4) = frame(GetContextProcess());
}

// @func 0x00087c600
bool sub_087c600(NavDetail::Machine* m, const Unk_Vec4* pos)
{
    auto* map = sub_08681a0(character(m))->m_pNavMap;
    I32 cell = 0;
    if (!map->sub_08ab8a0(*pos, &cell)) return false;
    const U64 index = U32(cell);
    const U64* words = &field<U64>(map, 0xe20);
    U64 bits = words[index >> 6];
    return !(bits & (U64(1) << (index & 63)));
}

// @func 0x00087c670
bool sub_087c670(NavDetail::Machine* m, void* path)
{
    float threshold = field<float>(sub_0869610(character(m)), 0xa4);
    I32 age = I32(frame(GetContextProcess()) - field<U32>(m, 0x3f0));
    auto* context = GetContextProcess();
    auto& flags = field<U8>(m, 0x3c8);
    auto& status = field<U8>(m, 0x3d0);
    auto pending = [m, &flags]() { return (flags & 1) && !field<U8>(m, 0x3d1); };
    if (field<U8>(m, 0x3d1)) return false;
    if (field<U32>(m, 0x80)) return !(status & 2) || pending();
    if ((status & 3) == 1) {
        sub_087b0c0(m);
        return true;
    }
    auto& mode = field<U32>(m, 0x3b4);
    if (!field<U8>(path, 0x414)) {
        if (I32(frame(context) - field<U32>(m, 0x3f4)) / 300.0f > 0.25f) {
            if (auto* owner = blockingOwner(m)) {
                slot<const char*>(owner, 0x30);
                sub_087b0c0(m);
                return true;
            }
            if (mode == 2) return true;
            if (flags & 0x10) {
                sub_087b0c0(m);
                return true;
            }
        }
        flags |= 1;
        return pending();
    }
    if (!(threshold > field<float>(path, 0x410))) return pending();
    RECON_ASSERT(field<U32>(path, 0) <= 64, "m_count >= 0 && m_count <= kMaxCount",
                 ".\\gamelib/gameplay/nav/path-waypoints.h", "GetWaypointCount", 38);
    U32 index = field<U32>(path, 0) - 1;
    auto point = index < 64 ? field<Unk_Vec4>(path, 16 + index * 16).m : _mm_setzero_ps();
    float distance = distanceXZ(field<Unk_Vec4>(m, 0x2b0).m, point);
    if (distance < 0.3535f && mode != 3) return pending();
    if (!(status & 0x20)) {
        if (age / 300.0f > 0.5f) flags |= 1;
        return pending();
    }
    auto* pack = resolve(m, 0x3e8);
    auto* control = sub_08681a0(character(m));
    auto& pointOut = field<Unk_Vec4>(m, 0x400);
    if (control->field_24 > distance && pack && !mode) {
        field<Unk_Vec4>(m, 0x2b0) = pointOut;
        return false;
    }
    if (!(distance < 0.3535f) && field<U8>(path, 0x415)) {
        if (mode == 4) return pending();
        sub_08795a0(m, 4, &pointOut);
        return false;
    }
    sub_08795a0(m, 3, &pointOut);
    status |= 0x80;
    field<U32>(m, 0x3f8) = frame(GetContextProcess());
    if (field<U32>(m, 0x2e0) && current(m) != &g_167b2a0) {
        resolve(m, 0x2d8);
        if (current(m) != &g_167b2a0) {
            sub_087ab20(m);
            field<U32>(m, 0x2d8) = emptyHandle();
        }
    }
    return pending();
}

// @func 0x00087ca50
float sub_087ca50(NavDetail::Machine* m)
{
    if (field<U32>(m, 0x3b4) <= 2)
        return field<float>(sub_0869610(character(m)), 0x54);
    return field<float>(m, 0x2c0);
}

// @func 0x00087ca90
bool sub_087ca90(const Unk_Vec4* a, const Unk_Vec4* b, float radius)
{
    auto* obj = slot<void*>(g_1524a70.field_00, 0x60, 0);
    if (!obj) return false;
    auto pos = field<BoundFrame>(obj, 0xd0).GetLocatorWs().m_pos;
    auto segment = _mm_sub_ps(b->m, a->m);
    auto delta = _mm_sub_ps(pos.m, a->m);
    auto lenSq = UnkV_Dot3(segment, segment);
    if (!(_mm_cvtss_f32(lenSq) < 1.1920928955078125e-7f)) {
        auto projection = _mm_mul_ss(UnkV_Dot3(segment, delta), UnkV_RecipNR(lenSq));
        float t = _mm_cvtss_f32(projection);
        t = !(t <= 1.0f) ? 1.0f : t >= 0.0f ? t : 0.0f;
        delta = _mm_sub_ps(delta, _mm_mul_ps(segment, _mm_set1_ps(t)));
    }
    return !(_mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(delta, delta))) > radius);
}

// @func 0x00087cc30
bool sub_087cc30(NavDetail::Machine* m)
{
    return m->m_pState && slot<bool>(m->m_pState, 0x40);
}

// @func 0x00087cc50
void sub_087cc50(NavDetail::Machine* m)
{
    auto* control = sub_08681a0(character(m));
    if (!control) return;
    auto* lock = &field<volatile int64_t>(m, 0x60);
    Unk_SpinLockAcquire(lock);
    auto* owner = character(m);
    auto* parent = field<BoundFrame>(owner, 0xd0).GetParentSpace();
    U32 mask = control->field_2c;
    auto& reachable = field<Unk_ReachablePolysResults*>(m, 0x3b8);
    if (reachable) {
        auto pos = field<Unk_Vec4>(owner, 0x110);
        if (reachable->m_pCounter) sub_0899400(reachable);
        float radius = field<float>(control->m_pNavMap, 0x3890) * 0.5f * 170.0f * 1.41421356f;
        Unk_NavMeshHandle handle;
        sub_08990b0(&handle, sub_08990d0(&control->m_hMesh));
        Unk_ReachablePolysParams params{};
        params.field_00 = pos;
        params.m_radius = radius;
        params.m_yThreshold = 2;
        params.field_18 = 1000;
        params.field_20[0] = handle.m_id;
        params.field_34 = mask;
        params.field_38 = control->field_30;
        params.field_3c = 1u << (control->field_34 & 31);
        params.field_44 = 0xffbbbbbb;
        BeginFindReachableNavPolys(params, "", 0, "", reachable);
    }
    auto& status = field<U8>(m, 0x3d0);
    status = (status & 0xf7) | (U8(sub_087d210(m)) << 3);
    auto start = field<Unk_Vec4>(character(m), 0x110);
    auto poly = control->m_hPoly;
    bool valid = true;
    auto* traversal = reinterpret_cast<Unk_FsmStateDesc*>(g_167b300);
    if (current(m) == traversal) {
        if (auto* pack = static_cast<TraversalActionPack*>(resolve(m, 0x2dc))) {
            if (field<Unk_Binding>(pack, 0xd0) == field<Unk_Binding>(character(m), 0xd0)) {
                auto pos = pack->sub_0891040();
                start = localPosition(field<BoundFrame>(character(m), 0xd0).GetParentSpace(), pos);
                poly = NavPolyHandle(pack->sub_0891ae0()).m_id;
            } else valid = false;
        }
    }
    auto* desc = current(m);
    auto& flags = field<U8>(m, 0x3c8);
    if (desc == &g_167b318 || desc == &g_167b270 ||
        desc == reinterpret_cast<Unk_FsmStateDesc*>(g_167b288) || desc == traversal) {
        auto* mesh = sub_08990d0(&control->m_hMesh);
        auto* last = &field<Unk_NavMeshHandle>(m, 0x3d8);
        if (mesh && sub_08990d0(last) != mesh) {
            sub_08990d0(last);
            flags |= 1;
        }
    }
    auto& pending = field<Unk_PathFindResults*>(m, 0x3c0);
    if (pending) {
        Unk_PathFindResults result;
        __builtin_memset(&result, 0, 0x470);
        result.field_410 = -1;
        result.field_444 = 3.402823466e38f;
        control->sub_089ff00(pending, &result);
        pending = nullptr;
    }
    if (valid && ((flags & 1) || (status & 8))) {
        if (status & 8) waypointCount(&field<Unk_PathWaypoints>(m, 0x440));
        flags &= 0xfb;
        auto goal = field<Unk_Vec4>(m, 0x2a0);
        U32 mode = field<U32>(m, 0x3b4);
        if (mode == 1 || mode == 2 || (mode == 0 && (field<U8>(m, 0x3a4) & 0x10))) {
            goal = field<Unk_Vec4>(m, 0x2b0);
            mask = 0;
        }
        NavPolyHandle end(nullptr);
        pending = sub_089fd80(control, *parent, character(m), start, goal, poly, end.m_id,
                              mask, "", 0, "", field<U32>(m, 0x2d8));
        field<U32>(m, 0x3f0) = frame(character(m));
    } else pending = nullptr;
    Unk_SpinLockRelease(lock);
}

// @func 0x00087d210
bool sub_087d210(NavDetail::Machine* m)
{
    if (g_15207a0[0x77]) return false;
    auto count = [m]() {
        RECON_ASSERT(field<U32>(m, 0x440) <= 64, "m_count >= 0 && m_count <= kMaxCount",
                     ".\\gamelib/gameplay/nav/path-waypoints.h", "GetWaypointCount", 38);
        return field<U32>(m, 0x440);
    };
    auto distance = [m, &count](__m128 pos) {
        U32 index = count() - 1;
        auto point = index < 64 ? field<Unk_Vec4>(m, 0x450 + index * 16).m : _mm_setzero_ps();
        auto diff = _mm_sub_ps(pos, point);
        auto sq = _mm_mul_ps(diff, diff);
        return _mm_cvtss_f32(UnkV_SafeSqrt(_mm_add_ps(UnkV_Splat0(sq), UnkV_Splat2(sq))));
    };
    if (count() - 2 > 62) return false;
    if (distance(field<Unk_Vec4>(m, 0x2b0).m) < 0.3535f) return false;
    float d = distance(field<BoundFrame>(character(m), 0xd0).GetLocatorWs().m_pos.m);
    return !(d > field<float>(sub_0869610(character(m)), 0xa8));
}

// @func 0x00087d450
void sub_087d450(NavDetail::Machine* m, void* data, bool flag)
{
    Unk_ScopedProcessWriteLock lock("", 0, "");
    auto* control = sub_08681a0(character(m));
    auto* path = static_cast<Unk_NavMapPath*>(data);
    if (control) {
        field<BoundFrame>(character(m), 0xd0).GetParentSpace();
        control->sub_089f300(path);
        if (!path->field_414 && field<U32>(m, 0x3b4) == 1) {
            auto pos = field<Unk_Vec4>(character(m), 0x110);
            auto target = field<Unk_Vec4>(m, 0x2b0);
            if (distanceXZ(pos.m, target.m) < 0.25f &&
                __builtin_fabsf(_mm_cvtss_f32(UnkV_Splat1(_mm_sub_ps(pos.m, target.m)))) < 0.25f) {
                path->m_points[0] = pos;
                path->m_count = 2;
                path->m_points[1] = target;
                path->field_414 = true;
            }
        }
    } else path->field_414 = false;
    auto& suspended = field<U8>(m, 0x3d1);
    if (suspended) {
        auto& stored = field<Unk_PathWaypoints>(m, 0x440);
        sub_087d9d0(m, &stored);
        U32 dt = field<U32>(field<void*>(character(m), 0xb0), 0x1c);
        field<U32>(m, 0x3f4) += dt;
        field<U32>(m, 0x3f8) += dt;
        path->m_count = stored.m_count;
        for (U32 i = 0; i < 64; ++i) path->m_points[i] = stored.m_points[i];
        path->field_414 = waypointCount(&stored) > 1;
        field<float>(path, 0x410) = stored.sub_08975f0();
        suspended = 0;
    }
    auto& queued = field<U32>(m, 0x80);
    if (queued && !slot<bool>(character(m), 0x9e8) && field<U32>(m, 0x2e4)) {
        auto* action = slot<void*>(field<void*>(m, 0x1c8), 0x20, field<U32>(m, 0x2e4));
        if (action && slot<bool>(action, 0x60)) slot<void>(action, 0x78);
    }
    bool update = true;
    auto& flags = field<U8>(m, 0x3c8);
    if (slot<bool>(character(m), 0x9e8)) {
        update = !sub_087df90(m);
        if (m->m_pState && slot<bool>(m->m_pState, 0x40) && !(flags & 8)) {
            if (queued) {
                sub_0879a60(m);
                flags |= 8;
                update = false;
            }
        } else flags &= ~8;
    }
    bool wasSuspended = suspended;
    suspended = sub_087e220(m);
    if (!suspended) sub_087cc50(m);
    if (!update) return;
    auto* desc = current(m);
    if (desc == &g_167b270 || desc == reinterpret_cast<Unk_FsmStateDesc*>(g_167b288) || desc == &g_167b330) {
        if (field<U32>(m, 0x120) == 4 && field<U32>(m, 0x208) == 2 && !resolve(m, 0x230)) {
            sub_087b0c0(m);
            return;
        }
        if (field<U32>(m, 0x3b4) <= 2 && sub_0898560(&field<U32>(m, 0x2d8))) {
            sub_087ab20(m);
            field<U32>(m, 0x2d8) = emptyHandle();
            sub_087c530(m);
            return;
        }
    }
    if (wasSuspended) field<U8>(m, 0x3d0) &= 0xef;
    else sub_087e360(m, path);
    m->sub_0c02960();
    if (m->m_pState) slot<void>(m->m_pState, 0x30, path, flag);
    bool waiting = current(m) == &g_167b270 ? (flags & 0x20) != 0 : sub_08795c0(m);
    if (!waiting) field<U32>(m, 0x210) = frame(character(m));
}

// @func 0x00087d9d0
void sub_087d9d0(NavDetail::Machine* m, Unk_PathWaypoints* path)
{
    if (!path) return;
    U32 count = waypointCount(path);
    if (!count) return;
    if (current(m) == reinterpret_cast<Unk_FsmStateDesc*>(g_167b300)) {
        auto* pack = static_cast<TraversalActionPack*>(resolve(m, 0x2dc));
        if (!pack || field<Unk_Binding>(pack, 0xd0) == field<Unk_Binding>(character(m), 0xd0)) return;
        if (waypointCount(path) > 1) return;
        auto pos = pack->sub_0891040();
        path->m_points[0] = localPosition(field<BoundFrame>(character(m), 0xd0).GetParentSpace(), pos);
        path->m_count = 2;
        path->m_points[1] = field<Unk_Vec4>(m, 0x2b0);
        return;
    }
    auto start = field<Unk_Vec4>(character(m), 0x110);
    path->sub_08972e0(0, start);
    auto* control = sub_08681a0(character(m));
    RECON_ASSERT(control, "pNavControl", NAV_STATE_FILE, "UpdateSuspendedPath", 0xc45);
    auto* map = control->m_pNavMap;
    float radius = map ? field<float>(map, 0x3890) : 0.2f;
    if (count > 2) {
        for (U32 i = count - 1; i > 0; --i) {
            auto point = path->m_points[i];
            auto next = i + 1 < count ? path->m_points[i + 1] : point;
            float distance = distance3(point.m, start.m);
            if (!(distance < radius) && !(distance <= 1 && control->sub_089f670(start, point) &&
                (i + 1 == count || control->sub_089f670(start, next)))) continue;
            auto copy = *path;
            path->m_count = 1;
            path->m_points[0] = start;
            for (U32 j = i + 1; j + 1 < count && path->m_count < 64; ++j)
                path->m_points[path->m_count++] = copy.m_points[j];
            if (path->m_count < 64) path->m_points[path->m_count++] = copy.m_points[count - 1];
            break;
        }
    }
    for (U32 i = 0; i < waypointCount(path); ++i) {
        Unk_Vec4 point(_mm_blend_ps(path->m_points[i].m, start.m, 2));
        path->sub_08972e0(i, point);
    }
    if (map) {
        auto& used = field<I32>(map, 0x39e4);
        used = 0;
        for (U32 i = 0; i < waypointCount(path); ++i) {
            if (used < 16) field<Unk_Vec4>(map, 0x38e0 + 16 * used++) = path->m_points[i];
        }
    }
}

// @func 0x00087df90
bool sub_087df90(NavDetail::Machine* m)
{
    if (!(field<U8>(m, 0x3c8) & 2)) return false;
    field<U8>(m, 0x3c8) &= 0xfd;
    auto* desc = field<const Unk_FsmStateDesc*>(m, 0x1d8);
    Unk_NavMask mask{};
    mask.set(slot<U32>(field<void*>(m, 0x1c8), 0x28));
    sub_0874750(field<Unk_NavActions*>(m, 0x1c8), &mask);
    field<const char*>(m, 0x860) = "<invalid-file>";
    field<U32>(m, 0x868) = ~0u;
    field<const char*>(m, 0x870) = "<invalid-func>";
    if (field<U32>(desc, 0x10) == 0xaba3754a && (field<U32>(m, 0x3b4) & ~1u) == 2)
        desc = reinterpret_cast<const Unk_FsmStateDesc*>(g_167b288);
    switch (field<U32>(desc, 0x10)) {
    case 0xaba3754a:
        if (field<U32>(m, 0x80)) break;
        // fall through
    case 0x44823577:
    case 0xe8ee4a84:
    case 0x13086739: {
        auto* action = slot<void*>(field<void*>(m, 0x1c8), 0x30);
        alignas(16) U8 info[0x30];
        info[0x18] = 0;
        sub_087a980(info, m);
        field<float>(info, 0x20) = field<float>(m, 0x124);
        slot<void>(action, 0x98, info);
        break;
    }
    case 0x3353b841:
    case 0x3e7a13f6:
    case 0x653cd352:
    case 0x724bb109:
    case 0x6b9b3539:
    case 0x85b18d4b:
        if (auto* control = sub_08681a0(character(m))) {
            control->sub_089e1d0(nullptr);
            Unk_Vec4 pos = field<Unk_Vec4>(character(m), 0x110);
            sub_089e6d0(control, &pos, reinterpret_cast<Unk_NavCharacter*>(character(m)));
        }
        if (!field<U8>(m, 0x3c9)) {
            sub_087c530(m);
            return true;
        }
        field<U8>(m, 0x3c9) = 0;
        break;
    case 0x19ec9068:
        break;
    default:
        return true;
    }
    m->SetupNextState(&g_167b330, nullptr, 0);
    m->sub_0c02960();
    return true;
}

// @func 0x00087e220
bool sub_087e220(NavDetail::Machine* m)
{
    auto* config = sub_0869610(character(m));
    if (field<U32>(m, 0x208) == 2 && field<U32>(m, 0x120) != 1 &&
        field<float>(config, 0xa4) > field<float>(m, 0x3ec)) {
        U32 count = field<U32>(m, 0x440);
        if (count > 64) {
            RECON_ASSERT(false, "m_count >= 0 && m_count <= kMaxCount",
                         ".\\gamelib/gameplay/nav/path-waypoints.h", "GetWaypointCount", 38);
            count = field<U32>(m, 0x440);
        }
        __m128 point = _mm_setzero_ps();
        if (count - 1 < 64) point = (&field<Unk_Vec4>(m, 0x450))[count - 1].m;
        auto diff = _mm_sub_ps(_mm_loadu_ps(&field<float>(m, 0x2b0)), point);
        auto sq = _mm_mul_ps(diff, diff);
        auto distance = UnkV_SafeSqrt(_mm_add_ps(UnkV_Splat0(sq), UnkV_Splat2(sq)));
        if (!(_mm_cvtss_f32(distance) < 0.3535f)) return false;
    }
    return !sub_08aa4d0(g_1693b80, character(m));
}

// @func 0x00087e360
void sub_087e360(NavDetail::Machine* m, void* path)
{
    auto& flags = field<U8>(m, 0x3d0);
    flags = ((flags | 0x10) & 0xbf) | (field<U8>(path, 0x414) << 6);
    field<float>(m, 0x3ec) = field<float>(path, 0x410);
    field<float>(m, 0x430) = field<float>(path, 0x410);
    if (field<U8>(path, 0x414)) {
        field<U32>(m, 0x3f4) = frame(GetContextProcess());
        RECON_ASSERT(field<U32>(path, 0) <= 64, "m_count >= 0 && m_count <= kMaxCount",
                     ".\\gamelib/gameplay/nav/path-waypoints.h", "GetWaypointCount", 38);
        U32 count = field<U32>(path, 0);
        U32 index = count <= 64 ? count - 1 : ~0u;
        field<Unk_Vec4>(m, 0x400) = field<Unk_Vec4>(path, 16 + size_t(index) * 16);
    }
    if (!(flags & 1)) return;
    flags &= 0xfe;
    if (!(flags & 2)) return;
    auto* pack = resolve(m, 0x2d8);
    auto& mode = field<U32>(m, 0x3b4);
    auto& target = field<Unk_Vec4>(m, 0x410);
    if (mode <= 2 && (!pack || (field<U8>(pack, 0xb4) & 1))) {
        field<U8>(m, 0x3c8) |= 1;
        sub_087ab20(m);
        field<U32>(m, 0x2d8) = emptyHandle();
        sub_08795a0(m, 3, &target);
        return;
    }
    switch (mode) {
    case 0: {
        auto* active = resolve(m, 0x2d8);
        auto* next = resolve(m, 0x3e8);
        if (active && (!next || next == active)) {
            sub_08795a0(m, 0, &target);
            return;
        }
        break;
    }
    case 1:
    case 2:
        sub_08795a0(m, mode, &target);
        return;
    case 3: {
        auto* desc = current(m);
        if (!desc || !(flags & 0x20)) return;
        auto id = field<U32>(desc, 0x10);
        if (id != 0x3353b841 && id != 0xaba3754a) return;
        auto diff = _mm_sub_ps(field<Unk_Vec4>(m, 0x400).m, target.m);
        auto sq = _mm_mul_ps(diff, diff);
        float distance = _mm_cvtss_f32(UnkV_SafeSqrt(_mm_add_ps(UnkV_Splat0(sq), UnkV_Splat2(sq))));
        if (!(distance < 0.3535f || field<float>(path, 0x410) > 2.0f)) return;
        flags &= 0x7f;
        if (desc == &g_167b330) {
            m->SetupNextState(&g_167b270, nullptr, 0);
            m->sub_0c02960();
        }
        break;
    }
    case 4:
    case 5:
        break;
    default:
        return;
    }
    auto* next = resolve(m, 0x3e8);
    if (!next) next = resolve(m, 0x230);
    if (resolve(m, 0x2d8) != next) {
        auto* desc = current(m);
        if (desc != reinterpret_cast<Unk_FsmStateDesc*>(g_167b300) &&
            desc != &g_167b2e8 && desc != &g_167b2a0) sub_087ab20(m);
        U32 handle;
        sub_0898520(&handle, next);
        field<U32>(m, 0x2d8) = handle;
    }
    if (next)
        sub_0878b00(&field<Unk_CinematicParams>(m, 0x2f0), next,
                    reinterpret_cast<Unk_NavCharacter*>(character(m)));
    sub_08795a0(m, next ? 0 : 5, &target);
}

// @func 0x00087e6e0
void sub_087e6e0(NavDetail::Machine* m, void* data)
{
    Unk_ScopedProcessWriteLock lock("", 0, "");
    if (m->m_pState) slot<void>(m->m_pState, 0x38, data);
}

// @func 0x00087e730
void sub_087e730(NavDetail::Machine* m, void* data)
{
    Unk_ScopedProcessWriteLock guard("", 0, "");
    auto* lock = &field<volatile int64_t>(m, 0x60);
    Unk_SpinLockAcquire(lock);
    auto start = field<Unk_Vec4>(character(m), 0x110);
    if (current(m) == reinterpret_cast<Unk_FsmStateDesc*>(g_167b300)) {
        auto* pack = static_cast<TraversalActionPack*>(resolve(m, 0x2dc));
        if (pack && !(field<Unk_Binding>(pack, 0xd0) == field<Unk_Binding>(character(m), 0xd0))) {
            auto pos = pack->sub_0891040();
            start = localPosition(field<BoundFrame>(character(m), 0xd0).GetParentSpace(), pos);
        }
    }
    auto* control = sub_08681a0(character(m));
    sub_089e6d0(control, &start, reinterpret_cast<Unk_NavCharacter*>(character(m)));
    auto& status = field<U8>(m, 0x3d0);
    auto& flags = field<U8>(m, 0x3c8);
    auto* path = &field<Unk_PathWaypoints>(m, 0x440);
    if (status & 0x10) {
        if (field<U8>(data, 0x414)) *path = field<Unk_PathWaypoints>(data, 0);
        else path->m_count = 0;
    }
    if ((flags & 4) && waypointCount(path) >= 2) path->sub_0897210(field<Unk_Vec4>(m, 0x2b0));
    U32 oldCount = waypointCount(path);
    auto notify = [m](U32 message, void* pointer, bool value) {
        auto* owner = character(m);
        auto* record = owner ? field<Unk_ProcessHandleRec*>(owner, 0x78) : nullptr;
        U32 id = owner ? field<U32>(owner, 0x8c) : 0;
        Unk_BoxedValue result, none{}, ptr{0, 0, 9}, boolean{U64(value), 0, 2};
        sub_0becb40(reinterpret_cast<void**>(&ptr.m_value), pointer);
        bool first = message == 0xc01b31af;
        sub_0a71ca0(&result, nullptr, 0, message, record, id,
                    first ? &ptr : &boolean, first ? &none : &ptr, &none, &none);
    };
    if (status & 0x20) notify(0xc01b31af, path, false);
    GetContextProcess();
    status &= 0xdf;
    auto& pending = field<Unk_PathFindResults*>(m, 0x3c0);
    auto& mesh = field<Unk_NavMeshHandle>(m, 0x3e0);
    if (pending) {
        Unk_PathFindResults result;
        __builtin_memset(&result, 0, 0x470);
        result.field_410 = -1;
        result.field_444 = 3.402823466e38f;
        control->sub_089ff00(pending, &result);
        status = (status & 0xfc) | (result.field_421 << 1) | 1;
        field<U32>(m, 0x420) = result.field_460;
        flags &= 0xfe;
        if (!(status & 8)) {
            Unk_AllocContext ctx{11};
            path = static_cast<Unk_PathWaypoints*>(sub_0c81190(0x410, &ctx));
            *path = field<Unk_PathWaypoints>(&result, 0);
        } else {
            U32 count = waypointCount(&result);
            for (U32 i = 1; i < count; ++i)
                if (path->m_count < 64) path->m_points[path->m_count++] = result.m_points[i];
        }
        if (status & 2) {
            status = (status & 0xdf) | ((status & 8) ? 0 : 0x20);
            field<Unk_Vec4>(m, 0x410) = result.field_450;
            field<I32>(m, 0x3e8) = result.field_410;
            sub_08990b0(&field<Unk_NavMeshHandle>(m, 0x3d8), sub_08990d0(&control->m_hMesh));
            mesh = field<Unk_NavMeshHandle>(&result, 0x428);
            status = (status & 0xfb) | (sub_08990f0(&mesh) ? 4 : 0);
            field<U32>(m, 0x424) = field<U32>(&result, 0x430);
            notify(0xc5c9e375, pending, status & 0x20);
        }
    }
    if (flags & 4) {
        path->sub_0897210(field<Unk_Vec4>(m, 0x2b0));
        flags &= 0xfb;
    }
    pending = nullptr;
    if (!field<U8>(m, 0x3d1)) {
        Unk_NavId polys[255];
        U32 count = 0;
        auto& results = field<Unk_ReachablePolysResults*>(m, 0x3b8);
        if (results) {
            sub_0899400(results);
            for (; count < results->m_count && count < 255; ++count) polys[count] = results->m_polys[count];
        }
        auto options = control->m_flags;
        options.m_bits &= ~6;
        if (!(status & 0x20)) {
            options.m_bits |= 2;
            if (status & 8) options.m_bits |= 4;
        }
        options.field_3 = (options.m_bits & 4) ? oldCount : 0;
        control->sub_089ebc0(options);
        control->sub_089ebd0(&start, character(m), path, polys, count, &mesh);
    }
    Unk_SpinLockRelease(lock);
}

// @func 0x00087ef20
void sub_087ef20(NavDetail::Machine* m, const Unk_Mat44* transform)
{
    auto apply = [=](size_t offset) {
        auto v = _mm_loadu_ps(&field<float>(m, offset));
        auto x = _mm_mul_ps(UnkV_Splat0(v), transform->row[0].m);
        auto y = _mm_mul_ps(UnkV_Splat1(v), transform->row[1].m);
        auto z = _mm_mul_ps(UnkV_Splat2(v), transform->row[2].m);
        auto result = _mm_add_ps(_mm_add_ps(z, _mm_add_ps(x, y)), transform->row[3].m);
        _mm_storeu_ps(&field<float>(m, offset), result);
    };
    apply(0x2a0);
    if (field<U32>(m, 0x208) == 2) {
        field<Request>(m, 0x80).copyFrom(field<Request>(m, 0x120));
        auto& flags = field<U8>(m, 0x3d0);
        if (flags & 1) {
            flags &= 0xfe;
            apply(0x2b0);
        }
    }
}

// @func 0x00087f060
void sub_087f060(NavDetail::Machine* m, void* path, bool flag)
{
    if (field<U8>(path, 0x414)) {
        auto delta = _mm_sub_ps(_mm_loadu_ps(&field<float>(path, 0x20)),
                                _mm_loadu_ps(&field<float>(character(m), 0x110)));
        delta = _mm_blend_ps(delta, _mm_setzero_ps(), 0xa);
        auto sq = UnkV_Dot3(delta, delta);
        if (UnkV_AllTrue(_mm_cmplt_ps(_mm_set1_ps(0.5f), UnkV_SafeSqrt(sq))))
            _mm_storeu_ps(&field<float>(m, 0x850), _mm_mul_ps(delta, UnkV_RsqrtNR(sq)));
    }
    auto* actions = field<void*>(m, 0x1c8);
    if (!actions || !slot<void*>(actions, 0x30)) return;
    alignas(16) U8 info[0x20];
    info[0x18] = 0;
    sub_087a980(info, m);
    auto* c = slot<void*>(field<void*>(m, 0x1c8), 0x30);
    using Fn = void (*)(void*, void*, U8*, U32, U32);
    auto fn = field<Fn>(field<void*>(c, 0), 0xd0);
    auto* config = sub_0869610(character(m));
    U32 mode = field<U32>(config, 0x8c);
    if (mode == ~0u) mode = field<U32>(config, 0x88);
    if (mode == ~0u) mode = field<U32>(config, 0x84);
    fn(c, path, info, mode == ~0u ? 0 : mode, U32(flag));
}

// @func 0x00087f240
void sub_087f240(void*)
{
    // Empty in the image (ret).
}

// @func 0x00087f250
void sub_087f250(void*)
{
    // Empty in the image (ret).
}

// @func 0x00087f260
Unk_ActionPack* sub_087f260(NavDetail::Machine* m)
{
    if (field<U32>(m, 0x80)) return resolve(m, 0x110);
    return resolve(m, 0x230);
}

// @func 0x00087f290
bool sub_087f290(NavDetail::Machine* m, Unk_ActionPack* pack)
{
    if (!pack || pack->vf_a0(character(m)) || !pack->vf_a8() || pack->vf_b0(character(m)))
        return false;
    // The type test of 0x866f70 is inlined here [V 0x87f300].
    Process* process = sub_0878380(pack);
    if (!process || !Unk_TypeRecordIsA(process->field_38, g_167af58)) return false;
    auto* other = machine(static_cast<NdGameObject*>(process));
    return other && field<U32>(other, 0x2e0) == 1 &&
           field<float>(m, 0x430) + 0.5f < field<float>(other, 0x430);
}

// @func 0x00087f370
void sub_087f370(NavDetail::Machine* m, Unk_ActionPack* pack)
{
    if (!pack) return;
    if (auto* owner = sub_0866f70(sub_0878380(pack))) {
        sub_0872a80(reinterpret_cast<Unk_NavCharacter*>(owner));
        sub_087ad80(m);
        field<U32>(m, 0x3b4) = 0;
    }
}

// @func 0x00087f3e0
void sub_087f3e0(NavDetail::Machine* m)
{
    sub_087ab20(m);
    union { U32 id; U64 word; } handle;   // Q14: an 8-byte aligned slot in the original
    sub_0898520(&handle.id, nullptr);
    field<U32>(m, 0x2d8) = handle.id;
    field<U32>(m, 0x3b4) = 2;
}

// @func 0x00087f420
void sub_087f420(NavDetail::Machine* m)
{
    field<U8>(m, 0x3c9) = 1;
}

// @func 0x00087f430
void sub_087f430(Unk_BehaviorFsmState* s)
{
    auto* m = reinterpret_cast<Machine*>(s->m_pSelf);
    auto* prev = m->m_pPrevState ? field<const char*>(m->m_pPrevState, 8) : nullptr;
    sub_087f510(s, " NavState change [%s -> %s]", prev ? prev : "<none>", field<const char*>(s->m_pDesc, 8));
    if (resolve(m, 0x2d8)) {
        sub_087f5d0(s, " (");
        sub_087f5d0(s, ")");
    }
    sub_087f5d0(s, "\n");
    const auto* desc = current(m);
    __builtin_memmove(&field<U8>(m, 0x1e8), &field<U8>(m, 0x1e0), 0x20);
    field<const Unk_FsmStateDesc*>(m, 0x1e0) = desc;
    field<U8>(m, 0x3c8) &= 0xdf;
    field<U32>(m, 0x20c) = frame(GetContextProcess());
}

// @func 0x00087f510
void sub_087f510(Unk_BehaviorFsmState* s, const char* fmt, ...)
{
    // Q14: dead read of the state; it keeps the argument that every caller passes in rdi.
    const void* pSelf = s->m_pSelf;
    (void)pSelf;
    char buf[0x800];
    va_list args;
    va_start(args, fmt);
    vsprintf(buf, fmt, args);
    va_end(args);
}

// @func 0x00087f5d0
void sub_087f5d0(Unk_BehaviorFsmState* s, const char* fmt, ...)
{
    // Q14: dead read of the state; it keeps the argument that every caller passes in rdi.
    const void* pSelf = s->m_pSelf;
    (void)pSelf;
    char buf[0x800];
    va_list args;
    va_start(args, fmt);
    vsprintf(buf, fmt, args);
    va_end(args);
}

// @func 0x00087f690
Unk_BehaviorFsmState* sub_087f690(const Unk_FsmStateDesc* desc, void*)
{
    // [V] Stopped. The supplied state buffer is ignored. The machine installs the owner later.
    auto* state = static_cast<Unk_BehaviorFsmState*>(::operator new(0x20));
    field<U32>(state, 0x18) = 0;
    field<void**>(state, 0) = vt_14e56d0 + 2;
    field<const Unk_FsmStateDesc*>(state, 0x10) = desc;
    return state;
}

// @func 0x00087f6d0
void sub_087f6d0(Unk_BehaviorFsmState* s)
{
    auto* m = field<Machine*>(s, 8);
    auto& status = field<U32>(m, 0x208);
    switch (field<U32>(m, 0x3b4)) {
    case 5:
        if (status == 2 && !field<U32>(m, 0x80) && field<U32>(m, 0x120) == 1) {
            status = 3;
            sub_087f510(s, "UpdateStateStopped: status CommandSucceeded (FALLTHROUGH CATCH)\n");
        }
        return;
    case 3:
        if (I32(frame(GetContextProcess()) - field<U32>(m, 0x3f0)) / 300.0f > 0.5f) {
            sub_087f510(s, "UpdateStateStopped: waiting for path to unblock - new static path!\n");
            field<U8>(m, 0x3c8) |= 1;
        }
        return;
    case 2:
        break;
    default:
        return;
    }
    auto* pack = resolve(m, 0x2d8);
    if (!pack) {
        if (field<U32>(m, 0x120) != 4 || resolve(field<Machine*>(s, 8), 0x230)) {
            sub_087c530(m);
        } else if (field<U32>(field<Machine*>(s, 8), 0x208) == 2) {
            status = 4;
            sub_087f510(s, "UpdateStateStopped: status CommandFailed (goal action pack disappeared)\n");
        }
        return;
    }
    if (auto* owner = blockingOwner(m)) {
        sub_087f510(s, "UpdateStateStopped: Next AP blocked by '%s' PATH FAILED\n", slot<const char*>(owner, 0x30));
        sub_087b0c0(m);
        return;
    }
    if (slot<bool>(pack, 0xa0, character(m))) {
        I32 limit = field<I32>(m, 0x22c);
        U32 now = frame(character(m));
        I32 elapsed = I32(now - field<U32>(m, 0x228));
        if (field<U32>(pack, 8) != 0xac710201 || limit <= 0 ||
            I32(now - field<U32>(m, 0x218)) >= elapsed || elapsed >= limit) {
            sub_087c530(m);
            return;
        }
        char text[256];
        sprintf(text, "firstTapBlock %.2f / %.2f", elapsed / 300.0f, limit / 300.0f);
        field<BoundFrame>(character(m), 0xd0).GetLocatorWs();
    }
    if (field<U8>(pack, 0xb4) & 1) {
        if (field<U32>(pack, 8) == 0xac710201 &&
            !static_cast<TraversalActionPack*>(pack)->sub_0892470()) return;
    } else {
        if (slot<bool>(pack, 0xa0, character(m)) || !slot<bool>(pack, 0xa8) ||
            slot<bool>(pack, 0xb0, character(m))) return;
        auto* owner = sub_0866f70(sub_0878380(pack));
        if (!owner || !machine(owner) || field<U32>(machine(owner), 0x2e0) != 1) return;
        if (!(field<float>(machine(owner), 0x430) > field<float>(m, 0x430) + 0.5f)) return;
        if (auto* other = sub_0866f70(sub_0878380(pack))) {
            sub_0872a80(reinterpret_cast<Unk_NavCharacter*>(other));
            sub_087ad80(m);
            field<U32>(m, 0x3b4) = 0;
        }
    }
    sub_087c530(m);
}

// @func 0x00087fab0
Unk_BehaviorFsmState* sub_087fab0(const Unk_FsmStateDesc* desc, void*)
{
    // [V] Starting. The supplied state buffer is ignored. The machine installs the owner later.
    auto* state = static_cast<Unk_BehaviorFsmState*>(::operator new(0x20));
    field<U32>(state, 0x18) = 0;
    field<void**>(state, 0) = vt_14e5728 + 2;
    field<const Unk_FsmStateDesc*>(state, 0x10) = desc;
    return state;
}

// @func 0x00087faf0
void sub_087faf0(Unk_BehaviorFsmState* s, void* path)
{
    auto* m = field<Machine*>(s, 8);
    auto* owner = character(m);
    auto& flags = field<U8>(m, 0x3c8);
    flags |= 0x20;
    if (sub_087c670(m, path) || !field<U8>(path, 0x414)) return;
    flags &= 0xdf;
    auto* move = locomotion(field<Machine*>(s, 8));
    auto* pack = resolve(m, 0x2d8);
    if (pack && !field<U32>(m, 0x3b4) && !field<U32>(field<Machine*>(s, 8), 0x2e0) &&
        slot<bool>(pack, 0xa0, owner) && field<float>(path, 0x410) <= 16) {
        alignas(16) U8 context[0x4a0];
        auto* nav = reinterpret_cast<Unk_NavCharacter*>(owner);
        sub_0866fb0(context, nav);
        context[0x7d] = 1;
        auto* action = actionFor(field<Machine*>(s, 8), field<U32>(pack, 8));
        Unk_CinematicParams params;
        bool locked = field<U8>(m, 0x3a4) & 0x10;
        bool immediate = slot<bool>(action, 0x90, context, pack, &params);
        bool resolved = immediate || (!locked && slot<bool>(action, 0x98, context, pack, &params));
        bool facing = false, close = false;
        auto& active = field<Unk_CinematicParams>(m, 0x2f0);
        if (resolved) active = params;
        if (resolved || !locked) {
            auto pos = field<Unk_Vec4>(owner, 0x110).m;
            auto dir = forward(field<Unk_Vec4>(owner, 0x120).m);
            float limit = field<float>(sub_0869610(owner), 8) * 0.01745329238f;
            float radius = field<float>(sub_0869610(owner), 0x54);
            auto target = resolved ? active.field_60.m : field<Unk_Vec4>(m, 0x2a0).m;
            auto rotation = resolved ? active.field_70.m : field<Unk_Vec4>(pack, 0x70).m;
            facing = angleBetween(dir, forward(rotation)) < limit;
            auto delta = _mm_sub_ps(pos, target);
            close = _mm_cvtss_f32(UnkV_Dot3(delta, delta)) < radius * radius;
        }
        bool force = params.m_b4 & 0x40;
        if (((facing && close) || force) && sub_087ad80(field<Machine*>(s, 8))) {
            sub_087f510(s, "UpdateStateStarting: short-circuit directly into action pack (");
            sub_087f5d0(s, ") facing = %s dist = %s controller = %s\n",
                        facing ? "TRUE" : "false", close ? "TRUE" : "false", force ? "TRUE" : "false");
            U32 currentDemeanor = sub_08682a0(nav);
            U32 desired = sub_086a2e0(nav);
            if (currentDemeanor != desired && field<U32>(pack, 8) == 0xac710200) {
                sub_087f510(s, "Forcing demeanor update before AP short-circuit\n");
                sub_086a250(nav, desired, ~0u);
            }
            sub_087c340(m, pack);
            return;
        }
        if (resolved) {
            bool stop = active.m_b4 & 2;
            if (slot<bool>(move, 0x130) && stop) {
                sub_087f510(s, "UpdateStateStarting: Successfully resolved but need to be stopped "
                               "(and lococtrl is moving) - stopping\n");
                sub_087ab20(m);
                auto* source = field<Machine*>(s, 8);
                sub_08795a0(source, 2, &active.field_60);
                alignas(16) U8 info[0x30]{};
                field<Unk_Vec4>(info, 0) = field<Unk_Vec4>(owner, 0x120);
                field<U32>(info, 0x14) = field<U32>(character(source), 0x668);
                slot<void>(move, 0x98, info);
                transition(m, &g_167b348);
            } else {
                slot<void>(move, 0xf0, field<U32>(m, 0x380), field<float>(m, 0x3a0));
                sub_087f510(s, immediate ? "UpdateStateStarting - resolved immediately, ap type %s\n"
                                         : "UpdateStateStarting - resolved default immediately, ap type %s\n",
                            actionName(pack));
                sub_08795a0(field<Machine*>(s, 8), immediate ? 1 : 0, &active.field_60);
                flags |= 4;
                slot<void>(move, 0xd8, &field<Unk_Vec4>(m, 0x2b0));
                flags |= 1;
            }
        } else if (!(active.m_b4 & 0x10)) {
            slot<void>(move, 0xf0, field<U32>(m, 0x134), field<float>(m, 0x138));
        }
    }
    if (flags & 1) return;
    auto* next = m->m_pNextState;
    if (!slot<bool>(move, 0xa0) || next) return;
    Unk_Vec4 dir;
    sub_0974f40(&dir, owner);
    slot<void>(move, 0xe8, &dir);
    sub_0869610(owner);
    alignas(16) U8 info[0x460]{};
    field<Unk_PathWaypoints>(info, 0) = field<Unk_PathWaypoints>(path, 0);
    auto* source = field<Machine*>(s, 8);
    sub_087a980(info + 0x410, source);
    __builtin_memcpy(info + 0x434, &field<U8>(m, 0x124), 0x1d);
    field<U32>(info, 0x438) = field<U32>(owner, 0x668);
    field<float>(info, 0x434) = targetDistance(source);
    auto* name = sub_0874c40(field<U32>(owner, 0x668), false);
    auto* mode = sub_0874c70(field<U32>(info, 0x420), false);
    sub_087f510(s, "UpdateStateStarting: LocomotionController::StartLocomoting( %s, %s )\n", name, mode);
    slot<void>(move, 0x90, info);
    field<U32>(m, 0x434) = 0;
    transition(m, reinterpret_cast<Unk_FsmStateDesc*>(g_167b288));
}

// @func 0x000880640
bool sub_0880640(NavDetail::Machine* m)
{
    return m->SetupNextState(reinterpret_cast<Unk_FsmStateDesc*>(g_167b288), nullptr, 0);
}

// @func 0x000880650
bool sub_0880650(Unk_BehaviorFsmState* s)
{
    auto* m = reinterpret_cast<Machine*>(s->m_pSelf);
    return float(sub_08796a0(m).m_value) / 300.0f > 1.0f;
}

// @func 0x0008806d0
Unk_BehaviorFsmState* sub_08806d0(const Unk_FsmStateDesc* desc, void*)
{
    // [V] Moving. The supplied state buffer is ignored. The machine installs the owner later.
    auto* state = static_cast<Unk_BehaviorFsmState*>(::operator new(0x20));
    field<U32>(state, 0x18) = 0;
    field<void**>(state, 0) = vt_14e5780 + 2;
    field<const Unk_FsmStateDesc*>(state, 0x10) = desc;
    return state;
}

// @func 0x000880710 sym=_Z11sub_0880710P20Unk_BehaviorFsmStatePvb
void sub_0880710(Unk_BehaviorFsmState* s, void* path, bool constrained)
{
    auto source = [s]() { return field<Machine*>(s, 8); };
    auto* m = source();
    auto* owner = character(m);
    auto* move = locomotion(m);
    auto& mode = field<U32>(m, 0x3b4);
    auto& waypoint = field<Unk_Vec4>(m, 0x2b0);
    auto valid = [path]() { return field<U8>(path, 0x414) != 0; };
    auto finish = [=](bool value) { sub_087f060(m, path, value); };
    auto stop = [&]() {
        alignas(16) U8 info[0x30]{};
        sub_087a980(info, source());
        slot<void>(move, 0x98, info);
        transition(m, &g_167b348);
    };
    if (sub_087c670(m, path)) {
        if (!valid() && mode == 2) {
            sub_087f510(s, "UpdateStateMoving: LocomotionController::StopLocomoting() for blocked AP\n");
            stop();
        }
        return;
    }
    if (!valid()) return;

    Unk_Vec4 dir;
    sub_0974f40(&dir, owner);
    slot<void>(move, 0xe8, &dir);
    U32 oldMode = mode;
    auto old = waypoint;
    bool approaches = distanceXZ(waypoint.m, lastPoint(path).m) < 0.3535f;
    bool arrived = slot<bool>(move, 0xb0);
    auto* pack = resolve(m, 0x2d8);
    float length = field<float>(path, 0x410);
    auto tryReserve = [&]() {
        if (!field<U32>(source(), 0x2e0) && !sub_087ad80(source()))
            sub_08795a0(source(), 2, &waypoint);
    };
    if (mode < 2 && pack) {
        bool traverse = field<U32>(pack, 8) == 0xac710201;
        if (slot<bool>(pack, 0xa0, owner)) {
            if (length < (traverse ? 0.f : 30.f)) tryReserve();
        } else if (!traverse || !slot<bool>(owner, 0x980, pack, length)) {
            sub_087f510(s, " ActionPack blocked! ");
            sub_087f5d0(s, "\n");
            sub_087ab20(m);
            sub_08795a0(source(), 2, &waypoint);
            if (traverse && !static_cast<TraversalActionPack*>(pack)->sub_08949e0() && !slot<bool>(pack, 0xa8)) {
                field<U8>(m, 0x3c8) |= 1;
                finish(false);
                sub_087f510(s, " TAP is not brief-reserved! redoing static path ");
                sub_087f5d0(s, "\n");
                return;
            }
        }
    } else if (mode == 2 && pack && !slot<bool>(pack, 0xa0, character(m)) &&
               slot<bool>(pack, 0xa8) && !slot<bool>(pack, 0xb0, character(m))) {
        auto* other = sub_0866f70(sub_0878380(pack));
        if (other && machine(other) && field<U32>(machine(other), 0x2e0) == 1 &&
            field<float>(machine(other), 0x430) > field<float>(m, 0x430) + 0.5f) {
            if (auto* currentOwner = sub_0866f70(sub_0878380(pack))) {
                sub_0872a80(reinterpret_cast<Unk_NavCharacter*>(currentOwner));
                sub_087ad80(m);
                mode = 0;
            }
        }
    }

    bool ready = slot<bool>(move, 0xa8);
    bool reserve = false, canArrive = false;
    switch (mode) {
    case 0:
        canArrive = ready && approaches;
        reserve = true;
        break;
    case 1:
        canArrive = approaches;
        reserve = true;
        break;
    case 2:
        if (!pack) {
            sub_087f510(s, "Was waiting for AP that disappeared!\n");
            sub_087b0c0(source());
            return;
        }
        if (slot<bool>(pack, 0xa0, owner)) sub_08795a0(source(), 0, &waypoint);
        else canArrive = true;
        break;
    case 3:
        canArrive = true;
        if ((field<U8>(m, 0x3d0) & 0x20) && distanceXZ(waypoint.m, field<Unk_Vec4>(m, 0x400).m) > 0.5f)
            sub_08795a0(source(), 3, &field<Unk_Vec4>(m, 0x400));
        break;
    case 5:
        canArrive = true;
        break;
    }
    if (approaches && distance3(waypoint.m, old.m) > 0.3535f) {
        approaches = false;
        sub_087f510(s, "UpdateStateMoving: forcing pathApproachesWaypoint to false because waypoint moved from ");
        sub_087f5d0(s, " to ");
        sub_087f5d0(s, " (%0.2fm away)\n", distance3(waypoint.m, old.m));
    }
    if (!canArrive) return finish(false);
    sub_0869610(owner);
    if (!approaches) return finish(false);
    auto& timer = field<float>(m, 0x434);
    timer = 0;
    if (reserve) tryReserve();
    if (mode == 3) {
        if (length < 2) {
            sub_087f510(s, "UpdateStateMoving: LocomotionController::StopLocomoting()\n");
            stop();
        }
        return finish(false);
    }
    if (!ready || mode == 4 || mode > 5) return finish(false);
    if (mode != 2) {
        float change = distance3(waypoint.m, old.m);
        if (oldMode != mode || change > 0.25f) {
            sub_087f510(s, "UpdateStateMoving: can arrive ");
            if (oldMode != mode)
                sub_087f5d0(s, "[changed waypointType to %s from %s] ",
                            mode <= 5 ? g_14e5c00[mode] : "???", oldMode <= 5 ? g_14e5c00[oldMode] : "???");
            if (change > 0.25f) {
                sub_087f5d0(s, "[changed waypoint to ");
                sub_087f5d0(s, " from ");
                sub_087f5d0(s, " a change of %5.3f in XZ and %5.3f in Y] ", distanceXZ(old.m, waypoint.m),
                            __builtin_fabsf(_mm_cvtss_f32(UnkV_Splat1(_mm_sub_ps(old.m, waypoint.m)))));
            }
            sub_087f5d0(s, "\n");
        }
    }
    if (arrived) {
        sub_087f510(s, "UpdateStateMoving: LocoCtrl HasArrivedAtGoal = TRUE\n");
        if (mode < 2) {
            if (pack) sub_087c340(m, pack);
        } else if (mode < 4) {
            if (!slot<bool>(move, 0x60)) transition(m, &g_167b330);
        } else if (mode == 5) {
            U32 status = slot<U32>(move, 0x160);
            if (status == 1 || (!status && !slot<bool>(move, 0x60))) {
                transition(m, status ? &g_167b318 : &g_167b330);
                if (field<U32>(source(), 0x208) == 2) {
                    field<U32>(m, 0x208) = 3;
                    sub_087f510(s, status ? "UpdateStateMoving: status CommandSucceeded (goal reached)\n" :
                                            "UpdateStateMoving: status CommandSucceeded (GOAL REACHED)\n");
                }
            }
        }
        return finish(true);
    }
    if (slot<bool>(move, 0xb8) && slot<bool>(move, 0xa0) && valid()) {
        auto* control = sub_08681a0(owner);
        if (mode <= 1 && pack && (field<U8>(m, 0x3a4) & 0x40)) {
            sub_087f510(s, "UpdateStateMoving: LocomotionController failed to reach goal but AP controller says I can enter immediately (");
            sub_087f5d0(s, ")\n");
            sub_087c340(source(), pack);
            return;
        }
        auto pos = waypoint;
        if (control->sub_089f960(pos)) {
            sub_087f510(s, "UpdateStateMoving: LocomotionController failed to reach goal and next waypoint is statically blocked - failing! (");
            sub_087f5d0(s, ")\n");
            sub_087b0c0(source());
            return;
        }
        sub_087f510(s, "UpdateStateMoving: LocomotionController failed to reach the goal! - StartLocomoting (");
        sub_087f5d0(s, ")\n");
        alignas(16) U8 info[0x460]{};
        field<Unk_PathWaypoints>(info, 0) = field<Unk_PathWaypoints>(path, 0);
        info[0x430] = 1;
        auto* active = source();
        sub_087a980(info + 0x410, active);
        __builtin_memcpy(info + 0x434, &field<U8>(m, 0x124), 0x1d);
        field<U32>(info, 0x438) = field<U32>(owner, 0x668);
        field<float>(info, 0x434) = targetDistance(active);
        slot<void>(move, 0x90, info);
        return;
    }

    auto resume = [&](const char* reason) {
        sub_087f510(s, reason);
        sub_087f5d0(s, ")\n");
        field<BoundFrame>(owner, 0xd0).GetLocatorWs();
        sub_087c530(m);
    };
    if (constrained) {
        timer += field<float>(field<void*>(owner, 0xb0), 0x18);
        if (timer > 1 && g_15207a0[0x75]) resume("UpdateStateMoving: movement constrained by navmap - ResumeMoving (");
    } else timer = 0;
    if (!valid()) resume("UpdateStateMoving: no dynamic path found! - ResumeMoving (");
    finish(true);
}

// @func 0x000881900
bool sub_0881900(NavDetail::Machine* m)
{
    return m->SetupNextState(&g_167b318, nullptr, 0);
}

// @func 0x000881910
void sub_0881910(Unk_BehaviorFsmState* s, void* path)
{
    auto* m = field<Machine*>(s, 8);
    auto* owner = character(m);
    auto* move = locomotion(m);
    auto& target = field<Unk_Vec4>(m, 0x2b0);
    float distance = distanceXZ(target.m, lastPoint(path).m);
    slot<void>(move, 0xf0, field<U32>(m, 0x134), field<float>(m, 0x138));
    bool approaching = slot<bool>(move, 0xa8);
    bool arriving = slot<bool>(move, 0xb0);
    auto* pack = resolve(m, 0x2d8);
    float length = field<float>(path, 0x410);
    auto& params = field<Unk_CinematicParams>(m, 0x2f0);
    params.m_b4 &= 0xbf;
    auto source = [s]() { return field<Machine*>(s, 8); };
    auto* action = pack ? actionFor(source(), field<U32>(pack, 8)) : nullptr;
    U32 mode = field<U32>(m, 0x3b4);
    auto& flags = field<U8>(m, 0x3c8);
    auto update = [&]() {
        slot<void>(move, 0xf0, field<U32>(m, 0x380), field<float>(m, 0x3a0));
        sub_08795a0(source(), 1, &params.field_60);
    };
    bool repath = false;
    if (mode == 0 || mode == 1) {
        alignas(16) U8 context[0x150];
        auto* nav = reinterpret_cast<Unk_NavCharacter*>(owner);
        sub_0866fb0(context, nav);
        if (!mode && !pack) {
            U32 handle = field<U32>(m, 0x2d8);
            bool invalid = sub_0898560(&field<U32>(m, 0x2d8));
            sub_087f510(s, "PostRootLocatorUpdate() - AP 0x%.8x Disappeared! Turned Invalid: '%s'\n",
                        handle, invalid ? "YES" : "no");
        }
        RECON_ASSERT(pack, "pActionPack", NAV_STATE_FILE, "PostRootLocatorUpdate", mode ? 0x10c8 : 0x106c);
        RECON_ASSERT(field<void*>(source(), 0x1c8), "GetAnimationControllers()", NAV_STATE_FILE,
                     "PostRootLocatorUpdate", mode ? 0x10c9 : 0x106d);
        bool near = distance < 0.3535f;
        bool inRange = length <= 16 && !arriving;
        if (mode == 0 && inRange && approaching && near) {
            bool locked = params.m_b4 & 0x10;
            Unk_CinematicParams candidate;
            if (action && slot<bool>(action, 0x90, context, pack, &candidate) &&
                freeCell(source(), candidate.field_60)) {
                params = candidate;
                if (params.m_b4 & 2) {
                    sub_087f510(s, "PostRootLocatorUpdate: resolve entry succeeded but requires me to be stopped - stopping\n");
                    sub_087ab20(m);
                    auto* active = source();
                    sub_08795a0(active, 2, &params.field_60);
                    alignas(16) U8 info[0x30]{};
                    field<Unk_Vec4>(info, 0) = field<Unk_Vec4>(owner, 0x120);
                    field<U32>(info, 0x14) = field<U32>(character(active), 0x668);
                    slot<void>(move, 0x98, info);
                    transition(m, &g_167b348);
                    return;
                }
                update();
                flags |= 1;
                repath = true;
                sub_087f510(s, "PostRootLocatorUpdate: resolved entry - Repath to new entry point (%0.2fm away) ",
                            distance3(target.m, field<Unk_Vec4>(owner, 0x110).m));
                sub_087f5d0(s, "\n");
            } else {
                if (!(locked && slot<bool>(action, 0xa0, context, pack, &params)) &&
                    !slot<bool>(action, 0x98, context, pack, &params))
                    sub_0878b00(&params, pack, nav);
                flags |= 4;
                sub_08795a0(source(), 0, &params.field_60);
            }
        } else if (mode == 1) {
            auto candidate = params;
            if (!near) {
                if (action && field<U8>(m, 0x3d1) && slot<bool>(action, 0xa0, context, pack, &candidate) &&
                    freeCell(source(), candidate.field_60)) {
                    params = candidate;
                    update();
                    flags |= 4;
                }
            } else if (!inRange) {
                if (action && arriving && slot<bool>(action, 0xa0, context, pack, &candidate))
                    params = candidate;
            } else if (action && slot<bool>(action, 0xa0, context, pack, &params) &&
                       freeCell(source(), params.field_60)) {
                update();
                flags |= 4;
            } else {
                if (!slot<bool>(action, 0x98, context, pack, &params)) sub_0878b00(&params, pack, nav);
                sub_08795a0(source(), 0, &params.field_60);
                flags |= 1;
                sub_087f510(s, "PostRootLocatorUpdate: entry became invalid - Repath to new entry point ");
                sub_087f5d0(s, "\n");
                repath = true;
            }
        }
    }
    if ((flags & 4) || repath) {
        auto& stored = field<Unk_PathWaypoints>(m, 0x440);
        if (waypointCount(&stored) == 2) {
            stored.sub_0897210(target);
            slot<void>(move, 0xd8, &target);
        }
    }
    if (repath) slot<void>(move, 0xe0);
}

// @func 0x000882590
Unk_BehaviorFsmState* sub_0882590(const Unk_FsmStateDesc* desc, void*)
{
    // [V] Stopping. The supplied state buffer is ignored. The machine installs the owner later.
    auto* state = static_cast<Unk_BehaviorFsmState*>(::operator new(0x20));
    field<U32>(state, 0x18) = 0;
    field<void**>(state, 0) = vt_14e57d8 + 2;
    field<const Unk_FsmStateDesc*>(state, 0x10) = desc;
    return state;
}

// @func 0x0008825d0
void sub_08825d0(Unk_BehaviorFsmState* s)
{
    auto* c = slot<void*>(field<void*>(s->m_pSelf, 0x1c8), 0x30);
    auto* m = reinterpret_cast<Machine*>(s->m_pSelf);
    using Fn = void (*)(void*, const Unk_Vec4*);
    auto fn = field<Fn>(field<void*>(c, 0), 0xe8);
    Unk_Vec4 dir;
    sub_0974f40(&dir, character(m));
    fn(c, &dir);
    if (!slot<bool>(c, 0xb0)) return;
    sub_087f510(s, "UpdateStateStopping: LocoCtrl HasArrivedAtGoal = TRUE, LocoCtrl %s busy\n",
                slot<bool>(c, 0x60) ? "IS" : "NOT");
    if (slot<bool>(c, 0x60)) return;
    if (field<U32>(m, 0x3b4) == 5 && field<U32>(s->m_pSelf, 0x208) == 2) {
        field<U32>(m, 0x208) = 3;
        sub_087f510(s, "UpdateStateStopping: status CommandSucceeded (GOAL REACHED)\n");
    }
    m->SetupNextState(&g_167b330, nullptr, 0);
    m->sub_0c02960();
}

// @func 0x0008826d0
Unk_BehaviorFsmState* sub_08826d0(const Unk_FsmStateDesc* desc, void*)
{
    // [V] UsingTraversalActionPack. The supplied state buffer is ignored. The machine installs the owner later.
    auto* state = static_cast<Unk_BehaviorFsmState*>(::operator new(0x20));
    field<U32>(state, 0x18) = 0;
    field<void**>(state, 0) = vt_14e5830 + 2;
    field<const Unk_FsmStateDesc*>(state, 0x10) = desc;
    return state;
}

// File-local: the Character flag word at +0x5f0 is a bitfield; the original reloads s->m_pSelf
// after setting bit 12, as after an access without a type tag [V 0x882737].
struct Unk_NavSmCharFlags { U16 m_low : 12; U16 m_bit12 : 1; };

// @func 0x000882710
void sub_0882710(Unk_BehaviorFsmState* s)
{
    auto* m = reinterpret_cast<Machine*>(s->m_pSelf);
    auto* p = character(m);
    field<Unk_NavSmCharFlags>(p, 0x5f0).m_bit12 = 1;
    auto* c = slot<void*>(field<void*>(s->m_pSelf, 0x1c8), 0x50);
    auto* tap = static_cast<TraversalActionPack*>(resolve(m, 0x2dc));
    if (tap && slot<bool>(c, 0x128) && tap->sub_0892a30()) {
        using Fn = void (*)(Character*, RigidBody*);
        auto fn = field<Fn>(field<void*>(p, 0), 0x1a8);
        fn(p, field<RigidBodyHandle>(tap, 0xd8).ToBody());
    }
    if (slot<bool>(c, 0x60)) return;
    sub_087b780(m, 0);
    sub_087c530(m);
    sub_087f510(s, "Done using TAP\n");
}

// @func 0x0008827f0
Unk_BehaviorFsmState* sub_08827f0(const Unk_FsmStateDesc* desc, void*)
{
    // [V] PlayingEnterAnimation. The supplied state buffer is ignored. The machine installs the owner later.
    auto* state = static_cast<Unk_BehaviorFsmState*>(::operator new(0x20));
    field<U32>(state, 0x18) = 0;
    field<void**>(state, 0) = vt_14e5888 + 2;
    field<const Unk_FsmStateDesc*>(state, 0x10) = desc;
    return state;
}

// @func 0x000882830
void sub_0882830(Unk_BehaviorFsmState* s)
{
    auto* m = field<Machine*>(s, 8);
    auto* action = slot<void*>(field<void*>(m, 0x1c8), 0x20, field<U32>(m, 0x2e4));
    m = field<Machine*>(s, 8);
    auto exit = [m, s](const char* reason) {
        sub_08792a0(m, 0);
        m->SetupNextState(&g_167b2a0, nullptr, 0);
        m->sub_0c02960();
        if (field<U32>(field<Machine*>(s, 8), 0x208) == 2) {
            field<U32>(m, 0x208) = 4;
            sub_087f510(s, reason);
        }
    };
    if (field<U32>(m, 0x2e4) == 0xac710200) {
        auto* owner = character(m);
        auto pos = field<Unk_Vec4>(owner, 0x110);
        auto* map = sub_08681a0(owner)->m_pNavMap;
        int32_t cell = 0;
        if (!map->sub_08ab8a0(pos, &cell) ||
            ((field<U64>(map, 0xe20 + 8 * (U32(cell) >> 6)) >> (cell & 63)) & 1)) {
            if (!(field<U8>(owner, 0x494) & 2)) field<U8>(owner, 0x5f1) |= 0x10;
        } else {
            auto* pack = resolve(field<Machine*>(s, 8), 0x2d8);
            bool abort = !pack;
            if (!pack) {
                sub_087f510(s, "Aborting Cover Enter Animation because action pack vanished!\n");
            } else {
                Unk_Vec4 offset(_mm_set1_ps(sub_08681a0(owner)->field_24));
                auto goal = sub_0878610(pack, offset);
                auto start = field<BoundFrame>(owner, 0xd0).GetLocatorWs().m_pos;
                if (!(field<U8>(owner, 0x494) & 2)) {
                    bool blocked = (field<U8>(pack, 0xb4) & 0x12) == 2;
                    abort = sub_087ca90(&start, &goal, 0.35f) || blocked;
                    if (abort) sub_087f510(s, "Aborting Cover Enter Animation! %s\n",
                                          blocked ? "(AP is blocked)" : "(motion line is blocked)");
                }
            }
            if (abort) {
                exit("UpdateStatePlayingEnterAnimation: status CommandFailed (enter anim aborted)\n");
                return;
            }
        }
    }
    if (action && !slot<bool>(action, 0xe8)) return;
    auto* active = field<Machine*>(s, 8);
    if (!resolve(active, 0x2d8)) {
        sub_087f510(s, "UpdateStatePlayingEnterAnimation: ActionPack vanished, exiting\n");
        exit("UpdateStatePlayingEnterAnimation: status CommandFailed (action pack disappeared)\n");
        return;
    }
    active = field<Machine*>(s, 8);
    sub_08795a0(active, 5, &field<Unk_Vec4>(m, 0x2a0));
    if (field<U32>(active, 0x208) == 2) {
        field<U32>(m, 0x208) = 3;
        sub_087f510(s, "UpdateStatePlayingEnterAnimation: status CommandSucceeded (entered action pack)\n");
    }
    m->SetupNextState(&g_167b258, nullptr, 0);
    m->sub_0c02960();
}

// @func 0x000882e60
bool sub_0882e60(Unk_BehaviorFsmState* s)
{
    if (!resolve(reinterpret_cast<Machine*>(s->m_pSelf), 0x2d8)) return false;
    return resolve(reinterpret_cast<Machine*>(s->m_pSelf), 0x2d8)->m_type == 0xac710200u;
}

// @func 0x000882eb0
Unk_BehaviorFsmState* sub_0882eb0(const Unk_FsmStateDesc* desc, void*)
{
    // [V] PlayingGivenAnimation. The supplied state buffer is ignored. The machine installs the owner later.
    auto* state = static_cast<Unk_BehaviorFsmState*>(::operator new(0x20));
    field<U32>(state, 0x18) = 0;
    field<void**>(state, 0) = vt_14e58e0 + 2;
    field<const Unk_FsmStateDesc*>(state, 0x10) = desc;
    return state;
}

// @func 0x000882ef0
bool sub_0882ef0(NavDetail::Machine* m)
{
    return m->SetupNextState(&g_167b360, nullptr, 0);
}

// @func 0x000882f00
void sub_0882f00(Unk_BehaviorFsmState* s)
{
    auto* c = slot<void*>(field<void*>(s->m_pSelf, 0x1c8), 0x30);
    auto* m = reinterpret_cast<Machine*>(s->m_pSelf);
    auto* p = character(m);
    if (c && slot<bool>(c, 0x178)) return;
    sub_08681a0(p)->sub_089e1d0(nullptr);
    if (c) {
        Unk_Vec4 dir(forward(_mm_loadu_ps(&field<float>(p, 0x120))));
        slot<void>(c, 0xe8, &dir);
    }
    if (field<U32>(s->m_pSelf, 0x208) == 2) {
        field<U32>(m, 0x208) = 3;
        sub_087f510(s, "UpdateStatePlayingGivenAnimation: status CommandSucceeded\n");
    }
    m->SetupNextState(&g_167b330, nullptr, 0);
    m->sub_0c02960();
}

// @func 0x000883050
Unk_BehaviorFsmState* sub_0883050(const Unk_FsmStateDesc* desc, void*)
{
    // [V] Interrupted. The supplied state buffer is ignored. The machine installs the owner later.
    auto* state = static_cast<Unk_BehaviorFsmState*>(::operator new(0x20));
    field<U32>(state, 0x18) = 0;
    field<void**>(state, 0) = vt_14e5a68 + 2;
    field<const Unk_FsmStateDesc*>(state, 0x10) = desc;
    return state;
}

// @func 0x000883090
Unk_BehaviorFsmState* sub_0883090(const Unk_FsmStateDesc* desc, void*)
{
    // [V] UsingActionPack. The supplied state buffer is ignored. The machine installs the owner later.
    auto* state = static_cast<Unk_BehaviorFsmState*>(::operator new(0x20));
    field<U32>(state, 0x18) = 0;
    field<void**>(state, 0) = vt_14e5938 + 2;
    field<const Unk_FsmStateDesc*>(state, 0x10) = desc;
    return state;
}

// @func 0x0008830d0
void sub_08830d0(Unk_BehaviorFsmState* s)
{
    auto* m = reinterpret_cast<Machine*>(s->m_pSelf);
    auto* p = character(m);
    if (!resolve(m, 0x2d8) && !field<U32>(s->m_pSelf, 0x80) && !slot<bool>(p, 0x9b0, 0)) {
        sub_087f510(s, "UpdateStateUsingActionPack: action pack is gone, ExitActionPack\n");
        sub_087aa40(m);
    }
}

// @func 0x000883150
Unk_BehaviorFsmState* sub_0883150(const Unk_FsmStateDesc* desc, void*)
{
    // [V] StartingToExitActionPack. The supplied state buffer is ignored. The machine installs the owner later.
    auto* state = static_cast<Unk_BehaviorFsmState*>(::operator new(0x20));
    field<U32>(state, 0x18) = 0;
    field<void**>(state, 0) = vt_14e5990 + 2;
    field<const Unk_FsmStateDesc*>(state, 0x10) = desc;
    return state;
}

// @func 0x000883190
void sub_0883190(Unk_BehaviorFsmState* s, void* path)
{
    auto* m = field<Machine*>(s, 8);
    if (field<U8>(m, 0x3d1)) return;
    bool lastPack = field<U32>(m, 0x208) == 4;
    bool staticMissing = (field<U8>(m, 0x3d0) & 3) == 1;
    float elapsed = I32(frame(GetContextProcess()) - field<U32>(m, 0x3f4)) / 300.0f;
    bool dynamicMissing = elapsed > 0.25f && !field<U8>(path, 0x414);
    bool stop = staticMissing || dynamicMissing || field<U32>(m, 0x120) == 1 || lastPack;
    if (!stop) {
        if (!(field<U8>(m, 0x3d0) & 2)) field<U8>(m, 0x3c8) |= 1;
        field<U8>(m, 0x3c8) |= 0x20;
        if (sub_087c670(m, path) || !field<U8>(path, 0x414)) return;
        field<U8>(m, 0x3c8) &= 0xdf;
    }
    U32 index = field<U32>(field<Machine*>(s, 8), 0x2e4) - 0xac710200;
    U32 command = field<U32>(m, 0x208);
    U32 status = field<U32>(m, 0x120);
    sub_087f510(s, "UpdateStateStartingToExitAp: %s shouldStop = %s (lastCommand = %s, "
                   "commandStatus = %s, staticPath = %s, dynamicPath = %s)\n",
                index <= 6 ? g_14e5b90[index] : "???", stop ? "1" : "0",
                command <= 4 ? g_14e5b60[command] : "<unknown status>",
                status <= 4 ? g_14e5bd0[status] : "<unknown>",
                staticMissing ? "0" : "1", dynamicMissing ? "0" : "1");
    auto* owner = field<Machine*>(s, 8);
    auto* action = slot<void*>(field<void*>(owner, 0x1c8), 0x20, field<U32>(owner, 0x2e4));
    slot<void>(action, 0xb0, stop ? nullptr : path);
    m->SetupNextState(&g_167b2e8, nullptr, 0);
    m->sub_0c02960();
}

// @func 0x0008833b0
bool sub_08833b0(NavDetail::Machine* m)
{
    return m->SetupNextState(&g_167b2e8, nullptr, 0);
}

// @func 0x0008833c0
Unk_BehaviorFsmState* sub_08833c0(const Unk_FsmStateDesc* desc, void*)
{
    // [V] ExitingActionPack. The supplied state buffer is ignored. The machine installs the owner later.
    auto* state = static_cast<Unk_BehaviorFsmState*>(::operator new(0x20));
    field<U32>(state, 0x18) = 0;
    field<void**>(state, 0) = vt_14e59e8 + 2;
    field<const Unk_FsmStateDesc*>(state, 0x10) = desc;
    return state;
}

// @func 0x000883400
void sub_0883400(Unk_BehaviorFsmState* s, void* path)
{
    auto* m = field<Machine*>(s, 8);
    auto* action = slot<void*>(field<void*>(m, 0x1c8), 0x20, field<U32>(m, 0x2e4));
    bool busy = action && slot<bool>(action, 0x60);
    m = field<Machine*>(s, 8);
    auto* owner = character(m);
    auto* layer = static_cast<Unk_AnimStateLayer*>(sub_09fade0(sub_07dcc00(owner)));
    auto* instance = sub_09fbd30(layer);
    Unk_ActionPack* next = nullptr;
    if (field<U32>(m, 0x3b4) <= 1) {
        next = resolve(m, 0x3e8);
        if (!next) next = resolve(m, 0x230);
    }
    if (busy || !instance || !(field<U8>(instance, 0xfc) & 0x20)) return;
    auto* locomotion = slot<void*>(field<void*>(field<Machine*>(s, 8), 0x1c8), 0x30);
    auto* source = field<Machine*>(s, 8);
    alignas(16) U8 info[0x30];
    info[0x18] = 0;
    sub_087a980(info, source);
    field<float>(info, 0x20) = field<U32>(source, 0x3b4) <= 2
        ? field<float>(sub_0869610(character(source)), 0x54) : field<float>(source, 0x2c0);
    Unk_Vec4 direction;
    sub_0974f40(&direction, owner);
    slot<void>(locomotion, 0xe8, &direction);
    if (action) slot<void>(action, 0xb8);
    sub_08681a0(owner)->sub_089e1d0(nullptr);
    if (field<U32>(m, 0x120) == 1) {
        instance->sub_09e2b40();
        sub_087f510(s, "UpdateStateExitingActionPack: Handoff to stopping (cur state: '%s')\n", "");
        slot<void>(locomotion, 0x98, info);
        m->SetupNextState(&g_167b348, nullptr, 0);
    } else if (field<U8>(path, 0x414) && waypointCount(path) > 1) {
        field<U8>(m, 0x3c8) |= 1;
        instance->sub_09e2b40();
        sub_087f510(s, "UpdateStateExitingActionPack: Switching to starting (cur state: '%s')\n", "");
        m->SetupNextState(&g_167b270, nullptr, 0);
    } else {
        instance->sub_09e2b40();
        sub_087f510(s, "UpdateStateExitingActionPack: Resume moving (cur state: '%s')\n", "");
        sub_087c530(m);
    }
    auto* active = field<Machine*>(s, 8);
    if (field<U32>(active, 0x2e0)) {
        sub_087ad40(active);
        sub_087ab20(field<Machine*>(s, 8));
        sub_0898520(&field<U32>(m, 0x2d8), next);
    }
}

// @func 0x000883870
Unk_BehaviorFsmState* sub_0883870(const Unk_FsmStateDesc* desc, void*)
{
    // [V] BlindMoving. The supplied state buffer is ignored. The machine installs the owner later.
    auto* state = static_cast<Unk_BehaviorFsmState*>(::operator new(0x20));
    field<U32>(state, 0x18) = 0;
    field<void**>(state, 0) = vt_14e5ac0 + 2;
    field<const Unk_FsmStateDesc*>(state, 0x10) = desc;
    return state;
}

// @func 0x0008838b0
void sub_08838b0(void*)
{
    // Empty in the image (ret).
}

// @func 0x0008838c0
void sub_08838c0(void* p)
{
    sub_0c81050(p);
}

// @func 0x0008838d0
void sub_08838d0(Unk_BehaviorFsmState* s)
{
    auto* m = reinterpret_cast<Machine*>(s->m_pSelf);
    RECON_ASSERT(m, "pSelf", ".\\ndlib/util/finite-state-machine.h", "LatchStartTime", 97);
    auto* clock = field<void*>(character(m), 0xb0);
    RECON_ASSERT(clock, "pClock", ".\\ndlib/util/finite-state-machine.h", "LatchStartTime", 99);
    s->m_startTime = field<I32>(clock, 0x10);
}

// @func 0x000883970
void sub_0883970(void*)
{
    // Empty in the image (ret).
}

// @func 0x000883980
void sub_0883980(void*)
{
    // Empty in the image (ret).
}

// @func 0x000883990
void sub_0883990(void* p)
{
    sub_0c81050(p);
}

// @func 0x0008839a0
bool sub_08839a0(void*)
{
    return true;
}

// @func 0x0008839b0
void sub_08839b0(void*)
{
    // Empty in the image (ret).
}

// @func 0x0008839c0
void sub_08839c0(void* p)
{
    sub_0c81050(p);
}

// @func 0x0008839d0
void sub_08839d0(void*)
{
    // Empty in the image (ret).
}

// @func 0x0008839e0
void sub_08839e0(void* p)
{
    sub_0c81050(p);
}

// @func 0x0008839f0
bool sub_08839f0(void*)
{
    return true;
}

// @func 0x000883a00
void sub_0883a00(void*)
{
    // Empty in the image (ret).
}

// @func 0x000883a10
void sub_0883a10(void* p)
{
    sub_0c81050(p);
}

// @func 0x000883a20
bool sub_0883a20(void*)
{
    return true;
}

// @func 0x000883a30
void sub_0883a30(void*)
{
    // Empty in the image (ret).
}

// @func 0x000883a40
void sub_0883a40(void* p)
{
    sub_0c81050(p);
}

// @func 0x000883a50
bool sub_0883a50(void*)
{
    return 0;
}

// @func 0x000883a60
void sub_0883a60(void*)
{
    // Empty in the image (ret).
}

// @func 0x000883a70
void sub_0883a70(void* p)
{
    sub_0c81050(p);
}

// @func 0x000883a80
void sub_0883a80(void*)
{
    // Empty in the image (ret).
}

// @func 0x000883a90
void sub_0883a90(void* p)
{
    sub_0c81050(p);
}

// @func 0x000883aa0
bool sub_0883aa0(void*)
{
    return 0;
}

// @func 0x000883ab0
void sub_0883ab0(void*)
{
    // Empty in the image (ret).
}

// @func 0x000883ac0
void sub_0883ac0(void* p)
{
    sub_0c81050(p);
}

// @func 0x000883ad0
bool sub_0883ad0(void*)
{
    return true;
}

// @func 0x000883ae0
void sub_0883ae0(void*)
{
    // Empty in the image (ret).
}

// @func 0x000883af0
void sub_0883af0(void* p)
{
    sub_0c81050(p);
}

// @func 0x000883b00
bool sub_0883b00(void*)
{
    return 0;
}

// @func 0x000883b10
void sub_0883b10(void*)
{
    // Empty in the image (ret).
}

// @func 0x000883b20
void sub_0883b20(void* p)
{
    sub_0c81050(p);
}

// @func 0x000883b30
bool sub_0883b30(void*)
{
    return 0;
}

// @func 0x000883b40
void sub_0883b40(NavDetail::Machine* m)
{
    m->Unk_Fsm_14f2948::~Unk_Fsm_14f2948();
}

// @func 0x000883b50
void sub_0883b50(NavDetail::Machine* m)
{
    m->Unk_Fsm_14f2948::~Unk_Fsm_14f2948();
    sub_0c81050(m);
}

// @func 0x000883b70
void sub_0883b70(void*)
{
    // Empty in the image (ret).
}

// @func 0x000883b80
void sub_0883b80(void* p)
{
    sub_0c81050(p);
}

// @func 0x000883b90
void sub_0883b90(void*)
{
    // Empty in the image (ret).
}

// @func 0x000883ba0
bool sub_0883ba0(void*)
{
    return 0;
}

// @func 0x000883bb0
void sub_0883bb0(void*)
{
    // Empty in the image (ret).
}

// @func 0x000883bc0
void sub_0883bc0(void* p)
{
    sub_0c81050(p);
}

// @func 0x000883bd0
void sub_0883bd0(void*)
{
    // Empty in the image (ret).
}

// @func 0x000883be0
bool sub_0883be0(void*)
{
    return true;
}

// @func 0x000883bf0
void sub_0883bf0()
{
    sub_00e9700(&g_167b330, sub_087f690, "Stopped", 3);
    sub_00e9700(&g_167b270, sub_087fab0, "Starting", 3);
    sub_00e9700(reinterpret_cast<Unk_FsmStateDesc*>(g_167b288), sub_08806d0, "Moving", 3);
    sub_00e9700(&g_167b348, sub_0882590, "Stopping", 3);
    sub_00e9700(reinterpret_cast<Unk_FsmStateDesc*>(g_167b300), sub_08826d0, "UsingTraversalActionPack", 3);
    sub_00e9700(&g_167b2d0, sub_08827f0, "PlayingEnterAnimation", 3);
    sub_00e9700(&g_167b360, sub_0882eb0, "PlayingGivenAnimation", 3);
    sub_00e9700(&g_167b2b8, sub_0883050, "Interrupted", 3);
    sub_00e9700(&g_167b258, sub_0883090, "UsingActionPack", 3);
    sub_00e9700(&g_167b2a0, sub_0883150, "StartingToExitActionPack", 3);
    sub_00e9700(&g_167b2e8, sub_08833c0, "ExitingActionPack", 3);
    sub_00e9700(&g_167b318, sub_0883870, "BlindMoving", 3);
}
