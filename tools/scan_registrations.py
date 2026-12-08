#!/usr/bin/env python3
"""Registration / reflection mining (structures agent).  Standalone, read-only on image + DB.

Consumes <cache>/callargs.pkl (scan_callargs.py) and the vtable list (scan_vtables.py) and
extracts every record built by the engine's own registration constructors:

  TYPE     sub_0beb8e0(rec, name, SID(name), factory, arg4, SID(parent))     process type factory
  STATE    sub_001b9a0(rec, className, stateName, stateFactory, SID(state), prio)
  FSMSTATE sub_00e9700(rec, stateFactory, stateName, n)
  SCRIPT   sub_0bc3b70(rec, &fn, SID(name))                                  script native function
  JOB      sub_0002570(rec, name, entry)
  COMMAND  sub_09ada40(rec, name, handler, a, b)
  AICRIT   sub_06dae40(rec, fn, SID(name))
  HKCLASS  sub_0e275b0(hkClass*, name, parent, size, ...)                     Havok reflection
  ASSERT   handler(expr, __FILE__, __FUNCTION__, ...) and (file, line, func) triples

It resolves type/state factories to the vtable their constructor installs and writes:
  db/curated/name_proposals_structures.csv   addr,name,name_source,confidence,evidence
  <cache>/vtable_names.csv                   merged into db/curated/vtables.csv by scan_vtables.py
  <cache>/types.csv, <cache>/hkclasses.csv   working lists (used for docs/structures/type-system.md)

Name conventions in the proposals file (nothing is invented; the quoted part is always a string
from the image, the `$role` suffix/prefix is a role tag and NOT an original identifier):
  X::~X                    destructor slot of the vtable proven to belong to registered type X
  X::$TypeFactory          the factory function stored in X's type record
  X::S::$StateFactory      factory of state S of process type X
  $script::<name>          native implementation registered under script name <name>
  $cmd::<name>             handler registered for console command <name>
  <name>                   verbatim (job entry points, assert __FUNCTION__ strings)
"""
from __future__ import annotations

import csv
import os
import pickle
import re
import sys
from collections import Counter, defaultdict

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import struct_common as sc  # noqa: E402
from struct_common import ROOT, CACHE  # noqa: E402

R_TYPE, R_STATE, R_FSM, R_SCRIPT, R_JOB, R_CMD, R_AICRIT, R_HKCLASS = (
    0xBEB8E0, 0x1B9A0, 0xE9700, 0xBC3B70, 0x2570, 0x9ADA40, 0x6DAE40, 0xE275B0)
IDENT = re.compile(r"^[A-Za-z_~][A-Za-z0-9_:~<>]*$")


def main():
    img = sc.Image()
    groups = sc.load_vt_groups()
    vts = img.vtables()
    with open(os.path.join(CACHE, "callargs.pkl"), "rb") as fh:
        recs = pickle.load(fh)
    facts_cache = {}

    def facts(fa):
        if fa not in facts_cache:
            facts_cache[fa] = sc.analyze(img, fa, groups)
        return facts_cache[fa]

    def S(a):       # string argument
        return img.cstr(a[1]) if a and a[0] == "ro" else None

    def H(a):       # SID(string) argument -> the string
        return img.cstr(a[1]) if a and a[0] == "sid" else None

    def F(a):
        if a and a[0] == "fptr":
            return a[1]
        if a and a[0] == "stk" and len(a) > 3 and a[3] and a[3][0] == "fptr":
            return a[3][1]
        return None

    def install_of(fa, depth=0):
        """vtable finally installed at [this+0] by constructor-like function fa (or None)."""
        if depth > 3 or fa not in img.funcs:
            return None
        f = facts(fa)
        st = [v for v in f.vstores if v[1][0] == "this" and v[2] == 0]
        if st:
            return st[-1][3]
        for at, callee, args, tail in reversed(f.calls):
            if callee and args[0] and args[0][0] == "this" and args[0][2] == 0:
                r = install_of(callee, depth + 1)
                if r:
                    return r
        return None

    def factory_vtable(fa):
        """(vtable, alloc_size, how) for a factory: object is arg1 or the allocator result."""
        f = facts(fa)
        size = None
        for at, callee, args, tail in f.calls:
            if callee == sc.ALLOC_NEW and args[0] and args[0][0] == "imm":
                size = args[0][1]
                break
        st = [v for v in f.vstores if v[1][0] in ("arg1", "ret") and v[2] == 0]
        if st:
            return st[-1][3], size, "inlined constructor in factory"
        for at, callee, args, tail in reversed(f.calls):
            if callee and callee != sc.ALLOC_NEW and args[0] and args[0][0] in ("arg1", "ret") \
                    and args[0][2] == 0:
                r = install_of(callee)
                if r:
                    return r, size, "constructor sub_%07x called by factory" % callee
        return None, size, ""

    props = defaultdict(list)       # addr -> [(name, conf, evidence)]

    def propose(addr, name, conf, ev):
        props[addr].append((name, conf, ev))

    vt_names = defaultdict(list)    # vtable -> [(class, conf, note)]

    # ---------------- TYPE records ------------------------------------------------
    types = {}
    for r in recs:
        if r["callee"] != R_TYPE:
            continue
        a = r["args"]
        name, fac = S(a[1]), F(a[3])
        if not name:
            continue
        parent = H(a[5]) or ""
        rec = a[0][1] if a[0] and a[0][0] == "addr" else 0
        arg4 = a[4][1] if a[4] and a[4][0] == "imm" else None
        types[name] = dict(name=name, parent=parent, factory=fac, rec=rec, arg4=arg4, site=r["at"],
                           func=r["func"], sid_ok=(H(a[2]) == name), vt=None, size=None, how="")
    for t in types.values():
        if t["factory"]:
            t["vt"], t["size"], t["how"] = factory_vtable(t["factory"])
    by_vt = defaultdict(list)
    for t in types.values():
        if t["vt"]:
            by_vt[t["vt"]].append(t["name"])
    fac_use = Counter(t["factory"] for t in types.values() if t["factory"])
    for t in types.values():
        ev = "type record 0x%x built at 0x%x by sub_0beb8e0(rec,name,SID(name),factory,0x%x,SID(parent=%s)); " \
             "record layout +0x10 sid,+0x18 parent sid,+0x60 arg4,+0x68 factory,+0x70 name" % (
                 t["rec"], t["site"], t["arg4"] or 0, t["parent"] or "none")
        if t["factory"] and fac_use[t["factory"]] == 1:
            propose(t["factory"], t["name"] + "::$TypeFactory", "high", ev)
        if t["vt"]:
            shared = by_vt[t["vt"]]
            if len(shared) == 1:
                vt_names[t["vt"]].append((t["name"], "high",
                                          "type record 0x%x name '%s' parent '%s'; %s sub_%07x; sizeof=%s" % (
                                              t["rec"], t["name"], t["parent"], t["how"], t["factory"],
                                              hex(t["size"]) if t["size"] else "?")))
            else:
                vt_names[t["vt"]].append(("|".join(sorted(shared)), "low",
                                          "vtable reached from %d type factories (aliases or shared base ctor)"
                                          % len(shared)))

    # ---------------- STATE records ----------------------------------------------
    def state_vtable(fa):
        f = facts(fa)
        st = [v for v in f.vstores if v[1][0] == "ret" and v[2] == 0]
        if st:
            return st[-1][3]
        for at, callee, args, tail in reversed(f.calls):
            if callee and callee != sc.ALLOC_NEW and args[0] and args[0][0] == "ret" and args[0][2] == 0:
                r = install_of(callee)
                if r:
                    return r
        return None

    states = []
    for r in recs:
        a = r["args"]
        if r["callee"] == R_STATE:
            cls, st, fn = S(a[1]), S(a[2]), F(a[3])
            if cls and st and fn:
                states.append((cls, st, fn, "high",
                               "state record 0x%x built at 0x%x by sub_001b9a0(rec,'%s','%s',factory,SID,prio); "
                               "layout +0 class name,+8 state name,+0x10 factory,+0x18 sid,+0x1c prio" % (
                                   a[0][1] if a[0] else 0, r["at"], cls, st)))
    # FSM states: owning class = the single TYPE registered in the same initialiser
    types_in_func = defaultdict(list)
    for t in types.values():
        types_in_func[t["func"]].append(t)
    n_fsm = 0
    for r in recs:
        a = r["args"]
        if r["callee"] == R_FSM:
            fn, st = F(a[1]), S(a[2])
            if not (fn and st):
                continue
            n_fsm += 1
            own = [t for t in types_in_func.get(r["func"], []) if t["site"] < r["at"]]
            if own:
                own.sort(key=lambda t: t["site"])
                cls = own[-1]["name"]
                conf = "medium" if len(types_in_func[r["func"]]) == 1 else "low"
                states.append((cls, st, fn, conf,
                               "FSM state record 0x%x built at 0x%x by sub_00e9700(rec,factory,'%s',n) in the "
                               "static initialiser that registers type '%s' (owner inferred from context)" % (
                                   a[0][1] if a[0] else 0, r["at"], st, cls)))
    st_fn_use = Counter(s[2] for s in states)
    st_vt = defaultdict(list)
    for cls, st, fn, conf, ev in states:
        if st_fn_use[fn] == 1:
            propose(fn, "%s::%s::$StateFactory" % (cls, st), conf, ev)
        v = state_vtable(fn)
        if v:
            st_vt[v].append((cls, st, conf, fn))
    for v, lst in st_vt.items():
        if len(lst) == 1:
            cls, st, conf, fn = lst[0]
            vt_names[v].append(("%s::%s" % (cls, st), conf,
                                "state object vtable installed by state factory sub_%07x" % fn))
        else:
            vt_names[v].append(("|".join(sorted("%s::%s" % (c, s) for c, s, _, _ in lst))[:200], "low",
                                "vtable shared by %d registered states" % len(lst)))

    # ---------------- flat name -> function tables --------------------------------
    counts = Counter()
    for r in recs:
        a = r["args"]
        c = r["callee"]
        j = " (branch target between argument setup and call)" if r["join"] else ""
        cf = "medium" if r["join"] else "high"
        if c == R_SCRIPT:
            fn, nm = F(a[1]), H(a[2])
            if fn and nm:
                counts["script"] += 1
                propose(fn, "$script::" + nm, cf,
                        "script native record 0x%x built at 0x%x by sub_0bc3b70(rec,&fn,SID('%s')); layout +0 fn,"
                        "+8 sid,+0x10 next (list head 0x1a7f6d8)%s" % (a[0][1] if a[0] else 0, r["at"], nm, j))
        elif c == R_JOB:
            nm, fn = S(a[1]), F(a[2])
            if fn and nm:
                counts["job"] += 1
                propose(fn, nm, "medium" if not r["join"] else "low",
                        "job-name record 0x%x built at 0x%x by sub_0002570(rec,'%s',entry); layout +0 name,"
                        "+8 entry,+0x10 next (list head 0x1aa4758); entry-point identifier assumed equal to the "
                        "registered name%s" % (a[0][1] if a[0] else 0, r["at"], nm, j))
        elif c == R_CMD:
            nm, fn = S(a[1]), F(a[2])
            if fn and nm:
                counts["command"] += 1
                propose(fn, "$cmd::" + nm, cf,
                        "command table 0x16fe960 (0x38-byte entries: +8 name[32],+0x28 handler,+0x30 arg,+0x38 "
                        "flag) filled at 0x%x by sub_09ada40(_, '%s', handler, ...)%s" % (r["at"], nm, j))
        elif c == R_AICRIT:
            fn, nm = F(a[1]), H(a[2])
            if fn and nm:
                counts["ai-criterion"] += 1
                propose(fn, "$script::" + nm, cf,
                        "criterion record 0x%x built at 0x%x by sub_06dae40(rec,fn,SID('%s')); layout +0 fn,+8 "
                        "sid,+0x10 next (list head 0x1615548)%s" % (a[0][1] if a[0] else 0, r["at"], nm, j))

    # ---------------- assert / location strings -----------------------------------
    by_name = defaultdict(set)
    by_func = defaultdict(set)
    site = {}
    for r in recs:
        a = r["args"]
        strs = [S(x) for x in a]
        nm = None
        for i in range(5):
            f0 = strs[i]
            if not f0 or "/" not in f0 or not f0.endswith((".cpp", ".h", ".inl", ".c")):
                continue
            # (expr, file, func) on the assert handler; (file, line, func) elsewhere
            if r["callee"] is None and i == 1 and strs[0] is not None and strs[2]:
                nm = strs[2]
            elif i + 2 < 6 and a[i + 1] and a[i + 1][0] == "imm" and strs[i + 2]:
                nm = strs[i + 2]
            if nm:
                break
        if nm and IDENT.match(nm) and not r["join"]:
            by_name[nm].add(r["func"])
            by_func[r["func"]].add(nm)
            site.setdefault((r["func"], nm), (r["at"], strs))
    n_assert = 0
    for nm, fs in by_name.items():
        if len(fs) == 1:
            fa = next(iter(fs))
            if len(by_func[fa]) == 1:
                at, strs = site[(fa, nm)]
                fil = next((s for s in strs if s and "/" in s), "")
                n_assert += 1
                propose(fa, nm, "medium",
                        "__FUNCTION__ string '%s' passed with file '%s' at 0x%x; the only function-name string "
                        "used by this function and used by no other function (an inlined callee's assert "
                        "cannot be excluded)" % (nm, fil.split("/")[-1], at))
    counts["assert-function-name"] = n_assert

    # ---------------- Havok hkClass ------------------------------------------------
    hk = {}
    for r in recs:
        if r["callee"] == R_HKCLASS:
            a = r["args"]
            nm = S(a[1])
            if nm and a[0] and a[0][0] == "addr":
                hk[a[0][1]] = dict(addr=a[0][1], name=nm, parent=a[2][1] if a[2] and a[2][0] == "addr" else 0,
                                   size=a[3][1] if a[3] and a[3][0] == "imm" else None, func=r["func"],
                                   site=r["at"])
    # hkTypeInfo {name, scopedName('!name'), finishLoadedObject, cleanupLoadedObject, vtable, size}
    n_ti = 0
    hk_vt = defaultdict(list)
    seen_f = set()
    for h in hk.values():
        if h["func"] in seen_f:
            continue
        seen_f.add(h["func"])
        f = facts(h["func"])
        ab = f.abs_stores
        for addr, (val, size, at) in list(ab.items()):
            if not (val and val[0] == "abs" and img.is_ro(val[1])):
                continue
            scoped = img.cstr(val[1])
            if not scoped.startswith("!"):
                continue
            base = addr - 8
            nm = ab.get(base)
            fin = ab.get(base + 0x10)
            cln = ab.get(base + 0x18)
            if not (nm and nm[0] and nm[0][0] == "abs" and img.cstr(nm[0][1]) == scoped[1:]):
                continue
            n_ti += 1
            name = scoped[1:]
            ev = "hkTypeInfo 0x%x built at 0x%x: +0 name '%s',+8 scoped name,+0x10 finishLoadedObject,+0x18 " \
                 "cleanupLoadedObject,+0x20 vtable,+0x28 size" % (base, at, name)
            v = None
            if fin and fin[0] and fin[0][0] == "abs" and fin[0][1] in img.funcs:
                v = install_of(fin[0][1])
                if v:
                    hk_vt[v].append((name, fin[0][1]))
    for v, lst in hk_vt.items():
        names = sorted({n for n, _ in lst})
        if len(names) == 1:
            vt_names[v].append((names[0], "high",
                                "Havok hkTypeInfo '%s': finishLoadedObject sub_%07x constructs the object and "
                                "installs this vtable" % (names[0], lst[0][1])))
        else:
            vt_names[v].append(("|".join(names)[:200], "low", "vtable reached from %d hkTypeInfo records" % len(names)))

    # ---------------- hierarchy check: registry parent vs. constructor chain ---------
    def base_ctor(t):
        """(ctor, vtable) of the first base-constructor call made on the object before T's vptr store."""
        body = t["factory"]
        kinds = ("arg1", "ret")
        m = re.search(r"constructor sub_([0-9a-f]+) called", t["how"])
        if m:
            body = int(m.group(1), 16)
            kinds = ("this",)
        f = facts(body)
        for at, callee, args, tail in f.calls:
            if callee and callee != sc.ALLOC_NEW and args[0] and args[0][0] in kinds and args[0][2] == 0:
                v = install_of(callee)
                if v and v != t["vt"]:
                    return callee, v, (body if m else None)
        return None, None, (body if m else None)

    confirmed = mismatch = confirmed_direct = 0
    votes = defaultdict(Counter)
    ctor_of = defaultdict(Counter)
    for t in types.values():
        if not t["vt"]:
            continue
        c, v, own_ctor = base_ctor(t)
        if own_ctor and fac_use[t["factory"]] == 1:
            ctor_of[t["name"]][own_ctor] += 1
        t["base_ctor"], t["base_vt"] = c, v
        p = types.get(t["parent"])
        if not (c and p):
            continue
        # walk the registry ancestors: an inlined parent constructor makes the first call an ancestor's
        anc, seen, hit = p, set(), None
        while anc and anc["name"] not in seen:
            seen.add(anc["name"])
            if anc["vt"] and anc["vt"] == v:
                hit = anc
                break
            anc = types.get(anc["parent"])
        if hit:
            confirmed += 1
            confirmed_direct += hit is p
            ctor_of[hit["name"]][c] += 1
        elif p["vt"]:
            mismatch += 1
        else:
            votes[p["name"]][(c, v)] += 1
    inferred_parents = 0
    for pname, cnt in votes.items():
        (c, v), n = cnt.most_common(1)[0]
        if len(cnt) == 1 and v not in vt_names and v not in by_vt:
            inferred_parents += 1
            types[pname]["vt"] = v
            types[pname]["how"] = "inferred: base constructor sub_%07x called by %d registered subclasses" % (c, n)
            vt_names[v].append((pname, "medium" if n >= 2 else "low",
                                "INFERRED association: type '%s' has a null factory (abstract); %d registered "
                                "subclass constructor(s) call sub_%07x, which installs this vtable; could be a "
                                "nearer ancestor if '%s' has an inlined constructor" % (pname, n, c, pname)))
            ctor_of[pname][c] += n
    for cname, cnt in ctor_of.items():
        c, n = cnt.most_common(1)[0]
        if len(cnt) == 1:
            short = cname.split("::")[-1]
            propose(c, "%s::%s" % (cname, short), "medium" if types[cname]["how"].startswith("inf") is False else "low",
                    "constructor: installs vtable 0x%x (type '%s' per its type record) and is called on the new "
                    "object by %d factory/subclass constructor(s)" % (types[cname]["vt"] or 0, cname, n))
    print("hierarchy: base-constructor call lands on a registry ancestor's vtable for %d types (direct parent "
          "%d), on an unregistered/unresolved class %d, abstract parents located via subclasses: %d" % (
              confirmed, confirmed_direct, mismatch, inferred_parents))

    # ---------------- destructors of named vtables --------------------------------
    slot_use = Counter()
    for v, sl in vts.items():
        for s in set(sl):
            slot_use[s] += 1
    final_vt = {}
    for v, lst in vt_names.items():
        cands = {n for n, c, _ in lst}
        if len(cands) == 1:
            best = sorted(lst, key=lambda x: ("high", "medium", "low").index(x[1]))[0]
            final_vt[v] = best
        else:
            final_vt[v] = ("|".join(sorted(cands))[:200], "low", "conflicting evidence: " + "; ".join(x[2] for x in lst)[:300])
    n_dtor = 0
    for v, (name, conf, note) in final_vt.items():
        if conf == "low" or "|" in name or v not in vts:
            continue
        sl = vts[v]
        # deleting destructor: slot k+1 calls/falls into slot k's body and tail-calls the deallocator
        for k in range(min(len(sl) - 1, 3)):
            d1, d0 = sl[k], sl[k + 1]
            if d1 == "pure" or d0 == "pure":
                continue
            f0 = facts(d0)
            if not (f0.calls and f0.calls[-1][1] == sc.ALLOC_DELETE):
                continue
            callees = [c[1] for c in f0.calls[:-1]]
            f1 = facts(d1)
            d1_targets = {d1} | {c[1] for c in f1.calls if c[3]}
            if not (set(callees) & d1_targets) and callees:
                continue
            short = name.split("::")[-1]
            for fn, kind in ((d1, "complete-object destructor (D1)"), (d0, "deleting destructor (D0)")):
                if slot_use[fn] == 1:
                    n_dtor += 1
                    propose(fn, "%s::~%s%s" % (name, short, "" if fn == d1 else " [deleting]"),
                            "medium" if conf == "high" else "low",
                            "vtable 0x%x slot %d is the %s: slot %d ends in a tail call to the deallocator "
                            "sub_0c81050; vtable named by: %s" % (v, k if fn == d1 else k + 1, kind, k + 1, note))
            break
    counts["destructor"] = n_dtor

    # ---------------- write ---------------------------------------------------------
    os.makedirs(CACHE, exist_ok=True)
    with open(os.path.join(CACHE, "vtable_names.csv"), "w", newline="", encoding="utf-8") as fh:
        w = csv.writer(fh, lineterminator="\n")
        w.writerow(["addr", "class_name", "name_source", "confidence", "notes"])
        for v in sorted(final_vt):
            n, c, note = final_vt[v]
            w.writerow(["0x%07x" % v, n, "string-evidence", c, note])
    with open(os.path.join(CACHE, "types.csv"), "w", newline="", encoding="utf-8") as fh:
        w = csv.writer(fh, lineterminator="\n")
        w.writerow(["name", "parent", "record", "factory", "vtable", "sizeof", "arg4", "how"])
        for t in sorted(types.values(), key=lambda t: t["name"]):
            w.writerow([t["name"], t["parent"], "0x%x" % t["rec"], "0x%x" % (t["factory"] or 0),
                        "0x%x" % (t["vt"] or 0), "0x%x" % (t["size"] or 0), "0x%x" % (t["arg4"] or 0), t["how"]])
    with open(os.path.join(CACHE, "hkclasses.csv"), "w", newline="", encoding="utf-8") as fh:
        w = csv.writer(fh, lineterminator="\n")
        w.writerow(["addr", "name", "parent", "size"])
        for h in sorted(hk.values(), key=lambda h: h["name"]):
            w.writerow(["0x%x" % h["addr"], h["name"], hk.get(h["parent"], {}).get("name", ""),
                        "0x%x" % (h["size"] or 0)])

    rows = []
    conflicts = 0
    for addr in sorted(props):
        lst = props[addr]
        names = {n for n, _, _ in lst}
        if len(names) > 1:
            # one function registered under several names: keep all, flagged low, as aliases
            conflicts += 1
            pri = sorted(lst, key=lambda x: (x[0].startswith("$"), x[0]))
            n, c, e = pri[0]
            rows.append(("0x%07x" % addr, n, "string-evidence", "low",
                         e + " | ALSO registered/known as: " + ", ".join(sorted(names - {n}))[:300]))
        else:
            n, c, e = lst[0]
            rows.append(("0x%07x" % addr, n, "string-evidence", c, e))
    # names must be unique: a name claimed by several functions keeps the first (lowest address)
    # and the others get a ' [variant]' suffix at low confidence
    seen_names = set()
    for i, r in enumerate(rows):
        if r[1] in seen_names:
            rows[i] = (r[0], r[1] + " [variant]", r[2], "low",
                       r[4] + " | same name also evidenced for a lower-address function")
        seen_names.add(rows[i][1])
    with open(os.path.join(ROOT, "db", "curated", "name_proposals_structures.csv"), "w", newline="",
              encoding="utf-8") as fh:
        w = csv.writer(fh, lineterminator="\n")
        w.writerow(["addr", "name", "name_source", "confidence", "evidence"])
        w.writerows(rows)

    print("TYPE records: %d (sid arg matches name: %d); factory resolved to vtable: %d; with parent: %d" % (
        len(types), sum(t["sid_ok"] for t in types.values()), sum(1 for t in types.values() if t["vt"]),
        sum(1 for t in types.values() if t["parent"])))
    print("STATE records: %d (process states %d, FSM states %d); state vtables: %d" % (
        len(states), sum(1 for s in states if "sub_001b9a0" in s[4]), n_fsm, len(st_vt)))
    print("hkClass records: %d; hkTypeInfo records: %d; Havok vtables named: %d" % (len(hk), n_ti, len(hk_vt)))
    print("flat tables:", dict(counts))
    print("vtables named: %d (high %d, medium %d, low/ambiguous %d)" % (
        len(final_vt), sum(1 for x in final_vt.values() if x[1] == "high"),
        sum(1 for x in final_vt.values() if x[1] == "medium"), sum(1 for x in final_vt.values() if x[1] == "low")))
    print("proposals: %d functions (%d with several names, flagged low)" % (len(rows), conflicts))
    print("  by confidence:", dict(Counter(r[3] for r in rows)))


if __name__ == "__main__":
    main()
