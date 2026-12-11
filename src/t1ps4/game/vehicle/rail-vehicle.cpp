// t1ps4/src/game/vehicle/rail-vehicle.cpp (TU 638, 0x659f60..0x65e65b, 71 functions; the small
// ones reconstructed here).
// Path: assert file string 'c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/vehicle/
// rail-vehicle.cpp' (GetVehicleClass, OnIgcBind, OnIgcUnbind, DebugDraw).
// Reconstruction by o55-gveh-1.
//
// What it is: RailVehicle (unk/game-vehicle.h), an NdSimpleObject that drives along a spline
// with a VehicleSplineTracker (+0x470, vehicle-spline-tracker.cpp) and keeps to the ground with a
// HugGroundController (+0x7a0, hug-ground-controller.cpp) created from its DC vehicle class
// (spawner property 0x3e76fedd, default 0x39bad0f3).  Script natives rail-get-spline,
// rail-set-spline-distance, rail-set-speed-mps, rail-enable-ground-hug and
// rail-use-fixed-apref-in-igc drive it; in-game cutscenes bind / unbind it (m_igcBindCount).
//
// Not reconstructed (claims released): Init 0x65a1c0, 0x65aaf0, 0x65ac80, 0x65ace0, 0x65af00,
// vf_5d8 0x65aff0, 0x65b340, 0x65b3f0, vf_78 0x65b780, vf_158 0x65bd30, vf_458 0x65be40,
// 0x65bfa0, 0x65c350, 0x65c3f0, 0x65ca70, vf_340 0x65ce30, 0x65d2a0, 0x65d2d0, vf_a0 0x65d4a0,
// vf_348 0x65d510, 0x65d550, vf_350 0x65daf0, 0x65db00, 0x65db20, 0x65db50, vf_128 0x65dbf0,
// DebugDraw 0x65dc00, the five script natives 0x65df30..0x65e340, Active::Enter 0x65e470,
// Active::Update 0x65e4a0 and the static initialiser 0x65e4c0.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"        // Process, Unk_TypeRecordIsA, Unk_SpawnInfo_14ed1f0
#include "unk/ndlib-util.h"     // Unk_TypeRecord, sub_0bedd70
#include "unk/level.h"          // EntitySpawner, Unk_EntityDbTable, sub_079ea80, sub_079eba0
#include "unk/script.h"         // LookupPointer
#include "unk/game-object.h"    // NdSimpleObject, Unk_StateRecord, sub_0a802a0
#include "unk/game-vehicle.h"

void* operator new(size_t size);
inline void* operator new(size_t, void* p) noexcept { return p; }

#define RAIL_VEHICLE_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/vehicle/rail-vehicle.cpp"

Unk_TypeRecord  g_1600ee8;          // type record "RailVehicle" (registered by 0x65e4c0, not reconstructed)
Unk_StateRecord g_1600f78;          // RailVehicle "Active"
U8    g_15203ac = 1;                // [V] .data initial value
float g_15203b0 = 0.5f;             // [V] .data initial value

// 'IsFinite' test as compiled: exponent not all ones.
static inline bool IsFinite(float f)
{
    uint32_t bits;
    __builtin_memcpy(&bits, &f, sizeof(bits));
    return (bits & 0x7f800000) != 0x7f800000;
}
static inline float MaxF(float a, float b) { return a > b ? a : b; }
static inline float MinF(float a, float b) { return a < b ? a : b; }

// @func 0x00659f60 sym=_ZL19RailVehicle_FactoryPvS_
// Name: DB 'RailVehicle::$TypeFactory' [string-evidence: type record].
__attribute__((used)) static void* RailVehicle_Factory(void* a, void* b)
{
    (void)a;
    if (b == NULL)
        b = operator new(sizeof(RailVehicle));
    return new (b) RailVehicle();
}

// @func 0x0065a030
RailVehicle* sub_065a030(Process* p)
{
    if (p == NULL)
        return NULL;
    return Unk_TypeRecordIsA(p->field_38, &g_1600ee8) ? (RailVehicle*)p : NULL;
}

// @func 0x0065a070
const RailVehicle* sub_065a070(const Process* p)
{
    if (p == NULL)
        return NULL;
    return Unk_TypeRecordIsA(p->field_38, &g_1600ee8) ? (const RailVehicle*)p : NULL;
}

// @func 0x0065a0b0 sym=_ZN11RailVehicleC2Ev
RailVehicle::RailVehicle()
{
    field_7a8.m_ptr = NULL;
    field_7a8.m_loadCount = -1;
    field_7a8.m_id = 0;
    field_7a8.m_pInfo = NULL;
    field_7d4 = 0;
    field_7e0 = 0;
    field_808 = 0;
    field_830 = 0;
    field_834 = 0;
    field_838 = 0;
}

// @func 0x0065a170 sym=_ZN11RailVehicleD1Ev
// @func 0x0065a190 sym=_ZN11RailVehicleD0Ev
RailVehicle::~RailVehicle()
{
}

// @func 0x0065a9b0
// Vehicle class id: spawner property 0x3e76fedd, default 0x39bad0f3 (inlined in Init).
StringId32 RailVehicle::sub_065a9b0(const Unk_SpawnInfo_14ed1f0* pInfo)
{
    StringId32 def = 0x39bad0f3;
    const Unk_EntityDbValue* v = sub_079ea80(((const EntitySpawner*)pInfo->field_58)->m_pProps, 0x3e76fedd);
    return v ? sub_079eba0(v, &def) : 0x39bad0f3;
}

// @func 0x0065aa00
const Unk_DcRailVehicleClass* RailVehicle::GetVehicleClass()
{
    // vf_138 returns the entity spawner (NdLocatableObject +0x130); its name is at +0x20.
    RECON_ASSERTF(m_dcVehicleClassStructId != 0, "m_dcVehicleClassStructId != INVALID_STRING_ID",
                  RAIL_VEHICLE_FILE, "GetVehicleClass", 0x2d7, "No vehicle class set for Rail Vehicle: '%s'",
                  ((EntitySpawner*)vf_138())->m_name);
    if (m_pDcVehicleClass == NULL) {
        m_pDcVehicleClass = (const Unk_DcRailVehicleClass*)LookupPointer(m_dcVehicleClassStructId);
        RECON_ASSERT(m_pDcVehicleClass, "m_pDcVehicleClass && \"Unable to find rail vehicle class!\"",
                     RAIL_VEHICLE_FILE, "GetVehicleClass", 0x2dc);
    }
    return m_pDcVehicleClass;
}

// @func 0x0065b0a0
void RailVehicle::vf_10(I64 delta, uintptr_t lo, uintptr_t hi)
{
    char* q = (char*)field_828;
    if (q < (char*)hi && q >= (char*)lo && q)
        field_828 = q + delta;
    if (field_7a0) {
        field_7a0->vf_00(delta, lo, hi);
        q = (char*)field_7a0;
        if (q < (char*)hi && q >= (char*)lo && q)
            field_7a0 = (HugGroundController*)(q + delta);
    }
    field_470.sub_0665dc0(delta, lo, hi);
    NdSimpleObject::vf_10(delta, lo, hi);
}

// @func 0x0065b140
void RailVehicle::sub_065b140(bool b)
{
    m_bit3 = b;
}

// @func 0x0065b160
bool RailVehicle::sub_065b160() const
{
    return m_bit3;
}

// @func 0x0065b170
void RailVehicle::sub_065b170(bool b)
{
    m_bit6 = !b;
}

// @func 0x0065b1a0
bool RailVehicle::sub_065b1a0() const
{
    return !m_bit6;
}

// @func 0x0065b1b0
const Unk_CatmullRom* RailVehicle::sub_065b1b0() const
{
    return field_470.sub_0666370();
}

// @func 0x0065b1c0
// Target speed: |speed| clamped to the class bounds, with the sign of speed (> 0 forwards).
void RailVehicle::sub_065b1c0(float speed)
{
    if (!IsFinite(speed)) {
        sub_0bedd70("rail-set-speed: target speed not finite - did you pass integers instead of floats?");
        speed = 0.0f;
    }
    const float s = MaxF(__builtin_fabsf(speed), GetVehicleClass()->field_b0);
    field_7c8 = MinF(s, GetVehicleClass()->field_b4) * (speed > 0.0f ? 1.0f : -1.0f);
}

// @func 0x0065b260
float RailVehicle::sub_065b260()
{
    return GetVehicleClass()->field_b0;
}

// @func 0x0065b280
float RailVehicle::sub_065b280()
{
    return GetVehicleClass()->field_b4;
}

// @func 0x0065b2a0
// As sub_065b1c0, and the current speed jumps to it.
void RailVehicle::sub_065b2a0(float speed)
{
    if (!IsFinite(speed)) {
        sub_0bedd70("rail-set-speed: speed not finite - did you pass integers instead of floats?");
        speed = 0.0f;
    }
    const float s = MaxF(__builtin_fabsf(speed), GetVehicleClass()->field_b0);
    const float v = MinF(s, GetVehicleClass()->field_b4) * (speed > 0.0f ? 1.0f : -1.0f);
    field_7c8 = v;
    field_7cc = v;
}

// @func 0x0065b5d0
void RailVehicle::sub_065b5d0(bool b)
{
    if (field_7a0)
        field_7a0->field_75d = !b;
}

// @func 0x0065b5f0
bool RailVehicle::sub_065b5f0() const
{
    const HugGroundController* p = field_7a0;
    if (p == NULL || p->field_75d)
        return false;
    return g_15203ac || m_igcBindCount <= 0;
}

// @func 0x0065b630
bool RailVehicle::sub_065b630() const
{
    return m_igcBindCount > 0;
}

// @func 0x0065b640
void RailVehicle::sub_065b640(bool b)
{
    m_bit7 = !b;
}

// @func 0x0065b670
bool RailVehicle::sub_065b670() const
{
    return !m_bit7;
}

// @func 0x0065b680
void RailVehicle::OnIgcBind()
{
    RECON_ASSERT(m_igcBindCount >= 0, "m_igcBindCount >= 0", RAIL_VEHICLE_FILE, "OnIgcBind", 0x1d7);
    ++m_igcBindCount;
    field_7ec = -1;
}

// @func 0x0065b6f0
void RailVehicle::OnIgcUnbind()
{
    RECON_ASSERT(m_igcBindCount >= 0, "m_igcBindCount >= 0", RAIL_VEHICLE_FILE, "OnIgcUnbind", 0x1e2);
    if (m_igcBindCount > 0) {
        if (--m_igcBindCount == 0) {
            m_bit5 = 1;
            m_bit9 = 1;
            field_7f0 = 0;
            field_7e8 = g_15203b0 + 0.1f;
        }
    }
}

// @func 0x0065bd20
// UNRESOLVED: returns 0; no callers and no table references.
U32 RailVehicle::sub_065bd20()
{
    return 0;
}

// @func 0x0065bf20
// With vf_688: past (length - 1); otherwise before 1 m.  Vehicle-point distance (mode 2).
bool RailVehicle::vf_680()
{
    if (field_470.sub_0666370() == NULL)
        return false;
    const bool b = vf_688();
    const float d = field_470.sub_0666400(2);
    if (b)
        return d > field_470.sub_06663c0() + -1.0f;
    return 1.0f > d;
}

// @func 0x0065def0
// Name: DB 'RailVehicle::Active::$StateFactory' [string-evidence: state record].
Unk_ProcessStateObj* RailVehicle::Active::StateFactory(const Unk_StateRecord* pRecord, void* pMem)
{
    (void)pMem;
    Active* s = new Active;
    s->m_pRecord = pRecord;
    return s;
}

// @func 0x0065df20
void RailVehicle::vf_58()
{
    sub_0a802a0(this, &g_1600f78);
}

// @func 0x0065e410
void RailVehicle::vf_70()
{
    vf_58();
}

// @func 0x0065e420
bool RailVehicle::vf_688()
{
    return field_840 & 1;
}

// @func 0x0065e430
bool RailVehicle::vf_690()
{
    return m_bit1;
}

// @func 0x0065e440 sym=_ZN11RailVehicle6ActiveD1Ev
// @func 0x0065e450 sym=_ZN11RailVehicle6ActiveD0Ev
RailVehicle::Active::~Active()
{
}

// @func 0x0065e490
void RailVehicle::Active::Exit()
{
}
