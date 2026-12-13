#pragma once
// One byte embedded in TU 520 strafe states, methods in player-heal.cpp (TU 459).
struct Unk_HealOptU32;
struct Unk_0445c50
{
    U8 m_00;   // +0x00 [V 0x445c50] cleared by the constructor

    Unk_0445c50();
    void           sub_0445c60(Character* pPlayer);
    void           sub_0445c70(Character* pPlayer);
    void           sub_0445c80(Character* player);
    bool           sub_0445f50(Character* pPlayer);
    void           sub_0445f60(Character* pPlayer, const Unk_Event* pEvent);
    Unk_HealOptU32 sub_0446050(Character* pPlayer);
};
