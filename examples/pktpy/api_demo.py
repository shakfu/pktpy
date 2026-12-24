"""api_demo.py - the functions that patchers/pktpy/api.maxpat calls, one group per
part of the api module. docs/api_reference.md describes the whole module."""

import api
import math


# --- dict: a Dictionary with a name shares the data of [dict name]

def write_dict():
    d = api.Dictionary("api_demo")
    d.update({"greeting": "hello", "notes": [60, 64, 67], "synth": {"cutoff": 800.0}})


def read_dict():
    d = api.Dictionary("api_demo").to_dict()
    api.post("dict api_demo: " + str(d))
    return d.get("greeting", "(empty)")


# --- buffer~

def demo_buffer():
    b = api.Buffer()
    b.ref_new(api.this().get_pointer(), "api_demo_buffer")
    return b


def wave(cycles):
    """Fill the buffer~ with a sine that fades out"""
    b = demo_buffer()
    n = b.getframecount()
    b.write([math.sin(2 * math.pi * cycles * i / n) * (1 - i / n) for i in range(n)])


def peak():
    return max([abs(x) for x in demo_buffer().read()])


# --- Clock and send. No object is running in a callback, so there is no outlet to
# use: it sends to [receive api_demo_count].

class Counter:
    def __init__(self):
        self.count = 0
        self.clock = api.Clock(0, self.tick)

    def tick(self):
        self.count += 1
        api.send("api_demo_count", self.count)
        self.clock.delay(250)

    def start(self):
        self.clock.delay(0)

    def stop(self):
        self.clock.unset()


counter = Counter()


# --- schedule: output at exact times

def left_outlet():
    out = api.Outlet()
    out.wrap(api.this().get_outlet_left())
    return out


def melody(step):
    """Send eight notes, step ms apart, from the left outlet"""
    out = left_outlet()
    now = api.clock_getftime()
    for i, pitch in enumerate([60, 63, 67, 70, 72, 70, 67, 63]):
        api.schedule(now + i * step, out, "list", pitch, 100)


def stop_melody():
    api.unschedule(left_outlet())


# --- Worker: a long computation on a background thread. It has an interpreter of
# its own, so its functions are given as source code.

worker = api.Worker("""
def count_primes(limit):
    count = 0
    for n in range(2, limit):
        d = 2
        while d * d <= n and n % d:
            d += 1
        count += d * d > n
    return count
""")


def primes(limit):
    worker.call("count_primes", limit, done=lambda n: api.send("api_demo_primes", n))


# --- Patcher: make, connect and delete objects

def this_patcher():
    p = api.Patcher()
    p.wrap(api.this().get_patcher())
    return p


def build(count, x, y):
    """A number box, then count [+ 1] objects, then a number box"""
    clean_up()
    p = this_patcher()
    previous = None
    for i, text in enumerate(["number"] + ["+ 1"] * count + ["number"]):
        box = p.newobject(text)
        box.varname = f"api_demo_{i}"
        box.set_rect(x, y + i * 28, 50, 22)
        if previous is not None:
            p.connect(previous, 0, box, 0)
        previous = box


def clean_up():
    p = this_patcher()
    i = 0
    box = p.find("api_demo_0")
    while box is not None:
        p.deleteobj(box)
        i += 1
        box = p.find(f"api_demo_{i}")


# --- transport

def transport():
    itm = api.ITM()
    api.post(f"transport: {itm.tempo} bpm, {'running' if itm.getstate() else 'stopped'}")
    return itm.tempo


api.post("api_demo.py: ready")
