"""
Game of Life as a melody: [pktpy_ext life.py @thread scheduler]

Each bang from a [metro] plays one column of a grid: a live cell is a note, the
bottom row the lowest. After the last column the grid moves one generation on.
Sends note and velocity lists. The notes get softer towards the end of the grid.

    fill 0.35           start again with 35% of the cells alive
    scale D dorian      any name in music.SCALES
    clear               all cells dead

Uses three modules that are built in: array2d (the grid), easing (the velocity
curve) and music (the scale).
"""

import random

import api
import easing
import music
from array2d import array2d

WIDTH, HEIGHT = 16, 8


@api.external
class Life:
    def __init__(self):
        self.inlets = 1
        self.outlets = 1
        self.scale('D', 'minor_pentatonic')
        self.fill()

    def scale(self, root, name='major'):
        """Set the notes of the rows; root is a note name or a MIDI number"""
        self.notes = [music.step(row, root, name) for row in range(HEIGHT)]

    def fill(self, density=0.35):
        """Fill the grid at random and start at the first column"""
        self.grid = array2d(WIDTH, HEIGHT, default=lambda pos: int(random.random() < density))
        self.column = 0

    def clear(self):
        self.grid = array2d(WIDTH, HEIGHT, default=0)

    def generation(self):
        """A cell lives on with 2 or 3 live neighbours, and is born with 3"""
        near = self.grid.count_neighbors(1, 'Moore')
        self.grid = self.grid.zip_with(near, lambda cell, n: int(n == 3 or (cell == 1 and n == 2)))

    def bang(self):
        """Play a column"""
        velocity = round(110 - 60 * easing.InQuad(self.column / WIDTH))
        for row in range(HEIGHT):
            if self.grid[self.column, HEIGHT - 1 - row]:
                self._outlets[0].list([self.notes[row], velocity])
        self.column += 1
        if self.column == WIDTH:
            self.column = 0
            self.generation()
