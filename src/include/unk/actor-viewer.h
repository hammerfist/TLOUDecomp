// Provisional declarations for shared/src/gamelib/actor-viewer/ (nd-actor-viewer-object.cpp
// TU 716, the path-less TU 717 that uses the viewer handle, nd-actor-viewer.cpp TU 718).
// NOT an original header.  Owner: o55-glib-2.
// Evidence tags: [V] offset/role read from the machine code (address given), [N] name from image
// text, [I] inferred.
#ifndef UNK_ACTOR_VIEWER_H
#define UNK_ACTOR_VIEWER_H

#include <stddef.h>
#include <stdint.h>

#include "unk/process.h"          // Process, Unk_Event, Unk_ProcessSpawnInfo
#include "unk/process-handle.h"   // Unk_ProcessHandle
#include "unk/game-object.h"      // Unk_ProcessStateObj, Unk_StateRecord

struct Unk_DMenu;       // unk/level.h
struct Unk_DMenuItem;   // unk/level.h
struct Locator;         // unk/bound-frame.h

// ---- nd-actor-viewer-object.cpp (TU 716) -------------------------------------------------------

// NdActorViewerObject [N type registration]: NdSimpleObject subclass, vtable 0x14d74c0, 0x680 bytes
// (docs/structures/type-system.md).  Its class is not declared yet; TU 718 reaches it as a Process
// and reads the fields below through Unk_AvObjFields().
class NdActorViewerObject;
struct Unk_ActorViewerObjectFields
{
    U8         pad_000[0x50d];
    bool       m_selected;    // +0x50d [V 0x6eef40 setter; 0x6f85a0 test] selected in the viewer [I role]
    U8         pad_50e[0x5c8 - 0x50e];
    StringId32 m_nameId;      // +0x5c8 [V 0x6f801c] unique name id (compared by 0x6f80b0)
    char       m_name[0x20];  // +0x5cc [V 0x6f8017 strncpy 0x20, 0x6f8048 "actor%d"]
};
static inline Unk_ActorViewerObjectFields* Unk_AvObjFields(Process* p)
{
    return (Unk_ActorViewerObjectFields*)p;
}
void sub_06ef4c0(NdActorViewerObject* p);                 // 0x6ef4c0 called after spawning and on menu build [I role]
void sub_06eef40(NdActorViewerObject* p, bool selected);  // 0x6eef40 m_selected = selected [V]
void sub_06f38a0(NdActorViewerObject* p);                 // 0x6f38a0 called per actor by menu callback 0x6f89e0 [I role]

// Debug settings block of TU 716 (bss 0x1620584; 20 references from TU 716).  Bool items of the
// 'Actor Viewer' menu (0x6f7bd0) point at +0x0c..+0x12; names are the menu labels [N].
struct Unk_ActorViewerSettings
{
    U8   pad_00[0x0c];
    bool field_0c;   // +0x0c 'Display Input Legend'
    bool field_0d;   // +0x0d 'Enable L2 R2 Anim Switching'
    bool field_0e;   // +0x0e 'Display Locators'
    bool field_0f;   // +0x0f 'Spawn Objects Upright' (read by NdActorViewer::vf_78) [V 0x6f8885]
    bool field_10;   // +0x10 'Force Only Skinning Matricies'
    bool field_11;   // +0x11 'Display Align Speed'
    bool field_12;   // +0x12 "Don't Spawn Props from Look"
};
extern Unk_ActorViewerSettings g_1620584;

// Settings byte block also used by gamelib TUs 819, 934-960 (process-char-cloth.cpp declares it the
// same way).  Byte +0xe is set while the actor viewer runs [V 0x6f7a38, 0x6f7ba0].  Owner UNRESOLVED.
extern U8 g_16e18f0[];

// ---- nd-actor-viewer.cpp (TU 718) --------------------------------------------------------------

// One spawned actor: its process handle and the look it was spawned with.  0x18 bytes [V 0x6f7ecb].
struct Unk_ActorViewerSlot
{
    Unk_ProcessHandle m_hActor;   // +0x00 [V]
    StringId32        m_lookId;   // +0x10 [V 0x6f7ee3]
    U32               pad_14;
    Unk_ActorViewerSlot() { m_hActor.m_pRec = NULL; m_hActor.m_id = 0; }   // [V factory 0x6f6711]
};

// NdActorViewer [N type registration 0x6fa39d]: Process subclass, vtable 0x14d7f30 (51 slots),
// 0x1a0 bytes (factory 0x6f66e0).  States Active (record g_1620770) and WaitToSpawn (g_1620790).
class NdActorViewer : public Process
{
public:
    NdActorViewer() {}
    virtual ~NdActorViewer();                            // +0x000 0x6fa030 / 0x6fa040
    virtual void vf_58();                                // +0x058 0x6f8990 go to "Active"
    virtual I32  vf_60(Unk_ProcessSpawnInfo* pInfo);     // +0x060 0x6f78f0 Init
    virtual void vf_70();                                // +0x070 0x6f7bb0
    virtual void vf_78(Unk_Event* pEvent);               // +0x078 0x6f86e0 event handler
    virtual void vf_158();                               // +0x158 0x6f7b90 OnKillProcess
    virtual void vf_180();                               // +0x180 0x6f89d0 go to "WaitToSpawn"
    virtual void vf_188();                               // +0x188 0x6f8670 per-frame (both states)
    virtual void vf_190(Unk_DMenu* pMenu);               // +0x190 0x6f7bd0 fill the 'Actor Viewer' menu

    void     sub_06f7a50();                              // 0x6f7a50 build the menu at Init
    bool     sub_06f7db0(StringId32 lookId, StringId32 nameId, const char* name, const Locator* pLoc,
                         I32 slot);                      // 0x6f7db0 spawn an actor
    Process* sub_06f80b0(StringId32 nameId);             // 0x6f80b0 actor by name id
    void     sub_06f8180();                              // 0x6f8180 spawn the configured looks
    void     sub_06f8420();                              // 0x6f8420 rebuild the menu
    void     sub_06f84d0();                              // 0x6f84d0 deselect all actors
    Process* sub_06f85a0();                              // 0x6f85a0 first selected actor

    class Active;
    class WaitToSpawn;

    Unk_ActorViewerSlot m_actors[8];   // +0x0c8 [V 0x6f7916..0x6f7a04]
    bool                field_188;     // +0x188 [V 0x6f7a1a] spawn info +0x28 was non-NULL: start Active
    U8                  pad_189[0x198 - 0x189];
    bool                field_198;     // +0x198 [V 0x6f86a5] script module requested
    U8                  pad_199[0x1a0 - 0x199];
};

class NdActorViewer::Active : public Unk_ProcessStateObj        // vtable 0x14d80d8
{
public:
    virtual ~Active();                                         // 0x6fa160 / 0x6fa170
    virtual void OnEvent(Unk_Event* pEvent);                   // 0x6fa190
    virtual void Update();                                     // 0x6fa1a0
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);   // 0x6f8960
};
class NdActorViewer::WaitToSpawn : public Unk_ProcessStateObj   // vtable 0x14d8120
{
public:
    virtual ~WaitToSpawn();                                    // 0x6fa1b0 / 0x6fa1c0
    virtual void OnEvent(Unk_Event* pEvent);                   // 0x6fa1e0
    virtual void Update();                                     // 0x6fa2e0
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);   // 0x6f89a0
};

// Handle of the running viewer (also read by TU 717) [V 0x6f7a2b].
extern Unk_ProcessHandle g_16206a8;

char*          FormatNameForGroupedMenuItem(char* buf, U32 size, const char* inputName, bool pad);   // 0x6f67d0 [N assert]
Unk_DMenuItem* sub_06f6d00();                             // 0x6f6d00 'Spawn Actor...' submenu item
bool           sub_06f6d60(Unk_DMenuItem* pItem, I32 msg); // 0x6f6d60 its callback
void           sub_06f6d80(Unk_DMenu* pMenu);             // 0x6f6d80 fill the 'Spawn Actor' menu (not reconstructed)
bool           sub_06f89e0(Unk_DMenuItem* pItem, I32 msg); // 0x6f89e0 menu callback
void           sub_06f8b40();                             // 0x6f8b40 empty (called from 0x6f71e)
bool           sub_06fa060(Unk_DMenuItem* pItem, I32 msg); // 0x6fa060 look item callback: spawn request

// Appended by o55-ndanim-21 (anim-overlay-debugger.cpp 0x9c44b8 / 0x9c44f0): asset animation menus
// of an anim control; the item callback gets the animation name as the item text [I].
Unk_DMenuItem* CreateAnimationMenu(const char* name, int32_t a2, void* pAnimControl,
                                   bool (*cb)(Unk_DMenuItem*, int32_t), uint64_t data);   // 0x6effe0 [V abi rdi, esi, rdx, rcx, r8]
Unk_DMenuItem* CreateRetargetedAnimationMenu(const char* name, void* pAnimControl,
                                             bool (*cb)(Unk_DMenuItem*, int32_t), uint64_t data);   // 0x6f0f20 [V abi rdi, rsi, rdx, rcx]

#endif // UNK_ACTOR_VIEWER_H
