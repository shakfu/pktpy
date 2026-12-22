"""Tests for sync_upstream.py: merging upstream commits into renamed copies."""

import json
import subprocess
import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

import sync_upstream as su  # noqa: E402

TEXT = "".join(f"line {i}\n" for i in range(20))


def edit(text: str, lineno: int, new: str) -> str:
    lines = text.splitlines(keepends=True)
    lines[lineno] = new + "\n"
    return "".join(lines)


def git(repo: Path, *args: str) -> str:
    return subprocess.run(["git", "-C", str(repo), *args], capture_output=True,
                          text=True, check=True).stdout.strip()


def commit(repo: Path, files: dict[str, str | None]) -> str:
    for rel, text in files.items():
        p = repo / rel
        if text is None:
            p.unlink()
        else:
            p.parent.mkdir(parents=True, exist_ok=True)
            p.write_text(text)
    git(repo, "add", "-A")
    git(repo, "-c", "user.name=t", "-c", "user.email=t@t", "commit", "-qm", "c")
    return git(repo, "rev-parse", "HEAD")


@pytest.fixture
def env(tmp_path):
    """An upstream repo and a host folder holding a renamed, edited copy."""
    up = tmp_path / "up"
    up.mkdir()
    git(up, "init", "-q")
    base = commit(up, {
        "proj/x_code/x_code.cpp": TEXT,
        "proj/x_code/core/a.cpp": "a\n",
        "proj/x_code/CHANGELOG.md": "log\n",
        "proj/x/abi.h": "abi 1\n",
    })
    host = tmp_path / "host"
    (host / "src/y_code/core").mkdir(parents=True)
    (host / "src/y_code/y_code.cpp").write_text(edit(TEXT, 17, "host edit"))
    (host / "src/y_code/core/a.cpp").write_text("a\n")
    (host / "src/y/").mkdir()
    (host / "src/y/abi.h").write_text("abi 1\n")
    (host / "src/y/own.c").write_text("mine\n")
    config = host / "sync.json"
    config.write_text(json.dumps([
        {"repo": "../up", "src": "proj/x_code", "dest": "src/y_code",
         "rename": {"x_code.cpp": "y_code.cpp"}, "exclude": ["CHANGELOG.md"], "commit": base},
        {"repo": "../up", "src": "proj/x/abi.h", "dest": "src/y/abi.h", "commit": base},
    ]))

    def run(mode):
        lines = []
        status = su.run(mode, root=host, config=config, out=lines.append)
        return status, lines

    return up, host, config, run


def test_in_step(env):
    _, _, _, run = env
    assert run("check") == (0, ["in step"])
    assert run("sync") == (0, ["in step"])


def test_check_reports_and_writes_nothing(env):
    up, host, config, run = env
    before = config.read_text()
    commit(up, {"proj/x_code/core/a.cpp": "a2\n"})
    status, lines = run("check")
    assert status == 1
    assert any("copy      core/a.cpp" in line for line in lines)
    assert (host / "src/y_code/core/a.cpp").read_text() == "a\n"
    assert config.read_text() == before


def test_sync_merges_renamed_file_and_keeps_host_edit(env):
    up, host, config, run = env
    head = commit(up, {
        "proj/x_code/x_code.cpp": edit(TEXT, 2, "upstream edit"),
        "proj/x_code/core/b.cpp": "b\n",
        "proj/x_code/CHANGELOG.md": "log 2\n",
        "proj/x/abi.h": "abi 2\n",
    })
    status, _ = run("sync")
    assert status == 0
    y = host / "src/y_code"
    assert (y / "y_code.cpp").read_text() == edit(edit(TEXT, 2, "upstream edit"), 17, "host edit")
    assert (y / "core/b.cpp").read_text() == "b\n"
    assert not (y / "CHANGELOG.md").exists()
    assert not (y / "x_code.cpp").exists()
    assert (host / "src/y/abi.h").read_text() == "abi 2\n"
    assert (host / "src/y/own.c").read_text() == "mine\n"
    assert [e["commit"] for e in json.loads(config.read_text())] == [head, head]
    assert run("check") == (0, ["in step"])


def test_upstream_deletion(env):
    up, host, _, run = env
    commit(up, {"proj/x_code/core/a.cpp": None})
    assert run("sync")[0] == 0
    assert not (host / "src/y_code/core/a.cpp").exists()


def test_conflict_aborts_and_writes_nothing(env):
    up, host, config, run = env
    before = config.read_text()
    commit(up, {
        "proj/x_code/x_code.cpp": edit(TEXT, 17, "upstream edit"),
        "proj/x/abi.h": "abi 2\n",
    })
    status, lines = run("sync")
    assert status == 1
    assert any("CONFLICT  y_code.cpp" in line for line in lines)
    assert (host / "src/y_code/y_code.cpp").read_text() == edit(TEXT, 17, "host edit")
    assert (host / "src/y/abi.h").read_text() == "abi 1\n"
    assert config.read_text() == before


def test_uncommitted_upstream_change_ignored(env):
    up, _, _, run = env
    (up / "proj/x/abi.h").write_text("dirty\n")
    assert run("check") == (0, ["in step"])
