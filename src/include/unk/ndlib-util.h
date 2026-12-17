// Provisional shared declarations for ndlib/util (TUs 1385-1403).
// NOT an original header.  Owner: recon-util.
//
// Per-field evidence tags: [V] access verified in the image (address given),
// [I] role inferred, [N] name evidenced (string / assert text).
// Each TU has its own section below; keep edits inside your section and keep the
// header compilable (every ndlib/util source includes it).
#pragma once

#include <stdint.h>
#include <stddef.h>

#include "unk/process-handle.h"

// ---- TU 1385 type-factory.cpp ----
// TypeFactory [N: messages "TypeFactory: Out of bits in m_parents!", asserts naming
// m_typeCount / m_parents / m_index].  A 257-bucket hash of type records keyed by a
// 32-bit id (string id [I]) plus a list of secondary records.  Global instance
// g_1a89ce8 (.bss, lazily initialised by the functions that use it).
struct Unk_DLink {                       // intrusive circular list node / head
    Unk_DLink *next;                     // +0x00 [V] (m_pNext [N] type-factory.h "Link")
    Unk_DLink *prev;                     // +0x08 [V] (m_pPrev [N])
};

typedef void *(*Unk_TypeCreateFn)(void *a, void *b);   // [V 0xbebbc0] args forwarded, [I] types

struct Unk_TypeRecord {                  // 0x90 bytes [I], built by sub_0beb8e0
    Unk_DLink        link;               // +0x00 [V] bucket chain
    uint32_t         id;                 // +0x10 [V] hash key
    uint32_t         m_index;            // +0x14 [V][N] registration order, < 0x200
    uint32_t         parentId;           // +0x18 [V] followed by StartUp
    uint32_t         pad_1c;
    uint64_t         m_parents[8];       // +0x20 [V][N] 512-bit set of ancestor indices
    int64_t          field_60;           // +0x60 [V] ctor arg 5; lookup default -1 (0xbec0c0)
    Unk_TypeCreateFn create;             // +0x68 [V] ctor arg 4; called by 0xbebbc0 / 0xbec020
    void            *field_70;           // +0x70 [V] ctor arg 2; returned by 0xbec070
    uint8_t          locked;             // +0x78 [V] set by 0xbebc70; blocks list edits [I]
    uint8_t          pad_79[7];
    Unk_DLink        children;           // +0x80 [V] list head, nodes Unk_TypeRange [I]
};

struct Unk_TypeRange {                   // node in Unk_TypeRecord::children [V 0xbebc80]
    Unk_DLink link;                      // +0x00
    int64_t   base;                      // +0x10 [V] signed compare
    uint32_t  count;                     // +0x18 [V] range is [base, base + count)
};

struct Unk_TypeAlias {                   // 0x20 bytes, built by sub_0bebcd0
    Unk_DLink link;                      // +0x00 [V] TypeFactory::aliases chain
    uint32_t  id;                        // +0x10 [V] key (0xbebfe0)
    uint32_t  field_14;                  // +0x14 [V] ctor arg
    uint64_t  field_18;                  // +0x18 [V] ctor arg
};

struct TypeFactory {                     // 0x1028 bytes [V 0xbebe40]
    uint8_t   m_init;                    // +0x00 [V] lazily set
    uint32_t  m_typeCount;               // +0x04 [V][N]
    Unk_DLink buckets[257];              // +0x08 [V] id % 257
    Unk_DLink aliases;                   // +0x1018 [V] Unk_TypeAlias list

    void Register(Unk_TypeRecord *rec);  // 0xbeb940 [N assert function name]
    void StartUp();                      // 0xbebe80 [N assert function name]
};

extern TypeFactory g_1a89ce8;

// ---- TU 1386 boxedvalue.cpp ----
// BoxedValue [N: message "Never ask a BoxedValue for a pointer ..."]: a 16-byte tagged
// value.  Type ids come from the descriptor table g_153bb58 (names are its strings):
// 0 invalid, 1 bool, 2 I32, 3 U32, 4 I64, 5 U64, 6 F32, 7 const char*, 8 ProcessHandle
// (DC::kBoxableTypeProcessHandle [N]), 9 const void*, 10 SMath::Point, 11 SMath::Vector,
// 12 Locator.  Ids >= 9 with a clone callback own a heap copy at m_value.
struct BoxedValue;
typedef void *(*Unk_BoxableCloneFn)(const void *src, size_t size, uint32_t align);
typedef int (*Unk_BoxableFormatFn)(char *buf, size_t size, const BoxedValue *v);

struct Unk_BoxableType {                 // 0x28 bytes [V table 0x153bb58]
    Unk_BoxableCloneFn  clone;           // +0x00 [V 0xbecd51] (0xbec4b0 for 10..12)
    Unk_BoxableFormatFn format;          // +0x08 [V 0xbece3a]
    uint32_t            size;            // +0x10 [V] passed to clone
    uint32_t            typeId;          // +0x14 [V] Lookup key
    uint32_t            align;           // +0x18 [V] passed to clone
    uint32_t            pad_1c;
    const char         *name;            // +0x20 [V] table strings
};

// Unk_ProcessHandle: unk/process-handle.h (shared with unk/process.h).

struct Unk_SMathVec4 {                   // SMath::Point / SMath::Vector [N type names]
    float v[4];
    Unk_SMathVec4() {}
    Unk_SMathVec4(const Unk_SMathVec4 &o)   // INFERRED: user copy ctor (returned via sret [V])
    { v[0] = o.v[0]; v[1] = o.v[1]; v[2] = o.v[2]; v[3] = o.v[3]; }
};

struct BoxedValue {                      // 0x10 bytes
    uint64_t m_value;                    // +0x00 [V] scalar bits or pointer
    uint32_t m_extra;                    // +0x08 [V] ProcessHandle id [I]
    uint32_t m_type;                     // +0x0c [V] type id (GetType() [N])

    void         *GetPointer() const;    // 0xbecb50 [N]
    Unk_SMathVec4 GetAsPoint() const;    // 0xbed120 [N]
    Unk_SMathVec4 GetAsVector() const;   // 0xbed190 [N]
};
// 0xbecb40 (4 bytes): store one pointer (*p = v); used to box a pointer value.  Same prototype as
// the local copies in character-lip-sync.cpp and others (declared here by o55-caudio-2).
void sub_0becb40(void **p, void *v);
// 0xbecb20 (boxedvalue.cpp): box a process handle (declared here by o55-caudio-2).
void sub_0becb20(BoxedValue *v, Unk_ProcessHandle h);

extern Unk_BoxableType  g_153bb58[13];   // .data, built-in descriptors
extern Unk_BoxableType *g_1a8ad10[32];   // g_apBoxableTypes [N], kMaxBoxableTypes 32 [V]
extern uint32_t         g_1a8ae10;       // g_numRegisteredBoxableTypes [N]
extern char             g_1a8ae20[0x100];// ToString buffer [V 0xbece43]

// ---- TU 1387 ----

// ---- TU 1388 ----

// ---- TU 1389 look-utils.cpp ----
// Character "looks": a tree of look meshes resolved into a flat ResolvedLook [N: messages
// "ResolvedLook::kMaxMeshes", "ResolvedLook::kMaxPropSets"; asserts m_numMeshes,
// m_numMissingMeshes, m_numPropSets, lookMesh.m_variationIndices].
struct Unk_RandomMother;                 // corelib RNG state (tu_1490.cpp)

struct Unk_LookTint {                    // colour table [V 0xbeeb1a..0xbeec29]
    int32_t count;                       // +0x00
    uint32_t pad_04;
    const float (*colors)[4];            // +0x08 RGBA floats, stride 0x10
};

struct Unk_LookMesh;
struct Unk_LookMeshArray {               // [V 0xbee740]
    Unk_LookMesh **items;                // +0x00
    uint32_t       count;                // +0x08
};

struct Unk_LookMesh {                    // [V ResolveRecursive]
    uint32_t           field_00;
    uint32_t           meshId;           // +0x04 [V] 0 / 0xf114b39d = no mesh [I]
    uint32_t           propSetId;        // +0x08 [V] 0 = none
    uint32_t           pad_0c;
    Unk_LookMeshArray *children;         // +0x10 [V]
    uint8_t           *m_variationIndices; // +0x18 [V][N]
    uint8_t            variationCounter; // +0x20 [V] sequential child pick
    uint8_t            tintCounter;      // +0x21 [V] sequential tint pick
    uint8_t            generation;       // +0x22 [V] compared with g_1a8b02c
    uint8_t            mode;             // +0x23 [V] 0 all children, 1 sequential, 2 random [I]
    uint8_t            flag_24;          // +0x24 [V] -> ResolvedLook bits 0x620
    uint8_t            flag_25;          // +0x25 [V] -> ResolvedLook bits 0x628
    uint8_t            pad_26[2];
    uint32_t           field_28;         // +0x28 [V] copied per mesh
    uint32_t           field_2c;         // +0x2c [V] copied per mesh
    Unk_LookTint      *tint;             // +0x30 [V] overrides the look's table
};

struct Unk_LookPtrList {                 // [V 0xbee4f2]
    int32_t  count;
    uint32_t pad_04;
    uint64_t *items;                     // +0x08
};

struct Unk_Look {                        // [V 0xbee45a..0xbee4e4]
    uint32_t           id;               // +0x00
    uint32_t           pad_04;
    Unk_LookTint      *tint;             // +0x08 default colour table
    Unk_LookMeshArray *children;         // +0x10
    uint32_t           field_18;         // +0x18
    uint32_t           pad_1c[3];
    Unk_LookPtrList   *list_28;          // +0x28 up to 8 qwords copied
    uint8_t            pad_30;
    uint8_t            tintMode;         // +0x31 [V] 2 = random tint
    uint8_t            flags;            // +0x32 [V] bit 0 copied to ResolvedLook +0x0d
};

struct Unk_LookResolveCtx {              // 0x28 bytes on the stack of 0xbee430 [V]
    const Unk_Look   *look;              // +0x00
    Unk_LookTint     *defaultTint;       // +0x08
    Unk_RandomMother *rng;               // +0x10
    uint32_t          seed;              // +0x18
    uint32_t          field_1c;          // +0x1c
    uint32_t          depth;             // +0x20
    uint32_t          keyLen;            // +0x24 length of ResolvedLook::key
};

struct ResolvedLook {                    // [N] class name; size >= 0x6d7 [I]
    uint32_t lookId;                     // +0x000 [V]
    uint32_t field_04;                   // +0x004 [V] look +0x18 or SID(id + "-ambient-occluders*")
    int32_t  field_08;                   // +0x008 [V] -1
    uint8_t  field_0c;                   // +0x00c
    uint8_t  field_0d;                   // +0x00d [V] look flags bit 0
    uint8_t  fromLook;                   // +0x00e [V]
    uint8_t  pad_0f;
    uint32_t m_numMeshes;                // +0x010 [V][N]
    uint32_t m_numMissingMeshes;         // +0x014 [V][N] ids stored from the end of meshIds
    void    *meshes[64];                 // +0x018 [V] kMaxMeshes 64 [V]
    uint32_t meshIds[64];                // +0x218 [V]
    uint32_t field_318[64];              // +0x318 [V] LookMesh +0x28
    uint32_t field_418[64];              // +0x418 [V] LookMesh +0x2c
    uint32_t tintColor[64];              // +0x518 [V] RGBA8 (r low byte)
    uint64_t tintedBits;                 // +0x618 [V]
    uint64_t bits_620;                   // +0x620 [V] LookMesh +0x24
    uint64_t bits_628;                   // +0x628 [V] LookMesh +0x25
    uint32_t m_numPropSets;              // +0x630 [V][N]
    uint32_t propSets[8];                // +0x634 [V] kMaxPropSets 8 [V]
    uint32_t pad_654;
    uint64_t field_658[8];               // +0x658 [V] look list_28
    char     key[0x40];                  // +0x698 [V] variation signature text [I]

    void ResolveRecursive(const Unk_LookMesh *lookMesh, Unk_LookResolveCtx *ctx);  // 0xbee6b0 [N]
};
void sub_0bee2c0(ResolvedLook *r);   // 0xbee2c0 look-utils.cpp: initialise (declared for npc-spawn-info.cpp, o55-gaic-1)

// ---- TU 1390 ----
// A set of level objects (gamelib/level/level.cpp, TU 773): one "primary" level plus a
// list.  Cleared as 0x8d bytes by sub_0bef070 [V]; the list has no capacity check [V].
struct Unk_LevelSet {
    void    *primary;      // +0x00 [V] 0xbef090 / 0xbef0f0; [I] level object
    void    *levels[16];   // +0x08 [V] 0xbef0c0; [I] size from the 0x88 count offset
    uint32_t count;        // +0x88 [V] 0xbef0d3
    bool     dirty;        // +0x8c [V] set by Add, read and cleared by sub_0bef0f0 (bool: loaded
                           // without a compare, `and 1` at 0xbef17b)
};
// Material table hanging off a level at +0x178 (ndlib/render material-table.cpp TU 1294).
struct Unk_MaterialTableEntry;   // 0x28 bytes, u32 id at +0x08 [V] 0xafe110
struct Unk_MaterialTable {
    uint16_t field_00;                  // +0x00 [I] unknown
    uint16_t count;                     // +0x02 [V] 0xafe0f0
    uint32_t pad_04;
    Unk_MaterialTableEntry *entries;    // +0x08 [V] 0xafe0fe, stride 0x28
};

// ---- TU 1391 ----
// "DoutJob" message output (vtable 0x14f2898; name [N] returned by slot +0x18 0xbef6e0).
// It forwards to a per-thread record held in tls_m0b0.
struct Unk_MsgOutput;
struct Unk_DoutJobData {                 // per-thread record, freed by sub_0bef780
    Unk_MsgOutput *target;               // +0x00 [V] 0xbef74d forward target; deleted (slot +8)
    char           name[0x20];           // +0x08 [V] 0xbef701 used when non-empty; [I] size
    char          *buffer;               // +0x28 [V] 0xbef746 must be set to forward; delete[]
};

// ---- TU 1392 ----

// ---- TU 1393 ----

// ---- TU 1394 ----
// A 3D grid of fixed-width bit sets over a world-space box (used by gamelib nav
// nav-mesh-shared.cpp, TU 901).  Cell (x, y, z) holds `bytesPerCell` bytes at
// bits + ((y * nz + z) * nx + x) * bytesPerCell; bit i is mask 0x80 >> (i & 7) in byte
// i >> 3 [V 0xbf0b70].  The layout keeps ny = 1 and splits the cells over x and z.
struct Unk_BitGrid {
    float    origin[3];      // +0x00 [V] 0xbf1aa7 world min corner
    uint32_t bufferSize;     // +0x0c [V] 0xbf0420 bytes available at `bits`
    float    cellScale[3];   // +0x10 [V] 0xbf069f cells per world unit
    uint16_t bitsPerCell;    // +0x1c [V] 0xbf1ab9
    uint16_t bytesPerCell;   // +0x1e [V] 0xbf1b04 (bitsPerCell + 7) / 8
    uint8_t *bits;           // +0x20 [V] 0xbf043b
    uint32_t nx;             // +0x28 [V]
    uint32_t ny;             // +0x2c [V] always 1 after layout
    uint32_t nz;             // +0x30 [V]
};
// Inclusive cell-index box, two 16-byte rows {x, y, z, pad} [V 0xbf06c0 stores].
struct Unk_BitGridBox {
    uint32_t lo[3];
    uint32_t pad_0c;
    uint32_t hi[3];
    uint32_t pad_1c;
};
// tu_1394.cpp functions called by nav-mesh-shared.cpp (declared by o55-nav-5; same prototypes
// as the definitions).  Unk_Vec4 is forward-declared below (passed by reference).
struct Unk_Vec4;
void sub_0bf1d10(const Unk_BitGrid *g, uint8_t *out, const Unk_Vec4 &p);
void sub_0bf2820(const Unk_BitGrid *g, uint8_t *out, const Unk_Vec4 &pos, float radius);

// ---- TU 1395 bitmap-2d.cpp ----
// A 170 x 170 bit grid (kXDim, kZDim, kCellCount and kConvKernelCount are [N] from the
// assert texts; the values [V]: 0xaa, 0xaa, 0x70e4, 9).  Cell index = iZ * kXDim + iX.
// The class name is not evidenced (file name bitmap-2d.cpp only).
enum {
    kBitmap2dXDim = 170,
    kBitmap2dZDim = 170,
    kBitmap2dCellCount = 170 * 170,
    kBitmap2dConvKernelCount = 9,
};

struct Unk_Bitmap2d {
    uint64_t words[452];   // +0x000 [V] copied as 0x1c4 qwords by Convolve kernel 0
};

// One grid row as 170 bits in three qwords; bits 42..63 of words[2] must be clear.
// Name [N]: assert 'RowBitArray::IsEqual(rowArray, testRow)' in SetRow.
struct RowBitArray {
    uint64_t words[3];     // [V] GetRow / SetRow
};

// Per-row extents reset by sub_0bf4700 (no callers; [V] layout only).
struct Unk_0bf4700 {
    int32_t  minValue;     // +0x000 [V] reset to 170
    int32_t  maxValue;     // +0x004 [V] reset to -1
    uint8_t  pad_008[8];
    int16_t  rowMin[176];  // +0x010 [V] reset to 170 (size [I]: up to +0x170)
    int16_t  rowMax[170];  // +0x170 [V] reset to -1
};

// Grid ray-cast record filled by sub_0bf2e90 (0x60 bytes: stack slot in sub_0bf61c0).
struct Unk_Bitmap2dRay {
    float    origin[4];    // +0x00 [V] in cell units (x, -, z, -)
    float    dir[4];       // +0x10 [V] segment vector
    float    field_20[4];  // +0x20 [I] not touched by sub_0bf2e90
    float    hitPos[4];    // +0x30 [V] written by sub_0bf2e90
    float    hitNormal[4]; // +0x40 [V] zero or a -step vector [I]
    uint8_t  result;       // +0x50 [V] bits 0-6: 1 start cell hit, 2 hit, 3 no hit, 4 zero
                           //       length [I from code paths]; bit 7 preserved
    uint8_t  pad_51[3];
    int32_t  hitCell;      // +0x54 [V]
    int32_t  lastCell;     // +0x58 [V]
    uint32_t pad_5c;
};

// ---- TU 1396 ----
// A screen plot of a float history (callers: TU 992, whose process class is named
// QuickPlotProcess by type record; the plot itself has no name evidence).  Plots form an
// intrusive singly linked list headed by g_1a8b030.

// 0x24-byte block copied verbatim into the plot (+0x04..+0x27) [V 0xbf743a]; contents [I].
struct Unk_0bf7400_Desc {
    uint8_t bytes[0x24];
};

// Screen-rectangle/label object at plot+0x34 (TU 1404 code: sub_0c02ef0 sets the
// rectangle, sub_0c02f30 copies the label).  Size 0x9c [I from the next field].
struct Unk_0c02ef0_Rect {
    uint8_t flag_00;     // +0x00 [V 0xbf7459] 0
    uint8_t flag_01;     // +0x01 [V 0xbf7495/0xbf74dc] 1 during construction, then 0
    float   value_04;    // +0x04 [V] -1.0 during construction, then 1.0
    float   rect[4];     // +0x08 [V sub_0c02ef0] x0, y0, x1, y1
    float   value_18;    // +0x18 [V] 1.0
    char    label[0x80]; // +0x1c [V sub_0c02f30: strncpy 0x7f]
};

struct Unk_0bf7400 {
    int32_t          field_00;       // +0x00 [V] ctor argument
    Unk_0bf7400_Desc desc;           // +0x04 [V]
    Unk_0bf7400     *next;           // +0x28 [V] list link (g_1a8b030 head)
    uint32_t         frame;          // +0x30 [V] 0xc0000000 initially, then a frame number [I]
    Unk_0c02ef0_Rect rect;           // +0x34 [V]
    int32_t          field_d0;       // +0xd0 [V] 0
    int32_t          writeIndex;     // +0xd4 [V] ring write index
    int32_t          count;          // +0xd8 [V] samples pushed (not clamped)
    uint32_t         pad_dc;
    float           *samples;        // +0xe0 [V] points at inlineSamples after construction
    int32_t          capacity;       // +0xe8 [V] 300
    float            inlineSamples[300]; // +0xec [I] size from capacity
};

extern Unk_0bf7400 *g_1a8b030;       // .bss: plot list head

void sub_0c02ef0(Unk_0c02ef0_Rect *r, bool absolute, float x0, float y0, float x1, float y1);
void sub_0c02f30(Unk_0c02ef0_Rect *r, const char *label);
// ndlib/frame-params.cpp: per-job frame parameters (returned block +0x18 holds a u32
// frame number) [V 0xbf75c8].
uint8_t *sub_09b1f00(void);
void    *sub_09b1e60(int64_t frameNumber);   // 0x9b1e60 frame-params.cpp: per-frame block (0xa20 bytes) or NULL; +0x9e0 read by movie-player.cpp (o55-gmov-1)
int64_t  GetCurrentFrameNumber(void);         // 0x9b1f80 frame-params.cpp (name: string-evidence); stored as a qword by ambient-shadows.cpp (render-1)

// ---- TU 1397 ----
// State of the sub-stepped spring sub_0bf7870 (caller 0x48c4af stores k = 25.0 at
// +4 and passes the struct address).
struct Unk_SpringTracker {
    float vel;   // +0x00 [V 0xbf7894 read, 0xbf793b write] velocity
    float k;     // +0x04 [V 0xbf7870] stiffness; <= 0 disables the step [I]
};

// ---- TU 1398 ----
// 128 x 128 instance of the bitmap-2d.h bit grid (TU 1398; bounds 0x80 / 0x4000 [V]).
// Bit i: words[i >> 6] & (0x8000000000000000 >> (i & 63)) [V 0xbf91ca]; i = iZ*128 + iX.
struct Unk_Bitmap2d128 {
    uint64_t words[256];   // +0x000 [V] loops of 0x100 qwords (0xbf88f0)
};
// One 128-cell grid row, returned by value in rax:rdx [V 0xbf8860].
struct Unk_Bitmap2d128Row {
    uint64_t w[2];
};
// Per-row X extents of a shape on the 128 grid (0x210 bytes).
struct Unk_RowSpans128 {
    int32_t minRow;        // +0x000 [V 0xbfa199] reset 128; [I] first row
    int32_t maxRow;        // +0x004 [V] reset -1; [I] last row
    uint8_t pad_008[8];
    int16_t rowMin[128];   // +0x010 [V 0xbfa180] reset 128
    int16_t rowMax[128];   // +0x110 [V 0xbfa187] reset -1
};

// ---- TU 1399 string-cache.cpp ----
// A string cache: strings are copied once into a private buffer and looked up by
// their 32-bit string id (StringToStringId(str, false), TU 1381).  The id -> buffer
// offset map is an instance of corelib/containers/hashtable.h [N path in the assert]
// (same template as tu_1501.cpp's table, here with u32 keys / int values, 0x18-byte
// nodes; bucket = FNV-1a-32 of the 4 key bytes % bucket count).  Class name
// UNRESOLVED (the file name suggests StringCache).
uint32_t StringToStringId(const char *str, bool flag);   // 0xbe85e0, tu_1381.cpp
void    *sub_0c810b0(size_t size, uint32_t align);       // 0xc810b0 operator new[] (size, align) [I]

struct Unk_StringCacheNode {
    Unk_StringCacheNode *next;      // +0x00 [V 0xbfdbd5]
    Unk_StringCacheNode *prev;      // +0x08 [V 0xbfdf60]
    uint32_t             key;       // +0x10 [V] string id
    int32_t              value;     // +0x14 [V] offset into the string buffer
};
struct Unk_StringCacheIter {        // returned in rax:rdx by Insert [V 0xbfdf8b]
    Unk_StringCacheNode **bucket;
    Unk_StringCacheNode  *node;
};
struct Unk_StringCacheTable {       // 0x48 bytes, at cache+0x08
    Unk_StringCacheNode **m_buckets;     // +0x00 [V]
    Unk_StringCacheNode  *m_pDeadList;   // +0x08 [V][N assert 'm_pDeadList != NULL']
    uint32_t              m_nodeSize;    // +0x10 [V] 0x18
    int32_t               m_numNodes;    // +0x14 [V]
    Unk_StringCacheNode  *m_pNodes;      // +0x18 [V]
    Unk_StringCacheNode  *m_pNodesEnd;   // +0x20 [V] sentinel node
    void                 *m_pMemory;     // +0x28 [V] single allocation
    Unk_StringCacheNode **m_pBucketsEnd; // +0x30 [V] &m_buckets[m_numBuckets]
    uint32_t              pad_38;
    int32_t               m_numBuckets;  // +0x3c [V] node count rounded up to 16
    bool                  m_initialized; // +0x40 [V]
    uint8_t               pad_41[7];

    void Init(int32_t numNodes, const char *file, uint32_t line, const char *func); // 0xbfda60
    Unk_StringCacheIter Insert(uint32_t key, const int32_t &value, int32_t mode);   // 0xbfde20 [N]
    inline Unk_StringCacheNode *FindNode(uint32_t key) const;  // inlined (returns end node if absent)
};
class Unk_StringCache {             // vtable vt_14f2928 (slots: +0x00 D1, +0x08 D0)
public:
    Unk_StringCache();                                             // 0xbfd940
    virtual ~Unk_StringCache();                                    // 0xbfd970 / 0xbfd9a0
    void        sub_0bfd990();                                     // frees the buffer
    void        sub_0bfd9e0(int32_t numEntries, int32_t totalBytes,
                            const char *file, uint32_t line, const char *func);  // init
    const char *sub_0bfdb90(uint32_t sid) const;                   // lookup
    char       *Cache(const char *str);                            // 0xbfdc00 [N assert function]

    Unk_StringCacheTable m_table;      // +0x08 [V]
    char                *m_buffer;     // +0x50 [V] operator new[](m_cacheSize, 4)
    int32_t              m_offset;     // +0x58 [V][N assert 'm_offset + len < m_cacheSize']
    int32_t              m_count;      // +0x5c [V] strings cached [I]
    int32_t              m_cacheSize;  // +0x60 [V][N]
};

// ---- TU 1400 bitstream.cpp ----
// Bit stream over a caller buffer, MSB first within each byte.  Member names [N] from
// the asserts 'm_maxBits >= m_numBits' and 'value < (1 << bits)'; WriteBits8 /
// ReadBits8 [N assert function names]; class name UNRESOLVED (file bitstream.cpp).
// Reads advance the same m_numBits counter as writes.
struct Unk_Vec4;                    // unk/simd-vec.h (passed by hidden reference)
struct Unk_PosRot {                 // position + rotation quaternion [V 0xbffb90 / 0xc008c0]
    float pos[4];                   // +0x00
    float rot[4];                   // +0x10 x, y, z, w [I order]
};
struct Unk_BitStream {
    uint8_t *m_data;                // +0x00 [V]
    uint32_t m_numBits;             // +0x08 [V][N]
    uint32_t m_maxBits;             // +0x0c [V][N] buffer bytes * 8
    uint32_t field_10;              // +0x10 [V] cleared by init / clear, otherwise unused here [I]

    Unk_BitStream();                                     // 0xbfe180
    void     sub_0bfe190(void *data, uint32_t bytes);    // 0xbfe190/1b0/1d0/1f0: four
    void     sub_0bfe1b0(void *data, uint32_t bytes);    //   identical init overloads
    void     sub_0bfe1d0(const void *data, uint32_t bytes);
    void     sub_0bfe1f0(const void *data, uint32_t bytes);
    void     sub_0bfe210();                              // rewind
    void     sub_0bfe220();                              // clear the written bytes, rewind
    uint32_t sub_0bfe260() const;                        // bytes used
    uint32_t sub_0bfe270() const;                        // bits used
    void     sub_0bfe280(uint32_t numBits);
    uint32_t sub_0bfe290() const;
    void     sub_0bfe2a0();                              // empty
    void     sub_0bfe2b0();                              // empty
    void     WriteBits8(uint8_t value, int32_t bits, bool check);   // 0xbfe2c0 [N]
    uint8_t  ReadBits8(int32_t bits);                               // 0xbfe3d0 [N]
    void     sub_0bfe4b0(uint32_t value, int32_t bits, bool check); // write up to 32 bits
    uint32_t sub_0bfe560(int32_t bits);                             // read up to 32 bits
    void     sub_0bfe6b0(bool v);
    void     sub_0bfe770(uint8_t v);
    void     sub_0bfe810(int8_t v);
    void     sub_0bfe8b0(uint16_t v);
    void     sub_0bfe9f0(int16_t v);
    void     sub_0bfeb40(uint32_t v);
    void     sub_0bfedb0(int32_t v);
    void     sub_0bff020(float v);
    void     sub_0bff290(float v);                       // as IEEE half
    void     sub_0bff2f0(const uint8_t *src, int32_t bits);
    void     sub_0bff440(uint64_t v);
    void     sub_0bff910(const int32_t *v);
    void     sub_0bff920(bool *out);
    void     sub_0bff940(uint8_t *out);
    void     sub_0bff960(int8_t *out);
    void     sub_0bff980(uint16_t *out);
    void     sub_0bff9a0(int16_t *out);
    void     sub_0bff9c0(uint32_t *out);
    void     sub_0bff9e0(int32_t *out);
    void     sub_0bffa00(float *out);
    void     sub_0bffa20(float *out);                    // from IEEE half
    void     sub_0bffa80(uint64_t *out);
    void     sub_0bffad0(uint8_t *dst, int32_t bits);
    void     sub_0bffb70(uint32_t *out);
    void     sub_0bffb90(const Unk_PosRot *v);           // compressed position + quaternion
    void     sub_0c00250(Unk_Vec4 pos);                  // compressed position
    void     sub_0c008c0(Unk_PosRot *out);
    void     sub_0c00b40(Unk_Vec4 *out);
    void     sub_0c00c40(const Unk_Vec4 &v);             // xyz * 255 as int16
    void     sub_0c00cb0(Unk_Vec4 *out);
    void     sub_0c00d40(uint32_t v);
    void     sub_0c00d50(uint32_t *out);
    void     sub_0c00d70(float t);                       // 11-bit time, 1/150 units
    void     sub_0c00ed0(float *out);
};

// ---- TU 1401 pid-controller.cpp ----
// PID controller, 0x18 bytes [V 0xc01130 writes +0x00..+0x17].  Class name UNRESOLVED
// (file name pid-controller.cpp); roles from Update (0xc011b0).
struct Unk_PidController {
    float m_prevError;       // +0x00 [V] FLT_MAX = no previous sample
    float m_integral;        // +0x04 [V] clamped to +-m_integralLimit
    float m_integralLimit;   // +0x08 [V] FLT_MAX by default
    float m_kp;              // +0x0c [V] multiplies the whole sum [I proportional gain]
    float m_ki;              // +0x10 [V] multiplies the integral
    float m_kd;              // +0x14 [V] multiplies the derivative

    Unk_PidController();                                            // 0xc01130
    Unk_PidController(float kp, float ki, float kd, float limit);   // 0xc01180
    void  sub_0c01150();                                            // reset
    void  sub_0c01160(float kp, float ki, float kd, float limit);   // set gains
    float Update(float error, float dt);                            // 0xc011b0 [N]
};

// ---- TU 1402 ----
// Static byte-wise Huffman coder: 256 byte symbols plus an end-of-data symbol 0x100.
// Role from the code (frequency count, sorted merge, code assignment, bit-packed
// encode/decode); no name evidence.  Type names are placeholders.
struct Unk_0c01480_Node {                 // 12 bytes
    int32_t  count;                       // +0x00 [V 0xc014fa] symbol frequency / subtree weight; signed (jle 0xc0153e)
    int32_t  next;                        // +0x04 [V 0xc01540] sorted-list link (-1 end)
    int16_t  left;                        // +0x08 [V 0xc015a3] child for bit 0 (-1 none)
    int16_t  right;                       // +0x0a [V 0xc015aa] child for bit 1
};
struct Unk_0c01480_NodeList {             // sorted (ascending count) singly linked list
    Unk_0c01480_Node nodes[0x203];        // [V init loop 0x203 entries]: 0..0xff bytes, 0x100 end
                                          // symbol, 0x101.. internal, 0x202 = list head sentinel
};
struct Unk_0c01480_Code {
    int32_t  length;                      // +0x00 [V 0xc01796] bits in the code
    uint32_t bits;                        // +0x04 [V 0xc017f0] code, MSB first
};
struct Unk_0c01480 {                      // 0x2030 bytes
    int32_t              numNodes;        // +0x0000 [V 0xc01771] next free node index after Build
    Unk_0c01480_NodeList list;            // +0x0004 [V]
    Unk_0c01480_Code     codes[0x101];    // +0x1828 [V 0xc014c0]
};
struct Unk_0c023a0_Entry {                // exported decode node (child: <0x100 byte,
    uint16_t left;                        // 0x100 end, else node index >= 0x101)  [V 0xc023c3]
    uint16_t right;
};
struct Unk_0c023a0_Table {                // written by sub_0c023a0
    int32_t           count;              // +0x00 [V] numNodes - 0x101; last entry is the root
    Unk_0c023a0_Entry entries[1];         // +0x04 [V] entries[i - 0x101] for node i (count entries)
};
struct Unk_0c01910_BitWriter {            // 0x18 bytes [V sub_0c01910]
    uint8_t *buf;                         // +0x00
    int32_t  pos;                         // +0x08 bytes written
    int32_t  bitCount;                    // +0x0c bits in `cur` (0..7)
    uint8_t  cur;                         // +0x10 partial byte, filled from bit 7 down
};

// ---- TU 1403 finite-state-machine.cpp ----
// State machine whose current state object is constructed in place inside a private
// buffer (through a temporary AllocatorHeap pushed on the allocator stack).  Class
// names UNRESOLVED; member names [N] come from assert expressions in the TU.
struct Unk_FsmStateDesc;
class Unk_FsmState {                            // polymorphic state object
public:
    // The virtual destructor fills two slots (Itanium ABI): +0x00 complete dtor
    // [V 0xc026d5, called without delete], +0x08 deleting dtor (unused here).
    // emu caught an earlier extra `vf_08()` here that shifted every slot below by 8.
    virtual ~Unk_FsmState();
    virtual void vf_10(intptr_t delta, const void *lo, const void *hi); // +0x10 [V 0xc02900] relocate
    virtual void vf_18();                       // +0x18 [V 0xc02a7f] after switch (args ready) [I enter]
    virtual void vf_20();                       // +0x20 [V 0xc026cb] before destruction [I exit]
    virtual void vf_28();                       // +0x28 [V 0xc02a36] after owner is set [I]
    void                   *m_owner;            // +0x08 [V 0xc02a2f] copied from the machine
    const Unk_FsmStateDesc *field_10;           // +0x10 [V 0xc026c0] saved to machine+0x20 on exit [I its desc]
};
struct Unk_FsmStateDesc {
    // +0x00 [V 0xc02a1c] constructs the state in `buf`, returns it
    Unk_FsmState *(*create)(const Unk_FsmStateDesc *self, void *buf);
    uint8_t  pad_08[0x0c];
    int32_t  priority;                          // +0x14 [V 0xc02bed] lower value wins [I]
};
class Unk_Fsm_14f2948 {                         // vtable vt_14f2948 (3 slots)
public:
    // Inline constructor (zeroes every member) [V: inlined into the AI skill constructor
    // 0x253780, opus55-speech-1].
    Unk_Fsm_14f2948()
        : m_owner(NULL), m_pState(NULL), m_pNextState(NULL), m_pPrevState(NULL), m_stateSize(0),
          m_stateAllocSize(0), m_pStateBuf(NULL), m_pArg(NULL), m_pNextArg(NULL),
          m_argBufAllocSize(0), m_argSize(0), m_nextArgSize(0)
    {
    }
    virtual ~Unk_Fsm_14f2948();                 // +0x00 0xc026a0, +0x08 0xc02730 (D0)
    virtual void sub_0c028a0(intptr_t delta, const void *lo, const void *hi); // +0x10 relocate
    void     InitRaw(void *owner, uint32_t maxStateSize, size_t maxArgSize);  // 0xc02790
    void     sub_0c026f0();                     // destroy the current state
    void     sub_0c02960();                     // apply a pending switch
    void     SwitchToNewState();                // 0xc029c0
    bool     SetupNextState(const Unk_FsmStateDesc *desc, const void *pStateArg, size_t argSize); // 0xc02bd0
    bool     sub_0c02cf0(const Unk_FsmStateDesc *desc) const;  // would SetupNextState accept desc

    void                   *m_owner;            // +0x08 [V] InitRaw arg
    Unk_FsmState           *m_pState;           // +0x10 [V] current state (in m_pStateBuf)
    const Unk_FsmStateDesc *m_pNextState;       // +0x18 [V] pending state
    const Unk_FsmStateDesc *m_pPrevState;       // +0x20 [V] state+0x10 of the last exited state [I]
    uint16_t                m_stateSize;        // +0x28 [V][N 'm_stateSize']
    uint16_t                m_stateAllocSize;   // +0x2a [V][N 'm_stateAllocSize']
    uint32_t                pad_2c;
    uint8_t                *m_pStateBuf;        // +0x30 [V] operator new[](m_stateAllocSize)
    uint8_t                *m_pArg;             // +0x38 [V] current state arguments
    uint8_t                *m_pNextArg;         // +0x40 [V] arguments of the pending state
    size_t                  m_argBufAllocSize;  // +0x48 [V][N 'm_argBufAllocSize']
    size_t                  m_argSize;          // +0x50 [V] bytes valid in m_pArg [I]
    size_t                  m_nextArgSize;      // +0x58 [V] bytes valid in m_pNextArg [I]
};
uint32_t GetMaxAllocSize(uint32_t maxStateSize, uint32_t maxArgSize);   // 0xc02780 [N]

// ---- TU 1390 functions (defined in src/unsorted/tu_1390.cpp; appended by o55-rpart-1 for the
// particle draw-reg job, TU 1451) ----
bool sub_0bef190(Unk_LevelSet *set, uint32_t id, void **outLevel, Unk_MaterialTableEntry **outEntry);   // 0xbef190
bool sub_0bef2a0(Unk_LevelSet *set, uint32_t id, void **outLevel, void **outB, void **outResult);       // 0xbef2a0

// ---- TU 1388 (src/unsorted/tu_1388.cpp; appended by o55-nav-2 for nav-path-node-mgr.cpp) ----
void sub_0bedc00(const char *fmt, ...);   // 0xbedc00 formatted print
void sub_0bedd70(const char *fmt, ...);   // 0xbedd70 formatted error print (o55-gcam-1, camera-fixed.cpp)

// ---- TU 1386 boxedvalue.cpp accessors (same prototypes as the definitions; appended by o55-gcut-1
// for fact-manager.cpp) ----
int32_t  sub_0becf70(const BoxedValue *v, int32_t def);    // as I32
uint32_t sub_0becfa0(const BoxedValue *v, uint32_t def);   // as U32
float    sub_0bed080(const BoxedValue *v, float def);      // as F32
int32_t  sub_0bed100(const BoxedValue *v, int32_t def);    // 0xbed100 (string-id style getter)

// ---- frame-params.cpp (TU 1059), declared for ambient-shadows.cpp (o55-rnd-3) ----
int64_t GetCurrentFrameNumber(void);        // 0x9b1f80 [N]
bool    sub_09b2010(int64_t frame);         // 0x9b2010 frame within the last 0x1e and its two slots set [V]

// ---- tu_1490.cpp: RNG with an explicit state (Unk_RandomMother, declared above), declared for
// music.cpp (o55-caudio-4); same prototypes as the definitions ----
float    sub_0c6f780(Unk_RandomMother *state);                  // 0xc6f780 uniform [0, 1)
uint32_t sub_0c6f870(Unk_RandomMother *state);                  // 0xc6f870 32-bit step
void     sub_0c6f940(Unk_RandomMother *state, uint32_t seed);   // 0xc6f940 seed
void     sub_0c6fbd0(Unk_RandomMother *state);                  // 0xc6fbd0 seed 0 (default constructor [I])

// ---- TU 1399 string-cache.cpp (appended by render-1 for json-dom.cpp) ----
char *sub_0bfdd60(const char *str, const char *file, uint32_t line, const char *func);   // 0xbfdd60 string dup

// bitmap-2d.cpp (TU 1395): bit of the cell at grid point p (x, z in cells); same prototype as the
// definition.  Declared by o55-gctl-1 for the traversal controller (TU 194).
bool sub_0bf3250(const Unk_Bitmap2d* bm, const float* p);   // 0xbf3250

// ---- string-cache.cpp (TU 1399): string duplicate, same prototype as the definition at
// 0xbfdd60.  Declared by o55-rnd-8 for ngen/json-dom.cpp (called with "", 0, "").
char *sub_0bfdd60(const char *str, const char *file, uint32_t line, const char *func);   // 0xbfdd60

// ---- frame-params.cpp (TU 1059), the rest of the TU (appended by o55-ndmisc-2; same prototypes as
// the definitions in src/shared/ndlib/frame-params.cpp).  sub_09b1f40 is declared in unk/startup.h,
// sub_09b2060 in unk/render.h.
extern uint8_t g_17151f0;                      // .bss right after the frame allocator; gate of the frame
                                               // switches, tested with cmp byte,0 (read only here; owner TU UNRESOLVED) [V]
void    sub_09b1900(void);                     // 0x9b1900 allocate the submit pools (GameSystemInitInternal)
int64_t sub_09b2000(void);                     // 0x9b2000 s_lastPreparedFrameNumber [N]
void    sub_09b2140(void);                     // 0x9b2140 initialise the frame allocator once
void    DisableGameFrame(void);                // 0x9b21a0 [N]
void    sub_09b23b0(void);                     // 0x9b23b0 undo DisableGameFrame [I]
void    sub_09b2500(void);                     // 0x9b2500

// ---- TU 1404 (no path): float-history plot drawing; appended by o55-rnd-7 for
// render/interface/texture-streamer.cpp (TU 1299). ----
struct Unk_WindowContext;
// Ring of float samples (0x20 bytes; same field order as Unk_0bf7400 +0xd0..+0xe8).
// Read by sub_0c02f40 [V 0xc02f77..0xc02f8b]; pushed inline by TU 1299 [V 0xb0b484].
struct Unk_FloatRing {
    int32_t  start;      // +0x00 [V] oldest sample
    int32_t  write;      // +0x04 [V] next write index
    int32_t  count;      // +0x08 [V]
    uint32_t pad_0c;
    float   *data;       // +0x10 [V]
    int32_t  capacity;   // +0x18 [V]
    uint32_t pad_1c;
};
// Plot style block passed to sub_0c02f40 (stack object in 0xb0b250; roles [I]).
struct Unk_0c02f40_Style {
    int32_t  field_00;     // +0x00 [V] 0
    uint8_t  field_04[7];  // +0x04 [V] all 1 in TU 1299; +0x08 tested by sub_0c02f40
    uint8_t  pad_0b;
    uint32_t color;        // +0x0c [V] 0x80c800ff in TU 1299 [I role]
    uint8_t  field_10;     // +0x10 [V] 1
    uint8_t  field_11;     // +0x11 [V] 1
    uint8_t  pad_12[2];
    float    range[4];     // +0x14 [V] {0, max, -1, -1}; +0x1c read by sub_0c02f40 [I role]
};
void sub_0c02f40(Unk_0c02ef0_Rect *r, Unk_WindowContext *pWin, Unk_FloatRing *ring, void *p4,
                 const Unk_0c02f40_Style *style);   // 0xc02f40 draw the plot [I]; p4 role UNRESOLVED

// type-factory.cpp alias record constructor / destructor (same prototypes as the local declarations
// in particle-spawner.cpp, tu_0805.cpp, tu_0815.cpp); declared here by o55-gint-1.
void sub_0bebcd0(Unk_TypeAlias* a, uint32_t id, uint32_t field14, uint64_t field18);
void sub_0bebdf0(Unk_TypeAlias* a);

// boxedvalue.cpp (TU 1386): value as bool, `def` for non-scalar types (same prototype as the
// definition 0xbecf20).  Declared by o55-gnet-2.
bool sub_0becf20(const BoxedValue *v, bool def);

// tu_1381.cpp (TU 1381): id of "<base><index>" (prototype as declared locally by id-group.cpp and
// nd-drawable-object.cpp).  Appended by o55-gint-2 for interactable.cpp.
uint32_t sub_0be8750(uint32_t base, int32_t index, bool flag);   // 0xbe8750 [I role]

// ---- render-41 ----
// tu_1390.cpp (TU 1390): the Unk_LevelSet functions, as defined there; called by gamelib
// particle.cpp (TU 914) on the particle manager's set at +0x9b8.
void sub_0bef070(Unk_LevelSet *set);                            // 0xbef070 clear
void sub_0bef090(Unk_LevelSet *set, void *level, bool primary); // 0xbef090 add
// ---- end render-41 ----
// ---- render-42 (lensflare.cpp, TU 1167) ----
// Defined in src/unsorted/tu_1390.cpp; lensflare.cpp 0xa3f6a3 calls it once per frame.
bool sub_0bef0f0(Unk_LevelSet *set);
// ---- end render-42 ----
// tu_1397.cpp (TU 1397): SmoothCD on an angle in degrees (same prototype as the definition).
// Appended by o55-gply-8 for ground-move-update-for-strafe-move.cpp.
float sub_0bf7a70(float *vel, int mode, float from, float to, float dt, float omega);   // 0xbf7a70

// look-utils.cpp (TU 1389), as defined there.  Appended by o55-gply-18 for player-ride-horse.cpp.
// UNRESOLVED: the definition of 0xbee140 takes no argument, but player-ride-horse.cpp 0x4c9bc0
// passes the 0xbee120 result in rdi (proposal: give the definition a pointer parameter).
void *sub_0bee120(uint32_t id);   // 0xbee120
void  sub_0bee140(void);          // 0xbee140 empty
// Empty functions of TUs 1066, 1074, 1087, 1156, 1168 (none reconstructed) and tu_1370.cpp's
// sub_0bb9a30, called in sequence by tu_1060.cpp's sub_09b2e10 (o55-weap-1).  Signatures [I].
void  sub_09b4e40(void);          // 0x9b4e40 (TU 1066)
void  sub_09bb950(void);          // 0x9bb950 (TU 1074)
void  sub_09d0fd0(void);          // 0x9d0fd0 (TU 1087)
void  sub_0a26f50(void);          // 0xa26f50 (TU 1156)
void  sub_0a42940(void);          // 0xa42940 (TU 1168)
void  sub_0bb9a30(void);          // 0xbb9a30 (tu_1370.cpp)

// type-factory.cpp (TU 1385): same signatures as the definitions there.  Appended by o55-ndanim-19
// for anim-control.cpp (0x9f8fec, 0x9f90c3).
void   *sub_0bec020(TypeFactory *f, uint32_t id, void *a, void *b);   // 0xbec020 create an instance of type id; NULL when unknown
int64_t sub_0bec0c0(TypeFactory *f, uint32_t id);                     // 0xbec0c0 field_60 (object size) of type id, -1 when unknown

// ---- play-7: look-utils.cpp (TU 1389), as defined there ----
struct Unk_NdGameObject;   // the game object (look-utils.cpp's placeholder)
void sub_0bee180(Unk_NdGameObject *obj);                                                    // 0xbee180 apply the mesh tints
void sub_0bee310(ResolvedLook *r, uint32_t seed, uint32_t b, uint32_t lookId, const Unk_Look *look);   // 0xbee310
void sub_0bf8890(Unk_Bitmap2d128 *self);                                                    // 0xbf8890 clear
void sub_0bfc960(Unk_Bitmap2d128 *out, const Unk_Bitmap2d128 *in, uint32_t n);              // 0xbfc960 filtered copy [I]
// ---- end play-7 ----
// TU 1375 (path unknown), appended by night-b for tasks/tension.cpp: float i of the table at
// 0x1a7f6f8 (signed index: movsxd) [V 0xbc8b20].  Role UNRESOLVED.
float sub_0bc8b20(int32_t index);   // 0xbc8b20

// Appended by ov-ai-1 for ai/characters/infected.cpp (TU 165): TU 1389 (curated signature
// 'uint32_t (uint32_t id)'; same prototype as unk/player-menu.h).  Infected compares the result for
// the NPC's +0x260 id with 0x47332a86 to choose the "female" overlay.
uint32_t sub_0bee150(uint32_t id);   // 0xbee150

// ---- boxedvalue.cpp (TU 1386): appended by opus-night for tu_0714.cpp ----
void Register(Unk_BoxableType *type);   // 0xbec560 [curated name]
// Two game boxable-type descriptors registered by 0x6ed500 (.data; owner TU UNRESOLVED).
extern Unk_BoxableType g_15205a8;
extern Unk_BoxableType g_1520680;
