#!/usr/bin/env python3
"""Differential test of js2ct + ct2qjs against QuickJS itself.

Generates random programs in the supported JS subset, runs each one with qjs to
learn the final values of its variables, then compiles it with those values as
assert()s and runs it through js2ct -> ct2qjs -> bcrun.

Usage: test/fuzz/js_diff.py [--count N] [--seed FIRST_SEED] [--keep DIR]
The same seed always gives the same program. Failing programs are kept in DIR.
Override the binaries with JS2CT=, CT2QJS=, BCRUN=, QJS=.
"""
import argparse
import random
import tempfile
from collections import Counter
from pathlib import Path

from common import PRELUDE, binary, parallel, run


class Generator:
    def __init__(self, seed):
        self.r = random.Random(seed)
        self.names = 0
        self.functions = []  # (name, number of parameters)

    def fresh(self, prefix):
        self.names += 1
        return f"{prefix}{self.names}"

    def literal(self):
        return self.r.choice(["0", "1", "2", "3", "7", "10", "255", "0.5", "1.25", "0.1", "2147483647",
                              "2147483648", "3000000000", str(self.r.randint(0, 100))])

    def number(self, scope, depth=0):
        r, k = self.r, self.r.random()
        if depth > 2 or k < .25:
            return self.literal() if not scope or r.random() < .4 else r.choice(scope)
        sub = lambda: self.number(scope, depth + 1)
        if k < .65:
            return f"({sub()} {r.choice('+ - * / % & | ^ << >>'.split())} {sub()})"
        if k < .77:
            return f"({r.choice('-~+')}{sub()})"
        if k < .85:
            return f"({sub()} {r.choice(['&&', '||'])} {sub()})"
        if k < .92 and scope:
            return f"({r.choice(scope)} {r.choice(['=', '+=', '-=', '*='])} {sub()})"
        if self.functions:
            name, arity = r.choice(self.functions)
            return f"{name}({', '.join(sub() for _ in range(arity))})"
        return self.literal()

    def condition(self, scope, depth=0):
        r, k = self.r, self.r.random()
        if k < .7 or depth > 1:
            op = r.choice(["<", "<=", ">", ">=", "==", "!=", "===", "!=="])
            return f"({self.number(scope, 2)} {op} {self.number(scope, 2)})"
        if k < .9:
            return f"({self.condition(scope, depth + 1)} {r.choice(['&&', '||'])} {self.condition(scope, depth + 1)})"
        return f"(!{self.condition(scope, depth + 1)})"

    def leave(self, scope, in_function, in_loop):
        ways = ["break;", "continue;"] * in_loop + [f"return {self.number(scope)};", "return;"] * in_function
        return self.r.choice(ways)

    def block(self, scope, depth, in_function, in_loop):
        body = self.statements(list(scope), depth, self.r.randint(1, 3), in_function, in_loop)
        if (in_function or in_loop) and self.r.random() < .3:
            body.append(self.leave(scope, in_function, in_loop))
        return "{ " + " ".join(body) + " }"

    def branch(self, scope, depth, in_function, in_loop):
        text = f"if ({self.condition(scope)}) {self.block(scope, depth, in_function, in_loop)}"
        k = self.r.random()
        if k < .2 and depth < 3:
            return f"{text} else {self.branch(scope, depth + 1, in_function, in_loop)}"
        if k < .5:
            return f"{text} else {self.block(scope, depth, in_function, in_loop)}"
        return text

    def loop(self, scope, depth, in_function):
        i, n, body = self.fresh("i"), self.r.randint(0, 6), self.block(scope, depth, in_function, True)
        # the counter goes first in while/do, so that `continue` cannot skip it
        return self.r.choice([
            f"for (let {i} = 0; {i} < {n}; {i} = {i} + 1) {body}",
            f"for (let {i} = 0; ; {i} += 1) {{ if ({i} >= {n}) {{ break; }} {body} }}",
            f"let {i} = 0; while ({i} < {n}) {{ {i} = {i} + 1; {body} }}",
            f"let {i} = 0; do {{ {i} = {i} + 1; {body} }} while ({i} < {n});",
        ])

    def statements(self, scope, depth, count, in_function, in_loop):
        out, r = [], self.r
        for _ in range(count):
            k = r.random()
            if k < .2 or not scope:
                name = self.fresh("v")
                out.append(f"let {name} = {self.number(scope)};")
                scope.append(name)
            elif k < .5:
                out.append(f"{r.choice(scope)} {r.choice(['=', '+=', '-='])} {self.number(scope)};")
            elif k < .72 and depth < 3:
                out.append(self.branch(scope, depth + 1, in_function, in_loop))
            elif k < .9 and depth < 3:
                out.append(self.loop(scope, depth + 1, in_function))
            else:
                a = self.fresh("a")
                out.append(f"let {a} = [{self.number(scope)}, {self.number(scope)}]; "
                           f"{a}[{r.randint(0, 3)}] = {self.number(scope)}; {r.choice(scope)} = {a}[{r.randint(0, 1)}];")
        return out

    def program(self):
        lines = []
        for _ in range(self.r.randint(1, 3)):
            name, params = self.fresh("f"), [self.fresh("p") for _ in range(self.r.randint(0, 3))]
            body = self.statements(list(params), 0, self.r.randint(2, 5), True, False)
            if self.r.random() < .6:
                body.append(f"return {self.number(params)};")
            lines.append(f"function {name}({', '.join(params)}) {{ {' '.join(body)} }}")
            self.functions.append((name, len(params)))

        scope = ["x", "y", "z"]
        lines += [f"let {v} = {self.literal()};" for v in scope]
        lines += self.statements(list(scope), 0, self.r.randint(3, 8), False, False)
        for name, arity in self.functions:
            result = self.fresh("r")
            lines.append(f"let {result} = {name}({', '.join(self.literal() for _ in range(arity))});")
            scope.append(result)
        return lines, scope


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--count", type=int, default=1000)
    parser.add_argument("--seed", type=int, default=0)
    parser.add_argument("--keep", type=Path)
    args = parser.parse_args()
    js2ct, ct2qjs, bcrun, qjs = map(binary, ("js2ct", "ct2qjs", "bcrun", "qjs"))

    def check(seed, directory):
        lines, scope = Generator(seed).program()
        source, ct, bytecode = (directory / f"{seed}{suffix}" for suffix in (".js", ".ct", ".qbc"))
        text = "\n".join(lines) + "\n"

        source.write_text(text + "".join(f'print("" + {v});\n' for v in scope))
        status, output = run([qjs, str(source)], 5)
        if status != 0:
            return seed, "skipped", output  # for example a stack overflow in QuickJS itself

        values = output.split("\n")
        source.write_text(text + "".join(f'assert(("" + {v}) === "{e}");\n' for v, e in zip(scope, values)))
        for stage, command in (("js2ct", [js2ct, source, "-o", ct]),
                               ("ct2qjs", [ct2qjs, ct, "-p", PRELUDE, "-o", bytecode]),
                               ("bcrun", [bcrun, bytecode])):
            status, output = run([str(c) for c in command], 10)
            if status != 0:
                return seed, f"failed in {stage}", f"exit {status}: {output[-200:]}"
        return seed, "ok", ""

    with tempfile.TemporaryDirectory() as tmp:
        directory = args.keep or Path(tmp)
        directory.mkdir(parents=True, exist_ok=True)
        results = parallel(lambda seed: check(seed, directory), range(args.seed, args.seed + args.count))

    totals = Counter(kind for _, kind, _ in results)
    failures = [r for r in results if r[1].startswith("failed")]
    for seed, kind, detail in failures[:10]:
        print(f"seed {seed}: {kind}: {' '.join(detail.split())}")
    print(", ".join(f"{kind}: {n}" for kind, n in totals.most_common()))
    raise SystemExit(bool(failures) or not totals["ok"])


if __name__ == "__main__":
    main()
