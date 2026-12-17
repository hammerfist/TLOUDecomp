// tu_1216.cpp
//
// TU 1216, 22 functions, 0x00a76c90 .. 0x00a777db.  No path string in the TU
// (ndlib/process/process-error.cpp is likely; UNRESOLVED).
//
// What it is: error processes.  ProcessError (a Process, 0x160 bytes, vtable
// vt_14ed5f8) prints "ERROR: <message>" every frame in red while the debug flag
// at (g_1524a70+0x48)->+0x85267 is set, until its timeout runs out (or at once
// when g_1769bb0.field_06 is clear).  ProcessError3d (an NdGameObject, 0x460
// bytes, vtable vt_14ed788) shows the error as a pulsing object in the world.
// Both count their live instances in g_1769ba0; at most 0x40 exist (Init fails
// with 0xcf10004 beyond that).  Spawners: sub_0a76ec0 (2D), sub_0a76fa0 /
// sub_0a77060 (3D at a position).  Types "ProcessError" (record g_1769a80,
// parent "Process") and "ProcessError3d" (record g_1769b10, parent
// "NdGameObject"), field60 0x10000.
//
// ProcessError3d derives from NdGameObject, which is not declared in the project;
// its member functions are written as free functions on a layout view and its
// vtable is not reproduced (markers map them by sym=).  INFERRED throughout;
// names from the type-name strings and DB destructor names.
#include <math.h>
#include <stddef.h>
#include <string.h>

#include "unk/bound-frame.h"   // BoundFrame::GetLocatorWs, Locator
#include "unk/msg.h"           // sub_0c85090
#include "unk/nd-tu-statics.h"
#include "unk/process.h"
#include "unk/startup.h"       // sub_0c84610, sub_0c84640

void* operator new(size_t size);
inline void* operator new(size_t, void* p) noexcept { return p; }   // placement new (no <new> here)

static U32 g_1769ba0;   // live error processes (both classes)

// Data passed through the spawn info's field_28.  0x18 bytes on the spawner's stack.
struct Unk_ProcessErrorData
{
    void*       m_pLevel;    // +0x00 [V] level to attach to (sub_0a7f3f0); +0x74 id read by 3d Init
    const char* m_pMessage;  // +0x08 [V]
    bool        m_flag;      // +0x10 [V] becomes Process flag 0x40000 (1 for sub_0a76fa0)
    float       m_timeout;   // +0x14 [V] seconds, <= 0: one frame
};

// Debug flag block reached through g_1524a70 +0x48 (byte +0x85267: show errors) [I].
static inline bool Unk_ShowErrors()
{
    const U8* p = *(const U8* const*)((const U8*)&g_1524a70 + 0x48);
    return p[0x85267] != 0;
}

static inline void Unk_CopyErrorMessage(char* dst, const char* src)
{
    memset(dst, 0, 0x8c);
    strncpy(dst, src, 0x8c);
    dst[0x8b] = 0;
    const U32 last = (U32)strlen(dst) - 1;
    if (dst[last] == '\n')
        dst[last] = 0;
}

static inline void Unk_SetFlag40000(Process* p, bool on)
{
    // Q14: the shifted bit is the left operand of the or (register order of the original).
    p->m_flags = ((U32)on << 18) | (p->m_flags & 0xfffbffff);
}

class ProcessError : public Process
{
public:
    ProcessError() { ++g_1769ba0; }
    virtual ~ProcessError() { --g_1769ba0; }
    virtual I32  vf_60(Unk_ProcessSpawnInfo* pInfo);   // 0xa77190 Init
    virtual U32  vf_80();                              // 0xa772a0
    virtual void ProcessUpdate();                      // 0xa772b0
    virtual void vf_168(const char* pMessage);         // 0xa77370

    char  m_message[0x8c];   // +0xc8 [V]
    float m_timeout;         // +0x154 [V] seconds left
    U8    pad_158[8];
};

// @func 0x00a76c90 sym=_ZL11sub_0a76c90PcmPKcz
// @func 0x00a76d50 sym=_ZL11sub_0a76d50PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a76c90, sub_0a76d50)

alignas(16) U8 g_1769a80[0x90];   // type record "ProcessError"
alignas(16) U8 g_1769b10[0x90];   // type record "ProcessError3d"

// @func 0x00a76e70 sym=_ZL24ProcessError_TypeFactoryPvS_
// Name: DB 'ProcessError::$TypeFactory'.
static void* ProcessError_TypeFactory(void* a, void* b)
{
    if (b == NULL)
        b = operator new(sizeof(ProcessError));
    return new (b) ProcessError();
}

// @func 0x00a76ec0
// INFERRED: spawn a ProcessError under "DefaultTree" in the owner's level.
Process* sub_0a76ec0(Process* pOwner, const char* pMessage, float timeout)
{
    Unk_ProcessErrorData data;
    data.m_pLevel = pOwner->m_pLevel;
    data.m_pMessage = pMessage;
    data.m_flag = false;
    data.m_timeout = timeout;
    Unk_SpawnInfo_14ed1f0 info(0xc80273dd, g_1769bb0.field_c0);   // SID "ProcessError"
    info.field_28 = &data;
    return sub_0a80bb0(&info, NULL);
}

// NdGameObject (not declared in the project).  Constructor / destructor / Init.
void NdGameObject_NdGameObject(void* p) __asm__("_ZN12NdGameObjectC2Ev");                  // 0x7dc050 [DB name]
void NdGameObject_Destroy(void* p) __asm__("_ZN12NdGameObjectD2Ev");                        // 0x7dc220 [DB name ~NdGameObject]
I32  sub_07dcc60(void* p, Unk_ProcessSpawnInfo* pInfo);    // 0x7dcc60 NdGameObject Init [I]
extern void* g_14ed788[];                                  // vt_14ed788 (ProcessError3d)

// ProcessError3d layout view (0x460 bytes).
struct ProcessError3d
{
    U8         pad_000[0x40];
    U32        m_flags;        // +0x40 (Process)
    U8         pad_044[0xa0 - 0x44];
    void*      m_pLevel;       // +0xa0 (Process)
    U8         pad_0a8[0xd0 - 0xa8];
    BoundFrame m_boundFrame;   // +0xd0 [V] (BoundFrame::GetLocatorWs on it)
    U8         pad_after_bf[0x3b8 - 0xd0 - sizeof(BoundFrame)];
    char       m_message[0x8c];   // +0x3b8 [V]
    float      m_timeout;      // +0x444 [V]
    U32        field_448;      // +0x448 [V] id from the level (+0x74)
    float      m_time;         // +0x44c [V] pulse time
    U8         pad_450[0x10];
};

// @func 0x00a76f50 sym=_ZL26ProcessError3d_TypeFactoryPvS_
// Name: DB 'ProcessError3d::$TypeFactory'.
static void* ProcessError3d_TypeFactory(void* a, void* b)
{
    if (b == NULL)
        b = operator new(0x460);
    NdGameObject_NdGameObject(b);
    *(void***)b = g_14ed788 + 2;
    ++g_1769ba0;
    return b;
}

// @func 0x00a76fa0
// INFERRED: spawn a ProcessError3d at a world position (identity rotation).
Process* sub_0a76fa0(const Unk_Vec4* pPos, void* pLevel, const char* pMessage, float timeout)
{
    Unk_ProcessErrorData data;
    data.m_pLevel = pLevel;
    data.m_pMessage = pMessage;
    data.m_flag = true;
    data.m_timeout = timeout;
    Unk_SpawnInfo_14ed1f0 info(0xce658e45, g_1769bb0.field_c0);   // SID "ProcessError3d"
    info.field_28 = &data;
    Locator loc;
    loc.m_pos = *pPos;
    loc.m_rot = Unk_Vec4(_mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));   // identity (0x11671f0 / 0x1167200)
    info.field_20 = &loc;
    return sub_0a80bb0(&info, NULL);
}

// @func 0x00a77060
// INFERRED: same, in the owner's level and under the owner's parent.
Process* sub_0a77060(Process* pOwner, const Unk_Vec4* pPos, const char* pMessage, float timeout)
{
    Unk_ProcessErrorData data;
    data.m_pLevel = pOwner->m_pLevel;
    data.m_pMessage = pMessage;
    data.m_flag = false;
    data.m_timeout = timeout;
    Unk_SpawnInfo_14ed1f0 info(0xce658e45, g_1769bb0.field_c0);
    info.field_28 = &data;
    Locator loc;
    loc.m_pos = *pPos;
    loc.m_rot = Unk_Vec4(_mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));   // identity (0x11671f0 / 0x1167200)
    info.field_20 = &loc;
    info.field_10 = sub_0a7dce0(pOwner);
    return sub_0a80bb0(&info, NULL);
}

// Name: DB (destructors).
// @func 0x00a77160 sym=_ZN12ProcessErrorD0Ev
// @func 0x00a77140 sym=_ZN12ProcessErrorD1Ev
// (inline above; emitted with the vtable)

// @func 0x00a77190
// INFERRED: Init.
I32 ProcessError::vf_60(Unk_ProcessSpawnInfo* pInfo)
{
    if (g_1769ba0 >= 0x41) {
        sub_0a7f5b0(this);
        return 0xcf10004;
    }
    sub_0a802f0(this, 0xc80273dd);
    const I32 r = Process::vf_60(pInfo);
    if (r > 0)
        return r;
    m_timeout = 0.0f;
    m_message[0] = 0;
    const Unk_ProcessErrorData* pData = (const Unk_ProcessErrorData*)pInfo->field_28;
    if (pData) {
        Unk_CopyErrorMessage(m_message, pData->m_pMessage);
        m_timeout = pData->m_timeout;
        sub_0a7f3f0(this, pData->m_pLevel);
        Unk_SetFlag40000(this, pData->m_flag);
    }
    return 0;
}

// @func 0x00a772a0
U32 ProcessError::vf_80()
{
    return 0;
}

// @func 0x00a772b0
// INFERRED: print the message (red, channel 2) and count down the timeout.
void ProcessError::ProcessUpdate()
{
    if (Unk_ShowErrors()) {
        sub_0c85090(2, 0xff0000ff);
        sub_0c84610(2);
        sub_0c84640("ERROR: %s\n", m_message);
        sub_0c85090(2, 0xffffffff);
    }
    if (m_timeout > 0.0f) {
        m_timeout = m_timeout - GetProcessDeltaTime();
        if (0.0f >= m_timeout) {
            sub_0a7f5b0(this);
            return;
        }
    }
    if (g_1769bb0.field_06)
        return;
    sub_0a7f5b0(this);
}

// @func 0x00a77370
void ProcessError::vf_168(const char* pMessage)
{
    (void)pMessage;
}

// @func 0x00a77380 sym=_Z11sub_0a77380P14ProcessError3d
// Name: DB 'ProcessError3d::~ProcessError3d' (written as a function, see header).
void sub_0a77380(ProcessError3d* p)
{
    *(void***)p = g_14ed788 + 2;
    --g_1769ba0;
    NdGameObject_Destroy(p);
}

// @func 0x00a773a0 sym=_Z11sub_0a773a0P14ProcessError3d
// Name: DB deleting destructor.
void sub_0a773a0(ProcessError3d* p)
{
    *(void***)p = g_14ed788 + 2;
    --g_1769ba0;
    NdGameObject_Destroy(p);
    operator delete(p);
}

float sub_0c6f700();   // 0xc6f700 time base for the pulse [I]

// @func 0x00a773d0 sym=_Z11sub_0a773d0P14ProcessError3dP20Unk_ProcessSpawnInfo
// INFERRED: ProcessError3d Init (slot +0x60).  User id SID 0x564638a5 (string
// UNRESOLVED).
I32 sub_0a773d0(ProcessError3d* p, Unk_ProcessSpawnInfo* pInfo)
{
    if (g_1769ba0 >= 0x41) {
        sub_0a7f5b0((Process*)p);
        return 0xcf10004;
    }
    sub_0a802f0((Process*)p, 0x564638a5);
    const I32 r = sub_07dcc60(p, pInfo);
    if (r > 0)
        return r;
    p->m_timeout = 0.0f;
    p->m_message[0] = 0;
    p->field_448 = 0;
    ((U8*)&p->m_flags)[2] &= 0xfd;
    const Unk_ProcessErrorData* pData = (const Unk_ProcessErrorData*)pInfo->field_28;
    if (pData) {
        Unk_CopyErrorMessage(p->m_message, pData->m_pMessage);
        p->m_timeout = pData->m_timeout;
        if (pData->m_pLevel)
            p->field_448 = *(const U32*)((const U8*)pData->m_pLevel + 0x74);
        Unk_SetFlag40000((Process*)p, pData->m_flag);
    }
    p->m_time = sub_0c6f700() + 0.0f;
    return 0;
}

// @func 0x00a77500 sym=_Z11sub_0a77500P14ProcessError3d
// INFERRED: slot +0x80 override, returns 0.
U32 sub_0a77500(ProcessError3d* p)
{
    return 0;
}

U8*   sub_079f760(void* pTable, U32 id);   // 0x79f760 level lookup [I]
bool  sub_079bb70(U8* pLevel);             // 0x79bb70 level is ready [I]
U8*   sub_07dea90(void* pObj);             // 0x7dea90 draw object [I]
void  sub_09c7650(U8* pDraw, int mode);    // 0x9c7650
bool  sub_07a0260(void* pTable, U32 id);   // 0x7a0260

// @func 0x00a77510 sym=_Z11sub_0a77510P14ProcessError3d
// INFERRED: ProcessError3d update (slot +0x90).  Dies after the timeout, without
// field_06, while the frame flags +0x2e3d/+0x2e81 say so, or when its level is gone.
void sub_0a77510(ProcessError3d* p)
{
    void* pTable = *(void**)((U8*)&g_1524a70 + 0x48);
    if (Unk_ShowErrors())
        (void)p->m_boundFrame.GetLocatorWs();
    if (p->m_timeout > 0.0f) {
        p->m_timeout = p->m_timeout - GetProcessDeltaTime();
        if (0.0f >= p->m_timeout)
            goto kill;
    }
    if (!g_1769bb0.field_06)
        goto kill;
    {
        const U8* pGlobals = *(const U8* const*)&g_1524a70;
        if (pGlobals[0x2e3d] && !pGlobals[0x2e81])
            goto kill;
        if (p->field_448) {
            U8* pLevel = sub_079f760(pTable, p->field_448);
            if (!pLevel || !sub_079bb70(pLevel))
                goto kill;
        }
        U8* pDraw = sub_07dea90(p);
        if (pDraw) {
            sub_09c7650(pDraw, 3);
            *(float*)(pDraw + 0x60) = 0.5f;
            p->m_time = GetProcessDeltaTime() + p->m_time;
        }
        return;
    }
kill:
    sub_0a7f5b0((Process*)p);
}

// @func 0x00a77610 sym=_Z11sub_0a77610P14ProcessError3d
// INFERRED: slot +0x168 override, empty.
void sub_0a77610(ProcessError3d* p)
{
}

// @func 0x00a77620 sym=_Z11sub_0a77620P14ProcessError3d
// INFERRED: slot +0x260: SID 0xaa034712 when sub_07a0260 accepts it, else 0.
U32 sub_0a77620(ProcessError3d* p)
{
    const U32 id = 0xaa034712;
    return sub_07a0260(*(void**)((U8*)&g_1524a70 + 0x48), id) ? id : 0;
}

// @func 0x00a77650 sym=_Z11sub_0a77650P14ProcessError3d
// INFERRED: slot +0x348: pulse the draw object's colour (+0x30 = {1, g, 1, g}) and
// add {0, a/4, 0, a/4} to +0x20, a = |sin(6 t)|.
void sub_0a77650(ProcessError3d* p)
{
    U8* pDraw = sub_07dea90(p);
    if (!pDraw)
        return;
    const float a = __builtin_fabsf(sinf(p->m_time * 6.0f));
    float* pParams = *(float**)(pDraw + 0x30);
    float c = a + a;
    c = c > 0.0f ? c : 0.0f;
    c = c < 1.0f ? c : 1.0f;
    const float g = c + (1.0f - c) * 0.9f;
    pParams[12] = 1.0f;
    pParams[13] = g;
    pParams[14] = 1.0f;
    pParams[15] = g;
    const float d = a * 0.25f;
    pParams[8] += 0.0f;
    pParams[9] += d;
    pParams[10] += 0.0f;
    pParams[11] += d;
}

// @func 0x00a77700
// Static initialiser of the TU: registers "ProcessError" and "ProcessError3d".
// Written as a function, see processlist.cpp sub_0a6e9f0.
void sub_0a77700(void)
{
    static const char kName[] = "ProcessError";
    StringId32 id = StringToStringId(kName, true);
    sub_0beb8e0((Unk_TypeRecord*)g_1769a80, (void*)kName, id, ProcessError_TypeFactory, 0x10000,
                StringToStringId("Process", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, g_1769a80, g_1520448);
    static const char kName3d[] = "ProcessError3d";
    id = StringToStringId(kName3d, true);
    sub_0beb8e0((Unk_TypeRecord*)g_1769b10, (void*)kName3d, id, ProcessError3d_TypeFactory, 0x10000,
                StringToStringId("NdGameObject", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, g_1769b10, g_1520448);
}
