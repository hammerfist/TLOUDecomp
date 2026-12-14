// TU 978, 0x95b7c0 to 0x95c107, 2 functions. Path unknown. Reconstructed by pending8.

#include "unk/gl-978.h"

namespace {
// Two output methods at vtable offsets 0x20 and 0x28. Symbol names
// are stripped to the empty string in this build.
struct Output {
    void* obj;
    void write(const char* text) const
    {
        (*(void(***)(void*, const char*))obj)[4](obj, text);
    }
    template<class... A> void format(const char* fmt, A... args) const
    {
        (*(void(***)(void*, const char*, ...))obj)[5](obj, fmt, args...);
    }
};

static void declaration(SsInstance* s, const Unk_SsVarDecl& d, Output out)
{
    U32 key = d.m_name;
    U32 symbol = 0;
    I32 integer = 0;
    float real = 0;
    bool bit = false;
    if (!(d.m_flags & 1)) {
        switch (d.m_type) {
        case 0x8b4e76ff:
            if (sub_0765820(s, key, &bit))
                out.format("(tag (name %s) (value %s))", "", bit ? "#t" : "#f");
            break;
        case 0xc4ab6121:
        case 0x70a573cc:
            if (sub_07650d0(s, key, &symbol))
                out.format("(tag (name %s) (value %s))", "", symbol ? "" : "(null)");
            break;
        case 0xc7cb275c:
            if (sub_0765640(s, key, &integer))
                out.format("(tag (name %s) (value %d))", "", integer);
            break;
        case 0xe25b0c72:
        case 0x0f182ec3:
            if (sub_0765430(s, key, &real))
                out.format("(tag (name %s) (value %f))", "", real);
            break;
        }
        return;
    }
    switch (d.m_type) {
    case 0x8b4e76ff:
        if (sub_0766750(s, key, &bit))
            out.format("(var (name %s) (value %s))", "", bit ? "#t" : "#f");
        break;
    case 0xc4ab6121:
        if (sub_0765d80(s, key, &symbol))
            out.format("(var (name %s) (value %s))", "", "", symbol);
        break;
    case 0xc7cb275c:
        if (sub_0766130(s, key, &integer))
            out.format("(var (name %s) (value %d))", "", integer);
        break;
    case 0xe25b0c72:
    case 0x0f182ec3:
        if (sub_0765f50(s, key, &real))
            out.format("(var (name %s) (value %f))", "", real);
        break;
    case 0xe7070802:
    case 0x012f77fe:
    case 0x06c1f6f6: {
        Unk_Vec4 v(_mm_setzero_ps());
        if (sub_0766a30(s, key, &v)) {
            if (d.m_type == 0x06c1f6f6)
                out.format("(var (name %s) (value %.4f %.4f %.4f %.4f))", "", v.m[0], v.m[1], v.m[2], v.m[3]);
            else
                out.format("(var (name %s) (value %.2f %.2f %.2f))", "", v.m[0], v.m[1], v.m[2]);
        }
        break;
    }
    case 0x376ed7b2: {
        alignas(16) U8 storage[sizeof(BoundFrame)];
        BoundFrame* frame = (BoundFrame*)storage;
        sub_0a7b8e0(frame);
        if (sub_0766c30(s, key, frame)) {
            auto pos = frame->GetLocatorWs().m_pos.m;
            auto rot = frame->GetLocatorWs().m_rot.m;
            auto* body = ((RigidBodyHandle*)(storage + 8))->ToBody();
            Process* parent = body ? sub_0a6c2d0(body) : nullptr;
            out.format("(var (name %s) (value (%.2f %.2f %.2f) (%.4f %.4f %.4f %.4f) %s)\n",
                       "", pos[0], pos[1], pos[2], rot[0], rot[1], rot[2], rot[3],
                       parent ? parent->vf_30() : "");
        }
        break;
    }
    }
}
}

// Single return in the executable.

// @func 0x0095b7c0
void sub_095b7c0() {}

// @func 0x0095b7d0
void sub_095b7d0(SsInstance* s, void* writer, bool brief)
{
    StateScript* script = sub_0763bc0(s);
    if (!script)
        return;
    Output out = {writer};
    out.write("(state-script ");
    Process* owner = Unk_ProcessFromHandle(s->m_pOwnerRec, s->m_ownerPid);
    auto* region = s->m_pRegion;
    if (owner)
        out.format("(process %s)", owner->vf_30());
    sub_076f610(script);
    out.format("(script %s)", "");
    if (region)
        out.format("(region %s)", *(const char**)region);
    out.format("(location \"%s\":%d)", script->field_40, script->field_3a);
    if (s->m_flags & 2)
        out.format("(error %s)", sub_076f560(script));

    if (!brief && script->m_pVars) {
        out.write("(declarations ");
        for (U32 i = 0; i < script->m_pVars->m_count; ++i)
            declaration(s, script->m_pVars->m_entries[i], out);
        out.write(")");
    }
    if (!brief && script->m_stateCount > 0) {
        U32 current = s->m_stateId;
        out.write("(states ");
        for (I32 i = 0; i < script->m_stateCount; ++i) {
            out.format("(state (name %s)", "");
            if (current == script->m_states[i].m_stateId) {
                out.format("current");
                for (Process* p = sub_0a7dd00(owner); p; p = sub_0a7dd20(p)) {
                    if (*(U32*)((U8*)p + 0x30) != 0xb80f53f8)
                        continue;
                    auto* group = sub_07745e0((Unk_SsGroupInstance*)((U8*)p + 0xd0));
                    if (!group)
                        continue;
                    const char* name = sub_0772df0(group);
                    if (name) {
                        U32 line = sub_0772e00(group);
                        float time = p->vf_b0().m_value / 300.f;
                        out.format("(block (name %s) (line %d) (time %.2f) (frame %.0f))",
                                   name, line, time, time * 30.f);
                    }
                }
            }
            out.write(")");
        }
        out.write(")");
    }
    out.write(")");
}
