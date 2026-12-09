// t1ps4/src/game/net/net-email.cpp (TU 415, 0x3c8f50..0x3c9071, 10 functions).
// Reconstruction by opus55-speech-1.  Path, m_numMessages and RemoveEmail from the
// assert strings.
//
// A small message counter for the multiplayer mail menu.  Most functions have no
// callers and no table references in the image; their roles are UNRESOLVED and the
// class name Unk_NetEmail is INFERRED.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"   // U32, I32
#include "unk/msg.h"       // sub_0c84ff0

#define NET_EMAIL_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/net/net-email.cpp"

// net-game-manager (TU 445): version of the net data [I].
extern uint8_t g_15dee08[];
I32 GetVersion(void* pMgr, I32 a, U32 b);

// menuhost.cpp (TU 380): the menu host and its control-clicked handlers.
extern uint8_t g_158d680[];
typedef void (*Unk_ControlClickedFn)();
void AddControlClickedHandler(void* pHost, U32 controlId, Unk_ControlClickedFn fn, void* pUser);

struct Unk_NetEmailMsg
{
    U32 field_0;
    I32 m_version;   // +0x04 [V]
};

class Unk_NetEmail
{
public:
    void Init();
    void sub_03c8f60(const Unk_NetEmailMsg* pMsg, void* pData);
    void AddEmail();
    void RemoveEmail();

    I32   m_numMessages;   // +0x00 [V][N]
    U32   pad_04;
    void* m_pData;         // +0x08 [V]
};

// @func 0x003c8f50
void Unk_NetEmail::Init()
{
    m_numMessages = 0;
}

// @func 0x003c8f60
// Keeps pData when the message carries the current version, then toggles debug
// channel 0x16.  No callers found.
void Unk_NetEmail::sub_03c8f60(const Unk_NetEmailMsg* pMsg, void* pData)
{
    if (pMsg->m_version == GetVersion(g_15dee08, 0, 0))
        m_pData = pData;
    sub_0c84ff0(0x16, 1);
    sub_0c84ff0(0x16, 0);
}

// @func 0x003c8fb0
void Unk_NetEmail::AddEmail()
{
    m_numMessages++;
}

// @func 0x003c8fc0
void Unk_NetEmail::RemoveEmail()
{
    RECON_ASSERT(m_numMessages > 0, "m_numMessages > 0", NET_EMAIL_FILE, "RemoveEmail", 0x34);
    m_numMessages--;
}

// @func 0x003c9010
// Control-clicked handler registered below (empty).
void sub_03c9010()
{
}

// @func 0x003c9020
void sub_03c9020()
{
}

// @func 0x003c9030
// Registers sub_03c9010 for control 0xa1506c1f.  Caller sub_03b96c0.
void sub_03c9030()
{
    AddControlClickedHandler(g_158d680, 0xa1506c1f, sub_03c9010, NULL);
}

// @func 0x003c9050
void sub_03c9050()
{
}

// @func 0x003c9060
U32 sub_03c9060()
{
    return 0;
}

// @func 0x003c9070
void sub_03c9070()
{
}
