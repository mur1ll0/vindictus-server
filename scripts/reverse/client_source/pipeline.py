"""Regenerates the source of both builds of one DLL, step by step: `pipeline.py [--module <name>] [--from <step>] [--to <step>]`.

One step at a time, at low priority; the heavy ones (Ghidra, the assembler, several processes) start only when no cargo,
rustc or docker build runs on the machine. Logs and the time of each step go to .cache/verification/<module>-source. Stops at the first step that fails; --from resumes.
"""
import argparse
import json
import subprocess
import sys
import time
from pathlib import Path

from toolchain import DLLS, LOW_PRIORITY, MODULE, ROOT

HERE = Path(__file__).resolve().parent
LOGS = ROOT / ".cache" / "verification" / f"{MODULE}-source"
LIGHT = ("gaps", "names", "match", "split", "report")  # One process and little memory.
BUSY = ("Get-CimInstance Win32_Process | Where-Object { $_.Name -in 'cargo.exe','rustc.exe' -or "
        "($_.Name -in 'docker.exe','docker-buildx.exe','docker-compose.exe' -and $_.CommandLine -match '\\b(build|bake)\\b') } | "
        "Select-Object -ExpandProperty Name -Unique")


def ghidra(script, dll, *more):
    memory = [] if MODULE in ("client", "server") else ["-MaxMemory", "5G"]  # The other DLLs are much smaller.
    return ["pwsh", "-NoProfile", "-File", str(HERE / script), "-Name", dll, "-Module", MODULE, *memory, *more]


def python(script, *more):
    return [sys.executable, str(HERE / script), *more]


def steps():
    out = []
    for dll in DLLS:
        out += [
            (f"analyze-{dll}", ghidra("analyze.ps1", dll, "-Dll", str(DLLS[dll]))),
            (f"map-{dll}", ghidra("export.ps1", dll, "-Script", "ExportMap.java")),
            (f"gaps-{dll}", python("gaps.py", dll)),
            (f"missed-{dll}", ghidra("export.ps1", dll, "-Script", "CreateMissed.java")),
            (f"map2-{dll}", ghidra("export.ps1", dll, "-Script", "ExportMap.java")),
            (f"xref-{dll}", python("xref.py", dll)),
        ]
    out += [("names-v169", python("names.py", "v169")), ("match", python("match.py")), ("names-na", python("names.py", "na"))]
    for dll in DLLS:
        out += [(f"asm-{dll}", python("gen_asm.py", dll)), (f"link-{dll}", python("link.py", dll, "--verify"))]
    out += [(f"pseudo-{dll}", ghidra("export.ps1", dll, "-Script", "ExportPseudoC.java")) for dll in DLLS]
    out += [(f"split-{dll}", python("split_c.py", dll)) for dll in DLLS]
    return [*out, ("report", python("compare.py", "--report"))]


def wait_idle(poll=20):
    """Seconds waited until no other heavy job runs."""
    began = time.time()
    while subprocess.run(["pwsh", "-NoProfile", "-Command", BUSY], capture_output=True, text=True).stdout.strip():
        time.sleep(poll)
    return time.time() - began


def main():
    plan = steps()
    names = [n for n, _ in plan]
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--from", dest="first", choices=names, default=names[0], metavar="STEP", help=", ".join(names))
    parser.add_argument("--to", dest="last", choices=names, default=names[-1], metavar="STEP")
    args = parser.parse_args()
    LOGS.mkdir(parents=True, exist_ok=True)
    for name, command in plan[names.index(args.first):names.index(args.last) + 1]:
        waited, began = 0 if name.startswith(LIGHT) else wait_idle(), time.time()
        with (LOGS / f"step-{name}.log").open("w", encoding="utf-8") as log:
            code = subprocess.run(command, stdout=log, stderr=subprocess.STDOUT, creationflags=LOW_PRIORITY).returncode
        row = {"step": name, "exit": code, "seconds": round(time.time() - began), "waited": round(waited)}
        print(json.dumps(row), flush=True)
        with (LOGS / "steps.jsonl").open("a", encoding="utf-8") as log:
            log.write(json.dumps(row) + "\n")
        if code:
            raise SystemExit(f"{name} failed: {LOGS / f'step-{name}.log'}")


if __name__ == "__main__":
    main()
