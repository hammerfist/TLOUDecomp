#pragma once
#include "../../shared/corelib/memory/allocator-heap.h"
// File stream already reconstructed in anim-overlay-debugger.cpp.
// Its five virtual slots match the parser's abstract stream interface.
class Unk_OvlDbgFileStream
{
public:
    explicit Unk_OvlDbgFileStream(const char* path);
    virtual ~Unk_OvlDbgFileStream();
    virtual char Get();
    virtual bool Eof();
    virtual const char* GetName();
    void Close();
    int32_t m_fh;
    char m_path[0x100];
    uint32_t m_pos, m_size, pad_114;
    char* m_pBuffer;
};
