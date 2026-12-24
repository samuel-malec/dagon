"""Shared by the fuzzers: finding the binaries and running them on many cores."""
import os
import subprocess
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
PRELUDE = ROOT / "src/cthu_core/js_dial"


def binary(name):
    override = os.environ.get(name.upper())
    candidates = [Path(override)] if override else [ROOT / d / name for d in ("build", "cmake-build-debug")]
    for c in candidates:
        if os.access(c, os.X_OK):
            return str(c)
    raise SystemExit(f"error: no '{name}' binary; build it or set {name.upper()}=/path/to/{name}")


def run(cmd, timeout):
    """Exit status (negative for a signal, 'timeout' if killed) and combined output."""
    try:
        p = subprocess.run(cmd, capture_output=True, text=True, errors="replace", timeout=timeout)
        return p.returncode, p.stdout + p.stderr
    except subprocess.TimeoutExpired:
        return "timeout", ""


def crashed(status):
    return status == "timeout" or status < 0 or status >= 128


def parallel(fn, items):
    with ThreadPoolExecutor(max(2, (os.cpu_count() or 4) // 2)) as pool:
        return list(pool.map(fn, items))
