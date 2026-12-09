// shared/src/gamelib/save/savebuffer.cpp (TU 835, 0x8083e0..0x80900d, 21 functions).
// Reconstruction by o55-gsave-1.  Path from the assert strings.
//
// SaveBuffer: a flat byte buffer holding one save record.  It starts with a 0x414-byte
// Header (checksum, used size, id, two entry counts, a 0x400-byte text description),
// followed by m_numValues 8-byte key/value entries and then m_numChunks chunks, each an
// 8-byte chunk header followed by elemSize * count bytes of data.  The checksum is
// sub_0c68740 over the used bytes after the checksum word.  Writers assert that the
// buffer has room (against m_size); readers fail softly (against the header's used size).
//
// The TU also holds a small log-file helper (constructor + open) used by the save-data
// readers/writers in t1ps4 (0x6cbf20.. callers) to write 'savedata_read.log'-style dumps.
//
// Names with image evidence (assert strings): the class SaveBuffer and its nested type
// Header ('size >= sizeof(Header)', function 'SaveBuffer'), members m_buffer / m_size /
// m_cur (assert expressions), DebugSetBuffer, CopyFrom, WriteToDescription, Write.
// Everything else is a placeholder or INFERRED.
#include <stddef.h>
#include <stdint.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "unk/assert.h"
#include "unk/hash.h"        // sub_0c68740 (buffer checksum)
#include "unk/startup.h"     // g_1524a70 (field_00: game object, field_28: file system)
#include "unk/ndlib-io.h"    // Unk_FileWriter_a4cd20
#include "unk/ndlib-util.h"  // Unk_BitStream
#include "unk/save.h"        // SaveBuffer, Unk_SaveLog

#define SAVEBUFFER_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/save/savebuffer.cpp"

// Bytes of the object at g_1524a70.field_00 read here.  [V offsets; roles I]
static inline const uint8_t* GameObj()     { return (const uint8_t*)g_1524a70.field_00; }
static inline bool        UseArchives()    { return GameObj()[0x2e3d] != 0; }
static inline const char* LogRoot()        { return (const char*)GameObj() + 0x918; }

// @func 0x008083e0 sym=_ZN10SaveBufferC1Ejj
SaveBuffer::SaveBuffer(uint32_t id, uint32_t size)
{
    RECON_ASSERT(size >= sizeof(Header), "size >= sizeof(Header)", SAVEBUFFER_FILE, "SaveBuffer", 0x25);
    m_id = id;
    m_size = size;
    m_buffer = new uint8_t[size];
    Reset();
}

// @func 0x00808490
void SaveBuffer::Reset()
{
    memset(m_buffer, 0, m_size);
    m_header = (Header*)m_buffer;
    m_cur = m_buffer + sizeof(Header);
    m_header->m_id = m_id;
    m_header->m_usedSize = 0;
    m_header->m_checksum = 0;
}

// @func 0x008084e0 sym=_ZN10SaveBufferC1EjjPh
// Wraps an existing buffer; m_header and m_cur are left unset.
SaveBuffer::SaveBuffer(uint32_t id, uint32_t size, uint8_t* buffer)
{
    RECON_ASSERT(size >= sizeof(Header), "size >= sizeof(Header)", SAVEBUFFER_FILE, "SaveBuffer", 0x32);
    m_id = id;
    m_size = size;
    m_buffer = buffer;
}

// @func 0x00808550
void SaveBuffer::DebugSetBuffer(uint8_t* buffer)
{
    m_buffer = buffer;
    RECON_ASSERT(m_buffer, "m_buffer", SAVEBUFFER_FILE, "DebugSetBuffer", 0x3c);
    m_header = (Header*)m_buffer;
}

// @func 0x008085b0
void SaveBuffer::CopyFrom(const SaveBuffer& src)
{
    Reset();
    RECON_ASSERT(m_size == src.m_size, "m_size == src.m_size", SAVEBUFFER_FILE, "CopyFrom", 0x44);
    m_id = src.m_id;
    memcpy(m_buffer, src.m_buffer, m_size);
}

// @func 0x00808650
// Validates the buffer, skips the key/value entries and walks the chunks until one with
// the given key; on success the cursor is left at that chunk's data.
bool SaveBuffer::FindChunk(uint32_t key, ChunkHeader* pChunk)
{
    if (!IsValid())
        return false;

    Skip(m_header->m_numValues * sizeof(Value));
    for (uint32_t i = 0; i < m_header->m_numChunks; i++) {
        if (!Read(pChunk, sizeof(ChunkHeader)))
            return false;
        if (pChunk->m_key == key)
            return true;
        if (!Skip(pChunk->m_elemSize * pChunk->m_count))
            return false;
    }
    return false;
}

// @func 0x008087a0
// Points m_header at the buffer and the cursor past the header, then checks the used size,
// the id and the checksum.
bool SaveBuffer::IsValid()
{
    m_header = (Header*)m_buffer;
    if (m_header->m_usedSize < 8)
        return false;
    if (m_header->m_usedSize > m_size)
        return false;
    if (m_header->m_id != m_id)
        return false;
    m_cur = m_buffer + sizeof(Header);
    uint32_t checksum = sub_0c68740(m_buffer + 4, m_header->m_usedSize - 4, 0);
    return m_header->m_checksum == checksum;
}

// @func 0x00808800
bool SaveBuffer::Skip(uint32_t size)
{
    if (m_cur - m_buffer + size > m_header->m_usedSize)
        return false;
    m_cur += size;
    return true;
}

// @func 0x00808830
// Looks up a key/value entry; the cursor is restored.
bool SaveBuffer::GetValue(uint32_t key, uint32_t* pValue)
{
    uint8_t* cur = m_cur;
    if (IsValid()) {
        for (uint32_t i = 0; i < m_header->m_numValues; i++) {
            Value value;
            if (!Read(&value, sizeof(Value)))
                break;
            if (value.m_key == key) {
                m_cur = cur;
                *pValue = value.m_value;
                return true;
            }
        }
    }
    m_cur = cur;
    return false;
}

// @func 0x008088f0
// As GetValue, but copies the whole entry.  No callers in the image.
bool SaveBuffer::FindValue(uint32_t key, Value* pValue)
{
    uint8_t* cur = m_cur;
    bool found = false;
    if (IsValid()) {
        for (uint32_t i = 0; i < m_header->m_numValues; i++) {
            found = Read(pValue, sizeof(Value));
            if (!found || pValue->m_key == key)
                break;
            found = false;
        }
    }
    m_cur = cur;
    return found;
}

// @func 0x008089e0
// Overwrites the value of an existing key/value entry in place and re-finalizes the
// buffer; the cursor is restored.
bool SaveBuffer::SetValue(uint32_t key, uint32_t value)
{
    uint8_t* cur = m_cur;
    bool found = false;
    if (IsValid()) {
        for (uint32_t i = 0; i < m_header->m_numValues; i++) {
            uint32_t entryKey;
            if (!Read(&entryKey, sizeof(entryKey)))
                break;
            if (entryKey == key) {
                *(uint32_t*)m_cur = value;
                m_cur = m_buffer + m_header->m_usedSize;
                Finalize();
                found = true;
                break;
            }
            if (!Skip(sizeof(uint32_t)))
                break;
        }
    }
    m_cur = cur;
    return found;
}

// @func 0x00808b10
// Records the used size and recomputes the checksum.
void SaveBuffer::Finalize()
{
    m_header->m_usedSize = m_cur - m_buffer;
    m_header->m_checksum = sub_0c68740(m_buffer + 4, m_header->m_usedSize - 4, 0);
}

// @func 0x00808b50
void SaveBuffer::WriteToDescription(const char* format, ...)
{
    RECON_ASSERT(format != NULL, "format != NULL", SAVEBUFFER_FILE, "WriteToDescription", 0xc5);
    va_list args;
    char text[0x100];
    va_start(args, format);
    vsnprintf(text, sizeof(text), format, args);
    text[sizeof(text) - 1] = 0;
    strncat(m_header->m_description, text, sizeof(m_header->m_description));
    m_header->m_description[sizeof(m_header->m_description) - 1] = 0;
}

// @func 0x00808c70 sym=_ZN10SaveBuffer5WriteEPKvj
void SaveBuffer::Write(const void* data, uint32_t size)
{
    RECON_ASSERT(m_cur - m_buffer + size <= m_size, "m_cur-m_buffer+size <= m_size",
                 SAVEBUFFER_FILE, "Write", 0xd8);
    __builtin_memcpy(m_cur, data, size);   // INFERRED builtin: constant sizes are inlined at the call sites
    m_cur += size;
}

// @func 0x00808cf0 sym=_ZN10SaveBuffer5WriteERKS_
// Appends everything src has written after its header.  No callers in the image.
void SaveBuffer::Write(const SaveBuffer& src)
{
    uint32_t size = src.m_cur - src.m_buffer - sizeof(Header);
    RECON_ASSERT(m_cur - m_buffer + size <= m_size, "m_cur-m_buffer+size <= m_size",
                 SAVEBUFFER_FILE, "Write", 0xe2);
    Write(src.m_buffer + sizeof(Header), size);
}

// @func 0x00808de0
void SaveBuffer::WriteValue(const Value& value)
{
    Write(&value, sizeof(Value));
    m_header->m_numValues++;
}

// @func 0x00808e50
void SaveBuffer::WriteChunkHeader(const ChunkHeader& chunk)
{
    Write(&chunk, sizeof(ChunkHeader));
    m_header->m_numChunks++;
}

// @func 0x00808ec0 sym=_ZN10SaveBuffer5WriteERK13Unk_BitStream
// Appends the bytes written to a bit stream.  No callers in the image.
void SaveBuffer::Write(const Unk_BitStream& stream)
{
    Write(stream.m_data, stream.sub_0bfe260());
}

// @func 0x00808f40
bool SaveBuffer::Read(void* dst, uint32_t size)
{
    if (m_cur + size - m_buffer > m_header->m_usedSize)
        return false;
    __builtin_memcpy(dst, m_cur, size);    // INFERRED builtin: constant sizes are inlined at the call sites
    m_cur += size;
    return true;
}

// @func 0x00808f90 sym=_ZN11Unk_SaveLogC1Ev
Unk_SaveLog::Unk_SaveLog() : m_writer(g_1524a70.field_28)
{
}

// @func 0x00808fa0
// Opens '<root>/<name>' unless the game runs from archives.  Root string at +0x918 of
// the game object: role INFERRED.
void Unk_SaveLog::Open(const char* name)
{
    if (!UseArchives()) {
        char path[0x100];
        snprintf(path, sizeof(path), "%s/%s", LogRoot(), name);
        path[sizeof(path) - 1] = 0;
        m_writer.sub_0a4cd80(path);
    }
}
