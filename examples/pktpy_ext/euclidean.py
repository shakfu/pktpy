"""
Euclidean rhythm: [pktpy_ext euclidean.py @thread scheduler]

Spreads a number of hits as evenly as possible over a number of steps. Each bang
from a [metro] is one step; a hit sends a bang.

    pattern 3 8      x..x..x.
    pattern 5 8      x.x.xx.x
    pattern 5 8 2    the same, starting 2 steps later

Turn on Options > Overdrive, so that a busy main thread cannot delay the steps.
"""

import api


@api.external
class Euclidean:
    def __init__(self):
        self.inlets = 1
        self.outlets = 1
        self.position = 0
        self.pattern(3, 8)

    def pattern(self, hits, steps, rotation=0):
        """Set the rhythm; the position is kept"""
        steps = max(steps, 1)
        self.steps = [(i + rotation) * hits % steps < hits for i in range(steps)]

    def reset(self):
        """The next bang plays the first step"""
        self.position = 0

    def bang(self):
        """Play one step"""
        if self.steps[self.position % len(self.steps)]:
            self._outlets[0].bang()
        self.position += 1
