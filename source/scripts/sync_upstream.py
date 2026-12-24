#!/usr/bin/env python3
"""Merge upstream changes into the copies of py_code, py_repl and their deps.

    sync_upstream.py check   # exit 1 when an upstream has unmerged commits
    sync_upstream.py sync    # merge them; abort on any conflict

Each entry in sync_upstream.json maps an upstream path (file or folder, read
at a commit of a sibling repo) to a path here. A folder entry may rename and
exclude files. Merges are three-way: base is the recorded commit, theirs is
the upstream HEAD (committed state only), ours is the copy here. So pktpy's
own edits (class names, PYC_LSP default) survive. After a clean sync the
recorded commits move to the merged HEADs.
"""

from __future__ import annotations

import argparse
import io
import json
import shutil
import subprocess
import sys
import tarfile
import tempfile
from pathlib import Path

import update_pocketpy as up

ROOT = Path(__file__).resolve().parents[2]
CONFIG = Path(__file__).resolve().with_name("sync_upstream.json")


def rev_parse(repo: Path, ref: str) -> str:
    return subprocess.run(["git", "-C", str(repo), "rev-parse", f"{ref}^{{commit}}"],
                          capture_output=True, text=True, check=True).stdout.strip()


def export(repo: Path, commit: str, src: str, entry: dict, out: Path) -> Path:
    """Write upstream `src` at `commit` to `out`, renamed and filtered; return out."""
    tar = subprocess.run(["git", "-C", str(repo), "archive", "--format=tar", commit, "--", src],
                         capture_output=True, check=True).stdout
    raw = out.with_name(out.name + ".raw")
    with tarfile.open(fileobj=io.BytesIO(tar)) as tf:
        tf.extractall(raw, filter="data")
    top = raw / src
    out.mkdir(parents=True)
    if top.is_file():
        shutil.copy2(top, out / Path(entry["dest"]).name)
        return out
    exclude, rename = set(entry.get("exclude", ())), entry.get("rename", {})
    for p in top.rglob("*"):
        rel = p.relative_to(top).as_posix()
        if p.is_file() and rel not in exclude:
            dst = out / rename.get(rel, rel)
            dst.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(p, dst)
    return out


def ours_tree(dest: Path, work: Path) -> Path:
    """The folder a plan applies to; a file entry is staged in a folder of its own."""
    if not dest.is_file():
        return dest
    stage = work / "ours"
    stage.mkdir()
    shutil.copy2(dest, stage / dest.name)
    return stage


def run(mode: str, root: Path = ROOT, config: Path = CONFIG, out=print) -> int:
    entries = json.loads(config.read_text())
    heads, plans = {}, []
    with tempfile.TemporaryDirectory() as tmp:
        for i, e in enumerate(entries):
            repo = (root / e["repo"]).resolve()
            head = heads.setdefault(e["repo"], rev_parse(repo, "HEAD"))
            if rev_parse(repo, e["commit"]) == head:
                continue
            work = Path(tmp) / str(i)
            work.mkdir()
            base = export(repo, e["commit"], e["src"], e, work / "base")
            theirs = export(repo, head, e["src"], e, work / "theirs")
            dest = root / e["dest"]
            ours = ours_tree(dest, work)
            plan = up.plan_update(base, theirs, ours, work)
            plans.append((e, dest, ours, plan))

            changes = len(plan.copy) + len(plan.delete) + len(plan.conflicts)
            out(f"{e['dest']}: {e['commit'][:7]}..{head[:7]} in {e['repo']}, {changes} change(s)")
            for rel in sorted(set(plan.copy) - set(plan.patched)):
                out(f"  copy      {rel.as_posix()}")
            for rel in plan.patched:
                out(f"  merge     {rel.as_posix()}")
            for rel in plan.delete:
                out(f"  delete    {rel.as_posix()}")
            for rel, why in plan.conflicts:
                out(f"  CONFLICT  {rel.as_posix()}: {why}")

        if not plans:
            out("in step")
            return 0
        if mode == "check":
            return 1
        if any(p.conflicts for *_, p in plans):
            out("aborted: resolve conflicts, nothing written")
            return 1
        for e, dest, ours, plan in plans:
            up.apply_plan(plan, ours)
            if ours != dest:
                staged = ours / dest.name
                if staged.exists():
                    shutil.copy2(staged, dest)
                else:
                    dest.unlink()
            e["commit"] = heads[e["repo"]]
    config.write_text(json.dumps(entries, indent=2) + "\n")
    out("synced: build and run make test")
    return 0


def main(argv: list[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("mode", choices=["check", "sync"])
    return run(ap.parse_args(argv).mode)


if __name__ == "__main__":
    sys.exit(main())
