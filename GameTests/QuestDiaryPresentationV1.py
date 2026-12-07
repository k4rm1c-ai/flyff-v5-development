"""V15-compatible diary geometry, shared loot notice and owner-only EXP marker coverage."""
from pathlib import Path
from tempfile import TemporaryDirectory
from concurrent.futures import ThreadPoolExecutor
import subprocess,argparse,re
ROOT=Path(__file__).resolve().parent.parent
SRC=ROOT/'Source/Program'
if not SRC.is_dir():SRC=ROOT/'GameSource/Program'
FIXTURE=r"""
#include <cstdio>
#include <string>
#include "QuestDiaryPresentationV1.h"
#include "QuestNpcNavigationV1.h"
using namespace QuestDiaryPresentationV1;
unsigned checks=0;
#define CHECK(x) do{++checks;if(!(x)){printf("FAIL %d: %s\n",__LINE__,#x);return 1;}}while(0)
std::vector<Glyph> ASCII(const std::string& s){
 std::vector<Glyph> g;for(unsigned i=0;i<s.size();++i)g.push_back({i,s[i]=='\n'?0:1,s[i]==' ',s[i]=='\n'});return g;
}
int main(){
 CHECK(BoxMode(false,4,4,2,2)==Hidden);
 CHECK(BoxMode(true,4,3,2,2)==Hidden);
 CHECK(BoxMode(true,4,4,2,2)==SameMap);
 CHECK(BoxMode(true,4,4,2,1)==OtherMap);
 CHECK(BoxMode(true,4,4,0,1)==Hidden);
 CHECK(BoxMode(true,4,4,UINT32_MAX,1)==Hidden);
 for(unsigned owner=0;owner<8;++owner)for(unsigned viewer=0;viewer<8;++viewer)
  for(unsigned world=0;world<8;++world)for(unsigned map=0;map<8;++map)
   for(int active=0;active<2;++active)
    CHECK(BoxMode(active!=0,owner,viewer,world,map)==(!active||!owner||owner!=viewer||!world||!map?Hidden:world==map?SameMap:OtherMap));
 CHECK(Wrap(ASCII("Mercenary Blade"),10)==std::vector<unsigned>({0,10}));
 CHECK(Wrap(ASCII("Hammamer material"),10)==std::vector<unsigned>({0,9}));
 CHECK(Wrap(ASCII("abcdefghij"),4)==std::vector<unsigned>({0,4,8}));
 CHECK(Wrap(ASCII("A\n\nB"),4)==std::vector<unsigned>({0,2,3}));
 CHECK(Wrap(ASCII(""),10).empty());CHECK(Wrap(ASCII("ABC"),0).empty());
 std::vector<Glyph> multi={{0,2,false,false},{2,2,false,false},{4,1,true,false},{5,2,false,false}};
 CHECK(Wrap(multi,4)==std::vector<unsigned>({0,5}));
 for(int width=1;width<=60;++width)for(int n=1;n<=100;++n){
   std::string s;for(int i=0;i<n;++i)s+=(i%13==5?' ':i%19==0?'\n':'x');
   auto g=ASCII(s);auto lines=Wrap(g,width);
   CHECK(!lines.empty()&&lines.front()==0);
   for(size_t i=0;i<lines.size();++i){
    const unsigned start=lines[i],end=i+1<lines.size()?lines[i+1]:(unsigned)s.size();
    CHECK(start<end&&end<=s.size());
    int used=0;for(unsigned x=start;x<end;++x){
      if(s[x]=='\n')CHECK(x+1==end);else ++used;
    }
    CHECK(used<=width||(used==width+1&&s[end-1]==' '));
   }
 }
 // Offscreen marker must remain visible at an edge; ordinary minimap
 // filters and indoor fog are deliberately not part of BoxMode.
 QuestNpcNavigationV1::ScreenPoint p={};
 CHECK(QuestNpcNavigationV1::Project(5000,100,1,1,90,90,24,8,171,145,p)&&!p.onMap&&p.x==171);
 CHECK(QuestNpcNavigationV1::Project(0,0,1,1,90,90,24,24,171,145,p)&&p.onMap&&p.x==90&&p.y==90);
 CHECK(QuestNpcNavigationV1::MarkerVisible(499)&&!QuestNpcNavigationV1::MarkerVisible(500));
 printf("PASS %u checks: parsed-word wrapping, owner/map marker gating, edge projection and blink\n",checks);
 return 0;
}
"""
def main():
 ap=argparse.ArgumentParser(description=__doc__)
 ap.add_argument('--vcvars',type=Path,default=Path(r'C:\Program Files\Microsoft Visual Studio\2026\BuildTools\VC\Auxiliary\Build\vcvarsall.bat'))
 a=ap.parse_args()
 def rd(p):return (SRC/p).read_text(encoding='latin1')
 stage=rd('_PendingPk/World/PkWorldStage179.inl')
 start=stage.index('const BOOL applied=owner->CreateItem(&item,&slot,&count,1);')
 end=stage.index('void CDPDatabaseClient::RequestPkGroundRecovery180',start)
 claim=stage[start:end]
 assert claim.count('owner->AddDefinedText(TID_GAME_REAPITEM')==1
 assert claim.index('if(!applied)')<claim.index('owner->AddDefinedText(TID_GAME_REAPITEM')<claim.index('if(entry.viaPet&&count>0)')
 assert 'if(count>0&&!owner->m_expLogoutPending&&owner->m_dpidCache!=DPID_UNKNOWN)' in claim
 field=rd('_Interface/WndField.cpp')
 start=field.index('void CWndNavigator::OnDraw(')
 assert 'if(boxMode==SameMap&&g_pPlayer)' in field[start:] and 'g_DPlay.m_expBoxMarkerPos' in field[start:]
 assert 'm_expBoxMarkerPos' not in field[field.index('BOOL CWndNavigator::OnEraseBkgnd('):start]
 assert 'EXP Box: other map' in field[start:]
 assert 'SendExpBoxMarker();' in rd('WorldServer/User.cpp')
 assert 'if(g_pPlayer&&owner!=g_pPlayer->m_idPlayer)return;' in rd('Neuz/DPClient.cpp')
 q=rd('_Interface/WndQuest.cpp')
 assert 'CWndQuest::OnEraseBkgnd' not in q and 'QuestDiaryChromeV1.h' not in q
 assert 'QuestGuideLocateClicked(this,panel)' in q and 'QuestGuideRequirements(*pQuestProp,g_pPlayer)' in q
 assert 'APP_QUEST_EX_DETAIL' in q and 'APP_QUEST_QUICK_INFO' in q
 assert 'tabs->InsertItem(n,&item)' in q and 'filter->AddString("Completed quests")' in q
 assert 'D3DCOLOR_ARGB(255,105,210,255)' in field[start:]
 assert 'TextOut(pt.x-4,pt.y-6,"E"' not in field[start:]
 # Protect the last working native UI controls; login text regressed
 # after global alignment. Preserve original rendering and zero-line semantics.
 import hashlib
 assert hashlib.sha256((SRC/'_Interface/WndControl.cpp').read_bytes()).hexdigest()=='dd6e9fa9065c899f0b04d632de78f7c0f87109aa4cecd894d72736b36b9ede33'
 ctrl=rd('_Interface/WndControl.cpp')
 assert 'ReflowDisplayText(' not in ctrl and 'FitUiLabel(' not in ctrl
 assert 'CWndEdit::SetWndRect( rectWnd, bOnSize );' in ctrl
 db=rd('WorldServer/DPDatabaseClient.cpp');start=db.index('void CDPDatabaseClient::OnExpBoxClaimResultV1(')
 end=db.index('void CDPDatabaseClient::OnSaveCommitV3(',start);claim=db[start:end]
 assert claim.index('if(applied && user->m_expStateReady')<claim.index('user->AddText(notice)')<claim.index('else if(matching')
 assert claim.count('EXP_BOX_RECOVERY_NOTIFY_V1')==1
 assert 'user->m_expClaimAfter-user->m_expClaimBefore' in claim
 if (ROOT/'Client/resdata.inc').is_file():
  for name in ('Client/resdata.inc','Server/Resource/resdata.inc','Source/resource/resdata.inc'):
   s=(ROOT/name).read_text(encoding='utf-16')
   for app,width,height in [('APP_QUEST',336,416),('APP_QUEST_EX_DETAIL',272,416),('APP_QUEST_QUICK_INFO',224,144)]:
    assert re.search(r'(?m)^'+app+r' "WndTile00.tga" 1 '+str(width)+' '+str(height)+r' .*$',s),(name,app)
   assert 'WTYPE_TABCTRL WIDC_TABCTRL1 "" 1 16 28 320 328' in s
   assert 'WTYPE_TEXT WIDC_TEXT1 "WndEditTile00.tga" 1 12 28 252 156' in s
 def run(arch):
  with TemporaryDirectory(prefix='fv5-diary-presentation-') as td:
   w=Path(td);(w/'fixture.cpp').write_text(FIXTURE,encoding='ascii')
   cmd=f'call "{a.vcvars}" {arch} >nul && cl /nologo /EHsc /std:c++17 /O2 /I"{SRC/"_Common"}" fixture.cpp /Fe:fixture.exe && fixture.exe'
   (w/'run.cmd').write_text('@echo off\n'+cmd+'\nexit /b %errorlevel%\n',encoding='ascii')
   x=subprocess.run(['cmd.exe','/d','/c','run.cmd'],cwd=w,capture_output=True,text=True,timeout=120)
   print(arch,x.stdout.strip(),x.stderr.strip(),flush=True)
   if x.returncode:raise RuntimeError('Quest presentation regression failed')
 with ThreadPoolExecutor(max_workers=2) as pool:list(pool.map(run,('x86','x64')))
if __name__=='__main__':main()
