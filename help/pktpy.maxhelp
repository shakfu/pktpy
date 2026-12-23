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
			540.0
		],
		"gridsize": [
			15.0,
			15.0
		],
		"boxes": [
			{
				"box": {
					"maxclass": "comment",
					"patching_rect": [
						10,
						10,
						300,
						36.0
					],
					"text": "pktpy",
					"numinlets": 1,
					"numoutlets": 0,
					"linecount": 1,
					"fontface": 1,
					"fontsize": 24.0,
					"id": "obj-1"
				}
			},
			{
				"box": {
					"maxclass": "comment",
					"patching_rect": [
						10,
						46,
						600,
						20.0
					],
					"text": "Run Python in Max with pocketpy, a small Python 3 interpreter",
					"numinlets": 1,
					"numoutlets": 0,
					"linecount": 1,
					"id": "obj-2"
				}
			},
			{
				"box": {
					"maxclass": "newobj",
					"patching_rect": [
						10.0,
						100.0,
						80.0,
						22.0
					],
					"text": "p basic",
					"numinlets": 0,
					"numoutlets": 0,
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
							514.0
						],
						"gridsize": [
							15.0,
							15.0
						],
						"boxes": [
							{
								"box": {
									"maxclass": "comment",
									"patching_rect": [
										10,
										10,
										300,
										36.0
									],
									"text": "pktpy",
									"numinlets": 1,
									"numoutlets": 0,
									"linecount": 1,
									"fontface": 1,
									"fontsize": 24.0,
									"id": "obj-1"
								}
							},
							{
								"box": {
									"maxclass": "comment",
									"patching_rect": [
										10,
										46,
										600,
										20.0
									],
									"text": "Run Python in Max with pocketpy, a small Python 3 interpreter",
									"numinlets": 1,
									"numoutlets": 0,
									"linecount": 1,
									"id": "obj-2"
								}
							},
							{
								"box": {
									"maxclass": "newobj",
									"patching_rect": [
										20,
										330,
										60.0,
										22.0
									],
									"text": "pktpy",
									"numinlets": 1,
									"numoutlets": 3,
									"outlettype": [
										"",
										"bang",
										"bang"
									],
									"id": "obj-3"
								}
							},
							{
								"box": {
									"maxclass": "newobj",
									"patching_rect": [
										20,
										370,
										74.0,
										22.0
									],
									"text": "prepend set",
									"numinlets": 1,
									"numoutlets": 1,
									"outlettype": [
										""
									],
									"id": "obj-4"
								}
							},
							{
								"box": {
									"maxclass": "message",
									"patching_rect": [
										20,
										400,
										260.0,
										22.0
									],
									"text": "",
									"numinlets": 2,
									"numoutlets": 1,
									"outlettype": [
										""
									],
									"id": "obj-5"
								}
							},
							{
								"box": {
									"maxclass": "button",
									"patching_rect": [
										120,
										370,
										24.0,
										24.0
									],
									"numinlets": 1,
									"numoutlets": 1,
									"outlettype": [
										"bang"
									],
									"parameter_enable": 0,
									"id": "obj-6"
								}
							},
							{
								"box": {
									"maxclass": "button",
									"patching_rect": [
										200,
										370,
										24.0,
										24.0
									],
									"numinlets": 1,
									"numoutlets": 1,
									"outlettype": [
										"bang"
									],
									"parameter_enable": 0,
									"id": "obj-7"
								}
							},
							{
								"box": {
									"maxclass": "comment",
									"patching_rect": [
										146,
										372,
										50,
										20.0
									],
									"text": "error",
									"numinlets": 1,
									"numoutlets": 0,
									"linecount": 1,
									"id": "obj-8"
								}
							},
							{
								"box": {
									"maxclass": "comment",
									"patching_rect": [
										226,
										372,
										60,
										20.0
									],
									"text": "success",
									"numinlets": 1,
									"numoutlets": 0,
									"linecount": 1,
									"id": "obj-9"
								}
							},
							{
								"box": {
									"maxclass": "message",
									"patching_rect": [
										20,
										86,
										121.6,
										22.0
									],
									"text": "exec \"x = 6 * 7\"",
									"numinlets": 2,
									"numoutlets": 1,
									"outlettype": [
										""
									],
									"id": "obj-10"
								}
							},
							{
								"box": {
									"maxclass": "comment",
									"patching_rect": [
										280,
										86,
										420.0,
										20.0
									],
									"text": "exec runs statements; only a bang comes out",
									"numinlets": 1,
									"numoutlets": 0,
									"linecount": 1,
									"id": "obj-11"
								}
							},
							{
								"box": {
									"maxclass": "message",
									"patching_rect": [
										20,
										116,
										55.599999999999994,
										22.0
									],
									"text": "eval x",
									"numinlets": 2,
									"numoutlets": 1,
									"outlettype": [
										""
									],
									"id": "obj-12"
								}
							},
							{
								"box": {
									"maxclass": "comment",
									"patching_rect": [
										280,
										116,
										420.0,
										20.0
									],
									"text": "eval evaluates an expression; its value comes out the left outlet",
									"numinlets": 1,
									"numoutlets": 0,
									"linecount": 1,
									"id": "obj-13"
								}
							},
							{
								"box": {
									"maxclass": "message",
									"patching_rect": [
										20,
										146,
										95.19999999999999,
										22.0
									],
									"text": "eval \"x / 4\"",
									"numinlets": 2,
									"numoutlets": 1,
									"outlettype": [
										""
									],
									"id": "obj-14"
								}
							},
							{
								"box": {
									"maxclass": "comment",
									"patching_rect": [
										280,
										146,
										420.0,
										20.0
									],
									"text": "quote code that has spaces or commas",
									"numinlets": 1,
									"numoutlets": 0,
									"linecount": 1,
									"id": "obj-15"
								}
							},
							{
								"box": {
									"maxclass": "message",
									"patching_rect": [
										20,
										176,
										88.6,
										22.0
									],
									"text": "import math",
									"numinlets": 2,
									"numoutlets": 1,
									"outlettype": [
										""
									],
									"id": "obj-16"
								}
							},
							{
								"box": {
									"maxclass": "comment",
									"patching_rect": [
										280,
										176,
										420.0,
										20.0
									],
									"text": "import a module into __main__",
									"numinlets": 1,
									"numoutlets": 0,
									"linecount": 1,
									"id": "obj-17"
								}
							},
							{
								"box": {
									"maxclass": "message",
									"patching_rect": [
										20,
										206,
										141.39999999999998,
										22.0
									],
									"text": "eval \"math.sqrt(2)\"",
									"numinlets": 2,
									"numoutlets": 1,
									"outlettype": [
										""
									],
									"id": "obj-18"
								}
							},
							{
								"box": {
									"maxclass": "message",
									"patching_rect": [
										20,
										236,
										207.39999999999998,
										22.0
									],
									"text": "exec \"y = [x, x + 1]\", eval y",
									"numinlets": 2,
									"numoutlets": 1,
									"outlettype": [
										""
									],
									"id": "obj-19"
								}
							},
							{
								"box": {
									"maxclass": "comment",
									"patching_rect": [
										280,
										236,
										420.0,
										20.0
									],
									"text": "a comma outside quotes sends two messages",
									"numinlets": 1,
									"numoutlets": 0,
									"linecount": 1,
									"id": "obj-20"
								}
							},
							{
								"box": {
									"maxclass": "message",
									"patching_rect": [
										20,
										266,
										95.19999999999999,
										22.0
									],
									"text": "exec \"1 / 0\"",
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
									"maxclass": "comment",
									"patching_rect": [
										280,
										266,
										420.0,
										20.0
									],
									"text": "an error: traceback in the Max console, middle outlet bangs",
									"numinlets": 1,
									"numoutlets": 0,
									"linecount": 1,
									"id": "obj-22"
								}
							},
							{
								"box": {
									"maxclass": "comment",
									"patching_rect": [
										330,
										330,
										370,
										62.0
									],
									"text": "Double-click pktpy to open a text editor;\nclosing the editor runs its code.\n\nAll pktpy objects share one Python __main__.",
									"numinlets": 1,
									"numoutlets": 0,
									"linecount": 4,
									"id": "obj-23"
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
										"obj-4",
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
										"obj-5",
										0
									]
								}
							},
							{
								"patchline": {
									"source": [
										"obj-3",
										1
									],
									"destination": [
										"obj-6",
										0
									]
								}
							},
							{
								"patchline": {
									"source": [
										"obj-3",
										2
									],
									"destination": [
										"obj-7",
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
										"obj-3",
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
										"obj-3",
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
										"obj-3",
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
										"obj-3",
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
										"obj-3",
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
										"obj-3",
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
										"obj-3",
										0
									]
								}
							}
						],
						"autosave": 0,
						"showontab": 1
					},
					"id": "obj-3"
				}
			},
			{
				"box": {
					"maxclass": "newobj",
					"patching_rect": [
						100.0,
						100.0,
						80.0,
						22.0
					],
					"text": "p values",
					"numinlets": 0,
					"numoutlets": 0,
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
							514.0
						],
						"gridsize": [
							15.0,
							15.0
						],
						"boxes": [
							{
								"box": {
									"maxclass": "comment",
									"patching_rect": [
										10,
										10,
										300,
										36.0
									],
									"text": "pktpy",
									"numinlets": 1,
									"numoutlets": 0,
									"linecount": 1,
									"fontface": 1,
									"fontsize": 24.0,
									"id": "obj-1"
								}
							},
							{
								"box": {
									"maxclass": "comment",
									"patching_rect": [
										10,
										46,
										600,
										20.0
									],
									"text": "Run Python in Max with pocketpy, a small Python 3 interpreter",
									"numinlets": 1,
									"numoutlets": 0,
									"linecount": 1,
									"id": "obj-2"
								}
							},
							{
								"box": {
									"maxclass": "comment",
									"patching_rect": [
										10,
										70,
										680,
										20.0
									],
									"text": "What eval sends out the left outlet, for each Python type:",
									"numinlets": 1,
									"numoutlets": 0,
									"linecount": 1,
									"id": "obj-3"
								}
							},
							{
								"box": {
									"maxclass": "newobj",
									"patching_rect": [
										20,
										360,
										60.0,
										22.0
									],
									"text": "pktpy",
									"numinlets": 1,
									"numoutlets": 3,
									"outlettype": [
										"",
										"bang",
										"bang"
									],
									"id": "obj-4"
								}
							},
							{
								"box": {
									"maxclass": "newobj",
									"patching_rect": [
										20,
										400,
										74.0,
										22.0
									],
									"text": "prepend set",
									"numinlets": 1,
									"numoutlets": 1,
									"outlettype": [
										""
									],
									"id": "obj-5"
								}
							},
							{
								"box": {
									"maxclass": "message",
									"patching_rect": [
										20,
										430,
										300.0,
										22.0
									],
									"text": "",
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
									"maxclass": "button",
									"patching_rect": [
										120,
										400,
										24.0,
										24.0
									],
									"numinlets": 1,
									"numoutlets": 1,
									"outlettype": [
										"bang"
									],
									"parameter_enable": 0,
									"id": "obj-7"
								}
							},
							{
								"box": {
									"maxclass": "button",
									"patching_rect": [
										200,
										400,
										24.0,
										24.0
									],
									"numinlets": 1,
									"numoutlets": 1,
									"outlettype": [
										"bang"
									],
									"parameter_enable": 0,
									"id": "obj-8"
								}
							},
							{
								"box": {
									"maxclass": "comment",
									"patching_rect": [
										146,
										402,
										50,
										20.0
									],
									"text": "error",
									"numinlets": 1,
									"numoutlets": 0,
									"linecount": 1,
									"id": "obj-9"
								}
							},
							{
								"box": {
									"maxclass": "comment",
									"patching_rect": [
										226,
										402,
										60,
										20.0
									],
									"text": "success",
									"numinlets": 1,
									"numoutlets": 0,
									"linecount": 1,
									"id": "obj-10"
								}
							},
							{
								"box": {
									"maxclass": "message",
									"patching_rect": [
										20,
										96,
										62.199999999999996,
										22.0
									],
									"text": "eval 42",
									"numinlets": 2,
									"numoutlets": 1,
									"outlettype": [
										""
									],
									"id": "obj-11"
								}
							},
							{
								"box": {
									"maxclass": "comment",
									"patching_rect": [
										230,
										96,
										470.0,
										20.0
									],
									"text": "int: 42",
									"numinlets": 1,
									"numoutlets": 0,
									"linecount": 1,
									"id": "obj-12"
								}
							},
							{
								"box": {
									"maxclass": "message",
									"patching_rect": [
										20,
										126,
										68.8,
										22.0
									],
									"text": "eval 2.5",
									"numinlets": 2,
									"numoutlets": 1,
									"outlettype": [
										""
									],
									"id": "obj-13"
								}
							},
							{
								"box": {
									"maxclass": "comment",
									"patching_rect": [
										230,
										126,
										470.0,
										20.0
									],
									"text": "float: 2.5",
									"numinlets": 1,
									"numoutlets": 0,
									"linecount": 1,
									"id": "obj-14"
								}
							},
							{
								"box": {
									"maxclass": "message",
									"patching_rect": [
										20,
										156,
										148.0,
										22.0
									],
									"text": "eval \"'hello world'\"",
									"numinlets": 2,
									"numoutlets": 1,
									"outlettype": [
										""
									],
									"id": "obj-15"
								}
							},
							{
								"box": {
									"maxclass": "comment",
									"patching_rect": [
										230,
										156,
										470.0,
										20.0
									],
									"text": "str: one symbol, hello world",
									"numinlets": 1,
									"numoutlets": 0,
									"linecount": 1,
									"id": "obj-16"
								}
							},
							{
								"box": {
									"maxclass": "message",
									"patching_rect": [
										20,
										186,
										75.4,
										22.0
									],
									"text": "eval True",
									"numinlets": 2,
									"numoutlets": 1,
									"outlettype": [
										""
									],
									"id": "obj-17"
								}
							},
							{
								"box": {
									"maxclass": "comment",
									"patching_rect": [
										230,
										186,
										470.0,
										20.0
									],
									"text": "bool: 1 or 0",
									"numinlets": 1,
									"numoutlets": 0,
									"linecount": 1,
									"id": "obj-18"
								}
							},
							{
								"box": {
									"maxclass": "message",
									"patching_rect": [
										20,
										216,
										148.0,
										22.0
									],
									"text": "eval \"[1, 2.5, 'a']\"",
									"numinlets": 2,
									"numoutlets": 1,
									"outlettype": [
										""
									],
									"id": "obj-19"
								}
							},
							{
								"box": {
									"maxclass": "comment",
									"patching_rect": [
										230,
										216,
										470.0,
										20.0
									],
									"text": "list: a Max list, 1 2.5 a",
									"numinlets": 1,
									"numoutlets": 0,
									"linecount": 1,
									"id": "obj-20"
								}
							},
							{
								"box": {
									"maxclass": "message",
									"patching_rect": [
										20,
										246,
										101.8,
										22.0
									],
									"text": "eval \"(3, 4)\"",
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
									"maxclass": "comment",
									"patching_rect": [
										230,
										246,
										470.0,
										20.0
									],
									"text": "tuple: a Max list, 3 4",
									"numinlets": 1,
									"numoutlets": 0,
									"linecount": 1,
									"id": "obj-22"
								}
							},
							{
								"box": {
									"maxclass": "message",
									"patching_rect": [
										20,
										276,
										154.6,
										22.0
									],
									"text": "eval \"list(range(8))\"",
									"numinlets": 2,
									"numoutlets": 1,
									"outlettype": [
										""
									],
									"id": "obj-23"
								}
							},
							{
								"box": {
									"maxclass": "comment",
									"patching_rect": [
										230,
										276,
										470.0,
										20.0
									],
									"text": "0 1 2 3 4 5 6 7",
									"numinlets": 1,
									"numoutlets": 0,
									"linecount": 1,
									"id": "obj-24"
								}
							},
							{
								"box": {
									"maxclass": "message",
									"patching_rect": [
										20,
										306,
										75.4,
										22.0
									],
									"text": "eval None",
									"numinlets": 2,
									"numoutlets": 1,
									"outlettype": [
										""
									],
									"id": "obj-25"
								}
							},
							{
								"box": {
									"maxclass": "comment",
									"patching_rect": [
										230,
										306,
										470.0,
										20.0
									],
									"text": "None: nothing out; the right outlet bangs",
									"numinlets": 1,
									"numoutlets": 0,
									"linecount": 1,
									"id": "obj-26"
								}
							},
							{
								"box": {
									"maxclass": "message",
									"patching_rect": [
										20,
										336,
										121.6,
										22.0
									],
									"text": "eval \"dict(a=1)\"",
									"numinlets": 2,
									"numoutlets": 1,
									"outlettype": [
										""
									],
									"id": "obj-27"
								}
							},
							{
								"box": {
									"maxclass": "comment",
									"patching_rect": [
										230,
										336,
										470.0,
										20.0
									],
									"text": "dict, empty list, other types: a warning, nothing out",
									"numinlets": 1,
									"numoutlets": 0,
									"linecount": 1,
									"id": "obj-28"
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
										"obj-6",
										0
									]
								}
							},
							{
								"patchline": {
									"source": [
										"obj-4",
										1
									],
									"destination": [
										"obj-7",
										0
									]
								}
							},
							{
								"patchline": {
									"source": [
										"obj-4",
										2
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
										"obj-11",
										0
									],
									"destination": [
										"obj-4",
										0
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
										"obj-4",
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
										"obj-4",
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
										"obj-4",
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
										"obj-4",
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
										"obj-4",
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
										"obj-4",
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
										"obj-4",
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
										"obj-4",
										0
									]
								}
							}
						],
						"autosave": 0,
						"showontab": 1
					},
					"id": "obj-4"
				}
			},
			{
				"box": {
					"maxclass": "newobj",
					"patching_rect": [
						190.0,
						100.0,
						80.0,
						22.0
					],
					"text": "p files",
					"numinlets": 0,
					"numoutlets": 0,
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
							514.0
						],
						"gridsize": [
							15.0,
							15.0
						],
						"boxes": [
							{
								"box": {
									"maxclass": "comment",
									"patching_rect": [
										10,
										10,
										300,
										36.0
									],
									"text": "pktpy",
									"numinlets": 1,
									"numoutlets": 0,
									"linecount": 1,
									"fontface": 1,
									"fontsize": 24.0,
									"id": "obj-1"
								}
							},
							{
								"box": {
									"maxclass": "comment",
									"patching_rect": [
										10,
										46,
										600,
										20.0
									],
									"text": "Run Python in Max with pocketpy, a small Python 3 interpreter",
									"numinlets": 1,
									"numoutlets": 0,
									"linecount": 1,
									"id": "obj-2"
								}
							},
							{
								"box": {
									"maxclass": "comment",
									"patching_rect": [
										10,
										70,
										330,
										34.0
									],
									"text": "Files are found in the Max search path.\nhello.py is in examples/pktpy/.",
									"numinlets": 1,
									"numoutlets": 0,
									"linecount": 2,
									"id": "obj-3"
								}
							},
							{
								"box": {
									"maxclass": "newobj",
									"patching_rect": [
										20,
										360,
										60.0,
										22.0
									],
									"text": "pktpy",
									"numinlets": 1,
									"numoutlets": 3,
									"outlettype": [
										"",
										"bang",
										"bang"
									],
									"id": "obj-4"
								}
							},
							{
								"box": {
									"maxclass": "newobj",
									"patching_rect": [
										20,
										400,
										74.0,
										22.0
									],
									"text": "prepend set",
									"numinlets": 1,
									"numoutlets": 1,
									"outlettype": [
										""
									],
									"id": "obj-5"
								}
							},
							{
								"box": {
									"maxclass": "message",
									"patching_rect": [
										20,
										430,
										260.0,
										22.0
									],
									"text": "",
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
									"maxclass": "button",
									"patching_rect": [
										120,
										400,
										24.0,
										24.0
									],
									"numinlets": 1,
									"numoutlets": 1,
									"outlettype": [
										"bang"
									],
									"parameter_enable": 0,
									"id": "obj-7"
								}
							},
							{
								"box": {
									"maxclass": "button",
									"patching_rect": [
										200,
										400,
										24.0,
										24.0
									],
									"numinlets": 1,
									"numoutlets": 1,
									"outlettype": [
										"bang"
									],
									"parameter_enable": 0,
									"id": "obj-8"
								}
							},
							{
								"box": {
									"maxclass": "comment",
									"patching_rect": [
										146,
										402,
										50,
										20.0
									],
									"text": "error",
									"numinlets": 1,
									"numoutlets": 0,
									"linecount": 1,
									"id": "obj-9"
								}
							},
							{
								"box": {
									"maxclass": "comment",
									"patching_rect": [
										226,
										402,
										60,
										20.0
									],
									"text": "success",
									"numinlets": 1,
									"numoutlets": 0,
									"linecount": 1,
									"id": "obj-10"
								}
							},
							{
								"box": {
									"maxclass": "message",
									"patching_rect": [
										20,
										116,
										128.2,
										22.0
									],
									"text": "execfile hello.py",
									"numinlets": 2,
									"numoutlets": 1,
									"outlettype": [
										""
									],
									"id": "obj-11"
								}
							},
							{
								"box": {
									"maxclass": "comment",
									"patching_rect": [
										180,
										116,
										180,
										20.0
									],
									"text": "run a file",
									"numinlets": 1,
									"numoutlets": 0,
									"linecount": 1,
									"id": "obj-12"
								}
							},
							{
								"box": {
									"maxclass": "message",
									"patching_rect": [
										20,
										146,
										141.39999999999998,
										22.0
									],
									"text": "eval \"greet('max')\"",
									"numinlets": 2,
									"numoutlets": 1,
									"outlettype": [
										""
									],
									"id": "obj-13"
								}
							},
							{
								"box": {
									"maxclass": "comment",
									"patching_rect": [
										180,
										146,
										180,
										20.0
									],
									"text": "use what it defined",
									"numinlets": 1,
									"numoutlets": 0,
									"linecount": 1,
									"id": "obj-14"
								}
							},
							{
								"box": {
									"maxclass": "message",
									"patching_rect": [
										20,
										176,
										101.8,
										22.0
									],
									"text": "read hello.py",
									"numinlets": 2,
									"numoutlets": 1,
									"outlettype": [
										""
									],
									"id": "obj-15"
								}
							},
							{
								"box": {
									"maxclass": "comment",
									"patching_rect": [
										180,
										176,
										180,
										20.0
									],
									"text": "read into the editor, not run",
									"numinlets": 1,
									"numoutlets": 0,
									"linecount": 1,
									"id": "obj-16"
								}
							},
							{
								"box": {
									"maxclass": "message",
									"patching_rect": [
										20,
										206,
										35.8,
										22.0
									],
									"text": "run",
									"numinlets": 2,
									"numoutlets": 1,
									"outlettype": [
										""
									],
									"id": "obj-17"
								}
							},
							{
								"box": {
									"maxclass": "comment",
									"patching_rect": [
										180,
										206,
										180,
										20.0
									],
									"text": "run the editor's code",
									"numinlets": 1,
									"numoutlets": 0,
									"linecount": 1,
									"id": "obj-18"
								}
							},
							{
								"box": {
									"maxclass": "message",
									"patching_rect": [
										20,
										236,
										101.8,
										22.0
									],
									"text": "load hello.py",
									"numinlets": 2,
									"numoutlets": 1,
									"outlettype": [
										""
									],
									"id": "obj-19"
								}
							},
							{
								"box": {
									"maxclass": "comment",
									"patching_rect": [
										180,
										236,
										180,
										20.0
									],
									"text": "read, then run",
									"numinlets": 1,
									"numoutlets": 0,
									"linecount": 1,
									"id": "obj-20"
								}
							},
							{
								"box": {
									"maxclass": "comment",
									"patching_rect": [
										20,
										280,
										330,
										34.0
									],
									"text": "Double-click pktpy to see the editor;\nclosing it runs the code.",
									"numinlets": 1,
									"numoutlets": 0,
									"linecount": 2,
									"id": "obj-21"
								}
							},
							{
								"box": {
									"maxclass": "comment",
									"patching_rect": [
										370,
										70,
										330,
										48.0
									],
									"text": "pktpy_code: an editor box in the patch.\nCmd-Return sends the block at the caret,\nShift-Return the line, as exec or eval.",
									"numinlets": 1,
									"numoutlets": 0,
									"linecount": 3,
									"id": "obj-22"
								}
							},
							{
								"box": {
									"maxclass": "pktpy_code",
									"patching_rect": [
										370.0,
										124.0,
										330.0,
										200.0
									],
									"numinlets": 1,
									"numoutlets": 1,
									"outlettype": [
										""
									],
									"pktpy_code_text": "import math\n\nr = 2\nmath.pi * r ** 2\n",
									"pktpy_code_caret": 0,
									"pktpy_code_scroll": 0.0,
									"id": "obj-23"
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
										"obj-6",
										0
									]
								}
							},
							{
								"patchline": {
									"source": [
										"obj-4",
										1
									],
									"destination": [
										"obj-7",
										0
									]
								}
							},
							{
								"patchline": {
									"source": [
										"obj-4",
										2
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
										"obj-11",
										0
									],
									"destination": [
										"obj-4",
										0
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
										"obj-4",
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
										"obj-4",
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
										"obj-4",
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
										"obj-4",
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
										"obj-4",
										0
									]
								}
							}
						],
						"autosave": 0,
						"showontab": 1
					},
					"id": "obj-5"
				}
			},
			{
				"box": {
					"maxclass": "newobj",
					"patching_rect": [
						280.0,
						100.0,
						80.0,
						22.0
					],
					"text": "p api",
					"numinlets": 0,
					"numoutlets": 0,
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
							514.0
						],
						"gridsize": [
							15.0,
							15.0
						],
						"boxes": [
							{
								"box": {
									"maxclass": "comment",
									"patching_rect": [
										10,
										10,
										300,
										36.0
									],
									"text": "pktpy",
									"numinlets": 1,
									"numoutlets": 0,
									"linecount": 1,
									"fontface": 1,
									"fontsize": 24.0,
									"id": "obj-1"
								}
							},
							{
								"box": {
									"maxclass": "comment",
									"patching_rect": [
										10,
										46,
										600,
										20.0
									],
									"text": "Run Python in Max with pocketpy, a small Python 3 interpreter",
									"numinlets": 1,
									"numoutlets": 0,
									"linecount": 1,
									"id": "obj-2"
								}
							},
							{
								"box": {
									"maxclass": "comment",
									"patching_rect": [
										10,
										70,
										680,
										20.0
									],
									"text": "The api module calls the Max API from Python.",
									"numinlets": 1,
									"numoutlets": 0,
									"linecount": 1,
									"id": "obj-3"
								}
							},
							{
								"box": {
									"maxclass": "newobj",
									"patching_rect": [
										20,
										400,
										60.0,
										22.0
									],
									"text": "pktpy",
									"numinlets": 1,
									"numoutlets": 3,
									"outlettype": [
										"",
										"bang",
										"bang"
									],
									"id": "obj-4"
								}
							},
							{
								"box": {
									"maxclass": "newobj",
									"patching_rect": [
										20,
										440,
										74.0,
										22.0
									],
									"text": "prepend set",
									"numinlets": 1,
									"numoutlets": 1,
									"outlettype": [
										""
									],
									"id": "obj-5"
								}
							},
							{
								"box": {
									"maxclass": "message",
									"patching_rect": [
										20,
										470,
										260.0,
										22.0
									],
									"text": "",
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
									"maxclass": "button",
									"patching_rect": [
										120,
										440,
										24.0,
										24.0
									],
									"numinlets": 1,
									"numoutlets": 1,
									"outlettype": [
										"bang"
									],
									"parameter_enable": 0,
									"id": "obj-7"
								}
							},
							{
								"box": {
									"maxclass": "button",
									"patching_rect": [
										200,
										440,
										24.0,
										24.0
									],
									"numinlets": 1,
									"numoutlets": 1,
									"outlettype": [
										"bang"
									],
									"parameter_enable": 0,
									"id": "obj-8"
								}
							},
							{
								"box": {
									"maxclass": "comment",
									"patching_rect": [
										146,
										442,
										50,
										20.0
									],
									"text": "error",
									"numinlets": 1,
									"numoutlets": 0,
									"linecount": 1,
									"id": "obj-9"
								}
							},
							{
								"box": {
									"maxclass": "comment",
									"patching_rect": [
										226,
										442,
										60,
										20.0
									],
									"text": "success",
									"numinlets": 1,
									"numoutlets": 0,
									"linecount": 1,
									"id": "obj-10"
								}
							},
							{
								"box": {
									"maxclass": "message",
									"patching_rect": [
										20,
										96,
										82.0,
										22.0
									],
									"text": "import api",
									"numinlets": 2,
									"numoutlets": 1,
									"outlettype": [
										""
									],
									"id": "obj-11"
								}
							},
							{
								"box": {
									"maxclass": "comment",
									"patching_rect": [
										330,
										96,
										370.0,
										20.0
									],
									"text": "import it once; every pktpy shares it",
									"numinlets": 1,
									"numoutlets": 0,
									"linecount": 1,
									"id": "obj-12"
								}
							},
							{
								"box": {
									"maxclass": "message",
									"patching_rect": [
										20,
										126,
										253.6,
										22.0
									],
									"text": "exec \"api.post('hello from Python')\"",
									"numinlets": 2,
									"numoutlets": 1,
									"outlettype": [
										""
									],
									"id": "obj-13"
								}
							},
							{
								"box": {
									"maxclass": "comment",
									"patching_rect": [
										330,
										126,
										370.0,
										20.0
									],
									"text": "post to the Max console",
									"numinlets": 1,
									"numoutlets": 0,
									"linecount": 1,
									"id": "obj-14"
								}
							},
							{
								"box": {
									"maxclass": "message",
									"patching_rect": [
										20,
										156,
										161.2,
										22.0
									],
									"text": "exec \"print(dir(api))\"",
									"numinlets": 2,
									"numoutlets": 1,
									"outlettype": [
										""
									],
									"id": "obj-15"
								}
							},
							{
								"box": {
									"maxclass": "comment",
									"patching_rect": [
										330,
										156,
										370.0,
										20.0
									],
									"text": "list the api module in the Max console",
									"numinlets": 1,
									"numoutlets": 0,
									"linecount": 1,
									"id": "obj-16"
								}
							},
							{
								"box": {
									"maxclass": "comment",
									"patching_rect": [
										20,
										196,
										680,
										20.0
									],
									"text": "api.Clock: call Python on a timer, on Max's main thread",
									"numinlets": 1,
									"numoutlets": 0,
									"linecount": 1,
									"fontface": 1,
									"id": "obj-17"
								}
							},
							{
								"box": {
									"maxclass": "message",
									"patching_rect": [
										20,
										222,
										128.2,
										22.0
									],
									"text": "exec \"ticks = []\"",
									"numinlets": 2,
									"numoutlets": 1,
									"outlettype": [
										""
									],
									"id": "obj-18"
								}
							},
							{
								"box": {
									"maxclass": "comment",
									"patching_rect": [
										470,
										222,
										230.0,
										20.0
									],
									"text": "reset the count",
									"numinlets": 1,
									"numoutlets": 0,
									"linecount": 1,
									"id": "obj-19"
								}
							},
							{
								"box": {
									"maxclass": "message",
									"patching_rect": [
										20,
										252,
										438.4,
										22.0
									],
									"text": "exec \"c = api.Clock(0, lambda: ticks.append(1) or c.delay(500))\"",
									"numinlets": 2,
									"numoutlets": 1,
									"outlettype": [
										""
									],
									"id": "obj-20"
								}
							},
							{
								"box": {
									"maxclass": "comment",
									"patching_rect": [
										470,
										252,
										230.0,
										20.0
									],
									"text": "a clock that re-arms itself",
									"numinlets": 1,
									"numoutlets": 0,
									"linecount": 1,
									"id": "obj-21"
								}
							},
							{
								"box": {
									"maxclass": "message",
									"patching_rect": [
										20,
										282,
										141.39999999999998,
										22.0
									],
									"text": "exec \"c.delay(500)\"",
									"numinlets": 2,
									"numoutlets": 1,
									"outlettype": [
										""
									],
									"id": "obj-22"
								}
							},
							{
								"box": {
									"maxclass": "comment",
									"patching_rect": [
										470,
										282,
										230.0,
										20.0
									],
									"text": "start",
									"numinlets": 1,
									"numoutlets": 0,
									"linecount": 1,
									"id": "obj-23"
								}
							},
							{
								"box": {
									"maxclass": "message",
									"patching_rect": [
										20,
										312,
										121.6,
										22.0
									],
									"text": "exec \"c.unset()\"",
									"numinlets": 2,
									"numoutlets": 1,
									"outlettype": [
										""
									],
									"id": "obj-24"
								}
							},
							{
								"box": {
									"maxclass": "comment",
									"patching_rect": [
										470,
										312,
										230.0,
										20.0
									],
									"text": "stop",
									"numinlets": 1,
									"numoutlets": 0,
									"linecount": 1,
									"id": "obj-25"
								}
							},
							{
								"box": {
									"maxclass": "message",
									"patching_rect": [
										20,
										342,
										128.2,
										22.0
									],
									"text": "eval \"len(ticks)\"",
									"numinlets": 2,
									"numoutlets": 1,
									"outlettype": [
										""
									],
									"id": "obj-26"
								}
							},
							{
								"box": {
									"maxclass": "comment",
									"patching_rect": [
										470,
										342,
										230.0,
										20.0
									],
									"text": "count the ticks",
									"numinlets": 1,
									"numoutlets": 0,
									"linecount": 1,
									"id": "obj-27"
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
										"obj-6",
										0
									]
								}
							},
							{
								"patchline": {
									"source": [
										"obj-4",
										1
									],
									"destination": [
										"obj-7",
										0
									]
								}
							},
							{
								"patchline": {
									"source": [
										"obj-4",
										2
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
										"obj-11",
										0
									],
									"destination": [
										"obj-4",
										0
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
										"obj-4",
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
										"obj-4",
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
										"obj-4",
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
										"obj-4",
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
										"obj-4",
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
										"obj-4",
										0
									]
								}
							},
							{
								"patchline": {
									"source": [
										"obj-26",
										0
									],
									"destination": [
										"obj-4",
										0
									]
								}
							}
						],
						"autosave": 0,
						"showontab": 1
					},
					"id": "obj-6"
				}
			},
			{
				"box": {
					"maxclass": "newobj",
					"patching_rect": [
						370.0,
						100.0,
						80.0,
						22.0
					],
					"text": "p sharing",
					"numinlets": 0,
					"numoutlets": 0,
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
							514.0
						],
						"gridsize": [
							15.0,
							15.0
						],
						"boxes": [
							{
								"box": {
									"maxclass": "comment",
									"patching_rect": [
										10,
										10,
										300,
										36.0
									],
									"text": "pktpy",
									"numinlets": 1,
									"numoutlets": 0,
									"linecount": 1,
									"fontface": 1,
									"fontsize": 24.0,
									"id": "obj-1"
								}
							},
							{
								"box": {
									"maxclass": "comment",
									"patching_rect": [
										10,
										46,
										600,
										20.0
									],
									"text": "Run Python in Max with pocketpy, a small Python 3 interpreter",
									"numinlets": 1,
									"numoutlets": 0,
									"linecount": 1,
									"id": "obj-2"
								}
							},
							{
								"box": {
									"maxclass": "comment",
									"patching_rect": [
										10,
										70,
										680,
										34.0
									],
									"text": "All pktpy objects share one Python __main__: a name set through one\nis visible to all. pktpy_repl shares it too; pktpy_ext objects share a separate one.",
									"numinlets": 1,
									"numoutlets": 0,
									"linecount": 2,
									"id": "obj-3"
								}
							},
							{
								"box": {
									"maxclass": "newobj",
									"patching_rect": [
										20,
										220,
										100.0,
										22.0
									],
									"text": "pktpy @name a",
									"numinlets": 1,
									"numoutlets": 3,
									"outlettype": [
										"",
										"bang",
										"bang"
									],
									"id": "obj-4"
								}
							},
							{
								"box": {
									"maxclass": "newobj",
									"patching_rect": [
										360,
										220,
										100.0,
										22.0
									],
									"text": "pktpy @name b",
									"numinlets": 1,
									"numoutlets": 3,
									"outlettype": [
										"",
										"bang",
										"bang"
									],
									"id": "obj-5"
								}
							},
							{
								"box": {
									"maxclass": "newobj",
									"patching_rect": [
										360,
										260,
										74.0,
										22.0
									],
									"text": "prepend set",
									"numinlets": 1,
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
										360,
										290,
										300.0,
										22.0
									],
									"text": "",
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
									"maxclass": "button",
									"patching_rect": [
										460,
										260,
										24.0,
										24.0
									],
									"numinlets": 1,
									"numoutlets": 1,
									"outlettype": [
										"bang"
									],
									"parameter_enable": 0,
									"id": "obj-8"
								}
							},
							{
								"box": {
									"maxclass": "button",
									"patching_rect": [
										540,
										260,
										24.0,
										24.0
									],
									"numinlets": 1,
									"numoutlets": 1,
									"outlettype": [
										"bang"
									],
									"parameter_enable": 0,
									"id": "obj-9"
								}
							},
							{
								"box": {
									"maxclass": "comment",
									"patching_rect": [
										486,
										262,
										50,
										20.0
									],
									"text": "error",
									"numinlets": 1,
									"numoutlets": 0,
									"linecount": 1,
									"id": "obj-10"
								}
							},
							{
								"box": {
									"maxclass": "comment",
									"patching_rect": [
										566,
										262,
										60,
										20.0
									],
									"text": "success",
									"numinlets": 1,
									"numoutlets": 0,
									"linecount": 1,
									"id": "obj-11"
								}
							},
							{
								"box": {
									"maxclass": "message",
									"patching_rect": [
										20,
										130,
										220.6,
										22.0
									],
									"text": "exec \"shared = 'set through a'\"",
									"numinlets": 2,
									"numoutlets": 1,
									"outlettype": [
										""
									],
									"id": "obj-12"
								}
							},
							{
								"box": {
									"maxclass": "message",
									"patching_rect": [
										360,
										130,
										88.6,
										22.0
									],
									"text": "eval shared",
									"numinlets": 2,
									"numoutlets": 1,
									"outlettype": [
										""
									],
									"id": "obj-13"
								}
							},
							{
								"box": {
									"maxclass": "attrui",
									"patching_rect": [
										20,
										170,
										160.0,
										22.0
									],
									"attr": "debug",
									"numinlets": 1,
									"numoutlets": 1,
									"outlettype": [
										""
									],
									"parameter_enable": 0,
									"id": "obj-14"
								}
							},
							{
								"box": {
									"maxclass": "comment",
									"patching_rect": [
										190,
										170,
										160,
										20.0
									],
									"text": "post trace messages",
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
										10,
										340,
										700,
										104.0
									],
									"text": "@name: a patch-wide name. pktpy_repl links to a pktpy by it (@pktpy a);\nthe first pktpy without @name is __main__.\n\nWith Overdrive, messages from the scheduler thread are deferred to the\nmain thread, so their results come out later.\n\npocketpy cannot be interrupted: a loop that never ends hangs Max.",
									"numinlets": 1,
									"numoutlets": 0,
									"linecount": 7,
									"id": "obj-16"
								}
							}
						],
						"lines": [
							{
								"patchline": {
									"source": [
										"obj-5",
										0
									],
									"destination": [
										"obj-6",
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
										"obj-7",
										0
									]
								}
							},
							{
								"patchline": {
									"source": [
										"obj-5",
										1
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
										"obj-5",
										2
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
										"obj-12",
										0
									],
									"destination": [
										"obj-4",
										0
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
										"obj-5",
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
										"obj-4",
										0
									]
								}
							}
						],
						"autosave": 0,
						"showontab": 1
					},
					"id": "obj-7"
				}
			},
			{
				"box": {
					"maxclass": "newobj",
					"patching_rect": [
						460.0,
						100.0,
						50.0,
						22.0
					],
					"text": "p ?",
					"numinlets": 0,
					"numoutlets": 0,
					"varname": "q_tab",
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
							514.0
						],
						"gridsize": [
							15.0,
							15.0
						],
						"boxes": [],
						"lines": [],
						"autosave": 0,
						"showontab": 1
					},
					"id": "obj-8"
				}
			}
		],
		"lines": [],
		"autosave": 0,
		"showrootpatcherontab": 0,
		"showontab": 0,
		"dependency_cache": [
			{
				"name": "pktpy.mxo",
				"type": "iLaX"
			},
			{
				"name": "pktpy_code.mxo",
				"type": "iLaX"
			}
		]
	}
}
