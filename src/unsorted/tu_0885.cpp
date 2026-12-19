// TU 885. Module gamelib/gameplay/nav inferred from adjacent TUs and call targets.
// INFERRED: virtual signatures and private field views. See player-nav-packs.h.
#include "unk/player-nav-packs.h"

using namespace NavPackDetail;

// @func 0x0008842c0 sym=_ZN17ProcessNavBlockerC2Ev
ProcessNavBlocker::ProcessNavBlocker()
{
    // Each id is cleared index, poly, unique, in this store order [V 0x8842e0].
    mesh.m_id.m_index = 0;
    mesh.m_id.m_iPoly = 0;
    mesh.m_id.m_unique = 0;
    poly.m_index = 0;
    poly.m_iPoly = 0;
    poly.m_unique = 0;
    mode = (mode & ~7) | 4;
    width = 0;
    depth = 0;
    blocker = nullptr;
}

// @func 0x000884340 sym=_ZN17ProcessNavBlockerD2Ev
// @func 0x0008843b0 sym=_ZN17ProcessNavBlockerD0Ev
ProcessNavBlocker::~ProcessNavBlocker()
{
    if (blocker) {
        sub_0887c50_remove(blockers(),this,reinterpret_cast<Unk_NavBlocker*>(blocker));
        blocker = nullptr;
    }
    if (auto* p = sub_08991d0(reinterpret_cast<NavPolyHandle*>(&poly)))
        sub_0883d70(reinterpret_cast<Unk_PathNodeOwner*>(p),false);
}

// @func 0x000884420
I32 ProcessNavBlocker::vf_60(Unk_ProcessSpawnInfo* info)
{
    if (at<U64>(info,0x70)) {
        Process::ChangeParentProcess(g_1769bb0.field_f8);
        sub_0a802f0(this,info->GetNameId(0));
    }
    I32 result = NdLocatableObject::vf_60(info);
    if (result > 0) return result;
    Unk_FindNavMeshParams query{};
    query.m_radius = .5f;
    query.m_yThreshold = 2.f;
    query.m_bindSpawnerId = m_bindSpawnerId;
    if (auto* owner = sub_07cdfc0()) {
        auto* binding = at<void*>(owner,0x278);
        bool moving = !binding || !at<U32>(binding,0x418);
        mode = (mode & ~1) | moving;
        if (moving) query.m_bindSpawnerId = at<U32>(owner,0x138);
        else Process::ChangeParentProcess(g_1769bb0.field_c0);
    }
    query.m_pos = m_boundFrame.GetLocatorWs().m_pos;
    sub_089a6e0(g_1520860,&query);
    blocker = nullptr;
    if (query.m_pPoly) {
        U32 id = spawnValue<U32>(info,4,0x38b89420,0x62dab966);
        U8 faction = g_1645f10.sub_07ce710(id);
        float w = spawnValue<float>(info,3,0x1745a49f,0);
        float d = spawnValue<float>(info,3,0x1ec79ff1,0);
        auto allocate = [&](int kind) {
            blocker = reinterpret_cast<Unk_NavQuad906*>(allocateNavBlocker(blockers(),this,kind,query.m_pMesh));
        };
        if (auto* frame = static_cast<BoundFrame*>(info->field_28)) {
            sub_07cddc0(*frame);
            width = at<float>(frame,0x60);
            depth = at<float>(frame,0x64);
            allocate(2);
            blocker->points[0].x = width;
        } else if (w>0 && d>0) {
            width = w;
            depth = d;
            allocate(3);
        } else {
            float radius = spawnValue<float>(info,3,0x7a26d6dc,at<float>(info,0x38));
            if (radius>0 || radius<0) {
                allocate(radius>0 ? 0 : 2);
                blocker->points[0].x = fabsf(radius);
            }
        }
        if (blocker) {
            sub_08990b0(&mesh,query.m_pMesh);
            poly = NavPolyHandle(query.m_pPoly).m_id;
            blocker->flags[1] = (blocker->flags[1]&~0x40) | (at<U8>(query.m_pPoly,0x61)&0x40);
            blocker->field_20[0] = faction;
            refresh();
        }
    }
    m_flags = (m_flags & 0xff4fffff) | ((mode&1)<<20);
    if (blocker) {
        bool def = blocker->flags[1]>>7;
        bool value = info->vf_08(0x3b25f2a4,&def);
        blocker->flags[1] = (blocker->flags[1]&0x7f) | (value<<7);
        def = blocker->flags[2]&1;
        value = info->vf_08(0xc3eeeee6,&def);
        blocker->flags[2] = (blocker->flags[2]&~1) | value;
    }
    return 0;
}

// @func 0x000884840
void ProcessNavBlocker::refresh()
{
    if (!blocker) return;
    Locator loc = m_boundFrame.m_loc;
    if (mode & 1) {
        if (auto* parent = sub_08990d0(&blocker->mesh))
            loc = relativeLocator(parent->m_locator,m_boundFrame.GetLocatorWs());
    }
    for (int i=0; i<3; ++i) at<U16>(blocker,i*2) = packedCoord(loc.m_pos.m[i]);
    if (!(blocker->flags[1]&2)) {
        auto x = mul(right(loc.m_rot.m),width*.5f);
        auto z = mul(forward(loc.m_rot.m),depth*.5f);
        Unk_Vec4 points[] = {_mm_sub_ps(neg(x),z),_mm_add_ps(neg(x),z),_mm_add_ps(x,z),_mm_sub_ps(x,z)};
        sub_08a8d20(blocker,points);
    }
    if (auto* p = sub_08991d0(reinterpret_cast<NavPolyHandle*>(&poly)))
        sub_0883d70(reinterpret_cast<Unk_PathNodeOwner*>(p),(mode & 6)==6);
    sub_08990b0(&blocker->mesh,(mode&4) ? sub_08990d0(&mesh) : nullptr);
}

// @func 0x000884bf0
void ProcessNavBlocker::ProcessUpdate()
{
    refresh();
}

// @func 0x000884c00
void ProcessNavBlocker::vf_1c0(U64 oldParent, U64 locator, U64 newParent)
{
    auto* world = reinterpret_cast<const Locator*>(locator);
    Locator copy = *world;
    NdLocatableObject::vf_1c0(oldParent,reinterpret_cast<U64>(&copy),newParent);
    if (oldParent == newParent) return;
    Locator loc = relativeLocator(*m_boundFrame.GetParentSpace(),*world);
    Unk_Mat44 mat{{right(loc.m_rot.m),up(loc.m_rot.m),forward(loc.m_rot.m),
                   _mm_blend_ps(loc.m_pos.m,_mm_set1_ps(1),8)}};
    if (blocker) sub_08a8d70(blocker,&mat);
}

// @func 0x000884e10
void* sub_0884e10(void*, void* buffer)
{
    return buffer ? new(buffer) ProcessNavBlocker : new ProcessNavBlocker;
}

// @func 0x000884e70
U32 ProcessNavBlocker::vf_80()
{
    return 0;
}

// @func 0x000884e80
void sub_0884e80()
{
    const char* name = "ProcessNavBlocker";
    U32 id = StringToStringId(name,true);
    U32 parent = StringToStringId("ParentClass",true);
    sub_0beb8e0(&g_167b378,const_cast<char*>(name),id,sub_0884e10,0x2d0,parent);
    __cxa_atexit(reinterpret_cast<void(*)(void*)>(sub_0bebaa0),&g_167b378,g_1520448);
}
