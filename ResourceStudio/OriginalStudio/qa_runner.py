"""Run the existing, fixed Studio regression suites; no game launch or SQL writes."""
from __future__ import annotations
import concurrent.futures,datetime,json,re,subprocess,sys,time
from pathlib import Path
import workspace as ws,promotion as pm

BASE='ResourceStudio/OriginalStudio'
REPORT='Build/Checks/OriginalStudioQA'
FULL=('test_studio.py','test_upgrade.py','test_native_editors.py','test_model_placement.py',
      'test_resource_deployment.py','test_animation_attachments.py','test_world_scene.py',
      'test_native_gameplay.py','test_management_center.py','test_release_review.py',
      'test_localization_assets.py','test_collection.py','test_event_settings.py',
      'test_character.py','test_multitile.py','test_coordinated_release.py',
      'test_ui_preview.py','test_asset_recovery.py','test_studio_actions.py','test_qa_runner.py','test_ui_edit.py','test_native_structure.py','test_terrain_surface.py','test_scenery_transfer.py','test_world_minimap.py','test_world_create.py','test_model_exchange.py','test_model_geometry.py','test_sfx_composition.py','test_sfx_playback.py','test_sfx_create.py','test_model_create.py','test_model_materials.py','test_model_replace.py')
GROUPS={'quick':('test_studio.py','test_studio_actions.py','test_qa_runner.py'),'full':FULL}
NOTE='Existing Studio fixture and read-only regression tests only. Does not install or launch the game, run connected gameplay QA, or mark gameplay cases accepted.'
def need(ok,msg):
    if not ok:raise ValueError(msg)
def count_checks(output):
    m=re.findall(r'(?m)\b(\d+)/(\d+)[^\r\n]*\bpassed\b',output,re.I)
    if m:return int(m[-1][0]) if m[-1][0]==m[-1][1] else None
    m=re.findall(r'(?m)^Ran (\d+) tests?\b',output)
    return int(m[-1]) if m else None
def run_one(root,name,runner):
    p=pm.safe(root,BASE+'/'+name);start=time.monotonic()
    try:
        x=runner([sys.executable,'-B',str(p)],cwd=p.parent,capture_output=True,text=True,
                 encoding='utf-8',errors='replace',timeout=150,creationflags=getattr(subprocess,'CREATE_NO_WINDOW',0))
        count=count_checks(x.stdout+'\n'+x.stderr)
        passed=x.returncode==0 and count is not None and count>0
        reason='' if passed else ('Nonzero test exit' if x.returncode else 'No successful test-count summary')
        row={'name':name,'passed':passed,'checks':count if passed else None,'exit_code':x.returncode,'reason':reason}
    except subprocess.TimeoutExpired:row={'name':name,'passed':False,'checks':None,'exit_code':None,'reason':'Suite timed out'}
    except OSError:row={'name':name,'passed':False,'checks':None,'exit_code':None,'reason':'Test process could not start'}
    return {**row,'seconds':round(time.monotonic()-start,2)}
def status(root=ws.ROOT):
    p=pm.check_chain(root,REPORT+'/latest.json',must_exist=False)
    latest=json.loads(p.read_bytes()) if p.is_file() else None
    return {'groups':[{'id':k,'suites':len(v)} for k,v in GROUPS.items()],
            'latest':latest,'note':NOTE}
def run(data,root=ws.ROOT,runner=subprocess.run,check=pm.offline):
    need(isinstance(data,dict) and set(data)=={'suite'} and isinstance(data['suite'],str) and data['suite'] in GROUPS,'Select Quick or Full Studio regression')
    group=data['suite'];names=GROUPS[group]
    with pm.operation(root):
        pm.verify_offline(root,check)
        start=time.monotonic()
        with concurrent.futures.ThreadPoolExecutor(max_workers=min(4,len(names))) as pool:
            rows=list(pool.map(lambda n:run_one(root,n,runner),names))
        pm.verify_offline(root,check)
        result={'suite':group,'utc':datetime.datetime.now(datetime.timezone.utc).isoformat(),
                'seconds':round(time.monotonic()-start,2),'suites':len(rows),'passed_suites':sum(r['passed'] for r in rows),
                'checks_passed':sum(r['checks'] or 0 for r in rows),'results':rows,'native_gameplay_verified':False,'note':NOTE}
        base=pm.check_chain(root,REPORT,must_exist=False,directory=True);base.mkdir(parents=True,exist_ok=True)
        pm.atomic_bytes(base/'latest.json',(json.dumps(result,indent=2)+'\n').encode())
        return result
