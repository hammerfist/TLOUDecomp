// t1ps4/src/game/character-util.cpp (TU 30, 0x36790..0x38265, 10 functions; 6 here).
// Reconstruction by o55-gply-3.  Path from the assert __FILE__ string in CountCustomAttachPoints.
//
// Character helpers: custom attach points from a spec array (joint name + offset locator given
// as position and Euler angles in degrees), a melee / camera test (sub_0037b70) and small leaf
// functions.
//
// Names with evidence: CountCustomAttachPoints, AddCustomAttachPoints (__FUNCTION__ of their
// asserts, expressions 'pObj' and 'pSpecArray').
//
// Not reconstructed (left for a later batch): 0x367a0 (2705 bytes), 0x37250 (844 bytes, blood
// mask / particle effects over a polymorphic list), 0x375a0 (744 bytes, six 0x190-byte records
// passed to 0x7bef60), 0x37ca0 (1477 bytes).
#include <stddef.h>
#include <stdint.h>
#include <xmmintrin.h>

#include "unk/assert.h"
#include "unk/simd-vec.h"
#include "unk/process.h"         // Process, Unk_BoxedValue, sub_0a71ca0
#include "unk/bound-frame.h"     // Locator
#include "unk/ndlib-util.h"      // sub_0becb40, sub_0becf20
#include "unk/game-object.h"     // Character, sub_07be6b0, Unk_CustomAttachSpecArray, sub_0927c10
#include "unk/gamelib-script.h"  // sub_07e00e0, sub_07e05f0
#include "unk/anim-layer.h"      // Unk_AttachPointSpec, Unk_AttachSystem, sub_0a05200
#include "unk/mat33.h"           // sub_0c73ab0
#include "unk/camera.h"          // sub_028c6b0
#include "unk/game-ai.h"         // GetPlayer
#include "unk/game-player.h"     // sub_05d51c0, sub_05d51e0

#define CHARACTER_UTIL_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/character-util.cpp"

// @func 0x00036790
// No callers or table references found; role UNRESOLVED.
void sub_0036790(U8* p)
{
    *p = 0;
}

// @func 0x00037240
// Releases a cast job (referenced from 0x367a0 and from the table slot 0x14e8698).
void sub_0037240(Unk_CastJob* job)
{
    sub_0927c10(job);
}

// @func 0x00037890
// Empty; its 27 callers pass arguments (debug output compiled out [I]).
void sub_0037890(...)
{
}

static const StringId32 kNoJoint = 0xa7cd2ff2;   // UNRESOLVED name of the id

// @func 0x000378a0
// Number of specs whose joint exists on pObj (or that have no joint).
U32 CountCustomAttachPoints(Process* pObj, const Unk_CustomAttachSpecArray* pSpecArray)
{
    RECON_ASSERT(pObj, "pObj", CHARACTER_UTIL_FILE, "CountCustomAttachPoints", 0x1f1);
    RECON_ASSERT(pSpecArray, "pSpecArray", CHARACTER_UTIL_FILE, "CountCustomAttachPoints", 0x1f2);
    U32 count = 0;
    for (U32 i = 0; i < pSpecArray->m_count; i++) {
        const StringId32 jointId = pSpecArray->m_pSpecs[i].m_jointId;
        I32 jointIndex = -1;
        if (jointId != kNoJoint)
            jointIndex = sub_07e00e0(pObj, jointId);
        count += (jointId == kNoJoint || jointIndex != -1);
    }
    return count;
}

// @func 0x000379a0
// Adds one attach point per spec to pObj's attach system; specs naming a missing joint are
// skipped.  The position and angle vectors carry the y value in lane 3, as built in the image.
void AddCustomAttachPoints(Process* pObj, const Unk_CustomAttachSpecArray* pSpecArray)
{
    RECON_ASSERT(pObj, "pObj", CHARACTER_UTIL_FILE, "AddCustomAttachPoints", 0x206);
    RECON_ASSERT(pSpecArray, "pSpecArray", CHARACTER_UTIL_FILE, "AddCustomAttachPoints", 0x207);
    Unk_AttachSystem* pSys = (Unk_AttachSystem*)sub_07e05f0(pObj);
    for (U32 i = 0; i < pSpecArray->m_count; i++) {
        const Unk_CustomAttachSpec& spec = pSpecArray->m_pSpecs[i];
        I32 jointIndex = -1;
        if (spec.m_jointId != kNoJoint) {
            jointIndex = sub_07e00e0(pObj, spec.m_jointId);
            if (jointIndex == -1)
                continue;
        }
        const __m128 pos = _mm_setr_ps(spec.m_pos[0], spec.m_pos[1], spec.m_pos[2], spec.m_pos[1]);
        const float kDegToRad = 0.017453292f;   // 0x108d854
        const float ay = kDegToRad * spec.m_angles[1];
        const Unk_Vec4 angles(_mm_setr_ps(kDegToRad * spec.m_angles[0], ay, kDegToRad * spec.m_angles[2], ay));
        const Unk_Vec4 rot = sub_0c73ab0(angles, 0);
        const Locator loc(pos, rot.m);
        Unk_AttachPointSpec point(spec.m_id, jointIndex, loc);
        sub_0a05200(pSys, &point);
    }
}

// @func 0x00037b70
// False when the process sub_028c6b0(0) answers message 0xf29e6405 (parameter: pObj, boxed
// type 9) with a false value, or when pObj is a Character whose slot-0x7f8 object (melee action
// [I]) has the player as either of its two participants; true otherwise.  Callers 0x37ca0,
// 0xf3f50.
bool sub_0037b70(Process* pObj)
{
    Process* pTarget = sub_028c6b0(0);
    if (pTarget) {
        Unk_ProcessHandleRec* targetRec = pTarget->m_pHandle;
        U32 targetId = pTarget->field_8c;
        Unk_BoxedValue p0, p1, p2, p3, ret;
        p0.m_type = 9;
        sub_0becb40((void**)&p0.m_value, pObj);
        p1.m_type = 0;
        p2.m_type = 0;
        p3.m_type = 0;
        p1.m_value = 0;
        p2.m_value = 0;
        p3.m_value = 0;
        sub_0a71ca0(&ret, NULL, 0, 0xf29e6405, targetRec, targetId, &p0, &p1, &p2, &p3);
        if (ret.m_type != 0 && !sub_0becf20(Unk_AsBoxed(&ret), false))
            return false;
    }
    Character* pChar = (Character*)sub_07be6b0(pObj);
    if (pChar) {
        void* pAction = (void*)pChar->vf_7f8();
        if (pAction) {
            if (sub_05d51c0(pAction) == GetPlayer(0))
                return false;
            if (sub_05d51e0(pAction) == GetPlayer(0))
                return false;
        }
    }
    return true;
}
