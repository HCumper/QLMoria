"""Cross-build UMoria with the Windows QDOS-GCC 2.95.3 toolchain."""

import argparse
from concurrent.futures import ThreadPoolExecutor
import os
from pathlib import Path
import shutil
import struct
import subprocess


ROOT = Path(__file__).resolve().parent
WORK = ROOT.parent / "codex-workspace" / ".scratch" / "qlmoria"
FILES = {
    "news": "moria_news",
    "COPYING": "moria_copying",
    "roglcmds.hlp": "moria_roglcmds",
    "origcmds.hlp": "moria_origcmds",
    "rwizcmds.hlp": "moria_rwizcmds",
    "owizcmds.hlp": "moria_owizcmds",
    "welcome.hlp": "moria_welcome",
    "version.hlp": "moria_version",
}


def run(args, cwd, env):
    result = subprocess.run(args, cwd=cwd, env=env, capture_output=True, text=True)
    if result.returncode:
        raise RuntimeError(f"{' '.join(map(str, args))}\n{result.stdout}{result.stderr}")
    return (result.stdout + result.stderr).strip()


def build(toolchain, work, output):
    bin_dir = toolchain / "bin"
    for program in ("qdos-gcc.exe", "as68.exe", "ld.exe"):
        if not (bin_dir / program).is_file():
            raise RuntimeError(f"Missing {bin_dir / program}")
    obj_dir = work / "objects"
    obj_dir.mkdir(parents=True, exist_ok=True)
    env = os.environ.copy()
    env.update(TMP=str(work), TEMP=str(work), PATH=f"{bin_dir};{env['PATH']}")
    flags = [
        "-m68000", "-O2", "-DUMORIA_QL", "-fsigned-char",
        f"-B{bin_dir.as_posix()}/", f"-I{(toolchain / 'include').as_posix()}",
        f"-I{(ROOT / 'source').as_posix()}", f"-I{(ROOT / 'ql').as_posix()}",
    ]
    sources = sorted((ROOT / "source").glob("*.c")) + sorted((ROOT / "ql").glob("*.c"))
    sources = [source for source in sources if source.name != "signals.c"]

    def compile_source(source):
        asm = source.with_suffix(".s").name
        obj = source.with_suffix(".o").name
        warnings = run([bin_dir / "qdos-gcc.exe", *flags, "-S", source, "-o", asm], obj_dir, env)
        warnings += run([bin_dir / "as68.exe", "-o", obj, asm], obj_dir, env)
        return obj, warnings

    objects = []
    diagnostics = []
    errors = []
    with ThreadPoolExecutor(max_workers=4) as pool:
        tasks = [pool.submit(compile_source, source) for source in sources]
        for task in tasks:
            try:
                obj, warnings = task.result()
            except RuntimeError as error:
                errors.append(str(error))
            else:
                objects.append(obj)
                if warnings:
                    diagnostics.append(warnings)
    (work / "compiler.log").write_text("\n\n".join(diagnostics + errors), encoding="utf-8")
    if errors:
        raise RuntimeError(f"{len(errors)} source files failed to compile. See {work / 'compiler.log'}")

    linked = run([
        bin_dir / "ld.exe", f"-L{(toolchain / 'lib').as_posix()}", "-o", "moria",
        *objects, "-lgcc", "-lc", "-lgcc",
    ], obj_dir, env)
    if "Undefined Symbol" in linked:
        raise RuntimeError(f"QDOS linker left unresolved symbols:\n{linked}")
    raw = (obj_dir / "moria").read_bytes()
    if raw[6:8] != b"\x4a\xfb" or raw[-8:-4] != b"XTcc":
        raise RuntimeError("Linker output is missing QDOS job metadata")
    # XTcc reports linker data space. Leave additional room for the C stack.
    data_space = int.from_bytes(raw[-4:], "big") + 32768
    header = b"]!QDOS File Header" + struct.pack(">HBBII", 15, 0, 1, data_space, 0)
    output.mkdir(parents=True, exist_ok=True)
    job = output / "moria_exe"
    job.write_bytes(header + raw[:-8])
    for upstream, ql_name in FILES.items():
        shutil.copyfile(ROOT / "files" / upstream, output / ql_name)
    scores = output / "moria_scores"
    if not scores.exists():
        scores.touch()
    print(linked)
    print(f"{job} ({job.stat().st_size:,} bytes, data space {data_space:,} bytes)")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--toolchain", type=Path, default=WORK / "qdos-gcc")
    parser.add_argument("--work", type=Path, default=WORK)
    parser.add_argument("--output", type=Path, default=ROOT / "play")
    args = parser.parse_args()
    try:
        build(args.toolchain.resolve(), args.work.resolve(), args.output.resolve())
    except RuntimeError as error:
        parser.exit(1, f"{error}\n")
