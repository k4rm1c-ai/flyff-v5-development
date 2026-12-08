"""Control-center adapter tests. All writes and native tool invocations are fixtures."""
from pathlib import Path
import tempfile,unittest,subprocess,json,sys
from unittest.mock import patch
sys.path.insert(0,str(Path(__file__).resolve().parent.parent))
import studio_actions as a,workspace as ws,promotion as pm,release_review as rr
import test_coordinated_release as cr
import test_management_center as mc
from native_ui import sha
ROOT=ws.ROOT
def ok(stdout=''):return subprocess.CompletedProcess([],0,stdout,'')
def put(root,rel,b):return cr.put(root,rel,b)
def fake_audit(root):
    return {'checks':[{'passed':True}],'manifest_fingerprints':{rr.pc.MANIFEST:rr.read_hash(root,rr.pc.MANIFEST),rr.ACTIVATION:rr.read_hash(root,rr.ACTIVATION)},
        'source_audit':{'source_matches_build':True}}
class Actions(unittest.TestCase):
    def setUp(self):
        self.tmp=tempfile.TemporaryDirectory();self.root=Path(self.tmp.name)
        self.canonical=patch.object(a,'canonical',lambda root:None);self.canonical.start()
    def tearDown(self):self.canonical.stop();self.tmp.cleanup()
    def test_source_editor_scope(self):
        c=mc.fixture(self.root);rel='Source/Program/_Common/Fixture.cpp';raw=(self.root/rel).read_bytes();calls=[]
        editor=self.root/'Code.exe';editor.write_bytes(b'fixture')
        with patch.object(a,'native_tool',return_value=editor):
            d={'action':'source','id':rel,'sha256':sha(raw),'line':2}
            r=a.open_tool(c,d,lambda args,cwd:calls.append((args,cwd)))
            self.assertEqual(r['tool'],'Code.exe');self.assertEqual(calls[0][0][1],'--goto')
            self.assertEqual(calls[0][0][2],str(self.root/rel)+':2')
            for bad in ({**d,'id':'../x.cpp'},{**d,'sha256':'0'*64},{**d,'line':0},{**d,'action':'cmd'},{**d,'id':'Source/Program/_Common/credential.h'}):
                with self.assertRaises(ValueError):a.open_tool(c,bad,lambda *x:self.fail('unexpected launch'))
    def test_display_exact_patch_and_backup(self):
        raw=b'// fixture\r\nresolution 1024 768\r\nfullscreen 0\r\nWindowAlpha 255\r\nInterface 1\r\nlang 1\r\nother 14\r\n'
        p=put(self.root,a.DISPLAY,raw)
        d={'sha256':sha(raw),'changes':{'resolution':'1280 1024','WindowAlpha':'128'},'confirm':'APPLY DISPLAY SETTINGS'}
        q=a.display_apply(d,self.root,lambda:True)
        self.assertEqual(p.read_bytes(),raw.replace(b'1024 768',b'1280 1024').replace(b'WindowAlpha 255',b'WindowAlpha 128'))
        self.assertEqual((self.root/'ResourceStudio/Backups/StudioActions'/q['backup']/'neuz.ini.before').read_bytes(),raw)
        with self.assertRaises(ValueError):a.display_apply(d,self.root,lambda:True)
    def test_display_guards(self):
        raw=b'resolution 1024 768\nfullscreen 0\nWindowAlpha 255\nInterface 1\n'
        p=put(self.root,a.DISPLAY,raw)
        for changes in ({'lang':'2'},{'resolution':'1920 1080'},{'WindowAlpha':'2'},{'fullscreen':'0'},{'Interface':True}):
            with self.assertRaises(ValueError):a.display_patch(raw,{'sha256':sha(raw),'changes':changes})
        d={'sha256':sha(raw),'changes':{'fullscreen':'1'},'confirm':'APPLY DISPLAY SETTINGS'}
        with self.assertRaises(ValueError):a.display_apply(d,self.root,lambda:False)
        with self.assertRaises(ValueError):a.display_apply({**d,'confirm':'YES'},self.root,lambda:True)
        self.assertEqual(p.read_bytes(),raw)
    def test_diagnostic_receipts_only(self):
        put(self.root,'Client/CoreJson/manifest.json',b'{}')
        put(self.root,'Client/error.log',b'private content')
        put(self.root,'Client/CoreJsonStartup-123.log',('CORE_JSON_READY '+'a'*64+' PID 123 LANG 1 CP 1252 ROWS 481 3971 157 2176\n').encode())
        put(self.root,'Client/CoreJsonStartup-124.log',b'unrecognized private content')
        d=a.diagnostics(self.root)
        self.assertEqual(len(d['receipts']),1);self.assertEqual(d['receipts'][0]['rows'],[481,3971,157,2176])
        self.assertNotIn('private',json.dumps(d))
    def test_database_backup_verify(self):
        rel='Database/Backups/CHARACTER_01_DBF_fixture.bak';raw=b'fixture backup';put(self.root,rel,raw)
        def run(args,timeout):
            self.assertEqual(args[0],'-Command');self.assertIn('RESTORE HEADERONLY',args[1]);self.assertIn('RESTORE VERIFYONLY',args[1])
            self.assertNotIn('RESTORE DATABASE',args[1]);self.assertIn('DISK=@path',args[1])
            return ok(json.dumps({'database':'CHARACTER_01_DBF','type':1,'position':1,'checksums':True,'damaged':False}))
        d=a.backup_verify({'id':rel},self.root,run)
        self.assertTrue(d['verified']);self.assertFalse(d['restore_executed']);self.assertEqual(d['sha256'],sha(raw))
        for rel in ('../x.bak','Database/Backups/../x.bak','Database/Backups/a.bak; SELECT 1'):
            with self.assertRaises(ValueError):a.backup_verify({'id':rel},self.root,lambda *args:self.fail('unexpected SQL'))
    def test_database_backup_fixed_script(self):
        put(self.root,a.DB_BACKUP,b'fixture');p=put(self.root,'Database/Backups/CHARACTER_01_DBF_fixture.bak',b'backup')
        def run(args,timeout):
            self.assertEqual(args[0],'-Command');self.assertIn('-Label studio_manual',args[1])
            return ok(json.dumps({'PreservedPath':str(p),'SHA256':sha(p.read_bytes()).upper(),'Bytes':p.stat().st_size}))
        d=a.database_backup({'confirm':'BACK UP ORIGINAL CHARACTER DB'},self.root,run,lambda:True)
        self.assertTrue(d['verified'])
        with self.assertRaises(ValueError):a.database_backup({'confirm':'YES'},self.root,lambda *args:self.fail(),lambda:True)
    def test_migration_review(self):
        rel='Database/PendingMigrations/fixture.sql';p=put(self.root,rel,b'SELECT 1;\n')
        d=a.migration_review(self.root,rel);self.assertEqual(d['preview'],'SELECT 1;\n');self.assertEqual(d['sha256'],sha(p.read_bytes()))
        with self.assertRaises(ValueError):a.migration_review(self.root,'Database/Backups/private.sql')
    def setup_program(self):
        cr.fixture(self.root)
        put(self.root,a.RESTORE,b'fixture rollback script')
    def plan(self,action='install',backup=''):
        return a.program_plan({'action':action,'backup':backup},self.root,fake_audit,lambda:True)
    def execute(self,p,runner):
        return a.program_execute({'action':p['action'],'backup':p['identity']['backup'],'plan_sha256':p['plan_sha256'],'confirm':p['confirm']},self.root,runner,fake_audit,lambda:True)
    def test_program_install_and_restore(self):
        self.setup_program();p,files,target=self.plan()
        self.assertEqual(len(files),14)
        name='inventory88-install-20261208-000000'
        for rel,old,new in files:
            dest='inventory88-activation.json' if rel==rr.ACTIVATION else rel
            put(self.root,rr.BACKUPS+'/'+name+'/'+dest,old)
        def run(args,timeout):
            self.assertEqual(args[-1],'-Install')
            for rel,old,new in files:put(self.root,rel,new)
            return ok()
        result=self.execute(p,run)
        self.assertTrue(result['verified']);self.assertFalse(result['native_gameplay_verified'])
        self.assertTrue(rr.verify_activation_files(self.root,rr.ACTIVATION)['verified'])
        p,files,target=self.plan('rollback',name)
        def restore(args,timeout):
            self.assertEqual(args[-2],'-BackupDir')
            for rel,old,new in files:put(self.root,rel,new)
            return ok()
        self.assertTrue(self.execute(p,restore)['verified'])
        self.assertEqual(pm.pending_program_actions(self.root),[])
    def test_failed_binary_action_rolls_back(self):
        self.setup_program();p,files,_=self.plan()
        def fail(args,timeout):
            put(self.root,files[0][0],files[0][2])
            return subprocess.CompletedProcess([],1,'','failed')
        with self.assertRaisesRegex(ValueError,'rolled_back'):self.execute(p,fail)
        self.assertTrue(all((self.root/rel).read_bytes()==old for rel,old,new in files))
        self.assertFalse(pm.pending_program_actions(self.root))
    def test_interrupted_binary_action_blocks(self):
        self.setup_program();p,files,_=self.plan()
        def fail(args,timeout):
            put(self.root,files[0][0],b'unexpected third-party bytes')
            return subprocess.CompletedProcess([],1,'','failed')
        with self.assertRaises(ValueError):self.execute(p,fail)
        self.assertEqual(len(pm.pending_program_actions(self.root)),1)
        self.assertEqual((self.root/files[0][0]).read_bytes(),b'unexpected third-party bytes')
        with self.assertRaisesRegex(ValueError,'Interrupted binary'):
            with pm.operation(self.root):self.fail()
    def test_stale_or_unconfirmed_program(self):
        self.setup_program();p,files,_=self.plan()
        for d in ({'plan_sha256':'0'*64,'confirm':p['confirm']},{'plan_sha256':p['plan_sha256'],'confirm':'YES'}):
            with self.assertRaises(ValueError):a.program_execute({'action':'install','backup':'',**d},self.root,lambda *x:self.fail(),fake_audit,lambda:True)
        self.assertTrue(all((self.root/rel).read_bytes()==old for rel,old,new in files))
    def test_client_launch_guard(self):
        self.setup_program()
        d={'confirm':'LAUNCH ORIGINAL CLIENT'};calls=[]
        state=lambda root:{'all_seven_running':True,'all_channels_listening':True,'neuz_open':False}
        a.launch_client(d,self.root,lambda args,cwd:calls.append((args,cwd)),state)
        self.assertEqual(calls[0][0],[self.root/'Client/Neuz.exe','sunkist'])
        with self.assertRaises(ValueError):a.launch_client(d,self.root,lambda *x:self.fail(),lambda root:{**state(root),'all_channels_listening':False})
if __name__=='__main__':unittest.main(verbosity=2)
