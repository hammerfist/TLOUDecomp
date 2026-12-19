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
    for (int i = 0; i < 3; i++)
        if (m_slots[i].IsBusy())
            return true;
    return false;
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
    if (kind == 2)
        field_1ac = dataId;
    else if (kind == 3)
        field_1b0 = true;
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
    for (int i = 0; i < 3; i++)
        if (m_slots[i].m_status == 2)
            return true;
    return false;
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
    // Q14: Read the status once for the range checks.
    const auto status = s.m_status;
    if (status == 1 || status == 2)
        return 1;
    if (status == 3 || status == 4)
        return 4;
    if (status == 5)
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
int SaveManager::sub_080b1c0(uint32_t mask)
{
    if (!m_pWorker)
        return 0;
    return sub_08109b0(m_pWorker,mask);
}

// @func 0x0080b1e0
int SaveManager::sub_080b1e0(uint32_t mask)
{
    if (!m_pWorker)
        return 0;
    return sub_08109d0(m_pWorker, mask);
}

// @func 0x0080b200
// The story mask (1u << story id) is passed by every caller [V 0x30e68e, 0x30f06e, 0x37a31a] and not read.
bool SaveManager::sub_080b200(uint32_t)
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



// @func 0x0080b8a0
Unk_DMenu* sub_080b8a0() {
    auto menu=(Unk_DMenu*)operator new(0xb0);
    sub_0a2d900(menu,"Save Data",0,0);
    auto toggle=[menu](const char* title,bool* value) {
        auto item=(Unk_DMenuItem*)operator new(0xa0);
        sub_0a29830(item,title,value);
        sub_0a2dcc0(menu,item);
    };
    auto& options=SaveManager::s_options;
    toggle("Disable Save System",&options.m_disable);
    toggle("Verbose Logging",&options.field_01);
    toggle("Debug Logging (Trace)",&options.field_02);
    toggle("Never Delete GameData Saves",&options.field_04);
    static const struct { const char* text; int value; } entries[]={
        {"DISABLED",0},{"ForceNotFound",1},{"ForceBrokenOnMount",2},
        {"ForceUsrDataOpenFailure",3},{"ForceUsrDataReadWriteFailure",4},
        {"ForceIconIdOpenFailure",5},{"ForceIconIdWriteFailure",6},
        {"ForceCryptFailure",7},{"ForceInhibit",8},{"ForceNoSpace",9},
        {"ForceOmitGameData",10},{"ForceOmitGameDataBackup",11},
        {"ForceCorruptGameData",12},{"ForceCorruptGameDataBackup",13},
        {"ForcePowerLossOnGameData",14},{"ForcePowerLossOnGameDataBackup",15},{nullptr,0}
    };
    auto item=(Unk_DMenuItem*)operator new(0xc0);
    sub_0a29d30(item,"Force Failure (TEST ERROR HANDLING)",entries,sub_0a29e90,
                 (U64)&options.field_0c,0,0);
    sub_0a2dcc0(menu,item);
    return menu;
}
extern void* g_1a7bc10[];
void sub_0ba5500(void*);
int sub_0bacdb0(uint32_t,const char*,float);
void sub_0bade40(Unk_WindowContext*,uint32_t,const char*,float,float,float,float,...);
static float saveLineHeight() {
    if (!g_1a7bc10[0]) {
        Unk_AllocContext ctx={19};
        PushAllocator(&ctx,"",0,"");
        void* p=operator new(48);
        sub_0ba5500(p);
        g_1a7bc10[0]=p;
        PopAllocator();
    }
    U32 metrics=*(U32*)((U8*)g_1a7bc10[0]+28);
    return float((metrics&65535)+(metrics>>16));
}

// @func 0x0080ad50
void sub_080ad50(SaveManager* mgr,Unk_WindowContext* win) {
    if (GameIfaceBytes()[0x2e87] || !GameIfaceBytes()[0x2e81]) return;
    int slot=mgr->m_autoSaveDataId;
    const char* label=nullptr;
    unsigned color=0xff0000ff;
    int number=0;
    switch (slot) {
    case -1: label="NO SAVE GAME ACTIVE"; break;
    case 10: label="AUTO-SAVING TO PROFILE?"; break;
    case 12: label="USER TO CHOOSE AUTO-SAVE SLOT"; color=0xff00ffff; break;
    case 13: label="AUTO-SAVE TO LATEST TASK"; color=0xff00ffff; break;
    default:
        color=0xff00ff00;
        if (unsigned(slot)<10) { label="AUTO-SAVE SLOT %d"; number=slot+1; }
    }
    float& scale=*(float*)&g_153d930;
    float x=*(int*)((U8*)&g_179f820+68)-float(unsigned(sub_0bacdb0(0,label,scale)-int(28*scale)));
    float y=*(int*)((U8*)&g_179f820+64)+8*saveLineHeight();
    sub_0bade40(win,color,label,x,y,scale,scale,number);
    y+=saveLineHeight();
    bool suspended=g_saveMgr.m_pWorker && sub_0791a30();
    sub_0bade40(win,suspended?0xff0000ff:0xff00ff00,suspended?"PLAYGO SUSPENDED\n":"PLAYGO ACTIVE\n",
                 x,y,scale,scale);
    y+=saveLineHeight();
    sub_0bade40(win,~0u,"Fade %.3f\n",x,y,scale,scale,*(float*)(g_181a770+0x38c));
    y+=saveLineHeight();
    sub_0bade40(win,~0u,"Vol Samples %u\n",x,y,scale,scale,*(unsigned*)(g_181a770+0x10c));
}
#include "unk/assert.h"
struct Unk_SaveInput {
    const void* data;
    const char *title,*subtitle,*detail,*name;
    int value;
    uint8_t flag;
};
bool sub_080c880(Unk_SaveWorker*,void*,int,const Unk_SaveStoryId&,int,unsigned,const Unk_SaveInput*);
bool sub_080cbc0(Unk_SaveWorker*,void*);
int sub_080cbf0(Unk_SaveWorker*);
#define SAVE_MGR_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/save/savemanager.cpp"
static inline int workerInt(Unk_SaveWorker* w,unsigned offset) {
    return *(int*)((uint8_t*)w+offset);
}
static inline const Unk_SaveSlot& asSlot(const Unk_SaveStoryId& s) {
    return reinterpret_cast<const Unk_SaveSlot&>(s);
}

// @func 0x0080a6d0
void Unk_SaveMgrSlot::Update(SaveManager* mgr) {
    if (m_status==1) {
        for (auto& s:mgr->m_slots) if (s.m_status==2) return;
        if (SaveManager::s_options.field_01)
            sub_080a370("SaveManager [%s] StartProcessingRequest() ****\n",m_name);
        SetStatus(StartProcessingRequest()?2:3);
        return;
    }
    if (m_status!=2) return;
    m_result=workerInt(m_pWorker,12);
    if (m_result==1) return;
    SetStatus(m_request.m_frame>m_startFrame ? 1:0);
    if (m_currentType==3) sub_080a2b0("SaveManager [%s] SYNC finished\n",m_name);
    else if (m_currentType==1) {
        if (m_result==2) {
            sub_080a2b0("SaveManager [%s] Save succeeded [dataId %d]\n",m_name,sub_080cbf0(m_pWorker));
            if (m_type==2) g_saveMgr.sub_080b210(sub_080cbf0(m_pWorker));
            sub_080cbc0(m_pWorker,m_pBuffer->m_buffer);
        } else if (m_result==3)
            sub_080a2b0("SaveManager [%s] Save canceled [dataId %d]\n",m_name,workerInt(m_pWorker,20));
        else if (m_result==4) {
            if (m_currentDataId==10) g_saveMgr.ShowMessage(2,workerInt(m_pWorker,20));
            sub_080a440("SaveManager [%s] Save failed [dataId %d]\n",m_name,workerInt(m_pWorker,20));
        }
    } else if (m_currentType==2 && m_result==2) {
        ScopedTempAllocator temp("",0,"");
        SaveBuffer buffer(m_id,m_size);
        SaveBuffer* ptr=&buffer;
        if (!sub_080cbc0(m_pWorker,buffer.m_buffer)) { SetStatus(4); return; }
        if (ApplyToGameState(&ptr,asSlot(m_currentStory)) || (!field_58 && ApplyToAudioSettings(&ptr))) {
            m_pBuffer->CopyFrom(buffer);
            if (m_type==2) {
                g_saveMgr.sub_080b210(sub_080cbf0(m_pWorker));
                RECON_ASSERTF(g_saveMgr.m_autoSaveDataId!=-1,
                    "g_saveMgr.m_autoSaveDataId != SaveWorker::kDataIdInvalid",SAVE_MGR_FILE,"Update",0x30b,"SaveWorker returned an invalid data id! Auto-saves will be broken! Tell Jason G.");
            }
            sub_080a2b0("SaveManager [%s] LOAD succeeded [dataId %d]\n",m_name,sub_080cbf0(m_pWorker));
        } else {
            sub_080a440("SaveManager [%s] LOAD failed. Invalid save data [dataId %d]\n",m_name,sub_080cbf0(m_pWorker));
            g_saveMgr.ShowMessage(1,sub_080cbf0(m_pWorker));
            SetStatus(4);
        }
    } else if (m_currentType==2) {
        sub_080a440("SaveManager [%s] LOAD failed\n",m_name);
        bool show=false;
        if (m_type==1) show=sub_0810080(m_pWorker)!=0;
        else if (m_type==2 && field_58) {
            CreateFromGameState(&mgr->m_pTaskBuffer,1,asSlot(m_currentStory),-1,false);
            mgr->m_autoSaveDataId=-1;
            show=sub_08109d0(m_pWorker,1u<<(m_currentStory.m_value&31)) && m_result==4;
        } else if (m_type==2 && m_result==4) {
            if (m_currentDataId==12) show=true;
            else mgr->m_autoSaveDataId=-1;
        }
        if (show) g_saveMgr.ShowMessage(1,workerInt(m_pWorker,20));
    }
    m_currentStory=g_1647abc;
}

// @func 0x0080b230
bool Unk_SaveMgrSlot::StartProcessingRequest() {
    m_currentType=m_request.m_type;
    m_currentDataId=m_request.m_dataId;
    m_currentStory=m_request.m_story;
    m_startFrame=CurrentFrame();
    field_58=false;
    Unk_SaveInput input={};
    // Each operation has its own message, used for both the assert and the log line.
    auto start=[&](int id,int line,const char* failed) {
        if (sub_080c880(m_pWorker,m_name,m_request.m_type,m_request.m_story,id,m_pBuffer->m_size,&input))
            return true;
        RECON_ASSERTF(SaveManager::s_options.m_disable,"SaveManager::s_options.m_disable",
                      SAVE_MGR_FILE,"StartProcessingRequest",line,failed,m_name);
        sub_080a440(failed,m_name);
        return false;
    };
    if (m_currentType>=3 && m_currentType<=5) return start(-1,0x264,"SaveManager [%s] SYNC Failed to start the SaveWorker\n");
    if (m_currentType!=1 && m_currentType!=2) return true;
    RECON_ASSERT(m_currentStory.m_value!=g_1647abc.m_value || m_currentDataId==10,
                 "m_currentStory != SaveWorker::STORY_INVALID || m_currentDataId == SaveWorker::kDataIdProfile",
                 SAVE_MGR_FILE,"StartProcessingRequest",m_currentType==1?0x20d:0x254);
    if (m_currentType==2) {
        if (!start(m_currentDataId,0x258,"SaveManager [%s] LOAD Failed to start the SaveWorker\n")) return false;
        field_58=(m_request.m_flags&4)!=0;
        return true;
    }
    ScopedTempAllocator temp("",0,"");
    SaveBuffer buffer(m_id,m_size);
    SaveBuffer* ptr=&buffer;
    int result=CreateFromGameState(&ptr,m_request.m_kind,asSlot(m_request.m_story),
                                   m_request.m_arg,m_request.m_justCompleted);
    if (result) {
        RECON_ASSERTF(result==1 && !m_request.m_justCompleted,
                     "result == NdSaveDataInterface::CFGS_NO_CURRENT_TASK && !m_request.m_justCompleted",
                     SAVE_MGR_FILE,"StartProcessingRequest",0x215,"CreateFromGameState() failed unexpectedly!");
        sub_080a440("SaveManager [%s] SAVE Failed because the current state of the game is invalid\n",m_name);
        return false;
    }
    bool dlc=((U8*)sub_09b0ec0(Unk_GetGameIface()))[0x1cc]&8;
    input.title=sub_0be50f0(&g_1a89460,dlc?0x9370719d:0x9b9c944d);
    input.data=buffer.m_buffer;
    input.detail=(char*)buffer.m_header+20;
    uint32_t task=0;
    buffer.GetValue(0xe498e69a,&task);
    input.value=task;
    input.flag=*(int*)(*(U8**)((U8*)&g_1524a70+0x98)+8)!=0;
    if (m_type==1 || m_type==2)
        input.subtitle=sub_0be50f0(&g_1a89460,m_type==1?0x29435a29:0xad6fb088);
    uint32_t chapter;
    if (!buffer.GetValue(0xff11a279,&chapter) || m_type==1) chapter=0;
    char icon[128];
    snprintf(icon,sizeof icon,m_request.m_story.m_value==g_1647ac4.m_value && m_type!=1 ?
             "SPDLC1_%d.PNG":"%d.PNG",int(chapter));
    input.name=icon;
    return start(m_request.m_dataId,0x24c,"SaveManager [%s] SAVE Failed to start the SaveWorker\n");
}
