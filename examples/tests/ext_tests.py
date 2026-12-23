"""
Script for [pktpy_ext ext_tests.py] in patchers/tests/test_api_ext.maxpat: bang the left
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
                  "test_outlet", "test_clock", "test_defer"]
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

    def list(self, *items):
        self.record("list", *items)

    def note(self, *args):
        self.record("note", *args)

    def dictionary(self, name):
        self.record("dictionary", name)
