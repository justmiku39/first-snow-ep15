"""Check the published summaries and the score-bearing schedule independently.

Use Python 3.10+. No player binaries or credentials are required.
"""
from __future__ import annotations
import argparse
import gzip
import hashlib
import json
import math
import statistics
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
DUEL_MAPS = "dojo rooftop bamboo bridge dock tower".split()
FFA_MAPS = "arena4 harbor4 temple4".split()


def lines(path):
    with gzip.open(path, "rt", encoding="utf8") as f:
        for row in f:
            if row.strip():
                yield json.loads(row)


def require(cond, message):
    if not cond:
        raise ValueError(message)


def close(a, b):
    return math.isclose(a, b, abs_tol=1e-7)


def outcome(game, player):
    if game["mode"] == 2:
        return .5 if game["winner_team"] == -1 else float(game["winner_team"] == player["team"])
    if game["winner"] == -1 and player["rank"] == 1:
        return .5
    return float(game["winner"] == player["seat"])


def ffa_values(game):
    ps = game["players"]
    out = {}
    for p in ps:
        k = sum(q["rank"] < p["rank"] for q in ps)
        equal = sum(q["rank"] == p["rank"] for q in ps)
        place = 3 - k - (equal - 1) / 2
        out[p["name"]] = place + p["kills"]
    return out


def self_test():
    players = [
        {"name": "a", "rank": 1, "kills": 0},
        {"name": "b", "rank": 1, "kills": 0},
        {"name": "c", "rank": 3, "kills": 2},
        {"name": "d", "rank": 4, "kills": 0},
    ]
    require(ffa_values({"players": players}) == {"a": 2.5, "b": 2.5, "c": 3, "d": 0}, "Tied ranks")
    require(outcome({"mode": 0, "winner": -1}, players[0]) == .5, "Draw handling")


def verify(version, history=None):
    folder = ROOT / "results" / version
    summary = json.loads((folder / "summary.json").read_text(encoding="utf8"))
    code = (ROOT / "players" / version / "player.cpp").read_bytes().replace(b"\r\n", b"\n")
    require(hashlib.sha256(code).hexdigest() == summary["sha"], "Source SHA-256")
    require(len(code.decode("utf-8-sig")) == summary["size"] <= 262144, "Source length")
    snow = summary["entry"]
    games = list(lines(folder / "matches.jsonl.gz"))
    require(len(games) == summary["n"], "Game count")
    require(len({(g["slug"], g["id"]) for g in games}) == len(games), "Duplicate IDs")
    require(sum(g["steps"] for g in games) == summary["steps"], "Step count")
    require(all(g["names"] == [p["name"] for p in g["players"]] for g in games), "Seat labels")
    require(all(len(g["names"]) == len(set(g["names"])) for g in games), "Repeated players")
    require(all(g["names"].count(snow) == 1 for g in games), "Missing participant")
    require(all(set(g["names"]) <= set(summary["vs"]) | {snow} for g in games), "Roster mismatch")
    fixtures = Counter()
    opponents = {n: Counter() for n in summary["vs"]}
    scores = {k: Counter() for k in summary["group"]}
    ffa, versus = [], []
    slots = Counter()
    for g in games:
        kind = g["group"]
        i = g["names"].index(snow)
        p = g["players"][i]
        require(all(z["seat"] == j for j, z in enumerate(g["players"])), "Invalid seat order")
        require(1 <= g["steps"] <= 1800, "Invalid match length")
        result = outcome(g, p)
        scores[kind][result] += 1
        if kind == "duel":
            require(g["mode"] == 0 and len(g["players"]) == 2, "Duel mode")
            enemy = g["names"][1-i]
            fixtures[enemy, g["map"], g["seed"], i] += 1
            opponents[enemy][result] += 1
        if kind == "ffa":
            require(g["mode"] == 1 and len(g["players"]) == 4, "FFA mode")
            require(g["map"] in FFA_MAPS, "Unexpected FFA map")
            slots[g["map"], g["seed"], tuple(g["names"])] += 1
            points = ffa_values(g)
            ffa.append(points[snow])
            versus.extend((points[snow] > s) + .5 * (points[snow] == s)
                          for n, s in points.items() if n != snow)
    expected = Counter((n, m, seed, i) for n in summary["vs"] for m in DUEL_MAPS
                       for seed in range(13001, 13021) for i in (0, 1))
    require(fixtures == expected, "Missing or extra duel, seat, map or seed")
    require(len(ffa) == 672, "Wrong FFA size")
    require(close(statistics.mean(ffa), summary["group"]["ffa"]["score"]), "FFA score")
    require(close(statistics.mean(versus), summary["group"]["ffa"]["pair"]), "FFA comparisons")
    for counters, key in ((opponents, "vs"), (scores, "group")):
        for name, gameset in counters.items():
            d = summary[key][name]
            require(tuple(gameset[v] for v in (1, .5, 0)) == (d["w"], d["d"], d["l"]), name)
            require(d["n"] == sum(gameset.values()), "Total for " + name)
            require(close((d["w"] + .5 * d["d"]) / d["n"], d["rate"]), "Rate for " + name)
    if history:
        target = "nova" if len(opponents) == 30 else "gptfull"
        expected = Counter(
            (g["map"], g["seed"], tuple(snow if n == target else n for n in g["names"]))
            for g in lines(history) if g["mode"] == 1 and target in g["names"]
        )
        require(slots == expected, "Recorded FFA games differ from the source schedule")
    print(version, len(games), "matches verified,", len(fixtures), "duel slots,", len(ffa), "FFA games")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("version")
    parser.add_argument("--history", type=Path, help="source .jsonl.gz for exact FFA schedule verification")
    args = parser.parse_args()
    self_test()
    verify(args.version, args.history)
