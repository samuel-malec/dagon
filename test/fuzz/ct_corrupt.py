#!/usr/bin/env python3
"""Robustness test of ct2qjs: corrupted .ct files must be rejected or compiled, never crash or hang.

Takes the programs in test/ct2qjs/demo, drops, duplicates or swaps a few lines and
words, and compiles the result. If it still compiles, the bytecode must not crash
bcrun either; a JavaScript exception is fine, and so is a program that loops forever.

Usage: test/fuzz/ct_corrupt.py [--count N] [--seed FIRST_SEED] [--keep DIR]
Override the binaries with CT2QJS=, BCRUN=.
"""
import argparse
import random
import tempfile
from collections import Counter
from pathlib import Path

from common import PRELUDE, ROOT, binary, crashed, parallel, run

WORDS = "jsvalue num → a %1 cons_1 cons_1.5 run λ ( ) f_j_j call opt join ∅ get set pop push not copy assert".split()


def corrupt(sources, seed):
    r = random.Random(seed)
    lines = r.choice(sources).split("\n")
    for _ in range(r.randint(1, 2)):
        i, k = r.randrange(len(lines)), r.random()
        words = lines[i].split()
        if k < .2:
            lines.insert(i, r.choice(lines))
        elif k < .35 and len(lines) > 1:
            del lines[i]
        elif words:
            j = r.randrange(len(words))
            words[j:j + 1] = [] if k < .7 else [r.choice(WORDS)]
            lines[i] = " ".join(words)
    return "\n".join(lines)


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--count", type=int, default=2000)
    parser.add_argument("--seed", type=int, default=0)
    parser.add_argument("--keep", type=Path)
    args = parser.parse_args()
    ct2qjs, bcrun = binary("ct2qjs"), binary("bcrun")
    # the deep_* programs are slow by design
    sources = [f.read_text() for f in sorted((ROOT / "test/ct2qjs/demo").glob("*.ct")) if "deep" not in f.name]

    def check(seed, directory):
        source, bytecode = directory / f"{seed}.ct", directory / f"{seed}.qbc"
        source.write_text(corrupt(sources, seed))
        status, _ = run([ct2qjs, str(source), "-p", str(PRELUDE), "-o", str(bytecode)], 10)
        if status != 0:
            return seed, "failed: ct2qjs crashed or hung" if crashed(status) else "rejected"
        status, _ = run([bcrun, str(bytecode)], 2)
        if status == "timeout":
            return seed, "loops"
        return seed, "failed: bcrun crashed" if crashed(status) else "compiled"

    with tempfile.TemporaryDirectory() as tmp:
        directory = args.keep or Path(tmp)
        directory.mkdir(parents=True, exist_ok=True)
        results = parallel(lambda seed: check(seed, directory), range(args.seed, args.seed + args.count))

    totals = Counter(kind for _, kind in results)
    failures = [r for r in results if r[1].startswith("failed")]
    for seed, kind in failures[:10]:
        print(f"seed {seed}: {kind}")
    print(", ".join(f"{kind}: {n}" for kind, n in totals.most_common()))
    raise SystemExit(bool(failures))


if __name__ == "__main__":
    main()
