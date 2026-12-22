"""Independent checks of the unranked seed and timing tests for a 31-player run."""
from __future__ import annotations
import argparse
from collections import Counter, defaultdict
import csv
import hashlib
import json
from statistics import mean

from check_records import ROOT, lines, outcome, ffa_values, close, require, DUEL_MAPS, FFA_MAPS


def key(g):
    return g["group"], g["map"], g["seed"], tuple(g["names"]), g["boss"]


def faults(g):
    return [p["name"] for p in g["players"] if p["status"] != "ok" or p["faults_total"]
            or p["timeouts"] or p["invalid"]]


def check_version(version):
    folder = ROOT / "results" / version
    main = json.loads((folder / "summary.json").read_text(encoding="utf-8"))
    audit = json.loads((folder / "validation.json").read_text(encoding="utf-8"))
    source = (ROOT / "players" / version / "player.cpp").read_bytes().replace(b"\r\n", b"\n")
    require(hashlib.sha256(source).hexdigest() == audit["sha"] == main["sha"], "Wrong source")
    games = list(lines(folder / "matches.jsonl.gz"))
    check = list(lines(folder / "fresh.jsonl.gz"))
    snow, rivals = main["entry"], set(main["vs"])
    require(len(check) == audit["n"] == main["fresh"]["n"], "Match count")
    require({g["seed"] for g in games}.isdisjoint({g["seed"] for g in check}), "Seed overlap")
    require(len({key(g) for g in check}) == len(check), "Duplicate fixture")
    require(len({(g["slug"], g["id"]) for g in check}) == len(check), "Duplicate record")
    seed, sets = audit["seed"], audit["sets"]
    require(sum(g["steps"] for g in check) == audit["steps"], "Step count")
    require(Counter(n for g in check for n in faults(g)) == audit["faults"], "Fault count")
    groups = defaultdict(list)
    pairs = Counter()
    rotations = Counter()
    exposure = Counter()
    for g in check:
        names = g["names"]
        require(names == [p["name"] for p in g["players"]], "Invalid names")
        require(len(set(names)) == len(names) and snow in names, "Invalid roster")
        require(set(names) <= rivals | {snow}, "Unexpected opponent")
        require(1 <= g["steps"] <= 1800, "Invalid step count")
        require(all(i == p["seat"] for i, p in enumerate(g["players"])), "Invalid seats")
        kind = g["group"]
        i = names.index(snow)
        if kind == "duel":
            require(len(names) == 2 and g["mode"] == 0 and g["boss"] == -1, "Duel settings")
            pairs[names[1-i], g["map"], g["seed"], i] += 1
        elif kind == "ffa":
            require(len(names) == 4 and g["mode"] == 1 and g["boss"] == -1, "FFA settings")
            require(g["map"] in FFA_MAPS, "FFA map")
            rotations[g["seed"], g["map"], tuple(names[i:]+names[:i]), i] += 1
            exposure.update(n for n in names if n != snow)
        elif kind in ("raid", "boss"):
            require(g["mode"] == 2 and g["map"] == "crown6", "Team settings")
            group = (["gptfull", "opus56", "helium", snow] if kind == "raid" else
                     [snow, "opus56", "helium", "deepseek"])
            k = g["boss"]
            require(k in range(4) and names == group[-k:] + group[:-k], "Team rotation")
            require(g["seed"] in range(seed+300, seed+325), "Team seed")
        else:
            raise ValueError("Unknown group")
        groups[kind].append((g, g["players"][i]))
    expected = Counter((n, m, s, i) for n in rivals for m in DUEL_MAPS
                       for s in range(seed, seed+sets) for i in range(2))
    require(pairs == expected, "Duel schedule")
    require(exposure == Counter({n: 36 for n in rivals}), "FFA exposure")
    require(len(rotations) == 360 and all(rotations[s, m, group, i] == 1
            for s, m, group, _ in rotations for i in range(4)), "Missing FFA rotation")
    require(len(groups["raid"]) == len(groups["boss"]) == 100, "Team size")
    for kind, series in groups.items():
        d = audit["group"][kind]
        require(d == main["fresh"]["group"][kind], "Summary mismatch")
        scores = Counter(outcome(g, p) for g, p in series)
        require(len(series) == d["n"], "Count for " + kind)
        require(tuple(scores[z] for z in (1, .5, 0)) == (d["w"], d["d"], d["l"]), "WDL")
        require(close((d["w"]+.5*d["d"])/d["n"], d["rate"]), "Scoring rate")
        require(close(mean(p["kills"] for _, p in series), d["kills"]), "Mean kills")
        if kind == "ffa":
            pts = [ffa_values(g) for g, p in series]
            require(close(mean(z[snow] for z in pts), d["score"]), "FFA score")
            require(close(mean(float(z[snow] > x)+.5*(z[snow] == x)
                               for z in pts for n, x in z.items() if n != snow), d["pair"]), "FFA pair rate")
    matchups = defaultdict(Counter)
    for g, _ in groups["ffa"]:
        points = ffa_values(g)
        for other, x in points.items():
            if other != snow:
                matchups[other][(points[snow] > x) - (points[snow] < x)] += 1
    with (folder / "ffa-validation.csv").open(encoding="utf-8-sig", newline="") as f:
        rows = list(csv.reader(f))[1:]
    require(len(rows) == len(rivals) and set(row[0] for row in rows) == rivals, "Mixed table")
    require(main["fresh"]["mixed"] == audit["mixed"], "Mixed summary")
    for name, label, n, wins, ties, losses, rate in rows:
        z = matchups[name]
        d = audit["mixed"][name]
        require(main["title"][name] == label, "Mixed label")
        require(int(n) == d["n"] == z.total() == 36, "Mixed count")
        require((int(wins), int(ties), int(losses)) == (z[1], z[0], z[-1]) ==
                (d["w"], d["d"], d["l"]), "Mixed results")
        require(close((z[1] + .5*z[0])/36, d["rate"]) and close(float(rate), d["rate"]), "Mixed rate")
    if "retest" in audit:
        retry = audit["retest"]
        flagged = [g for g in check if faults(g)]
        again = list(lines(folder / "fresh-retest.jsonl.gz"))
        require(list(map(key, flagged)) == list(map(key, again)), "Extra timing fixtures")
        require(len(again) == retry["n"], "Wrong retry count")
        require(sum(g["steps"] for g in again) == retry["steps"], "Retry length")
        require(Counter(n for g in again for n in faults(g)) == retry["faults"], "Retry faults")
        def snow_result(g):
            return outcome(g, g["players"][g["names"].index(snow)])
        require(sum(snow_result(a) != snow_result(b) for a, b in zip(flagged, again)) == retry["changed"],
                "Extra timing test outcomes")
        lookup = {key(g): g for g in again}
        for kind, series in groups.items():
            changed = Counter(snow_result(lookup.get(key(g), g)) for g, _ in series)
            want = retry["group"][kind]
            require(tuple(changed[z] for z in (1, .5, 0)) == (want["w"], want["d"], want["l"]),
                    "Revised extra outcomes")
    timing = audit["timing"]
    old = [g for g in games if faults(g)]
    require(len(old) == timing["original_count"] == timing["repeat_count"], "Timing tests")
    if old:
        new = list(lines(folder / "timing.jsonl.gz"))
        require(list(map(key, old)) == list(map(key, new)), "Timing fixtures")
        require(sum(len(faults(g)) for g in new) == timing["faults"], "Retest faults")
        def result(g):
            return outcome(g, g["players"][g["names"].index(snow)])
        require(sum(result(a) != result(b) for a, b in zip(old, new)) == timing["changed"], "Retest outcome")
    print(version, len(check), "unranked games and", len(old), "timing tests verified")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("version", nargs="?", default="v3")
    check_version(parser.parse_args().version)
