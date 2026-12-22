"""Recalculate a local First Snow expansion with the upstream EP15 scoring scripts.

Example: python scripts/score_run.py ../meow-ai-arena/fight v1
The adjacent upstream checkout must contain the pinned tournament and results directories.
The optional --base argument specifies an extra public study using the same EP15 log format.
"""
from __future__ import annotations
import argparse
import gzip
import hashlib
import json
import math
import random
import sys
from collections import Counter
from pathlib import Path

REPO = Path(__file__).resolve().parents[1]


def jsonlines(file):
    with gzip.open(file, "rt", encoding="utf-8") as stream:
        return [json.loads(line) for line in stream if line.strip()]


def verify(data, rows, version):
    name = data["entry"]
    source = (REPO / "players" / version / "player.cpp").read_bytes()
    source = source.replace(b"\r\n", b"\n").replace(b"\r", b"\n")
    assert hashlib.sha256(source).hexdigest() == data["sha"]
    assert len(source.decode("utf-8-sig")) <= 262144
    assert len(rows) == data["n"]
    assert len({(r["slug"], r["id"]) for r in rows}) == len(rows)
    assert sum(r["steps"] for r in rows) == data["steps"]
    for r in rows:
        assert r["names"] == [p["name"] for p in r["players"]]
        assert r["names"].count(name) == 1
        assert all(p["seat"] == i for i, p in enumerate(r["players"]))
        assert len(set(r["names"])) == len(r["names"])
        assert r["steps"] <= 1800
    duel = [r for r in rows if r["group"] == "duel"]
    ffa = [r for r in rows if r["group"] == "ffa"]
    assert all(r["mode"] == 0 and len(r["names"]) == 2 for r in duel)
    assert all(r["mode"] == 1 and len(r["names"]) == 4 for r in ffa)
    slots = Counter(
        (next(k for k in r["names"] if k != name), r["map"], r["names"].index(name))
        for r in duel
    )
    assert set(slots.values()) == {20}
    assert len(slots) == 12 * len(data["vs"])
    assert len(duel) == data["group"]["duel"]["n"]
    assert len(ffa) == data["group"]["ffa"]["n"]
    return duel + ffa


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("fight", type=Path)
    cli.add_argument("version", nargs="?", default="v1")
    cli.add_argument("--base", type=Path, help="optional historical matches in jsonl.gz")
    cli.add_argument("--bootstrap", type=int, default=0, help="set 1000 for intervals")
    args = cli.parse_args()
    folder = REPO / "results" / args.version
    data = json.loads((folder / "summary.json").read_text(encoding="utf-8"))
    matches = verify(data, jsonlines(folder / "matches.jsonl.gz"), args.version)
    sys.path.insert(0, str(args.fight.resolve() / "tournament"))
    import rating
    import score
    results = args.fight / "results"
    seed = json.loads((results / "总榜20_成绩.json").read_text(encoding="utf-8"))["draw_seed"]
    if args.base:
        history = jsonlines(args.base)
        seed = data.get("expansion_seed", seed)
        players = data.get("base_players", sorted({k for r in history for k in r["names"]}))
    else:
        history = score.load_rows("总榜20")
        players = list(json.loads((results / "总榜20_编译.json").read_text(encoding="utf-8")))
    assert len(history) == data["ranking"]["raw"], "Check the historical data source"
    assert set(players) == set(data["vs"])
    assert data["entry"] not in players
    players.append(data["entry"])
    lot = players.copy()
    random.Random(str(seed) + ":ranking").shuffle(lot)
    report = rating.individual(
        score.observations(history + matches), players, lot, seed, boot=args.bootstrap
    )
    baseline = data["ranking"]
    assert report["ranking"] == baseline["ranking"]
    for key in report["ranking"]:
        result = report["players"][key]
        for field in ("duel_rating", "ffa_rating", "rating"):
            assert math.isclose(result[field], baseline["players"][key][field], abs_tol=1e-5)
        print(f"{result['rank']:2}. {key:24} {result['rating']:+8.2f}")
    print(f"Verified {len(matches):,} new rated games and {len(history):,} historical games.")
    if args.bootstrap:
        print("Map-resampled interval", report["players"][data["entry"]]["rating_ci95"])


if __name__ == "__main__":
    main()
