// shared/src/ndlib/anim/nd-anim-util.cpp (TU 1095, 0x9dbcd0..0x9dff55, 56 functions; see the
// markers for the ones reconstructed here).  Reconstruction by o55-ndanim-11.  Path from the
// unique source-path string of the TU (no assert in the functions reconstructed here).
//
// Animation utilities: blend curves, the anim-clip duration / phase conversions, channel
// evaluation at a phase (scale/rotation/translation or a locator), the align locator of an
// animation relative to an apReference (sub_09dc800), a global animation time offset that
// decays towards 0 (g_17255a0 / g_17255a4), and two blender classes walked over a state layer
// by template code emitted in other objects (vt_14eb030 float weight, vt_14eb068 joint).
//
// Not reconstructed (left out, claims released): sub_09dc150 (phase search over the clip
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
    if (LookupPointerOrDefault(a, NULL))
        return a;
    if (LookupPointerOrDefault(b, NULL))
        return b;
    return 0;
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
    Unk_AnimChannelRequest req;
    req.m_pAnim = (Unk_9f99e0_Entry*)pAnim;
    req.m_channel = channelId;
    req.m_phase = phase;
    req.field_20 = b20;
    req.field_21 = b21;
    req.field_18 = f18;
    Unk_AnimJointSqt sqt;
    bool ok = sub_09f3640(skelId, &req, &sqt);
    pOut->m_pos = sqt.m_trans;
    pOut->m_rot = sqt.m_rot;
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
    Unk_AnimJointSqt sqt;
    sqt.m_scale = _mm_setr_ps(1.0f, 1.0f, 1.0f, 1.0f);
    sqt.m_rot = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
    sqt.m_trans = _mm_setzero_ps();
    bool ok = false;
    if (animId != 0 && channelId != 0) {
        Unk_9f99e0_Entry* pAnim = sub_09f99e0(pAnimControl, animId);
        if (pAnim != NULL) {
            Unk_AnimChannelRequest req;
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
    for (size_t i = 0; i < count; ++i, p += 0x10) {
        if (*(const uint32_t*)p == id)
            return (int16_t)i;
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

// @func 0x009df510
// @func 0x009dfd60 sym=_ZN11Unk_14eb030D0Ev
Unk_14eb030::~Unk_14eb030()
{
}

// ---------------------------------------------------------------------------
// vt_14eb068: joint blender.  The debug walk below calls sub_09dc800 only; its drawing (if any)
// is compiled out.
// ---------------------------------------------------------------------------
// @func 0x009df9a0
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
    float w;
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
    default:
        w = 0.0f;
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

// The TU's lock (bss 0x17255b0), used by AnimateJoints / sub_09dd7e0 (not reconstructed).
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
