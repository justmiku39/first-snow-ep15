"""Compare two complete EP15 runs on the identical individual schedule.

A duel gives a player 1 for a win and half a point for a draw. For a free-for-all,
compare the placement-plus-kill total with each rival and average those outcomes.
A score of 1 means that the bot outscored all three rivals. Only the referee
ratings, calculated separately by score_run.py, determine the ordering
within this independent study.
"""
from __future__ import annotations
import argparse
from collections import Counter, defaultdict
import csv
import hashlib
import json
from pathlib import Path
from statistics import mean

from check_records import ROOT, ffa_values, lines, outcome, require


def read_run(version, validation=None):
    directory = ROOT / "results" / version
    summary = json.loads((directory / "summary.json").read_text(encoding="utf-8"))
    player = summary["entry"]
    main = directory / "matches.jsonl.gz"
    expected = summary["ranking"]["extra"]
    meta = None
    if validation:
        extra = ROOT / "results" / validation
        if version == validation:
            main = extra / "fresh.jsonl.gz"
            meta = json.loads((extra / "validation.json").read_text(encoding="utf-8"))
        else:
            main = extra / ("control-" + version + ".jsonl.gz")
            meta = json.loads((extra / ("control-" + version + ".json")).read_text(encoding="utf-8"))
        require(meta["sha"] == summary["sha"], "Control build mismatch")
        source = (ROOT / "players" / version / "player.cpp").read_bytes().replace(b"\r\n", b"\n")
        require(hashlib.sha256(source).hexdigest() == summary["sha"], "Invalid build SHA-256")
        expected = meta["group"]["duel"]["n"] + meta["group"]["ffa"]["n"]
    fixtures = {}
    counts = Counter()
    total_steps = 0
    faults = Counter()
    for game in lines(main):
        total_steps += game["steps"]
        require([p["name"] for p in game["players"]] == game["names"], "Wrong seat order")
        require(all(p["seat"] == i for i, p in enumerate(game["players"])), "Seat mismatch")
        faults.update(p["name"] for p in game["players"] if p["status"] != "ok" or p["faults_total"]
                      or p["timeouts"] or p["invalid"])
        mode = game["group"]
        if mode not in ("duel", "ffa"):
            continue
        seats = tuple(None if k == player else k for k in game["names"])
        key = mode, game["map"], game["seed"], seats
        require(key not in fixtures and seats.count(None) == 1, "Invalid fixture")
        seat = seats.index(None)
        p = game["players"][seat]
        if mode == "duel":
            value = outcome(game, p)
        else:
            scores = ffa_values(game)
            mine = scores.pop(player)
            require(len(scores) == 3, "Expected four players")
            value = mean((mine > x) + .5 * (mine == x) for x in scores.values())
        bad = any(q["faults_total"] or q["timeouts"] or q["invalid"] or q["status"] != "ok"
                  for q in game["players"])
        counts[mode, outcome(game, p)] += 1
        fixtures[key] = (value, bad, int(outcome(game, p) == 1), p["kills"])
    require(len(fixtures) == expected, "Incomplete schedule")
    if meta:
        require(expected == 1440, "Validation schedule size")
        require(total_steps == meta["steps"] and faults == meta["faults"], "Validation audit mismatch")
        for mode in ("duel", "ffa"):
            tallies = meta["group"][mode]
            require(tuple(counts[mode, k] for k in (1, .5, 0)) ==
                    tuple(tallies[k] for k in ("w", "d", "l")), "Validation outcomes")
            score = mean(item[0] for key, item in fixtures.items() if key[0] == mode)
            require(abs(score - tallies["pair"]) < 1e-9, "Validation points")
        scored_seeds = {g["seed"] for g in lines(directory / "matches.jsonl.gz")}
        require(scored_seeds.isdisjoint(key[2] for key in fixtures), "Seed reused from the ranking")
    return fixtures


def compare(before, after, validation=False):
    tag = after if validation else None
    old, new = read_run(before, tag), read_run(after, tag)
    require(old.keys() == new.keys(), "The full ranked schedules differ. Use compare_runs.py for common duels.")
    groups = defaultdict(list)
    for key, a in old.items():
        mode, arena, _, seats = key
        b = new[key]
        keys = [("combined", "all"), ("map", arena), ("seat", str(seats.index(None)))]
        if mode == "duel":
            keys.append(("opponent", seats[1-seats.index(None)]))
        for subset in ("all", "fault_free"):
            if subset == "fault_free" and (a[1] or b[1]):
                continue
            for split, label in keys:
                groups[subset, mode, split, label].append((a, b))
    out = []
    for (subset, mode, split, label), pairs in sorted(groups.items()):
        shifts = Counter((b[0] > a[0]) - (b[0] < a[0]) for a, b in pairs)
        x, y = (mean(pair[build][0] for pair in pairs) for build in (0, 1))
        firsts = [sum(pair[build][2] for pair in pairs) for build in (0, 1)]
        kills = [sum(pair[build][3] for pair in pairs) for build in (0, 1)]
        out.append(dict(subset=subset, mode=mode, split=split, name=label, games=len(pairs),
                        higher=shifts[1], equal=shifts[0], lower=shifts[-1],
                        before_score=x, after_score=y, change_pp=100*(y-x),
                        before_wins=firsts[0], after_wins=firsts[1],
                        before_kills=kills[0], after_kills=kills[1]))
    return out


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("before")
    cli.add_argument("after")
    cli.add_argument("--csv", type=Path)
    cli.add_argument("--validation", action="store_true",
                     help="compare the separate control games and the later run's fresh seeds")
    args = cli.parse_args()
    rows = compare(args.before, args.after, args.validation)
    for row in rows:
        if row["split"] == "combined":
            print("{subset:10} {mode:5} {games:5}   {before_score:7.3%} -> {after_score:7.3%}   "
                  "{change_pp:+.3f} pp    higher/equal/lower {higher}/{equal}/{lower}".format(**row))
    if args.csv:
        with args.csv.open("x", encoding="utf-8-sig", newline="") as stream:
            writer = csv.DictWriter(stream, fieldnames=list(rows[0]), lineterminator="\n")
            writer.writeheader()
            writer.writerows(rows)
