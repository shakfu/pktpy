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
			240,
			160,
			700,
			290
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
					"text": "api tests in pktpy_ext (examples/tests/ext_tests.py). Click the button; no DSP needed.\nThe left outlet returns to the right inlet, so the tests see what the outlets send.\nPass: the box below shows '0 failed'. Failures are red in the Max console, with a traceback.",
					"linecount": 3
				}
			},
			{
				"box": {
					"id": "bt",
					"maxclass": "button",
					"numinlets": 1,
					"numoutlets": 1,
					"patching_rect": [
						20,
						75,
						24,
						24
					],
					"outlettype": [
						"bang"
					]
				}
			},
			{
				"box": {
					"id": "bc",
					"maxclass": "comment",
					"numinlets": 1,
					"numoutlets": 0,
					"patching_rect": [
						50,
						77,
						60,
						20
					],
					"text": "run",
					"linecount": 1
				}
			},
			{
				"box": {
					"id": "px",
					"maxclass": "newobj",
					"numinlets": 2,
					"numoutlets": 2,
					"patching_rect": [
						60,
						130,
						270,
						22
					],
					"text": "pktpy_ext ext_tests.py @namespace apitest",
					"outlettype": [
						"",
						""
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
						190,
						170,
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
						190,
						205,
						320,
						22
					],
					"text": "",
					"outlettype": [
						""
					]
				}
			}
		],
		"lines": [
			{
				"patchline": {
					"source": [
						"bt",
						0
					],
					"destination": [
						"px",
						0
					]
				}
			},
			{
				"patchline": {
					"source": [
						"px",
						0
					],
					"destination": [
						"px",
						1
					]
				}
			},
			{
				"patchline": {
					"source": [
						"px",
						1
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
			}
		]
	}
}
