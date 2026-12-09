"""Pinned native registration review checks; explicitly isolated workspace evidence.

Run with STUDIO_REGISTRATION_PROFILE pointing at the read-only Original
runtime and STUDIO_REGISTRATION_EVIDENCE pointing at a new Build/Checks
evidence directory inside that runtime. The fixture is deliberately retained
for checkpointed cleanup, including on test failure.
"""
import hashlib
import io
import json
import os
import unittest
import zipfile
from pathlib import Path
from unittest.mock import patch

import native_model_create as create
import native_model_materials as materials
import native_model_registration as registration
import promotion as pm
import workspace as ws
from native_ui import sha
from test_model_mipmaps import png, request

NATIVE_FILES = (*create.REGISTRIES, *registration.SOURCE_PINS)


def evidence():
    runtime = Path(os.environ['STUDIO_REGISTRATION_PROFILE']).resolve(strict=True)
    root = Path(os.environ['STUDIO_REGISTRATION_EVIDENCE']).resolve(strict=True)
    if not root.is_relative_to(runtime/'Build/Checks') or root == runtime/'Build/Checks':
        raise ValueError('Use a dedicated Original Build/Checks evidence directory')
    pm.check_chain(runtime, root.relative_to(runtime).as_posix(), directory=True)
    return runtime, root


def fixture(runtime, root):
    registration.snapshot(runtime)
    root.mkdir(exist_ok=False)
    for rel in NATIVE_FILES:
        dst = root/rel
        dst.parent.mkdir(parents=True, exist_ok=True)
        dst.write_bytes(pm.safe(runtime, rel).read_bytes())
    for folder, data in materials.convert_png(png()).items():
        dst = root/'Client/Model'/folder/'aaaa.dds'
        dst.parent.mkdir(parents=True, exist_ok=True)
        dst.write_bytes(data)
    registration.snapshot(root)


def tree(root):
    return {p.relative_to(root).as_posix(): sha(p.read_bytes())
            for p in root.rglob('*') if p.is_file()}


def verify_zip(data, root, uid, name):
    with zipfile.ZipFile(io.BytesIO(data)) as z:
        assert z.testzip() is None
        meta = json.loads(z.read('manifest.json'))
        paths = {'registry-candidate/'+p+'/mdlObj.inc' for p in create.PREFIXES}
        assert set(z.namelist()) == paths|{'manifest.json','REVIEW-ONLY.txt','registry-review.diff','model-review.zip'}
        assert meta['draft_id'] == uid and meta['name'] == name
        assert meta['candidate_object_id'] == 792 and meta['previous_max_object_id'] == 791
        assert meta['existing_records'] == 754 and meta['candidate_records'] == 755
        assert not any(meta[k] for k in ('id_reserved','numeric_id_assigned','registered',
                       'deployment_supported','native_engine_verified','runtime_modified',
                       'world_and_script_references_cleared'))
        assert meta['defineObj_unchanged'] is True
        assert z.read('registry-review.diff').decode() == meta['diff']
        assert z.read('REVIEW-ONLY.txt').startswith(b'NOT FOR DEPLOYMENT')
        candidate = [z.read(p) for p in paths]
        assert all(x==candidate[0] for x in candidate)
        old = (root/'Client/mdlObj.inc').read_bytes()
        added = (meta['registry_row']+'\r\n').encode('utf-16le')
        offset = meta['insert_offset_bytes']
        assert candidate[0] == old[:offset]+added+old[offset:]
        assert len(meta['diff'].splitlines()) >= 4
        assert len([l for l in meta['diff'].splitlines() if l.startswith('+') and not l.startswith('+++')]) == 1
        for row in meta['registry_files']:
            assert sha((root/row['path']).read_bytes())==row['before']
            assert sha(z.read('registry-candidate/'+row['path']))==row['after']
        model = z.read('model-review.zip')
        assert sha(model)==meta['model_review_zip_sha256']
        with zipfile.ZipFile(io.BytesIO(model)) as m:
            assert m.testzip() is None
            d=json.loads(m.read('manifest.json'))
            assert d['files']==meta['model_files']
            assert d['validation']['plan_sha256']==meta['model_plan_sha256']
            assert all(sha(m.read(row['path']))==row['after'] for row in d['files'])
            assert all(not (root/row['path']).exists() for row in d['files'])
        return meta


class RegistrationTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.runtime, cls.evidence = evidence()
        cls.root=cls.evidence/'backend-resources'
        fixture(cls.runtime,cls.root)
        cls.baseline=tree(cls.root)
        cls.drafts=cls.evidence/'backend-drafts'
        req=request(True)
        p=create.preview(req,cls.root)
        cls.doc=create.draft({'request':req,'plan_sha256':p['plan_sha256']},cls.root,drafts=cls.drafts)
        cls.uid=cls.doc['id']
        cls.name=req['name']

    @classmethod
    def tearDownClass(cls):
        if tree(cls.root)!=cls.baseline:
            raise AssertionError('Isolated resource bytes changed')

    def plan(self):
        return registration.preview({'id':self.uid},self.root,drafts=self.drafts)

    def test_profile_matches_and_exact_splice(self):
        raw,pins=registration.snapshot(self.root)
        self.assertEqual(len(pins),12)
        after,meta=registration.candidate(raw['Client/mdlObj.inc'],self.name)
        self.assertEqual(meta['candidate_object_id'],792)
        self.assertEqual(meta['existing_records'],754)
        self.assertEqual(meta['candidate_records'],755)
        old=raw['Client/mdlObj.inc'];pos=meta['insert_offset_bytes']
        added=(meta['registry_row']+'\r\n').encode('utf-16le')
        self.assertEqual(after,old[:pos]+added+old[pos:])

    def test_preview_and_stable_identity(self):
        a=self.plan();self.assertEqual(a,self.plan())
        self.assertFalse(a['id_reserved'])
        self.assertFalse(a['deployment_supported'])
        self.assertFalse(a['numeric_id_assigned'])
        self.assertTrue(a['defineObj_unchanged'])
        self.assertEqual(len(a['registry_files']),3)
        self.assertEqual(len({x['after'] for x in a['registry_files']}),1)
        self.assertEqual(tree(self.root),self.baseline)

    def test_unknown_profile_or_divergent_registry_fails_closed(self):
        for rel in ('Server/Resource/mdlObj.inc','Client/defineObj.h','Source/Program/_Common/CoreJsonBridge.cpp'):
            p=self.root/rel;original=p.read_bytes()
            try:
                p.write_bytes(original+b'x')
                with self.subTest(rel=rel),self.assertRaisesRegex(ValueError,'Unsupported'):
                    self.plan()
            finally:p.write_bytes(original)

    def test_unknown_ids_and_no_apply_parameters(self):
        for data in ({'id':'../bad'},{'id':self.uid,'apply':True},{'id':self.uid,'object_id':792},{}):
            with self.subTest(data=data),self.assertRaises(ValueError):
                registration.preview(data,self.root,drafts=self.drafts)
        with self.assertRaisesRegex(ValueError,'already registered'):
            registration.candidate((self.root/'Client/mdlObj.inc').read_bytes(),'obj_MaFlAr01')

    def test_tampered_model_payload_rejected(self):
        row=self.doc['files'][0]
        f=self.drafts/self.uid/'files'/row['path'];old=f.read_bytes()
        try:
            f.write_bytes(old+b'x')
            with self.assertRaisesRegex(ValueError,'exact replay'):
                self.plan()
        finally:f.write_bytes(old)

    def test_stale_export_hash_rejected(self):
        with self.assertRaisesRegex(ValueError,'preview again'):
            registration.archive({'id':self.uid,'review_sha256':'0'*64},self.root,drafts=self.drafts)
        with self.assertRaises(ValueError):
            registration.archive({'id':self.uid,'review_sha256':self.plan()['review_sha256'],'apply':True},self.root,drafts=self.drafts)

    def test_exact_review_archive_retained(self):
        plan=self.plan()
        data,name=registration.archive({'id':self.uid,'review_sha256':plan['review_sha256']},self.root,drafts=self.drafts)
        meta=verify_zip(data,self.root,self.uid,name)
        self.assertEqual(meta['review_sha256'],plan['review_sha256'])
        self.assertEqual(name,self.name)
        with (self.evidence/'backend-registration-review.zip').open('xb') as f:f.write(data)
        self.assertEqual(tree(self.root),self.baseline)


if __name__=='__main__':
    unittest.main(verbosity=2)
