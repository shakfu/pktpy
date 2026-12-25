"""
Test that the built-in music module imports in each interpreter, and life.py.
music.py itself is tested by make test.
"""

import music

import api

NOTES = []


def test_music_import():
    assert music.note("C3") == 60 and music.snap(61.2, "C") == 62


def test_music_worker():
    got = []
    worker = api.Worker("import music\ndef f(s): return music.symbol(s)")
    worker.call("f", "Cm7", done=got.append, error=got.append)
    yield lambda: got
    assert got == [[60, 63, 67, 70]], str(got)


def test_life_example():
    """Two generations, on both threads; every note is in the scale"""
    for thread in ("main", "scheduler"):
        box = make_box(f"pktpy_ext life.py @thread {thread}")
        text, recorder = make_box("sprintf symout NOTES.append(%ld * 1000 + %ld)"), make_box("pktpy @namespace apitest")
        PATCHER.connect(box, 0, text, 0)
        PATCHER.connect(text, 0, recorder, 0)
        ptr = box.get_object().pointer()
        api.send_anything(ptr, "scale", "C3", "lydian")
        api.send_anything(ptr, "fill", 1.0)
        NOTES.clear()
        for _ in range(16):
            api.send_bang(ptr)
        assert len(NOTES) == 128, thread + str(len(NOTES))
        assert [n // 1000 for n in NOTES[:8]] == music.scale("C3", "lydian"), str(NOTES[:8])
        assert NOTES[0] % 1000 == 110 and NOTES[-1] % 1000 < 70, str(NOTES[-1])
        NOTES.clear()
        for _ in range(16):         # only the corners of a full grid live on
            api.send_bang(ptr)
        assert len(NOTES) == 4, thread + str(NOTES)
        api.send_anything(ptr, "clear")
        NOTES.clear()
        api.send_bang(ptr)
        assert NOTES == []
