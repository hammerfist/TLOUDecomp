#!/usr/bin/env python3
"""Assign every translation unit (TU) to a module and write db/curated/tu_modules.csv.

Standalone, read-only against db/tlou.sqlite.  Usage:

    python tools/map_modules.py            # write db/curated/tu_modules.csv
    python tools/map_modules.py --review   # also list TUs that fell through to weak labels

Evidence ladder (strongest first):

  unique-cpp-path          the TU references exactly one .cpp __FILE__ string
  header-paths             a non-generic header path pins the directory
  neighbour-interpolation  the TU sits between labelled TUs of one directory in link order
  string-content           strings used by the TU identify the code (manual table below)
  import-usage             the system libraries the TU calls identify it (manual table below)
  library-signature        compiler/library fingerprint (stack protector, constants, layout)
  none

Nothing here is written back to the database; the lead decides what to import.
"""
from __future__ import annotations

import collections
import csv
import os
import re
import sqlite3
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
DB = os.path.join(ROOT, "db", "tlou.sqlite")
OUT = os.path.join(ROOT, "db", "curated", "tu_modules.csv")
BS = chr(92)

# First TU that belongs to the block of separately built libraries.  Every TU from
# here on that owns a stack array calls __stack_chk_fail; no TU before it does.
FIRST_PREBUILT_TU = 1585
HAVOK_FIRST, HAVOK_LAST = 1855, 2528


def norm_path(p: str) -> str:
    """Forward slashes, relative to the original source tree where the root is known."""
    q = p.replace(BS, "/")
    q = re.sub(r"(?i)^c:/perforce/discbot02/t1ps4final-1[.]11/", "", q)
    q = re.sub(r"(?i)^c:/perforce/main/", "", q)
    return q


def module_of_path(p: str) -> str:
    """Module label for a normalised .cpp path."""
    q = norm_path(p)
    d = q.rsplit("/", 1)[0]
    low = d.lower()
    m = re.match(r"shared/src/physics/hk2011_3_0_r1/source/(.*)", low)
    if not m:
        m = re.match(r"c:/depot/release/2011_3/custom/2011_3_nd_toaster/source/(.*)", low)
    if m:
        return havok_module(m.group(1).split("/"))
    m = re.match(r"shared/src/wws_sdk/components/wws_scream/(scream|snd_stream)/src/(.*)", low)
    if m:
        sub = "/boomrang2" if "boomrang2" in m.group(2) else ""
        return "thirdparty/scream/" + m.group(1) + sub
    if low.startswith("shared/src/scea_shared/fios2"):
        return "thirdparty/fios2"
    if "/target/src/gnmx" in low:
        return "sdk/gnmx"
    if low.startswith("shared/src/"):
        return low[len("shared/src/"):]
    if low.startswith("t1ps4/src/"):
        return low[len("t1ps4/src/"):]
    return "unknown"


def havok_module(parts: list[str]) -> str:
    prod = parts[0]
    if prod == "common":
        return "thirdparty/havok/common/" + parts[1]
    if prod == "physics":
        return "thirdparty/havok/physics/" + parts[1]
    if prod == "destruction":
        return "thirdparty/havok/destruction" + ("/internal" if parts[1] == "internal" else "")
    return "thirdparty/havok/" + prod


# Havok reflection/class-name prefixes -> product (used for string-content labels).
HK_PREFIX = [
    (r"\bhka[A-Z]", "thirdparty/havok/animation"),
    (r"\bhkd[A-Z]", "thirdparty/havok/destruction"),
    (r"\bhkp[A-Z]", "thirdparty/havok/physics"),
    (r"\bhkx[A-Z]", "thirdparty/havok/common/scenedata"),
    (r"\bhk(gp|cd)[A-Z]", "thirdparty/havok/common/internal"),
    (r"\bhkMesh|hkMemoryMesh|hkSkinnedMesh", "thirdparty/havok/common/geometryutilities"),
]

# ---------------------------------------------------------------------------
# Manual table.  (first_tu, last_tu, module, evidence, confidence, source_path)
# Each entry was decided by reading the strings / imports / constants of the TUs
# (see docs/subsystems/overview.md for the reasoning).  Applied after the path
# seeds, before interpolation; never overrides a unique-cpp-path TU.
# ---------------------------------------------------------------------------
MANUAL: list[tuple[int, int, str, str, str, str]] = [
    # --- executable's own objects (TUs 0..688) ---------------------------------
    (0, 0, "game", "string-content", "low", ""),            # "Invoke as t1ps4 <levelname>" command-line parser
    (1, 1, "game", "string-content", "low", ""),            # per-frame game glue: vox regions, GPU memory stats, NPC update jobs
    (8, 8, "common/audio", "string-content", "medium", ""),  # "WARNING: Vox '%s' played ..." script natives
    (18, 21, "common", "neighbour-interpolation", "low", ""),
    (22, 22, "game", "string-content", "low", ""),          # script natives entity-set-level!, xspawn-npc-at
    (100, 100, "game/ai/action-pack", "string-content", "medium", ""),   # ProcessCinematicActionPack
    (122, 122, "game/ai/behavior", "string-content", "medium", ""),      # BehaviorTree / Behavior type registration
    (160, 160, "game/ai/characters", "string-content", "medium", ""),    # character archetype names
    (172, 175, "game/ai/characters", "string-content", "medium", ""),    # maria / riley / henry / tess
    (264, 264, "game/ai/reaction", "string-content", "low", ""),         # DeathHint
    (267, 270, "game/ai/skill", "string-content", "medium", ""),         # *Skill class names
    (303, 307, "game/ai/skill", "string-content", "medium", ""),         # *Skill class names
    (311, 319, "game/anim", "string-content", "low", ""),                # anim effect / gesture / ik-chain messages
    (331, 336, "game/camera", "string-content", "medium", ""),           # CameraControl* / kCamera*
    (345, 346, "game/camera", "string-content", "medium", ""),           # CameraControl* / kCamera*
    (389, 390, "game/menu", "string-content", "medium", ""),             # menu names
    (456, 456, "game/player", "string-content", "low", ""),              # PlaceMine / Player
    (598, 598, "game/player/melee", "string-content", "medium", ""),     # "Melee Command Queue"
    (623, 623, "game/render/gui", "string-content", "medium", ""),       # HudDrawQueue users
    (625, 625, "game/tasks", "string-content", "medium", ""),            # task / PlayGo progress messages
    (632, 637, "game/vehicle", "string-content", "low", ""),             # horse debugging / horse-* script natives
    (649, 654, "game/vehicle", "string-content", "low", ""),             # vehicle dev-menu items, RailVehicleSkill
    # --- C runtime start-up between the executable's objects and the libraries --
    (689, 689, "sdk/crt", "import-usage", "high", ""),      # ELF entry: _init_env, atexit, main(0x10d40), exit
    (690, 690, "ailib", "neighbour-interpolation", "low", ""),           # 5-byte tail-jump into ailib/posts
    (691, 691, "ailib/agent", "string-content", "low", ""),              # NavCharacter / AiCharacter
    # --- gamelib ---------------------------------------------------------------
    (734, 734, "gamelib/camera", "string-content", "medium", ""),        # camera-animation overflow warning
    (736, 736, "gamelib/camera", "string-content", "medium", ""),        # CameraControlManual
    (744, 744, "gamelib/camera", "string-content", "medium", ""),        # CameraControlPivot
    (766, 766, "gamelib/facts", "string-content", "medium", ""),         # fact dictionary messages
    (831, 831, "gamelib/region", "string-content", "medium", ""),        # REGION CONTROL OVERFLOW
    (851, 851, "gamelib/tasks", "string-content", "medium", ""),         # "Task %s Error!"
    (978, 978, "gamelib/state-script", "string-content", "low", ""),     # (block (name ..) (line ..)) dump
    (1005, 1005, "gamelib/ndphys", "call-graph", "low", ""),             # referenced from gamelib/ndphys, calls Havok collide
    (1006, 1006, "gamelib/ndphys", "string-content", "medium", ""),      # HavokRayCastJob*
    (1007, 1008, "gamelib/ndphys/rope", "call-graph", "low", ""),        # callers and callees are the rope TUs
    (1009, 1009, "gamelib/camera", "string-content", "low", ""),         # CameraControlCutscene
    # --- ndlib: every ndlib object carries its own "An assertion fired in" literal
    (1010, 1011, "ndlib", "library-signature", "medium", ""),
    (1469, 1471, "ndlib", "library-signature", "medium", ""),
    # --- corelib ---------------------------------------------------------------
    (1472, 1473, "corelib", "neighbour-interpolation", "low", ""),
    (1483, 1500, "corelib/math", "import-usage+neighbour-interpolation", "low", ""),  # leaf trig users (acosf/asinf/atan2f)
    (1501, 1501, "corelib/memory", "string-content", "medium", ""),      # AllocationTracker::TrackAllocation
    (1534, 1534, "corelib/job", "call-graph", "low", ""),                # only callers: job-system / job-scheduling
    (1535, 1535, "corelib/memory", "call-graph", "low", ""),             # only caller: memory.cpp
    # --- orbisanim (SCE animation runtime kept in shared/src) --------------------
    (1536, 1536, "orbisanim", "call-graph", "low", ""),                  # command fn in the descriptor at 0x153da20 that anim-commands.cpp hands to OrbisAnim
    (1537, 1539, "orbisanim", "call-graph", "low", ""),                  # called from ndlib/anim, calls commands.cpp
    (1542, 1543, "orbisanim", "call-graph", "low", ""),                  # only caller: orbisanim commands.cpp
    # --- FIOS2 (SCE file I/O scheduler, built from shared/src/scea_shared) ------
    (1544, 1577, "thirdparty/fios2", "string-content+neighbour-interpolation", "medium", ""),
    (1578, 1579, "thirdparty/fios2", "neighbour-interpolation+call-graph", "low", ""),  # ND file-server hook
    (1581, 1582, "unknown", "string-content", "low", ""),                # havokGraphicsShape / havokGraphicsBody reflection
    (1583, 1584, "unknown", "call-graph", "low", ""),                    # leaf trig helpers called from ndlib/gamelib/game
    # --- prebuilt libraries (stack-protector block starts here) ------------------
    (1585, 1588, "sdk/gpuaddress", "call-graph+library-signature", "low", ""),  # surface-layout maths used by Gnm texture/RT init
    (1589, 1607, "thirdparty/crypto", "library-signature", "medium", ""),  # MD5 / SHA-1 / SHA-256 / AES constant tables
    (1608, 1613, "thirdparty/zlib", "string-content", "medium", ""),     # zlib 1.2.8 inflate messages
    (1614, 1629, "thirdparty/p2p-ice", "string-content+neighbour-interpolation", "medium", ""),  # ICE / STUN / UPnP
    (1631, 1639, "thirdparty/scream/scream", "neighbour-interpolation+library-signature", "medium", ""),
    (1640, 1640, "thirdparty/scream/scream/boomrang2", "neighbour-interpolation", "medium", ""),
    (1642, 1660, "thirdparty/scream/scream", "neighbour-interpolation+library-signature", "medium", ""),
    (1661, 1687, "thirdparty/scream/brb", "string-content+neighbour-interpolation", "medium", ""),
    (1688, 1688, "thirdparty/pffft", "string-content", "medium", ""),    # VTRANSPOSE4 / INTERLEAVE2 self-test text
    (1689, 1802, "thirdparty/scream/brb", "string-content+neighbour-interpolation", "medium", ""),
    (1804, 1816, "thirdparty/scream/snd_stream", "neighbour-interpolation+library-signature", "medium", ""),
    (1817, 1817, "thirdparty/scream/snd_stream", "call-graph+library-signature", "low", ""),
    (1818, 1820, "thirdparty/scream/scream", "call-graph", "low", ""),   # only callers: scream buss-config TU 1642
    (1821, 1828, "sdk/gnmx", "neighbour-interpolation+call-graph", "medium", ""),
    (1830, 1837, "sdk/gnmx", "neighbour-interpolation+call-graph", "low", ""),
    (1838, 1854, "sdk/gnm", "import-usage+string-content", "medium", ""),  # libSceGnmDriver users, command-buffer builders
    # --- islands inside the Havok block (objects pulled late from other archives) -
    (2438, 2438, "gamelib/script", "string-content+call-graph", "low", ""),   # wait-until-* script natives
    (2440, 2440, "gamelib/util", "call-graph", "low", ""),               # only caller: kernel-exception-handling-ps4.cpp
    (2441, 2441, "thirdparty/scream/snd_stream", "call-graph", "low", ""),
    (2442, 2442, "thirdparty/scream/brb", "call-graph", "low", ""),
]


def common_prefix(a: str, b: str) -> str:
    pa, pb = a.split("/"), b.split("/")
    out = []
    for x, y in zip(pa, pb):
        if x != y:
            break
        out.append(x)
    return "/".join(out)


def main() -> None:
    review = "--review" in sys.argv
    con = sqlite3.connect("file:%s?mode=ro" % DB.replace(BS, "/"), uri=True)
    tus = con.execute(
        "SELECT id, first_addr, last_end, n_live, code_bytes, source_path FROM tus ORDER BY id").fetchall()
    headers = collections.defaultdict(list)
    header_pop = collections.Counter()
    for tu, path in con.execute("SELECT tu, path FROM tu_paths"):
        if path.lower().endswith(".cpp"):
            continue
        q = norm_path(path)
        q = re.sub(r"^(\./|\.\./\.\./)", "", q)
        if q.startswith("shared/src/"):
            q = q[len("shared/src/"):]
        headers[tu].append(q)
        header_pop[q] += 1

    strings = collections.defaultdict(list)
    for tu, text in con.execute(
            "SELECT DISTINCT f.tu, s.text FROM xrefs x JOIN functions f ON f.addr = x.src_func "
            "JOIN strings s ON s.addr = x.dst WHERE x.kind = 'str' AND f.tu >= ?", (HAVOK_FIRST,)):
        strings[tu].append(text)

    n = len(tus)
    label: dict[int, tuple[str, str, str, str]] = {}   # tu -> (module, source_path, evidence, confidence)

    # 1. unique .cpp path
    for id_, fa, le, nl, cb, sp in tus:
        if sp:
            label[id_] = (module_of_path(sp), norm_path(sp), "unique-cpp-path", "high")
    seeds = dict(label)

    # 2. manual table
    for lo, hi, mod, ev, conf, src in MANUAL:
        for i in range(lo, hi + 1):
            if i not in seeds:
                label[i] = (mod, src, ev, conf)

    # 3. Havok block: class-name prefixes, then interpolation between seeds
    def nearest_seed(i: int, step: int, lo: int, hi: int):
        j = i + step
        while lo <= j <= hi:
            if j in seeds:
                return j
            j += step
        return None

    for id_ in range(HAVOK_FIRST, HAVOK_LAST + 1):
        if id_ in label:
            continue
        votes = collections.Counter()
        for s in strings[id_]:
            for rx, mod in HK_PREFIX:
                if re.search(rx, s):
                    votes[mod] += 1
        p = nearest_seed(id_, -1, HAVOK_FIRST, HAVOK_LAST)
        q = nearest_seed(id_, +1, HAVOK_FIRST, HAVOK_LAST)
        mp = seeds[p][0] if p is not None else None
        mq = seeds[q][0] if q is not None else None
        any_hk = any(re.search(r"\bhk[a-z]{0,3}[A-Z_]|[Hh]avok", s) for s in strings[id_])
        if mp and mp == mq:
            label[id_] = (mp, "", "neighbour-interpolation", "medium")
        elif votes:
            mod, cnt = votes.most_common(1)[0]
            # prefer the neighbouring seed module when it refines the voted product
            for cand in (mp, mq):
                if cand and cand.startswith(mod):
                    mod = cand
                    break
            label[id_] = (mod, "", "string-content", "medium")
        else:
            cp = common_prefix(mp or "thirdparty/havok", mq or "thirdparty/havok")
            if not cp.startswith("thirdparty/havok"):
                cp = "thirdparty/havok"
            label[id_] = (cp, "", "string-content" if any_hk else "neighbour-interpolation+library-signature",
                          "medium")

    # 4. engine/game block: interpolation between path seeds
    # edges[tu][(other_tu, other_seed_module)] = number of call/tail/fptr xrefs in either direction
    f2tu = dict(con.execute("SELECT addr, tu FROM functions"))
    edges: dict[int, collections.Counter] = collections.defaultdict(collections.Counter)
    for src, dst in con.execute("SELECT src_func, dst FROM xrefs WHERE kind IN ('call', 'tail', 'fptr')"):
        a, b = f2tu.get(src), f2tu.get(dst)
        if a is None or b is None or a == b:
            continue
        if b in seeds and a not in seeds:
            edges[a][(b, seeds[b][0])] += 1
        if a in seeds and b not in seeds:
            edges[b][(a, seeds[a][0])] += 1
    weak = []
    for id_, fa, le, nl, cb, sp in tus:
        if id_ in label:
            continue
        p = nearest_seed(id_, -1, 0, FIRST_PREBUILT_TU - 1)
        q = nearest_seed(id_, +1, 0, FIRST_PREBUILT_TU - 1)
        mp = seeds[p][0] if p is not None else ""
        mq = seeds[q][0] if q is not None else ""
        hdirs = set()
        for h in headers[id_]:
            hd = h.rsplit("/", 1)[0]
            hdirs.add(hd)
        if mp and mp == mq:
            ev = "neighbour-interpolation"
            if mp in hdirs:
                ev += "+header-paths"
            label[id_] = (mp, "", ev, "medium")
            continue
        pick = None
        if mq in hdirs and mp not in hdirs:
            pick = mq
        elif mp in hdirs and mq not in hdirs:
            pick = mp
        if pick:
            label[id_] = (pick, "", "header-paths+neighbour-interpolation", "medium")
            continue
        cp = common_prefix(mp, mq) if mp and mq else ""
        # call-graph tie-break between the two neighbouring directories
        ep = sum(v for (t, m), v in edges[id_].items() if m == mp)
        eq = sum(v for (t, m), v in edges[id_].items() if m == mq)
        if mp and mq and ep >= 3 and eq == 0:
            label[id_] = (mp, "", "neighbour-interpolation+call-graph", "low")
        elif mp and mq and eq >= 3 and ep == 0:
            label[id_] = (mq, "", "neighbour-interpolation+call-graph", "low")
        elif cp == "ndlib":
            label[id_] = (cp, "", "neighbour-interpolation+library-signature", "medium")
        elif cp:
            label[id_] = (cp, "", "neighbour-interpolation", "medium" if cp in (mp, mq) else "low")
        else:
            label[id_] = ("unknown", "", "none", "low")
        weak.append((id_, fa, cb, nl, mp, mq, sorted(hdirs)))

    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    with open(OUT, "w", newline="", encoding="utf-8") as fh:
        w = csv.writer(fh, lineterminator="\n")
        w.writerow(["tu", "first_addr", "last_end", "n_funcs", "code_bytes", "module", "source_path",
                    "evidence", "confidence"])
        for id_, fa, le, nl, cb, sp in tus:
            mod, src, ev, conf = label[id_]
            w.writerow([id_, "0x%07x" % fa, "0x%07x" % le, nl, cb, mod, src, ev, conf])

    by_ev = collections.Counter()
    by_conf = collections.Counter()
    bytes_conf = collections.Counter()
    for id_, fa, le, nl, cb, sp in tus:
        by_ev[label[id_][2]] += 1
        by_conf[label[id_][3]] += 1
        bytes_conf[label[id_][3]] += cb
    print("wrote", OUT, "rows:", n)
    print("evidence:", dict(by_ev))
    print("confidence (TUs):", dict(by_conf))
    print("confidence (bytes):", dict(bytes_conf))
    if review:
        for id_, fa, cb, nl, mp, mq, hd in weak:
            print("%4d %07x %7d %4d  [%s] <%s | %s> %s" % (id_, fa, cb, nl, label[id_][0], mp, mq, ",".join(hd)))


if __name__ == "__main__":
    main()
