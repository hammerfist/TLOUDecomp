// tu_0792.cpp
//
// TU 792 (no source path in the image), 9 functions, 0x007b7150 .. 0x007b79a2.
//
// What it is: a 16-slot ring of recently seen keys with time stamps (clock frames,
// 1/300 s).  The tests gate something on tagged items of a list: items of type
// 0x25666a68 carry symbol values (0x5967b1a2, 0xd2313c20, 0xb79eddbb / 0x4704f58d).
// Item and list accessors are in TUs 1090 / 1106 (outside the batch).  All names are
// placeholders; roles [I].
#include <stddef.h>
#include <stdint.h>

#include "unk/process.h"
#include "unk/startup.h"

Clock* sub_0a74fc0();                     // clock.cpp: clock of the context process
U32    sub_0a0c410(void* pList);          // item count [I]
void*  sub_0a0c420(void* pList, U32 i);   // item i [I]
void*  sub_0a0c330(void* pList, U32 id);  // item by id [I]
U32    sub_0a0c2a0(void* pList);          // list id [I]
U32    sub_09d4600(void* pItem);          // item type [I]
U32    sub_09d4640(void* pItem);          // item symbol value [I]
bool   sub_0057bf0(U32 id);               // id still valid [I]
extern bool g_1520670;                    // feature enable flag [I]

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

static const U32 kTagType = 0x25666a68;

static inline bool Unk_HasValue(void* pList, U32 value)
{
    for (U32 i = 0; i < sub_0a0c410(pList); i++) {
        void* it = sub_0a0c420(pList, i);
        if (sub_09d4600(it) == kTagType && sub_09d4640(it) == value)
            return true;
    }
    return false;
}

// 1 when the list says 0xb79eddbb, 0 for 0x4704f58d, -1 when neither.
static inline I32 Unk_GetBoolTag(void* pList)
{
    for (U32 i = 0; i < sub_0a0c410(pList); i++) {
        void* it = sub_0a0c420(pList, i);
        if (sub_09d4600(it) == kTagType) {
            if (sub_09d4640(it) == 0xb79eddbb)
                return 1;
            if (sub_09d4640(it) == 0x4704f58d)
                return 0;
        }
    }
    return -1;
}

static inline I32 Unk_Find(const Unk_RecentKeys* p, void* key)
{
    for (I32 i = 0; i < 16; i++)
        if (p->m_slots[i].m_key == key)
            return i;
    return -1;
}

// @func 0x007b7150
Unk_RecentKeys::Unk_RecentKeys()
{
    m_enabled = false;
    m_window = 0.0f;
    for (I32 i = 0; i < 16; i++) {
        m_slots[i].m_time = 0;
        m_slots[i].m_key = NULL;
        m_slots[i].m_listId = 0;
        m_slots[i].m_value = 0;
    }
    m_next = 0;
}

// @func 0x007b7270
Unk_RecentKeys::~Unk_RecentKeys()
{
}

// @func 0x007b7280
bool Unk_RecentKeys::sub_07b7280(void* pList, U32 value)
{
    return Unk_HasValue(pList, value);
}

// @func 0x007b7300
// Whether key may trigger now: false when the list carries the blocking tag
// (0x5967b1a2 with flag, else 0xd2313c20), a bool tag different from b, a recent hit
// (sub_07b7680), or key was seen less than 3 frames ago.  Unknown keys get a new slot.
bool Unk_RecentKeys::sub_07b7300(void* pList, void* key, bool flag, bool b)
{
    if (!m_enabled)
        return true;
    if (!pList)
        return false;
    if (Unk_HasValue(pList, flag ? 0x5967b1a2 : 0xd2313c20))
        return false;
    const I32 tag = Unk_GetBoolTag(pList);
    if (tag != -1 && tag != (I32)b)
        return false;
    Clock* clock = sub_0a74fc0();
    if (sub_07b7680(pList))
        return false;
    const I32 i = Unk_Find(this, key);
    if (i >= 0)
        return clock->m_frame - m_slots[i].m_time >= 3;
    Unk_RecentSlot* s = &m_slots[m_next];
    m_next = (m_next + 1) & 0xf;
    s->m_key = key;
    s->m_time = (I32)0xc0000000;
    s->m_listId = sub_0a0c2a0(pList);
    void* it = sub_0a0c330(pList, 0xb726ce12);
    s->m_value = it ? sub_09d4640(it) : 0;
    return true;
}

// @func 0x007b75f0
bool Unk_RecentKeys::sub_07b75f0(void* pList, bool b)
{
    const I32 tag = Unk_GetBoolTag(pList);
    return tag != -1 && tag != (I32)b;
}

// @func 0x007b7680
// A slot with the same list item value was hit within m_window seconds.
bool Unk_RecentKeys::sub_07b7680(void* pList)
{
    if (!pList || !g_1520670)
        return false;
    if (!sub_0057bf0(sub_0a0c2a0(pList)))
        return false;
    void* it = sub_0a0c330(pList, 0xb726ce12);
    if (!it)
        return false;
    Clock* clock = sub_0a74fc0();
    const I32 window = (I32)(m_window * 300.0f);
    for (U64 i = 0; i < 16; i++) {
        const Unk_RecentSlot* s = &m_slots[i];
        if (s->m_key && sub_0057bf0(s->m_listId) && s->m_value && sub_09d4640(it) == s->m_value
            && clock->m_frame - s->m_time <= window)
            return true;
    }
    return false;
}

// @func 0x007b7760
Unk_RecentSlot* Unk_RecentKeys::sub_07b7760(void* key)
{
    const I32 i = Unk_Find(this, key);
    return i >= 0 ? &m_slots[i] : NULL;
}

// @func 0x007b7860
Unk_RecentSlot* Unk_RecentKeys::sub_07b7860()
{
    Unk_RecentSlot* s = &m_slots[m_next];
    m_next = (m_next + 1) & 0xf;
    return s;
}

// @func 0x007b7880
void Unk_RecentKeys::sub_07b7880(void* key)
{
    if (!m_enabled)
        return;
    const I32 i = Unk_Find(this, key);
    if (i >= 0)
        m_slots[i].m_time = sub_0a74fc0()->m_frame;
}
