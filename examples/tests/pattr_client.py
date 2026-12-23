"""
Script for the [pktpy_ext pattr_client.py] boxes in test_pattr.py.
"""

import api


@api.external
class PattrClient:
    def __init__(self):
        self.me = api.this().get_pointer()
        self.state = [1, 0.5, "start"]

    def getvalue(self):
        return self.state

    def setvalue(self, *values):
        self.state = list(values)

    def change(self, *values):
        """A change made by the script, reported to pattr"""
        self.state = list(values)
        api.object_notify(self.me, "modified", 0)

    def quiet(self, *values):
        """The same, not reported"""
        self.state = list(values)

    def show(self):
        self._outlets[0].anything("got", *self.state)
