#!/usr/bin/env python3
"""Update the vendored pocketpy to a release tag, keeping local edits.

Each file is merged three ways: base (the upstream release now vendored),
theirs (the target release) and ours (the vendored copy). Files without local
edits take the upstream change. Locally edited text files are merged with
`git merge-file`. Any conflict aborts before the vendored tree is written.
"""

from __future__ import annotations

import argparse
import filecmp
import re
import shutil
import subprocess
import sys
import tarfile
import tempfile
import urllib.request
from dataclasses import dataclass, field
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
DEFAULT_DEST = ROOT / "source" / "thirdparty" / "pocketpy"
ARCHIVE_URL = "https://github.com/pocketpy/pocketpy/archive/refs/tags/v{}.tar.gz"
CONFIG_H = Path("include/pocketpy/config.h")
VERSION_RE = re.compile(r'#define\s+PK_VERSION\s+"([^"]+)"')


@dataclass
class Plan:
    copy: dict[Path, Path] = field(default_factory=dict)  # rel -> source file
    delete: list[Path] = field(default_factory=list)
    patched: list[Path] = field(default_factory=list)  # subset of copy
    conflicts: list[tuple[Path, str]] = field(default_factory=list)
    mkdirs: list[Path] = field(default_factory=list)
    rmdirs: list[Path] = field(default_factory=list)


def normalize(version: str) -> str:
    """Return a version without a leading 'v'."""
    return version.removeprefix("v")


def read_version(tree: Path) -> str:
    """Return PK_VERSION from a pocketpy tree's config.h."""
    match = VERSION_RE.search((tree / CONFIG_H).read_text())
    if not match:
        raise ValueError(f"PK_VERSION not found in {tree / CONFIG_H}")
    return match.group(1)


def fetch(version: str, workdir: Path) -> Path:
    """Download and extract a release; return its top directory."""
    archive = workdir / f"v{version}.tar.gz"
    with urllib.request.urlopen(ARCHIVE_URL.format(version)) as resp, archive.open("wb") as out:
        shutil.copyfileobj(resp, out)
    with tarfile.open(archive) as tf:
        tf.extractall(workdir, filter="data")
    top = workdir / f"pocketpy-{version}"
    if not top.is_dir():
        raise RuntimeError(f"unexpected archive layout in {archive}")
    return top


def _files(tree: Path) -> set[Path]:
    return {p.relative_to(tree) for p in tree.rglob("*") if p.is_file()}


def _dirs(tree: Path) -> set[Path]:
    return {p.relative_to(tree) for p in tree.rglob("*") if p.is_dir()}


def _same(a: Path | None, b: Path | None) -> bool:
    if a is None or b is None:
        return a is b
    return filecmp.cmp(a, b, shallow=False)


def _is_text(*paths: Path) -> bool:
    return all(b"\0" not in p.read_bytes() for p in paths)


def _merge(base: Path, theirs: Path, ours: Path, out: Path) -> str | None:
    """Three-way merge into out; return an error or None.

    git merge-file over diff + patch: it merges against base, so a local edit
    near an upstream hunk is not a conflict, and no fuzz is needed.
    """
    result = subprocess.run(
        ["git", "merge-file", "-p", "--quiet", str(ours), str(base), str(theirs)],
        capture_output=True,
    )
    if result.returncode >= 128:  # git reports errors as 255
        return f"git merge-file failed: {result.stderr.decode().strip()}"
    if result.returncode > 0:
        return f"{result.returncode} overlapping edit(s)"
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_bytes(result.stdout)
    return None


def plan_update(base: Path, theirs: Path, ours: Path, workdir: Path) -> Plan:
    """Compute the changes that move ours from base to theirs."""
    plan = Plan()
    merged_root = workdir / "merged"
    for rel in sorted(_files(base) | _files(theirs) | _files(ours)):
        b, t, o = (root / rel for root in (base, theirs, ours))
        b, t, o = (p if p.is_file() else None for p in (b, t, o))
        if _same(b, t) or _same(o, t):
            continue  # upstream unchanged, or already up to date
        if _same(o, b):
            if t is None:
                plan.delete.append(rel)
            else:
                plan.copy[rel] = t
            continue
        if b is None or t is None or o is None:
            plan.conflicts.append((rel, "added or deleted on both sides"))
        elif not _is_text(b, t, o):
            plan.conflicts.append((rel, "binary file edited on both sides"))
        elif err := _merge(b, t, o, merged_root / rel):
            plan.conflicts.append((rel, err))
        else:
            plan.copy[rel] = merged_root / rel
            plan.patched.append(rel)

    their_dirs, base_dirs = _dirs(theirs), _dirs(base)
    plan.mkdirs = sorted(their_dirs - base_dirs - _dirs(ours))
    plan.rmdirs = sorted(base_dirs - their_dirs, key=lambda p: len(p.parts), reverse=True)
    return plan


def apply_plan(plan: Plan, ours: Path) -> None:
    """Write a conflict-free plan to ours."""
    if plan.conflicts:
        raise ValueError("plan has conflicts")
    for rel in plan.mkdirs:
        (ours / rel).mkdir(parents=True, exist_ok=True)
    for rel, src in plan.copy.items():
        (ours / rel).parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(src, ours / rel)
        shutil.copymode(src, ours / rel)
    for rel in plan.delete:
        (ours / rel).unlink()
    for rel in plan.rmdirs:
        d = ours / rel
        if d.is_dir() and not any(d.iterdir()):
            d.rmdir()


def report(plan: Plan) -> None:
    print(f"copy {len(plan.copy) - len(plan.patched)}, patch {len(plan.patched)}, "
          f"delete {len(plan.delete)}, conflicts {len(plan.conflicts)}")
    for rel in plan.patched:
        print(f"  patched   {rel}")
    for rel, why in plan.conflicts:
        print(f"  CONFLICT  {rel}: {why}")


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("version", help="target release tag, e.g. 2.2.1 or v2.2.1")
    parser.add_argument("--from", dest="base_version",
                        help="release now vendored (default: PK_VERSION in config.h)")
    parser.add_argument("--dest", type=Path, default=DEFAULT_DEST,
                        help=f"vendored pocketpy tree (default: {DEFAULT_DEST.relative_to(ROOT)})")
    parser.add_argument("-n", "--dry-run", action="store_true",
                        help="report the plan without writing")
    args = parser.parse_args(argv)

    dest = args.dest.resolve()
    target = normalize(args.version)
    base_version = normalize(args.base_version or read_version(dest))
    if base_version == target:
        print(f"already at {target}")
        return 0

    with tempfile.TemporaryDirectory() as tmp:
        workdir = Path(tmp)
        print(f"fetching {base_version} and {target}")
        base, theirs = fetch(base_version, workdir), fetch(target, workdir)
        plan = plan_update(base, theirs, dest, workdir)
        report(plan)
        if plan.conflicts:
            print("aborted: resolve conflicts, nothing written", file=sys.stderr)
            return 1
        if args.dry_run:
            return 0
        apply_plan(plan, dest)

    found = read_version(dest)
    if found != target:
        print(f"warning: config.h reports {found}, expected {target}", file=sys.stderr)
    print(f"updated {dest.relative_to(ROOT) if dest.is_relative_to(ROOT) else dest} to {target}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
