// unk/gnmx.h: interface of the prebuilt Gnmx library as called from ndlib/render/ndgi.
//
// NOT an original header.  Owner: render-1.  Scope: TUs 1824, 1829 and 1848 (prebuilt SDK code,
// 0xdd0810..0xe06c7e; TU 1829's path string is .../target/src/gnmx/gfxcontext.cpp, the other two
// have none).  Not reconstructed (root AGENTS.md: SDK code gets interfaces only).  Every function
// keeps its placeholder name; parameter types come from the register use of the ndgi callers
// (ndgi-orbis-device-context.cpp, TU 1312) and are [I] unless tagged.
#ifndef UNK_GNMX_H
#define UNK_GNMX_H

#include <stdint.h>

struct Unk_GnmxGfxContext;   // receiver of the TU 1848 calls: the ndgi device context itself (+0x000)
struct Unk_Gnmx1824;         // receiver of the TU 1824 calls: the member at device context +0x2e8

// TU 1848.
void* sub_0dfbcb0(Unk_GnmxGfxContext* p, uint32_t size, uint32_t a);   // returns writable memory [V 0xb2ec67]
void  sub_0dfcaf0(Unk_GnmxGfxContext* p, void* q, uint32_t a, uint32_t b, uint32_t c);
void  sub_0dfcf40(Unk_GnmxGfxContext* p, uint32_t a, void* q, uint32_t b);
void  sub_0dfa630(Unk_GnmxGfxContext* p, uint32_t a);
void  sub_0df9fa0(Unk_GnmxGfxContext* p, uint32_t a);
void  sub_0df9ef0(Unk_GnmxGfxContext* p, uint32_t a);
void  sub_0df9fd0(Unk_GnmxGfxContext* p, uint32_t a);
void  sub_0df9f70(Unk_GnmxGfxContext* p, uint32_t a, uint32_t b);
void  sub_0dfc440(Unk_GnmxGfxContext* p, uint32_t a);
void  sub_0dfc320(Unk_GnmxGfxContext* p, uint32_t a);
void  sub_0dfbb30(Unk_GnmxGfxContext* p, uint32_t a);
void  sub_0dfbc40(Unk_GnmxGfxContext* p, uint32_t a);
void  sub_0dfc2a0(Unk_GnmxGfxContext* p, uint32_t a);
void  sub_0dfccf0(Unk_GnmxGfxContext* p, uint32_t a, uint32_t b, uint32_t c);
void  sub_0dfcff0(Unk_GnmxGfxContext* p, uint32_t a, uint32_t b);
void  sub_0dfc9a0(Unk_GnmxGfxContext* p, uint32_t a, uint32_t b, void* q, uint32_t c, uint32_t d,
                  uint32_t e, uint32_t f);

// TU 1848: blend.
void  sub_0df9e90(Unk_GnmxGfxContext* p, uint32_t target, uint32_t control);   // per render target 0..7
void  sub_0df9ec0(Unk_GnmxGfxContext* p, float r, float g, float b, float a);
void  sub_0df9e50(Unk_GnmxGfxContext* p, uint32_t mask);

// TU 1843 (no path string).
void  sub_0df50a0(uint32_t* p, bool enable);   // bit 30 of *p = enable, other bits kept [V 0xdf50a0]

// TU 1824.
void  sub_0dd2ea0(Unk_Gnmx1824* p, uint32_t stage, uint32_t a, uint32_t b, void* q);
void  sub_0dd3670(Unk_Gnmx1824* p, uint32_t stage, void* q, uint32_t dwords);
void  sub_0dd21d0(Unk_Gnmx1824* p, uint32_t stage, uint32_t slot, void* q);   // one constant buffer
void  sub_0dd19b0(Unk_Gnmx1824* p, uint32_t stage, uint32_t slot, void* q);   // one sampler

#endif // UNK_GNMX_H
