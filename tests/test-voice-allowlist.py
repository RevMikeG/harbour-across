#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
import copy
import importlib.util
import json
from pathlib import Path
import unittest

ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location("generator", ROOT / "scripts/generate-voice-allowlist.py")
g = importlib.util.module_from_spec(spec)
spec.loader.exec_module(g)

def fixture():
    return {"schema":1,"engine":"piper-vits","policy":{"default_approval":False},"voices":[{
        "id":"piper-sv_SE-fixture-medium","engine":"piper-vits",
        "verification":dict.fromkeys(g.CHECKS,True),
        "licensing":{"model_license":"CC0-1.0","creator":"Synthetic fixture","attribution":["Synthetic fixture"]},
        "distribution":{"approved":True,"archive_sha256":"a"*64,"model_sha256":"b"*64,
          "config_sha256":"c"*64,"archive_size":59859856,
          "url":"https://example.invalid/piper-sv_SE-fixture-medium.tar.bz2",
          "source_revision":"fixture",
          "rights_review":dict(dict.fromkeys(g.RIGHTS,True),evidence=["synthetic evidence"])}
    }]}

class ApprovalTests(unittest.TestCase):
    def test_current_registry(self):
        data=json.loads((ROOT/"licensing/piper-approvals.json").read_text())
        self.assertEqual(g.compile_registry(data),[])
    def test_exact_approval(self):
        data=fixture()
        rows=g.compile_registry(data)
        self.assertEqual(len(rows),1)
        self.assertEqual(rows[0]["sha256"],"a"*64)
        self.assertEqual(rows[0]["config_sha256"],"c"*64)
        self.assertEqual(g.header(rows),g.header(g.compile_registry(copy.deepcopy(data))))
    def test_candidate_never_promoted(self):
        data=fixture()
        v=data["voices"][0]
        v["distribution"]["approved"]=False
        v["distribution_candidate"]={"technical_acceptance":True,"approved":False}
        self.assertEqual(g.compile_registry(data),[])
    def test_non_ascii_unapproved(self):
        data=fixture()
        data["voices"][0]["id"]="piper-pt_PT-tugão-medium"
        data["voices"][0]["distribution"]["approved"]=False
        self.assertEqual(g.compile_registry(data),[])
        data["voices"][0]["distribution"]["approved"]=True
        with self.assertRaises(ValueError):
            g.compile_registry(data)
    def test_duplicate_even_unapproved(self):
        data=fixture()
        data["voices"][0]["distribution"]["approved"]=False
        data["voices"].append(copy.deepcopy(data["voices"][0]))
        with self.assertRaises(ValueError):
            g.compile_registry(data)
    def test_required_flags(self):
        for group, keys in [("verification",g.CHECKS),("rights_review",g.RIGHTS)]:
            for key in keys:
                for value in (False,None,"true",1):
                    with self.subTest(group=group,key=key,value=value):
                        data=fixture()
                        v=data["voices"][0]
                        target=v["verification"] if group=="verification" else v["distribution"]["rights_review"]
                        target[key]=value
                        with self.assertRaises(ValueError):
                            g.compile_registry(data)
    def test_bad_distribution_fields(self):
        for key,values in {
            "archive_sha256":["","z"*64,"a"*63,None],
            "model_sha256":["","z"*64,None],
            "config_sha256":["","z"*64,None],
            "archive_size":[0,-1,536870913,True,1.5,"123"],
            "url":["http://example.invalid/file","https://user@example.invalid/piper-sv_SE-fixture-medium.tar.bz2","https://example.invalid/wrong.tar.bz2","https://example.invalid/piper-sv_SE-fixture-medium.tar.bz2#x"],
            "source_revision":["",None]
        }.items():
            for value in values:
                with self.subTest(key=key,value=value):
                    data=fixture()
                    data["voices"][0]["distribution"][key]=value
                    with self.assertRaises(ValueError):
                        g.compile_registry(data)
    def test_missing_licensing(self):
        for key in ("model_license","creator","attribution"):
            with self.subTest(key=key):
                data=fixture()
                del data["voices"][0]["licensing"][key]
                with self.assertRaises(ValueError):
                    g.compile_registry(data)
    def test_missing_evidence(self):
        data=fixture()
        data["voices"][0]["distribution"]["rights_review"]["evidence"]=[]
        with self.assertRaises(ValueError):
            g.compile_registry(data)
    def test_default_deny(self):
        data=fixture()
        data["policy"]["default_approval"]=True
        with self.assertRaises(ValueError):
            g.compile_registry(data)

if __name__=="__main__":
    unittest.main(verbosity=2)
