#!/usr/bin/env python3
"""Headless smoke test: convert small generated data files with
`pleview --convert <input> <output.plvz>` and check the saved project.

Usage: smoke_test.py <path to pleview executable> [--hdf5]

--hdf5 also tests the HDF5 import (needs the h5py module). Set
QT_QPA_PLATFORM=offscreen in the environment to run without a display.
"""
import gzip
import os
import re
import subprocess
import sys
import tempfile

NX, NY = 10, 4


def value(ix, iy):
    return (ix * (iy + 1)) % 7 + 0.5


def write_ple(path):
    # two-column x/value file; a repeated x starts the next spectrum
    with open(path, "w") as f:
        for iy in range(NY):
            for ix in range(NX):
                f.write(f"{ix} {value(ix, iy)}\n")


def write_hdf5(path):
    import h5py
    import numpy as np
    with h5py.File(path, "w") as f:
        f["x"] = np.arange(NX, dtype=float)
        f["y"] = np.arange(NY, dtype=float) * 2.0
        f["z"] = np.array([[value(ix, iy) for ix in range(NX)] for iy in range(NY)])


def convert(exe, src, dst):
    print(f"$ {exe} --convert {src} {dst}", flush=True)
    result = subprocess.run([exe, "--convert", src, dst], timeout=120)
    if result.returncode != 0:
        sys.exit(f"FAIL: pleview exited with code {result.returncode}")
    if not os.path.isfile(dst):
        sys.exit(f"FAIL: {dst} was not written")
    with gzip.open(dst, "rt", encoding="utf-8") as f:
        xml = f.read()
    m = re.search(r'<data\b[^>]*>', xml)
    if not m:
        sys.exit(f"FAIL: no <data> element in {dst}")
    sizes = dict(re.findall(r'(\w+)="(\d+)"', m.group(0)))
    if sizes.get("xsize") != str(NX) or sizes.get("ysize") != str(NY):
        sys.exit(f"FAIL: expected a {NX}x{NY} grid, got {m.group(0)}")
    print(f"OK: {os.path.basename(src)} -> {m.group(0)}", flush=True)


def main():
    args = sys.argv[1:]
    with_hdf5 = "--hdf5" in args
    args = [a for a in args if a != "--hdf5"]
    if len(args) != 1:
        sys.exit(__doc__)
    exe = os.path.abspath(args[0])

    with tempfile.TemporaryDirectory() as tmp:
        # keep the test's settings out of the user's configuration (Linux)
        os.environ.setdefault("XDG_CONFIG_HOME", os.path.join(tmp, "config"))
        write_ple(os.path.join(tmp, "test.ple"))
        convert(exe, os.path.join(tmp, "test.ple"), os.path.join(tmp, "test-ple.plvz"))
        if with_hdf5:
            write_hdf5(os.path.join(tmp, "test.h5"))
            convert(exe, os.path.join(tmp, "test.h5"), os.path.join(tmp, "test-h5.plvz"))


if __name__ == "__main__":
    main()
