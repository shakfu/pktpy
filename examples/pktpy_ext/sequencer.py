"""
Step sequencer: [pktpy_ext sequencer.py]

1 starts and 0 stops. tempo <bpm> sets the speed. Outputs pitch and velocity
lists, for [makenote] and [noteout].

Python works out the notes LOOKAHEAD ms early and api.schedule sends them on
time. Turn on Options > Overdrive, so that a busy main thread cannot delay them.
"""

import api

LOOKAHEAD = 100.0   # ms; raise it if other scripts block Max for longer
REFILL = 25.0       # ms between refills


@api.external
class Sequencer:
    def __init__(self):
        self.inlets = 1
        self.outlets = 1
        self.steps = [60, 63, 67, 70, 72, 70, 67, 63]
        self.step_ms = 125.0
        self.position = 0
        self.next_time = 0.0
        self.running = False
        self.clock = api.Clock(0, self.refill)

    def int(self, on):
        """1 starts, 0 stops"""
        self.clock.unset()
        api.unschedule(self._outlets[0])
        self.running = on != 0
        if self.running:
            self.position = 0
            self.next_time = api.clock_getftime()
            self.refill()

    def tempo(self, bpm):
        """Four steps per beat; applies after the notes already scheduled"""
        self.step_ms = 15000.0 / max(bpm, 1)

    def refill(self):
        """Schedule the steps due before the lookahead ends"""
        end = api.clock_getftime() + LOOKAHEAD
        while self.next_time < end:
            pitch = self.steps[self.position % len(self.steps)]
            velocity = 110 if self.position % 4 == 0 else 80
            api.schedule(self.next_time, self._outlets[0], "list", pitch, velocity)
            self.next_time += self.step_ms
            self.position += 1
        self.clock.fdelay(REFILL)
