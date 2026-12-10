"""Isolated, exact-byte source review regression for both pinned modal revisions."""
import io
import json
import os
import unittest
import zipfile
from pathlib import Path

import runtime_modal_review as m

HERE=Path(__file__).resolve().parent
CHECKOUT=HERE.parents[1]
TITLE='Remove effect duration'
PROMPT='Remove %s now? The remaining duration will be lost.'
INSETS=[12,12,12,38]


def evidence():
    runtime=Path(os.environ['STUDIO_MODAL_PROFILE']).resolve(strict=True)
    base=Path(os.environ['STUDIO_MODAL_EVIDENCE']).resolve(strict=True)
    if not base.is_relative_to(runtime/'Build/Checks') or base==runtime/'Build/Checks':
        raise ValueError('Use isolated Original Build/Checks evidence directory')
    return runtime,base


def fixture(runtime,root,variant):
    root.mkdir(exist_ok=False)
    for rel in (*m.WINDOWS.values(),*m.RESOURCES):
        if variant=='checkout' and rel in m.WINDOWS.values():
            raw=(CHECKOUT/('GameSource/'+rel.removeprefix('Source/'))).read_bytes()
        else:
            raw=m.read(runtime,rel)
        p=root/rel;p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(raw)
    return root


def snapshot(root):
    return {rel:m.read(root,rel) for rel in (*m.WINDOWS.values(),*m.RESOURCES)}


def req(root,window,**overrides):
    d=m.description(root,window)
    data={'window':window,'sha256':d['source_sha256'],'dependency_hashes':d['dependency_hashes']}
    data.update({'title':TITLE,'prompt':PROMPT} if window=='duration' else {'insets':INSETS.copy()})
    return {**data,**overrides}


def expected(raw,window,data):
    if window=='duration':
        before=b'SetTitle("Remove duration");'
        after=b'SetTitle("'+data['title'].encode()+b'");'
        old=b'm_message.Format("Remove %s? The remaining duration will be lost.",name);'
        new=b'm_message.Format("'+data['prompt'].encode()+b'",name);'
        assert raw.count(before)==raw.count(old)==1
        return raw.replace(before,after,1).replace(old,new,1)
    # The upper class has its own geometry, so modify exactly the base class line.
    start=raw.index(b'void CWndMessageBox::OnInitialUpdate()')
    end=raw.index(b'\n#ifdef __X1109',start)
    before=b'rect.DeflateRect( 10, 10, 10, 35 );'
    after=('rect.DeflateRect( '+', '.join(map(str,data['insets']))+' );').encode()
    assert raw[start:end].count(before)==1
    return raw[:start]+raw[start:end].replace(before,after,1)+raw[end:]


def verify_archive(blob,root,window,data):
    rel=m.WINDOWS[window];raw=m.read(root,rel)
    want=expected(raw,window,data)
    with zipfile.ZipFile(io.BytesIO(blob)) as z:
        assert z.testzip() is None
        assert set(z.namelist())=={'manifest.json','source-review.diff','REVIEW-ONLY.txt','candidate/'+rel}
        meta=json.loads(z.read('manifest.json'))
        assert z.read('candidate/'+rel)==want
        assert meta['source']==rel and meta['source_sha256']==m.sha(raw)
        assert meta['candidate_sha256']==m.sha(want)
        assert meta['request']==data and meta['window']==window
        assert not meta['runtime_modified'] and not meta['deployment_supported'] and not meta['native_engine_verified']
        assert z.read('source-review.diff').decode()==meta['diff']
        changes=[x for x in meta['diff'].splitlines() if x.startswith(('+','-')) and not x.startswith(('+++','---'))]
        assert len(changes)==(4 if window=='duration' else 2),changes
        assert z.read('REVIEW-ONLY.txt').startswith(b'Source proposal only.')
        return meta


class ModalReview(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        runtime,base=evidence()
        cls.base=base/'backend'
        cls.base.mkdir(exist_ok=False)
        cls.roots={v:fixture(runtime,cls.base/v,v) for v in ('runtime','checkout')}
        cls.before={v:snapshot(root) for v,root in cls.roots.items()}

    @classmethod
    def tearDownClass(cls):
        for v,root in cls.roots.items():
            assert snapshot(root)==cls.before[v],v

    def test_pinned_geometry_and_default_no(self):
        for v,root in self.roots.items():
            d=m.description(root,'duration');msg=m.description(root,'message')
            self.assertEqual(d['default_button'],'No')
            self.assertEqual(d['client_size'],[244,112] if v=='runtime' else [292,128])
            self.assertEqual(msg['client_size'],d['client_size'])
            self.assertEqual(d['dependency_hashes'][m.MESSAGE],m.sha(m.read(root,m.MESSAGE)))
            self.assertEqual(msg['insets'],[10,10,10,35])
            self.assertTrue(any(x.get('legacy_overlap') for x in msg['modes']))
            self.assertFalse(next(x for x in msg['modes'] if x['mode']=='MB_RETRYCANCEL')['texture_fit'])

    def test_exact_four_review_archives(self):
        for v,root in self.roots.items():
            for window in ('duration','message'):
                data=req(root,window)
                meta=m.preview(root,data)
                blob=m.archive(root,{'request':data,'review_sha256':meta['review_sha256']})
                self.assertEqual(verify_archive(blob,root,window,data),meta)
                self.assertEqual(meta,m.preview(root,data))
                with (self.base/f'{v}-{window}-review.zip').open('xb') as f:f.write(blob)

    def test_title_and_prompt_reject_invalid_format_or_warning(self):
        cases=[{'title':'OK'},{'title':'Remove "item"'},{'title':'Remove\\n'},{'title':'Remove '+('x'*50)},
               {'prompt':'Remove item? The remaining duration will be lost.'},
               {'prompt':'Remove %s now?'},{'prompt':'Remove %s %n? The remaining duration will be lost.'},
               {'prompt':'Remove %s %s? The remaining duration will be lost.'},
               {'prompt':'Remove %s "test"? The remaining duration will be lost.'},
               {'prompt':'Remove %s? The remaining duration will be retained.'}]
        for root in self.roots.values():
            for patch in cases:
                with self.subTest(patch=patch),self.assertRaises(ValueError):m.preview(root,req(root,'duration',**patch))

    def test_message_inset_bounds_and_types(self):
        for root in self.roots.values():
            for vals in ([9,12,12,38],[31,12,12,38],[12,9,12,38],[12,25,12,38],
                         [12,12,31,38],[12,12,12,34],[12,12,12,49],[12,12,True,38],
                         [12,12,12.0,38],[12,12,12],None):
                with self.subTest(vals=vals),self.assertRaises(ValueError):m.preview(root,req(root,'message',insets=vals))
            valid=m.preview(root,req(root,'message',insets=[30,24,30,48]))
            self.assertGreaterEqual(valid['new_rect'][2]-valid['new_rect'][0],100)
            self.assertGreaterEqual(valid['new_rect'][3]-valid['new_rect'][1],40)

    def test_noops_and_extra_fields(self):
        for root in self.roots.values():
            for data in (req(root,'duration',title=m.TITLE,prompt=m.PROMPT),
                         req(root,'message',insets=m.INSETS),
                         req(root,'message',source='arbitrary'),
                         req(root,'duration',apply=True),{'window':[]},{'window':'unknown'}):
                with self.subTest(data=data),self.assertRaises(ValueError):m.preview(root,data)

    def test_stale_source_dependency_and_review_hash(self):
        for root in self.roots.values():
            data=req(root,'duration')
            meta=m.preview(root,data)
            with self.assertRaisesRegex(ValueError,'dependencies changed'):m.preview(root,{**data,'dependency_hashes':{}})
            with self.assertRaisesRegex(ValueError,'dependencies changed'):m.preview(root,{**data,'sha256':'0'*64})
            with self.assertRaisesRegex(ValueError,'preview again'):m.archive(root,{'request':{**data,'title':'Remove effect'},'review_sha256':meta['review_sha256']})
            with self.assertRaises(ValueError):m.archive(root,{'request':data,'review_sha256':meta['review_sha256'],'apply':True})

    def test_unsupported_source_and_resource_change(self):
        root=self.roots['runtime']
        for rel,window in [(m.DURATION,'duration'),(m.MESSAGE,'message'),(m.MESSAGE,'duration'),(m.RESOURCES[1],'message')]:
            p=root/rel;old=p.read_bytes()
            try:
                p.write_bytes(old+b'\n// drift')
                with self.assertRaises(ValueError):m.description(root,window)
            finally:p.write_bytes(old)

    def test_cancel_handler_and_button_bytes_untouched(self):
        for root in self.roots.values():
            original=m.read(root,m.DURATION)
            candidate,_=m.plan(root,req(root,'duration'))
            handler=b'    virtual BOOL OnChildNotify(UINT message,UINT id,LRESULT* result)'
            i=original.index(handler);j=candidate.index(handler)
            self.assertEqual(original[i:],candidate[j:])
            self.assertIn(b'if(no){no->SetTitle("No");no->SetDefault(TRUE);no->SetFocus();}',candidate)
            original=m.read(root,m.MESSAGE)
            candidate,_=m.plan(root,req(root,'message'))
            start=b'\tswitch(m_nType)'
            self.assertEqual(original[original.index(start):],candidate[candidate.index(start):])
            self.assertIn(b'\tint y = m_rectClient.Height() - 30;',candidate)

    def test_lf_and_crlf_preserved(self):
        root=self.roots['runtime']
        for rel,window in ((m.DURATION,'duration'),(m.MESSAGE,'message')):
            p=root/rel;old=p.read_bytes()
            try:
                lf=old.replace(b'\r\n',b'\n');p.write_bytes(lf)
                data=req(root,window)
                candidate,meta=m.plan(root,data)
                self.assertEqual(candidate,expected(lf,window,data))
                self.assertNotIn(b'\r\n',candidate)
            finally:p.write_bytes(old)


if __name__=='__main__':
    unittest.main(verbosity=2)
