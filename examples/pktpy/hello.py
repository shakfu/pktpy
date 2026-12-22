"""hello.py - a script for pktpy's execfile, read and load messages (see pktpy.maxhelp)."""

import api


def greet(name):
    return "hello " + name


api.post("hello.py: greet() defined")
