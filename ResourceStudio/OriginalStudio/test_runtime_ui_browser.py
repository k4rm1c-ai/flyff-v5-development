"""Actual checkout layout editor with isolated runtime-source review routes.

The fixtures expose no active resource, source-edit, launch or apply routes.
Retain browser ZIPs, logs and profile for checkpointed cleanup.
"""
import json
import os
import re
import subprocess
import threading
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from urllib.parse import urlsplit

import runtime_ui_review as review
import ui_usage
from test_runtime_ui_browser_review import evidence, fixture, archive_check, CHECKOUT

HERE=Path(__file__).resolve().parent
INDEX=(HERE/'index.html').read_bytes()
ASSETS={b'/app.css', *re.findall(rb'<script src="(/[^"]+)"',INDEX)}
POSTS={'/v2/ui/runtime-review','/v2/ui/runtime-review/archive'}


def run_variant(base,original):
    base.mkdir(exist_ok=False)
    root=base/'resources'
    target=fixture(root,original)
    revision=review.describe(original)['source_revision']
    locations=ui_usage.runtime_locations(root)
    assert len(locations)==1 and locations[0]['name']=='Element Change'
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
            try:
                if path=='/':
                    return self.output(INDEX,'text/html; charset=utf-8')
                if path.encode() in ASSETS:
                    mime='text/css' if path.endswith('.css') else 'text/javascript'
                    return self.output((HERE/path[1:]).read_bytes(),mime)
                if path=='/v2/stats':
                    return self.respond({'count':1,'bytes':len(original),'workers':1,'roots':{}})
                if path=='/v2/ui':
                    return self.respond({'sha256':'isolated','rows':[],'controls':0,'runtime_windows':locations})
                if path=='/v2/ui/runtime-review':
                    return self.respond(review.inspect_runtime(root))
                return self.respond({'error':'Review-only fixture'},404)
            except (ValueError,OSError,KeyError,TypeError) as exc:
                return self.respond({'error':str(exc)},400)

        def do_POST(self):
            calls.append(('POST',self.path))
            if self.path not in POSTS:
                return self.respond({'error':'Review-only fixture'},404)
            try:
                size=int(self.headers['Content-Length'])
                if not 0<size<=65536:
                    raise ValueError('Fixture request size')
                data=json.loads(self.rfile.read(size))
                if self.path.endswith('/archive'):
                    return self.output(review.archive_runtime(root,data),'application/zip')
                return self.respond(review.preview_runtime(root,data))
            except (ValueError,OSError,KeyError,TypeError) as exc:
                return self.respond({'error':str(exc)},400)

    with ThreadingHTTPServer(('127.0.0.1',0),Handler) as server:
        port=server.server_address[1]
        assert port!=8767
        worker=threading.Thread(target=server.serve_forever,daemon=True)
        worker.start()
        try:
            env={**os.environ,'STUDIO_RUNTIME_UI_URL':f'http://127.0.0.1:{port}',
                 'STUDIO_RUNTIME_UI_BROWSER_EVIDENCE':str(base),'STUDIO_RUNTIME_UI_REVISION':revision}
            p=subprocess.run(['node',str(HERE/'test_runtime_ui_browser.cjs')],
                             env=env,cwd=HERE,stdout=subprocess.PIPE,
                             stderr=subprocess.STDOUT,timeout=180)
            with (base/'browser-tests.log').open('xb') as f:f.write(p.stdout)
            print(p.stdout.decode('utf-8',errors='replace'),flush=True)
            p.check_returncode()
        finally:
            server.shutdown()
            worker.join(5)
            with (base/'fixture-http-calls.json').open('x',encoding='utf-8') as f:
                json.dump(calls,f,indent=2)
    result=json.loads((base/'browser-checks.json').read_bytes())
    assert len(result['checks'])==15 and not result['errors']
    zip_path=base/'browser-source-review.zip'
    assert Path(result['zip'])==zip_path
    m=archive_check(zip_path.read_bytes(),original,'confirm',118,232)
    assert target.read_bytes()==original and {p for method,p in calls if method=='POST'}==POSTS
    with (base/'browser-verification.json').open('x',encoding='utf-8') as f:
        json.dump({'checks':len(result['checks']),'revision':revision,'source_sha256':review.sha(original),
                   'verified_zip':str(zip_path),'review_sha256':m['review_sha256'],
                   'source_unchanged':True,'deployment_routes_called':False},f,indent=2)
    print('PASS independent exact browser ZIP readback; original unchanged; '+revision,flush=True)


def main():
    rt,base=evidence()
    run_variant(base/'browser-direct',review.read_runtime(rt))
    run_variant(base/'browser-factory',review.read_checkout(CHECKOUT))


if __name__=='__main__':
    main()
