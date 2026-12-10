"""Isolated actual checkout UI for modal source reviews; one variant per worker."""
import json
import os
import re
import subprocess
import sys
import threading
from http.server import BaseHTTPRequestHandler,ThreadingHTTPServer
from pathlib import Path
from urllib.parse import urlsplit,parse_qs

import runtime_modal_review as modal
import ui_usage
from test_runtime_modal_review import evidence,fixture,snapshot,req,verify_archive

HERE=Path(__file__).resolve().parent
INDEX=(HERE/'index.html').read_bytes()
ASSETS={b'/app.css',*re.findall(rb'<script src="(/[^"]+)"',INDEX)}
POSTS={'/v2/ui/runtime-modal','/v2/ui/runtime-modal/archive'}


def run(variant):
    runtime,evidence_root=evidence()
    base=evidence_root/('browser-'+variant)
    base.mkdir(exist_ok=False)
    root=fixture(runtime,base/'resources',variant)
    before=snapshot(root)
    locations=ui_usage.runtime_locations(root)
    assert {v['name'] for v in locations}=={'Duration removal confirmation','Message boxes (dynamic children)'},locations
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
            url=urlsplit(self.path);path=url.path
            calls.append(('GET',path))
            try:
                if path=='/':return self.output(INDEX,'text/html; charset=utf-8')
                if path.encode() in ASSETS:
                    return self.output((HERE/path[1:]).read_bytes(),'text/css' if path.endswith('.css') else 'text/javascript')
                if path=='/v2/stats':return self.respond({'count':len(before),'bytes':sum(map(len,before.values())),'workers':1,'roots':{}})
                if path=='/v2/ui':return self.respond({'sha256':'isolated','rows':[],'controls':0,'runtime_windows':locations})
                if path=='/v2/ui/runtime-modal':return self.respond(modal.description(root,parse_qs(url.query)['window'][0]))
                return self.respond({'error':'Review-only fixture'},404)
            except (ValueError,OSError,KeyError,TypeError) as exc:return self.respond({'error':str(exc)},400)

        def do_POST(self):
            calls.append(('POST',self.path))
            if self.path not in POSTS:return self.respond({'error':'Review-only fixture'},404)
            try:
                size=int(self.headers['Content-Length'])
                if not 0<size<=65536:raise ValueError('Fixture request size')
                data=json.loads(self.rfile.read(size))
                if self.path.endswith('/archive'):return self.output(modal.archive(root,data),'application/zip')
                return self.respond(modal.preview(root,data))
            except (ValueError,OSError,KeyError,TypeError) as exc:return self.respond({'error':str(exc)},400)

    with ThreadingHTTPServer(('127.0.0.1',0),Handler) as server:
        port=server.server_address[1];assert port!=8767
        worker=threading.Thread(target=server.serve_forever,daemon=True);worker.start()
        try:
            env={**os.environ,'STUDIO_MODAL_URL':f'http://127.0.0.1:{port}','STUDIO_MODAL_BROWSER_EVIDENCE':str(base),'STUDIO_MODAL_REVISION':variant}
            result=subprocess.run(['node',str(HERE/'test_runtime_modal_browser.cjs')],env=env,cwd=HERE,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,timeout=180)
            with (base/'browser-tests.log').open('xb') as f:f.write(result.stdout)
            print(result.stdout.decode('utf-8',errors='replace'),flush=True);result.check_returncode()
        finally:
            server.shutdown();worker.join(5)
            with (base/'fixture-http-calls.json').open('x',encoding='utf-8') as f:json.dump(calls,f,indent=2)
    result=json.loads((base/'browser-checks.json').read_bytes())
    assert len(result['checks'])==21 and not result['errors'],result
    verified={}
    for window in ('duration','message'):
        zip_path=base/(window+'-browser-review.zip')
        assert Path(result['zips'][window])==zip_path
        meta=verify_archive(zip_path.read_bytes(),root,window,req(root,window))
        verified[window]={'path':str(zip_path),'review_sha256':meta['review_sha256'],'candidate_sha256':meta['candidate_sha256']}
    assert snapshot(root)==before
    assert {p for method,p in calls if method=='POST'}==POSTS
    with (base/'browser-verification.json').open('x',encoding='utf-8') as f:
        json.dump({'checks':len(result['checks']),'revision':variant,'verified':verified,
                   'source_and_resources_unchanged':True,'deployment_routes_called':False},f,indent=2)
    print('PASS both independently verified browser ZIPs; exact fixture source and resource bytes unchanged; '+variant,flush=True)


if __name__=='__main__':
    if len(sys.argv)!=2 or sys.argv[1] not in ('runtime','checkout'):raise SystemExit('Choose runtime or checkout fixture')
    run(sys.argv[1])
