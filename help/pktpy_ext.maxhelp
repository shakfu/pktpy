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
					"text": "- One class per script, marked @api.external or named External. self.inlets and self.outlets default to 1.\n- bang, int, float and list call bang(), int(n), float(f) and list(*items). A missing method is ignored.\n- self._outlets[i].int(n), .float(f), .bang(), .list(values) and .anything(selector, *args) send out outlet i.\n- reload runs the script again. Inlets and outlets change only if their counts change,\n  so the others keep their patch cords. A script that fails to load leaves the object as it was.\n- load swaps in another script: counter.py has 1 outlet, simple.py has 2.\n- Double-click to edit the script. Closing the editor saves the file and reloads it.\n- self.inlet is the inlet a message came in on (0 is the left). scale.py uses its right inlet to set the factor.\n- All pktpy_ext objects share one Python __main__, separate from that of pktpy and pktpy_repl.",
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
		],
		"dependency_cache": [
			{
				"name": "pktpy_ext.mxo",
				"type": "iLaX"
			}
		],
		"autosave": 0
	}
}
