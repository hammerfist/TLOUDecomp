// TU 425 (game/net), no source path. Reconstructed by netlead.
#include "unk/net-unit-425.h"

// @func 0x00400290
I32 sub_0400290(U32* reason)
{
    char path[1024],dir[1024];
    auto* config=(char*)g_156a488;
    auto& progress=*(U32*)(g_15dee08+0x4a4);
    auto* base=(const char*)g_15dee08+0x298;
    if (g_151f734[0xf4] || config[0x2e3d]) {
        auto* list=(const Unk_425List*)LookupPointer(0x4e45f19f);
        for (U32 i=0;i<(U32)list->count;++i) {
            progress=8+11*i/list->count;
            auto** row=(const char**)(list->rows+i*16);
            snprintf(path,sizeof path,"%s/%s-1.psarc",row[0],row[1]);
            int r=sub_037d860(base,path,false,nullptr,g_15c3240);
            if (r<0) {
                *reason=0x6d347be1;
                return r;
            }
            char archive[1280],mount[256];
            sprintf(archive,"%s/%s",sub_0809680(&g_1647420),path);
            sprintf(mount,"%s/%s",(char*)g_156a488+0xd18,row[0]);
            I32 code=g_1743038.sub_0a486f0(archive,mount,&g_1643d40,true);
            if (code>0) {
                sub_0c84610(6);
                sub_0c84a70("Mounting livedata failed: %s\n",sub_0c86840(&code));
                *reason=0x6d347be1;
                return -1;
            }
        }
    }
    auto* actors=(const Unk_425List*)LookupPointer(0x5a4731d2);
    for (I32 i=0;i<actors->count;++i) {
        progress=19+11u*i/actors->count;
        auto* row=actors->rows+i*40;
        if (!row[0x24])
            continue;
        config=(char*)g_156a488;
        sprintf(dir,"build/%s/%sactor%i",config+0x1558,config+0x2e22,50);
        sprintf(path,"%s.pak",*(const char* const*)(row+8));
        int r=sub_037d3c0((const char*)g_15dee08+0x398,dir,path,g_15c3240);
        if (r<0) {
            *reason=0x88bf3a3f;
            return r;
        }
    }
    progress=30;
    auto* languages=(U8*)&g_1a89630;
    U32 index=*(U32*)(languages+0x6ac);
    sprintf(path,"build/%s/text1/%i.networking",(char*)g_156a488+0x1558,*(I32*)(languages+16+index*64));
    sub_037d860(base,path,!((U8*)g_156a488)[0x2e3d],nullptr,nullptr);
    progress=31;
    sprintf(path,"userdata/%s.txt",(char*)g_15dee08+0x38);
    if (sub_037d860(base,path,false,nullptr,nullptr)>=0) {
        sprintf(dir,"%s/%s",sub_0809680(&g_1647420),path);
        sub_09a2b00((Unk_NetConfig::Config*)g_16f12f8,dir);
    }
    return 0;
}
