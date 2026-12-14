// shared/src/gamelib/save/ndsavedata.cpp (TU 836, 0x809010..0x809439, 12 functions).
// Reconstruction by claude-opus.  Path from the assert strings.
//
// Thin forwarding layer over a game-provided save-data interface: every entry point asserts
// that the interface pointer 's_pSaveDataInterface' is set, then calls one of its virtual
// functions.  ApplyToGameState and the data dump run their virtual call inside a job
// (ApplyToGameStateJob / SaveDataDumpJob, both registered by name in the TU's static
// initialiser) and wait for it.
//
// Names with image evidence: the nine named functions (assert function-name strings),
// s_pSaveDataInterface (assert expression), the two job names (registration strings).
// Class names and the remaining globals are placeholders.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/job.h"         // Unk_JobNameRecord, sub_0002570
#include "unk/startup.h"     // sub_0c6af50 (run a job and wait)

#define NDSAVEDATA_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/save/ndsavedata.cpp"

// 4-byte value passed by value through every layer.  Callers and this TU copy it into a
// temporary and pass the temporary's address, so its copy constructor is non-trivial.
// INFERRED: the copy constructor (only the 32-bit copy is visible).
struct Unk_SaveSlot
{
    Unk_SaveSlot(const Unk_SaveSlot& other) : m_value(other.m_value) {}
    uint32_t m_value;
};

// Returned by value through a hidden pointer (GetStory).  Layout UNRESOLVED.
struct Unk_SaveStory
{
    uint8_t m_data[0x10];
    ~Unk_SaveStory();
};

// The save-data interface implemented by the game.  Only the slots this TU calls are known;
// slots 0x00/0x08 are UNRESOLVED (destructor pair INFERRED).
class Unk_SaveDataInterface
{
public:
    virtual ~Unk_SaveDataInterface();
    virtual void          DisableNpTrophies(void* a0);                                  // +0x10
    virtual int           CreateFromGameState(void* a0, int a1, Unk_SaveSlot slot,
                                              int a3, bool a4);                         // +0x18
    virtual bool          ApplyToGameState(void* a0, Unk_SaveSlot slot);                // +0x20
    virtual bool          ApplyToAudioSettings(void* a0);                               // +0x28
    virtual bool          SaveDataDump(void* a0, Unk_SaveSlot slot);                    // +0x30 INFERRED name
    virtual bool          RestoreActiveTaskAndGameClocks(void* a0, bool a1);            // +0x38
    virtual void*         GetRestoreTaskSubnode(void* a0);                              // +0x40
    virtual Unk_SaveStory GetStory(void* a0);                                           // +0x48
};

static Unk_SaveDataInterface* s_pSaveDataInterface;   // .bss 0x16473e8
extern uint32_t g_16473e0;                             // .bss 0x16473e0
extern uint32_t g_16473e4;                             // .bss 0x16473e4

// Job parameter block shared by the two job entry points (0x10 bytes on the caller's stack).
struct Unk_SaveDataJobParams
{
    void*        m_arg;      // +0x00
    Unk_SaveSlot m_slot;     // +0x08
    bool         m_result;   // +0x0c
};

#define CHECK_INTERFACE(func, line) \
    RECON_ASSERT(s_pSaveDataInterface, "s_pSaveDataInterface", NDSAVEDATA_FILE, func, line)

// @func 0x00809010
// Installs the interface and two values stored next to it (called once from
// GameSystemInitInternal).  Roles of the two values UNRESOLVED.
void sub_0809010(Unk_SaveDataInterface* pInterface, uint32_t a1, uint32_t a2)
{
    g_16473e0 = a1;
    g_16473e4 = a2;
    s_pSaveDataInterface = pInterface;
}

// @func 0x00809030
void DisableNpTrophies(void* a0)
{
    CHECK_INTERFACE("DisableNpTrophies", 0x19);
    s_pSaveDataInterface->DisableNpTrophies(a0);
}

// @func 0x008090a0
int CreateFromGameState(void* a0, int a1, Unk_SaveSlot slot, int a3, bool a4)
{
    CHECK_INTERFACE("CreateFromGameState", 0x1f);
    return s_pSaveDataInterface->CreateFromGameState(a0, a1, slot, a3, a4);
}

// @func 0x00809140
static void ApplyToGameStateJob(uint64_t arg)
{
    Unk_SaveDataJobParams* pParams = (Unk_SaveDataJobParams*)arg;
    pParams->m_result = s_pSaveDataInterface->ApplyToGameState(pParams->m_arg, pParams->m_slot);
}

// @func 0x00809170
bool ApplyToGameState(void* a0, Unk_SaveSlot slot)
{
    CHECK_INTERFACE("ApplyToGameState", 0x32);
    Unk_SaveDataJobParams params = { a0, slot, false };
    sub_0c6af50(ApplyToGameStateJob, &params, 1, "", 0, "");
    return params.m_result;
}

// @func 0x00809200
static void SaveDataDumpJob(uint64_t arg)
{
    Unk_SaveDataJobParams* pParams = (Unk_SaveDataJobParams*)arg;
    pParams->m_result = s_pSaveDataInterface->SaveDataDump(pParams->m_arg, pParams->m_slot);
}

// @func 0x00809230
// Returns 0 without reading its arguments.  Role UNRESOLVED (the only caller holds its
// address).
int sub_0809230(void)
{
    return 0;
}

// @func 0x00809240
bool ApplyToAudioSettings(void* a0)
{
    CHECK_INTERFACE("ApplyToAudioSettings", 0x56);
    return s_pSaveDataInterface->ApplyToAudioSettings(a0);
}

// @func 0x008092b0
bool RestoreActiveTaskAndGameClocks(void* a0, bool a1)
{
    CHECK_INTERFACE("RestoreActiveTaskAndGameClocks", 0x5c);
    return s_pSaveDataInterface->RestoreActiveTaskAndGameClocks(a0, a1);
}

// @func 0x00809320
void* GetRestoreTaskSubnode(void* a0)
{
    CHECK_INTERFACE("GetRestoreTaskSubnode", 0x62);
    return s_pSaveDataInterface->GetRestoreTaskSubnode(a0);
}

// @func 0x00809390
Unk_SaveStory GetStory(void* a0)
{
    CHECK_INTERFACE("GetStory", 0x68);
    return s_pSaveDataInterface->GetStory(a0);
}

static Unk_JobNameRecord s_applyToGameStateJobRec;    // .bss 0x16473f0
static Unk_JobNameRecord s_saveDataDumpJobRec;        // .bss 0x1647408

// @func 0x00809400
// Static initialiser of the TU: registers the two jobs under their names.
void sub_0809400(void)
{
    sub_0002570(&s_applyToGameStateJobRec, "ApplyToGameStateJob", ApplyToGameStateJob);
    sub_0002570(&s_saveDataDumpJobRec, "SaveDataDumpJob", SaveDataDumpJob);
}
