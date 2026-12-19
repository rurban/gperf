#!/usr/bin/env python3
# Measures gperf's algorithms and draws the performance graphs of the
# manual.
#
# Copyright (C) 2022, 2026 Free Software Foundation, Inc.
# Written by Reini Urban.
#
# This file is part of GNU GPERF.
#
# This program is free software: you can redistribute it and/or modify
# it under the terms of the GNU General Public License as published by
# the Free Software Foundation; either version 3 of the License, or
# (at your option) any later version.
#
# This program is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
# GNU General Public License for more details.
#
# You should have received a copy of the GNU General Public License
# along with this program.  If not, see <https://www.gnu.org/licenses/>.
#
# Requires python3 with plotly and kaleido (pip install plotly kaleido),
# Chrome or Chromium for the image export, and pdftops from poppler.
#
# Usage: perf.py [--gperf ../src/gperf] [--srcdir .] [--outdir ../doc]
#                [--max-size N]
# Writes the graphs run, size, tables and compile for string keys, as
# .svg, .png, .pdf and .eps, and perf-intkeys.texi, a table for integer
# keys, into OUTDIR.

import argparse
import os
import random
import re
import shutil
import subprocess
import sys
import tempfile
import time

STRING_OPTIONS = ["--classic", "--chm", "--chm3", "--bdz"]
STRING_SIZES = [20, 50, 100, 200, 500, 1000, 2000, 5000, 10000, 20000,
                50000, 100000, 200000, 500000, 1000000]
# The classic algorithm takes minutes beyond this size.
CLASSIC_MAX_SIZE = 20000
INTKEY_OPTIONS = ["--intkeys", "--classic", "--chm", "--bdz"]
# The hash tables in the generated code, without the keywords: the
# asso_values[] of the classic algorithm, the g[] of CHM and CHM3, and the
# bit vectors and rank tables of BDZ.
TABLE_SYMBOL = re.compile(r"(asso_values|g|g1|g2|holes32|holes64k)(\.\d+)?")
INTKEY_SIZES = [100, 1000, 10000]
TIMEOUT = 300
RUNS = 5
CC = os.environ.get("CC", "cc")
CFLAGS = os.environ.get("CFLAGS", "-O2").split()


_dictionary = None


def words(n, rng):
    """N distinct keywords: dictionary words, else random identifiers."""
    global _dictionary
    if _dictionary is None:
        _dictionary = []
        if os.path.exists("/usr/share/dict/words"):
            with open("/usr/share/dict/words", encoding="latin-1") as f:
                _dictionary = sorted(
                    {w.strip() for w in f
                     if re.fullmatch(r"[A-Za-z][A-Za-z0-9_'-]*\n?", w)})
    pool = _dictionary
    if len(pool) >= n:
        return rng.sample(pool, n)
    alpha = "abcdefghijklmnopqrstuvwxyz0123456789_"
    keys = set(pool)
    while len(keys) < n:
        keys.add(rng.choice(alpha[:26]) + "".join(
            rng.choice(alpha) for _ in range(rng.randint(1, 15))))
    return rng.sample(sorted(keys), n)


def intkey_sets(srcdir):
    """The integer key sets: (name, keys as strings)."""
    sets = []
    http = []
    with open(os.path.join(srcdir, "intkeys1.gperf")) as f:
        in_keys = False
        for line in f:
            line = line.strip()
            if line == "%%":
                if in_keys:
                    break
                in_keys = True
            elif in_keys and line:
                http.append(line)
    sets.append(("HTTP status codes", http))
    for n in INTKEY_SIZES:
        sets.append(("regular, 100 + 7 i", [str(100 + 7 * i) for i in range(n)]))
    for n in INTKEY_SIZES:
        # Blocks of 32 consecutive code points, like Unicode scripts.
        sets.append(("blocks of 32", ["0x%X" % (0x100 * (i // 32) + i % 32)
                                      for i in range(n)]))
    return sets


def table_size(obj):
    """The size of the hash tables in the object file OBJ, in bytes."""
    out = subprocess.run(["nm", "-S", obj], capture_output=True, text=True,
                         check=True).stdout
    size = 0
    for line in out.splitlines():
        fields = line.split()
        if len(fields) == 4 and TABLE_SYMBOL.fullmatch(fields[3]):
            size += int(fields[1], 16)
    return size


def measure(gperf, tmpdir, keys, option, intkeys=False):
    """Returns (gperf seconds, object bytes, ns per lookup, hash table
    bytes), None if failed."""
    gp = os.path.join(tmpdir, "keys.gperf")
    with open(gp, "w") as f:
        f.write("\n".join(keys) + "\n")
    c = os.path.join(tmpdir, "gen.c")
    obj = os.path.join(tmpdir, "gen.o")
    exe = os.path.join(tmpdir, "gen")
    cmd = [gperf, "-I"] + option.split() + [gp]
    t0 = time.perf_counter()
    try:
        with open(c, "w") as out:
            r = subprocess.run(cmd, stdout=out, stderr=subprocess.PIPE,
                               timeout=TIMEOUT)
    except subprocess.TimeoutExpired:
        print("  timeout", file=sys.stderr)
        return None
    seconds = time.perf_counter() - t0
    if r.returncode != 0:
        print("  " + r.stderr.decode(errors="replace").strip(), file=sys.stderr)
        return None
    driver = os.path.join(tmpdir, "perf_test_int.o" if intkeys
                          else "perf_test.o")
    subprocess.run([CC] + CFLAGS + ["-c", c, "-o", obj], check=True)
    subprocess.run([CC] + CFLAGS + [obj, driver, "-o", exe], check=True)
    size = int(subprocess.run(["size", obj], capture_output=True, text=True,
                              check=True).stdout.splitlines()[1].split()[3])
    with open(os.path.join(tmpdir, "keys.txt"), "w") as f:
        f.write("\n".join(keys) + "\n")
    # The fastest of several runs, to reduce the noise of other processes.
    ns = min(float(subprocess.run([exe, os.path.join(tmpdir, "keys.txt")],
                                  capture_output=True, text=True,
                                  check=True).stdout)
             for _ in range(RUNS))
    return seconds, size, ns, table_size(obj)


def plot(results, metric, title, ytitle, scale, path,
         options=STRING_OPTIONS):
    import plotly.graph_objs as go
    colors = ["#003f5c", "#006400", "#955196", "#dd5182", "#ff6e54", "#ffa600"]
    traces = []
    for option in options:
        idx = STRING_OPTIONS.index(option)
        # A log axis cannot show 0, e.g. tables that the compiler folded
        # into the code.
        points = [(n, r[metric] * scale) for n, r in results[option]
                  if r[metric] > 0]
        traces.append(go.Scatter(
            x=[p[0] for p in points], y=[p[1] for p in points],
            name=option.lstrip("-"), mode="lines+markers",
            marker=dict(color=colors[idx % len(colors)]),
            line=dict(width=2,
                      dash="solid" if option == "--classic" else "dot")))
    fig = go.Figure(data=traces)
    grid = "#C9C9C9"
    fig.update_layout(
        plot_bgcolor="#F9F9F9", paper_bgcolor="#F6F8FA", title=title,
        xaxis=dict(title="Number of keywords", type="log", showgrid=True,
                   gridcolor=grid),
        yaxis=dict(title=ytitle, type="log", showgrid=True, gridcolor=grid),
        legend=dict(yanchor="top", xanchor="left", x=0.01, y=0.99))
    # SVG for the web, PNG for the HTML and info manual, PDF for pdftex,
    # EPS for TeX's DVI output.
    for ext in ("svg", "png", "pdf"):
        fig.write_image("%s.%s" % (path, ext), width=740, height=500)
    subprocess.run(["pdftops", "-eps", path + ".pdf", path + ".eps"],
                   check=True)


def intkeys_texi(rows, version, path):
    with open(path, "w") as f:
        f.write("@c Generated by tests/perf.py with %s.  Do not edit.\n"
                % version)
        f.write("@multitable @columnfractions .26 .08 .16 .16 .16 .18\n")
        f.write("@headitem Keys @tab Number @tab Option @tab gperf ms"
                " @tab Size (bytes) @tab ns per lookup\n")
        for name, n, option, r in rows:
            opt = "@samp{%s}" % option
            if r is None:
                f.write("@item %s @tab %d @tab %s @tab failed @tab @tab\n"
                        % (name, n, opt))
            else:
                f.write("@item %s @tab %d @tab %s @tab %.1f @tab %d @tab %.1f\n"
                        % (name, n, opt, r[0] * 1000, r[1], r[2]))
        f.write("@end multitable\n")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--gperf", default="../src/gperf")
    ap.add_argument("--srcdir", default=os.path.dirname(sys.argv[0]) or ".")
    ap.add_argument("--outdir", default="../doc")
    ap.add_argument("--max-size", type=int, default=max(STRING_SIZES))
    args = ap.parse_args()
    gperf = os.path.abspath(args.gperf)
    version = subprocess.run([gperf, "--version"], capture_output=True,
                             text=True, check=True).stdout.splitlines()[0]
    rng = random.Random(0xbeef)
    tmpdir = tempfile.mkdtemp(prefix="gperf-perf-")
    try:
        driver = os.path.join(args.srcdir, "perf_test.c")
        subprocess.run([CC] + CFLAGS + ["-c", driver, "-o",
                        os.path.join(tmpdir, "perf_test.o")], check=True)
        subprocess.run([CC] + CFLAGS + ["-DINTKEYS", "-c", driver, "-o",
                        os.path.join(tmpdir, "perf_test_int.o")], check=True)

        results = {option: [] for option in STRING_OPTIONS}
        for n in [s for s in STRING_SIZES if s <= args.max_size]:
            keys = words(n, rng)
            for option in STRING_OPTIONS:
                if option == "--classic" and n > CLASSIC_MAX_SIZE:
                    continue
                r = measure(gperf, tmpdir, keys, option)
                if r:
                    results[option].append((n, r))
                    print("%7d %-9s %8.1f ns %10d bytes %9d table bytes"
                          " %8.2f s" % (n, option, r[2], r[1], r[3], r[0]),
                          file=sys.stderr)
        plot(results, 2, "run-times (%s)" % version, "ns per lookup", 1,
             os.path.join(args.outdir, "run"))
        plot(results, 1, "sizes (%s)" % version, "kB", 1 / 1024,
             os.path.join(args.outdir, "size"))
        # The classic algorithm has no tables besides the keywords: its
        # asso_values[] is tiny, and its hash table is the keyword array.
        plot(results, 3, "hash table sizes (%s)" % version, "kB", 1 / 1024,
             os.path.join(args.outdir, "tables"), STRING_OPTIONS[1:])
        plot(results, 0, "gperf times (%s)" % version, "seconds", 1,
             os.path.join(args.outdir, "compile"))

        rows = []
        for name, keys in intkey_sets(args.srcdir):
            for option in INTKEY_OPTIONS:
                print("%7d %s %s" % (len(keys), name, option),
                      file=sys.stderr)
                rows.append((name, len(keys), option,
                             measure(gperf, tmpdir, keys, option,
                                     intkeys=(option == "--intkeys"))))
        intkeys_texi(rows, version, os.path.join(args.outdir,
                                                 "perf-intkeys.texi"))
    finally:
        shutil.rmtree(tmpdir)


if __name__ == "__main__":
    main()
