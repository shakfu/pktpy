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
        "rect": [ 200.0, 120.0, 730.0, 641.0 ],
        "boxes": [
            {
                "box": {
                    "id": "c0",
                    "linecount": 3,
                    "maxclass": "comment",
                    "numinlets": 1,
                    "numoutlets": 0,
                    "patching_rect": [ 20.0, 81.0, 500.0, 47.0 ],
                    "text": "api tests in pktpy (examples/tests/). Click run all; no DSP needed.\nPass: the box below shows '0 failed'. Failures are red in the Max console, with a traceback.\nThe tests add objects to this patch and delete them again."
                }
            },
            {
                "box": {
                    "id": "lb",
                    "maxclass": "newobj",
                    "numinlets": 1,
                    "numoutlets": 1,
                    "outlettype": [ "bang" ],
                    "patching_rect": [ 20.0, 146.0, 60.0, 22.0 ],
                    "text": "loadbang"
                }
            },
            {
                "box": {
                    "id": "load",
                    "maxclass": "message",
                    "numinlets": 2,
                    "numoutlets": 1,
                    "outlettype": [ "" ],
                    "patching_rect": [ 20.0, 176.0, 150.0, 22.0 ],
                    "text": "execfile run_tests.py"
                }
            },
            {
                "box": {
                    "id": "lc",
                    "maxclass": "comment",
                    "numinlets": 1,
                    "numoutlets": 0,
                    "patching_rect": [ 180.0, 176.0, 340.0, 20.0 ],
                    "text": "loaded at open; click again after editing run_tests.py"
                }
            },
            {
                "box": {
                    "id": "all",
                    "maxclass": "message",
                    "numinlets": 2,
                    "numoutlets": 1,
                    "outlettype": [ "" ],
                    "patching_rect": [ 20.0, 221.0, 150.0, 22.0 ],
                    "text": "exec run_tests()"
                }
            },
            {
                "box": {
                    "id": "ac",
                    "maxclass": "comment",
                    "numinlets": 1,
                    "numoutlets": 0,
                    "patching_rect": [ 180.0, 221.0, 100.0, 20.0 ],
                    "text": "run all"
                }
            },
            {
                "box": {
                    "id": "g0",
                    "maxclass": "message",
                    "numinlets": 2,
                    "numoutlets": 1,
                    "outlettype": [ "" ],
                    "patching_rect": [ 20.0, 261.0, 674.0, 22.0 ],
                    "text": "exec \"run_tests('test_api_types', 'test_atom_utils', 'test_atomarray', 'test_parse', 'test_dictionary', 'test_hashtab', 'test_linklist')\""
                }
            },
            {
                "box": {
                    "id": "gc0",
                    "maxclass": "comment",
                    "numinlets": 1,
                    "numoutlets": 0,
                    "patching_rect": [ 510.0, 261.0, 150.0, 20.0 ],
                    "text": "values"
                }
            },
            {
                "box": {
                    "id": "g1",
                    "linecount": 4,
                    "maxclass": "message",
                    "numinlets": 2,
                    "numoutlets": 1,
                    "outlettype": [ "" ],
                    "patching_rect": [ 20.0, 323.0, 480.0, 62.0 ],
                    "text": "exec \"run_tests('test_module', 'test_external', 'test_object', 'test_object_registration', 'test_message', 'test_code_message', 'test_namespace', 'test_timeout', 'test_music', 'test_clocking', 'test_call', 'test_api_demo', 'test_inlet', 'test_preset', 'test_pattr', 'test_outlet', 'test_patcher_manipulation')\""
                }
            },
            {
                "box": {
                    "id": "gc1",
                    "maxclass": "comment",
                    "numinlets": 1,
                    "numoutlets": 0,
                    "patching_rect": [ 510.0, 323.0, 150.0, 20.0 ],
                    "text": "objects and patcher"
                }
            },
            {
                "box": {
                    "id": "g2",
                    "maxclass": "message",
                    "numinlets": 2,
                    "numoutlets": 1,
                    "outlettype": [ "" ],
                    "patching_rect": [ 20.0, 400.0, 480.0, 22.0 ],
                    "text": "exec \"run_tests('test_table', 'test_buffer')\""
                }
            },
            {
                "box": {
                    "id": "gc2",
                    "maxclass": "comment",
                    "numinlets": 1,
                    "numoutlets": 0,
                    "patching_rect": [ 510.0, 400.0, 150.0, 20.0 ],
                    "text": "table and buffer~"
                }
            },
            {
                "box": {
                    "id": "g3",
                    "maxclass": "message",
                    "numinlets": 2,
                    "numoutlets": 1,
                    "outlettype": [ "" ],
                    "patching_rect": [ 20.0, 432.0, 480.0, 22.0 ],
                    "text": "exec \"run_tests('test_path', 'test_database')\""
                }
            },
            {
                "box": {
                    "id": "gc3",
                    "maxclass": "comment",
                    "numinlets": 1,
                    "numoutlets": 0,
                    "patching_rect": [ 510.0, 432.0, 150.0, 20.0 ],
                    "text": "files and database"
                }
            },
            {
                "box": {
                    "id": "g4",
                    "maxclass": "message",
                    "numinlets": 2,
                    "numoutlets": 1,
                    "outlettype": [ "" ],
                    "patching_rect": [ 20.0, 464.0, 675.0, 22.0 ],
                    "text": "exec \"run_tests('test_time', 'test_schedule', 'test_clock', 'test_qelem', 'test_defer', 'test_thread', 'test_worker', 'test_systhread')\""
                }
            },
            {
                "box": {
                    "id": "gc4",
                    "maxclass": "comment",
                    "numinlets": 1,
                    "numoutlets": 0,
                    "patching_rect": [ 510.0, 464.0, 150.0, 20.0 ],
                    "text": "time and callbacks"
                }
            },
            {
                "box": {
                    "id": "pk",
                    "maxclass": "newobj",
                    "numinlets": 1,
                    "numoutlets": 3,
                    "outlettype": [ "", "bang", "bang" ],
                    "patching_rect": [ 20.0, 536.0, 246.0, 22.0 ],
                    "saved_object_attributes": {
                        "call": "",
                        "file": "",
                        "name": "apitest",
                        "namespace": "apitest",
                        "onpreset": "",
                        "timeout": 0
                    },
                    "text": "pktpy @name apitest @namespace apitest"
                }
            },
            {
                "box": {
                    "id": "ps",
                    "maxclass": "newobj",
                    "numinlets": 1,
                    "numoutlets": 1,
                    "outlettype": [ "" ],
                    "patching_rect": [ 20.0, 571.0, 80.0, 22.0 ],
                    "text": "prepend set"
                }
            },
            {
                "box": {
                    "id": "res",
                    "maxclass": "message",
                    "numinlets": 2,
                    "numoutlets": 1,
                    "outlettype": [ "" ],
                    "patching_rect": [ 20.0, 606.0, 320.0, 22.0 ]
                }
            },
            {
                "box": {
                    "id": "pe",
                    "maxclass": "newobj",
                    "numinlets": 1,
                    "numoutlets": 0,
                    "patching_rect": [ 133.5, 571.0, 120.0, 22.0 ],
                    "text": "print apitest-error"
                }
            }
        ],
        "lines": [
            {
                "patchline": {
                    "destination": [ "pk", 0 ],
                    "source": [ "all", 0 ]
                }
            },
            {
                "patchline": {
                    "destination": [ "pk", 0 ],
                    "source": [ "g0", 0 ]
                }
            },
            {
                "patchline": {
                    "destination": [ "pk", 0 ],
                    "source": [ "g1", 0 ]
                }
            },
            {
                "patchline": {
                    "destination": [ "pk", 0 ],
                    "source": [ "g2", 0 ]
                }
            },
            {
                "patchline": {
                    "destination": [ "pk", 0 ],
                    "source": [ "g3", 0 ]
                }
            },
            {
                "patchline": {
                    "destination": [ "pk", 0 ],
                    "source": [ "g4", 0 ]
                }
            },
            {
                "patchline": {
                    "destination": [ "load", 0 ],
                    "source": [ "lb", 0 ]
                }
            },
            {
                "patchline": {
                    "destination": [ "pk", 0 ],
                    "source": [ "load", 0 ]
                }
            },
            {
                "patchline": {
                    "destination": [ "pe", 0 ],
                    "source": [ "pk", 1 ]
                }
            },
            {
                "patchline": {
                    "destination": [ "ps", 0 ],
                    "source": [ "pk", 0 ]
                }
            },
            {
                "patchline": {
                    "destination": [ "res", 0 ],
                    "source": [ "ps", 0 ]
                }
            }
        ],
        "autosave": 0
    }
}