// TU 593 reconstruction by player9. [V] offsets from ELF, [I] inferred purposes.
#pragma once
#include "unk/process.h"
#include "unk/game-ai.h"
#include <stdio.h>
#include "unk/msg.h"
#include "unk/nd-message-manager.h"
#include "unk/game-player.h"
#include "unk/gamelib-script.h"
#include "unk/game-net.h"
#include "unk/anim-layer.h"
#include "unk/ndphys.h"
#include "unk/hashtable.h"
#include "unk/startup.h"
#include "unk/assert.h"

struct Unk_05eed90;

// [V] 0x5ee770 reads id/state. 0x5eebe0 writes the count delta to the stream.
struct Unk_05edfa0 {
    U32 id;
    I32 state;
    U16 count, previous;
    I32 field_0c;
    I32 stamp;
    U32 pad_14;
    const Unk_05eed90* definition;
};
using Unk_05ee770 = Unk_HashTable<U32, Unk_05edfa0>;
static_assert(offsetof(Unk_05ee770::Node, value) == 0x18, "payload");

// [V] 0x5f4430 initializes both script observers in-place.
struct Unk_15f8b70 {
    void** table;
    Unk_ScriptObserver *next, *prev;
    U32 key, pad_1c;
    const char* name;
    U32 field_28;
};
struct Unk_15f8ba0 {
    Unk_15f8b70 observer;
    Unk_05ee770 table;
    void* field_78;
    void* field_80;
};
static_assert(offsetof(Unk_15f8ba0, field_78) == 0x78, "listener");

struct Unk_05eed10 {
    Unk_9f99e0_Entry* anim;
    Unk_ArtSkel* skel;
};
extern U32 g_15f8b68;
extern Unk_15f8b70 g_15f8b70;
extern Unk_15f8ba0 g_15f8ba0;
extern Unk_ScriptNativeRecord g_15f8c28;
extern void *vt_014c5648[], *vt_014c5698[];
void sub_04f8ca0(Unk_BitStream* stream, U32 id, I32 value);
void sub_05f20a0(Unk_15f8ba0* self);

struct Unk_05f31e0 {
    U8 pad[0x14];
    I32 size;
};

Unk_05ee770::Iter sub_05f21d0(Unk_05ee770*, U32, const Unk_05edfa0&, I32);
Character* GetPlayer(I32 index);
struct Unk_05ef670 {
    U32 m_size, m_allocSize;
    U32* data;
};

// [V] Recursive traversal 0x5f0b40, eight iterator frames ending at +0xc0.
struct Unk_05f0b40 {
    struct Ids { I32 count; const U32* data; };
    struct Children { const Unk_05f0b40** data; U32 count; };
    U8 pad[0x10];
    const Ids* ids;
    const Children* children;
};
struct Unk_011c3f0 {
    struct Frame {
        const Unk_05f0b40* node;
        const U32* id;
        const Unk_05f0b40** child;
    } frames[8];
    U32 depth;
    U32 pad;
    void* field_c8;
};
void sub_011c3f0(Unk_011c3f0*, bool);

struct Unk_05f2db0 {
    U64 pad;
    U8 flags;
    U8 pad_09[7];
    const Unk_05f0b40* links;
    const char* style;
    U8 pad_20[0x18];
    U8 kind;
};
struct Unk_05f3370 {
    const Unk_05f2db0** data;
    U32 count;
};
struct Unk_05f18e0 {
    const U8* start;
    const U8* current;
    U32 field_10;
    I32 size;
};
struct Unk_05f3250 {
    U8 pad[8];
    U32 id;
    U32 field_0c;
    const void* field_10;
    U8 pad_18[0x14];
    U32 field_2c;
};
struct Unk_05eed90 {
    U32 field_00, field_04, field_08;
    U8 pad_0c[0x14];
    const Unk_05f3250* clips[3];
    const Unk_05f18e0* field_38;
    const Unk_05f3370* edges;
    U8 pad_48[0x28];
    U32 field_70;
    U8 pad_74[0x1c];
    const U32* field_90;
};
struct Unk_05f3a30 { U32 type, size; };
using Unk_05f27e0 = Unk_HashTable<const Unk_05eed90*, U32>;
using Unk_05f2970 = Unk_HashTable<U32, const char*>;
using Unk_05f3ed0 = Unk_HashTable<U32, Unk_05f3a30>;
using Unk_05f2fe0 = Unk_HashTable<const void*, Unk_05f3a30>;
static_assert(offsetof(Unk_05f3ed0::Node, value) == 0x14, "packed size record");
void sub_05f2360(const Unk_05eed90*, Unk_05f2970*, Unk_05f27e0*);
void sub_05f3370(void*, Unk_05f2fe0*, const Unk_05f3370*);
Unk_05f27e0::Iter sub_05f27e0(Unk_05f27e0* table, const Unk_05eed90* key, const U32& value, I32 mode);
Unk_05f2970::Iter sub_05f2970(Unk_05f2970* table, U32 key, const char* const& value, I32 mode);
Unk_05f3ed0::Iter sub_05f3ed0(Unk_05f3ed0* table, U32 key, const Unk_05f3a30& value, I32 mode);
Unk_05f2fe0::Iter sub_05f3a30(Unk_05f2fe0* table, const void* key, const Unk_05f3a30& value, I32 mode);
void sub_05f3250(void*, Unk_05f2fe0* table, const Unk_05f3250* clip);
void sub_05f0c60(void* self, Unk_05ee770* table);
const char* sub_05f2db0(void*, const Unk_05f2db0* edge);
void sub_05f2ed0(void*, FILE*, const char* text, const Unk_05eed90*, const Unk_05f0b40* links, const char*, Unk_05ef670*);
void sub_05f2af0(void* self, FILE* file, const Unk_05edfa0* entry, Unk_05ef670* list);
void sub_05f2bf0(void*, FILE* file);
void sub_05f0e20(void*, Unk_05ee770*);

struct Unk_05ef350 {
    U32 size, capacity;
    U64* data;
};
bool sub_05eee10(const Unk_05f3250*, const Unk_05f3250*, Unk_05ef350*);
