// TU 502 (0x4d6ab0..0x4d7355, 13 functions), no source path.
// PlayerSnapshot [N] registered just before the FrontEnd state TU.
#include "unk/player-snapshot.h"
#include "unk/ndlib-util.h"
#include <string.h>

Unk_TypeRecord g_15eaab0;

static inline PlayerSnapshot* cast502(ProcessSnapshot* p)
{
    if (!p)
        return NULL;
    uint32_t i = g_15eaab0.m_index;
    auto* rec = (Unk_TypeRecord*)p->m_pTypeRecord;
    return (rec->m_parents[i >> 6] >> (i & 63)) & 1 ? (PlayerSnapshot*)p : NULL;
}

// @func 0x004d6ab0
void* sub_04d6ab0(void* owner, void* mem)
{
    if (!mem)
        mem = operator new(sizeof(PlayerSnapshot));
    return new (mem) PlayerSnapshot((Process*)owner, StringToStringId("PlayerSnapshot", true));
}

// @func 0x004d6c60
PlayerSnapshot* sub_04d6c60(Process* owner)
{
    return (PlayerSnapshot*)sub_0bebbc0(&g_15eaab0, owner, NULL);
}

// @func 0x004d6c80
void* sub_04d6c80() { return &g_15eaab0; }
// @func 0x004d6c90
// Q14: Spell out the type check to match the return sequence.
const PlayerSnapshot* sub_04d6c90(const ProcessSnapshot* p)
{
    if (!p || !Unk_TypeRecordIsA(p->m_pTypeRecord, &g_15eaab0)) return nullptr;
    return (const PlayerSnapshot*)p;
}
// @func 0x004d6cd0
// Q14: Spell out the type check to match the return sequence.
PlayerSnapshot* sub_04d6cd0(ProcessSnapshot* p)
{
    if (!p || !Unk_TypeRecordIsA(p->m_pTypeRecord, &g_15eaab0)) return nullptr;
    return (PlayerSnapshot*)p;
}

// @func 0x004d6d10 sym=_ZN14PlayerSnapshotC2EP7Processj
PlayerSnapshot::PlayerSnapshot(Process* owner, StringId32 id)
    : NdGameObjectSnapshot(owner, id)
{
    // CharacterSnapshot clears these two words. The first is in base padding.
    *(uint32_t*)((uint8_t*)this + 0x12c) = 0;
    *(uint32_t*)((uint8_t*)this + 0x154) = 0;
    for (auto& h : handles) {
        h.m_pRec = NULL;
        h.m_id = 0;
    }
    m_200.m_pRec = NULL;
    m_200.m_id = 0;
    m_240 = 0;
    sub_0088ca0(m_258);
    m_434 = 0;
    bodies = new Unk_FeatureBodyList;
    bodies->m_pHandles = NULL;
    bodies->m_maxSize = bodies->m_size = 0;
    bodies->field_28 = 0;
    sub_06e3960(bodies, g_15dee08[0x32] ? 256 : 512);
}

// Pointer relocation through a reference: the store may alias the owner's field.
template<class T> static inline void relocate502(T*& ptr, I64 delta, uintptr_t lo, uintptr_t hi)
{
    char* q = (char*)ptr;
    if (q < (char*)hi && q >= (char*)lo && q)
        ptr = (T*)(q + delta);
}

// @func 0x004d6e90
void PlayerSnapshot::vf_08(I64 delta, uintptr_t lo, uintptr_t hi)
{
    ProcessSnapshot::vf_08(delta, lo, hi);
    if (bodies) relocate502(bodies->m_pHandles, delta, lo, hi);
    relocate502(bodies, delta, lo, hi);
}

namespace {
template<class T> T& field502(void* p, size_t offset)
{
    return *(T*)((uint8_t*)p + offset);
}
template<class R, class... A> R slot502(void* p, size_t off, A... args)
{
    return ((R (*)(void*, A...))(*(void***)p)[off / 8])(p, args...);
}
void saveHandle(Unk_ProcessHandle& h, void* p)
{
    h.m_pRec = p ? field502<Unk_ProcessHandleRec*>(p, 0x78) : NULL;
    h.m_id = p ? field502<uint32_t>(p, 0x8c) : 0;
}
struct Pair502 { Unk_ProcessHandleRec* rec; uint32_t id; };
struct Data502 { uint8_t bytes[0x20]; uint8_t flag; };
}

// @func 0x004d6f00
void sub_04d6f00(Character* p, ProcessSnapshot* snapshot)
{
    p->Character::RefreshSnapshot(snapshot);
    auto* s = cast502(snapshot);
    if (!s)
        return;
    auto component = [p](size_t offset) { return field502<void*>(p, offset); };
    memcpy(s->levels, slot502<const void*>(component(0x11c0), 0x138), 32);
    s->m_19a = slot502<uint8_t>(component(0x1138), 0x68);
    s->m_199 = slot502<uint8_t>(component(0x1138), 0x230);
    s->m_19b = field502<uint8_t>(p, 0x1f92);
    s->playerIndex = field502<uint32_t>(p, 0x27d4);
    saveHandle(s->handles[0], slot502<void*>(p, 0x7f8));
    Pair502 h = slot502<Pair502>(p, 0x830);
    s->handles[1].m_pRec = h.rec;
    s->handles[1].m_id = h.id;
    void* extra = component(0x1178);
    saveHandle(s->handles[2], extra ? slot502<void*>(extra, 0x78) : NULL);
    s->m_198 = slot502<uint8_t>(component(0x1138), 0xc8, 0.5f);
    s->m_1a4 = sub_04a4c20(p);
    auto* mode = (uint8_t*)p + 0x2528;
    s->m_1ac = sub_0472b10(mode)[0xc4];
    Data502 data = slot502<Data502>(component(0x1190), 0x118);
    memcpy(s->m_220, data.bytes, sizeof(data.bytes));
    s->m_240 = data.flag;
    void* src = slot502<void*>(component(0x1190), 0x88);
    if (src) {
        memcpy(s->m_1c0, src, 0x40);
        s->m_200.m_id = field502<uint32_t>(src, 0x48);
        s->m_200.m_pRec = field502<Unk_ProcessHandleRec*>(src, 0x40);
    }
    s->hasData = src != NULL;
    s->m_19c = sub_04a5810(p);
    s->bodies->CloneFrom(field502<Unk_FeatureBodyList*>(p, 0x1e08));
    s->handles[3].m_pRec = field502<Unk_ProcessHandleRec*>(p, 0x1fd0);
    s->handles[3].m_id = field502<uint32_t>(p, 0x1fd8);
    s->m_1a8 = slot502<float>((uint8_t*)p + 0x1e30, 0x78, 0);
    s->m_1ad = slot502<uint8_t>(component(0x1178), 0x58);
    s->m_1b0 = sub_003fc00(component(0x11c0));
    s->m_1ae = 0;
    uint32_t id = sub_004d610();
    auto* list = (const Unk_ItemDropList*)LookupPointer(id ? id : 0x158465e3);
    if (list)
        s->m_1ae = sub_004d8e0(list, p);
    sub_008a8e0(s->m_258, slot502<const void*>(component(0x11c0), 0x1a0));
    s->flags = slot502<uint32_t>(component(0x11c0), 0x1b0);
    s->m_434 = sub_0473060(mode);
}

// @func 0x004d7230
bool sub_04d7230(const PlayerSnapshot* s, uint32_t id)
{
    struct Entries { uint32_t count; const uint8_t* items; };
    auto* list = (const Entries*)sub_0459fe0();
    if (list)
        for (uint32_t i = 0; i < list->count; ++i)
            if (*(const uint32_t*)(list->items + i * 0x30) == id)
                return (s->flags >> (i & 31)) & 1;
    return false;
}

// @func 0x004d7290
int32_t sub_04d7290(const PlayerSnapshot* s, uint32_t id) { return sub_045b3d0(id, s->levels); }
// @func 0x004d72b0
float sub_04d72b0(const PlayerSnapshot* s, uint32_t id, float def) { return sub_045b2e0(id, s->levels, def); }
// @func 0x004d72d0
Unk_ProcessHandle sub_04d72d0(const PlayerSnapshot* s) { return s->handles[0]; }

// @func 0x004d72e0 sym=_GLOBAL__sub_I_tu_0502.cpp
static struct Init502
{
    Init502()
    {
        static const char name[] = "PlayerSnapshot";
        uint32_t id = StringToStringId(name, true);
        sub_0beb8e0(&g_15eaab0, (void*)name, id, sub_04d6ab0, 0x460,
                    StringToStringId("CharacterSnapshot", true));
        __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_15eaab0, g_1520448);
    }
} s_init502;
