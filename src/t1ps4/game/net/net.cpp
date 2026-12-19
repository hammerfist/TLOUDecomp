// t1ps4/src/game/net/net.cpp (TU 394, 0x37cd90..0x37e3f9, 24 functions; 16 reconstructed here).
// Reconstruction by o55-gnet-1.  Path and AddUpdateHandler from the assert in 0x37da50.
//
// Assorted net helpers: bound-frame serialisation for net messages, the net game-mode
// mask, loading the "net" script module, net file access (plain / .crypt), and a table of
// 10 update handlers.  0x37d320 is a header inline (vsnprintf into 0x400 bytes) emitted
// in this TU and called from many others.
//
// Not reconstructed (claims released; see the batch report): 0x37d190 (haversine distance
// in double precision: needs double _Sin / atan2 declarations in compat/math.h), 0x37d3c0
// (1171 bytes, archive decrypt/mount), 0x37ddb0 / 0x37dff0 / 0x37e1a0 (camera and player
// geometry with static _FSin tables), and the script observer g_151dbb0's three vtable slots
// 0x37dc40 (D1), 0x37e370 (D0) and 0x37e380 (module-loaded hook), whose base class is only
// declared privately in other files.
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "unk/assert.h"
#include "unk/process.h"
#include "unk/startup.h"          // g_156a488, Unk_AllocContext, sub_09b32f0
#include "unk/corelib-memory.h"   // sub_0c7cfe0, sub_0c7e290
#include "unk/ndlib-util.h"       // Unk_BitStream, Unk_PosRot
#include "unk/ndlib-io.h"         // g_1743038, sub_0a4e7f0, sub_037d320
#include "unk/bound-frame.h"      // BoundFrame, Unk_Binding, Locator
#include "unk/ndphys.h"           // sub_0a6c290
#include "unk/script.h"           // sub_0bba720 (RegisterObserver)
#include "unk/gamelib-tasks.h"    // Unk_TaskNode, sub_08368f0
#include "unk/game-object.h"      // g_1646278
#include "unk/game-ai.h"          // GetPlayer
#include "unk/game-player.h"      // sub_037cd90
#include "unk/game-net.h"

#define NET_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/net/net.cpp"

// script-manager.cpp (TU 1372): LoadModuleFromFile [N string-evidence].  Defined there with a
// private prototype; same register use here [V 0x37d2f0].
bool LoadModuleFromFile(StringId32 moduleId, const char* name, const char* path, U32 minSize,
                        const I32* pFlags, bool wait);

static const U32 kNumUpdateHandlers = 10;   // [V] loop bound / table walk

// The handle of a rigid body's owner (body +0x88 record, +0x90 id; +0xf2 a byte). [V 0x37cdfd]
static inline Unk_ProcessHandleRec* Unk_BodyOwnerRec(const RigidBody* p) { return *(Unk_ProcessHandleRec* const*)((const U8*)p + 0x88); }
static inline U32 Unk_BodyOwnerId(const RigidBody* p) { return *(const U32*)((const U8*)p + 0x90); }
static inline U8  Unk_BodyF2(const RigidBody* p)      { return *((const U8*)p + 0xf2); }

// Access hooks and liveness mark of a process already known to be alive (no handle checks),
// as inlined at 0x37ce96.  INFERRED helper.
static inline Process* Unk_ProcessFromRecUnchecked(Unk_ProcessHandleRec* pRec)
{
    Process* p = pRec->m_pProcess;
    if (g_177157b | g_177157c)
        CheckProcessAccessConflict(p);
    if (g_177157d)
        RecordProcessAccess(p, "", 0, "");
    __builtin_ia32_lfence();
    p->field_46 = 1;
    __builtin_ia32_sfence();
    return p;
}

// @func 0x0037cd90
// In network games byte +0x34cc of *g_156a488, else false.
bool sub_037cd90()
{
    if (Unk_NetIsNetGame())
        return *(const bool*)((const U8*)g_156a488 + 0x34cc);
    return false;
}

// @func 0x0037cdc0
// Writes a bound frame: bit 1, the owner's user id, body byte +0xf2 and the local locator
// when the frame is bound to a live game object's body; else bit 0 and the world locator.
void sub_037cdc0(Unk_BitStream* bs, BoundFrame* pFrame)
{
    if (RigidBody* pBody = pFrame->m_handle.ToBody()) {
        if (RigidBody* pRb = sub_0a6c290(pBody)) {
            if (Unk_ProcessFromHandle(Unk_BodyOwnerRec(pRb), Unk_BodyOwnerId(pRb))) {
                bs->sub_0bfe4b0(1, 1, true);
                Process* pOwner = Unk_ProcessFromRecUnchecked(Unk_BodyOwnerRec(pRb));
                const U8 b = Unk_BodyF2(pRb);
                bs->sub_0c00d40(pOwner->field_a8);
                bs->sub_0bfe770(b);
                bs->sub_0bffb90((const Unk_PosRot*)&pFrame->m_loc);
                return;
            }
        }
    }
    bs->sub_0bfe4b0(0, 1, true);
    Locator locWs = pFrame->GetLocatorWs();
    bs->sub_0bffb90((const Unk_PosRot*)&locWs);
}

// @func 0x0037cf60
// Reads what sub_037cdc0 wrote: the frame is first unbound; bit 0 sets the world locator;
// bit 1 rebinds to body 'index' of the game object with that user id (its +0x210 body
// table, else slot 0x388's body) and sets the local locator.
void sub_037cf60(Unk_BitStream* bs, BoundFrame* pFrame)
{
    {
        Unk_Binding identity;
        pFrame->sub_0a7c150(identity);
    }
    if (bs->sub_0bfe560(1) == 0) {
        Locator locWs(_mm_setzero_ps(), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));   // rodata 0x10ce840
        bs->sub_0c008c0((Unk_PosRot*)&locWs);
        pFrame->SetLocatorWs(locWs);
        return;
    }
    U32 userId = 0;
    U8 index = 0;
    Locator loc(_mm_setzero_ps(), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
    bs->sub_0c00d50(&userId);
    bs->sub_0bff940(&index);
    bs->sub_0c008c0((Unk_PosRot*)&loc);
    Process* p = sub_0a7a3d0(&g_1769bb0, userId);
    if (p && Unk_TypeRecordIsA(p->field_38, g_1646278)) {
        const U8* pBodies = *(const U8* const*)((const U8*)p + 0x210);   // [V 0x37d02c] body table
        typedef const RigidBody* (*Fn388)(Process*);
        const RigidBody* pDefault = Unk_NetVSlot<Fn388>(p, 0x388)(p);
        if (pBodies) {
            // Q14: count > index (not index < count): the image compares [+0x10] against index.
            if (*(const U32*)(pBodies + 0x10) > index) {
                Unk_Binding b((const RigidBody*)(*(const U8* const*)(pBodies + 0x48) + index * 0x120));
                pFrame->sub_0a7c150(b);
            }
        } else if (pDefault) {
            Unk_Binding b(pDefault);
            pFrame->sub_0a7c150(b);
        }
    }
    pFrame->m_loc = loc;
}

// @func 0x0037d0e0
// Net game-mode mask: g_151f734+0x8c | (3 when g_15dee08+0x13c is 0x22442966, else 1 + slot
// 0x20 of *g_156a488).
U32 sub_037d0e0()
{
    const U32 base = *(const U32*)(g_151f734 + 0x8c);
    typedef bool (*Fn20)(void*);
    void* pObj = (void*)g_156a488;
    const bool b = Unk_NetVSlot<Fn20>(pObj, 0x20)(pObj);
    U32 mode = (U32)b + 1;
    if (*(const U32*)(g_15dee08 + 0x13c) == 0x22442966)
        mode = 3;
    return mode | base;
}

// @func 0x0037d130
bool sub_037d130(U32 mask)
{
    return (sub_037d0e0() & mask) != 0;
}

// @func 0x0037d270
// Loads the "net" script module (0x4240ef2e) from path; net info +0x4a4 = 1, then 3 on
// success.  0 on success, -1 otherwise.
I32 sub_037d270(const char* path)
{
    *(I32*)(g_15dee08 + 0x4a4) = 1;
    // INFERRED form: a function-local static buffer formatted once (guard 0x15986e0, buffer
    // 0x15982e0); the formatter's result is not kept.
    static char s_path[0x400];
    static int s_pathInit = sub_037d320(s_path, path);
    (void)s_pathInit;
    // UNRESOLVED: the type of the second word; the frame count sits in an 8-byte slot [V 0x37d2e9].
    struct { I32 value; U32 unk; } flags;
    flags.value = 0x12;
    if (LoadModuleFromFile(0x4240ef2e, "net", s_path, 0x40000, &flags.value, true) && !sub_09b32f0()) {
        *(I32*)(g_15dee08 + 0x4a4) = 3;
        return 0;
    }
    return -1;
}

// @func 0x0037d320
// vsnprintf into a 0x400-byte buffer (header inline emitted here).
int sub_037d320(char* buf, const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    return vsnprintf(buf, 0x400, fmt, args);
}

// @func 0x0037d860
// Net file 'name' under the game data directory: copy (copy = true) to <*g_156a488+0xd18>/name,
// else read <a>/name.crypt through sub_0991aa0 with the DRM key.
int sub_037d860(const char* a, const char* name, bool copy, char* pOut, void* e)
{
    if (pOut)
        *pOut = 0;
    char path[0x100];
    sprintf(path, "%s/%s", sub_0809680(&g_1647420), name);
    if (copy) {
        if (pOut)
            *pOut = 0;
        char dst[0x100];
        sprintf(dst, "%s/%s", (const char*)g_156a488 + 0xd18, name);
        char buffer[0x1000];
        return sub_0a4e7f0(path, dst, 0x1000, buffer, true);
    }
    char cryptPath[0x1000];
    sprintf(cryptPath, "%s/%s.crypt", a, name);
    return (int)(intptr_t)sub_0991aa0(path, cryptPath, sub_0997a20(), pOut, e);
}

// @func 0x0037d960
I32 sub_037d960()
{
    return -1;
}

// @func 0x0037d970
// Reads up to size bytes of path into buf: the open / read error when positive, else the
// byte count when less than size, else -1.
I32 sub_037d970(const char* path, void* buf, I32 size)
{
    int32_t fh;
    I32 err = g_1743038.sub_0a489b0(path, &fh, 0, 0);
    if (err > 0)
        return err;
    int64_t bytesRead;
    err = g_1743038.sub_0a48c00(fh, buf, (int64_t)size, &bytesRead, 0, 0);
    g_1743038.sub_0a48ab0(fh);
    if (err > 0)
        return err;
    return bytesRead < (int64_t)size ? (I32)bytesRead : -1;
}

// @func 0x0037da00
void sub_037da00(void* pNode, bool b)
{
    sub_03100c0(g_158d680, 2);
    // UNRESOLVED: the type of the second word; the frame count sits in an 8-byte slot [V 0x37da33].
    struct { I32 value; U32 unk; } frames;
    frames.value = 0;
    sub_08368f0((Unk_TaskNode*)pNode, 0, 2, &frames.value, b);
}

// @func 0x0037da50
void AddUpdateHandler(Unk_NetUpdateHandler** handlers, Unk_NetUpdateHandler* h)
{
    for (U32 i = 0; i < kNumUpdateHandlers; i++) {
        if (handlers[i] == NULL) {
            handlers[i] = h;
            return;
        }
    }
    RECON_ASSERTF(false, NULL, NET_FILE, "AddUpdateHandler", 0x1d1,
                  "Ran out of room in the update handlers array");
}

// @func 0x0037db40
// Runs slot 0x10 of every unfinished handler and deletes the finished ones (allocation
// context 0x14).
void sub_037db40(Unk_NetUpdateHandler** handlers)
{
    for (U32 i = 0; i < kNumUpdateHandlers; i++) {
        if (handlers[i] == NULL)
            continue;
        bool done = handlers[i]->vf_18();
        if (!done) {
            handlers[i]->vf_10();
            done = handlers[i]->vf_18();
        }
        if (done) {
            sub_0c7cfe0("", 0, "");
            Unk_AllocContext ctx;
            ctx.field_00 = 0x14;
            sub_0c7e290(&ctx);
            delete handlers[i];
            handlers[i] = NULL;
        }
    }
}

// @func 0x0037dbe0
// Slot 0x20(a) of every unfinished handler.  No callers found.
void sub_037dbe0(Unk_NetUpdateHandler** handlers, U32 a)
{
    for (U32 i = 0; i < kNumUpdateHandlers; i++) {
        if (handlers[i] && !handlers[i]->vf_18())
            handlers[i]->vf_20(a);
    }
}

// @func 0x0037dc50
void sub_037dc50()
{
    sub_0bba720((Unk_ScriptObserver*)g_151dbb0);
}

// @func 0x0037dc60
// Fills out with up to max player processes: local players 0 and 1, then (network games)
// the live process of every net player tracker.  Returns the count.
U32 sub_037dc60(Process** out, U32 max)
{
    U32 n = 0;
    for (I32 i = 0; i < 2; i++) {
        if (Character* p = GetPlayer(i)) {
            if (n >= max)
                break;
            out[n++] = (Process*)p;
        }
    }
    if (Unk_NetIsNetGame()) {
        for (U32 i = 0; i < sub_03ee2b0(g_15d5d40); i++) {
            Unk_NetPlayerTracker* t = sub_03ec900(g_15d5d40, i);
            if (t == NULL)
                continue;
            if (Process* p = Unk_ProcessFromHandle(t->field_08, t->field_10)) {
                if (n >= max)
                    break;
                out[n++] = p;
            }
        }
    }
    return n;
}
