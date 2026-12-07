"""Native V5 bounds, revival mode and distance fixture; verify source wiring."""
from pathlib import Path
from tempfile import TemporaryDirectory
from concurrent.futures import ThreadPoolExecutor
import subprocess,argparse
ROOT=Path(__file__).resolve().parent.parent
SRC=ROOT/'Source/Program'
if not SRC.is_dir():SRC=ROOT/'GameSource/Program'
FIXTURE=r"""
#include <cstdio>
#include <limits>
#include "WorldPositionV1.h"
unsigned checks=0;
#define CHECK(x) do{++checks;if(!(x)){printf("FAIL %d: %s\n",__LINE__,#x);return 1;}}while(0)
int main(){
 using namespace WorldPositionV1;
 const float nan=std::numeric_limits<float>::quiet_NaN(),inf=std::numeric_limits<float>::infinity();
 CHECK(Finite(0,0,0));CHECK(!Finite(nan,0,0));CHECK(!Finite(0,inf,0));CHECK(!Finite(0,0,-inf));
 CHECK(!InBounds(-.01f,1,2,3,128,4,4));CHECK(!InBounds(1,-.01f,2,3,128,4,4));
 CHECK(!InBounds(inf,1,2,3,128,4,4));CHECK(!InBounds(1,nan,2,3,128,4,4));
 CHECK(!InBounds(3e30f,1,2,3,128,4,4));
 CHECK(InBounds(0,0,2,3,128,4,4));CHECK(InBounds(1019.99f,1531.99f,2,3,128,4,4));
 CHECK(!InBounds(1020,1,2,3,128,4,4));CHECK(!InBounds(1,1532,2,3,128,4,4));
 CHECK(InBounds(1023.99f,1535.99f,2,3,128,4,0));
 CHECK(!InBounds(1024,1,2,3,128,4,0));
 CHECK(!InBounds(0,0,0,3,128,4,0));CHECK(!InBounds(0,0,2,3,128,0,0));
 for(int x=-20;x<=2070;x+=2)for(int z=-20;z<=3090;z+=3)
   CHECK(InBounds((float)x/2,(float)z/2,2,3,128,4,4)==(x>=0&&x<2040&&z>=0&&z<3064));
 CHECK(ValidSaveLocation(2,1,10,3));CHECK(!ValidSaveLocation(0,1,10,3));
 CHECK(!ValidSaveLocation(UINT32_MAX,1,10,3));CHECK(!ValidSaveLocation(2,-.1f,10,3));CHECK(!ValidSaveLocation(2,1,nan,3));
 CHECK(RevivalMode(false,false)&&RevivalMode(true,true)&&!RevivalMode(true,false)&&!RevivalMode(false,true));
 CHECK(ValidRange(0)&&ValidRange(20)&&!ValidRange(-1)&&!ValidRange(nan)&&!ValidRange(inf));
 CHECK(ClipAxis(500,5000,2,128,4,100)==924);
 CHECK(ClipAxis(500,5000,3,128,4,100)==1436);
 CHECK(ClipAxis(100,-50,2,128,4,100)==100);
 CHECK(ClipAxis(500,10,2,128,4,100)==510);
 CHECK(ClipAxis(500,inf,2,128,4,100)==500);
 CHECK(ClipAxis(20,0,1,32,4,100)==64);
 for(int w=1;w<=8;++w)for(int h=1;h<=9;++h)
   for(int offset=-2500;offset<=2500;offset+=25){
      float x=ClipAxis(200,(float)offset,w,128,4,100),z=ClipAxis(200,(float)offset,h,128,4,100);
      CHECK(x>=100&&x<=w*512-100&&z>=100&&z<=h*512-100);
   }
 CHECK(DistanceSquared(0,0,0,3,4,12)==169);
 CHECK(DistanceSquared(0,0,0,80000,0,80000)==12800000000.0);
 printf("PASS %u checks: actual position/terrain bounds, finite coordinates, revival filtering and distance\n",checks);
}
"""
def main():
 p=argparse.ArgumentParser(description=__doc__)
 p.add_argument('--vcvars',type=Path,default=Path(r'C:\Program Files\Microsoft Visual Studio\2026\BuildTools\VC\Auxiliary\Build\vcvarsall.bat'))
 args=p.parse_args()
 def read(n):return (SRC/n).read_text(encoding='latin1')
 for name in ('PkWorldProjection179.h','PkWorldClaimProjection180.h'):
  s=read('_PendingPk/World/'+name);assert 'out<<saveWorldId;' in s and 'saveWorld->VecInWorld(projected.GetPos())' in s
 db=read('_PendingPk/Database/PkDropAdmission179.inl')
 assert db.count('ReadPkSaveSnapshotV1(snapshot,projected,')==2
 assert db.count('ReadPkSaveSnapshotV1(replay,*cached,')==2
 assert 'projected.m_dwWorldID=request.worldId;' not in db
 assert 'target.m_dwWorldID=world;' in db
 assert 'if(!savedWorld||!savedWorld->VecInWorld(pUser->GetPos()))' in read('WorldServer/DPDatabaseClient.cpp')
 assert 'NativeRevivalModeV1(point,false)' in read('_Common/WorldMng.cpp')
 assert 'destination&&!destination->VecInWorld(vPos)' in read('_Common/Mover.cpp')
 world=read('_Common/World.cpp')
 assert world.index('if(!pWorld->VecInWorld(vPos)||pWorld->m_cbAddObjs<0')<world.index('pUser->RemoveItFromView( TRUE );',world.index('void CWorld::_replace'))
 assert 'pWorld->m_cbModifyLink>=MAX_MODIFYLINK' in read('_Common/Obj.cpp')
 collision=read('_AIInterface/ActionMoverCollision.cpp')
 assert collision.count('ClipAxis(original_z,')==2
 assert collision.count('pWorld->m_nLandHeight,MAP_SIZE,MPU,WLD_EXTRA_WIDTH)')==2
 assert collision.count('vPos->z = original_z;')==2
 assert 'pObj->GetWorld()!=GetWorld()' in read('_Common/movermove.cpp')
 assert 'GetWorld()!=pMover->GetWorld()' in read('_Common/Mover.cpp')
 server=read('WorldServer/DPSrvr.cpp')
 assert server.count('WorldPositionV1::Finite(fAngleX,fAccPower,fTurnAngle)')>=3
 client=read('Neuz/DPClient.cpp')
 assert client.count('pMover->GetWorld()->VecInWorld(v)&&WorldPositionV1::Finite')>=6
 assert 'if(ar.IsOverrun()||!descriptor||!descriptor->IsValid()' in client
 assert read('_Common/Respawn.cpp').count('pWorld->VecInWorld(v)?pWorld->GetHeightAttribute(v.x,v.z):-1')==4

 def run(arch):
  with TemporaryDirectory(prefix='fv5-world-position-') as td:
   w=Path(td);(w/'fixture.cpp').write_text(FIXTURE,encoding='ascii')
   cmd=f'call "{args.vcvars}" {arch} >nul && cl /nologo /EHsc /std:c++17 /O2 /I"{SRC/"_Common"}" fixture.cpp /Fe:fixture.exe && fixture.exe'
   (w/'run.cmd').write_text('@echo off\n'+cmd+'\nexit /b %errorlevel%\n',encoding='ascii')
   x=subprocess.run(['cmd.exe','/d','/c','run.cmd'],cwd=w,capture_output=True,text=True,timeout=90)
   print(arch,x.stdout.strip(),x.stderr.strip(),flush=True)
   if x.returncode:raise RuntimeError('Position regression failed')
 with ThreadPoolExecutor(max_workers=2) as pool:list(pool.map(run,('x86','x64')))
if __name__=='__main__':main()
