"""For bench_clocking.py: a Metro that plays one note every 25 ms"""

import _clocking
import _sequencer
import api
import clocking
import sequencer


@api.external
class ClockingClient:
    def __init__(self):
        self.inlets = 1
        self.outlets = 1
        self.use("clocking", 100)

    def use(self, module, lookahead):
        """clocking and sequencer, or _clocking and _sequencer"""
        in_c = module == "_clocking"
        Metro = _clocking.Metro if in_c else clocking.Metro
        Pattern = _sequencer.Pattern if in_c else sequencer.Pattern
        self.pattern = Pattern([60, 63, 67, 70], velocity=[110, 80])
        self.metro = Metro(self.step, bpm=600, lookahead=lookahead)

    def step(self, n, time):
        self.pattern.play(n, time, self.metro, self._outlets[0])

    def int(self, on):
        if on:
            self.metro.start()
        else:
            self.metro.stop()
