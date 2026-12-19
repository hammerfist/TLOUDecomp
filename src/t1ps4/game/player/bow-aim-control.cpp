// t1ps4/src/game/player/bow-aim-control.cpp (TU 527, 0x51c8e0..0x51dc22, 13 functions).
// Reconstruction by o55-gply-1.  Path from the assert __FILE__ string in GetChargeAddLayer.
//
// The player's bow aim control (placeholder Unk_51c8e0, named after its constructor; size at
// least 0x340): charge timing, the charge additive animation layer 0xb67442a2 (animation
// 0xb01cbc92), the draw / release sounds (sound-effect processes kept in a handle at +0x330),
// the rumble 0x91e3b652 and a throw arc object (throw-arc.cpp) embedded at +0x10.  The charge
// value lives in the anim control's data block (sub_09fa7b0()->m_e4).
//
// Player members are reached by offset (no Player layout is declared yet): +0x1088 weapon /
// aim object (slots 0x2a0, 0x2c8), +0x1098 (slots 0x50, 0x70, 0x110), +0x1178 (slot 0x68),
// +0x11c0 (slot 0xa8), +0x1cb0 joypad object (nd-player-joypad.cpp), +0x27d4 pad index, player
// slots 0x718 (current weapon [I]) and the weapon's slots 0x6b0 / 0x6c8 / byte +0x709.
//
// Several member functions do not use their first argument, and their callers in this TU leave
// rdi unset (0x51ce97, 0x51d15f): GetChargeAddLayer and sub_051d3c0.  They are written as
// members; UNRESOLVED what the original first parameter was.
//
// 0x51d470 updates the camera-derived direction, frame and particle parameters.
//
// Names with evidence: GetChargeAddLayer (__FUNCTION__ of its assert, 'pLayer', line 0x106).
#include <stddef.h>
#include "unk/game-weapon.h"
#include "unk/particle-ngen.h"
#include "unk/game-net.h"
#include "unk/gamelib-script.h"
#include <stdint.h>

#include "unk/assert.h"
#include "unk/simd-vec.h"
#include "unk/bound-frame.h"      // BoundFrame
#include "unk/process.h"          // Process, Clock, sub_0a7f5c0, sub_0a80bb0 (SpawnProcess), Unk_ProcessFromHandle
#include "unk/game-object.h"      // Character, sub_07dcc00, sub_08ce0a0, g_16970f0, Unk_ParticleRef, point curves
#include "unk/game-ai.h"          // sub_06c11b0
#include "unk/anim-layer.h"
#include "unk/gamelib-anim.h"     // sub_09f9630
#include "unk/gamelib-player.h"   // Unk_PlayerJoypad, sub_07be4e0, sub_07be5c0
#include "unk/script.h"           // LookupPointerOrDefault
#include "unk/camera.h"           // sub_074f8c0, sub_084b110, sub_084b350
#include "unk/sfx-process.h"      // Unk_SfxSpawnInfo, sub_0702e10
#include "unk/game-player.h"      // Unk_ThrowArc, sub_06c5a20, sub_037cd90, g_15f5110, g_160f960

#define BOW_AIM_CONTROL_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/bow-aim-control.cpp"

#define UNK_VCALL(R, obj, off, ...) \
    ((R(*)(void*, ##__VA_ARGS__))((*(void***)(obj))[(off) / 8]))
#define UNK_AT(T, p, off) (*(T*)((U8*)(p) + (off)))

// Charge tuning record looked up by id 0x467e3add: two point curves.  [V 0x51d2b1, 0x51d2c1]
struct Unk_467e3add
{
    const Unk_PointCurve* m_00;   // +0x00 [V] charge from (draw-speed multiplier * seconds)
    uint8_t               pad_08[8];
    const Unk_PointCurve* m_10;   // +0x10 [V] camera effect strength from seconds; its last x is
                                  //       the time after which joypad command 0xe83a8507 fires
};

// Object whose +0x10 particle reference sub_051d420 kills.  Only member read.  File-local.
struct Unk_51d420_Obj
{
    uint8_t  pad_00[0x10];
    void*    m_10;   // +0x10 [V 0x51d428] particle reference: pointer
    uint32_t m_18;   // +0x18 [V 0x51d42c] particle reference: generation
};

class Unk_51c8e0
{
public:
    Unk_51c8e0();
    void                 sub_051c960(Character* pPlayer);
    void                 sub_051c9e0(Character* pPlayer);
    void                 sub_051cb30(Character* pPlayer);
    Unk_AnimSimpleLayer* GetChargeAddLayer(Character* pPlayer, bool create);
    bool                 sub_051cdf0(Character* pPlayer);
    void                 sub_051d210(Character* pPlayer);
    bool                 sub_051d3c0(Character* pPlayer);
    void                 sub_051d400(Character* pPlayer);
    void                 sub_051d470(Character*, ProcessWeapon*);
    void                 sub_051daf0();
    bool                 sub_051db00(BoundFrame* pFrame, Unk_ThrowArcResult* pResult);

    uint32_t          m_00;     // +0x000 [V] clock frame when the charge started
    bool              m_04;     // +0x004 [V] charging
    uint32_t          m_08;     // +0x008 [V] clock frame (sub_051d400)
    bool              m_0c;     // +0x00c [V]
    Unk_ThrowArc      m_arc;    // +0x010 [V] throw-arc.cpp object
    bool              m_280;    // +0x280 [V] active
    uint8_t           m_281;    // +0x281 [V] cleared with m_280 by one 16-bit store
    uint8_t           pad_282[0xe];
    Locator           m_290;     // +0x290 [V 0x51dab3]
    BoundFrame        m_2b0;    // +0x2b0 [V]
    Unk_AnimTrack     m_track;  // +0x310 [V] track of animation 0xb01cbc92
    Unk_ProcessHandle m_330;    // +0x330 [V] sound-effect process
};

void sub_051d420(Unk_51d420_Obj* pObj);

// Stores the handle of a process ({0, 0} for NULL) member by member [V 0x51cb07, 0x51dbb2].
static inline void Unk_SetHandle(Unk_ProcessHandle* pHandle, Process* p)
{
    Unk_ProcessHandleRec* pRec = NULL;
    uint32_t id = 0;
    if (p) {
        pRec = p->m_pHandle;
        id   = p->field_8c;
    }
    pHandle->m_pRec = pRec;
    pHandle->m_id   = id;
}

// @func 0x0051c8e0
Unk_51c8e0::Unk_51c8e0()
    : m_00(0), m_04(false), m_08(0), m_0c(false), m_arc(), m_2b0(), m_track()
{
    m_330.m_pRec = NULL;
    m_330.m_id   = 0;
    m_280 = false;
    m_281 = 0;
}

// @func 0x0051c960
// Activate: charge 0, not charging; start charging at once when aiming (slot 0x2c8) unless
// g_15f5110 +0x154 selects the joypad path.
void Unk_51c8e0::sub_051c960(Character* pPlayer)
{
    m_280 = true;
    sub_09fa7b0(sub_07dcc00(pPlayer))->m_e4 = 0.0f;
    m_00 = 0;
    m_04 = false;
    void* pAim = UNK_AT(void*, pPlayer, 0x1088);
    if (UNK_VCALL(bool, pAim, 0x2c8)(pAim) && !g_15f5110[0x154])
        sub_051c9e0(pPlayer);
}

// @func 0x0051c9e0
// Start charging: stamp the clock frame, kill the previous sound and, for weapon kind 13 [I bow],
// spawn the draw sound chosen by the weapon's byte +0x709 (clamped to 5).
void Unk_51c8e0::sub_051c9e0(Character* pPlayer)
{
    sub_09fa7b0(sub_07dcc00(pPlayer))->m_e4 = 0.0f;
    m_00 = pPlayer->field_b0->m_frame;
    m_04 = true;
    m_08 = 0;
    m_0c = false;
    sub_0a7f5c0(m_330.m_pRec, m_330.m_id);

    void* pWeapon = UNK_VCALL(void*, pPlayer, 0x718)(pPlayer);
    if (pWeapon && sub_06c11b0(pWeapon) == 13) {
        StringId32 sounds[6] = { 0xd5cd0d08, 0xd10c10bf, 0xdc4f3666, 0xd88e2bd1, 0xc6c97bd4, 0xc2086663 };
        int32_t level = UNK_AT(int8_t, pWeapon, 0x709);
        int32_t index = (level <= 5) ? level : 5;
        void* pAim = UNK_AT(void*, pPlayer, 0x1088);
        StringId32 variant = UNK_VCALL(int32_t, pAim, 0x2a0)(pAim) == 0 ? 0xe446a2ce : 0x61a48e01;
        Unk_ProcessHandle hPlayer;
        hPlayer.m_pRec = pPlayer->m_pHandle;
        hPlayer.m_id   = pPlayer->field_8c;
        alignas(16) U8 info[sizeof(Unk_SfxSpawnInfo)];
        sub_0702e10((Unk_SfxSpawnInfo*)info, sounds[index], hPlayer, 0x20, variant, 2);
        Unk_SetHandle(&m_330, sub_0a80bb0((Unk_SfxSpawnInfo*)info, NULL));
    }
}

// @func 0x0051cb30
// Deactivate: when active, kill the sound, spawn the release sound when the charge exceeded 0.3,
// clear the charge, fade the charge layer out, reset the arc.  Always stops the rumble.
void Unk_51c8e0::sub_051cb30(Character* pPlayer)
{
    if (m_280) {
        Unk_9fa7b0_Data* pData = sub_09fa7b0(sub_07dcc00(pPlayer));
        sub_0a7f5c0(m_330.m_pRec, m_330.m_id);
        if (pData->m_e4 > 0.3f) {
            Unk_ProcessHandle hPlayer;
            hPlayer.m_pRec = pPlayer->m_pHandle;
            hPlayer.m_id   = pPlayer->field_8c;
            alignas(16) U8 info[sizeof(Unk_SfxSpawnInfo)];
            sub_0702e10((Unk_SfxSpawnInfo*)info, 0x317a59ad, hPlayer, 0x20, 0xc6c787fb, 2);
            Unk_SetHandle(&m_330, sub_0a80bb0((Unk_SfxSpawnInfo*)info, NULL));
        }
        pData->m_e4 = 0.0f;
        Unk_AnimSimpleLayer* pLayer = sub_09f9d20(sub_07dcc00(pPlayer), 0xb67442a2);
        if (pLayer && sub_09b5ef0(pLayer))
            sub_09c6e90(pLayer, 0.2f, 1);
        m_arc.sub_050d6f0();
        m_280 = false;
        m_281 = 0;
    }
    sub_084b350(UNK_AT(int32_t, pPlayer, 0x27d4), 0x91e3b652);
}

// @func 0x0051cc80
// The charge additive layer 0xb67442a2, created (and animation 0xb01cbc92 started at fade
// 0.001) when missing and `create`; NULL unless it has an instance.
Unk_AnimSimpleLayer* Unk_51c8e0::GetChargeAddLayer(Character* pPlayer, bool create)
{
    Unk_AnimSimpleLayer* pLayer = sub_09f9d20(sub_07dcc00(pPlayer), 0xb67442a2);
    if (!pLayer && create) {
        void* pAnimControl = sub_07dcc00(pPlayer);
        sub_07dcc00(pPlayer);   // UNRESOLVED: second call whose result is unused [V 0x51cccf]
        pLayer = (Unk_AnimSimpleLayer*)sub_09f9460(pAnimControl, 0xb67442a2, 2, 0xf);
        RECON_ASSERT(pLayer, "pLayer", BOW_AIM_CONTROL_FILE, "GetChargeAddLayer", 0x106);
        sub_09c6ed0(pLayer);
        Unk_AnimSimplePlayParams params;
        void* pAim = UNK_AT(void*, pPlayer, 0x1088);
        params.m_17 = UNK_VCALL(int32_t, pAim, 0x2a0)(pAim) == 1;
        sub_09e1050(pLayer, 0xb01cbc92, &params);
        sub_09f5190(pLayer, 0.001f);
    }
    if (!pLayer)
        return NULL;
    return sub_09b5ef0(pLayer) ? pLayer : NULL;
}

// @func 0x0051cdf0
// Per-frame update while active.  Returns false only when the weapon's slot 0xa8 query on
// player +0x11c0 reports no ammunition [I]; true otherwise.
bool Unk_51c8e0::sub_051cdf0(Character* pPlayer)
{
    m_280 = true;
    void* pAnimControl = sub_07dcc00(pPlayer);
    Unk_9fa7b0_Data* pData = sub_09fa7b0(pAnimControl);
    void* pAim = UNK_AT(void*, pPlayer, 0x1088);
    bool aiming = UNK_VCALL(bool, pAim, 0x2c8)(pAim);
    if (g_15f5110[0x154]) {
        Unk_PlayerJoypad* pJoy = (Unk_PlayerJoypad*)((U8*)pPlayer + 0x1cb0);
        if (sub_07be4e0(pJoy, 0x85b15733, false))
            sub_051c9e0(pPlayer);
        if (aiming & sub_07be4e0(pJoy, 0x4f2051e6, false))
            sub_051d210(pPlayer);
    } else {
        sub_051d210(pPlayer);
    }

    Unk_AnimSimpleLayer* pLayer = GetChargeAddLayer(pPlayer, true);
    if (pLayer) {
        float f = sub_09dbeb0(1, (1.0f - pData->m_dc) * pData->m_e4);
        sub_09f5190(pLayer, (f > 0.001f) ? f : 0.001f);
        uint32_t mode = UNK_AT(uint32_t, sub_09f9630(pAnimControl), 0x9c);
        m_track.Set(0xb01cbc92);
        bool flip = mode == 1;
        m_track = sub_09f9790(pAnimControl, m_track);
        uint32_t current = UNK_AT(uint32_t, sub_09b5ef0(pLayer), 0x68);
        bool instFlip = sub_09e03b0(sub_09b5ef0(pLayer));
        if (m_track.d != current || flip != instFlip) {
            Unk_AnimSimplePlayParams params;
            params.m_17 = mode == 1;
            sub_09e1050(pLayer, 0xb01cbc92, &params);
        }
    }

    void* pWeapon = UNK_VCALL(void*, pPlayer, 0x718)(pPlayer);
    bool result = true;
    if (pWeapon) {
        bool fire;
        if (g_15f5110[0x154]) {
            fire = sub_07be4e0((Unk_PlayerJoypad*)((U8*)pPlayer + 0x1cb0), 0xb511b85, false);
        } else {
            void* p1098 = UNK_AT(void*, pPlayer, 0x1098);
            fire = UNK_VCALL(bool, p1098, 0x110)(p1098);
        }
        if (fire && UNK_VCALL(bool, UNK_AT(void*, pPlayer, 0x1088), 0x2c8)(UNK_AT(void*, pPlayer, 0x1088)) &&
            pData->m_e4 > 0.3f) {
            sub_0a7f5c0(m_330.m_pRec, m_330.m_id);
            void* p1098 = UNK_AT(void*, pPlayer, 0x1098);
            UNK_VCALL(void, p1098, 0x70)(p1098);
            Unk_Vec4 dir(_mm_add_ps(g_160f960.m_10.m, g_160f960.m_30.m));
            float charge = pData->m_e4;
            p1098 = UNK_AT(void*, pPlayer, 0x1098);
            UNK_VCALL(void, p1098, 0x50, Unk_Vec4*, float, uint32_t, uint32_t)(p1098, &dir, charge, 0, 0);
            m_00 = 0;
            m_04 = false;
            void* p1178 = UNK_AT(void*, pPlayer, 0x1178);
            UNK_VCALL(void, p1178, 0x68)(p1178);
            pData->m_e4 = 0.0f;
            Unk_AnimSimpleLayer* pAdd = GetChargeAddLayer(pPlayer, true);
            if (pAdd)
                sub_09f5190(pAdd, 0.001f);
        } else if (!m_04 && UNK_VCALL(bool, UNK_AT(void*, pPlayer, 0x1088), 0x2c8)(UNK_AT(void*, pPlayer, 0x1088)) &&
                   !g_15f5110[0x154]) {
            sub_051c9e0(pPlayer);
        }

        if (UNK_VCALL(bool, pWeapon, 0x6c8)(pWeapon)) {
            if (!g_15f5110[0x39] || sub_037cd90()) {
                void* p11c0 = UNK_AT(void*, pPlayer, 0x11c0);
                int32_t (*fn)(void*, uint32_t) = (int32_t(*)(void*, uint32_t))(*(void***)p11c0)[0xa8 / 8];
                result = fn(p11c0, UNK_VCALL(uint32_t, pWeapon, 0x6b0)(pWeapon)) > 0;
            }
        }
    }
    return result;
}

// @func 0x0051d210
// Charge from the hold time: seconds = (frame - m_00) / 300, charge = min(1, curve0(draw-speed
// multiplier * seconds)); camera effect from curve1; joypad command 0xe83a8507 once past the
// end of curve1.  Then the rumble 0x91e3b652 is restarted with the charge.
void Unk_51c8e0::sub_051d210(Character* pPlayer)
{
    void* pWeapon = UNK_VCALL(void*, pPlayer, 0x718)(pPlayer);
    Unk_9fa7b0_Data* pData = sub_09fa7b0(sub_07dcc00(pPlayer));
    pData->m_e4 = 0.0f;
    if (m_04) {
        int32_t elapsed = pPlayer->field_b0->m_frame - m_00;
        const Unk_467e3add* pTuning = (const Unk_467e3add*)LookupPointerOrDefault(0x467e3add, NULL);
        if (pTuning) {
            float seconds = (float)elapsed / 300.0f;
            float mult = 1.0f;
            if (pWeapon)
                mult = sub_06c5a20(pWeapon);
            float c = sub_0866810(pTuning->m_00, mult * seconds);
            float charge = (1.0f < c) ? 1.0f : c;
            float effect = sub_0866810(pTuning->m_10, seconds);
            pData->m_e4 = charge;
            if (effect > 0.0f) {
                Unk_ProcessFrames fade;
                fade.m_value = 0;
                Unk_ProcessFrames hold;
                hold.m_value = 30;
                sub_074f8c0(UNK_AT(int32_t, pPlayer, 0x27d4), 0xa868bee5, 0xa868bee5, 0x4d9bb8dc, fade, hold,
                            effect, 0.0f, 1.0f, false, true, false);
            }
            float end = sub_0866d50(pTuning->m_10);
            if (end > 0.0f && seconds > end)
                sub_07be5c0((Unk_PlayerJoypad*)((U8*)pPlayer + 0x1cb0), 0xe83a8507);
        }
    }
    sub_084b350(UNK_AT(int32_t, pPlayer, 0x27d4), 0x91e3b652);
    sub_084b110(UNK_AT(int32_t, pPlayer, 0x27d4), 0x91e3b652, false, pData->m_e4, -1.0f);
}

// @func 0x0051d3c0
// Fire command: joypad command 0xb511b85 when g_15f5110 +0x154 is set, else player +0x1098 slot
// 0x110.  (Inlined into sub_051cdf0.)
bool Unk_51c8e0::sub_051d3c0(Character* pPlayer)
{
    if (g_15f5110[0x154])
        return sub_07be4e0((Unk_PlayerJoypad*)((U8*)pPlayer + 0x1cb0), 0xb511b85, false);
    void* p1098 = UNK_AT(void*, pPlayer, 0x1098);
    return UNK_VCALL(bool, p1098, 0x110)(p1098);
}

// @func 0x0051d400
void Unk_51c8e0::sub_051d400(Character* pPlayer)
{
    m_08 = pPlayer->field_b0->m_frame;
    m_0c = true;
}

// @func 0x0051d420
// Kills the object's particle effect when its reference is still live.
void sub_051d420(Unk_51d420_Obj* pObj)
{
    void* const    p   = pObj->m_10;
    const uint32_t gen = pObj->m_18;
    Unk_ParticleRef ref;
    ref.m_p   = p;
    ref.m_gen = gen;
    if (p && gen) {
        const uint32_t* pSlot = *(const uint32_t**)ref.m_p;
        if (pSlot && *pSlot == ref.m_gen)
            sub_08ce0a0(g_16970f0, &ref, false);
    }
}

// @func 0x0051daf0
void Unk_51c8e0::sub_051daf0()
{
    m_arc.sub_050d6f0();
}

// @func 0x0051db00
// Copies the arc result (after refreshing its process handle from m_arc.m_230); false when the
// result's +0x28 is negative, else also copies the bound frame.
bool Unk_51c8e0::sub_051db00(BoundFrame* pFrame, Unk_ThrowArcResult* pResult)
{
    Unk_SetHandle(&m_arc.m_1d0.m_40, Unk_ProcessFromHandle(m_arc.m_230.m_pRec, m_arc.m_230.m_id));
    *pResult = m_arc.m_1d0;
    if (0.0f > pResult->m_28)
        return false;
    *pFrame = m_2b0;
    return true;
}

// @func 0x0051d470
void Unk_51c8e0::sub_051d470(Character* player, ProcessWeapon* item)
{
    if (!m_280) return;
    auto forward = [](__m128 q) {
        float x=q[0], y=q[1], z=q[2], w=q[3];
        auto axis = _mm_setr_ps(x*z+w*y, y*z-w*x, -(x*x+y*y), y*z-w*x);
        return (axis+axis)+_mm_setr_ps(0,0,1,0);
    };
    Locator loc = UNK_VCALL(Locator, item, 0x728)(item);
    g_160f960.m_10 = loc.m_pos;
    auto camera = sub_074a020(UNK_AT(I32, player, 0x27d4));
    auto point = forward(camera.m_rot.m)*_mm_set1_ps(100.f) + camera.m_pos.m;
    if (UNK_AT(U32, g_15f5110, 0x228)) {
        auto h = UNK_AT(Unk_ProcessHandle, g_15f5110, 0x218);
        if (auto* object = (NdGameObject*)Unk_ProcessFromHandle(h.m_pRec, h.m_id)) {
            U8 index = FindAttachPoint(object, UNK_AT(U32, g_15f5110, 0x228));
            point = GetLocator(sub_07e05f0(object), index).m_pos.m;
        }
    }
    auto delta = point - g_160f960.m_10.m;
    g_160f960.m_30.m = UnkV_NormalizeOr(delta, UnkV_Dot3(delta,delta), forward(loc.m_rot.m));
    auto* tuning = item->sub_0683150();
    float limit = __builtin_sqrtf(item->sub_06c5280()*9.8f);
    float charge = sub_09fa7b0(sub_07dcc00(player))->m_e4;
    charge = charge > 0 ? charge : 0;
    if (charge > 1) charge = 1;
    g_160f960.m_30.m *= _mm_set1_ps(charge*limit + (1-charge)*UNK_AT(float, tuning, 0x34));
    auto* fx = UNK_AT(const Unk_ThrowArcFx*, sub_06bfbf0(item), 0x38);
    m_arc.sub_050e0d0(player, false, fx, true, &m_2b0);
    auto& h = m_arc.m_1d0.m_40;
    Unk_SetHandle(&h, Unk_ProcessFromHandle(m_arc.m_230.m_pRec, m_arc.m_230.m_id));
    auto* object = (NdGameObject*)Unk_ProcessFromHandle(h.m_pRec, h.m_id);
    bool friendly = (!sub_064c120() || !g_15f5110[0x333]) && object && sub_04b93b0(object) &&
        g_1645f10.sub_07ce520(UNK_AT(U8, object, 0x178), UNK_AT(U8, player, 0x178));
    auto* ctrl = UNK_AT(void*, player, 0x1088);
    g_160f960.m_80 = g_15f5110[0x152] && UNK_VCALL(bool, ctrl, 0x2c8)(ctrl) && !friendly;
    Unk_ParticleRef ref = *(const Unk_ParticleRef*)&m_arc.m_000;
    if (g_160f960.m_80) {
        bool highlight = object && sub_07e27b0(object) && !sub_04b6d70(object) &&
            g_1645f10.sub_07ce550(UNK_AT(U8, object, 0x178), UNK_AT(U8, player, 0x178));
        Unk_PartEffectParam params[2] = {};
        params[0].m_type = params[1].m_type = 2;
        params[0].m_id = 0x2832c9e2;
        params[0].m_value = highlight ? 1.f : 0.f;
        params[1].m_id = 0x67aed99a;
        params[1].m_value = g_15dee08[0x32] ? 3.f : float(UNK_AT(int8_t, item, 0x707));
        sub_08ce360(g_16970f0, &ref, params, 2);
    } else sub_08ce0a0(g_16970f0, &ref, false);
    m_arc.sub_050e9c0(0x17cada, 0x200, .001f, .06f, 100.f);
    m_290 = loc;
    m_281 = 1;
}
