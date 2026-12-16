"""Audit measurement summary consistency inside a prevalidated report ZIP.

No files are extracted. Run archive_check.py first on untrusted input.
"""
import argparse
from collections import Counter
import csv
import io
import json
from zipfile import BadZipFile, ZipFile


ORDER = ("full", "screen pass", "partial", "no return", "unresolved", "difference")
LABELS = {"full": "full", "pass": "screen pass", "agree-partial": "partial",
          "cutoff": "unresolved", "unsupported": "unresolved", "fail": "difference"}
GROUPS = ("all_normal_object", "bytes", "checked_match", "combined", "eight",
          "full_review", "holds", "independent64", "linked_baseline", "object_exact",
          "strongest", "structured", "transition", "wide")


def require(ok, message):
    if not ok:
        raise ValueError(message)


def rows(z, name):
    with z.open(name) as stream, io.TextIOWrapper(stream, encoding="utf-8-sig", newline="") as text:
        reader = csv.DictReader(text, strict=True)
        fields = reader.fieldnames or []
        require(fields and all(fields) and len(set(fields)) == len(fields), f"{name}: bad header")
        for r in reader:
            require(None not in r and None not in r.values(), f"{name}:{reader.line_num}: bad width")
            yield r


def grade(r, window, failures):
    address = r["address"]
    grades = []
    for compiler in ("23", "38"):
        suffix = f"_{compiler}_{window}"
        verdict = r["verdict" + suffix]
        if not verdict:
            require(not any(r[k + suffix] for k in ("returned", "normal", "seed", "category")),
                    f"{address}: observations without a verdict")
            grades.append("synthetic")
            continue
        require(verdict in LABELS, f"{address}: invalid verdict {verdict}")
        returned = int(r["returned" + suffix])
        normal = 0 if verdict in ("unsupported", "cutoff") else float(r["normal" + suffix])
        require(0 <= returned <= window and 0 <= normal <= 1, f"{address}: invalid coverage")
        if verdict == "full":
            require(returned == window and normal == 1, f"{address}: inconsistent full verdict")
        label = LABELS[verdict]
        if label == "partial" and returned == 0:
            label = "no return"
        if verdict == "fail":
            seed = int(r["seed" + suffix])
            start = 0 if window == 8 else 200
            require(start <= seed < start + window, f"{address}: failure seed outside window")
            failures[address, compiler, str(seed)] = r["category" + suffix]
        grades.append(label)
    if "synthetic" in grades:
        require(grades == ["synthetic"] * 2, f"{address}: incomplete compiler pair")
        return "synthetic"
    return max(grades, key=ORDER.index)


def aggregate(records, fixtures, failures):
    groups = {name: Counter() for name in GROUPS}
    seen = set()
    for r in records:
        a = r["address"]
        require(a and a not in seen, f"invalid or duplicate address {a}")
        require(r["inputs"] in {"baseline", "updated"}, f"{a}: unknown input group")
        seen.add(a)
        short, wide = [grade(r, n, failures) for n in (8, 64)]
        require((short == "synthetic") == (wide == "synthetic"), f"{a}: incomplete window")
        result = short if short == wide else max(short, wide, key=ORDER.index)
        require((short, wide, result) == (r["grade8"], r["grade64"], r["combined"]),
                f"{a}: incorrect grade, expected {short}, {wide}, {result}")
        groups["eight"][short] += 1
        groups["wide"][wide] += 1
        groups["combined"][result] += 1
        groups["transition"][short + " to " + wide] += 1
        size = int(r["size"])
        require(size >= 0, f"{a}: negative size")
        exact = r["object_exact"]
        linked = "+".join(c for c in ("23", "38") if r[f"linked{c}_baseline"] == "equal") or "-"
        require(linked == r["linked_exact_baseline"], f"{a}: incorrect linked match")
        for field in ("object_exact", "checked_match"):
            require(r[field] in {"-", "23", "38", "23+38"}, f"{a}: invalid {field}")
            groups[field][r[field]] += 1
        groups["linked_baseline"][linked] += 1
        groups["bytes"]["total"] += size
        groups["bytes"]["exact"] += size if exact != "-" else 0
        if r["fixture"]:
            require(r["fixture"] in {"partial", "difference", "full"}, f"{a}: invalid fixture")
            fixtures[a] = (r["fixture"], r["study"], r["family"], r["fixture_note"])
            groups["structured"][r["fixture"]] += 1
        independent = r["independent64"]
        require(bool(independent) == (short == "full"), f"{a}: inconsistent follow-up scope")
        if independent:
            require(independent in {"held", "both clear", "limited", "difference"},
                    f"{a}: invalid follow-up")
            groups["independent64"][independent] += 1
        held = bool(r["review_hold"].strip())
        if held:
            groups["holds"][result] += 1
        if result == "full":
            groups["all_normal_object"][exact] += 1
            groups["full_review"]["held" if held else "unflagged"] += 1
            if not held:
                require(independent == "both clear", f"{a}: unconfirmed strongest result")
                groups["strongest"]["addresses"] += 1
                groups["strongest"]["object_exact"] += int(exact != "-")
                groups["strongest"]["linked_baseline"] += int(linked != "-" and r["inputs"] == "baseline")
    require(seen, "empty verification.csv")
    return {name: dict(counts) for name, counts in groups.items()}


def audit_followups(z, fixtures, failures):
    for r in rows(z, "structured.csv"):
        key = r["address"]
        require(fixtures.pop(key, None) == (r["result"], r["study"], r["family"], r["note"]),
                f"{key}: inconsistent structured result")
    require(not fixtures, f"missing {len(fixtures)} structured results")
    replays = len(failures)
    reproduced = 0
    for r in rows(z, "replays.csv"):
        key = r["address"], r["compiler"], r["seed"]
        require(failures.pop(key, None) == r["original_category"], f"{key}: inconsistent replay")
        same = r["replay_verdict"] == "fail" and r["replay_category"] == r["original_category"]
        require(str(int(same)) == r["reproduced"], f"{key}: incorrect replay status")
        reproduced += same
    require(not failures, f"missing {len(failures)} replays")
    return replays, reproduced


def unique(pairs):
    require(len(pairs) == len(dict(pairs)), "duplicate JSON key")
    return dict(pairs)


def compare(expected, actual):
    require(isinstance(expected, dict) and expected.keys() == actual.keys(), "incorrect count groups")
    for group, values in actual.items():
        claimed = expected[group]
        require(isinstance(claimed, dict), f"{group}: invalid group")
        for k in sorted(claimed.keys() | values.keys()):
            require(type(claimed.get(k)) is int and claimed[k] == values.get(k),
                    f"{group}.{k}: reported {claimed.get(k)}, measured {values.get(k)}")


def check(path):
    try:
        with ZipFile(path) as z:
            fixtures, failures = {}, {}
            counts = aggregate(rows(z, "verification.csv"), fixtures, failures)
            with z.open("verification.json") as f:
                expected = json.load(f, object_pairs_hook=unique)
            compare(expected["counts"], counts)
            replays, reproduced = audit_followups(z, fixtures, failures)
            return {"counts": counts, "replays": replays, "reproduced": reproduced}
    except (BadZipFile, KeyError, TypeError, csv.Error, EOFError) as exc:
        raise ValueError(f"invalid report: {exc}") from exc


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("archive")
    parser.add_argument("--json", action="store_true")
    args = parser.parse_args()
    try:
        result = check(args.archive)
    except (OSError, ValueError) as exc:
        parser.error(str(exc))
    if args.json:
        print(json.dumps(result, sort_keys=True))
    else:
        counts = result["counts"]
        print(f"Checked {len(counts)} count groups, {sum(counts['combined'].values()):,} rows, "
              f"{sum(counts['structured'].values()):,} structured results and "
              f"{result['replays']:,} replays ({result['reproduced']:,} reproduced).")


if __name__ == "__main__":
    main()
