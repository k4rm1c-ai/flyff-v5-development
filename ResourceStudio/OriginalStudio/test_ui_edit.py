"""Focused new editor coverage; never modifies the active game."""
import copy,json,tempfile,unittest
from pathlib import Path
from unittest.mock import patch
import native_ui as n,ui_edit as u,ui_usage as usage,workspace as w,promotion as pm,native_change_review as review
ROOT=w.ROOT
RAW=(ROOT/'Client/resdata.inc').read_bytes()
DOC=n.Layout(RAW)
APP='APP_OPTION_SOUND:185'
KEY=APP+':2'
def spec(key=APP,fields=None,controls=None):return {'key':key,'fields':fields or {},'controls':controls or []}
def write(root,rel,raw):
    p=root/rel;p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(raw)
class StructuralUI(unittest.TestCase):
    def setUp(self):
        self.tmp=tempfile.TemporaryDirectory();self.root=Path(self.tmp.name);self.drafts=self.root/'drafts'
        for rel in pm.FILES:write(self.root,rel,RAW)
        for rel in ('Client/resdata.h','Source/resource/resdata.h'):write(self.root,rel,(ROOT/rel).read_bytes())
        write(self.root,'Source/Program/Fixture.cpp',b'void f(){ GetDlgItem(WIDC_TEXT1); GetDlgItem(WIDC_CONTROL1); }\n')
        write(self.root,'Server/Resource/resdata.inc',b'untouched')
    def tearDown(self):self.tmp.cleanup()
    def apply(self,changes):return u.apply(DOC,changes,self.root)
    def draft(self,changes):
        with patch.object(w,'DRAFTS',self.drafts):return w.ui_draft({'sha256':n.sha(RAW),'applets':changes},self.root)
    def test_all_native_fields_readable(self):
        self.assertEqual(len(DOC.apps),206)
        for a in DOC.apps:self.assertTrue(u.inspect(DOC,a['key'])['editable'],a['key'])
        self.assertEqual(sum(u.inspect(DOC,a['key'])['structural'] for a in DOC.apps),204)
    def test_multilingual_texture_style_geometry(self):
        s=spec('APP_STATE_CONFIRM:0',{'width':320,'texture':'WndTile02.tga','tile':1,'format':21,'labels':{'LANG_ENG':'Example','LANG_JAP':'Test JP'},'help':{'LANG_ENG':'Help text'}},[{'key':'APP_STATE_CONFIRM:0:1','fields':{'rect':[40,70,112,90],'style':'0x220011','texture':'','labels':{'LANG_ENG':'Accept'}}}])
        raw,meta=self.apply([s]);d=u.inspect(n.Layout(raw),s['key'])
        self.assertEqual(d['applet']['labels']['LANG_ENG'],'Example')
        self.assertEqual(d['applet']['help']['LANG_ENG'],'Help text')
        self.assertEqual(d['applet']['format'],21)
        self.assertEqual(d['controls'][s['key']+':1']['texture'],'')
        self.assertEqual(d['controls'][s['key']+':1']['rect'],[40,70,112,90])
        self.assertEqual(DOC.apps[1:],n.Layout(raw).apps[1:])
        self.assertTrue(meta['deployment_supported'])
    def test_native_text_button_alignment_exact_style_splice(self):
        key='APP_MONSTER_COLLECTION:205'; ck=key+':0'
        _,controls,_,_=u.field_meta(DOC,key); old=controls[ck]['values']['style']
        old_flags=int(old,0)
        self.assertEqual(old_flags&0x4000d,1)
        start,end=controls[ck]['spans']['style']
        for new in (hex(old_flags|0x80),str(old_flags|0x80)):
            raw,meta=self.apply([spec(key,controls=[{'key':ck,'fields':{'style':new}}])])
            self.assertEqual(raw,DOC.bom+(DOC.text[:start]+new+DOC.text[end:]).encode(DOC.enc))
            after=n.Layout(raw)
            self.assertEqual(int(after.bykey[key]['controls'][0]['style'],0)^old_flags,0x80)
            self.assertEqual(after.bykey[key]['controls'][1:],DOC.bykey[key]['controls'][1:])
            self.assertTrue(all((self.root/p).read_bytes()==RAW for p in pm.FILES))
    def test_remove_and_review_apply_undo(self):
        d=self.draft([spec(controls=[{'key':KEY,'delete':True}])])
        self.assertEqual(d['kind'],'Native UI layout')
        q=pm.preview({'id':d['id']},self.root,self.drafts)
        self.assertEqual(q['change_count'],1);self.assertEqual(q['changes'][0]['field'],'Control removed')
        tx=pm.apply({'id':d['id'],'confirm':'APPLY UI','review_sha256':q['review_sha256']},self.root,self.drafts,lambda:True)
        self.assertEqual(tx['state'],'applied')
        self.assertEqual(len(n.Layout((self.root/pm.FILES[0]).read_bytes()).bykey[APP]['controls']),8)
        self.assertEqual((self.root/'Server/Resource/resdata.inc').read_bytes(),b'untouched')
        r=pm.undo({'id':tx['id'],'confirm':'UNDO UI'},self.root,lambda:True)
        self.assertEqual(r['state'],'undone');self.assertTrue(all((self.root/p).read_bytes()==RAW for p in pm.FILES))
    def test_add_existing_id(self):
        available=usage.location(DOC,APP,self.root)['available_static_ids']
        self.assertTrue(available)
        c=u.inspect(DOC,APP)['controls'][KEY];c={**c,'id':available[0],'rect':[85,60,150,80]}
        d=self.draft([spec(controls=[{'key':'new:1','add':c}])])
        self.assertEqual(d['kind'],'Native UI layout')
        q=pm.preview({'id':d['id']},self.root,self.drafts)
        self.assertEqual(q['changes'][0]['field'],'Control added')
    def test_referenced_deletion_review_only(self):
        d=self.draft([spec(controls=[{'key':APP+':0','delete':True}])])
        self.assertEqual(d['kind'],'Native UI structural review')
        self.assertFalse(d['validation']['deployment_supported'])
        with self.assertRaises(ValueError):pm.preview({'id':d['id']},self.root,self.drafts)
    def test_new_id_header_review(self):
        c=u.inspect(DOC,APP)['controls'][KEY];c={**c,'id':'WIDC_STUDIO_FIXTURE_NEW','rect':[85,60,150,80]}
        d=self.draft([spec(controls=[{'key':'new:1','add':c}])])
        self.assertEqual(d['kind'],'Native UI structural review');self.assertEqual(len(d['files']),4)
        ids=d['validation']['proposed_control_ids'];self.assertIn('WIDC_STUDIO_FIXTURE_NEW',ids)
        h=(self.drafts/d['id']/'files/Client/resdata.h').read_bytes()
        self.assertIn(b'#define WIDC_STUDIO_FIXTURE_NEW ',h)
        self.assertEqual((self.root/'Client/resdata.h').read_bytes(),(ROOT/'Client/resdata.h').read_bytes())
    def test_identity_and_bounds_guards(self):
        for changes in ([spec(controls=[{'key':KEY,'fields':{'id':'WIDC_CONTROL1'}}])],[spec(controls=[{'key':KEY,'fields':{'rect':[-1,0,20,20]}}])],[spec(controls=[{'key':KEY,'fields':{'texture':'../bad.tga'}}])],[spec(controls=[{'key':KEY,'fields':{'labels':{'LANG_ENG':'bad\ninjection'}}}])]):
            with self.assertRaises(ValueError):self.apply(changes)
        with self.assertRaises(ValueError):self.apply([spec('APP_INVENTORY:113',controls=[{'key':'APP_INVENTORY:113:0','delete':True}])])
    def test_exact_replay_and_tamper_rejection(self):
        raw,m=self.apply([spec(controls=[{'key':KEY,'delete':True}])]);self.assertEqual(u.replay(RAW,raw,m['ui_edit_v2'],self.root)['removed_controls'],1)
        with self.assertRaises(ValueError):u.replay(RAW,raw+b'X',m['ui_edit_v2'],self.root)
        write(self.root,'Source/Program/Fixture.cpp',b'void f(){ GetDlgItem(WIDC_CONTROL3); }\n')
        with self.assertRaises(ValueError):u.replay(RAW,raw,m['ui_edit_v2'],self.root)
    def test_real_usage_and_runtime_windows(self):
        self.assertEqual(usage.location(DOC,'APP_COMM_ITEM:77',ROOT)['shortcut'],'J')
        self.assertEqual(usage.location(DOC,'APP_STATUS:94',ROOT)['shortcut'],'T')
        self.assertTrue(any(x['name']=='Element Change' for x in usage.runtime_locations(ROOT)))
    def test_preview_and_full_text_draft(self):
        s=spec(controls=[{'key':KEY,'delete':True}])
        p=u.preview(DOC,{'sha256':n.sha(RAW),'applet':s},ROOT)
        self.assertEqual(len(p['appearance']['controls']),8)
        self.assertNotIn(KEY,[c['key'] for c in p['appearance']['controls']])
        cat=w.Catalog(self.root);f=self.root/pm.FILES[0];cat.byid[pm.FILES[0]]=cat._row(pm.FILES[0],f.stat())
        text=w.decode_text(RAW)[0].replace('Change State','State test',1)
        with patch.object(w,'DRAFTS',self.drafts):d=w.text_draft(cat,{'id':pm.FILES[0],'sha256':n.sha(RAW),'text':text})
        self.assertEqual(d['kind'],'Native UI full-text review');self.assertEqual(len(d['files']),2)
        self.assertEqual(f.read_bytes(),RAW)
    def test_control_order_and_mixed_fields(self):
        key='APP_OPTION_SOUND:185';a=DOC.bykey[key];order=[c['key'] for c in a['controls']]
        order.remove(KEY);order.append(KEY)
        spec_={'key':key,'fields':{},'controls':[{'key':KEY,'fields':{'labels':{'LANG_ENG':'Layer fixture'}}}],'order':order}
        raw,meta=self.apply([spec_]);self.assertTrue(meta['deployment_supported']);self.assertGreater(meta['reordered_controls'],0)
        d=n.Layout(raw);self.assertEqual(d.bykey[key]['controls'][-1]['title'],'Layer fixture')
        self.assertEqual(u.replay(RAW,raw,meta['ui_edit_v2'],self.root)['reordered_controls'],meta['reordered_controls'])
        q=u.preview(DOC,{'sha256':n.sha(RAW),'applet':spec_},ROOT)
        self.assertEqual([c['key'] for c in q['appearance']['controls']],order)
        for bad in (order[:-1],order[:-1]+[order[0]]):
            with self.assertRaises(ValueError):self.apply([{**spec_,'order':bad}])
    def test_protected_order_requires_review(self):
        a=DOC.apps[0];keys=[c['key'] for c in a['controls']]
        raw,m=self.apply([{'key':a['key'],'fields':{},'controls':[],'order':list(reversed(keys))}])
        self.assertFalse(m['deployment_supported'])
        with self.assertRaises(ValueError):u.replay(RAW,raw,m['ui_edit_v2'],self.root)
    def test_window_lifecycle_and_header_proposal(self):
        key='APP_STATE_CONFIRM:0';ed=u.inspect(DOC,key)
        v={**ed['applet'],'id':'APP_STUDIO_TEST_WINDOW','controls':[ed['controls'][key+':1']]}
        create={'key':'draft:1','create':v}
        raw,m=self.apply([create])
        self.assertFalse(m['deployment_supported']);self.assertEqual(m['added_windows'],1)
        self.assertEqual(n.Layout(raw).apps[-1]['id'],v['id'])
        self.assertTrue(raw.startswith(RAW));self.assertIn(v['id'],m['missing_ids'])
        d=self.draft([create]);self.assertEqual(d['kind'],'Native UI structural review');self.assertEqual(len(d['files']),4)
        h=(self.drafts/d['id']/'files/Client/resdata.h').read_bytes()
        self.assertIn(b'#define APP_STUDIO_TEST_WINDOW ',h)
        with self.assertRaises(ValueError):pm.preview({'id':d['id']},self.root,self.drafts)
        raw,m=self.apply([create,{'key':key,'delete_window':True}])
        self.assertEqual(len(n.Layout(raw).apps),206);self.assertEqual(m['removed_windows'],1)
        self.assertNotIn(key,[a['key'] for a in n.Layout(raw).apps])
        self.assertFalse(m['deployment_supported'])
        with self.assertRaises(ValueError):self.apply([{'key':'draft:1','create':{**v,'id':'APP_STATE_CONFIRM'}}])
        with self.assertRaises(ValueError):self.apply([{'key':'APP_INVENTORY:113','delete_window':True}])
        with self.assertRaises(ValueError):self.apply([create,{'key':'draft:2','create':v}])
if __name__=='__main__':unittest.main(verbosity=2)
