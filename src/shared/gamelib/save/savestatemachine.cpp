// shared/src/gamelib/save/savestatemachine.cpp (TU 990, 0x967c70..0x969e59, 16 functions).
// Reconstruction by o55-gsave-1.  Path from the assert strings.
//
// The load and save state machines of the save manager.  Both share a base layout (see
// unk/save.h): owner pointer, flag bytes, state, step, a file handle and an async file op.
// This file holds the small members only.  NOT reconstructed (left out, see the report):
// the two Update functions 0x967de0 (load, 3400 bytes) and 0x968bb0 (save, 4761 bytes),
// which drive the dialog (savegui.cpp), the file system and the save worker in TU 839.
//
// Names with image evidence: m_fileHandle and m_isMounted (assert expressions in the
// updates).  Everything else is a placeholder or INFERRED.
#include <stddef.h>
#include <stdint.h>

#include "unk/startup.h"     // g_1524a70 (field_28: file system)
#include "unk/ndlib-io.h"    // Unk_FileSystem
#include "unk/save.h"

static inline Unk_FileSystem* FileSystem() { return g_1524a70.field_28; }

// @func 0x00967c70 sym=_ZN14Unk_SaveSmBaseC1EPv
// No callers in the image (inlined into the derived constructors).
Unk_SaveSmBase::Unk_SaveSmBase(void* pOwner)
{
    m_pOwner = pOwner;
    field_08 = false;
    m_isMounted = false;
    field_0b = true;
    m_state = 0;
    field_10 = -1;
    field_18 = 0;
}

// @func 0x00967ca0
// No callers in the image.
void Unk_SaveSmBase::Start(bool arg)
{
    field_08 = false;
    m_isMounted = false;
    field_0a = false;
    field_0b = arg;
    field_18 = 0;
    field_10 = -1;
}

// @func 0x00967cc0
// No callers in the image.
void Unk_SaveSmBase::sub_0967cc0(uint32_t a, int32_t b)
{
    field_18 = a;
    field_10 = b;
    field_14 = 6;
}

// @func 0x00967cd0
// No callers in the image.
int Unk_SaveSmBase::OpenFile(const char* path, uint32_t flags)
{
    return FileSystem()->sub_0a489b0(path, &m_fileHandle, flags, 0);
}

// @func 0x00967cf0
// No callers in the image.
void Unk_SaveSmBase::CloseFile()
{
    FileSystem()->sub_0a48ab0(m_fileHandle);
    m_fileHandle = 0;
}

// @func 0x00967d20
// No callers in the image.
void Unk_SaveSmBase::ReleaseFileOp()
{
    FileSystem()->ReleaseOp(field_64);
    field_64 = 0;
}

// @func 0x00967d50
bool Unk_SaveSmBase::IsBusy() const
{
    return field_0a || (m_state != 0 && m_state != 0x11);
}

// @func 0x00967d70 sym=_ZN14Unk_SaveSmLoadC1EPv
Unk_SaveSmLoad::Unk_SaveSmLoad(void* pOwner) : Unk_SaveSmBase(pOwner)
{
    field_14 = 0;
}

// @func 0x00967d90
void Unk_SaveSmLoad::Start(bool arg, bool arg2)
{
    Unk_SaveSmBase::Start(arg);
    m_state = 0;
    field_14 = 0;
    field_68 = arg2;
}

// @func 0x00967dc0
void Unk_SaveSmLoad::sub_0967dc0(int32_t a, uint32_t b)
{
    // One 32-bit store clears the four flag bytes.  INFERRED: the original clears them as
    // a unit (separate byte assignments compile to four byte stores).
    __builtin_memset(&field_08, 0, 4);
    field_10 = a;
    m_state = 9;
    field_18 = b;
}

// @func 0x00968b30 sym=_ZN14Unk_SaveSmSaveC1EPv
Unk_SaveSmSave::Unk_SaveSmSave(void* pOwner) : Unk_SaveSmBase(pOwner)
{
    field_68 = 0;
    field_70 = false;
    field_10 = 10;
    field_14 = 0;
}

// @func 0x00968b60
void Unk_SaveSmSave::Start(bool arg)
{
    Unk_SaveSmBase::Start(arg);
    m_state = 0;
    field_10 = 10;
    field_14 = 0;
    field_68 = 0;
    field_70 = false;
}

// @func 0x00968b90
void Unk_SaveSmSave::sub_0968b90(int32_t a, uint32_t b)
{
    // One 32-bit store clears the four flag bytes.  INFERRED: the original clears them as
    // a unit (separate byte assignments compile to four byte stores).
    __builtin_memset(&field_08, 0, 4);
    field_10 = a;
    m_state = 9;
    field_18 = b;
    field_14 = 0;
    field_70 = false;
}

// @func 0x00969e50
// No callers in the image.
uint64_t Unk_SaveSmSave::sub_0969e50() const
{
    return field_68 << 15;
}
