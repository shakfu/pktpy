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
        "rect": [ 100.0, 100.0, 760.0, 475.0 ],
        "boxes": [
            {
                "box": {
                    "fontface": 1,
                    "id": "obj-1",
                    "maxclass": "comment",
                    "numinlets": 1,
                    "numoutlets": 0,
                    "patching_rect": [ 20.0, 10.0, 500.0, 20.0 ],
                    "text": "Edit a script while it plays: pktpy_code and @autowatch"
                }
            },
            {
                "box": {
                    "id": "obj-2",
                    "linecount": 3,
                    "maxclass": "comment",
                    "numinlets": 1,
                    "numoutlets": 0,
                    "patching_rect": [ 20.0, 32.0, 640.0, 47.0 ],
                    "text": "1. Click the toggle to start.\n2. In the editor, change NOTES, for example to [60, 64, 67, 72].\n3. Right-click the editor and choose \"Save to .py\". The script reloads and plays the new notes."
                }
            },
            {
                "box": {
                    "id": "obj-3",
                    "maxclass": "toggle",
                    "numinlets": 1,
                    "numoutlets": 1,
                    "outlettype": [ "int" ],
                    "parameter_enable": 0,
                    "patching_rect": [ 20.0, 100.0, 24.0, 24.0 ]
                }
            },
            {
                "box": {
                    "id": "obj-4",
                    "maxclass": "comment",
                    "numinlets": 1,
                    "numoutlets": 0,
                    "patching_rect": [ 48.0, 102.0, 90.0, 20.0 ],
                    "text": "start / stop"
                }
            },
            {
                "box": {
                    "id": "obj-5",
                    "maxclass": "newobj",
                    "numinlets": 2,
                    "numoutlets": 1,
                    "outlettype": [ "bang" ],
                    "patching_rect": [ 20.0, 134.0, 75.0, 22.0 ],
                    "text": "metro 250"
                }
            },
            {
                "box": {
                    "id": "obj-6",
                    "maxclass": "newobj",
                    "numinlets": 1,
                    "numoutlets": 1,
                    "outlettype": [ "" ],
                    "patching_rect": [ 20.0, 168.0, 215.0, 22.0 ],
                    "saved_object_attributes": {
                        "parameter_enable": 0,
                        "parameter_mappable": 0
                    },
                    "text": "pktpy_ext live_edit.py @autowatch 1"
                }
            },
            {
                "box": {
                    "id": "obj-7",
                    "maxclass": "newobj",
                    "numinlets": 3,
                    "numoutlets": 2,
                    "outlettype": [ "float", "float" ],
                    "patching_rect": [ 20.0, 202.0, 110.0, 22.0 ],
                    "text": "makenote 100 200"
                }
            },
            {
                "box": {
                    "id": "obj-8",
                    "maxclass": "newobj",
                    "numinlets": 3,
                    "numoutlets": 0,
                    "patching_rect": [ 20.0, 236.0, 60.0, 22.0 ],
                    "text": "noteout"
                }
            },
            {
                "box": {
                    "id": "obj-9",
                    "linecount": 2,
                    "maxclass": "comment",
                    "numinlets": 1,
                    "numoutlets": 0,
                    "patching_rect": [ 20.0, 280.0, 225.0, 33.0 ],
                    "text": "No patch cord joins the editor and\nthe object: both use the same file."
                }
            },
            {
                "box": {
                    "id": "obj-10",
                    "linecount": 2,
                    "maxclass": "comment",
                    "numinlets": 1,
                    "numoutlets": 0,
                    "patching_rect": [ 20.0, 326.0, 260.0, 33.0 ],
                    "text": "If the new script has an error, the old one\nkeeps playing. See the Max console."
                }
            },
            {
                "box": {
                    "file": "live_edit.py",
                    "id": "obj-11",
                    "maxclass": "pktpy_code",
                    "numinlets": 1,
                    "numoutlets": 1,
                    "outlettype": [ "" ],
                    "patching_rect": [ 290.0, 100.0, 450.0, 330.0 ],
                    "pktpy_code_caret": 119,
                    "pktpy_code_scroll": 90.0,
                    "pktpy_code_text": "\"\"\"\nA script to change while it plays: patchers/pktpy_ext/live_edit.maxpat\n\"\"\"\n\nimport api\n\nNOTES = [60, 63, 67, 70, 72]\nVELOCITY = 100\n\n\n@api.external\nclass LiveEdit:\n    def __init__(self):\n        self.position = 0\n\n    def bang(self):\n        \"\"\"Play the next note\"\"\"\n        pitch = NOTES[self.position % len(NOTES)]\n        self._outlets[0].list([pitch, VELOCITY])\n        self.position += 1\n",
                    "snippets": ""
                }
            },
            {
                "box": {
                    "id": "obj-12",
                    "maxclass": "comment",
                    "numinlets": 1,
                    "numoutlets": 0,
                    "patching_rect": [ 20.0, 440.0, 720.0, 20.0 ],
                    "text": "A reload starts the script again, so position returns to 0. This patch edits examples/pktpy_ext/live_edit.py."
                }
            }
        ],
        "lines": [
            {
                "patchline": {
                    "destination": [ "obj-5", 0 ],
                    "source": [ "obj-3", 0 ]
                }
            },
            {
                "patchline": {
                    "destination": [ "obj-6", 0 ],
                    "source": [ "obj-5", 0 ]
                }
            },
            {
                "patchline": {
                    "destination": [ "obj-7", 0 ],
                    "source": [ "obj-6", 0 ]
                }
            },
            {
                "patchline": {
                    "destination": [ "obj-8", 1 ],
                    "source": [ "obj-7", 1 ]
                }
            },
            {
                "patchline": {
                    "destination": [ "obj-8", 0 ],
                    "source": [ "obj-7", 0 ]
                }
            }
        ],
        "autosave": 0
    }
}