import re
import sys
from check import run

def race(unsafe):
    cmd = "sync race -t 4 -n 100000" + (" --unsafe" if unsafe else "")
    out = run(cmd)
    mode = "unsafe" if unsafe else "mutex"
    match = re.fullmatch(rf"Mode: {mode}\nExpected: 400000\nActual: (\d+)\nElapsed: (\d+\.\d+) seconds\n", out)
    assert match and (unsafe or int(match[1]) == 400000), out
    return mode, match[1], match[2]

if "--record" in sys.argv:
    print("mode,threads,increments,run,expected,actual,seconds")
    for unsafe in (False, True):
        for i in range(1, 6):
            mode, actual, elapsed = race(unsafe)
            print(f"{mode},4,100000,{i},400000,{actual},{elapsed}")
else:
    race(False)
    if "--safe" not in sys.argv:
        race(True)
    for invalid in ("-t 65 -n 3", "-t 0 -n 2", "-t 2 -n a", "-t 2 -t 3 -n 2"):
        run("sync race " + invalid, 1,
            stderr="Usage: ./minios sync race -t THREADS -n INCREMENTS [--unsafe]\n")
    print("PASS: B1 shared counter and argument validation")
