// nd-script-arg-iterator.cpp
//
// TU 841, 52 functions, 0x008118a0 .. 0x008131c8.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/script/nd-script-arg-iterator.cpp
//
// ScriptArgIterator: typed access to the (argc, argv) of a script native, plus a
// 32-slot cache of level objects looked up by id.  No per-object header helpers
// in this object (gamelib objects do not carry them).
//
// Error reporting: every "required" accessor ends in
//     if (required) Error("<fmt>", GetName(), ...);
// The error printf (sub_08118f0) is empty in this build and is inlined away here;
// what remains is the name lookup (LookupNativeKey(m_self); m_name = "").  The
// format strings were therefore removed by the compiler and are UNRESOLVED; the
// reconstruction keeps the remaining name lookups (Unk_Name()).
// Names: GetDebugColor [N] (assert function string), m_argc [N]; the class name
// and NextFloat / NextStringId are the lead's inferred names; the rest stay sub_.
#include "unk/gamelib-script.h"

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/script/nd-script-arg-iterator.cpp";

// @func 0x008118a0
ScriptArgIterator::ScriptArgIterator(int argc, Unk_ScriptValue* argv, const void* self, int expected)
{
    m_argc = argc;
    m_argv = argv;
    m_index = 0;
    m_expected = expected;
    m_self = self;
    m_name = NULL;
    if ((U32)argc < (U32)expected)
        sub_08118f0(NULL, Unk_Name());   // UNRESOLVED: message (compiled out)
}

// @func 0x008118f0
// Error printf: empty in this build (the formatted text is never produced).
void ScriptArgIterator::sub_08118f0(const char*, ...)
{
}

// @func 0x00811900
const char* ScriptArgIterator::sub_0811900()
{
    return Unk_Name();
}

// @func 0x00811930
ScriptArgIterator::~ScriptArgIterator()
{
}

// @func 0x00811940
// The first argument of a native running inside a state-script track that has
// arguments is optional (g_1647b94).
int ScriptArgIterator::sub_0811940(int required)
{
    if (sub_0761d60()) {
        void* track = sub_0762610(sub_0761c10(), -1);
        if (track && *(const I32*)((const U8*)track + 0x24) > 0 && m_index == 0)
            required = g_1647b94;
    }
    return required;
}

// @func 0x00811990
bool ScriptArgIterator::sub_0811990(const void* p)
{
    if (p)
        return true;
    sub_08118f0(NULL, Unk_Name());
    return false;
}

// Common head of the plain readers.
#define RECON_ARG_READ(field, def, advance)              \
    do {                                                 \
        U32 i_ = m_index;                                \
        if (i_ < m_argc) {                               \
            (def) = m_argv[i_].field;                    \
            if (advance)                                 \
                m_index = i_ + 1;                        \
        }                                                \
    } while (0)

// @func 0x008119d0
bool ScriptArgIterator::sub_08119d0(bool def, int advance)
{
    U32 i = m_index;
    if (i < m_argc) {
        def = m_argv[i].m_i32 != 0;
        if (advance)
            m_index = i + 1;
    }
    return def;
}

// @func 0x008119f0
I32 ScriptArgIterator::sub_08119f0(I32 def, int advance)
{
    RECON_ARG_READ(m_i32, def, advance);
    return def;
}

// @func 0x00811a10
U32 ScriptArgIterator::sub_0811a10(U32 def, int advance)
{
    RECON_ARG_READ(m_u32, def, advance);
    return def;
}

// @func 0x00811a30
I64 ScriptArgIterator::sub_0811a30(I64 def, int advance)
{
    RECON_ARG_READ(m_i64, def, advance);
    return def;
}

// @func 0x00811a50
U64 ScriptArgIterator::sub_0811a50(U64 def, int advance)
{
    RECON_ARG_READ(m_u64, def, advance);
    return def;
}

// @func 0x00811a70
float ScriptArgIterator::NextFloat(float def, int advance)
{
    RECON_ARG_READ(m_float, def, advance);
    return def;
}

// @func 0x00811a90
U32 ScriptArgIterator::sub_0811a90(U32 def, int advance)
{
    RECON_ARG_READ(m_u32, def, advance);
    return def;
}

// @func 0x00811ab0
// A missing or zero id is an error when required.  The current state-script
// instance is fetched for the message and not used otherwise.
StringId32 ScriptArgIterator::NextStringId(int required, int advance)
{
    // Past the last argument 0 is returned without the error [V 0x811abe].
    U32 i = m_index;
    if (i < m_argc) {
        StringId32 id = m_argv[i].m_u32;
        if (advance)
            m_index = i + 1;
        if (id)
            return id;
        if (required) {
            sub_07624b0(sub_0761c10(), -1);
            sub_08118f0(NULL, Unk_Name());
        }
    }
    return 0;
}

// @func 0x00811b10
I32 ScriptArgIterator::sub_0811b10(int required, int advance)
{
    U32 i = m_index;
    if (i < m_argc) {
        U32 v = m_argv[i].m_u32;
        if (advance)
            m_index = i + 1;
        if (v < 6)
            return (I32)v;
    }
    if (required)
        sub_08118f0(NULL, Unk_Name());
    return -1;
}

// @func 0x00811b70
const void* ScriptArgIterator::sub_0811b70(const void* def, int advance)
{
    RECON_ARG_READ(m_ptr, def, advance);
    return def;
}

// @func 0x00811b90
void* ScriptArgIterator::sub_0811b90(int required, int advance)
{
    // Past the last argument NULL is returned without the error [V 0x811ba0].
    U32 i = m_index;
    if (i < m_argc) {
        void* p = m_argv[i].m_ptr;
        if (advance)
            m_index = i + 1;
        if (p)
            return p;
        if (required)
            sub_08118f0(NULL, Unk_Name());
    }
    return NULL;
}

// @func 0x00811bf0
// 0xffb75566 stands for the current state-script instance: its name (the string
// at instance->+0x50->+0) is hashed.  UNRESOLVED: the string behind 0xffb75566.
StringId32 ScriptArgIterator::sub_0811bf0(int required, int advance)
{
    // Q14: the instance case last (the original tests 0xffb75566 first, then id == 0).
    U32 i = m_index;
    if (i >= m_argc)
        return 0;
    StringId32 id = m_argv[i].m_u32;
    if (advance)
        m_index = i + 1;
    if (id != 0xffb75566) {
        if (id)
            return id;
        if (required) {
            sub_07624b0(sub_0761c10(), -1);
            sub_08118f0(NULL, Unk_Name());
        }
        return 0;
    }
    void* inst = sub_07624b0(sub_0761c10(), -1);
    if (inst) {
        const char* const* pName = *(const char* const* const*)((const U8*)inst + 0x50);
        if (pName)
            return StringToStringId(*pName, true);
    }
    if (required)
        sub_08118f0(NULL, Unk_Name());
    return 0;
}

// ---------------------------------------------------------------------------
// Entity-spawner cache: 32 slots filled round-robin.
// ---------------------------------------------------------------------------
static EntitySpawner* g_1647ba0[32];   // static: all 11 image references are from TU 841 [V xrefs]
static I32            g_1647ca0;

static inline U32 Unk_LevelObjectId(const EntitySpawner* p)
{
    return p->m_nameId;
}

// Find id in the cache, else ask the level manager and cache the result.
static inline EntitySpawner* Unk_FindLevelObject(StringId32 id)
{
    for (long i = 0; i < 32; i++) {
        EntitySpawner* p = g_1647ba0[i];
        if (p && Unk_LevelObjectId(p) == id)
            return p;
    }
    EntitySpawner* p = sub_07a0730(g_1524a70.field_48, id);
    if (p) {
        g_1647ba0[g_1647ca0] = p;
        g_1647ca0 = (g_1647ca0 + 1) % 32;
    }
    return p;
}

// @func 0x00811ca0
void sub_0811ca0(const void* pObj)
{
    for (int i = 0; i < 32; i++) {
        if (g_1647ba0[i] == pObj)
            g_1647ba0[i] = NULL;
    }
}

// @func 0x00811cd0
EntitySpawner* sub_0811cd0(StringId32 id)
{
    return Unk_FindLevelObject(id);
}

// Id of a level object, else the user id of a process with that id, else id.
static inline U32 Unk_ResolveId(StringId32 id)
{
    for (long i = 0; i < 32; i++) {
        EntitySpawner* p = g_1647ba0[i];
        if (p && Unk_LevelObjectId(p) == id)
            return id;
    }
    EntitySpawner* p = sub_07a0730(g_1524a70.field_48, id);
    if (p) {
        g_1647ba0[g_1647ca0] = p;
        g_1647ca0 = (g_1647ca0 + 1) % 32;
        return Unk_LevelObjectId(p);
    }
    Process* proc = sub_0a7a3d0(&g_1769bb0, id);
    if (proc)
        return proc->field_a8;
    return id;
}

// @func 0x00811d50
U32 ScriptArgIterator::sub_0811d50(StringId32 id)
{
    return Unk_ResolveId(id);
}

// @func 0x00811e00
StringId32 ScriptArgIterator::sub_0811e00(int required, int advance)
{
    required = sub_0811940(required);
    StringId32 id = Unk_ResolveId(NextStringId(required, advance));
    if (required && !id)
        sub_08118f0(NULL, Unk_Name());
    return id;
}

// @func 0x00811f60
I32 ScriptArgIterator::sub_0811f60(int required, int advance)
{
    I32 v = sub_08dbb60(NextStringId(required, advance));
    if (required && v == 0x18)
        sub_08118f0(NULL, Unk_Name());
    return v;
}

// Debug colour enum: 0..9 except 4 (lookup table 0x1126570 maps i -> i).  [V]
static inline bool Unk_ValidColorEnum(I32 v, I32* pOut)
{
    switch (v) {
    case 0: *pOut = 0; return true;
    case 1: *pOut = 1; return true;
    case 2: *pOut = 2; return true;
    case 3: *pOut = 3; return true;
    case 5: *pOut = 5; return true;
    case 6: *pOut = 6; return true;
    case 7: *pOut = 7; return true;
    case 8: *pOut = 8; return true;
    case 9: *pOut = 9; return true;
    default: return false;
    }
}

// @func 0x00812000
I32 ScriptArgIterator::sub_0812000(I32 def, int advance)
{
    U32 i = m_index;
    if (i < m_argc) {
        I32 v = m_argv[i].m_i32;
        if (advance)
            m_index = i + 1;
        // Q14: invalid values return def first (the original keeps the table load out of line).
        I32 r;
        if (!Unk_ValidColorEnum(v, &r))
            return def;
        return r;
    }
    return def;
}

// @func 0x00812040
I32 ScriptArgIterator::sub_0812040(int required, int advance)
{
    U32 i = m_index;
    if (i < m_argc) {
        I32 v = m_argv[i].m_i32;
        if (advance)
            m_index = i + 1;
        I32 r;
        if (Unk_ValidColorEnum(v, &r))
            return r;
    }
    if (required)
        sub_08118f0(NULL, Unk_Name());
    return 10;
}

// Colour constants (two copies in rodata, 0x1126370 and 0x1126400).  [V]
static const Unk_Color kColorBlack  (0.0f, 0.0f, 0.0f, 1.0f);
static const Unk_Color kColorWhite  (1.0f, 1.0f, 1.0f, 1.0f);
static const Unk_Color kColorRed    (1.0f, 0.0f, 0.0f, 1.0f);
static const Unk_Color kColorGreen  (0.0f, 1.0f, 0.0f, 1.0f);
static const Unk_Color kColorBlue   (0.0f, 0.0f, 1.0f, 1.0f);
static const Unk_Color kColorCyan   (0.0f, 1.0f, 1.0f, 1.0f);
static const Unk_Color kColorMagenta(1.0f, 0.0f, 1.0f, 1.0f);
static const Unk_Color kColorYellow (1.0f, 1.0f, 0.0f, 1.0f);
static const Unk_Color kColorOrange (1.0f, 0.5f, 0.0f, 1.0f);

// @func 0x008120b0 sym=_ZN17ScriptArgIterator13GetDebugColorERK9Unk_Colorii
// Enum 9 is a custom colour: a pointer to three floats in argument
// (index of the enum + customColorOffset).
Unk_Color ScriptArgIterator::GetDebugColor(const Unk_Color& def, int advance, int customColorOffset)
{
    U32 i = m_index;
    if (i >= m_argc)
        return def;
    U32 v = m_argv[i].m_u32;
    if (advance)
        m_index = i + 1;
    switch (v) {
    case 0: return kColorBlack;
    case 1: return kColorWhite;
    case 2: return kColorRed;
    case 3: return kColorGreen;
    case 4: return kColorBlue;
    case 5: return kColorCyan;
    case 6: return kColorMagenta;
    case 7: return kColorYellow;
    case 8: return kColorOrange;
    case 9: {
        U32 customColorIdx = i + customColorOffset;
        RECON_ASSERT(customColorIdx <= m_argc, "customColorIdx <= m_argc", s_file, "GetDebugColor", 0x1c3);
        const float* p = (const float*)m_argv[(I32)customColorIdx].m_ptr;
        if (p)
            return Unk_Color(p[0], p[1], p[2], 1.0f);
        sub_08118f0(NULL, Unk_Name());
        return kColorWhite;
    }
    default:
        return def;
    }
}

// @func 0x008121f0 sym=_ZN17ScriptArgIterator13GetDebugColorEP9Unk_Coloriii
bool ScriptArgIterator::GetDebugColor(Unk_Color* pOut, int required, int advance, int customColorOffset)
{
    U32 i = m_index;
    if (i >= m_argc)
        return false;
    U32 v = m_argv[i].m_u32;
    if (advance)
        m_index = i + 1;
    switch (v) {
    case 0: *pOut = kColorBlack;   return true;
    case 1: *pOut = kColorWhite;   return true;
    case 2: *pOut = kColorRed;     return true;
    case 3: *pOut = kColorGreen;   return true;
    case 4: *pOut = kColorBlue;    return true;
    case 5: *pOut = kColorCyan;    return true;
    case 6: *pOut = kColorMagenta; return true;
    case 7: *pOut = kColorYellow;  return true;
    case 8: *pOut = kColorOrange;  return true;
    case 9: {
        U32 customColorIdx = i + customColorOffset;
        RECON_ASSERT(customColorIdx <= m_argc, "customColorIdx <= m_argc", s_file, "GetDebugColor", 0x1ef);
        const float* p = (const float*)m_argv[(I32)customColorIdx].m_ptr;
        if (p) {
            *pOut = Unk_Color(p[0], p[1], p[2], 1.0f);
        } else {
            sub_08118f0(NULL, Unk_Name());
            *pOut = kColorWhite;
        }
        break;
    }
    default:
        break;
    }
    // As compiled: the custom colour (case 9) also ends here, reporting an
    // error when required and returning false even after writing *pOut.
    if (required)
        sub_08118f0(NULL, Unk_Name());
    return false;
}

// @func 0x00812360
Unk_Vec4 ScriptArgIterator::sub_0812360(const Unk_Vec4& def, int advance)
{
    // Q14: the missing-argument path returns def directly, as in the original.
    U32 i = m_index;
    if (i < m_argc) {
        const Unk_Vec4* p = (const Unk_Vec4*)m_argv[i].m_ptr;
        if (advance)
            m_index = i + 1;
        if (p)
            return *p;
    }
    return def;
}

// @func 0x008123a0
// Returns an undefined value when the argument is missing or NULL (as compiled).
Unk_Vec3f ScriptArgIterator::sub_08123a0(int advance)
{
    Unk_Vec3f r;
    U32 i = m_index;
    if (i < m_argc) {
        const Unk_Vec3f* p = (const Unk_Vec3f*)m_argv[i].m_ptr;
        if (advance)
            m_index = i + 1;
        if (p)
            r = *p;
    }
    return r;
}

// @func 0x008123d0
const void* ScriptArgIterator::sub_08123d0(const void* def, int advance)
{
    // Q14: the missing-argument path returns def directly, as in the original.
    U32 i = m_index;
    if (i < m_argc) {
        const void* p = m_argv[i].m_ptr;
        if (advance)
            m_index = i + 1;
        if (p)
            return p;
    }
    return def;
}

// @func 0x00812400
const void* ScriptArgIterator::sub_0812400(const void* def, int advance)
{
    // Q14: the missing-argument path returns def directly, as in the original.
    U32 i = m_index;
    if (i < m_argc) {
        const void* p = m_argv[i].m_ptr;
        if (advance)
            m_index = i + 1;
        if (p)
            return p;
    }
    return def;
}

// @func 0x00812430
const void* ScriptArgIterator::sub_0812430(const void* def, int advance)
{
    // Q14: the missing-argument path returns def directly, as in the original.
    U32 i = m_index;
    if (i < m_argc) {
        const void* p = m_argv[i].m_ptr;
        if (advance)
            m_index = i + 1;
        if (p)
            return p;
    }
    return def;
}

// @func 0x00812460
const void* ScriptArgIterator::sub_0812460(const void* def, int advance)
{
    // Q14: the missing-argument path returns def directly, as in the original.
    U32 i = m_index;
    if (i < m_argc) {
        const void* p = m_argv[i].m_ptr;
        if (advance)
            m_index = i + 1;
        if (p)
            return p;
    }
    return def;
}

// @func 0x00812490
EntitySpawner* ScriptArgIterator::sub_0812490(int required, int advance)
{
    U32 i = m_index;
    if (i >= m_argc)
        return NULL;
    StringId32 id = m_argv[i].m_u32;
    if (advance)
        m_index = i + 1;
    if (id) {
        EntitySpawner* p = Unk_FindLevelObject(id);
        if (p)
            return p;
    }
    if (required)
        sub_08118f0(NULL, Unk_Name());
    return NULL;
}

// @func 0x00812560
void* ScriptArgIterator::sub_0812560(int required, int advance)
{
    // Past the last argument NULL is returned without the error [V 0x811ba0].
    U32 i = m_index;
    if (i < m_argc) {
        void* p = m_argv[i].m_ptr;
        if (advance)
            m_index = i + 1;
        if (p)
            return p;
        if (required)
            sub_08118f0(NULL, Unk_Name());
    }
    return NULL;
}

// @func 0x008125c0
Process* ScriptArgIterator::sub_08125c0(StringId32 defId, int required, int advance)
{
    required = sub_0811940(required);
    StringId32 id = 0;
    RECON_ARG_READ(m_u32, id, advance);
    if (!id)
        id = defId;
    Process* p = sub_0a7a3d0(&g_1769bb0, id);
    // Q14: a result found is returned at once; the error path returns NULL itself (original layout).
    if (p)
        return p;
    if (required)
        sub_08118f0(NULL, Unk_Name());
    return NULL;
}

// @func 0x00812670
// As compiled: after the state-script check the argument is read again without
// a second bounds test.
Process* ScriptArgIterator::sub_0812670(int required, int advance)
{
    if (m_index >= m_argc)
        return NULL;
    required = sub_0811940(required);
    U32 i = m_index;
    StringId32 id = m_argv[i].m_u32;
    if (advance)
        m_index = i + 1;
    if (id) {
        Process* p = sub_0a7a3d0(&g_1769bb0, id);
        if (p)
            return p;
    }
    if (required)
        sub_08118f0(NULL, Unk_Name());
    return NULL;
}

// @func 0x00812720
void* ScriptArgIterator::sub_0812720(int required, int advance)
{
    if (m_index >= m_argc)
        return NULL;
    required = sub_0811940(required);
    U32 i = m_index;
    StringId32 id = m_argv[i].m_u32;
    if (advance)
        m_index = i + 1;
    if (id) {
        Process* p = sub_0a7a3d0(&g_1769bb0, id);
        if (p) {
            void* r = sub_07cd6c0(p);
            if (r)
                return r;
        }
    }
    if (required)
        sub_08118f0(NULL, Unk_Name());
    return NULL;
}

// @func 0x008127e0
Process* ScriptArgIterator::sub_08127e0(StringId32 defId, int required, int advance)
{
    required = sub_0811940(required);
    StringId32 id = 0;
    RECON_ARG_READ(m_u32, id, advance);
    if (!id)
        id = defId;
    Process* p = sub_07eaa10(id);
    // Q14: a result found is returned at once; the error path returns NULL itself (original layout).
    if (p)
        return p;
    if (required)
        sub_08118f0(NULL, Unk_Name());
    return NULL;
}

// @func 0x00812890
Process* ScriptArgIterator::sub_0812890(int required, int advance)
{
    if (m_index >= m_argc)
        return NULL;
    required = sub_0811940(required);
    U32 i = m_index;
    StringId32 id = m_argv[i].m_u32;
    if (advance)
        m_index = i + 1;
    if (id) {
        Process* p = sub_07eaa10(id);
        if (p)
            return p;
    }
    if (required)
        sub_08118f0(NULL, Unk_Name());
    return NULL;
}

// @func 0x00812940
void* ScriptArgIterator::sub_0812940(int required, int advance)
{
    if (m_index >= m_argc)
        return NULL;
    required = sub_0811940(required);
    U32 i = m_index;
    StringId32 id = m_argv[i].m_u32;
    if (advance)
        m_index = i + 1;
    if (id) {
        void* r = sub_07c99c0(g_1645d10, id);
        if (r)
            return r;
        r = sub_07be670(sub_0a7a3d0(&g_1769bb0, id));
        if (r)
            return r;
    }
    if (required)
        sub_08118f0(NULL, Unk_Name());
    return NULL;
}

// @func 0x00812a20
// The object's type record (Process+0x38) must have pClass's bit set.  The
// error message carries the object's name (vf_30).
Process* ScriptArgIterator::sub_0812a20(const void* pClass, int required, int advance)
{
    required = sub_0811940(required);
    Process* p = sub_0812890(required, advance);
    if (required && p && !Unk_TypeRecordIsA(p->field_38, pClass)) {
        sub_08118f0(NULL, Unk_Name(), p->vf_30());
        return NULL;
    }
    return p;
}

// @func 0x00812af0
Process* ScriptArgIterator::sub_0812af0(StringId32 typeId, int required, int advance)
{
    required = sub_0811940(required);
    Process* p = sub_0812890(required, advance);
    if (required && p && !sub_0bebb00(p->field_38, typeId)) {
        sub_08118f0(NULL, Unk_Name(), p->vf_30());
        return NULL;
    }
    return p;
}

// @func 0x00812bb0
void* ScriptArgIterator::sub_0812bb0(int required, int advance)
{
    U32 i = m_index;
    if (i >= m_argc)
        return NULL;
    StringId32 id = m_argv[i].m_u32;
    if (advance)
        m_index = i + 1;
    if (id) {
        void* r = sub_079f680(g_1524a70.field_48, id);
        if (r)
            return r;
        r = sub_079f6c0(g_1524a70.field_48, id);
        if (r)
            return r;
    }
    if (required)
        sub_08118f0(NULL, Unk_Name());
    return NULL;
}

// @func 0x00812c40
// Level object -> its property 0x7dbc3381 -> the target of the handle built
// from the object's +0x70.  UNRESOLVED: property name, handle type.
void* ScriptArgIterator::sub_0812c40(int required, int advance)
{
    U32 i = m_index;
    if (i >= m_argc)
        return NULL;
    StringId32 id = m_argv[i].m_u32;
    if (advance)
        m_index = i + 1;
    if (id) {
        EntitySpawner* obj = Unk_FindLevelObject(id);
        if (obj) {
            if (sub_079ea80(obj->m_pProps, 0x7dbc3381)) {
                U64 handle[2];
                sub_0898520(handle, obj->m_pLoginData);
                void* r = sub_0898540(handle);
                if (r)
                    return r;
                sub_08118f0(NULL, Unk_Name());
                return NULL;
            }
        }
    }
    if (required)
        sub_08118f0(NULL, Unk_Name());
    return NULL;
}

// @func 0x00812d60
void* ScriptArgIterator::sub_0812d60(U32 arg, int required, int advance)
{
    U32 i = m_index;
    if (i >= m_argc)
        return NULL;
    StringId32 id = m_argv[i].m_u32;
    if (advance)
        m_index = i + 1;
    if (id) {
        void* r = sub_07824a0(&g_1643670, id, arg);
        if (r)
            return r;
    }
    if (required)
        sub_08118f0(NULL, Unk_Name());
    return NULL;
}

// @func 0x00812dd0
// Joint `jointId` of pObj: index (or -1) and its locator (joint table at
// anim data +0x28).  Errors carry the object's name.
I32 ScriptArgIterator::sub_0812dd0(Locator* pOut, Process* pObj, StringId32 jointId, int required)
{
    if (!pObj || !jointId)
        return -1;
    void* anim = sub_07dea90(pObj);
    if (!anim) {
        if (required)
            sub_08118f0(NULL, Unk_Name(), pObj->vf_30());
        return -1;
    }
    I32 idx = sub_07e00e0(pObj, jointId);
    if (idx < 0) {
        if (required)
            sub_08118f0(NULL, Unk_Name());
        return -1;
    }
    *pOut = *sub_09f6a80((U8*)anim + 0x28, idx);
    return idx;
}

extern const U8 g_115ae20;   // rodata byte: default of the {u8, i32} record [V]

// {u8, i32} record (pOut) for id: first from sub_0a053b0, else the index from
// sub_07e00e0 with the default byte.  UNRESOLVED: record type.
// @func 0x00812ee0
bool ScriptArgIterator::sub_0812ee0(void* pOut, Process* pObj, StringId32 id, int required)
{
    U8*  pByte = (U8*)pOut;
    I32* pIdx = (I32*)((U8*)pOut + 4);
    *pByte = g_115ae20;
    *pIdx = -1;
    if (!pObj)
        return false;
    if (sub_0a053b0(sub_07e05f0(pObj), pOut, id))
        return true;
    *pByte = g_115ae20;
    I32 idx = sub_07e00e0(pObj, id);
    *pIdx = idx;
    if (idx >= 0)
        return true;
    if (required)
        sub_08118f0(NULL, Unk_Name(), pObj->vf_30());
    return false;
}

// @func 0x00812fa0
bool ScriptArgIterator::sub_0812fa0(void* pOut, Process* pObj, StringId32 id, U32 arg, int required, float f)
{
    if (!pObj || !id)
        return false;
    void* p = sub_07dcc00(pObj);
    if (p) {
        if (sub_09dc710(p, id, arg, pOut, 0, 0, 0, f))
            return true;
    }
    if (required)
        sub_08118f0(NULL, Unk_Name(), pObj->vf_30());
    return false;
}

// @func 0x00813070
// 0 or 0xffb75566 ("self" [I]) selects the current state-script instance.
SsInstance* ScriptArgIterator::sub_0813070(int required, int advance)
{
    StringId32 id = 0;
    RECON_ARG_READ(m_u32, id, advance);
    SsInstance* inst;
    if (!id || id == 0xffb75566) {
        if (sub_0761d60())
            inst = sub_07624b0(sub_0761c10(), -1);
        else
            inst = NULL;
    } else {
        inst = sub_0764c10(sub_0a7a3d0(&g_1769bb0, id));
    }
    // Q14: a result found is returned at once; the error path returns NULL itself (original layout).
    if (inst)
        return inst;
    if (required)
        sub_08118f0(NULL, Unk_Name());
    return NULL;
}

// @func 0x00813110
SsInstance* ScriptArgIterator::sub_0813110(int required)
{
    SsInstance* inst = sub_07624b0(sub_0761c10(), -1);
    if (required && !inst)
        sub_08118f0(NULL, Unk_Name());
    return inst;
}

// @func 0x00813170
Unk_Event* ScriptArgIterator::sub_0813170(int required)
{
    Unk_Event* ev = GetEvent(sub_0761c10(), -1);
    if (required && !ev)
        sub_08118f0(NULL, Unk_Name());
    return ev;
}
