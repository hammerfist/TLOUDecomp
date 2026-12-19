// shared/src/gamelib/render/gui/movie-player-shared.cpp (TU 854, 0x83a990..0x83ceb4, 17 functions).
// Reconstructed by o55-gmov-1.  Path from the assert file string (unique to this TU).
//
// Movie catalogue of the movie player (g_164b790, class Unk_MoviePlayer, unk/movie.h):
// ScanForMovies lists <root>/movie1 (ScanForMovieFolder), then parses subtitles.txt,
// camera.txt (LoadCameraTxt) and texture.txt line by line; AddMovie registers one file.
// StartSound / sub_083c910 start and stop the movie's sound through the ARM (arm.cpp);
// sub_083c9e0 / sub_083caf0 / sub_083cb30 run a subtitle sequence on the subtitle display
// object g_181dc20; sub_083cc80 prefetches the movie's audio streams.
//
// Names with image evidence (string-evidence, assert function names): ScanForMovieFolder,
// ScanForMovies, LoadCameraTxt, AddMovie, StartSound.  Member names in unk/movie.h marked
// [N] come from assert expressions.
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <x86intrin.h>

#include "unk/assert.h"
#include "unk/movie.h"
#include "unk/startup.h"       // g_1524a70, sub_0c84610, sub_0c84a70
#include "unk/script.h"        // StringToStringId, sub_0be8610, sub_0bc4d50
#include "unk/ndlib-io.h"      // Unk_FileSystem, g_1743038, Unk_DirEntry, Unk_FileStat, PrefetchFile, g_179f820
#include "unk/ndlib-util.h"    // sub_0c810b0
#include "unk/msg.h"           // ScopedTempAllocator
#include "unk/process.h"       // Unk_1524a70_18 (Clock)
#include "unk/sfx-process.h"   // ARM: g_1622210, sub_0706c10, sub_0719040, sub_0718fb0
#include "unk/text.h"          // g_1a89630

#define MPS_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/render/gui/movie-player-shared.cpp"

static const uint32_t sc_maxNumMovies    = 70;       // 'sc_maxNumMovies' [N]
static const uint32_t sc_maxNumSubtitles = 0x2000;   // 'sc_maxNumSubtitles' [N]

// File-type names, indexed by Unk_MovieEntry::m_ext - 1 (relro 0x14e42c0). [V]
static const char *const s_movieExtNames[4] = { "m2v", "divx", "mp4", "bsf" };

static inline const char *MovieExtName(int ext)
{
    return (ext >= 1 && ext <= 4) ? s_movieExtNames[ext - 1] : "???";
}

// Inlined string equality (unrolled against the literal in the image).  INFERRED helper.
static inline bool MovieStrEq(const char *a, const char *b)
{
    while (*a && *a == *b) {
        a++;
        b++;
    }
    return *a == *b;
}

// Inlined string length (byte loop in the image, int result).  INFERRED helper.
static inline int MovieStrLen(const char *s)
{
    int n = 0;
    while (s[n])
        n++;
    return n;
}

static inline const Unk_MovieDcEntry *MovieDcLookup(uint32_t id)
{
    return (const Unk_MovieDcEntry *)sub_0bc4d50(id, Unk_MovieDcModule(), NULL);
}

// Next line: skip to the newline, then over blanks (strchr on " \t\r\n" is lowered to a
// bit test that also accepts the terminator, hence the explicit *p test).
static inline char *MovieNextLine(char *p)
{
    p = strchr(p, '\n');
    if (p)
        while (*p && strchr(" \t\r\n", *p))
            p++;
    return p;
}

static inline Unk_FileSystem *MovieFs()
{
    return g_1524a70.field_28;
}

// @func 0x0083a990
Unk_MovieEntry *Unk_MoviePlayer::sub_083a990(uint32_t sid)
{
    if (sid == 0)
        return NULL;
    for (uint32_t i = 0; i < (uint32_t)m_numMovies; i++) {
        if (m_movies[i].m_sid == sid)
            // Q14: Match the evaluation order of the return expression.
            return i + m_movies;
    }
    return NULL;
}

// @func 0x0083a9e0
Unk_MovieEntry *Unk_MoviePlayer::sub_083a9e0(uint32_t dcId)
{
    if (dcId == 0)
        return NULL;
    const Unk_MovieDcEntry *pRec = MovieDcLookup(dcId);
    if (pRec == NULL)
        return NULL;
    return sub_083aa70(pRec->m_name);
}

// @func 0x0083aa70
Unk_MovieEntry *Unk_MoviePlayer::sub_083aa70(const char *name)
{
    return sub_083a990(StringToStringId(name, true));
}

// @func 0x0083aae0
int64_t Unk_MoviePlayer::sub_083aae0(uint32_t dcId)
{
    const Unk_MovieEntry *pEntry = sub_083a9e0(dcId);
    return pEntry ? (int64_t)pEntry->m_size2d : -1;
}

// @func 0x0083ab70
void Unk_MoviePlayer::ScanForMovieFolder(const char *dir, const char *pathFormat)
{
    int32_t dh;
    g_1743038.OpenDirectorySync(dir, &dh);

    Unk_DirEntry de;
    char fileName[256];
    while (MovieFs()->sub_0a484d0(dh, &de) <= 0) {
        const int len = de.field_0a;   // full path length
        int ext;
        bool known;
        if (MovieStrEq(&de.name[len - 4], ".m2v")) {
            strncpy(fileName, de.name, 0xff);
            ext = 1;
            de.name[len - 4] = 0;
            known = true;
        } else if (MovieStrEq(&de.name[len - 5], ".divx")) {
            strncpy(fileName, de.name, 0xff);
            ext = 2;
            de.name[len - 5] = 0;
            known = true;
        } else if (MovieStrEq(&de.name[len - 4], ".mp4")) {
            strncpy(fileName, de.name, 0xff);
            ext = 3;
            de.name[len - 4] = 0;
            known = true;
        } else if (MovieStrEq(&de.name[len - 4], ".bsf")) {
            strncpy(fileName, de.name, 0xff);
            ext = 4;
            de.name[len - 4] = 0;
            known = true;
        } else {
            ext = 0;
            known = false;
        }

        // Base name (offset of the name inside the full path); a '-3d' suffix marks the
        // stereo version of a movie.
        char *name = &de.name[de.field_0c];
        bool is3d = false;
        const int nameLen = MovieStrLen(name);
        if (nameLen >= 4 && MovieStrEq(&name[nameLen - 3], "-3d")) {
            is3d = true;
            name[nameLen - 3] = 0;
        }

        if (!known)
            continue;

        Unk_MovieEntry *pEntry = NULL;
        const uint32_t sid = StringToStringId(name, true);
        if (sid != 0) {
            for (uint32_t i = 0; i < (uint32_t)m_numMovies; i++) {
                if (m_movies[i].m_sid == sid) {
                    pEntry = &m_movies[i];
                    break;
                }
            }
        }
        if (pEntry == NULL) {
            pEntry = &m_movies[m_numMovies];
            RECON_ASSERTF((uint32_t)m_numMovies < sc_maxNumMovies, "m_numMovies < sc_maxNumMovies", MPS_FILE,
                          "ScanForMovieFolder", 0x76, "Too many movies -- please increase MAX_MOVIES");
            m_numMovies++;
            memset(pEntry, 0, sizeof(*pEntry));
            pEntry->m_sid = StringToStringId(name, true);
        }

        if (is3d) {
            if (pEntry->m_has3d) {
                sub_0c84610(6);   // MsgSetThreadChannel
                sub_0c84a70("movie ERROR: duplicate movie %s%s ignored, differs only by extension.\n", name,
                            MovieExtName(ext));
                continue;
            }
            pEntry->m_has3d = true;
            pEntry->m_size3d = de.field_00;
            const int ext2d = pEntry->m_has2d ? pEntry->m_ext : 0;
            if (pEntry->m_has3d && ext2d != ext && pEntry->m_has2d) {
                sub_0c84610(6);
                sub_0c84a70("movie ERROR: movie %s-3d disabled due to file extension mismatch; 2d is %s but 3d is %s.\n",
                            name, MovieExtName(ext2d), MovieExtName(ext));
                pEntry->m_has3d = false;
                pEntry->m_ext = ext2d;
            } else {
                pEntry->m_ext = ext;
            }
        } else {
            if (pEntry->m_has2d) {
                sub_0c84610(6);
                sub_0c84a70("movie ERROR: duplicate movie %s%s ignored, differs only by extension.\n", name,
                            MovieExtName(ext));
                continue;
            }
            pEntry->m_has2d = true;
            pEntry->m_size2d = de.field_00;
            if (pEntry->m_has3d && ext != pEntry->m_ext && pEntry->m_has2d) {
                const int ext3d = pEntry->m_ext;
                sub_0c84610(6);
                sub_0c84a70("movie ERROR: movie %s-3d disabled due to file extension mismatch; 2d is %s but 3d is %s.\n",
                            name, MovieExtName(ext), MovieExtName(ext3d));
                pEntry->m_has3d = false;
                pEntry->m_ext = ext;
            } else {
                pEntry->m_ext = ext;
            }
        }
        strncpy(pEntry->m_pathFormat, pathFormat, 0x1f);
    }
    g_1743038.sub_0a48470(dh);
}

// @func 0x0083b2c0
void Unk_MoviePlayer::ScanForMovies()
{
    char path[0x200];
    int32_t fh;
    Unk_FileStat st;
    int64_t numRead;

    sprintf(path, "%s/movie1", Unk_MovieRootDir());
    ScanForMovieFolder(path, "%s/movie1/%s");

    // subtitles.txt: 'movie <name>' selects a movie (or its '-com' variant), then
    // '<line> <start> <end>' lines add subtitles to it.
    sprintf(path, "%s/movie1/subtitles.txt", Unk_MovieRootDir());
    if (MovieFs()->sub_0a489b0(path, &fh, 0, 0) <= 0) {
        MovieFs()->sub_0a48b00(fh, &st);
        ScopedTempAllocator temp("", 0, "");
        char *buf = (char *)sub_0c810b0(st.field_00 + 1, 16);
        MovieFs()->sub_0a48c00(fh, buf, st.field_00, &numRead, 0, 0);
        buf[numRead] = 0;
        MovieFs()->sub_0a48ab0(fh);

        Unk_MovieEntry *pEntry = NULL;
        bool com = false;
        char *p = buf;
        while (p && *p) {
            RECON_ASSERT((uint32_t)m_numSubtitles < sc_maxNumSubtitles, "s_numSubtitles < sc_maxNumSubtitles",
                         MPS_FILE, "ScanForMovies", 0xe8);
            if (strncmp(p, "movie", 5) == 0) {
                char name[128];
                sscanf(p, "movie %s", name);
                const uint32_t sid = StringToStringId(name, true);
                pEntry = NULL;
                for (uint32_t i = 0; i < (uint32_t)m_numMovies; i++) {
                    if (m_movies[i].m_sid == sid) {
                        pEntry = &m_movies[i];
                        break;
                    }
                }
                if (pEntry) {
                    com = false;
                } else {
                    for (uint32_t i = 0; i < (uint32_t)m_numMovies; i++) {
                        if (sub_0be8610(m_movies[i].m_sid, "-com", true) == sid) {
                            pEntry = &m_movies[i];
                            com = true;
                            break;
                        }
                    }
                }
                if (pEntry == NULL) {
                    pEntry = &m_movies[m_numMovies];
                    RECON_ASSERT((uint32_t)m_numMovies < sc_maxNumMovies, "m_numMovies < sc_maxNumMovies", MPS_FILE,
                                 "ScanForMovies", 0x10b);
                    m_numMovies++;
                    memset(pEntry, 0, sizeof(*pEntry));
                    pEntry->m_sid = sid;
                }
                if (com)
                    pEntry->m_pComSubs = &m_subtitles[m_numSubtitles];
                else
                    pEntry->m_pSubs = &m_subtitles[m_numSubtitles];
            } else if (*p != '\n' && *p != '\r') {
                char name[128] = { 0 };
                int32_t start, end;
                const int n = sscanf(p, "%s %i %i", name, &start, &end);
                if (pEntry && n == 3) {
                    const int idx = m_numSubtitles++;
                    if (com)
                        pEntry->m_numComSubs++;
                    else
                        pEntry->m_numSubs++;
                    m_subtitles[idx].m_sid = StringToStringId(name, true);
                    m_subtitles[idx].m_start = start;
                    m_subtitles[idx].m_end = end;
                    if (com) {
                        if ((uint32_t)end > pEntry->m_comSubsEnd)
                            pEntry->m_comSubsEnd = end;
                    } else {
                        if ((uint32_t)end > pEntry->m_subsEnd)
                            pEntry->m_subsEnd = end;
                    }
                }
            }
            p = MovieNextLine(p);
        }
    }

    sprintf(path, "%s/movie1/camera.txt", Unk_MovieRootDir());
    LoadCameraTxt(path);

    // texture.txt: 'movie <name>' selects a movie, 'actor <name>' / 'level <name>' list
    // the texture actors and levels it needs.
    sprintf(path, "%s/movie1/texture.txt", Unk_MovieRootDir());
    if (MovieFs()->sub_0a489b0(path, &fh, 0, 0) <= 0) {
        MovieFs()->sub_0a48b00(fh, &st);
        ScopedTempAllocator temp("", 0, "");
        char *buf = (char *)sub_0c810b0(st.field_00 + 1, 16);
        MovieFs()->sub_0a48c00(fh, buf, st.field_00, &numRead, 0, 0);
        buf[numRead] = 0;
        MovieFs()->sub_0a48ab0(fh);

        Unk_MovieEntry *pEntry = NULL;
        char *p = buf;
        while (p && *p) {
            if (strncmp(p, "movie", 5) == 0) {
                char name[64];
                sscanf(p, "movie %s", name);
                const uint32_t sid = StringToStringId(name, true);
                pEntry = NULL;
                for (uint32_t i = 0; i < (uint32_t)m_numMovies; i++) {
                    if (m_movies[i].m_sid == sid)
                        pEntry = &m_movies[i];
                }
            } else if (strncmp(p, "actor", 5) == 0) {
                char name[64] = { 0 };
                const int n = sscanf(p, "actor %s", name);
                if (pEntry && n == 1) {
                    if (pEntry->m_numActors <= 0x1f) {
                        const uint32_t sid = StringToStringId(name, true);
                        pEntry->m_actors[pEntry->m_numActors++] = sid;
                    } else {
                        sub_0c84610(6);
                        // The %s argument is "" in the image (a name lookup compiled out). [V 0x83bad8]
                        sub_0c84a70("Movie %s: Too many texture actors!\n", "");
                    }
                }
            } else if (strncmp(p, "level", 5) == 0) {
                char name[64] = { 0 };
                const int n = sscanf(p, "level %s", name);
                if (pEntry && n == 1) {
                    if (pEntry->m_numLevels <= 7) {
                        const uint32_t sid = StringToStringId(name, true);
                        pEntry->m_levels[pEntry->m_numLevels++] = sid;
                    } else {
                        sub_0c84610(6);
                        sub_0c84a70("Movie %s: Too many texture levels!\n", "");
                    }
                }
            }
            p = MovieNextLine(p);
        }
    }
}

// @func 0x0083bb70
bool Unk_MoviePlayer::LoadCameraTxt(const char *path)
{
    int32_t fh;
    if (MovieFs()->sub_0a489b0(path, &fh, 0, 0) > 0)
        return false;

    m_numCamLocs = 0;
    m_numRainOverrides = 0;
    m_numCacheChars = 0;

    Unk_FileStat st;
    MovieFs()->sub_0a48b00(fh, &st);
    ScopedTempAllocator temp("", 0, "");
    char *buf = (char *)sub_0c810b0(st.field_00 + 1, 16);
    int64_t numRead;
    MovieFs()->sub_0a48c00(fh, buf, st.field_00, &numRead, 0, 0);
    buf[numRead] = 0;
    MovieFs()->sub_0a48ab0(fh);

    Unk_MovieEntry *pEntry = NULL;
    char *p = buf;
    while (p && *p) {
        if (strncmp(p, "movie", 5) == 0) {
            char name[128];
            sscanf(p, "movie %s", name);
            const uint32_t sid = StringToStringId(name, true);
            pEntry = NULL;
            for (uint32_t i = 0; i < (uint32_t)m_numMovies; i++) {
                if (m_movies[i].m_sid == sid)
                    pEntry = &m_movies[i];
            }
            if (pEntry) {
                pEntry->m_numCache = 0;
                pEntry->m_numMixers = 0;
                pEntry->m_numDucks = 0;
                pEntry->m_numHeaders = 0;
                pEntry->m_numCamLocs = 0;
                pEntry->m_pCamLocs = &m_camLocs[m_numCamLocs];
                pEntry->m_numRain = 0;
                pEntry->m_pRain = &m_rainOverrides[m_numRainOverrides];
            }
        } else if (strncmp(p, "cache", 5) == 0) {
            char name[128] = { 0 };
            const int n = sscanf(p, "cache %s", name);
            if (pEntry && n == 1 && pEntry->m_numCache <= 0x1f) {
                strcpy(&m_cacheNames[m_numCacheChars], name);
                pEntry->m_cache[pEntry->m_numCache] = &m_cacheNames[m_numCacheChars];
                m_numCacheChars += strlen(name) + 1;
                pEntry->m_numCache++;
                RECON_ASSERT((uint32_t)m_numCacheChars <= (uint32_t)kMaxCacheChars,
                             "s_numCacheFiles <= sc_maxNumCacheFile", MPS_FILE, "LoadCameraTxt", 0x1c7);
            }
        } else if (strncmp(p, "mixer", 5) == 0) {
            char name[128] = { 0 };
            int32_t value;
            const int n = sscanf(p, "mixer %i %s", &value, name);
            if (pEntry && n == 2) {
                const uint32_t idx = pEntry->m_numMixers;
                if (idx <= 7) {
                    pEntry->m_mixerSid[idx] = StringToStringId(name, true);
                    pEntry->m_mixerValue[pEntry->m_numMixers] = value;
                    pEntry->m_numMixers++;
                }
            }
        } else if (strncmp(p, "duck", 4) == 0) {
            int32_t d, c;
            float a, b;
            const int n = sscanf(p, "duck %i %i %f %f", &d, &c, &a, &b);
            if (pEntry && n == 4 && pEntry->m_numDucks <= 7) {
                pEntry->m_duckA[pEntry->m_numDucks] = a;
                pEntry->m_duckB[pEntry->m_numDucks] = b;
                pEntry->m_duckC[pEntry->m_numDucks] = c;
                pEntry->m_duckD[pEntry->m_numDucks] = d;
                pEntry->m_numDucks++;
            }
        } else if (strncmp(p, "header", 6) == 0) {
            char name[128];
            float seconds;
            name[0] = 0;
            const int n = sscanf(p, "header %s %f", name, &seconds);
            if (pEntry && n == 2 && pEntry->m_numHeaders <= 1) {
                const uint32_t sid = StringToStringId(name, true);
                pEntry->m_headers[pEntry->m_numHeaders].m_sid = sid;
                pEntry->m_headers[pEntry->m_numHeaders].m_frame = (uint16_t)(int)(29.97f * seconds);
                pEntry->m_numHeaders++;
            }
        } else if (strncmp(p, "rain", 4) == 0) {
            int32_t frame;
            float value;
            const int n = sscanf(p, "rain %i %f", &frame, &value);
            if (pEntry && n == 2) {
                Unk_MovieRainOverride *pRain = &pEntry->m_pRain[pEntry->m_numRain];
                pRain->m_frame = frame;
                pRain->m_value = value;
                pEntry->m_numRain++;
                m_numRainOverrides++;
                RECON_ASSERT((uint32_t)m_numRainOverrides <= (uint32_t)kMaxRainOverrides,
                             "s_numRainOverrides <= sc_maxNumRainOverrides", MPS_FILE, "LoadCameraTxt", 0x1fa);
            }
        } else if (*p != '\n' && *p != '\r') {
            int32_t frame;
            float x, y, z, qx, qy, qz, qw;
            const int n = sscanf(p, "%i %f %f %f %f %f %f %f", &frame, &x, &y, &z, &qx, &qy, &qz, &qw);
            if (pEntry && n == 8) {
                const int idx = m_numCamLocs++;
                pEntry->m_numCamLocs++;
                m_camLocs[idx].m_frame = frame;
                // Lane 3 of the position vector receives y as compiled (undefined lane in the
                // source, INFERRED). [V 0x83bdfd]
                _mm_storeu_ps(m_camLocs[idx].m_pos, _mm_setr_ps(x, y, z, y));
                _mm_storeu_ps(m_camLocs[idx].m_rot, _mm_setr_ps(qx, qy, qz, qw));
                RECON_ASSERT((uint32_t)m_numCamLocs <= (uint32_t)kMaxCamLocs, "s_numCamLocs <= sc_maxNumCamLocs",
                             MPS_FILE, "LoadCameraTxt", 0x20b);
            }
        }
        p = MovieNextLine(p);
    }
    return true;
}

// @func 0x0083c340
void Unk_MoviePlayer::sub_083c340()
{
    char path[0x200];
    sprintf(path, "%s/game/script/movie1/camera.txt", (const char *)g_1524a70.field_00 + 0x2a18);
    LoadCameraTxt(path);
}

// @func 0x0083c390
int64_t Unk_MoviePlayer::sub_083c390(const char *name, const char *pathFormat)
{
    char path[256];
    Unk_FileStat st;
    sprintf(path, pathFormat, Unk_MovieRootDir(), name);
    int64_t size = 0;
    if (MovieFs()->sub_0a488c0(path, &st) <= 0)
        size = st.field_00;
    return size;
}

// @func 0x0083c400
void Unk_MoviePlayer::AddMovie(const char *fileName)
{
    char name[0x250];
    strcpy(name, fileName);
    const int len = (int)strlen(name);
    if (!MovieStrEq(&name[len - 4], ".m2v"))
        return;
    name[len - 4] = 0;

    int index = -1;
    const uint32_t sid = StringToStringId(name, true);
    if (sid != 0) {
        for (uint32_t i = 0; i < (uint32_t)m_numMovies; i++) {
            if (m_movies[i].m_sid == sid) {
                index = (int)i;
                break;
            }
        }
    }
    if (index < 0) {
        index = m_numMovies;
        Unk_MovieEntry *pEntry = &m_movies[index];
        RECON_ASSERTF((uint32_t)m_numMovies < sc_maxNumMovies, "m_numMovies < sc_maxNumMovies", MPS_FILE,
                      "AddMovie", 0x253, "Too many movies -- please increase MAX_MOVIES");
        m_numMovies++;
        memset(pEntry, 0, sizeof(*pEntry));
        pEntry->m_sid = StringToStringId(name, true);
        m_movies[index].m_has2d = true;
        m_movies[index].m_ext = 1;
    }

    const uint64_t size = (uint64_t)sub_083c390(fileName, "%s/movie1/%s");
    RECON_ASSERT(size > 0 && size <= 0x1000000000ull, "size > 0 && size <= 0x1000000000", MPS_FILE, "AddMovie",
                 0x25c);
    m_movies[index].m_size2d = size;
}

// @func 0x0083c6a0
bool Unk_MoviePlayer::StartSound(uint32_t dcId, bool flag)
{
    if (m_hSound != 0) {
        RECON_ASSERT_FAIL("m_hSound == 0", MPS_FILE, "StartSound", "", 0x263);
        if (m_hSound != 0)
            return true;
    }

    const Unk_MovieDcEntry *pRec = NULL;
    if (dcId != 0)
        pRec = MovieDcLookup(dcId);
    if (pRec == NULL) {
        sub_0c84610(6);
        // The %s argument is "" in the image (an id-to-name lookup compiled out). [V 0x83c7dc]
        sub_0c84a70("movie ERROR: Movie id '%s not found in movies.dc; movie sound will not start.\n", "");
        return false;
    }

    m_2a44c = pRec->m_2c;
    const uint32_t flags = pRec->m_flags;
    Unk_SoundParams params;
    if (!sub_0706c10(&params, 0x4d7d6a6d)) {
        sub_0c84610(6);
        sub_0c84a70("movie ERROR: missing metadata for sfx-movie; this is fatal!\n");
        return false;
    }
    params.m_80 = 0;
    if (flags & 0x100) {
        const char *soundName = pRec->m_name;
        if (m_com) {
            sprintf(params.m_name, "%s%s", soundName, "-com");
            params.m_b3 = 5;
        } else {
            strncpy(params.m_name, soundName, 0x7f);
            params.m_b3 = 5;
        }
    } else {
        const Unk_MovieDcEntry *pKeys = pRec->m_soundRef ? MovieDcLookup(pRec->m_soundRef) : NULL;
        if (pKeys)
            pRec = pKeys;
        const uint32_t key = (m_com && pRec->m_comKey) ? pRec->m_comKey : pRec->m_key;
        snprintf(params.m_name, 0x7f, "%X", key);
    }

    Unk_SoundPlayArgs args;
    args.m_00 = 1;
    args.m_02 = 2;
    args.m_03 = 0;
    args.m_04 = 0;
    params.m_name[0x7f] = 0;
    Unk_ProcessHandle h1;
    Unk_ProcessHandle h2;
    h2.m_pRec = NULL;
    h2.m_id = 0;
    h1.m_pRec = NULL;
    h1.m_id = 0;
    m_hSound = sub_0719040(&g_1622210, &params, 0, &args, flag, h1, h2);
    return true;
}

// @func 0x0083c910
void Unk_MoviePlayer::sub_083c910()
{
    if (m_hSound != 0) {
        sub_0718fb0(&g_1622210, m_hSound, 1, 0, 0);
        m_hSound = 0;
    }
}

// @func 0x0083c950
bool Unk_MoviePlayer::sub_083c950()
{
    m_fh = 0;
    bool ok = false;
    if (MovieFs()->OpenAsync(m_path, &m_fh, &m_openMovieOp, 0, 2) == 0) {
        StartSound(m_movieDcId, true);
        ok = true;
        if (m_flags & 4)
            sub_0841560(*(Unk_NdMessageManager **)((char *)&g_1524a70 + 0x78), 0x90979a1);
    }
    return ok;
}

// @func 0x0083c9e0
bool Unk_MoviePlayer::sub_083c9e0(uint32_t dcId)
{
    const bool busy = vf_38();
    if (dcId == 0 || busy)
        return false;
    Unk_MovieEntry *pEntry = sub_083a9e0(dcId);
    if (pEntry == NULL)
        return false;
    sub_083caf0();
    m_subStartFrame = g_1524a70.field_18->field_90.m_frame;
    m_pSubEntry = pEntry;
    m_subActive = true;
    return true;
}

// @func 0x0083caf0
void Unk_MoviePlayer::sub_083caf0()
{
    if (m_subActive) {
        m_subActive = false;
        m_pSubEntry = NULL;
        m_subStartFrame = 0;
        sub_0af1550(&g_181dc20, 0, 0.0f, 0, 0);
    }
}

// @func 0x0083cb30
void Unk_MoviePlayer::sub_083cb30(Unk_WindowContext *pCtx)
{
    if (!m_subActive || m_pSubEntry == NULL)
        return;

    const uint32_t numFrames = m_pSubEntry->m_subsEnd + 1;
    const int32_t ticks = g_1524a70.field_18->field_90.m_frame - (int32_t)m_subStartFrame;
    const uint32_t frame = (uint32_t)floorf((float)ticks / 300.0f * 30.0f);
    if (frame >= numFrames) {
        m_subActive = false;
        m_pSubEntry = NULL;
        m_subStartFrame = 0;
        sub_0af1550(&g_181dc20, 0, 0.0f, 0, 0);
        return;
    }

    sub_0af1e30(&g_181dc20);
    if (*((const uint8_t *)g_1524a70.field_00 + 0x2e85) == 0)
        sub_0badd90(pCtx, (float)g_179f820.field_3c, (float)g_179f820.field_40, 0xffffffff, "frame = %u/%u\n", frame,
                    numFrames);

    uint32_t lineSid = 0;
    for (uint32_t i = 0; i < m_pSubEntry->m_numSubs; i++) {
        const Unk_MovieSubtitle *pSub = &m_pSubEntry->m_pSubs[i];
        if (frame >= pSub->m_start && frame < pSub->m_end) {
            lineSid = pSub->m_sid;
            break;
        }
    }
    sub_0af1550(&g_181dc20, lineSid, 0.0f, 0, 0);
}

// @func 0x0083cc80
void Unk_MoviePlayer::sub_083cc80(uint32_t dcId, uint32_t unused, int priority)
{
    (void)unused;
    if (dcId == 0)
        return;
    const Unk_MovieDcEntry *pRec = MovieDcLookup(dcId);
    if (pRec == NULL)
        return;
    const uint32_t sid = StringToStringId(pRec->m_name, true);
    if (sid == 0)
        return;
    uint32_t index;
    for (index = 0; index < (uint32_t)m_numMovies; index++) {
        if (m_movies[index].m_sid == sid)
            break;
    }
    if (index >= (uint32_t)m_numMovies)
        return;
    if (!sub_0791870())
        return;

    const Unk_MovieDcEntry *pMovie = MovieDcLookup(dcId);
    if (pMovie == NULL)
        return;
    const Unk_MovieDcEntry *pKeys = pMovie->m_soundRef ? MovieDcLookup(pMovie->m_soundRef) : NULL;
    if (pKeys == NULL)
        pKeys = pMovie;
    const uint32_t key = (m_com && pKeys->m_comKey) ? pKeys->m_comKey : pKeys->m_key;

    char path[0x400];
    const Unk_MovieEntry *pEntry = &m_movies[index];
    for (uint32_t i = 0; i < pEntry->m_numCache; i++) {
        snprintf(path, sizeof(path), "%s/sound1/streams/sfx/%s.xvag", Unk_MovieRootDir(), pEntry->m_cache[i]);
        path[sizeof(path) - 1] = 0;
        PrefetchFile(*(Unk_Prefetcher **)((char *)&g_1524a70 + 0x30), path, priority, 0, true);
    }

    if (pMovie->m_flags & 0x100)
        snprintf(path, sizeof(path), "%s/sound1/streams/sfx/%s.xvag", Unk_MovieRootDir(), pMovie->m_name);
    else
        snprintf(path, sizeof(path), "%s/sound1/streams/speech/%s/%X", Unk_MovieRootDir(),
                 g_1a89630.m_languages[g_1a89630.m_current[2]].m_speechName, key);
    path[sizeof(path) - 1] = 0;
    PrefetchFile(*(Unk_Prefetcher **)((char *)&g_1524a70 + 0x30), path, priority, 0, true);
}
