// shared/src/gamelib/save/gamedata.cpp (TU 837, 0x809440..0x80987f, 6 functions).
// Reconstruction by opus55-nav-1.  Path from the assert strings.
//
// Game data stored in the download-data area (/download0): Init checks the area, builds
// the per-user directory 'users/<id>' under the root and creates it; two helpers read and
// write whole files below the root through the engine file system.
//
// Names with image evidence: Init (assert function name, expression 'ret == SCE_OK').
// The SCE functions are SDK-known (NID-resolved imports).  Class names are placeholders.
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "unk/assert.h"
#include "unk/startup.h"     // g_1524a70 (field_28: file system)
#include "unk/ndlib-io.h"    // Unk_FileSystem, sub_0a4ea40
#include "unk/sce-pad.h"     // sceUserServiceInitialize, sceUserServiceGetInitialUser

#define GAMEDATA_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/save/gamedata.cpp"

#define SCE_OK                                  0
#define SCE_APP_CONTENT_ERROR_NOT_INITIALIZED   ((int)0x80d90001)
#define SCE_APP_CONTENT_ERROR_PARAMETER         ((int)0x80d90002)
#define SCE_APP_CONTENT_ERROR_NOT_MOUNTED       ((int)0x80d90004)
#define SCE_USER_SERVICE_ERROR_ALREADY_INITIALIZED ((int)0x80960003)

extern "C" int sceAppContentDownloadDataGetAvailableSpaceKb(const char* mountPoint, size_t* pKb);

// The game data object (g_1647420). [V offsets]
class Unk_GameData
{
public:
    int Init(const char* subDir);
    char* GetRoot() { return m_root; }

    void*    vptr;               // +0x000 INFERRED (sub_0809680 returns this + 8)
    char     m_root[0x220];      // +0x008 '/download0[/subDir]'
    uint32_t m_availableKb;      // +0x228
    uint8_t  pad_22c[0x100];
    char     m_userDir[0x80];    // +0x32c 'users/<id>'
    uint8_t  m_3ac;              // +0x3ac cleared by sub_0809870
};
extern Unk_GameData g_1647420;

// Mount point name passed to the app-content call: 16 bytes at rbp-0x38 [V 0x809452], an address
// that is not 16-aligned, so a structure holding the characters rather than a bare char array
// (clang gives a 16-byte char array 16-byte alignment).  File-local overlay; name UNRESOLVED.
struct Unk_MountPoint { char m_data[0x10]; };

// @func 0x00809440
// Name: Init [string-evidence: assert function name, expression 'ret == SCE_OK'].
int Unk_GameData::Init(const char* subDir)
{
    size_t availableKb = 0;
    Unk_MountPoint mountPoint;
    strncpy(mountPoint.m_data, "/download0", sizeof(mountPoint.m_data));
    int ret = sceAppContentDownloadDataGetAvailableSpaceKb(mountPoint.m_data, &availableKb);
    if (ret != SCE_OK) {
        const char* err;
        switch (ret) {
        case SCE_APP_CONTENT_ERROR_NOT_INITIALIZED: err = "SCE_APP_CONTENT_ERROR_NOT_INITIALIZED"; break;
        case SCE_APP_CONTENT_ERROR_PARAMETER:       err = "SCE_APP_CONTENT_ERROR_PARAMETER"; break;
        default:
            err = ret == SCE_APP_CONTENT_ERROR_NOT_MOUNTED ? "SCE_APP_CONTENT_ERROR_NOT_MOUNTED" : "???";
            break;
        }
        printf("sceAppContentDownloadDataGetAvailableSpaceKb() error ret = %s [%x]\n", err, ret);
        puts("*************************************************************************************************");
        puts("*** Unable to access /download0. param.sfo probably missing. Check your VS working directory. ***");
        puts("*************************************************************************************************");
        RECON_ASSERT(ret == SCE_OK, "ret == SCE_OK", GAMEDATA_FILE, "Init", 0x37);
        return -1;
    }
    printf("sceAppContentDownloadDataGetAvailableSpaceKb() available space kb = [%ld]\n", availableKb);
    m_availableKb = (uint32_t)availableKb;

    int32_t userId = 0;
    char userName[0x80];
    int r = sceUserServiceInitialize(NULL);
    if ((r == SCE_OK || r == SCE_USER_SERVICE_ERROR_ALREADY_INITIALIZED)
        && sceUserServiceGetInitialUser(&userId) == SCE_OK)
        snprintf(userName, sizeof(userName), "%d", userId);
    else
        snprintf(userName, sizeof(userName), "UNKNOWNUSER");
    snprintf(m_userDir, sizeof(m_userDir), "users/%s", userName);
    m_userDir[sizeof(m_userDir) - 1] = 0;

    if (subDir)
        sprintf(m_root, "/download0/%s", subDir);
    else
        strcpy(m_root, "/download0");

    char path[0x400];
    snprintf(path, sizeof(path) - 1, "%s/%s", m_root, m_userDir);
    sub_0a4ea40(path);
    return 0;
}

// @func 0x00809670
// INFERRED: returns 0 (callers sub_0309a00, sub_0310b00).  UNRESOLVED: role.
int sub_0809670()
{
    return 0;
}

// @func 0x00809680
// Root directory of a game data object.
char* sub_0809680(Unk_GameData* pData)
{
    return pData->GetRoot();
}

// Whole-file access below the game data root.  The first parameter is unused: these are
// members of an object other than g_1647420.  UNRESOLVED: that class.
class Unk_GameDataIo
{
public:
    bool ReadFile(const char* name, void* buf, int size, uint32_t* pRead);
    bool WriteFile(const char* name, const void* buf, int size);
    void vf_clear3ac();
};

// @func 0x00809690
// Reads `size` bytes of root/name.  With pRead, stores the count read; otherwise succeeds
// only when the whole buffer was read.
bool Unk_GameDataIo::ReadFile(const char* name, void* buf, int size, uint32_t* pRead)
{
    char path[0x100];
    snprintf(path, sizeof(path), "%s/%s", g_1647420.m_root, name);
    path[sizeof(path) - 1] = 0;
    int32_t fh;
    if (g_1524a70.field_28->sub_0a489b0(path, &fh, 0, 0) > 0)
        return false;
    int64_t read = 0;
    int ret = g_1524a70.field_28->sub_0a48c00(fh, buf, size, &read, 0, 0);
    g_1524a70.field_28->sub_0a48ab0(fh);
    if (ret > 0)
        return false;
    if (pRead)
        *pRead = (uint32_t)read;
    else if (read != size)
        return false;
    return true;
}

// @func 0x008097a0
// Writes `size` bytes to root/name (open flags 0x241: write | create | truncate).
bool Unk_GameDataIo::WriteFile(const char* name, const void* buf, int size)
{
    char path[0x100];
    snprintf(path, sizeof(path), "%s/%s", g_1647420.m_root, name);
    path[sizeof(path) - 1] = 0;
    int32_t fh;
    if (g_1524a70.field_28->sub_0a489b0(path, &fh, 0x241, 0) > 0)
        return false;
    int ret = g_1524a70.field_28->sub_0a48d30(fh, buf, size, 0);
    g_1524a70.field_28->sub_0a48ab0(fh);
    return ret <= 0;
}

// @func 0x00809870
// Virtual slot (table 0x1555020) that clears g_1647420 +0x3ac.
void Unk_GameDataIo::vf_clear3ac()
{
    g_1647420.m_3ac = 0;
}
