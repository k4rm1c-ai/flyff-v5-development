"""Run checkout UI against isolated pinned Original registry fixtures.
Retain browser profile, downloads, logs and fixture for verified cleanup.
No deployment or native engine routes are available.
"""
import json
import os
import re
import subprocess
import threading
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from urllib.parse import urlsplit

import native_model_create as create
import native_model_registration as registration
from test_model_registration import evidence, fixture, tree, verify_zip

HERE=Path(__file__).resolve().parent
INDEX=(HERE/'index.html').read_bytes()
ASSETS={b'/app.css', *re.findall(rb'<script src="(/[^"]+)"',INDEX)}
POSTS={'/v2/model-create/preview','/v2/model-create/draft',
       '/v2/model-create/registration-review','/v2/model-create/registration-archive'}


def main():
    runtime,base=evidence()
    work=base/'browser-run'
    work.mkdir(exist_ok=False)
    root=work/'resources'
    fixture(runtime,root)
    drafts=work/'drafts'
    drafts.mkdir()
    baseline=tree(root)
    calls=[]

    class Handler(BaseHTTPRequestHandler):
        def output(self,raw,mime,status=200):
            self.send_response(status)
            self.send_header('Content-Type',mime)
            self.send_header('Content-Length',str(len(raw)))
            self.send_header('Cache-Control','no-store')
            self.end_headers()
            self.wfile.write(raw)

        def respond(self,value,status=200):
            self.output(json.dumps(value).encode(),'application/json',status)

        def log_message(self,*args):
            pass

        def do_GET(self):
            path=urlsplit(self.path).path
            calls.append(('GET',path))
            if path=='/':
                return self.output(INDEX,'text/html; charset=utf-8')
            if path.encode() in ASSETS:
                mime='text/css' if path.endswith('.css') else 'text/javascript'
                return self.output((HERE/path[1:]).read_bytes(),mime)
            if path=='/v2/stats':
                return self.respond({'count':len(baseline),'bytes':0,'workers':1,'roots':{}})
            if path=='/v2/model-create/textures':
                return self.respond(create.textures(root))
            return self.respond({'error':'Review-only fixture'},404)

        def do_POST(self):
            calls.append(('POST',self.path))
            if self.path not in POSTS:
                return self.respond({'error':'Review-only fixture'},404)
            try:
                size=int(self.headers['Content-Length'])
                if not 0<size<=6*1024*1024:
                    raise ValueError('Fixture request size')
                data=json.loads(self.rfile.read(size))
                if self.path.endswith('/preview'):
                    return self.respond(create.preview(data,root))
                if self.path.endswith('/draft'):
                    return self.respond(create.draft(data,root,drafts=drafts))
                if self.path.endswith('/registration-review'):
                    return self.respond(registration.preview(data,root,drafts=drafts))
                raw,_=registration.archive(data,root,drafts=drafts)
                return self.output(raw,'application/zip')
            except (OSError,ValueError,KeyError) as exc:
                return self.respond({'error':str(exc)},400)

    with ThreadingHTTPServer(('127.0.0.1',0),Handler) as server:
        port=server.server_address[1]
        assert port!=8767
        worker=threading.Thread(target=server.serve_forever,daemon=True)
        worker.start()
        try:
            env={**os.environ,'STUDIO_REGISTRATION_URL':f'http://127.0.0.1:{port}',
                 'STUDIO_REGISTRATION_BROWSER_EVIDENCE':str(work)}
            p=subprocess.run(['node',str(HERE/'test_model_registration_browser.cjs')],
                             env=env,cwd=HERE,stdout=subprocess.PIPE,
                             stderr=subprocess.STDOUT,timeout=180)
            with (work/'browser-tests.log').open('xb') as f:f.write(p.stdout)
            print(p.stdout.decode('utf-8',errors='replace'),flush=True)
            p.check_returncode()
        finally:
            server.shutdown()
            worker.join(5)
            with (work/'fixture-http-calls.json').open('x',encoding='utf-8') as f:
                json.dump(calls,f,indent=2)
    report=json.loads((work/'browser-checks.json').read_bytes())
    assert len(report['checks'])==11 and not report['errors']
    ds=list(drafts.iterdir())
    assert len(ds)==1 and ds[0].is_dir()
    doc=json.loads((ds[0]/'manifest.json').read_bytes())
    zip_path=work/'browser-registration-review.zip'
    assert Path(report['zip'])==zip_path
    meta=verify_zip(zip_path.read_bytes(),root,doc['id'],report['qaName'])
    assert tree(root)==baseline
    assert {p for m,p in calls if m=='POST'}==POSTS
    with (work/'browser-verification.json').open('x',encoding='utf-8') as f:
        json.dump({'checks':len(report['checks']),'verified_zip':str(zip_path),
                   'registry_records':meta['candidate_records'],'id':meta['candidate_object_id'],
                   'resources_unchanged':True,'deployment_routes_called':False},f,indent=2)
    print('PASS independent ZIP replay, all fixture resource hashes unchanged, review-only routes; evidence retained',flush=True)


if __name__=='__main__':
    main()
