"""
A script to change while it plays: patchers/pktpy_ext/live_edit.maxpat
"""

import api

NOTES = [60, 63, 67, 70, 72]
VELOCITY = 100


@api.external
class LiveEdit:
    def __init__(self):
        self.position = 0

    def bang(self):
        """Play the next note"""
        pitch = NOTES[self.position % len(NOTES)]
        self._outlets[0].list([pitch, VELOCITY])
        self.position += 1
