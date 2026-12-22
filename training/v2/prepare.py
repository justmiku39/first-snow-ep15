"""Use your own trusted EP15 replays and keep one match entirely in a single split."""
import random
import subprocess
import sys
from pathlib import Path
from collections import Counter


def inspect(file):
    with file.open(encoding="utf-8") as stream:
        if not stream.readline().startswith("FIGHT-REPLAY "):
            raise ValueError("Expected a referee replay")
        mode = None
        actors = {}
        for line in stream:
            if line.startswith("MODE "):
                mode = int(line.split()[1])
            elif line.startswith("PLAYER "):
                _, seat, name, *_ = line.split()
                actors[int(seat)] = name
            elif line.startswith("S "):
                break
    if mode not in (0, 1) or len(actors) not in (2, 4):
        raise ValueError("Use only two-player duels and four-player free-for-all games")
    return actors


if __name__ == "__main__":
    # Input TSV columns: seat number, replay path relative to the list file.
    path = Path(sys.argv[1]).resolve()
    seen = set()
    games = []
    for line in path.read_text(encoding="utf-8-sig").splitlines():
        if not line.strip() or line.startswith("#"):
            continue
        seat, filename = line.split("\t", 1)
        replay = (path.parent / filename).resolve()
        if replay in seen or int(seat) not in inspect(replay):
            raise ValueError("Duplicate file or invalid seat")
        seen.add(replay)
        games.append((int(seat), str(replay)))
    if len(games) < 26:
        raise ValueError("This example needs at least 26 replays including duels")
    random.Random(72963).shuffle(games)
    Path("data").mkdir(exist_ok=True)
    for split, selected in [("test", games[::13]), ("train", [g for i, g in enumerate(games) if i % 13])]:
        if not any(len(inspect(Path(f))) == 2 for _, f in selected):
            raise ValueError("Both sets must include duels")
        manifest = "".join(f"{seat} {file}\n" for seat, file in selected)
        subprocess.run(["./extract.exe", "data/r3_" + split + ".bin"], input=manifest,
                       check=True, text=True, encoding="utf-8")
        print(split, len(selected), "games")
