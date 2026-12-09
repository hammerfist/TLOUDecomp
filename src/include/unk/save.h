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
