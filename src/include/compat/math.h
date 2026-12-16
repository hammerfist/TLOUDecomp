// Minimal <math.h> for reconstructed code (project-written; see README.md).
//
// The game imports Dinkumware's internal float helpers from libc.prx (NID-verified
// names): _FSin(x, q) computes sin(x) for q == 0 and cos(x) for q == 1, and
// _FLog(x, base) computes log(x) for base 0.  The image never calls sinf/cosf/logf
// directly: every call site calls _FSin/_FLog, which is what the SDK's inline
// sinf/cosf/logf expand to (INFERRED from the call shapes, e.g. 0xc6ff95).
// The wrappers below reproduce those calls.
#ifndef COMPAT_MATH_H
#define COMPAT_MATH_H

#ifdef __cplusplus
extern "C" {
#endif

// libc::_FSin (nid-hash).  Every call in the image (1465 calls, 235 TUs) passes
// esi = 0 as a third integer argument (sin: edi 0, esi 0; cos: edi 1, esi 0).
// UNRESOLVED: meaning of the third parameter.  It defaults to 0 in C++ so that
// direct two-argument calls pass it as the original does.
#ifdef __cplusplus
float _FSin(float x, unsigned int qoff, int flag = 0);
#else
float _FSin(float x, unsigned int qoff, int flag);
#endif
float _FLog(float x, int baseoff);         // libc::_FLog (nid-hash)
float acosf(float x);                      // libc::acosf (nid-hash)
float asinf(float x);                      // libc::asinf (nid-hash, PLT 0x10861a0)
float atan2f(float y, float x);            // libc::atan2f (nid-hash, PLT 0x1086170)
float atanf(float x);                      // libc::atanf (PLT 0x10861b0; play-5)
float fmodf(float x, float y);             // libc::fmodf (PLT 0x1086110)
float expf(float x);                       // libc::expf (PLT 0x1086370)
float powf(float x, float y);              // libc::powf (PLT 0x1085fc0)
float exp2f(float x);                      // libc::exp2f (PLT 0x1086380; render-46)
float tanf(float x);                       // libc::tanf (PLT 0x10861e0; render-1)
double fmod(double x, double y);           // libc::fmod (PLT 0x1085ea0; render-90)

#ifdef __cplusplus
}
#endif

static inline float sinf(float x) { return _FSin(x, 0, 0); }
static inline float cosf(float x) { return _FSin(x, 1, 0); }
static inline float logf(float x) { return _FLog(x, 0); }
static inline float sqrtf(float x) { return __builtin_sqrtf(x); }   // vsqrtss
static inline float floorf(float x) { return __builtin_floorf(x); } // vroundss 9
static inline float fabsf(float x) { return __builtin_fabsf(x); }   // vandps with 0x7fffffff

// Library declaration only: the compiler expands it inline (vroundss mode 10, e.g. 0x84d7e6).
#ifdef __cplusplus
extern "C" float ceilf(float x);
#else
float ceilf(float x);
#endif

#endif // COMPAT_MATH_H
