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
			605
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
					"text": "api tests in pktpy (examples/tests/). Click run all; no DSP needed.\nPass: the box below shows '0 failed'. Failures are red in the Max console, with a traceback.\nThe tests add objects to this patch and delete them again.",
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
					"id": "lc",
					"maxclass": "comment",
					"numinlets": 1,
					"numoutlets": 0,
					"patching_rect": [
						180,
						105,
						340,
						20
					],
					"text": "loaded at open; click again after editing run_tests.py",
					"linecount": 1
				}
			},
			{
				"box": {
					"id": "all",
					"maxclass": "message",
					"numinlets": 2,
					"numoutlets": 1,
					"patching_rect": [
						20,
						150,
						150,
						22
					],
					"text": "exec run_tests()",
					"outlettype": [
						""
					]
				}
			},
			{
				"box": {
					"id": "ac",
					"maxclass": "comment",
					"numinlets": 1,
					"numoutlets": 0,
					"patching_rect": [
						180,
						150,
						100,
						20
					],
					"text": "run all",
					"linecount": 1
				}
			},
			{
				"box": {
					"id": "g0",
					"maxclass": "message",
					"numinlets": 2,
					"numoutlets": 1,
					"patching_rect": [
						20,
						190,
						480,
						22
					],
					"text": "exec \"run_tests('test_api_types', 'test_atom_utils', 'test_atomarray', 'test_parse', 'test_dictionary', 'test_hashtab', 'test_linklist')\"",
					"outlettype": [
						""
					]
				}
			},
			{
				"box": {
					"id": "gc0",
					"maxclass": "comment",
					"numinlets": 1,
					"numoutlets": 0,
					"patching_rect": [
						510,
						190,
						150,
						20
					],
					"text": "values",
					"linecount": 1
				}
			},
			{
				"box": {
					"id": "g1",
					"maxclass": "message",
					"numinlets": 2,
					"numoutlets": 1,
					"patching_rect": [
						20,
						252,
						480,
						22
					],
					"text": "exec \"run_tests('test_module', 'test_external', 'test_object', 'test_object_registration', 'test_message', 'test_code_message', 'test_namespace', 'test_timeout', 'test_music', 'test_clocking', 'test_call', 'test_api_demo', 'test_inlet', 'test_preset', 'test_pattr', 'test_outlet', 'test_patcher_manipulation')\"",
					"outlettype": [
						""
					]
				}
			},
			{
				"box": {
					"id": "gc1",
					"maxclass": "comment",
					"numinlets": 1,
					"numoutlets": 0,
					"patching_rect": [
						510,
						252,
						150,
						20
					],
					"text": "objects and patcher",
					"linecount": 1
				}
			},
			{
				"box": {
					"id": "g2",
					"maxclass": "message",
					"numinlets": 2,
					"numoutlets": 1,
					"patching_rect": [
						20,
						329,
						480,
						22
					],
					"text": "exec \"run_tests('test_table', 'test_buffer')\"",
					"outlettype": [
						""
					]
				}
			},
			{
				"box": {
					"id": "gc2",
					"maxclass": "comment",
					"numinlets": 1,
					"numoutlets": 0,
					"patching_rect": [
						510,
						329,
						150,
						20
					],
					"text": "table and buffer~",
					"linecount": 1
				}
			},
			{
				"box": {
					"id": "g3",
					"maxclass": "message",
					"numinlets": 2,
					"numoutlets": 1,
					"patching_rect": [
						20,
						361,
						480,
						22
					],
					"text": "exec \"run_tests('test_path', 'test_database')\"",
					"outlettype": [
						""
					]
				}
			},
			{
				"box": {
					"id": "gc3",
					"maxclass": "comment",
					"numinlets": 1,
					"numoutlets": 0,
					"patching_rect": [
						510,
						361,
						150,
						20
					],
					"text": "files and database",
					"linecount": 1
				}
			},
			{
				"box": {
					"id": "g4",
					"maxclass": "message",
					"numinlets": 2,
					"numoutlets": 1,
					"patching_rect": [
						20,
						393,
						480,
						22
					],
					"text": "exec \"run_tests('test_time', 'test_schedule', 'test_clock', 'test_qelem', 'test_defer', 'test_thread', 'test_worker', 'test_systhread')\"",
					"outlettype": [
						""
					]
				}
			},
			{
				"box": {
					"id": "gc4",
					"maxclass": "comment",
					"numinlets": 1,
					"numoutlets": 0,
					"patching_rect": [
						510,
						393,
						150,
						20
					],
					"text": "time and callbacks",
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
						465,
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
						500,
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
						535,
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
						500,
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
						"all",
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
						"g0",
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
						"g1",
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
						"g2",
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
						"g3",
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
						"g4",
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
