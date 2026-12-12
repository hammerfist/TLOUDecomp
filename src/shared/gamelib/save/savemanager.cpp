// shared/src/gamelib/save/savemanager.cpp (TU 838, 0x809880..0x80bcd2, 40 functions).
// Reconstruction by o55-gsave-2.  Path from the assert strings.
//
// SaveManager (one instance, g_saveMgr) queues save/load requests for the save worker
// (TU 839).  It owns three request slots of 0x80 bytes, each with its own SaveBuffer:
// slot 0 'SYNC' (SYNC / DUMP / SERR requests), slot 1 'PROFILE' (requests of kind 4) and slot
// 2 'TASK' (every other SAVE / LOAD).  Request() picks the slot, stores the request and moves
// an idle slot to status 1; the per-slot Update (0x80a6d0) starts it (StartProcessingRequest)
// and collects the result.  Status values: 0 none, 1 requested, 2 processing, 3/4/5 finished
// (INFERRED from the masks 0x39 / 6 and the stores in 0x80a6d0).
//
// NOT reconstructed (left out, see the report): the slot Update 0x80a6d0 (1330 bytes),
// StartProcessingRequest 0x80b230 (1534 bytes), the debug overlay 0x80ad50 (966 bytes) and the
// debug-menu builder 0x80b8a0 (756 bytes).
//
// Names with image evidence: see unk/save.h.  Everything else is a placeholder or INFERRED.
#include <stddef.h>
#include <stdint.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "unk/startup.h"     // g_1524a70, PushAllocator, PopAllocator, sub_0c7d010
#include "unk/corelib-memory.h"  // sub_0c814f0
#include "unk/process.h"     // Unk_1524a70_18 (clock frame)
#include "unk/level.h"       // Unk_GetGameIface, sub_0791a30
#include "unk/msg.h"         // sub_0c84ff0
#include "unk/memory.h"      // sub_0c823f0 (Thread::SleepMs)
#include "unk/text.h"        // sub_0be50f0, g_1a89460
#include "unk/ndlib-io.h"    // Unk_StreamingState
#include "unk/save.h"
#include "../../corelib/memory/allocator-heap.h"

static inline const uint8_t* GameIfaceBytes() { return (const uint8_t*)Unk_GetGameIface(); }
static inline int32_t CurrentFrame() { return g_1524a70.field_18->field_120.m_frame; }

SaveManager g_saveMgr;
Unk_SaveMgrOptions SaveManager::s_options;

// Request type names (.data.rel.ro 0x14e3bf0).
static const char* const s_requestTypeNames[6] = { "NONE", "SAVE", "LOAD", "SYNC", "DUMP", "SERR" };

// @func 0x00809880 sym=_ZN11SaveManagerC1Ev
SaveManager::SaveManager()
{
    m_pTaskBuffer = NULL;
    field_190 = 0;
    m_autoSaveDataId = -1;
    field_1b8 = -1;
    m_started = false;
    m_msgType = 0;
    m_msgDataId = (uint32_t)-1;
    m_pWorker = NULL;
    field_1a8 = false;
    field_1ac = -1;
    field_1b0 = false;
    field_1bc = (int32_t)0xc0000000;
}

// @func 0x00809990
void SaveManager::Init()
{
    if (GameIfaceBytes()[0x2e7d] != 0)
        return;

    sub_080bce0();

    AllocatorHeap heap(NULL);
    uint32_t size = (uint32_t)sub_0c7d010(0x5d);
    heap.sub_0c7ec20(sub_0c814f0(size, 0x5d), size);
    PushAllocator((Unk_Allocator*)&heap, "", 0, "");

    Unk_SaveWorker* pWorker = (Unk_SaveWorker*)operator new(sizeof(Unk_SaveWorker));
    sub_080c360(pWorker);
    m_pWorker = pWorker;

    m_slots[0].Init(m_pWorker, 0, 0, 0x414, "SYNC");
    m_slots[1].Init(m_pWorker, 1, g_16473e4, 0x1014, "PROFILE");
    m_slots[2].Init(m_pWorker, 2, g_16473e0, 0x39800, "TASK");

    PopAllocator();
    m_pTaskBuffer = m_slots[2].m_pBuffer;
    field_1bc = (int32_t)0xc0000000;
}

// @func 0x00809be0
void Unk_SaveMgrSlot::Init(Unk_SaveWorker* pWorker, int32_t type, uint32_t id, uint32_t size,
                           const char* name)
{
    m_pWorker = pWorker;
    m_type = type;
    m_id = id;
    m_size = size;
    m_pBuffer = new SaveBuffer(id, size);
    strncpy(m_name, name, sizeof(m_name));
    m_name[sizeof(m_name) - 1] = '\0';
    m_currentStory = g_1647abc;
    m_status = 0;
}

// @func 0x00809c60
// Drains the queue before the save system is shut down.
void SaveManager::Shutdown()
{
    while (IsBusy()) {
        Update();
        sub_0c823f0(10);
    }
    if (GameIfaceBytes()[0x2e7d] == 0)
        sub_080c340();
}

// @func 0x00809cf0
bool SaveManager::IsBusy()
{
    if (!m_pWorker)
        return false;
    return m_slots[0].IsBusy() || m_slots[1].IsBusy() || m_slots[2].IsBusy();
}

// @func 0x00809d40
void SaveManager::Update()
{
    if (!m_pWorker)
        return;

    if (!m_started) {
        m_started = true;
        // INFERRED: product-config bit 3 selects the second story.
        if (((const uint8_t*)sub_09b0ec0(Unk_GetGameIface()))[0x1cc] & 8)
            sub_0810aa0(g_1647ac4);
        else
            sub_0810aa0(g_1647ac0);
        Request(3, g_1647abc, -1, 0, 0, -1, false);
        Request(2, g_1647ac0, 10, 4, 4, -1, false);
        Request(2, sub_0810ac0(), 13, 4, 0, -1, false);
    }

    if (m_msgType != 0)
        ShowMessage(m_msgType, m_msgDataId);

    m_slots[0].Update(this);
    m_slots[1].Update(this);
    m_slots[2].Update(this);

    float target = 0.0f;
    if (m_slots[2].IsBusy() && m_slots[2].m_currentDataId == 12)
        target = 0.9f;
    m_fade.sub_0ab02a0(target);
}

// @func 0x00809ef0
bool SaveManager::sub_0809ef0()
{
    if (!m_pWorker)
        return false;
    return sub_080cb60(m_pWorker);
}

// @func 0x00809f10
// INFERRED: enough time has passed since the last auto-save (g_15206f8 seconds of 300 ticks).
bool SaveManager::sub_0809f10()
{
    return CurrentFrame() - field_1bc >= (int32_t)(g_15206f8 * 300.0f);
}

// @func 0x00809f50
void SaveManager::sub_0809f50()
{
    field_1bc = CurrentFrame();
}

// @func 0x00809f70
bool SaveManager::sub_0809f70()
{
    if (!m_pWorker)
        return false;
    return sub_0791a30();
}

// @func 0x00809f90
void SaveManager::sub_0809f90(Unk_StreamingState* pState)
{
    if (sub_0809f70())
        pState->RegisterStreamingSystem(0);
}

// @func 0x00809fd0
void SaveManager::sub_0809fd0(int32_t kind, int32_t dataId)
{
    if (kind == 3)
        field_1b0 = true;
    else if (kind == 2)
        field_1ac = dataId;
}

// @func 0x00809ff0
// Issues the requests deferred by sub_0809fd0, once.
void SaveManager::sub_0809ff0()
{
    if (field_1a8)
        return;
    field_1a8 = true;

    if (field_1b0) {
        Request(5, g_1647abc, -1, 0, 0, -1, false);
        field_1b0 = false;
    }
    if (field_1ac == -1)
        return;
    if (field_1ac == 10)
        Request(2, g_1647ac0, 10, 4, 4, -1, false);
    else
        Request(2, sub_0810ac0(), field_1ac, 0, 0, -1, false);
    field_1ac = -1;
}

// @func 0x0080a110
bool SaveManager::Request(int32_t type, Unk_SaveStoryId story, int32_t dataId, uint32_t flags,
                          int32_t kind, int32_t arg, bool justCompleted)
{
    if (Unk_GetGameIface()->vf_30())
        return false;
    if (GameIfaceBytes()[0x2e7d] != 0)
        return false;

    // SYNC / DUMP / SERR use slot 0; SAVE / LOAD use the PROFILE slot for kind 4, else TASK.
    uint32_t index = (type >= 3 && type <= 5) ? 0 : (kind == 4 ? 1 : 2);
    Unk_SaveMgrSlot* pSlot = &m_slots[index];

    const char* typeName = (type >= 0 && type < 6) ? s_requestTypeNames[type] : "????";
    sub_080a2b0("SaveManager [%s] %s %s Requested [dataId %d]\n", pSlot->m_name, typeName,
                sub_080f3a0(story), dataId);

    Unk_SaveRequest request(flags, type, story, dataId, kind, arg, CurrentFrame(), justCompleted);
    pSlot->SetRequest(request);
    return true;
}

// @func 0x0080a2b0
void sub_080a2b0(const char* fmt, ...)
{
    va_list args;
    char buf[0x200];
    va_start(args, fmt);
    vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
}

// @func 0x0080a370
void sub_080a370(const char* fmt, ...)
{
    if (SaveManager::s_options.field_01) {
        va_list args;
        char buf[0x200];
        va_start(args, fmt);
        vsnprintf(buf, sizeof(buf), fmt, args);
        va_end(args);
    }
}

// @func 0x0080a440
void sub_080a440(const char* fmt, ...)
{
    va_list args;
    char buf[0x200];
    va_start(args, fmt);
    vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    sub_0c84ff0(0x19, 1);
    sub_0c84ff0(0x19, 0);
}

// @func 0x0080a520
void SaveManager::sub_080a520()
{
    Request(2, sub_0810ac0(), 13, 4, 0, -1, false);
}

// @func 0x0080a570
// Builds a localized message ('%s %s' of a text-db string and a '(%s %i)' / '(%s)' suffix),
// turns backslashes into line breaks and clears the pending message.  The text is not
// passed on (INFERRED: the display call is compiled out).
void SaveManager::ShowMessage(uint32_t msg, uint32_t dataId)
{
    char suffix[0x100];
    char text[0x200];

    if (dataId <= 9)
        snprintf(suffix, sizeof(suffix), "(%s %i)", sub_0be50f0(&g_1a89460, 0xad6fb088), dataId + 1);
    else if (dataId == 10)
        snprintf(suffix, sizeof(suffix), "(%s)", sub_0be50f0(&g_1a89460, 0x29435a29));
    else
        suffix[0] = '\0';

    switch (msg) {
    case 1:
        snprintf(text, sizeof(text), "%s %s", sub_0be50f0(&g_1a89460, 0xf0272ffa), suffix);
        break;
    case 2:
        snprintf(text, sizeof(text), "%s %s", sub_0be50f0(&g_1a89460, 0xad17ae0f), suffix);
        break;
    case 3:
        if (dataId <= 9)
            snprintf(text, sizeof(text), "%s %s", sub_0be50f0(&g_1a89460, 0xa82c4a48), suffix);
        else
            snprintf(text, sizeof(text), "%s %s", sub_0be50f0(&g_1a89460, 0xa8021d8d), suffix);
        break;
    }
    text[sizeof(text) - 1] = '\0';

    for (char* p = strchr(text, '\\'); p; p = strchr(text, '\\'))
        *p = '\n';

    m_msgType = 0;
    m_msgDataId = (uint32_t)-1;
}

// @func 0x0080ac10
void SaveManager::sub_080ac10()
{
    SaveBuffer* pBuffer = m_slots[1].m_pBuffer;
    ApplyToAudioSettings(&pBuffer);
}

// @func 0x0080ac40
void Unk_SaveMgrSlot::SetRequest(const Unk_SaveRequest& request)
{
    if (SaveManager::s_options.field_01)
        sub_080a370("SaveManager [%s] SetRequest() ****\n", m_name);
    m_request = request;
    if (IsIdle())
        SetStatus(1);
}

// @func 0x0080ace0
bool SaveManager::sub_080ace0()
{
    if (m_slots[0].m_status == 2 || m_slots[1].m_status == 2)
        return true;
    return m_slots[2].m_status == 2;
}

// @func 0x0080ad00
// Called by the script native 'auto-save-in-progress'.
bool SaveManager::sub_080ad00()
{
    if (!m_pWorker)
        return false;
    if (m_slots[0].IsBusy())
        return true;
    if (m_slots[2].IsBusy())
        return m_slots[2].m_currentDataId == m_autoSaveDataId;
    return false;
}

// @func 0x0080b120
void SaveManager::sub_080b120(Unk_WindowContext* pWin)
{
    m_fade.sub_0ab02f0(pWin);   // pWin passed through in rsi [V 0x80b127]
}

// @func 0x0080b130
int SaveManager::sub_080b130(uint32_t slot)
{
    const Unk_SaveMgrSlot& s = m_slots[slot];
    if (s.m_status == 1 || s.m_status == 2)
        return 1;
    if (s.m_status == 3 || s.m_status == 4)
        return 4;
    if (s.m_status == 5)
        return 2;
    return s.m_result;
}

// @func 0x0080b170
bool SaveManager::sub_080b170(bool a1)
{
    return RestoreActiveTaskAndGameClocks(&m_pTaskBuffer, a1);
}

// @func 0x0080b180
int SaveManager::sub_080b180()
{
    if (!m_pWorker)
        return 0;
    return sub_08109a0(m_pWorker);
}

// @func 0x0080b1a0
int SaveManager::sub_080b1a0()
{
    if (!m_pWorker)
        return 0;
    return sub_0810080(m_pWorker);
}

// @func 0x0080b1c0
int SaveManager::sub_080b1c0()
{
    if (!m_pWorker)
        return 0;
    return sub_08109b0(m_pWorker);
}

// @func 0x0080b1e0
int SaveManager::sub_080b1e0(uint32_t mask)
{
    if (!m_pWorker)
        return 0;
    return sub_08109d0(m_pWorker, mask);
}

// @func 0x0080b200
bool SaveManager::sub_080b200()
{
    return m_autoSaveDataId != -1;
}

// @func 0x0080b210
void SaveManager::sub_080b210(int32_t dataId)
{
    field_1b8 = m_autoSaveDataId;
    m_autoSaveDataId = dataId;
}

// @func 0x0080b830
void Unk_SaveMgrSlot::SetStatus(int32_t status)
{
    if (SaveManager::s_options.field_01)
        sub_080a370("SaveManager [%s] SetStatus(): %d -> %d\n", m_name, m_status, status);
    m_status = status;
}

// @func 0x0080b880
int SaveManager::sub_080b880()
{
    return m_pWorker->field_c4;
}

// @func 0x0080b890
SaveBuffer** SaveManager::sub_080b890()
{
    return &m_pTaskBuffer;
}

// @func 0x0080bba0 sym=_GLOBAL__sub_I_savemanager.cpp
// Static initialiser: constructs g_saveMgr and SaveManager::s_options (compiler-generated from
// the two definitions at the top of this file).
