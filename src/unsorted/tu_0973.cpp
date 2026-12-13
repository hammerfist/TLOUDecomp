// Reconstruction of TU 973 (0x955a80..0x955b5f, 1 function) by opus-night.
// No source-path string.  Its neighbour TU 972 is gamelib/ndphys/rope/rope2-edge-detection.cpp and
// TU 974 has no path; the only callers are in gamelib/camera/camera-manager.cpp (TU 741), so this is
// a gamelib TU of unknown name.
//
// One predicate over a node of the camera manager's camera list (Unk_CameraListNode): true when the
// camera process is gone, when it is blending out (field_110 bit 0) with a weight below 0.0001, or
// when field_e8 bit 0 is set with a scaled weight below 0.0001 and a weight above 0.9999; otherwise
// the camera's own vf_210.  Role INFERRED (the callers walk the list with it each frame).
#include <stddef.h>
#include <stdint.h>

#include "unk/camera.h"   // CameraControl, Unk_CameraListNode
#include "unk/process.h"  // Unk_ProcessFromHandle

// @func 0x00955a80
bool sub_0955a80(Unk_CameraListNode* pNode)
{
    CameraControl* pCamera =
        (CameraControl*)Unk_ProcessFromHandle(pNode->m_hCamera.m_pRec, pNode->m_hCamera.m_id);
    if (pCamera == NULL)
        return true;
    if (pCamera->field_110.b0 && 0.0001f > pCamera->field_130)
        return true;
    if (pCamera->field_e8.b0 && 0.0001f > pCamera->field_134 && pCamera->field_130 > 0.9999f)
        return true;
    return pCamera->vf_210();
}
