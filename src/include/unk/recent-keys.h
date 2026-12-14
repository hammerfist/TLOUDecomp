#pragma once
#include "unk/process.h"

struct Unk_RecentSlot   // 0x18 bytes
{
    I32   m_time;    // +0x00 clock frame of the last hit
    U32   pad_04;
    void* m_key;     // +0x08
    U32   m_listId;  // +0x10
    U32   m_value;   // +0x14 symbol value of item 0xb726ce12
};

class Unk_RecentKeys   // 0x190 bytes
{
public:
    Unk_RecentKeys();
    ~Unk_RecentKeys();
    bool            sub_07b7280(void* pList, U32 value);
    bool            sub_07b7300(void* pList, void* key, bool flag, bool b);
    bool            sub_07b75f0(void* pList, bool b);
    bool            sub_07b7680(void* pList);
    Unk_RecentSlot* sub_07b7760(void* key);
    Unk_RecentSlot* sub_07b7860();
    void            sub_07b7880(void* key);

    bool           m_enabled;    // +0x000
    Unk_RecentSlot m_slots[16];  // +0x008
    U8             m_next;       // +0x188 ring index
    float          m_window;     // +0x18c seconds
};
