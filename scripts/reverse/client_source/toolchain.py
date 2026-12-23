"""Which DLL the tools work on, and MSVC (ml, ml64, cl) on many files with a bounded number of processes.

Every tool handles client.dll; `--server` anywhere in its command line, or SOURCE_MODULE=server in the environment, makes
it handle server.dll (the local game server the client loads), with a work folder of its own.
"""
import os
import re
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
if "--server" in sys.argv[1:]:
    sys.argv.remove("--server")
    os.environ["SOURCE_MODULE"] = "server"  # The environment takes the choice to the worker processes.
MODULE = os.environ.get("SOURCE_MODULE", "client")
if MODULE not in ("client", "server"):
    raise SystemExit(f"SOURCE_MODULE must be client or server, not {MODULE}")
WORK = ROOT / ".cache" / f"{MODULE}-source"
JOBS = 4  # AGENTS.md: builds must not saturate the operator's machine.
DLLS = {
    "na": ROOT / ".cache" / "bin_x64" / f"{MODULE}.dll",
    "v169": ROOT.parent / "Vindictus1.69EN" / "Vindictus EU" / "en-EU" / "bin" / f"{MODULE}.dll",
}
LOW_PRIORITY = getattr(subprocess, "BELOW_NORMAL_PRIORITY_CLASS", 0)


def msvc():
    found = sorted(Path(os.environ.get("ProgramFiles", r"C:\Program Files")).glob(
        "Microsoft Visual Studio/*/*/VC/Tools/MSVC/*/bin/Hostx64"))
    if not found:
        raise SystemExit("MSVC not found: install the Visual Studio C++ tools")
    return found[-1]


def assembler(x64):
    return [str(msvc() / ("x64/ml64.exe" if x64 else "x86/ml.exe")), "/nologo", "/c", "/Cp", "/W0"] + ([] if x64 else ["/coff"])


ERROR = re.compile(r"\((\d+)\) : (?:fatal )?error (A\d+): ?(.*)")


def assemble(source, obj, x64):
    """Assembles one file. Returns [(line, code, message)]; empty means the object was written."""
    obj.unlink(missing_ok=True)
    run = subprocess.run(assembler(x64) + [f"/Fo{obj}", str(source)], capture_output=True, text=True, errors="replace",
                         creationflags=LOW_PRIORITY)
    if run.returncode == 0 and obj.exists():
        return []
    errors = [(int(m[1]), m[2], m[3].strip()) for m in map(ERROR.search, run.stdout.splitlines()) if m]
    return errors or [(0, "?", (run.stdout + run.stderr).strip()[-400:])]


def assemble_all(pairs, x64):
    """{source: errors} for the files that failed."""
    with ThreadPoolExecutor(JOBS) as pool:
        results = pool.map(lambda pair: (pair[0], assemble(*pair, x64)), pairs)
        return {source: errors for source, errors in results if errors}
