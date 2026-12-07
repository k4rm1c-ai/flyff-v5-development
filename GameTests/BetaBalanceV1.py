"""Verify the actual 50% loss, expiry, native item integrity and beta cap."""
from pathlib import Path
from tempfile import TemporaryDirectory
from concurrent.futures import ThreadPoolExecutor
import argparse,subprocess,re,json,hashlib
ROOT=Path(__file__).resolve().parent.parent
SRC=ROOT/'Source/Program'
RES=ROOT/'Client'
SQL=ROOT/'Database/PendingMigrations'
if not SRC.is_dir():SRC=ROOT/'GameSource/Program';RES=ROOT/'FinalRuntime/Client';SQL=ROOT/'GameDatabase/Original/PendingMigrations'
FIXTURE=r"""
#include <cstdio>
#include <windows.h>
#include <float.h>
#include "ExpBoxDeath170.h"
#include "ExpBoxProtocol125.h"
#include "ExpBoxExpiryV1.h"
#include "MonsterCollectionSummonV1.h"
#include "UnifiedSaveJournal176.h"
unsigned checks=0;
#define CHECK(x) do{++checks;if(!(x)){printf("FAIL %d: %s\n",__LINE__,#x);return 1;}}while(0)
int main(){
 using namespace ExpBoxDeath170;
 CHECK(ExpBoxExpiryV1::LifetimeMs==900000);
 const uint64_t start=10000000000000ULL;
 for(uint64_t t=0;t<=900000;++t){
  CHECK(ExpBoxExpiryV1::Active(start+900000,start+t)==(t<900000));
  CHECK(ExpBoxExpiryV1::CanAdmit(start,start+t,start+900001)==(t<900000));
 }
 for(uint64_t loss=0;loss<=10001;++loss){
  Pending p;Site site={1,0,2,3,4};
  CHECK(Begin(p,4,site)&&Resolve(p,p.generation,loss,0,100,100,0)&&p.amount==loss/2);
  auto tag=ExpBox125::Make(ExpBox125::DEATH_LOSS,4,8,7,1,0,2,3,4,p.amount,loss,0,0,100,100,0,loss);
  CHECK(ExpBox125::Valid(tag));++tag.amount;CHECK(!ExpBox125::Valid(tag));
  UnifiedJournal176::Record rec;
  rec.kind=UnifiedJournal176::EXP_DEATH;rec.player=4;rec.server=1;rec.revision=7;
  rec.saveId[0]=1;rec.session=2;rec.expBefore=loss;rec.expAfter=0;
  rec.expEvent=8;rec.world=1;rec.x=2;rec.y=3;rec.z=4;rec.amount=loss/2;rec.loss=loss;
  rec.levelBefore=rec.levelAfter=100;rec.statements.push_back("EXEC synthetic");
  CHECK(UnifiedJournal176::Valid(rec));++rec.amount;CHECK(!UnifiedJournal176::Valid(rec));
 }
 for(unsigned n=0;n<10000;++n)CHECK(MonsterCollectionV1::ClampPetAllStatBonus(n)==(n>15?15:n));
 Pending p;Site site={2,0,1,2,3};CHECK(Begin(p,4,site));
 CHECK(Resolve(p,p.generation,0,970,110,109,1000)&&p.amount==15);
 printf("PASS %u checks: 50%% loss and journal validation, absolute 15-minute expiry, collection cap\n",checks);return 0;
}
"""
def main():
 ap=argparse.ArgumentParser(description=__doc__)
 ap.add_argument('--vcvars',type=Path,default=Path(r'C:\Program Files\Microsoft Visual Studio\2026\BuildTools\VC\Auxiliary\Build\vcvarsall.bat'))
 a=ap.parse_args()
 def rd(p):return (SRC/p).read_text(encoding='latin1')
 for resource in [RES,ROOT/'Server/Resource' if (ROOT/'Server/Resource').is_dir() else ROOT/'FinalRuntime/Server/Resource']:
  assert re.search(r'#define\s+MAX_LEVEL\s+110\b',(resource/'defineJob.h').read_text(encoding='latin1'))
  text=(resource/'Constant.inc').read_text(encoding='latin1')
  eng=text[text.index('lang LANG_ENG'):]
  for rate in ('itemDropRate','goldDropRate','monsterExpRate','monsterHitRate','skillExpRate'):
   assert len(re.findall(r'\b'+rate+r'\s*=\s*1\.0\b',eng))==2,rate
  rows=(resource/'propItem.txt').read_text(encoding='utf-16').splitlines()
  wand=[x.split('\t') for x in rows if x.startswith('II_WEA_WAN_TRITIUM\t')]
  assert len(wand)==1 and wand[0][74:78]==['DST_INT','=','5','=']
  doc=json.loads((resource/'CoreJson/propItem.txt.runtime.json').read_text(encoding='utf-8'))
  row=next(x for x in doc['rows'] if x['symbol']=='II_WEA_WAN_TRITIUM')['properties']
  assert row['dwDestParam[0]']==3 and row['dwDestParam[1]']==4294967295 and row['nAdjParamVal[0]']==5
 mover=rd('_Common/Mover.cpp')
 assert 'if( GetIndex() != MI_CLOCKWORK1 && lpMoverProp->dwLevel < 100 )' in mover
 assert 'ScrollPortV1::ScaleCombinedIntegerExp(' in mover
 assert rd('_Database/DbManager.cpp').count('DATEADD(MINUTE,15,i.committed_utc)')==2
 assert 'DATEADD(MINUTE,30,i.committed_utc)' not in rd('_Database/DbManager.cpp')
 sql=(SQL/'EXP_BOX_APPLY_V2.sql').read_text(encoding='utf-8-sig')
 assert '@amount<>@loss/2' in sql and '@death_ms+900000' in sql
 db=rd('WorldServer/DPDatabaseClient.cpp')
 assert 'Restored %.2f%% EXP.' in db and 'EXP_BOX_RECOVERY_NOTIFY_V1' in db
 chat=rd('_Interface/WndCommunication.cpp')
 assert 'BOOL CWndChat::RestoreEntryLayout()' in chat and 'SetWndRect(CRect(root.left,root.bottom-128,root.left+width,root.bottom),TRUE)' in chat
 mgr=rd('_Interface/WndManager.cpp')
 assert 'm_bChatEntryRestore=TRUE;' in mgr and 'if(chat&&chat->RestoreEntryLayout())m_bChatEntryRestore=FALSE;' in mgr
 q=rd('_Interface/WndQuest.cpp')
 branch=q[q.index('else if(nQuest!=-1&&m_availableQuestIds.count(nQuest)'):q.index('else if(nQuest!=-1&&m_availableQuestIds.count(nQuest)')+1500]
 assert 'QuestGuideObjectives' in branch and 'Start requirements:' not in branch
 def run(arch):
  with TemporaryDirectory(prefix='fv5-balance-') as td:
   w=Path(td);(w/'fixture.cpp').write_text(FIXTURE,encoding='ascii')
   cmd=f'call "{a.vcvars}" {arch} >nul && cl /nologo /EHsc /std:c++17 /O2 /I"{SRC/"_Common"}" /I"{SRC/"_Database"}" fixture.cpp /Fe:fixture.exe && fixture.exe'
   (w/'run.cmd').write_text('@echo off\n'+cmd+'\nexit /b %errorlevel%\n',encoding='ascii')
   x=subprocess.run(['cmd.exe','/d','/c','run.cmd'],cwd=w,capture_output=True,text=True,timeout=120)
   print(arch,x.stdout.strip(),x.stderr.strip(),flush=True)
   if x.returncode:raise RuntimeError('Beta balance regression failed')
 with ThreadPoolExecutor(max_workers=2) as pool:list(pool.map(run,('x86','x64')))
if __name__=='__main__':main()
