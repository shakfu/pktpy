"""The api module exists only in Max. test_clocking.py replaces the one clocking has."""

import sys
import types

sys.modules.setdefault("api", types.ModuleType("api"))
