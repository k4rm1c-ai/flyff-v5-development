"""Canonical read-only cross-editor HTTP smoke and safety checks.

Run while Original Studio is serving its local canonical project.
No live writes, builds, database mutations, or game launches.
"""
import hashlib,json,urllib.request,urllib.error,os,unittest
from pathlib import Path
from urllib.parse import urlencode
import workspace as ws
BASE=os.environ.get('STUDIO_URL','http://127.0.0.1:8767')
ROOT=ws.ROOT
WORLD='Client/World/WdMadrigal/WdMadrigal.rgn'
TILE='Client/World/WdMadrigal/WdMadrigal13-06.lnd'
def request(path,query=None,data=None,status=200,origin=True,raw=False):
    headers={'Content-Type':'application/json'}
    if origin:headers['Origin']=BASE
    url=BASE+path+('?' + urlencode(query) if query else '')
    r=urllib.request.Request(url,data=None if data is None else json.dumps(data).encode(),headers=headers)
    try:
        with urllib.request.urlopen(r,timeout=90) as f:code=f.status;value=f.read()
    except urllib.error.HTTPError as e:
        with e:code=e.code;value=e.read()
    if code!=status:raise AssertionError(f'{path}: HTTP {code} expected {status}')
    return value if raw else json.loads(value)
class IntegratedStudioTests(unittest.TestCase):
    def test_overview(self):
        d=request('/v2/stats');self.assertGreater(d['count'],10000);self.assertEqual(d['workers'],16)
    def test_ui(self):
        d=request('/v2/ui');self.assertEqual((len(d['rows']),d['controls']),(206,1559))
        a=request('/v2/ui/applet',{'key':'APP_VOICE_CHAT:204'})
        self.assertEqual(a['applet']['title'],'Voice Chat')
        self.assertEqual(a['appearance']['insets'],[4,22,8,10])
    def test_corejson_tables(self):
        for table in ('items','monsters','skills','skill-levels'):
            d=request('/v2/corejson/records',{'table':table,'page':1})
            self.assertGreater(d['total'],0);self.assertTrue(d['rows'])
    def test_gameplay_domains(self):
        for domain in ('quests','npcs','drops','events','settings'):
            rows=request('/v2/gameplay/sources',{'domain':domain})
            r=next(x for x in rows if x['available'])
            d=request('/v2/gameplay/records',{'domain':domain,'name':r['name'],'page':1})
            self.assertGreater(d['total'],0);self.assertTrue(d['rows'])
    def test_world_inventory(self):
        d=request('/v2/worlds');self.assertEqual(len(d),5)
        self.assertEqual(sum(x['tiles'] for x in d),1000)
        self.assertEqual(sum(x['spawns'] for x in d),829)
    def test_world_records(self):
        d=request('/v2/world',{'id':WORLD})
        self.assertEqual((d['width'],d['height'],len(d['spawns']),len(d['tiles'])),(15360,15360,599,900))
    def test_terrain(self):
        d=request('/v2/terrain',{'id':TILE})
        self.assertEqual((d['grid'],len(d['heights']),len(d['flags'])),(129,16641,16641))
    def test_connected_terrain(self):
        d=request('/v2/multitile',{'world':WORLD,'x':13,'z':6})
        self.assertEqual((len(d['tiles']),len(d['seams'])),(9,12))
    def test_world_scene(self):
        d=request('/v2/world-scene',{'id':TILE})
        self.assertGreater(d['rendered_instances'],0);self.assertTrue(d['dynamic']);self.assertTrue(d['spawns'])
    def test_placements(self):
        d=request('/v2/placement',{'id':WORLD.replace('.rgn','.dyo')})
        self.assertEqual(len(d['rows']),128)
    def test_model(self):
        d=request('/v2/model',{'id':'Client/Model/Item_weaSwoWooden.o3d'})
        self.assertEqual(d['version'],20);self.assertTrue(d['objects'][0]['indices'])
    def test_character_rigs(self):
        for sex in ('male','female'):
            d=request('/v2/character/options',{'sex':sex});self.assertEqual(d['bones'],30)
            self.assertTrue(d['default_clip'] in d['clips'])
    def test_effect(self):
        d=request('/v2/motion-fx',{'id':'Client/SFX/cure.sfx'})
        self.assertEqual((d['part_count'],d['key_count']),(8,23))
    def test_texture_and_copies(self):
        rel='Client/Theme/Default/ButtYes.tga'
        d=request('/v2/file',{'id':rel});self.assertEqual((d['width'],d['height']),(288,20))
        c=request('/v2/asset/copies',{'id':rel});self.assertTrue(c['matched'])
        self.assertTrue(request('/v2/ui/sprite',{'name':'ButtYes.tga','frames':4,'state':1},raw=True).startswith(b'\x89PNG'))
    def test_audio(self):
        rows=request('/v2/files',{'q':'InfClick.wav','root':'Client'})['rows']
        self.assertTrue(rows)
    def test_collection(self):
        d=request('/v2/collection/catalog')['summary'];self.assertEqual((d['stages'],d['pets'],d['icons_available']),(78,82,82))
    def test_events(self):
        d=request('/v2/event-climate');self.assertEqual(len(d['weather']),7);self.assertEqual(d['moon'],{'min':60,'max':180})
    def test_localization(self):
        d=request('/v2/localization/records',{'q':'TID_APP_NAVIGATOR'})
        self.assertGreaterEqual(d['total'],1);self.assertEqual(d['all_records'],1238)
    def test_source(self):
        d=request('/v2/management/source');self.assertGreater(d['source_files'],100)
        self.assertTrue(d['owners'])
    def test_database_metadata(self):
        d=request('/v2/management/database',{'database':'CHARACTER_01_DBF'})
        self.assertTrue(d['read_only']);self.assertTrue(d['objects'])
    def test_build_inventory(self):
        d=request('/v2/management/build');self.assertEqual(len(d['programs']),10)
        self.assertTrue(all(x['manifest_match'] for x in d['programs']))
        self.assertTrue(request('/v2/release')['activation']['verified'])
        self.assertFalse(d['install_supported'])
    def test_release_gate(self):
        d=request('/v2/release');self.assertFalse(d['ready']);self.assertTrue(d['blockers'])
        self.assertEqual(d['activation']['matched'],13);self.assertTrue(d['guard']['offline']);self.assertFalse(d['guard']['blocked'])
        self.assertEqual(d['journals'],{'PendingSaves':0,'PendingSavesV2':0})
    def test_qa_register(self):
        d=request('/v2/management/qa');self.assertEqual((d['total'],d['deferred'],d['game_checkpoint_files']),(116,2,398))
    def test_release_plan(self):
        d=request('/v2/coordinated-release/plan',data={'drafts':[]})
        self.assertEqual(d['program_count'],10);self.assertEqual(d['package_file_count'],14);self.assertFalse(d['install_ready'])
    def test_protected_configuration(self):
        d=request('/v2/file',{'id':'Client/VoiceRelay.ini'})
        self.assertEqual(d['mode'],'metadata');self.assertTrue(d['protected']);self.assertNotIn('text',d)
    def test_path_traversal(self):
        self.assertIn('error',request('/v2/file',{'id':'../outside'},status=400))
    def test_cross_origin_write_guard(self):
        self.assertIn('error',request('/v2/ui/validate',data={},origin=False,status=403))
    def test_stale_ui_guard(self):
        self.assertIn('error',request('/v2/ui/validate',data={'sha256':'0'*64,'patches':[]},status=400))
    def test_no_draft_apply(self):
        self.assertIn('error',request('/v2/deploy/apply',data={'id':'0'*16,'confirm':'WRONG'},status=400))
    def test_server_control_state(self):
        d=request('/v2/control');self.assertFalse(d['neuz_open']);self.assertFalse(d['all_seven_running']);self.assertFalse(d['gameplay_verified'])
if __name__=='__main__':unittest.main(verbosity=2)
