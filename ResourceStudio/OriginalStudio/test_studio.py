"""Independent, read-only checks against canonical Original V5; isolated draft fixtures."""
import copy,sys,tempfile,concurrent.futures
from pathlib import Path
HERE=Path(__file__).resolve().parent;sys.path.insert(0,str(HERE.parent))
import workspace as w
from native_ui import Layout,sha
RAW=(w.ROOT/'Client/resdata.inc').read_bytes()
L=Layout(RAW)
def first():return copy.deepcopy(L.apps[0])
def bad(patch):
    try:L.patch(patch)
    except ValueError:return
    raise AssertionError('Invalid patch was accepted')
def check_records():
    assert len(L.apps)==206 and sum(len(a['controls']) for a in L.apps)==1559
    assert len(L.bykey)==len(L.apps)
def check_geometry():
    c=first()['controls'][0];v=c['rect'];v[0]+=1
    raw,meta=L.patch([{'key':c['key'],'rect':v}])
    n=Layout(raw)
    assert n.bykey[first()['key']]['controls'][0]['rect']==v and meta['applet_count']==206
    assert raw[:2]==RAW[:2] and raw.count(b'\r\0\n\0')==RAW.count(b'\r\0\n\0')
def check_title():
    a=first();out,_=L.patch([{'key':a['key'],'title':'State test'}])
    assert Layout(out).apps[0]['title']=='State test'
    assert out.decode('utf-16').count('State test')==1
def check_multirecord():
    a=first();c=a['controls'][0];out,_=L.patch([{'key':a['key'],'width':a['width']+16},{'key':c['key'],'title':'Fixture'}])
    n=Layout(out);assert n.apps[0]['width']==a['width']+16 and n.apps[0]['controls'][0]['title']=='Fixture'
def check_bounds():bad([{'key':first()['controls'][0]['key'],'rect':[-1,0,20,20]}])
def check_resize():bad([{'key':first()['key'],'width':16,'height':16}])
def check_unsupported():bad([{'key':first()['key'],'texture':'wrong.tga'}])
def check_duplicate():bad([{'key':first()['key'],'title':'A'},{'key':first()['key'],'title':'B'}])
def check_injection():bad([{'key':first()['key'],'title':'A\nAPP_FAKE'}])
def check_unknown():bad([{'key':'APP_FAKE:99','width':100}])
def check_noop():bad([{'key':first()['key'],'title':first()['title']}])
def check_types():bad([{'key':first()['key'],'width':True}])
def check_encodings():
    for enc,bom,text in [('utf-8',b'','hello\n'),('utf-16le',b'\xff\xfe','Hello Korean \ud55c\uae00\r\n'),('utf-8',b'\xef\xbb\xbf','text\r\n'),('cp949',b'','\uc548\ub155\r\n')]:
        raw=bom+text.encode(enc);t,e,b=w.decode_text(raw);assert b+t.encode(e)==raw
def check_privacy():
    for x in ['Database/Backups/x.bak','Database/Diagnostics/a.json','Server/Resource/PendingSavesV2/p.json','Server/Program/AccountServer/AccountServer.ini','Source/x/private_key.pem','Client/error.log']:
        assert w.restricted(x)
    assert not w.restricted('Client/resdata.inc')
def check_catalog():
    with tempfile.TemporaryDirectory() as td:
        root=Path(td);(root/'Client').mkdir();(root/'Client/hello.txt').write_text('test')
        (root/'Server').mkdir();(root/'Server/secret.ini').write_text('not visible')
        c=w.Catalog(root);s=c.refresh();assert s['count']==2 and c.search('hello')['total']==1
        assert c.inspect('Server/secret.ini')['mode']=='metadata' and 'text' not in c.inspect('Server/secret.ini')
        try:c.resolve('../secret')
        except ValueError:pass
        else:raise AssertionError('Traversal permitted')
def check_donor_parity():
    assert (w.ROOT/'Source/resource/resdata.inc').read_bytes()==RAW
    assert (w.ROOT/'Server/Resource/resdata.inc').read_bytes()!=RAW
checks=[check_records,check_geometry,check_title,check_multirecord,check_bounds,check_resize,check_unsupported,check_duplicate,check_injection,check_unknown,check_noop,check_types,check_encodings,check_privacy,check_catalog,check_donor_parity]
def run(f):
    f();return f.__name__
if __name__=='__main__':
    with concurrent.futures.ThreadPoolExecutor(max_workers=16) as pool:
        for name in pool.map(run,checks):print('PASS',name,flush=True)
    with tempfile.TemporaryDirectory() as td:
        w.DRAFTS=Path(td)
        c=first()['controls'][0];v=c['rect'];v[0]+=1
        result=w.ui_draft({'sha256':sha(RAW),'patches':[{'key':c['key'],'rect':v}]})
        assert len(result['files'])==2 and not result['runtime_modified']
        review=w.review_draft(result['id']);assert all(not f['stale'] and f['diff'] for f in review['files'])
        assert (w.ROOT/'Client/resdata.inc').read_bytes()==RAW
        try:w.ui_draft({'sha256':'0'*64,'patches':[{'key':c['key'],'rect':v}]})
        except ValueError:pass
        else:raise AssertionError('Stale hash accepted')
        print('PASS isolated paired draft export, diff and stale-source rejection',flush=True)
    print('17/17 checks passed; 16 workers; no native game file modified',flush=True)
