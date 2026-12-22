{
 "patcher": {
  "fileversion": 1,
  "appversion": {
   "major": 9,
   "minor": 2,
   "revision": 2,
   "architecture": "x64",
   "modernui": 1
  },
  "classnamespace": "box",
  "rect": [
   200.0,
   200.0,
   700.0,
   460
  ],
  "autosave": 0,
  "boxes": [
   {
    "box": {
     "id": "c0",
     "maxclass": "comment",
     "numinlets": 1,
     "numoutlets": 0,
     "patching_rect": [
      20,
      10,
      620,
      62
     ],
     "text": "api.Clock and api.SysThread. Run twice: Overdrive off, then Options > Overdrive on.\nThe Clock callback runs on the main thread either way (with Overdrive, via a qelem).\nClick top to bottom; poll the count with the metro.",
     "linecount": 3
    }
   },
   {
    "box": {
     "id": "lb",
     "maxclass": "newobj",
     "numinlets": 1,
     "numoutlets": 1,
     "patching_rect": [
      20,
      80,
      60,
      22
     ],
     "outlettype": [
      "bang"
     ],
     "text": "loadbang"
    }
   },
   {
    "box": {
     "id": "m1",
     "maxclass": "message",
     "numinlets": 2,
     "numoutlets": 1,
     "patching_rect": [
      20,
      110,
      400,
      22
     ],
     "outlettype": [
      ""
     ],
     "text": "exec \"import api\", exec \"import gc\""
    }
   },
   {
    "box": {
     "id": "m1c",
     "maxclass": "comment",
     "numinlets": 1,
     "numoutlets": 0,
     "patching_rect": [
      430,
      110,
      240,
      20
     ],
     "text": "loaded at open"
    }
   },
   {
    "box": {
     "id": "m2",
     "maxclass": "message",
     "numinlets": 2,
     "numoutlets": 1,
     "patching_rect": [
      20,
      140,
      400,
      22
     ],
     "outlettype": [
      ""
     ],
     "text": "exec \"ticks = []\""
    }
   },
   {
    "box": {
     "id": "m2c",
     "maxclass": "comment",
     "numinlets": 1,
     "numoutlets": 0,
     "patching_rect": [
      430,
      140,
      240,
      20
     ],
     "text": "reset the count"
    }
   },
   {
    "box": {
     "id": "m3",
     "maxclass": "message",
     "numinlets": 2,
     "numoutlets": 1,
     "patching_rect": [
      20,
      170,
      400,
      22
     ],
     "outlettype": [
      ""
     ],
     "text": "exec \"c = api.Clock(0, lambda: ticks.append(1) or c.delay(500))\""
    }
   },
   {
    "box": {
     "id": "m3c",
     "maxclass": "comment",
     "numinlets": 1,
     "numoutlets": 0,
     "patching_rect": [
      430,
      170,
      240,
      20
     ],
     "text": "make a clock that re-arms itself"
    }
   },
   {
    "box": {
     "id": "m4",
     "maxclass": "message",
     "numinlets": 2,
     "numoutlets": 1,
     "patching_rect": [
      20,
      200,
      400,
      22
     ],
     "outlettype": [
      ""
     ],
     "text": "exec \"c.delay(500)\""
    }
   },
   {
    "box": {
     "id": "m4c",
     "maxclass": "comment",
     "numinlets": 1,
     "numoutlets": 0,
     "patching_rect": [
      430,
      200,
      240,
      20
     ],
     "text": "start: the count rises every 500 ms"
    }
   },
   {
    "box": {
     "id": "m5",
     "maxclass": "message",
     "numinlets": 2,
     "numoutlets": 1,
     "patching_rect": [
      20,
      230,
      400,
      22
     ],
     "outlettype": [
      ""
     ],
     "text": "exec \"c.unset()\""
    }
   },
   {
    "box": {
     "id": "m5c",
     "maxclass": "comment",
     "numinlets": 1,
     "numoutlets": 0,
     "patching_rect": [
      430,
      230,
      240,
      20
     ],
     "text": "stop: the count holds"
    }
   },
   {
    "box": {
     "id": "m6",
     "maxclass": "message",
     "numinlets": 2,
     "numoutlets": 1,
     "patching_rect": [
      20,
      260,
      400,
      22
     ],
     "outlettype": [
      ""
     ],
     "text": "exec \"del c\", exec \"gc.collect()\""
    }
   },
   {
    "box": {
     "id": "m6c",
     "maxclass": "comment",
     "numinlets": 1,
     "numoutlets": 0,
     "patching_rect": [
      430,
      260,
      240,
      20
     ],
     "text": "free the clock (Clock dtor); also try while running"
    }
   },
   {
    "box": {
     "id": "m7",
     "maxclass": "message",
     "numinlets": 2,
     "numoutlets": 1,
     "patching_rect": [
      20,
      290,
      400,
      22
     ],
     "outlettype": [
      ""
     ],
     "text": "exec \"api.SysThread(lambda: 0).start()\""
    }
   },
   {
    "box": {
     "id": "m7c",
     "maxclass": "comment",
     "numinlets": 1,
     "numoutlets": 0,
     "patching_rect": [
      430,
      290,
      240,
      20
     ],
     "text": "expect RuntimeError in the console, no crash"
    }
   },
   {
    "box": {
     "id": "tg",
     "maxclass": "toggle",
     "numinlets": 1,
     "numoutlets": 1,
     "patching_rect": [
      20,
      325,
      24,
      24
     ],
     "outlettype": [
      "int"
     ],
     "parameter_enable": 0
    }
   },
   {
    "box": {
     "id": "mt",
     "maxclass": "newobj",
     "numinlets": 2,
     "numoutlets": 1,
     "patching_rect": [
      50,
      325,
      70,
      22
     ],
     "outlettype": [
      "bang"
     ],
     "text": "metro 250"
    }
   },
   {
    "box": {
     "id": "ev",
     "maxclass": "message",
     "numinlets": 2,
     "numoutlets": 1,
     "patching_rect": [
      130,
      325,
      100,
      22
     ],
     "outlettype": [
      ""
     ],
     "text": "eval len(ticks)"
    }
   },
   {
    "box": {
     "id": "evc",
     "maxclass": "comment",
     "numinlets": 1,
     "numoutlets": 0,
     "patching_rect": [
      240,
      325,
      200,
      20
     ],
     "text": "poll the count"
    }
   },
   {
    "box": {
     "id": "pk",
     "maxclass": "newobj",
     "numinlets": 1,
     "numoutlets": 3,
     "patching_rect": [
      20,
      370,
      110,
      22
     ],
     "outlettype": [
      "",
      "bang",
      "bang"
     ],
     "text": "pktpy @name clk",
     "saved_object_attributes": {
      "name": "clk"
     }
    }
   },
   {
    "box": {
     "id": "nb",
     "maxclass": "number",
     "numinlets": 1,
     "numoutlets": 2,
     "patching_rect": [
      20,
      410,
      60,
      22
     ],
     "outlettype": [
      "",
      "bang"
     ],
     "parameter_enable": 0
    }
   },
   {
    "box": {
     "id": "pe",
     "maxclass": "newobj",
     "numinlets": 1,
     "numoutlets": 0,
     "patching_rect": [
      100,
      410,
      100,
      22
     ],
     "text": "print clk-error"
    }
   }
  ],
  "lines": [
   {
    "patchline": {
     "source": [
      "m1",
      0
     ],
     "destination": [
      "pk",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "m2",
      0
     ],
     "destination": [
      "pk",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "m3",
      0
     ],
     "destination": [
      "pk",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "m4",
      0
     ],
     "destination": [
      "pk",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "m5",
      0
     ],
     "destination": [
      "pk",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "m6",
      0
     ],
     "destination": [
      "pk",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "m7",
      0
     ],
     "destination": [
      "pk",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "lb",
      0
     ],
     "destination": [
      "m1",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "tg",
      0
     ],
     "destination": [
      "mt",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "mt",
      0
     ],
     "destination": [
      "ev",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "ev",
      0
     ],
     "destination": [
      "pk",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "pk",
      0
     ],
     "destination": [
      "nb",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "pk",
      1
     ],
     "destination": [
      "pe",
      0
     ]
    }
   }
  ]
 }
}