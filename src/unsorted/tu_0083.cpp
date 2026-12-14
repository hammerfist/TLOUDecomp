// TU 83. PartTracker and parent from type record at 0x752c0. Private layout inferred. Owner lead.
#include "unk/game-object.h"
#include "unk/corelib-memory.h"
#include "unk/ndlib-util.h"
#include "unk/anim-layer.h"
inline void* operator new(size_t,void* p) noexcept {return p;}
Unk_TypeRecord g_156c5b0;
Unk_StateRecord g_156c640;
#include "unk/particle-tracker.h"
void sub_004e600(Unk_Event*);
Unk_ParticleRef sub_004e6e0(const BoundFrame*,StringId32,Unk_ProcessHandleRec*,U32,Unk_ProcessHandleRec*,U32);
class PartTracker : public NdParticleTracker {
public:
    ~PartTracker() override;
    class Active : public NdParticleTracker::Active {
    public:
        ~Active() override;
        static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord*,void*);
        void OnEvent(Unk_Event*) override;
    };
    void vf_58() override;
    void vf_180(const BoundFrame*) override;
    void vf_78(Unk_Event*) override;

};
static_assert(sizeof(PartTracker)==0x380,"factory allocation");

// @func 0x00075120
void* sub_0075120(void*,void* mem)
{
    if (!mem) mem=operator new(0x380);
    return new(mem) PartTracker;
}

// @func 0x00075230 sym=_ZN11PartTrackerD2Ev


// @func 0x00075240 sym=_ZN11PartTrackerD0Ev
PartTracker::~PartTracker() {}


// @func 0x000751f0
Unk_ProcessStateObj* PartTracker::Active::StateFactory(const Unk_StateRecord* record,void*)
{
    auto s=new Active;
    s->m_pRecord=record;
    return s;
}

// @func 0x00075260 sym=_ZN11PartTracker6ActiveD2Ev


// @func 0x00075270 sym=_ZN11PartTracker6ActiveD0Ev
PartTracker::Active::~Active() {}


// @func 0x00075220
void PartTracker::vf_58() { sub_0a802a0(this,&g_156c640); }

// @func 0x00075090
void PartTracker::vf_180(const BoundFrame* frame)
{
    m_particle=sub_004e6e0(frame,m_groupId,m_pHandle,field_8c,m_hParent.m_pRec,m_hParent.m_id);
}

// @func 0x000750f0
void PartTracker::vf_78(Unk_Event* event)
{
    if (event->m_message==0x103b61ee) sub_004e600(event);
    NdParticleTracker::vf_78(event);
}

// @func 0x00075290
void PartTracker::Active::OnEvent(Unk_Event* event)
{
    if (event->m_message==0x103b61ee) sub_004e600(event);
    NdParticleTracker::Active::OnEvent(event);
}

// @func 0x000752c0
void sub_00752c0()
{
    const char* name="PartTracker";
    auto id=StringToStringId(name,true);
    auto parent=StringToStringId("NdParticleTracker",true);
    sub_0beb8e0(&g_156c5b0,(void*)name,id,sub_0075120,0x10000,parent);
    __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_156c5b0,g_1520448);
    sub_001b9a0(&g_156c640,name,"Active",PartTracker::Active::StateFactory,StringToStringId("Active",true),6);
}
