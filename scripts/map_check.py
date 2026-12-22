"""Omit one entire map at a time, including its historical matches. Diagnostic only."""
import argparse
import csv
import hashlib
import json
from pathlib import Path
import random
import sys

from score_run import REPO, jsonlines, verify


def run(fight, version, base):
    sys.path.insert(0, str(fight.resolve() / "tournament"))
    import score
    import rating
    folder = REPO / "results" / version
    d = json.loads((folder / "summary.json").read_text(encoding="utf8"))
    if hashlib.sha256(base.read_bytes()).hexdigest() != d["base_sha256"]:
        raise ValueError("Historical data SHA-256 does not match")
    main = verify(d, jsonlines(folder / "matches.jsonl.gz"), version)
    history = jsonlines(base)
    if len(history) != d["ranking"]["raw"]:
        raise ValueError("Wrong base size")
    entry = d["entry"]
    players = d["base_players"] + [entry]
    seed = d["expansion_seed"]
    lot = players.copy()
    random.Random(seed + ":ranking").shuffle(lot)
    obs = score.observations(history + main)
    del history
    result = []
    for mode, name in sorted({(game["mode"], game["map"]) for game, _ in obs}):
        keep = [(game, pts) for game, pts in obs if (game["mode"], game["map"]) != (mode, name)]
        report = rating.individual(keep, players, lot, seed, boot=0)
        snow = report["players"][entry]
        best = next(k for k in report["ranking"] if k != entry)
        lead = snow["rating"] - report["players"][best]["rating"]
        result.append(["duel" if mode == 0 else "ffa", name, len(keep), snow["rank"],
                       round(snow["rating"], 4), best, round(lead, 4)])
    return result


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("fight", type=Path)
    parser.add_argument("version")
    parser.add_argument("--base", type=Path, required=True)
    parser.add_argument("--csv", type=Path)
    args = parser.parse_args()
    rows = run(args.fight, args.version, args.base)
    header = ["mode", "omitted_map", "remaining_games", "rank", "rating", "best_rival", "lead"]
    print(*header)
    for row in rows:
        print(*row)
    if args.csv:
        with args.csv.open("x", encoding="utf-8-sig", newline="") as f:
            csv.writer(f).writerows([header] + rows)
