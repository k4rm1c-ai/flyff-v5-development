"""Run the actual checkout frontend and model-review codec on a temp root.

No legacy backend, live Studio routes, resource installation or game process
is involved. The fixture exposes only the model-review endpoints plus static
checkout assets; it cannot apply a resource or start a server program.
"""
import hashlib
import json
import os
import re
import subprocess
import tempfile
import threading
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from urllib.parse import parse_qs, urlsplit

import native_model_create as create
from test_model_mipmaps import fixture

HERE = Path(__file__).resolve().parent
INDEX = (HERE/'index.html').read_bytes()
ASSETS = {b'/app.css', *re.findall(rb'<script src="(/[^"]+)"', INDEX)}


def digest_tree(root):
    return {p.relative_to(root).as_posix(): hashlib.sha256(p.read_bytes()).hexdigest()
            for p in root.rglob('*') if p.is_file()}


def main():
    with tempfile.TemporaryDirectory(prefix='studio-mip-browser-') as temp:
        root = Path(temp)/'resources'
        root.mkdir()
        fixture(root)
        drafts = Path(temp)/'review-drafts'
        drafts.mkdir()
        baseline = digest_tree(root)
        calls = []

        class Handler(BaseHTTPRequestHandler):
            def output(self, raw, mime, status=200):
                self.send_response(status)
                self.send_header('Content-Type', mime)
                self.send_header('Content-Length', str(len(raw)))
                self.send_header('Cache-Control', 'no-store')
                self.end_headers()
                self.wfile.write(raw)

            def respond(self, value, status=200):
                self.output(json.dumps(value).encode(), 'application/json', status)

            def log_message(self, *args):
                pass

            def read_draft(self, uid):
                if not re.fullmatch(r'[a-f0-9]{16}', uid):
                    raise ValueError('Unknown fixture draft')
                return json.loads((drafts/uid/'manifest.json').read_bytes())

            def do_GET(self):
                u = urlsplit(self.path)
                path = u.path
                q = parse_qs(u.query)
                calls.append(('GET', path))
                try:
                    if path == '/':
                        return self.output(INDEX, 'text/html; charset=utf-8')
                    if path.encode() in ASSETS:
                        mime = 'text/css' if path.endswith('.css') else 'text/javascript'
                        return self.output((HERE/path[1:]).read_bytes(), mime)
                    if path == '/v2/stats':
                        return self.respond({'count': len(baseline), 'bytes': 0, 'workers': 1, 'roots': {}})
                    if path == '/v2/model-create/textures':
                        return self.respond(create.textures(root))
                    if path == '/v2/model-create/archive':
                        raw, name = create.archive(q['id'][0], root, drafts=drafts)
                        return self.output(raw, 'application/zip')
                    if path == '/v2/drafts':
                        return self.respond([self.read_draft(p.name) for p in drafts.iterdir() if p.is_dir()])
                    if path == '/v2/draft':
                        uid = q['id'][0]
                        return self.respond(create.review(root, drafts/uid, self.read_draft(uid)))
                    if path == '/v2/promotions':
                        return self.respond({'blocked': True, 'offline': True, 'history': [], 'supported': []})
                    return self.respond({'error': 'Not a fixture route'}, 404)
                except (OSError, ValueError, KeyError) as exc:
                    return self.respond({'error': str(exc)}, 400)

            def do_POST(self):
                calls.append(('POST', self.path))
                if self.path not in ('/v2/model-create/preview', '/v2/model-create/draft'):
                    return self.respond({'error': 'Review-only fixture'}, 404)
                try:
                    size = int(self.headers['Content-Length'])
                    if not 0 < size <= 6*1024*1024:
                        raise ValueError('Fixture request size')
                    data = json.loads(self.rfile.read(size))
                    result = create.preview(data, root) if self.path.endswith('/preview') else create.draft(data, root, drafts=drafts)
                    return self.respond(result)
                except (OSError, ValueError, KeyError) as exc:
                    return self.respond({'error': str(exc)}, 400)

        with ThreadingHTTPServer(('127.0.0.1', 0), Handler) as server:
            url = 'http://127.0.0.1:' + str(server.server_address[1])
            assert server.server_address[1] != 8767
            worker = threading.Thread(target=server.serve_forever, daemon=True)
            worker.start()
            try:
                for mips, cutout in (('0','0'), ('1','0'), ('0','1')):
                    env = {**os.environ, 'STUDIO_URL': url,
                           'STUDIO_MATERIAL_FIXTURE_ROOT': str(root),
                           'STUDIO_MATERIAL_DRAFT_ROOT': str(drafts),
                           'STUDIO_MATERIAL_MIP_TEST': mips, 'STUDIO_MATERIAL_CUTOUT_TEST': cutout}
                    subprocess.run(['node', str(HERE/'test_model_materials_browser.cjs')],
                                   env=env, cwd=HERE, check=True, timeout=180)
                    assert digest_tree(root) == baseline
                    assert not list(drafts.iterdir()), 'QA draft was not cleaned'
            finally:
                server.shutdown()
                worker.join(5)
        assert all(path in ('/v2/model-create/preview', '/v2/model-create/draft')
                   for method, path in calls if method == 'POST')
        print('PASS all three browser modes: all fixture resource hashes unchanged; exact QA drafts cleaned; no deployment endpoints', flush=True)


if __name__ == '__main__':
    main()
