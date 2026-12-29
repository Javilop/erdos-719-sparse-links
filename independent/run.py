#!/usr/bin/env python3
"""Regenerate the three finite searches in Claims 6--8, independent of checks/."""
import argparse
from pathlib import Path
import subprocess as sp
import sys
import tempfile


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--compare", type=Path, help="optionally compare against an old build/ directory")
    parser.add_argument("--audit", action="store_true", help="also test every kept two-centre side")
    parser.add_argument("--sanitize", action="store_true", help="enable address and UB checks")
    opt = parser.parse_args()
    root = Path(__file__).resolve().parent
    flags = ["-std=c++20", "-O3", "-Wall", "-Wextra", "-Wpedantic"]
    if sys.platform == "darwin":
        sdk = sp.check_output(["xcrun", "--show-sdk-path"], text=True).strip()
        flags += ["-isysroot", sdk, "-isystem", sdk + "/usr/include/c++/v1"]
    if opt.sanitize:
        flags += ["-fsanitize=address,undefined", "-fno-sanitize-recover=all"]

    with tempfile.TemporaryDirectory() as name:
        work = Path(name)

        def compile_one(src):
            binary = work / Path(src).stem
            sp.run(["c++", *flags, root / src, "-o", binary], cwd=work, check=True)
            return binary

        def run(exe, *args, **kw):
            sp.run([exe, *args], cwd=work, check=True, **kw)

        print("Claim 6. Two low neighbours", flush=True)
        run(compile_one("low/low.cpp"))
        print("Claim 7. Seven-centre lists, gluing and direct witness search", flush=True)
        options = ["--good", "good.txt"]
        if opt.audit:
            options += ["--survivors", "cases.txt"]
        with (work / "lists.txt").open("w") as out:
            run(compile_one("seven/seven.cpp"), *options, stdout=out)
        join = compile_one("join/reassemble.cpp")
        compare = ["--compare", opt.compare.resolve()] if opt.compare else []
        run(join, "good.txt", "lists.txt", *compare)

        # Remove a genuine record, duplicate a group and corrupt the shared coordinates.
        # Each must fail for the stated reason before these data can certify anything.
        data = (work / "lists.txt").read_text().splitlines()
        shared = data[1].split()
        shared[2] += "9"
        for rows, reason in [
            (data[:1] + data[2:], ("list size", "incomplete lists")),
            (data + [data[0]], ("duplicate group",)),
            ([data[0], " ".join(shared), *data[2:]], ("shared labels",)),
        ]:
            (work / "altered.txt").write_text("\n".join(rows) + "\n")
            trial = sp.run([join, "good.txt", "altered.txt"], cwd=work, capture_output=True, text=True)
            if trial.returncode != 1 or trial.stderr.strip() not in {"FAIL " + k for k in reason}:
                raise RuntimeError("did not reject damaged data as expected: " + trial.stderr[:160])
        print("PASS three damaged lists rejected", flush=True)
        if opt.audit:
            with (work / "cases.txt").open() as inp:
                run(compile_one("seven/recheck.cpp"), stdin=inp)
        print("Claim 8. A five next to an eight", flush=True)
        run(compile_one("five/five.cpp"))
        print("PASS independent computations for Claims 6, 7 and 8", flush=True)


if __name__ == "__main__":
    main()
