"""
Script for [pktpy_ext ext_tests.py @namespace apitest] in patchers/tests/test_api_ext.maxpat: bang the left
inlet to run test_ext.py, and test files that apply to both externals.
"""

import api


def _source(filename):
    name, path_id, filetype = api.locatefile_extended(filename)
    fh = api.path_opensysfile(name, path_id, api.PATH_READ_PERM)
    text = api.sysfile_readtextfile(fh, 1000000)
    api.path_closesysfile(fh)
    return text


exec(_source("run_tests.py"))

EXT_TEST_FILES = ["test_ext", "test_module", "test_buffer", "test_table",
                  "test_outlet", "test_clock", "test_defer", "test_worker"]
EXT_LOG = None


@api.external
class ExtTests:
    def __init__(self):
        global EXT
        EXT = self
        self.inlets = 2
        self.outlets = 2
        self.received = []
        self.inlets_seen = []
        self.to_store = []
        self.preset_calls = []
        self.this = api.this().get_pointer()

    def this_in_call(self):
        return self.this

    def record(self, *message):
        self.received.append(message)
        self.inlets_seen.append(self.inlet)

    def bang(self):
        if self.inlet == 1:
            self.record("bang")
        else:
            run_tests(*EXT_TEST_FILES, log=EXT_LOG, done=self.done)

    def done(self, summary):
        self._outlets[1].anything(summary)

    def int(self, n):
        self.record("int", n)

    def float(self, f):
        self.record("float", f)

    def preset(self):
        for message in self.to_store:
            api.preset_store(self.this, *message)
        for fn in self.preset_calls:
            fn(self.this, 3)

    def set(self, n):
        self.record("set", n)

    def in1(self, n):
        self.record("in1", n)

    def ft2(self, f):
        self.record("ft2", f)

    def list(self, *items):
        self.record("list", *items)

    def note(self, *args):
        self.record("note", *args)

    def dictionary(self, name):
        self.record("dictionary", name)
