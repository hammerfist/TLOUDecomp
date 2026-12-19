// No source path string. Module game/player inferred from neighbours and move action calls.
// TU 476, 0x48a550..0x48fb27, 45 functions. Owner player8.
// INFERRED: offset views and virtual prototypes in player-edge.h.
#include "unk/player-edge.h"

using namespace EdgeDetail;

// @func 0x00048a550
float sub_048a550(const Unk_AnimStateLayer* layer)
{
    struct { void** table; U32 id; } visitor{vt_14b88f0 + 2, 0x4f72228e};
    return sub_02045d0(reinterpret_cast<const Unk_14eb030*>(&visitor), layer, 0.f);
}

// @func 0x00048a590
void sub_048a590(void*)
{

}

// @func 0x00048a5a0
float sub_048a5a0(void* p, const Unk_AnimStateLayer* layer, bool option, U32 idA, U32 idB, Locator* out, float weight)
{
    TrackVisitor visitor{vt_14b8928 + 2, weight, p, option, idA, idB};
    TrackSample initial;
    sub_048f520(&initial);
    *out = initial.loc;
    auto sample = sub_048a640(&visitor, layer, &initial);
    *out = sample.loc;
    return sample.weight;
}

// @func 0x00048a640
EdgeDetail::TrackSample sub_048a640(EdgeDetail::TrackVisitor* visitor, const Unk_AnimStateLayer* layer, const EdgeDetail::TrackSample* initial)
{
    auto result = *initial;
    if (!layer) return result;
    for (U32 i = layer->m_numTracks; i; --i) {
        auto* track = layer->m_ppTracks[i - 1];
        if (!track) continue;
        auto sample = result;
        for (int j = track->m_numInstances; j; --j) {
            auto* state = track->sub_09b7380(j - 1);
            if (!state) continue;
            TrackSample next;
            sub_048f520(&next);
            if (!slot<bool>(visitor, 0x18, state, &next)) continue;
            float a = j == track->m_numInstances ? 1.f : state->m_148;
            float b = j == track->m_numInstances ? 1.f : state->m_154;
            sample = slot<TrackSample>(visitor, 0x20, &sample, &next, __builtin_fminf(a, b), a, b);
        }
        float weight = 1.f, a = 1.f, b = 1.f;
        if (i != layer->m_numTracks) {
            weight = track->sub_09b7760();
            a = track->sub_09b7790();
            b = track->sub_09b77c0();
        }
        result = slot<TrackSample>(visitor, 0x20, &result, &sample, weight, a, b);
    }
    return result;
}

// @func 0x00048a950
void sub_048a950(void*)
{

}

// @func 0x00048a960
void sub_048a960(void* self)
{
    field<Unk_Vec4>(self, 0x50).m = _mm_setr_ps(0.f, 2.79252672f, -3.14159274f, 3.14159274f);
}

// @func 0x00048a970
void sub_048a970(void* action, Character* player)
{
    initAction(action, vt_14b87a0);
    auto* left = new(part(action, 0x30)) Unk_ArmIkChain;
    auto* rightArm = new(part(action, 0x80)) Unk_ArmIkChain;
    field<float>(action, 0xe8) = 1.f;
    new(part(action, 0xf0)) Unk_ArmIkRequest;
    new(part(action, 0x130)) Unk_ArmIkRequest;
    left->Init(player, 0, false, false);
    rightArm->Init(player, 1, false, false);
}

// @func 0x00048aa30
void sub_048aa30(Unk_MoveAction* action, intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    action->Unk_MoveAction::sub_07f4930(delta, lo, hi);
    field<Unk_JointChainBase>(action, 0x30).vf_18(delta, lo, hi);
    field<Unk_JointChainBase>(action, 0x80).vf_18(delta, lo, hi);
}

// @func 0x00048aa90
void sub_048aa90(void*)
{

}

// @func 0x00048aaa0
void sub_048aaa0(void*)
{

}

// @func 0x00048aab0
void sub_048aab0(void* self)
{
    ScopedTempAllocator temp("", 0, "");
    auto* arms = part(self, 0x30);
    sub_0a17d80(arm(arms, 0));
    sub_0a17d80(arm(arms, 1));
    for (int i = 0; i != 2; ++i) {
        auto& request = field<Unk_ArmIkRequest>(self, 0xf0 + i*0x40);
        auto* xyz = &field<float>(self, 0xd0 + i*12);
        request.m_pChain = arm(arms, i);
        request.m_target.m = _mm_setr_ps(xyz[0], xyz[1], xyz[2], xyz[1]);
        request.m_blend = field<float>(self, 0xe8);
        SolveArmIk(&request);
    }
    sub_0a180d0(arm(arms, 0), true);
    sub_0a180d0(arm(arms, 1), true);
}

// @func 0x00048abc0
void sub_048abc0(void* action, Character* player)
{
    initAction(action, vt_14b8810);
    sub_0936f00(&field<Unk_CastJob>(action, 0x30));
    auto* leftArm = new(part(action, 0x100)) Unk_ArmIkChain;
    auto* rightArm = new(part(action, 0x150)) Unk_ArmIkChain;
    auto* leftLeg = new(part(action, 0x1a0)) Unk_LegIkChain;
    auto* rightLeg = new(part(action, 0x1e8)) Unk_LegIkChain;
    field<U32>(action, 0x230) = 0;
    _mm_storeu_ps(&field<float>(action, 0x294), _mm_setzero_ps());
    field<U64>(action, 0x2a4) = 0;
    _mm_storeu_ps(&field<float>(action, 0x2cc), _mm_setzero_ps());
    field<U64>(action, 0x2dc) = 0;
    field<U8>(action, 0x2e6) = 0;
    _mm_storeu_ps(&field<float>(action, 0x2e8), _mm_setr_ps(0,1,0,1));
    leftLeg->Init(player, 0, true);
    rightLeg->Init(player, 1, true);
    leftArm->Init(player, 0, true, false);
    rightArm->Init(player, 1, true, false);
}

// @func 0x00048ad00
void sub_048ad00(Unk_MoveAction* action, intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    action->Unk_MoveAction::sub_07f4930(delta, lo, hi);
    field<Unk_JointChainBase>(action, 0x1a0).vf_18(delta, lo, hi);
    field<Unk_JointChainBase>(action, 0x1e8).vf_18(delta, lo, hi);
    field<Unk_JointChainBase>(action, 0x100).vf_18(delta, lo, hi);
    field<Unk_JointChainBase>(action, 0x150).vf_18(delta, lo, hi);
}

// @func 0x00048ada0
void sub_048ada0(void* self, Character* p)
{
    float size = slot<float>(p, 0x1a0);
    field<float>(self, 0x258) = 0;
    if (!field<U8>(self, 0x2e6)) field<U64>(self, 0x25c) = 0;
    field<U32>(self, 0x230) = 0;
    field<U8>(self, 0x2e5) = 0;
    for (int i = 0x23c; i < 0x258; i += 4) field<float>(self, i) = 0;
    field<U8>(self, 0x20) |= 2;
    sub_09fa7a0(sub_07dcc00(p));
    auto* overlays = field<Unk_AnimOverlays*>(sub_07dcc00(p), 0x48);
    if (overlays->IsOverlaySet(sub_04b0050("mesh-multiplayer-female"))) {
        for (int i = 0; i != 2; ++i)
            arm(part(self, 0x100),i)->sub_0a08b70(size*0.27f, size*0.21f);
    }
    for (int i = 0; i != 2; ++i) {
        for (int j = 0; j != 3; ++j) {
            field<float>(self, 0x2b4 + i*12 + j*4) = 0;
            field<float>(self, 0x2cc + i*12 + j*4) = 0;
            field<float>(self, 0x294 + i*12 + j*4) = 0;
            if (!field<U8>(self, 0x2e6)) field<float>(self, 0x27c + i*12 + j*4) = j == 2 ? -1.f : 0.f;
        }
    }
    field<U8>(self, 0x2ac) = 0;
    field<U8>(self, 0x2e4) = 0;
}

// @func 0x00048af60
void sub_048af60(void* self, Character* p)
{
    ScopedTempAllocator temp("", 0, "");
    auto* legs = part(self, 0x1a0);
    auto* arms = part(self, 0x100);
    for (int i = 0; i != 2; ++i) leg(legs,i)->vf_70();
    for (int i = 0; i != 2; ++i) sub_0a17d80(arm(arms,i));
    if (g_15f5110[0x1da]) return;
    auto* overlays = field<Unk_AnimOverlays*>(sub_07dcc00(p), 0x48);
    if (overlays->IsOverlaySet(sub_04b0050("ledge-ladder"))) return;
    sub_048b230(self, p);
    HandData hands[2];
    sub_048b730(self, p, hands);
    bool active = edgeSupportsIk(p) || (field<U32>(g_15f5110, 0x110) &&
                  (sub_0a7f180(p, 0x61e2a767) || sub_0a7f1e0(p, 0x61e2a767)));
    if (active) {
        sub_048bd00(self, p);
        sub_048d110(self, p, hands);
    }
    for (int i = 0; i != 2; ++i) sub_0a180d0(leg(legs,i), true);
    for (int i = 0; i != 2; ++i) sub_0a180d0(arm(arms,i), true);
    if (!active) field<int>(self, 0x18) = 3;
}

// @func 0x00048b230
void sub_048b230(void* self, Character* p)
{
    auto get = [p](U32 id) {
        auto* msg = sub_049dc80(p)->sub_07f4490(id);
        return msg ? field<float>(msg, 0) : 0.f;
    };
    float legs = 0, arms = 0, left = 0, rightGoal = 0;
    if (edgeSupportsIk(p)) {
        legs = get(0xe11b9cc8);
        arms = get(0xbb835e5b);
        left = get(0x838bff5d);
        rightGoal = get(0xd19f7bec);
    }
    if (sub_049dc80(p)->sub_07f4490(0x0a7f267b)) sub_049dc80(p)->sub_07f4680(0x0a7f267b);
    auto& legBlend = field<float>(self, 0x240);
    auto& armBlend = field<float>(self, 0x244);
    if (legs < 0.0001f && arms < 0.0001f && legBlend < 0.0001f && armBlend < 0.0001f) {
        field<int>(self, 0x18) = 3;
        return;
    }
    auto* msg = sub_049dc80(p)->sub_07f4490(0x40550020);
    float target = !msg || field<U8>(msg, 0) ? 1.f : 0.f;
    sub_049dc80(p)->sub_07f4680(0x40550020);
    auto& wristOffset = field<float>(self, 0x258);
    approach(wristOffset, target, 5.f);
    if (g_15f5110[0x9a]) {
        MsgSetThreadChannel(2);
        sub_0c84640("m_animWristOffsetTT: %f\n", wristOffset);
    }
    approach(legBlend, legs, 15.f);
    if (sub_048dc10(self, p)) return;
    approach(armBlend, arms, 6.f);
    approach(field<float>(self, 0x248), left, 6.5f);
    approach(field<float>(self, 0x24c), rightGoal, 6.5f);
    if (g_15f5110[0x9a]) {
        MsgSetThreadChannel(2);
        sub_0c84640(" goal: %1.2f  tt:%1.2f\n", legs, legBlend);
        MsgSetThreadChannel(2);
        sub_0c84640(" armGoal: %f\nlArmGoal: %f\nrArmGoal: %f\n", arms, left, rightGoal);
        MsgSetThreadChannel(2);
        sub_0c84640(" armTT: %f\nlArmTT: %f\nrArmTT: %f\n", armBlend, field<float>(self,0x248), field<float>(self,0x24c));
    }
}

// @func 0x00048b730
void sub_048b730(void* self, Character* p, EdgeDetail::HandData* hands)
{
    for (int i = 0; i != 2; ++i) {
        auto& hand = hands[i];
        auto edge = sub_044cfd0(p);
        hands[1].edge.sub_06eba20(edge.m_handle.ToBody(), edge.m_pSrcEdge);
        hand.edge.sub_06eba20(hands[1].edge.m_handle.ToBody(), hands[1].edge.m_pSrcEdge);
        hands[1].goal = sub_044cfb0(p)->GetLocatorWs();
        hand.goal = hands[1].goal;
        auto* chain = arm(part(self, 0x100), i);
        hand.joint.m_pos = sub_0a17480(chain, field<int8_t>(chain, 0x40))[0];
        hand.joint.m_rot = sub_0a17480(chain, field<int8_t>(chain, 0x40))[1];
        hand.active = false;
    }
    auto& blend = field<float>(self, 0x244);
    if (!sub_048dc10(self, p)) {
        for (int i = 0; i != 2; ++i)
            approach(field<float>(self, 0x250 + i*4), field<float>(self, 0x248 + i*4) * blend, 6.f);
        return;
    }
    auto* layer = sub_09fad80(sub_07dcc00(p));
    BoundFrame frame;
    sub_09ce530(layer, &frame);
    sub_09fbd50(layer)->sub_09e2e50();
    float goals[2];
    for (int i = 0; i != 2; ++i) {
        auto* target = slot<BoundFrame*>(control(p), 0x1d8, i);
        auto& edge = field<Edge>(target, 0xc0);
        hands[i].edge.sub_06eba20(edge.m_handle.ToBody(), edge.m_pSrcEdge);
        hands[i].goal = target->GetLocatorWs();
        hands[i].active = field<U8>(target, 0xd8) != 0;
        goals[i] = hands[i].active ? 1.f : 0.f;
    }
    if (g_15f5110[0x9a]) {
        MsgSetThreadChannel(2);
        sub_0c84640("climbGoalL: %f\nclimbGoalR: %f\n", goals[0], goals[1]);
    }
    approach(blend, 1.f, 4.f);
    for (int i = 0; i != 2; ++i) approach(field<float>(self, 0x248 + i*4), goals[i], 6.f);
    for (int i = 0; i != 2; ++i) approach(field<float>(self, 0x250 + i*4), 1.f, 6.f);
}

// @func 0x00048bd00
void sub_048bd00(void* self, Character* p)
{
    float size = slot<float>(p, 0x1a0);
    auto loc = sub_044cfc0(p)->GetLocatorWs();
    auto q = loc.m_rot.m;
    auto back = _mm_setr_ps(0,0,-1,0);
    Unk_Vec4 axis(UnkQ_Rotate(q, back));
    auto up = vertical(q);
    float blend = field<float>(self,0x240);
    auto* legs = part(self, 0x1a0);
    auto* arms = part(self, 0x100);
    Unk_Vec4 feet[2], initial[2];
    for (int i = 0; i != 2; ++i) initial[i] = feet[i] = joint(leg(legs,i))[0];

    Unk_SimpleProbe probes[3]{};
    initHits(probes);
    bool previous = sub_0937210(&field<Unk_CastJob>(self,0x30));
    if (!previous) sub_048dc40(self, &loc, &axis, feet, true, size);
    sub_048df40(self, p, probes, previous);
    float displacement = sub_048a550(sub_09fad80(sub_07dcc00(p)));
    auto pivot = _mm_add_ps(loc.m_pos.m, UnkQ_Rotate(q, _mm_setr_ps(0,0,displacement,0)));
    float distance = probes[0].m_fraction >= 0 ?
        dot(_mm_sub_ps(probes[0].m_result.m_point.m, pivot), axis.m) : size * -0.7f;

    for (int i = 0; i != 2; ++i) {
        auto& probe = probes[i + 1];
        auto normal = axis.m;
        float offset = 0.f;
        if (probe.m_fraction >= 0) {
            auto n = probe.m_result.m_normal.m;
            float similarity = dot(n,axis.m);
            if (similarity > 0.2f) {
                offset = dot(probe.m_result.m_point.m, axis.m) - dot(pivot, axis.m);
                if (offset < distance - 0.5f*size) offset = distance;
                normal = n;
                if (similarity < 0.85f) {
                    auto turn = unit(ikCross(axis.m,n));
                    float halfAngle = 0.2774055f;
                    auto rot = _mm_blend_ps(scale(turn, sinf(halfAngle)), _mm_set1_ps(cosf(halfAngle)), 8);
                    normal = UnkQ_Rotate(normQ(rot), axis.m);
                }
            }
        }
        // Each kick sees any foot already adjusted by the preceding iteration.
        sub_048dc40(self, &loc, &axis, feet, false, size);
        auto& spring = field<Unk_SpringTracker>(self,0x2e8 + i*8);
        spring.k = 25.f;
        auto& depth = field<float>(self, 0x25c + i*4);
        depth = sub_0bf7870(&spring, depth, offset, GetProcessDeltaTime());
        auto target = _mm_add_ps(feet[i].m,scale(axis.m,depth));
        __builtin_memcpy(part(self, 0x264 + i*12), &target, 12);
        feet[i].m = lerp(initial[i].m, target, blend);
        auto local = UnkQ_InvRotate(q, normal);
        float dt = GetProcessDeltaTime();
        for (int j = 0; j != 3; ++j) {
            int off = i*12 + j*4;
            smoothIk(field<float>(self,0x27c + off), field<float>(self,0x294 + off), local[j], dt, 16.f);
        }
    }

    auto* left = leg(legs,0);
    float base = dot(joint(left,0x3d)->m, axis.m);
    float target[2];
    for (int i = 0; i != 2; ++i)
        target[i] = base - dot(joint(leg(legs,i))->m,axis.m) + dot(feet[i].m,axis.m);
    auto& depth = field<float>(self,0x234);
    auto& prev = field<float>(self,0x238);
    auto& velocity = field<float>(self,0x230);
    if (!field<U8>(self,0x2ac)) {
        field<U8>(self,0x2ac) = 1;
        depth = prev = base;
        velocity = 0;
    }
    depth += base - prev;
    prev = base;
    smoothIk(depth, velocity, __builtin_fmaxf(target[0],target[1]), GetProcessDeltaTime(), 10.f);
    float shift = blend * (depth - base);
    field<float>(self,0x23c) = shift;
    if (g_15f5110[0x9a]) {
        MsgSetThreadChannel(2);
        sub_0c84640(" legTT: %1.2f\n", blend);
    }

    // Rotate all four chains around the animation pivot and compensate both wrists.
    auto root = joint(left,0x3d)->m;
    float height = dot(_mm_sub_ps(pivot,root),up);
    float angle = asinf(shift * _mm_cvtss_f32(UnkV_RsqrtNR(_mm_set1_ps(height*height + shift*shift))));
    float limit = angle > 0.f ? 0.209439516f : 0.261799395f;
    float halfAngle = 0.5f * __builtin_fminf(limit, __builtin_fmaxf(-limit, angle));
    auto rot = normQ(_mm_setr_ps(sinf(halfAngle),0,0,cosf(halfAngle)));
    auto local = UnkQ_InvRotate(q,_mm_sub_ps(root,pivot));
    auto rotated = UnkQ_Rotate(rot,local);
    Unk_JointChain* chains[] = {left, leg(legs,1), arm(arms,0), arm(arms,1)};
    for (auto* chain : chains) sub_0a18c10(chain, field<int8_t>(chain,0x3d), rot, true);
    auto delta = _mm_sub_ps(_mm_add_ps(pivot,UnkQ_Rotate(q,rotated)),root);
    for (auto* chain : chains) sub_0a195a0(chain,delta,true);
    for (int i = 0; i != 2; ++i) {
        auto* chain = arm(arms,i);
        sub_0a18c10(chain,field<int8_t>(chain,0x40),UnkQ_Conj(rot),true);
    }

    Unk_LegIkRequest requests[2];
    for (auto& req : requests) sub_09efc60(&req);
    auto identity = _mm_setr_ps(0,0,0,1);
    for (int i = 0; i != 2; ++i) {
        auto* chain = leg(legs,i);
        auto original = joint(chain)[1].m;
        auto& req = requests[i];
        sub_048a960(&req);
        req.m_pChain = chain;
        req.m_target = feet[i];
        field<U16>(&req,0x30) = 0;
        SolveLegIk(&req);
        auto inv = UnkQ_Conj(joint(chain)[1].m);
        joint(chain);
        sub_0a186c0(chain, field<int8_t>(chain,0x40), UnkQ_Mul(original,inv), true);
        auto* xyz = &field<float>(self,0x27c + i*12);
        auto n = _mm_setr_ps(xyz[0],xyz[1],xyz[2],xyz[1]);
        auto correction = identity;
        float d = dot(n,back);
        if (d < 0.999999f) {
            auto turn = ikCross(back,n);
            float len = length(turn);
            if (len > 1.e-5f) {
                float c = sqrtf(__builtin_fmaxf(0,0.5f + d*0.5f));
                float s = sqrtf(__builtin_fmaxf(0,0.5f - d*0.5f));
                correction = _mm_blend_ps(scale(turn,s/len), _mm_set1_ps(c), 8);
            } else if (d < 0) correction = _mm_setr_ps(0,1,0,0);
        }
        sub_0a186c0(chain, field<int8_t>(chain,0x40), lerp(identity,correction,blend), true);
    }
}

// @func 0x00048d110
void sub_048d110(void* self, Character* p, EdgeDetail::HandData* hands)
{
    float size = slot<float>(p, 0x1a0);
    float blend[2], weight[2], trackWeight[2];
    for (int i = 0; i != 2; ++i) {
        weight[i] = __builtin_fminf(field<float>(self,0x244), field<float>(self,0x248 + 4*i));
        blend[i] = field<float>(self,0x250 + 4*i);
    }
    __m128 offset[] = {scale(_mm_setr_ps(0.093845f,-0.116541f,-0.07254f,-0.116541f), size),
                       scale(_mm_setr_ps(-0.091f,-0.119549f,-0.059933f,-0.119549f), size)};
    __m128 rotation[] = {_mm_setr_ps(-0.610593f,-0.087967f,-0.060517f,0.784635f),
                         _mm_setr_ps(-0.774022f,-0.016731f,0.127575f,-0.61999f)};
    Unk_ArmIkRequest requests[2];
    Locator samples[2];
    for (int i = 0; i != 2; ++i) {
        auto* cache = slot<void*>(control(p), 0x1f0);
        auto* layer = sub_09fad80(sub_07dcc00(p));
        trackWeight[i] = sub_048a5a0(cache, layer, !i, i ? 0x7f9f0b1b : 0x0f007061,
                                    i ? 0x0f007061 : 0x7f9f0b1b, &samples[i], size);
    }
    if (g_15e1930) trackWeight[0] = trackWeight[1] = 0;
    Locator goal = samples[1];
    Unk_Vec4 wrist[2];
    auto* arms = part(self, 0x100);
    for (int i = 0; i != 2; ++i) {
        auto& hand = hands[i];
        auto pos = hand.goal.m_pos.m, q = hand.goal.m_rot.m;
        auto side = _mm_blend_ps(offset[i], _mm_setzero_ps(), 14);
        auto base = _mm_add_ps(pos, UnkQ_Rotate(q, side));
        base = lerp(base, hand.joint.m_pos.m, field<float>(self, 0x258));
        auto target = lerp(base, samples[i].m_pos.m, trackWeight[i]);
        goal.m_pos.m = target;
        auto t = _mm_set1_ps(trackWeight[i]);
        goal.m_rot = sub_0cd19b0(goal.m_rot, samples[i].m_rot, t);
        if (hand.edge.m_pSrcEdge) {
            auto edge = hand.edge;
            sub_0449f40(&edge, &goal, false, field<U32>(g_15f5110,0x110) != 0, true);
        }
        auto local = UnkQ_InvRotate(q, _mm_sub_ps(target, pos));
        auto shift = _mm_blend_ps(lerp(offset[i], local, trackWeight[i]), _mm_setzero_ps(), 1);
        auto corrected = _mm_add_ps(goal.m_pos.m, UnkQ_Rotate(q,shift));
        auto animated = UnkQ_Mul(UnkQ_Mul(goal.m_rot.m, UnkQ_Conj(q)), samples[i].m_rot.m);
        auto rot = sub_0cd19b0(UnkQ_Mul(q,rotation[i]), animated, t);
        wrist[i] = sub_0cd19b0(hand.joint.m_rot, rot, _mm_set1_ps(weight[i]));
        requests[i].m_pChain = arm(arms,i);
        requests[i].m_target.m = lerp(hand.joint.m_pos.m, corrected, weight[i]);
        requests[i].m_blend = blend[i];
    }
    if (g_15f5110[0x1db]) sub_048e500(self, p, requests);
    auto& saved = field<bool>(self, 0x2e5);
    if (saved) {
        for (int i = 0; i != 2; ++i) requests[i].m_target = g_15e1870[i].GetLocatorWs().m_pos;
    }
    for (int i = 0; i != 2; ++i) {
        if (g_15f5110[0x9a]) {
            MsgSetThreadChannel(2);
            sub_0c84640("tt: %f\n", requests[i].m_blend);
        }
        SolveArmIk(&requests[i]);
        auto* chain = arm(arms,i);
        auto inv = UnkQ_Conj(joint(chain)[1].m);
        sub_0a18c10(chain, field<int8_t>(chain,0x40), UnkQ_Mul(inv,wrist[i].m), true);
    }
    if (sub_049dc80(p)->sub_07f4490(0x46923109)) {
        if (!saved) {
            for (int i = 0; i != 2; ++i) g_15e1870[i] = BoundFrame(requests[i].m_target, p->sub_07cdf80());
        }
        saved = true;
        sub_049dc80(p)->sub_07f4680(0x46923109);
    } else saved = false;
}

// @func 0x00048dba0
void sub_048dba0(void*, Character* p)
{
    sub_049dc80(p)->sub_07f4680(0xd1812b20);
    sub_049dc80(p)->sub_07f4680(0xd461b40d);
    sub_049dc80(p)->sub_07f4680(0x2e768b42);
    sub_049dc80(p)->sub_07f4680(0xf9cb1aa1);
}

// @func 0x00048dc10
bool sub_048dc10(void*, Character* p)
{
    auto* block = sub_049dc80(p)->sub_07f4490(0xf9cb1aa1);
    return block && field<U8>(block, 0);
}

// @func 0x00048dc40
void sub_048dc40(void* self, const Locator* loc, const Unk_Vec4* axis, const Unk_Vec4* feet, bool immediate, float size)
{
    Unk_SimpleProbe probes[3]{};
    initHits(probes);
    auto project = [&](const __m128 pos, const __m128 dir) {
        auto delta = _mm_sub_ps(pos, loc->m_pos.m);
        return _mm_add_ps(loc->m_pos.m, _mm_sub_ps(delta, scale(dir, dot(dir, delta))));
    };
    for (int i = 0; i != 2; ++i) {
        auto& probe = probes[i + 1];
        probe.m_start.m = _mm_add_ps(project(feet[i].m, axis->m), scale(axis->m, 0.6f*size));
        probe.m_dir.m = scale(axis->m, -2.2f*size);
        probe.m_radius = 0.1f*size;
    }
    auto dir = forward(loc->m_rot.m);
    auto mid = scale(_mm_add_ps(probes[1].m_start.m, probes[2].m_start.m), 0.5f);
    probes[0].m_start.m = _mm_sub_ps(project(mid, dir), scale(dir, 0.4f*size));
    probes[0].m_dir.m = scale(dir, size);
    probes[0].m_radius = 0.1f*size;
    auto* job = &field<Unk_CastJob>(self, 0x30);
    if (sub_0937210(job)) sub_0937230(job);
    sub_0923e20(job, probes, 3, 11, immediate ? 0x800 : 0, 13);
    sub_0923d00("", 0, "");
    auto filter = makeFilter(0x10001a);
    sub_0924100(job, probes, &filter, 3);
}

// @func 0x00048df40
void sub_048df40(void* self, Character* p, Unk_SimpleProbe* probes, bool update)
{
    auto* job = &field<Unk_CastJob>(self, 0x30);
    for (int i = 0; i != 3; ++i) probes[i].m_dir = sub_0937730(job, i);
    sub_0923d00("", 0, "");
    auto filter = makeFilter(0x10001a);
    sub_09241b0(job, probes, &filter, 3);
    if (!update) return;

    auto* contacts = slot<void*>(p, 0x680);
    bool available[2], snapped[2]{};
    __m128 pos[2], normal[2];
    for (int i = 0; i != 2; ++i) {
        U32 flags = field<U32>(contacts, 0x200 + i*0x80);
        available[i] = (flags & 0xff) && (flags & 0xff0000);
        pos[i] = field<BoundFrame>(contacts, 0x210 + i*0x80).GetLocatorWs().m_pos.m;
    }
    for (int i = 0; i != 2; ++i)
        normal[i] = forward(field<BoundFrame>(contacts, 0x210 + i*0x80).GetLocatorWs().m_rot.m);
    for (int i = 2; i >= 0; --i) {
        if (!(probes[i].m_fraction >= 0)) continue;
        auto& hit = probes[i].m_result;
        if (g_15f5110[0x1d8]) {
            if (i && available[i-1] && length(_mm_sub_ps(hit.m_point.m,pos[i-1])) < 0.75f) {
                hit.m_point.m = pos[i-1];
                hit.m_normal.m = normal[i-1];
                snapped[i-1] = true;
                continue;
            }
            if (!i && snapped[0] && snapped[1]) {
                hit.m_point.m = lerp(pos[1], pos[0], 0.5f);
                continue;
            }
        }
        // Bring the previous contact into the body's current frame.
        auto* frames = field<Locator*>(&hit, 0x30);
        if (!frames) continue;
        auto transform = [&](const __m128 v) {
            return UnkQ_Rotate(frames[0].m_rot.m, UnkQ_InvRotate(frames[1].m_rot.m, v));
        };
        hit.m_normal.m = transform(hit.m_normal.m);
        hit.m_point.m = _mm_add_ps(frames[0].m_pos.m, transform(_mm_sub_ps(hit.m_point.m,frames[1].m_pos.m)));
    }
}

// @func 0x00048e500
void sub_048e500(void* self, Character* p, const Unk_ArmIkRequest* requests)
{
    slot<float>(p, 0x1a0);
    auto* arms = part(self, 0x100);
    auto* legs = part(self, 0x1a0);
    Unk_LegIkRequest feet[2];
    Unk_Vec4 oldRotation[2];
    for (auto& foot : feet) sub_09efc60(&foot);
    for (int i = 0; i != 2; ++i) {
        auto* chain = leg(legs,i);
        oldRotation[i] = joint(chain)[1];
        sub_048a960(&feet[i]);
        feet[i].m_pChain = chain;
        feet[i].m_target = joint(chain)[0];
        field<U16>(&feet[i], 0x30) = 0;
    }
    Unk_ArmIkRequest hands[2];
    __m128 goal[2], shoulder[2], elbow;
    for (int i = 0; i != 2; ++i) {
        auto* chain = arm(arms, i);
        elbow = joint(chain, 0x3f)->m;
        shoulder[i] = joint(chain, 0x3e)->m;
        hands[i].m_pChain = chain;
        hands[i].m_target = joint(chain)[0];
        goal[i] = lerp(hands[i].m_target.m, requests[i].m_target.m, requests[i].m_blend);
        hands[i].m_blend = field<float>(self, 0x250 + i*4);
    }
    // Both arms use the length of the right arm as a common reach limit.
    float reach = length(_mm_sub_ps(shoulder[1], elbow)) + length(_mm_sub_ps(hands[1].m_target.m, elbow)) - 0.03f - 0.02f;
    auto offset = _mm_setzero_ps();
    for (int iteration = 0; iteration != 5; ++iteration) {
        float excess[2];
        __m128 correction[2];
        for (int i = 0; i != 2; ++i) {
            auto delta = _mm_sub_ps(goal[i], shoulder[i]);
            excess[i] = requests[i].m_blend * (length(delta) - reach);
            correction[i] = scale(unit(delta), excess[i]);
        }
        int i = excess[0] > excess[1] ? 0 : 1;
        if (excess[i] <= 0) break;
        offset = _mm_add_ps(offset, correction[i]);
        for (auto& pos : shoulder) pos = _mm_add_ps(pos, correction[i]);
    }
    for (int i = 0; i != 2; ++i) sub_0a195a0(leg(legs,i), scale(offset,field<float>(self,0x244)), true);
    for (int i = 0; i != 2; ++i) sub_0a195a0(arm(arms,i), scale(offset,field<float>(self,0x244)), true);
    for (auto& hand : hands) SolveArmIk(&hand);
    auto identity = _mm_setr_ps(0,0,0,1);
    float t = field<float>(self, 0x240);
    for (int i = 0; i != 2; ++i) {
        auto* chain = leg(legs,i);
        feet[i].m_target.m = lerp(joint(chain)->m, feet[i].m_target.m, t);
        SolveLegIk(&feet[i]);
        auto inv = UnkQ_Conj(joint(chain)[1].m);
        joint(chain);
        auto rotation = UnkQ_Mul(oldRotation[i].m, inv);
        sub_0a186c0(chain, field<int8_t>(chain, 0x40), lerp(identity, rotation, t), true);
    }
}

// @func 0x00048ed10
void sub_048ed10(Unk_MoveAction* action, const void* params)
{
    field<bool>(action, 0x2e6) = true;
    field<U32>(action, 0x25c) = field<U32>(params, 0);
    field<U32>(action, 0x260) = field<U32>(params, 4);
    __builtin_memcpy(&field<U8>(action, 0x27c), &field<U8>(params, 0x10), 12);
    __builtin_memcpy(&field<U8>(action, 0x288), &field<U8>(params, 0x20), 12);
}

// @func 0x00048ed70
void sub_048ed70(void* self, Character* p)
{
    Locator loc[2];
    for (int i = 0; i != 2; ++i) {
        float size = slot<float>(p, 0x1a0);
        auto* cache = slot<void*>(control(p), 0x1f0);
        auto* layer = sub_09fad80(sub_07dcc00(p));
        field<float>(self, 0x170 + 4*i) = sub_048a5a0(cache, layer, !i,
            i ? 0x7f9f0b1b : 0x0f007061, i ? 0x0f007061 : 0x7f9f0b1b, &loc[i], size);
    }
    for (int i = 0; i != 2; ++i)
        __builtin_memcpy(part(self, 0xd0 + i*12), &loc[i].m_pos, 12);
    if (g_15e1930) field<U64>(self, 0x170) = 0;
}

// @func 0x00048ef70
void sub_048ef70(void* self, Character* p)
{
    sub_048ed70(self, p);
    auto& blend = field<float>(self, 0xe8);
    bool out = field<U8>(self, 0x178);
    approach(blend, out ? 0.f : 1.f, out ? 10.f : 5.f);
    if (g_15f5110[0x9a]) {
        MsgSetThreadChannel(2);
        sub_0c84640("blending out: %s\n", out ? "true" : "false");
        MsgSetThreadChannel(2);
        sub_0c84640("dynojump ik blend: %f\n", blend);
        MsgSetThreadChannel(2);
        sub_0c84640("dynojump hand 0: %f\n", field<float>(self,0x170));
        MsgSetThreadChannel(2);
        sub_0c84640("dynojump hand 1: %f\n", field<float>(self,0x174));
    }
    if (out && blend <= 0.001f) {
        field<int>(self, 0x18) = 3;
        field<U8>(self, 0x20) |= 1;
        return;
    }
    ScopedTempAllocator temp("", 0, "");
    auto* arms = part(self, 0x30);
    sub_0a17d80(arm(arms, 0));
    sub_0a17d80(arm(arms, 1));
    for (int i = 0; i != 2; ++i) {
        auto& request = field<Unk_ArmIkRequest>(self, 0xf0 + i*0x40);
        auto* xyz = &field<float>(self, 0xd0 + i*12);
        request.m_pChain = arm(arms, i);
        request.m_target.m = _mm_setr_ps(xyz[0], xyz[1], xyz[2], xyz[1]);
        request.m_blend = blend * field<float>(self, 0x170 + i*4);
        SolveArmIk(&request);
    }
    sub_0a180d0(arm(arms, 0), true);
    sub_0a180d0(arm(arms, 1), true);
}

// @func 0x00048f1f0
void sub_048f1f0(void* self)
{
    Unk_JointChainBase* first = &field<Unk_JointChainBase>(self, 0x30);   // taken before the vptr store [V 0x48f1fd, 0x48f29d]
    field<void**>(self, 0) = vt_14b87a0 + 2;
    field<Unk_JointChainBase>(self, 0x80).Unk_JointChainBase::~Unk_JointChainBase();
    first->Unk_JointChainBase::~Unk_JointChainBase();
}

// @func 0x00048f220
void sub_048f220(void* self)
{
    sub_048f1f0(self);
    ::operator delete(self);
}

// @func 0x00048f260
void sub_048f260(void*)
{

}

// @func 0x00048f270
void sub_048f270(void*)
{

}

// @func 0x00048f280
void sub_048f280(void*)
{

}

// @func 0x00048f290
void sub_048f290(void* self)
{
    Unk_JointChainBase* first = &field<Unk_JointChainBase>(self, 0x30);   // taken before the vptr store [V 0x48f1fd, 0x48f29d]
    field<void**>(self, 0) = vt_14b87a0 + 2;
    field<Unk_JointChainBase>(self, 0x80).Unk_JointChainBase::~Unk_JointChainBase();
    first->Unk_JointChainBase::~Unk_JointChainBase();
}

// @func 0x00048f2c0
void sub_048f2c0(void* self)
{
    sub_048f290(self);
    ::operator delete(self);
}

// @func 0x00048f300
void sub_048f300(void* self)
{
    field<void**>(self, 0) = vt_14b8810 + 2;
    // Q14: keep the start of each pair while destroying the second chain, legs before arms.
    auto& firstLeg = field<Unk_JointChainBase>(self, 0x1a0);
    field<Unk_JointChainBase>(self, 0x1e8).Unk_JointChainBase::~Unk_JointChainBase();
    firstLeg.Unk_JointChainBase::~Unk_JointChainBase();
    auto& firstArm = field<Unk_JointChainBase>(self, 0x100);
    field<Unk_JointChainBase>(self, 0x150).Unk_JointChainBase::~Unk_JointChainBase();
    firstArm.Unk_JointChainBase::~Unk_JointChainBase();
    field<ICollCastJob>(self, 0x30).ICollCastJob::~ICollCastJob();
}

// @func 0x00048f360
void sub_048f360(void* self)
{
    sub_048f300(self);
    ::operator delete(self);
}

// @func 0x00048f3d0
void sub_048f3d0(void* self)
{
    ::operator delete(self);
}

// @func 0x00048f3e0
float sub_048f3e0(const void*)
{
    return 0.f;
}

// @func 0x00048f3f0
bool sub_048f3f0(const void* self, Unk_AnimStateInstance* state, float* out)
{
    alignas(16) Unk_AnimEvalResult joint, root;
    *out = 0.f;
    if (!state->sub_09b6a50(&field<U32>(self,8), 1, &joint, false, nullptr, false) ||
        !(field<U8>(state, 0xf8) & 8)) return true;
    U32 id = 0xeb87513f;
    if (state->sub_09b6a50(&id, 1, &root, false, nullptr, false)) {
        auto delta = _mm_sub_ps(field<Unk_Vec4>(&joint,0x20).m, field<Unk_Vec4>(&root,0x20).m);
        auto local = UnkQ_InvRotate(field<Unk_Vec4>(&root,0x10).m, delta);
        *out = _mm_cvtss_f32(UnkV_Splat2(local));
    }
    return true;
}

// @func 0x00048f4f0
float sub_048f4f0(const void*, const float& a, const float& b, float, float t, float)
{
    return a*(1.f-t) + b*t;
}

// @func 0x00048f510
void sub_048f510(void* self)
{
    ::operator delete(self);
}

// @func 0x00048f520
EdgeDetail::TrackSample* sub_048f520(EdgeDetail::TrackSample* out)
{
    out->loc = Locator(_mm_setzero_ps(), _mm_setr_ps(0,0,0,1));
    out->weight = 0.f;
    out->valid = false;
    return out;
}

// @func 0x00048f550
bool sub_048f550(EdgeDetail::TrackVisitor* visitor, Unk_AnimStateInstance* state, EdgeDetail::TrackSample* out)
{
    alignas(16) Unk_AnimEvalResult joint, root;
    bool flip = field<U8>(state, 0x12c) & 1;
    U32 id = 0xeb87513f;
    if (!state->sub_09b6a50(flip ? &visitor->idB : &visitor->idA, 1, &joint, false, nullptr, false) ||
        !(field<U8>(state, 0xf8) & 8) || !state->sub_09b6a50(&id, 1, &root, false, nullptr, false)) {
        sub_048f520(out);
        return true;
    }
    auto delta = _mm_sub_ps(field<Unk_Vec4>(&joint,0x20).m, field<Unk_Vec4>(&root,0x20).m);
    auto rootRot = field<Unk_Vec4>(&root,0x10).m;
    auto pos = UnkQ_InvRotate(rootRot, delta);
    auto rot = UnkQ_Mul(UnkQ_Conj(rootRot), field<Unk_Vec4>(&joint,0x10).m);

    BoundFrame frame;
    auto* cache = visitor->cache;
    BoundFrame* found = nullptr;
    for (int i = 0; i < field<int>(cache, 0x238); ++i) {
        int index = (field<int>(cache, 0x230) + i) % field<int>(cache, 0x248);
        auto* item = part(field<void*>(cache, 0x240), index*0x70);
        if (field<U32>(item, 0x60) == field<U32>(state, 0x164) && field<U8>(item, 0x64) == visitor->option) {
            found = static_cast<BoundFrame*>(item);
            break;
        }
    }
    frame = found ? *found : state->sub_09e2d40();
    auto loc = frame.GetLocatorWs();
    out->loc.m_pos.m = _mm_add_ps(loc.m_pos.m, UnkQ_Rotate(loc.m_rot.m, pos));
    rot = UnkQ_Mul(loc.m_rot.m, rot);
    if (field<U8>(state, 0x12c) & 1) {
        float angle = 1.57079637f;
        rot = UnkQ_Mul(rot, normQ(_mm_setr_ps(sinf(angle),0,0,cosf(angle))));
    }
    out->loc.m_rot.m = rot;
    out->weight = 1.f;
    out->valid = true;
    return true;
}

// @func 0x00048f9c0
EdgeDetail::TrackSample sub_048f9c0(void*, const EdgeDetail::TrackSample& a, const EdgeDetail::TrackSample& b, float, float t, float)
{
    auto result = a;
    if (b.valid) {
        float alpha = a.valid ? t : 1.f;
        auto delta = _mm_sub_ps(b.loc.m_pos.m, a.loc.m_pos.m);
        result.loc.m_pos.m = _mm_add_ps(a.loc.m_pos.m, scale(delta, alpha));
        result.loc.m_rot = sub_0cd19b0(a.loc.m_rot, b.loc.m_rot, _mm_set1_ps(alpha));
        result.valid = true;
    }
    result.weight = a.weight*(1.f-t) + b.weight*t;
    return result;
}

// @func 0x00048fb00
void sub_048fb00()
{
    new(g_15e1870) BoundFrame;
    new(g_15e1870 + 1) BoundFrame;
}
