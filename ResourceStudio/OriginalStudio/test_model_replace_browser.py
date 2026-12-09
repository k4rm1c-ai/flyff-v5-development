"""Exercise the actual Studio browser and review routes using synthetic models only.

Run in the deployed Studio or set STUDIO_TEST_BACKEND to a hash-matched
deployed Studio when the source checkout lacks its runtime profile.
"""
import os,sys,subprocess,tempfile,threading,json,zipfile,struct
from pathlib import Path
from http.server import ThreadingHTTPServer
from unittest.mock import patch
HERE=Path(__file__).resolve().parent
backend=os.environ.get('STUDIO_TEST_BACKEND')
if backend:sys.path.insert(0,backend)
import app
if backend:sys.path.pop(0)
from test_model_replace import RAW,FILE,HEADER,FACES,COLL,NAME
import native_model_create as create
import workspace as ws
import native_model_replace as replacement

class ReviewFixtureHandler(app.Handler):
    def do_POST(self):
        if self.path not in ('/v2/model/replace/preview','/v2/model/replace/archive'):
            return self.respond({'error':'Only review endpoints available in this fixture'},404)
        return super().do_POST()

def main():
    multi=os.environ.get('STUDIO_REPLACE_MULTI')=='1'
    raw=RAW
    obj='v 0 0 0\nv 2 0 0\nv 0 1 0\nvt 0 0\nvt 1 0\nvt 0 1\nf 1/1 2/2 3/3\n'
    if multi:
        hi=HEADER+'usemtl material_0\n'+FACES[0]+'\n'+FACES[2]+'\nusemtl material_1\n'+FACES[1]+'\n'+FACES[3]
        lo=HEADER+'usemtl material_0\n'+FACES[0]+'\nusemtl material_1\n'+FACES[1]
        labels=['material_0','material_1']
        raw=create.encode(NAME,[create.parse_obj(hi,material_names=labels),create.parse_obj(lo,material_names=labels),create.parse_obj(lo,material_names=labels)],COLL,['first.dds','second.dds'])
        obj=HEADER+'usemtl material_1\n'+FACES[1]+'\n'+FACES[2]+'\nusemtl material_0\n'+FACES[0]+'\n'
    if os.environ.get('STUDIO_REPLACE_AFFINE')=='1':
        import native_model as nm
        out=bytearray(raw)
        for o in nm.parse(raw,FILE,edit_detail=True)['objects']:
            struct.pack_into('<16f',out,o['edit_offsets']['bounds']-64,
                             0,2,0,0,-3,0,0,0,0,0,1,0,10,20,30,1)
        raw=bytes(out)
    if os.environ.get('STUDIO_REPLACE_EFFECTS')=='1':
        import native_model as nm
        out=bytearray(raw)
        for o in nm.parse(raw,FILE,edit_detail=True)['objects']:
            last=o['materials'][-1]
            block=last['name_offset']+4+last['name_length']+4
            for slot in range(len(o['blocks'])):
                struct.pack_into('<2i',out,block+136*slot+12,6 if slot==0 else 8,128 if slot==0 else 0)
        raw=bytes(out)
    with tempfile.TemporaryDirectory(prefix='studio-replace-browser-') as temp:
        root=Path(temp)
        paths=['Client/Model/'+FILE,'Server/Resource/Model/'+FILE]
        for rel in paths:
            p=root/rel;p.parent.mkdir(parents=True);p.write_bytes(raw)
        catalog=ws.Catalog(root);catalog.refresh()
        with ThreadingHTTPServer(('127.0.0.1',0),ReviewFixtureHandler) as server:
            host='127.0.0.1:'+str(server.server_address[1])
            archive=root/'browser-review.zip'
            env={**os.environ,'STUDIO_REPLACE_FIXTURE_URL':'http://'+host,'STUDIO_REPLACE_FIXTURE_ARCHIVE':str(archive)}
            with patch.multiple(app,HOST=host,CATALOG=catalog,HERE=HERE):
                thread=threading.Thread(target=server.serve_forever,daemon=True);thread.start()
                try:
                    subprocess.run(['node',str(HERE/'test_model_replace_browser.cjs')],env=env,check=True,timeout=180)
                finally:
                    server.shutdown();thread.join(5)
        expected,meta=replacement.plan(catalog,{'id':paths[0],'sha256':replacement.sha(raw),'group':0,'index':0,'obj':obj})
        with zipfile.ZipFile(archive) as z:
            assert json.loads(z.read('manifest.json'))==meta
            assert set(z.namelist())=={'manifest.json','README.txt',*('candidate/'+p for p in paths)}
            for rel in paths:
                assert z.read('candidate/'+rel)==expected
                assert (root/rel).read_bytes()==raw
        print('PASS exact browser ZIP manifest, paired candidate bytes and unchanged originals',flush=True)

if __name__=='__main__':main()
