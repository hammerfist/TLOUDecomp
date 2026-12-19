// Provisional declarations for shared/src/gamelib/save (savebuffer.cpp TU 835,
// savegui.cpp TU 840, savestatemachine.cpp TU 990, and the TU 839 helpers they call).
// NOT an original header.  Owner: o55-gsave-1.
//
// Evidence tags: [V] read/written as described, [N] name from image text (assert
// strings), [I] inferred.
#pragma once

#include <stddef.h>
#include <stdint.h>

#include "unk/ndlib-io.h"    // Unk_FileWriter_a4cd20

struct Unk_BitStream;        // unk/ndlib-util.h
struct Unk_SaveDataDirName;  // unk/sce-savedata.h

// ---------------------------------------------------------------------------
// savebuffer.cpp (TU 835).  Class name and Header/m_buffer/m_size/m_cur are [N]
// (assert strings); everything else is [I].
// ---------------------------------------------------------------------------
class SaveBuffer
{
public:
    // 0x414 bytes at the start of m_buffer.  [V offsets; roles I]
    struct Header
    {
        uint32_t m_checksum;            // +0x000 sub_0c68740(&m_usedSize, m_usedSize - 4, 0)
        uint32_t m_usedSize;            // +0x004 bytes in use, header included
        uint32_t m_id;                  // +0x008 copy of SaveBuffer::m_id, checked on read
        uint32_t m_numValues;           // +0x00c key/value entries after the header
        uint32_t m_numChunks;           // +0x010 chunks after the key/value entries
        char     m_description[0x400];  // +0x014 text appended by WriteToDescription
    };

    // 8-byte key/value entry.  [V: key compared as the low dword, value is the high dword]
    struct Value
    {
        uint32_t m_key;
        uint32_t m_value;
    };

    // 8-byte chunk header; the chunk data that follows is m_elemSize * m_count bytes.
    // [V: key is the high dword; the two low words are multiplied]  INFERRED field order.
    struct ChunkHeader
    {
        uint16_t m_elemSize;
        uint16_t m_count;
        uint32_t m_key;
    };

    SaveBuffer(uint32_t id, uint32_t size);
    SaveBuffer(uint32_t id, uint32_t size, uint8_t* buffer);

    void Reset();
    void DebugSetBuffer(uint8_t* buffer);
    void CopyFrom(const SaveBuffer& src);

    bool IsValid();
    bool FindChunk(uint32_t key, ChunkHeader* pChunk);
    bool Skip(uint32_t size);
    bool GetValue(uint32_t key, uint32_t* pValue);
    bool FindValue(uint32_t key, Value* pValue);
    bool SetValue(uint32_t key, uint32_t value);
    bool Read(void* dst, uint32_t size);

    void Finalize();
    void WriteToDescription(const char* format, ...);
    void Write(const void* data, uint32_t size);
    void Write(const SaveBuffer& src);
    void WriteValue(const Value& value);
    void WriteChunkHeader(const ChunkHeader& chunk);
    void Write(const Unk_BitStream& stream);

    uint32_t m_id;       // +0x00 INFERRED name: stored in Header::m_id
    uint32_t m_size;     // +0x04 [N] capacity of m_buffer
    uint8_t* m_buffer;   // +0x08 [N]
    Header*  m_header;   // +0x10 [I] always m_buffer viewed as the header
    uint8_t* m_cur;      // +0x18 [N] read/write cursor
};

// Log file used by the save-data dump code; a file writer bound to the engine file system.
// Class name UNRESOLVED.
class Unk_SaveLog
{
public:
    Unk_SaveLog();
    void Open(const char* name);

    Unk_FileWriter_a4cd20 m_writer;   // +0x00
};

// ---------------------------------------------------------------------------
// TU 839 (no source path; save manager area)
// ---------------------------------------------------------------------------
const char* sub_080c170(int err);   // 0x080c170 [I] text for an SCE error code (snprintf into a buffer)

// ---------------------------------------------------------------------------
// savegui.cpp (TU 840).  Function names [N] (assert strings); parameter roles [I].
// ---------------------------------------------------------------------------
int  sub_0810b10();   // 0x0810b10 initialise the dialog system once (0 or the error)
void sub_0810b40();   // 0x0810b40 terminate it if initialised
bool sub_0810b70();   // 0x0810b70 initialised?
void OpenDialogList(uint32_t dispType, int32_t userId, const Unk_SaveDataDirName* dirNames,
                    uint32_t dirNameCount, void* iconBuf, size_t iconSize);              // 0x0810b80
void OpenDialogConfirm(uint32_t dispType, int32_t userId, const Unk_SaveDataDirName* dirName,
                       uint32_t sysMsgType);                                              // 0x0810d60
void OpenDialogConfirm(uint32_t dispType, int32_t userId, const Unk_SaveDataDirName* dirName,
                       const char* message);                                              // 0x0810f00
void OpenDialogProgressBar(uint32_t dispType, int32_t userId, const Unk_SaveDataDirName* dirName,
                           void* iconBuf, size_t iconSize);                               // 0x08110a0
void OpenDialogError(uint32_t dispType, int32_t userId, const Unk_SaveDataDirName* dirName,
                     int32_t errorCode, void* iconBuf, size_t iconSize);                  // 0x0811290
void OpenDialogSystemMessage(uint32_t dispType, int32_t userId, const Unk_SaveDataDirName* dirName,
                             uint32_t sysMsgType, uint64_t value, void* iconBuf,
                             size_t iconSize);                                            // 0x0811480
void OpenDialogUserMessage(uint32_t dispType, int32_t userId, const Unk_SaveDataDirName* dirName,
                           const char* message, uint64_t unused, void* iconBuf,
                           size_t iconSize);                                              // 0x0811690

// ---------------------------------------------------------------------------
// savestatemachine.cpp (TU 990).  Two state machines (sizes 0x70 and 0x78, created with
// operator new by sub_080c360 and stored at +0x128 / +0x130 of the save manager) share
// the layout below up to +0x68; their Update functions (0x967de0 "Load: ...",
// 0x968bb0 "Save: ...") assert 'm_fileHandle == 0' on +0x60 and 'm_isMounted' on +0x09.
// INFERRED: a common base class whose out-of-line members (0x967c70..0x967d50, no
// callers except 0x967d50) are inlined into the two derived classes' members.
// Class names UNRESOLVED ("SaveStateMachine" appears in an assert message of both
// updates but cannot be tied to one class).
// ---------------------------------------------------------------------------
class Unk_SaveSmBase
{
public:
    explicit Unk_SaveSmBase(void* pOwner);                   // 0x0967c70
    void Start(bool arg);                                    // 0x0967ca0
    void sub_0967cc0(uint32_t a, int32_t b);                 // 0x0967cc0 state step 6
    int  OpenFile(const char* path, uint32_t flags);         // 0x0967cd0 [I]
    void CloseFile();                                        // 0x0967cf0 [I]
    void ReleaseFileOp();                                    // 0x0967d20 [I]
    bool IsBusy() const;                                     // 0x0967d50 [I]

    void*    m_pOwner;       // +0x00 [V] save manager (sub_080c360 passes itself)
    bool     field_08;       // +0x08 [V]
    bool     m_isMounted;    // +0x09 [N] assert 'm_isMounted' tests this byte
    bool     field_0a;       // +0x0a [V] IsBusy returns true when set
    bool     field_0b;       // +0x0b [V] Start argument
    uint32_t m_state;        // +0x0c [V][I] 0 and 0x11 are idle states
    int32_t  field_10;       // +0x10 [V] -1 / 10 initially
    uint32_t field_14;       // +0x14 [V][I] sub-step (INFERRED: m_fileStep)
    uint32_t field_18;       // +0x18 [V]
    uint8_t  pad_1c[0x44];
    int32_t  m_fileHandle;   // +0x60 [N] assert 'm_fileHandle == 0'
    int32_t  field_64;       // +0x64 [V] async file op handle
};

// sizeof 0x70 (sub_080c360).  "Load:" update 0x967de0.
class Unk_SaveSmLoad : public Unk_SaveSmBase
{
public:
    explicit Unk_SaveSmLoad(void* pOwner);                   // 0x0967d70
    void Start(bool arg, bool arg2);                         // 0x0967d90
    void sub_0967dc0(int32_t a, uint32_t b);                 // 0x0967dc0 state 9

    bool    field_68;        // +0x68 [V] Start argument (INFERRED: loading during boot)
    uint8_t pad_69[7];
};

// sizeof 0x78 (sub_080c360).  "Save:" update 0x968bb0.
class Unk_SaveSmSave : public Unk_SaveSmBase
{
public:
    explicit Unk_SaveSmSave(void* pOwner);                   // 0x0968b30
    void Start(bool arg);                                    // 0x0968b60
    void sub_0968b90(int32_t a, uint32_t b);                 // 0x0968b90 state 9
    uint64_t sub_0969e50() const;                            // 0x0969e50 field_68 * 0x8000

    uint64_t field_68;       // +0x68 [V]
    bool     field_70;       // +0x70 [V]
    uint8_t  pad_71[7];
};

// ---------------------------------------------------------------------------
// savemanager.cpp (TU 838), appended by o55-gsave-2.
// Names [N]: SaveManager ('SaveManager [%s] ...' log text, 'SaveManager::s_options.m_disable'
// assert), g_saveMgr and m_autoSaveDataId ('g_saveMgr.m_autoSaveDataId != ...' assert),
// m_currentStory / m_currentDataId / m_request / m_justCompleted (asserts in
// StartProcessingRequest), SetRequest / SetStatus (their log text), Update (assert function
// name in 0x80a6d0), StartProcessingRequest.  Everything else is a placeholder or [I].
// ---------------------------------------------------------------------------
struct Unk_ProductConfig;      // unk/startup.h
class  Unk_GameIface;          // unk/level.h
struct Unk_StreamingState;     // unk/ndlib-io.h

// 4-byte story value.  Always passed by value through a temporary whose address is passed,
// so its copy operations are non-trivial; the default value is -1 (SaveManager constructor
// 0x809880).  INFERRED: the same type as ndsavedata.cpp's local Unk_SaveSlot (the request's
// story is what StartProcessingRequest passes to CreateFromGameState).
struct Unk_SaveStoryId
{
    Unk_SaveStoryId() : m_value(-1) {}
    Unk_SaveStoryId(const Unk_SaveStoryId& other) : m_value(other.m_value) {}
    Unk_SaveStoryId& operator=(const Unk_SaveStoryId& other) { m_value = other.m_value; return *this; }

    int32_t m_value;
};

// Story values in .bss (written outside this TU).  g_1647abc is compared with the request
// story under the assert text 'm_currentStory != SaveWorker::STORY_INVALID' (INFERRED:
// SaveWorker::STORY_INVALID); g_1647ac0 / g_1647ac4 are picked by product-config bit 3 (+0x1cc)
// and the latter selects the 'SPDLC1_%d.PNG' icon name (INFERRED: main game / DLC story).
extern Unk_SaveStoryId g_1647abc;
extern Unk_SaveStoryId g_1647ac0;
extern Unk_SaveStoryId g_1647ac4;

extern uint32_t g_16473e0;     // ndsavedata.cpp: buffer id of the TASK slot
extern uint32_t g_16473e4;     // ndsavedata.cpp: buffer id of the PROFILE slot
extern float    g_15206f8;     // seconds between auto-saves? (x 300 ticks, 0x809f10) [I]

// ndsavedata.cpp (TU 836) entry points called here (definitions there).
bool ApplyToAudioSettings(void* a0);                        // 0x0809240
// [V] 0x3119d7 tests AL through both tail calls. Slot +0x38 of vt_14d65c8
// returns false at 0x6d0238 / 0x6d03a1 and true at 0x6d036e.
bool RestoreActiveTaskAndGameClocks(void* a0, bool a1);     // 0x08092b0

// Save worker (TU 839, 0x568 bytes, constructed by sub_080c360).  'SaveWorker' is the class
// named by the log text 'Failed to start the SaveWorker' printed after sub_080c880 fails; the
// tie between that name and this object is INFERRED, so the type keeps a placeholder name.
struct Unk_SaveWorker
{
    uint8_t pad_000[0xc4];
    int32_t field_c4;          // +0xc4 [V] returned by SaveManager::sub_080b880
    uint8_t pad_0c8[0x568 - 0xc8];
};

// TU 839 functions called by TU 838.  Roles [I].
void            sub_080bce0();                                    // 0x080bce0 save-data system init
void            sub_080c340();                                    // 0x080c340 unload save-data module, terminate
void            sub_080c360(Unk_SaveWorker* self);                // 0x080c360 constructor
bool            sub_080cb60(Unk_SaveWorker* self);                // 0x080cb60 either state machine busy
int             sub_08109a0(Unk_SaveWorker* self);                // 0x08109a0 returns 0
int             sub_08109b0(Unk_SaveWorker* self,uint32_t mask);                // 0x08109b0
int             sub_08109d0(Unk_SaveWorker* self, uint32_t mask); // 0x08109d0
int             sub_0810080(Unk_SaveWorker* self);                // 0x0810080 byte +0xd7
const char*     sub_080f3a0(const Unk_SaveStoryId& story);        // 0x080f3a0 story name or '???'
Unk_SaveStoryId sub_0810aa0(Unk_SaveStoryId story);               // 0x0810aa0 set current story, return the old one
Unk_SaveStoryId sub_0810ac0();                                    // 0x0810ac0 current story

// 4-byte value at SaveManager+0x180 (TU 1244, no source path): constructor zeroes it,
// sub_0ab02a0 moves it towards the target by a frame-time step.  Class name UNRESOLVED.
struct Unk_SaveFade
{
    Unk_SaveFade();                 // 0x0ab0290 (sub_0ab0290)
    void sub_0ab02a0(float target); // 0x0ab02a0
    // Draws the fade as a full-screen rectangle.  The window context is the second argument:
    // 0xab02f0 reads it from rsi and sub_080b120 passes rsi through [V 0xab02fb, 0x80b127]
    // (signature fixed by render-45; it was declared without arguments).
    void sub_0ab02f0(Unk_WindowContext* pWin);   // 0x0ab02f0

    float m_value;                  // +0x00 [V]
};

// Member functions of Unk_NdGameInfo (nd-game-info.cpp, class declared in that .cpp); the
// object is the one at g_1524a70.field_00.  Declared here as a free function until that
// class gets a header.
Unk_ProductConfig* sub_09b0ec0(Unk_GameIface* self) __asm__("_ZN14Unk_NdGameInfo11sub_09b0ec0Ev");              // 0x09b0ec0
Unk_ProductConfig* sub_09b0ed0(Unk_GameIface* self) __asm__("_ZN14Unk_NdGameInfo11sub_09b0ed0Ev");              // 0x09b0ed0 (second accessor; web-api.cpp, o55-ndnet-3)

// Request stored in each slot (0x20 bytes at slot+0x5c).  Field order from the store pattern
// of 0x80a110 / 0x80ac40.
struct Unk_SaveRequest
{
    Unk_SaveRequest() : m_frame(0), m_justCompleted(false) {}
    Unk_SaveRequest(uint32_t flags, int32_t type, Unk_SaveStoryId story, int32_t dataId,
                    int32_t kind, int32_t arg, int32_t frame, bool justCompleted)
        : m_flags(flags), m_type(type), m_story(story), m_dataId(dataId), m_kind(kind),
          m_arg(arg), m_frame(frame), m_justCompleted(justCompleted) {}

    uint32_t        m_flags;          // +0x00 [V] bit 2 copied to slot field_58 on a LOAD start
    int32_t         m_type;           // +0x04 [V] 0 NONE 1 SAVE 2 LOAD 3 SYNC 4 DUMP 5 SERR (name table 0x14e3bf0)
    Unk_SaveStoryId m_story;          // +0x08 [V]
    int32_t         m_dataId;         // +0x0c [V] 0..9 slots, 10 profile, 12/13 auto-save
    int32_t         m_kind;           // +0x10 [V] 4 selects the PROFILE slot
    int32_t         m_arg;            // +0x14 [V]
    int32_t         m_frame;          // +0x18 [V] clock frame at request time
    bool            m_justCompleted;  // +0x1c [N]
};

class SaveManager;

// One request slot (0x80 bytes).  Three of them: SYNC, PROFILE, TASK (0x809990).
class Unk_SaveMgrSlot
{
public:
    Unk_SaveMgrSlot() : m_startFrame(0) {}

    void Init(Unk_SaveWorker* pWorker, int32_t type, uint32_t id, uint32_t size,
              const char* name);                       // 0x0809be0
    void Update(SaveManager* pMgr);                    // 0x080a6d0 [N]
    void SetRequest(const Unk_SaveRequest& request);   // 0x080ac40 [N]
    bool StartProcessingRequest();                     // 0x080b230 [N]
    void SetStatus(int32_t status);                    // 0x080b830 [N]

    // Status 0 (none) and 3/4/5 (finished) are idle; 1 (requested) and 2 (processing) are not.
    // INFERRED from the bit masks 0x39 / 6 used on m_status.
    bool IsIdle() const
    {
        switch (m_status) {
        case 0: case 3: case 4: case 5: return true;
        default: return false;
        }
    }
    bool IsBusy() const
    {
        return m_status != 0 && m_status != 3 && m_status != 4 && m_status != 5;
    }

    uint32_t        m_id;             // +0x00 [V] buffer id
    uint32_t        m_size;           // +0x04 [V] buffer size
    int32_t         m_type;           // +0x08 [V] 0 SYNC, 1 PROFILE, 2 TASK
    uint8_t         pad_0c[4];
    Unk_SaveWorker* m_pWorker;        // +0x10 [V]
    SaveBuffer*     m_pBuffer;        // +0x18 [V]
    char            m_name[0x20];     // +0x20 [V] printed by every log line
    int32_t         m_status;         // +0x40 [V] (SetStatus)
    int32_t         m_startFrame;     // +0x44 [V]
    int32_t         m_currentType;    // +0x48 [V]
    int32_t         m_currentDataId;  // +0x4c [N]
    Unk_SaveStoryId m_currentStory;   // +0x50 [N]
    int32_t         m_result;         // +0x54 [V] worker result (+0xc)
    bool            field_58;         // +0x58 [V]
    Unk_SaveRequest m_request;        // +0x5c [N]
};

// Static options (0x10 bytes at 0x1647990).  Menu labels in 0x80b8a0 give the roles of the
// bytes; only m_disable is named by image text.
struct Unk_SaveMgrOptions
{
    Unk_SaveMgrOptions()
        : m_disable(false), field_01(false), field_02(false), field_03(false), field_04(false),
          field_05(true), field_06(false), field_07(false), field_08(0), field_0c(0) {}

    bool    m_disable;       // +0x00 [N] 'Disable Save System'
    bool    field_01;        // +0x01 'Verbose Logging' (gates the SetRequest/SetStatus logs)
    bool    field_02;        // +0x02 'Debug Logging (Trace)'
    bool    field_03;
    bool    field_04;        // +0x04 'Never Delete GameData Saves'
    bool    field_05;        // +0x05 initialised to true
    bool    field_06;
    bool    field_07;
    int32_t field_08;
    int32_t field_0c;        // +0x0c 'Force Failure (TEST ERROR HANDLING)' selection
};

class SaveManager
{
public:
    SaveManager();                                     // 0x0809880

    void Init();                                       // 0x0809990
    void Shutdown();                                   // 0x0809c60
    bool IsBusy();                                     // 0x0809cf0
    void Update();                                     // 0x0809d40
    bool sub_0809ef0();                                // 0x0809ef0
    bool sub_0809f10();                                // 0x0809f10
    void sub_0809f50();                                // 0x0809f50
    bool sub_0809f70();                                // 0x0809f70
    void sub_0809f90(Unk_StreamingState* pState);      // 0x0809f90
    void sub_0809fd0(int32_t kind, int32_t dataId);    // 0x0809fd0
    void sub_0809ff0();                                // 0x0809ff0
    bool Request(int32_t type, Unk_SaveStoryId story, int32_t dataId, uint32_t flags,
                 int32_t kind, int32_t arg, bool justCompleted);   // 0x080a110 INFERRED name
    void sub_080a520();                                // 0x080a520
    void ShowMessage(uint32_t msg, uint32_t dataId);   // 0x080a570 INFERRED name
    void sub_080ac10();                                // 0x080ac10
    bool sub_080ace0();                                // 0x080ace0
    bool sub_080ad00();                                // 0x080ad00
    void sub_080b120(Unk_WindowContext* pWin);         // 0x080b120 (pWin: see Unk_SaveFade::sub_0ab02f0)
    int  sub_080b130(uint32_t slot);                   // 0x080b130
    bool sub_080b170(bool a1);                         // 0x080b170
    int  sub_080b180();                                // 0x080b180
    int  sub_080b1a0();                                // 0x080b1a0
    int  sub_080b1c0(uint32_t mask=~0u);                                // 0x080b1c0
    int  sub_080b1e0(uint32_t mask);                   // 0x080b1e0
    bool sub_080b200(uint32_t mask);                   // 0x080b200 (story mask, unused by the body)
    void sub_080b210(int32_t dataId);                  // 0x080b210
    int  sub_080b880();                                // 0x080b880
    SaveBuffer** sub_080b890();                        // 0x080b890

    Unk_SaveMgrSlot m_slots[3];       // +0x000
    Unk_SaveFade    m_fade;           // +0x180 [V] driven towards 0.9 while the TASK slot works on data id 12
    SaveBuffer*     m_pTaskBuffer;    // +0x188 [V] TASK slot buffer
    int32_t         field_190;        // +0x190 [V] only cleared here
    bool            m_started;        // +0x194 [V] first Update issued the start-up requests
    uint32_t        m_msgType;        // +0x198 [V] pending message (ShowMessage)
    uint32_t        m_msgDataId;      // +0x19c [V]
    Unk_SaveWorker* m_pWorker;        // +0x1a0 [V]
    bool            field_1a8;        // +0x1a8 [V] sub_0809ff0 ran
    int32_t         field_1ac;        // +0x1ac [V] deferred LOAD data id (-1: none)
    bool            field_1b0;        // +0x1b0 [V] deferred SERR request
    int32_t         m_autoSaveDataId; // +0x1b4 [N] -1 (SaveWorker::kDataIdInvalid), 0..9, 10, 12, 13
    int32_t         field_1b8;        // +0x1b8 [V] previous m_autoSaveDataId
    int32_t         field_1bc;        // +0x1bc [V] clock frame of the last auto-save

    static Unk_SaveMgrOptions s_options;   // 0x1647990
};

extern SaveManager g_saveMgr;          // 0x16477d0 [N]

// Log helpers (vsnprintf into a 0x200-byte stack buffer; the output call is compiled out).
void sub_080a2b0(const char* fmt, ...);   // 0x080a2b0 always
void sub_080a370(const char* fmt, ...);   // 0x080a370 only with s_options.field_01
void sub_080a440(const char* fmt, ...);   // 0x080a440 then sub_0c84ff0(0x19, 1) / (0x19, 0)

// ---------------------------------------------------------------------------
// t1ps4/src/game/save/serial-save-data.cpp (TU 688, not reconstructed); appended by o55-gint-1 for
// item-pickup.cpp.  Per-level records of an object, keyed by (user id, type id, level name id);
// the object g_16107e8 is passed as `this`.  Prototypes from the call sites [V 0x2c0dcd..0x2c0dec,
// 0x2c0e39]; roles [I].
// ---------------------------------------------------------------------------
struct Unk_SerialSaveData;
extern Unk_SerialSaveData g_16107e8;
void sub_06d1160(Unk_SerialSaveData* pData, uint32_t userId, uint32_t typeId, uint32_t levelId, const void* pRecord,
                 uint32_t size);   // store (variant 1)
void sub_06d11c0(Unk_SerialSaveData* pData, uint32_t userId, uint32_t typeId, uint32_t levelId, const void* pRecord,
                 uint32_t size);   // store (variant 2)
bool sub_06d1bf0(Unk_SerialSaveData* pData, uint32_t userId, uint32_t typeId, uint32_t levelId);   // remove
// Per-spawner byte blobs (conversation-piece.cpp 0x2e0dfc / 0x2e0e62): load returns the data and
// writes its size to *pSize; store copies `size` bytes.  [V call sites; roles I]
class EntitySpawner;
const uint8_t* sub_06d0ec0(Unk_SerialSaveData* pData, EntitySpawner* pSpawner, uint32_t* pSize);
void           sub_06d1020(Unk_SerialSaveData* pData, EntitySpawner* pSpawner, const uint8_t* p, uint32_t size);

// serial-save-data.cpp (TU 688), reconstructed by o55-gmisc-3: layout of the object above.
// Member names m_numRecords, m_numBytesData, m_dataOffset and the constants kMaxRecords,
// kBufferSize are [N] (assert texts); other names [I].  Size 0x4808 [V memset 0x6d06a0].
struct Unk_SerialSaveRecordInfo   // 12 bytes [V stride]; 'pInfo' in the asserts
{
    uint32_t m_userId;      // +0x00 [V] process user id / spawner name id
    uint32_t m_typeId;      // +0x04 [V] 0 (spawner data), 0xc7730e56 ProcessMine, 0x5904944a ItemPickup,
                            //           0x7b10e2e3 MeleeWeapon [V 0x6d0760 dispatch]
    uint16_t m_levelIndex;  // +0x08 [V] index into m_levelIds
    uint16_t m_dataOffset;  // +0x0a [N] offset into m_data, kInvalidOffset (0x1000) = no data
};
struct Unk_SerialSaveData
{
    enum : uint32_t
    {
        kMaxRecords   = 0x400,    // [N 'm_numRecords <= kMaxRecords']
        kMaxLevels    = 0x200,    // [V 0x6d125b] INFERRED name
        kBufferSize   = 0x1000,   // [N 'm_numBytesData <= kBufferSize']
    };
    enum : uint16_t { kInvalidOffset = 0x1000 };   // [V] INFERRED name

    Unk_SerialSaveData();   // 0x6d06a0: memset 0

    // Names from the assert function names [N]; sub_ names [I] roles in serial-save-data.cpp.
    uint32_t       sub_06d0c70(uint32_t levelId) const;            // index in m_levelIds, or m_numLevels
    const uint8_t* GetRawInternal(uint32_t i, uint32_t* pSize) const;
    void           DeleteInternal(uint32_t i);
    void           sub_06d0980(const class Level* pLevel);         // restore and drop one level's records
    bool           sub_06d0ea0(class EntitySpawner* pSpawner);     // has data
    void           sub_06d0fc0(class EntitySpawner* pSpawner);     // clear data (locked)
    const uint8_t* sub_06d1080(uint32_t userId, uint32_t typeId, uint32_t levelId, uint32_t* pSize);   // get (locked)
    uint16_t       GetRecordBytesAvail(uint32_t i) const;
    void           WriteRecordData(Unk_SerialSaveRecordInfo* pInfo, const void* pData, uint32_t numBytes);
    void           DeleteRecordData(Unk_SerialSaveRecordInfo* pInfo);
    bool           DeleteOldestRecordsToMakeRoom(uint32_t numBytes);
    bool           sub_06d1c70(uint32_t userId, uint32_t typeId, uint32_t levelId);   // delete (no lock)

    Unk_SerialSaveRecordInfo m_records[kMaxRecords];   // +0x0000 oldest first
    uint32_t   m_levelIds[kMaxLevels];                 // +0x3000 level name ids
    uint8_t    m_data[kBufferSize];                    // +0x3800 records: uint16_t size + bytes
    uint32_t   m_numRecords;                           // +0x4800 [N] (unsigned compares [V]; some loops index it as int)
    uint16_t   m_numBytesData;                         // +0x4804 [N]
    uint16_t   m_numLevels;                            // +0x4806 [I name]
};

// Further TU 688 functions called from other TUs (checkpoint code of TU 630/631, TU 7).
void     sub_06d06b0(Unk_SerialSaveData* pData);       // clear the record counts (locked)
void     sub_06d06f0(Unk_SerialSaveData* pData);       // clear the record counts
void     sub_06d0710(Unk_SerialSaveData* pDst, const Unk_SerialSaveData* pSrc);   // copy (memmove)
void     sub_06d0760(Unk_SerialSaveData* pData);       // refresh the records of live processes
void     sub_06d0860(Unk_SerialSaveData* pData);       // restore all loaded levels
class Level;
void     sub_06d0c30(Unk_SerialSaveData* pData, const Level* pLevel);   // restore one level (locked)
void     sub_06d1db0(Unk_SerialSaveData* pData, int32_t a, const char* text);   // empty [V 0x653f4c passes 1, "Checkpoint"]

void* GetRestoreTaskSubnode(void* a0); // [V] ndsavedata.cpp, 0x809320
int* sub_00571a0(void* settings, const Unk_SaveStoryId& story); // [V] +0x34d4/0x34d8 selected by story, 0x320349

bool sub_00571c0(void* settings, uint32_t bit, uint32_t stories) __asm__("_Z11sub_00571c0Pvjh"); // [V] +0x34d4/0x34d8 bit test

bool sub_0056a20(const void* settings, uint32_t mask); // [V] 0x56a20 checks flags derived from +0x2eec and +0x351c

extern bool g_1647ab8; // [V] 0x324120

int sub_0809670();
struct Unk_SaveSlot
{
    Unk_SaveSlot(const Unk_SaveSlot& other) : m_value(other.m_value) {}
    uint32_t m_value;
};
int CreateFromGameState(void*, int, Unk_SaveSlot, int, bool);
bool ApplyToGameState(void*, Unk_SaveSlot);
extern uint8_t g_16107e0, g_16107e1;
