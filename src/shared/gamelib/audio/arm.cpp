// Audio resource manager (TU 725). Inferred field names and offsets.
#include "unk/audio-725.h"


// @func 0x00704d30
bool SafeSnprintf(char* buf,size_t size,const char* fmt,...) {
    if (!buf || !fmt || !size) return false;
    va_list ap;
    va_start(ap,fmt);
    int count=vsnprintf(buf,size,fmt,ap);
    va_end(ap);
    if (count>=0 && count<(int)size) return true;
    buf[size-1]=0;
    return false;
}

// @func 0x007050a0
I32 sub_07050a0(const void* a,const void* b) {
    I64 x=at725<I64>(a),y=at725<I64>(b);
    return x==y ? 0 : x>y ? -1 : 1;
}

// @func 0x00705060
void sub_0705060(Scores725* scores) {
    if (!scores->items || scores->capacity<2 || scores->count<2) return;
    qsort(scores->items,scores->count,16,sub_07050a0);
}

// @func 0x00705100
I32 sub_0705100(const void* a,const void* b) {
    float diff=at725<float>(a,8)-at725<float>(b,8);
    return diff==0 ? 0 : diff>0 ? -1 : 1;
}

// @func 0x00707080
I32 sub_0707080(const void* a,const void* b) { return sub_0705100(a,b); }

// @func 0x007050c0
void sub_07050c0(Scores725* scores) {
    if (!scores->items || scores->capacity<2 || scores->count<2) return;
    qsort(scores->items,scores->count,16,sub_0705100);
}
static Unk_FileSystem* fs725() { return at725<Unk_FileSystem*>(&g_1524a70,0x28); }

// @func 0x007073f0
int sub_07073f0(I32* op,I32 fh) { return fs725()->CloseAsync(fh,op); }

// @func 0x00707410
int sub_0707410(I32* op,I32 fh,void* data,I64 offset,I64 size) {
    return fs725()->PreadAsync(fh,data,offset,size,op,0,0);
}

// @func 0x00707450
int sub_0707450(I32* op,I32 fh,Unk_FiosStat* status) { return fs725()->FstatAsync(fh,status,op); }

// @func 0x00707470
void sub_0707470(I32 op) { fs725()->sub_0a49580(op); }

// @func 0x00707490
I32 sub_0707490(I32 op) {
    I32 result=fs725()->sub_0a49590(op);
    fs725()->ReleaseOp(op);
    return result;
}

// @func 0x007074d0
bool sub_07074d0(I32 op,I32* error,I64* count) {
    if (!fs725()->sub_0a495b0(op,error,count)) return false;
    fs725()->ReleaseOp(op);
    return true;
}
static void* acquire725(bool& used,void* const& ptr,const U32& blockSize,const U32& blockAlign,U32 size,U32 alignment) {
    if (used || !ptr || !blockAlign || (blockAlign&(blockAlign-1)) ||
        !alignment || (alignment&(alignment-1)) || blockAlign<alignment || blockSize<size) return nullptr;
    used=true;
    return ptr;
}

// @func 0x00707520
void* sub_0707520(U32 size,U32 align) { return acquire725(g_16221f0,g_16221e0,g_16221e8,g_16221ec,size,align); }

// @func 0x00707580
void* sub_0707580(U32 size,U32 align) { return acquire725(g_1622208,g_16221f8,g_1622200,g_1622204,size,align); }

// @func 0x007075e0
void sub_07075e0() { if (g_16221f0) g_16221f0=false; }

// @func 0x007075f0
void sub_07075f0() { if (g_1622208) g_1622208=false; }

// @func 0x00707790
void sub_0707790(void* event) {
    // Q14: readiness is read into a local before the other tests (mov; and 1 instead of a byte test).
    const bool ready=ready725(&g_1622210);
    if (event && ready && at725<U32>(event,24)==7 && g_173f640 && at725<U32>(event)>=2)
        g_173f640(at725<U32>(event));
}

// @func 0x007077d0
bool sub_07077d0(Arm725* m) { return ready725(m); }

// @func 0x00707820
void sub_0707820(void* data,bool lip) {
    auto& magic=at725<U32>(data);
    if (lip) {
        at725<U32>(data,12)=magic;
        magic=0x5350494c;
    } else if (at725<U8>(data,9) || at725<U8>(data,8)>=2) {
        at725<U32>(data,28)=magic;
        magic=0x54425553;
    }
}

// @func 0x00707a80
void sub_0707a80() { if (!ready725(&g_1622210)) sub_0707aa0(&g_1622210); }

// @func 0x00707e30
void sub_0707e30() {
    if (at725<U8>(&g_1622210,0x100)) Lock(&at725<Unk_Mutex>(&g_1622210,0xe0),~0u);
}

// @func 0x00707e60
void sub_0707e60(Arm725* m) {
    if (at725<U8>(m,0x100)) Lock(&at725<Unk_Mutex>(m,0xe0),~0u);
}

// @func 0x00707e80
void sub_0707e80() {
    if (at725<U8>(&g_1622210,0x100)) Unlock(&at725<Unk_Mutex>(&g_1622210,0xe0));
}

// @func 0x00707eb0
void sub_0707eb0(Arm725* m) {
    if (at725<U8>(m,0x100)) Unlock(&at725<Unk_Mutex>(m,0xe0));
}

// @func 0x00708340
void sub_0708340(Arm725* m) { flags725(m)&=~1u; g_162a3f8=0; }
// Empty callback in the shipped build.

// @func 0x00708350
void sub_0708350() {}

// @func 0x0070b1c0
void sub_070b1c0(Arm725* m) {
    if (!ready725(m)) return;
    static const I32 defaults[]={30,-1,-1,30,110,150,90,-1,-1,30,90,150};
    memcpy((U8*)m+0x16e8,defaults,sizeof(defaults));
    flags725(m)|=0x10000;
}

// @func 0x0070b1f0
void sub_070b1f0(Arm725* m,I32 mode) {
    if (!ready725(m)) return;
    // Modes 1..5 are kept; mode 5 becomes 4 when byte +0x72 is below 3 (that
    // choice is computed first); anything else stores 0.  [V]
    I32 v=0;
    if (mode>=1 && mode<=5) {
        I32 def=at725<U8>(m,0x72)<3 ? 4 : mode;
        v=mode==5 ? def : mode;
    }
    at725<I32>(m,0x90)=v;
}

// @func 0x0070b220
void sub_070b220(Arm725* m,I32 mode) {
    if (!ready725(m)) return;
    U32 channels=at725<U8>(m,0x72);
    I32 value=0;
    if (mode>=1 && mode<=3) value=mode==3 && channels>=8 ? 3 : mode>=2 && channels>=6 ? 2 : 1;
    at725<I32>(m,0x94)=value;
}

// @func 0x0070b290
void sub_070b290(Arm725* m,I32 mode) {
    if (ready725(m)) at725<I32>(m,0x98)=(U32)mode>3 ? 0 : mode;
}

// @func 0x0070b2b0
void sub_070b2b0(Arm725* m,I32 mode) {
    if (ready725(m)) at725<I32>(m,0x9c)=(U32)mode>5 ? 0 : mode;
}

// @func 0x0070b2d0
void sub_070b2d0(Arm725* m,I32 mode) {
    // Two steps as the code does them: out-of-range modes (unsigned > 2) become 0,
    // then modes 0 and 1 become 0; only 2 survives.  [V]
    if (ready725(m)) {
        I32 v=(U32)mode>2 ? 0 : mode;
        at725<I32>(m,0xa0)=(v==0 || v==1) ? 0 : v;
    }
}

// @func 0x0070bab0
I32 sub_070bab0(Arm725* m) { return ready725(m) ? sub_0707aa0(m) : kError725; }

// @func 0x0070bad0
void sub_070bad0(Arm725* m,U32 mode,float seconds) {
    if (!ready725(m)) return;
    switch (mode) {
    case 2: case 3: case 4: case 5: case 8:   // mask 0x13c  [V]
        flags725(m)|=0x4000;
        sub_070b910(m,mode,seconds);
        break;
    }
}

// @func 0x0070bc70
void sub_070bc70(Arm725* m,U32 id,const Unk_Vec4* pos,Process* source,U32 type) {
    using Fn=void(*)(U32,const Unk_Vec4*,Process*,U32,float);
    if (auto fn=at725<Fn>(m,8)) fn(id,pos,source,type,1.f);
}

// @func 0x0070bc90
void sub_070bc90(Arm725* m,U32 a,U32 b,U32 c) {
    if (auto fn=at725<void(*)(U32,U32,U32)>(m,16)) fn(a,b,c);
}

// @func 0x0070bd70
U32 sub_070bd70(Arm725* m,U32 mode) {
    // Both candidates are computed before the choice: modes above 3 become 0,
    // and 0 selects the default from byte +0x72.  [V]
    U32 v=mode>3 ? 0 : mode;
    U32 def=at725<U8>(m,0x72)>2 ? 1 : 3;
    return v ? v : def;
}

// @func 0x0070bda0
U32 sub_070bda0(Arm725*,U32 mode,U32 source) {
    static const U32 defaults[]={3,1,2,2};
    if (mode && mode<=5) return mode;
    return source>=2 && source<=5 ? defaults[source-2] : 4;
}

// @func 0x0070bde0
U32 sub_070bde0(Arm725* m,U32 mode,U32 source) {
    if (mode && mode<=2) return mode;
    return (at725<U8>(m,0x70)&0x40) || (source&~1u)==4 ? 2 : 1;
}

// @func 0x0070c080
void sub_070c080(Arm725* m,int* a,int* b,int* c,int mode) {
    *a=30;
    *b=-1;
    *c=-1;
    // Q14: readiness is read into a local before the other tests (mov; and 1 instead of a byte test).
    const bool ready=ready725(m);
    if ((U32)mode>3 || !ready) return;
    struct Values { I32 a,b,c; };
    const auto& values=(&at725<Values>(m,0x16e8))[(U32)mode];   // zero-extended index [V 0x70c0a0]
    *a=values.a;
    *b=values.b;
    *c=values.c;
}

// @func 0x0070c0d0
const char* sub_070c0d0(Arm725*,I32 index) {
    // Built on the stack on every call.
    const char* names[]={"Auto","Television","Home Theater","Studio Reference","Stereo Headphones","Surround Headphones"};
    return names[(U32)index>5 ? 0 : (U32)index];
}

// @func 0x0070c160
const char* sub_070c160(Arm725*,I32 index) {
    static const char* const names[]={"Auto","2.0 Ch.","5.1 Ch.","7.1 Ch."};
    return names[(U32)index>3 ? 0 : (U32)index];
}

// @func 0x0070c180
const char* sub_070c180(Arm725*,I32 index) {
    static const char* const names[]={"Auto","Dialog","Dialog And Effects","Disabled"};
    return names[(U32)index>3 ? 0 : (U32)index];
}

// @func 0x0070c1a0
const char* sub_070c1a0(Arm725*,I32 index) {
    // Built on the stack on every call.
    const char* names[]={"Auto","Maximum","Wide","Medium","Narrow","Midnight"};
    return names[(U32)index>5 ? 0 : (U32)index];
}

// @func 0x0070c230
const char* sub_070c230(Arm725*,I32 index) {
    static const char* const names[]={"Auto","Enabled","Disabled"};
    return names[(U32)index>2 ? 0 : (U32)index];
}


// @func 0x0070c450
U32 sub_070c450(Arm725*,U32 mode,U32 channels) {
    switch (channels) {
    case 2: return 3;
    case 3: return 4;
    default: return mode==4;
    }
}


// @func 0x0070d390
void sub_070d390(Arm725* m,I32 id,int8_t value) {
    if (ready725(m)) sub_0d0e580(id,value);
}

// @func 0x0070d3b0
void sub_070d3b0(Arm725* m,Clock725 a,Clock725 b,I32 rate) {
    if (!ready725(m)) return;
    at725<Clock725>(m,0x1270)=a;
    at725<Clock725>(m,0x1278)=b;
    at725<I32>(m,0x1280)=rate;
}

// @func 0x0070d3d0
U32 sub_070d3d0(Arm725* m) {
    if (ready725(m)) if (auto fn=at725<Clock725>(m,0x1270)) return fn(m);
    return 0;
}

// @func 0x0070d3f0
U32 sub_070d3f0(Arm725* m) {
    if (ready725(m)) if (auto fn=at725<Clock725>(m,0x1278)) return fn(m);
    return 0;
}

// @func 0x0070d410
I32 sub_070d410(Arm725* m) { return ready725(m) ? at725<I32>(m,0x1280) : 300; }

// @func 0x0070d430
void sub_070d430(Arm725* m,float a,float b) {
    if (ready725(m)) { at725<float>(m,48)=a; at725<float>(m,52)=b; }
}

// @func 0x0070d450
void sub_070d450(Arm725* m,U32 diff) {
    // Q14: both words come from one qword load, made before either is written.  [V]
    U64 pair=at725<U64>(m,0x13d0);
    U32 a=(U32)pair, b=(U32)(pair>>32);
    if (a) at725<U32>(m,0x13d0)=a+diff;
    if (b) at725<U32>(m,0x13d4)=b+diff;
}
// UNRESOLVED: the category accessors below test bit 0 of +0x40 with a whole-word load and
// `and eax, 1`; `flags & 1` (also as a bitfield) compiles to `test byte`.
static float clamp725(float x) { float t=x>0 ? x : 0; return t<1 ? t : 1; }   // vmaxss 0, then vminss 1

// @func 0x0070d480
void sub_070d480(Arm725* m,int category,float value) {
    // Q14: readiness is read into a local before the other tests (mov; and 1 instead of a byte test).
    const bool ready=ready725(m);
    if ((U32)category<31 && ready) (&at725<float>(m,0x1284))[category]=clamp725(value);
}

// @func 0x0070d4b0
float sub_070d4b0(Arm725* m,int category) {
    // Q14: readiness is read into a local before the other tests (mov; and 1 instead of a byte test).
    const bool ready=ready725(m);
    return (U32)category<31 && ready ? (&at725<float>(m,0x1284))[category] : 0;
}

// @func 0x0070d4d0
float sub_070d4d0(Arm725* m,I32 category) {
    // Q14: readiness is read into a local before the other tests (mov; and 1 instead of a byte test).
    const bool ready=ready725(m);
    return (U32)category<31 && ready ? (&at725<float>(m,0x1300))[category] : 0;
}

// @func 0x0070d4f0
void sub_070d4f0(Arm725* m,I32 category,float volume) {
    // Q14: readiness is read into a local before the other tests (mov; and 1 instead of a byte test).
    const bool ready=ready725(m);
    if ((U32)category<16 && ready) (&at725<float>(m,0x137c))[category]=clamp725(volume);
}

// @func 0x0070d520
float sub_070d520(Arm725* m,I32 category) {
    // Q14: readiness is read into a local before the other tests (mov; and 1 instead of a byte test).
    const bool ready=ready725(m);
    return (U32)category<16 && ready ? (&at725<float>(m,0x137c))[category] : 0;
}

// @func 0x0070dac0
void sub_070dac0(Arm725* m,I32 index,U8 enabled) {
    if ((U32)index<2) (&at725<U8>(m,0x1262))[index]=enabled;
}

// @func 0x0070db80
void* sub_070db80(Arm725* m) { return (U8*)m+0xfc0+0xe0*at725<I32>(m,0x1268); }


// @func 0x00710f40
void AudioManagerMainJobUpdate(Arm725* m) { if (m) sub_0710f50(m); }

// @func 0x00710ff0
void sub_0710ff0(Arm725* m) { sub_0713930(m); sub_0d69590(); }

// @func 0x00710fd0
void AudioManagerRenderJobUpdate(Arm725* m) { if (m) sub_0710ff0(m); }

// @func 0x00711360
void sub_0711360(Arm725* m) {
    if (ready725(m)) if (auto* p=at725<void*>(m,0x1be8)) sub_0c6b160(p,0,0);
}

// @func 0x00711380
void sub_0711380(Arm725* m) {
    if (ready725(m)) if (auto* p=at725<void*>(m,0x1be0)) sub_0c6b160(p,0,0);
}

// @func 0x00718da0
void sub_0718da0(Arm725* m) {
    g_162a420.sub_072c560(&at725<Unk_Vec4>(m,0x1000),&at725<Unk_Vec4>(m,0xfe0));
}

// @func 0x00718fb0
U32 sub_0718fb0(Arm725* m,U32 handle,U32 mode,I32 a,I32 b) {
    Command725 cmd={0,2,(U8)mode,0,{(U32)a,(U32)b}};
    return sub_0719d20(m,handle,&cmd);
}

// @func 0x0071a030
void sub_071a030(Arm725* m,void* sound) { if (ready725(m)) at725<U8>(sound,18)|=8; }

// @func 0x0071a040
void sub_071a040(Arm725* m,void* sound) { if (ready725(m)) at725<U8>(sound,18)&=~8; }

// @func 0x0071a050
void sub_071a050(Arm725* m,void* sound,U8 value) {
    if (!ready725(m)) return;
    at725<U8>(sound,0x1ef)=value;
    at725<U8>(sound,16)|=128;
}

// @func 0x0071a070
void sub_071a070(Arm725* m,void* sound,float value) {
    if (!ready725(m)) return;
    at725<float>(sound,0x334)=value;
    at725<U8>(sound,18)|=64;
}

// @func 0x0071a090
void sub_071a090(Arm725* m) {
    if (ready725(m) && (at725<U32>(m,0x1c14)&0xffffff)) sub_0711360(m);
}
// Empty callback in the shipped build.

// @func 0x0071a0c0
void sub_071a0c0() {}

// @func 0x0071a0d0
void sub_071a0d0(void*,void*,float* value) { *value+=80.f; }

// @func 0x0071aeb0
void sub_071aeb0(void* m,I32* out,I32 id) {
    *out=0;
    if (ready725(m)) *out=sub_0d0e4b0(id);
}

// @func 0x007219a0
void sub_07219a0(void* m,U32 mask) { if (ready725(m)) at725<U32>(m,60)|=mask; }

// @func 0x007219b0
void sub_07219b0(void* m,U32 mask) { if (ready725(m)) at725<U32>(m,60)&=~mask; }

// @func 0x007219c0
void sub_07219c0(Arm725* m,bool enabled) {
    if (!ready725(m)) return;
    flags725(m)=(enabled ? 256 : 0)|(flags725(m)&~256u);
    sub_0d0fe00(enabled ? 0xffff3ffd : 0);
}

// @func 0x00721dd0
U32 sub_0721dd0(Arm725* m,U32 handle,U8 mode,float a,float b) {
    Command725 cmd={0,2,mode,0,{}};
    at725<float>(cmd.args)=a;
    at725<float>(cmd.args,8)=b;
    return sub_0719d20(m,handle,&cmd);
}

// @func 0x00723100
void sub_0723100(Arm725* m) { if (ready725(m)) flags725(m)|=8; }

// @func 0x00723980
void sub_0723980(void* m,I32 value) { at725<I32>(m,0x1650)=value; }

// @func 0x00723990
void sub_0723990(void* m,I32 value) { at725<I32>(m,0x1654)=value; }

// @func 0x007239f0
void sub_07239f0(void* m) { if (ready725(m)) flags725(m)|=0x200; }

// @func 0x00723a00
void sub_0723a00(void* m) { if (ready725(m)) flags725(m)|=0x800; }

// @func 0x00723a10
void sub_0723a10(void* m) { if (ready725(m)) flags725(m)&=~0x200; }

// @func 0x00723a20
void sub_0723a20(void* m) { if (ready725(m)) flags725(m)&=~0x800; }

// @func 0x00723a30
void sub_0723a30(Arm725* m,bool use,const void* pos) {
    if (!ready725(m)) return;
    if (use) memcpy((U8*)m+0x165c,pos,16);
    else memset((U8*)m+0x165c,0,16);
}

// @func 0x00723d40
void sub_0723d40(Arm725* m) { if (ready725(m)) sub_0735620(); }

// @func 0x00723d50
void* sub_0723d50(void* m,const char* name) { return ready725(m) ? (void*)sub_07355d0(name) : nullptr; }

// @func 0x00723d70
I32 sub_0723d70(Arm725* m,U64 ticket) {
    // Q14: Treat a missing bank and a failed operation as the same error.
    if (!ready725(m) || sub_0735600(ticket) < 0) return kError725;
    return 0;
}

// @func 0x00723da0
void sub_0723da0(Arm725* m,Info729* info,U64 ticket) {
    if (ready725(m)) sub_07357d0(info,ticket);
    else memset(info,0,sizeof(*info));
}

// @func 0x00724850
I32 sub_0724850(Arm725* m,U32 size,U8 a,U8 b) {
    // Q14: Treat a missing bank and a failed operation as the same error.
    if (!ready725(m) || sub_0735640(size,a,b) < 0) return kError725;
    return 0;
}

// @func 0x00724880
I32 sub_0724880(Arm725* m,void** data,U32* size) {
    *data=nullptr;
    *size=0;
    // Q14: Keep the default error result when the bank is not ready.
    if (!ready725(m) || sub_07356c0(data,size) < 0) return kError725;
    return 0;
}

// @func 0x007248c0
I32 sub_07248c0(Arm725* m) {
    // Q14: Treat a missing bank and a failed operation as the same error.
    if (!ready725(m) || sub_0735720() < 0) return kError725;
    return 0;
}

// @func 0x007248e0
I32 sub_07248e0(Arm725* m,bool* done) {
    *done=true;
    // Q14: Keep the default error result when the bank is not ready.
    if (!ready725(m) || sub_0735770(done) < 0) return kError725;
    return 0;
}

// @func 0x00724910
bool sub_0724910() { return sub_0735b40(); }

// @func 0x00724920
void sub_0724920(Arm725* m) {
    if (ready725(m)) for (int i=0;i<5;i++) at725<U32>(m,0x13f8+i*16)=0;
}

// @func 0x00724960
const char* sub_0724960(Arm725* m,U32 type) {
    if (!ready725(m)) return "";
    // Q14: the switch result is selected by a separate range test (dec; cmp 3; cmovb).
    const char* ext=nullptr;
    switch (type) {
    case 1: ext=".bnk"; break;
    case 2:
    case 3: ext=".xvag"; break;
    }
    return type-1<3 ? ext : "";
}
// Five distinct xor eax,eax / ret functions.

// @func 0x007249a0
U32 sub_07249a0() { return 0; }

// @func 0x007249b0
U32 sub_07249b0() { return 0; }

// @func 0x007249c0
U32 sub_07249c0() { return 0; }

// @func 0x007249d0
U32 sub_07249d0() { return 0; }

// @func 0x007249e0
U32 sub_07249e0() { return 0; }


// @func 0x00705520
U32 sub_0705520(U32 voice) {
    DriverGuard725 guard;
    auto& current=at725<U32>(&g_1622210,0x1c30);
    auto& index=at725<I32>(&g_1622210,0x1c34);
    if (!sub_0d66390(voice)) return 0;
    U32 type=(voice>>24)&31;
    if (type<4 || type>6) return 0;
    if (!current || current!=voice) { current=voice; index=0; }
    if (type!=6) {
        if (index<=0) { ++index; return voice; }
    } else if (g_1bc8ea8) {
        auto* group=g_1bc8ea8+0xc30*((voice>>16)&255);
        auto* header=at725<U8*>(group,0xc20);
        if (header && index<at725<U16>(header,16)) {
            auto* p=sub_0d66390(at725<U32>(group,0x5e8+24*index));
            if (p) {
                ++index;
                if (at725<U32>(p)) return at725<U32>(p);
            }
        }
    }
    current=index=0;
    return 0;
}

// @func 0x00705650
U32 sub_0705650(U32 voice) {
    DriverGuard725 guard;
    {
        DriverGuard725 nested;
        if (auto* p=sub_0d66390(voice))
            if (auto* parent=at725<U32*>(p,0x378))
                if ((*parent&0x1f000000)==0x6000000) voice=*parent;
    }
    return sub_0705520(voice);
}
static I32 increment725(I32 value) { return value<127 ? value+1 : 127; }
// Q14: increment is a template parameter so that each caller keeps its own inlined copy, as the
// original has (0x7056c0 and 0x705890 are both full bodies).
template<bool increment> static U32 updateRegisters725(U32 voice,I32* out,I32 index,I32 value) {
    DriverGuard725 guard;
    U32 child=sub_0705650(voice);
    *out=0;
    bool first=true;
    while (child) {
        int8_t values[8];
        U32 token=sub_0d0ea70(child,values);
        if ((U32)index>=8 || token) {
            if ((U32)index<8) {
                if (increment) values[index]=increment725(values[index]);
                if (first) *out=values[index];
                if (!increment) values[index]=value;
            }
            sub_0d0ebb0(token,values);
        }
        child=sub_0705650(voice);
        first=false;
    }
    return voice;
}

// @func 0x007056c0
U32 sub_07056c0(U32 voice,I32* out,I32 index,I32 value) {
    return updateRegisters725<false>(voice,out,index,value);
}

// @func 0x00705890
U32 sub_0705890(U32 voice,I32* out,I32 index) {
    return updateRegisters725<true>(voice,out,index,0);
}


// @func 0x007060e0
bool sub_07060e0(Unk_SoundParams* dst,const Unk_SoundParams* src,bool keep,bool name,bool replace) {
    if (!dst || !src || !src->m_88 || !src->m_90) return false;
    if (dst==src) return true;
    const U32 srcFlags=src->m_84;   // read once, before the clear [V 0x70612c]
    if (!keep) {
        memset(dst,0,sizeof(*dst));
        dst->m_88=&dst->m_98;
        dst->m_90=dst->m_bc;
    }
    if (!keep || name) {
        strncpy(dst->m_name,src->m_name,128);
        dst->m_name[127]=0;
        dst->m_80=src->m_80;
    }
    // Q14: both source tests are taken from the local ahead of the pointer tests.
    const U32 srcShares88=srcFlags&1,srcShares90=srcFlags&2;
    if (dst->m_88!=src->m_88 && (!(dst->m_84&1) || replace)) {
        if (srcShares88) {
            dst->m_88=src->m_88;
            dst->m_84|=1;
        } else {
            dst->m_88=&dst->m_98;
            memcpy(dst->m_88,src->m_88,36);
            dst->m_84&=~1;
        }
    }
    if (dst->m_90!=src->m_90 && (!(dst->m_84&2) || replace)) {
        if (srcShares90) {
            dst->m_90=src->m_90;
            dst->m_84|=2;
        } else {
            dst->m_90=dst->m_bc;
            memcpy(dst->m_90,src->m_90,128);
            dst->m_84&=~2;
        }
    }
    return true;
}

static Sound725* slots725(Arm725* m) { return at725<Sound725*>(m,0xfa0); }
static U32 mode725(Sound725* sound) { return sound->local|*sound->params.m_88; }
static bool valid725(Sound725* p) {
    return p && p->params.m_88 && p->params.m_90 && (I32)mode725(p)>=0;
}

// @func 0x00705d20
Sound725* sub_0705d20(U32 handle) {
    auto& current=at725<Sound725*>(&g_1622210);
    current=nullptr;
    U16 index=handle;
    if (!handle || index>384) return nullptr;
    auto* p=slots725(&g_1622210)+index;
    if (!valid725(p) || p->id!=handle) return nullptr;
    return current=p;
}
static Sound725* sound725(Arm725* m,U32 handle) {
    return ready725(m) ? sub_0705d20(handle) : nullptr;
}

// Bit test on a 64-bit word array; the index is widened to 64 bits after the
// caller's 32-bit range check (shr/bt on the 64-bit register).  [V 0x718ff0]
static bool bitSet725(const U64* words,U64 i) { return (words[i>>6]>>(i&63))&1; }

// @func 0x00718ff0
bool sub_0718ff0(Arm725* m,U32 handle) {
    if (!ready725(m)) return false;
    U32 index=(U16)handle;
    if (!handle || index>=384) return false;
    return bitSet725(&at725<U64>(m,0xf70),index) && slots725(m)[index].id==handle;
}

// @func 0x00719d20
U32 sub_0719d20(Arm725* m,U32 handle,const void* request) {
    auto* p=sound725(m,handle);
    if (!p) return 0;
    auto* cmd=(const Command725*)request;
    auto& count=at725<U32>(m,0xfa8);
    if (16*(count+cmd->command)>sub_0c7d010(42)) {
        flags725(m)|=4;
        return 0;
    }
    auto* data=at725<U8*>(m,0xfb0)+16*count;
    memcpy(data,cmd,16*cmd->command);
    at725<U32>(data,4)=handle;
    count+=cmd->command;
    p->flags|=(cmd->index&0xf000)==0x8000 ? 0xc00 : 0x400;
    return handle;
}

// @func 0x00719e90
void sub_0719e90(Arm725* m,Sound725* p,float seconds) {
    if (!ready725(m)) return;
    if (p->state!=4 && p->voice) {
        if (seconds>0) {
            if (!(p->flags&2)) {
                sub_0d15400(p->voice,33,0,seconds);
                p->flags|=2;
            }
        } else sub_0d11890(p->voice,false);
    }
    p->state=4;
}

// @func 0x00719ef0
void sub_0719ef0(Arm725* m,Sound725* p) {
    if (!ready725(m) || !p->id) return;
    if (p->voice) sub_0d11890(p->voice,true);
    U16 index=p->id;
    at725<U64>(m,0xf70+8*(index/64))&=~(1ull<<(index%64));
    memset(p,0,sizeof(*p));
    p->state=5;
}

// @func 0x00719f60
void sub_0719f60(Arm725* m,Sound725* p,float gain,float duration) {
    if (!ready725(m) || p->state==4 || (p->flags&2)) return;
    // Q14: the flags word is updated through a local and stored once after the
    // branch (the original shares that store between both arms).
    U64 flags=p->flags;
    if (duration>0) {
        at725<float>(p,0x254)=gain;
        at725<float>(p,0x258)=duration;
        flags|=0x200;
    } else {
        flags|=0x100;
        at725<float>(p,0x250)=gain;
    }
    p->flags=flags;
}

// @func 0x00719fb0
void sub_0719fb0(Arm725* m,Sound725* p) {
    if (!ready725(m)) return;
    switch (p->state) {
    case 1: p->flags|=4; break;
    case 2:
        if (p->voice) sub_0d113f0(p->voice);
        p->state=3;
        break;
    }
}

// @func 0x00719ff0
void sub_0719ff0(Arm725* m,Sound725* p) {
    if (!ready725(m)) return;
    switch (p->state) {
    case 1: p->flags&=~4ull; break;
    case 3:
        if (p->voice) sub_0d11350(p->voice);
        p->state=2;
        break;
    }
}

// @func 0x007219f0
void sub_07219f0(Arm725* m,float* a,float* b,Process* owner,U32 id,bool test,bool active,bool reset,bool check) {
    *a=*b=1;
    if (!ready725(m)) return;
    using Map=MixMap725;
    auto& table=at725<Map>(m,0x1458);
    auto* n=table.Find(id).node;
    if (n!=table.EndNode()) {
        *a=at725<float>(n,0x2c);
        *b=n->value.value;
    }
    if (reset) *a=1;
    if (owner && test && active && g_159a128 && check && g_159a128(0xacf2d55e,owner->m_pHandle,owner->field_8c,0)) {
        *a*=.33f;
        *b*=.33f;
    }
    if (*a<.0001f) *a=.0001f;
}

// @func 0x00721b30
const char* sub_0721b30(Arm725* m,const Unk_SoundParams* params,Unk_ProcessHandleRec* rec,U32 pid) {
    if (auto* p=Unk_ProcessFromHandle(rec,pid)) return call725<const char*>(p,0x198);
    if (params->m_name[0]) return params->m_name;
    if (!params->m_80) return "";
    auto* name=(char*)m+0x1b40;
    memset(name,0,128);
    return name;
}

// @func 0x00721c00
U32 sub_0721c00(Arm725* m,U32 handle,const Unk_SoundParams* params) {
    auto* p=sound725(m,handle);
    if (!p) return 0;
    p->flags|=0x2000;
    return sub_07060e0(&p->params,params,true,false,false) ? handle : 0;
}

// @func 0x00721e10
U32 sub_0721e10(Arm725* m,U32 handle,U32 count,const float* values) {
    auto* p=sound725(m,handle);
    if (!p || !values) return 0;
    memcpy((U8*)p+0x1c8,values,4*(count<6 ? count : 6));
    p->flags|=24;
    return handle;
}

// @func 0x00721ec0
U32 sub_0721ec0(Arm725* m,U32 handle,const void* value) {
    auto* p=sound725(m,handle);
    if (!p) return 0;
    memcpy((U8*)p+0x260,value,16);
    p->flags|=32;
    return handle;
}

// @func 0x00721f40
U32 sub_0721f40(Arm725* m,U32 handle,Unk_ProcessHandleRec* rec,U32 id) {
    auto* p=sound725(m,handle);
    if (!p) return 0;
    at725<Unk_ProcessHandleRec*>(p,0x160)=rec;
    at725<U32>(p,0x168)=id;
    return handle;
}

// @func 0x00721fc0
U32 sub_0721fc0(Arm725* m,U32 handle,const void* value) {
    auto* p=sound725(m,handle);
    if (!p || !value) return 0;
    memcpy((U8*)p+0x270,value,16);
    p->flags|=64;
    return handle;
}

// @func 0x00722050
U32 sub_0722050(Arm725* m,U32 handle,bool enable) {
    auto* p=sound725(m,handle);
    if (!p) return 0;
    p->flags=!enable ? (p->flags&~0x800000ull) : (p->flags|0x800000);
    return handle;
}


// @func 0x007220e0
U32 sub_07220e0(Arm725* m,U32 handle,I32 index,int8_t value) {
    auto* p=sound725(m,handle);
    if (!p || (U32)index>=8) return 0;
    at725<int8_t>(p,0x1f0+index)=value;
    p->flags|=0x1000000ull<<index;
    return handle;
}

// @func 0x00722170
U32 sub_0722170(Arm725* m,U32 handle,I32* out,I32 index) {
    *out=0;
    auto* p=sound725(m,handle);
    if (!p || (U32)index>=8) return 0;
    auto& value=at725<int8_t>(p,0x1f0+index);
    U64 mask=0x1000000ull<<index;
    if (p->flags&mask) {
        *out=value;
        sub_0d0e740(p->voice,index+1,value);
        p->flags&=~mask;
    } else {
        int8_t read=0;
        sub_0d0e650(p->voice,index+1,&read);
        *out=value=read;
    }
    return handle;
}

// @func 0x00722290
U32 sub_0722290(Arm725* m,U32 handle,I32* out,I32 index,I32 value) {
    *out=0;
    auto* p=sound725(m,handle);
    if (!p || (U32)index>=8) return 0;
    (&at725<int8_t>(p,0x1f0))[index]=value;
    sub_07056c0(p->voice,out,index,value);
    p->flags&=~(0x1000000ull<<index);
    return handle;
}

// @func 0x00722360
U32 sub_0722360(Arm725* m,U32 handle,I32* out,I32 index) {
    *out=0;
    auto* p=sound725(m,handle);
    if (!p || (U32)index>=8) return 0;
    sub_0705890(p->voice,out,index);
    p->flags&=~(0x1000000ull<<index);
    return handle;
}

// @func 0x00722420
void sub_0722420(void* m,I32* out,I32 id,I32 value) {
    *out=0;
    if (!ready725(m)) return;
    DriverGuard725 guard;
    *out=sub_0d0e4b0(id);
    sub_0d0e580(id,(int8_t)value);
}

// @func 0x00722480
void sub_0722480(void* m,I32* out,I32 id) {
    *out=0;
    if (!ready725(m)) return;
    DriverGuard725 guard;
    *out=increment725(sub_0d0e4b0(id));
    sub_0d0e580(id,*out);
}

// @func 0x007224f0
U32 sub_07224f0(Arm725* m,U32 handle,U32 key,float value) {
    auto* p=sound725(m,handle);
    if (!p || !key) return 0;
    auto* keys=&at725<U32>(p,0x218);
    I32 index=-1;
    for (I32 i=0;i<8;i++) {
        if (keys[i]==key) { index=i; break; }
        if (!keys[i] && index<0) index=i;
    }
    if (index<0) return 0;
    at725<float>(p,0x1f8+4*index)=value;
    keys[index]=key;
    p->flags|=0x100000000ull<<index;
    return handle;
}

// @func 0x007226f0
U32 sub_07226f0(Arm725* m,U32 handle,float* out,U32 key) {
    *out=-1;
    auto* p=sound725(m,handle);
    if (p && key) for (U32 i=0;i<8;i++) {
        if (at725<U32>(p,0x218+4*i)!=key) continue;
        *out=at725<float>(p,0x1f8+4*i);
        return handle;
    }
    return 0;
}

// @func 0x00722960
float sub_0722960(Arm725* m,U32 handle) {
    auto* p=sound725(m,handle);
    return p ? at725<float>(p,0x330) : 0;
}
static float stream725(Arm725* m,U32 handle,U32(*fn)(U32,float*,U32)) {
    auto* p=sound725(m,handle);
    if (!p) return -1;
    if (!p->voice || !(mode725(p)&0x400)) return 0;
    float value=0;
    U32 id=fn(p->voice,&value,0);
    return id==p->voice ? value : -1;
}

// @func 0x007229d0
float sub_07229d0(Arm725* m,U32 handle) { return stream725(m,handle,sub_0db3740); }

// @func 0x00722aa0
float sub_0722aa0(Arm725* m,U32 handle) { return stream725(m,handle,sub_0db3560); }

// @func 0x00722b70
U32 sub_0722b70(Arm725* m,U32 handle) {
    auto* p=sound725(m,handle);
    return p ? p->voice : 0;
}

// @func 0x00722c70
const char* sub_0722c70(Arm725* m,Sound725* p) {
    auto* start=slots725(&g_1622210);
    if (!ready725(m) || p<start || p>start+384 || !valid725(p)) return "";
    auto& h=at725<Unk_ProcessHandle>(p,0x170);
    return sub_0721b30(m,&p->params,h.m_pRec,h.m_id);
}

// @func 0x00722be0
const char* sub_0722be0(Arm725* m,U32 handle) {
    if (!ready725(m)) return "";   // returns "" itself [V 0x722be6]
    return sub_0722c70(m,sub_0705d20(handle));
}

// @func 0x00722db0
I32 sub_0722db0(Arm725* m,U32 handle) {
    auto* p=sound725(m,handle);
    if (!p) return -1;
    if (p->flags&0x20000) return 1;
    if (!(mode725(p)&0x400) && !(p->flags&0x10000)) return 1;
    if (!p->voice) return 0;
    U32 stream=0;
    {
        DriverGuard725 guard;
        auto* record=sub_0d66390(p->voice);
        if (!record) return 0;
        stream=at725<U32>(record);
        if ((stream&0x1f000000)!=0x4000000) stream=sub_0d13000(p->voice,0);
    }
    if (!stream) return 0;
    U32 ready=0;
    if (sub_0db3ca0(stream,&ready,0,0,0,0)!=stream) return -1;
    if (!ready) return 0;
    p->flags|=0x20000;
    return 1;
}

// @func 0x00722f10
bool sub_0722f10(Arm725* m,U32 dst,U32 src) {
    auto* target=sound725(m,dst);
    auto* donor=sound725(m,src);
    if (!donor || !target || target->voice || !donor->voice) return false;
    target->voice=donor->voice;
    target->state=donor->state;
    target->flags=(target->flags&~0x10000ull)|(donor->flags&0x10000);
    donor->voice=0;
    donor->state=4;
    sub_0719ef0(m,donor);
    return true;
}

static bool occupied725(const void* m,U32 offset,U32 index) {
    return (at725<U64>(m,offset+(index>>6)*8)>>(index&63))&1;
}

// @func 0x00725cc0
Sound725* sub_0725cc0(Arm725* m,U32 voice) {
    for (U32 i=0;i<384;++i)
        if (occupied725(m,0xf70,i) && slots725(m)[i].voice==voice) return slots725(m)+i;
    return nullptr;
}
// Pair lookups hash the canonical order but insertion hashes the original key.
template<class Map> static typename Map::Iter pairLookup725(const Map& map,Pair725 key) {
    auto** bucket=map.BucketFor(key.sorted());
    for (auto* n=*bucket;n;n=n->next)
        if (n->key==key) return {bucket,n};
    return map.End();
}
template<> Channels725::Iter Channels725::Find(Pair725 key) const { return pairLookup725(*this,key); }
template<> Pairs725::Iter Pairs725::Find(Pair725 key) const { return pairLookup725(*this,key); }

// @func 0x00725e20
Channels725::Iter sub_0725e20(Channels725* map,const Pair725* key,const Channel725* data,I32 mode) {
    return map->Insert(*key,*data,mode);
}

// @func 0x00726190
Pairs725::Iter sub_0726190(Pairs725* map,const Pair725* key,const U64* data,I32 mode) {
    return map->Insert(*key,*data,mode);
}

// @func 0x00725fe0
Names725::Iter sub_0725fe0(Names725* map,U32 id,const Name725* data,I32 mode) {
    return map->Insert(id,*data,mode);
}

// @func 0x00726350
MixMap725::Iter sub_0726350(MixMap725* map,U32 id,const Mix725* data,I32 mode) {
    return map->Insert(id,*data,mode);
}

// @func 0x00718dc0
float sub_0718dc0(Arm725* m,const char* name,float value) {
    if (!name || !ready725(m) || !*name) return -1;
    U32 len=strlen(name);
    if (len>127) return -1;
    U32 id=sub_0c685b0(name,0x811c9dc5);
    auto& lock=at725<I64>(m,0x15b0);
    auto& map=at725<Names725>(m,0x1560);
    Unk_SpinLockAcquire(&lock);
    auto* n=map.Find(id).node;
    if (n!=map.EndNode()) {
        n->value.value=value;
        n->value.dirty=true;
    } else if (map.m_pDeadList) {
        Name725 param;
        memcpy(param.name,name,len+1);
        param.id=id;
        param.index=-1;
        param.value=value;
        param.dirty=true;
        sub_0725fe0(&map,id,&param,0);
    } else value=-1;
    Unk_SpinLockRelease(&lock);
    return value;
}

// @func 0x00722820
float sub_0722820(Arm725* m,const char* name) {
    if (!name || !ready725(m) || !*name || strlen(name)>127) return -1;
    U32 id=sub_0c685b0(name,0x811c9dc5);
    auto& lock=at725<I64>(m,0x15b0);
    auto& map=at725<Names725>(m,0x1560);
    Unk_SpinLockAcquire(&lock);
    auto* n=map.Find(id).node;
    float value=n!=map.EndNode() ? n->value.value : -1;
    Unk_SpinLockRelease(&lock);
    return value;
}

// @func 0x007239a0
U8* sub_07239a0(Arm725* m,U32 a,U32 b) {
    for (U32 i=0;i<at725<U32>(m,0xf60);++i) {
        U8* row=(U8*)m+0x120+i*0x98;
        if (at725<U32>(row,0x14)==a && at725<U32>(row,16)==b) return row;
    }
    return nullptr;
}

// @func 0x00723a60
void sub_0723a60(Arm725* m,U8 index,U32 type,U32 id,float a,float b,float c) {
    // Q14: readiness is read into a local before the other tests (mov; and 1 instead of a byte test).
    const bool ready=ready725(m);
    if (index>4 || !ready || !index || type>3) return;
    struct Param { U32 id; float a,b,c; };
    const int8_t slot=index;   // sign-extended as an index [V 0x723a8b]
    auto& dst=(&at725<Param>(m,0x166c))[slot];
    if (dst.id==id && dst.a==a && dst.b==b && dst.c==c) return;
    dst={id,a,b,c};
    (&at725<U64>(m,0x16c0))[(U64)slot>>6]|=1ull<<(slot&63);
}

// @func 0x00723b10
void sub_0723b10(Arm725* m,U8 index,float v) {
    // Q14: readiness is read into a local before the other tests (mov; and 1 instead of a byte test).
    const bool ready=ready725(m);
    if (!index || index>4 || !ready) return;
    const int8_t slot=index;   // sign-extended as an index [V 0x723b25]
    auto& dst=(&at725<float>(m,0x16c8))[slot];
    if (dst==v) return;
    dst=v;
    (&at725<U64>(m,0x16e0))[(U64)slot>>6]|=1ull<<(slot&63);
}
static U32 module725() { return at725<U32>(at725<void*>(&g_1524a70),0x2f84); }

// @func 0x00723b60
void sub_0723b60(Arm725* m,U32 id) {
    if (!ready725(m)) return;
    U32 old=at725<U32>(m,0x14a0);
    at725<U32>(m,0x14a0)=id;
    if (!old && !id) return;
    auto* durations=(const float*)sub_0bc4d50(id?id:old,module725(),nullptr);
    if (!durations) return;
    float duration=id && durations[0]>=0 ? durations[0] : old && durations[1]>=0 ? durations[1] : -1;
    at725<float>(m,0x13ec)=duration;
    U32 end=duration<0 ? 0 : I32(duration*sub_070d410(m))+at725<U32>(m,0x13e0);
    if (!end && duration>=0) end=1;
    at725<U32>(m,0x13e8)=end;
}

// @func 0x00707190
I32 sub_0707190(Arm725* m,char* dst,I32 size,const char* name,U32 type,const char* ext,I32* prefix) {
    if (prefix) *prefix=0;
    if (!dst || !size) return 22;
    *dst=0;
    if (!name) return 22;
    const char* const extensions[]={".bnk",".xvag",".xvag"};
    if (!ext) ext=ready725(m) && type-1<3 ? extensions[type-1] : "";
    if (*name=='/' || *name=='\\') { ++name; type=0; }
    char path[1024];
    auto lang=at725<U32>(&g_1a89630,0x6b0);
    const char* language=at725<const char*>(&g_1a89630,lang*64+32);
    const char* base=at725<const char*>(&g_1524a70);
    const char* const folders[]={"%s/","%s/sound1/banks/","%s/sound1/streams/sfx/",
                                 "%s/sound1/streams/music/","%s/sound1/streams/speech/%s/"};
    U32 folder=type<=4 ? type : 0;
    I32 n=snprintf(path,sizeof(path),folders[folder],base+(folder?0x1998:0xd18),language);
    if (U32(n)>=sizeof(path)) return 2;
    if (prefix) *prefix=n;
    I32 total=n+snprintf(path+n,sizeof(path)-n,"%s%s",name,ext);
    if (U32(total)>=sizeof(path) || total>=size) return 2;
    if (type!=1 && type!=4)
        for (char* p=path+n;*p;++p)
            if (*p>='A' && *p<='Z') *p+='a'-'A';
    strncpy(dst,path,size);
    sub_0a4e2e0(dst,'/');
    return 0;
}

// @func 0x00723c70
U32 sub_0723c70(Arm725* m,const char* name,const void* a,const void* b,U32 type,U32 flags,const char* ext) {
    char path[1024];
    if (!name || !*name || sub_0707190(m,path,sizeof(path),name,type,ext,nullptr)>0) return 0;
    alignas(16) U8 info[64],params[0x2b8];
    memcpy(info,a,sizeof(info));
    at725<char*>(info)=path;
    at725<I64>(info,40)=at725<int8_t>(b,4);
    memcpy(params,b,sizeof(params));
    params[0]|=1;
    return sub_0db1c80(info,params,flags);
}


// @func 0x00705bd0
void sub_0705bd0(void* m,const char* name,I32 type,const char* ext,I32 priority,I32 flag) {
    char path[1024];
    // Q14: readiness is read into a local before the other tests (mov; and 1 instead of a byte test).
    const bool ready=ready725(m);
    if (name && ready) {
        path[0]='\0';   // [V 0x705c0d]
        if (sub_0707190((Arm725*)m,path,sizeof(path),name,type,ext,nullptr)<=0)
            PrefetchFile(g_1524a70.field_30,path,priority,U8(flag),true);
    }
}

// @func 0x00705c60
U32 sub_0705c60(U32 voice,I32 index) {
    DriverGuard725 guard;
    void* p=sub_0d66390(voice);
    if (!p) return 0;
    U32 id=at725<U32>(p);
    if ((id&0x1f000000)==0x4000000) return index==0 ? id : 0;
    return sub_0d13000(voice,(I16)index);
}

// @func 0x00705cc0
bool sub_0705cc0(Sound725* p) {
    if (!p) return false;
    auto* slots=slots725(&g_1622210);
    return p>=slots && p<=slots+384 && valid725(p);
}

// @func 0x00705d90
void sub_0705d90() { ((ICollCastJob*)g_16243f0)->ICollCastJob::~ICollCastJob(); }

// @func 0x00705da0
void sub_0705da0() { ((ICollCastJob*)g_16244c0)->ICollCastJob::~ICollCastJob(); }

// @func 0x00705db0
void sub_0705db0() {
    I32 result=scePthreadMutexUnlock(&g_1bc6be8);
    RECON_ASSERT(result!=0,"result != SCE_OK",kArmFile,"ValidateSynthLock",0x962);
}

// @func 0x00705e00
void BrbDriverPumpJob(U64 arg) {
    if (!arg) return;
    auto* p=(U64*)arg;
    ((void(*)(U64,U64,U64,U32,U64))p[0])(p[1],p[2],p[3],p[4],p[5]);
    sub_0705db0();
}

// @func 0x00705e70
void sub_0705e70(U64 arg) {
    if (!arg) return;
    Unk_JobDesc desc;
    desc.field_00=BrbDriverPumpJob;
    desc.field_08=arg;
    memset(desc.field_10,0,0x30);   // +0x10..+0x40: two 32-byte zero stores, field_38 included
    desc.field_38=0x200;
    Unk_JobHandle* job=nullptr;
    sub_0c6ad30(&desc,1,&job,"",0,"",0,0x30);
    sub_0c6b090(job,0,0);
}

// @func 0x00705f20
void sub_0705f20(Arm725* m,U64 id,U32,U32 type) {
    if (!id || type!=1 || !ready725(m)) return;
    sub_0707e30();
    for (U32 i=0;i<at725<U32>(m,0xf60);++i) {
        if (!occupied725(m,0x108,i)) continue;
        U8* row=(U8*)m+0x120+0x98*i;
        if (at725<U64>(row) && at725<U32>(row)==U32(id)) {
            at725<U64>(m,0x108+i/64*8)&=~(1ull<<(i&63));
            memset(row,0,16);
            break;
        }
    }
    sub_0707e80();
}

// @func 0x00705f00
void sub_0705f00(U64 id,U32 a,U32 type) { sub_0705f20(&g_1622210,id,a,type); }

// @func 0x00706080
void sub_0706080() {
    char path[256];
    snprintf(path,sizeof(path),"%s/sound1/banks.psarc",at725<char*>(&g_1524a70)+0x1998);
    PrefetchFile(&g_1525260,path,0,1,true);
}

// @func 0x00706c10
bool sub_0706c10(Unk_SoundParams* p,U32 id) {
    if (!p) return false;
    auto* full=sub_0bc4d50(0x2107ea53,module725(),nullptr);
    RECON_ASSERTF(full,"pFullDefault != NULL",kArmFile,"CreateSoundParams",0xac4,
                  "missing metadata for sfx-info-full-default; this is fatal!\n");
    if (!full) return false;
    auto* ref=id ? sub_0bc4d50(id,module725(),nullptr) : nullptr;
    auto* data=ref ? at725<U8*>(ref,8) : nullptr;
    auto* info=data && at725<U32>(data-4)==0xf9e725b3 ? data : full;
    return sub_07062d0(p,data?data:full,info,ref,id&&ref) && (!id || ref);
}

// @func 0x00706d30
void* sub_0706d30(U32 size,Pool725** out) {
    auto* pool=*out=size==0x2d520 ? g_1623f90 : nullptr;
    if (!pool || !pool->data || !~pool->bits) return nullptr;
    U32 index=__builtin_ctzll(~pool->bits);
    if (index>=pool->count) return nullptr;
    pool->bits|=1ull<<index;
    return pool->data+pool->stride*index;
}

// @func 0x00706db0
void sub_0706db0(Pool725* pool,U8* ptr) {
    if (!pool || !ptr || !pool->data) return;
    U32 index=(ptr-pool->data)/pool->stride;
    if (index<pool->count && index*pool->stride+pool->data==ptr)
    {
        auto& word=(&at725<U64>(pool))[index>>6];
        if ((word>>(index&63))&1)
            word&=~(1ull<<(index&63));
    }
}

// @func 0x00706fb0
void sub_0706fb0(U8* p) {
    if (!p || at725<U32>(p-16)!=0xadeadbee) return;
    auto* heap=at725<Unk_BigMallocHeap*>(p-24);
    switch (at725<U32>(p-28)) {
    case 2: sub_0706db0((Pool725*)heap,p-32); break;
    case 0: case 5: case 6: case 512: case 999:
        if (heap) {
            sub_0c78470(heap,p-32);
            sub_0c78a00(heap);
        }
    }
}

// @func 0x007070b0
void sub_07070b0() {
    for (int i=0;i<128;++i) {
        g_1623fb0[i]=sub_0c6f700();
        g_16241b0[i]=sub_0c6f700();
    }
}

// @func 0x00707100
I32 sub_0707100(I32* op,I32* fh,const char* name) {
    if (!op || !fh) return 22;
    char path[1024];
    path[0]=0;
    I32 code=sub_0707190(&g_1622210,path,sizeof(path),name,1,"",nullptr);
    return code>0 ? code : fs725()->OpenAsync(path,fh,op,0,0);
}

// @func 0x00707600
void sub_0707600(const char* fmt) {
    if (!g_1520500 || at725<U8>(&g_1622210,0x1c1e)) return;
    auto* config=at725<void*>(&g_1524a70);
    sub_0c84c70(at725<U8>(config,0x2e3d)?(at725<U8>(config,0x2e81)|6):7,fmt);
}

// @func 0x00707650
float* sub_0707650(float* out,float h,float s,float v) {
    float x=fmodf(h*6.f,6.f);
    I32 sector=floorf(x);
    float f=x-floorf(x);
    if (!(sector&1)) f=1-f;
    float a=(1-f*s)*v,b=(1-s)*v;
    switch (sector) {
    case 0: case 6: out[0]=v;out[1]=a;out[2]=b;break;
    case 1: out[0]=a;out[1]=v;out[2]=b;break;
    case 2: out[0]=b;out[1]=v;out[2]=a;break;
    case 3: out[0]=b;out[1]=a;out[2]=v;break;
    case 4: out[0]=a;out[1]=b;out[2]=v;break;
    case 5: out[0]=v;out[1]=b;out[2]=a;break;
    default: out[0]=out[1]=out[2]=0;
    }
    out[3]=1;
    return out;
}

// @func 0x00707740
I32 sub_0707740(I32 type,bool fallback) {
    if (type>=1 && type<=3) return type-1;
    if (type==4 || type==0x40) return 3;
    if (type==0x44) return 0x20000;
    return type==0x7f || fallback ? 2 : -2;
}

// @func 0x007077e0
void sub_07077e0(U8* data,bool lip) {
    if (lip) {
        at725<U32>(data)=at725<U32>(data,12);
        at725<U32>(data,12)=0;
    } else if (data[9] || data[8]>=2) {
        at725<U32>(data)=at725<U32>(data,28);
        at725<U32>(data,28)=0;
    } else {
        at725<U32>(data,24)=2;
        at725<U32>(data,28)=0;
    }
}


// @func 0x00704df0
bool sub_0704df0(const char* file,I32 line,bool result,const char* fmt,...) {   // bool: returned with a byte move [V 0x704efc]
    char text[512];
    SafeSnprintf(text,sizeof(text),"An assertion fired in: %s @ line: %d\n",file,line);
    printf("%s",text);
    va_list ap;
    va_start(ap,fmt);
    if (fmt && U32(vsnprintf(text,sizeof(text),fmt,ap))>=sizeof(text)) text[511]=0;
    va_end(ap);
    printf("%s",text);
    return result;
}
struct Score725 { U64 key; float score; U32 pad; };

// @func 0x00704f10
I32 sub_0704f10(Scores725* scores,U64 key) {
    auto* items=(Score725*)scores->items;
    if (!items || scores->capacity<=0 || scores->count<=0) return -1;
    I32 min=0,max=scores->count-1;
    while (min<max) {
        I32 mid=(min+max)>>1;
        RECON_ASSERT(mid<max,"iMid < iMax",kArmFile,"FindKey",0x373);
        if (items[mid].key<key) min=mid+1;
        else max=mid;
    }
    return min==max && items[min].key==key ? min : -1;
}

// @func 0x00704ff0
I32 sub_0704ff0(Scores725* scores) {
    auto* items=(Score725*)scores->items;
    I32 best=-1;
    if (items)
        for (I32 i=0;i<scores->count;++i)
            if (best<0 || items[i].score<items[best].score) best=i;
    return best;
}

// @func 0x00705130
void sub_0705130(Scores725* scores,I32 capacity) {
    *scores={nullptr,capacity,0};
    if (capacity<=0) return;
    Unk_AllocContext ctx={11};
    scores->items=sub_0c812c0(sizeof(Score725)*capacity,&ctx,4);
    if (scores->items) memset(scores->items,0,sizeof(Score725)*capacity);
}

// @func 0x007051b0
void sub_07051b0(Scores725* scores,U64 key,float score) {
    auto* items=(Score725*)scores->items;
    if (!items || !key || scores->capacity<=0) return;
    I32 index=sub_0704f10(scores,key);
    if (index>=0) {
        if (score>items[index].score) items[index].score=score;
        return;
    }
    if (scores->count<scores->capacity) index=scores->count++;
    else {
        index=sub_0704ff0(scores);
        if (index<0 || !(score>items[index].score)) return;
    }
    items[index].key=key;
    items[index].score=score;
    sub_0705060(scores);
}

// @func 0x007053c0
Score725* sub_07053c0(Scores725* scores,I32* count) {
    *count=0;
    if (!scores->items || scores->capacity<=0 || scores->count<=0) return nullptr;
    sub_07050c0(scores);
    *count=scores->count;
    return (Score725*)scores->items;
}

// @func 0x00705430
void sub_0705430(const char* fmt) {
    if (at725<U8>(&g_1622210,0x1c1e)) return;
    auto* config=at725<void*>(&g_1524a70);
    sub_0c84c70(at725<U8>(config,0x2e3d)?(at725<U8>(config,0x2e81)|6):7,fmt);
}

// @func 0x00705470
float sub_0705470(U32 voice) {
    // Q14: the original keeps the array in a slot that is not 16-aligned: a wrapped array.
    struct { float v[10]; } factors;
    if (!sub_0d121c0(voice,factors.v)) return 0;
    float product=factors.v[0];
    for (U32 i=1;i<10;++i) product*=factors.v[i];
    return product;
}

// @func 0x007054d0
U32 sub_07054d0(U32 voice) {
    DriverGuard725 guard;
    void* p=sub_0d66390(voice);
    auto* data=p ? at725<U32*>(p,0x378) : nullptr;
    return data && (*data&0x1f000000)==0x6000000 ? *data : 0;
}

// @func 0x00705a90
void sub_0705a90(U8* bank) {
    if (!bank || at725<U32>(bank)!=3) return;
    auto* p=bank+at725<U32>(bank,8);
    auto* names=sub_0d1d040(p);
    auto* entries=sub_0d1cfa0(p);
    auto* data=sub_0d1c350(p);
    for (I32 i=0;i<at725<I16>(p,0x3a);++i) {
        U32 entry=entries[i*2];
        if ((entry>>24)!=0x2d) continue;
        auto* sound=data+(entry&0xffffff);
        sub_0705bd0(&g_1622210,names+at725<U32>(sound,0x44),at725<U32>(sound,0x5c)==1 ? 4 : 2,"",3,0);
    }
}

// @func 0x00706e10
U8* sub_0706e10(U32 size,U32 type) {
    U8* p;
    void* owner;
    if (type==2) {
        Pool725* pool;
        p=(U8*)sub_0706d30(size+32,&pool);
        owner=pool;
    } else {
        Unk_BigMallocHeap* heap;
        switch (type) {
        case 0: case 999: heap=g_1623f98; break;
        case 5: case 6: heap=g_1623fa0; break;
        case 512: heap=g_1623fa8; break;
        default: return nullptr;
        }
        if (!heap) return nullptr;
        p=(U8*)sub_0c77cd0(heap,size+32,16,0);
        sub_0c78a00(heap);
        owner=heap;
    }
    if (!p) return nullptr;
    at725<U32>(p)=size;
    at725<U32>(p,4)=type;
    at725<void*>(p,8)=owner;
    at725<U32>(p,16)=0xadeadbee;
    return p+32;
}

// @func 0x0070dad0
void sub_070dad0(Arm725* m,I32 index,float inner,float outer,float a,float b,float c) {
    if (U32(index)>1) return;
    float* params=&at725<float>(m,0x1088+index*0xe0);
    params[0]=inner>0 ? (inner<180?inner:180) : 0;
    params[1]=outer>params[0] ? (outer<180?outer:180) : params[0];
    params[2]=clamp725(a);
    params[3]=clamp725(b);
    params[4]=clamp725(c);
}
static float distanceSquared725(const void* a,const void* b) {
    auto* x=(const float*)a;
    auto* y=(const float*)b;
    float d0=x[0]-y[0],d1=x[1]-y[1],d2=x[2]-y[2];
    return d0*d0+d1*d1+d2*d2;
}

// @func 0x0070dba0
const void* sub_070dba0(Arm725* m,const Unk_Vec4* pos) {
    I32 index=at725<I32>(m,0x1268);
    if (at725<U8>(m,0x1264)) {
        float nearest=__FLT_MAX__;
        for (I32 i=0;i<2;++i) {
            if (!at725<U8>(m,0x1260+i)) continue;
            float d=distanceSquared725(pos,(U8*)m+0x1000+i*0xe0);
            if (d<nearest) { index=i; nearest=d; }
        }
    }
    return (U8*)m+0xfc0+0xe0*int64_t(index);
}
static void wait725(Arm725* m,U32 offset) {
    auto*& job=at725<Unk_JobHandle*>(m,offset);
    if (job) {
        sub_0c6b090(job,0,0);
        job=nullptr;
    }
}

// @func 0x007113a0
void sub_07113a0(Arm725* m) {
    if (ready725(m)) {
        wait725(m,0x1be8);
        wait725(m,0x1be0);
        wait725(m,0x1bf0);
    }
}


// @func 0x00710f50
void sub_0710f50(Arm725* m) {
    bool mode=sub_0aebb60((Unk_RenderOptions*)g_181a770);
    at725<U8>(m,0x1262)=1;
    at725<U8>(m,0x1263)=mode;
    auto callback=at725<void(*)()>(m,32);
    if (callback) callback();
    sub_0711420(m);
    if (!at725<U8>(m,0x1c2a)) {
        sub_0712ae0(m);
        sub_07130d0(m);
        sub_0713290(m);
        sub_0713580(m);
    }
    auto* job=at725<Unk_JobHandle*>(m,0x1be8);
    __atomic_exchange_n(&at725<I64>(job,32),0,__ATOMIC_SEQ_CST);
    sub_0c6a820(job,0);
    sub_0d69590();
}
static void schedule725(Arm725* m,void(*fn)(Arm725*),U32 offset) {
    Unk_JobDesc desc;
    desc.field_00=(void(*)(U64))fn;
    desc.field_08=(U64)m;
    memset(desc.field_10,0,0x30);   // +0x10..+0x40: two 32-byte zero stores, field_38 included
    desc.field_38=16;
    sub_0c6ad30(&desc,1,&at725<Unk_JobHandle*>(m,offset),"",0,"",3,63);
}
static void warn725(const char* fmt,float value) {
    sub_0c85090(2,0xff0000ff);
    sub_0c84610(2);
    sub_0c84640(fmt,value);
}

// @func 0x00711000
void sub_0711000(Arm725* m) {
    if (!ready725(m)) return;
    RECON_ASSERT(!at725<void*>(m,0x1bf0),"m_pAudioRenderJobCounter == NULL",kArmFile,"RunMainJob",0x2508);
    RECON_ASSERT(!at725<void*>(m,0x1be0),"m_pAudioMainJobCounter == NULL",kArmFile,"RunMainJob",0x2509);
    RECON_ASSERT(!at725<void*>(m,0x1be8),"m_pAudioProbeCounter == NULL",kArmFile,"RunMainJob",0x250a);
    at725<bool>(m,0x1c2a)=at725<U8>(at725<void*>(&g_1524a70,32),23) || !at725<U32>(at725<void*>(&g_1524a70,24),100);
    at725<bool>(m,0x1c2b)=sub_0be1350(0);
    at725<Unk_JobHandle*>(m,0x1be8)=sub_0c6a5e0("",0,"",1);
    sub_0735570();
    I32 over=sub_0735980();
    if (over>0) {
        warn725("!!!!WARNING!!!!: Too many foreground objects and/or sounds; sound memory over by %5.2fMB!\n",over/1048576.f);
        warn725("       Tell the audio department immediately!\n",0);
        sub_0c85090(2,0xffffffff);
    }
    schedule725(m,AudioManagerMainJobUpdate,0x1be0);
}

// @func 0x00711220
void sub_0711220(Arm725* m) {
    if (!ready725(m)) return;
    RECON_ASSERT(!at725<void*>(m,0x1be0),"m_pAudioMainJobCounter == NULL",kArmFile,"RunRenderJob",0x254e);
    RECON_ASSERT(!at725<void*>(m,0x1be8),"m_pAudioProbeCounter == NULL",kArmFile,"RunRenderJob",0x254f);
    RECON_ASSERT(!at725<void*>(m,0x1bf0),"m_pAudioRenderJobCounter == NULL",kArmFile,"RunRenderJob",0x2550);
    schedule725(m,AudioManagerRenderJobUpdate,0x1bf0);
}

// @func 0x0070bb00
void sub_070bb00(Arm725* m,U32 mode) {
    if (!ready725(m)) return;
    flags725(m)=(flags725(m)&~0x6000)|0x2000;
    at725<U32>(m,0x14a0)=0;
    if (mode-1>=5 && mode!=8) return;
    for (I32 i=1;i<64;++i) if (i<50 || i>55) sub_0d0e580(i,0);
    sub_0d0e580(1,127);
    sub_0d0e580(2,127);
    memset((U8*)m+0x126c,1,4);
    float defaults[]={180,180,1,1,1};
    for (I32 i=0;i<3;++i) memcpy((U8*)m+0x1088+i*0xe0,defaults,sizeof(defaults));
}

// @func 0x0070bc10
void sub_070bc10(Arm725* m) {
    if (!ready725(m)) return;
    at725<U8>(m,0x1c1d)=0;
    for (auto* p=sub_0834370(g_164a780);p;p=sub_0835930(g_164a780,p))
        if (at725<U8>(p,0x89)&8) at725<U8>(m,0x1c1d)=1;
}
static U32 channels725(Arm725* m) {
    U32 n=at725<U8>(m,0x72);
    return n<2 ? 2 : n;
}

// @func 0x0070bcb0
U32 sub_070bcb0(Arm725* m,U32 mode) {
    bool surround=channels725(m)>2;
    if (mode-1<5) return mode==5 && !surround ? 4 : mode;
    return ((at725<U16>(m,0x70)&0x41)==0x40 ? 4 : 1)+surround;
}

// @func 0x0070bd00
U32 sub_070bd00(Arm725* m,U32 format,U32 mode) {
    auto n=channels725(m);
    if (format==1) return 1;
    if (format==2 || format==3)
        return n>=8 && format==3 ? 3 : n>=6 ? 2 : 1;
    if (mode==4 || mode==1) return 1;
    return n==8 ? 3 : n==6 ? 2 : 1;
}

// @func 0x0070c250
bool sub_070c250(Arm725* m,U32 mode) { return !mode || mode==sub_070bcb0(m,mode); }

// @func 0x0070c2b0
bool sub_070c2b0(Arm725* m,U32 format) { return !format || format==sub_070bd00(m,format,0); }

// @func 0x0070c310
U32 sub_070c310(Arm725* m,U32 mode,U32 format) {
    if (!ready725(m)) return 0;
    mode=sub_070bcb0(m,mode);
    return mode==4 ? 2 : mode==5 ? 3 : sub_070bd00(m,format,mode)!=1;
}

// @func 0x0070c3e0
void sub_070c3e0(Arm725* m,I32* low,I32* high,U32 index) {
    *low=*high=-1;
    if (!ready725(m)) return;
    U32 format=at725<U32>(m,0xa8);
    if (!format || format>3 || index>=format) return;
    *low=index==0 ? 15 : index==1 ? 60 : 120;
    *high=index==0 ? 90 : index==1 && format==3 ? 150 : 165;
}
static I32 limit725(I32 x,I32 low,I32 high) { return x<low ? low : x>high ? high : x; }

// @func 0x0070c470
void sub_070c470(Arm725* m,U32 index) {
    if (index>3 || !ready725(m)) return;
    auto* angles=&at725<I32>(m,0x1718);
    angles[0]=angles[7]=0;
    I32 angle=30;
    for (U32 i=0;i<3;++i) {
        I32 low,high;
        sub_070c3e0(m,&low,&high,i);
        I32 v=at725<I32>(m,0x16e8+12*index+i*4);
        if (v>=0 && low>=0) angle=limit725(v,low,high);
        angles[6-i]=angle;
        angles[1+i]=360-angle;
    }
}

// @func 0x0070be20
void sub_070be20(Arm725* m,U32 index,I32 a,I32 b,I32 c,U32 choice) {
    if (index>3 || !ready725(m)) return;
    switch (choice) {
    case 0:
        a=a>0 ? limit725(a,15,165) : 30;
        b=b>0 ? limit725(b,a+15,165) : -1;
        if (b>165) b=165;
        c=b>0 && c>0 ? limit725(c,b+15,165) : -1;
        if (c>165) c=165;
        break;
    case 1:
        b=a>0 && b>0 ? limit725(b,30,165) : -1;
        a=a<=0 ? 30 : limit725(a,15,b>0?b-15:165);
        c=b>0 && c>0 ? limit725(c,b+15,165) : -1;
        if (c>165) c=165;
        break;
    case 2:
        c=a>0 && b>0 && c>0 ? limit725(c,45,165) : -1;
        b=a>0 && b>0 ? limit725(b,30,c>0?c-15:165) : -1;
        a=a>0 ? limit725(a,15,b-15) : -1;
        if (a>b-15) a=b-15;
        if (a<0 && b<0) a=-1;
        break;
    }
    auto* angles=&at725<I32>(m,0x16e8+12*index);
    if (angles[0]!=a || angles[0]!=b || angles[0]!=c) {
        angles[0]=a;
        angles[1]=b;
        angles[2]=c;
        flags725(m)|=0x10000;
    }
}

// @func 0x0070c5d0
void sub_070c5d0(Arm725* m) {
    if (!ready725(m)) return;
    const U32 ids[]={0x52c1d8ad,0xa63c1686,0xe9873105,0x6ad4b560};
    U32 index=at725<U32>(m,0xa4)-2;
    at725<const void*>(m,0x1bc0)=sub_0bc4d50(index<4?ids[index]:0x3c8bc996,module725(),nullptr);
}

// @func 0x0071aee0
Mix725* sub_071aee0(Arm725* m,U32 id,bool create,float a,float b) {
    auto& map=at725<MixMap725>(m,0x1458);
    auto* n=map.Find(id).node;
    if (n!=map.EndNode()) return &n->value;
    if (!create || !map.m_pDeadList) return nullptr;
    Mix725 mix={a,{a,b,b,1,-1,1,1,1,1,1,-1}};
    return &sub_0726350(&map,id,&mix,0).node->value;
}

// @func 0x00723210
void sub_0723210(Arm725* m,U32,U32 type) {
    auto* full=sub_0bc4d50(0x2107ea53,module725(),nullptr);
    RECON_ASSERT(full,"pSfxInfoFullDefault != NULL",kArmFile,"AudioSymbolsCb",0x3957);
    switch (type) {
    case 0xee0bff2f: ++at725<U32>(m,0x48); break;
    case 0xf9e725b3: ++at725<U32>(m,0x4c); break;
    case 0x8a21e5fa: ++at725<U32>(m,0x58); break;
    case 0x9940c6c4: ++at725<U32>(m,0x5c); break;
    case 0x6d94d5d7: ++at725<U32>(m,0x60); break;
    case 0x8d9922b4: ++at725<U32>(m,0x64); break;
    case 0x3e914242: ++at725<U32>(m,0x68); break;
    }
}

// @func 0x00723110
void sub_0723110(void*,U32 id,U32 type,U64) { sub_0723210(&g_1622210,id,type); }

static void resetBus725(U8* row) {
    memset(row,0,0x98);
    row[0x90]=0xff;
    at725<float>(row,0x24)=1;
    at725<float>(row,0x28)=1000;
    at725<float>(row,0x2c)=20;
}

// @func 0x007211b0
void sub_07211b0(Arm725* m,const BusHandle725* handle) {
    if (!ready725(m) || !handle->id) return;
    U64 id=handle->id;
    for (U32 i=0;i<at725<U32>(m,0xf60);++i) {
        if (!occupied725(m,0x110,i)) continue;
        auto* row=(U8*)m+0x120+i*0x98;
        if (at725<U64>(row)!=id || at725<U32>(row,8)!=handle->serial) continue;
        sub_0d20df0(id);
        at725<U64>(m,0x110)&=~(1ull<<i);
        at725<U64>(m,0x118)&=~(1ull<<i);
        U32 sid=at725<U32>(row,16);
        auto* ref=sid ? sub_0bc4d50(sid,module725(),nullptr) : nullptr;
        if (ref) {
            at725<U64>(ref,0x40)=0;
            at725<U32>(ref,0x48)=0;
            at725<U64>(ref,0x50)=0;
        }
        resetBus725(row);
        if ((const void*)row!=handle) {
            at725<U64>(row)=handle->id;
            at725<U32>(row,8)=handle->serial;
        }
        sub_0d1fdf0(id,0);
        return;
    }
}
static float dbGain725(float db) {
    return db<=-120 ? 0 : powf(10.f,(db<0 ? db : 0)/20.f);
}

// @func 0x0070c690
void sub_070c690(Arm725* m) {
    if (!ready725(m)) return;
    for (U32 i=0;i<at725<U32>(m,0xf60);++i) {
        if (!occupied725(m,0x110,i)) continue;
        auto* row=(U8*)m+0x120+i*0x98;
        auto* ref=(const U32*)sub_0bc4d50(at725<U32>(row,20),module725(),nullptr);
        U64 id=at725<U64>(row);
        if (!ref) {
            BusHandle725 handle={id,at725<U32>(row,8)};
            sub_07211b0(m,&handle);
            continue;
        }
        if (!id) continue;
        sub_0d20df0(id);
        U32 config[]={2,ref[3],ref[6],ref[7],ref[8],ref[9],ref[10],ref[11],ref[12],
                      ref[14],ref[15],ref[4],ref[5],ref[13]};
        sub_0d17cb0(id,config);
        float db=at725<float>(row,0x30)=at725<float>(ref,0x40);
        float gain=dbGain725(db);
        U32 angle,width;
        if (at725<U32>(row,16)) {
            angle=U32(at725<float>(row,0x40))%360;
            width=U32(at725<float>(row,0x44));
            if (width>360) width=360;
            gain*=at725<float>(row,0x3c);
        } else {
            at725<float>(row,0x34)=at725<float>(row,0x38)=at725<float>(row,0x3c)=1;
            angle=at725<float>(row,0x40)=at725<float>(ref,0x44);
            width=at725<float>(row,0x44)=at725<float>(ref,0x48);
            memset(row+0x80,0,16);
        }
        sub_0d176c0(id,angle,width,ref[2],ref[19]|1,gain,0);
        sub_0d20d70(id,i);
    }
}


// @func 0x00707850
void sub_0707850(I32 key,U32 size,U32 offset,const U8* src,U32 len) {
    sub_0a42d70();
    auto* ctx=sub_0a42e90(key);
    U32 capacity=size;
    if (!offset && len>=4) {
        U32 magic=at725<U32>(src);
        if (magic==1 && size<32) capacity=32;
        bool lip=len>=16 && magic==0x5350494c;
        if (lip || (len+8>=32 && magic==0x54425553)) {
            if (!ctx) ctx=sub_0a42f10(key);
            if (ctx) {
                ctx->field_04=!lip;
                Unk_AllocContext context={39};
                auto* data=(U8*)sub_0c812c0(capacity,&context,16);
                if (data) {
                    at725<U8*>(ctx,8+16*!lip)=data;
                    at725<U32>(ctx,16+16*!lip)=capacity;
                    memcpy(data,src,len);
                    sub_07077e0(data,lip);
                }
            }
        }
    }
    if (ctx && U32(ctx->field_04)<=1) {
        auto* data=at725<U8*>(ctx,8+16*ctx->field_04);
        U32 allocated=at725<U32>(ctx,16+16*ctx->field_04);
        if (data && allocated && allocated==capacity && offset+len<=size) {
            if (offset) memcpy(data+offset,src,len);
            if (offset+len==size) {
                sub_0707820(data,!ctx->field_04);
                ctx->field_04=2;
            }
        }
    }
    sub_0a42da0();
}
static void freeHeap725(Unk_BigMallocHeap*& heap) {
    if (heap) {
        sub_0c77890(heap);
        sub_0c81050(heap);
        heap=nullptr;
    }
}
static void clearBusBits725(Arm725* m,U32 index) {
    at725<U64>(m,0x108)&=~(1ull<<index);
    at725<U64>(m,0x110)&=~(1ull<<index);
    at725<U64>(m,0x118)&=~(1ull<<index);
}

// @func 0x00707aa0
I32 sub_0707aa0(Arm725* m) {
    sub_0d80430(0);
    if (flags725(m)&16) sub_0d0fa60(-1,1);
    auto& count=at725<U32>(m,0xf60);
    if (at725<U8>(m,0x100)) {
        for (;;) {
            U64 changes=at725<U64>(m,0x108)^at725<U64>(m,0x110);
            if (!changes || U32(__builtin_ctzll(changes))>=count) break;
            sub_0c823f0(100);
        }
        sub_0707e30();
        for (U32 i=0;i<count;++i) {
            if (!occupied725(m,0x110,i)) continue;
            U64 id=at725<U64>(m,0x120+0x98*i);
            if (id) {
                sub_0d20df0(id);
                sub_0d1fdf0(id,1);
            }
            clearBusBits725(m,i);
        }
        sub_0707e80();
    }
    memset((U8*)m+0x120,0,0xe40);
    for (U32 i=0;i<count;++i) resetBus725((U8*)m+0x120+i*0x98);
    if (flags725(m)&32) { sub_0735560(); flags725(m)&=~32; }
    if (flags725(m)&64) { sub_0db04d0(); flags725(m)&=~64; }
    sub_0a43220();
    if (flags725(m)&16) { sub_0d0e000(); flags725(m)&=~16; }
    freeHeap725(g_1623fa8);
    freeHeap725(g_1623fa0);
    freeHeap725(g_1623f98);
    if (g_1623f90) { sub_0c81050(g_1623f90); g_1623f90=nullptr; }
    for (U32 off=0xb8;off<=0xc8;off+=8) {
        auto*& p=at725<void*>(m,off);
        if (p) { sub_0c81070(p); p=nullptr; }
    }
    sub_0736d50();
    sub_0a42cc0();
    if (at725<U8>(m,0x100)) {
        at725<U8>(m,0x100)=0;
        DestroyMutex(&at725<Unk_Mutex>(m,0xe0));
    }
    flags725(m)&=~1;
    return 0;
}
static void initMap725(Arm725* m,U32 off) {
    memset((U8*)m+off,0,16);
    at725<U32>(m,off+60)=0;
    at725<U8>(m,off+64)=0;
}

// @func 0x00707ed0
void sub_0707ed0(Arm725* m) {
    memset((U8*)m+8,0,32);
    at725<U32>(m,40)=24;
    at725<U32>(m,44)=5;
    flags725(m)&=~1;
    RECON_ASSERT(!(U64(m)&15),"IsPointerAligned(this, kAlign16)",".\\corelib/system/platform/mutex.h","Mutex",0x47);
    memset((U8*)m+0xe0,0,32);
    memset((U8*)m+0x108,0,24);
    for (U32 i=0;i<24;++i) {
        auto* row=(U8*)m+0x120+i*0x98;
        at725<U64>(row)=0;
        at725<U32>(row,8)=0;
        memset(row+0x80,0,16);
    }
    memset((U8*)m+0xf70,0,48);
    initMap725(m,0x1458);
    initMap725(m,0x14a8);
    initMap725(m,0x14f0);
    __atomic_exchange_n(&at725<U64>(m,0x1540),0,__ATOMIC_SEQ_CST);
    at725<U64>(m,0x1550)=0;
    initMap725(m,0x1560);
    __atomic_exchange_n(&at725<U64>(m,0x15b0),0,__ATOMIC_SEQ_CST);
    at725<U64>(m,0x15c0)=0;
    at725<U64>(m,0x16c0)=at725<U64>(m,0x16e0)=0;
    at725<U64>(m,0x1bc8)=0;
    at725<U32>(m,0x1bd0)=0;
    if (g_162a3f8) {
        RECON_ASSERTF(false,"0",kArmFile,"AudioManager",0x13d3,
                      "Error; attempt to construct multiple AudioManager singletons!\n");
    } else {
        g_162a3f8=1;
    }
    at725<U8>(m,0x1c28)=1;
}

// @func 0x0070a4b0
void sub_070a4b0(Arm725* m) {
    if (!g_1bcb400) return;
    I32 port=at725<I32>(g_1bcb400,0x78);
    U32 state[8];
    if (port<0 || sceAudioOutGetPortState(port,state)) return;
    bool changed=(at725<U32>(m,0x70)^state[0])&0xffffff;
    memcpy((U8*)m+0x70,state,sizeof(state));
    if (!changed || !ready725(m)) return;
    auto& format=at725<U32>(m,0x94);
    format=format-1<3 ? sub_070bd00(m,format,0) : 0;
    auto& mode=at725<U32>(m,0x90);
    mode=mode-1<5 ? sub_070bcb0(m,mode) : 0;
    if (at725<U32>(m,0xa0)!=2) at725<U32>(m,0xa0)=0;
}

// @func 0x007249f0
void sub_07249f0(Arm725* m,Sound725* p,const Unk_Vec4* pos) {
    p->flags|=0x40000;
    auto cb=at725<void(*)(const char*,const char*,const Unk_Vec4*)>(m,24);
    if (!cb || !p->params.m_88 || !at725<U32>(p,0xa8) || (mode725(p)&0x400)) return;
    auto* table=at725<void*>(&g_1524a70,0x48);
    auto** rows=at725<U8**>(table,0x50);
    const char* match=nullptr;
    for (U32 i=0;i<at725<U32>(table,0x48);++i) {
        const char* name=(char*)rows[i]+0x34;
        const char* hit=strstr(name,"sound");
        if (!hit) continue;
        if (!hit[5]) { match=name; break; }
        if (!match) match=name;
    }
    if (match) {
        Unk_Vec4 copy=*pos;
        cb(match,"",&copy);
    }
}

// @func 0x00726500
void sub_0726500() {
    g_1623e48=sub_0c685b0("falloff",0x811c9dc5);
    g_1623e4c=sub_0c685b0("focus",0x811c9dc5);
    g_1623e50=sub_0c685b0("indoor",0x811c9dc5);
    g_1623e54=sub_0c685b0("velocity",0x811c9dc5);
    for (U32 i=0;i<5;++i) {
        auto* group=g_1623e58+i*40;
        at725<U32>(group)=i ? 0xabaa7da9 : 0xecde75fa;
        for (U32 j=1;j<=9;++j) at725<float>(group,j*4)=1;
    }
    at725<U64>(g_1623f20)=at725<U64>(g_1623f50)=0x1000fa;
    memset(g_1623f20+8,0,20);
    memset(g_1623f50+8,0,20);
    at725<U64>(g_1623f20,32)=at725<U64>(g_1623f50,32)=0;
    sub_0707ed0(&g_1622210);
    __cxa_atexit((void(*)(void*))sub_0708340,&g_1622210,&g_1520448);
    sub_0935bc0((Unk_CastJob*)g_16243f0);
    __cxa_atexit((void(*)(void*))sub_0705d90,nullptr,&g_1520448);
    sub_0935bc0((Unk_CastJob*)g_16244c0);
    __cxa_atexit((void(*)(void*))sub_0705da0,nullptr,&g_1520448);
    sub_0002570(&g_1623f78,"BrbDriverPumpJob",BrbDriverPumpJob);
    sub_0002570(&g_16243b0,"AudioManagerMainJobUpdate",(void(*)(U64))AudioManagerMainJobUpdate);
    sub_0002570(&g_16243c8,"AudioManagerRenderJobUpdate",(void(*)(U64))AudioManagerRenderJobUpdate);
}


// @func 0x007213a0
BusHandle725* sub_07213a0(BusHandle725* result,Arm725* m,U32 key,bool start,U8 persistent,U32 owner,bool dry) {
    auto* ref=(const U32*)(ready725(m) && key ? sub_0bc4d50(key,module725(),nullptr) : nullptr);
    if (!ref) { *result={}; return result; }
    sub_0707e30();
    U64 available=~at725<U64>(m,0x108);
    U32 i=available ? __builtin_ctzll(available) : ~0u;
    if (i>=at725<U32>(m,0xf60)) {
        *result={};
        sub_0707e80();
        return result;
    }
    U64 mask=1ull<<i;
    at725<U64>(m,0x108)|=mask;
    at725<U64>(m,0x110)|=mask;
    sub_0707e80();
    U32 id=sub_0d1fdc0(0);
    if (!id) {
        sub_0707e60(&g_1622210);
        clearBusBits725(m,i);
        *result={};
        sub_0707e80();
        return result;
    }
    auto* row=(U8*)m+0x120+i*0x98;
    auto* info=sub_0bc4d50(owner,module725(),nullptr);
    if (info && (at725<U8>(info,56)&1)) at725<U64>(m,0x118)|=mask;
    U32 serial=(at725<U32>(m,0xf64)+1)&0x7fffffff;
    at725<U32>(m,0xf64)=serial;
    at725<U64>(row)=id;
    at725<U32>(row,8)=serial;
    at725<U32>(row,16)=owner;
    at725<U32>(row,20)=key;
    at725<const void*>(row,24)=ref;
    at725<U32>(row,0x30)=ref[16];
    at725<float>(row,0x20)=0;
    at725<float>(row,0x24)=1;
    at725<float>(row,0x28)=1000;
    at725<float>(row,0x2c)=20;
    at725<float>(row,0x34)=at725<float>(row,0x38)=at725<float>(row,0x3c)=1;
    at725<U32>(row,0x40)=ref[17];
    at725<U32>(row,0x44)=ref[18];
    memset(row+0x48,0,0x38);
    row[0x90]=i;
    row[0x91]=0;
    row[0x92]=(row[0x92]&0xfc)|persistent|(dry<<1);
    if (owner && (info=sub_0bc4d50(owner,module725(),nullptr))) {
        at725<U64>(info,64)=id;
        at725<U32>(info,72)=serial;
        at725<U8*>(info,80)=row;
        at725<float>(row,0x34)=at725<float>(row,0x38)=at725<float>(row,0x3c)=0;
    }
    memset(row+0x80,0,16);
    U32 config[]={2,ref[3],ref[6],ref[7],ref[8],ref[9],ref[10],ref[11],ref[12],
                  ref[14],ref[15],ref[4],ref[5],ref[13]};
    sub_0d17cb0(id,config);
    float gain=dbGain725(at725<float>(row,0x30))*at725<float>(row,0x3c);
    U32 angle=U32(at725<float>(row,0x40))%360;
    U32 width=U32(at725<float>(row,0x44));
    sub_0d176c0(id,angle,width<360?width:360,ref[2],ref[19]|1,gain,0);
    if (owner) {
        U8 params[16];
        memcpy(params,at725<U32>(m,0x165c)?(U8*)m+0x165c:row+32,16);
        sub_0d20e10(id,params);
    }
    if (flags725(m)&(persistent ? 0x1000 : 0x400)) sub_0d17910(id);
    if (start) sub_0d20d70(id,i);
    result->id=at725<U64>(row);
    result->serial=at725<U32>(row,8);
    return result;
}

// @func 0x0070b910
void sub_070b910(Arm725* m,U32,float) {
    if (!ready725(m)) return;
    for (U32 i=0;i<at725<U32>(m,0xf60);++i) {
        if (!occupied725(m,0x110,i)) continue;
        auto* row=(U8*)m+0x120+i*0x98;
        if (!(row[0x92]&1)) {
            BusHandle725 handle={at725<U64>(row),at725<U32>(row,8)};
            sub_07211b0(m,&handle);
        }
    }
    BusHandle725 result;
    sub_07213a0(&result,m,0xbd55bd4e,true,0,0,true);
    at725<U64>(m,0x1bc8)=result.id;
    at725<U32>(m,0x1bd0)=result.serial;
    if (result.id) at725<U8*>(m,0x1bd8)=sub_07239a0(m,0xbd55bd4e,0);
}

static float half725(const void* data,U32 off) {
    U32 bits=at725<U16>(data,off);
    U32 mag=bits&0x7fff;
    U32 value=mag ? (mag<<13)+0x38000000 : 0;
    if (mag>0x7bff) value|=0x7f800000;
    value|=(bits&0x8000)<<16;
    float f;
    memcpy(&f,&value,4);
    return f;
}

// @func 0x007062d0
bool sub_07062d0(Unk_SoundParams* p,const void* data,const void* full,const void* ref,bool named) {
    if (!p || !data) return false;
    if (!full) full=sub_0bc4d50(0x2107ea53,module725(),nullptr);
    if (!full) return false;
    memset(p,0,sizeof(*p));
    at725<void*>(p,0x88)=(U8*)p+0x98;
    at725<void*>(p,0x90)=(U8*)p+0xbc;
    if (named) {
        auto* name=at725<const char*>(full,24);
        if (name && *name) strncpy((char*)p,name,127);
        if (ref) at725<U32>(p,0x80)=at725<U32>(ref);
    }
    at725<U32>(p,0x9c)=at725<U32>(data);
    at725<U32>(p,0x98)=at725<U32>(data,4);
    at725<float>(p,0xbc)=dbGain725(half725(data,8));
    at725<float>(p,0x100)=half725(data,10);
    at725<float>(p,0x108)=half725(data,12);
    at725<float>(p,0x110)=half725(data,14);
    at725<float>(p,0x118)=half725(data,16);
    at725<float>(p,0xc4)=half725(data,18);
    at725<U8>(p,0xb0)=at725<U8>(data,20);
    at725<float>(p,0xf8)=at725<int8_t>(data,21);
    at725<float>(p,0x114)=half725(data,22);
    memcpy((U8*)p+0xa0,(const U8*)full+0x20,16);
    memcpy((U8*)p+0xb1,(const U8*)full+0x30,6);
    at725<U8>(p,0xb7)=at725<U8>(full,0x37);
    at725<float>(p,0xfc)=at725<int8_t>(full,0x36);
    at725<float>(p,0xb8)=half725(full,0x48);
    at725<float>(p,0xc0)=half725(full,0x38);
    at725<float>(p,0x104)=half725(full,0x3a);
    at725<float>(p,0x10c)=half725(full,0x3c);
    at725<float>(p,0x11c)=half725(full,0x3e);
    for (U32 i=0;i<4;++i) at725<float>(p,0x120+4*i)=half725(full,0x40+2*i);
    at725<float>(p,0x130)=half725(full,0x4a);
    for (U32 i=0;i<12;++i) {
        float v=half725(full,0x4c+2*i);
        at725<float>(p,0xc8+4*i)=i==6 || i==7 ? dbGain725(v) : v;
    }
    return true;
}
static void applySpeaker725(Arm725* m,U32 index,U32 channel) {
    auto* p=(U8*)m+0x166c+index*16;
    sub_0d2aca0(index-1,channel,at725<U32>(p),at725<float>(p,4),at725<float>(p,8),at725<float>(p,12));
}

// @func 0x0070c940
void sub_070c940(Arm725* m) {
    if (!ready725(m)) return;
    flags725(m)&=~0x8000;
    U32 profile=at725<U32>(m,0xb0);
    bool compressed=at725<U32>(m,0xac)==3;
    for (U32 i=0;i<4;++i) {
        auto* data=g_1629fa8+0xbc+0x50*i;
        auto* v=(float*)data;
        sub_0d2c160(i,0,compressed);
        sub_0d2af50(i,data[0],data[56],1,v[1]);
        sub_0d2b130(i,v[2],v[3],v[4],v[5],v[6],v[7]);
        sub_0d2b6e0(i,v[8],v[9],v[10],v[11],v[12],v[13]);
        sub_0d2be20(i,data[58]);
        sub_0d2bfc0(i,v[15],v[16]);
        sub_0d2ab10(i,v[17]);
        U32 type=data[57]-1;
        sub_0d2a220(i,type<3 ? type : 0);
        for (U32 j=0;j<4;++j) applySpeaker725(m,i+1,j);
        at725<U64>(m,0x16c0)&=~(2ull<<i);
        sub_0d2ab10(i,at725<float>(m,0x16cc+4*i));
        if (i<3) sub_0d2a950(i,v[18],v[19]);
        else sub_0d2a3d0(i,at725<U32>(m,0xb4)==1 ? 0x10000 : ~0u);
        at725<U64>(m,0x16e0)&=~(2ull<<i);
    }
    auto* info=g_1629fa8+0x428;
    auto* fx=(float*)info;
    sub_0d2e110(0x10000,info[0],info[1],fx[4],fx[1],fx[2],fx[3]);
    if (profile>5) profile=4;
    if (profile<=1) {
        sub_0d2d080(0,0,0);
        sub_0d2d810(1,1);
        sub_0d2d910(-0.f,-.4f,0);
        sub_0d2da20(-0.f,-.4f,0);
        sub_0d2dc20(0);
        sub_0d2cb70(1);
        sub_0d2de00(1,1);
        return;
    }
    auto* data=g_1629fa8+0x1fc+(profile-2)*0x6c;
    auto* v=(float*)data;
    sub_0d2d080(data[0],1,v[1]);
    sub_0d2d1a0(v[2],v[3],v[4],v[5],v[6],v[7]);
    sub_0d2d2e0(v[8],v[9],v[10],v[11],v[12],v[13]);
    sub_0d2d810(data[56],data[57]);
    sub_0d2d910(v[15],v[16],v[17]);
    sub_0d2da20(v[15],v[16],v[17]);
    sub_0d2dc20(data[84]);
    sub_0d2dd10(v[22],v[23]);
    sub_0d2cb70(v[24]);
    sub_0d2de00(v[25],v[26]);
}

// @func 0x0070b2f0
void sub_070b2f0(Arm725* m,bool force) {
    if (!ready725(m)) return;
    auto* request=&at725<U32>(m,0x90);
    auto* current=&at725<U32>(m,0xa4);
    U32 mode=sub_070bcb0(m,request[0]);
    U32 format=sub_070bd00(m,request[1],mode);
    U32 mix=request[2]-1<3 ? request[2] : channels725(m)<3 ? 3 : 1;
    const U32 profiles[]={4,4,3,1,2,2};
    U32 profile=request[3]-1<5 ? request[3] : profiles[mode];
    U32 output=request[4]-1<2 ? request[4] : ((at725<U8>(m,0x70)&64) || mode>=4 ? 2 : 1);
    bool changeMode=force || mode!=current[0];
    bool changeFormat=force || format!=current[1];
    bool changeMix=force || mix!=current[2];
    bool changeProfile=force || profile!=current[3] || output!=current[4];
    U32 oldLayout=sub_070c450(m,current[0],current[1]);
    current[0]=mode;
    current[1]=format;
    current[2]=mix;
    current[3]=profile;
    current[4]=output;
    U32 layout=sub_070c450(m,mode,format);
    if (changeMode || changeFormat || layout!=oldLayout || (flags725(m)&0x10000)) {
        flags725(m)&=~0x10000;
        sub_070c470(m,sub_070c310(m,mode,format));
        sub_0d0ddd0(layout,(U8*)m+0x1718);
    }
    if (changeMode) {
        sub_070c5d0(m);
        flags725(m)|=0x2000;
    }
    if (changeMode || changeFormat) sub_070c690(m);
    if (changeMix) sub_0d0fda0(current[2]==2 ? 0 : 0xffff3fc3);
    if (changeMix || changeProfile || (flags725(m)&0x8000)) sub_070c940(m);
    if (ready725(m)) sub_0d0e580(50,(int8_t)current[0]);
    if (ready725(m)) sub_0d0e580(51,(at725<U8>(m,0x70)&64) || (mode|1)==5);
    if (ready725(m)) sub_0d0e580(52,current[1]==2 ? 6 : current[1]==3 ? 8 : 2);
    if (ready725(m)) sub_0d0e580(53,(int8_t)current[2]);
    if (ready725(m)) sub_0d0e580(54,(int8_t)current[3]);
    if (ready725(m)) sub_0d0e580(55,current[4]==1);
    flags725(m)&=~0x20000;
}

static void finite725(Unk_Vec4* v,float x=0,float y=0,float z=0,float w=0) {
    auto* f=(float*)v;
    for (U32 i=0;i<3;++i)
        if (!__builtin_isfinite(f[i])) {
            f[0]=x; f[1]=y; f[2]=z; f[3]=w;
            return;
        }
}
static float lerp725(float a,float b,float t) { return a+(b-a)*t; }
static bool outdoor725(Arm725* m,const void* region) {
    return region && (at725<U8>(region,56)&1) && !at725<U8>(m,0x1bfd);
}

// @func 0x0070d540
void sub_070d540(Arm725* m,U32 index,Unk_Vec4* origin,Unk_Vec4* velocity,Unk_Vec4* pos,
                       Unk_Vec4* motion,Unk_Vec4* right,Unk_Vec4* up,Unk_Vec4* front,bool adjust,bool alt) {
    if (index>1) return;
    finite725(origin);
    finite725(velocity);
    finite725(pos);
    finite725(motion);
    finite725(right,-1);
    finite725(up,0,1,0,1);
    finite725(front,0,0,-1);
    auto* listener=(U8*)m+0xfc0+0xe0*(I64)(I32)index;
    Unk_Vec4 adjusted=*pos;
    if (adjust) {
        float d2=distanceSquared725(origin,pos);
        float distance=d2>=__FLT_MIN__ ? sqrtf(d2) : 0;
        float limit=at725<float>(g_1629fa8,0x424);
        if (distance<limit) {
            float dir[]={at725<float>(front),0,at725<float>(front,8),at725<float>(front,12)};
            float length=dir[0]*dir[0]+dir[2]*dir[2];
            if (length>1e-30f) {
                float inv=1/sqrtf(length);
                for (auto& f:dir) f*=inv;
            } else { dir[0]=0; dir[2]=-1; dir[3]=0; }
            float radius=at725<float>(g_1629fa8,40);
            float offset=at725<float>(g_1629fa8,0x420);
            float scale=radius<limit ? clamp725(1-(distance-radius)/(limit-radius)) : 1;
            float back=radius>distance ? radius-distance : 0;
            for (int i=0;i<4;++i)
                ((float*)&adjusted)[i]+=scale*(offset*((float*)right)[i]-dir[i]*back);
        }
    }
    at725<Unk_Vec4>(listener,0x20)=*origin;
    at725<Unk_Vec4>(listener,0x30)=*velocity;
    at725<Unk_Vec4>(listener,0x40)=*pos;
    at725<Unk_Vec4>(listener,0x50)=adjusted;
    at725<Unk_Vec4>(listener,0x60)=*motion;
    at725<Unk_Vec4>(listener,0x70)=*right;
    at725<Unk_Vec4>(listener,0x80)=*up;
    at725<Unk_Vec4>(listener,0x90)=*front;
    U8& flags=listener[0xac];
    flags=(flags&0xcf)|(adjust<<4)|(alt<<5);
    sub_0736b40(index,(const float*)origin);
    void *a=nullptr,*b=nullptr,*area=nullptr;
    float distance=0,blend=0;
    I32 type=0;
    bool portal=false;
    sub_07ffe00(g_1647396,pos,&a,&b,&area,&distance,&blend,&type,&portal);
    U32 idA=at725<U32>(listener,0xa0)=a ? at725<U32>(a) : 0;
    U32 idB=at725<U32>(listener,0xa4)=b ? at725<U32>(b) : 0;
    flags=(flags&0xf3)|(outdoor725(m,a)<<2)|(outdoor725(m,b)<<3);
    at725<U32>(listener,0xa8)=area ? at725<U32>(area,8) : 0;
    if (idA==idB) {
        at725<U32>(listener,0xa4)=0;
        b=nullptr;
        distance=blend=0;
    }
    at725<float>(listener,8)=distance;
    at725<float>(listener,12)=blend;
    float gain=a ? at725<float>(a,40) : 0;
    float outside=!!(flags&4);
    if (portal) {
        gain=gain*(1-blend)+(b ? at725<float>(b,40) : 0)*blend;
        outside=outside*(1-blend)+!!(flags&8)*blend;
    }
    at725<float>(listener,4)=gain;
    at725<float>(listener,16)=outside;
    flags=(flags&0xfc)|portal|((portal && type==3)<<1);
}

// @func 0x00710770
void sub_0710770(Arm725* m) {
    bool multiple=at725<bool>(m,0x1264);
    for (U32 i=0;i<2;++i) {
        if (!at725<U8>(m,0x1260+i)) continue;
        for (auto* p=at725<U8*>(m,0x1070+i*0xe0);p;p=at725<U8*>(p,0xd0)) {
            auto* region=at725<Unk_Region*>(p,0xc8);
            if (!region) continue;
            sub_0807480(region);
            char label[128]={},door[128]={},text[512];
            if (multiple) snprintf(label,sizeof(label),"listener %d:\n",i);
            if (at725<U16>(region,14)&16) {
                auto* obj=sub_0806780(region);
                float open=obj ? call725<float>(obj,0x668) : 0;
                snprintf(door,sizeof(door)," door: %s\n open: %7.2f\n",obj?"":"<null>",open);
            }
            auto* v=(float*)p;
            snprintf(text,sizeof(text),"%s\n%s%s   env-: %s\n   env+: %s\n  blend: %7.2f\n   lerp: %7.2f\n"
                     "  dist-: %7.2f\n   pan-: %7.2f\n  gain-: %7.2f\n   wet-: %7.2f\nweight-: %9.4f\n"
                     "  dist+: %7.2f\n   pan+: %7.2f\n  gain+: %7.2f\n   wet+: %7.2f\nweight+: %9.4f\n",
                     at725<const char*>(region),label,door,"","",v[49],v[48],v[12],v[13],v[14],v[15],v[19],
                     v[36],v[37],v[38],v[39],v[43]);
        }
    }
}

// @func 0x00710a40
void* sub_0710a40(Arm725* m,const void* a,const void* b,I32 index) {
    if (index>3 || !ready725(m)) return nullptr;
    Pair725 key={a?at725<U32>(a):0,b?at725<U32>(b):0};
    if (key.a==key.b) return nullptr;
    bool openA=(!a || (at725<U8>(a,56)&1)) && !at725<U8>(m,0x1bfd);
    bool openB=(!b || (at725<U8>(b,56)&1)) && !at725<U8>(m,0x1bfd);
    auto& pairs=at725<Pairs725>(m,0x14a8);
    auto* direct=pairs.Find(key).node;
    if (direct!=pairs.EndNode() && direct->value) return at725<void*>((void*)direct->value,16);
    if (openA && openB) return nullptr;
    if (openA) key.a=0x42d1342d;
    if (openB) key.b=0x42d1342d;
    auto& channels=at725<Channels725>(m,0x14f0);
    auto* n=channels.Find(key).node;
    float t;
    if (n!=channels.EndNode()) {
        auto* p=at725<void*>(&n->value);
        auto* q=at725<void*>(&n->value,8);
        float x=p ? at725<float>(p,88) : 0;
        float y=q ? at725<float>(q,88) : 0;
        t=x>y?x:y;
    } else if (openA || openB) {
        auto* other=openA?b:a;
        t=other?at725<float>(other,88):0;
    } else t=(a && at725<float>(a,88)>0) || (b && at725<float>(b,88)>0) ? 1 : 0;
    if (!(t>0)) return nullptr;
    auto* out=g_1623e58+(index+1)*40;
    at725<U32>(out)=0xabaa7da9;
    for (U32 i=0;i<9;++i)
        at725<float>(out,4+4*i)=(1-t)*at725<float>(g_1629fa8,0x3b0+4*i)+t*at725<float>(g_1629fa8,0x3d8+4*i);
    return out;
}
static float constrain725(float value,float lo,float hi) { return value>lo ? (value<hi ? value : hi) : lo; }

// @func 0x00710d90
void sub_0710d90(void* out,float a,float b) {
    auto* p=(float*)out;
    p[1]=1;
    if (a>=.99f && b>=.99f) {
        at725<U32>(out)=0;
        p[2]=1000;
        p[3]=20;
        return;
    }
    at725<U32>(out)=4;
    auto* v=g_1520504;
    float x=constrain725(20*_FLog(a,1),v[7],v[8]);
    float y=constrain725(20*_FLog(b,1),v[7],v[8]);
    float factor=y>-3 ? lerp725(v[0],v[1],y/-3) : v[2];
    float low=v[6]*exp2f((-3-x)/(x>-3 ? v[4] : v[5]));
    float high=v[3]*exp2f((-3-y)/-factor);
    p[3]=constrain725(_FLog(high/low,0)*1.442695f,.05f,14.550747f);
    p[2]=low*exp2f(p[3]*.5f);
}

static Unk_CastJob* cast725(U32 phase,U32 job) {
    return (Unk_CastJob*)((phase ? g_1512f28 : g_1512f20)+job*0xd0);
}
static Probe725* probes725(U32 phase) { return phase?g_1627290:g_1624590; }
static void clearProbes725(U32 phase) {
    g_1629fa0[phase]=g_1629f98[phase]=g_1629f90[phase]=0;
}
static void resetProbe725(Sound725* p) {
    at725<U8>(p,0x280)|=3;
    at725<float>(p,0x284)=-1;
    for (U32 i=0;i<8;++i) at725<Unk_Vec4>(p,0x2b0+i*16).m=_mm_set1_ps(__FLT_MAX__);
}
static bool unset725(__m128 v) {
    return (_mm_movemask_ps(_mm_cmpeq_ps(v,_mm_set1_ps(__FLT_MAX__)))&7)==7;
}
static void attachProbe725(U32 phase,U32 id,U8 type,U8 sample,Unk_Vec4& from,Unk_Vec4& to,void* filter) {
    I32 j=g_1629f98[phase];
    I32 ray=g_1629f90[phase+j]++;
    probes725(phase)[g_1629fa0[phase]++]={id,type,sample,U8(j),0,ray};
    g_1629f98[phase]=j+1>0 ? 0 : j+1;
    finite725(&from);
    finite725(&to);
    auto* job=cast725(phase,j);
    sub_0935fd0(job,ray,&from,&to);
    sub_0936570(job,ray,filter);
}
static __m128 cross725(__m128 a,__m128 b) {
    return _mm_permute_ps(a*_mm_permute_ps(b,9)-_mm_permute_ps(a,9)*b,9);
}
static __m128 normalized725(__m128 v) {
    auto len=UnkV_Dot3(v,v);
    return _mm_and_ps(v*UnkV_RsqrtNR(len),_mm_cmpgt_ps(len,_mm_set1_ps(1e-30f)));
}
static void markOwner725(Sound725* p) {
    Unk_ProcessFromHandle(at725<Unk_ProcessHandleRec*>(p,0x160),at725<U32>(p,0x168));
}

// @func 0x00725050
void sub_0725050(Arm725* m,Sound725* p,U32 flags,void* filter) {
    Unk_Vec4 source=at725<Unk_Vec4>(p,0x180);
    const auto* listener=(const U8*)((flags&4)?sub_070db80(m):sub_070dba0(m,&source));
    at725<U8>(p,0x283)=(listener-(U8*)m-0xfc0)/0xe0;
    auto delta=source.m-at725<Unk_Vec4>(listener,0x40).m;
    auto distance=UnkV_SafeSqrt(UnkV_Dot3(delta,delta));
    auto radius=_mm_min_ps(distance,_mm_set1_ps(at725<float>(p->params.m_90,16)*1.33333337f))*_mm_set1_ps(.5f);
    markOwner725(p);
    if (g_1629fa0[0]+4>960) { resetProbe725(p); return; }
    auto abs=_mm_blend_ps(UnkV_Abs(delta),_mm_setzero_ps(),8);
    auto axis=_mm_and_ps(_mm_cmple_ps(abs,_mm_permute_ps(abs,0xc9)),_mm_cmplt_ps(abs,_mm_permute_ps(abs,0xd2)));
    if (!_mm_movemask_ps(axis)) axis=_mm_castsi128_ps(_mm_set_epi32(0,0,0,-1));
    auto side=normalized725(cross725(delta,_mm_and_ps(axis,_mm_set1_ps(1))));
    auto vertical=normalized725(cross725(delta,side));
    auto center=source.m-normalized725(delta)*radius;
    auto& cursor=at725<U8>(p,0x282);
    for (U8 i=0;i<4;++i) {
        Unk_Vec4 target=center;
        if (_mm_cvtss_f32(radius)>0) {
            U32 j=cursor&127;
            auto r=UnkV_SafeSqrt(_mm_set1_ps(g_1623fb0[j]))*radius;
            float theta=6.28318548f*g_16241b0[j];
            target.m+=r*_mm_set1_ps(_FSin(theta,1,0))*side+r*_mm_set1_ps(_FSin(theta,0,0))*vertical;
        }
        ++cursor;
        attachProbe725(0,p->id,1,i,source,target,filter);
    }
}

// @func 0x00725830
void sub_0725830(Arm725* m,Sound725* p,U32 flags,void* filter) {
    Unk_Vec4 source=at725<Unk_Vec4>(p,0x180);
    Unk_Vec4 from=at725<Unk_Vec4>(m,0x1000+0xe0*at725<int8_t>(p,0x283));
    auto delta=source.m-from.m;
    markOwner725(p);
    finite725(&from);
    if (!(flags&32) && (at725<U8>(p,0x280)&2)) return;
    U32 samples=(flags&32) ? 0 : 4;
    if (g_1629fa0[1]+samples+1>960) { resetProbe725(p); return; }
    if (_mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(delta,delta)))<.01f) {
        at725<float>(p,0x284)=-1;
        at725<U8>(p,0x280)|=1;
    } else attachProbe725(1,p->id,0,0,from,source,filter);
    for (U32 i=0;i<samples;++i) {
        Unk_Vec4 target=at725<Unk_Vec4>(p,0x2b0+i*16);
        if (unset725(target.m)) at725<Unk_Vec4>(p,0x2f0+i*16).m=_mm_set1_ps(__FLT_MAX__);
        else attachProbe725(1,p->id,1,i,from,target,filter);
    }
}
static U32 activeCount725(Arm725* m) {
    U32 count=0;
    for (U32 i=0;i<6;++i) count+=__builtin_popcountll(at725<U64>(m,0xf70+i*8));
    return count;
}
static void* filter725(Sound725* p,U32 flags) {
    auto* filter=flags&0x800000 ? g_1623f50 : g_1623f20;
    memcpy(filter+16,(U8*)p+0x160,12);
    return filter;
}
static void kick725(U32 phase,ICollCastJob* job) {
    if (g_1629f90[phase]>0) job->vf_18("",0,"",g_1629f90[phase]);
    else job->vf_20();
}

// @func 0x00712ae0
void sub_0712ae0(Arm725* m) {
    clearProbes725(0);
    bool disabled=at725<U8>(m,0x1bf8);
    auto* job=(ICollCastJob*)g_16243f0;
    if (!disabled) job->Open(5*activeCount725(m),1,0x21,2,nullptr,0);
    for (U32 i=0;i<384;++i) {
        if (!occupied725(m,0xf70,i)) continue;
        auto* p=slots725(m)+i;
        U32 flags=p->params.m_88 ? mode725(p) : p->local;
        if (!disabled && (flags&0x68)) continue;
        at725<U16>(p,0x280)&=~3;
        if (!sub_0705cc0(p) || (flags&1)) continue;
        if (disabled || (flags&4)) resetProbe725(p);
        else if (!unset725(at725<Unk_Vec4>(p,0x180).m)) sub_0725050(m,p,flags,filter725(p,flags));
    }
    if (!disabled) kick725(0,job);
}

// @func 0x00713290
void sub_0713290(Arm725* m) {
    clearProbes725(1);
    if (at725<U8>(m,0x1bf8)) return;
    auto* job=(ICollCastJob*)g_16244c0;
    job->Open(5*activeCount725(m),1,0x2021,2,nullptr,0);
    for (U32 i=0;i<384;++i) {
        if (!occupied725(m,0xf70,i)) continue;
        auto* p=slots725(m)+i;
        if (!sub_0705cc0(p)) continue;
        U32 flags=mode725(p);
        if ((flags&0x4d) || ((flags&32) && (at725<U8>(p,0x280)&1))) continue;
        sub_0725830(m,p,flags,filter725(p,flags));
    }
    kick725(1,job);
}
static void probeHistory725(Sound725* p,bool clear) {
    auto* mask=&at725<U64>(p,0x290);
    mask[1]=(mask[1]<<1)|(mask[0]>>63);
    mask[0]=(mask[0]<<1)|1;
    mask[3]=(mask[3]<<1)|(mask[2]>>63);
    mask[2]=(mask[2]<<1)|clear;
    U32 count=__builtin_popcountll(mask[0])+__builtin_popcountll(mask[1]);
    U32 passed=__builtin_popcountll(mask[0]&mask[2])+__builtin_popcountll(mask[1]&mask[3]);
    float ratio=float(passed)/count;
    float recent=float(__builtin_popcountll(mask[2]&0xffffff))/__builtin_popcountll(mask[0]&0xffffff);
    float rate=.425f;
    if (__builtin_fabsf(recent-ratio)>=.5f) {
        rate=.6f;
        ratio=recent;
        mask[0]&=0xffffff;
        mask[1]=0;
    }
    auto& gain=at725<float>(p,0x288);
    float diff=__builtin_fabsf(ratio-gain);
    if (rate<diff) rate=diff;
    rate*=rate;
    gain=gain*(1-rate)+ratio*rate;
    at725<U8>(p,0x280)|=2;
}
// Q14: phase is a template parameter so that each caller keeps its own inlined copy with the
// phase folded in, as the original has (0x7130d0, 437 bytes; 0x713580, 933 bytes).
template<U32 phase> static void finishProbes725(Arm725* m) {
    auto* group=phase?g_16244c0:g_16243f0;
    if (sub_0935fa0((Unk_CastJob*)group)) {
        auto* base=(ICollCastJob*)group;
        base->sub_0927f80();
        for (I32 i=0;i<g_1629fa0[phase];++i) {
            auto probe=probes725(phase)[i];
            U16 slot=probe.id;
            if (!probe.id || slot>=384) continue;
            auto* p=slots725(m)+slot;
            if (p->id!=probe.id) continue;
            auto* job=cast725(phase,probe.job);
            auto count=sub_09367e0(job,probe.ray);
            if (probe.type==1) {
                Unk_Vec4 point=count ? sub_0936a50(job,probe.ray,0) : sub_09366d0(job,probe.ray);
                if (phase) {
                    at725<Unk_Vec4>(p,0x2f0+16*probe.sample)=point;
                    probeHistory725(p,!count);
                } else {
                    auto origin=at725<Unk_Vec4>(p,0x180).m;
                    at725<Unk_Vec4>(p,0x2b0+16*probe.sample).m=origin+(point.m-origin)*_mm_set1_ps(.75f);
                }
            } else if (phase && !probe.type) {
                at725<float>(p,0x284)=_mm_cvtss_f32(sub_0936870(job,probe.ray,0).m);
                at725<U8>(p,0x280)|=1;
            }
        }
        if (sub_0935fa0((Unk_CastJob*)group)) base->vf_20();
    }
    clearProbes725(phase);
}

// @func 0x007130d0
void sub_07130d0(Arm725* m) { finishProbes725<0>(m); }

// @func 0x00713580
void sub_0713580(Arm725* m) { finishProbes725<1>(m); }

static Regions725 regions725(const Unk_Vec4* position) {
    Regions725 r={};
    sub_07ffe00(g_1647396,position,&r.first,&r.second,&r.area,&r.distance,&r.blend,&r.type,&r.portal);
    r.a=r.first?at725<U32>(r.first):0;
    r.b=r.second?at725<U32>(r.second):0;
    if (r.a==r.b) {
        r.b=0;
        r.second=nullptr;
        r.distance=r.blend=0;
    }
    return r;
}
static void alignRegions725(const Regions725& src,Regions725& dst) {
    if (dst.a==dst.b) return;
    if ((!src.a && !dst.a && src.b!=dst.b) || (src.a!=dst.a && !src.b && !dst.b) ||
        (src.a && src.a==dst.b) || (src.b && src.b==dst.a)) {
        auto* p=dst.first; dst.first=dst.second; dst.second=p;
        U32 id=dst.a; dst.a=dst.b; dst.b=id;
        dst.blend=1-dst.blend;
        dst.distance=1-dst.distance;
    }
}
static const float* coupling725(Arm725* m,const void* a,const void* b,U32 i) {
    auto* p=sub_0710a40(m,a,b,i);
    return (const float*)(p?p:g_1623e58);
}
static float bilinear725(const float** u,U32 i,float x,float y) {
    return lerp725(lerp725(u[0][i],u[1][i],x),lerp725(u[2][i],u[3][i],x),y);
}

// @func 0x007232f0
float sub_07232f0(Arm725* m,float* a,float* b,Unk_Vec4 origin,const Unk_Vec4& pos) {
    auto& lock=at725<I64>(m,0x1540);
    Unk_SpinLockAcquire(&lock);
    auto src=regions725(&origin);
    auto dst=regions725(&pos);
    alignRegions725(src,dst);
    float result;
    if ((src.a && dst.a && src.a!=dst.a) || (src.b && dst.b && src.b!=dst.b)) {
        const float* levels[]={coupling725(m,dst.first,src.first,0),coupling725(m,dst.second,src.first,1),
                               coupling725(m,dst.first,src.second,2),coupling725(m,dst.second,src.second,3)};
        *a=bilinear725(levels,4,dst.blend,src.blend);
        *b=bilinear725(levels,7,dst.blend,src.blend);
        result=src.a!=dst.a ? 3 : (dst.b?dst.blend:0)+(src.b?src.blend:0);
    } else {
        if (src.a) { dst.first=src.first; dst.a=src.a; }
        if (!dst.b) { dst.second=src.second; dst.b=src.b; }
        auto* levels=coupling725(m,dst.first,dst.second,0);
        float blend=__builtin_fabsf(dst.blend-src.blend);
        if ((src.portal && src.type==3) || (dst.portal && dst.type==3)) blend=2*(blend-.5f);
        blend=clamp725(blend);
        *a=lerp725(at725<float>(g_1623e58,16),levels[4],blend);
        *b=lerp725(at725<float>(g_1623e58,28),levels[7],blend);
        result=0;
        if (dst.b) {
            Pair725 key={dst.a,dst.b};
            if (!at725<U8>(m,0x1bfd)) {
                if (!dst.first || (at725<U8>(dst.first,56)&1)) key.a=0x42d1342d;
                if (!dst.second || (at725<U8>(dst.second,56)&1)) key.b=0x42d1342d;
            }
            auto& map=at725<Channels725>(m,0x14f0);
            result=map.Find(key).node==map.EndNode() ? 3 : blend;
        }
    }
    Unk_SpinLockRelease(&lock);
    return result;
}
static U8* regionBus725(U32 id) {
    auto* ref=sub_0bc4d50(id,module725(),nullptr);
    return ref ? at725<U8*>(ref,80) : nullptr;
}
static I32 busIndex725(const U8* row) { return row ? at725<int8_t>(row,0x90) : 23; }

// @func 0x00724ae0
void sub_0724ae0(Arm725* m,void* out,Sound725* p,U32 flags,float* maximum,
                       float distance,float gain,float scale,float volume,float mix) {
    if (!ready725(m)) return;
    p->flags&=~0x1000ull;
    *maximum=0;
    auto* config=p->params.m_88;
    auto* params=p->params.m_90;
    U32 id=config[3];
    U8 type=at725<U8>(config,27);
    U8* a=id ? sub_07239a0(m,id,0) : regionBus725(at725<U32>(p,0x238));
    U8* b=id ? nullptr : regionBus725(at725<U32>(p,0x23c));
    I32 first=busIndex725(a),second=busIndex725(b);
    U8 oldA=at725<U8>(p,0x1ec),oldB=at725<U8>(p,0x1ed);
    float blend=clamp725(at725<float>(p,0x244));
    if ((first!=oldA && first==oldB && first!=23) || (second!=oldB && second==oldA && second!=23)) {
        U8* tmp=a; a=b; b=tmp;
        blend=1-blend;
    }
    U8* extra=nullptr;
    auto count=at725<I32>(m,0xf60);
    if (type==2 && at725<U8>(m,0x1bfc) && !(flags&0x10000000)) {
        auto* row=at725<U8*>(m,0x1bd8);
        I32 index=(I64(row)-I64(m)-0x120)/0x98;
        if (index>=0 && index<count && occupied725(m,0x110,index)) extra=row;
    }
    for (U32 i=0;i<3;++i) {
        auto* row=i==0 ? a : i==1 ? b : extra;
        float value=0;
        I32 index=23;
        if (row && at725<int8_t>(row,0x91)>=2 && busIndex725(row)>=0 && busIndex725(row)<count) {
            index=busIndex725(row);
            float wet=at725<float>(params,8);
            value=lerp725(flags&0x10000 ? 1 : wet,flags&0x8000 ? 1 : wet,mix);
            float radius=at725<float>(params,0x74)*at725<float>(params,0x4c);
            if (radius>distance && radius>0) {
                float near=lerp725(flags&0x4000 ? 1 : at725<float>(g_1629fa8,56),
                                   flags&0x2000 ? 1 : at725<float>(g_1629fa8,52),mix);
                value*=lerp725(near,1,distance/radius);
            }
            float weight=i==0 ? 1-blend : blend;
            if (i==2) weight=(1-at725<float>(p,0x288))*lerp725(at725<float>(g_1629fa8,100),
                                    at725<float>(g_1629fa8,104),g_15666dc);
            value=clamp725(value*gain*weight*scale*volume);
            if (i<2 && at725<float>(row,52)>*maximum) *maximum=at725<float>(row,52);
        }
        if (!(flags&0x4000000) && type!=1) value*=at725<float>(m,flags&0x8000000?0x13c4:0x13c0);
        at725<float>(p,0x1e0+i*4)=value;
        auto& current=at725<U8>(p,0x1ec+i);
        at725<float>(out,0x54+i*4)=!at725<U8>(m,0x1bfb) && !(p->flags&0x80000) && current==index ? value : 0;
        at725<U32>(out,0x60+i*4)=index;
        current=index;
        if (value>0) p->flags|=0x1000;
    }
    at725<U32>(out)|=0x7e0;
}

static bool class725(Process* p,const void* type) {
    return p && occupied725(at725<void*>(p,56),32,at725<U32>(type,20));
}
static bool player725(Process* p) {
    return class725(p,&g_15dfea8) || class725(p,&g_15dfc50);
}
static Process* parent725(Process* p) {
    if (!class725(p,&g_1645f30)) return nullptr;
    return Unk_ProcessFromHandle(at725<Unk_ProcessHandleRec*>(p,0x3e0),at725<U32>(p,0x3e8));
}
static bool special725(U32 id) {
    return id==0xefa46726 || id==0x524216d4 || id==0x19efce5e || id==0xaf634de8 || id==0xe129fab0;
}
static U32 freeSlot725(Arm725* m) {
    for (U32 i=0;i<6;++i) {
        U64 available=~at725<U64>(m,0xf70+i*8);
        if (available) return i*64+__builtin_ctzll(available);
    }
    return 384;
}
static void initializeSound725(Sound725* p) {
    auto unset=_mm_set1_ps(__FLT_MAX__);
    at725<Unk_Vec4>(p,0x180).m=at725<Unk_Vec4>(p,0x1a0).m=unset;
    at725<Unk_Vec4>(p,0x190).m=_mm_setr_ps(0,0,0,1);
    at725<float>(p,0x1b4)=at725<float>(p,0x1b8)=1;
    at725<float>(p,0x1c0)=__FLT_MAX__;
    at725<U32>(p,0x1c4)=~0u;
    for (U32 i=0;i<9;++i) at725<float>(p,0x1c8+4*i)=i<6 ? 1 : -1;
    memset((U8*)p+0x1ec,23,3);
    _mm_storeu_ps(&at725<float>(p,0x248),_mm_setr_ps(1,0,1,1));
    at725<float>(p,0x260)=.5f;
    at725<float>(p,0x264)=1;
    at725<float>(p,0x274)=1;
    at725<float>(p,0x278)=1000;
    at725<float>(p,0x27c)=20;
    at725<float>(p,0x284)=-1;
    at725<float>(p,0x288)=1;
    for (U32 i=0;i<8;++i) at725<Unk_Vec4>(p,0x2b0+i*16).m=unset;
}

// @func 0x00719040
U32 sub_0719040(Arm725* m,Unk_SoundParams* params,U32 local,const Unk_SoundPlayArgs* cmd,
                       bool flag,Unk_ProcessHandle source,Unk_ProcessHandle owner) {
    if (!ready725(m)) return 0;
    U32 index=freeSlot725(m);
    if (index>=384 || (!params->m_name[0] && !params->m_80) || !params->m_88 || !params->m_90) return 0;
    U32 mode=*params->m_88|local;
    U32 id=params->m_88[1];
    bool special=special725(id);
    I32 listener=at725<I32>(m,0x1268);
    if ((cmd->m_00&0xf000)==0x8000) {
        auto* v=params->m_90;
        float range=at725<float>(v,0x4c);
        bool overrideRange=cmd->m_03==1 && range>=0 && range!=__FLT_MAX__;
        if (overrideRange) range=at725<float>(cmd,0x50);
        auto* pos=&at725<Unk_Vec4>(cmd,32);
        auto* base=(const U8*)sub_070dba0(m,pos);
        listener=(base-(U8*)m-0xfc0)/0xe0;
        auto point=at725<Unk_Vec4>(base,64).m;
        auto listenerPos=point;
        if (!(mode&4)) listenerPos+=(at725<Unk_Vec4>(base,32).m-point)*_mm_set1_ps(clamp725(at725<float>(v,0x5c)));
        auto soundPos=mode&4 ? point : pos->m;
        auto* process=Unk_ProcessFromHandle(owner.m_pRec,owner.m_id);
        auto* parent=parent725(process);
        float scale,volume;
        sub_07219f0(m,&scale,&volume,process,id,special,at725<U8>(at725<void*>(&g_1524a70,16),50),
                    overrideRange,player725(process) || player725(parent));
        auto delta=(listenerPos-soundPos)*UnkV_RecipNR(_mm_set1_ps(scale));
        float distance=_mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(delta,delta)));
        float vertical=at725<float>(v,0x50);
        bool high=vertical>0 && __builtin_fabsf(delta[1])>=vertical+3;
        if (!(mode&0x800) && (high || distance>=range+3 || !__builtin_isfinite(distance))) {
            if (!(mode&16) && at725<I32>(m,0x1c20)>=2) sub_0721b30(m,params,source.m_pRec,source.m_id);
            return 0;
        }
    }
    auto& bits=at725<U64>(m,0xf70+8*(index/64));
    bits|=1ull<<(index&63);
    auto& serial=at725<U32>(m,0xf68);
    if (serial-1>=0x7fff) serial=1;
    U32 handle=(serial<<16)|index;
    auto* p=slots725(m)+index;
    memset(p,0,sizeof(*p));
    p->id=handle;
    p->state=1;
    p->pad_e[0]=listener;
    p->flags=0x2000|(U64(flag)<<2)|(U64(special)<<40)|(U64(id==0x4eb9055f)<<41)|
             (U64(id==0xb8c4ca6f)<<42)|(U64(id==0x1497fbd3)<<43);
    if (!sub_07060e0(&p->params,params,false,true,true)) {
        bits&=~(1ull<<(index&63));
        return 0;
    }
    p->local=local;
    memcpy((U8*)p+0x160,&owner,12);
    memcpy((U8*)p+0x170,&source,12);
    initializeSound725(p);
    if (++serial>0x7fff) serial=1;
    sub_0719d20(m,handle,cmd);
    return handle;
}

static const char* bankLabel725(char* out,const char* name,I32 maxChars) {
    I32 length=strlen(name);
    if (length<=maxChars) return name;
    if (maxChars>127) maxChars=127;
    I32 start=length-1;
    while (start>0 && name[start-1]!=' ' && name[start-1]!='-' && name[start-1]!='.' && name[start-1]!='_') --start;
    if (start<=1) start=length>11 ? length-8 : 3;
    I32 suffix=limit725(length-start,0,maxChars-4);
    I32 prefix=limit725(length-suffix-3,0,maxChars-suffix-3);
    memcpy(out,name,prefix);
    memcpy(out+prefix,"...",3);
    memcpy(out+prefix+3,name+length-suffix,suffix);
    out[prefix+3+suffix]=0;
    return out;
}
static float mb725(U32 bytes) { return bytes/1048576.f; }

// @func 0x00723de0
void sub_0723de0(Arm725* m,Unk_WindowContext* win,float* y,bool draw) {
    if (!ready725(m) || (draw && (!win || !y))) return;
    I32 n=sub_0735a10(),columns=g_1520530>1 ? g_1520530 : 1;
    I32 rows=n/columns+(n%columns>0);
    float width=1056.f/columns,scale=.75f*g_152052c,height=14*g_152052c;
    float labelWidth=width-8-92*g_152052c;
    I32 limit=I32(floorf(labelWidth/(scale*10)));
    if (limit<5) limit=5;
    float top=*y+40,bottom=top+(rows+1)*height;
    if (draw) {
        sub_0bedbc0(at725<I32>(&g_179f820,64)+I32(*y)+rows*I32(height+.5f));
        sub_0ac50e0(win,0x80202020,64,top,1116,bottom);
        for (I32 i=0;i<rows+2;++i)
            sub_0ac4e40(win,i<=1 || i==rows+1 ? ~0u : 0xff7f7f7f,64,top+i*height,1116,top+i*height);
        for (I32 i=1;i<columns;++i) {
            float x=64+i*width;
            sub_0ac4e40(win,~0u,x-4,top,x-4,bottom);
            sub_0ac4e40(win,~0u,x,top,x,bottom);
        }
        sub_0ac55d0(win,~0u,64,top,1116,bottom);
        for (I32 i=0;i<columns;++i) {
            float x=68+i*width;
            sub_0bade40(win,~0u,"Sound Bank",x,top,scale,scale);
            sub_0bade40(win,~0u," Ref   Size",x+labelWidth,top,scale,scale);
        }
    }
    *y=top+rows*height;
    Info729 info;
    I32 row=0,col=0;
    for (bool ok=sub_07359e0(&info,true);ok;ok=sub_07359e0(&info,false)) {
        if (!draw) continue;
        float x=68+col*width,line=top+(row+1)*height;
        U32 color=info.status>=6 && info.status<=8 ? 0xff0000ff : ~0u;
        char buf[128];
        sub_0bade40(win,color,"%s",x,line,scale,scale,bankLabel725(buf,info.name,limit));
        const char* fmt=info.status==6 ? "%3u I/O ERR" : info.status==8 ? "%3u CORRUPT" :
                        info.size==~0u ? "%3u ??.??MB" : "%3u %5.2fMB";
        sub_0bade40(win,color,fmt,x+labelWidth,line,scale,scale,info.references,mb725(info.size));
        if (++row>=rows && col<columns) { ++col; row=0; }
    }
    if (draw) sub_0bac140(win);
}
static U32 color725(float h,float s,float v,float alpha) {
    float rgb[4];
    sub_0707650(rgb,h,s,v);
    return U32(255*clamp725(rgb[0]))|(U32(255*clamp725(rgb[1]))<<8)|
           (U32(255*clamp725(rgb[2]))<<16)|(U32(255*clamp725(alpha))<<24);
}
static float bankX725(float offset) { return (offset-.9f+1)*640; }

// @func 0x0071a0f0
void sub_071a0f0(Arm725*,Unk_WindowContext* win,float* y) {
    if (!win || !y) return;
    Stats729 stats;
    Info729 current,info;
    sub_0735960(&stats);
    sub_07358e0(&current);
    auto* input=at725<void*>(&g_1524a70,24);
    float top=.91111111f-*y/360,bottom=top-.04444444f;
    float mx=at725<float>(input,0x31c)/640-1,my=1-at725<float>(input,0x320)/360;
    bool hover=mx>=-.9f && mx<.74375f && my<=top && my>bottom;
    float cursor=hover ? clamp725((mx+.9f)/1.64375f) : 0;
    U64 start=U64(stats.freeStart);
    U32 size=stats.remaining;
    float y0=(1-top)*360,y1=(1-bottom)*360;
    for (U64 i=0;i<size;i+=1048576) {
        float x=bankX725(i*1.64375f/size);
        sub_0ac4e40(win,~0u,x,y0-3.6f,x,y1+3.6f);
    }
    if (size) for (bool ok=sub_07359b0(&info,true);ok;ok=sub_07359b0(&info,false)) {
        U64 offset=U64(info.memory)-start;
        if (offset>=size || !info.size || offset+info.size>size) continue;
        float left=offset*1.64375f/size,right=(offset+info.size)*1.64375f/size;
        bool selected=hover && cursor>=left/1.64375f && cursor<right/1.64375f;
        float h=1,s=0,v=.125f,alpha=0;
        if (info.status>=3 && info.status<=5) {
            U32 hash=sub_0c68610(info.name,0);
            h=float(hash>>16)/65535;
            s=1;
            v=float(hash&65535)/65535*.3333f+.3333f;
            alpha=info.status==5?.75f:.33f;
            if (info.status!=5) {
                float loaded=(offset+info.loaded)*1.64375f/size;
                if (loaded>left) {
                    U32 color=color725(h,1,v+(selected?.3333f:0),selected?.9f:.75f);
                    sub_0ac50e0(win,color,bankX725(left),y0,bankX725(loaded),y1);
                }
                left=loaded;
            }
        }
        if (!info.references) alpha*=.33f;
        if (selected) { alpha=clamp725(alpha+.15f); v=clamp725(v+.3333f); }
        if (right>left) sub_0ac50e0(win,color725(h,s,v,alpha),bankX725(left),y0,bankX725(right),y1);
    }
    sub_0ac55d0(win,~0u,64,y1,1116,y0);
    sub_0bade40(win,~0u,"Allocated: %5.2fMB",64,*y+54,.75f,.75f,mb725(stats.totals[0]));
    sub_0bade40(win,~0u,"     Free: %5.2fMB",64,*y+68,.75f,.75f,mb725(stats.totals[1]+stats.totals[2]));
    sub_0bade40(win,stats.aligned?0xff0000ff:~0u,"     Over: %5.2fMB",64,*y+82,.75f,.75f,mb725(stats.aligned));
    char status[64];
    if (!current.status) strncpy(status,"Idle",sizeof(status));
    else if (current.status==4) strncpy(status,"Defragmenting",sizeof(status));
    else if (current.status==3) {
        float pct=current.size==~0u ? 0 : current.size ? 100.f*current.loaded/current.size : 100;
        snprintf(status,sizeof(status),"Loading %s.bnk %3.f%%",current.name,pct);
    } else snprintf(status,sizeof(status),"Unexpected (%d)",current.status);
    status[63]=0;
    sub_0bade40(win,~0u,"Status: %s",256,*y+54,.75f,.75f,status);
    sub_0bade40(win,~0u," Nodes: %u/%u",256,*y+68,.75f,.75f,stats.used,stats.count);
    if (hover) {
        sub_07357f0(&info,start+U32(size*cursor));
        if (info.status) {
            if (info.status==2) sub_0bade40(win,~0u,"    Node: Unallocated",640,*y+54,.75f,.75f);
            else sub_0bade40(win,~0u,"    Node: %s%s",640,*y+54,.75f,.75f,*info.name?info.name:"-",*info.name?".bnk":"");
            sub_0bade40(win,~0u,info.size==~0u?"    Size: ???":"    Size: %5.2fMB",640,*y+68,.75f,.75f,mb725(info.size));
            if (info.status!=2) sub_0bade40(win,~0u,"Refcount: %u",640,*y+82,.75f,.75f,info.references);
        }
    }
    *y+=60;
}

static void destroySound725(Arm725* m,Sound725* p,bool immediate) {
    if (!ready725(m) || !p->id) return;
    if (p->voice) sub_0d11890(p->voice,immediate);
    U16 i=p->id;
    at725<U64>(m,0xf70+i/64*8)&=~(1ull<<(i&63));
    memset(p,0,sizeof(*p));
    p->state=5;
}
template<class T> static void clearMap725(T& map) {
    map.RelinkPool();
    memset(map.m_buckets,0,map.m_numBuckets*sizeof(void*));
}
static const void* metadata725(U32 id) { return sub_0bc4d50(id,module725(),nullptr); }
template<class F> static void visitMetadata725(U32 id,F callback) {
    auto* list=metadata725(id);
    if (!list) return;
    for (I32 i=0;i<at725<I32>(list);++i) {
        auto* info=metadata725(at725<U32*>(list,8)[i]);
        if (info) callback(info,i);
    }
}

// @func 0x0070a5f0
void sub_070a5f0(void* self,I32 initial) {
    auto* m=(Arm725*)self;
    if (!ready725(m)) return;
    for (U32 i=0;i<4;++i) {
        auto* entry=(U8*)m+0x15d0+i*32;
        U32 handle=at725<U32>(entry);
        if (handle && U16(handle)<384) destroySound725(m,slots725(m)+U16(handle),true);
        at725<U32>(entry)=0;
        entry[8]&=~3;
        memset(entry+16,0,16);
    }
    sub_070c5d0(m);
    visitMetadata725(0x54f92d0f,[](const void* item,I32 index){ at725<I32>(item,4)=index; });
    clearMap725(at725<Channels725>(m,0x14f0));
    auto& pairs=at725<Pairs725>(m,0x14a8);
    clearMap725(pairs);
    visitMetadata725(0x4b8f7217,[&](const void* item,I32){
        at725<const void*>(item,16)=metadata725(at725<U32>(item,12));
        auto key=at725<Pair725>(item,4).sorted();
        auto* n=pairs.Find(key).node;
        if ((n==pairs.EndNode() || !n->value) && pairs.m_pDeadList) {
            U64 value=(U64)item;
            sub_0726190(&pairs,&key,&value,0);
        }
    });
    visitMetadata725(0x2575b6e9,[](const void* item,I32 index){
        at725<I32>(item,4)=index;
        at725<const void*>(item,16)=metadata725(at725<U32>(item,12));
        auto* effect=metadata725(at725<U32>(item,24));
        if (!effect && (effect=metadata725(0xfa2e8e6e))) at725<U32>(item,24)=0xfa2e8e6e;
        at725<const void*>(item,32)=effect;
    });
    memset(g_1629fa8,0,0x450);
    at725<float>(g_1629fa8,36)=.5f;
    if (auto* defaults=metadata725(0xa8323c01)) memcpy(g_1629fa8,defaults,0x450);
    flags725(m)|=0x8000;
    at725<U32>(g_1623e58)=0xecde75fa;
    for (U32 i=1;i<=9;++i)
        at725<float>(g_1623e58,i*4)=i>=4 && i<=6 ? at725<float>(g_1629fa8,0x3ac+4*i) : 1;
    sub_070c690(m);
    for (U32 i=0;i<at725<U32>(m,0xf60);++i) {
        if (!occupied725(m,0x110,i)) continue;
        auto* row=(U8*)m+0x120+i*0x98;
        at725<const void*>(row,24)=metadata725(at725<U32>(row,20));
        if (!at725<U64>(row) || !at725<U32>(row,16)) continue;
        if (auto* info=metadata725(at725<U32>(row,16))) {
            at725<U64>(info,64)=at725<U64>(row);
            at725<U32>(info,72)=at725<U32>(row,8);
            at725<U8*>(info,80)=row;
        }
    }
    sub_0702d30();
    for (U32 i=0;i<384;++i) {
        if (!occupied725(m,0xf70,i)) continue;
        auto* p=slots725(m)+i;
        auto& params=p->params;
        if (!params.m_88 || !params.m_90 || !params.m_80) continue;
        Unk_SoundParams next;
        if (sub_0706c10(&next,params.m_80) && !strcmp(next.m_name,params.m_name)) {
            p->flags|=0x2000;
            sub_07060e0(&params,&next,true,false,false);
        } else destroySound725(m,p,true);
    }
    memcpy(g_1520504,g_1629fa8+0x3fc,36);
    g_162a420.sub_072d100();
    if (!(U8)initial) { sub_070c940(m); sub_00224f0(); }
    memset((U8*)m+0x48,0,36);
    sub_0bbf910(sub_0723110,module725(),m);
}

static void cachePortal725(Arm725* m,U8* portal) {
    auto* a=at725<void*>(portal,0x50);
    auto* b=at725<void*>(portal,0xb0);
    bool x=(!a || (at725<U8>(a,56)&1)) && !at725<U8>(m,0x1bfd);
    bool y=(!b || (at725<U8>(b,56)&1)) && !at725<U8>(m,0x1bfd);
    if (x && y) return;
    Pair725 key={x?0x42d1342du:a?at725<U32>(a):0,y?0x42d1342du:b?at725<U32>(b):0};
    auto& map=at725<Channels725>(m,0x14f0);
    if (map.Find(key).node!=map.EndNode()) return;
    if (!map.m_pDeadList) {
        warn725("!!!!WARNING!!!!: Portal map node hash table overflow!\n",0);
        warn725("       Tell the audio department immediately!\n",0);
        sub_0c85090(2,~0u);
        return;
    }
    Channel725 data;
    at725<void*>(&data)=key.a>key.b?b:a;
    at725<void*>(&data,8)=key.a>key.b?a:b;
    key=key.sorted();
    sub_0725e20(&map,&key,&data,0);
}
static U8** portalNodes725(U8* row,bool plus) {
    auto* p=at725<U8*>(row,plus?0x60:0x48);
    I32 count=at725<I32>(row,plus?0x70:0x58);
    auto** list=new U8*[count+1];
    I32 i=0;
    for (;p;p=at725<U8*>(p,plus?0xe0:0xd8)) {
        RECON_ASSERT(i<count,plus?"iNode < nNumPlusNodes":"iNode < nNumMinusNodes",
                     kArmFile,"UpdatePortals",plus?0x2136:0x212a);
        list[i++]=p;
    }
    RECON_ASSERT(i<=count,plus?"iNode <= nNumPlusNodes":"iNode <= nNumMinusNodes",
                 kArmFile,"UpdatePortals",plus?0x213b:0x212f);
    list[i]=nullptr;
    return list;
}
static void formatPortals725(char* text,U8** nodes) {
    I32 n=0;
    text[0]=0;
    for (U32 i=0;nodes[i] && n<1023;++i)
        n+=snprintf(text+n,1023-n,"%s%s%s ",at725<void*>(nodes[i],0xc8)?"":"<null>",
                    nodes[i+1]?",":"",nodes[i+1] && i%5==4 ? "\n   ":"");
    text[1023]=0;
}
static void logPortal725(Arm725* m,U8* row,U8** minus,U8** plus,bool first) {
    char left[1024],right[1024],text[2048];
    formatPortals725(left,minus);
    formatPortals725(right,plus);
    auto* info=metadata725(at725<U32>(row,16));
    auto* v=(float*)row;
    snprintf(text,sizeof(text),"%sEnvironment: %s\n  Reverb: %s  Buss: %d  Vol:%7.2fdB  EnvDry:%7.2f  EnvWet:%7.2f  Open:%s\n"
             "  Wet:%7.2f  Pan%7.2f  Focus:%7.2f  MinusWeightSum:%7.2f  PlusWeightSum:%7.2f\n  -:%s\n  +:%s\n",
             first?"":"\n","","",busIndex725(row),v[12],v[13],v[14],outdoor725(m,info)?"true":"false",
             v[15],v[16],v[17],v[30],v[31],left,right);
    sub_0c84610(2);
    sub_0c84640("%s",text);
}

// @func 0x0070dc70
void sub_070dc70(Arm725* m) {
    auto& lock=at725<I64>(m,0x1540);
    Unk_SpinLockAcquire(&lock);
    Unk_SpinLockRelease(&lock);
    clearMap725(at725<Channels725>(m,0x14f0));
    for (U32 i=0;i<at725<U32>(m,0xf60);++i) {
        auto* row=(U8*)m+0x120+i*0x98;
        memset(row+0x48,0,56);
        row[0x92]&=~4;
    }
    for (U32 i=0;i<2;++i) {
        auto* listener=(U8*)m+0xfc0+i*0xe0;
        if (!at725<U8>(m,0x1260+i)) {
            memset(listener+0xb0,0,16);
            continue;
        }
        sub_0801890(g_1647396,listener);
        for (auto* p=at725<U8*>(listener,0xb0);p;p=at725<U8*>(p,0xd0)) cachePortal725(m,p);
    }
    if (at725<U8>(m,0x1c12)) {
        sub_0c84610(2);
        sub_0c84640("---- Begin Sound Portal Diagnostics ----\n");
    }
    {
        ScopedTempAllocator temp("",0,"");
        bool first=true;
        for (U32 i=0;i<at725<U32>(m,0xf60);++i) {
            if (!occupied725(m,0x110,i)) continue;
            auto* row=(U8*)m+0x120+i*0x98;
            if (at725<U32>(row,16)) {
                auto** minus=portalNodes725(row,false);
                auto** plus=portalNodes725(row,true);
                sub_070e750(m,row,minus,plus);
                if (at725<U8>(m,0x1c12)) logPortal725(m,row,minus,plus,first);
            }
            first=false;
        }
    }
    if (at725<U8>(m,0x1c12)) {
        sub_0c84610(2);
        sub_0c84640("---- End Sound Portal Diagnostics ----\n");
    }
    if (at725<U8>(m,0x1c11)) sub_0710770(m);
}

static void initBuffers725(Arm725* m) {
    auto* data=(U8*)m;
    for (U32 i=0;i<24;++i) resetBus725(data+0x120+i*0x98);
    memset(data+0x44,0,36);
    memset(data+0x70,0,100);
    data[0x100]=0;
    memset(data+0x108,0,24);
    at725<U32>(m,0xf60)=at725<U32>(m,40);
    at725<U32>(m,0xf64)=0;
    at725<U32>(m,0xf68)=1;
    memset(data+0xf70,0,48);
    U32 size=sub_0c7d010(41);
    RECON_ASSERT(size>=0x4e000,"uProcessSize >= sizeof(ArmProcess[ARM_MAX_PROCESS])",kArmFile,"Initialize",0x147a);
    at725<void*>(m,0xfa0)=sub_0c7cf50(41,"",0,"");
    memset(slots725(m),0,size);
    at725<U32>(m,0xfa8)=0;
    size=sub_0c7d010(42);
    auto* commands=at725<void*>(m,0xfb0)=sub_0c7cf50(42,"",0,"");
    memset(commands,0,size);
    memset(data+0xfc0,0,0x2a4);
    data[0x1260]=data[0x1262]=1;
    data[0x1264]=0;
    at725<I32>(m,0x1268)=0;
    memset(data+0x126c,1,4);
    float defaults[]={180,180,1,1,1};
    for (U32 i=0;i<3;++i) memcpy(data+0x1088+i*0xe0,defaults,20);
    memset(data+0x1270,0,16);
    at725<I32>(m,0x1280)=300;
    for (U32 i=0x1284;i<0x13d0;i+=4) at725<float>(m,i)=i==0x13bc ? 0 : 1;
    memset(g_1629fa8,0,0x450);
    at725<float>(g_1629fa8,36)=.5f;
    memset(data+0x13d0,0,28);
    at725<float>(m,0x13ec)=-1;
    memset(data+0x13f0,0,100);
    at725<U32>(m,0x1440)=160;
    at725<U32>(m,0x1444)=64;
    at725<U32>(m,0x1448)=32;
}
static void initTables725(Arm725* m,const Unk_AllocContext* ctx) {
    auto* data=(U8*)m;
    at725<MixMap725>(m,0x1458).Init(64,"",0,"");
    at725<U32>(m,0x14a0)=0;
    at725<Pairs725>(m,0x14a8).Init(512,"",0,"");
    at725<Channels725>(m,0x14f0).Init(512,"",0,"");
    at725<Names725>(m,0x1560).Init(64,"",0,"");
    for (U32 i=0;i<4;++i) {
        auto* entry=data+0x15d0+32*i;
        at725<U64>(entry)=0;
        entry[8]&=~3;
        memset(entry+16,0,16);
    }
    at725<I32>(m,0x1650)=0;
    at725<I32>(m,0x1654)=-1;
    memset(data+0x1658,0,100);
    at725<U64>(m,0x16c0)=at725<U64>(m,0x16e0)=0;
    for (U32 i=0;i<5;++i) at725<float>(m,0x16c8+4*i)=1;
    memset(data+0x1bf8,0,16);
    data[0x1bfc]=data[0x1c04]=1;
    memset(data+0x1c09,0,22);
    at725<U32>(m,0x1c20)=1;
    at725<U32>(m,0x1c24)=0;
    at725<U32>(m,0x1c28)=1;
    memset(data+0x16e8,0,48);
    at725<float>(m,48)=at725<float>(m,52)=1;
    PushAllocator(ctx,"",0,"");
    auto** dirs=at725<char**>(m,0x1738)=new char*[16];
    for (U32 i=0;i<16;++i) dirs[i]=new char[1024]();
    PopAllocator();
    memset(data+0x1bc0,0,20);
    memset(data+0x1bd8,0,32);
    U32 first[]={0x10001a,0,0x10000,0,0,0,0};
    U32 second[]={6,0,0x40010000,0,0,0,0};
    memcpy(g_1623f20,first,28);
    memcpy(g_1623f50,second,28);
    at725<U64>(g_1623f20,32)=0;
    at725<U64>(g_1623f50,32)=0x1023000183ef0000ull;
    Unk_MutexDesc desc={1,{}};
    sub_0c81730(&desc,"arm");
    CreateMutex(&desc,&at725<Unk_Mutex>(m,0xe0));
    data[0x100]=1;
}
static bool initHeap725(Arm725* m,U32 offset,U32 id,Unk_BigMallocHeap*& heap,const Unk_AllocContext* ctx) {
    U32 size=sub_0c7d010(id);
    auto* mem=at725<void*>(m,offset)=sub_0c814f0(size,id);
    if (!mem) return false;
    heap=(Unk_BigMallocHeap*)(ctx?sub_0c81190(112,ctx) : ::operator new(112));
    sub_0c77780(heap);
    sub_0c778d0(heap,mem,size);
    return true;
}
static void initDirs725(Arm725* m) {
    char** dirs=at725<char**>(m,0x1738);
    const U32 formats[]={2,4,3};
    for (int i=1;i<=3;++i) {
        I32 length=0;
        U32 slot=i%3;
        if (sub_0707190(m,dirs[slot],1024,"",formats[slot],"",&length)>0 || !length) continue;
        dirs[slot][length-1]=0;
        if (!slot) for (U32 j=3;j<16;++j) {
            RECON_ASSERT(strlen(dirs[0])<1024,"strlen(m_pszStreamDirs[0]) < FS_MAX_PATH_SIZE",kArmFile,"Initialize",0x16bc);
            strcpy(dirs[j],dirs[0]);
        }
    }
    for (U32 i=0;i<16;++i) if (dirs[i][0]) sub_0d0f480(i,dirs[i]);
}
static bool initDriver725(Arm725* m) {
    U32 count=at725<U32>(m,40);
    Unk_AllocContext context={at725<U32>(m,44)};
    auto* pool=new Pool725{0,0x2d520,0x2d520,count,0,nullptr};
    pool->data=(U8*)sub_0c812c0(count*pool->stride,&context,16);
    g_1623f90=pool;
    alignas(32) U8 cfg[256];
    sub_0d0c6a0(cfg,0,0);
    at725<U32>(cfg)=6;
    at725<U32>(cfg,4)=0;
    at725<U32>(cfg,8)=192;
    at725<void*>(cfg,32)=(void*)sub_0706e10;
    at725<void*>(cfg,40)=(void*)sub_0706fb0;
    at725<void*>(cfg,48)=(void*)sub_0705f00;
    at725<U64>(cfg,0x88)=0x3000000110ull;
    auto* ref=metadata725(0xa8323c01);
    at725<float>(cfg,0x94)=ref ? -at725<float>(ref) : 0;
    memcpy(cfg+0x98,(U8*)m+0x1440,20);
    U32 budgets[]={4,24,24,0};
    memcpy(cfg+0xac,budgets,16);
    at725<U32>(cfg,0xe4)|=0x810;
    I32 code=sceUserServiceInitialize(nullptr);
    if ((!code || U32(code)==0x80960003) && !sceUserServiceGetInitialUser(&at725<I32>(m,68))) {
        flags725(m)|=0x40000;
        at725<I32>(cfg,0xd0)=at725<I32>(m,68);
        cfg[0xe4]|=1;
    }
    U32 limits[]={4096,384,32,64,128};
    memcpy(cfg+64,limits,20);
    memset(cfg+88,0,20);
    if (sub_0d0cdb0(cfg)<0) { flags725(m)&=~16; return false; }
    flags725(m)|=16;
    sub_070a4b0(m);
    sub_0d80430(U64(sub_0705e70));
    sub_0d0e0d0(32,0);
    U32 stream[16]={48};
    sub_0daf6c0(stream,0,0);
    stream[1]=280;
    stream[2]=48;
    stream[3]=288;
    stream[4]=48;
    stream[9]=16;
    if (sub_0daf9d0(48,0x7e000,stream)<0) { flags725(m)&=~64; return false; }
    flags725(m)|=64;
    sub_0db63d0(sub_0707790,0);
    sub_0db4d10("LIPS",sub_0707850,0);
    sub_0a43130();
    initDirs725(m);
    return true;
}
static bool initBanks725(Arm725* m) {
    U32 pool=sub_0c7d010(101),aux=sub_0c7d010(102);
    U64 size=sub_0c7d010(113);
    void* memory=sub_0c7cf50(113,"",0,"");
    alignas(32) U8 storage[256];
    auto* allocator=(Unk_Allocator*)storage;
    sub_0c7e9d0(allocator,nullptr);
    sub_0c7ec20(allocator,memory,size);
    PushAllocator(allocator,"",0,"");
    Config729 cfg={{(void*)sub_0707100,(void*)sub_07073f0,(void*)sub_0707410,(void*)sub_0707450,
                    (void*)sub_0707470,(void*)sub_0707490,(void*)sub_07074d0,(void*)sub_0707520,
                    (void*)sub_07075e0,(void*)sub_0707580,(void*)sub_07075f0,(void*)sub_0707600},
                    4096,pool,aux,0x8000,1};
    bool ok=sub_0735540(&cfg)>=0;
    flags725(m)=(flags725(m)&~32)|(ok?32:0);
    PopAllocator();
    sub_0c7ea10(allocator);
    return ok;
}

// @func 0x00708360
I32 sub_0708360(Arm725* m,const void* params) {
    if (ready725(m)) return kError725;
    memcpy((U8*)m+8,params,40);
    at725<void*>(m)=nullptr;
    if (at725<U32>(m,44)==5) {
        RECON_ASSERT(0x2d520*at725<U32>(m,40)<=sub_0c7d010(98),
            "TOTAL_EFFECT_LR1_HEAP_SIZE(m_initParams.m_uNumEffectBusses) <= Memory::GetSize(ALLOCATION_SCREAM_SND_MEM_USE_REVERB)",
            kArmFile,"Initialize",0x141f);
    }
    sub_07070b0();
    sub_0d62f10(sub_0705430);
    sub_0a42c40();
    at725<U64>(m,56)=0;
    flags725(m)=(flags725(m)&0xfff80001)|0x2000|(!at725<U8>(at725<void*>(&g_1524a70),0x2e3d)<<1);
    initBuffers725(m);
    Unk_AllocContext ctx={28};
    PushAllocator(&ctx,"",0,"");
    initTables725(m,&ctx);
    I32 code=kError725;
    if (initHeap725(m,0xb8,100,g_1623fa8,&ctx) &&
        initHeap725(m,0xc0,99,g_1623f98,nullptr) &&
        initHeap725(m,0xc8,97,g_1623fa0,nullptr) &&
        initDriver725(m) && initBanks725(m)) {
        flags725(m)|=1;
        sub_070a5f0(m,1);
        sub_0d0e0d0(32,dbGain725(at725<float>(g_1629fa8,4)));
        if (ready725(m)) {
            const I32 angles[]={30,-1,-1,30,110,150,90,-1,-1,30,90,150};
            memcpy((U8*)m+0x16e8,angles,sizeof(angles));
            flags725(m)|=0x10000;
            memset((U8*)m+0x90,0,20);
        }
        sub_070b2f0(m,true);
        sub_070b910(m,0,0);
        code=0;
    }
    if (!ready725(&g_1622210)) sub_0707aa0(&g_1622210);
    PopAllocator();
    return code;
}

static float dot725(__m128 a,__m128 b) { return _mm_cvtss_f32(UnkV_Dot3(a,b)); }
static float wrap725(float angle) {
    if (angle<0) angle+=360;
    return angle>360 ? angle-360 : angle;
}
struct PortalMix725 {
    __m128 direction[2],axisSum[2];
    float weight[2],gain[2],wet[2],focus[2];
    float minimum;
    I32 count;
};
static void accumulatePortal725(Arm725* m,U8* listener,U8* portal,U32 side,PortalMix725& mix) {
    auto* entry=portal+side*96;
    auto* local=at725<void*>(entry,80);
    auto* other=at725<void*>(portal,side?80:176);
    U32 here=local?at725<U32>(local):0,across=other?at725<U32>(other):0;
    U32 a=at725<U32>(listener,0xa0),b=at725<U32>(listener,0xa4);
    U8 flags=listener[0xac];
    auto* region=at725<Unk_Region*>(portal,0xc8);
    bool same=region && at725<U32>(listener,0xa8) && at725<U32>(listener,0xa8)==at725<U32>(region,8);
    bool outside=outdoor725(m,other);
    if (outside) {
        if (a && (flags&4)) a=across;
        if (b && (flags&8)) b=across;
    }
    float w=at725<float>(entry,76);
    bool match=across && w>0 && (across==a || across==b || (outside && (flags&12)));
    float adjusted=w;
    if (!match && (flags&12)) adjusted*=clamp725(1.0001f-at725<float>(listener,16));
    if (adjusted<=0 || (match && (flags&3)==1 && !same)) return;
    auto normal=at725<Unk_Vec4>(entry,32).m;
    auto delta=at725<Unk_Vec4>(entry).m-at725<Unk_Vec4>(listener,64).m;
    auto direction=dot725(delta,delta)>1e-30f ? normalized725(delta) : normal;
    float blend=1;
    if (match) {
        blend=dot725(direction,normal)>0 ? 1 : 0;
        if (here && !same) {
            if (b && b!=here && a==across) blend=at725<float>(listener,12);
            else if (a && a!=here && b==across) blend=1-at725<float>(listener,12);
        }
        if (region) {
            if (auto* object=sub_0806780(region)) blend=lerp725(1,blend,call725<float>(object,0x668));
        }
        if (mix.minimum<0 || mix.minimum>blend) mix.minimum=blend;
    }
    auto axis=at725<Unk_Vec4>(entry,16).m;
    auto vector=same ? (dot725(axis,direction)<0 ? axis : -axis) : direction;
    for (U32 j=0;j<2;++j) {
        float portion=adjusted*(j?1-blend:blend);
        mix.direction[j]+=vector*_mm_set1_ps(portion);
        mix.weight[j]+=portion;
        mix.gain[j]+=portion*at725<float>(entry,56);
        mix.wet[j]+=portion*at725<float>(entry,60);
        bool secondary=match && dot725(direction,normal)<=0 && (!same || (flags&3)!=1);
        if (j==secondary) mix.axisSum[j]+=axis*_mm_set1_ps(w);
    }
    if (blend<1) ++mix.count;
}
static void smoothPortal725(Arm725* m,U8* row,float gain,float wet,float pan,float width) {
    float dt=GetProcessDeltaTime();
    bool reset=at725<int8_t>(row,0x91)<=0 || (at725<U8>(m,0x1260) && at725<U8>(m,0x126c)) ||
               (at725<U8>(m,0x1261) && at725<U8>(m,0x126d));
    auto* speed=&at725<float>(row,0x80);
    float delta=pan-at725<float>(row,64);
    if (delta<-180) pan+=360;
    if (delta>180) pan-=360;
    float goal[]={gain,wet,pan/360,width/360};
    U32 offsets[]={52,56,64,68};
    for (U32 i=0;i<4;++i) {
        float scale=i<2?1:360;
        auto& current=at725<float>(row,offsets[i]);
        float value=goal[i];
        if (reset) speed[i]=0;
        else {
            float rate=at725<float>(g_1629fa8,0x84+i*4);
            float x=rate*dt;
            float decay=1/(1+x+.48f*x*x+.235f*x*x*x);
            float diff=current/scale-value;
            float step=dt*(speed[i]+rate*diff);
            value+=(diff+step)*decay;
            speed[i]=(speed[i]-rate*step)*decay;
        }
        current=scale*value;
        if (i==2) current=wrap725(current);
    }
    auto* ref=at725<void*>(row,24);
    if (ref && (at725<U8>(ref,80)&1)) at725<float>(row,64)=0;
    at725<float>(row,60)=at725<float>(row,56);
}
static void singleListener725(Arm725* m,U8* row) {
    auto* listener=sub_070db80(m);
    U32 id=at725<U32>(row,16);
    auto* ref=id?metadata725(id):nullptr;
    const float* filters[2];
    for (U32 i=0;i<2;++i) {
        U32 sid=at725<U32>(listener,0xa0+i*4);
        filters[i]=sid==id ? (const float*)g_1623e58 : coupling725(m,ref,sid?metadata725(sid):nullptr,i);
    }
    float t=at725<float>(listener,8);
    at725<float>(row,60)=at725<float>(row,56)*lerp725(filters[0][7],filters[1][7],t);
    sub_0710d90(row+32,lerp725(filters[0][8],filters[1][8],t),lerp725(filters[0][9],filters[1][9],t));
}

// @func 0x0070e750
void sub_070e750(Arm725* m,U8* row,U8** minus,U8** plus) {
    if (row[0x92]&4) return;
    PortalMix725 mix[2]={};
    mix[0].minimum=mix[1].minimum=-1;
    U32 count=0;
    for (U32 side=0;side<2;++side) {
        auto** nodes=side?plus:minus;
        if (!nodes) continue;
        for (;*nodes;++nodes) {
            ++count;
            for (U32 i=0;i<2;++i)
                if (at725<U8>(m,0x1260+i)) accumulatePortal725(m,(U8*)m+0xfc0+i*0xe0,*nodes,side,mix[i]);
        }
    }
    U32 id=at725<U32>(row,16);
    bool inside=false,transition=false;
    float width=0,blend=0,sine=0,cosine=0;
    float weights[2]={},wet[2]={},gain=0;
    U32 listeners=0;
    for (U32 i=0;i<2;++i) {
        if (!at725<U8>(m,0x1260+i)) continue;
        ++listeners;
        auto* listener=(U8*)m+0xfc0+i*0xe0;
        auto& mixAt=mix[i];
        U8 flags=listener[0xac];
        bool outside=id && outdoor725(m,metadata725(id));
        bool same=id && (id==at725<U32>(listener,160) || id==at725<U32>(listener,164) || (outside && (flags&12)));
        if (same) {
            if (flags&1) {
                transition=true;
                float t=at725<float>(listener,8),u=at725<float>(listener,12);
                if (id==at725<U32>(listener,160) || (outside && (flags&4))) { t=1-t; u=1-u; }
                if ((flags&12)==12) blend=1;
                else if (u>blend) blend=u;
                if (((flags&2) && t>=.5f) || (flags&12)==12) inside=true;
            } else inside=true;
            if (inside || !(flags&2)) {
                mixAt.direction[0]=-mixAt.direction[0];
                mixAt.direction[1]=-mixAt.direction[1];
            }
        }
        auto dir=mixAt.direction[mixAt.count>0];
        if (!count || dot725(dir,dir)<=1e-30f) dir=_mm_setr_ps(1,0,0,0);
        else dir=normalized725(dir);
        float angle=-atan2f(dot725(dir,at725<Unk_Vec4>(listener,112).m),
                            dot725(dir,at725<Unk_Vec4>(listener,144).m));
        sine+=_FSin(angle,0,0);
        cosine+=_FSin(angle,1,0);
        for (int j=0;j<2;++j) mixAt.focus[j]=dot725(dir,mixAt.axisSum[j]);
        U32 k=mixAt.count>0;
        if ((same || mixAt.minimum>=0) && mixAt.focus[1]<=0) {
            k=0;
            mixAt.minimum=1;
        }
        float factor=lerp725(1,dbGain725(at725<float>(g_1629fa8,124)),mixAt.minimum);
        gain+=factor*mixAt.gain[k];
        weights[0]+=mixAt.weight[k];
        weights[1]+=mixAt.weight[0];
        wet[0]+=factor*mixAt.wet[k];
        wet[1]+=factor*mixAt.wet[0];
        float f=atan2f(weights[0],__builtin_fabsf(mixAt.focus[k]))*57.29578f;
        f=(constrain725(f,45,90)-45)*4*at725<float>(g_1629fa8,128);
        if (f>width) width=f;
    }
    float dry=inside?1:clamp725(gain/weights[0]);
    float wetA=clamp725(wet[0]/weights[0]),wetB=clamp725(wet[1]/weights[1]);
    float level=inside?1:(wetA>wetB?wetA:wetB);
    float pan=listeners ? wrap725(atan2f(sine,cosine)*57.29578f) : 0;
    if (transition) width=lerp725(width,360,blend);
    else if (inside) width=360;
    if (!count && id && outdoor725(m,metadata725(id))) {
        dry=level=1;
        width=360;
    }
    smoothPortal725(m,row,dry,level,pan,width);
    if (listeners==1) singleListener725(m,row);
    row[0x92]|=4;
}

static void axes725(__m128 q,Unk_Vec4& x,Unk_Vec4& y,Unk_Vec4& z) {
    auto twice=q+q;
    auto q1=_mm_permute_ps(q,9),q2=_mm_permute_ps(q,18);
    auto sq=q*twice;
    auto diag=_mm_set1_ps(1)-_mm_permute_ps(sq,9)-_mm_permute_ps(sq,18);
    auto a=q2*twice+q1*UnkV_Splat3(twice);
    auto b=q1*twice-q2*UnkV_Splat3(twice);
    x.m=_mm_setr_ps(diag[0],a[1],b[2],0);
    y.m=_mm_setr_ps(b[0],diag[1],a[2],0);
    z.m=_mm_setr_ps(a[0],b[1],diag[2],0);
}
static Unk_Vec4 ear725(NdGameObject* player) {
    auto pos=at725<BoundFrame>(player,0xd0).GetLocatorWs().m_pos;
    pos.m+=_mm_setr_ps(0,1.6f,0,1.6f);
    if (auto* control=sub_07dcc00(player)) {
        auto* skeleton=at725<U8*>(control,24);
        U16 count=at725<U16>(at725<void*>(skeleton,40),12);
        I16 joint=sub_09c78a0(skeleton,0xd455a42);
        if (joint>=0 && joint<count) return *sub_09f6a80((Unk_AnimDataSub28*)(skeleton+40),joint);
        g_16243e0|=1;
    }
    return pos;
}
static void listenerFrames725(Arm725* m) {
    bool overrideCamera=call725<bool>(g_1520720,56);
    Locator loc;
    if (overrideCamera) loc=call725<Locator>(g_1520720,64);
    for (U32 i=0;i<2;++i) {
        if (!at725<U8>(m,0x1260+i)) continue;
        auto* camera=g_1512b78+i*0x2e0;
        auto* old=(U8*)m+0xfc0+i*0xe0;
        Unk_Vec4 pos=at725<Unk_Vec4>(camera),velocity=at725<Unk_Vec4>(camera,32);
        Unk_Vec4 right=at725<Unk_Vec4>(camera,0x240),up=at725<Unk_Vec4>(camera,0x250);
        Unk_Vec4 front=at725<Unk_Vec4>(camera,0x260);
        float offset=at725<float>(g_181a770,32)*tanf(at725<float>(camera,48)*.00872664626f);
        bool hasPlayer=sub_028c6b0(i)!=nullptr;
        auto* manager=GetPtr(i);
        bool alt=manager && sub_074a4f0(manager);
        bool adjust=false;
        if (hasPlayer) pos.m+=front.m*_mm_set1_ps(offset);
        else {
            pos=at725<Unk_Vec4>(old,64);
            right=at725<Unk_Vec4>(old,112);
            up=at725<Unk_Vec4>(old,128);
            front=at725<Unk_Vec4>(old,144);
            velocity.m=_mm_setzero_ps();
            adjust=old[0xac]&16;
        }
        if (!at725<U8>(m,0x126c+i) && !at725<U8>(m,0x126e + i))
            velocity.m=at725<Unk_Vec4>(old,96).m*_mm_set1_ps(.8f)+velocity.m*_mm_set1_ps(.2f);
        if (overrideCamera) {
            pos=loc.m_pos;
            axes725(loc.m_rot.m,right,up,front);
        }
        auto* player=call725<NdGameObject*>(at725<void*>(&g_1524a70),96,i);
        Unk_Vec4 origin=pos,motion=velocity;
        if (player && !overrideCamera && hasPlayer) {
            adjust=true;
            origin=ear725(player);
            motion=at725<Unk_Vec4>(player,0x230);
        }
        sub_070d540(&g_1622210,i,&origin,&motion,&pos,&velocity,&right,&up,&front,adjust,alt);
    }
}
static void listenerParams725(Arm725* m) {
    float distance=at725<U8>(m,0x1264)?sqrtf(distanceSquared725((U8*)m+0x1000,(U8*)m+0x10e0)):__FLT_MAX__;
    float near=at725<float>(g_1629fa8,0xa8),far=at725<float>(g_1629fa8,0xac);
    float weight=0;
    if (distance<far) {
        weight=distance<=near?1:(far-distance)/(far-near);
        float power=at725<float>(g_1629fa8,0xb0);
        if (distance>near && power!=1) weight=powf(weight,power);
    }
    at725<float>(m,0x1658)=360*weight;
    float wind=constrain725(sub_0a378e0(g_172e520,at725<Unk_Float3>(sub_070db80(m),64)),0,5);
    sub_0d0e580(60,(int8_t)(wind*127/5));
    sub_0718dc0(m,"wind",wind/5);
    float rain=sub_0c0fbf0(g_1a94480,0,true);
    sub_0d0e580(61,(int8_t)(rain*127));
    sub_0718dc0(m,"rain",rain);
    auto& next=at725<I32>(m,0x1654);
    sub_0d0e580(64,limit725(next>=0 ? next : at725<I32>(m,0x1650),0,3));
    if (next>=0) next=-1;
    float indoor=0;
    for (U32 i=0;i<2;++i)
        if (at725<U8>(m,0x1260+i) && at725<float>(m,0xfc4+i*0xe0)>indoor)
            indoor=at725<float>(m,0xfc4+i*0xe0);
    sub_0d0e580(62,limit725(I32(indoor*127),0,127));
    sub_0718dc0(m,"listener-indoor",indoor);
    if (ready725(m)) {
        at725<float>(m,48)=g_15204f8;
        at725<float>(m,52)=g_15204fc;
    }
}
static U32 ambienceId725(const void* area) { return area?at725<U32>(area,8):0; }
static void ambience725(Arm725* m) {
    auto* slots=&at725<Ambience725>(m,0x15d0);
    const void* areas[2][2]={};
    for (U32 i=0;i<2;++i) if (at725<U8>(m,0x1260+i))
        for (U32 j=0;j<2;++j) areas[i][j]=metadata725(at725<U32>(m,0x1060+0xe0*i+j*4));
    for (U32 i=0;i<4;++i) {
        auto& slot=slots[i];
        if (!slot.handle) continue;
        bool active=false;
        for (auto& pair:areas)
            for (auto* area:pair) if (slot.id && slot.id==ambienceId725(area)) active=true;
        if (!active) {
            Command725 stop={0,2,0,0,{}};
            sub_0719d20(m,slot.handle,&stop);
            slot.handle=0;
            slot.flags&=~3;
            slot.areas[0]=slot.areas[1]=nullptr;
        }
    }
    for (U32 j=0;j<2;++j) for (U32 i=0;i<2;++i) {
        U32 id=ambienceId725(areas[i][j]);
        if (!id) continue;
        Ambience725* slot=nullptr;
        for (int k=0;k<4;++k) {
            if (!(slots[k].flags&1)) slot=slots+k;
            else if (slots[k].id==id) { slot=slots+k; break; }
        }
        if (!slot) continue;
        if (!(slot->flags&1)) {
            slot->handle=0;
            slot->id=id;
            slot->flags=(slot->flags&~3)|1;
            slot->areas[0]=slot->areas[1]=nullptr;
        }
        slot->areas[i]=areas[i][j];
    }
    for (U32 k=0;k<4;++k) {
        auto& slot=slots[k];
        if (!slot.id) continue;
        U16 index=slot.handle;
        if (!slot.handle || !ready725(m) || index>=384 || !occupied725(m,0xf70,index) || slots725(m)[index].id!=slot.handle) {
            slot.handle=0;
            Unk_SoundParams params;
            if (sub_0706c10(&params,slot.id)) {
                Command725 play={0xffff,2,0,0,{}};
                slot.handle=sub_0719040(&g_1622210,&params,1|((slot.flags&2)<<28),(Unk_SoundPlayArgs*)&play,false,{},{});
                slot.flags|=2;
            }
        }
        if (!slot.handle) continue;
        float gain=0;
        for (U32 i=0;i<2;++i) {
            if (!at725<U8>(m,0x1260+i)) continue;
            auto* a=areas[i][0];
            auto* b=areas[i][1];
            if (ambienceId725(a)!=slot.id && ambienceId725(b)!=slot.id) continue;
            float v=1;
            if ((at725<U8>(m,0x106c+i*0xe0)&1) && a && b && ambienceId725(a)!=ambienceId725(b)) {
                v=at725<float>(m,0xfcc+i*0xe0);
                if (slot.areas[i]==a) v=1-v;
            }
            if (v>gain) gain=v;
        }
        Command725 level={0x4000,2,0,0,{}};
        at725<float>(&level,8)=gain;
        at725<float>(&level,16)=__FLT_MAX__;
        sub_0719d20(&g_1622210,slot.handle,&level);
    }
}
static void dispatch725(Arm725* m,Sound725* p,Command725* cmd) {
    float a=at725<float>(cmd,8),b=at725<float>(cmd,16);
    if (!cmd->index) {
        switch (cmd->mode) {
        case 0: sub_0719e90(m,p,0); break;
        case 1: sub_0719ef0(m,p); break;
        case 2: sub_0719fb0(m,p); break;
        case 3: sub_0719ff0(m,p); break;
        case 4: sub_0719f60(m,p,a,0); break;
        case 5: sub_0719f60(m,p,a,b); break;
        case 6: sub_0719e90(m,p,a); break;
        case 7: sub_071a030(m,p); break;
        case 8: sub_071a040(m,p); break;
        case 9: sub_071a050(m,p,U8(cmd->args[0])); break;
        case 10: sub_071a070(m,p,a); break;
        }
        return;
    }
    U32 op=cmd->index&0xf000;
    if (p->state<1 || p->state>4 || (op!=0x4000 && op!=0x8000)) return;
    if (op==0x8000) {
        auto& old=at725<Unk_Vec4>(p,0x180);
        auto pos=at725<Unk_Vec4>(cmd,32);
        auto* owner=Unk_ProcessFromHandle(at725<Unk_ProcessHandleRec*>(p,0x160),at725<U32>(p,0x168));
        if (sub_0a7fb20(owner)) at725<BoundFrame>(owner,0xd0).GetParentSpace();
        if ((_mm_movemask_ps(_mm_cmpeq_ps(old.m,pos.m))&7)!=7) {
            p->flags|=0x2000;
            old=pos;
        }
        at725<Unk_Vec4>(p,0x190)=at725<Unk_Vec4>(cmd,48);
        auto direction=at725<Unk_Vec4>(cmd,64);
        if (!unset725(direction.m)) at725<Unk_Vec4>(p,0x1a0)=direction;
        if (cmd->mode==1) {
            float range=at725<float>(cmd,80);
            if (range>=0 && range!=__FLT_MAX__) {
                p->flags|=1;
                at725<float>(p,0x25c)=range;
            }
        }
    }
    if (a!=__FLT_MAX__) at725<float>(p,0x1b8)=a;
    if (b!=__FLT_MAX__) at725<float>(p,0x1bc)=b;
}

// @func 0x00711420
void sub_0711420(Arm725* m) {
    if (!ready725(m)) return;
    bool a=at725<bool>(m,0x1260)=at725<bool>(m,0x1262);
    bool b=at725<bool>(m,0x1261)=at725<bool>(m,0x1263);
    at725<bool>(m,0x1264)=a && b;
    at725<I32>(m,0x1268)=a?0:b?1:2;
    sub_07ffc20();
    if (!at725<U8>(m,0x1c2a)) {
        listenerFrames725(m);
        listenerParams725(m);
    }
    ambience725(m);
    at725<NdMusicManager*>(&g_1524a70,0x90)->sub_0727ed0();
    sub_0736500();
    sub_0735e30();
    auto& count=at725<U32>(m,0xfa8);
    for (U32 i=0;i<count;) {
        auto* cmd=(Command725*)(at725<U8*>(m,0xfb0)+16*i);
        i+=cmd->command;
        U16 index=cmd->flags;
        if (!cmd->flags || index>=384) continue;
        auto* p=slots725(m)+index;
        if (p->id==cmd->flags) dispatch725(m,p,cmd);
    }
    flags725(m)&=~4;
    count=0;
}

// Render pass. Diagnostics are condensed and mixer interpolation needs runtime validation.
static void visitGlobals725(Arm725* m,bool dump) {
    auto& lock=at725<I64>(m,0x15b0);
    auto& map=at725<Names725>(m,0x1560);
    Unk_SpinLockAcquire(&lock);
    if (dump) { sub_0c84610(2); sub_0c84640("Global Variables:\n"); }
    for (auto it=map.Begin();it.node!=map.EndNode();map.Advance(it)) {
        auto& var=it.node->value;
        float value=var.value<.99f?var.value:.99f;
        if (dump) {
            sub_0c84610(2);
            sub_0c84640("  %s: %4.2f\n",var.name,value);
        } else if (var.dirty) {
            if (var.index!=-1) sub_0d0f190(var.index,value);
            else sub_0d0f120(var.name,&var.index,value);
            var.dirty=false;
        }
    }
    Unk_SpinLockRelease(&lock);
}
static void clocks725(Arm725* m) {
    auto& time=at725<U32>(m,0x13d4);
    auto& real=at725<U32>(m,0x13e0);
    at725<U32>(m,0x13d0)=time;
    time=sub_070d3d0(m);
    float rate=sub_070d410(m);
    at725<float>(m,0x13d8)=I32(time-at725<U32>(m,0x13d0))/rate;
    at725<U32>(m,0x13dc)=real;
    real=sub_070d3f0(m);
    at725<float>(m,0x13e4)=I32(real-at725<U32>(m,0x13dc))/rate;
    auto changed=[](float v) { return v<.9999f || v>1.0001f; };
    g_1bc8f24=changed(at725<float>(m,48)) || changed(at725<float>(m,52));
    auto path=at725<char**>(m,0x1738)[1];
    auto backup=(char*)m+0x1740;
    strncpy(backup,path,1023);
    backup[1023]=0;
    sub_0d0f480(1,backup);
    I32 prefix=0;
    if (sub_0707190(m,path,1024,"",4,"",&prefix)<=0 && !prefix) prefix=1;
    path[prefix-1]=0;
    sub_0d0f480(1,path);
    auto* config=at725<void*>(&g_1524a70,24);
    float scale=at725<float>(config,0x90)*at725<float>(config,0x24);
    if (scale!=g_1520528) {
        g_1520528=scale;
        sub_0d0f2b0(2,scale>.1f ? scale : .1f);
    }
}
static void updateOutputs725(Arm725* m) {
    for (U32 i=0;i<5;++i) {
        auto& bits=at725<U64>(m,0x16c0);
        if (!(bits&(1u<<i))) continue;
        bits&=~(1ULL<<i);
        U8* out=(U8*)m+0x166c+i*16;
        if (i) for (U32 j=0;j<4;++j)
            sub_0d2aca0(i-1,j,at725<U32>(out),at725<float>(out,4),at725<float>(out,8),at725<float>(out,12));
    }
    for (U32 i=0;i<5;++i) {
        auto& bits=at725<U64>(m,0x16e0);
        if (!(bits&(1u<<i))) continue;
        bits&=~(1ULL<<i);
        if (i && i<=3) sub_0d2ab10(i-1,at725<float>(m,0x16c8+4*i));
    }
    U32 mask=at725<U32>(m,0x3c);
    if (flags725(m)&0x4000) mask|=0xffff3ff2u^((at725<U8>(g_1566198.sub_072b450(),3)&8)>>2);
    auto& old=at725<U32>(m,0x38);
    if (mask&~old) sub_0d0f540(mask&~old);
    if (old&~mask) sub_0d0f630(old&~mask);
    old=mask;
    for (U32 group=0;group<2;++group) {
        auto& flags=flags725(m);
        U32 bit=1024u<<(2*group);
        if (!((flags^(flags<<1))&bit)) continue;
        flags^=bit;
        for (U32 j=0;j<at725<U32>(m,0xf60);++j) {
            U8* bus=(U8*)m+0x120+j*0x98;
            if (!occupied725(m,0x110,j) || !at725<U64>(bus) || (bus[0x92]&1)!=group) continue;
            if (flags&bit) sub_0d17910(at725<U32>(bus));
            else sub_0d17930(at725<U32>(bus));
        }
    }
    sub_0d0e0d0(32,dbGain725(at725<float>(g_1629fa8,4)));
    static const I32 groupIndex[]={0,1,2,3,0,3,-1,-1,-1,-1,-1,-1,-1,4,5,5};
    U32 route=2;
    for (U32 i=0;i<31;++i) {
        I32 group=i<16 ? groupIndex[i] : -1;
        float gain=1;
        if (group>=0) {
            gain=dbGain725(at725<float>(g_1629fa8,8+group*4));
            I32 r=g_1629fa8[0xb4+group];
            if (r>=1 && r<=3) route=r-1;
            else if (r==4 || r==64) route=3;
            else if (r==68) route=0x20000;
        }
        auto& dst=at725<float>(m,0x1300+i*4);
        float previous=dst;
        dst=clamp725(gain*at725<float>(m,0x1284+i*4));
        sub_0d0e0d0(i,dst);
        sub_0d0fc30(i,route);
        if (i==13 && previous!=dst) sub_09a3450(dst);
    }
}
static void voiceStats725(Arm725* m) {
    if (at725<bool>(m,0x1c0e)) for (int i=0;i<2;++i) {
        sub_0c84610(2);
        auto* l=(U8*)m+0xfc0+i*224;
        if (!at725<bool>(m,0x1260+i)) sub_0c84640("Listener %d: inactive\n",i);
        else sub_0c84640("Listener %d: indoor:%7.2f  open:%7.2f  a-b-blend:%7.2f  a-b-lerp:%7.2f%s%s\n"
                         "             env-a:%s  env-b:%s\n",i,at725<float>(l,4),at725<float>(l,16),
                         at725<float>(l,12),at725<float>(l,8),l[172]&1?"  blend":"",l[172]&2?"  doorway":"",
                         at725<U32>(l,160)?"":"<none>",at725<U32>(l,164)?"":"<none>");
    }
    U32 now=at725<U32>(m,0x13e0);
    for (U32 i=0;i<5;++i) {
        U32* stats=&at725<U32>(m,0x13f0+i*16);
        stats[0]=sub_0d0e370(i);
        if (stats[0]>=stats[1] || I32(now-stats[3])>=4*sub_070d410(m)) {
            stats[1]=stats[0];
            stats[3]=now;
        }
        if (stats[0]>stats[2]) stats[2]=stats[0];
    }
}

static float meterDb725(float v) {
    if (v<=0) return -__builtin_inff();
    float db=20*_FLog(v,1);
    return db<=-120 ? -__builtin_inff() : db;
}
static void meters725(Arm725* m) {
    if (at725<bool>(m,0x1c17)) {
        const char* names[]={"MONO","STEREO","SURROUND","",""};
        for (U32 k=0;k<3;++k) {
            sub_0c84610(2);
            sub_0c84640("%s",k==0?"Voices Used: ":k==1?"Peak: ":"Max: ");
            for (U32 i=0;i<5;++i) {
                sub_0c84610(2);
                sub_0c84640("  %s:%3u",names[i],at725<U32>(m,0x13f0+i*16+k*4));
            }
            sub_0c84640("\n");
        }
    }
    float power=0,peak[8],rms[8];
    for (U32 i=0;i<8;++i) {
        rms[i]=sub_0d0e2b0(i,1,0);
        float v=sub_0d0e2b0(i,1,1);
        peak[i]=sub_0d0e2b0(i,0,0);
        power+=v*v;
    }
    auto& smooth=at725<float>(m,0x13bc);
    smooth=lerp725(smooth,power,power<smooth?.2f:.5f);
    if (at725<bool>(m,0x1c02)) {
        sub_0c84610(2);
        for (int i=0;i<8;++i) sub_0c84640("RMS Lin: %d:%7.4f RMS dB:%7.2f Peak dB:%7.2f\n",
                                        i,rms[i],meterDb725(rms[i]),meterDb725(peak[i]));
        sub_0c84640("Power: %7.4f\n",smooth);
    }
    if (at725<bool>(m,0x1c09)) {
        auto& table=at725<MixMap725>(m,0x1458);
        for (auto it=table.Begin();it.node!=table.EndNode();table.Advance(it)) {
            auto* p=&it.node->value;
            sub_0c84610(2);
            sub_0c84640(" mixer: %-16s vol:%7.2fdB  tvol:%7.2fdB  bias:%+7.2fdB  foX:%6.2f%%  tfoX:%6.2f%%\n",
                        "",meterDb725(p->value),meterDb725(p->info[0]),meterDb725(p->info[3]),
                        p->info[5]*100,p->info[6]*100);
        }
    }
    if (at725<bool>(m,0x1c0a)) for (U32 i=0;i<at725<U32>(m,0xf60);++i) {
        auto* bus=(U8*)m+0x120+i*152;
        if (!occupied725(m,0x110,i) || !at725<U64>(bus)) continue;
        U32 id=at725<U32>(bus,16);
        sub_0c84610(2);
        sub_0c84640(" reverb: %-16s buss:%1d  vol:%7.2fdB  a:%-3u  f:%-3d  env: %s\n","",i,
                    meterDb725(clamp725(dbGain725(at725<float>(bus,48))*at725<float>(bus,60))),
                    U32(at725<float>(bus,64)),I32(at725<float>(bus,68)),id?(metadata725(id)?"":"<missing>"):"none");
    }
    if (at725<bool>(m,0x1c03)) {
        auto* l=(U8*)m+0xfc0+224*at725<I32>(m,0x1c24);
        auto a=at725<Unk_Vec4>(l,48).m,b=at725<Unk_Vec4>(l,96).m;
        sub_0c84610(2);
        sub_0c84640("Sounds: %d  listener: %d  speed: %f / %f\n",activeCount725(m),at725<I32>(m,0x1c24),
                    sqrtf(dot725(a,a)),sqrtf(dot725(b,b)));
    }
}
static void blendPresets725(Arm725* m) {
    auto* overlay=at725<const Preset725*>(m,0x1bc0);
    U32 id=at725<U32>(m,0x14a0);
    auto* overrideMix=id?(const Preset725*)metadata725(id):nullptr;
    auto* base=(const Preset725*)metadata725(0xfa2e8e6e);
    bool alternate=call725<bool>(at725<void*>(&g_1524a70),0x50);
    if (alternate) base=(const Preset725*)metadata725(0x956af858);
    bool special=at725<bool>(at725<void*>(&g_1524a70,16),50);
    auto* alt=special?(const Preset725*)metadata725(0x15beb58d):nullptr;
    float fallback=.31622777f;
    if (base) for (I32 i=0;i<base->count;++i) if (base->layers[i].id==0xf19e22dc) {
        fallback=dbGain725(base->layers[i].volume);
        break;
    }
    auto* l=(U8*)m+0xfc0+224*at725<I32>(m,0x1268);
    const Preset725* layers[]={base,nullptr,nullptr,overrideMix,overlay};
    for (int j=0;j<2;++j) {
        auto* env=metadata725(at725<U32>(l,160+4*j));
        if (env) layers[j+1]=alternate && at725<U32>(env,24)==0xfa2e8e6e ? base:at725<const Preset725*>(env,32);
    }
    if (alt && (!layers[1] || layers[1]==base)) layers[1]=alt;
    auto& map=at725<MixMap725>(m,0x1458);
    for (auto it=map.Begin();it.node!=map.EndNode();map.Advance(it)) {
        auto* f=it.node->value.info;
        f[1]=f[2]=fallback;
        f[3]=f[7]=f[8]=f[9]=1;
        f[4]=f[10]=-1;
    }
    auto& deadline=at725<U32>(m,0x13e8);
    auto& duration=at725<float>(m,0x13ec);
    if (deadline && at725<I32>(m,0x13e0)>=I32(deadline)) {
        deadline=0;
        duration=-1;
        flags725(m)|=0x2000;
    }
    for (U32 j=0;j<5;++j) if (layers[j]) for (I32 i=0;i<layers[j]->count;++i) {
        auto& layer=layers[j]->layers[i];
        float db=layer.volume;
        float gain=j==4 && db>0 ? powf(10,db/20) : dbGain725(db);
        auto* mix=sub_071aee0(m,layer.id,true,gain,j?fallback:gain);
        if (!mix) continue;
        auto* f=mix->info;
        if (j<=1) { f[1]=gain; f[7]=layer.focus; }
        if (!j || j==2) { f[2]=gain; f[8]=layer.focus; }
        if (j==3) { f[4]=gain; f[10]=layer.focus; }
        if (j==4) { f[3]=gain; f[9]=layer.focus; }
    }
    float step=at725<float>(m,0x13e4)/(duration<0 ? at725<float>(g_1629fa8,36):duration);
    float t=clamp725(at725<float>(l,12));
    bool immediate=flags725(m)&0x2000;
    for (auto it=map.Begin();it.node!=map.EndNode();map.Advance(it)) {
        auto& mix=it.node->value;
        auto* f=mix.info;
        f[0]=clamp725(f[4]<0?lerp725(f[1],f[2],t)*f[3]:f[4]);
        f[6]=f[10]<0?lerp725(f[7],f[8],t)*f[9]:f[10];
        float limit=deadline?step:clamp725(step);
        mix.value=immediate?f[0]:clamp725(mix.value+constrain725(f[0]-mix.value,-limit,limit));
        f[5]=immediate?f[6]:f[5]+constrain725(f[6]-f[5],-clamp725(step),clamp725(step));
    }
    flags725(m)&=~0x2000;
    static const U32 ids[]={0x50d7efe1,0x99399203,0x5967b1a2,0x713bd6ab};
    for (int i=0;i<4;++i) {
        auto* mix=ready725(m)?sub_071aee0(m,ids[i],false,0,0):nullptr;
        at725<float>(m,0x13c0+i*4)=mix?mix->value:1;
    }
}

struct Mask725 {
    U32* data;
    U32 count;
    explicit Mask725(U32 n) : data(nullptr),count(n) {
        Unk_AllocContext ctx={11};
        if (n) {
            U32 bytes=((n+31)/32)*4;
            data=(U32*)sub_0c812c0(bytes,&ctx,4);
            if (data) memset(data,0,bytes);
        }
    }
    void set(U32 n) { if (data && n<count) data[n/32]|=1u<<(n&31); }
    bool has(U32 n) const { return data && n<count && (data[n/32]&(1u<<(n&31))); }
};
static void renderBuses725(Arm725* m,const Mask725& added) {
    sub_070dc70(m);
    for (U32 i=0;i<at725<U32>(m,0xf60);++i) {
        if (!occupied725(m,0x110,i)) continue;
        auto* bus=(U8*)m+0x120+i*152;
        U64 id=at725<U64>(bus);
        if (!id) continue;
        U32 owner=at725<U32>(bus,16);
        bool main=id==at725<U64>(m,0x1bc8) && at725<U32>(bus,8)==at725<U32>(m,0x1bd0);
        if (owner) {
            auto* ref=at725<const void*>(bus,24);
            float gain=dbGain725(at725<float>(bus,48))*at725<float>(bus,60);
            U32 angle=U32(at725<float>(bus,64))%360;
            U32 width=U32(at725<float>(bus,68));
            sub_0d176c0(id,angle,width<360?width:360,ref?at725<U32>(ref,8):1,
                        (ref?at725<U32>(ref,76):0)|1,gain,0);
        }
        if (main || owner) {
            sub_0d20e10(id,at725<U32>(m,0x165c)?(U8*)m+0x165c:bus+32);
            if (owner && added.has(i)) sub_0d20d70(id,i);
        }
        auto& age=at725<int8_t>(bus,145);
        if (age<32) ++age;
    }
}
static void renderSounds725(Arm725* m) {
    auto* def=metadata725(0x54f92d0f);
    g_16243e1=!def;
    U32 count=def?at725<U32>(def):0;
    auto* ids=def?at725<const U32*>(def,8):nullptr;
    U32 capacity=at725<U32>(m,0xf60);
    Scores725 scores;
    sub_0705130(&scores,capacity);
    Mask725 requested(count),persistent(count);
    U32 time=at725<U32>(m,0x13d4);
    auto score=[&](U32 key,float value) {
        auto* ref=metadata725(key);
        if (ref) {
            at725<U32>(ref,52)=time;
            sub_07051b0(&scores,U64(ref),value);
        }
    };
    for (U32 i=0;i<384;++i) {
        if (!occupied725(m,0xf70,i)) continue;
        Sound725* p=slots725(m)+i;
        sub_071afc0(m,p);
        if (!p->params.m_88 || !p->params.m_90) continue;
        U32 flags=mode725(p),key=p->params.m_88[3];
        if (key) {
            if (auto* ref=metadata725(key)) {
                requested.set(at725<U32>(ref,4));
                if (flags&1024) persistent.set(at725<U32>(ref,4));
                at725<U32>(ref,84)=time;
            }
        } else {
            float distance=flags&1?0:at725<float>(p,0x1c0);
            for (int j=0;j<2;++j) {
                U32 env=at725<U32>(p,0x238+4*j);
                if (env) score(env,distance>1?1/distance:1);
            }
        }
        p->flags&=~0xc00ULL;
    }
    for (int i=0;i<2;++i) if (at725<bool>(m,0x1260+i)) {
        score(at725<U32>(m,0x1060+i*224),10);
        score(at725<U32>(m,0x1064+i*224),10);
    }
    I32 length;
    auto* list=sub_07053c0(&scores,&length);
    Mask725 added(capacity);
    if (list) {
        for (U32 i=0;i<capacity;++i) {
            auto* bus=(U8*)m+0x120+i*152;
            if (!at725<U64>(bus) || (bus[146]&2)) continue;
            U32 owner=at725<U32>(bus,16);
            auto* ref=owner?metadata725(owner):at725<const void*>(bus,24);
            if (ref && I32(time-at725<U32>(ref,owner?52:84))<10*at725<I32>(m,0x1280)) continue;
            BusHandle725 h=at725<BusHandle725>(bus);
            sub_07211b0(m,&h);
        }
        sub_0707e30();
        I32 available=0;
        for (U32 i=0;i<capacity;++i) if (!occupied725(m,0x108,i)) ++available;
        sub_0707e80();
        Mask725 active(count);
        for (U32 i=0;i<capacity;++i) {
            auto* bus=(U8*)m+0x120+i*152;
            auto* ref=at725<const void*>(bus,24);
            if (occupied725(m,0x110,i) && at725<U64>(bus) && !at725<U32>(bus,16) && ref)
                active.set(at725<U32>(ref,4));
        }
        I32 wanted=0,existing=0;
        for (U32 i=0;i<count;++i) {
            if (requested.has(i)) ++wanted;
            if (active.has(i)) ++existing;
        }
        for (U32 i=0;i<count && available>0 && existing<wanted && existing<I32(capacity);++i) {
            if (!requested.has(i) || active.has(i) || !metadata725(ids[i])) continue;
            BusHandle725 h;
            sub_07213a0(&h,m,ids[i],true,persistent.has(i),0,false);
            if (h.id) { --available; ++existing; }
        }
        for (I32 i=0;i<length && available>0;++i) {
            auto* ref=(const U8*)list[i].key;
            if (!ref || at725<void*>(ref,80) || !at725<void*>(ref,16)) continue;
            BusHandle725 h;
            sub_07213a0(&h,m,at725<U32>(ref,12),false,0,at725<U32>(ref),false);
            auto* bus=at725<U8*>(ref,80);
            if (bus && at725<int8_t>(bus,144)>=0) {
                added.set(bus[144]);
                --available;
            }
        }
    }
    renderBuses725(m,added);
}

// @func 0x00713930
void sub_0713930(Arm725* m) {
    if (!ready725(m)) {
        if (at725<U64>(m,0x1c00) || at725<U64>(m,0x1c08) || at725<U32>(m,0x1c14) ||
            (at725<U32>(m,0x1c18)&0xffff00ff)) {
            sub_0c84610(2);
            sub_0c84640("AudioManager: Audio manager is shut down.\n");
        }
        return;
    }
    sub_070a4b0(m);
    sub_070b2f0(m,false);
    if (at725<bool>(m,0x1c19)) {
        sub_0c84610(2);
        sub_0c84640("Slomo Audio Register State: %s\n",sub_0d0e4b0(59)?"ON":"OFF");
    }
    if (at725<bool>(m,0x1c1a)) visitGlobals725(m,true);
    if (at725<bool>(m,0x1c1b)) {
        sub_0c84610(2);
        sub_0c84640("Global Registers:\n");
        const int registers[]={1,2,50,51,52,53,54,55,59,60,61,62,63,64};
        for (auto i:registers) { sub_0c84610(2); sub_0c84640("  %02d: %4d\n",i,sub_0d0e4b0(i)); }
    }
    clocks725(m);
    visitGlobals725(m,false);
    updateOutputs725(m);
    voiceStats725(m);
    meters725(m);
    blendPresets725(m);
    renderSounds725(m);
    flags725(m)&=~8u;
    for (int i=0;i<2;++i) {
        at725<U8>(m,0x126e + i)=at725<U8>(m,0x126c+i);
        at725<U8>(m,0x126c+i)=0;
    }
    if (at725<bool>(m,0x1c28)) sub_0a42dd0();
}

// Per-voice render pass. Spatialization, filter curves and driver layouts are inferred.
static void notify725(Frame725& f) {
    auto* p=f.sound;
    if (!(f.flags&0x2000000) || p->state!=2 || (p->flags&0x40000)) return;
    p->flags|=0x40000;
    using Callback=void(*)(const char*,const char*,const Unk_Vec4&);
    auto fn=at725<Callback>(f.m,24);
    if (!fn || f.stream) return;
    auto* list=at725<void*>(&g_1524a70,72);
    const char* name=nullptr;
    for (U64 i=0;i<at725<U64>(list,72);++i) {
        auto* candidate=at725<const char**>(list,80)[i]+52;
        auto* suffix=strstr(candidate,"sound");
        if (suffix && !suffix[5]) { name=candidate; break; }
        if (!name) name=candidate;
    }
    if (name) fn(name,"",f.flat?at725<Unk_Vec4>(f.listener,64):at725<Unk_Vec4>(p,0x180));
}
static bool prepare725(Frame725& f) {
    auto* p=f.sound;
    auto* m=f.m;
    auto& h=at725<Unk_ProcessHandle>(p,0x160);
    auto* owner=Unk_ProcessFromHandle(h.m_pRec,h.m_id);
    f.player=player725(owner) || player725(parent725(owner));
    auto* mix=ready725(m)?sub_071aee0(m,f.cfg[1],false,0,0):nullptr;
    f.mix=mix?mix->value:1;
    f.focus=mix && !f.attached ? mix->info[5] : 1;
    if (owner && (p->flags&(1ULL<<40)) && at725<bool>(at725<void*>(&g_1524a70,16),50)
        && g_159a128 && f.player && g_159a128(0xacf2d55e,at725<Unk_ProcessHandleRec*>(owner,120),
                                            at725<U32>(owner,140),0)) {
        f.focus*=.33f;
        f.mix*=.33f;
    }
    if (f.focus<.0001f) f.focus=.0001f;
    f.level=f.params[0]*at725<float>(p,0x1b8);
    f.falloff=f.wet=1;
    if (!f.stream && p->state==1) {
        U32 sid=p->params.m_name[0]?sub_0be8610(0xb766a143,p->params.m_name,true):p->params.m_80;
        I32 status=sub_07357b0(sid,&f.bank,&f.index,false);
        if (status<0) destroySound725(m,p,true);
        if (status) return false;
    }
    return true;
}
static float attenuate725(float value,float lo,float hi,float exponent,bool inverse) {
    if (value>=hi) return 0;
    if (value<=lo) return 1;
    float t=(hi-value)/(hi-lo);
    if (inverse) t/=1+value-lo;
    return exponent==1 ? t : powf(t,exponent);
}
static void doppler725(Frame725& f,__m128 delta) {
    auto* p=f.sound;
    auto& pitch=at725<float>(p,0x1b4);
    if (f.params[1]<=0 && pitch==1) return;
    auto lv=at725<Unk_Vec4>(f.listener,96).m;
    auto v=at725<Unk_Vec4>(p,0x1a0).m;
    if (unset725(lv) || unset725(v)) return;
    auto dv=lv-v;
    float scale=f.params[1]*at725<float>(g_1629fa8,120);
    float speed=(dot725(delta,dv)>0?scale:-scale)*sqrtf(dot725(dv,dv));
    float previous=pitch;
    pitch=1-constrain725(speed/at725<float>(g_1629fa8,116),-.8f,.8f);
    f.pitchChanged=!(at725<U32>(f.m,0x126c)&0xff00ff) &&
                   __builtin_fabsf(pitch-previous)>=at725<float>(g_1629fa8,112);
    if (f.pitchChanged) at725<U32>(p,0x1b0)=at725<U32>(f.m,0x13d4);
}
static bool spatialize725(Frame725& f) {
    auto* p=f.sound;
    auto* l=f.listener;
    auto* q=f.params;
    if (f.flat) {
        f.width=q[25];
        if (f.flags&512) f.angle=wrap725((3.14159265f-atan2f(-at725<float>(l,112),-at725<float>(l,144)))*57.29578f);
        return true;
    }
    auto& source=at725<Unk_Vec4>(p,0x180);
    auto& center=at725<Unk_Vec4>(l,64);
    if (f.flags&4) {
        if ((_mm_movemask_ps(_mm_cmpeq_ps(source.m,center.m))&7)!=7) p->flags|=0x2000;
        source=center;
        at725<Unk_Vec4>(p,0x190)=sub_0c6e230(at725<Unk_Vec4>(l,144),at725<Unk_Vec4>(l,128),true);
        at725<Unk_Vec4>(p,0x1a0)=at725<Unk_Vec4>(l,96);
    }
    auto delta=(center.m-source.m)/_mm_set1_ps(f.focus);
    auto direction=f.player && !(p->flags&(1ull<<42)) ?
                   (at725<Unk_Vec4>(l,80).m-source.m)/_mm_set1_ps(f.focus) : delta;
    auto pos=delta;
    if (!(f.flags&4) && q[23]!=0)
        pos+=(at725<Unk_Vec4>(l,32).m-center.m)*_mm_set1_ps(clamp725(q[23])/f.focus);
    float distance=f.distance=sqrtf(dot725(pos,pos));
    float height=__builtin_fabsf(pos[1]);
    float range=f.attached?at725<float>(p,0x25c):q[19];
    if (!(f.flags&0x800) && (!__builtin_isfinite(distance) || distance>=range+3 || (q[20]>0 && height>=q[20]+3))
        && p->state!=4) {
        if (p->state==1) {
            if (!(f.flags&16) && at725<I32>(f.m,0x1c20)>=2) sub_0722c70(f.m,p);
            destroySound725(f.m,p,true);
            return false;
        }
        if (p->voice) sub_0d11890(p->voice,false);
        p->state=4;
    }
    doppler725(f,delta);
    auto unit=normalized725(direction);
    float x=dot725(direction,at725<Unk_Vec4>(l,112).m);
    float z=dot725(direction,at725<Unk_Vec4>(l,144).m);
    f.angle=wrap725((3.14159265f-atan2f(x,z))*57.29578f);
    float elevation=asinf(constrain725(dot725(unit,at725<Unk_Vec4>(l,128).m),-1,1));
    f.elevation=clamp725((__builtin_fabsf(elevation)-.78539816f)/.78539816f);
    I32 mode=at725<int8_t>(f.cfg,24);
    float exponent=at725<float>(f.cfg,32);
    if (!__builtin_isfinite(exponent)) exponent=at725<float>(g_1629fa8,48);
    auto attenuation=[&](float power) {
        float a=attenuate725(distance,q[17],range,q[21]*power,mode!=1);
        if (mode==2 && distance>q[17] && distance<range) {
            float mid=clamp725(q[15]/100),band=q[16]/200;
            float b=attenuate725(distance,q[17],range,q[22]*power,false);
            a=lerp725(a,b,clamp725(((distance-q[17])/(range-q[17])-mid+band)/(2*band)));
        }
        return a;
    };
    f.falloff=attenuation(1);
    f.wet=attenuation(exponent);
    f.level*=f.falloff;
    if (q[20]>0) f.level*=attenuate725(height,q[18],q[20],q[21],mode==0);
    float width=lerp725(q[27],q[25],attenuate725(distance,q[24],q[26],q[28],false));
    f.width=width>at725<float>(f.m,0x1658)?width:at725<float>(f.m,0x1658);
    return true;
}

static Regions725 sourceRegions725(Frame725& f,const Regions725& listener,float& scale) {
    auto* p=f.sound;
    Regions725 r={};
    if (f.flat && !f.cfg[2]) return r;
    if (p->flags&0x2000) {
        p->flags&=~0x2000ull;
        if (f.cfg[2]) {
            r.first=const_cast<void*>(metadata725(f.cfg[2]));
            r.a=r.first?at725<U32>(r.first):0;
        } else r=regions725(&at725<Unk_Vec4>(p,0x180));
        scale=r.first?at725<float>(r.first,48):1;
        f.indoor=r.first?at725<float>(r.first,40):0;
        if (r.portal && r.first && r.second) {
            scale=lerp725(scale,at725<float>(r.second,48),r.blend);
            f.indoor=lerp725(f.indoor,at725<float>(r.second,40),r.distance);
        }
        p->flags=(p->flags&~0xc000ull)|(r.portal?0x4000:0)|(r.portal && r.type==3?0x8000:0);
        at725<float>(p,0x248)=scale;
        at725<float>(p,0x24c)=f.indoor;
    } else {
        r.a=at725<U32>(p,0x238);
        r.b=at725<U32>(p,0x23c);
        r.first=const_cast<void*>(metadata725(r.a));
        r.second=const_cast<void*>(metadata725(r.b));
        r.distance=at725<float>(p,0x240);
        r.blend=at725<float>(p,0x244);
        r.portal=p->flags&0x4000;
        scale=at725<float>(p,0x248);
        f.indoor=at725<float>(p,0x24c);
    }
    alignRegions725(listener,r);
    at725<U32>(p,0x238)=r.a;
    at725<U32>(p,0x23c)=r.b;
    at725<float>(p,0x240)=r.distance;
    at725<float>(p,0x244)=r.blend;
    return r;
}
static float cone725(__m128 axis,__m128 vector,float inner,float outer) {
    float angle=acosf(constrain725(dot725(axis,normalized725(vector)),-1,1))*57.29578f;
    return outer-inner>1.1920929e-7f ? clamp725((angle-inner)/(outer-inner)):0;
}
static float filterVoice725(Frame725& f,const Regions725& l,const Regions725& s) {
    auto* p=f.sound;
    auto* q=f.params;
    float bands[]={1,1,1};
    bool probes=!f.flat && !(f.flags&8);
    bool occluded=probes && !(f.flags&64);
    if (occluded || (probes && !(f.flags&128))) {
        const float* filters[]={coupling725(f.m,s.first,l.first,0),coupling725(f.m,s.second,l.first,1),
                                coupling725(f.m,s.first,l.second,2),coupling725(f.m,s.second,l.second,3)};
        float open=0;
        if (occluded) {
            bool direct=f.flags&32;
            float obstruction=at725<float>(p,0x284);
            float ray=(at725<U32>(p,0x280)&(direct?1:2)) && obstruction>=0 && obstruction<.999f ? 0:1;
            float indirect=direct?1:at725<float>(p,0x288);
            float coverage=1-lerp725(indirect,ray,direct?1:clamp725(q[3]));
            open=q[5]<q[6]?1-clamp725((coverage-q[5])/(q[6]-q[5])):1;
            U32 id=0xea4d18e0;
            if ((l.blend>=.5f?l.b:l.a)==id && (s.blend>=.5f?s.b:s.a)!=id) open=0;
        }
        for (int i=0;i<3;++i) {
            float base=1,wall=1;
            if (!(f.flags&128)) base=clamp725(bilinear725(filters,i+1,s.blend,l.blend));
            if (occluded) wall=clamp725(bilinear725(filters,i+4,s.distance,l.distance));
            bands[i]=lerp725(base<wall?base:wall,1,open);
        }
    }
    if (f.flat && f.cfg[2]) {
        auto* area=metadata725(f.cfg[2]);
        float open=at725<float>(f.listener,16);
        if (!area || !(at725<U8>(area,56)&1) || at725<bool>(f.m,0x1bfd))
            open=l.first==area?1-l.blend:l.second==area?l.blend:0;
        for (int i=0;i<3;++i) bands[i]=lerp725(at725<float>(g_1623e58,16+i*4),1,clamp725(open));
    }
    if (!f.flat) {
        auto source=at725<Unk_Vec4>(p,0x180).m;
        auto delta=at725<Unk_Vec4>(f.listener,64).m-source;
        if (f.flags&0x200000) {
            Unk_Vec4 x,y,z;
            axes725(at725<Unk_Vec4>(p,0x190).m,x,y,z);
            float t=cone725(z.m,delta,q[7],q[8]);
            bands[0]*=lerp725(q[9],q[10],t);
            for (int i=1;i<3;++i) {
                float v=lerp725(q[9+2*i],q[10+2*i],t);
                if (v<bands[i]) bands[i]=v;
            }
        }
        if (!(p->flags&(1ull<<43))) {
            auto* lens=&at725<float>(f.listener,200);
            if (at725<I32>(f.m,0xa8)==1 && at725<float>(g_1629fa8,0x43c)<180)
                lens=&at725<float>(g_1629fa8,0x43c);
            if (lens[0]<180) {
                float t=cone725(at725<Unk_Vec4>(f.listener,144).m,-delta,lens[0],lens[1]);
                for (int i=0;i<3;++i) bands[i]*=lerp725(1,lens[2+i],t);
            }
        }
        bool lowPass=!(f.flags&0x108);
        at725<U32>(f.update,0x88)=lowPass;
        at725<float>(f.update,0x8c)=lowPass?1:0;
        at725<float>(f.update,0x90)=lowPass ? 25000/(1+f.distance/100):1000;
        at725<float>(f.update,0x94)=lowPass?.15f:20;
        f.update[0x54]|=8;
    }
    sub_0710d90(f.update+0xc4,bands[1],bands[2]);
    return bands[0];
}
static void gains725(Frame725& f) {
    auto* m=f.m;
    auto* p=f.sound;
    auto* l=f.listener;
    Regions725 listener={};
    listener.a=at725<U32>(l,160);
    listener.b=at725<U32>(l,164);
    if (listener.a) listener.first=const_cast<void*>(metadata725(listener.a));
    if (listener.b) listener.second=const_cast<void*>(metadata725(listener.b));
    listener.distance=at725<float>(l,8);
    listener.blend=at725<float>(l,12);
    float scale=1;
    auto source=sourceRegions725(f,listener,scale);
    bool affected=!(f.flags&0x4000000) && at725<U8>(f.cfg,27)!=1;
    switch (p->params.m_80) {
        case 0x4e70ad04: f.level*=at725<float>(m,0x1300); break;
        case 0x1020fe1a: f.level*=at725<float>(m,0x1304); break;
        case 0x3e170452: f.level*=at725<float>(m,0x1334); break;
        case 0x7c72c2c9: f.level*=at725<float>(m,0x1308); break;
        case 0xbef83043: f.level*=at725<float>(m,0x130c); break;
    }
    float rate=at725<float>(m,48)*(affected?at725<float>(m,52):1);
    f.pitch=at725<float>(p,0x1bc);
    if (rate<.9999f || rate>1.0001f) f.pitch+=1200*_FLog(rate,-1);
    float shift=at725<float>(p,0x1b4);
    if (shift!=1) f.pitch+=1200*_FLog(shift,-1);
    f.mix*=at725<float>(m,0x137c+4*at725<int8_t>(f.cfg,25));
    at725<float>(p,0x1c0)=f.distance;
    at725<U32>(f.update)=0x120;
    at725<U32>(f.update,4)=0x20;
    at725<U32>(f.update,0x54)=0x4800;
    float gain=clamp725(f.level*f.mix)*filterVoice725(f,listener,source);
    if (at725<bool>(m,0x1bfa) || (p->flags&0x80000)) gain=0;
    else if (affected) gain*=at725<float>(m,f.flags&0x8000000?0x13cc:0x13c8);
    if (!f.flat || f.cfg[2] || f.cfg[3]) {
        float maximum=0;
        float volume=clamp725(f.mix*f.params[0]*at725<float>(p,0x1b8));
        sub_0724ae0(m,f.update+0x54,p,f.flags,&maximum,f.distance,f.wet,volume,scale,f.indoor);
        if (!f.flat) gain*=maximum;
    }
    at725<float>(f.update,0xc0)=at725<float>(f.update,0xe4)=gain;
}

static I32 pitchUnits725(float cents) {
    return limit725(I32(cents*1536/1200),-0x1e00,0x1e00);
}
static void controls725(Frame725& f) {
    auto* p=f.sound;
    auto* m=f.m;
    auto* out=f.update;
    auto& mask=at725<U32>(out,4);
    if (p->flags&0x800000) {
        at725<U8>(p,0x1f7)=limit725(I32(127*f.indoor),0,127);
        p->flags|=0x80000000;
    }
    if (f.flags&0x20000) sub_07224f0(m,p->id,g_1623e48,1-f.falloff);
    if (f.flags&0x40000) sub_07224f0(m,p->id,g_1623e4c,f.width/360);
    if (f.flags&0x80000) sub_07224f0(m,p->id,g_1623e50,f.indoor);
    auto v=at725<Unk_Vec4>(p,0x1a0).m;
    if ((f.flags&0x1000) && !unset725(v)) sub_07224f0(m,p->id,g_1623e54,sqrtf(dot725(v,v))/30);
    mask|=8;
    U32 angle=U32(f.angle)%360;
    at725<U32>(out,28)=angle;
    if (angle>=90 && angle<=270) angle=(540-angle)%360;
    bool stereo=at725<U32>(m,0xa8)==1;
    if (stereo && (p->flags&(3ull<<41))) {
        if (angle<180 && angle>=at725<U32>(m,0x1730)) angle=at725<U32>(m,0x1730);
        else if (angle>=180 && angle<=at725<U32>(m,0x171c)) angle=at725<U32>(m,0x171c);
        at725<U32>(out,28)=angle;
    }
    if (!f.flat && !(f.flags&0x400000)) {
        float width=constrain725(f.width,0,360);
        if (f.elevation*360>width) width=f.elevation*360;
        if (stereo) {
            float adjusted=angle;
            if (width>30) {
                float centered=wrap725(lerp725(wrap725(angle+90),90,clamp725((width-90)/180))-90);
                adjusted=lerp725(float(angle),centered,clamp725((width-30)/150));
            }
            at725<U32>(out,28)=U32(adjusted)%360;
        }
        mask|=16;
        at725<U32>(out,32)=U32(width);
    }
    if (I32(at725<U32>(m,0x13d4)-at725<U32>(p,0x1b0))/float(at725<I32>(m,0x1280))>=at725<float>(g_1629fa8,108)) {
        mask|=1;
        at725<I32>(out,36)=pitchUnits725(f.pitch);
    }
    for (U32 j=0;j<8;++j) if (p->flags&(1ull<<(24+j))) {
        mask|=1u<<(16+j);
        out[44+j]=at725<U8>(p,0x1f0+j);
    }
    if (p->flags&32) { memcpy(out+0x98,(U8*)p+0x260,16); out[0x54]|=16; }
    if (p->flags&64) { memcpy(out+0x78,(U8*)p+0x270,16); out[0x54]|=4; }
    at725<void*>(out,56)=&f.variables;
    for (U32 j=0;j<8;++j) {
        U64 bit=1ull<<(32+j);
        if (!(p->flags&bit)) continue;
        mask|=0x2000000;
        auto& e=f.variables.entries[f.variables.count++];
        e.key=at725<U32>(p,0x218+4*j);
        float value=at725<float>(p,0x1f8+4*j);
        e.value=value<.99f?value:.99f;
        p->flags&=~bit;
    }
}
static void fades725(Sound725* p) {
    if (p->flags&256) {
        sub_0d15400(p->voice,32,clamp725(at725<float>(p,0x250)),0);
        p->flags&=~256ull;
    }
    if (p->flags&512) {
        float duration=at725<float>(p,0x258);
        if (duration>0) sub_0d15400(p->voice,32,clamp725(at725<float>(p,0x254)),duration);
        p->flags&=~512ull;
    }
}
static I32 route725(U32* cfg) {
    I32 code=at725<int8_t>(cfg,29);
    if (code>=1 && code<=3) return code-1;
    if (code==4 || code==64) return 3;
    if (code==68) return 0x20000;
    return code==127?2:-2;
}
static void startStream725(Frame725& f) {
    auto* p=f.sound;
    alignas(16) U8 settings[0x2b8]={},request[0x40]={};
    U8 type=at725<U8>(f.cfg,27);
    settings[4]=type;
    settings[5]=at725<U8>(f.cfg,28);
    at725<float>(settings,8)=1;
    at725<U32>(settings,12)=0xdfe080ff;
    if (p->flags&16) {
        settings[16]=4;
        memcpy(settings+20,(U8*)p+0x1c8,24);
        p->flags&=~16ull;
    }
    memcpy(settings+0x198,f.update,sizeof(f.update));
    at725<I32>(request,20)=at725<int8_t>(p->flags&128?(void*)p:f.cfg,p->flags&128?0x1ef:26);
    p->flags&=~128ull;
    if (p->flags&0x400000) {
        at725<float>(request,32)=at725<float>(p,0x334);
        p->flags&=~0x400000ull;
    }
    at725<I64>(request,40)=I64(int8_t(type));
    settings[0]=1;
    if (f.flags&0x1000000) settings[0]|=2;
    U32 directory=2;
    if (type==2 || type==3) { directory=4; settings[0]|=16; }
    if (type==1) directory=3;
    if (directory!=2) settings[0x1a0]|=64;
    if (f.flags&0x100000) settings[0]|=16;
    DriverGuard725 guard;
    char path[1024];
    p->voice=0;
    if (!p->params.m_name[0] || sub_0707190(f.m,path,sizeof(path),p->params.m_name,directory,nullptr,nullptr)<=0)
        return;
    at725<const char*>(request)=path;
    p->voice=sub_0db1c80(request,settings,route725(f.cfg));
    if (p->voice) {
        fades725(p);
        if (!(p->flags&4)) sub_0d11350(p->voice);
    }
}
static void startVoice725(Frame725& f) {
    auto* p=f.sound;
    at725<float>(f.update,24)=1;
    at725<U32>(f.update,4)|=4;
    if (f.stream) startStream725(f);
    else {
        if (f.flags&0x100000) { f.update[8]|=4; f.update[7]|=1; }
        bool streaming=sub_0d130e0(f.bank,I16(f.index))!=0;
        if (streaming) p->flags|=0x10000;
        bool defer=streaming && (f.flags&0x2000000);
        if (defer && (p->flags&4)) { f.update[8]|=2; f.update[7]|=1; }
        DriverGuard725 guard;
        I32 route=route725(f.cfg);
        if (!streaming && (p->params.m_80==0x7e47877d || p->params.m_80==0xa7d6089a)) route=-2;
        p->voice=sub_0d11450(f.bank,I16(f.index),f.update,route);
        if (p->voice) {
            fades725(p);
            if ((p->flags&4) && !defer) sub_0d113f0(p->voice);
        }
    }
    p->state=2+((p->flags>>2)&1);
    p->flags&=~4ull;
}
static U32 driverStream725(U32 voice) {
    DriverGuard725 guard;
    auto* rec=sub_0d66390(voice);
    if (!rec) return 0;
    U32 id=at725<U32>(rec);
    return (id&0x1f000000)==0x4000000?id:sub_0d13000(voice,0);
}
static void updateVoice725(Frame725& f) {
    auto* p=f.sound;
    if (!p->voice) return;
    if ((p->flags&16) && f.stream) {
        U8 channels[196]={4};
        memcpy(channels+4,(U8*)p+0x1c8,24);
        sub_0db4af0(p->voice,channels,6);
        p->flags&=~16ull;
    }
    sub_0d11c50(p->voice,f.update);
    if (p->flags&128) {
        sub_0db3b40(p->voice,at725<int8_t>(p,0x1ef));
        p->flags&=~128ull;
    }
    if (p->flags&0x400000) {
        sub_0db43b0(p->voice,at725<float>(p,0x334));
        p->flags&=~0x400000ull;
    }
    U8 type=at725<U8>(f.cfg,27);
    if (f.stream && (type==2 || type==3 || type==5)) {
        sub_0db4240(p->voice,1,1);
        at725<float>(p,0x330)=0;
    } else if (f.flags&0x100000) {
        if (U32 stream=driverStream725(p->voice)) sub_0db4240(stream,1,1);
        at725<float>(p,0x330)=0;
    }
    fades725(p);
    if (f.pitchChanged) sub_0d148e0(p->voice,pitchUnits725(f.pitch),0,at725<float>(g_1629fa8,108));
}
static void voiceDebug725(Frame725& f) {
    auto* p=f.sound;
    auto* m=f.m;
    if (!at725<bool>(m,0x1c03) && !(flags725(m)&8)) return;
    const char* name=sub_0722c70(m,p);
    float db=0,position=0;
    if (p->voice && at725<U16>(m,0x1c04)) db=meterDb725(clamp725(sub_0705470(p->voice)));
    if (p->voice && f.stream) {
        if (U32 id=driverStream725(p->voice)) {
            sub_0db3740(id,&position,0);
            auto& count=at725<I32>(p,0x1c4);
            if (at725<bool>(m,0x1c07) && count<0) {
                U32 ready=0,total=0;
                if (sub_0db3ca0(id,&ready,&total,0,0,0)==id && ready) count=total;
            }
        }
    }
    sub_0c84610(2);
    sub_0c84640("0x%08x %c %-20s vol:%7.2fdB distance:%.2f angle:%.1f focus:%.1f pitch:%.1f pos:%.2f\n",
                p->id,at725<bool>(m,0x1264)?'0'+at725<U8>(p,14):' ',name,db,f.distance,f.angle,f.width,f.pitch,position);
    if (at725<bool>(m,0x1c18)) {
        sub_0c84640("wet:%3.2f  indoor:%3.2f  aux sends: 0:%3.2f@%1u  1:%3.2f@%1u  2:%3.2f@%1u\n",
                    f.wet,f.indoor,at725<float>(p,0x1e0),at725<U8>(p,0x1ec),at725<float>(p,0x1e4),at725<U8>(p,0x1ed),
                    at725<float>(p,0x1e8),at725<U8>(p,0x1ee));
        sub_0c84640("dry:%3.2f filter:%u q:%.2f freq:%.2f\n",at725<float>(f.update,0xc0),
                    at725<U32>(f.update,0xc4),at725<float>(f.update,0xd0),at725<float>(f.update,0xcc));
    }
}

// @func 0x0071afc0
void sub_071afc0(Arm725* m,Sound725* p) {
    if (!ready725(m) || !p->id) return;
    auto* first=slots725(&g_1622210);
    if (p<first || p>first+384 || !valid725(p) || (p->state!=1 && (!p->voice || !sub_0d113b0(p->voice)))) {
        destroySound725(m,p,true);
        return;
    }
    Frame725 f={};
    f.m=m;
    f.sound=p;
    f.cfg=p->params.m_88;
    f.params=(float*)p->params.m_90;
    f.flags=mode725(p);
    f.flat=f.flags&1;
    f.stream=f.flags&0x400;
    f.attached=!f.flat && (p->flags&1);
    if (p->state==1 && !(p->flags&(f.flat?0x400:0x800))) return;
    U32 index=at725<U32>(m,0x1268);
    if (!(f.flags&5) && at725<bool>(m,0x1264)) {
        float nearest=__FLT_MAX__;
        for (U32 i=0;i<2;++i) if (at725<bool>(m,0x1260+i)) {
            float d=distanceSquared725((U8*)p+0x180,(U8*)m+0x1000+i*224);
            if (d<nearest) { index=i; nearest=d; }
        }
    }
    at725<U8>(p,14)=index;
    f.listener=(U8*)m+0xfc0+index*224;
    notify725(f);
    if (!prepare725(f) || !spatialize725(f)) return;
    gains725(f);
    controls725(f);
    if (p->state==1) startVoice725(f);
    else updateVoice725(f);
    p->flags&=0xffffff0000ffff9full;
    voiceDebug725(f);
}
