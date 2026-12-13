// TU 1037, 0x9a2920..0x9a2f9b, 5 functions. No source path string.
// Module inferred from neighbouring ndlib/net units.
#include "unk/nd-tu-statics.h"
#include "unk/net-tu1037.h"

// @func 0x009a2920 sym=_ZL11sub_09a2920PcmPKcz
// @func 0x009a29e0 sym=_ZL11sub_09a29e0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_09a2920,sub_09a29e0)

using namespace Unk_NetConfig;

// @func 0x009a2b00
int sub_09a2b00(Config* state,const char* path)
{
    Unk_AllocContext context={20};
    return sub_09a2b20(state,path,&context);
}

// @func 0x009a2b20
int sub_09a2b20(Config* state,const char* path,const Unk_AllocContext* context)
{
    Unk_FileStat stat;
    if (g_1524a70.field_28->sub_0a488c0(path,&stat)>0) return -1;
    Unk_AllocContext copy=*context;
    state->text=(char*)sub_0c812c0(stat.field_00+1,&copy,8);
    int32_t handle;
    if (g_1524a70.field_28->sub_0a489b0(path,&handle,0,0)>0) return -1;
    int64_t bytes;
    int result=g_1524a70.field_28->sub_0a48c00(handle,state->text,stat.field_00,&bytes,0,0);
    g_1524a70.field_28->sub_0a48ab0(handle);
    if (result>0) return -1;
    int32_t size=int32_t(stat.field_00);
    state->text[size]=0;

    // Pass one counts pairs and terminates tokens in the shared buffer.
    // The second pass walks those same NUL separators.
    for (int pass=0;pass<2;++pass) {
        if (pass) {
            copy=*context;
            state->entries=(Entry*)sub_0c812c0(state->count*sizeof(Entry),&copy,8);
        }
        state->count=0;
        char* p=state->text;
        char* end=p+size;
        while (p<end) {
            char* key=token(p,end);
            char* value=token(p,end);
            if (*key && *value) {
                if (pass) state->entries[state->count]={StringToStringId(key,true),value};
                ++state->count;
            }
        }
    }
    return 0;
}

// @func 0x009a2f60
const char* sub_09a2f60(void* object,uint32_t key)
{
    auto* config=(Config*)object;
    for (uint32_t i=0;i<config->count;++i)
        if (config->entries[i].key==key) return config->entries[i].value;
    return nullptr;
}
