// TU 343, 0x02b5650..0x02b5a35, 13 functions. No source path string.
// game/camera inferred from neighbouring units. Reconstructed by gplead.
#include "unk/camera.h"


#include "unk/game-object.h"
NdGameObject* sub_04ab0c0(I32);


// @func 0x002b5650
StringId32 CameraControlStick::vf_2b0() { return 0x4cf1425f; }

// @func 0x002b5660
Unk_CameraBlend CameraControlStick::vf_188(const Unk_CameraStartInfo& info) {
    CameraControlFollow::vf_188(info);
    Unk_CameraBlend blend;
    blend.m_time.m_value=90;
    blend.m_curve=2;
    return blend;
}

// @func 0x002b5690
void CameraControlStick::vf_320(void*,Unk_Vec4*,const Unk_Vec4*,const Unk_Vec4*,bool,bool,void*,float*,const Unk_Vec4*) {}

// @func 0x002b56a0
bool CameraControlStick::vf_310() { return sub_04ab0c0(m_screenIndex)!=nullptr; }

// @func 0x002b56c0
void CameraControlStick::vf_328(void*,Unk_Vec4* out,const Unk_Vec4* dir,const Unk_Vec4*,
                                 bool,bool,void*,float* distance,const Unk_Vec4*) {
    *out=vf_300();
    auto result=sub_02a9f70(*out,*dir,field_8564,*(float*)((U8*)this+0x8438));
    *(Unk_Vec4*)((U8*)this+0x8570)=*out;
    *(Unk_Vec4*)((U8*)this+0x85a0)=result;
    *(Unk_Vec4*)((U8*)this+0x8310)=result;
    auto d=out->m-result.m;
    *distance=UnkV_SafeSqrt(UnkV_Dot3(d,d))[0];
}

// @func 0x002b57d0
Unk_Vec4 CameraControlStick::vf_300() { return vf_2f0().m+field_8320.m; }

// @func 0x002b5810
Unk_Vec4 CameraControlStick::vf_2f0() {
    auto target=Unk_ProcessFromHandle(field_d0.m_pRec,field_d0.m_id);
    field_86e0=((BoundFrame*)((U8*)target+0xd0))->GetLocatorWs().m_pos;
    return field_86e0;
}

// @func 0x002b58d0
Unk_Vec4 CameraControlStick::vf_2f8() { field_86d0=vf_300(); return field_86d0; }

// @func 0x002b5910
StringId32 CameraControlStickT1::vf_2b0() { return 0x22bf5d38; }

// As in TU331 the base destructor owns both cast jobs.

// @func 0x002b5920 sym=_ZN18CameraControlStickD2Ev
// @func 0x002b5960 sym=_ZN18CameraControlStickD0Ev
CameraControlStick::~CameraControlStick() {}

// @func 0x002b59b0 sym=_ZN20CameraControlStickT1D2Ev
// @func 0x002b59f0 sym=_ZN20CameraControlStickT1D0Ev
CameraControlStickT1::~CameraControlStickT1() {}
