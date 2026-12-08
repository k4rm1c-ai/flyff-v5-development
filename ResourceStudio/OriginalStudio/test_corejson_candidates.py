"""Pinned CoreJson delta tests with the actual compiled native BundleGuard.
Everything written by this test is inside a temporary directory.
"""
from pathlib import Path
import concurrent.futures,hashlib,json,os,re,shutil,subprocess,sys,tempfile
HERE=Path(__file__).resolve().parent;sys.path.insert(0,str(HERE.parent))
import corejson_candidates as c,workspace as ws
ROOT=ws.ROOT
FIXTURES=[('items','II_WEA_HAN_HAND','dwCost'),('monsters','MI_AIBATT1','dwExpValue'),('skills','SI_VAG_ONE_CLEANHIT','dwAbilityMax'),('skill-levels','SA_CLEANHIT_L01','dwComboSkillTime')]
def require(ok,msg):
    if not ok:raise AssertionError(msg)
def reject(fn):
    try:fn()
    except (ValueError,OSError,KeyError,TypeError):return
    raise AssertionError('Unexpected accepted request')
def request(table,id,field):
    info=c.inspect(table,id);f=next(x for x in info['fields'] if x['label']==field and x['editable'])
    return {'table':table,'id':id,'sha256':info['sha256'],'changes':{field:f['value']+1}}
def guard_native(stage,pin):
    # Compile the actual guard header against the generated candidate
    # contract, not the installed binary or a mocked implementation.
    vc=Path(r'C:\Program Files\Microsoft Visual Studio\2026\BuildTools\VC\Auxiliary\Build\vcvars64.bat')
    require(vc.is_file(),'MSVC build environment unavailable')
    vendor=stage/'Source/Program/_Common/CoreJsonVendor'
    shutil.copytree(ROOT/'Source/Program/_Common/CoreJsonVendor/nlohmann',vendor/'nlohmann')
    (stage/'guard.cpp').write_text(r"""#define NOMINMAX
#include "Source/Program/_Common/CoreJsonVendor/BundleGuard.h"
#include <iostream>
int main(int argc,char** argv){
 if(argc!=3)return 2;
 try{auto bundle=FlyffBundle::stage(std::filesystem::path(argv[1]),argv[2]);
 std::cout<<"PASS native BundleGuard rows ";
 for(const auto& t:bundle.tables)std::cout<<t.at("rows").size()<<" ";
 std::cout<<std::endl;return 0;
 }catch(const std::exception& e){std::cerr<<e.what()<<std::endl;return 1;}
}
""",encoding='ascii')
    (stage/'compile.cmd').write_text('@echo off\ncall "'+str(vc)+'" >nul\ncl /nologo /std:c++17 /EHsc /W3 /O1 guard.cpp /Fe:guard.exe bcrypt.lib\nexit /b %errorlevel%\n',encoding='ascii')
    p=subprocess.run(['cmd.exe','/d','/c','compile.cmd'],cwd=stage,capture_output=True,text=True,encoding='utf-8',errors='replace',timeout=180)
    require(p.returncode==0,'Native guard build failed: '+p.stdout[-1400:]+p.stderr[-400:])
    cmd=[str(stage/'guard.exe'),str(stage/'Client/CoreJson'),pin]
    p=subprocess.run(cmd,cwd=stage,capture_output=True,text=True,encoding='utf-8',errors='replace',timeout=60)
    require(p.returncode==0 and 'PASS native BundleGuard' in p.stdout,'Native guard rejected candidate: '+p.stderr[-400:])
    q=stage/'Client/CoreJson/manifest.json';q.write_bytes(q.read_bytes()+b' ')
    bad=subprocess.run(cmd,cwd=stage,capture_output=True,text=True,encoding='utf-8',errors='replace',timeout=60)
    require(bad.returncode!=0 and 'manifest SHA256 mismatch' in bad.stderr,'Tampered manifest unexpectedly accepted')
    return p.stdout.strip()
def stage_fixture(stage,baseline,payload):
    for rel,b in {**baseline,**payload}.items():
        q=stage/rel;q.parent.mkdir(parents=True,exist_ok=True);q.write_bytes(b)
def test_table(table,id,field,stage):
    data=request(table,id,field);baseline,payload,m=c.prepare(data)
    require(m['candidate_gate_checks']==84 and len(payload)==10,'Candidate gate/file count mismatch')
    require(m['baseline_gate_checks']==84 and m['binary_rebuild_required'] and not m['native_engine_verified'],'Incorrect candidate state')
    name=c.TABLES[table];old=json.loads(baseline[c.runtime_paths(name)[0]]);new=json.loads(payload[c.runtime_paths(name)[0]])
    oldrows=old['rows'];newrows=new['rows'];require(len(oldrows)==len(newrows),'Row count drift')
    changed=[(a['symbol'],k) for a,b in zip(oldrows,newrows) for k in a['properties'] if a['properties'][k]!=b['properties'][k]]
    require(changed==[(id,m['changes'][0]['destination'])],'Unexpected runtime property changes')
    for a,b in zip(oldrows,newrows):require({k:v for k,v in a.items() if k!='properties'}=={k:v for k,v in b.items() if k!='properties'},'Unrelated runtime row metadata changed')
    require(all(c.sha(c.raw(ROOT,rel))==v for rel,v in m['dependencies'].items()),'Active dependency changed')
    stage_fixture(stage,baseline,payload)
    return m
def candidate_integrity():
    table,id,field=FIXTURES[1];data=request(table,id,field);baseline,payload,m=c.prepare(data)
    with tempfile.TemporaryDirectory(prefix='corejson-candidate-fixture-') as td:
        root=Path(td);stage_fixture(root,baseline,{})
        # Reuse the fixture candidate generator on a verified isolated copy.
        # numeric_definitions needs the remaining define headers for ID resolution.
        for p in (ROOT/'Source/resource').glob('define*.h'):
            q=root/'Source/resource'/p.name
            if not q.exists():q.parent.mkdir(parents=True,exist_ok=True);shutil.copyfile(p,q)
        result=c.create(data,root)
        rows=c.candidates(root);require(len(rows)==1 and rows[0]['intact'] and not rows[0]['stale'],'Candidate review identity failure')
        f=result['files'][0];p=c.root_dir(root)/result['id']/'files'/f['path'];p.write_bytes(p.read_bytes()+b'X')
        require(not c.candidates(root)[0]['intact'],'Tampered candidate not detected')
        p.write_bytes(payload[f['path']])
        # Changing an unedited dependency must also make this candidate stale.
        q=root/'Client/CoreJson/propSkill.txt.runtime.json';q.write_bytes(q.read_bytes()+b' ')
        require(c.candidates(root)[0]['stale'],'Unedited dependency drift not detected')
def guards():
    data=request(*FIXTURES[0])
    reject(lambda:c.prepare({**data,'sha256':'0'*64}))
    reject(lambda:c.prepare({**data,'changes':{'dwID':5}}))
    reject(lambda:c.prepare({**data,'changes':{'dwCost':True}}))
    reject(lambda:c.prepare({**data,'changes':{'dwPackMax':32768}}))
    info=c.inspect('items','II_DEFAULT')
    require(not any(x['editable'] for x in info['fields']),'Default item exposed as editable')
    q=c.inspect('skill-levels','SA_CLEANHIT_L01')
    require(not any(x['editable'] for x in q['fields'] if x['label']=='dwProbability'),'Sentinel probability exposed')
if __name__=='__main__':
    # Candidate parsing is memory intensive; stage sequentially and compile
    # two independent guards concurrently to stay within the owner's RAM.
    with tempfile.TemporaryDirectory(prefix='corejson-native-candidate-tests-') as td:
        stages=[]
        for i,f in enumerate(FIXTURES):
            stage=Path(td)/str(i);stage.mkdir()
            m=test_table(*f,stage);stages.append((f[0],stage,m['candidate_manifest_sha256']))
            print('PASS candidate',f[0],m['candidate_gate_checks'],'release gate checks',flush=True)
        def run(a):
            name,stage,pin=a;return name,guard_native(stage,pin)
        with concurrent.futures.ThreadPoolExecutor(max_workers=2) as pool:
            for n,result in pool.map(run,stages):print('PASS compiled guard + tamper rejection',n,result,flush=True)
    candidate_integrity();print('PASS candidate integrity and dependency drift',flush=True)
    guards();print('PASS numeric, identity and sentinel guards',flush=True)
    print('10/10 CoreJson candidate checks passed; four native guard builds; active game files unchanged.',flush=True)
