"""Tests for update_pocketpy.py: three-way merge of a vendored tree."""

import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

import update_pocketpy as up  # noqa: E402

TEXT = "".join(f"line {i}\n" for i in range(20))


def make_tree(root: Path, files: dict[str, str | bytes], dirs: tuple[str, ...] = ()) -> Path:
    for rel, content in files.items():
        p = root / rel
        p.parent.mkdir(parents=True, exist_ok=True)
        if isinstance(content, bytes):
            p.write_bytes(content)
        else:
            p.write_text(content)
    for d in dirs:
        (root / d).mkdir(parents=True, exist_ok=True)
    return root


def edit(text: str, lineno: int, new: str) -> str:
    lines = text.splitlines(keepends=True)
    lines[lineno] = new + "\n"
    return "".join(lines)


def run(tmp_path, base_files, their_files, our_files, base_dirs=(), their_dirs=(), our_dirs=()):
    base = make_tree(tmp_path / "base", base_files, base_dirs)
    theirs = make_tree(tmp_path / "theirs", their_files, their_dirs)
    ours = make_tree(tmp_path / "ours", our_files, our_dirs)
    work = tmp_path / "work"
    work.mkdir()
    return up.plan_update(base, theirs, ours, work), ours


def test_unedited_file_takes_upstream_change(tmp_path):
    plan, ours = run(tmp_path, {"a.c": "old\n"}, {"a.c": "new\n"}, {"a.c": "old\n"})
    up.apply_plan(plan, ours)
    assert (ours / "a.c").read_text() == "new\n"
    assert plan.patched == []


def test_upstream_addition_and_deletion(tmp_path):
    plan, ours = run(tmp_path, {"gone.c": "x\n"}, {"added.c": "y\n"}, {"gone.c": "x\n"})
    up.apply_plan(plan, ours)
    assert not (ours / "gone.c").exists()
    assert (ours / "added.c").read_text() == "y\n"


def test_local_edit_kept_when_upstream_unchanged(tmp_path):
    plan, ours = run(tmp_path, {"a.c": "old\n"}, {"a.c": "old\n"}, {"a.c": "mine\n"})
    up.apply_plan(plan, ours)
    assert (ours / "a.c").read_text() == "mine\n"


def test_local_file_absent_upstream_untouched(tmp_path):
    plan, ours = run(tmp_path, {}, {}, {"local.c": "mine\n"})
    up.apply_plan(plan, ours)
    assert (ours / "local.c").read_text() == "mine\n"


def test_non_overlapping_edits_are_merged(tmp_path):
    theirs = edit(TEXT, 2, "upstream")
    ours_text = edit(TEXT, 17, "local")
    plan, ours = run(tmp_path, {"a.c": TEXT}, {"a.c": theirs}, {"a.c": ours_text})
    assert plan.patched == [Path("a.c")]
    up.apply_plan(plan, ours)
    assert (ours / "a.c").read_text() == edit(theirs, 17, "local")


def test_overlapping_edits_conflict_and_nothing_written(tmp_path):
    plan, ours = run(
        tmp_path,
        {"a.c": TEXT, "b.c": "old\n"},
        {"a.c": edit(TEXT, 5, "upstream"), "b.c": "new\n"},
        {"a.c": edit(TEXT, 5, "local"), "b.c": "old\n"},
    )
    assert [rel for rel, _ in plan.conflicts] == [Path("a.c")]
    with pytest.raises(ValueError):
        up.apply_plan(plan, ours)
    assert (ours / "b.c").read_text() == "old\n"


def test_binary_edited_on_both_sides_conflicts(tmp_path):
    plan, _ = run(tmp_path, {"x.bin": b"\0a"}, {"x.bin": b"\0b"}, {"x.bin": b"\0c"})
    assert plan.conflicts[0][0] == Path("x.bin")


def test_deleted_upstream_but_edited_locally_conflicts(tmp_path):
    plan, _ = run(tmp_path, {"a.c": "old\n"}, {}, {"a.c": "mine\n"})
    assert plan.conflicts[0][0] == Path("a.c")


def test_empty_dirs_follow_upstream(tmp_path):
    plan, ours = run(
        tmp_path, {}, {}, {},
        base_dirs=("old_empty",), their_dirs=("new_empty",), our_dirs=("old_empty",),
    )
    up.apply_plan(plan, ours)
    assert not (ours / "old_empty").exists()
    assert (ours / "new_empty").is_dir()


def test_emptied_dir_removed_after_deletion(tmp_path):
    plan, ours = run(tmp_path, {"d/x.c": "x\n"}, {}, {"d/x.c": "x\n"}, base_dirs=("d",))
    up.apply_plan(plan, ours)
    assert not (ours / "d").exists()


def test_read_version(tmp_path):
    make_tree(tmp_path, {str(up.CONFIG_H): '#define PK_VERSION\t\t\t\t"2.2.1"\n'})
    assert up.read_version(tmp_path) == "2.2.1"


@pytest.mark.parametrize("given", ["2.2.1", "v2.2.1"])
def test_normalize(given):
    assert up.normalize(given) == "2.2.1"
