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
   720.0,
   480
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
      660,
      76
     ],
     "text": "Clock free vs. scheduler tick. Turn Options > Overdrive on, click start.\nEvery 10 ms a driver clock drops 50 armed clocks (0-3 ms), collects them, and arms 50 more.\nThe driver re-arms itself from Python, so work never queues up faster than it runs.\nPass: no crash after a few minutes; the hit count rises; stop halts it and Max closes normally.",
     "linecount": 4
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
      95,
      60,
      22
     ],
     "text": "loadbang",
     "outlettype": [
      "bang"
     ]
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
      125,
      640,
      22
     ],
     "outlettype": [
      ""
     ],
     "text": "exec \"import api\", exec \"import gc\", exec \"import random\", exec \"n = 0\", exec \"cs = None\", exec \"running = False\""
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
      155,
      640,
      22
     ],
     "outlettype": [
      ""
     ],
     "text": "exec \"def hit(): global n; n += 1\""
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
      185,
      660,
      22
     ],
     "outlettype": [
      ""
     ],
     "text": "exec \"def churn(): global cs; cs = None; gc.collect(); cs = [api.Clock(0, hit) for _ in range(50)]; [k.fdelay(random.random() * 3) for k in cs]\""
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
      215,
      660,
      22
     ],
     "outlettype": [
      ""
     ],
     "text": "exec \"def drive(): churn() if running else None; driver.delay(10) if running else None\""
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
      245,
      400,
      22
     ],
     "outlettype": [
      ""
     ],
     "text": "exec \"driver = api.Clock(0, drive)\""
    }
   },
   {
    "box": {
     "id": "st",
     "maxclass": "message",
     "numinlets": 2,
     "numoutlets": 1,
     "patching_rect": [
      20,
      290,
      330,
      22
     ],
     "outlettype": [
      ""
     ],
     "text": "exec \"running = True\", exec \"driver.delay(10)\""
    }
   },
   {
    "box": {
     "id": "stc",
     "maxclass": "comment",
     "numinlets": 1,
     "numoutlets": 0,
     "patching_rect": [
      360,
      290,
      100,
      20
     ],
     "text": "start"
    }
   },
   {
    "box": {
     "id": "sp",
     "maxclass": "message",
     "numinlets": 2,
     "numoutlets": 1,
     "patching_rect": [
      20,
      320,
      330,
      22
     ],
     "outlettype": [
      ""
     ],
     "text": "exec \"running = False\", exec \"driver.unset()\""
    }
   },
   {
    "box": {
     "id": "spc",
     "maxclass": "comment",
     "numinlets": 1,
     "numoutlets": 0,
     "patching_rect": [
      360,
      320,
      100,
      20
     ],
     "text": "stop"
    }
   },
   {
    "box": {
     "id": "tg",
     "maxclass": "toggle",
     "numinlets": 1,
     "numoutlets": 1,
     "patching_rect": [
      480,
      290,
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
      480,
      320,
      70,
      22
     ],
     "text": "metro 500",
     "outlettype": [
      "bang"
     ]
    }
   },
   {
    "box": {
     "id": "ev",
     "maxclass": "message",
     "numinlets": 2,
     "numoutlets": 1,
     "patching_rect": [
      480,
      350,
      60,
      22
     ],
     "outlettype": [
      ""
     ],
     "text": "eval n"
    }
   },
   {
    "box": {
     "id": "evc",
     "maxclass": "comment",
     "numinlets": 1,
     "numoutlets": 0,
     "patching_rect": [
      550,
      350,
      120,
      20
     ],
     "text": "poll hit count"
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
      390,
      140,
      22
     ],
     "text": "pktpy @name stress",
     "outlettype": [
      "",
      "bang",
      "bang"
     ],
     "saved_object_attributes": {
      "name": "stress"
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
      430,
      100,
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
     "numoutlets": 1,
     "patching_rect": [
      140,
      430,
      110,
      22
     ],
     "text": "print stress-error"
    }
   },
   {
    "box": {
     "id": "tr",
     "maxclass": "newobj",
     "numinlets": 1,
     "numoutlets": 5,
     "patching_rect": [
      100,
      95,
      140,
      22
     ],
     "text": "t b b b b b",
     "outlettype": [
      "bang",
      "bang",
      "bang",
      "bang",
      "bang"
     ]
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
      "st",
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
      "sp",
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
   },
   {
    "patchline": {
     "source": [
      "lb",
      0
     ],
     "destination": [
      "tr",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "tr",
      4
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
      "tr",
      3
     ],
     "destination": [
      "m2",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "tr",
      2
     ],
     "destination": [
      "m3",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "tr",
      1
     ],
     "destination": [
      "m4",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "tr",
      0
     ],
     "destination": [
      "m5",
      0
     ]
    }
   }
  ]
 }
}