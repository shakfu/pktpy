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
			200,
			120,
			700,
			310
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
						52
					],
					"text": "Timing of Max objects and Python (examples/tests/bench_timing.py). Takes about 25 seconds.\nSet Overdrive and audio as you want to measure them, then click run. Results: Max console.\nMax stutters in the second half: the script blocks the main thread on purpose.",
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
						75,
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
					"id": "load",
					"maxclass": "message",
					"numinlets": 2,
					"numoutlets": 1,
					"patching_rect": [
						20,
						105,
						150,
						22
					],
					"text": "execfile run_tests.py",
					"outlettype": [
						""
					]
				}
			},
			{
				"box": {
					"id": "run",
					"maxclass": "message",
					"numinlets": 2,
					"numoutlets": 1,
					"patching_rect": [
						20,
						150,
						210,
						22
					],
					"text": "exec \"run_tests('bench_timing')\"",
					"outlettype": [
						""
					]
				}
			},
			{
				"box": {
					"id": "rc",
					"maxclass": "comment",
					"numinlets": 1,
					"numoutlets": 0,
					"patching_rect": [
						240,
						150,
						60,
						20
					],
					"text": "run",
					"linecount": 1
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
						195,
						246,
						22
					],
					"text": "pktpy @name apitest @namespace apitest",
					"outlettype": [
						"",
						"bang",
						"bang"
					]
				}
			},
			{
				"box": {
					"id": "ps",
					"maxclass": "newobj",
					"numinlets": 1,
					"numoutlets": 1,
					"patching_rect": [
						20,
						230,
						80,
						22
					],
					"text": "prepend set",
					"outlettype": [
						""
					]
				}
			},
			{
				"box": {
					"id": "res",
					"maxclass": "message",
					"numinlets": 2,
					"numoutlets": 1,
					"patching_rect": [
						20,
						265,
						320,
						22
					],
					"text": "",
					"outlettype": [
						""
					]
				}
			},
			{
				"box": {
					"id": "pe",
					"maxclass": "newobj",
					"numinlets": 1,
					"numoutlets": 0,
					"patching_rect": [
						170,
						230,
						120,
						22
					],
					"text": "print apitest-error"
				}
			}
		],
		"lines": [
			{
				"patchline": {
					"source": [
						"lb",
						0
					],
					"destination": [
						"load",
						0
					]
				}
			},
			{
				"patchline": {
					"source": [
						"load",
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
						"run",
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
						"ps",
						0
					]
				}
			},
			{
				"patchline": {
					"source": [
						"ps",
						0
					],
					"destination": [
						"res",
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
