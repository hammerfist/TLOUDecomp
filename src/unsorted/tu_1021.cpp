// TU 1021, 0x98e170..0x98ec13, 9 functions. No source path.
// Reconstructed by netlead.
// Immediately before http.cpp. The http-cache path and icon-manager.cpp
// calls identify this as the on-disk cache. Preserves original error paths.
#include "unk/net-tu1021.h"

// @func 0x0098e170 sym=_ZL11sub_098e170PcmPKcz
// @func 0x0098e230 sym=_ZL11sub_098e230PKcibS0_z
ND_TU_STATIC_HELPERS(sub_098e170,sub_098e230)

// @func 0x0098e350
void sub_098e350(Unk_HttpCacheEntry* e)
{
    e->expiry = 0;
    e->length = 0;
    e->key[0] = e->key[1] = 0;
}

// @func 0x0098e370
void sub_098e370(Unk_HttpCacheEntry* e)
{
    sub_098e350(e);
}

// @func 0x0098e390
void sub_098e390(Unk_16e5ee8* cache)
{
    cache->capacity = cache->count = 0;
    cache->entries = nullptr;
}

// @func 0x0098e3a0
int sub_098e3a0(Unk_16e5ee8* cache)
{
    char path[256];
    int fd;
    cache->count = 0;
    sprintf(path,"%stoc%i",cache->path,2);
    if (g_1743038.sub_0a489b0(path,&fd,0,0)<=0) {
        while (cache->count < cache->capacity) {
            int64_t n = 0;
            if (g_1743038.sub_0a48c00(fd,cache->entries+cache->count,48,&n,1,0)>0 || n!=48)
                break;
            ++cache->count;
        }
        g_1743038.sub_0a48ab0(fd);
    }
    return 0;
}

// @func 0x0098e4b0
int sub_098e4b0(Unk_16e5ee8* cache)
{
    char path[256];
    int fd;
    sprintf(path,"%stoc%i",cache->path,2);
    if (g_1743038.sub_0a489b0(path,&fd,0x241,0)<=0) {
        g_1743038.sub_0a48d30(fd,cache->entries,48LL*cache->count,0);
        g_1743038.sub_0a48ab0(fd);
    }
    return 0;
}

// @func 0x0098e550
int sub_098e550(Unk_16e5ee8* cache, int capacity)
{
    sprintf(cache->path,"%s/http-cache/",sub_0809680(&g_1647420));
    sub_0a4ea40(cache->path);
    void* memory = sub_0c7cf50(0x22,"",0,"");
    U64 bytes = sub_0c7d010(0x22);
    alignas(16) U8 storage[512];
    auto* arena = (Unk_Allocator*)storage;
    sub_0c7e9d0(arena,nullptr);
    sub_0c7ec20(arena,memory,bytes);
    PushAllocator(arena,"",0,"");
    cache->count = 0;
    cache->capacity = capacity;
    auto* entries = new Unk_HttpCacheEntry[capacity];
    for (int i=0; i<capacity; ++i)
        sub_098e350(entries+i);
    cache->entries = entries;
    PopAllocator();
    sub_0c7ea10(arena);
    sub_098e3a0(cache);

    int dir;
    g_1743038.OpenDirectorySync(cache->path,&dir);
    Unk_DirEntry item;
    while (g_1743038.sub_0a484d0(dir,&item)<=0) {
        if (item.field_08!=32)
            continue;
        char path[512];
        const char* name = item.name+item.field_0c;
        int i=0;
        for (; i<cache->count; ++i) {
            auto* key = cache->entries[i].key;
            sprintf(path,"%llx%llx",(unsigned long long)key[0],(unsigned long long)key[1]);
            if (strcmp(path,name)==0)
                break;
        }
        if (i==cache->count) {
            sprintf(path,"%s%s",cache->path,name);
            g_1743038.sub_0a48070(path);
        }
    }
    g_1743038.sub_0a48470(dir);
    return 0;
}

// @func 0x0098e7b0
int32_t sub_098e7b0(Unk_16e5ee8* cache, const char* url, void* buf, uint64_t size, uint16_t* status)
{
    if (status)
        *status = 0xffff;
    U64 key[2], now;
    sub_0c68570(url,strlen(url),(U8*)key);
    char path[512];
    sprintf(path,"%s%llx%llx",cache->path,(unsigned long long)key[0],(unsigned long long)key[1]);
    sub_09a2760(&now);
    int slot=0;
    for (; slot<cache->count; ++slot) {
        auto& e = cache->entries[slot];
        if (e.key[0]==key[0] && e.key[1]==key[1] && now<e.expiry)
            break;
    }
    int fd;
    if (slot<cache->count) {
        auto& e = cache->entries[slot];
        if (g_1743038.sub_0a489b0(path,&fd,0,0)<=0) {
            Unk_FileStat stat;
            int64_t n=0;
            if (g_1743038.sub_0a48b00(fd,&stat)<=0 && U64(stat.field_00)<size &&
                g_1743038.sub_0a48c00(fd,buf,stat.field_00,&n,1,0)<=0 && U64(n)<size) {
                U64 digest[2];
                sub_0c68570(buf,n,(U8*)digest);
                if (digest[0]==e.digest[0] && digest[1]==e.digest[1]) {
                    g_1743038.sub_0a48ab0(fd);
                    if (status)
                        *status = 304;
                    return n;
                }
            }
            g_1743038.sub_0a48ab0(fd);
        }
    } else {
        for (slot=0; slot<cache->count; ++slot)
            if (now>cache->entries[slot].expiry)
                break;
        if (slot==cache->count) {
            if (slot<cache->capacity)
                ++cache->count;
            else {
                slot = 0;
                for (int i=1; i<cache->count; ++i)
                    if (cache->entries[i].expiry<cache->entries[slot].expiry)
                        slot = i;
            }
        }
    }
    int n = sub_0991000(url,(char*)buf,size,false,nullptr);
    if (n<=0) {
        // The failure path writes unconditionally at 0x98ebfb.
        *status = -n;
        return n;
    }
    if (status)
        *status = 200;
    if (g_1743038.sub_0a489b0(path,&fd,0x241,0)<=0) {
        g_1743038.sub_0a48d30(fd,buf,n,0);
        g_1743038.sub_0a48ab0(fd);
        auto& e = cache->entries[slot];
        e.key[0] = key[0];
        e.key[1] = key[1];
        sub_0c68570(buf,n,(U8*)e.digest);
        e.expiry = now+0xd693a400u;
        e.length = n;
        sub_098e4b0(cache);
    }
    return n;
}
