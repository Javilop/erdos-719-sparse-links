"""Recreate every finite part of the proof with Python 3.10+ and a C++20 compiler."""
from pathlib import Path
import hashlib
import os
import subprocess
import sys
import tempfile

import join
from stars import stars
from twins import twins
import low_seven

HERE=Path(__file__).resolve().parent
OUT=HERE.parent/'build'
DIGEST={
    'stars.txt':'ae72ad4626a3732c79e6b777b57afb8fe4e0de0f4d58eab7a12cfa8e09b1db33',
    'low.txt':'d174edde16c06dcca93ac4be3b51c5e89a454fff1e8e805a330809a4cbd236b9',
    'seven.txt':'d89a2cf4074eb101e26d41835ae9b020732a9cff43b643e44dd01652117ba308',
    'with_five.txt':'32370fee63d3814d7b073080515e2167ccc37a12ac2db731d6234f9a4775a569',
}

def digest(name):
    value=hashlib.sha256((OUT/name).read_bytes()).hexdigest()
    join.require(value==DIGEST[name],"changed output",name,value)
    print(value,name,flush=True)

def negative_controls(clean):
    # Independent edits, checked at their intended failure sites.
    if len(list(join.entries(clean)))!=177:
        raise ValueError("certificate count")
    for title,line,reason in (
        ("repeated row", "ABD ABD | AB", "duplicate token"),
        ("not a triple", "AB | AB", "token"),
        ("not a pair", "ABD | ABD", "token"),
        ("over budget", "ABD | AB AC AD", "budget"),
        ("shared pair", "ABD ABE | AB", "packing collision"),
        ("foreign row", "DEF | DE EF", "exterior packed row"),
        ("unpaid base", "ADE | AD AE","missing exterior payment"),
    ):
        (OUT/'bad.txt').write_text(line+'\n',encoding="ascii")
        try:
            list(join.entries(OUT/'bad.txt'))
        except ValueError as exc:
            if exc.args[0]!=reason:
                raise
            print("rejected",title)
        else:
            raise ValueError("accepted corruption",title)
    (OUT/'bad.txt').unlink()
    # This passes the format test but fails the first actual system.
    (OUT/'bad.txt').write_text("ABC | AB\n",encoding="ascii")
    try:
        join.run(OUT,OUT/'bad.txt')
    except ValueError as exc:
        if exc.args[0]!="uncovered instance":
            raise
        print("rejected incomplete witness collection")
    else:
        raise ValueError("accepted incomplete collection")
    (OUT/'bad.txt').unlink()

def main():
    OUT.mkdir(exist_ok=True)
    full=stars()
    (OUT/'stars.txt').write_text(''.join(f'{g}\n' for g in full),encoding='ascii')
    digest('stars.txt')
    twins(full)
    low=low_seven.run(full)
    (OUT/'low.txt').write_text(''.join(f'{b} {t} {a}\n' for b,t,a in low),encoding='ascii')
    digest('low.txt')
    with tempfile.TemporaryDirectory() as tmp:
        def run(name,*args):
            exe=Path(tmp)/name
            subprocess.run([os.environ.get('CXX','c++'),'-O3','-std=c++20',
                            HERE/(name+'.cpp'),'-o',exe],check=True)
            data=subprocess.run([exe,*(OUT/f for f in args)],check=True,
                                stdout=subprocess.PIPE,text=True).stdout
            print(data,end='',flush=True)
            return data
        run('seven','stars.txt','seven.txt')
        digest('seven.txt')
        run('with_five','stars.txt','low.txt','with_five.txt')
        digest('with_five.txt')
        small=run('five_eight')
        join.require(len(small.splitlines())==5,"five-eight count")
        large=run('two_low')
        join.require(large.splitlines()[-1].startswith('all 11592 graphs 379846656 witnesses '),
                     "two-low count")
    clean=HERE/'witnesses.txt'
    join.run(OUT,clean)
    negative_controls(clean)
    print("All finite checks passed.")

if __name__=="__main__":
    if not ((3,10) <= sys.version_info):
        raise SystemExit("Use Python 3.10 or later")
    main()
