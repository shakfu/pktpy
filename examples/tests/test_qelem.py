"""
Test api.Qelem
"""

import api
import gc


def test_qelem_runs():
    hits = []
    q = api.Qelem(lambda: hits.append(1))
    assert not q.is_null() and not q.is_set()
    q.set()
    assert q.is_set() and hits == []    # not before returning to Max
    yield lambda: hits
    assert hits == [1] and not q.is_set()


def test_qelem_user_data():
    got = []
    q = api.Qelem(got.append, {"k": [1, 2]})
    q.set()
    gc.collect()
    yield lambda: got
    assert got == [{"k": [1, 2]}]


def test_qelem_set_twice_runs_once():
    hits = []
    q = api.Qelem(lambda: hits.append(1))
    q.set()
    q.set()
    yield lambda: hits
    yield 200
    assert hits == [1]


def test_qelem_unset():
    hits = []
    q = api.Qelem(lambda: hits.append(1))
    q.set()
    q.unset()
    assert not q.is_set()
    yield 200
    assert hits == []


def test_qelem_front():
    hits = []
    q = api.Qelem(lambda: hits.append(1))
    q.front()
    yield lambda: hits
    assert hits == [1]


def test_qelem_sets_itself_again():
    hits = []
    qelems = []     # a pocketpy closure does not see a name bound after the def

    def tick():
        hits.append(1)
        if len(hits) < 3:
            qelems[0].set()

    qelems.append(api.Qelem(tick))
    qelems[0].set()
    yield lambda: len(hits) == 3


def test_qelem_collected_does_not_run():
    hits = []
    q = api.Qelem(lambda: hits.append(1))
    q.set()
    q = None
    gc.collect()
    yield 200
    assert hits == []


def test_qelem_arguments():
    assert raises(TypeError, api.Qelem, 1)
    assert raises(TypeError, api.Qelem)
