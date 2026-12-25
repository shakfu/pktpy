{
	"patcher": {
		"fileversion": 1,
		"appversion": {
			"major": 9,
			"minor": 2,
			"revision": 1,
			"architecture": "x64",
			"modernui": 1
		},
		"classnamespace": "box",
		"rect": [
			100.0,
			100.0,
			720.0,
			520.0
		],
		"gridsize": [
			15.0,
			15.0
		],
		"boxes": [
			{
				"box": {
					"id": "obj-1",
					"maxclass": "newobj",
					"numinlets": 0,
					"numoutlets": 0,
					"patching_rect": [
						20.0,
						20.0,
						60.0,
						22.0
					],
					"text": "p basic",
					"patcher": {
						"fileversion": 1,
						"appversion": {
							"major": 9,
							"minor": 2,
							"revision": 1,
							"architecture": "x64",
							"modernui": 1
						},
						"classnamespace": "box",
						"rect": [
							0.0,
							26.0,
							720.0,
							520.0
						],
						"gridsize": [
							15.0,
							15.0
						],
						"showontab": 1,
						"boxes": [
							{
								"box": {
									"maxclass": "comment",
									"patching_rect": [
										20,
										8,
										520,
										20.0
									],
									"text": "pktpy_ext: write a Max object in Python",
									"numinlets": 1,
									"numoutlets": 0,
									"linecount": 1,
									"fontface": 1,
									"fontsize": 16.0,
									"id": "obj-1"
								}
							},
							{
								"box": {
									"maxclass": "comment",
									"patching_rect": [
										20,
										34,
										660,
										20.0
									],
									"text": "Loads a Python script. Max messages call methods of the same name on the script's class.",
									"numinlets": 1,
									"numoutlets": 0,
									"linecount": 1,
									"id": "obj-2"
								}
							},
							{
								"box": {
									"maxclass": "button",
									"patching_rect": [
										20,
										70,
										24.0,
										24.0
									],
									"numinlets": 1,
									"numoutlets": 1,
									"outlettype": [
										"bang"
									],
									"parameter_enable": 0,
									"id": "obj-3"
								}
							},
							{
								"box": {
									"maxclass": "number",
									"patching_rect": [
										60,
										71,
										50.0,
										22.0
									],
									"numinlets": 1,
									"numoutlets": 2,
									"outlettype": [
										"",
										"bang"
									],
									"parameter_enable": 0,
									"id": "obj-4"
								}
							},
							{
								"box": {
									"maxclass": "flonum",
									"patching_rect": [
										120,
										71,
										50.0,
										22.0
									],
									"numinlets": 1,
									"numoutlets": 2,
									"outlettype": [
										"",
										"bang"
									],
									"parameter_enable": 0,
									"id": "obj-5"
								}
							},
							{
								"box": {
									"maxclass": "message",
									"patching_rect": [
										180,
										71,
										98.0,
										22.0
									],
									"text": "set_value 42",
									"numinlets": 2,
									"numoutlets": 1,
									"outlettype": [
										""
									],
									"id": "obj-6"
								}
							},
							{
								"box": {
									"maxclass": "message",
									"patching_rect": [
										290,
										71,
										56.0,
										22.0
									],
									"text": "reload",
									"numinlets": 2,
									"numoutlets": 1,
									"outlettype": [
										""
									],
									"id": "obj-7"
								}
							},
							{
								"box": {
									"maxclass": "message",
									"patching_rect": [
										350,
										71,
										119.0,
										22.0
									],
									"text": "load counter.py",
									"numinlets": 2,
									"numoutlets": 1,
									"outlettype": [
										""
									],
									"id": "obj-8"
								}
							},
							{
								"box": {
									"maxclass": "message",
									"patching_rect": [
										470,
										71,
										112.0,
										22.0
									],
									"text": "load simple.py",
									"numinlets": 2,
									"numoutlets": 1,
									"outlettype": [
										""
									],
									"id": "obj-9"
								}
							},
							{
								"box": {
									"maxclass": "comment",
									"patching_rect": [
										20,
										96,
										600,
										20.0
									],
									"text": "bang      int      float     any other message calls the method it names",
									"numinlets": 1,
									"numoutlets": 0,
									"linecount": 1,
									"id": "obj-10"
								}
							},
							{
								"box": {
									"maxclass": "newobj",
									"patching_rect": [
										20,
										140,
										180.0,
										22.0
									],
									"text": "pktpy_ext simple.py",
									"numinlets": 1,
									"numoutlets": 2,
									"outlettype": [
										"",
										""
									],
									"id": "obj-11"
								}
							},
							{
								"box": {
									"maxclass": "number",
									"patching_rect": [
										20,
										190,
										50.0,
										22.0
									],
									"numinlets": 1,
									"numoutlets": 2,
									"outlettype": [
										"",
										"bang"
									],
									"parameter_enable": 0,
									"id": "obj-12"
								}
							},
							{
								"box": {
									"maxclass": "flonum",
									"patching_rect": [
										150,
										190,
										50.0,
										22.0
									],
									"numinlets": 1,
									"numoutlets": 2,
									"outlettype": [
										"",
										"bang"
									],
									"parameter_enable": 0,
									"id": "obj-13"
								}
							},
							{
								"box": {
									"maxclass": "comment",
									"patching_rect": [
										20,
										214,
										120,
										20.0
									],
									"text": "self._outlets[0]",
									"numinlets": 1,
									"numoutlets": 0,
									"linecount": 1,
									"id": "obj-14"
								}
							},
							{
								"box": {
									"maxclass": "comment",
									"patching_rect": [
										150,
										214,
										120,
										20.0
									],
									"text": "self._outlets[1]",
									"numinlets": 1,
									"numoutlets": 0,
									"linecount": 1,
									"id": "obj-15"
								}
							},
							{
								"box": {
									"maxclass": "comment",
									"patching_rect": [
										330,
										130,
										330,
										202.0
									],
									"text": "simple.py (abridged)\n\nimport api\n\n@api.external\nclass Simple:\n    def __init__(self):\n        self.inlets = 1\n        self.outlets = 2\n    def int(self, n):\n        self._outlets[0].int(n)\n    def float(self, f):\n        self._outlets[1].float(f)\n    def set_value(self, n): ...",
									"numinlets": 1,
									"numoutlets": 0,
									"linecount": 14,
									"id": "obj-16"
								}
							},
							{
								"box": {
									"maxclass": "comment",
									"patching_rect": [
										20,
										360,
										660,
										132.0
									],
									"text": "- One class per script, marked @api.external or named External. self.inlets and self.outlets default to 1.\n- bang, int, float and list call bang(), int(n), float(f) and list(*items). A missing method is ignored.\n- self._outlets[i].int(n), .float(f), .bang(), .list(values) and .anything(selector, *args) send out outlet i.\n- reload runs the script again. Inlets and outlets change only if their counts change,\n  so the others keep their patch cords. A script that fails to load leaves the object as it was.\n- load swaps in another script: counter.py has 1 outlet, simple.py has 2.\n- Double-click to edit the script. Closing the editor saves the file and reloads it.\n- self.inlet is the inlet a message came in on (0 is the left). scale.py uses its right inlet to set the factor.\n- Each object has its own global names. Objects with the same @namespace (or @ns) share them, but not with pktpy.",
									"numinlets": 1,
									"numoutlets": 0,
									"linecount": 9,
									"id": "obj-17"
								}
							},
							{
								"box": {
									"maxclass": "comment",
									"patching_rect": [
										20,
										250,
										300,
										20.0
									],
									"text": "self.inlet: the right inlet of scale.py sets the factor",
									"numinlets": 1,
									"numoutlets": 0,
									"linecount": 1,
									"id": "obj-18"
								}
							},
							{
								"box": {
									"maxclass": "flonum",
									"patching_rect": [
										20,
										272,
										50.0,
										22.0
									],
									"numinlets": 1,
									"numoutlets": 2,
									"outlettype": [
										"",
										"bang"
									],
									"parameter_enable": 0,
									"format": 6,
									"id": "obj-19"
								}
							},
							{
								"box": {
									"maxclass": "flonum",
									"patching_rect": [
										130,
										272,
										50.0,
										22.0
									],
									"numinlets": 1,
									"numoutlets": 2,
									"outlettype": [
										"",
										"bang"
									],
									"parameter_enable": 0,
									"format": 6,
									"id": "obj-20"
								}
							},
							{
								"box": {
									"maxclass": "newobj",
									"patching_rect": [
										20,
										302,
										130.0,
										22.0
									],
									"text": "pktpy_ext scale.py",
									"numinlets": 2,
									"numoutlets": 1,
									"outlettype": [
										""
									],
									"id": "obj-21"
								}
							},
							{
								"box": {
									"maxclass": "flonum",
									"patching_rect": [
										20,
										330,
										50.0,
										22.0
									],
									"numinlets": 1,
									"numoutlets": 2,
									"outlettype": [
										"",
										"bang"
									],
									"parameter_enable": 0,
									"format": 6,
									"id": "obj-22"
								}
							}
						],
						"lines": [
							{
								"patchline": {
									"source": [
										"obj-3",
										0
									],
									"destination": [
										"obj-11",
										0
									]
								}
							},
							{
								"patchline": {
									"source": [
										"obj-4",
										0
									],
									"destination": [
										"obj-11",
										0
									]
								}
							},
							{
								"patchline": {
									"source": [
										"obj-5",
										0
									],
									"destination": [
										"obj-11",
										0
									]
								}
							},
							{
								"patchline": {
									"source": [
										"obj-6",
										0
									],
									"destination": [
										"obj-11",
										0
									]
								}
							},
							{
								"patchline": {
									"source": [
										"obj-7",
										0
									],
									"destination": [
										"obj-11",
										0
									]
								}
							},
							{
								"patchline": {
									"source": [
										"obj-8",
										0
									],
									"destination": [
										"obj-11",
										0
									]
								}
							},
							{
								"patchline": {
									"source": [
										"obj-9",
										0
									],
									"destination": [
										"obj-11",
										0
									]
								}
							},
							{
								"patchline": {
									"source": [
										"obj-11",
										0
									],
									"destination": [
										"obj-12",
										0
									]
								}
							},
							{
								"patchline": {
									"source": [
										"obj-11",
										1
									],
									"destination": [
										"obj-13",
										0
									]
								}
							},
							{
								"patchline": {
									"source": [
										"obj-19",
										0
									],
									"destination": [
										"obj-21",
										0
									]
								}
							},
							{
								"patchline": {
									"source": [
										"obj-20",
										0
									],
									"destination": [
										"obj-21",
										1
									]
								}
							},
							{
								"patchline": {
									"source": [
										"obj-21",
										0
									],
									"destination": [
										"obj-22",
										0
									]
								}
							}
						]
					}
				}
			},
			{
				"box": {
					"id": "obj-2",
					"maxclass": "newobj",
					"numinlets": 0,
					"numoutlets": 0,
					"patching_rect": [
						100.0,
						20.0,
						60.0,
						22.0
					],
					"text": "p timing",
					"patcher": {
						"fileversion": 1,
						"appversion": {
							"major": 9,
							"minor": 2,
							"revision": 1,
							"architecture": "x64",
							"modernui": 1
						},
						"classnamespace": "box",
						"rect": [
							0.0,
							26.0,
							720.0,
							520.0
						],
						"gridsize": [
							15.0,
							15.0
						],
						"showontab": 1,
						"boxes": [
							{
								"box": {
									"id": "obj-1",
									"maxclass": "comment",
									"numinlets": 1,
									"numoutlets": 0,
									"patching_rect": [
										20.0,
										8.0,
										520.0,
										20.0
									],
									"text": "Play notes on time",
									"fontface": 1
								}
							},
							{
								"box": {
									"id": "obj-2",
									"maxclass": "comment",
									"numinlets": 1,
									"numoutlets": 0,
									"patching_rect": [
										20.0,
										30.0,
										660.0,
										20.0
									],
									"text": "Turn on Options > Overdrive. Without it, anything that blocks Max also delays the notes."
								}
							},
							{
								"box": {
									"id": "obj-3",
									"maxclass": "comment",
									"numinlets": 1,
									"numoutlets": 0,
									"patching_rect": [
										20.0,
										64.0,
										320.0,
										20.0
									],
									"text": "sequencer.py: the notes are known in advance",
									"fontface": 1
								}
							},
							{
								"box": {
									"id": "obj-4",
									"maxclass": "toggle",
									"numinlets": 1,
									"numoutlets": 1,
									"patching_rect": [
										20.0,
										88.0,
										24.0,
										24.0
									],
									"outlettype": [
										"int"
									],
									"parameter_enable": 0
								}
							},
							{
								"box": {
									"id": "obj-5",
									"maxclass": "comment",
									"numinlets": 1,
									"numoutlets": 0,
									"patching_rect": [
										48.0,
										90.0,
										90.0,
										20.0
									],
									"text": "start / stop"
								}
							},
							{
								"box": {
									"id": "obj-6",
									"maxclass": "number",
									"numinlets": 1,
									"numoutlets": 2,
									"patching_rect": [
										150.0,
										89.0,
										50.0,
										22.0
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
									"id": "obj-7",
									"maxclass": "comment",
									"numinlets": 1,
									"numoutlets": 0,
									"patching_rect": [
										204.0,
										90.0,
										120.0,
										20.0
									],
									"text": "beats per minute"
								}
							},
							{
								"box": {
									"id": "obj-8",
									"maxclass": "message",
									"numinlets": 2,
									"numoutlets": 1,
									"patching_rect": [
										150.0,
										118.0,
										70.0,
										22.0
									],
									"outlettype": [
										""
									],
									"text": "tempo $1"
								}
							},
							{
								"box": {
									"id": "obj-9",
									"maxclass": "newobj",
									"numinlets": 1,
									"numoutlets": 1,
									"patching_rect": [
										20.0,
										152.0,
										170.0,
										22.0
									],
									"outlettype": [
										""
									],
									"text": "pktpy_ext sequencer.py"
								}
							},
							{
								"box": {
									"id": "obj-10",
									"maxclass": "newobj",
									"numinlets": 3,
									"numoutlets": 2,
									"patching_rect": [
										20.0,
										186.0,
										120.0,
										22.0
									],
									"outlettype": [
										"float",
										"float"
									],
									"text": "makenote 100 100"
								}
							},
							{
								"box": {
									"id": "obj-11",
									"maxclass": "newobj",
									"numinlets": 3,
									"numoutlets": 0,
									"patching_rect": [
										20.0,
										220.0,
										60.0,
										22.0
									],
									"text": "noteout"
								}
							},
							{
								"box": {
									"id": "obj-12",
									"maxclass": "comment",
									"numinlets": 1,
									"numoutlets": 0,
									"patching_rect": [
										360.0,
										64.0,
										230.0,
										20.0
									],
									"text": "arpeggiator.py: answers what you play",
									"fontface": 1
								}
							},
							{
								"box": {
									"id": "obj-13",
									"maxclass": "message",
									"numinlets": 2,
									"numoutlets": 1,
									"patching_rect": [
										360.0,
										89.0,
										170.0,
										22.0
									],
									"outlettype": [
										""
									],
									"text": "60 100, 64 100, 67 100"
								}
							},
							{
								"box": {
									"id": "obj-14",
									"maxclass": "message",
									"numinlets": 2,
									"numoutlets": 1,
									"patching_rect": [
										540.0,
										89.0,
										50.0,
										22.0
									],
									"outlettype": [
										""
									],
									"text": "64 0"
								}
							},
							{
								"box": {
									"id": "obj-15",
									"maxclass": "message",
									"numinlets": 2,
									"numoutlets": 1,
									"patching_rect": [
										360.0,
										118.0,
										75.0,
										22.0
									],
									"outlettype": [
										""
									],
									"text": "octaves 2"
								}
							},
							{
								"box": {
									"id": "obj-16",
									"maxclass": "message",
									"numinlets": 2,
									"numoutlets": 1,
									"patching_rect": [
										445.0,
										118.0,
										75.0,
										22.0
									],
									"outlettype": [
										""
									],
									"text": "octaves 1"
								}
							},
							{
								"box": {
									"id": "obj-17",
									"maxclass": "message",
									"numinlets": 2,
									"numoutlets": 1,
									"patching_rect": [
										540.0,
										118.0,
										45.0,
										22.0
									],
									"outlettype": [
										""
									],
									"text": "clear"
								}
							},
							{
								"box": {
									"id": "obj-18",
									"maxclass": "toggle",
									"numinlets": 1,
									"numoutlets": 1,
									"patching_rect": [
										600.0,
										64.0,
										24.0,
										24.0
									],
									"outlettype": [
										"int"
									],
									"parameter_enable": 0
								}
							},
							{
								"box": {
									"id": "obj-19",
									"maxclass": "comment",
									"numinlets": 1,
									"numoutlets": 0,
									"patching_rect": [
										628.0,
										66.0,
										50.0,
										20.0
									],
									"text": "step"
								}
							},
							{
								"box": {
									"id": "obj-20",
									"maxclass": "newobj",
									"numinlets": 2,
									"numoutlets": 1,
									"patching_rect": [
										600.0,
										118.0,
										75.0,
										22.0
									],
									"outlettype": [
										"bang"
									],
									"text": "metro 125"
								}
							},
							{
								"box": {
									"id": "obj-21",
									"maxclass": "newobj",
									"numinlets": 1,
									"numoutlets": 1,
									"patching_rect": [
										360.0,
										152.0,
										280.0,
										22.0
									],
									"outlettype": [
										""
									],
									"text": "pktpy_ext arpeggiator.py @thread scheduler"
								}
							},
							{
								"box": {
									"id": "obj-22",
									"maxclass": "newobj",
									"numinlets": 3,
									"numoutlets": 2,
									"patching_rect": [
										360.0,
										186.0,
										120.0,
										22.0
									],
									"outlettype": [
										"float",
										"float"
									],
									"text": "makenote 100 100"
								}
							},
							{
								"box": {
									"id": "obj-23",
									"maxclass": "newobj",
									"numinlets": 3,
									"numoutlets": 0,
									"patching_rect": [
										360.0,
										220.0,
										60.0,
										22.0
									],
									"text": "noteout"
								}
							},
							{
								"box": {
									"id": "obj-24",
									"maxclass": "comment",
									"numinlets": 1,
									"numoutlets": 0,
									"patching_rect": [
										20.0,
										270.0,
										660.0,
										130.0
									],
									"text": "- sequencer.py works out notes 100 ms ahead, and api.schedule sends them on time. No Python runs then. A tempo change is heard after the notes already scheduled.\n- arpeggiator.py plays one note per bang, so a new note is heard at the next bang. @thread scheduler runs the script on Max's scheduler thread, so a busy main thread does not delay it.\n- Use [metro 16n] to follow Max's transport. For MIDI input, connect [notein] through [pack 0 0].\n- @thread is fixed when the object is created. Scripts on the scheduler thread share no Python objects with others, and calls such as api.Patcher methods raise there.",
									"linecount": 8
								}
							}
						],
						"lines": [
							{
								"patchline": {
									"source": [
										"obj-4",
										0
									],
									"destination": [
										"obj-9",
										0
									]
								}
							},
							{
								"patchline": {
									"source": [
										"obj-6",
										0
									],
									"destination": [
										"obj-8",
										0
									]
								}
							},
							{
								"patchline": {
									"source": [
										"obj-8",
										0
									],
									"destination": [
										"obj-9",
										0
									]
								}
							},
							{
								"patchline": {
									"source": [
										"obj-9",
										0
									],
									"destination": [
										"obj-10",
										0
									]
								}
							},
							{
								"patchline": {
									"source": [
										"obj-10",
										0
									],
									"destination": [
										"obj-11",
										0
									]
								}
							},
							{
								"patchline": {
									"source": [
										"obj-10",
										1
									],
									"destination": [
										"obj-11",
										1
									]
								}
							},
							{
								"patchline": {
									"source": [
										"obj-13",
										0
									],
									"destination": [
										"obj-21",
										0
									]
								}
							},
							{
								"patchline": {
									"source": [
										"obj-14",
										0
									],
									"destination": [
										"obj-21",
										0
									]
								}
							},
							{
								"patchline": {
									"source": [
										"obj-15",
										0
									],
									"destination": [
										"obj-21",
										0
									]
								}
							},
							{
								"patchline": {
									"source": [
										"obj-16",
										0
									],
									"destination": [
										"obj-21",
										0
									]
								}
							},
							{
								"patchline": {
									"source": [
										"obj-17",
										0
									],
									"destination": [
										"obj-21",
										0
									]
								}
							},
							{
								"patchline": {
									"source": [
										"obj-18",
										0
									],
									"destination": [
										"obj-20",
										0
									]
								}
							},
							{
								"patchline": {
									"source": [
										"obj-20",
										0
									],
									"destination": [
										"obj-21",
										0
									]
								}
							},
							{
								"patchline": {
									"source": [
										"obj-21",
										0
									],
									"destination": [
										"obj-22",
										0
									]
								}
							},
							{
								"patchline": {
									"source": [
										"obj-22",
										0
									],
									"destination": [
										"obj-23",
										0
									]
								}
							},
							{
								"patchline": {
									"source": [
										"obj-22",
										1
									],
									"destination": [
										"obj-23",
										1
									]
								}
							}
						]
					}
				}
			},
			{
				"box": {
					"id": "obj-3",
					"maxclass": "newobj",
					"numinlets": 0,
					"numoutlets": 0,
					"patching_rect": [
						180.0,
						20.0,
						75.0,
						22.0
					],
					"text": "p euclidean",
					"patcher": {
						"fileversion": 1,
						"appversion": {
							"major": 9,
							"minor": 2,
							"revision": 1,
							"architecture": "x64",
							"modernui": 1
						},
						"classnamespace": "box",
						"rect": [
							0.0,
							26.0,
							720.0,
							520.0
						],
						"gridsize": [
							15.0,
							15.0
						],
						"showontab": 1,
						"boxes": [
							{
								"box": {
									"id": "obj-1",
									"maxclass": "comment",
									"numinlets": 1,
									"numoutlets": 0,
									"patching_rect": [
										20.0,
										8.0,
										520.0,
										20.0
									],
									"text": "Euclidean rhythm in Python and in Max",
									"fontface": 1
								}
							},
							{
								"box": {
									"id": "obj-2",
									"maxclass": "comment",
									"numinlets": 1,
									"numoutlets": 0,
									"patching_rect": [
										20.0,
										30.0,
										660.0,
										20.0
									],
									"text": "Both play the same steps from one metro. Turn on Options > Overdrive."
								}
							},
							{
								"box": {
									"id": "obj-3",
									"maxclass": "toggle",
									"numinlets": 1,
									"numoutlets": 1,
									"patching_rect": [
										20.0,
										60.0,
										24.0,
										24.0
									],
									"outlettype": [
										"int"
									],
									"parameter_enable": 0
								}
							},
							{
								"box": {
									"id": "obj-4",
									"maxclass": "comment",
									"numinlets": 1,
									"numoutlets": 0,
									"patching_rect": [
										48.0,
										62.0,
										90.0,
										20.0
									],
									"text": "start / stop"
								}
							},
							{
								"box": {
									"id": "obj-5",
									"maxclass": "newobj",
									"numinlets": 2,
									"numoutlets": 1,
									"patching_rect": [
										20.0,
										92.0,
										75.0,
										22.0
									],
									"outlettype": [
										"bang"
									],
									"text": "metro 125"
								}
							},
							{
								"box": {
									"id": "obj-6",
									"maxclass": "button",
									"numinlets": 1,
									"numoutlets": 1,
									"patching_rect": [
										150.0,
										60.0,
										24.0,
										24.0
									],
									"outlettype": [
										"bang"
									],
									"parameter_enable": 0
								}
							},
							{
								"box": {
									"id": "obj-7",
									"maxclass": "comment",
									"numinlets": 1,
									"numoutlets": 0,
									"patching_rect": [
										178.0,
										62.0,
										80.0,
										20.0
									],
									"text": "first step"
								}
							},
							{
								"box": {
									"id": "obj-8",
									"maxclass": "message",
									"numinlets": 2,
									"numoutlets": 1,
									"patching_rect": [
										150.0,
										92.0,
										45.0,
										22.0
									],
									"outlettype": [
										""
									],
									"text": "reset"
								}
							},
							{
								"box": {
									"id": "obj-9",
									"maxclass": "message",
									"numinlets": 2,
									"numoutlets": 1,
									"patching_rect": [
										205.0,
										92.0,
										45.0,
										22.0
									],
									"outlettype": [
										""
									],
									"text": "set 0"
								}
							},
							{
								"box": {
									"id": "obj-10",
									"maxclass": "newobj",
									"numinlets": 1,
									"numoutlets": 1,
									"patching_rect": [
										300.0,
										60.0,
										75.0,
										22.0
									],
									"outlettype": [
										""
									],
									"text": "loadmess 3"
								}
							},
							{
								"box": {
									"id": "obj-11",
									"maxclass": "newobj",
									"numinlets": 1,
									"numoutlets": 1,
									"patching_rect": [
										400.0,
										60.0,
										75.0,
										22.0
									],
									"outlettype": [
										""
									],
									"text": "loadmess 8"
								}
							},
							{
								"box": {
									"id": "obj-12",
									"maxclass": "number",
									"numinlets": 1,
									"numoutlets": 2,
									"patching_rect": [
										300.0,
										92.0,
										50.0,
										22.0
									],
									"outlettype": [
										"",
										"bang"
									],
									"parameter_enable": 0,
									"minimum": 0
								}
							},
							{
								"box": {
									"id": "obj-13",
									"maxclass": "comment",
									"numinlets": 1,
									"numoutlets": 0,
									"patching_rect": [
										354.0,
										94.0,
										40.0,
										20.0
									],
									"text": "hits"
								}
							},
							{
								"box": {
									"id": "obj-14",
									"maxclass": "number",
									"numinlets": 1,
									"numoutlets": 2,
									"patching_rect": [
										400.0,
										92.0,
										50.0,
										22.0
									],
									"outlettype": [
										"",
										"bang"
									],
									"parameter_enable": 0,
									"minimum": 1
								}
							},
							{
								"box": {
									"id": "obj-15",
									"maxclass": "comment",
									"numinlets": 1,
									"numoutlets": 0,
									"patching_rect": [
										454.0,
										94.0,
										50.0,
										20.0
									],
									"text": "steps"
								}
							},
							{
								"box": {
									"id": "obj-16",
									"maxclass": "newobj",
									"numinlets": 3,
									"numoutlets": 1,
									"patching_rect": [
										20.0,
										130.0,
										100.0,
										22.0
									],
									"outlettype": [
										""
									],
									"text": "pak pattern 3 8"
								}
							},
							{
								"box": {
									"id": "obj-17",
									"maxclass": "comment",
									"numinlets": 1,
									"numoutlets": 0,
									"patching_rect": [
										20.0,
										164.0,
										120.0,
										20.0
									],
									"text": "Python",
									"fontface": 1
								}
							},
							{
								"box": {
									"id": "obj-18",
									"maxclass": "comment",
									"numinlets": 1,
									"numoutlets": 0,
									"patching_rect": [
										400.0,
										164.0,
										120.0,
										20.0
									],
									"text": "Max",
									"fontface": 1
								}
							},
							{
								"box": {
									"id": "obj-19",
									"maxclass": "newobj",
									"numinlets": 1,
									"numoutlets": 1,
									"patching_rect": [
										20.0,
										188.0,
										280.0,
										22.0
									],
									"outlettype": [
										""
									],
									"text": "pktpy_ext euclidean.py @thread scheduler"
								}
							},
							{
								"box": {
									"id": "obj-20",
									"maxclass": "newobj",
									"numinlets": 5,
									"numoutlets": 4,
									"patching_rect": [
										400.0,
										188.0,
										60.0,
										22.0
									],
									"outlettype": [
										"int",
										"",
										"",
										"int"
									],
									"text": "counter"
								}
							},
							{
								"box": {
									"id": "obj-21",
									"maxclass": "newobj",
									"numinlets": 3,
									"numoutlets": 1,
									"patching_rect": [
										400.0,
										218.0,
										170.0,
										22.0
									],
									"outlettype": [
										""
									],
									"text": "expr ($i1 * $i2) % $i3 < $i2"
								}
							},
							{
								"box": {
									"id": "obj-22",
									"maxclass": "newobj",
									"numinlets": 2,
									"numoutlets": 2,
									"patching_rect": [
										400.0,
										248.0,
										40.0,
										22.0
									],
									"outlettype": [
										"bang",
										""
									],
									"text": "sel 1"
								}
							},
							{
								"box": {
									"id": "obj-23",
									"maxclass": "button",
									"numinlets": 1,
									"numoutlets": 1,
									"patching_rect": [
										20.0,
										282.0,
										24.0,
										24.0
									],
									"outlettype": [
										"bang"
									],
									"parameter_enable": 0
								}
							},
							{
								"box": {
									"id": "obj-24",
									"maxclass": "message",
									"numinlets": 2,
									"numoutlets": 1,
									"patching_rect": [
										60.0,
										283.0,
										55.0,
										22.0
									],
									"outlettype": [
										""
									],
									"text": "76 100"
								}
							},
							{
								"box": {
									"id": "obj-25",
									"maxclass": "newobj",
									"numinlets": 3,
									"numoutlets": 2,
									"patching_rect": [
										20.0,
										316.0,
										110.0,
										22.0
									],
									"outlettype": [
										"float",
										"float"
									],
									"text": "makenote 100 50"
								}
							},
							{
								"box": {
									"id": "obj-26",
									"maxclass": "newobj",
									"numinlets": 3,
									"numoutlets": 0,
									"patching_rect": [
										20.0,
										346.0,
										75.0,
										22.0
									],
									"text": "noteout 10"
								}
							},
							{
								"box": {
									"id": "obj-27",
									"maxclass": "button",
									"numinlets": 1,
									"numoutlets": 1,
									"patching_rect": [
										400.0,
										282.0,
										24.0,
										24.0
									],
									"outlettype": [
										"bang"
									],
									"parameter_enable": 0
								}
							},
							{
								"box": {
									"id": "obj-28",
									"maxclass": "message",
									"numinlets": 2,
									"numoutlets": 1,
									"patching_rect": [
										440.0,
										283.0,
										55.0,
										22.0
									],
									"outlettype": [
										""
									],
									"text": "77 100"
								}
							},
							{
								"box": {
									"id": "obj-29",
									"maxclass": "newobj",
									"numinlets": 3,
									"numoutlets": 2,
									"patching_rect": [
										400.0,
										316.0,
										110.0,
										22.0
									],
									"outlettype": [
										"float",
										"float"
									],
									"text": "makenote 100 50"
								}
							},
							{
								"box": {
									"id": "obj-30",
									"maxclass": "newobj",
									"numinlets": 3,
									"numoutlets": 0,
									"patching_rect": [
										400.0,
										346.0,
										75.0,
										22.0
									],
									"text": "noteout 10"
								}
							},
							{
								"box": {
									"id": "obj-31",
									"maxclass": "comment",
									"numinlets": 1,
									"numoutlets": 0,
									"patching_rect": [
										20.0,
										384.0,
										660.0,
										90.0
									],
									"text": "- [expr] and euclidean.py use the same formula: step i is a hit if (i * hits) % steps < hits.\n- With Overdrive on, both stay in time while the main thread is busy. Without @thread scheduler, the Python version waits for it.\n- For a rhythm this simple, the Max version is enough. Use Python when the logic grows beyond a few objects.",
									"linecount": 5
								}
							}
						],
						"lines": [
							{
								"patchline": {
									"source": [
										"obj-3",
										0
									],
									"destination": [
										"obj-5",
										0
									]
								}
							},
							{
								"patchline": {
									"source": [
										"obj-5",
										0
									],
									"destination": [
										"obj-19",
										0
									]
								}
							},
							{
								"patchline": {
									"source": [
										"obj-5",
										0
									],
									"destination": [
										"obj-20",
										0
									]
								}
							},
							{
								"patchline": {
									"source": [
										"obj-6",
										0
									],
									"destination": [
										"obj-8",
										0
									]
								}
							},
							{
								"patchline": {
									"source": [
										"obj-6",
										0
									],
									"destination": [
										"obj-9",
										0
									]
								}
							},
							{
								"patchline": {
									"source": [
										"obj-8",
										0
									],
									"destination": [
										"obj-19",
										0
									]
								}
							},
							{
								"patchline": {
									"source": [
										"obj-9",
										0
									],
									"destination": [
										"obj-20",
										0
									]
								}
							},
							{
								"patchline": {
									"source": [
										"obj-10",
										0
									],
									"destination": [
										"obj-12",
										0
									]
								}
							},
							{
								"patchline": {
									"source": [
										"obj-11",
										0
									],
									"destination": [
										"obj-14",
										0
									]
								}
							},
							{
								"patchline": {
									"source": [
										"obj-12",
										0
									],
									"destination": [
										"obj-16",
										1
									]
								}
							},
							{
								"patchline": {
									"source": [
										"obj-14",
										0
									],
									"destination": [
										"obj-16",
										2
									]
								}
							},
							{
								"patchline": {
									"source": [
										"obj-16",
										0
									],
									"destination": [
										"obj-19",
										0
									]
								}
							},
							{
								"patchline": {
									"source": [
										"obj-12",
										0
									],
									"destination": [
										"obj-21",
										1
									]
								}
							},
							{
								"patchline": {
									"source": [
										"obj-14",
										0
									],
									"destination": [
										"obj-21",
										2
									]
								}
							},
							{
								"patchline": {
									"source": [
										"obj-20",
										0
									],
									"destination": [
										"obj-21",
										0
									]
								}
							},
							{
								"patchline": {
									"source": [
										"obj-21",
										0
									],
									"destination": [
										"obj-22",
										0
									]
								}
							},
							{
								"patchline": {
									"source": [
										"obj-19",
										0
									],
									"destination": [
										"obj-23",
										0
									]
								}
							},
							{
								"patchline": {
									"source": [
										"obj-22",
										0
									],
									"destination": [
										"obj-27",
										0
									]
								}
							},
							{
								"patchline": {
									"source": [
										"obj-23",
										0
									],
									"destination": [
										"obj-24",
										0
									]
								}
							},
							{
								"patchline": {
									"source": [
										"obj-27",
										0
									],
									"destination": [
										"obj-28",
										0
									]
								}
							},
							{
								"patchline": {
									"source": [
										"obj-24",
										0
									],
									"destination": [
										"obj-25",
										0
									]
								}
							},
							{
								"patchline": {
									"source": [
										"obj-28",
										0
									],
									"destination": [
										"obj-29",
										0
									]
								}
							},
							{
								"patchline": {
									"source": [
										"obj-25",
										0
									],
									"destination": [
										"obj-26",
										0
									]
								}
							},
							{
								"patchline": {
									"source": [
										"obj-25",
										1
									],
									"destination": [
										"obj-26",
										1
									]
								}
							},
							{
								"patchline": {
									"source": [
										"obj-29",
										0
									],
									"destination": [
										"obj-30",
										0
									]
								}
							},
							{
								"patchline": {
									"source": [
										"obj-29",
										1
									],
									"destination": [
										"obj-30",
										1
									]
								}
							}
						]
					}
				}
			}
		],
		"lines": [],
		"dependency_cache": [
			{
				"name": "pktpy_ext.mxo",
				"type": "iLaX"
			}
		],
		"autosave": 0,
		"showrootpatcherontab": 0,
		"showontab": 0
	}
}
