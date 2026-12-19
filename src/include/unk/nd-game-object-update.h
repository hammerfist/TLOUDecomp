#pragma once
#include "unk/spline.h"
#include "unk/camera.h"
struct Unk_NavQuad906;
void sub_08a8d70(Unk_NavQuad906*, const Unk_Mat44*);
void sub_07e0860(Unk_AnimData*);
class AutoSplineTracker : public Unk_SplineTracker
{
public:
    AutoSplineTracker();
    AutoSplineTracker(const Unk_CatmullRom* pSpline, float speed, float targetSpeed, float distance);
    virtual StringId32 vf_00() const;
    virtual void       vf_08(const Unk_CatmullRom* pSpline, bool b);   // 0x7c7040

    void sub_07c6f70();
    void sub_07c7160(bool* pReachedEnd);
    void sub_07c7120(float speed);
    void sub_07c7140(float speed);
    void sub_07c7150(float scale);

    float field_17c;     // +0x17c speed change rate (critically damped spring state)
    float m_targetSpeed; // +0x180 ('Target speed' in the debug print of 0x7c7160)
    float m_curSpeed;    // +0x184 ('Current speed')
    float m_scale;       // +0x188 1.0: spring stiffness
    bool  m_wrap;        // +0x18c wrap the distance (looped spline) [V]
};

#include "unk/level.h"
struct Unk_BgAttachedObject;
class Unk_BgAttacher
{
public:
    enum { kMaxAttachedLevels = 30 };   // [N]

    void Init(StringId32 levelId);
    void AddLevel(StringId32 levelId);
    void Update(Unk_BgAttachedObject* pObj);

    StringId32 m_levels[kMaxAttachedLevels];   // +0x00 [V]
    I32        m_numAttachedLevels;            // +0x78 [V][N]
    bool       m_bodiesPrepared;               // +0x7c [V]
};

void sub_0845b80(struct Unk_SplasherJoints*);
void sub_0847c20(struct Unk_Splashers*);
void* sub_09fb580(void*);
void sub_0920a90(struct Composite939*);
void sub_090d670(RigidBody*);
void sub_08a1de0(Unk_PlatformControl*, NdGameObject*);
void sub_07e32e0(NdGameObject*, NdGameObject*, RigidBody*);
U32 sub_0763720(SsInstance*, Unk_SpawnInfo_14ed1f0*, Process*, StringId32, const Unk_SsWatchArray*);
void sub_0acec90(struct IDrawControl*);
extern U8 g_1a85e50[];
extern void* g_1716430;
void* sub_00fad40(struct Unk_ScriptPointer*);
void sub_09f6c30(Unk_AnimDataSub28*, U32, const Locator*);
bool sub_091e840(Composite939*);
void sub_09206a0(Composite939*);
void sub_0920610(Composite939*);
void sub_0920650(Composite939*, bool);
void UpdateCloth(Composite939*);
void sub_0909670(RigidBody*, U32);
void sub_0ad1d30(IDrawControl*, const Locator*, void*);
void FastAnimDataUpdateBoundAndSkinning(NdGameObject*, Unk_AnimData*);
void sub_07e8f60(NdGameObject*);
void sub_07e9550(NdGameObject*);
extern U8 g_179fe00[];
extern void* g_1a39240;
struct Unk_FgInstance;
struct Unk_FgInstanceParams;
Unk_FgInstanceParams* sub_0afb770(Unk_FgInstance*);
struct NavBlockerBuffer;
struct Unk_BlockerOwner;
struct Unk_NavBlocker;
void sub_08a8d20(Unk_NavQuad906*, const Unk_Vec4*);
class NavBlockerMgr
{
public:
    void            sub_0887810();
    void            sub_0887940();
    void            SetFactionEnemyBits(const void* pBits, int numFactions);
    Unk_NavBlocker* Allocate(Process* pOwner, int a2, void* a3);
    void            sub_0887c50(void* a1, Unk_NavBlocker* pBlocker);
    void            sub_0887d50();
    uint32_t        sub_0887dd0() const;
    Unk_NavBlocker* sub_0887de0(uint32_t index) const;

    NavBlockerBuffer* m_pBuffer;      // +0x00
    Unk_BlockerOwner* m_pOwners;      // +0x08 one per blocker
    uint32_t          m_numBlockers;  // +0x10
};

#include "unk/sce-net.h"
struct Unk_MeshRes;
void sub_0acf560(IDrawControl*, I64, uintptr_t, uintptr_t);
void sub_09f9a30(void*, I64, uintptr_t, uintptr_t);
void sub_0920aa0(Composite939*, intptr_t, uintptr_t, uintptr_t);
void sub_08a1570(Unk_PlatformControl*, I64, uintptr_t, uintptr_t);
void sub_0845b00(Unk_SplasherJoints*, intptr_t, uintptr_t, uintptr_t);
void sub_0847980(Unk_Splashers*, intptr_t, uintptr_t, uintptr_t);
I32 AddMesh(IDrawControl*, Unk_MeshRes*, bool, U32);
void sub_0acf9a0(void*, U32, I32);
void sub_0afc070(Unk_FgInstance*, float);
void* sub_0723d50(void*, const char*);
extern U8 g_172e520[];
void* sub_0a362d0();
void* sub_0a35610(U8*, U32);
void* sub_0a361d0(U8*, I32);
AnimLayer* sub_09fa160(void*, U32, void*);
AnimLayer* sub_09fa230(void*, U32);
bool sub_0920e40(Composite939*);
void sub_0920fd0(Composite939*);
#include "unk/feature.h"
#include "unk/memory.h"
struct Unk_PosQuat {
    float pos[4];
    float rot[4];
};
void sub_0c6f390(Unk_Mat34*, const Unk_PosQuat&);
void* sub_0a6c4d0(const RigidBody*);
I32 sub_0907c10(const RigidBody*);
bool sub_08a7890(const Locator*, const Unk_FeatureCorner*, Unk_CoverApInfo*, Locator*);
void* sub_0799a00(Level*);
const __m128* sub_09f6910(Unk_AnimDataSub28*);
// [V] 0x7e86ca passes joint count in ecx, +80 in r8d, +70 in r9 and +140 on stack.
// The six-parameter declaration in game-object.h omits the separate r8d argument.
void sub_0a1f8d0(void*, const Locator*, const Locator*, U32, I32, void*, void*) __asm__("_Z11sub_0a1f8d0P14Unk_Bounds1144PK7LocatorS3_jiPK8Unk_Vec4PKs");
void sub_0acf930(IDrawControl*);
void sub_0acfd80(IDrawControl*);
void sub_0acf840(void*, I32);
void sub_0acfc90(void*, I32);
void sub_0ad0350(void*, I32);
void sub_0ad0450(void*, I32);
void sub_0ad11e0(void*, U32);
void sub_0ad1250(void*);
void sub_0becb40(void**, void*);
void sub_090ad80(RigidBody*);
U32 sub_091e340(const Composite939*, U32);
void sub_09223b0(Composite939*, I32);
void sub_0922520(Composite939*, bool, I32);
void sub_0922620(Composite939*, bool, I32);
void sub_0922720(Composite939*, U32, I32, bool);
bool sub_0a6c4c0(const void*);
void sub_0a35b40(U8*, U32, float, bool);
void sub_0bee270(ResolvedLook*);
void sub_0bee3c0(ResolvedLook*, U32, U32, U32, const Unk_Look*);
void sub_0acd760(IDrawControl*, Unk_AnimData*, U32);
void sub_07fde00(Unk_07fde00*, U32, bool);
void* sub_0c81090(size_t, U32);
const char* sub_0c86840(const int*);
struct Unk_EntityDbTable;
struct Unk_EntityDbValue;
Unk_EntityDbValue* sub_079ea80(const Unk_EntityDbTable*, StringId32);
StringId32 sub_079eba0(const Unk_EntityDbValue*, const StringId32*);
bool sub_079eb50(const Unk_EntityDbValue*, const bool*);
Unk_TaskNode* sub_0835010(void*, StringId32);
bool sub_0837a60(Unk_TaskNode*);
void InitTextureInstanceTable(NdGameObject*);
void sub_07de110(Process*, Unk_ProcessSpawnInfo*);
