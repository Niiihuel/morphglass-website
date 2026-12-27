#!/usr/bin/env python3
# Created by niihuel on 2026/12/27.
# Copyright (c) 2026 niihuel. All rights reserved.
"""Measures the library on this machine, for the page of the performance: bench/results.json, that build.py draws.

    cmake -G Ninja -S bench -B .build/bench && ninja -C .build/bench Bench
    python3 bench/measure.py .build/bench/Bench

On Linux, in the session it is started from; close what else is working first. The window has to be seen, whole: a
compositor gives no frames to one that is not."""

import csv
import json
import os
import pathlib
import shutil
import statistics
import subprocess
import sys
import tempfile
import time

HERE = pathlib.Path(__file__).resolve().parent
ROUNDS, SECONDS, LAUNCHES = 3, 4, 40


def frames(bench, what, seconds, folder):
    """The rows of MORPHGLASS_FRAME_LOG: when each frame was drawn, and what it cost."""
    log = folder / "frames.csv"
    subprocess.run([bench, what, str(seconds)], env={**os.environ, "MORPHGLASS_FRAME_LOG": str(log)}, check=True,
                   stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=seconds + 20)
    parts = ("update", "analysis", "resources", "atlas", "compose", "encode")
    return [(float(row["time"]), sum(float(row[part]) for part in parts), float(row["gpu"])) for row in csv.DictReader(log.open())]


def screen(bench):
    """The pixels of the window, and how many times a second its screen asks for a frame."""
    with subprocess.Popen([bench, "first"], stdout=subprocess.PIPE, stderr=subprocess.DEVNULL) as program:
        _, width, height, rate = program.stdout.readline().split()
        program.kill()
    return {"width": int(width), "height": int(height), "rate": float(rate)}


def moving(bench, what, folder):
    cpu, gpu, gaps = [], [], []
    for _ in range(ROUNDS):
        rows = frames(bench, what, SECONDS, folder)
        # The first second is the start's.
        rows = [row for row in rows if row[0] > rows[0][0] + 1]
        cpu += [round(row[1], 3) for row in rows]
        gpu += [round(row[2], 3) for row in rows]
        gaps += [round((after[0] - before[0]) * 1000, 2) for before, after in zip(rows, rows[1:])]
    return {"cpu": cpu, "gpu": gpu, "gaps": gaps}


def launches(bench, folder, empty):
    """Milliseconds from the start of the program until it has handed over its first frame."""
    cache, taken = folder / "cache", []
    for _ in range(LAUNCHES + 1):
        if empty:
            shutil.rmtree(cache, ignore_errors=True)
        cache.mkdir(exist_ok=True)
        # Both keep what they compile there: the library, and the driver.
        env = {**os.environ, "XDG_CACHE_HOME": str(cache), "MESA_SHADER_CACHE_DIR": str(cache),
               "__GL_SHADER_DISK_CACHE_PATH": str(cache)}
        start = time.monotonic()
        with subprocess.Popen([bench, "first"], env=env, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL) as program:
            assert program.stdout.readline().startswith(b"shown")
            taken.append(round((time.monotonic() - start) * 1000, 1))
            program.kill()
        time.sleep(.1)
    # What one leaves for the next is written the first time.
    return taken[1:]


def resting(bench, folder):
    """Frames in every quarter of a second while a switch is turned twice, and what a window at rest takes."""
    rows = frames(bench, "tap", 11, folder)
    drawn = [0] * 40
    for at, *_ in rows:
        if 1 <= at < 11:
            drawn[int((at - 1) * 4)] += 1
    rows = frames(bench, "still", 12, folder)
    idle = sum(at > rows[0][0] + 2 for at, *_ in rows)
    with subprocess.Popen([bench, "still"], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL) as program:
        time.sleep(4)
        tasks = list(pathlib.Path(f"/proc/{program.pid}/task").iterdir())
        wakeups = lambda: sum(int(line.split()[1]) for task in tasks for line in (task / "status").open() if "ctxt" in line)
        # In nanoseconds, of all its threads.
        used = lambda: sum(int((task / "schedstat").read_text().split()[0]) for task in tasks)
        before, spent = wakeups(), used()
        time.sleep(20)
        still = {"wakeups": wakeups() - before, "cpu_ms": round((used() - spent) / 1e6, 3), "seconds": 20, "frames": idle}
        program.kill()
    # The timer turns it at 4 and at 8 seconds, and the first one is left out.
    return {"drawn": drawn, "turns": [3, 7], "still": still}


def main():
    bench = str(pathlib.Path(sys.argv[1]).resolve())
    path = HERE / "results.json"
    results = json.loads(path.read_text()) if path.exists() else {}
    results["screen"] = screen(bench)
    print(results["screen"])
    with tempfile.TemporaryDirectory() as name:
        folder = pathlib.Path(name)
        wanted = sys.argv[2:] or ["list", "switches", "segments", "launch", "rest"]
        for what in wanted:
            if what == "launch":
                results[what] = {"first": launches(bench, folder, True), "later": launches(bench, folder, False)}
            elif what == "rest":
                results[what] = resting(bench, folder)
            else:
                results[what] = moving(bench, what, folder)
                print(what, {key: statistics.median(values) for key, values in results[what].items()}, len(results[what]["cpu"]))
    path.write_text(json.dumps(results, separators=(",", ":")) + "\n")


if __name__ == "__main__":
    main()
