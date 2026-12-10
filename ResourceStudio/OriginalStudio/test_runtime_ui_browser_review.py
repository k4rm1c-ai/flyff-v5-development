"""Read-only runtime-source review tests; keep workspace fixtures for checkpointed cleanup."""
import io
import json
import os
import unittest
import zipfile
from pathlib import Path

import runtime_ui_review as review

HERE=Path(__file__).resolve().parent
CHECKOUT=HERE.parents[1]


def evidence():
    runtime=Path(os.environ['STUDIO_RUNTIME_UI_PROFILE']).resolve(strict=True)
    base=Path(os.environ['STUDIO_RUNTIME_UI_EVIDENCE']).resolve(strict=True)
    if not base.is_relative_to(runtime/'Build/Checks') or base==runtime/'Build/Checks':
        raise ValueError('Use an isolated Original Build/Checks directory')
    return runtime,base


def fixture(base,raw):
    base.mkdir(exist_ok=False)
    target=base/review.RUNTIME_SOURCE
    target.parent.mkdir(parents=True,exist_ok=False)
    target.write_bytes(raw)
    return target


def archive_check(blob,original,control,x,y):
    with zipfile.ZipFile(io.BytesIO(blob)) as z:
        assert z.testzip() is None
        assert set(z.namelist())=={'manifest.json','source-review.diff','REVIEW-ONLY.txt','candidate/'+review.RUNTIME_SOURCE}
        m=json.loads(z.read('manifest.json'))
        candidate=z.read('candidate/'+review.RUNTIME_SOURCE)
        _,revision,controls=review.variant(original)
        pre,old,post=controls[control]
        replacement=(x,y,x+old[2]-old[0],y+old[3]-old[1])
        before=pre+review.rect_token(old)+post
        after=pre+review.rect_token(replacement)+post
        assert original.count(before)==1
        assert candidate==original.replace(before,after,1)
        assert m['source']==review.RUNTIME_SOURCE
        assert m['source_revision']==revision
        assert m['source_sha256']==review.sha(original)
        assert m['candidate_sha256']==review.sha(candidate)
        assert m['control']==control and m['old_rect']==list(old) and m['new_rect']==list(replacement)
        assert not m['runtime_modified'] and not m['deployment_supported'] and not m['native_engine_verified']
        assert z.read('source-review.diff').decode()==m['diff']
        changes=[v for v in m['diff'].splitlines() if v.startswith(('+','-')) and not v.startswith(('+++','---'))]
        assert len(changes)==2
        return m


class RuntimeBrowserReview(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        rt,base=evidence()
        cls.base=base/'backend'
        cls.base.mkdir(exist_ok=False)
        cls.direct=review.read_runtime(rt)
        cls.factory=review.read_checkout(CHECKOUT)
        assert review.sha(cls.direct)==review.RUNTIME_LF_SHA
        assert review.sha(cls.factory)==review.SUPPORTED_LF_SHA
        cls.paths={}
        for kind,raw in (('direct',cls.direct),('factory',cls.factory)):
            cls.paths[kind]=fixture(cls.base/kind,raw)

    def root(self,key):
        return self.base/key

    def req(self,key,**updates):
        raw=self.paths[key].read_bytes()
        return {'sha256':review.sha(raw),'control':'text','x':10,'y':76,**updates}

    def test_both_revision_descriptions(self):
        for k,expected in [('direct','direct child creation'),('factory','native-applet factory')]:
            d=review.inspect_runtime(self.root(k))
            self.assertEqual(d['source_revision'],expected)
            self.assertEqual(d['window_size'],[304,288])
            self.assertEqual(len(d['controls']),2)
            self.assertEqual(len(d['reserved']),6)
            self.assertFalse(d['native_engine_verified'])
            self.assertFalse(d['deployment_supported'])

    def test_both_revisions_and_controls_exact_archive(self):
        for key in self.paths:
            original=self.paths[key].read_bytes()
            for control,x,y in [('text',10,76),('confirm',118,232)]:
                request=self.req(key,control=control,x=x,y=y)
                meta=review.preview_runtime(self.root(key),request)
                blob=review.archive_runtime(self.root(key),{'request':request,'review_sha256':meta['review_sha256']})
                self.assertEqual(archive_check(blob,original,control,x,y),meta)
                (self.base/f'{key}-{control}-review.zip').write_bytes(blob)
                self.assertEqual(self.paths[key].read_bytes(),original)

    def test_unknown_revision_fails_closed(self):
        original=self.direct
        changed=self.base/'unknown'
        fixture(changed,original+b'\n// unknown revision\n')
        with self.assertRaisesRegex(ValueError,'revision not supported'):
            review.inspect_runtime(changed)
        with self.assertRaisesRegex(ValueError,'revision not supported'):
            review.preview_runtime(changed,{'sha256':review.sha(original),'control':'text','x':10,'y':76})

    def test_stale_hash_and_mixed_revision_rejected(self):
        with self.assertRaisesRegex(ValueError,'hash changed'):
            review.preview_runtime(self.root('direct'),self.req('factory'))
        with self.assertRaisesRegex(ValueError,'hash changed'):
            review.preview_runtime(self.root('factory'),self.req('direct'))

    def test_bounds_reserved_and_invalid_coordinates(self):
        for key in self.paths:
            for changes in ({'x':-1},{'x':23},{'y':100},{'y':30},{'x':True},{'x':10.5},{'control':'gear'},{'control':[]},{'x':8,'y':74},{'control':'confirm','x':132,'y':30}):
                with self.subTest(key=key,changes=changes),self.assertRaises(ValueError):
                    review.preview_runtime(self.root(key),self.req(key,**changes))

    def test_strict_request_and_stale_review_rejected(self):
        for key in self.paths:
            request=self.req(key)
            m=review.preview_runtime(self.root(key),request)
            with self.assertRaisesRegex(ValueError,'Invalid runtime UI review request'):
                review.preview_runtime(self.root(key),{**request,'path':review.SOURCE})
            with self.assertRaisesRegex(ValueError,'preview again'):
                review.archive_runtime(self.root(key),{'request':{**request,'x':11},'review_sha256':m['review_sha256']})
            with self.assertRaisesRegex(ValueError,'Invalid runtime UI archive request'):
                review.archive_runtime(self.root(key),{'request':request,'review_sha256':m['review_sha256'],'apply':True})

    def test_line_endings_preserved_in_both_revisions(self):
        for k,raw in [('direct',self.direct),('factory',self.factory)]:
            crlf=raw.replace(b'\r\n',b'\n').replace(b'\n',b'\r\n')
            root=self.base/('crlf-'+k)
            target=fixture(root,crlf)
            request={'sha256':review.sha(crlf),'control':'confirm','x':118,'y':232}
            m=review.preview_runtime(root,request)
            blob=review.archive_runtime(root,{'request':request,'review_sha256':m['review_sha256']})
            archive_check(blob,crlf,'confirm',118,232)
            self.assertEqual(target.read_bytes(),crlf)

    @classmethod
    def tearDownClass(cls):
        assert cls.paths['direct'].read_bytes()==cls.direct
        assert cls.paths['factory'].read_bytes()==cls.factory


if __name__=='__main__':
    unittest.main(verbosity=2)
