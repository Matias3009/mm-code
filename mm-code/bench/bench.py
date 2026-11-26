#!/usr/bin/env python3
"""mmcode vs Lua vs Python on the same algorithms.

Measures wall time (best of RUNS) and the max RSS of each process.
Usage: python3 bench/bench.py [path-to-mmcode_test]   (Linux/macOS)
"""
import os
import shutil
import sys
import tempfile
import time

RUNS = 7
HERE = os.path.dirname(os.path.abspath(__file__))
MM = os.path.abspath(sys.argv[1]) if len(sys.argv) > 1 else \
    os.path.join(HERE, "..", "build", "mmcode_test")
LUA = shutil.which("lua5.4") or shutil.which("lua")
PY = sys.executable


GNU_TIME = "/usr/bin/time" if os.path.exists("/usr/bin/time") else None


def spawn(cmd, stdout, stderr=os.devnull):
    """Runs cmd with posix_spawn and waits for it."""
    exe = shutil.which(cmd[0]) or cmd[0]
    actions = [(os.POSIX_SPAWN_OPEN, 1, stdout, os.O_WRONLY | os.O_TRUNC, 0),
               (os.POSIX_SPAWN_OPEN, 2, stderr, os.O_WRONLY, 0)]
    pid = os.posix_spawn(exe, cmd, os.environ, file_actions=actions)
    os.waitpid(pid, 0)


def measure(cmd):
    """Returns (best seconds, max RSS in MB or None, stdout).

    The time is the best of RUNS direct runs. The memory is measured once
    through GNU time: a child of this Python process would report Python's
    own memory as its max RSS.
    """
    best = float("inf")
    with tempfile.NamedTemporaryFile() as out, tempfile.NamedTemporaryFile() as mem:
        for _ in range(RUNS):
            t0 = time.perf_counter()
            spawn(cmd, out.name)
            best = min(best, time.perf_counter() - t0)
        text = open(out.name).read().strip()
        rss = None
        if GNU_TIME:
            spawn([GNU_TIME, "-f", "%M", "-o", mem.name] + cmd, os.devnull)
            rss = int(open(mem.name).read().split()[-1]) / 1024
    return best, rss, text


def main():
    for test in ("primes", "primes_mod"):
        f = lambda ext: os.path.join(HERE, test + ext)
        rows = [("mmcode", [MM, f(".mm"), "200"])]
        if LUA:
            rows.append(("Lua 5.4", [LUA, f(".lua")]))
        rows.append(("Python %d.%d" % sys.version_info[:2], [PY, f(".py")]))

        results = [(name,) + measure(cmd) for name, cmd in rows]
        base = next((r[1] for r in results if r[0].startswith("Lua")), None)

        print("\n### %s.*\n" % test)
        print("| Language | Time | vs Lua | Max RSS | Output |")
        print("|---|---|---|---|---|")
        for name, t, rss, out in results:
            ratio = "%.2fx" % (base / t) if base else "-"
            mem = "%.1f MB" % rss if rss is not None else "n/a"
            print("| %s | %.3f s | %s | %s | %s |"
                  % (name, t, ratio, mem, out.splitlines()[-1] if out else "?"))


if __name__ == "__main__":
    main()
