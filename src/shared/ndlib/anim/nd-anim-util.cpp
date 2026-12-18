// shared/src/ndlib/anim/nd-anim-util.cpp (TU 1095, 0x9dbcd0..0x9dff55, 56 functions; see the
// markers for the ones reconstructed here).  Reconstruction by o55-ndanim-11.  Path from the
// unique source-path string of the TU.
//
// Animation utilities: blend curves, the anim-clip duration / phase conversions, channel
// evaluation at a phase (scale/rotation/translation or a locator), the align locator of an
// animation relative to an apReference (sub_09dc800), a global animation time offset that
// decays towards 0 (g_17255a0 / g_17255a4), and two blender classes walked over a state layer
// by template code emitted in other objects (vt_14eb030 float weight, vt_14eb068 joint).
//
// Reconstructed by pending5: sub_09dc150 (phase search over the clip
// frames), sub_09dcfd0, sub_09dd4e0, sub_09dd7e0, AnimateJoints 0x9ddda0, sub_09de240,
// ValidateJointCache 0x9de680, sub_09df180 (anim command list walk),
// sub_09df2b0 / sub_09df4a0, sub_09df520, sub_09df6d0, sub_09dfb20, sub_09dfcd0.
// 0x9dbcd0 / 0x9dbd90 are the TU's copies of the static helpers.
#include <stddef.h>
#include <stdint.h>
#include <math.h>
#include <string.h>
#include <immintrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/simd-vec.h"      // Unk_Vec4, UnkV_*
#include "unk/bound-frame.h"   // Locator, UnkQ_*
#include "unk/memory.h"        // Unk_SpinLock
#include "unk/script.h"        // LookupPointerOrDefault
#include "unk/startup.h"       // g_1524d10
#include "unk/anim-layer.h"

static_assert(sizeof(Unk_14eb030) == 0x18, "layout");
static_assert(offsetof(Unk_14eb068, m_sqt) == 0x10, "layout");
static_assert(offsetof(Unk_14eb068, m_40) == 0x40, "layout");

// The frame clock at g_1524d10 +0xb8 (set by sub_09dc4f0): int frame count [I] at +0x10, frame
// delta [I] at +0x18.  g_1524d10 +0x4c: a float time scale [I].  Offsets [V 0x9dc4ae, 0x9dc4d2,
// 0x9dc4d7].
static inline const uint8_t* AnimUtil_Clock() { return *(const uint8_t* const*)(g_1524d10 + 0xb8); }
static inline float AnimUtil_ClockDelta() { return *(const float*)(AnimUtil_Clock() + 0x18); }

// The skeleton id of an anim control: +0x214 of its member at +0x58 (sub_09f9650).
static inline uint32_t AnimUtil_SkelId(void* pAnimControl)
{
    return *(const uint32_t*)((const char*)sub_09f9650(pAnimControl) + 0x214);
}

static inline float AnimUtil_Clamp01(float x)
{
    return !(x <= 1.0f) ? 1.0f : (0.0f <= x ? x : 0.0f);
}

// @func 0x009dbcd0 sym=_ZL11sub_09dbcd0PcmPKcz
// @func 0x009dbd90 sym=_ZL11sub_09dbd90PKcibS0_z
ND_TU_STATIC_HELPERS(sub_09dbcd0, sub_09dbd90)

// Blend curve `type` at t, clamped to [0, 1].  Types 0, 1 and others outside 2..6 leave t as is.
// Case 6 calls _FSin(x, 1, 0) (cosf); compat/math.h declares two parameters, so the third
// (esi = 0) is not reproduced.  UNRESOLVED: _FSin's third parameter.
// @func 0x009dbeb0
float sub_09dbeb0(uint32_t type, float t)
{
    switch (type) {
    case 2:
        t = t * t * (t * -2.0f + 3.0f);
        break;
    case 3:
        t = t * t * t * (t * t * -1.5f + 2.5f);
        break;
    case 4: {
        float s = 1.0f - t;
        t = 1.0f - s * s * s * (s * s * -1.5f + 2.5f);
        break;
    }
    case 5:
        t = 1.0f / (expf((powf(t, 0.65f) * 1.1f + -0.5f) * -10.0f) + 1.0f);
        break;
    case 6: {
        float c = cosf(t * t * t * 1.5707964f);
        t = 1.0f - c * c;
        break;
    }
    }
    return AnimUtil_Clamp01(t);
}

// Binary search of a sorted table of 8-byte entries by their first word.
// @func 0x009dbfd0
const Unk_AnimSortedEntry* sub_09dbfd0(const Unk_AnimSortedTable* pTable, uint32_t key)
{
    if (pTable == NULL)
        return NULL;
    int32_t count = pTable->m_count;
    if (count <= 0)
        return NULL;
    const Unk_AnimSortedEntry* pEntries = pTable->m_pEntries;
    if (pEntries == NULL)
        return NULL;
    int32_t lo = 0;
    int32_t hi = count - 1;
    do {
        int32_t mid = (lo + hi) / 2;
        if (pEntries[mid].m_key < key)
            lo = mid + 1;
        else if (pEntries[mid].m_key > key)
            hi = mid - 1;
        else
            return &pEntries[mid];
    } while (lo <= hi);
    return NULL;
}

// The first of two ids that names a loaded DC symbol, or 0.  No callers in the image.
// @func 0x009dc050
uint32_t sub_09dc050(uint32_t a, uint32_t b)
{
    uint32_t result = 0;
    if (LookupPointerOrDefault(a, NULL))
        result = a;
    else if (LookupPointerOrDefault(b, NULL))
        result = b;
    return result;
}

// Frame of a clip at a phase (field_2c * 30 * field_28 * phase); -1 without a clip or for a
// negative phase.
// @func 0x009dc0a0
float sub_09dc0a0(const Unk_9f99e0_Clip* pClip, float phase)
{
    if (pClip == NULL || 0.0f > phase)
        return -1.0f;
    return pClip->field_2c * 30.0f * pClip->field_28 * phase;
}

// Phase of a clip at a frame, clamped to [0, 1]; 0 when the clip has no frames.
// @func 0x009dc0e0
float sub_09dc0e0(const Unk_9f99e0_Clip* pClip, float frame)
{
    if (pClip == NULL || 0.0f > frame)
        return -1.0f;
    float frames = pClip->field_2c * 30.0f * pClip->field_28;
    if (0.0f >= frames)
        return 0.0f;
    return AnimUtil_Clamp01(frame / frames);
}

// Animation time offset: decays to 0 by at most 0.005 per 1/30 s of frame time; g_17255a4 is
// the change made this frame.  Snaps to 0 inside (-1e-4, 1e-4).
static float g_17255a0;   // bss 0x17255a0
static float g_17255a4;   // bss 0x17255a4

// @func 0x009dc3c0
void sub_09dc3c0()
{
    float dt = AnimUtil_ClockDelta();
    if (dt > 0.0f) {
        float cur = g_17255a0;
        if (cur < 0.0001f && cur > -0.0001f) {
            g_17255a0 = 0.0f;
            g_17255a4 = 0.0f;
            return;
        }
        float maxStep = AnimUtil_Clamp01(dt / 0.033333335f) * 0.005f;
        maxStep = maxStep > 0.0f ? maxStep : 0.0f;
        float diff = 0.0f - cur;
        float step;
        if (diff < 0.0f)
            step = diff > -maxStep ? diff : -maxStep;
        else
            step = diff < maxStep ? diff : maxStep;
        float next = cur + step;
        g_17255a0 = next;
        g_17255a4 = next - cur;
    }
}

// @func 0x009dc490
void sub_09dc490(float f)
{
    g_17255a0 = f;
}

// Frame count of the clock in seconds at 300 per second [I].
// @func 0x009dc4a0
float sub_09dc4a0()
{
    return (float)*(const int32_t*)(AnimUtil_Clock() + 0x10) / 300.0f;
}

// Scaled frame delta plus this frame's offset change, at least 0; 0 when not positive.
// @func 0x009dc4c0
float sub_09dc4c0()
{
    float dt = AnimUtil_ClockDelta() * *(const float*)(g_1524d10 + 0x4c);
    if (dt > 0.0f) {
        dt += g_17255a4;
        dt = dt > 0.0f ? dt : 0.0f;
    }
    return dt;
}

// @func 0x009dc4f0
void sub_09dc4f0(void* pClock)
{
    *(void**)(g_1524d10 + 0xb8) = pClock;
}

// @func 0x009dc500
float sub_09dc500(const Unk_9f99e0_Entry* pAnim)
{
    if (pAnim == NULL || pAnim->field_28 == NULL)
        return -1.0f;
    return pAnim->field_28->field_28 * pAnim->field_28->field_2c;
}

// Phase of a clip at a frame (unclamped).
// @func 0x009dc530
float sub_09dc530(const Unk_9f99e0_Clip* pClip, float frame)
{
    if (pClip == NULL || 0.0f > frame)
        return -1.0f;
    return frame / (pClip->field_2c * 30.0f * pClip->field_28);
}

// Phase of a clip at a time (t / (field_28 * field_2c)).
// @func 0x009dc570
float sub_09dc570(const Unk_9f99e0_Clip* pClip, float t)
{
    if (pClip == NULL || 0.0f > t)
        return -1.0f;
    return t / (pClip->field_28 * pClip->field_2c);
}

// Channel of an animation at a phase.  field_00 of the request is not written (as in the
// other callers of sub_09f3640).
// @func 0x009dc5a0
bool sub_09dc5a0(uint32_t skelId, const Unk_9f99e0_Entry* pAnim, uint32_t channelId,
                 Unk_AnimJointSqt* pOut, bool b20, bool b21, uint64_t f18, float phase)
{
    if (pAnim == NULL || pOut == NULL)
        return false;
    Unk_AnimChannelRequest req;
    req.m_pAnim = (Unk_9f99e0_Entry*)pAnim;
    req.m_channel = channelId;
    req.m_phase = phase;
    req.field_20 = b20;
    req.field_21 = b21;
    req.field_18 = f18;
    return sub_09f3640(skelId, &req, pOut);
}

// The same as a locator (translation, rotation); *pOut untouched on a NULL argument.
// @func 0x009dc5f0
bool sub_09dc5f0(uint32_t skelId, const Unk_9f99e0_Entry* pAnim, uint32_t channelId, Locator* pOut,
                 bool b20, bool b21, uint64_t f18, float phase)
{
    if (pAnim == NULL || pOut == NULL)
        return false;
    Unk_AnimJointSqt sqt;
    Unk_AnimChannelRequest req;
    req.m_pAnim = (Unk_9f99e0_Entry*)pAnim;
    req.m_channel = channelId;
    req.m_phase = phase;
    req.field_20 = b20;
    req.field_21 = b21;
    req.field_18 = f18;
    bool ok = sub_09f3640(skelId, &req, &sqt);
    *pOut = Locator(sqt.m_trans.m, sqt.m_rot.m);
    return ok;
}

// Channel of the anim control's animation animId at a phase; *pOut is the identity first.
// @func 0x009dc650
bool sub_09dc650(void* pAnimControl, uint32_t animId, uint32_t channelId, Unk_AnimJointSqt* pOut,
                 bool b20, bool b21, uint64_t f18, float phase)
{
    if (pOut == NULL)
        return false;
    pOut->m_scale = _mm_setr_ps(1.0f, 1.0f, 1.0f, 1.0f);
    pOut->m_rot = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
    pOut->m_trans = _mm_setzero_ps();
    if (animId == 0 || channelId == 0)
        return false;
    Unk_9f99e0_Entry* pAnim = sub_09f99e0(pAnimControl, animId);
    if (pAnim == NULL)
        return false;
    Unk_AnimChannelRequest req;
    req.m_pAnim = pAnim;
    req.m_channel = channelId;
    req.m_phase = phase;
    req.field_20 = b20;
    req.field_21 = b21;
    req.field_18 = f18;
    return sub_09f3640(AnimUtil_SkelId(pAnimControl), &req, pOut);
}

// The same as a locator; identity when the animation is missing.  Prototype as declared in
// unk/gamelib-script.h (the flag arguments are stored as bytes [V 0x9dc79b]).
// @func 0x009dc710
bool sub_09dc710(void* pAnimControl, uint32_t animId, uint32_t channelId, void* pOut, uint64_t a5,
                 uint64_t a6, uint64_t a7, float phase)
{
    if (pOut == NULL)
        return false;
    Unk_AnimChannelRequest req;   // Q14: declared here for the original frame order (req above sqt)
    Unk_AnimJointSqt sqt;
    sqt.m_scale = _mm_setr_ps(1.0f, 1.0f, 1.0f, 1.0f);
    sqt.m_rot = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
    sqt.m_trans = _mm_setzero_ps();
    bool ok = false;
    if (animId != 0 && channelId != 0) {
        Unk_9f99e0_Entry* pAnim = sub_09f99e0(pAnimControl, animId);
        if (pAnim != NULL) {
            req.m_pAnim = pAnim;
            req.m_channel = channelId;
            req.m_phase = phase;
            req.field_20 = (uint8_t)a5;
            req.field_21 = (uint8_t)a6;
            req.field_18 = a7;
            ok = sub_09f3640(AnimUtil_SkelId(pAnimControl), &req, &sqt);
        }
    }
    Locator* pLoc = (Locator*)pOut;
    pLoc->m_pos = sqt.m_trans;
    pLoc->m_rot = sqt.m_rot;
    return ok;
}

// Locator of channel channelId at a phase, placed through the apReference: the inverse of the
// channel locator (normalised rotation) composed with *pApRef.  When that fails the channel
// 0x76655cc5 is tried and composed directly (not inverted, not normalised); when both fail
// *pOut = *pApRef and false.
// @func 0x009dc800
bool sub_09dc800(uint32_t skelId, const Unk_9f99e0_Entry* pAnim, const Locator* pApRef, uint32_t channelId,
                 Locator* pOut, bool b, float phase)
{
    if (pOut == NULL)
        return false;
    if (pAnim != NULL) {
        Unk_AnimChannelRequest req;
        req.m_pAnim = (Unk_9f99e0_Entry*)pAnim;
        req.m_channel = channelId;
        req.m_phase = phase;
        req.field_20 = b;
        req.field_21 = 0;
        req.field_18 = 0;
        Unk_AnimJointSqt sqt;
        if (sub_09f3640(skelId, &req, &sqt)) {
            __m128 invRot = UnkQ_Conj(sqt.m_rot.m);
            __m128 invPos = UnkQ_Rotate(invRot, _mm_sub_ps(_mm_setzero_ps(), sqt.m_trans.m));
            __m128 apRot = pApRef->m_rot.m;
            __m128 pos = _mm_add_ps(UnkQ_Rotate(apRot, invPos), pApRef->m_pos.m);
            __m128 rot = UnkQ_Mul(apRot, invRot);
            rot = _mm_mul_ps(rot, UnkV_RsqrtNR(UnkV_Dot4(rot, rot)));
            pOut->m_pos = pos;
            pOut->m_rot = rot;
            return true;
        }
    }
    if (channelId != 0x76655cc5 && pAnim != NULL) {
        Unk_AnimChannelRequest req;
        req.m_pAnim = (Unk_9f99e0_Entry*)pAnim;
        req.m_channel = 0x76655cc5;
        req.m_phase = phase;
        req.field_20 = b;
        req.field_21 = 0;
        req.field_18 = 0;
        Unk_AnimJointSqt sqt;
        if (sub_09f3640(skelId, &req, &sqt)) {
            __m128 apRot = pApRef->m_rot.m;
            pOut->m_pos = _mm_add_ps(UnkQ_Rotate(apRot, sqt.m_trans.m), pApRef->m_pos.m);
            pOut->m_rot = UnkQ_Mul(apRot, sqt.m_rot.m);
            return true;
        }
    }
    *pOut = *pApRef;
    return false;
}

// sub_09dc800 for the anim control's animation animId (skeleton of the anim control).
// @func 0x009dcb60
bool sub_09dcb60(void* pAnimControl, uint32_t animId, const Locator* pApRef, uint32_t channelId,
                 Locator* pOut, bool b, float phase)
{
    uint32_t skelId = AnimUtil_SkelId(pAnimControl);
    return sub_09dc800(skelId, sub_09f99e0(pAnimControl, animId), pApRef, channelId, pOut, b, phase);
}

// The same for the align channel 0xeb87513f.
// @func 0x009dcbd0
bool sub_09dcbd0(void* pAnimControl, uint32_t animId, const Locator* pApRef, Locator* pOut, bool b,
                 float phase)
{
    uint32_t skelId = AnimUtil_SkelId(pAnimControl);
    return sub_09dc800(skelId, sub_09f99e0(pAnimControl, animId), pApRef, 0xeb87513f, pOut, b, phase);
}

// The same at phase 0.
// @func 0x009dcc40
bool sub_09dcc40(void* pAnimControl, uint32_t animId, const Locator* pApRef, Locator* pOut, bool b)
{
    uint32_t skelId = AnimUtil_SkelId(pAnimControl);
    return sub_09dc800(skelId, sub_09f99e0(pAnimControl, animId), pApRef, 0xeb87513f, pOut, b, 0.0f);
}

// *pFrom moved by channel channelId at a phase: position rotated by pFrom's rotation and added,
// rotation pFrom.rot * channel rotation, normalised.  *pOut = *pFrom when the channel fails.
// No callers in the image.
// @func 0x009dccb0
bool sub_09dccb0(uint32_t skelId, const Unk_9f99e0_Entry* pAnim, const Locator* pFrom, Locator* pOut,
                 uint32_t channelId, bool b, float phase)
{
    if (pAnim == NULL || pOut == NULL)
        return false;
    Unk_AnimChannelRequest req;
    req.m_pAnim = (Unk_9f99e0_Entry*)pAnim;
    req.m_channel = channelId;
    req.m_phase = phase;
    req.field_18 = 0;
    req.field_21 = 0;
    req.field_20 = b;
    Unk_AnimJointSqt sqt;
    bool ok = sub_09f3640(skelId, &req, &sqt);
    __m128 pos = pFrom->m_pos.m;
    __m128 rot = pFrom->m_rot.m;
    if (ok) {
        pos = _mm_add_ps(pos, UnkQ_Rotate(rot, sqt.m_trans.m));
        rot = UnkQ_Mul(rot, sqt.m_rot.m);
        rot = _mm_mul_ps(rot, UnkV_RsqrtNR(UnkV_Dot4(rot, rot)));
    }
    pOut->m_pos = pos;
    pOut->m_rot = rot;
    return ok;
}

// The same for the align channel 0xeb87513f.
// @func 0x009dce40
bool sub_09dce40(uint32_t skelId, const Unk_9f99e0_Entry* pAnim, const Locator* pFrom, Locator* pOut, bool b,
                 float phase)
{
    if (pAnim == NULL || pOut == NULL)
        return false;
    Unk_AnimChannelRequest req;
    req.m_pAnim = (Unk_9f99e0_Entry*)pAnim;
    req.m_channel = 0xeb87513f;
    req.m_phase = phase;
    req.field_18 = 0;
    req.field_21 = 0;
    req.field_20 = b;
    Unk_AnimJointSqt sqt;
    bool ok = sub_09f3640(skelId, &req, &sqt);
    __m128 pos = pFrom->m_pos.m;
    __m128 rot = pFrom->m_rot.m;
    if (ok) {
        pos = _mm_add_ps(pos, UnkQ_Rotate(rot, sqt.m_trans.m));
        rot = UnkQ_Mul(rot, sqt.m_rot.m);
        rot = _mm_mul_ps(rot, UnkV_RsqrtNR(UnkV_Dot4(rot, rot)));
    }
    pOut->m_pos = pos;
    pOut->m_rot = rot;
    return ok;
}

// World locator *pWorld expressed in the space of joint `joint`'s parent (the joint cache
// locator of the parent, or *pRoot when there is none): scale 1, rotation conj(parent) * rot,
// translation rotated back by the parent.
// @func 0x009dd2d0
void sub_09dd2d0(const Unk_AnimDataSub28* pJoints, Unk_AnimJointSqt* pOut, int32_t joint, const Locator* pWorld,
                 const Locator* pRoot)
{
    Locator loc = *pWorld;
    int32_t parent = sub_09f6e20(pJoints, joint);
    const Locator* pParent = parent != -1 ? (const Locator*)sub_09f6a80(pJoints, (uint32_t)parent) : pRoot;
    __m128 parentRot = pParent->m_rot.m;
    __m128 trans = UnkQ_InvRotate(parentRot, _mm_sub_ps(loc.m_pos.m, pParent->m_pos.m));
    __m128 rot = UnkQ_Mul(UnkQ_Conj(parentRot), loc.m_rot.m);
    pOut->m_scale = _mm_setr_ps(1.0f, 1.0f, 1.0f, 1.0f);
    pOut->m_rot = rot;
    pOut->m_trans = trans;
}

// Index of the 0x10-byte entry whose first word is id, or -1.
// @func 0x009de540
int16_t sub_09de540(const void* pTable, uint32_t count, uint32_t id)
{
    const uint8_t* p = (const uint8_t*)pTable;
    // Q14: the empty-table test is written out; the original tests the count before the loop set-up.
    if (count != 0) {
        for (size_t i = 0; i < count; ++i, p += 0x10) {
            if (*(const uint32_t*)p == id)
                return (int16_t)i;
        }
    }
    return -1;
}

// Joint index by name: the id of the name first (sub_09de540, inlined), then the entries' name
// strings (+0x08) compared after their last ':'.  -1 when absent.  No callers in the image.
// @func 0x009de570
int16_t sub_09de570(const void* pTable, uint32_t count, const char* name)
{
    int16_t idx = sub_09de540(pTable, count, StringToStringId(name, true));
    if (idx >= 0)
        return idx;
    const uint8_t* p = (const uint8_t*)pTable;
    for (size_t i = 0; i < count; ++i) {
        const char* s = *(const char* const*)(p + i * 0x10 + 8);
        int32_t start = 0;
        if (s[0] != 0) {
            size_t len = strlen(s);
            start = s[0] == ':';
            for (size_t k = 1; k < len; ++k) {
                if (s[k] == ':')
                    start = (int32_t)(k + 1);
            }
        }
        if (strcmp(s + start, name) == 0)
            return (int16_t)i;
    }
    return -1;
}

// ---------------------------------------------------------------------------
// vt_14eb030: float weight blender (state-layer walk sub_02045d0).
// ---------------------------------------------------------------------------
// @func 0x009df4d0
float sub_09df4d0(const Unk_AnimStateLayer* pLayer, uint64_t mask, uint32_t mode)
{
    Unk_14eb030 blender(mask, mode);
    return sub_02045d0(&blender, pLayer, 0.0f);
}

// @func 0x009df510 sym=_ZN11Unk_14eb030D2Ev
// @func 0x009dfd60 sym=_ZN11Unk_14eb030D0Ev
Unk_14eb030::~Unk_14eb030()
{
}

// ---------------------------------------------------------------------------
// vt_14eb068: joint blender.  The debug walk below calls sub_09dc800 only; its drawing (if any)
// is compiled out.
// ---------------------------------------------------------------------------
// @func 0x009df9a0 sym=_ZN11Unk_14eb068D2Ev
// @func 0x009dfdf0 sym=_ZN11Unk_14eb068D0Ev
Unk_14eb068::~Unk_14eb068()
{
}

// sub_09df9b0: whether the animation has channel channelId (list at Unk_9f99e0_Entry +0x30).
// @func 0x009df9b0
bool sub_09df9b0(const Unk_9f99e0_Entry* pAnim, uint32_t channelId)
{
    if (pAnim == NULL)
        return false;
    const Unk_AnimChannelList* pList = pAnim->m_pChannels;
    if (pList == NULL || pList->m_pIds == NULL)
        return false;
    for (uint32_t i = 0; i < pList->m_count; ++i) {
        if (pList->m_pIds[i] == channelId)
            return true;
    }
    return false;
}

// Samples the align channel of animId at count evenly spaced phases (0 and i / (count - 1));
// the results are not used.  UNRESOLVED: the arguments in r8, r9 and the first stack slot are
// never read (types placeholders).  No callers in the image.
// @func 0x009dfa00
void sub_09dfa00(void* pAnimControl, uint32_t animId, const Locator* pApRef, bool b, uint64_t a5,
                 uint64_t a6, uint64_t a7, uint32_t count)
{
    if (count == 0)
        return;
    Locator loc;
    if (!sub_09dcc40(pAnimControl, animId, pApRef, &loc, b))
        return;
    uint32_t last = count - 1;
    if (last == 0)
        return;
    float step = 1.0f / (float)last;
    for (uint32_t i = 1; i <= last; ++i) {
        Locator next;
        sub_09dcbd0(pAnimControl, animId, pApRef, &next, b, (float)i * step);
    }
}

// @func 0x009dfd70
float Unk_14eb030::vf_10() const
{
    return 0.0f;
}

// 1 when the instance's snapshot flags share a bit with the mask, else 0.
// @func 0x009dfd80
bool Unk_14eb030::vf_18(const Unk_AnimStateInstance* pInst, float* pOut) const
{
    float v;
    if (pInst != NULL && (((const Unk_AnimStateSnapshot*)pInst->m_snapshot)->m_flags & m_mask))
        v = 1.0f;
    else
        v = 0.0f;
    *pOut = v;
    return true;
}

// Lerp from a to b by the weight that m_mode selects (0 for an unknown mode).
// @func 0x009dfdb0
float Unk_14eb030::vf_20(const float& a, const float& b, float f0, float f1, float f2) const
{
    float w = 0.0f;
    switch (m_mode) {
    case 0:
        w = f0;
        break;
    case 1:
        w = f1;
        break;
    case 2:
        w = f2;
        break;
    }
    return (1.0f - w) * a + w * b;
}

// @func 0x009dfe00
Unk_14eb068_Value Unk_14eb068::vf_10() const
{
    Unk_14eb068_Value v;
    v.m_sqt = m_sqt;
    v.m_30 = 0;
    return v;
}

// Channel m_channelId of the instance; the returned word is or'ed into m_08.
// @func 0x009dfe30
bool Unk_14eb068::vf_18(const Unk_AnimStateInstance* pInst, Unk_14eb068_Value* pOut)
{
    Unk_14eb068_Value v;
    v.m_30 = sub_09b6a50(pInst, &m_channelId, 1, &v.m_sqt, m_40, NULL, false);
    m_08 |= v.m_30;
    *pOut = v;
    return true;
}

// a blended towards b (by 1 when a is empty, else by the weight m_41 selects); with b empty,
// towards m_sqt when m_42 is set.
// @func 0x009dfea0
Unk_14eb068_Value Unk_14eb068::vf_20(const Unk_14eb068_Value& a, const Unk_14eb068_Value& b, float f0,
                                     float f1, float f2) const
{
    Unk_14eb068_Value r = a;
    float w = m_41 ? f2 : f1;
    if (b.m_30 != 0) {
        if (a.m_30 != 0)
            sub_09f53d0((Unk_AnimXform*)&r.m_sqt, (const Unk_AnimXform*)&a.m_sqt,
                        (const Unk_AnimXform*)&b.m_sqt, w);
        else
            sub_09f53d0((Unk_AnimXform*)&r.m_sqt, (const Unk_AnimXform*)&a.m_sqt,
                        (const Unk_AnimXform*)&b.m_sqt, 1.0f);
        r.m_30 = b.m_30;
    } else if (m_42) {
        sub_09f53d0((Unk_AnimXform*)&r.m_sqt, (const Unk_AnimXform*)&a.m_sqt,
                    (const Unk_AnimXform*)&m_sqt, w);
    }
    return r;
}

// The TU's lock (bss 0x17255b0), used by AnimateJoints / sub_09dd7e0.
// Its static initialiser is the constructor, inlined.
struct Unk_AnimUtilLock
{
    Unk_SpinLock m_lock;
    Unk_AnimUtilLock()
    {
        __sync_lock_test_and_set(&m_lock.m_word, (int64_t)0);
        m_lock.field_10 = 0;
    }
};
// @func 0x009dff40 sym=_GLOBAL__sub_I_nd_anim_util.cpp
static Unk_AnimUtilLock g_17255b0;
#include "unk/ndphys.h"
#include "unk/process.h"
#include "unk/msg.h"
#include "unk/ndlib-util.h"

using Anim = Unk_9f99e0_Entry;
using Cache = Unk_AnimDataSub28;
using Sqt = Unk_AnimJointSqt;
using Xform = Unk_AnimJointXform;
using BlendValue = Unk_14eb068_Value;
void sub_09f71b0(Cache*,int32_t);
uint32_t sub_09d07b0(const Unk_AnimSimpleInstance*,const uint32_t*,uint32_t,Unk_AnimEvalResult*,
                     float,bool,bool,void*);
void sub_0c84610(uint32_t);
void sub_0c84a70(const char*,...);

namespace {
float length3(__m128 v) { return UnkV_SafeSqrt(UnkV_Dot3(v,v))[0]; }
uint16_t total(const Unk_RsxSkel* s) { return *(const uint16_t*)((const char*)s+12); }
Locator append(const Locator& a, __m128 pos, __m128 rot)
{
    return Locator(a.m_pos.m+UnkQ_Rotate(a.m_rot.m,pos), UnkQ_Mul(a.m_rot.m,rot));
}
}

// @func 0x009dc150
float sub_09dc150(const void* channel, float* distance, float phase)
{
    float end = *(const uint16_t*)channel - 1;
    float frame = end * phase;
    uint16_t lo = (int)floorf(frame), hi = lo+1;
    auto sample = [&](uint16_t i) {
        Xform x;
        sub_09f27d0(const_cast<void*>(channel),i,&x);
        return x.m_trans.m;
    };
    auto a = sample(lo), b = sample(hi);
    float t = AnimUtil_Clamp01((frame-lo)/(hi-lo));
    auto pos = a + (b-a)*_mm_set1_ps(t);
    float travelled = 0;
    for (uint16_t i=hi; i<=end; ++i) {
        auto next = sample(i);
        float sum = travelled + length3(pos-next);
        if (sum >= *distance) {
            float fraction = (*distance-travelled)/(sum-travelled);
            float u = fraction>0 ? (fraction<1 ? fraction : 1) : 0;
            *distance -= *distance;
            float result = (1-u)*(frame/end) + u*(i/end);
            return result<1 ? result : 1;
        }
        frame = i;
        travelled = sum;
        pos = next;
    }
    *distance -= travelled;
    return 1;
}

// @func 0x009dcfd0
bool sub_09dcfd0(void* control, uint32_t id, const Locator* ref, const uint32_t* ids,
                  int count, Locator* out, bool mirror, float phase)
{
    Locator root;
    uint32_t skel = AnimUtil_SkelId(control);
    sub_09dc800(skel,sub_09f99e0(control,id),ref,0xeb87513f,&root,mirror,phase);
    for (int i=0; i<count; ++i) {
        Sqt local = {_mm_set1_ps(1),_mm_set_ps(1,0,0,0),_mm_setzero_ps()};
        if (id && ids[i]) {
            if (auto anim = sub_09f99e0(control,id)) {
                Unk_AnimChannelRequest req = {0,anim,ids[i],phase,0,uint8_t(mirror),0,{}};
                sub_09f3640(AnimUtil_SkelId(control),&req,&local);
            }
        }
        out[i] = append(root,local.m_trans.m,local.m_rot.m);
    }
    return true;
}

// @func 0x009dd4e0
void sub_09dd4e0(const Cache* joints, Sqt* out, int32_t joint, const Locator* world,
                  const Locator* root)
{
    Locator chain(_mm_setzero_ps(),_mm_set_ps(1,0,0,0));
    for (int i=sub_09f6e20(joints,joint); i!=-1; i=sub_09f6e20(joints,i)) {
        auto p = sub_09f6c50(const_cast<Cache*>(joints),i);
        chain = append(Locator(p->m_trans.m,p->m_rot.m),chain.m_pos.m,chain.m_rot.m);
    }
    auto parent = append(*root,chain.m_pos.m,chain.m_rot.m);
    out->m_scale = _mm_set1_ps(1);
    out->m_rot = UnkQ_Mul(UnkQ_Conj(parent.m_rot.m),world->m_rot.m);
    out->m_trans = UnkQ_InvRotate(parent.m_rot.m,world->m_pos.m-parent.m_pos.m);
}

namespace {
constexpr char utilFile[] = "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/anim/nd-anim-util.cpp";
struct Output {
    uint64_t type;
    const Unk_Mat44* root;
    void* data;
    uint16_t first,count;
};
struct JointCmds {
    Unk_AnimCmdList list;
    uint64_t extra;

    uint32_t* cmd(uint16_t code, uint16_t n=1) {
        unsigned index = list.m_numWords;
        AnimCmdHeader(list.m_pWords,index,code,n);
        list.m_numWords += n;
        return list.m_pWords+index+1;
    }
    void outputs(const Output* out, uint32_t n) {
        auto words = cmd(0x17,26);
        memcpy(words,out,n*sizeof(Output));
        words[24] = n;
    }
};

template<class Emit>
void runCommands(const Unk_AnimSkelInfo* skel, const Anim* anim, float phase, void* a,
                 void* b, bool mirror, bool includeBindings, Emit emit)
{
    Unk_SpinLockAcquire(&g_17255b0.m_lock.m_word);
    {
        ScopedTempAllocator temp("",0,"");
        JointCmds c = {{(uint32_t*)sub_0c810b0(0x4000,0x80),0x1000,0,0},0};
        auto rsx = (const Unk_RsxSkel*)skel->m_28;
        auto bindings = includeBindings ? *(void***)((char*)skel->m_30+0x50) : nullptr;
        const void* header[] = {skel,bindings?bindings[0]:nullptr,bindings?bindings[2]:nullptr,
            bindings?bindings[1]:nullptr,nullptr,nullptr,a,b,nullptr};
        memcpy(c.cmd(0,19),header,sizeof(header));
        unsigned sections = rsx->field_12;
        for (unsigned i=0; i<sections; ++i) {
            c.cmd(1);
            c.cmd(2);
            unsigned n = sub_09bb0d0(rsx,i);
            for (unsigned j=0; j<n; ++j) {
                auto p = c.cmd(3,3);
                p[0] = j;
                c.list.m_maxInstance = 0;
                auto sample = c.cmd(8,5);
                memcpy(sample,&anim,8);
                sample[2] = 0;
                memcpy(sample+3,&phase,4);
                if (mirror) c.cmd(10,2)[0] = 0;
                c.cmd(4);
                p[1] = c.list.m_maxInstance+1;
                c.list.m_maxInstance = 0;
            }
            c.cmd(5);
            c.cmd(17);
            c.cmd(18);
            c.cmd(19);
            emit(c,rsx);
            c.cmd(6);
        }
        c.cmd(7);
        ProcessAnimCmdList(&c.list,NdCustomAnimPlugin_ProcessCommand,nullptr);
    }
    Unk_SpinLockRelease(&g_17255b0.m_lock.m_word);
}
}

// @func 0x009dd7e0
bool sub_09dd7e0(const Unk_Mat44* root, const Unk_AnimSkelInfo* skel, const Anim* anim,
                  Unk_Mat44* mats, Xform* params, void* a, void* b, bool mirror, float phase)
{
    runCommands(skel,anim,phase,a,b,mirror,true,[&](JointCmds& c,const Unk_RsxSkel* s) {
        Output out[2];
        unsigned n = 0;
        if (mats) out[n++] = {0,root,mats,0,total(s)};
        if (params) out[n++] = {4,nullptr,params,0,s->m_numJoints};
        if (n) c.outputs(out,n);
    });
    return true;
}

// @func 0x009ddda0
void AnimateJoints(const Unk_Mat44* root, Unk_AnimSkelInfo* skel, Anim* anim,
                   const int* joints, int count, Unk_Mat44* mats, float phase, void* params,
                   void* a, void* b)
{
    runCommands(skel,anim,phase,a,b,false,false,[&](JointCmds& c,const Unk_RsxSkel* s) {
        if (mats) for (int i=0; i<count; ++i) {
            RECON_ASSERT(i<total(s),"outputJoint < pArtItemSkeleton->m_pRsxSkel->m_numTotalJoints",
                         utilFile,"AnimateJoints",894);
            auto words = c.cmd(0x18,7);
            auto dest = mats+i;
            memcpy(words,&root,8);
            memcpy(words+2,&dest,8);
            words[4] = joints[i];
            words[5] = 1;
        }
        if (params) for (int i=0; i<count; ++i) {
            RECON_ASSERT(i<total(s),"outputJoint < pArtItemSkeleton->m_pRsxSkel->m_numTotalJoints",
                         utilFile,"AnimateJoints",903);
            Output out = {4,nullptr,(Xform*)params+i,uint16_t(joints[i]),1};
            c.outputs(&out,1);
        }
    });
}

// @func 0x009de240
bool sub_09de240(Unk_AnimSkelInfo* skel,const Anim* a,const Anim* b,float phaseA,float phaseB)
{
    ScopedTempAllocator temp("",0,"");
    auto id = *(uint32_t*)((char*)skel+0x50);
    if (id!=a->m_skelId || id!=b->m_skelId) return false;
    auto s = (Unk_RsxSkel*)skel->m_28;
    auto ma = new Unk_Mat44[total(s)], mb = new Unk_Mat44[total(s)];
    auto xa = new Xform[s->m_numJoints], xb = new Xform[s->m_numJoints];
    auto channels = [&](unsigned off) {
        uint16_t n = *(uint16_t*)((char*)s+off);
        return n ? new float[n] : nullptr;
    };
    auto ca = channels(32), cb = channels(32), da = channels(34), db = channels(34);
    Unk_Mat44 identity = {};
    for (int i=0; i<4; ++i) identity.row[i].m[i] = 1;
    sub_09dd7e0(&identity,skel,a,ma,xa,ca,da,false,phaseA);
    sub_09dd7e0(&identity,skel,b,mb,xb,cb,db,false,phaseB);
    bool same = true;
    for (unsigned i=0; i<s->m_numJoints; ++i)
        if (length3(xa[i].m_trans.m-xb[i].m_trans.m) > .01f) same = false;
    return same;
}


// @func 0x009de680
void ValidateJointCache(void* data)
{
    auto obj = (const Unk_Mat44*)((char*)data+0xb0);
    auto cache = (Cache*)((char*)data+0x28);
    auto skel = (const Unk_RsxSkel*)cache->m_00;
    auto finite = [](const Unk_Vec4& v,int n) {
        for (int i=0;i<n;++i) if (!__builtin_isfinite(v.m[i])) return false;
        return true;
    };
    auto unit = [](__m128 v) { return v*UnkV_RsqrtNR(UnkV_Dot3(v,v)); };
    auto orthogonalBasis = [&] (const Unk_Mat44* obj) {
        __m128 axis[3];
        for (int i=0; i<3; ++i) axis[i] = unit(obj->row[i].m);
        bool orthogonal = true;
        for (int i=0; i<3; ++i) {
            auto a=axis[(i+1)%3], b=axis[(i+2)%3];
            auto cross = _mm_setr_ps(a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0],0);
            if (!(UnkV_Dot3(axis[i],unit(cross))[0] >= .99939084f)) orthogonal = false;
        }
        return orthogonal;
    };
#define CHECK_CACHE(c,t,l) RECON_ASSERT(c,t,utilFile,"ValidateJointCache",l)
    CHECK_CACHE(orthogonalBasis(obj),"IsOrthogonal(&curXform)",0x406);
    CHECK_CACHE(length3(obj->row[3].m)<100000,"Length(objWsPos) < 100000.0f",0x408);
    CHECK_CACHE(finite(obj->row[3],3),"IsFinite(objWsPos)",0x409);
    unsigned n=skel->m_numJoints, count=total(skel);
    CHECK_CACHE(n>0 && n<1000,"numAnimatedJoints > 0 && numAnimatedJoints < 1000",0x40d);
    CHECK_CACHE(count>0 && count<1000,"numTotalJoints > 0 && numTotalJoints < 1000",0x40e);
    if (auto local = (Xform*)cache->m_08) for (unsigned i=0; i<n; ++i) {
        CHECK_CACHE(finite(local[i].m_trans,3),"IsFinite(currentJointParam.m_trans)",0x416);
        CHECK_CACHE(finite(local[i].m_scale,3),"IsFinite(currentJointParam.m_scale)",0x417);
        CHECK_CACHE(finite(local[i].m_rot,4),"IsFinite(currentJointParam.m_quat)",0x418);
    }
    Unk_Mat44 basis = {};
    for (int i=0; i<3; ++i) basis.row[i].m[i] = 1;
    if (cache->m_10) for (unsigned i=0; i<count; ++i) {
        auto p = sub_09f6a80(cache,i);
        // Here the transform axes are constant identity axes, independent of the joint.
        CHECK_CACHE(orthogonalBasis(&basis),"IsOrthogonal(&jointXform)",0x426);
        CHECK_CACHE(length3(p->m)<100000,"Length(pos) < 100000.0f",0x427);
        CHECK_CACHE(finite(*p,3),"IsFinite(pos)",0x428);
    }
#undef CHECK_CACHE
}

// @func 0x009df180
void sub_09df180(void* commands)
{
    auto list = (Unk_AnimCmdList*)commands;
    for (unsigned i=0; i<list->m_numWords;) {
        auto p = list->m_pWords+i;
        _mm_prefetch((const char*)(p+32),_MM_HINT_T0);
        unsigned opcode = uint16_t(*p);
        i += *p >> 16;
        if (!opcode) {
            auto owner = *(char**)((char*)p+0x44);
            Unk_ProcessFromHandle(*(Unk_ProcessHandleRec**)(owner+0xa0),*(uint32_t*)(owner+0xa8));
        } else if (opcode>29 || !(0x2ecffffe & (1u<<opcode))) {
            sub_0c84610(6);
            sub_0c84a70("PrintAnimCmdList : Unhandled AnimCmd: %d\n",opcode);
        }
    }
}

// @func 0x009df2b0
void sub_09df2b0(const Locator* root, Cache* cache, int index, bool check, const Unk_Vec4* arg)
{
    if (index) sub_09f71b0(cache,index);
    else {
        auto local = sub_09f6c50(cache,0);
        auto pos = local->m_trans.m;
        pos[3] = 1;
        auto world = append(*root,pos*UnkV_Splat0(local->m_scale.m),local->m_rot.m);
        sub_09f6c30(cache,0,&world);
    }
    if (check) {
        int parent = sub_09f6e20(cache,index);
        sub_09f6a80(cache,index);
        if (parent>=0) sub_09f6a80(cache,parent);
    }
    auto hierarchy = sub_09bb090((Unk_RsxSkel*)cache->m_00);
    int first = int(hierarchy[index].field_08);
    if (first==index || first==0 || first==-1) return;
    for (int child=first; child!=-1;) {
        auto copy = *arg;
        sub_09df2b0(root,cache,child,check,&copy);
        int next = int(hierarchy[child].field_08 >> 32);
        if (next==first || next==child) break;
        child = next;
    }
}

// @func 0x009df4a0
void sub_09df4a0(const Locator* root, Cache* cache, int index, bool check, const Unk_Vec4* arg)
{
    auto copy = *arg;
    sub_09df2b0(root,cache,index,check,&copy);
}

BlendValue sub_09df6d0(Unk_14eb068*, Unk_AnimStateLayer*, const BlendValue&);

// @func 0x009df520
bool sub_09df520(Unk_AnimStateLayer* layer, uint32_t channel, void* dest, void* flag,
                  void* initial, uint32_t mode, bool useTarget)
{
    if (!layer) return false;
    auto out = (Sqt*)dest;
    *out = initial ? *(Sqt*)initial : Sqt{_mm_set1_ps(1),_mm_set_ps(1,0,0,0),_mm_setzero_ps()};
    if (layer->m_type==1) {
        auto p = sub_09b5ee0((Unk_AnimSimpleLayer*)layer);
        if (!p) return false;
        alignas(16) Unk_AnimEvalResult result;
        auto phase = sub_09e0140(p);
        auto mask = sub_09d07b0(p,&channel,1,&result,phase,sub_09e03b0(p),uint8_t(mode),nullptr);
        if (mask) memcpy(out,&result,sizeof(*out));
        return mask!=0;
    }
    Unk_14eb068 visitor;
    visitor.m_08 = 0;
    visitor.m_channelId = channel;
    visitor.m_sqt = *out;
    visitor.m_40 = uint8_t(mode);
    visitor.m_41 = useTarget;
    visitor.m_42 = uint8_t((uintptr_t)flag);
    *out = sub_09df6d0(&visitor,layer,{*out,0}).m_sqt;
    return visitor.m_08!=0;
}

// @func 0x009df6d0
BlendValue sub_09df6d0(Unk_14eb068* visitor, Unk_AnimStateLayer* layer, const BlendValue& initial)
{
    BlendValue result = initial;
    if (!layer) return result;
    unsigned n = layer->m_numTracks;
    for (unsigned i=n; i>0; --i) {
        auto track = layer->m_ppTracks[i-1];
        if (!track) continue;
        auto value = result;
        int count = track->m_numInstances;
        for (int j=count-1; j>=0; --j) {
            auto instance = track->sub_09b7380(j);
            BlendValue sample;
            if (!instance || !visitor->vf_18(instance,&sample)) continue;
            float a = j==count-1 ? 1 : instance->m_148;
            float b = j==count-1 ? 1 : instance->m_154;
            value = visitor->vf_20(value,sample,b<a ? b : a,a,b);
        }
        float weight = i==n ? 1 : track->sub_09b7760();
        float a = i==n ? 1 : track->sub_09b7790();
        float b = i==n ? 1 : track->sub_09b77c0();
        result = visitor->vf_20(result,value,weight,a,b);
    }
    return result;
}

// @func 0x009dfb20
float sub_09dfb20(const Anim* anim, uint32_t skel, float phase)
{
    auto clip = anim->field_28;
    float step = clip->field_24 * clip->field_1c / 30.0f;
    float lo = AnimUtil_Clamp01(phase-step), hi = AnimUtil_Clamp01(phase+step);
    Unk_AnimChannelRequest req = {0,const_cast<Anim*>(anim),0x76655cc5,lo,0,0,0,{}};
    Sqt a,b;
    sub_09f3640(skel,&req,&a);
    req.m_phase = hi;
    sub_09f3640(skel,&req,&b);
    float dt = (hi-lo)/(clip->field_24 * clip->field_1c);
    return length3(b.m_trans.m-a.m_trans.m) * UnkV_RecipNR(_mm_set1_ps(dt))[0];
}

// @func 0x009dfcd0
void sub_09dfcd0(void* owner)
{
    auto visit = [](const Unk_AnimSkelInfo* skel) {
        auto s = (Unk_RsxSkel*)skel->m_28;
        for (int i=0; i<s->field_12; ++i) {
            sub_09bb140(s,i);
            sub_09bb160(s,i);
        }
    };
    visit(*(Unk_AnimSkelInfo**)((char*)owner+0x18));
    if (auto other = *(Unk_AnimSkelInfo**)((char*)owner+0x98)) visit(other);
}
