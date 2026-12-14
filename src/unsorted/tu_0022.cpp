// TU 22, script records 0x15686b8 and 0x15686d0. Owner lead.
#include "unk/gamelib-script.h"
#include "unk/bound-frame.h"
class EntitySpawner;
Process* sub_0796530(EntitySpawner*,void*,const Locator*,I16,U32,U32);
U32 g_15686b0;
Unk_ScriptNativeRecord g_15686b8,g_15686d0;

// @func 0x00030a90
Unk_ScriptValue sub_0030a90(int,Unk_ScriptValue* argv,const void*)
{
    auto entity=(U8*)argv[0].m_ptr;
    Locator pose=((BoundFrame*)argv[1].m_ptr)->GetLocatorWs();
    auto process=Unk_ProcessFromHandle(*(Unk_ProcessHandleRec**)(entity+0x30),*(U32*)(entity+0x38));
    if (!process)
        process=sub_0796530((EntitySpawner*)entity,nullptr,&pose,1,0,~0u);
    return Unk_SVPtr(process);
}

// @func 0x00030b50
Unk_ScriptValue sub_0030b50(int,Unk_ScriptValue*,const void*) { return Unk_SV(0); }

// @func 0x00030b60
void sub_0030b60()
{
    g_15686b0=0;
    RECON_REGISTER_NATIVE(g_15686b8,"xspawn-npc-at",sub_0030a90);
    RECON_REGISTER_NATIVE(g_15686d0,"entity-set-level!",sub_0030b50);
}
