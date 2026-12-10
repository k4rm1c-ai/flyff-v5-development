"""One-worker actual checkout model-creator browser tests, retained evidence."""
import base64,io,json,os,re,subprocess,sys,threading,zipfile
from http.server import BaseHTTPRequestHandler,ThreadingHTTPServer
from pathlib import Path
from urllib.parse import urlsplit,parse_qs
import native_model_create as create
import native_model_materials as mat
from native_ui import sha
from test_model_blend import evidence,fixture,tree,blend_png,verify_zip
from test_model_cutout import HIGH,cutout_png,request as cutout_request

HERE=Path(__file__).resolve().parent
INDEX=(HERE/'index.html').read_bytes()
ASSETS={b'/app.css',*re.findall(rb'<script src="(/[^"]+)"',INDEX)}
POSTS={'/v2/model-create/preview','/v2/model-create/draft'}


def expected_request(mode,name,tex,art):
    req=cutout_request(mipmaps=mode!='opaque',cutout=mode=='cutout')
    req['name']=name;req['lods']=[HIGH]
    row=req['materials'][1];row['texture']=tex;row['png']=base64.b64encode(art).decode()
    if mode=='blend':row.update({'alpha_mode':'blend','blend_amount':192})
    return req


def run(mode):
    rt,base=evidence()
    work=base/('browser-'+mode);work.mkdir(exist_ok=False)
    root=fixture(rt,work/'resources');drafts=work/'drafts';drafts.mkdir(exist_ok=False)
    before=tree(root);calls=[]
    from test_model_mipmaps import png
    opaque=png();art=blend_png() if mode=='blend' else cutout_png() if mode=='cutout' else opaque
    (work/'input.obj').write_text(HIGH,encoding='utf-8',newline='\n')
    (work/'input.png').write_bytes(art);(work/'opaque.png').write_bytes(opaque)

    class Handler(BaseHTTPRequestHandler):
        def output(self,raw,mime,status=200):
            self.send_response(status);self.send_header('Content-Type',mime)
            self.send_header('Content-Length',str(len(raw)));self.send_header('Cache-Control','no-store');self.end_headers();self.wfile.write(raw)
        def respond(self,value,status=200):return self.output(json.dumps(value).encode(),'application/json',status)
        def log_message(self,*args):pass
        def do_GET(self):
            u=urlsplit(self.path);p=u.path;calls.append(('GET',p))
            try:
                if p=='/':return self.output(INDEX,'text/html; charset=utf-8')
                if p.encode() in ASSETS:return self.output((HERE/p[1:]).read_bytes(),'text/css' if p.endswith('.css') else 'text/javascript')
                if p=='/v2/stats':return self.respond({'count':len(before),'bytes':0,'workers':1,'roots':{}})
                if p=='/v2/model-create/textures':return self.respond(create.textures(root))
                if p=='/v2/model-create/archive':
                    raw,_=create.archive(parse_qs(u.query)['id'][0],root,drafts=drafts);return self.output(raw,'application/zip')
                return self.respond({'error':'Review-only fixture'},404)
            except (ValueError,OSError,KeyError,TypeError) as e:return self.respond({'error':str(e)},400)
        def do_POST(self):
            calls.append(('POST',self.path))
            if self.path not in POSTS:return self.respond({'error':'Review-only fixture'},404)
            try:
                size=int(self.headers['Content-Length'])
                if not 0<size<=6*1024*1024:raise ValueError('Fixture request size')
                data=json.loads(self.rfile.read(size))
                return self.respond(create.preview(data,root) if self.path.endswith('/preview') else create.draft(data,root,drafts=drafts))
            except (ValueError,OSError,KeyError,TypeError) as e:return self.respond({'error':str(e)},400)

    with ThreadingHTTPServer(('127.0.0.1',0),Handler) as server:
        port=server.server_address[1];assert port!=8767
        worker=threading.Thread(target=server.serve_forever,daemon=True);worker.start()
        try:
            env={**os.environ,'STUDIO_BLEND_URL':f'http://127.0.0.1:{port}','STUDIO_BLEND_BROWSER_EVIDENCE':str(work),'STUDIO_BLEND_MODE':mode}
            p=subprocess.run(['node',str(HERE/'test_model_blend_browser.cjs')],cwd=HERE,env=env,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,timeout=180)
            (work/'browser-tests.log').write_bytes(p.stdout)
            print(p.stdout.decode('utf-8',errors='replace'),flush=True);p.check_returncode()
        finally:
            server.shutdown();worker.join(5)
            (work/'fixture-http-calls.json').write_text(json.dumps(calls,indent=2),encoding='utf-8')
    result=json.loads((work/'browser-checks.json').read_bytes())
    assert len(result['checks'])==({'blend':17,'opaque':10,'mip':10,'cutout':10}[mode]) and not result['errors'],result
    name=result['qaName'];tex='tex_studio_blend_browser_'+mode+'.dds'
    actual=json.loads((drafts/result['id']/'manifest.json').read_bytes())
    expected=expected_request(mode,name,tex,art)
    assert actual['validation']['request']==expected,(actual['validation']['request'].keys(),expected.keys())
    zip_path=work/'browser-model-review.zip';assert Path(result['zip'])==zip_path
    blob=zip_path.read_bytes()
    _,plan,_,_,payloads=create._plan(expected,root)
    with zipfile.ZipFile(io.BytesIO(blob)) as z:
        assert z.testzip() is None
        meta=json.loads(z.read('manifest.json'))
        assert meta['validation']==plan and meta['files']==plan['files']
        assert all(z.read(p)==data and not (root/p).exists() for p,data in payloads.items())
        assert z.read('inputs/textures/'+tex[:-4]+'.png')==art
        assert z.read('inputs/lod0.obj').decode()==HIGH
    if mode=='blend':verify_zip(blob,root,expected)
    assert tree(root)==before and {p for method,p in calls if method=='POST'}==POSTS
    (work/'browser-verification.json').write_text(json.dumps({'mode':mode,'checks':len(result['checks']),'exact_zip_verified':True,'fixture_unchanged':True,'zip_sha256':sha(blob),'plan_sha256':plan['plan_sha256'],'deployment_routes_called':False},indent=2),encoding='utf-8')
    print('PASS independent exact browser ZIP replay and unchanged fixture; '+mode,flush=True)


if __name__=='__main__':
    if len(sys.argv)!=2 or sys.argv[1] not in ('opaque','mip','cutout','blend'):raise SystemExit('Choose one isolated mode')
    run(sys.argv[1])
