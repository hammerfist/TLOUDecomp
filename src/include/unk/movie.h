// Movie player (shared/src/gamelib/render/gui/movie-player-shared.cpp TU 854,
// movie-player.cpp TU 855).  NOT an original header.  Owner: o55-gmov-1.
// Tags: [V] access verified in the machine code (address given), [I] inferred role,
// [N] name from image text (assert expressions, format strings).
//
// One instance, g_164b790 (.bss), constructed by sub_083d9b0 from the TU 855 static
// initialiser and destroyed at exit by sub_083dd40.  The class is polymorphic
// (vtable vt_14e42e0, 16 slots, no RTTI, no virtual destructor).  The movie catalogue
// (movies found in <root>/movie1, subtitles.txt, camera.txt, texture.txt) is filled by
// TU 854; decoding/streaming state (from +0x2a428) belongs to TU 855.
#ifndef UNK_MOVIE_H
#define UNK_MOVIE_H

#include <stddef.h>
#include <stdint.h>

#include "unk/startup.h"          // g_1524a70
#include "unk/process-handle.h"   // Unk_ProcessHandle
#include <x86intrin.h>
#include "unk/simd-vec.h"   // Unk_Vec4
#include "../../shared/corelib/system/platform/thread-ps4.h"                // Unk_Thread
#include "../../shared/corelib/system/platform/condition-variable-ps4.h"    // Unk_Mutex, Unk_ConditionVariable

// Subtitle line of subtitles.txt ('%s %i %i').  12 bytes.                    [V 0x83b65a]
struct Unk_MovieSubtitle
{
    uint32_t m_sid;      // +0x00 StringToStringId(line name)
    uint32_t m_start;    // +0x04 first frame (compared unsigned, 0x83cc10)
    uint32_t m_end;      // +0x08 end frame (exclusive)
};

// Camera location of camera.txt ('%i %f %f %f %f %f %f %f').  0x30 bytes.   [V 0x83bdbd]
struct Unk_MovieCamLoc
{
    float   m_pos[4];    // +0x00 three floats; lane 3 holds the second float as compiled
    float   m_rot[4];    // +0x10 four floats [I] quaternion
    int32_t m_frame;     // +0x20
    int32_t pad_24[3];
};

// Rain override of camera.txt ('rain %i %f').  8 bytes.                      [V 0x83c290]
struct Unk_MovieRainOverride
{
    float   m_value;     // +0x00
    int32_t m_frame;     // +0x04
};

// 'header %s %f' of camera.txt.  8 bytes.                                    [V 0x83c219]
struct Unk_MovieHeader
{
    uint32_t m_sid;      // +0x00
    uint16_t m_frame;    // +0x04 (int)(seconds * 29.97f)
    uint16_t pad_06;
};

// One movie of the catalogue.  0x300 bytes (memset in ScanForMovieFolder).
struct Unk_MovieEntry
{
    uint32_t               m_sid;            // +0x000 StringToStringId(file base name)
    uint32_t               m_numSubs;        // +0x004 [V 0x83b648]
    Unk_MovieSubtitle     *m_pSubs;          // +0x008 [V 0x83b775]
    uint32_t               m_subsEnd;        // +0x010 largest subtitle end frame [V 0x83b6ad]
    uint32_t               m_numComSubs;     // +0x014 subtitles of '<movie>-com' [V 0x83b511]
    Unk_MovieSubtitle     *m_pComSubs;       // +0x018 [V 0x83b6dd]
    uint32_t               m_comSubsEnd;     // +0x020 [V 0x83b694]
    uint32_t               m_numCamLocs;     // +0x024 [V 0x83bdd5]
    Unk_MovieCamLoc       *m_pCamLocs;       // +0x028 [V 0x83bf2c]
    uint64_t               m_size2d;         // +0x030 file size [V 0x83b1a1, AddMovie]
    uint64_t               m_size3d;         // +0x038 file size of '<movie>-3d' [V 0x83b108]
    uint32_t               m_numCache;       // +0x040 [V 0x83c085]
    uint32_t               pad_044;
    const char            *m_cache[32];      // +0x048 'cache %s' names (in the shared name buffer)
    char                   m_pathFormat[32]; // +0x148 format of the file path ('%s/movie1/%s') [V 0x83b26e]
    uint32_t               m_numMixers;      // +0x168 [V 0x83c13f]
    uint32_t               m_mixerSid[8];    // +0x16c 'mixer %i %s' name
    int32_t                m_mixerValue[8];  // +0x18c 'mixer %i %s' integer
    float                  m_duckA[8];       // +0x1ac 'duck %i %i %f %f' first float
    float                  m_duckB[8];       // +0x1cc second float
    int32_t                m_duckC[8];       // +0x1ec second integer
    int32_t                m_duckD[8];       // +0x20c first integer
    uint32_t               m_numDucks;       // +0x22c
    Unk_MovieHeader        m_headers[2];     // +0x230
    uint32_t               m_numHeaders;     // +0x240
    uint32_t               m_numRain;        // +0x244
    Unk_MovieRainOverride *m_pRain;          // +0x248
    uint32_t               m_numLevels;      // +0x250 texture.txt 'level %s' [V 0x83b9c8]
    uint32_t               m_levels[8];      // +0x254
    uint32_t               m_numActors;      // +0x274 texture.txt 'actor %s' [V 0x83ba9f]
    uint32_t               m_actors[32];     // +0x278
    int32_t                m_ext;            // +0x2f8 file type 1 m2v, 2 divx, 3 mp4, 4 bsf [V 0x83b249]
    uint8_t                m_has2d;          // +0x2fc [V 0x83b189]
    uint8_t                m_has3d;          // +0x2fd [V 0x83b0f0]
    uint8_t                pad_2fe[2];
};

// Entry of movies.dc returned by sub_0bc4d50 (DC module g_1524a70.field_00 +0x2f94).
// Only the members read by TUs 854/855.  Layout [V], roles [I].
struct Unk_MovieDcEntry
{
    uint8_t     pad_00[8];
    const char *m_name;      // +0x08 movie file base name / sound name [V 0x83aa12]
    uint32_t    m_key;       // +0x10 speech key printed with %X [V 0x83c7a9]
    uint32_t    m_comKey;    // +0x14 key used when the '-com' variant is selected [V 0x83c7a2]
    uint8_t     pad_18[4];
    uint32_t    m_flags;     // +0x1c bit 8: sound is an sfx stream named m_name [V 0x83c76e]
    uint8_t     pad_20[0xc];
    uint32_t    m_2c;        // +0x2c copied to Unk_MoviePlayer::m_2a44c [V 0x83c74d]
    uint8_t     pad_30[8];
    uint32_t    m_soundRef;  // +0x38 id of another entry holding the keys [V 0x83c777]
};

struct Unk_WindowContext;   // unk/ndlib-io.h
struct Unk_StreamingState;  // unk/ndlib-io.h

// Decoded video frame (30 of them, 0x88 bytes each, at Unk_MoviePlayer +0x2a7f0).  The
// asserts name a member 'm_pictureInfo' with 'isValid' and 'attachedData' (the video
// decoder's picture info); its start offset inside the frame is UNRESOLVED, so the two
// members are declared at their frame offsets.                              [V 0x83e110]
struct Unk_MovieDecodedFrame
{
    uint8_t   pad_00[8];
    void     *m_pLuma;            // +0x08 copied to the frame output [V 0x83e24c]
    uint8_t   pad_10[0x10];
    uint32_t  m_isValid;          // +0x20 'm_pictureInfo.isValid' [N]
    uint32_t  pad_24;
    uint32_t  m_28;               // +0x28 [V 0x83e258]
    uint32_t  m_2c;               // +0x2c
    uint32_t  m_30;               // +0x30
    uint8_t   pad_34[0xc];
    uint64_t  m_attachedData;     // +0x40 'm_pictureInfo.attachedData' [N]: frame number, -1 free
    uint8_t   pad_48[0x40];
};

// Ring buffer of free decoded frames ('m_decodedFrameFreeList' [N]) at +0x2b7e0.
struct Unk_MovieFrameFreeList
{
    int32_t                 m_head;      // +0x00 pop index
    int32_t                 m_tail;      // +0x04 push index
    int32_t                 m_count;     // +0x08
    uint32_t                pad_0c;
    Unk_MovieDecodedFrame **m_pData;     // +0x10
    int32_t                 m_capacity;  // +0x18
    uint32_t                pad_1c;
};

// Frame handed to the renderer by ReadStart (movie-rendering.cpp's Unk_MovieFrameBuffer
// is the caller-side view of the same record).                              [V 0x83e24c]
struct Unk_MovieFrameOut
{
    void     *m_pLuma;    // +0x00
    uint32_t  m_08;       // +0x08 frame +0x28
    uint32_t  m_0c;       // +0x0c frame +0x2c
    uint32_t  m_10;       // +0x10 frame +0x30
};

// Camera locator returned by vf_40 (position, rotation; identity rotation at construction).
struct Unk_MovieLocator
{
    Unk_Vec4 m_pos;       // +0x00
    Unk_Vec4 m_rot;       // +0x10
};

// Movie player object (g_164b790).  Size at least 0x2b8a0 (ctor 0x83dc6c).
// Byte flags are uint8_t: the image tests them with 'cmp byte, 0' (any non-zero value is
// true); only m_2a7b1 is returned raw as a bool (0x840ef0), so it is declared bool.
class alignas(16) Unk_MoviePlayer
{
public:
    enum { kMaxMovies = 70, kMaxSubtitles = 0x2000, kMaxCamLocs = 0x100,
           kMaxCacheChars = 0x2000, kMaxRainOverrides = 0x40, kNumDecodedFrames = 30 };
    enum { kState_StoppingPlayback = 7 };   // [N] assert text (0x83e73a)

    // vtable vt_14e42e0 (vptr = vt + 0x10), 16 slots.                        [V 0x83d9c1]
    virtual void             vf_00();                     // +0x00 0x83e970 init, scans the movies
    virtual void             vf_08();                     // +0x08 0x83f930 (empty)
    virtual bool             Start(uint32_t dcId, bool a, bool b);   // +0x10 0x840d10 [N]
    virtual bool             vf_18(bool a);               // +0x18 0x840dc0 request stop
    virtual void             vf_20();                     // +0x20 0x83f940 release file / buffers
    virtual void             vf_28();                     // +0x28 0x83fc90
    virtual int              ReadStart(Unk_MovieFrameOut *pOut, int32_t *pFrame);   // +0x30 0x83dfd0 [N]
    virtual bool             vf_38();                     // +0x38 0x840e40 busy
    virtual Unk_MovieLocator vf_40();                     // +0x40 0x840e60
    virtual int32_t          vf_48();                     // +0x48 0x840e80
    virtual int32_t          vf_50();                     // +0x50 0x840e90
    virtual int32_t          vf_58();                     // +0x58 0x840ea0 30
    virtual void             vf_60(Unk_StreamingState *p);   // +0x60 0x840eb0
    virtual uint32_t         vf_68();                     // +0x68 0x840ee0
    virtual bool             vf_70();                     // +0x70 0x840ef0
    virtual void             vf_78();                     // +0x78 0x840e30 (empty)

    Unk_MoviePlayer();                                            // 0x83d9b0
    ~Unk_MoviePlayer();                                           // 0x83dd40 (not virtual)

    // --- TU 854 (movie-player-shared.cpp) ---
    Unk_MovieEntry *sub_083a990(uint32_t sid);                    // find by name id
    Unk_MovieEntry *sub_083a9e0(uint32_t dcId);                   // find by movies.dc id
    Unk_MovieEntry *sub_083aa70(const char *name);                // find by name
    int64_t         sub_083aae0(uint32_t dcId);                   // 2d file size or -1
    void            ScanForMovieFolder(const char *dir, const char *pathFormat);   // [N]
    void            ScanForMovies();                              // [N]
    bool            LoadCameraTxt(const char *path);              // [N]
    void            sub_083c340();
    int64_t         sub_083c390(const char *name, const char *pathFormat);   // file size or 0
    void            AddMovie(const char *fileName);               // [N]
    bool            StartSound(uint32_t dcId, bool flag);         // [N]
    void            sub_083c910();                                // stop the movie sound
    bool            sub_083c950();                                // open the movie file, start sound
    bool            sub_083c9e0(uint32_t dcId);                   // start a subtitle sequence
    void            sub_083caf0();                                // stop the subtitle sequence
    void            sub_083cb30(Unk_WindowContext *pCtx);         // update subtitles, debug text
    void            sub_083cc80(uint32_t dcId, uint32_t unused, int priority);   // prefetch audio

    // --- TU 855 (movie-player.cpp) ---
    static void    *sub_083cf50(void *arg);                       // decode thread entry
    void            sub_083cff0();                                // 'UpdateFileStreaming' [N]
    void            sub_083d1a0();                                // decode step (not reconstructed)
    void            sub_083d970();                                // wake waiters
    int             AllocateDecodedFrame(Unk_MovieDecodedFrame **ppOutDecodedFrame);   // [N]
    void            sub_083e390(bool a, bool b);                  // request stop
    void            sub_083e560();                                // audio settings from the ducks
    void            sub_083e640();                                // 'WaitForShutdownToComplete' [N]
    void            sub_083e8f0();                                // 'DeactivateMemoryLinearizer' [N]
    void            sub_083fbf0();                                // advance the decoded-frame count
    void            sub_0840a00();                                // rain override (debug text)
    void            sub_0840b40();                                // camera / mixer / duck cues

    // --- data ---
    uint32_t              m_flags;                       // +0x00008 bit 2 (0x83c9af), bit 6 (0x83e5db)
    uint32_t              pad_0000c;
    Unk_MovieEntry        m_movies[kMaxMovies];          // +0x00010
    int32_t               m_numMovies;                   // +0x0d210 'm_numMovies' [N]
    Unk_MovieSubtitle     m_subtitles[kMaxSubtitles];    // +0x0d214
    int32_t               m_numSubtitles;                // +0x25214 's_numSubtitles' [N]
    int32_t               m_numCamLocs;                  // +0x25218 's_numCamLocs' [N]
    uint32_t              pad_2521c;
    Unk_MovieCamLoc       m_camLocs[kMaxCamLocs];        // +0x25220
    int32_t               m_numCacheChars;               // +0x28220 's_numCacheFiles' [N]
    char                  m_cacheNames[kMaxCacheChars];  // +0x28224
    int32_t               m_numRainOverrides;            // +0x2a224 's_numRainOverrides' [N]
    Unk_MovieRainOverride m_rainOverrides[kMaxRainOverrides];   // +0x2a228
    int32_t               m_fh;                          // +0x2a428 movie file handle [V 0x83c970]
    uint32_t              m_movieDcId;                   // +0x2a42c [V 0x83c99c]
    uint32_t              m_hSound;                      // +0x2a430 'm_hSound' [N]
    uint8_t               m_com;                         // +0x2a434 '-com' variant selected [I]
    uint8_t               pad_2a435[0x2a440 - 0x2a435];
    int32_t               m_2a440;                       // +0x2a440 [V ctor]
    int32_t               m_readOp;                      // +0x2a444 PreadAsync op [V 0x83d181]
    int32_t               m_openMovieOp;                 // +0x2a448 'm_openMovieOp' [N]
    uint32_t              m_2a44c;                       // +0x2a44c [V 0x83c74d]
    char                  m_path[0x200];                 // +0x2a450 movie file path [V 0x83c981]
    uint8_t               m_subActive;                   // +0x2a650 [V 0x83cab7]
    uint8_t               pad_2a651[7];
    Unk_MovieEntry       *m_pSubEntry;                   // +0x2a658
    int64_t               m_subStartFrame;               // +0x2a660 clock frame at start
    void                 *m_2a668;                       // +0x2a668 [V 0x83e4f2]
    int32_t               m_2a670;                       // +0x2a670 [V ctor]
    uint32_t              pad_2a674;
    uint8_t               m_2a678;                       // +0x2a678 [V ctor]
    uint8_t               pad_2a679[7];
    uint64_t              m_fileSize;                    // +0x2a680 bytes to stream [V 0x83d0c3]
    uint64_t              m_2a688;                       // +0x2a688 [V ctor]
    int32_t               m_2a690;                       // +0x2a690 [V ctor]
    uint32_t              pad_2a694;
    Unk_MovieEntry       *m_pEntry;                      // +0x2a698 movie being played [V 0x83e560]
    void                 *m_2a6a0;                       // +0x2a6a0 [V ctor]
    int32_t               m_2a6a8;                       // +0x2a6a8 [V ctor]
    uint32_t              pad_2a6ac;
    uint8_t              *m_pStreamBuf;                  // +0x2a6b0 streamed file data [V 0x83d049]
    uint32_t              m_streamWrite;                 // +0x2a6b8 bytes in m_pStreamBuf [V 0x83d05e]
    uint32_t              m_streamRead;                  // +0x2a6bc consumed bytes [V 0x83d0da]
    uint32_t              m_debugStreamCount;            // +0x2a6c0 'm_debugStreamCount' [N]
    uint32_t              pad_2a6c4;
    uint8_t              *m_pReadBuf;                    // +0x2a6c8 PreadAsync target [V 0x83d158]
    uint32_t              m_streamDiscarded;             // +0x2a6d0 [V 0x83d12d]
    uint8_t               pad_2a6d4[0xc];
    Unk_Thread            m_thread;                      // +0x2a6e0 decode thread [V 0x83e78e]
    Unk_Mutex             m_mutex6f0;                    // +0x2a6f0
    Unk_Mutex             m_mutex710;                    // +0x2a710
    Unk_Mutex             m_bufMutex;                    // +0x2a730 'MovieBuff' mutex [N]
    Unk_ConditionVariable m_bufCv;                       // +0x2a750
    uint8_t               m_2a770;                       // +0x2a770 [V ctor]
    uint8_t               pad_2a771[3];
    uint32_t              m_fileOffset;                  // +0x2a774 next file offset to read [V 0x83d158]
    uint32_t              m_2a778;                       // +0x2a778 [V ctor]
    uint32_t              m_2a77c;                       // +0x2a77c [V ctor]
    int32_t               m_numDecoded;                  // +0x2a780 frames decoded in order [V 0x83fc12]
    int32_t               m_display;                     // +0x2a784 frame to display [V 0x83e098]
    int32_t               m_target;                      // +0x2a788 frame the clock asks for [I]
    float                 m_2a78c;                       // +0x2a78c -1.0 [V ctor]
    float                 m_2a790;                       // +0x2a790 -1.0 [V ctor]
    int32_t               m_cueFrame;                    // +0x2a794 frame used for the cues [V 0x840b86]
    int32_t               m_prevCueFrame;                // +0x2a798 [V 0x840b69]
    uint8_t               m_2a79c;                       // +0x2a79c [V ctor]
    uint8_t               m_stopSound;                   // +0x2a79d [V 0x83e668]
    uint8_t               pad_2a79e[2];
    int32_t               m_state;                       // +0x2a7a0 'm_state' [N]
    uint8_t               m_requestPlayMovie;            // +0x2a7a4 'm_requestPlayMovie' [N]
    uint8_t               pad_2a7a5[3];
    uint32_t              m_requestDcId;                 // +0x2a7a8 Start argument 1
    uint8_t               m_requestA;                    // +0x2a7ac Start argument 2
    uint8_t               m_requestB;                    // +0x2a7ad Start argument 3
    uint8_t               m_stopRequested;               // +0x2a7ae [V 0x83e3a3]
    uint8_t               m_stopA;                       // +0x2a7af [V 0x83e6d7]
    uint8_t               m_stopB;                       // +0x2a7b0
    bool                  m_2a7b1;                       // +0x2a7b1 [V 0x840ef0]
    uint8_t               pad_2a7b2[6];
    int64_t               m_startFrameNumber;            // +0x2a7b8 *sub_09b1f00() [V 0x83e542]
    uint8_t               m_quit;                        // +0x2a7c0 [V 0x83cf8b]
    uint8_t               m_2a7c1;                       // +0x2a7c1 [V 0x83e056]
    uint8_t               pad_2a7c2[0xe];
    Unk_MovieLocator      m_locator;                     // +0x2a7d0 [V 0x840bd5]
    Unk_MovieDecodedFrame m_frames[kNumDecodedFrames];   // +0x2a7f0
    Unk_MovieFrameFreeList m_decodedFrameFreeList;       // +0x2b7e0 [N]
    int32_t               m_2b800;                       // +0x2b800 [V ctor]
    uint32_t              pad_2b804;
    uint8_t               m_2b808[0x70];                 // +0x2b808 cleared by the ctor; decoder handle at +0x2b848
    int32_t               m_2b878[6];                    // +0x2b878 1, 2, 4, 8, 0x10, 0x20 (vf_00)
    int32_t               m_2b890;                       // +0x2b890 [V 0x83fa67]
    uint32_t              pad_2b894;
    void                 *m_2b898;                       // +0x2b898 operator delete[] in vf_20 [V 0x83fa57]
};

extern Unk_MoviePlayer g_164b790;

// ---------------------------------------------------------------------------
// Game-interface data read by the movie player (g_1524a70.field_00 is an
// Unk_GameIface; these offsets are not declared by unk/level.h).
static inline const char *Unk_MovieRootDir()     // +0x1998 data root ("%s/movie1") [V 0x83b2fb]
{
    return (const char *)g_1524a70.field_00 + 0x1998;
}
static inline uint32_t Unk_MovieDcModule()       // +0x2f94 module id of movies.dc [V 0x83aa00]
{
    return *(const uint32_t *)((const char *)g_1524a70.field_00 + 0x2f94);
}

// ---------------------------------------------------------------------------
// Callees in TUs without a header area (provisional, not reconstructed).
struct Unk_181dc20;                       // subtitle display object (TU 1287; languagemanager.cpp has a local view)
extern Unk_181dc20 g_181dc20;
// 0xaf1550 [I] show subtitle line (0 = none); a2/a3 bool [V 0x7d2e0 passes movzx edx, r15b / movzx ecx, r12b].
// The float comes before the two flags: the callers set esi, xmm0, edx, ecx in that order [V 0x216c7, 0x217ef].
void sub_0af1550(Unk_181dc20 *self, uint32_t lineSid, float f, bool a2, bool a3);
void sub_0af1e30(Unk_181dc20 *self);      // 0xaf1e30

void sub_0badd90(Unk_WindowContext *ctx, float x, float y, uint32_t color, const char *fmt, ...);   // 0xbadd90 (TU 1361) [I] debug text

struct Unk_NdMessageManager;              // gamelib/render/gui/nd-message-manager.cpp (TU 856)
bool sub_0841560(Unk_NdMessageManager *self, uint32_t sid);   // 0x841560 (bool: render-43, al from sub_0841650 [V])
void sub_0842020(Unk_NdMessageManager *self, bool flag);     // 0x842020

void sub_0735e00(int32_t channel, float value);   // 0x735e00 (TU 730, no path) [I] audio mix value

// Object at g_1524a70 +0x90 (type UNRESOLVED); slot +0x18 called with 2 by 0x83e6f7.
class Unk_1524a70_90
{
public:
    virtual void vf_00();
    virtual void vf_08();
    virtual void vf_10();
    virtual void vf_18(int32_t a);
};

// .bss object of another TU (type UNRESOLVED); +0x5484 float and +0x548c byte are written
// by 0x840b19 (rain intensity override) and +0x548c by 0x83e44a.
extern uint8_t g_1a94480[];

// ---- render-42: movie-player.cpp (TU 855) additions ----
void sub_0af1c30(Unk_181dc20 *self, bool flag);   // 0xaf1c30 (TU 1287) [V abi: rdi, sil]; called with false when the movie stops
// Callees of Update (vf_28, 0x83fc90) without a declaration elsewhere.  Roles [I].
struct Unk_1622210;
void    sub_0711380(Unk_1622210 *self);                  // 0x711380 (TU 725) [V abi: rdi]; every update of states 0..5 and 7
bool    sub_0bc0080(void);                               // 0xbc0080 script-manager.cpp: load or unload pending
int32_t sub_0722db0(Unk_1622210 *self, uint32_t hSound); // 0x722db0 (TU 725) 0 = sound not ready [I]
float   sub_07229d0(Unk_1622210 *self, uint32_t hSound); // 0x7229d0 (TU 725) sound time in seconds [I]
float   sub_0722aa0(Unk_1622210 *self, uint32_t hSound); // 0x722aa0 (TU 725) stored in m_2a790
void    sub_0af32a0(void *self, const char *text, int32_t mode);   // 0xaf32a0 (TU 1287) [V abi: rdi, rdx; rsi passed on]; self = g_181dc20 +0x144
void    sub_079e6f0(void *p);                            // 0x79e6f0 (TU of the level manager) on a level / actor found by sub_079f680 / sub_079f6c0
// .bss byte tested by Decode (0x83d4d9): when set, every decode is followed by a flush.
// Writer and owning TU UNRESOLVED (the neighbour g_164b760 is written by TU 853).
extern uint8_t g_164b764;
// ---- end render-42 ----

// ---- render-43 (nd-message-manager.cpp, TU 856): callees without a header area ----
// TU 1361: text width in pixels of 'text' at 'scale' (truncated result of sub_0bacde0) [V 0xbacdb0].
int32_t sub_0bacdb0(uint32_t a, const char *text, float scale);   // 0xbacdb0
// TU 1392 (tu_1392.cpp declares element 0 locally as a single pointer): font objects indexed
// by the text-run font index (0x843d88), each created on first use; u32 at +0x1c holds two
// 16-bit metrics [V 0x844cb4].
extern void *g_1a7bc10[];
void sub_0ba5500(void *self);   // 0xba5500 constructor of g_1a7bc10's object
// TU 1352: glyph record (0x16 bytes, u16 key at +0) of 'code' by binary search, NULL if absent [V 0xba5520].
const void *sub_0ba5520(const void *font, uint32_t code);   // 0xba5520
// TU 1361: draw one glyph run; returns a float [V xmm0 use at 0x843c90] (role [I]).
struct Unk_NdTextRun;
float sub_0bac160(void *ctx, const Unk_NdTextRun *run);   // 0xbac160
// TU 1375: g_1a7f6f8[i] + g_1a7f700[i] > 0 [V 0xbc8af0] (role UNRESOLVED).
bool sub_0bc8af0(int32_t i);   // 0xbc8af0


void sub_0841d70(Unk_NdMessageManager*, uint32_t);
uint32_t sub_0842aa0(const Unk_NdMessageManager*);
#endif // UNK_MOVIE_H
