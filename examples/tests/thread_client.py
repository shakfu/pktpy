"""
Script for the [pktpy_ext thread_client.py] boxes in test_thread.py.
"""

import api
from pkpy import currentvm


@api.external
class ThreadClient:
    def __init__(self):
        self.outlets = 1
        self.ptr = api.this().get_pointer()
        self.kept = []

    def reply(self, *values):
        self._outlets[0].anything("got", *values)

    def vm(self):
        self.reply("vm", currentvm())

    def int(self, n):
        self._outlets[0].int(n + 1)

    def setname(self, value):
        global SHARED
        SHARED = value

    def getname(self):
        self.reply("name", SHARED)

    def patcher(self):
        """count() is allowed only on the main thread; api.defer goes there"""
        p = api.Patcher()
        p.wrap(api.this().get_patcher())
        try:
            here = p.count()
        except RuntimeError:
            here = -1
        api.defer(self.ptr, lambda: self.reply("patcher", here, p.count()))

    def clock(self, ms):
        self.timer = api.Clock(0, lambda: self.reply("clock", currentvm()))
        self.timer.delay(ms)

    def qelem(self):
        self.q = api.Qelem(lambda: self.reply("qelem", currentvm()))
        self.q.set()

    def worker(self):
        api.Worker("").call("len", "abc", done=lambda n: self.reply("worker", n, currentvm()))

    def churn(self, n):
        """Clocks that are freed around their tick, and garbage"""
        self.kept = [api.Clock(0, lambda: [str(i) for i in range(20)]) for _ in range(n)]
        for c in self.kept:
            c.delay(1)
        self._outlets[0].int(n)
