# Expressions for modules_diff_test.c. results: one line for each
import random
import clocking
import music
import sequencer

results = []


def add(label, fn, *args):
    try:
        value = repr(fn(*args))
    except Exception as e:
        # C checks types first, where Python looks for len() or an item
        value = type(e).__name__.replace('AttributeError', 'TypeError')
    results.append(label + repr(args) + ' ' + value)


ROOTS = ['C', 'Eb', 'F#2', 'B#-1', 60, 61, -5, 60.5]
PITCHES = [-13, -1, 0, 1, 59, 60, 61, 66, 127, 60.4, 61.5, -0.5]
OWN = [[0, 6], (0, 3.5, 7), [0], []]
music.SCALES['mine'] = [0, 5]           # scripts can add their own
music.CHORDS['quartal'] = [0, 5, 10]

for table in ('SHARPS', 'FLATS', 'LETTERS', 'INTERVALS', 'NUMERALS', 'SCALES', 'CHORDS', 'CHORD_ALIASES'):
    add(table, lambda t: getattr(music, t), table)
for text in ('C', 'c4', 'Bbb', 'E##5', 'F-2', 'C-', 'C--1', '', 'H', '4', 'C4x', 'Cb-10', '\xc3\xa9', 'C 4'):
    add('note', music.note, text)
    add('note', music.note, text, 5)
    add('symbol', music.symbol, text)
for p in range(-15, 130):
    add('name', music.name, p)
    add('name', music.name, p, True, False)
for p in PITCHES:
    add('mtof', music.mtof, p)
    add('mtof', music.mtof, p, 442)
    add('ftom', music.ftom, abs(p) + 1)
    add('interval', music.interval, p, 'G3')
for root in ROOTS:
    for scale in list(music.SCALES.keys()) + OWN + ['nope', 3]:
        add('scale', music.scale, root, scale, 2)
        add('stack', music.stack, -2, root, scale, 4)
        for n in (-9, -1, 0, 4, 15):
            add('step', music.step, n, root, scale)
        for p in PITCHES:
            add('in_scale', music.in_scale, p, root, scale)
            add('snap', music.snap, p, root, scale)
            add('transpose', music.transpose, p, 3, root, scale)
            add('transpose', music.transpose, p, -8, root, scale)
    for kind in list(music.CHORDS.keys()) + list(music.CHORD_ALIASES.keys()) + OWN + ['nope']:
        for i in (-5, -1, 0, 1, 2, 7):
            add('chord', music.chord, root, kind, i)
for kind in music.CHORDS:
    for root in range(12):
        chord = music.chord(48 + root, kind)
        for i in range(3):
            add('identify', music.identify, music.invert(chord, i), root % 2 == 0)
            add('lead', music.lead, [60, 64, 67], music.invert(chord, i))
            add('lead', music.lead, [70, 48, 64, 67.5], chord)
    for text in ('Eb', 'F#', 'C'):
        for bass in ('', '/E', '/Bb2', '/C/D', '/', '/x'):
            add('symbol', music.symbol, text + kind + bass)
    for numeral in ('I', 'iv', 'bVII', '#iv', 'vii'):
        add('numeral', music.numeral, numeral + kind, 'D', 'dorian')
for text in ('', 'IIII', 'iV', 'viii', 'X', 'b', 'Vnope', 'VII', 'vi', '##v', 'IVV'):
    add('numeral', music.numeral, text, 60)
for text in ('I vi IV V7', ' ii7  V7\tImaj7 ', '', ['I', 'V'], [], ['Q'], 'i bVI bVII v'):
    add('progression', music.progression, text, 'C3')
    add('progression', music.progression, text, 'A2', 'minor', True)
for pitches in ([], [60], [60, 61, 62], [60, 64], [0, 4, 7, 6], [60.5], [60.5, 64.5, 67.5], [60, 64.0, 67], (62, 65, 69)):
    add('identify', music.identify, pitches)
    add('find_scales', music.find_scales, pitches)
    add('find_scales', music.find_scales, pitches, ['major', 'blues'])
    add('invert', music.invert, pitches, 2)
    add('invert', music.invert, pitches, -2)
    add('lead', music.lead, [60, 64, 67], pitches)
    add('lead', music.lead, pitches, [60, 64, 67])

def show(p):
    return list(p.steps), p.velocity, p.gate, p.chance, p.repeat, len(p)


# Keywords, and iterables that are not lists. C takes some of them where Python does not:
# modules_diff_test.c allows that for the results that start with 'iter'.
add('kw', lambda: music.snap(pitch=61.3, root='C', scale='minor'))
add('kw', lambda: music.chord(kind='m7', root=60, inversion=1))
add('kw', lambda: (clocking.beats(value='8nd'), clocking.ms(bpm=90, value='8n')))
add('kw', lambda: show(sequencer.Pattern([60, 62]).then(other=sequencer.Pattern([64]))))
add('kw', lambda: show(sequencer.Pattern([60, 62]).transpose(semitones=3).map(fn=lambda x: x + 1)))
add('kw', lambda: sequencer.Pattern([60, 62]).at(n=1))


def items(values):
    for v in values:
        yield v


def range_steps(n):
    p = sequencer.Pattern([1])
    p.steps = range(60, 60 + n)
    return p


for n in range(5):
    r = range(60, 60 + n * 3, 3)
    add('iter 0', lambda n: music.invert(r, 1), n)
    add('iter 1', lambda n: music.identify(r), n)
    add('iter 2', lambda n: music.lead([60, 64], r), n)
    add('iter 3', lambda n: music.lead(items([60, 64]), list(r)), n)
    add('iter 4', lambda n: music.scale(60, range(n + 1)), n)
    add('iter 5', lambda n: music.step(7, 60, range(n + 1)), n)
    add('iter 6', lambda n: music.chord(60, range(n)), n)
    add('iter 7', lambda n: music.in_scale(62, 60, set(range(n))), n)
    add('iter 8', lambda n: music.snap(65, 60, set(range(n + 1))), n)
    add('iter 9', lambda n: music.find_scales(r, items(['major', 'blues'])), n)
    add('iter 10', lambda n: music.find_scales(items(r), ('minor',)), n)
    add('iter 11', lambda n: music.progression(items(['I', 'V7', 'ii', 'iv'][:n]), 60, 'major', True), n)
    add('iter 12', lambda n: music.invert(items(r), 1), n)
    add('iter 13', lambda n: show(sequencer.rhythm(items([1, 0, 1, 1][:n]), [60, 63])), n)
    add('iter 14', lambda n: show(sequencer.Pattern(items(r))), n)
    add('iter 15', lambda n: range_steps(n).at(n), n)
    add('iter 16', lambda n: show(range_steps(n + 1).reverse()), n)
add('iter', lambda: music.invert(5))
add('iter', lambda: music.find_scales(None))
random.seed(5)
for n in (31, 32, 33, 100, 1000):
    many = [random.randint(-500, 500) for _ in range(n)]
    add('many', lambda n: (music.invert(many, 3), music.invert(many, -2), music.find_scales(many)), n)
for p in (2 ** 53, 1e17, -1e17):
    add('large', lambda p: type(music.snap(p, 60)).__name__, p)
for text in ('C99999999999999', 'C-999999999999', 'C0000000000000000000000004', 'C99999999999999999999'):
    add('large', music.note, text)
add('bool', music.name, True)
add('bool', music.snap, True, 60)

for value in ('1n', '2nd', '4nt', '8n', '16nd', '32nt', '128n', '3n', 'n', '4', '', '4nx', '4ndd', '4nn', 0.5, 3):
    add('beats', clocking.beats, value)
    for bpm in (120, 99.5, 0):
        add('ms', clocking.ms, value, bpm)

for steps in range(0, 17):
    for hits in range(0, 19):
        add('euclid', sequencer.euclid, hits, steps, hits - 3)


class Recorder:
    step_ms = 125.0

    def __init__(self):
        self.sent = []

    def send(self, *args):
        self.sent.append(args)


def played(p, n):
    metro = Recorder()
    p.play(n, 1000.0, metro, 'out')
    return metro.sent


Pattern = sequencer.Pattern
PATTERNS = [Pattern([60, None, 63, [67, 70]], [110, 80, 90], [0.5, 2], 0.6, [1, 2, 3]), Pattern([]),
            Pattern((60, 62.5), gate=1), Pattern(range(5), chance=[1, 0]), Pattern([()], repeat=2),
            Pattern([60], velocity=[]), sequencer.rhythm(sequencer.euclid(5, 8), (60, 63), repeat=2)]
random.seed(7)
for i in range(len(PATTERNS)):
    p = PATTERNS[i]
    add('show', lambda i: show(p), i)
    for n in range(-6, 20):
        add('at', lambda i, n: p.at(n), i, n)
        add('play', lambda i, n: played(p, n), i, n)
    for n in (-3, 0, 1, 7):
        add('rotate', lambda i, n: show(p.rotate(n)), i, n)
        add('transpose', lambda i, n: show(p.transpose(n)), i, n)
    add('reverse', lambda i: show(p.reverse()), i)
    add('then', lambda i: show(p.then(PATTERNS[0])), i)
    add('map', lambda i: show(p.map(lambda x: x * 2)), i)
    add('map error', lambda i: show(p.map(lambda x: x.nope)), i)
