// TU 823. NdMultiAttachable [N] type record at 0x16472f0.
#include <string.h>
#include "unk/multi-attachable.h"
#include "unk/ndlib-util.h"

inline void* operator new(size_t, void* p) noexcept { return p; }
Unk_TypeRecord g_16472f0;

// [V] +0x698 in the tail padding of the modeled base, relocated by vf_10.
static inline I16*& JointMap(NdMultiAttachable* self)
{
    return *reinterpret_cast<I16**>(reinterpret_cast<U8*>(self) + 0x698);
}

static inline void SetLocalPose(Unk_AnimJointXform& pose, const Locator& parent, const Locator& world)
{
    pose.m_trans.m = UnkQ_InvRotate(parent.m_rot.m, _mm_sub_ps(world.m_pos.m, parent.m_pos.m));
    pose.m_rot.m = UnkQ_Mul(UnkQ_Conj(parent.m_rot.m), world.m_rot.m);
}

// @func 0x007ee590 sym=_ZL25NdMultiAttachable_FactoryPvS_
static void* NdMultiAttachable_Factory(void*, void* mem)
{
    if (!mem)
        mem = ::operator new(sizeof(NdMultiAttachable));
    return new (mem) NdMultiAttachable;
}

// @func 0x007ee5d0
I32 NdMultiAttachable::vf_60(Unk_ProcessSpawnInfo* info)
{
    m_unk_6a0[0] = 0;
    JointMap(this) = nullptr;
    I32 rc = NdAttachableObject::vf_60(info);
    if (rc > 0)
        return rc;
    auto* args = (const U8*)info->field_28;
    // field_3e0/field_3e8 read as one handle: the id is loaded after the record test and each
    // exit materialises its own NULL.
    auto* parent = Unk_ProcessFromHandle(*reinterpret_cast<const Unk_ProcessHandle*>(&field_3e0));
    if (!sub_07ee710(this, parent, *(const char* const*)(args + 0x68)))
        return 0xcf60002;
    if (JointMap(this)) {
        sub_07e0830(this, 1);
        vf_668();
    }
    if (auto* draw = sub_07e0050(this))
        sub_0ad0930(draw, 0x8200);
    EnableAsyncUpdate(sub_07dcc00(this), 16);
    m_flags |= 0x2000000;
    return rc;
}

// @func 0x007ee710
bool sub_07ee710(NdMultiAttachable* self, Process* parent, const char* suffix)
{
    if (!parent) {
        sub_0bedc00("NULL Source Object passed to BuildSourceJointIndexTable()\n");
        return false;
    }
    void* ctl = sub_07dcc00((NdGameObject*)parent);
    if (!ctl) {
        sub_0bedc00("Source object '%s' has no anim control!\n", parent->vf_30());
        return false;
    }
    sub_09f88d0(ctl);
    void* anim = sub_07dcc00(self);
    if (!anim) {
        self->vf_260();
        sub_0bedc00("Multi-attachable piece '%s' has no anim control!\n", "");
        return false;
    }
    U32 count = sub_09fb8b0(anim);
    JointMap(self) = new I16[count];
    for (U32 i = 0; i < count; ++i) {
        JointMap(self)[i] = -1;
        U32 id;
        if (suffix && *suffix) {
            char name[256];
            strncpy(name, (const char*)sub_09fb8c0(anim, i), sizeof(name));
            name[255] = 0;
            if (char* tail = strstr(name, suffix)) {
                *tail = 0;
                id = StringToStringId(name, true);
            } else {
                id = sub_09fb8e0(anim, i);
            }
        } else {
            id = sub_09fb8e0(anim, i);
        }
        I32 j = sub_07e00e0(parent, id);
        if (j >= 0)
            JointMap(self)[i] = (I16)j;
    }
    return true;
}

// @func 0x007ee940
void NdMultiAttachable::vf_10(I64 delta, uintptr_t lo, uintptr_t hi)
{
    NdAttachableObject::vf_10(delta, lo, hi);
    uintptr_t addr = (uintptr_t)JointMap(this);
    if (addr && addr >= lo && addr < hi)
        JointMap(this) = (I16*)(addr + delta);
}

// @func 0x007ee990
void NdMultiAttachable::vf_348()
{
    NdAttachableObject::vf_348();
    if ((field_54c & 3) || m_unk_6a0[0])
        sub_07ee9d0(this);
}

// @func 0x007ee9d0
void sub_07ee9d0(NdMultiAttachable* self)
{
    auto* parent = (NdGameObject*)Unk_ProcessFromHandle(self->field_3e0, self->field_3e8);
    if (!parent || !JointMap(self))
        return;
    auto* src = (Unk_AnimDataSub28*)sub_09f8930(sub_07dcc00(parent));
    auto* anim = sub_07dcc00(self);
    auto* dst = (Unk_AnimDataSub28*)sub_09f88d0(anim);
    U32 count = sub_09fb8b0(anim);
    I32 limit = *(U16*)((U8*)src->m_00 + 14);
    void* scales = src->m_08;
    auto* transforms = sub_09f6900(dst);
    for (U32 i = 0; i < count; ++i) {
        Unk_AnimJointXform pose = transforms[i];
        if (i == (U32)self->field_548) {
            if (auto* attach = sub_07e3df0(parent)) {
                Locator loc = GetLocator(attach, self->field_544);
                SetLocalPose(pose, self->m_boundFrame.GetLocatorWs(), loc);
                sub_09f6c30(dst, 0, &loc);
            }
        } else {
            I32 j = JointMap(self)[i];
            if (j != -1 && !g_16472e8) {
                I32 p = sub_09f6e20(dst, i);
                Locator root = p < 0 ? self->m_boundFrame.GetLocatorWs()
                                    : *(const Locator*)sub_09f6a80(dst, p);
                const auto* loc = (const Locator*)sub_09f6a80(src, j);
                SetLocalPose(pose, root, *loc);
                if (scales && j < limit)
                    pose.m_scale = sub_09f6c50(src, j)->m_scale;
                sub_09f6c30(dst, i, loc);
            }
        }
        sub_09f7160(dst, i, &pose);
        sub_09f71b0(dst, i);
    }
}

// @func 0x007eee70
void NdMultiAttachable::vf_78(Unk_Event* event)
{
    if (event->m_message == 0x9cd64d13)
        sub_0a7f5b0(this);
    NdAttachableObject::vf_78(event);
}

// @func 0x007eeea0 sym=_ZN17NdMultiAttachableD1Ev
// @func 0x007eeeb0 sym=_ZN17NdMultiAttachableD0Ev
// NdMultiAttachable::~NdMultiAttachable is inline in unk/game-object.h (empty; the original's derived destructors call the base
// destructor directly); emitted here with the vtable.

// @func 0x007eeed0
void sub_07eeed0()
{
    static const char name[] = "NdMultiAttachable";
    StringId32 id = StringToStringId(name, true);
    sub_0beb8e0(&g_16472f0, (void*)name, id, NdMultiAttachable_Factory, 0x10000,
                StringToStringId("NdAttachableObject", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_16472f0, g_1520448);
}
