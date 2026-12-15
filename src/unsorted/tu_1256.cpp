// Reconstruction of TU 1256 (0xac4710..0xac49ac, 4 functions) by render-44.
// No source-path string: the TU has no strings besides the two per-TU helper copies.  It sits
// between TU 1255 and TU 1257; tu_modules.csv labels it ndlib/render by neighbour interpolation,
// so the file lives in src/unsorted/.
//
// The cube-face capture camera g_17aa770 (Unk_CubeFaceCapture, unk/render.h), driven by the game's
// screen-shot controller (screen-shot-ctrl.cpp) and used by PostProcessUpdate.
#include <stddef.h>
#include <stdint.h>

#include "unk/nd-tu-statics.h"
#include "unk/render.h"

// @func 0x00ac4710 sym=_ZL11sub_0ac4710PcmPKcz
// @func 0x00ac47d0 sym=_ZL11sub_0ac47d0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0ac4710, sub_0ac47d0)

// @func 0x00ac48f0
// [V] PostProcessUpdate (0x2e8d, 0x2ea9) passes g_17aa770 and a camera.
const Unk_RenderCamera* sub_0ac48f0(Unk_CubeFaceCapture* p, const Unk_RenderCamera* pCam)
{
    if (p->m_face > 5)
        return pCam;
    sub_0aad460(&p->m_cam, p->m_face, &p->m_pos, pCam->m_248, pCam->m_24c);
    return &p->m_cam;
}

// @func 0x00ac4940 sym=_GLOBAL__sub_I_tu_1256.cpp
// Static initialiser [V]: m_face = -1 and the inline Unk_RenderCamera constructor on m_cam
// (+0x260 = FLT_MAX, +0x264 = 0, the flag bytes, (1, 1, 0, 0) at +0x270, (-1, -1, 1, 1) at +0x288).
Unk_CubeFaceCapture g_17aa770;

// A compiler-only fence keeps the startup stores from folding into static data.
static struct Unk_Initac4940
{
    Unk_Initac4940() { __atomic_signal_fence(__ATOMIC_RELEASE); }
} s_retainStartup;
