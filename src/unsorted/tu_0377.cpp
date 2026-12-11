// Reconstruction of TU 377 (0x303490..0x3039e8, 12 functions): an object that spawns a weapon
// process, points the fixed camera of screen 0 at it and turns it about the Y axis.
// No source-path string; the TU sits between the pathless TU 376 and TU 378, after
// game/menu/menutreasurescene.cpp (TU 375) and before game/menu/control-clip.cpp (TU 379), so it is
// most likely a t1ps4 game/menu TU of unknown name.
// Reconstruction by o55-ghud-2.
//
// Nothing in the image calls or references 10 of the 12 functions (no direct calls, no relative
// or RELATIVE-relocated pointers to them); only sub_0303490 is reached, by tail calls from
// sub_03036f0 and sub_03039a0.  Their roles are therefore UNRESOLVED and the object they share
// (Unk_WeaponViewer below) is known only from these functions.
#include <stddef.h>
#include <stdint.h>
#include <math.h>
#include <x86intrin.h>

#include "unk/bound-frame.h"   // Locator, UnkQ_Rotate
#include "unk/camera.h"        // GetPtr, sub_0748060, sub_0749c20, Unk_CameraStartInfo, g_162d1a0
#include "unk/game-object.h"   // NdLocatableObject, g_115ae20
#include "unk/game-weapon.h"   // Unk_WeaponSpawnData, sub_06be8f0, sub_06c2310, sub_067d220
#include "unk/ndlib-io.h"      // g_1520720
#include "unk/process.h"       // Process, Unk_ProcessFromHandle, sub_0a7f5c0
#include "unk/render.h"        // Unk_Vec4f, UnkR_Store
#include "unk/simd-vec.h"      // Unk_Vec4, sub_0c6e0b0

// File-local overlay: no other TU touches this object (see above).  Fields at the offsets the
// TU's code touches; name and roles [I].
struct Unk_WeaponViewer
{
    int32_t               m_state;     // +0x00 [V] 0 after init; 1, 5 and 4 stored; 2 and 3 tested
    uint8_t               pad_04[0xc];
    Unk_Vec4f             m_10[4];     // +0x10 [V] identity rows (sub_03036f0)
    uint8_t               pad_50[0x1420];
    float                 m_1470;      // +0x1470 [V] 1.0
    uint8_t               pad_1474[4];
    float                 m_1478;      // +0x1478 [V] 1.0 (stored with +0x147c as one qword)
    float                 m_147c;      // +0x147c [V] 0
    float                 m_1480;      // +0x1480 [V] Y rotation of the weapon, degrees [I]
    uint8_t               pad_1484[4];
    Unk_ProcessHandleRec* m_hWeaponRec; // +0x1488 [V] handle of the spawned weapon process
    uint32_t              m_hWeaponId;  // +0x1490 [V]
    uint8_t               pad_1494[0x14];
    int32_t               m_14a8;      // +0x14a8 [V] set with state 1 (sub_03038b0)
    uint8_t               pad_14ac[0x40];
    uint32_t              m_14ec;      // +0x14ec [V] spawn data +0x78 (weapon id [I])

    void sub_0303490();
    void sub_03036f0();
    void sub_0303750();
    void sub_0303760();
    void sub_0303890();
    void sub_03038b0(int32_t v);
    void sub_03038c0();
    void sub_03038d0(int32_t unused, uint8_t v);
    void sub_0303970();
    bool sub_0303980() const;
    bool sub_0303990() const;
    void sub_03039a0();
};

// @func 0x00303490
// While screen 0 has a camera manager, requests the fixed camera (g_162d1a0, blend {0, 2}) at
// (0, 0, 1.5) facing -Z.  Then, when the weapon process is alive, sets its world rotation to
// m_1480 degrees about Y and its world position to that rotation applied to the zero vector.
void Unk_WeaponViewer::sub_0303490()
{
    if (GetPtr(0) != NULL)
    {
        Unk_Vec4 dir(_mm_setr_ps(0.0f, 0.0f, -1.0f, 0.0f));
        Unk_Vec4 rot = sub_0c6e0b0(dir);
        Unk_CameraStartInfo info;
        info.m_kind = 0x50000000;
        info.m_spawnerId = 0xf8359c88;
        info.m_dcSettingsId = 0;
        info.m_fov = 65.0f;
        info.field_10 = 1.0f;
        info.field_14 = -1.0f;
        info.field_18 = false;
        info.field_19 = false;
        info.m_loc = Locator(_mm_setr_ps(0.0f, 0.0f, 1.5f, 0.0f), rot.m);
        info.m_hTarget.m_pRec = NULL;
        info.m_hTarget.m_id = 0;
        info.field_50 = true;
        Unk_CameraManager* pMgr = sub_0748060(0);
        const Unk_CameraConfig* pConfig = &g_162d1a0;
        Unk_CameraBlend blend;
        blend.m_time.m_value = 0;
        blend.m_curve = 2;
        sub_0749c20(pMgr, &pConfig, &blend, &info);
    }

    Process* p = Unk_ProcessFromHandle(m_hWeaponRec, m_hWeaponId);
    if (p != NULL)
    {
        NdLocatableObject* pObj = static_cast<NdLocatableObject*>(p);
        float half = m_1480 * 0.017453292f * 0.5f;
        float s = sinf(half);
        float c = cosf(half);
        Unk_Vec4 q(_mm_setr_ps(0.0f, s, 0.0f, c));
        pObj->sub_07cded0(q);
        Unk_Vec4 pos(UnkQ_Rotate(q.m, _mm_setzero_ps()));
        pObj->sub_07cde20(pos);
    }
}

// @func 0x003036f0
// Init: state 0, identity rows, then sub_0303490.
void Unk_WeaponViewer::sub_03036f0()
{
    m_state = 0;
    m_1470 = 1.0f;
    UnkR_Store(m_10[0], _mm_setr_ps(1.0f, 0.0f, 0.0f, 0.0f));
    UnkR_Store(m_10[1], _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f));
    UnkR_Store(m_10[2], _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
    UnkR_Store(m_10[3], _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
    m_1480 = 0.0f;
    m_1478 = 1.0f;
    m_147c = 0.0f;
    sub_0303490();
}

// @func 0x00303750
void Unk_WeaponViewer::sub_0303750()
{
}

// @func 0x00303760
// Kills the previous weapon process if it is alive, spawns a new one from m_14ec and keeps its
// handle (NULL / 0 when the spawn fails).
void Unk_WeaponViewer::sub_0303760()
{
    if (m_hWeaponRec != NULL && m_hWeaponId != 0 && m_hWeaponRec->m_pProcess != NULL &&
        m_hWeaponRec->m_pProcess->field_8c == m_hWeaponId)
        sub_0a7f5c0(m_hWeaponRec, m_hWeaponId);

    Unk_WeaponSpawnData data;
    data.m_00.m[0] = 0.0f; data.m_00.m[1] = 0.0f; data.m_00.m[2] = 0.0f; data.m_00.m[3] = 0.0f;
    data.m_10.m[0] = 0.0f; data.m_10.m[1] = 0.0f; data.m_10.m[2] = 0.0f; data.m_10.m[3] = 1.0f;
    data.m_20.m[0] = 0.0f; data.m_20.m[1] = 0.0f; data.m_20.m[2] = 0.0f; data.m_20.m[3] = 0.0f;
    data.m_30.m[0] = 0.0f; data.m_30.m[1] = 0.0f; data.m_30.m[2] = 0.0f; data.m_30.m[3] = 1.0f;
    data.m_40 = 0;
    data.m_48 = 0;
    data.m_50 = 0;
    data.m_58 = 0;
    data.m_5c = 0x19d64d2a;
    data.m_60 = 0;
    data.m_64 = 0;
    data.m_65 = g_115ae20;
    data.m_68 = 0;
    data.m_70 = 0;
    data.m_74 = 0;
    data.m_78 = m_14ec;
    data.m_7c = -1;
    data.m_80 = 0;
    data.m_88 = 0;
    data.m_8c = 0;
    data.m_90.m[0] = 0.0f; data.m_90.m[1] = 0.0f; data.m_90.m[2] = 0.0f; data.m_90.m[3] = 0.0f;
    data.m_a0 = 0;
    data.m_a2 = 0xff;
    data.m_a4[0] = 0xffffffff;
    data.m_a4[1] = 0xffffffff;
    data.m_a4[2] = 0;
    data.m_a4[3] = 0;
    data.m_b4 = 0;

    Process* p = sub_06be8f0(&data);
    Unk_ProcessHandleRec* rec = NULL;
    uint32_t id = 0;
    if (p != NULL)
    {
        rec = p->m_pHandle;
        id = p->field_8c;
    }
    m_hWeaponRec = rec;
    m_hWeaponId = id;
}

// @func 0x00303890
void Unk_WeaponViewer::sub_0303890()
{
    sub_0a7f5c0(m_hWeaponRec, m_hWeaponId);
}

// @func 0x003038b0
void Unk_WeaponViewer::sub_03038b0(int32_t v)
{
    m_14a8 = v;
    m_state = 1;
}

// @func 0x003038c0
void Unk_WeaponViewer::sub_03038c0()
{
    m_state = 5;
}

// @func 0x003038d0
// UNRESOLVED: the second argument (esi) is never read; only the third (dl) is used.
void Unk_WeaponViewer::sub_03038d0(int32_t unused, uint8_t v)
{
    (void)unused;
    Process* p = Unk_ProcessFromHandle(m_hWeaponRec, m_hWeaponId);
    if (p != NULL)
    {
        sub_06c2310(p, v);
        sub_067d220(p);
    }
}

// @func 0x00303970
void Unk_WeaponViewer::sub_0303970()
{
}

// @func 0x00303980
bool Unk_WeaponViewer::sub_0303980() const
{
    return m_state != 0;
}

// @func 0x00303990
bool Unk_WeaponViewer::sub_0303990() const
{
    return m_state == 2;
}

// @func 0x003039a0
// When g_1520720 slot +0x38 is true, state 2 or 3 becomes 4; otherwise, in any state but 0, the
// camera / weapon update sub_0303490 runs.
void Unk_WeaponViewer::sub_03039a0()
{
    if (g_1520720->vtbl->slot_38(g_1520720))
    {
        if (m_state == 2 || m_state == 3)
            m_state = 4;
    }
    else if (m_state != 0)
    {
        sub_0303490();
    }
}
