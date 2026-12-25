"""
Run the api tests inside Max, in a [pktpy @namespace apitest]: the boxes that
record results share that namespace.

    execfile run_tests.py
    exec run_tests()                    all files in TEST_FILES
    exec "run_tests('test_buffer')"     some files

Each test runs from its own Clock tick. A test that has to wait is a generator:
`yield ms` returns to Max for ms milliseconds; `yield fn` returns to Max until
fn() is true, and fails the test after TIMEOUT.

Test files use ME, PATCHER, raises(), make_box() and temp_file() from this file.
"""

import api
import traceback

TEST_FILES = [
    "test_api_types", "test_atom_utils", "test_atomarray", "test_parse",
    "test_dictionary", "test_hashtab", "test_linklist", "test_module",
    "test_external", "test_object", "test_object_registration", "test_message", "test_code_message", "test_namespace", "test_timeout", "test_music", "test_clocking", "test_call", "test_api_demo",
    "test_inlet", "test_preset", "test_pattr", "test_schedule", "test_outlet", "test_patcher_manipulation", "test_table",
    "test_buffer", "test_path", "test_database", "test_time",
    "test_thread", "test_clock", "test_qelem", "test_defer", "test_worker",
    "test_systhread",
]

TIMEOUT = 5000   # ms
POLL = 20         # ms

# The object running the tests, and its patcher. Saved here because api.this()
# raises in a Clock callback, which is where the tests run.
ME = api.this()
PATCHER = api.Patcher()
PATCHER.wrap(ME.get_patcher())


def raises(exc, fn, *args):
    """True if fn(*args) raises exc."""
    try:
        fn(*args)
    except exc:
        return True
    return False


def make_box(text):
    """Create an object in the patch; it is deleted when the test ends."""
    box = PATCHER.newobject(text)
    _run.boxes.append(box)
    return box


def temp_file(name):
    """The path id of this folder, for a file that is deleted when the test ends"""
    folder = api.locatefile_extended("run_tests.py")[1]
    _run.temp_files.append((name, folder))
    return folder


def read_source(filename):
    """The text of a file in Max's search path."""
    found = api.locatefile_extended(filename)
    assert found is not None, filename + " is not in Max's search path"
    fh = api.path_opensysfile(found[0], found[1], api.PATH_READ_PERM)
    text = api.sysfile_readtextfile(fh, 1000000)
    api.path_closesysfile(fh)
    return text


class TestRun:
    def __init__(self, names, log, done):
        self.files = list(names)
        self.log = log
        self.done = done
        self.file = ""
        self.tests = []         # names still to run in this file
        self.test = ""
        self.waiting = None     # the generator of a test that yielded
        self.condition = None   # what it waits for, if it yielded a function
        self.waited = 0
        self.boxes = []
        self.temp_files = []
        self.passed = 0
        self.failed = []
        self.clock = api.Clock(0, self.step)

    def write(self, text):
        # Flushed each time, so after a crash the last line names the test.
        if self.log:
            with open(self.log, "a") as f:
                f.write(text + "\n")

    def load(self, name):
        self.file = name
        exec(read_source(name + ".py"), globals())
        self.tests = sorted([k for k in test_names()])

    def finish_test(self, error):
        for box in self.boxes:
            if not box.is_null():
                PATCHER.deleteobj(box)
        self.boxes = []
        for name, folder in self.temp_files:
            raises(RuntimeError, api.path_deletefile, name, folder)    # it may not exist
        self.temp_files = []
        self.waiting = None
        self.condition = None
        name = self.file + "." + self.test
        if error is None:
            self.passed += 1
        else:
            self.failed.append(name)
            api.error("FAIL " + name)
            for line in error.split("\n"):
                api.error("  " + line)
            self.write("FAIL " + name + "\n" + error)

    def step(self):
        delay = 0
        try:
            if self.waiting is None:
                if not self.tests:
                    for k in test_names():
                        del globals()[k]
                    if not self.files:
                        self.finish()
                        return
                    self.test = "(load)"
                    self.load(self.files.pop(0))
                    self.clock.delay(0)
                    return
                self.test = self.tests.pop(0)
                self.write("run  " + self.file + "." + self.test)
                result = globals()[self.test]()
                if type(result).__name__ == "generator":
                    self.waiting = result
            if self.condition is not None:
                if not self.condition():
                    self.waited += POLL
                    assert self.waited < TIMEOUT, "timed out"
                    self.clock.delay(POLL)
                    return
                self.condition = None
            if self.waiting is not None:
                delay = next(self.waiting)
                if callable(delay):
                    self.condition = delay
                    self.waited = 0
                    delay = 0
            else:
                self.finish_test(None)
        except StopIteration:
            self.finish_test(None)
        except Exception:
            self.finish_test(traceback.format_exc())
        self.clock.delay(delay)

    def finish(self):
        summary = f"api tests: {self.passed} passed, {len(self.failed)} failed"
        api.post(summary)
        self.write(summary)
        self.done(summary)


def test_names():
    return [kv[0] for kv in globals().items()
            if kv[0].startswith("test_") and kv[0] != "test_names"]


_run = None


def run_tests(*names, log=None, done=None):
    """Run test files. log: append progress to this file. done: gets the summary
    (default: send it out the left outlet)."""
    # Not `global`: pocketpy rejects it in code run by exec(), as in ext_tests.py.
    globals()["_run"] = TestRun(names or TEST_FILES, log, done or ME.out)
    _run.clock.delay(0)
