// shared/src/ndlib/nd-game-info.cpp (TU 1057, 0x9b0940..0x9b13c3, 48 functions).
// Reconstruction by o55-ndcore-1.  Path from the assert strings.
//
// The engine-side game-information object (vtable 0x14ea568, 37 slots, sizeof >= 0x33c9).
// The game derives from it (TU 61: constructor caller sub_0056780, vtable 0x147a308) and
// stores the product configuration record (0x1d0 bytes, product-config.cpp) at +0x2fa8.
// Most slots are empty defaults; the SpawnActorViewer default asserts
// "You need to implement 'SpawnActorViewer' in the GameInfo class" [N].
// A second, unreferenced class (vtable 0x14ea6a0, 5 slots, no destructor) has its slots here.
//
// The class names are not in the image: Unk_NdGameInfo (file name, INFERRED) and
// Unk_14ea6a0 are placeholders.  Slot return types are read from the return registers
// only (`xor eax,eax` may equally be bool, an integer or a pointer): INFERRED.
// The classes are declared here because no other reconstructed file uses them yet;
// move them to unk/ when TU 61 is reconstructed.
//
#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/process.h"    // U8..U64, g_1769bb0, sub_0a7d840
#include "unk/startup.h"    // Unk_ProductConfig, sub_09b1620, sub_0c86d70, sub_0c6f8e0, g_1524d10
#include "unk/level.h"      // g_181a770

#include <stdint.h>
#include <string.h>

#define ND_GAME_INFO_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/nd-game-info.cpp"

// @func 0x009b0940 sym=_ZL11sub_09b0940PcmPKcz
// @func 0x009b0a00 sym=_ZL11sub_09b0a00PKcibS0_z
ND_TU_STATIC_HELPERS(sub_09b0940, sub_09b0a00)


// Returned in rax:rdx by slot +0x68 (UNRESOLVED type).
struct Unk_NdGameInfoPair
{
    U64 a;
    U64 b;
};

// +0x118..+0x2e38, cleared as one block by the constructor (memset 0x2d20).
struct Unk_NdGameInfo_118
{
    U8   pad_118[0xd18 - 0x118];
    char field_d18[0x1558 - 0xd18];   // +0xd18 [V] directory string used by ReadProductCode ('%s/sce_sys/nptitle.dat')
    char field_1558[0x40];            // +0x1558 [V] strncpy "main"
    U8   pad_1598[0x1d98 - 0x1598];
    char field_1d98[0x40];            // +0x1d98 [V] strncpy "ps4/t1ps4final-1.11", last byte cleared
    U8   pad_1dd8[0x29d8 - 0x1dd8];
    char field_29d8[0x40];            // +0x29d8 [V] strncpy "main"
    U8   pad_2a18[0x2e21 - 0x2a18];
    bool field_2e21;                  // +0x2e21 [V] 1
    U8   pad_2e22[0x2e38 - 0x2e22];
};

// +0x2e95..+0x2eab, value-initialised as one block (22-byte clear).
struct Unk_NdGameInfo_2e95
{
    bool field_00;              // +0x2e95
    bool field_01;              // +0x2e96 [V] read by slot +0xc0 (0x57540)
    U8   pad_02[0x16 - 2];
};

class Unk_NdGameInfo
{
public:
    Unk_NdGameInfo();
    void sub_09b0e80(const char* productCode);
    Unk_ProductConfig* sub_09b0ec0();
    Unk_ProductConfig* sub_09b0ed0();

    virtual ~Unk_NdGameInfo();                          // +0x00 / +0x08
    virtual bool        vf_10();                        // +0x10
    virtual bool        vf_18();                        // +0x18
    virtual U32         vf_20();                        // +0x20
    virtual bool        vf_28();                        // +0x28
    virtual U32         vf_30();                        // +0x30
    virtual U32         vf_38();                        // +0x38
    virtual U32         vf_40();                        // +0x40
    virtual U32         vf_48();                        // +0x48
    virtual U32         vf_50();                        // +0x50
    virtual U32         vf_58();                        // +0x58
    virtual U32         vf_60();                        // +0x60
    virtual Unk_NdGameInfoPair vf_68();                 // +0x68
    virtual U32         vf_70();                        // +0x70
    virtual U8          vf_78();                        // +0x78
    virtual U32         vf_80();                        // +0x80
    virtual void        vf_88();                        // +0x88
    virtual U32         vf_90();                        // +0x90
    virtual U32         vf_98();                        // +0x98
    virtual U32         vf_a0();                        // +0xa0
    virtual U32         vf_a8();                        // +0xa8
    virtual void*       SpawnActorViewer();             // +0xb0 [N] (arguments UNRESOLVED)
    virtual U32         vf_b8();                        // +0xb8
    // +0xc0: inline accessor, the copy kept by the linker is 0x57540 (TU 61).
    virtual bool        vf_c0() { return field_2e95.field_01; }
    virtual void        vf_c8();                        // +0xc8
    virtual U32         vf_d0();                        // +0xd0
    virtual void        vf_d8();                        // +0xd8
    virtual void        vf_e0();                        // +0xe0
    virtual void        vf_e8();                        // +0xe8
    virtual U32         vf_f0();                        // +0xf0
    virtual U32         vf_f8();                        // +0xf8
    virtual void        vf_100();                       // +0x100
    virtual U32         vf_108();                       // +0x108
    virtual void        vf_110();                       // +0x110
    virtual void        vf_118();                       // +0x118 (called directly by the override 0x57470)
    virtual void        vf_120();                       // +0x120

    U32         field_08;           // +0x08 [V] 0
    U8          pad_0c[0x110 - 0x0c];
    const char* field_110;          // +0x110 [V] "_unknown_game_"
    Unk_NdGameInfo_118 field_118;   // +0x118 [V] memset
    U32         field_2e38;         // +0x2e38 [V] 2
    U8          field_2e3c;         // +0x2e3c [V] 0
    U8          field_2e3d;         // +0x2e3d [V] 0
    U8          field_2e3e;         // +0x2e3e [V] 0
    U8          field_2e3f;         // +0x2e3f [V] 0
    U8          pad_2e40[0x2e60 - 0x2e40];
    U64         field_2e60;         // +0x2e60 [V] 0
    U32         field_2e68;         // +0x2e68 [V] 0
    U8          pad_2e6c[4];
    U64         field_2e70;         // +0x2e70 [V] 0
    U16         field_2e78;         // +0x2e78 [V] 0
    U8          field_2e7a;         // +0x2e7a [V] 0
    U8          pad_2e7b;
    U16         field_2e7c;         // +0x2e7c [V] 0
    bool        field_2e7e;         // +0x2e7e [V] 1
    bool        field_2e7f;         // +0x2e7f [V] sub_0c86d70()
    bool        field_2e80;         // +0x2e80 [V] 1
    bool        field_2e81;         // +0x2e81 [V] 1
    U8          field_2e82[13];     // +0x2e82 [V] cleared (13 bytes)
    U8          pad_2e8f[3];
    bool        field_2e92;         // +0x2e92 [V] 1
    U8          pad_2e93[2];
    Unk_NdGameInfo_2e95 field_2e95; // +0x2e95 [V] cleared as one 22-byte block
    bool        field_2eab;         // +0x2eab [V] 1
    U32         field_2eac;         // +0x2eac [V] 1
    U32         field_2eb0;         // +0x2eb0 [V] 1
    U32         field_2eb4;         // +0x2eb4 [V] 1
    U32         field_2eb8;         // +0x2eb8 [V] 0
    U32         field_2ebc;         // +0x2ebc [V] 1
    U32         field_2ec0;         // +0x2ec0 [V] 1
    U32         field_2ec4;         // +0x2ec4 [V] 1
    U32         field_2ec8;         // +0x2ec8 [V] 1
    U32         field_2ecc;         // +0x2ecc [V] 0
    U8          pad_2ed0[4];
    I32         field_2ed4;         // +0x2ed4 [V] -1
    float       field_2ed8;         // +0x2ed8 [V] -1.0
    U8          field_2edc;         // +0x2edc [V] 0
    U8          pad_2edd[3];
    float       field_2ee0;         // +0x2ee0 [V] 30.0
    U8          field_2ee4;         // +0x2ee4 [V] 0
    U8          pad_2ee5[3];
    U32         field_2ee8;         // +0x2ee8 [V] 60
    U32         field_2eec;         // +0x2eec [V] 0
    U8          field_2ef0[0x40];   // +0x2ef0 [V] cleared
    U32         field_2f30;         // +0x2f30 [V] 2
    U32         field_2f34;         // +0x2f34 [V] 0
    U8          field_2f38[0x18];   // +0x2f38 [V] cleared (after the big memset)
    I32         field_2f50;         // +0x2f50 [V] -1; copied into the product config by sub_09b0e80
    U32         field_2f54;         // +0x2f54 [V] 0x75b553ff (string-id hash, UNRESOLVED)
    U64         field_2f58;         // +0x2f58 [V] 0
    U8          field_2f60;         // +0x2f60 [V] 0
    U8          pad_2f61[3];
    U8          field_2f64[0x10];   // +0x2f64 [V] cleared
    U8          field_2f74;         // +0x2f74 [V] 0
    U8          pad_2f75[7];
    U8          field_2f7c;         // +0x2f7c [V] 0
    U8          field_2f7d;         // +0x2f7d [V] 0
    U8          field_2f7e;         // +0x2f7e [V] 0
    U8          pad_2f7f;
    U32         field_2f80[4];      // +0x2f80 [V] constants (string-id hashes?, UNRESOLVED)
    U32         field_2f90;         // +0x2f90 [V] 0x918e6e5f
    U32         field_2f94;         // +0x2f94 [V] 0xfca780b5
    U8          field_2f98;         // +0x2f98 [V] 0
    U8          pad_2f99[3];
    U32         field_2f9c;         // +0x2f9c [V] 0xdfd6069b
    U32         field_2fa0;         // +0x2fa0 [V] 0x36abdb1f
    U32         field_2fa4;         // +0x2fa4 [V] 0x20
    Unk_ProductConfig m_productConfig;  // +0x2fa8 [V] 0x1d0 bytes, filled by sub_09b0e80
    U8          field_3178;         // +0x3178 [V] 0
    U8          pad_3179[0x31b9 - 0x3179];
    U8          field_31b9;         // +0x31b9 [V] 0
    U8          pad_31ba[0x31c4 - 0x31ba];
    U8          field_31c4;         // +0x31c4 [V] 0
    U8          field_31c5;         // +0x31c5 [V] 0
    U8          pad_31c6[2];
    U32         field_31c8;         // +0x31c8 [V] 10
    U32         field_31cc;         // +0x31cc [V] 0
    U8          pad_31d0;
    U8          field_31d1;         // +0x31d1 [V] 0
    U8          pad_31d2[0x3200 - 0x31d2];
    U32         field_3200;         // +0x3200 [V] 0
    U32         field_3204;         // +0x3204 [V] 0
    U8          field_3208;         // +0x3208 [V] 0
    U8          pad_3209[7];
    U8          field_3210[0x10];   // +0x3210 [V] cleared
    U32         field_3220;         // +0x3220 [V] 0x1d0271c1
    U8          field_3224[0x28];   // +0x3224 [V] cleared (after the big memset)
    U8          pad_324c[4];
    U8          field_3250[0x48];   // +0x3250 [V] cleared (after the big memset)
    U8          pad_3298[0x32d8 - 0x3298];
    U8          field_32d8[6];      // +0x32d8 [V] cleared (after the big memset)
    U8          pad_32de[0x331d - 0x32de];
    U8          field_331d[7];      // +0x331d [V] cleared (after the big memset)
    U8          pad_3324[0x33c8 - 0x3324];
    bool        field_33c8;         // +0x33c8 [V] 0; set by vf_118
};

// 16-byte value returned through a hidden sret pointer and copied unaligned (vmovups) by
// Unk_14ea6a0::vf_18: four 4-byte members with a user-provided copy constructor (INFERRED;
// the type is UNRESOLVED).
struct Unk_14ea6a0_Value
{
    float x, y, z, w;
    Unk_14ea6a0_Value(const Unk_14ea6a0_Value& o) : x(o.x), y(o.y), z(o.z), w(o.w) {}
};

// Second class (vtable 0x14ea6a0); no constructor or user found.
class Unk_14ea6a0
{
public:
    virtual U32      vf_00();                           // +0x00
    virtual U32      vf_08();                           // +0x08
    virtual U32      vf_10();                           // +0x10
    virtual Unk_14ea6a0_Value vf_18(const Unk_14ea6a0_Value& v);   // +0x18
    virtual U32      vf_20();                           // +0x20
};

// @func 0x009b0b20
// INFERRED: the order (initialiser list, then the block clear and the strings in the
// body) follows the order of the stores around the memset and strncpy calls.
Unk_NdGameInfo::Unk_NdGameInfo()
    : field_08(0)
    , field_110("_unknown_game_")
    , field_2e38(2)
    , field_2e3c(0)
    , field_2e3d(0)
    , field_2e3e(0)
    , field_2e60(0)
    , field_2e68(0)
    , field_2e70(0)
    , field_2e78(0)
    , field_2e7a(0)
    , field_2e7c(0)
    , field_2e7e(true)
    , field_2e80(true)
    , field_2e81(true)
    , field_2e82()
    , field_2e92(true)
    , field_2e95()
    , field_2eab(true)
    , field_2eac(1)
    , field_2eb0(1)
    , field_2eb4(1)
    , field_2eb8(0)
    , field_2ebc(1)
    , field_2ec0(1)
    , field_2ec4(1)
    , field_2ec8(1)
    , field_2ecc(0)
    , field_2ed4(-1)
    , field_2ed8(-1.0f)
    , field_2edc(0)
    , field_2ee0(30.0f)
    , field_2ee4(0)
    , field_2ee8(60)
    , field_2eec(0)
    , field_2f30(2)
    , field_2f34(0)
    , field_2f50(-1)
    , field_2f54(0x75b553ff)
    , field_2f58(0)
    , field_2f60(0)
    , field_2f64()
    , field_2f74(0)
    , field_2f7c(0)
    , field_2f7d(0)
    , field_2f7e(0)
    , field_2f80{ 0xb71db303, 0xc7d6e83b, 0xc7d6e83b, 0x975024a6 }
    , field_2f90(0x918e6e5f)
    , field_2f94(0xfca780b5)
    , field_2f98(0)
    , field_2f9c(0xdfd6069b)
    , field_2fa0(0x36abdb1f)
    , field_2fa4(0x20)
    , field_31b9(0)
    , field_31c4(0)
    , field_31c5(0)
    , field_31c8(10)
    , field_31cc(0)
    , field_31d1(0)
    , field_3200(0)
    , field_3204(0)
    , field_3208(0)
    , field_3210()
    , field_3220(0x1d0271c1)
    , field_33c8(false)
{
    field_2e3f = 0;
    __builtin_memset(field_2ef0, 0, sizeof(field_2ef0));
    field_3178 = 0;
    __builtin_memset(&field_118, 0, sizeof(field_118));
    __builtin_memset(field_2f38, 0, sizeof(field_2f38));
    __builtin_memset(field_3224, 0, sizeof(field_3224));
    __builtin_memset(field_3250, 0, sizeof(field_3250));
    __builtin_memset(field_32d8, 0, sizeof(field_32d8));
    __builtin_memset(field_331d, 0, sizeof(field_331d));
    strncpy(field_118.field_1558, "main", sizeof(field_118.field_1558));
    strncpy(field_118.field_1d98, "ps4/t1ps4final-1.11", sizeof(field_118.field_1d98));
    field_118.field_1d98[sizeof(field_118.field_1d98) - 1] = 0;
    field_118.field_2e21 = true;
    strncpy(field_118.field_29d8, "main", sizeof(field_118.field_29d8));
    field_2e7f = sub_0c86d70();
}

// @func 0x009b0e80
// Copy the product configuration registered for the code; a non-negative +0x2f50
// overrides the record's dword at +0x1b4 (UNRESOLVED field of Unk_ProductConfig).
void Unk_NdGameInfo::sub_09b0e80(const char* productCode)
{
    m_productConfig = *sub_09b1620(productCode);
    if (field_2f50 >= 0)
        *(I32*)((U8*)&m_productConfig + 0x1b4) = field_2f50;
}

// @func 0x009b0ec0
// Two identical accessors with different callers (42 and 7); INFERRED to be two
// distinct getters (perhaps const / non-const) of the product configuration.
Unk_ProductConfig* Unk_NdGameInfo::sub_09b0ec0()
{
    return &m_productConfig;
}

// @func 0x009b0ed0
Unk_ProductConfig* Unk_NdGameInfo::sub_09b0ed0()
{
    return &m_productConfig;
}

// @func 0x009b0ee0
// Name: 'SpawnActorViewer' [string-evidence: assert function name, nd-game-info.cpp line 0xf3].
void* Unk_NdGameInfo::SpawnActorViewer()
{
    RECON_ASSERTF(false, "false", ND_GAME_INFO_FILE, "SpawnActorViewer", 0xf3,
                  "You need to implement 'SpawnActorViewer' in the GameInfo class");
    return NULL;
}

// @func 0x009b1110
// INFERRED role: reset for a new game: set +0x33c8, clear a process-manager flag and a
// debug option byte, reset a level dword, and reseed the random generator and the
// process user-id counter with 12345.
void Unk_NdGameInfo::vf_118()
{
    field_33c8 = true;
    g_1769bb0.field_0b = 0;
    g_1524d10[0xe4] = 0;
    *(U32*)(g_181a770 + 0x7b8) = 0xffffffff;
    sub_0c6f8e0(12345);
    sub_0a7d840(12345);
}

// @func 0x009b1160
Unk_14ea6a0_Value Unk_14ea6a0::vf_18(const Unk_14ea6a0_Value& v)
{
    return v;
}

// @func 0x009b1180 sym=_ZN14Unk_NdGameInfoD0Ev

// @func 0x009b1170 sym=_ZN14Unk_NdGameInfoD1Ev
Unk_NdGameInfo::~Unk_NdGameInfo()
{
}

// @func 0x009b1190
bool Unk_NdGameInfo::vf_10() { return true; }
// @func 0x009b11a0
bool Unk_NdGameInfo::vf_18() { return true; }
// @func 0x009b11b0
U32 Unk_NdGameInfo::vf_20() { return 0; }
// @func 0x009b11c0
bool Unk_NdGameInfo::vf_28() { return true; }
// @func 0x009b11d0
U32 Unk_NdGameInfo::vf_30() { return 0; }
// @func 0x009b11e0
U32 Unk_NdGameInfo::vf_38() { return 0; }
// @func 0x009b11f0
U32 Unk_NdGameInfo::vf_40() { return 0; }
// @func 0x009b1200
U32 Unk_NdGameInfo::vf_48() { return 0; }
// @func 0x009b1210
U32 Unk_NdGameInfo::vf_50() { return 0; }
// @func 0x009b1220
U32 Unk_NdGameInfo::vf_58() { return 0; }
// @func 0x009b1230
U32 Unk_NdGameInfo::vf_60() { return 0; }

// @func 0x009b1240
Unk_NdGameInfoPair Unk_NdGameInfo::vf_68()
{
    Unk_NdGameInfoPair r = { 0, 0 };
    return r;
}

// @func 0x009b1250
U32 Unk_NdGameInfo::vf_70() { return 0; }
// @func 0x009b1260
U8 Unk_NdGameInfo::vf_78() { return 0xff; }
// @func 0x009b1270
U32 Unk_NdGameInfo::vf_80() { return 0; }
// @func 0x009b1280
void Unk_NdGameInfo::vf_88() {}
// @func 0x009b1290
U32 Unk_NdGameInfo::vf_90() { return 0; }
// @func 0x009b12a0
U32 Unk_NdGameInfo::vf_98() { return 0; }
// @func 0x009b12b0
U32 Unk_NdGameInfo::vf_a0() { return 0; }
// @func 0x009b12c0
U32 Unk_NdGameInfo::vf_a8() { return 0; }
// @func 0x009b12d0
U32 Unk_NdGameInfo::vf_b8() { return 0; }
// @func 0x009b12e0
void Unk_NdGameInfo::vf_c8() {}
// @func 0x009b12f0
U32 Unk_NdGameInfo::vf_d0() { return 0; }
// @func 0x009b1300
void Unk_NdGameInfo::vf_d8() {}
// @func 0x009b1310
void Unk_NdGameInfo::vf_e0() {}
// @func 0x009b1320
void Unk_NdGameInfo::vf_e8() {}
// @func 0x009b1330
U32 Unk_NdGameInfo::vf_f0() { return 0; }
// @func 0x009b1340
U32 Unk_NdGameInfo::vf_f8() { return 0; }
// @func 0x009b1350
void Unk_NdGameInfo::vf_100() {}
// @func 0x009b1360
U32 Unk_NdGameInfo::vf_108() { return 0; }
// @func 0x009b1370
void Unk_NdGameInfo::vf_110() {}
// @func 0x009b1380
void Unk_NdGameInfo::vf_120() {}

// @func 0x009b1390
U32 Unk_14ea6a0::vf_00() { return 0; }
// @func 0x009b13a0
U32 Unk_14ea6a0::vf_08() { return 0; }
// @func 0x009b13b0
U32 Unk_14ea6a0::vf_10() { return 0; }
// @func 0x009b13c0
U32 Unk_14ea6a0::vf_20() { return 0; }


#include "unk/ndlib-io.h"
#include <stdio.h>
#include <string.h>
// @func 0x009b0f50
int ReadProductCode(Unk_NdGameInfo* info,Unk_FileSystem* fs,char* titleId,U32 maxTitleId,char* product,int capacity) {
    char path[1024];
    snprintf(path,1023,"%s/sce_sys/nptitle.dat",info->field_118.field_d18);
    path[1023]=0;
    int fh;
    int ok=0;
    if (fs->sub_0a489b0(path,&fh,0,0)<=0) {
        char data[1024];
        Unk_FileStat stat;
        stat.field_00=0;
        fs->sub_0a48b00(fh,&stat);
        int size=stat.field_00;
        if (size>0) {
            int64_t count=0;
            if (fs->sub_0a48c00(fh,data,size,&count,1,0)<=0 && count>=160) {
                RECON_ASSERT(maxTitleId>=9,"s_productCodeSize <= maxNumTitleId",ND_GAME_INFO_FILE,"ReadProductCode",284);
                strncpy(titleId,data+16,9);
                titleId[9]=0;
                strncpy(product,data+32,capacity);
                ok=1;
            }
        }
        fs->sub_0a48ab0(fh);
    }
    return ok;
}
