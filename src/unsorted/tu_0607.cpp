// Reconstruction of TU 607 (0x613390..0x614845, 15 functions): the game's on-screen message manager.
// Reconstruction by render-1 (constructor, small slots, native, initialiser) and render-61 (the
// overrides vf_00, vf_08, vf_18, vf_40, vf_48).
//
// Path UNRESOLVED.  The TU has no path string; its only string is the native name
// 'player-teach-combo'.  It sits between t1ps4/game/render/gui/hud.cpp (TU 606) and TU 608 (no
// path); db/curated/tu_modules.csv gives game/render/gui.  The file name stays tu_0607.cpp
// (src/unsorted/AGENTS.md).
//
// The class Unk_14c7a58 (unk/nd-message-manager.h) derives from the ndlib message manager of
// shared/src/gamelib/render/gui/nd-message-manager.cpp (TU 856).  This TU defines its two
// instances (g_15ffd10, 0x1d0 apart), the base class's empty slots vf_28 / vf_30 (emitted here:
// the base vtable 0x14e43e0 points at 0x614780 / 0x614790 too), the native player-teach-combo and
// the static initialiser.
//
// The overrides (render-61) follow the base slots of nd-message-manager.cpp closely and add the
// player: vf_00 draws through the HUD layout record LookupPointer(0x9353ed16) instead of the base's
// text callback, vf_08 adds a weapon / inventory test, vf_18 four stick-direction tests and two
// joypad tests in front of the base's, vf_40 maintains the bytes g_15f5110 +0x139 / +0x13a, and
// vf_48 remembers the message owner in g_15f5110 +0x198 / +0x1a0.  Roles of the hashed ids and
// events are UNRESOLVED.
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "unk/process.h"             // g_1520448 (__dso_handle), __cxa_atexit
#include "unk/script.h"              // Unk_ScriptValue, Unk_ScriptNativeRecord, StringToStringId, sub_0bc3b70
#include "unk/gamelib-script.h"      // Unk_SV, RECON_REGISTER_NATIVE
#include "unk/startup.h"             // g_156a488
#include "unk/game-player.h"         // g_15f5110
#include "unk/game-net.h"            // g_15ff120, g_15ffd10
#include "unk/game-ai.h"             // GetPlayer
#include "unk/nd-message-manager.h"  // Unk_NdMessageManager, Unk_14c7a58
#include "unk/game-object.h"         // Character
#include "unk/bound-frame.h"         // BoundFrame, Locator, UnkQ_InvRotate
#include "unk/gamelib-player.h"      // Unk_PlayerJoypad, sub_07be3d0
#include "unk/render.h"              // Unk_GameHud, HUD text / quad functions
#include "unk/text.h"                // sub_0be50f0, g_1a89460
#include "unk/sfx-process.h"         // sub_07033f0
#include "unk/movie.h"               // sub_0bc8af0
#include "unk/state-script.h"        // g_1642b90, SsInstance, sub_0777300, sub_0769800

// Slot call through a vtable offset, and a member at a byte offset (as in bow-aim-control.cpp).
#define T0607_VCALL(R, obj, off, ...) \
    ((R(*)(void*, ##__VA_ARGS__))((*(void***)(obj))[(off) / 8]))
#define T0607_AT(T, p, off) (*(T*)((U8*)(p) + (off)))

// INFERRED inline helper: the handle {record, id} names a live process (record set, id set,
// record's process set and carrying the id at +0x8c).  Unlike Unk_ProcessFromHandle the image
// has no access hooks here [V 0x61370d, 0x614423].
static inline bool T0607_HandleValid(Unk_ProcessHandleRec* pRec, U32 id)
{
    if (pRec == NULL || id == 0)
        return false;
    Process* p = pRec->m_pProcess;
    return p != NULL && p->field_8c == id;
}

// Sends an event with four empty parameters to a handle (the image builds the four zeroed
// boxed values inline at every call).
static inline void T0607_Send(Unk_BoxedValue* pRet, StringId32 msg, Unk_ProcessHandleRec* pRec, U32 id)
{
    Unk_BoxedValue a0, a1, a2, a3;
    a0.m_value = 0; a0.m_type = 0;
    a1.m_value = 0; a1.m_type = 0;
    a2.m_value = 0; a2.m_type = 0;
    a3.m_value = 0; a3.m_type = 0;
    sub_0a71ca0(pRet, NULL, 0, msg, pRec, id, &a0, &a1, &a2, &a3);
}

// The two managers [V 0x6147ab, second at +0x1d0]; unk/game-net.h declares the storage as U8[].
U8 g_15ffd10[2 * 0x1d0] __attribute__((aligned(16)));

// Cleared first by the static initialiser [V 0x6147b2]; written rip-relative, so internal.
// Role UNRESOLVED.
static uint32_t s_15ffd08;

// Record of the native player-teach-combo [V 0x61482a].
Unk_ScriptNativeRecord g_16000b0;

inline void* operator new(size_t, void* p) noexcept { return p; }

// @func 0x00613390
// Registered with __cxa_atexit for the two managers (argument NULL) and empty [V].
static void sub_0613390(void*)
{
}

// @func 0x006133a0 sym=_ZN11Unk_14c7a58C2Ev
Unk_14c7a58::Unk_14c7a58() : Unk_NdMessageManager()
{
    m_1c5 = 0;
    m_1c6 = 0;
}

// @func 0x006133d0 sym=_ZN11Unk_14c7a585vf_50EPK16Unk_NdMessageDefj
// Dismissed: for the definition whose +0x48 is 0xd11e5c06, sets byte +0x174 of g_15f5110 [V].
void Unk_14c7a58::vf_50(const Unk_NdMessageDef* pDef, uint32_t slot)
{
    (void)slot;
    if (pDef->m_48 == 0xd11e5c06)
        g_15f5110[0x174] = 1;
}

// @func 0x006133f0 sym=_ZN11Unk_14c7a585vf_58EPK16Unk_NdMessageDefj
// Hidden: a definition with flag 0x40000000 sets m_1c6 [V].
void Unk_14c7a58::vf_58(const Unk_NdMessageDef* pDef, uint32_t slot)
{
    (void)slot;
    if (pDef->m_flags & 0x40000000)
        m_1c6 = 1;
}

// @func 0x00613400 sym=_ZN11Unk_14c7a585vf_00EPvP13Unk_NdMessagef
// vf_00: draw one message.  The first part is the base's vf_00 (0x842e50) with three
// differences: the clock test comes before the sub_0bc8af0 test, definition flag 2 with message
// +0x3e also skips that test, and `time` is stored in the message's +0x34.  The start sound is
// not gated by the 0xafc2fd1c answer here (the base's is).  The text is drawn only when vf_48
// accepts; it is laid out from the HUD layout record LookupPointer(0x9353ed16): the text box is
// lerped between +0x660 and +0x690 by `time`, the offset between +0x600 and +0x608, and a backing
// quad (rectangle lerped between +0x620 / +0x640, colour (0, 0, 0, 0.5)) is drawn when
// sub_0af9d10 accepts +0x610.  Messages with definition flag 0x100000 use the text box at +0x284
// of the record [layout +0x78] +0x18 instead (when that record and the script pointer 0x0aaf85af
// exist), with offset (0, 0) and alpha `time`; two text ids prefix the name of a net player.
// Every exit after the slot-kind test sets m_99 (the base returns without it).
void Unk_14c7a58::vf_00(void* ctx, Unk_NdMessage* pMsg, float time)
{
    if (!pMsg)
        return;
    void* pOut60 = *(void**)((char*)&g_1524a70 + 0x60);
    if (!(*((const uint8_t*)pOut60 + 0x18) & 2))
        return;
    const Unk_NdMessageDef* def = pMsg->m_pDef;
    if (!def)
        return;
    if (sub_0841c50(this, def)->m_deltaTime == 0.0f)
        return;
    const uint32_t defFlags = def->m_flags;
    if (!(defFlags & 1) && !((defFlags & 2) && pMsg->m_3e) && sub_0bc8af0(0))
        return;
    const char* p98 = *(const char* const*)((const char*)&g_1524a70 + 0x98);
    if (*(const int32_t*)(p98 + 8) != 0 && !(pMsg->m_pDef->m_flags & 0x40))
        return;
    if (pMsg->m_3c) {
        if (m_9a)
            return;
        m_9a = 1;
    } else if (m_99) {
        return;
    }

    m_ac = (pMsg->m_pDef->m_flags >> 2) & 1;
    const bool accepted = sub_08436f0(this, pMsg);
    const bool ready = vf_48(pMsg);
    pMsg->m_34 = time;
    if (*((const uint8_t*)sub_0843ae0(this, def) + 0xe1) & 2)
        pMsg->m_10 = (uint64_t)(int64_t)sub_0841c50(this, def)->m_frame;

    bool started = (pMsg->m_flags >> 2) & 1;
    bool notifyOwner = false;
    Unk_BoxedValue quiet;
    T0607_Send(&quiet, 0x3760119c, pMsg->m_hOwner, pMsg->m_ownerId);
    const StringId32 id = def->m_id;
    if (id == 0xdcfb575f || id == 0x7746ecad || id == 0x2ff1f3c3 || id == 0xb23ce027 || id == 0xc0fb07f5) {
        Unk_BoxedValue r;
        T0607_Send(&r, 0x73ec8209, pMsg->m_hOwner, pMsg->m_ownerId);
        started = (uint8_t)r.m_value != 0;
        notifyOwner = true;
    }

    if (accepted) {
        StringId32 sound = (def->m_flags & 4) ? 0xd38744bd : 0x9f92a95e;
        bool show = true;
        if (T0607_HandleValid(pMsg->m_hOwner, pMsg->m_ownerId) && !ready) {
            Unk_BoxedValue r;
            T0607_Send(&r, 0xafc2fd1c, pMsg->m_hOwner, pMsg->m_ownerId);
            show = (uint8_t)r.m_value != 0;
            sound = pMsg->m_1c;
        }
        if (show && !(ready || m_9b == 0))
            T0607_VCALL(void, pOut60, 0x38, U32, float)(pOut60, sound, 1.0f);
        if (show && (pMsg->m_pDef->m_flags & 0x20000)) {
            m_1b8 = pMsg->m_ownerId;
            m_1b0 = (uint64_t)(uintptr_t)pMsg->m_hOwner;
        }
    }

    bool allowed = true;
    if (T0607_HandleValid(pMsg->m_hOwner, pMsg->m_ownerId)) {
        Unk_BoxedValue r;
        T0607_Send(&r, 0xe39a4540, pMsg->m_hOwner, pMsg->m_ownerId);
        allowed = (uint8_t)r.m_value != 0;
    }
    const bool quietAnswer = quiet.m_type != 0 && (uint8_t)quiet.m_value == 0;
    if (!quietAnswer && allowed && !started && !(pMsg->m_pDef->m_flags & 0x80)) {
        StringId32 sound = accepted ? 0x0e9a1ecc : 0xaa1fcee3;
        Unk_BoxedValue r;
        T0607_Send(&r, 0x42c86b3f, pMsg->m_hOwner, pMsg->m_ownerId);
        if (r.m_type != 0)
            sound = (StringId32)r.m_value;
        alignas(16) uint8_t info[0x220];   // sound-process spawn info (sfx-process.cpp), size as in the base
        sub_07033f0(info, sound, 0);
        sub_0a80bb0((Unk_ProcessSpawnInfo*)info, NULL);
        pMsg->m_flags |= 4;
        if (notifyOwner) {
            Unk_BoxedValue r2;
            T0607_Send(&r2, 0x55524f1a, pMsg->m_hOwner, pMsg->m_ownerId);
        }
    }

    if (sub_0843b10(this, def) && pMsg->m_18 == 0)
        goto done;
    if ((!m_b4 && !(pMsg->m_34 > 0.0f)) || !ready)
        goto done;
    {
        const char* text = sub_0be50f0(&g_1a89460, def->m_04);
        if (pMsg->m_18)
            text = sub_0be50f0(&g_1a89460, pMsg->m_18);
        const uint8_t* pLayout = (const uint8_t*)LookupPointer(0x9353ed16);
        Unk_NdHudTextBox box = sub_0af7a70((const Unk_NdHudTextBox*)(pLayout + 0x660),
                                           (const Unk_NdHudTextBox*)(pLayout + 0x690), time);
        const uint8_t* pAlt = NULL;
        if (pLayout) {
            const uint8_t* p78 = *(const uint8_t* const*)(pLayout + 0x78);
            if (p78)
                pAlt = *(const uint8_t* const*)(p78 + 0x18);
        }
        void* pScript = LookupPointerOrDefault(0x0aaf85af, NULL);
        if (pAlt && pScript && (pMsg->m_pDef->m_flags & 0x100000)) {
            memcpy(&box, pAlt + 0x284, sizeof(box));
            char buf[0x40];   // INFERRED size: the slot below the text box on the stack is 0x40 bytes
            if (def->m_04 == 0x480604da && sub_03ec900(g_15d5d40, pMsg->m_18)) {
                const char* name = (const char*)sub_03ec900(g_15d5d40, pMsg->m_18) + 0xe0;
                sprintf(buf, "%s %s", name, sub_0be50f0(&g_1a89460, 0xdd8bb2db));
                text = buf;
            } else if (def->m_04 == 0x27241598 && sub_03ec900(g_15d5d40, pMsg->m_18)) {
                const char* name = (const char*)sub_03ec900(g_15d5d40, pMsg->m_18) + 0xe0;
                sprintf(buf, "%s %s", name, sub_0be50f0(&g_1a89460, 0xcc04d05b));
                text = buf;
            }
            Unk_HudVec2 offset;
            offset.x = 0.0f;
            offset.y = 0.0f;
            // The text is passed as the format string (original behaviour) [V 0x613e71].
            sub_0af48c0(ctx == NULL, &box, &offset, time, text);
        } else {
            const Unk_HudVec2 a = *(const Unk_HudVec2*)(pLayout + 0x600);
            const Unk_HudVec2 b = *(const Unk_HudVec2*)(pLayout + 0x608);
            Unk_HudVec2 pos;
            pos.x = (1.0f - time) * a.x + time * b.x;
            pos.y = (1.0f - time) * a.y + time * b.y;
            Unk_HudQuadState state;
            state.m_batch = ctx;
            *(uint64_t*)state.pad_08 = 0;
            sub_0af8800(&state.m_textures, NULL, NULL, NULL, NULL);
            if (sub_0af9d10(&state, (void*)(pLayout + 0x610), NULL)) {
                Unk_HudRect rect = sub_0af7b40((const Unk_HudRect*)(pLayout + 0x620),
                                               (const Unk_HudRect*)(pLayout + 0x640), time);
                Unk_HudVec2 p0, p1;
                p0.x = rect.m_x + pos.x;
                p0.y = rect.m_y + pos.y;
                p1.x = rect.m_w + p0.x;
                p1.y = rect.m_h + p0.y;
                Unk_Vec4f shade = { { 0.0f, 0.0f, 0.0f, 0.5f } };
                Unk_Vec4f white = { { 1.0f, 1.0f, 1.0f, 1.0f } };
                Unk_HudQuad quad;
                sub_0af8000(&quad, &p0, &p1, &shade, &shade, &rect.m_uv0, &rect.m_uv1, &white);
                sub_0af9970(&state, &quad, 1.0f);
                sub_0af9ab0(&state, false);
            }
            // The text is passed as the format string (original behaviour) [V 0x613d4f].
            sub_0af48c0(ctx == NULL, &box, &pos, 1.0f, text);
        }
    }
done:
    m_99 = 1;
}

// @func 0x00613ea0 sym=_ZN11Unk_14c7a585vf_08EP13Unk_NdMessage
// vf_08: may the message be shown.  True without a definition; false while sub_04acea0(0) holds.
// Without a player: true unless definition flag 0x800000.  Definitions with flag 0x400000 (or
// flag 1 and dismiss button 0xd19c7696) need the player in state 0xf60bc7de and sub_0459b30.
// Flag 0x800000 then asks that the player's weapon (slot +0x718) has slot +0x6b8 < slot +0x6c0
// and that the inventory (+0x11c0) slot +0xa8 answers > 0 for the weapon's slot +0x6b0.
bool Unk_14c7a58::vf_08(Unk_NdMessage* pMsg)
{
    const Unk_NdMessageDef* def = pMsg->m_pDef;
    if (!def)
        return true;
    if (sub_04acea0(0))
        return false;
    Character* pPlayer = GetPlayer(0);
    const uint32_t flags = def->m_flags;
    if (!pPlayer)
        return !(flags & 0x800000);
    if (((flags & 1) && def->m_48 == 0xd19c7696) || (flags & 0x400000)) {
        if (sub_0a7f240(pPlayer) != 0xf60bc7de || !sub_0459b30(pPlayer))
            return false;
    }
    const bool noWeaponTest = !(def->m_flags & 0x800000);
    if (noWeaponTest || !pPlayer)   // second player test as in the image [V 0x613f30]
        return noWeaponTest;
    void* pWeapon = pPlayer->vf_718();
    if (!pWeapon)
        return false;
    const int32_t a = T0607_VCALL(int32_t, pWeapon, 0x6b8)(pWeapon);
    if (!(a < T0607_VCALL(int32_t, pWeapon, 0x6c0)(pWeapon)))
        return false;
    void* pInv = T0607_AT(void*, pPlayer, 0x11c0);
    int32_t (*fn)(void*, uint32_t) = T0607_VCALL(int32_t, pInv, 0xa8, uint32_t);
    return fn(pInv, T0607_VCALL(uint32_t, pWeapon, 0x6b0)(pWeapon)) > 0;
}

// @func 0x00613fb0 sym=_ZN11Unk_14c7a585vf_38EPb
// *pHideAll = sub_04acea0(0); while the base's m_b4 is clear, g_15f5110 +0x198 (8 bytes) and
// +0x1a0 (4 bytes) are cleared.  GetPlayer(0) is called first and its result unused [V].
void Unk_14c7a58::vf_38(bool* pHideAll)
{
    GetPlayer(0);
    *pHideAll = sub_04acea0(0);
    if (!m_b4)
    {
        *(uint64_t*)(g_15f5110 + 0x198) = 0;
        *(uint32_t*)(g_15f5110 + 0x1a0) = 0;
    }
}

// @func 0x00614000 sym=_ZN11Unk_14c7a585vf_40Ev
// vf_40: recompute the byte g_15f5110 +0x13a (and clear +0x139).  It is cleared unless m_9c (or,
// when 0, the context id of sub_0777300's state-script instance) is set and not 0x1be6c80c, the
// player exists and sub_04a4fb0 accepts.  Then: set when the HUD answers vf_40 for 0xd38744bd or
// 0x9f92a95e and sub_04a4f90 holds; cleared when there is no player or sub_04a4e70 fails; set when
// the process g_15f5110 +0x198 / +0x1a0 answers event 0x6a5be17f with a true value, or the
// state-script instance has flag 0x20.
void Unk_14c7a58::vf_40()
{
    Unk_GameHud* pHud = (Unk_GameHud*)g_15ff120;
    bool hud = true;
    if (!pHud->vf_40(0xd38744bd))
        hud = pHud->vf_40(0x9f92a95e);
    uint32_t value = m_9c;
    if (value == 0) {
        if (!sub_0777300(&g_1642b90))
            goto clear;
        value = sub_0769800(sub_0777300(&g_1642b90));
        if (value == 0)
            goto clear;
    }
    if (value == 0x1be6c80c || !GetPlayer(0))
        goto clear;
    {
        Locator loc = ((BoundFrame*)((U8*)GetPlayer(0) + 0xd0))->GetLocatorWs();
        Unk_Vec4 pos = loc.m_pos;
        Unk_04a4fb0Out out;
        if (!sub_04a4fb0(&out, &pos))
            goto clear;
        if (hud && sub_04a4f90(GetPlayer(0)))
            g_15f5110[0x13a] = 1;
        if (!GetPlayer(0) || !sub_04a4e70(GetPlayer(0)))
            g_15f5110[0x13a] = 0;
        Unk_ProcessHandleRec* pRec = *(Unk_ProcessHandleRec**)(g_15f5110 + 0x198);
        const U32 pid = *(const U32*)(g_15f5110 + 0x1a0);
        if (T0607_HandleValid(pRec, pid)) {
            Unk_BoxedValue r;
            T0607_Send(&r, 0x6a5be17f, pRec, pid);
            if (r.m_type != 0 && (uint8_t)r.m_value)
                g_15f5110[0x13a] = 1;
        }
        SsInstance* pInst = sub_0777300(&g_1642b90);
        if (pInst && (pInst->m_flags & 0x20))
            g_15f5110[0x13a] = 1;
        goto end;
    }
clear:
    g_15f5110[0x13a] = 0;
end:
    g_15f5110[0x139] = 0;
}

// @func 0x00614260 sym=_ZN11Unk_14c7a585vf_18EjP10BoundFrame
// vf_18: with a player, the stick of the player's joypad (+0x1cb0) is rotated by the inverse of
// the player's rotation (into the player's frame [I]) and each flag adds a test that fails the
// whole call: 0x1000 z < 0.8, 0x8000 z > -0.8, 0x2000 x > -0.8, 0x4000 x < 0.8.  Flag 0x10000000
// passes when the player's +0x1088 object answers slot +0x2f8, flag 0x10000 when sub_04fdc60
// accepts the manager's joypad.  Otherwise the base's stick tests decide; failing those, flag
// 0x8000000 passes while g_15f5110 +1 is set.
bool Unk_14c7a58::vf_18(uint32_t flags, BoundFrame* pTarget)
{
    Character* pPlayer = GetPlayer(0);
    if (pPlayer) {
        Unk_Vec4 stick = sub_07be3d0((Unk_PlayerJoypad*)((U8*)pPlayer + 0x1cb0), 0);
        Locator loc = ((BoundFrame*)((U8*)pPlayer + 0xd0))->GetLocatorWs();
        float dir[4];
        _mm_storeu_ps(dir, UnkQ_InvRotate(loc.m_rot.m, stick.m));
        if ((flags & 0x1000) && 0.8f > dir[2])
            return false;
        if ((flags & 0x8000) && dir[2] > -0.8f)
            return false;
        if ((flags & 0x2000) && dir[0] > -0.8f)
            return false;
        if ((flags & 0x4000) && 0.8f > dir[0])
            return false;
        if (flags & 0x10000000) {
            void* p = T0607_AT(void*, pPlayer, 0x1088);
            if (p && T0607_VCALL(bool, p, 0x2f8)(p))
                return true;
        }
        if ((flags & 0x10000) && sub_04fdc60((Unk_PlayerJoypad*)m_joypad))
            return true;
    }
    if (Unk_NdMessageManager::vf_18(flags, pTarget))
        return true;
    return g_15f5110[1] != 0 && ((flags >> 27) & 1);
}

// @func 0x006143e0 sym=_ZN11Unk_14c7a585vf_48EPK13Unk_NdMessage
// vf_48: as the base's vf_48 (0x843ef0) without its flag-0x20000 test: a live owner that answers
// event 0xe39a4540 is remembered in g_15f5110 +0x198 / +0x1a0 and gives m_b8 / m_bc / m_c0
// (raw answers to 0x012946e7, 0x688a7ac7, 0x0591da43).  True when m_9c is 0; otherwise the
// player's sub_04a4e70 decides (false without a player).
bool Unk_14c7a58::vf_48(const Unk_NdMessage* pMsg)
{
    if (!pMsg)
        return false;
    Character* pPlayer = GetPlayer(0);
    if (T0607_HandleValid(pMsg->m_hOwner, pMsg->m_ownerId)) {
        Unk_BoxedValue ret;
        T0607_Send(&ret, 0xe39a4540, pMsg->m_hOwner, pMsg->m_ownerId);
        if (!(uint8_t)ret.m_value)
            return false;
        *(U32*)(g_15f5110 + 0x1a0) = pMsg->m_ownerId;
        *(Unk_ProcessHandleRec**)(g_15f5110 + 0x198) = pMsg->m_hOwner;
        Unk_BoxedValue r;
        T0607_Send(&r, 0x012946e7, pMsg->m_hOwner, pMsg->m_ownerId);
        *(uint32_t*)&m_b8 = (uint32_t)r.m_value;
        T0607_Send(&r, 0x688a7ac7, pMsg->m_hOwner, pMsg->m_ownerId);
        *(uint32_t*)&m_bc = (uint32_t)r.m_value;
        T0607_Send(&r, 0x0591da43, pMsg->m_hOwner, pMsg->m_ownerId);
        *(uint32_t*)&m_c0 = (uint32_t)r.m_value;
    }
    if (m_9c == 0)
        return true;
    if (!pPlayer)
        return false;
    return sub_04a4e70(pPlayer);
}

// @func 0x00614720 sym=_ZN11Unk_14c7a585vf_10Ev
// True when the float at +0x1180 of the object at g_15ff120 +0x568 is not 0 [V].
bool Unk_14c7a58::vf_10()
{
    const uint8_t* p = *(uint8_t* const*)(g_15ff120 + 0x568);
    return *(const float*)(p + 0x1180) != 0.0f;
}

// @func 0x00614750
// $script::player-teach-combo: when the int at +0x2ec4 of *g_156a488 is set, sets m_1c5 of the
// first manager; returns 0 [V].
static Unk_ScriptValue sub_0614750(int argc, Unk_ScriptValue* argv, const void* self)
{
    (void)argc;
    (void)argv;
    (void)self;
    if (*(const int32_t*)((const uint8_t*)g_156a488 + 0x2ec4) != 0)
        ((Unk_14c7a58*)g_15ffd10)->m_1c5 = 1;
    return Unk_SV(0);
}

// @func 0x00614780 sym=_ZN20Unk_NdMessageManager5vf_28EPvP13Unk_NdMessage
// Empty base slot [V].
void Unk_NdMessageManager::vf_28(void* ctx, Unk_NdMessage* pMsg)
{
    (void)ctx;
    (void)pMsg;
}

// @func 0x00614790 sym=_ZN20Unk_NdMessageManager5vf_30EPvP13Unk_NdMessage
// Empty base slot [V].
void Unk_NdMessageManager::vf_30(void* ctx, Unk_NdMessage* pMsg)
{
    (void)ctx;
    (void)pMsg;
}

// @func 0x006147a0 sym=_GLOBAL__sub_I_tu_0607.cpp
// Static initialiser (init_array entry 0x1554c98): clears s_15ffd08, constructs both managers,
// registers the empty sub_0613390 with __cxa_atexit and registers the native.  INFERRED: the
// original defines the managers as objects; the placement form keeps game-net.h's U8[].
static struct Unk_T0607Init
{
    Unk_T0607Init()
    {
        s_15ffd08 = 0;
        new (g_15ffd10) Unk_14c7a58;
        new (g_15ffd10 + 0x1d0) Unk_14c7a58;
        __cxa_atexit(sub_0613390, NULL, g_1520448);
        RECON_REGISTER_NATIVE(g_16000b0, "player-teach-combo", sub_0614750);
    }
} s_init0607;
